#include <QJsonArray>
#include <QJsonObject>

#include "hardware/gateway/gateway.h"
#include "hardware/protocol.h"
#include "network.h"
#include "mainwindow.h"
#include "devmanager.h"
#include "apirest.h"
#include "apimqtt.h"


#define DEVMAN_MSG_LOG_NAME "devmsg"
#define DEVMAN_MSG_LOG_SIZE (10*1024*1024)

///////////////////////////////////////////////////////////////////////////
// Currently supporting only ABP (Activation By Personalization)
// OTAA (Over the Air Activation) NOT SUPPORTED!
// All devices are setup using Rest API (mApiRest)
// Further communitions is made trough MQTT (mApiMqtt)
///////////////////////////////////////////////////////////////////////////

DevManager::DevManager(const QSettings &settings, bool isSimulation) : mIsSimulation(isSimulation), mMsgLog(DEVMAN_MSG_LOG_NAME, true)
{
    // Create rest api object
    mApiRest = new ApiRest(settings, this);

    // Create Mqtt client class
    mApiMqtt = new ApiMqtt(settings, this);

    Q_ASSERT(mMsgLog.create(true, DEVMAN_MSG_LOG_SIZE));

    connect( mApiMqtt, &Mqtt::connected, this, &DevManager::onConnectedMqtt );
}

DevManager::~DevManager()
{
    delete mApiRest;
    delete mApiMqtt;
}


void DevManager::subscribeToDevicesUp()
{
    if( mIsSubscribedToDevicesUp ) {
        return;
    }

    // subscribe to all devices messages to the chirpstack
    for( const QString& eui: mDevicesMap.keys()) {
        mApiMqtt->subscribeToDeviceUpDown(eui);
    }

    mIsSubscribedToDevicesUp = true;
}

int DevManager::bytesByDataRate(int dr)
{
    int sz = -13; // munus lora header size

    switch(dr) {
        case 0: ; // DR0	SF12	51 bytes
        case 1: ; // DR1	SF11	51 bytes
        case 2: sz += 51; break; // DR2	SF10	51 bytes
        case 3: sz += 115; break; // DR3	SF9	115 bytes
        case 4: ; break; // DR4	SF8	242 bytes
        case 5: sz += 242; break; // DR5	SF7	242 bytes
        default:
            return 0;
        }

        return sz;
}

void DevManager::onDevices(const QJsonObject &jobj)
{
    int count = jobj["totalCount"].toInt();

    if( States::GetDevicesCount == mState ) {
        mState = States::GetDevicesList;
        mApiRest->getDevices(count);
        return;
    }

    Q_ASSERT( States::GetDevicesList == mState );

    QJsonArray array = jobj["result"].toArray();

    qInfo() << "[DevManager] Devices from chirpstack received from ApiRest. Syncing...";

    // mark devices that is in our list and present also in chirpstack
    // and send delete request to chirpstack to devices that are not in our list
    for( const auto& jsonElement: array ) {
        QJsonObject jobj = jsonElement.toObject();
        QString eui = jobj["devEui"].toString();

        if( mDevsMapJson.contains(eui) ) {
            mDevsMapJson[eui].mIsMissing = false;
            // if the device is already in the chirpstack, mark it as present
            int index = mDevsMapJson[eui].mIndex;
            QJsonObject jobjInternal = mDevicesJson[index].toObject();
            qInfo() << eui << jobjInternal["name"].toString() << "presented";
            continue;
        }


        // delete the device, because it's not in our list
        qInfo() << eui << jobj["name"].toString() << " to be deleted...";
        mApiRest->deleteDevice(eui);
        mDeletingDevicesCount ++;
    }

    // if all devices are skipped call onDevicesReady

    qInfo() << "Adding/modifying devices to chirpstack...";

    // add mising devices
    foreach(const DevsMapValue& dev, mDevsMapJson) {
        QJsonObject jobj = mDevicesJson[dev.mIndex].toObject();

        QString eui = jobj["devEui"].toString();
        QString name = jobj["name"].toString();
        QString profileId = jobj["deviceProfileId"].toString();
        QString addr = jobj["devAddr"].toString();
        uint32_t addrInt = addr.toUInt(nullptr, 16);
        QString akey = jobj["appSKey"].toString();
        QString nkey = jobj["nwkSKey"].toString();


        // if device is missing - add it
        if( dev.mIsMissing) {
            mAddingDevicesCount ++;
            mApiRest->addDevice( name, profileId, eui );
            continue;
        }

        mModifiedDevicesCount ++;

        // If device is not missing - set it's name again
        // description currently not used
        mApiRest->setDeviceName(eui, profileId, name, QString(), mIsSkipDevicesFrameCheck );

        if( !addrInt ) {
            // obtain new address if not available
            mApiRest->getDeviceAddress(eui);
        }else {
            // reqeust device activation status
            mApiRest->requestDeviceActivationStatus(eui);
        }
    }

    qInfo() << "Sync devices first stage finished!";
    qInfo() << "Adding:" << mAddingDevicesCount;
    qInfo() << "Modifying:" << mModifiedDevicesCount;
    qInfo() << "Deleting:" << mDeletingDevicesCount;

    mState = States::GetGatewaysCount; // trash comment
    mApiRest->getGateways(); // trash comment
}

