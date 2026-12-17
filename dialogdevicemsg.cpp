#include <QTableWidgetItem>
#include "apirest.h"
#include "hardware/loradev_sim.h"
#include "mainwindow.h"
#include "devmanager.h"
#include "macros_str.h"
#include "dialogdevicemsg.h"
#include "ui_dialogdevicemsg.h"

#define DLG_MSG_TABLE_COLS 9

#define DLG_MSG_TABLE_BLE_COL 0
#define DLG_MSG_TABLE_POS_COL 1
#define DLG_MSG_TABLE_TRACK_COL 2
#define DLG_MSG_TABLE_IDLE_COL 3
#define DLG_MSG_TABLE_REST_COL 4
#define DLG_MSG_TABLE_LIGHT_COL 5
#define DLG_MSG_TABLE_SOUND_COL 6
#define DLG_MSG_TABLE_SHOCK_COL 7
#define DLG_MSG_TABLE_NAME_COL 8

#define MSG_AFTER_INTERVAL 2000

#define OUTPUT_STRING_FORMAT "hh:mm:ss"

void DialogDeviceMsg::closeEvent(QCloseEvent *e)
{
    Q_UNUSED(e);
    gMainWindow->onDeviceMsgClose();
}

QString DialogDeviceMsg::currentEUI()
{
    QTableWidgetItem* item = ui->tableDevices->item( ui->tableDevices->currentRow(), DLG_MSG_TABLE_NAME_COL );
    if( !item) {
        return "";
    }
    return item->data(Qt::UserRole).toString();
}

LoraDevSim *DialogDeviceMsg::deviceByRow(int row)
{
    QTableWidgetItem* item = ui->tableDevices->item(row, DLG_MSG_TABLE_NAME_COL);
    return mDevManager->device( item->data(Qt::UserRole).toString() );

}


QIcon DialogDeviceMsg::loadIcon(const QString &iconName)
{
    return QIcon(QPixmap(QString("://%1.svg").arg(iconName)));
}


DialogDeviceMsg::DialogDeviceMsg(DevManager *devManager, QWidget *parent)
    : QDialog(parent), mDevManager(devManager)
    , ui(new Ui::DialogDeviceMsg)
{
    ui->setupUi(this);

    mIconBle = loadIcon("bluetooth-signal");
    mIconPos = loadIcon("pos");
    mIconTrack = loadIcon("track");
    mIconIdle = loadIcon("peace");
    mIconRest = loadIcon("zzz");
    mIconLightOn = loadIcon("icon-light-on");
    mIconLightOff = loadIcon("icon-light-off");;
    mIconSoundOn = loadIcon("icon-sound-on");
    mIconSoundOff = loadIcon("icon-sound-off");;
    mIconShockOn = loadIcon("icon-shock-on");
    mIconShockOff = loadIcon("icon-shock-off");

    QStringList ls = {"S", "L", "E", "Name" };
    ui->tableDevices->setHorizontalHeaderLabels(ls);
}

DialogDeviceMsg::~DialogDeviceMsg()
{
    delete ui;
}

void DialogDeviceMsg::clearConnections()
{
    for(auto key: mDevsMap.keys()) {
        disconnect(mDevsMap[key].mConn);
    }

    mDevsMap.clear();

    ui->tableDevices->clear();
}


