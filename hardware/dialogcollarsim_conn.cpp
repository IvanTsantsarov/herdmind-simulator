#include <QSerialPortInfo>
#include <QListView>

#include "../mainwindow.h"
#include "dialogcollarsim.h"
#include "devmanager.h"
#include "ui_dialogcollarsim.h"
#include "hardware/collar/cli.h"




////////////////////////////////////////////////////////////////////////////////////
/// Process received input
////////////////////////////////////////////////////////////////////////////////////

void DialogCollarSim::processSerialInput()
{
    auto stripCmd = [&](QString& resp, QString &rem) {
        resp = resp.trimmed();

        if( resp.length() < (CLI_CMD_MIN_SIZE+2) ) {
            return QString();
        }

        if( CLI_CMD_BEGIN != resp[0] ) {
            return QString();
        }

        int dmPos = resp.indexOf(CLI_CMD_TAIL);
        if( dmPos <= 0) {
            return QString();
        }

        rem = resp.mid(dmPos+1).trimmed();

        return resp.mid(1, dmPos-1);
    };

    if( !mPort.isOpen() ) {
        return;
    }

    if( !mPort.bytesAvailable() ) {
        return;
    }

    if( !mPort.canReadLine() ) {
        return;
    }

    QByteArray out = mPort.readLine();
    QString respFull = QString::fromLatin1(out);
    bool isDbg = false;
    bool isStats = false;
    bool isResp = false;
    bool isFull = ui->checkFull->isChecked();

    if( isFull ) {
        addOutput(respFull);
    }else {
        isDbg = ui->checkDbg->isChecked();
        isStats = ui->checkStats->isChecked();
        isResp = ui->checkRsp->isChecked();
    }

    QString cmdRem;
    QString cmdStr = stripCmd(respFull, cmdRem);

    if( cmdStr.isEmpty()) {
        return;
    }

    if( cmdStr.isEmpty() ) {
        return;
    }

    CLI::Cmd cmd = CLI::Cmd::str2TypeStatic(cmdStr.toLatin1().data());

    QString tail = respFull.right(respFull.length() - respFull.indexOf(CLI_CMD_TAIL) - 1);

    switch(cmd) {

    case CLI::Cmd::TM:{
        addOutput(tail, RESPONCE_COLOR_CMD);
        uint64_t secSrv = QDateTime::currentDateTime().toSecsSinceEpoch();
        uint64_t secDev = cmdRem.toULongLong();
        if( secSrv == secDev) {
            addOutput( QString("Time is OK."), RESPONCE_COLOR_DIAG);
        }else {
            bool isBehind = secSrv > secDev;
            uint64_t diff = 0;
            QString str;

            if( isBehind ) {
                diff = secSrv - secDev;
                str = "Dev %1 secs behind";
            }else {
                diff = secDev - secSrv;
                str = "Dev %1 secs ahead";
            }

            addOutput( QString(str).arg(diff), RESPONCE_COLOR_DIAG );

            // if diff is more then a month
            // sync it
            if( diff > (60*60*24*30)) {
                addOutput("Clock is long ago. Sync...", RESPONCE_COLOR_DIAG);
                sendToSerial( "rtm", true);
            }
        }

    }
    break;

    case CLI::Cmd::RTM:
        sendToSerial( DialogCollarSim::cmdTM(), true);
        break;

    case CLI::Cmd::STATS: {

        if( isStats ) {
            addOutput(tail, RESPONCE_COLOR_STATS);
        }

        if( !mMirror) {
            return;
        }
        GeoPoint pos;
        int snr, rssi, bat, sat;

        QStringList params = tail.split(CLI_CMD_PARAMS_DM);
        for(QString param : params) {
            QStringList pair = param.split(CLI_CMD_EQUAL);
            if( pair.count() >= 2 ) {
                QStringList args = pair[1].split(CLI_CMD_COMMA);
                if( pair.first() == "gps") {
                    sat = args[0].toInt();
                    pos.mLat = args[1].toFloat();
                    pos.mLon = args[2].toFloat();
                }else
                    if( pair.first() == "rssi") {
                        rssi = args[0].toInt();
                    }else
                        if( pair.first() == "snr") {
                            snr = args[0].toInt();
                        }else
                            if( pair.first() == "bat") {
                                bat = args[1].remove("%").toInt();
                            }else
                                if( pair.first() == "btn" && pair[1] == "y") {
                                    on_btnMain_pressed();
                                }
            }
        }

        mMirror->inject(pos, sat, rssi, snr, bat);

        return;
    }
    case CLI::Cmd::INFO:
    {
        QStringList args = tail.split("|");
        ui->editAnimalName->setText(args[0]);
        ui->btnSex->setIcon(args[1] == "m" ? mIconMale : mIconFemale );
        ui->editEui->setText(args[2].toUpper());
        ui->editAKey->setText(args[3].toUpper());
        ui->editNKey->setText(args[4].toUpper());
        ui->editAddr->setText(args[5].toUpper());
        ui->editFPort->setText(args[6].toUpper());

        if(args.count() < 8 ) {
            args.append("00:00:00:00:00:00");
        }
        ui->editAddrBT->setText(args[7].toUpper());
        ui->btnReload->setEnabled(false);
        ui->btnStore->setEnabled( ui->comboAnimals->currentIndex() >= 0 );
        if( !mMirror ) {
            createMirror( args[0], args[1] == "m" ? true :  false, args[2], args[3], args[4], args[5], args[7]);
        }
        break;
    }
    case CLI::Cmd::DBG:
        if( isDbg ) {
            addOutput(tail, RESPONCE_COLOR_DBG);
        }
        break;
    case CLI::Cmd::RSP:
        if( isResp ) {
            addOutput(tail, RESPONCE_COLOR_CMD);
        }
        break;
    case CLI::Cmd::SIGL:
        signalL();
        break;
    case CLI::Cmd::SIGS:
        signalS();
        break;
    case CLI::Cmd::SIGE:
        signalE();
        break;
    case CLI::Cmd::HELP:
    {
        QStringList lines = tail.split('\r');
        for(QString line: lines) {
            if( line.startsWith("---")) {
                addOutput(line, RESPONCE_COLOR_HELP);
            }else {
                int cmdEnd = line.indexOf(CLI_CMD_TAIL);
                if( cmdEnd >= 0) {
                    QString cmdName = line.left(cmdEnd);
                    QString cmdInfo = line.mid(cmdEnd);
                    addOutput( QString("<b>%1</b>%2").arg(cmdName, cmdInfo), RESPONCE_COLOR_HELP);
                }
            }
        }

        break;
    }
    case CLI::Cmd::MEM:
    {
        QStringList mems = tail.split(CLI_CMD_PARAMS_DM);
        QString result;
        for( QString pair:mems ){
            QStringList both = pair.split(CLI_CMD_TAIL);
            result += QString("%1:%2\r").arg(both[0]).arg(SimTools::bytes2str(both[1].toLongLong()));
        }

        addOutput(result);
        break;
    }
    case CLI::Cmd::NONE:
        addOutput(QString("[CLI]Invalid command:%1").arg(respFull), RESPONCE_COLOR_ERROR);
        break;
    default:
        addOutput(tail, RESPONCE_COLOR_CMD);
    }
}


