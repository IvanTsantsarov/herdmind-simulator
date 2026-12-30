#include <QToolTip>
#include <QFileDialog>
#include <QPainter>
#include <QSerialPortInfo>
#include <QFontDatabase>
#include <QTextDocument>
#include <QTextBlock>
#include <QListView>

#include "hardware/collar/button.h"
#include "hardware/collar/defines.h"
#include "hardware/collar/cli.h"
#include "tools.h"
#include "os.h"
#include "devmanager.h"
#include "collar/screen.h"
#include "collar/led.h"
#include "../animal.h"
#include "../mainwindow.h"
#include "dialogcollarsim.h"

#include "ui_dialogcollarsim.h"


#define DLGCOLLARSIM_REFRESH_TIMEOUT 200

#define DLGCOLLARSIM_SIGNAL_DURATION 3000
#define DLGCOLLARSIM_SIGL_ON QColor(255, 255, 200)
#define DLGCOLLARSIM_SIGL_OFF QColor(50, 50, 50)

#define DLGCOLLARSIM_MAX_COMMAND_STRINGS 10

#define DLGCOLLARSIM_BACKCOL_OK QColor(255, 255, 255)
#define DLGCOLLARSIM_BACKCOL_ERROR QColor(235, 192, 188)

const QRegularExpression DialogCollarSim::mRegexEuiHex =
    QRegularExpression(R"(^[0-9a-fA-F]{16})");
const QRegularExpression DialogCollarSim::mRegexKeyHex =
    QRegularExpression(R"(^[0-9a-fA-F]{32})");
const QRegularExpression DialogCollarSim::mRegexAddrHex =
    QRegularExpression(R"(^[0-9a-fA-F]{8})");


uint32_t DialogCollarSim::mBaudrates[] =  {
    115200, 57600, 38400, 19200, 9600
};

void DialogCollarSim::createMirror(const QString& animalName, bool isMale,
                                   const QString& euiHex,
                                   const QString& akeyHex,
                                   const QString& nkeyHex,
                                   const QString& addrHex,
                                   const QString& addrBT )
{
    deleteMirror();
    if( !gMainWindow->isSimulation() ) {
        mMirror = new Collar(animalName, isMale,
                             QByteArray::fromHex( euiHex.toLatin1()),
                             QByteArray::fromHex( akeyHex.toLatin1()),
                             QByteArray::fromHex( nkeyHex.toLatin1()),
                            addrHex.toLatin1(),
                            addrBT.toLatin1());
    }
}

void DialogCollarSim::deleteMirror()
{
    if( mMirror ) {
        delete mMirror;
        mMirror = nullptr;
    }
}

void DialogCollarSim::setLightsColor(const QColor &col)
{
    SimTools::setWidgetBackColor( ui->btnLed0, col);
    SimTools::setWidgetBackColor( ui->btnLed1, col);
    SimTools::setWidgetBackColor( ui->btnLed2, col);
    SimTools::setWidgetBackColor( ui->btnLed3, col);
    SimTools::setWidgetBackColor( ui->btnLed4, col);
    SimTools::setWidgetBackColor( ui->btnLed5, col);
    SimTools::setWidgetBackColor( ui->btnLed6, col);
    SimTools::setWidgetBackColor( ui->btnLed7, col);
}

void DialogCollarSim::closeEvent(QCloseEvent *e)
{
    (void)e;
    gMainWindow->onDlgCollarClose();
}