void DialogDeviceMsg::updateDevices()
{
    clearConnections();

    // performs deep copy
    QList<LoraDevSim*> devices = mDevManager->devices();

    // ui->tableDevices->clear();

    ui->tableDevices->setColumnCount(DLG_MSG_TABLE_COLS);
    ui->tableDevices->setRowCount(devices.count());

    auto createItemButton = [=](int row, int column,
                                const QIcon& icon,
                                const QString& eui,
                                Protocol::Collar::Event event,
                                const QString& tooltip) {
        // ui->tableDevices->setItem(row, column, new QTableWidgetItem(mIconSoundOff, ""));

        QPushButton* btn = new QPushButton(this);
        btn->setIcon(icon);
        ui->tableDevices->setCellWidget(row, column, btn);

        btn->setProperty("eui", eui);
        btn->setProperty("msg", (int)event);
        btn->setToolTip(tooltip);

        connect(btn, &QPushButton::clicked, this, &DialogDeviceMsg::onDeviceBtnClicked );
    };

    auto makeTooltip = []( QString str1, QString str2)  {
        return QString(str1).arg(str2);
    };


    int row = 0;
    for(LoraDevSim* dev : devices) {
        DevCon con;

        con.mDev = dev;


        if( dev->isCollar() ) {
            QString eui = dev->eui().toHex();
            createItemButton( row, DLG_MSG_TABLE_BLE_COL, mIconBle, eui, Protocol::Collar::Event::Ble, STR1("Bluetooth On (%1)", dev->name()) );
            createItemButton( row, DLG_MSG_TABLE_POS_COL, mIconPos, eui, Protocol::Collar::Event::Pos, STR1("Get Position (%1)", dev->name()) );
            createItemButton( row, DLG_MSG_TABLE_TRACK_COL, mIconTrack, eui, Protocol::Collar::Event::Track, STR1("Set Track Mode (%1)", dev->name()) );
            createItemButton( row, DLG_MSG_TABLE_IDLE_COL, mIconIdle, eui, Protocol::Collar::Event::Idle, STR1("Set Idle Mode (%1)", dev->name()) );
            createItemButton( row, DLG_MSG_TABLE_REST_COL, mIconRest, eui, Protocol::Collar::Event::Rest, STR1("Set Rest Mode (%1)", dev->name())  );
            createItemButton( row, DLG_MSG_TABLE_LIGHT_COL, mIconLightOff, eui, Protocol::Collar::Event::Light, STR1("Signal Light (%1)", dev->name())   );
            createItemButton( row, DLG_MSG_TABLE_SOUND_COL, mIconSoundOff, eui, Protocol::Collar::Event::Sound, STR1("Signal Sound (%1)", dev->name())  );
            createItemButton( row, DLG_MSG_TABLE_SHOCK_COL, mIconShockOff, eui, Protocol::Collar::Event::Shock, STR1("Signal Shock (%1)", dev->name())  );
        }

        QString eui = dev->eui().toHex();
        QTableWidgetItem* itemRow = new QTableWidgetItem(dev->name());
        itemRow->setToolTip(QString("0x%1 0x%2 %3").arg(dev->addr().toHex()).arg(eui).arg(dev->lastSeenElapsed()));
        itemRow->setData(Qt::UserRole, eui);
        ui->tableDevices->setItem(row, DLG_MSG_TABLE_NAME_COL, itemRow);

        con.mRow = row++;
        con.mConn = connect( dev, &LoraDevSim::messageReceivedAndDecrypted, this, &DialogDeviceMsg::onDeviceMessage );
        mDevsMap[dev->addr()] = con;
    }

    ui->tableDevices->resizeColumnsToContents();

    QHeaderView * header = ui->tableDevices->horizontalHeader();

    header->setSectionResizeMode(DLG_MSG_TABLE_LIGHT_COL, QHeaderView::Fixed);
    header->setSectionResizeMode(DLG_MSG_TABLE_SOUND_COL, QHeaderView::Fixed);
    header->setSectionResizeMode(DLG_MSG_TABLE_SHOCK_COL, QHeaderView::Fixed);
    header->setSectionResizeMode(DLG_MSG_TABLE_NAME_COL, QHeaderView::Stretch);

    ui->tableDevices->setCurrentItem(ui->tableDevices->item(0, DLG_MSG_TABLE_NAME_COL));
}

QString DialogDeviceMsg::getSelectedDeviceEUI()
{
    int row = ui->tableDevices->currentRow();
    QTableWidgetItem* item = ui->tableDevices->item(row, DLG_MSG_TABLE_NAME_COL);
    return item->data(Qt::UserRole).toString();
}



void DialogDeviceMsg::onResponse(const QString &devEUI, const QJsonObject &jobjResponse)
{
    QJsonDocument Doc(jobjResponse);
    addOutput(QString("%1|%2").arg(devEUI).arg(Doc.toJson()));
}