void DialogCollarSim::on_serialPortError(QSerialPort::SerialPortError err)
{
    if( QSerialPort::NoError == err ) {
        // Why the f*ck you sending no error?!
        return;
    }

    if (err == QSerialPort::ResourceError || err == QSerialPort::PermissionError) {
        qDebug() << "Device disconnected (possibly entered deep sleep)!";
        ui->checkConnectUSB->setChecked(false);
        mPort.close();
    }

    QString log = QString("Serial port error:(%1) %2").arg(err).arg(mPort.errorString());
    addOutput(log, RESPONCE_COLOR_ERROR);
    qCritical() << log;
}

void DialogCollarSim::on_checkConnectUSB_toggled(bool checked)
{
    if( mIsOpeningPort ) {
        return;
    }

    if( checked ) {
        QString portName = ui->comboPorts->currentText();
        uint32_t baudrate = ui->comboBaudrate->currentText().toInt();

        QString log = QString("Opening serial port %1 @ %2 ..").arg(portName).arg(baudrate);
        qInfo() << log;
        addOutput(log, RESPONCE_COLOR_INFO);

        mIsOpeningPort = true;
        mPort.setPortName(portName);
        mPort.setBaudRate(baudrate);

        if( !mPort.open(QIODevice::ReadWrite) ) {
            addOutput( QString("Opening %1 port").arg(portName), RESPONCE_COLOR_ERROR );
            gMainWindow->playSoundRes("error");
            ui->checkConnectUSB->setChecked(false);
            mIsOpeningPort = false;
            return;
        }

        gMainWindow->playSoundRes("up");

        ui->checkConnectUSB->setStyleSheet("");

        log = QString("Port %1 open").arg(portName);
        addOutput( log, RESPONCE_COLOR_SUCESS );
        sendToSerial("info", true);
        sendToSerial( ui->checkDeepSleepEnabled->isChecked() ? "sleep 1": "sleep 0" );
        sendToSerial( ui->checkTestModeEnabled->isChecked() ? "test 1": "test 0" );
    }else {
        if( !mPort.isOpen() ) {
            mIsOpeningPort = false;
            return;
        }

        deleteMirror();

        QString log = QString("Closing serial port %1 @ %2 ..").arg(mPort.portName()).arg(mPort.baudRate());
        qInfo() << log;
        addOutput( log, RESPONCE_COLOR_INFO);

        mPort.close();
        gMainWindow->playSoundRes("down");
        mIsOpeningPort = false;
    }


    ui->editEui->setEnabled(checked);
    ui->btnGenEui->setEnabled(checked);
    ui->btnCopyEui->setEnabled(checked);
    ui->editAKey->setEnabled(checked);
    ui->btnGenAKey->setEnabled(checked);
    ui->btnCopyAKey->setEnabled(checked);
    ui->editNKey->setEnabled(checked);
    ui->btnGenNKey->setEnabled(checked);
    ui->btnCopyNKey->setEnabled(checked);
    ui->btnCopyAddr->setEnabled(checked);

    ui->comboPorts->setEnabled(!checked);
    ui->comboBaudrate->setEnabled(!checked);

    mIsOpeningPort = false;
}

