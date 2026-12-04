#include "ble.h"


String Ble::getAddress()
{
    uint8_t mac[6];
    // ESP_MAC_BT returns the exact public Bluetooth MAC address
    esp_read_mac(mac, ESP_MAC_BT);

    char macStr[18];
    snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    return String(macStr);
}

void Ble::on(const char *deviceName, BleEventCallback callback, Collar* collar) {
    if (mIsOn) {
        return;
    }

    NimBLEDevice::init(deviceName);

    mServer = NimBLEDevice::createServer();
    mServer->setCallbacks(&mServerCallbacks);
    mServerCallbacks.setParams(callback, collar);

    NimBLEService* service = mServer->createService(BLE_SE_UUID);

    mTxCharacteristic = service->createCharacteristic(
        BLE_TX_UUID, NIMBLE_PROPERTY::NOTIFY);

    mRxCharacteristic = service->createCharacteristic(
        BLE_RX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    mRxCharacteristic->setCallbacks(&mRxCallbacks);

    service->start();

    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID(BLE_SE_UUID);
    advertising->setName(deviceName);
    advertising->enableScanResponse(true);
    advertising->start();

    mIsOn = true;
    DBG(String("[Ble]Advertising started as <") + deviceName + ">");

    idleReset();
}

void Ble::off() {
    if (!mIsOn) {
        return;
    }

    DBG_STEP("[BLE] stop advertising");
    NimBLEDevice::stopAdvertising();

    DBG_STEP("[BLE] disconnect");
    if (mServer != nullptr && mIsConnected) {
        mServer->disconnect(mConnectionHandle);

        // Wait up to 1 second for onDisconnect callback to finish
        unsigned long start = millis();
        while (mIsConnected && (millis() - start < 1000)) {
            delay(10);
        }
    }

    // Give the NimBLE host task a moment to finish internal cleanup
    delay(50);

    DBG_STEP("[BLE] deinit");
    // Use false if you intend to call Ble::on() again later without rebooting!
    NimBLEDevice::deinit(false);

    DBG_STEP("[BLE] deinit finished");
    mServer = nullptr;
    mRxCharacteristic = nullptr;
    mTxCharacteristic = nullptr;
    mIsOn = false;
    mIsConnected = false;
    mIsReceived = false;
    mIdleStartMsec = 0;

    DBG("[Ble]Stopped");
}

bool Ble::update()
{
    if( !isOn() ) {
        return false;
    }

    if( !mIsReceived && (idleMsec() > BLE_IDLE_MAX_INTERVAL_MSEC) ) {
        off();
        return true;
    }

    mBuffer += mIncoming;
    mBufferLen = mBuffer.length();
    mIsReceived = false;
    mIncoming = "";
    return false;
}

char Ble::read()
{
    if( !mBufferLen) {
        return 0;
    }

    if( mBufferPos >= mBufferLen ) {
        mBufferPos = 0;
        mBuffer = "";
        return 0;
    }

    return mBuffer[mBufferPos++];
}

void Ble::idleReset()
{
    mIdleStartMsec = millis();
}

int64_t Ble::idleMsec()
{
    return millis() - mIdleStartMsec;
}

void Ble::send(const String &message)
{
    if (!mIsOn || !mIsConnected || mTxCharacteristic == nullptr) return;

    mTxCharacteristic->setValue(message.c_str());
    mTxCharacteristic->notify();
}

Ble::ServerCallbacks::ServerCallbacks(Ble *owner)
    : mOwner(owner)
{

}

void Ble::ServerCallbacks::setParams(BleEventCallback callback, Collar *collar)
{
    mCollar = collar, mCallback = callback;
}

void Ble::ServerCallbacks::onConnect(NimBLEServer *, NimBLEConnInfo &info)
{
    mOwner->mConnectionHandle = info.getConnHandle();
    mOwner->mIsConnected = true;
    mOwner->idleReset();
    DBG("[Ble]Client connected");

    if( mCallback ) {
        EventContex ctx;
        ctx.mCollar = mCollar;
        ctx.mEvent = Event::Connect;
        // ctx.mOther = info.
        mCallback( &ctx );
    }
}

void Ble::ServerCallbacks::onDisconnect(NimBLEServer *, NimBLEConnInfo &info, int) {
    mOwner->mIsConnected = false;
    mOwner->idleReset();
    DBG("[Ble]Client disconnected");

    if( mCallback ) {
        EventContex ctx;
        ctx.mCollar = mCollar;
        ctx.mEvent = Event::Disconnect;
        // ctx.mOther = info.
        mCallback( &ctx );
    }

}

void Ble::RxCallbacks::onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo &)
{
    std::string value = characteristic->getValue();
    mOwner->mIncoming = String(value.c_str());
    mOwner->mIsReceived = true;
    mOwner->idleReset();
}
