#include <QDateTime>
#include "loradev_sim.h"
#include "hardware/collar/defines.h"
#include "loradev_def.h"
#include "gateway/gateway.h"
#include "hardware/tools.h"
#include "../simtools.h"
#ifdef ONPC

#define SIMNODE_SENDING_DURATION 2000
#define FCtrl_ACK_bit (1 << 5)

uint32_t LoraDevSim::NODE_ADDR = 1000;

LoraDevSim::LoraDevSim(bool isSimulation,
                       const QString &name,
                       Profile profile,
                       int updateInterval,
                       int sendInterval,
                       const QByteArray& devEui,
                       const QByteArray& aSKey,
                       const QByteArray& nSKey
                       , const QByteArray &addrBT)
    : QObject(nullptr), mIsSimulation(isSimulation), mUpdateInterval(updateInterval), mSendInterval(sendInterval)
{
    mName = name;
    mProfile = profile;
    mFPort = LORA_FPORT;
    mDevEUI = devEui.size() ? devEui : QByteArray::fromHex( SimTools::genHex(EUI_BYTES_LEN) );
    mAppSKey = aSKey.size() ? aSKey : QByteArray::fromHex( SimTools::genAesKey() );
    mNwkSKey = nSKey.size() ? nSKey : QByteArray::fromHex( SimTools::genAesKey() );
    mAddrBT = addrBT;

    QTimer delayTimer;
    delayTimer.singleShot( Tools::rnd(0, sendInterval), this, &LoraDevSim::onTimerStart );
}

void LoraDevSim::setKeysHex(const QString &devEuiHex,
                            const QString &devAddrHex,
                            const QString &aSKeyHex,
                            const QString &nSKeyHex)
{
    mDevEUI = QByteArray::fromHex( devEuiHex.toLatin1() );
    setAddress( QByteArray::fromHex( devAddrHex.toLatin1() ) );
    mAppSKey = QByteArray::fromHex( aSKeyHex.toLatin1() );
    mNwkSKey = QByteArray::fromHex( nSKeyHex.toLatin1() );
}

bool LoraDevSim::setFromJson(const QJsonObject &jobj)
{
    if( !jobj.contains("devEui") ||
        !jobj.contains("devAddr") ||
        !jobj.contains("appSKey")  ||
        !jobj.contains("nwkSKey") ||
        !jobj.contains("addrBT")) {
        return false;
    }

    setKeysHex( jobj["devEui"].toString(),
             jobj["devAddr"].toString(),
             jobj["appSKey"].toString(),
             jobj["nwkSKey"].toString() );

    setAddrStrBT( jobj["addrBT"].toString() );

    return true;
}


void LoraDevSim::updateSendingSimulation(int msec) {
    if( mSendingMsec <= 0 ) {
        return;
    }

    mSendingMsec -= msec;
}



QString LoraDevSim::jsonInfo(const QString& animalName)
{
    if( !animalName.length() ) {
        return QString( "{ \"devEui\":\"%1\","
                        "\"devAddr\":\"%2\","
                        "\"appSKey\":\"%3\","
                        "\"nwkSKey\":\"%4\","
                        "\"addrBT\":\"%5\"}" )
            .arg(mDevEUI.toHex())
            .arg(mDevAddr.toHex())
            .arg(mAppSKey.toHex())
            .arg(mNwkSKey.toHex())
            .arg(mAddrBT);
    }

    return QString( "{ \"name\":\"%1\","
                   "\"devEui\":\"%2\","
                   "\"devAddr\":\"%3\","
                   "\"applicationId\":\"%4\","
                   "\"deviceProfileId\":\"%5\","
                   "\"appSKey\":\"%6\","
                   "\"nwkSKey\":\"%7\","
                    "\"addrBT\":\"%8\" }" )
        .arg(mName)
        .arg(mDevEUI.toHex())
        .arg(mDevAddr.toHex())
        .arg(gSimTools->appId())
        .arg(gSimTools->profileId(mProfile))
        .arg(mAppSKey.toHex())
        .arg(mNwkSKey.toHex())
        .arg(mAddrBT);
}



void LoraDevSim::onTimerStart()
{
    connect( &mTimerUpdate, &QTimer::timeout, this, &LoraDevSim::onTimerUpdate );
    mTimerUpdate.start(mUpdateInterval);

    onSetup();
}

void LoraDevSim::onTimerUpdate()
{
    onUpdate();

    mSendingDelay += mUpdateInterval;

    if( mIsSimulation && (mSendingDelay >= mSendInterval) ) {
        onSend();
        mSendingDelay = 0;
    }
}


void LoraDevSim::sendPackage(void *package, int size)
{
    mSendingMsec = SIMNODE_SENDING_DURATION;
    mReadings ++;
    uplink( QByteArray(static_cast<char*>(package), size) );
}