DialogCollarSim::DialogCollarSim(QSettings& env, DevManager* dm, QWidget *parent)
    : QDialog(parent), mDM(dm), mEnv(env),
    ui(new Ui::DialogCollarSim)
{
    ui->setupUi(this);

    mImageDisconnected = QImage("://disconnected.png");

    mIconMale = QIcon("://male.svg");
    mIconFemale = QIcon("://female.svg");
    mIconMaleCollar = QIcon("://male_new.svg");
    mIconFemaleCollar = QIcon("://female_new.svg");

    mIconSoundOn = QIcon("://icon-sound-on.svg");
    mIconSoundOff = QIcon("://icon-sound-off.svg");
    ui->btnBuzzer->setIcon(mIconSoundOff);

    mIconShockOn = QIcon("://icon-shock-on.svg");
    mIconShockOff = QIcon("://icon-shock-off.svg");
    ui->btnShock->setIcon(mIconShockOff);

    ui->widgetScreen->configImage(SCREEN_CX, SCREEN_CY, SCREEN_COL_DARK);

    setLightsColor(Qt::black);
    SimTools::setWidgetBackColor( ui->btnLedMain, Qt::black);

    // In simulation mode SerialPort is not used
    ui->groupConnection->setVisible(!gMainWindow->isSimulation());

    if( !gMainWindow->isSimulation() ) {
        int baudratesCount = sizeof(mBaudrates)/sizeof(uint32_t);
        for( auto i = 0; i < baudratesCount; i ++) {
            ui->comboBaudrate->addItem(QString("%1").arg(mBaudrates[i]));
        }

        connect(&mPort, &QSerialPort::errorOccurred, this, &DialogCollarSim::on_serialPortError);
        connect(mDM, &DevManager::deviceActivated, this, &DialogCollarSim::on_deviceActivated );
        connect(&mTimerRefresh, &QTimer::timeout, this, &DialogCollarSim::on_refresh );

        mTimerRefresh.start(DLGCOLLARSIM_REFRESH_TIMEOUT);

        connect(&mClientBT, &BleClient::connected, this, &DialogCollarSim::on_bleConnected );
        connect(&mClientBT, &BleClient::disconnected, this, &DialogCollarSim::on_bleDisconnected );
        connect(&mClientBT, &BleClient::errorOccurred, this, &DialogCollarSim::on_bleError );
    }

    // Hide for now LEDs
    // ui->groupLEDs->setVisible(false);

    ui->widgetScreen->image() = mImageDisconnected;

    ui->btnGenEui->setVisible(false);

    // ui->editOutput->createStandardContextMenu()
    ui->widgetBluetooth->setVisible(false);

    QPalette p = ui->editOutput->palette();

    p.setColor(QPalette::Base, Qt::black); // BG
    p.setColor(QPalette::Text, Qt::lightGray); // text
    ui->editOutput->setPalette(p);
    ui->editOutput->setTextBackgroundColor(Qt::black);


    QFont fnt = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    ui->editOutput->setFont( fnt );

    connect(&mScannerBT, &BluetoothScanner::newEvent, this, &DialogCollarSim::onBluetoothEvent);

    mIconsBT.setup("bluetooth-signal", 4);

    on_tabWidgetConn_currentChanged(ui->tabWidgetConn->currentIndex());

    ui->checkDeepSleepEnabled->setChecked(mEnv.value("CollarSim/DeepSleep").toBool());
    ui->checkTestModeEnabled->setChecked(mEnv.value("CollarSim/TestMode").toBool());
}


QString DialogCollarSim::cmdTM()
{
    return QString("tm %1").arg(QDateTime::currentDateTime().toSecsSinceEpoch());
}



void DialogCollarSim::loadAnimals(QList<Animal *> animals)
{
    mIsLoadingAnimals = true;

    mAnimal = nullptr;
    ui->comboAnimals->clear();
    for(Animal* a:animals) {
        ui->comboAnimals->addItem(a->isMale() ?
                                      (a->hasCollar() ? mIconMaleCollar : mIconMale) :
                                      (a->hasCollar() ? mIconFemaleCollar : mIconFemale),
                                    QString("%1%2").arg(a->name()).arg(a->hasCollar() && a->collar()->isActivated() ? "*" : ""),
                                    QVariant::fromValue(a));
    }

    mIsLoadingAnimals = false;

    if( mPrevAnimal.isEmpty() ) {
        ui->comboAnimals->setCurrentIndex(0);
    }else {
        int index = ui->comboAnimals->findText(mPrevAnimal);
        ui->comboAnimals->setCurrentIndex(index >= 0 ? index : 0);
    }
}

DialogCollarSim::~DialogCollarSim()
{
    mEnv.setValue("CollarSim/DeepSleep", ui->checkDeepSleepEnabled->isChecked());
    mEnv.setValue("CollarSim/TestMode", ui->checkTestModeEnabled->isChecked());
    deleteMirror();
    delete ui;
}

