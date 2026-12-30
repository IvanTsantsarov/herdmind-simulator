#include "mqtt.h"
#include "simtools.h"
#include "defines_settings.h"


Mqtt::Mqtt(const QSettings &settings, QObject *parent)
    : QObject{parent}, mClient{this}
{
    mAddr = SimTools::readStringSettingsValue(settings, MQTT_SECTION,"address");
    mPort = SimTools::readIntSettingsValue(settings, MQTT_SECTION,"port");
    mAppId= SimTools::readStringSettingsValue(settings, CHIRPSTACK_SECTION,"appId");

    QString userName = SimTools::readStringSettingsValue(settings, MQTT_SECTION,"username");
    QString password = SimTools::readStringSettingsValue(settings, MQTT_SECTION,"password");

    if( !userName.isEmpty() ) {
        mClient.setUsername(userName);
    }

    if( !password.isEmpty() ) {
        mClient.setPassword(password);
    }

    // From docker-compose: mosquitto exposes 1883 to host
    mClient.setHostname(mAddr);
    mClient.setPort(mPort);

    connect(&mClient, &QMqttClient::connected, this, &Mqtt::onConnected );

    connect(&mClient, &QMqttClient::disconnected, this, [=]() {
        qInfo() << "MQTT disconnected:" << mAddr << ":" << mPort;

        // reconnect if once connected
        if( mIsAlreadyConnected ) {
            qInfo() << "MQTT trying to reconnect:" << mAddr << ":" << mPort;
            connectToHost();
        }
    });

    connect(&mClient, &QMqttClient::errorChanged,
            this,
            [=](QMqttClient::ClientError error) {
                qCritical() << "MQTT error:" << error << mClient.error();
            });

    connect(&mClient, &QMqttClient::messageReceived,
            this, &Mqtt::onMessageReceived);

    connect(&mClient, &QMqttClient::messageSent,
            this, &Mqtt::onMessageSent);

    connect(&mClient, &QMqttClient::messageStatusChanged,
            this, &Mqtt::onMessageStatusChanged);
}

Mqtt::~Mqtt()
{
    mIsDestructing = true;
}

void Mqtt::connectToHost()
{
    qInfo() << "Mqtt connecting to host:" << mAddr << ":" << mPort << "...";
    mClient.connectToHost();
}

bool Mqtt::subscribe(const QString &topic)
{
    QMqttSubscription* subscription = mClient.subscribe(topic, 0);
    if( !mTopics.contains(topic)) {
        mTopics.append(topic);
    }

    if (!subscription) {
        qCritical() << "Mqtt subscription failed to:"<< topic;
        return false;
    }

    mSubscribtions.append(subscription);

    qDebug() << "Mqtt subscribtion sent:" << topic;

    // Connect to subscription stateChanged signal
    connect(subscription, &QMqttSubscription::stateChanged, this, [&,subscription](QMqttSubscription::SubscriptionState state){
        switch(state) {
        case QMqttSubscription::Unsubscribed:
            qInfo() << "Mqtt Subscription unsubscribed:" << subscription->topic();
            break;
        case QMqttSubscription::Subscribed:
            qInfo() << "Mqtt Subscription active:" << subscription->topic();
            break;
        case QMqttSubscription::Error:
            qCritical() << "Mqtt Subscription error:" << subscription->reason();
            break;
        default:
            qInfo() << "Mqtt Subscription pending..." << subscription->topic();
            break;
        }
    });

    return true;
}

bool Mqtt::subscribeToDeviceUpDown(const QString &eui)
{
    QString topic = QString("application/%1/device/%2/event/up").arg(mAppId).arg(eui);
    if( !subscribe(topic)) {
        return false;
    };

    topic = QString("application/%1/device/%2/event/down").arg(mAppId).arg(eui);
    if( !subscribe(topic)) {
        return false;
    };

    return true;
}

bool Mqtt::subscribeToLog()
{
    if( !subscribe("application/+/device/+/event/ack")) {
        return false;
    };

    if( !subscribe("application/+/device/+/event/log")) {
        return false;
    };

    return true;
}

quint32 Mqtt::publish(const QString &topic, const QByteArray &content)
{
    quint32 id = mClient.publish( topic, content, 1, false );

    Message msg;
    if( 0 == id) {
        qCritical() << "Mqtt:publish: Message with zero ID is not tracked";
        return 0;
    }

    if( mMessages.contains(id)) {
        qCritical() << "Mqtt:publish: Message with this ID already exists in the mMessages:" << id;
    }else {
        mMessages[id] = msg;
    }

    return id;
}

void Mqtt::onConnected()
{
    qInfo() << "MQTT connected:" << mAddr << ":" << mPort;
    emit connected();
#ifdef ONPC
    // gMainWindow->onMqttConnected();
#endif

    // if already connected = resubscribe to all topics
    if( mIsAlreadyConnected ) {
        for(const QString& topic:mTopics) {
            subscribe(topic);
        }
    }

    mIsAlreadyConnected = true;
}

void Mqtt::onMessageSent(quint32 id)
{
    if( mIsDestructing ) {
        return;
    }
    if( !mMessages.contains(id) ) {
        return;
    }

    Message& msg = mMessages[id];
    // qDebug() << "Mqtt message from" << msg.mTime.toString("[hh:mm:ss.zzz]") << "received by the broker";
    msg.mStatus = Message::Status::Sent;
}

void Mqtt::onMessageReceived(const QByteArray &message, const QMqttTopicName &topic)
{
    qDebug() << "onMessageReceived" << topic.name() << message;
    emit messageReceived( message, topic.name() );
}


void Mqtt::onMessageStatusChanged(qint32 id, QMqtt::MessageStatus s, const QMqttMessageStatusProperties &properties)
{
    QString statusStr;
    switch(s) {
    case QMqtt::MessageStatus::Unknown: statusStr = "Unknown"; break;
    case QMqtt::MessageStatus::Published: statusStr = "Published"; break;
    case QMqtt::MessageStatus::Acknowledged: statusStr = "Acknowledged"; break;
    case QMqtt::MessageStatus::Received: statusStr = "Received"; break;
    case QMqtt::MessageStatus::Released: statusStr = "Released"; break;
    case QMqtt::MessageStatus::Completed: statusStr = "Completed"; break;
    }

    // qDebug() << "Mqtt Message status changed ID:" << id << "to:" << statusStr << "(" << (int)s << ")";

    updateMessages();
}

void Mqtt::updateMessages()
{

    if( mIsDestructing) {
        // do not process messages if destructor is called
        return;
    }

    int sending = 0;
    int sent = 0;
    int failed = 0;

    QList<quint32> ids = mMessages.keys();
    for( quint32 id: ids) {
        Message& m = mMessages[id];
        switch (m.mStatus) {
        case Message::Status::Sending :
            sending ++;
            break;
        case Message::Status::Sent :
            sent ++;
            mMessages.remove(id);
            break;
        case Message::Status::Failed :
            failed ++;
            break;
        default:
            break;
        }
    }

    if( failed ) {
        qDebug() << "Mqtt client sending:" << sending << "sent:" << sent << "failed:" << failed;
    }
}