QByteArray LoraDevSim::cryptPayload(const QByteArray& payload,
                                 quint32 frameCounter,
                                 bool isDownlink,
                                 bool isMacCommand)
{
    QByteArray encrypted = payload;
    int blocks = (payload.size() + 15) / 16;

    for (int i = 0; i < blocks; i++) {

        QByteArray Ai(16, 0x00);

        Ai[0] = 0x01;         // encryption flags
        Ai[5] = isDownlink ? 0x01 : 0x00;         // Dir = uplink

        memcpy(Ai.data() + 6, mDevAddrRev.constData(), 4);


        // for sure on non x86 architecture
        Ai[10] = frameCounter & 0xFF;
        Ai[11] = (frameCounter >> 8) & 0xFF;
        Ai[12] = (frameCounter >> 16) & 0xFF;
        Ai[13] = (frameCounter >> 24) & 0xFF;

        Ai[15] = i + 1;

        QByteArray Si = SimTools::encryptAES( Ai, isMacCommand ? mNwkSKey : mAppSKey );

        for (int j = 0; j < 16; j++) {
            int index = i * 16 + j;
            if (index < encrypted.size())
                encrypted[index] ^= Si[j];
        }
    }

    return encrypted;
}


QByteArray LoraDevSim::calculateMIC(const QByteArray& msg, quint32 fCnt,
                                 bool isDownlink )
{
    QByteArray B0(16, 0x00);

    B0[0] = 0x49;
    B0[5] = isDownlink ? 0x01 : 0x00; // uplink

    memcpy(B0.data() + 6, mDevAddrRev.constData(), 4);

    B0[10] = fCnt & 0xFF;
    B0[11] = (fCnt >> 8) & 0xFF;
    B0[12] = (fCnt >> 16) & 0xFF;
    B0[13] = (fCnt >> 24) & 0xFF;

    B0[15] = static_cast<quint8>(msg.size());

    QByteArray cmacInput = B0 + msg;

    QByteArray fullCmac = SimTools::aesCmac( cmacInput, mNwkSKey );

    return fullCmac.left(4);
}

bool LoraDevSim::uplink(const QByteArray& data)
{
    QByteArray fOpts = mPendingMacAns.left(MaxFOptsLen);
    mPendingMacAns.remove(0, fOpts.size());

    QByteArray encrypted = cryptPayload(data, mFCntUp, false, false);

    QByteArray phy;
    phy.append(static_cast<char>(0x40));  // Unconfirmed Data Up
    phy.append(mDevAddrRev);

    quint8 fCtrl = 0x00;
    if (mIsUplinkReceived) {
        fCtrl |= FCtrl_ACK_bit;
    }
    fCtrl |= static_cast<quint8>(fOpts.size()) & FCtrl_FOptsLen_mask;
    phy.append(static_cast<char>(fCtrl));

    quint16 fCnt16 = mFCntUp & 0xFFFF;
    phy.append(static_cast<char>(fCnt16 & 0xFF));
    phy.append(static_cast<char>((fCnt16 >> 8) & 0xFF));

    // FOpts go here
    phy.append(fOpts);

    // Your app payload still goes on the normal FPort
    phy.append(static_cast<char>(fport()));
    phy.append(encrypted);

    QByteArray mic = calculateMIC(phy, mFCntUp, false);
    phy.append(mic);

    if (mGateway && mGateway->publish(phy)) {
        mFCntUp++;
        mIsUplinkReceived = false;
        return true;
    }

    // Put MAC answers back if publish failed
    mPendingMacAns = fOpts + mPendingMacAns;
    return false;
}

void LoraDevSim::setAddress(const QByteArray &ba)
{
    mDevAddr = ba;
    mDevAddrRev.reserve(ba.size());
    for( auto i = 1; i <= ba.size(); i ++) {
        mDevAddrRev.append( ba[ba.size() - i] );
    }
}

void LoraDevSim::setGateway(Gateway *gw)
{
    mGateway = gw;
    connect(mGateway, &Gateway::downlinkReceived, this, &LoraDevSim::onDownlink );
}


