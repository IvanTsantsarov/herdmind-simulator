#ifdef Q_OS_LINUX
#include <bits/stdc++.h>
#else
#endif

#include "bolus.h"
#include "accel.h"
#include "../tools.h"

#ifdef ONPC
#include "../../animal.h"
#endif



#ifdef ONPC
//////////////////////////////////////////////////////////////
/// Simulation
//////////////////////////////////////////////////////////////

Bolus::Bolus(   Animal *animal, bool isSimulation,
                const QByteArray &devEUI,
                const QByteArray& appKey)
    : LoraDevSim(isSimulation, QString("%1 bolus").arg(animal->name()), LoraDevSim::Profile::Bolus,
              BOLUS_UPDATE_INTERVAL, BOLUS_SEND_INTERVAL,
              devEUI, appKey ), mAnimal(animal)
{
    init();
}

void Bolus::update()
{
    process();
}

bool Bolus::readTemperature()
{
    mT = Tools::rnd(36.5f,36.8f);
    return true;
}

bool Bolus::readMotion()
{
    mAx = Tools::rnd(-100.0f,100.0f);
    mAy = Tools::rnd(-100.0f,100.0f);
    mAz = Tools::rnd(-100.0f,100.0f);
    return true;
}



#else
//////////////////////////////////////////////////////////////
/// Real conditions
//////////////////////////////////////////////////////////////
Bolus::Bolus() {
    init();
}

#endif // ONPC

void Bolus::init()
{
    mAccel = new Accel();
}

void Bolus::setup()
{

}

Bolus::~Bolus()
{
    delete mAccel;
}


void Bolus::process()
{
    Protocol::Bolus newPackage; // just set new timestamp
    mPackage = newPackage;
    mT = Tools::f2i16(mT, 100.f);

    readTemperature();
    readMotion();

    mCondition = 0;
    mAccel->addData(mAx, mAy, mAz);

    if( mAccel->getPossibleAtony()) {
        setCondition(Protocol::Bolus::Condition::Atony);
    }

    if( mAccel->getHyperactivity()) {
        setCondition(Protocol::Bolus::Condition::Hyperactivity);
    }

    if( mAccel->getHypomotility()) {
        setCondition(Protocol::Bolus::Condition::Hypomotility);
    }

    if( mT > HIGH_TEMPERATURE ) {
        setCondition(Protocol::Bolus::Condition::HighTemperature);
    }
}

void Bolus::onSend()
{
    sendPackage(mPackage.toByteArray(), sizeof(Protocol::BolusByteArray));
}