void DevManager::onDeviceAdd(const QString &devEUI)
{
    qInfo() << "Device" << devEUI << device(devEUI)->name() << "added to Chirpstack.";
    mAddedDevicesCount ++;
    if( mAddedDevicesCount == mAddingDevicesCount ) {
        qInfo() << "Added (ABP)" << mAddedDevicesCount << "devices done!";
    }

    mApiRest->getDeviceAddress(devEUI);
}


// Obtain and store device addres and call activate device
void DevManager::onDeviceAddress(const QString &devEUI, const QString &devAddr)
{
    if( !mDevsMapJson.contains(devEUI) ) {
        qWarning() << "Device" << devEUI << " is missing, but address obtained:" << devAddr;
        return;
    }

    LoraDevSim* dev = device(devEUI);

    if( nullptr == dev) {
        qWarning() << "Device" << devEUI << " missing in the herd";
        return;
    }

    bool isOk = false;
    uint32_t a = devAddr.toUInt(&isOk, 16);

    if( !isOk) {
        qWarning() << "Device" << devEUI << device(devEUI)->name() << " address invalid number:" << devAddr << a;
        return;
    }

    dev->setAddress(QByteArray::fromHex( devAddr.toLatin1() ));

    qInfo() << "Device" << devEUI << " address obtained:" << devAddr;

    mApiRest->activateDevice(devEUI, devAddr, dev->appSKey().toHex(), dev->nwkSKey().toHex());
}

void DevManager::onDeviceActivationStatus(const QString &devEUI, bool isActivated)
{
    if( isActivated ) {
        qInfo() << "Device" << devEUI << " already active";
        onDeviceActivated(devEUI);
    }else {
        LoraDevSim* dev = device(devEUI);
        qInfo() << "Device not active" << devEUI << ". Activating...";
        mApiRest->activateDevice(devEUI, dev->addrHex(), dev->akeyHex(), dev->nkeyHex());
    }
}

void DevManager::onDeviceActivated(const QString &devEUI)
{
    LoraDevSim* dev = device(devEUI);
    qInfo() << "Device" << devEUI << dev->name() << "activate with address:" << dev->addr().toHex();

    dev->activate();

    // Emit signal
    emit deviceActivated(dev);

    mActivatedDevicesCount++;
    if( mDevsMapJson.count() == mActivatedDevicesCount ) {
        qInfo() << "Active" << mActivatedDevicesCount << "devices done!";
        onDevicesReady(true);
    }
}

void DevManager::onDeviceDel(const QString &devEUI)
{
    qInfo() << "Device" << devEUI << "deleted from Chirpstack.";

    mDeletedDevicesCount++;
    if( mDeletedDevicesCount == mDeletingDevicesCount ) {
        qInfo() << "Deleted" << mDeletingDevicesCount << "devices done!";
    }

}



bool DevManager::syncDevices(const QByteArray &jsonList, QList<LoraDevSim *> devs, Gateway* edge )
{
    mEdge = edge;
    mAddingDevicesCount = 0;
    mDeletingDevicesCount = 0;
    mAddedDevicesCount = 0;
    mDeletedDevicesCount = 0;
    mActivatedDevicesCount = 0;
    mCollarsCount = 0;
    mBolusesCount = 0;

    mDevicesList = devs;
    QJsonParseError err;
    QJsonDocument jdoc = QJsonDocument::fromJson( jsonList, &err );
    if( QJsonParseError::NoError != err.error ) {
        qCritical() << "DevManager::syncDevices error:" << err.errorString() << err.offset;
        QString jsonListStr = QString::fromUtf8(jsonList);
        qDebug() << jsonListStr;
    }

    mDevicesJson = jdoc.array();

    mDevsMapJson.clear();

    mDevicesMap.clear();
    for( LoraDevSim* dev: devs) {
        mDevicesMap[dev->eui().toHex()] = dev;
        dev->setGateway(mEdge);
        if( dev->isBolus() ) {
            mBolusesCount++;
        }else
        if( dev->isCollar()) {
            mCollarsCount++;
        }
    }

    // Create a map with devices by their DevEUI
    int index = 0;
    for( const auto& jsonElement: mDevicesJson ) {
        QJsonObject jobj = jsonElement.toObject();
        QString key = jobj["devEui"].toString();

        DevsMapValue val;
        val.mIndex = index ++;

        mDevsMapJson[key] = val;
    }

    mState = States::GetDevicesCount;
    mApiRest->getDevices();

    return true;
}


