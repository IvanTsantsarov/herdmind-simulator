#pragma once

#ifdef ONPC

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QElapsedTimer>

class Animal;
class Gateway;

#define EUI_BYTES_LEN 8
#define LORA_FPORT_START 9


class LoraDevSim : public QObject
{
    Q_OBJECT

public:
    enum struct Mode : uint8_t {
        Rest = 0,
        Idle = 1,
        Track = 2
    };

    enum struct Profile {
        None = 0,
        Bolus = 1,
        Collar = 2,
        Relay = 3,
        Gateway = 4
    };

    struct RxInfo {
    protected:
        float mRSSI;
        float mSNR;
    public:
        RxInfo(float _rssi = 0, float _snr = 0) { mRSSI = _rssi, mSNR = _snr; }
        inline float rssi() const { return mRSSI; }
        inline float snr() const { return mSNR; }
    };

private:

    const bool mIsSimulation;

    Mode mMode = Mode::Idle;

    QString mName;
    QString mAnimalName;
    bool mIsMale = false;

    Profile mProfile = LoraDevSim::Profile::None;
    QDateTime mLastSeen;

    static uint32_t NODE_ADDR;

    uint8_t mFPort;
    QByteArray mDevEUI; // build-in unique 8 bytes like MAC address (ex:0x1234567890AAAAAA)
    QByteArray mNwkSKey;
    QByteArray mAppSKey;
    //QByteArray mAddr;
    QByteArray mAddrBT;

    // 4 bytes - dynamic address, obtained from chirpstack after accepting connection
    QByteArray mDevAddr, mDevAddrRev;

    uint32_t mFCntUp = 0;
    uint32_t mFCntDown = 0;

    uint16_t mDevNonce = 1;

    uint32_t mUpdateInterval = 0;
    uint32_t mSendInterval = 0;
    uint32_t mSendingDelay = 0;

    QByteArray cryptPayload(const QByteArray& payload, quint32 frameCounter,
                            bool isDownlink,
                            bool isMacCommand );

    // Message Integrity Code
    QByteArray calculateMIC(const QByteArray& data, quint32 fCnt, bool isDownlink);

    QByteArray buildPHYPayload(QByteArray frmPayload,
                               quint32 devAddr);

    void onDownlinkDecrypted(const QByteArray &content);

    QTimer mTimerUpdate;
    int mSendingMsec = 0;
    int mReadings = 0;

    bool mIsUplinkReceived = false;

    // TODO: parse data rate from device info
    uint8_t mDataRate = 5;

    Gateway* mGateway = nullptr;

    QByteArray mPendingMacAns;   // bytes to send in next uplink as FOpts

    bool mIsActivated = false;
    bool mHasPosRequest = false;

protected:

    bool mIsTest = false;
    bool isVirtual = true;
    RxInfo mRxInfo;

    // send to the chirpstack
    bool uplink(const QByteArray& data);

    bool prepareToSleep(uint64_t interval, int pinBtnWake);
    bool sleep();

    void requestPosition(){ mHasPosRequest = true; }
    inline bool hasPositionRequest(){ return mHasPosRequest; }
    void positionRequestDone() { mHasPosRequest = false; };

public:
    inline bool isSimulation(){ return mIsSimulation; }

    inline QByteArray eui(){ return mDevEUI; };
    const char* euiHex();
    inline QByteArray addr(){ return mDevAddr; };
    inline QString name(){ return mName; }
    inline Profile profile(){ return mProfile; }
    QString profileString();
    inline QByteArray appSKey(){ return mAppSKey; }
    inline QByteArray nwkSKey(){ return mNwkSKey; }
    inline QString addrBT(){ return mAddrBT; }

    inline const char* animalName() { return mAnimalName.toLocal8Bit().data(); }
    void setAnimalName(const QString &name);

    inline void setIsMale(bool is){ mIsMale = is; }
    inline bool isMale(){ return mIsMale; }