// test it with:
// mosquitto_sub -v -t 'application/+/device/+/command/+'
// mosquitto_sub -v -t 'eu868/gateway/+/command/down'
void LoraDevSim::onDownlink(const QByteArray& phy)
{
    if (phy.size() < 12) {
        return;
    }

    const QByteArray devAddr = phy.mid(1, 4);
    if (devAddr != mDevAddrRev) {
        return;
    }

    quint8 fCtrl = static_cast<quint8>(phy[5]);
    quint8 fOptsLen = fCtrl & 0x0F;

    quint16 fCnt16 =
        static_cast<quint8>(phy[6]) |
        (static_cast<quint8>(phy[7]) << 8);
    quint32 fCnt32 = fCnt16;

    QByteArray mic = phy.right(4);
    QByteArray calculated = calculateMIC(phy.left(phy.size() - 4), fCnt32, true);
    if (calculated != mic) {
        qWarning() << "Invalid downlink MIC for" << mName << mDevAddr.toHex();
        return;
    }

    if (fCtrl & FCtrl_ACK_bit) {
        mIsUplinkReceived = true;
    }

    const int fOptsStart = 8;
    QByteArray fOpts = phy.mid(fOptsStart, fOptsLen);

    // Parse MAC commands in FOpts first
    if (!fOpts.isEmpty()) {
        qDebug() << "MAC commands in FOpts for" <<
            mName << mDevAddr.toHex() << fOpts.toHex();
        onDownlinkDecrypted(fOpts);
    }

    const int micLen = 4;
    const int fPortIndex = fOptsStart + fOptsLen;
    const bool hasFPort = (fPortIndex < phy.size() - micLen);

    if (!hasFPort) {
        mFCntDown = fCnt32 + 1;
        return;
    }

    quint8 fPort = static_cast<quint8>(phy[fPortIndex]);
    QByteArray frmPayload =
        phy.mid(fPortIndex + 1,
                phy.size() - (fPortIndex + 1) - micLen);

    if (frmPayload.isEmpty()) {
        mFCntDown = fCnt32 + 1;
        return;
    }

    bool isMacCommand = (fPort == 0);
    QByteArray decrypted = cryptPayload(frmPayload, fCnt32, true, isMacCommand);

    if (isMacCommand) {
        qDebug() << "MAC commands in FRMPayload for"
                 << mName << mDevAddr.toHex() << decrypted.toHex();
        onDownlinkDecrypted(decrypted);
    } else {
        qInfo() << "Device received:" << mName << decrypted;
        updateLastSeen();
        emit messageReceivedAndDecrypted(mDevAddr, decrypted);
        onReceive( (uint8_t*)decrypted.data(), decrypted.size() );
    }

    mFCntDown = fCnt32 + 1;
}

void LoraDevSim::onDownlinkDecrypted(const QByteArray &raw)
{
    int i = 0;
    while (i < raw.size()) {
        const quint8 cid = static_cast<quint8>(raw[i]);

        switch (cid) {
        case CID_LinkADRReq: {
            if (i + 5 > raw.size()) {
                qWarning() << "Truncated LinkADRReq for" << mName << mDevAddr.toHex();
                return;
            }

            quint8 status = 0x07; // Channel mask ACK + Data rate ACK + TX power ACK

            if (mPendingMacAns.size() + 2 <= MaxFOptsLen) {
                mPendingMacAns.append(static_cast<char>(CID_LinkADRAns));
                mPendingMacAns.append(static_cast<char>(status));
            }

            i += 5;
            break;
        }

        case CID_NewChannelReq: {
            if (i + 6 > raw.size()) {
                qWarning() << "Truncated NewChannelReq for" << mName << mDevAddr.toHex();
                return;
            }

            quint8 status = 0x03; // Data-rate range OK + Channel frequency OK

            if (mPendingMacAns.size() + 2 <= MaxFOptsLen) {
                mPendingMacAns.append(static_cast<char>(CID_NewChannelAns));
                mPendingMacAns.append(static_cast<char>(status));
            }

            i += 6;
            break;
        }

        case CID_RXParamSetupReq: { // RXParamSetupReq
            if (i + 5 > raw.size()) {
                qWarning() << "Truncated RXParamSetupReq for" << mName << mDevAddr.toHex();
                return;
            }

            // status bits:
            // bit0 = Channel ACK
            // bit1 = RX2 data-rate ACK
            // bit2 = RX1 DR offset ACK
            quint8 status = 0x07; // accept all for now

            if (mPendingMacAns.size() + 2 <= MaxFOptsLen) {
                mPendingMacAns.append(char(0x05));
                mPendingMacAns.append(char(status));
            }

            i += 5;
            break;
        }

        case CID_RXTimingSetupReq: { //
            if (i + 2 > raw.size()) {
                qWarning() << "Truncated RXTimingSetupReq for" << mName << mDevAddr.toHex();
                return;
            }

            if (mPendingMacAns.size() + 1 <= MaxFOptsLen) {
                mPendingMacAns.append(char(0x08));
            }

            i += 2;
            break;
        }

        case CID_PingSlotChannelReq: { // Class B only
            if (i + 5 > raw.size()) {
                qWarning() << "Truncated PingSlotChannelReq for" << mName << mDevAddr.toHex();
                return;
            }

            // If you do not implement Class B, better disable Class B in the device profile.
            // For testing, you could still ACK it, but that would be pretending to support Class B.
            quint8 status = 0x03; // frequency + data-rate OK

            if (mPendingMacAns.size() + 2 <= MaxFOptsLen) {
                mPendingMacAns.append(char(0x11));
                mPendingMacAns.append(char(status));
            }

            i += 5;
            break;
        }
        case CID_DevStatusReq: //
        {
            // qDebug() << "DevStatusReq received";
            QByteArray ans;

            ans.append((char)0x06);   // CID (DevStatusAns)
            ans.append((char)255);    // Battery (255 = external power)
            ans.append((char)10);     // Margin (e.g. 10 dB)

            mPendingMacAns.append(ans);
            i++;
            break;
        }

        default:
            qWarning() << "Unsupported MAC CID for" << mName
                       << mDevAddr.toHex()
                       << "cid=0x" << QByteArray::number(cid, 16);
            return;
        }
    }
}

