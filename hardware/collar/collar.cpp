#include "collar.h"
#include "battery.h"
#include "res.h"
#include "screen.h"
#include "gps.h"
#include "button.h"
#include "led.h"
#include "memory.h"
#include "lights.h"
#include "sound.h"
#include "shock.h"
#include "timer.h"
#include "ble.h"


#ifdef ONPC

#include "../../animal.h"
#include "../tools.h"

//////////////////////////////////////////////////////////////
/// On PC
//////////////////////////////////////////////////////////////
// Contructor called on simulation
Collar::Collar(Animal* animal, bool isSimulation,
               const QByteArray &devEUI,
               const QByteArray& appKey,
               const QByteArray &nwkKey,
               const QString &addrBT,
               const QByteArray &addr)
    : LoraDevSim(isSimulation, QString("%1 collar").arg(animal->name()),
                LoraDevSim::Profile::Collar,
                COLLAR_PC_UPDATE_INTERVAL, COLLAR_PC_SEND_INTERVAL,
                devEUI, appKey, nwkKey, addrBT.toLatin1(), addr), mAnimal(animal)
{
    commonConstructor();

    // TODO: this should not happened here, but must be send from chirpstack
    setAnimalName( animal->name() );
    setIsMale(animal->isMale());
}

// Contructor called when NO simulation
Collar::Collar(QString animalName, bool isMale,
               const QByteArray &devEUI,
               const QByteArray& appKey ,
               const QByteArray &nwkKey,
               const QByteArray &addrHex,
               const QString &addrBT)
    : LoraDevSim(false, QString("%1 collar").arg(animalName),
                LoraDevSim::Profile::Collar,
                COLLAR_PC_UPDATE_INTERVAL, COLLAR_PC_SEND_INTERVAL,
                devEUI, appKey, nwkKey, addrBT.toLatin1())
{
    mSleepIntervalMsec = COLLAR_SLEEP_INTERVAL_IDLE;
    setAnimalName( animalName );
    setIsMale(isMale);
    setAddrHex(addrHex);
    commonConstructor();
}


Protocol::Collar Collar::getPackageOut(){ return mPackage; }

QLine Collar::fenceClosestBorder() {
    if( !mGPS->hasClosestFenceBorder() ) {
        return QLine();
    }

    return QLine(mGPS->fenceClosestBorder()->begin().mX,
                 mGPS->fenceClosestBorder()->begin().mY,
                 mGPS->fenceClosestBorder()->end().mX,
                 mGPS->fenceClosestBorder()->end().mY);
}

QPointF Collar::fenceClosestPoint() {
    if( !mGPS->hasClosestFenceBorder() ) {
        return QPointF();
    }

    return QPointF(mGPS->fenceClosestPoint().mX, mGPS->fenceClosestPoint().mY);
}

void Collar::sendToSerial(const char *str)
{
    mSerialCmd->writeToSerial(str);
}

QByteArray Collar::readFromSerial()
{
    return mSerialCmd->readFromSerial();
}

void Collar::inject(GeoPoint _pos, int _sat, float _rssi, float _snr, int _bat)
{
    mGPS->inject(_pos, _sat), mInjectedRSSI = _rssi, mInjectedSNR = _snr, mInjectedBat = _bat;
}

#else
////////// REAL COLLAR

Collar* gCollar = nullptr;

Collar::Collar()
{
    // Only one instance of the class is permitted
    assert(nullptr == gCollar);
    gCollar = this;
    commonConstructor();
}
#endif

void Collar::commonConstructor()
{
    mTimer = new Timer();
    mScreen = new Screen(this);
    mGPS = new GPS;
    mBtnMain = new Button(PIN_BTN_MAIN);
    mLed = new Led;
    mSerialCmd = new CLI(this);
    mBattery = new Battery;
    mMemory = new Memory;
    mLights = new Lights(this);
    mSound = new Sound(this);
    mShock = new Shock(this);
    mBle = new Ble();
    mBleCmd = new CLI(this);
}


Collar::~Collar()
{
    delete mScreen;
    delete mGPS;
    delete mBtnMain;
    delete mLed;
    delete mSerialCmd;
    delete mBattery;
    delete mMemory;
    delete mLights;
    delete mSound;
    delete mShock;
    delete mBle;
    delete mBleCmd;
}