LoraDevSim *DevManager::device(const QString &devEUI)
{
    if( !mDevicesMap.contains(devEUI) ) {
        return nullptr;
    }

    return mDevicesMap[devEUI];
}

QString DevManager::deviceName(const QString &eui)
{
    LoraDevSim* dev = device(eui);
    if( dev ) {
        return dev->name();
    }

    return QString();
}

bool DevManager::sendMessageRest(const QString &eui, const QByteArray &msg)
{
    LoraDevSim* dev = device(eui);

    if( !dev ) {
        qCritical() << "REST sending to unknown device:" << msg;
        return false;
    }

    qInfo() << "REST Sending to device:" << dev->name() << msg;
    mApiRest->sendDeviceMessage(eui, msg, dev->fport());
    return true;
}

bool DevManager::sendMessageMqtt(const QString &eui, const QByteArray &msg)
{
    LoraDevSim* dev = device(eui);

    if( !dev ) {
        qCritical() << "MQTT sending to unknown device:" << msg;
        return false;
    }

    int dr = bytesByDataRate(dev->dataRate());
    if( msg.size() > dr ){
        qWarning() << "Msg to device" << dev->name() << msg.size() << " bytes is bigger than stadart of " << dr << "for DR" << dev->dataRate();
    }

    qInfo() << "MQTT Sending to device:" << dev->name() << msg;
    return mApiMqtt->sendMessage(eui, msg);
}

void DevManager::onDevicesReady(bool isStore)
{
    if( mIsSimulation ) {
        Q_ASSERT(mEdge);
    }

    mIsDevicesReady = true;
    gMainWindow->onDevicesReady(isStore);

    if( mIsSimulation ) {
        // Start gateway only if it's simulation mode
        mEdge->start();
    }

    if( mApiMqtt->isConnected() ) {
        subscribeToDevicesUp();
        // mApiMqtt->subscribeToLog();
    }
}