void LoraDevSim::updateLastSeen()
{
    if( !mLastSeen.isValid() ) {
        mLastSeen.start();
        return;
    }
    mLastSeen.restart();
}

bool LoraDevSim::prepareToSleep(uint64_t interval, int pinBtnWake)
{
    return true;
}

bool LoraDevSim::sleep()
{
    return true;
}

LoraDevSim::LastSeenStruct LoraDevSim::lastSeen()
{
    LastSeenStruct ls;

    if( !mLastSeen.isValid() ) {
        return ls;
    }

    qint64 elapsed = mLastSeen.elapsed();
    qint64 sec = elapsed / 1000;
    qint64 mins = sec / 60;
    qint64 hours = mins / 60;
    mins -= hours * 60;
    sec -= hours * 60 + mins * 60;

    ls.hours = hours;
    ls.minutes = mins;
    ls.seconds = sec;
    return ls;
}

QString LoraDevSim::lastSeenInfo()
{
    LastSeenStruct ls = lastSeen();
    if( ls.hours < 0) {
        return "Not seen";
    }

    return QString("%1:%2:%3").arg(ls.hours)
        .arg(QString(ls.minutes < 10 ? "0%1" : "%1").arg(ls.minutes))
        .arg(QString(ls.seconds < 10 ? "0%1" : "%1").arg(ls.seconds));
}

QString LoraDevSim::profileString()
{
    switch(mProfile) {
    case LoraDevSim::Profile::None: return "none";
    case LoraDevSim::Profile::Bolus: return "bolus";
    case LoraDevSim::Profile::Collar: return "colar";
    case LoraDevSim::Profile::Relay: return "relay";
    case LoraDevSim::Profile::Gateway: return "gateway";
    }

    return "unknown";
}

#endif

const char *LoraDevSim::euiHex()
{
    return mDevEUI.toHex().data();

}
QString LoraDevSim::akeyHex()
{
    return mAppSKey.toHex();
}

QString LoraDevSim::nkeyHex()
{
    return mNwkSKey.toHex();
}

void LoraDevSim::setAKey(const uint8_t *src)
{
    mAppSKey = QByteArray((const char*) src, LORA_KEY_LEN);
}

void LoraDevSim::setNKey(const uint8_t *src)
{
    mNwkSKey = QByteArray((const char*) src, LORA_KEY_LEN);
}

void LoraDevSim::setFPortHex(const char *fp)
{
    mFPort = QByteArray(fp, LORA_FPORT_HEX_LEN).toInt();
}

void LoraDevSim::setEuiHex(const char *eui)
{
    mDevEUI = QByteArray::fromHex( QByteArray(eui, LORA_EUI_HEX_LEN) );
}

void LoraDevSim::setNKeyHex(const char* key)
{
    mNwkSKey = QByteArray::fromHex( QByteArray(key, LORA_KEY_HEX_LEN) );
}

void LoraDevSim::setAKeyHex(const char* key)
{
    mAppSKey = QByteArray::fromHex( QByteArray(key, LORA_KEY_HEX_LEN) );
}

void LoraDevSim::setAddrHex(const char *addr)
{
    mAddr = QByteArray::fromHex( QByteArray(addr, LORA_ADDR_HEX_LEN) );
}

QString LoraDevSim::addrHex()
{
    return mAddr.toHex();
}



void LoraDevSim::setAddrStrBT(const char *addr)
{
    mAddrBT = QByteArray(addr, BLE_ADDR_STR_LEN);
}

void LoraDevSim::setAddrStrBT(const QString &addr)
{
    mAddrBT = addr.toLatin1();
}


void LoraDevSim::setAnimalName(const QString& name)
{
    mAnimalName = SimTools::translateCyrilic( name );
}
