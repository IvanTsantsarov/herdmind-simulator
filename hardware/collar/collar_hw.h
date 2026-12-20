#pragma once

// #ifndef ONPC
#include "../arduino.h"
#include "defines.h"

//namespace Heltec
//{
/*
*/
//};

#define LORAWAN_APP_DATA_MAX_SIZE 64

class CollarHW
{
public:
    enum struct Mode : uint8_t {
        Rest = 0,
        Idle = 1,
        Track = 2
    };

private:

    static RTC_DATA_ATTR char mAnimalName[LORA_NAME_MAX_LEN];
    static RTC_DATA_ATTR bool mIsMale;
    static RTC_DATA_ATTR uint32_t mBootCount;
    static RTC_DATA_ATTR uint8_t mFPort;
    static RTC_DATA_ATTR uint8_t mEui[LORA_EUI_LEN];
    static RTC_DATA_ATTR uint8_t mNKey[LORA_KEY_LEN];
    static RTC_DATA_ATTR uint8_t mAKey[LORA_KEY_LEN];
    static RTC_DATA_ATTR uint32_t mAddr;
    static RTC_DATA_ATTR uint8_t mLoraSession[RADIOLIB_LORAWAN_SESSION_BUF_SIZE];
    static RTC_DATA_ATTR uint8_t mLoraNonces[RADIOLIB_LORAWAN_NONCES_BUF_SIZE];
    static RTC_DATA_ATTR bool mLoraSessionValid;
    static RTC_DATA_ATTR bool mIsDeepSleepEnabled;
    static RTC_DATA_ATTR Mode mMode;
    static RTC_DATA_ATTR bool mHasPosRequest;
    static RTC_DATA_ATTR bool mIsTest;


    uint8_t mBufferUp[LORAWAN_APP_DATA_MAX_SIZE];
    size_t mBufferUpLen = 0;
    uint8_t mBufferDown[LORAWAN_APP_DATA_MAX_SIZE];
    size_t mBufferDownLen = 0;

    static void fromHex(const char* src, uint8_t *dst, int srcLen);
    static String toHex(uint8_t* a, int len);

    void upplayParamsABP();

    bool mIsSent = false;

    SX1262 mRadio = nullptr;
    LoRaWANNode* mNode = nullptr;

    esp_sleep_wakeup_cause_t mWakeUpCause = ESP_SLEEP_WAKEUP_UNDEFINED;
    esp_reset_reason_t mResetReason = ESP_RST_UNKNOWN;

protected:

    bool prepareToSleep(uint64_t msec, int pinBtnWake);
    bool sleep();
    void wakeup();

    static void requestPosition();
    static inline bool hasPositionRequest(){ return mHasPosRequest; }
    static void positionRequestDone() { mHasPosRequest = false; };
public:

    CollarHW();

    inline uint8_t fport(){ return mFPort; }

    void setAnimalName(const char* name);
    inline const char* animalName() { return mAnimalName; }

    inline void setIsMale(bool is){ mIsMale = is; }
    inline bool isMale(){ return mIsMale; }

    String euiHex(){ return toHex(mEui, LORA_EUI_LEN); }

    const uint8_t* nkey(){ return mNKey; }
    String nkeyHex(){ return toHex(mNKey, LORA_KEY_LEN); }

    const uint8_t* akey(){ return mAKey; }
    String akeyHex(){ return toHex(mAKey, LORA_KEY_LEN); }

    String addrHex();
    String fportHex();

    void setFPortHex(const char* fp);
    void setEuiHex(const char* eui) { fromHex(eui, mEui, LORA_EUI_HEX_LEN); }
    void setNKeyHex(const char* key) { fromHex(key, mNKey, LORA_KEY_HEX_LEN); }
    void setAKeyHex(const char* key) { fromHex(key, mAKey, LORA_KEY_HEX_LEN); }
    void setAddrHex(const char* addr);


    void setAKey(const uint8_t* key);
    void setNKey(const uint8_t* key);
    void setAddr(uint32_t a) { mAddr = a; }
    void setFPort(uint8_t fp) { mFPort = fp; }

    void sendPackage(void* data, size_t len);

    virtual void onSetup();
    virtual void onReceive(uint8_t* data, uint32_t size); // data receiving

    virtual float rssi();
    virtual float snr();
    static inline bool isWakingUp(){ return CollarHW::mBootCount > 0; };
    bool isWakeBtn();
    bool isWakeTimer();
    static inline int bootCount(){ return CollarHW::mBootCount; }
    static void incBootCount(){ CollarHW::mBootCount++; }
    static void enableDeepSleep(bool is){ mIsDeepSleepEnabled = is;}
    static bool isDeepSleep(){ return mIsDeepSleepEnabled;};

    static void setModeTracking();
    static void setModeIdle();
    static void setModeResting();

    inline static Mode mode(){ return mMode; }

    inline static bool isTracking(){ return Mode::Track == mMode; }
    inline static bool isIdle(){ return Mode::Idle == mMode; }
    inline static bool isResting(){ return Mode::Rest == mMode; }

    inline bool isTest(){ return mIsTest; }
    inline void setTest(bool is){ mIsTest = is;}
};
 // #endif