void DialogCollarSim::grabScreen()
{
    QImage& img = ui->widgetScreen->image();
    ScreenLib* lib = nullptr;
    QColor col;

    if( !gMainWindow->isSimulation() ) {
        if( mMirror ) {
            lib = &mMirror->screen()->lib();
            col = mMirror->screen()->isSleeping() ? SCREEN_COL_MIRROR_SLEEPING : SCREEN_COL_MIRROR;
        }
    }else {
        if( !mIsLoadingAnimals && mAnimal && mAnimal->hasCollar() ) {
            lib = &mAnimal->collar()->screen()->lib();
            col = mAnimal->collar()->screen()->isSleeping() ? SCREEN_COL_SLEEPING :  SCREEN_COL_LIGHT;
        }
    }

    if( !lib) {
        img = mImageDisconnected;
    }else {
        uint8_t* src = lib->mBuffer;

        for( auto y = 0; y < SCREEN_CY; y++) {
            for( auto x = 0; x < SCREEN_CX; x++) {
                img.setPixelColor(x, y, src[y*SCREEN_CX + x] ? col : SCREEN_COL_DARK);
            }
        }
    }

    ui->widgetScreen->update();
}



void DialogCollarSim::sendScreen(const Animal *from)
{
    if( !mAnimal) {
        return;
    }
    if( mAnimal != from ) {
        return;
    }

    grabScreen();
}

void DialogCollarSim::update()
{
    if( !gMainWindow->isSimulation()) {
        processSerialInput();
        grabScreen();
        return;
    }else
    {
        if( !mAnimal) {
            return;
        }

        // Simulation
        const bool isOn = mAnimal->collar()->led()->isOn();
        if( isOn != mIsLedOn ) {
            mIsLedOn = isOn;
            SimTools::setWidgetBackColor( ui->btnLedMain, isOn ? Qt::white : Qt::black);
        }

        QByteArray out = mAnimal->collar()->readFromSerial();
        if( out.length() ) {
            addOutput(QString::fromLatin1(out), RESPONCE_COLOR_RESPONCE);
        }
    }
}


void DialogCollarSim::on_comboAnimals_currentIndexChanged(int index)
{
    if( mIsLoadingAnimals) {
        return;
    }

    ui->btnStore->setEnabled(index >= 0);

    mAnimal = nullptr;
    if( index < 0 ) {
        return;
    }

    mAnimal = ui->comboAnimals->currentData().value<Animal*>();
    grabScreen();
}


void ScreenWidget::paintEvent(QPaintEvent *event)
{
    (void) event;
    // Q_OBJECT // Optional macro check depending on your build setup
    QPainter painter(this);

    // CRITICAL: Disable smooth scaling to get sharp, nearest-neighbor pixel rendering
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter.setRenderHint(QPainter::Antialiasing, false);
    QImage scaledImg = mImage.scaled(rect().size(), Qt::IgnoreAspectRatio, Qt::FastTransformation);

    // Draw the image filling the entire widget canvas rect
    painter.drawImage(0, 0, scaledImg);
}

void DialogCollarSim::on_btnMain_pressed()
{
    if( mMirror ) {
        mMirror->onMainBtn();
        return;
    }

    if( mAnimal) {
        mAnimal->collar()->onMainBtn();
        return;
    }
}

void DialogCollarSim::on_editSerialCmd_textChanged(const QString &arg1)
{
    ui->btnSend->setEnabled(arg1.length());
}

void DialogCollarSim::on_btnSend_clicked()
{
    sendToSerial();
}


void DialogCollarSim::on_editSerialCmd_returnPressed()
{
    sendToSerial();
}


void DialogCollarSim::addOutput(const QString &txt, const QColor &c)
{
    if( txt.startsWith("Error") ) {
        ui->editOutput->setTextColor(RESPONCE_COLOR_ERROR);
    } else {
        ui->editOutput->setTextColor(c);
    }

    ui->editOutput->append(txt);
}

void DialogCollarSim::on_btnGenAKey_clicked()
{
    QByteArray ba = SimTools::genHex(LORA_KEY_LEN);
    ui->editAKey->setText(ba.toUpper());
}


void DialogCollarSim::on_btnGenNKey_clicked()
{
    QByteArray ba = SimTools::genHex(LORA_KEY_LEN);
    ui->editNKey->setText(ba.toUpper());
}

void DialogCollarSim::on_btnGenEui_clicked()
{
    QByteArray ba = SimTools::genHex(LORA_EUI_LEN);
    ui->editEui->setText(ba.toUpper());
}


void DialogCollarSim::on_btnClear_clicked()
{
    ui->editOutput->clear();
}