bool DialogDeviceMsg::changeDeviceMsgIcon(int row, Protocol::Collar::Event event, bool isOn)
{
    int col;
    QIcon icon;

    switch (event) {

    case Protocol::Collar::Event::Light:
        icon = isOn ? mIconLightOn : mIconLightOff;
        col = DLG_MSG_TABLE_LIGHT_COL;
        break;

    case Protocol::Collar::Event::Sound:
        icon = isOn ? mIconSoundOn : mIconSoundOff;
        col = DLG_MSG_TABLE_SOUND_COL;
        break;

    case Protocol::Collar::Event::Shock:
        icon = isOn ? mIconShockOn : mIconShockOff;
        col = DLG_MSG_TABLE_SHOCK_COL;
        break;

    default:
        return false;
    }


    QPushButton* btn = qobject_cast<QPushButton*>(ui->tableDevices->cellWidget(row, col));
    btn->setIcon(icon);
    return true;
}


void DialogDeviceMsg::onDeviceMessageAfter(const QByteArray &addr, const QByteArray &msg)
{
    DevCon con = mDevsMap[addr];
    changeDeviceMsgIcon(con.mRow, (Protocol::Collar::Event) msg[0], false);
}

void DialogDeviceMsg::addOutput(const QString &txt)
{
    QString dateTimeStr = QDateTime::currentDateTime().toString(OUTPUT_STRING_FORMAT);
    ui->editResponse->appendPlainText(QString("[%1]%2").arg(dateTimeStr).arg(txt));
}


void DialogDeviceMsg::onDeviceMessage(const QByteArray &addr, const QByteArray &msg)
{
    DevCon con = mDevsMap[addr];
    changeDeviceMsgIcon(con.mRow, (Protocol::Collar::Event)msg[0], true);

    LoraDevSim* dev = mDevManager->findByAddress(addr);

    onLastSeen(dev);

    QString respStr = msg.toBase64();
    if( dev ) {
        addOutput(QString("Device %1 responded with %2").arg(dev->name()).arg(respStr));
    }else {
        addOutput(QString("Device with address %1 responded with %2").arg(addr).arg(respStr));
    }

    QTimer::singleShot(MSG_AFTER_INTERVAL, [=]() {
        onDeviceMessageAfter(addr, msg);
    });
}

bool DialogDeviceMsg::selectCollarByEUI(const QByteArray &eui)
{
    int rowsCount = ui->tableDevices->rowCount();
    for( auto row = 0; row < rowsCount; row ++) {
        LoraDevSim* dev = deviceByRow(row);
        if( eui == dev->eui() ) {
            ui->tableDevices->selectRow(row);
            return true;
        }
    }

    return false;
}

void DialogDeviceMsg::onLastSeen(LoraDevSim* dev)
{
    if( !mDevsMap.contains(dev->eui())) {
        return;
    }

    DevCon devCon = mDevsMap[dev->eui()];
    QTableWidgetItem* itemRow = ui->tableDevices->item(devCon.mRow, DLG_MSG_TABLE_NAME_COL);
    itemRow->setToolTip(QString("0x%1 0x%2 %3")
                            .arg(devCon.mDev->addr().toHex())
                            .arg(devCon.mDev->eui())
                            .arg(devCon.mDev->lastSeenInfo()));
}

void DialogDeviceMsg::onDeviceBtnClicked()
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn)
        return;

    QString eui = btn->property("eui").toString();
    uint8_t event = btn->property("msg").toUInt();
    QByteArray msg;
    msg.append(event);

    addOutput( QString("Mqtt sending event: %1 to %2").arg(event).arg(eui) );

    if(ui->radioRest->isChecked()) {
        mDevManager->sendMessageRest( eui, msg );
    }else {
        if( mDevManager->sendMessageMqtt( eui, msg ) ) {
            addOutput("Mqtt sent ok");
        }else {
            addOutput("** Mqtt sent failed. See console for more info!");
        }
    }
}



void DialogDeviceMsg::on_tableDevices_currentItemChanged(QTableWidgetItem *current, QTableWidgetItem *previous)
{
    Q_UNUSED(previous);

    if( !current ) {
        return;
    }

    LoraDevSim* dev = deviceByRow( current->row() );
    if( !dev ) {
        qCritical() << "DialogDeviceMsg::on_tableDevices_currentItemChanged: Device unavailable";
        return;
    }

    ui->groupCollar->setEnabled( dev->isCollar() );
}


void DialogDeviceMsg::on_btnSend_clicked()
{
    if( mDevManager->isReady() ) {
        mDevManager->sendMessageRest( currentEUI(), ui->editSend->text().toUtf8() );
        ui->editSend->clear();
    }else {
        addOutput("Devices are not ready!");
    }
}
