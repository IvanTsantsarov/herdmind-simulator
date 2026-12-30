#ifndef COLLAR_H
#define COLLAR_H

#include <cmath>
#include <cstdint>

#include "../arduino.h"
#include "../defines.h"
#include "defines.h"
#include "../protocol.h"
#include "geometry.h"
#include "cli.h"



// deep sleep interval when tracking
#define COLLAR_SLEEP_INTERVAL_TRACK (5*SEC_MS)

// deep sleep interval on idle
#define COLLAR_SLEEP_INTERVAL_IDLE (15*SEC_MS)

// deep sleep interval when resting
#define COLLAR_SLEEP_INTERVAL_REST (60*SEC_MS)


// deep sleep interval when tracking
#define COLLAR_SLEEP_INTERVAL_TRACK_TEST (5*1000)

// deep sleep interval on idle
#define COLLAR_SLEEP_INTERVAL_IDLE_TEST (15*1000)

// deep sleep interval when resting
#define COLLAR_SLEEP_INTERVAL_REST_TEST (60*1000)



// if send failed give a chance in this interval
#define COLLAR_LORA_SEND_INTERVAL 30000

// interval to wait until new tick or non deep sleeping ends
#define COLLAR_DELAY_MSEC_ON_IDLE 200

// msec to wait while main btn is pressed to turn on the ble
#define COLLAR_MAIN_BTN_BLE_INTERVAL 3000

// interval for reading the sensors
#define COLLAR_PC_UPDATE_INTERVAL 100

#define COLLAR_DBG_INTERVAL 2000

// interval for sending data to collars/gateways
#define COLLAR_PC_SEND_INTERVAL 100

// inverval to wait before turning off the screen
#define SCREEN_AWAKE_MSEC_MAX 5000

// pin of the main button
#define PIN_BTN_MAIN 0

// pin of the oled screen
#define PIN_LED_MAIN 35


class Timer;
class GPS;
class Screen;
class Button;
class Led;
class CLI;
class Battery;
class Memory;
class Lights;
class Sound;
class Shock;
class Ble;

#ifdef ONPC
    #include <QPointF>
    #include <QLine>
#endif

#include "loradev.h"

#ifdef ONPC
class Collar : public LoraDevSim
#else
class Collar : public CollarHW
#endif