    QString akeyHex();
    QString nkeyHex();
    inline uint8_t* akey(){ return (uint8_t*)mAppSKey.data(); }
    inline uint8_t* nkey(){ return (uint8_t*)mNwkSKey.data(); }
    void setAKey(const uint8_t *src);
    void setNKey(const uint8_t *src);

    void setFPortHex(const char* fp);
    void setEuiHex(const char* eui);
    void setNKeyHex(const char *key);
    void setAKeyHex(const char *key);
    void setAddrHex(const char* addr);
    QString addrHex();
    void setFPort(uint8_t fp){ mFPort = fp; }

    void setAddrStrBT(const char* addr);
    void setAddrStrBT(const QString& addr);


    inline bool isCollar(){ return Profile::Collar == mProfile; }
    inline bool isBolus(){ return Profile::Bolus == mProfile; }
    inline bool isValid(){ return Profile::None != mProfile; }
    inline uint8_t dataRate(){ return mDataRate; }
    void setAddress(const QByteArray& ba);
    void setGateway(Gateway* gw);

    inline uint8_t fport(){ return mFPort; }
    inline QString fportHex(){ return QString("%1").arg(mFPort, 16); }
    /// inline uint8_t fport(){ return 1; }

    LoraDevSim(bool isSimulation,
               const QString& name,
               Profile profile,
               int updateInterval, int sendInterval,
               const QByteArray &devEui = QByteArray(),
               const QByteArray& aSKey = QByteArray(),
               const QByteArray& nSKey = QByteArray(),
               const QByteArray& addrBT = QByteArray(),
               const QByteArray& addrLW = QByteArray());

    void setKeysHex(const QString &devEuiHex,
                 const QString &devAddrHex,
                 const QString &aSKeyHex,
                const QString &nSKeyHex);

    bool setFromJson(const QJsonObject &jobj );


    // inline QByteArray key(){ return mAppKey; };


    void sendPackage(void* package, int size);

    void updateSendingSimulation(int msec);

    bool isSending() { return mSendingMsec > 0; }

    bool isWakingUp(){ return false; }
    bool isWakeBtn(){ return false;}
    bool isWakeTimer(){ return false;}

    static inline int bootCount(){ return 0; }

    virtual void setup() = 0; // On regular sensors setup
    virtual void update() = 0; // On regular sensors update
    virtual void onSend() = 0; // On timeout for sending
    virtual void onSetup(){}; // On setup
    virtual void onReceive(uint8_t* data, uint32_t size) = 0; // data receiving


    QDateTime lastSeen(){ return mLastSeen; }
    QString lastSeenInfo();
    QString lastSeenElapsed();
    void updateLastSeen();

    void activate(){ mIsActivated = true; }
    inline bool isActivated(){ return mIsActivated; }
    bool isFullyActivated() { return mIsActivated && !mDevAddr.isEmpty(); }

    // if animal name is specified - returns full info for chirpstack device registration
    QString jsonInfo(const QString &animalName = QString());

    static void enableDeepSleep(bool is){ }
    static bool isDeepSleep(){ return false;};

    void setRxInfo(float rssi, float snr) {
        mRxInfo = RxInfo(rssi, snr);
    }

    const RxInfo& rxInfo(){ return mRxInfo; }

    void setModeTracking(){ mMode = Mode::Track; }
    void setModeIdle(){ mMode = Mode::Idle; }
    void setModeResting(){ mMode = Mode::Rest; }

    inline bool isTracking(){ return Mode::Track == mMode; }
    inline bool isIdle(){ return Mode::Idle == mMode; }
    inline bool isResting(){ return Mode::Rest == mMode; }

    inline bool isTest(){ return mIsTest; }
    inline void setTest(bool is){ mIsTest = is;}

    inline Mode mode(){ return mMode; }

signals:
    void messageReceivedAndDecrypted(const QByteArray& addr, const QByteArray& msg);

private slots:
    void onTimerStart();
    void onTimerUpdate();
    void onDownlink(const QByteArray& phy);
};

#endif