////////////////////////////////////////////////////////////////////////////////////
/// USB
////////////////////////////////////////////////////////////////////////////////////


void DialogCollarSim::sendToSerial(const QString& msg, bool isRequest)
{
    QString txt = msg.isEmpty() ? ui->editSerialCmd->text() : msg;
    if( txt.isEmpty() ) {
        return;
    }

    if( isRequest ) {
        if( mRequests.contains(msg) ) {
            mRequests[msg] ++;
        }else{
            mRequests[msg] = 1;
        }
    }

    QString txtTerm = QString( "%1\r").arg(txt);

    if( gMainWindow->isSimulation() ) {
        if( !mAnimal) {
            addOutput("Error:No animal selected.", RESPONCE_COLOR_ERROR);
            return;
        }

        mAnimal->collar()->sendToSerial(txtTerm.toLocal8Bit().data());
    }else {

        switch( ui->tabWidgetConn->currentIndex()) {
        case 0:
            if( !mPort.isOpen() ) {
                addOutput("Error:Port not opened.", RESPONCE_COLOR_ERROR);
                return;
            }

            mPort.write(txtTerm.toLatin1());
            mPort.flush();
            break;
        case 1: if( !mClientBT.isConnected() ) {
                addOutput("Error:Bluetooth not connected.", RESPONCE_COLOR_ERROR);
                return;
            }

            mClientBT.sendData(txtTerm.toLatin1());
        }
    }

    if( msg.isEmpty()  ) {
        ui->editSerialCmd->clear();
    }

    addOutput(">" + txt, RESPONCE_COLOR_COMMAND);
}




////////////////////////////////////////////////////////////////////////////////////
/// Bluetooth
////////////////////////////////////////////////////////////////////////////////////

void DialogCollarSim::on_checkScanBT_toggled(bool checked)
{
    if( checked ) {
        ui->comboDevicesBT->clear();
        ui->comboDevicesBT->setPlaceholderText("<Scanning...>");
        mScannerBT.startScan();
    }else {
        ui->comboDevicesBT->setPlaceholderText("<Scanning done.>");
    }
}

void DialogCollarSim::on_checkConnectBT_toggled(bool checked)
{
    if( !checked ){
        return ;
    }

    QString id = ui->comboDevicesBT->currentData(Qt::UserRole+1).toString();
    QBluetoothDeviceInfo info = mScannerBT.deviceInfo(id);

    if( !info.isValid() ) {
        ui->checkConnectBT->setChecked(false);
        return;
    }

    mClientBT.connectToDevice(info);
}


void DialogCollarSim::onBluetoothEvent(BluetoothScanner::Event e, const QString &desc)
{
    switch(e) {
    case BluetoothScanner::Event::Ok: break;
    case BluetoothScanner::Event::NewDevice: {
        QStringList str = desc.split('|');
        QString name = str[0];
        QString id = str[1];
        int rssi = str[2].toInt();

        if( !rssi ) {
            // cached device
            break;
        }

        int i = 0;
        for( ; i < ui->comboDevicesBT->count(); i ++) {
            int itemRssi = ui->comboDevicesBT->itemData(i).toInt();
            if( itemRssi < rssi) {
                break;
            }
        }

        LoraDevSim * dev = mDM->findByAddressBT(id);


        ui->comboDevicesBT->insertItem( i, name, rssi );
        ui->comboDevicesBT->setItemData(i, id, Qt::UserRole + 1);
        if( dev ) {
            ui->comboDevicesBT->setItemData(i, QBrush(Qt::darkBlue), Qt::ForegroundRole);
        }

        ui->comboDevicesBT->setCurrentIndex(0);

        QListView *view = qobject_cast<QListView *>(ui->comboDevicesBT->view());
        if(ui->checkCollarsBT->isChecked() ) {
            if( view && !dev) {
                view->setRowHidden(i, true);
            }
        }

        break;
    }

    case BluetoothScanner::Event::PermissionDenied:
        ui->checkScanBT->setChecked(false);
        break;

    case BluetoothScanner::Event::PermissionGranted:
        break;

    case BluetoothScanner::Event::ScanFinished:
        ui->checkScanBT->setChecked(false);
        ui->checkScanBT->setIcon(mIconsBT.icon(2));
        break;
    case BluetoothScanner::Event::ScanError:
        ui->checkScanBT->setChecked(false);
        ui->checkScanBT->setIcon(mIconsBT.icon(0));
        break;
    }
}


void DialogCollarSim::on_bleConnected()
{

}

void DialogCollarSim::on_bleDisconnected()
{

}

void DialogCollarSim::on_bleError(const QString &errMsg)
{

}