{

    class State {
        friend class Collar;

        public:
            enum Type {
                None = 0,
                SetupBoot,
                SetupWake,
                Update,
                Sleep
            };

        private:
            Type mType = None;
            Type mTypePrev = None;
            int64_t mMsec = 0;
            int64_t mMsecElapsed = 0;
            int64_t mSecElapsed = 0;
            int64_t mMsecStarted = 0;
            int64_t mMsecDuration = 0;
            bool mIsNewSecond = false;
            uint8_t mTicks = 0;

        protected:
            void set(Type t, int64_t msecD = 0) {
                mSecElapsed = mMsecElapsed = 0;
                mIsNewSecond = false;
                mTicks = 0;
                mMsecDuration = msecD;

                mTypePrev = mType;
                mType = t;

                mMsecStarted = millis();
            }

            inline void setPrev() {
                set(mTypePrev);
            }

            void tick() {
                mMsec = millis();
                mMsecElapsed = mMsec - mMsecStarted;
                int64_t newSeconds = mMsecElapsed / 1000LL;
                mIsNewSecond = newSeconds > mSecElapsed;
                mSecElapsed = newSeconds;
                if( mTicks < 10) {
                    mTicks ++;
                }
            }

            void restart() {
                mMsecStarted = millis();
            }

        public:
            inline Type type(){ return mType; }
            inline bool is(const Type t){ return t == mType; }
            inline bool isSleep(){ return Type::Sleep == mType; }

            const char* typeStr() {
                switch(mType) {
                case None: return "None";
                case SetupBoot: return "SetupBoot";
                case SetupWake: return "SetupWake";
                case Update: return "Update";
                case Sleep: return "Sleep";
                }
            }

            inline int64_t durationMsec() {
                return mMsecDuration;
            }

            inline int64_t elapsedMsec(){ return mMsecElapsed; }
            inline int64_t elapsedSec(){ return mSecElapsed; }
            inline bool isFinished(){ return elapsedMsec() > mMsecDuration; }
            inline bool isNewSecond(){ return mIsNewSecond; }
            inline bool isElapsed(const int64_t msec){ return msec < mMsecElapsed; }
            inline bool isElapsedSec(const int64_t sec){ return sec < mSecElapsed; }
            inline bool isFirstTick(){ return 1 == mTicks; }
            inline int64_t startedMsec(){ return mMsecElapsed;}
            inline int64_t msec(){ return mMsec;}
    };

    int64_t mSendIntervalMsec = COLLAR_LORA_SEND_INTERVAL;
    int64_t mSleepIntervalMsec = COLLAR_SLEEP_INTERVAL_IDLE;

    void updateSleepInterval();

    State mState;

    inline bool hasToSendGPS(){ return isTracking() || hasPositionRequest(); }


    ////////////////////////////////////////////////////////////////////////////////////////////////////
    enum ScreenMode : uint8_t {
        Product = 0,
        Info,
        Last,
        Bluetooth
    };

    ScreenMode mScreenMode = ScreenMode::Product;

    void incrementScreenMode() {
        mScreenMode = (ScreenMode)((uint8_t)mScreenMode + 1);
        if( mScreenMode >= ScreenMode::Last) {
            mScreenMode = ScreenMode::Product;
        }
    }



#ifdef ONPC
    friend class DialogCollarSim;
    Animal* mAnimal = nullptr;
    GeoPoint mInjectedPos;
    float mInjectedRSSI = 0;
    float mInjectedSNR = 0;
    int mInjectedBat = 0;
    bool mEnableRestore = false;
#else
    bool mEnableRestore = true;
#endif

    bool mIsStats = true;

    Timer* mTimer = nullptr;
    Screen* mScreen = nullptr;
    GPS* mGPS = nullptr;
    Button* mBtnMain = nullptr;
    Led* mLed = nullptr;
    CLI* mSerialCmd = nullptr;
    Battery* mBattery = nullptr;
    Memory* mMemory = nullptr;
    Lights* mLights = nullptr;
    Sound* mSound = nullptr;
    Shock* mShock = nullptr;
    Ble* mBle = nullptr;
    CLI* mBleCmd = nullptr;

    uint16_t mSequence = 0;

    bool mIsSignalGPS = false;
    GeoPoint readGPS();
    void printGPS();

    float mFenceDistanceSound1;
    float mFenceDistanceSound2;
    float mFenceDistanceSoundShock;
    bool mIsInsideFence = true;

    Protocol::Collar mPackage;

    void onSetupFence(uint8_t count, const GeoPoint &center, const uint8_t *offsetsPtr);

    void sendEvent(Protocol::Collar::Event event, uint32_t value);

    void onMainBtn();

    void commonConstructor();
    bool loraSend();
    void updateSerials();

    void screenSet(ScreenMode mode = ScreenMode::Product);
    void screenUpdate(bool isIncrement = false);
    void screenUpdateProduct(bool isFlush = true);
    void screenUpdateInfo(bool isFlush = true);
    bool screenUpdateSleep();
    void screenSleep();


    enum struct UpdateInterval{
        Battery = 6000,
        CLI = 40,
        GPS = 1000
    };

public:


#ifdef ONPC
    Collar(Animal* animal, bool isSimulation,
           const QByteArray &devEUI = QByteArray(),
           const QByteArray& appKey = QByteArray(),
           const QByteArray& nwkKey = QByteArray(),
           const QString& addrBT = QString(),
           const QByteArray &addr = QByteArray() );

    Collar(QString animalName, bool isMale,
           const QByteArray& devEUI,
           const QByteArray& appKey,
           const QByteArray& nwkKey ,
           const QByteArray& addrHex,
           const QString &addrBT);


    Protocol::Collar getPackageOut();
    QList<Protocol::Collar> getBoluses();
    QLine fenceClosestBorder();
    QPointF fenceClosestPoint();
    inline const Animal* animal() const { return mAnimal; }
    void sendToSerial(const char* str);
    QByteArray readFromSerial();
    void inject(GeoPoint _pos, int _sat, float _rssi, float _snr, int _bat);
#else
    Collar();
#endif
    void sendStats();

    ~Collar();

    void setup();
    void update();
    void onSend();
    void onReceive(uint8_t* data, uint32_t size);
    inline Button* btnMain(){ return mBtnMain; }

    inline Screen *screen() { return mScreen; }
    inline Led* led() { return mLed; }

    void reboot();
    bool gotoBed();
    void bleOn();

#ifdef ONPC
    virtual float rssi(); // RSSI (Received Signal Strength Indicator) in dBm
    virtual float snr(); // SNR (Signal-to-Noise Ratio)
#endif

    char gpsStatus(); // y - has gps hardware, n - doesn't have gps harware, e - emulated gps
    GeoPoint gpsPos();
    inline GPS* gps(){ return mGPS; }
    String gpsStr();
    int satellites();

    int signalStrength(); // RSSI

    String batteryInfo();

    bool flash();
    bool restore();

    void serialRespond(const String &msg);
    void serialCmd(CLI::Cmd::Type t, const String &str = String());

    inline void setStats(bool is){ mIsStats = is; }
    inline bool toggleStats(){ mIsStats = !mIsStats; return mIsStats; }

    inline void setDbg(bool is){ gIsDbg = is; }
    inline bool toggleDbg(){ gIsDbg = !gIsDbg; return gIsDbg; }

    enum struct SignalType {
        Light = 0,
        Sound,
        Shock
    };

    void execSignal(SignalType t, int mode = 0);

    void setEpoch(uint64_t secs);
    uint64_t epoch();
    String dateTime();

    void setSendInterval(uint32_t msec){mSendIntervalMsec = msec;};
    uint32_t sendInterval(){ return mSendIntervalMsec; };

    void setSleepInterval(uint32_t msec){mSleepIntervalMsec = msec;};
    int64_t sleepInterval(){ return mSleepIntervalMsec; }

    void onBleConnect(String str);
    void onBleDisconnect(String str);

    String getMemInfo();
    static String getBleAddress();
};


#ifndef ONPC
    extern Collar* gCollar;
#endif

#endif // COLLAR_H