void Collar::sendStats()
{
#ifdef ONPC
    return;
#endif

    if( !mIsStats ) {
        return;
    }

    String statsStr = String("gps=") + satellites() + CLI_CMD_COMMA + gpsStr()
                      + "|rssi=" + rssi()
                      + "|snr=" + snr()
                      + "|bat=" + batteryInfo();

    mSerialCmd->sendCommand(CLI::Cmd::Type::STATS, statsStr);
}

bool Collar::gotoBed()
{
    mState.set( State::Sleep, mSleepIntervalMsec );
    if( !isDeepSleep() ) {
        DBG(String("Light sleep for:") + mSleepIntervalMsec);
        screenSleep();
        return true;
    }

    DBG(String("Deep sleep for:") + mSleepIntervalMsec);

    mScreen->off();
    mGPS->sleep(!hasToSendGPS());
    prepareToSleep(mSleepIntervalMsec, PIN_BTN_MAIN);
    mTimer->sleep(mSleepIntervalMsec);
    return sleep();
}

#ifdef ONPC
float Collar::rssi()
{
    return mRxInfo.rssi();
}

float Collar::snr()
{
    return mRxInfo.snr();
}
#endif

char Collar::gpsStatus()
{
    if( mGPS->isEmulated() ) return 'e';
    return mGPS->isHardware() ? 'y' : 'n';
}



GeoPoint Collar::gpsPos()
{
    if( !mGPS) {
        return GeoPoint();
    }

    return mGPS->pos();
}

String Collar::gpsStr()
{
    GeoPoint pos = gpsPos();
    String lat (pos.mLat, 10);
    String lon (pos.mLon, 10);
    return lat + "," + lon;

}

int Collar::satellites()
{
    if( !mGPS) {
        return -1;
    }

    return mGPS->satelites();
}


int Collar::signalStrength()
{
    float currentRssi = rssi();
    float currentSnr  = snr();

    // 1. Guard against invalid sensor readings (NaN or Inf)
    if (std::isnan(currentRssi) || std::isnan(currentSnr)) {
        return 0;
    }

    // 2. Calculate Estimated Signal Power (ESP) in dBm
    float esp;
    if (currentSnr < 0.0f) {
        // Below noise floor: Semtech standard approximation avoids power-sum distortion
        esp = currentRssi + currentSnr;
    } else {
        // Above noise floor: Exact linear power separation of Signal from (Signal + Noise)
        esp = currentRssi - 10.0f * std::log10f(1.0f + std::powf(10.0f, -currentSnr / 10.0f));
    }

    // 3. Define functional hardware boundaries (adjust ESP_MIN to your Spreading Factor)
    // Typical sensitivity limits (125 kHz BW): SF7 = -123 dBm, SF10 = -132 dBm, SF12 = -137 dBm
    const float ESP_MAX = -50.0f;  // Strong signal (100%)
    const float ESP_MIN = -120.0f; // Near sensitivity limit (0%)

    // 4. Linear interpolation to percentage
    float percent = ((esp - ESP_MIN) / (ESP_MAX - ESP_MIN)) * 100.0f;

    // 5. Clamp strictly between 0 and 100
    int finalPercent = static_cast<int>(std::lround(percent));
    return std::clamp(finalPercent, 0, 100);
}

String Collar::batteryInfo()
{
    return String( String((mBattery->isPresent() ? "yes" : "no"))
            + "," + mBattery->level())
           + "%," + mBattery->voltage()
           + "V";
}

bool Collar::flash()
{
    if( !mMemory->writeKey("akey", akey()) ) {
        return false;
    }

    if( !mMemory->writeKey("nkey", nkey()) ) {
        return false;
    }

    if( !mMemory->writeAddrHex(addrHex()) ) {
        return false;
    }

    if( !mMemory->writeName(animalName()) ) {
        return false;
    }

    if( !mMemory->writeSex(isMale())) {
        return false;
    }

    if( !mMemory->writeFPort(fport())) {
        return false;
    }

    return true;
}

