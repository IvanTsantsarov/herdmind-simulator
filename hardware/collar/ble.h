#pragma once

#include "../arduino.h"

#include "defines.h"


#define BLE_IDLE_MAX_INTERVAL_MSEC 30000
#define BLE_ADDRESS_BYTES_COUNT 6
#define BLE_ADDRESS_STRING_SIZE (BLE_ADDRESS_BYTES_COUNT * 3 - 1)

class Collar;

class Ble {
    friend class ServerCallbacks;

public:
    enum struct Event
    {
        None = 0,
        Connect,
        Disconnect,
        Error,
    };

    struct EventContex {
        Event mEvent;
        String mOther;
        Collar* mCollar;
    };

    typedef void (*BleEventCallback)(EventContex* ctx);


private:
    int64_t mIdleStartMsec = 0;
    String mBuffer;
    int mBufferLen = 0;
    int mBufferPos = 0;


    class ServerCallbacks : public NimBLEServerCallbacks {

        Collar* mCollar = nullptr;
        BleEventCallback mCallback = nullptr;

    public:
        explicit ServerCallbacks(Ble* owner);
        void setParams(BleEventCallback callback, Collar* collar);
        void onConnect(NimBLEServer*, NimBLEConnInfo& info) override;
        void onDisconnect(NimBLEServer*, NimBLEConnInfo& info, int) override;

    private:
        Ble* mOwner;
    };

    class RxCallbacks : public NimBLECharacteristicCallbacks {
    public:
        explicit RxCallbacks(Ble* owner) : mOwner(owner) {}
        void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo&) override;

    private:
        Ble* mOwner;
    };

    NimBLEServer* mServer = nullptr;
    NimBLECharacteristic* mRxCharacteristic = nullptr;
    NimBLECharacteristic* mTxCharacteristic = nullptr;

    ServerCallbacks mServerCallbacks{this};
    RxCallbacks mRxCallbacks{this};

    uint16_t mConnectionHandle = 0;
    String mIncoming;

    volatile bool mIsOn = false;
    volatile bool mIsConnected = false;
    volatile bool mIsReceived = false;

public:

    Ble() {}
    ~Ble() {off();}

    static String getAddress();

    void on(const char* deviceName, BleEventCallback callback, Collar* collar);
    void off();
    inline bool isOn(){ return mIsOn; }
    bool update();

    bool available(){ return mBuffer.length() > mBufferPos; }
    char read();

    void idleReset();
    int64_t idleMsec();

    // The phone must subscribe to TX notifications to receive this.
    void send(const String& message);

    inline bool isConnected() const { return mIsConnected; }
};