void DialogCollarSim::on_btnReset_clicked()
{
    sendToSerial("reboot");
}

void DialogCollarSim::on_btnCopyEui_clicked()
{
    SimTools::clipboardCopy(ui->editEui->text());
    QToolTip::showText( QCursor::pos(), "EUI copied!");
}


void DialogCollarSim::on_btnCopyAKey_clicked()
{
    SimTools::clipboardCopy(ui->editAKey->text());
    QToolTip::showText( QCursor::pos(), "AppKey copied!");
}


void DialogCollarSim::on_btnCopyNKey_clicked()
{
    SimTools::clipboardCopy(ui->editNKey->text());
    QToolTip::showText( QCursor::pos(), "NwkKey copied!");
}

void DialogCollarSim::on_btnCopyAddr_clicked()
{
    SimTools::clipboardCopy(ui->editAddr->text());
    QToolTip::showText( QCursor::pos(), "Address copied!");
}


void DialogCollarSim::setBackgroundError(QLineEdit *edit, bool isError)
{
    QPalette p = edit->palette();
    p.setColor(QPalette::Base, isError ? DLGCOLLARSIM_BACKCOL_ERROR : DLGCOLLARSIM_BACKCOL_OK); // BG
    edit->setPalette(p);
}

bool DialogCollarSim::isFlashDataValid()
{
    return  mRegexEuiHex.match(ui->editEui->text()).hasMatch() &&
            mRegexKeyHex.match(ui->editAKey->text()).hasMatch() &&
            mRegexKeyHex.match(ui->editNKey->text()).hasMatch() &&
            mRegexAddrHex.match(ui->editAddr->text()).hasMatch();
}


void DialogCollarSim::on_editEui_textChanged(const QString &newEui)
{
    ui->btnReload->setEnabled(true);
    DialogCollarSim::setBackgroundError(ui->editEui, !mRegexEuiHex.match(newEui).hasMatch());
}


void DialogCollarSim::on_editAKey_textChanged(const QString &newKey)
{
    ui->btnReload->setEnabled(true);
    DialogCollarSim::setBackgroundError(ui->editAKey, !mRegexKeyHex.match(newKey).hasMatch());
}


void DialogCollarSim::on_editNKey_textChanged(const QString &newKey)
{
    ui->btnReload->setEnabled(true);
    DialogCollarSim::setBackgroundError(ui->editNKey, !mRegexKeyHex.match(newKey).hasMatch());
}

void DialogCollarSim::on_editAddr_textChanged(const QString &newAddr)
{
    ui->btnReload->setEnabled(true);
    DialogCollarSim::setBackgroundError(ui->editAddr, !mRegexAddrHex.match(newAddr).hasMatch());
}



void DialogCollarSim::on_btnReload_clicked()
{
    sendToSerial("info", true);
}


void DialogCollarSim::on_btnStore_clicked()
{
    if( !mMirror ) {
        gMainWindow->errorMsgBox("Not connected to collar with a serial.");
        return;
    }

    if( !mAnimal) {
        QString txt( QString("No animal selected.%1").arg( ui->comboAnimals->count() ? "Pick one from the combo" : "Load from the main window.") );
        gMainWindow->errorMsgBox(txt);
        return;
    }

    if( !isFlashDataValid() ) {
        gMainWindow->errorMsgBox("Flash data not valid. Correct red fields");
        return;
    }

    Animal * removeCollarAnimal = nullptr;

    // Check for other animals collars
    for( int i = 0; i < ui->comboAnimals->count(); i ++) {
        Animal* a = ui->comboAnimals->itemData(i).value<Animal*>();
        if( !a->hasCollar() ) {
            continue;
        }

        if( a->collar()->eui() == mMirror->eui()) {
            if( !gMainWindow->question( QString("Animal %1 has the same collar. We need to remove it, ok?").arg(a->name())) ) {
                return;
            }else {
                removeCollarAnimal = a;
                break;
            }

        }
    }

    if( !gMainWindow->question( QString("Are you sure you wanna %1 animal %2?")
            .arg(mAnimal->hasCollar() ? "to replace current collar of" : "apply this collar to the")
            .arg(mAnimal->name())) ) {
        return;
    }

    if( removeCollarAnimal ) {
        if( !removeCollarAnimal->removeCollar() ) {
            gMainWindow->errorMsgBox( QString("Animal %1 collar removal error").arg(removeCollarAnimal->name()) );
            return;
        }
    }

    // Update mirror collar
    mMirror->setAnimalName(mAnimal->name());
    mMirror->setIsMale(mAnimal->isMale());
    mMirror->setKeysHex( ui->editEui->text(), ui->editAddr->text(), ui->editAKey->text(), ui->editNKey->text());
    mMirror->setAddrStrBT(ui->editAddrBT->text());
    if( ui->checkAddr->isChecked() ) {
        QByteArray addr = ui->editAddr->text().toLatin1();
        mMirror->setAddrHex(addr.data());
    }
    mAnimal->putCollar(mMirror);
    mPrevAnimal = mAnimal->name();

    // This will gonna call void DialogCollarSim::loadAnimals(QList<Animal *> animals)
    // and fill the list again, also activate device and flash it
    mIsRequestToFlash = true;
    if( !gMainWindow->storeHerd() ) {
        gMainWindow->errorMsgBox("Error storing herd!");
    };
}