bool Collar::restore()
{
    if( !mEnableRestore ) {
        return true;
    }

    uint8_t key[LORA_KEY_LEN] = {0};

    if( !mMemory->readKey("akey", key) ) {
        return false;
    }
    setAKey(key);

    if( !mMemory->readKey("nkey", key) ) {
        return false;
    }
    setNKey(key);

    char addrBufferHex[LORA_ADDR_HEX_LEN + 1] = {0};
    if( !mMemory->readAddrHex(addrBufferHex) ) {
        return false;
    }

    setAddrHex(addrBufferHex);

    char animalName[LORA_NAME_MAX_LEN + 1] = {0};
    if( !mMemory->readName(animalName)) {
        return false;
    }

    setAnimalName(animalName);

    bool isMale;
    if( !mMemory->readSex(isMale)) {
        return false;
    }

    setIsMale(isMale);

    uint8_t fp = 0;
    if( !mMemory->readFPort(fp)) {
        return false;
    }

    setFPort(fp);

    return true;
}

void Collar::serialRespond(const String& msg)
{
    mSerialCmd->sendResponce(msg);
}

void Collar::serialCmd(CLI::Cmd::Type t, const String& str)
{
    mSerialCmd->sendCommand(t, str);
}

void Collar::execSignal(SignalType t, int mode)
{
    switch(t) {
    case SignalType::Light: mLights->execute(); break;
    case SignalType::Sound: mSound->execute(); break;
    case SignalType::Shock: mShock->execute(); break;
    }
}

void Collar::setEpoch(uint64_t secs)
{
    mTimer->setEpoch(secs);
}

uint64_t Collar::epoch()
{
    return mTimer->epoch();
}

String Collar::dateTime()
{
    return mTimer->dateTimeStr();
}

////////////////////////////////////////////////////////////////////////
/// \brief Setup
///
////////////////////////////////////////////////////////////////////////

void Collar::setup()
{
    mState.set( isWakingUp() ? State::SetupWake : State::SetupBoot );

    mSerialCmd->setup();

    mBleCmd->setup(mBle);

    mScreen->setup();

    screenSet();

    mSound->setup();

    mBtnMain->setup();

    mLed->setup(PIN_LED_MAIN);

    mBattery->setup();

    if( hasToSendGPS() ) {
        DBG("[CollarHW] Has to send position");
        mGPS->setup();
    }

    onSetup();

    mSerialCmd->sendCommand( CLI::Cmd::Type::DBG, mTimer->dateTimeStr() );
    mSerialCmd->sendCommand( CLI::Cmd::Type::TM, String(mTimer->epoch()) );

    if( !isWakingUp() ) {
        // Bring back all the saved data
        restore();
        mSound->setVolume(128);
        mSound->play("A4B4C4D4E4", 100);
    }

    mState.set( State::Update );
}

void Collar::screenUpdateProduct(bool isFlush)
{
    // Clear the internal buffer
    mScreen->clear();

    mScreen->drawArray(2, 2, 44, 44, vector_mono_44x44);
    // Draw static strings (X position, Y position, String)
    String v("Herdmind");
    mScreen->drawText(2, 2 + 44 + FONT_CY, v);

    // TODO: send animal name to the collar
    // mLib.drawStr(2, 2 + 44 + FONT_CY, mCollar->animalName().c_str());
    int dx = 44 + FONT_CX + 6;
    int dy = FONT_CY;

    mScreen->drawText(dx, dy, animalName() ); dy += FONT_CY + 1;
    mScreen->drawText(dx, dy, "Build:" ); dy += FONT_CY + 1;
    mScreen->drawText(dx, dy, String(__TIME__) ); dy += FONT_CY + 1;
    mScreen->drawText(dx, dy, String(__DATE__) ); dy += FONT_CY + 1;


    // Push the buffer contents to the physical screen hardware
    if( isFlush){
        mScreen->flush();
    }

    DBG("Screen LOADING updated.");
}

int gi = 0;