void DevManager::onGateways(const QJsonObject &jobj)
{
    if( mIsSimulation ) {
        Q_ASSERT(mEdge);
    }

     int count = jobj["totalCount"].toInt();

    if( States::GetGatewaysCount == mState ) {
         if( count < 1 ) {
            qCritical() << "*** No Gateway registered for tenant" << mApiRest->tenantId();
            return;
         }

        mState = States::GetGatewaysList;
        mApiRest->getGateways(count);
        return;
    }

    Q_ASSERT(States::GetGatewaysList == mState);

    QJsonArray array = jobj["result"].toArray();

    qDebug() << "Gateways from chirpstack count:" << count;

    if( mIsSimulation ) {
        bool hasGateway = false;
        for( const auto& jsonElement: array ) {
            QJsonObject jobj = jsonElement.toObject();
            QString gatewayId = jobj["gatewayId"].toString();
            qDebug() << jobj["name"].toString() << gatewayId;
            if( mEdge->id() == gatewayId ) {
                hasGateway = true;
            }
        }

        if( !hasGateway) {
            qCritical() << "*** Gateway" << mEdge->id()
                        <<" not registered for tenant" << mApiRest->tenantId()
                        << "Please add it to Chirpstack UI!";
        }else {
            qDebug() << "Proper Gateway found!" << mEdge->id();
        }
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Here receiving messages from devices
//////////////////////////////////////////////////////////////////////////////////////////
///
void DevManager::onDeviceMessageMqtt(const QJsonObject& jobj)
{
    QByteArray addr = QByteArray::fromHex( jobj["devAddr"].toString().toUtf8() );
    LoraDevSim* dev = findByAddress(addr);

    if( !dev ) {
        qCritical() << "DevManager received message from unknown device:" << addr;
        return;
    }

    dev->updateLastSeen();

    QByteArray msg = QByteArray::fromBase64( jobj["data"].toString().toUtf8());

    if( msg.size() < Protocol::Collar::sizeSmall() ) {
        qCritical() << "Device" << dev->eui() << "error! Message too small:" << jobj;
        return;
    }

    // Read RX params
    QJsonArray rxInfo = jobj["rxInfo"].toArray();
    if(!rxInfo.isEmpty()) {
        QJsonObject rxInfoObj = rxInfo[0].toObject();
        if( !rxInfoObj.isEmpty()) {
            dev->setRxInfo(rxInfoObj["rssi"].toDouble(), rxInfoObj["snr"].toDouble());
        }
    }

    if( dev->isCollar() ) {
        Protocol::Collar::Event event = static_cast<Protocol::Collar::Event>(msg[0]);
        // const uint8_t* data = (uint8_t*)(msg.data()+1);
        //uint32_t count = Protocol::readUint32(data, 1);

        Protocol::Collar package;
        package.fromByteArray((const uint8_t*)msg.data());

        QString timeStamp = QDateTime::currentDateTime().toString("HH:mm dd.MM.yy");

        switch(event) {
            // TODO:
/*
        case Protocol::Collar::Event::FenceOn:
            mDevicesMapFence[dev->eui()] = true;
            // uint32_t count = Protocol::readUint32(data, 1);
            break;
        case Protocol::Collar::Event::FenceOff:
            mDevicesMapFence[dev->eui()] = false;
            break;
*/
        case Protocol::Collar::Event::Small:
            mMsgLog << dev->name() << ":"
                    << timeStamp
                    << "Bat:" << package.mBattery
                    << "rssi:" << dev->rxInfo().rssi() << "snr:" << dev->rxInfo().snr() << "ss:" << ((Collar*)dev)->signalStrength();
            break;
        case Protocol::Collar::Event::Full:
            mMsgLog << QStringLiteral(u"\u2316") << dev->name() << ":"
                    << timeStamp
                    << QString( "%1,%2").arg(package.decodeLat()).arg(package.decodeLon())
                    << "Bat:" << package.mBattery
                    << "rssi:" << dev->rxInfo().rssi() << "snr:" << dev->rxInfo().snr() << "ss:" << ((Collar*)dev)->signalStrength();
            break;
        }

    }

}

// 1 byte message type
// 1 byte points count
// 8 bytes geo center
// n * 4 bytes fence offset points
bool DevManager::setupFence(const QGeoCoordinate& center,
                            const QVector<QGeoCoordinate> &coords)
{
// TODO:

/*
    Q_ASSERT(coords.count() <= VIRTUAL_FENCE_MAX_POINTS);

    int dataSize = 1 + 1 + 2*sizeof(uint32_t) + coords.count() * 2 * sizeof(int16_t);
    QByteArray ba(dataSize, 0);
    uint8_t* data = reinterpret_cast<uint8_t*>(ba.data());
    data[0] = static_cast<uint8_t>(Protocol::Collar::Event::SetupFence);
    data[1] = coords.count();
    Protocol::writeUint32(Protocol::encodeLat(center.latitude()), data, 2);
    Protocol::writeUint32(Protocol::encodeLon(center.longitude()), data, 2 + sizeof(uint32_t));

    int offset = 2 + 2*sizeof(uint32_t);
    for( uint32_t i = 0; i < coords.count(); i ++) {
        // qInfo() << coords[i]; // trash
        offset = Protocol::writeInt16( Protocol::encodeCoordOffset(coords[i].latitude(), center.latitude()), data, offset );
        offset = Protocol::writeInt16( Protocol::encodeCoordOffset(coords[i].longitude(), center.longitude()), data, offset );
    }

    for( LoraDevSim* dev: mDevicesList) {
        if( dev->isCollar() ) {
            // sendMessageRest(dev->eui(), ba);
            sendMessageMqtt(dev->eui().toHex(), ba);
        }
    }

    mState = States::SetupFence;
    mSetupDevicesCount = 0;

    return true;
*/
    return false;
}

LoraDevSim *DevManager::findByAddress(const QByteArray &address)
{
    if( address.isEmpty() ) {
        return nullptr;
    }

    for( LoraDevSim* dev: mDevicesList) {
        if( dev->addr() == address ) {
            return dev;
        }
    }

    return nullptr;
}

LoraDevSim *DevManager::findByAddressBT(const QString &address)
{
    if( address.isEmpty() ) {
        return nullptr;
    }

    for( LoraDevSim* dev: mDevicesList) {
        if( dev->addrBT() == address ) {
            return dev;
        }
    }

    return nullptr;
}

int DevManager::getDevicesFenceStatus(bool isOn)
{
    int count = 0;

    for(QString eui:mDevicesMapFence.keys()) {
        if( isOn ) {
            if( mDevicesMapFence[eui] ) count ++;
        }else {
            if( !mDevicesMapFence[eui] ) count ++;
        }
    }

    return count;
}

void DevManager::onConnectedMqtt()
{
    if( mIsDevicesReady ) {
        subscribeToDevicesUp();
    }
}