void DialogCollarSim::on_deviceActivated(LoraDevSim *dev)
{
    if( mIsRequestToFlash && mMirror && (dev->eui() == mMirror->eui())) {

        QString addr = dev->addr().toHex();

        ui->editAddr->setText( addr );
        ui->editAnimalName->setText( mMirror->animalName() );
        mMirror->setAddrHex(addr.toLatin1());
/*
        if( ui->checkFlashEui->isChecked() ) {
            sendToSerial(QString("eui %1").arg(ui->editEui->text()));
        }
*/
        sendToSerial(QString("name %1").arg(mMirror->animalName()) );
        sendToSerial(QString("sex %1").arg(mMirror->isMale() ? "m" : "f"));
        sendToSerial(QString("akey %1").arg(ui->editAKey->text()));
        sendToSerial(QString("nkey %1").arg(ui->editNKey->text()));
        sendToSerial(QString("addr %1").arg(addr));
        sendToSerial(DialogCollarSim::cmdTM());

        sendToSerial("flash");

        QString str = QString("Collar of %1 (%2) activated! Address: %3")
                          .arg(mMirror->animalName())
                          .arg(mMirror->euiHex())
                          .arg(addr);

        QToolTip::showText( QCursor::pos(), str, this);

        mIsRequestToFlash = false;
    }
}




void DialogCollarSim::on_checkAddr_stateChanged(int state)
{
    ui->editAddr->setEnabled(state);
}

void DialogCollarSim::on_checkFPort_stateChanged(int state)
{
    ui->editFPort->setEnabled(state);
}

void DialogCollarSim::signalL()
{
    setLightsColor(DLGCOLLARSIM_SIGL_ON);
    QTimer::singleShot(DLGCOLLARSIM_SIGNAL_DURATION, this, &DialogCollarSim::on_timerStopSignalL);
}

void DialogCollarSim::signalS()
{
    ui->btnBuzzer->setIcon(mIconSoundOn);
    QTimer::singleShot(DLGCOLLARSIM_SIGNAL_DURATION, this, &DialogCollarSim::on_timerStopSignalS);
}

void DialogCollarSim::signalE()
{
    ui->btnShock->setIcon(mIconShockOn);
    QTimer::singleShot(DLGCOLLARSIM_SIGNAL_DURATION, this, &DialogCollarSim::on_timerStopSignalE);
}


void DialogCollarSim::on_timerStopSignalL()
{
    setLightsColor(DLGCOLLARSIM_SIGL_OFF);

}

void DialogCollarSim::on_timerStopSignalS()
{
    ui->btnBuzzer->setIcon(mIconSoundOff);
}

void DialogCollarSim::on_timerStopSignalE()
{
    ui->btnShock->setIcon(mIconShockOff);
}


void DialogCollarSim::on_checkFull_toggled(bool checked)
{
    ui->checkDbg->setEnabled(!checked);
    ui->checkStats->setEnabled(!checked);
    ui->checkRsp->setEnabled(!checked);
}

void DialogCollarSim::on_btnSetDateTime_clicked()
{
    // send a request for time sync
    sendToSerial( "rtm", true);
}



void DialogCollarSim::on_btnBuildSettings_clicked()
{
    QString oldPath = mEnv.value("Path/Src").toString();
    QString newPath = QFileDialog::getExistingDirectory(this, "Select path to the project...", oldPath);
    if( !newPath.isEmpty() ) {
        mEnv.setValue("Path/Src", newPath);
        qInfo() << "Path to source selected:" << newPath;
    }
}