void Collar::screenUpdateInfo(bool isFlush)
{
    mScreen->clear();

    int o = FONT_CY/4;
    int sz = 16;

    switch(mode()) {
    case Mode::Rest:
        mScreen->drawArray( o, o, sz, sz, rest_16x16);
        break;
    case Mode::Idle:
        mScreen->drawArray( o, o, sz, sz, idle_16x16);
        break;
    case Mode::Track:
        mScreen->drawArray( o, o, sz, sz, track_16x16);
        break;
    }

    Screen::CenterH c = mScreen->drawTextTableCenterH( 1, animalName(), 6 );
    mScreen->drawArray( c.x2 + 2*FONT_CX, 4, 12, 12, isMale() ? male_12x12 : female_12x12);

    // Draw satellite icon
    if( !satellites() ) {
        String str("???");
        mScreen->drawArray( 2, 24, 24, 24, satellite_no_24x24);
        mScreen->drawTextTable( 1, 3, str, 24, 2 );
        mScreen->drawTextTable( 1, 4, str, 24, 2 );
    }else {

        mScreen->drawArray( 2, 24, 24, 24, satellite_24x24);

        GeoPoint pos = readGPS();
        // printGPS();

        // Draw GPS position
        String lat (pos.mLat, 10);
        String lon (pos.mLon, 10);
        mScreen->drawTextTable( 1, 3, lat, 24, 2 );
        mScreen->drawTextTable( 1, 4, lon, 24, 2 );
    }

    // Draw Lorawan icon
    mScreen->drawArray( 2, 48, 12, 12, lora_12x12);
    String tower(String(signalStrength()) + "%");
    mScreen->drawTextTable( 3, 5, tower, 0, 2 );


    if( mBattery->isPresent() ) {
        // Draw battery icon
        int batLevel20 = mBattery->level() / 20;

        uint8_t* iconArray = nullptr;
        switch(batLevel20) {
        case 0:  iconArray = battery_0_24x12; break;
        case 1: iconArray = battery_20_24x12; break;
        case 2: iconArray = battery_40_24x12; break;
        case 3: iconArray = battery_60_24x12; break;
        case 4: iconArray = battery_80_24x12; break;
        default: iconArray = battery_100_24x12; break;
        }

        mScreen->drawArray( 3*FONT_CX + 32, 4*FONT_CY + 1, 24, 12, iconArray );

        // Draw battery level
        String batstr = String(mBattery->level()) + "%";
        mScreen->drawTextTable( 13, 5, batstr, 0, 2 );
    }else {
        // Draw battery icon
        mScreen->drawArray( 3*FONT_CX + 32, 4*FONT_CY + 1, 24, 12, battery_no_24x12);
    }

    if( mBle->isOn() ) {
        // Draw bluetooth icon
        mScreen->drawArray( 3*FONT_CX + 32 + 26 + 5*FONT_CX, 4*FONT_CY + 3, 14, 12, mBle->isConnected() ? ble_conn_14x12 : ble_14x12);
    }


    if( isFlush ) {
        mScreen->flush();
    }

    DBG("Screen NORMAL updated.");
}


void Collar::screenSet(ScreenMode mode)
{
    mScreenMode = mode;
    screenUpdate(false);
}

void Collar::screenUpdate(bool isIncrement)
{
    if( isIncrement ) {
        incrementScreenMode();
    }

    switch(mScreenMode) {
    case ScreenMode::Product: screenUpdateProduct(); break;
    case ScreenMode::Info: screenUpdateInfo(); break;
    default: break;
    }

#ifdef ONPC
    mScreen->flush();
#endif
}

void Collar::screenSleep()
{
    mScreenMode = ScreenMode::Product;
    mScreen->sleep();
}



void Collar::onBleConnect(String str)
{
    screenUpdate(false);
    mSound->play("A5C5E5", 200); // plays connect sound
}

void Collar::onBleDisconnect(String str)
{
    screenUpdate(false);
    mSound->play("E5C5A5", 200); // plays disconnect sound
}


void onBleEvent(Ble::EventContex* ctx)
{
    switch(ctx->mEvent) {
    case Ble::Event::Connect: ctx->mCollar->onBleConnect(ctx->mOther); break;
    case Ble::Event::Disconnect: ctx->mCollar->onBleDisconnect(ctx->mOther); break;
    default: break;
    }
}

