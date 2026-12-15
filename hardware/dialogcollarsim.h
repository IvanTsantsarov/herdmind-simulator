#ifndef DIALOGCOLLARSIM_H
#define DIALOGCOLLARSIM_H

#include <QTimer>
#include <QImage>
#include <QDialog>
#include <QSettings>
#include <QSerialPort>
#include <QBluetoothDeviceInfo>

#include "bluetooth.h"
#include "animatedicons.h"

class Animal;
class Collar;
class QSerialPort;
class DevManager;
class LoraDevSim;
class QLineEdit;

#define RESPONCE_COLOR_NORMAL QColor(180, 180, 80)
#define RESPONCE_COLOR_ERROR QColor(250, 0, 0)
#define RESPONCE_COLOR_WARNING QColor(250, 250, 0)
#define RESPONCE_COLOR_SUCESS QColor(0, 0, 250)
#define RESPONCE_COLOR_COMMAND QColor(228, 164, 228)
#define RESPONCE_COLOR_RESPONCE QColor(210, 99, 200)
#define RESPONCE_COLOR_RESPONCE_ERROR QColor(220, 50, 50)
#define RESPONCE_COLOR_INFO QColor(100, 100, 100)
#define RESPONCE_COLOR_STATS QColor(110, 184, 99)
#define RESPONCE_COLOR_DBG QColor(100, 120, 120)
#define RESPONCE_COLOR_CMD QColor(50, 150, 180)
#define RESPONCE_COLOR_DIAG QColor(220, 80, 40)
#define RESPONCE_COLOR_HELP QColor(220, 160, 70)



namespace Ui {
class DialogCollarSim;
}

class ScreenWidget : public QWidget {
     QImage mImage;
protected:
     void paintEvent(QPaintEvent *event) override;
public:
     explicit ScreenWidget(QWidget *parent = nullptr) : QWidget(parent) { }
     void configImage(int cx, int cy, QColor c) {
        mImage = QImage(cx, cy, QImage::Format_RGB888);
        mImage.fill(c);
        update();
     }
     inline QImage& image(){ return mImage; }
};

class DialogCollarSim : public QDialog
{
    Q_OBJECT

    DevManager* mDM = nullptr;
    bool mIsLoadingAnimals = false;
    QList<Animal*> mAnimals;
    Animal* mAnimal = nullptr;
    QString mPrevAnimal;
    QSerialPort mPort;
    QTimer mTimerRefresh;
    QSettings& mEnv;
    QIcon mIconMale, mIconFemale, mIconMaleCollar, mIconFemaleCollar;
    QIcon mIconSoundOff, mIconSoundOn, mIconShockOff, mIconShockOn;
    AnimatedIcons mIconsBT;
    int mBtIconIndex  = 0;
    BluetoothScanner mScannerBT;
    BleClient mClientBT;

    Collar* mMirror = nullptr;
    void createMirror(const QString &animalName,
                      bool isMale,
                      const QString &euiHex,
                      const QString &akeyHex,
                      const QString &nkeyHex,
                      const QString &addrHex,
                      const QString &addrBT);
    void deleteMirror();

    void setLightsColor(const QColor& col);

    void closeEvent(QCloseEvent *e);

    void grabScreen();

    bool mIsLedOn = false;

    bool mIsOpeningPort = false;
    void sendToSerial(const QString &msg = QString(), bool isRequest = false);

    static uint32_t mBaudrates[];

    void addOutput(const QString& txt, const QColor& c = RESPONCE_COLOR_NORMAL);
    QMap<QString, int> mRequests;

    QStringList mCmds;

    void processSerialInput();

    QImage mImageDisconnected;


    static const QRegularExpression mRegexEuiHex;
    static const QRegularExpression mRegexKeyHex;
    static const QRegularExpression mRegexAddrHex;

    static void setBackgroundError(QLineEdit* edit, bool isError);

    bool isFlashDataValid();

    // flash only on request, not on each mirror device activation
    bool mIsRequestToFlash = false;


    static QString cmdTM();
    QString pathToProject();

    int outputLinesCount();

    enum State {
        None = 0,
        Building,
        Flashing
    };

    State mState = None;

public:
    explicit DialogCollarSim(QSettings &env, DevManager *dm, QWidget *parent = nullptr);
    void loadAnimals(QList<Animal*> animals);
    ~DialogCollarSim();
    void sendScreen(const Animal *from);

    void update();

    void signalL();
    void signalS();
    void signalE();

private slots:
    void on_comboAnimals_currentIndexChanged(int index);

    void on_btnMain_pressed();

    void on_editSerialCmd_returnPressed();

    void on_editSerialCmd_textChanged(const QString &arg1);

    void on_btnSend_clicked();

    void on_checkConnectUSB_toggled(bool checked);

    void on_btnGenAKey_clicked();

    void on_btnGenNKey_clicked();

    void on_btnFlash_clicked();

    void on_serialPortError(QSerialPort::SerialPortError err);

    void on_btnGenEui_clicked();

    void on_btnClear_clicked();

    void on_btnReset_clicked();

    void on_btnCopyEui_clicked();

    void on_btnCopyAKey_clicked();

    void on_btnCopyNKey_clicked();

    void on_editEui_textChanged(const QString &newEui);

    void on_editAKey_textChanged(const QString &newKey);

    void on_editNKey_textChanged(const QString &newKey);

    void on_editAddr_textChanged(const QString &newAddr);

    void on_btnReload_clicked();

    void on_btnStore_clicked();

    void on_deviceActivated(LoraDevSim* dev);

    void on_btnCopyAddr_clicked();

    void on_checkAddr_stateChanged(int state);

    void on_checkFPort_stateChanged(int state);

    void on_timerStopSignalL();
    void on_timerStopSignalS();
    void on_timerStopSignalE();

    void on_checkFull_toggled(bool checked);

    void on_btnSetDateTime_clicked();

    void on_refresh();

    void on_checkScanBT_toggled(bool checked);

    void on_checkConnectBT_toggled(bool checked);

    void onBluetoothEvent(BluetoothScanner::Event e, const QString& desc);

    void on_btnBuild_clicked();

    void on_btnBuildSettings_clicked();

    void on_comboErrors_activated(int index);

    void on_bleConnected();
    void on_bleDisconnected();
    void on_bleError(const QString& errMsg);

    void on_comboDevicesBT_currentIndexChanged(int index);

    void on_checkAddrBT_toggled(bool checked);

    void on_btnCopyAddrBT_clicked();

    void on_btnGenAddrBT_clicked();

    void on_checkDeepSleepEnabled_toggled(bool checked);

    void on_checkCollarsBT_toggled(bool checked);

    void on_tabWidgetConn_currentChanged(int index);

    void on_checkTestModeEnabled_toggled(bool checked);

private:
    Ui::DialogCollarSim *ui;
};

#endif // DIALOGCOLLARSIM_H
