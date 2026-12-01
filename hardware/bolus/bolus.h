#ifndef BOLUS_H
#define BOLUS_H

#include <cstdint>

// interval for reading the sensors
#define BOLUS_UPDATE_INTERVAL 5000

// interval for sending data to collars
#define BOLUS_SEND_INTERVAL 20000

#define HIGH_TEMPERATURE 39.8

#ifdef ONPC
#include <QObject>
#include <QTimer>
#include "loradev.h"
#include "../protocol.h"

class Animal;
class Accel;

class Bolus : public LoraDevSim {
    Animal* mAnimal = nullptr;
#else
class Bolus {}
#endif



private:
    Protocol::Bolus mPackage;

    uint16_t mSequence = 0;
    uint8_t mCondition = 0;
    float mT = 0.0f, mAx  = 0.0f, mAy  = 0.0f, mAz  = 0.0f;

    inline void setCondition(Protocol::Bolus::Condition cond){ mCondition |= (cond << 1); }

    Accel* mAccel = nullptr;

    void init();

public:


#ifdef ONPC
    Bolus(Animal* animal, bool isSimulation,
          const QByteArray &devEUI = QByteArray(),
          const QByteArray& appKey = QByteArray());

    void setup();
    void update();
    void onSend();
    void onSetup(){};
    void onReceive(uint8_t* data, uint32_t size){};
#else
    Bolus();
#endif

    ~Bolus();

    bool readTemperature();

    bool readMotion();

    void process();

    float t(){ return mT; }
    float ax(){ return mAx; }
    float ay(){ return mAy; }
    float az(){ return mAz; }
};

#endif // BOLUS_H
