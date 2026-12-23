#ifndef DEVMANAGER_H
#define DEVMANAGER_H

#include <QGeoCoordinate>
#include <QSettings>
#include <QJsonArray>

#include "log.h"

class LoraDevSim;
class Gateway;
class ApiRest;
class ApiMqtt;

class DevManager : public QObject
{
    Q_OBJECT

    friend class ApiRest;
    friend class ApiMqtt;

    const bool mIsSimulation;

    enum struct States {
        None = 0,
        GetDevicesCount,
        GetDevicesList,
        GetGatewaysCount,
        GetGatewaysList,
        SetupFence
    };

    States mState = States::None;

    ApiRest* mApiRest = nullptr;
    ApiMqtt* mApiMqtt = nullptr;

    QList<LoraDevSim*> mDevicesList;
    QMap<QString, LoraDevSim*> mDevicesMap;

    // TODO: put this option in the settings file
    bool mIsSkipDevicesFrameCheck = true;

    // array of saved devices in the device.json
    // from previous generation here in the simulator
    QJsonArray mDevicesJson;

    struct DevsMapValue {
        int mIndex;
        bool mIsMissing = true;
    };

    // int is an index in mDevices json array
    QMap<QString, DevsMapValue> mDevsMapJson;

    int mAddingDevicesCount = 0;
    int mDeletingDevicesCount = 0;
    int mAddedDevicesCount = 0;
    int mDeletedDevicesCount = 0;
    int mActivatedDevicesCount = 0;
    int mModifiedDevicesCount = 0;
    bool mIsDevicesReady = false;
    int mSetupDevicesCount = 0;

    QMap<QString, bool> mDevicesMapFence;

    int mCollarsCount = 0;
    int mBolusesCount = 0;

    Gateway *mEdge = nullptr;

    bool mIsSubscribedToDevicesUp = false;
    void subscribeToDevicesUp();

    static int bytesByDataRate(int dr);

    Log mMsgLog;


protected:
    void onDevices(const QJsonObject &jobj);
    void onDeviceAdd(const QString& devEUI);
    void onDeviceDel(const QString& devEUI);
    void onDeviceActivated(const QString& devEUI);
    void onDeviceAddress(const QString& devEUI, const QString& devAddr);
    void onDeviceActivationStatus(const QString& devEUI, bool isActivated);

    void onDevicesReady(bool isStore);
    void onGateways(const QJsonObject &jobj);
    void onDeviceMessageMqtt(const QJsonObject &jobj);

public:
    DevManager(const QSettings& settings , bool isSimulation);
    virtual ~DevManager();
    inline bool isReady(){ return mIsDevicesReady; }
    inline int collarsCount(){ return mCollarsCount; }
    inline int bolusesCount(){ return mBolusesCount; }
    bool syncDevices(const QByteArray &jsonList, QList<LoraDevSim*> devs, Gateway *edge);
    LoraDevSim* device(const QString& eui);
    QString deviceName(const QString& eui);
    QList<LoraDevSim*> devices(){ return mDevicesList; }
    inline int devicesCount(){ return mDevicesList.count(); }
    bool sendMessageRest(const QString& eui, const QByteArray& msg);
    bool sendMessageMqtt(const QString& eui, const QByteArray& msg);
    bool setupFence(const QGeoCoordinate &center, const QVector<QGeoCoordinate>& coords);
    bool addDevice(const QString& str, const QString& eui);

    LoraDevSim* findByAddress(const QByteArray &address );
    LoraDevSim* findByAddressBT(const QString &address );

    int getDevicesFenceStatus(bool isOn);

private slots:
    void onConnectedMqtt();

signals:
    void deviceActivated(LoraDevSim* dev);

};

#endif // DEVMANAGER_H