QString DialogCollarSim::pathToProject()
{
    return mEnv.value("Path/Src").toString();
}

int DialogCollarSim::outputLinesCount()
{
    return ui->editOutput->document()->blockCount();
}

void DialogCollarSim::on_btnBuild_clicked()
{
    ui->comboErrors->clear();

    QStringList args = {
         "compile",
         "--verbose",
         "--log-level",
        ui->comboBuildVerbose->currentText(),
         "--fqbn", "Heltec-esp32:esp32:heltec_wifi_lora_32_V4",
        "--board-options", "CDCOnBoot=cdc",
        QString( "%1/hardware/collar").arg(pathToProject())
    };

    ProcessShell* process = gOS.runShellCmd("Arduino Build", "arduino-cli", args);

    connect(process, &ProcessShell::onStarted, this, [this]() {
        mState = Building;
        gMainWindow->playSoundRes("building");
        ui->btnBuild->setEnabled(false);
        ui->btnFlash->setEnabled(false);
    });

    connect(process, &ProcessShell::onStdOut, this, [this](const QString& text) {
        SimTools::textEditAnsi(ui->editOutput, text);
    });

    connect(process, &ProcessShell::onStdErr, this, [this](const QString& text) {
        ui->comboErrors->addItem(text, outputLinesCount() );
        addOutput(text, RESPONCE_COLOR_ERROR);
        gMainWindow->playSoundRes("error");
    });

    connect(process, &ProcessShell::onFinished, this, [this](bool isError) {
        mState = None;
        if( isError ) {
            gMainWindow->playSoundRes("error");
        }else {
            gMainWindow->playSoundRes("shine");
            addOutput("Build finished!", RESPONCE_COLOR_SUCESS);
        }

        ui->btnBuild->setEnabled(true);
        ui->btnFlash->setEnabled(true);
    });

}

void DialogCollarSim::on_btnFlash_clicked()
{
    ui->comboErrors->clear();

    // dissconnect usb port first
    if( mPort.isOpen() || ui->checkConnectUSB->isChecked() || ui->checkConnectAutoUSB->isChecked() ) {
        mPort.close();
        ui->checkConnectUSB->setChecked(false);
        ui->checkConnectAutoUSB->setChecked(false);
    }

    QStringList args = {
        "upload",
        "-p",
        ui->comboPorts->currentData().toString(),
        "--fqbn", "Heltec-esp32:esp32:heltec_wifi_lora_32_V4",
        "--board-options", "CDCOnBoot=cdc",
        QString("%1/hardware/collar").arg(pathToProject())
    };

    ProcessShell* process = gOS.runShellCmd("Arduino Flash", "arduino-cli", args);
    ui->progressOutput->setValue(0);


    connect(process, &ProcessShell::onStarted, this, [this]() {
        mState = Flashing;
        gMainWindow->playSoundRes("flash");
        ui->btnFlash->setEnabled(false);
        ui->btnBuild->setEnabled(false);
    });

    connect(process, &ProcessShell::onStdOut, this, [this](const QString& text) {
        if( text.startsWith("\rWriting at") ) {
            int idx = text.indexOf(']') + 1;
            QString str = text.mid( idx, text.indexOf('%') - idx ).trimmed();
            ui->progressOutput->setValue(str.toFloat());
        }else {
            addOutput(text, RESPONCE_COLOR_NORMAL);
        }

        // SimTools::textEditAnsi(ui->editOutput, text);
    });

    connect(process, &ProcessShell::onStdErr, this, [this](const QString& text) {
        ui->comboErrors->addItem(text, outputLinesCount());
        addOutput(text, RESPONCE_COLOR_ERROR);
        gMainWindow->playSoundRes("error");
    });

    connect(process, &ProcessShell::onFinished, this, [this](bool isError) {
        mState = None;
        if( isError ) {
            gMainWindow->playSoundRes("error");
            qCritical() << "Flashing error!";
        }else {
            gMainWindow->playSoundRes("zip");
            addOutput("Flash finished!", RESPONCE_COLOR_SUCESS);
        }

        ui->btnBuild->setEnabled(true);
        ui->btnFlash->setEnabled(true);
    });

}