void Collar::bleOn()
{
    if( !mBle->isOn() ) {
        mBle->on(animalName(), onBleEvent, this);
        mSound->play("A5F5G5", 100);
        screenSet(ScreenMode::Info);
    }else {
        mBle->idleReset();
        mSound->play("A5", 500);
    }
}

void Collar::onMainBtn()
{
    if( mScreen->isSleeping()) {
        mScreen->wakeup();
        mScreenMode = ScreenMode::Product;
        screenUpdate();
    }else {
        screenUpdate(true);
    }

    mSound->play("B5F6", 50); // plays chirp sound
    DBG("[Collar] Screen wake up.");

    // if not deep sleeping - return last state
    if( mState.isSleep() ) {
        mState.setPrev();
    }
}


////////////////////////////////////////////////////////////////////////
/// \brief Update
///
////////////////////////////////////////////////////////////////////////
///


void Collar::updateSleepInterval()
{
    if( hasPositionRequest() ) {
        setSleepInterval( isTest() ? COLLAR_SLEEP_INTERVAL_TRACK_TEST : COLLAR_SLEEP_INTERVAL_TRACK );
    }else
    if( isIdle() )
    {
        setSleepInterval(isTest() ? COLLAR_SLEEP_INTERVAL_IDLE_TEST : COLLAR_SLEEP_INTERVAL_IDLE);
    }else
    if( isResting() )
    {
        setSleepInterval(isTest() ? COLLAR_SLEEP_INTERVAL_REST_TEST : COLLAR_SLEEP_INTERVAL_REST);
    }
}

void Collar::update()
{
    mState.tick();

    // check to turn off the screen
    screenUpdateSleep();

    // update serial and bluetooth
    updateSerials();

    if( mBtnMain->update() ) {
        onMainBtn();
    }else {
        if( mBtnMain->isDown() && mBtnMain->isCurrentlyDown() && (mBtnMain->interval() > COLLAR_MAIN_BTN_BLE_INTERVAL) ) {
            bleOn();
        }
    }

    if( mState.isSleep() ) {
        if( mState.isFinished() ) {
            mState.set( State::Update );
        }else {
            delay(COLLAR_DELAY_MSEC_ON_IDLE);
            return;
        }
    }

    bool isLoraSent = false;
    if( mState.isFirstTick() || mState.isNewSecond() ) {
        // update parameters on each second
        mBattery->update();
        isLoraSent = loraSend();
        sendStats();
        mLed->blink(10);
    }else {
        // just wait until new tick
        delay(COLLAR_DELAY_MSEC_ON_IDLE);
        return;
    }

    // go to sleep if no satelite signal
    if( (isLoraSent || mState.isElapsed(mSendIntervalMsec)) && mScreen->isSleeping() && !mBle->isOn()) {
        DBG(String("[Collar]No GPS signal for ") + mSendIntervalMsec + " msec. Preparing to sleep..");
        updateSleepInterval();
        gotoBed();
    }

}

bool Collar::screenUpdateSleep()
{
    if( !mScreen->isSleeping() && (mScreen->msecWake() > SCREEN_AWAKE_MSEC_MAX) ) {
        screenSleep();
        return true;
    }
    return false;
}

// Returns true if sucessful sent
bool Collar::loraSend()
{
    // if no need to send GPS position
    if( !hasToSendGPS() ) {
        onSend();
        updateSerials(); // second chance to update clock
        return true;
    }

    mGPS->onUpdate();

    if( mGPS->isConnection() )
    {
        if( mGPS->isReady() )
        {
            if( !mIsSignalGPS ) {
                DBG( String("GPS signal arrived in ") + mState.elapsedSec() + " sec" );
                mIsSignalGPS = true;
            }

            onSend();

            positionRequestDone();

            if( mGPS->hasFence() ) {
                if( mGPS->isGoingAwayFromFence() && mGPS->isOutOfMaxDistance() ) {
                    // TODO: send allert here
                }
            }

            updateSerials(); // second chance to update clock
            return true;
        }
    }

    return false;
}

void Collar::updateSerials()
{
    mSerialCmd->update();
    mBle->update();
    mBleCmd->update();
}


////////////////////////////////////////////////////////////////////////
/// \brief Send/Receive
///
////////////////////////////////////////////////////////////////////////


void Collar::onSend()
{
    // DBG("Collar::onSend()");

#ifdef ONPC
    if( !isSimulation() ) {
        return;
    }
#endif

    // mark start of sending with the LED
    mLed->hwOn();

    Protocol::Collar package;
    int size;

    if( hasToSendGPS() ) {
        package.mEvent = Protocol::Collar::Event::Full;
        GeoPoint coord = readGPS();
        package.encodeLat( coord.mLat );
        package.encodeLon( coord.mLon );
        size = Protocol::Collar::sizeFull();
    }else {
        package.mEvent = Protocol::Collar::Event::Small;
        size = Protocol::Collar::sizeSmall();
    }

    package.mBattery = mBattery->level();
    package.mStatus = 0; // TODO in bolus

    sendPackage(package.toByteArray(), size);

    // mark end of sending with the LED
    mLed->hwOff();
}

void Collar::onReceive(uint8_t *data, uint32_t size)
{
    int offset = 0;
    const Protocol::Collar::Event event = static_cast<Protocol::Collar::Event>(data[offset++]);

    switch(event) {
/*
    case Protocol::Collar::Event::SetupFence:
    {
        uint32_t count = data[offset]; offset += 1;
        double lat = Protocol::decodeLat( Protocol::readUint32(data, offset )); offset += sizeof(uint32_t);
        double lon = Protocol::decodeLon( Protocol::readUint32(data, offset)); offset += sizeof(uint32_t);
        onSetupFence( count, GeoPoint(lat, lon), data + offset );
    }
        break;
*/
    case Protocol::Collar::Event::Light:
        mLights->execute();
        break;
    case Protocol::Collar::Event::Sound:
        mSound->execute();
        break;
    case Protocol::Collar::Event::Shock:
        mShock->execute();
        break;

    case Protocol::Collar::Event::Ble:
        bleOn();
        break;

    case Protocol::Collar::Event::Track:
        setModeTracking();
        mSound->play("F5F5F5", 100);
        break;

    case Protocol::Collar::Event::Idle:
        setModeIdle();
        mSound->play("F5F5", 200);
        break;

    case Protocol::Collar::Event::Rest:
        setModeResting();
        mSound->play("F5", 300);
        break;

    case Protocol::Collar::Event::Pos:
        requestPosition();
        mGPS->setup();
        mSound->play("F4F5", 200);
        break;

    // default: assert(0);
    case Protocol::Collar::Event::None:
    case Protocol::Collar::Event::FenceOn:
    case Protocol::Collar::Event::FenceOff:
        break;
    }
}

void Collar::reboot()
{
    Serial.flush();
    delay(500);

#ifdef ONPC
#else
    ESP.restart();
#endif
}

void Collar::sendEvent(Protocol::Collar::Event event, uint32_t value)
{
    uint8_t buffer[1 + sizeof(uint32_t)];
    buffer[0] = static_cast<uint8_t>(event);
    Protocol::writeUint32(value, buffer, 1);
#ifdef ONPC
    sendPackage(buffer, sizeof(buffer));
#else

#endif
}

String Collar::getMemInfo()
{
    // 1. Standard ESP-IDF functions (Internal SRAM)
    uint32_t freeHeap = esp_get_free_heap_size();
    uint32_t minFreeHeap = esp_get_minimum_free_heap_size(); // Lowest point since boot

    // 2. Capability-based functions (Explicitly separate Internal RAM vs. PSRAM)
    size_t freeInternal = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);

    // 3. Largest contiguous free block (useful for checking fragmentation)
    size_t maxBlockInternal = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    size_t maxBlockPsram = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);

    return String("") +
           "HEAP:" + freeHeap + "|" +
           "HEAPMIN:" + minFreeHeap + "|" +
           "INT:" + freeInternal + "|" +
           "INTMAX:" + maxBlockInternal + "|" +
           "PS:" + freePsram + "|" +
           "PSMAX:" + maxBlockPsram;
}

String Collar::getBleAddress()
{
    // Serial.println("Getting ble address");
    return Ble::getAddress();
}