void DialogCollarSim::on_comboErrors_activated(int index)
{
    SimTools::textEditJump(ui->editOutput, ui->comboErrors->currentData().toInt());
}



void DialogCollarSim::on_comboDevicesBT_currentIndexChanged(int index)
{
    ui->checkConnectBT->setEnabled(index >= 0);
}


void DialogCollarSim::on_refresh()
{
    if( mScannerBT.isActive() ) {
        ui->checkScanBT->setIcon(mIconsBT.update());
    }

    /////////////////////////////
    // Refresh ports
    bool isDifferentList = false;
    QStringList portNames;
    QStringList portPaths;
    // Fill with all ports
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for( QSerialPortInfo& info:ports ) {

        // Step A: Ignore ports that lack basic USB hardware IDs (this kills ttyS* right away)
        if (!info.hasProductIdentifier() || !info.hasVendorIdentifier()) {
            continue;
        }

        if( !isDifferentList && (ui->comboPorts->findText(info.portName()) < 0) ) {
            isDifferentList = true;
        }

        portNames.append(info.portName());
        portPaths.append(info.systemLocation());
    }

    if( !isDifferentList) {
        for( auto i = 0; i < ui->comboPorts->count(); i ++ )
        {
            if( portNames.indexOf(ui->comboPorts->itemText(i)) < 0 ) {
                isDifferentList = true;
                break;
            }
        }
    }

    if( isDifferentList ) {
        ui->checkConnectUSB->setStyleSheet(
            "QCheckBox { border: 2px solid transparent; padding: 2px; }"
            "QCheckBox:checked { border: 2px solid red; }"
            "QCheckBox:unchecked { border: 2px solid red; }"
            );

        ui->comboPorts->clear();
        for( auto i = 0; i < portNames.length(); i ++ ) {
            ui->comboPorts->addItem(portNames[i], portPaths[i]);
        }
    }

    if( !portNames.count() ) {
        ui->comboPorts->setPlaceholderText("<no ports>");
        ui->checkConnectUSB->setEnabled(false);
        ui->checkConnectUSB->setStyleSheet("");
    }else {

        ui->comboPorts->setCurrentIndex(0);
        ui->checkConnectUSB->setEnabled(true);

        // If automatic connect is checked, try to connect
        if( ui->checkConnectAutoUSB->isChecked() && !ui->checkConnectUSB->isChecked()) {
            ui->checkConnectUSB->setChecked(true);
        }
    }
}

void DialogCollarSim::on_checkAddrBT_toggled(bool checked)
{
    ui->editAddrBT->setReadOnly(!checked);
    ui->btnGenAddrBT->setEnabled(checked);
}


void DialogCollarSim::on_btnCopyAddrBT_clicked()
{
    SimTools::clipboardCopy(ui->editAddrBT->text());
    QToolTip::showText( QCursor::pos(), "BT address copied!");
}


void DialogCollarSim::on_btnGenAddrBT_clicked()
{
    QByteArray ba = SimTools::genHex(BLE_ADDR_LEN, ':');
    ui->editAddrBT->setText(ba.toUpper());
}


void DialogCollarSim::on_checkDeepSleepEnabled_toggled(bool checked)
{
    sendToSerial( checked? "sleep 1": "sleep 0" );
}

void DialogCollarSim::on_checkTestModeEnabled_toggled(bool checked)
{
    sendToSerial( checked? "test 1": "test 0" );
}


void DialogCollarSim::on_checkCollarsBT_toggled(bool checked)
{
    QListView *view = qobject_cast<QListView *>(ui->comboDevicesBT->view());
    for( auto i = 0; i < ui->comboDevicesBT->count(); i ++) {
        QString id = ui->comboDevicesBT->itemData(i, Qt::UserRole + 1).toString();

        if( !checked ) {
            view->setRowHidden(i, false);
        }else {
            view->setRowHidden(i, nullptr == mDM->findByAddressBT(id) );
        }
    }
}


void DialogCollarSim::on_tabWidgetConn_currentChanged(int index)
{
    QString image, dst;
    switch(index) {
    case 0: image = "usb"; dst = "USB"; break;
    case 1: image = "bluetooth"; dst = "Bluetooth"; break;
    }

    ui->editOutput->setStyleSheet( QString("background-color: black; border-image: url(:/%1.svg);").arg(image));
    ui->btnSend->setToolTip( QString("Set command to %1").arg(dst) );
}



