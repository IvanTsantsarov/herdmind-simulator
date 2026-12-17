#ifndef DIALOGDEVICEMSG_H
#define DIALOGDEVICEMSG_H


#include <QDialog>
#include <QTableWidgetItem>
#include "hardware/protocol.h"

class LoraDevSim;
class DevManager;
class QTableWidgetItem;

namespace Ui {
class DialogDeviceMsg;
}

class DialogDeviceMsg : public QDialog
{
    Q_OBJECT

    QString getSelectedDeviceEUI();
    DevManager* mDevManager = nullptr;

    QIcon mIconLightOn, mIconLightOff;
    QIcon mIconSoundOn, mIconSoundOff;
    QIcon mIconShockOn, mIconShockOff;
    QIcon mIconPos, mIconBle;
    QIcon mIconTrack, mIconIdle, mIconRest;

    QIcon loadIcon(const QString& iconName);

    void closeEvent(QCloseEvent* e);
    QString currentEUI();

    LoraDevSim *deviceByRow(int row);

    typedef struct DevCon {
        int mRow;
        LoraDevSim* mDev;
        QMetaObject::Connection mConn;
    } DeviceConnection;

    QMap<QByteArray, DevCon> mDevsMap; // dev address, struct DevCon

    void clearConnections();
    bool changeDeviceMsgIcon(int row, Protocol::Collar::Event event, bool isOn);
    void onDeviceMessageAfter(const QByteArray &addr, const QByteArray& msg);
    void addOutput(const QString &txt);
    void onLastSeen(LoraDevSim* dev);
public:
    explicit DialogDeviceMsg(DevManager *devManager, QWidget *parent = nullptr);
    ~DialogDeviceMsg();

    void updateDevices();
    void onResponse(const QString &devEUI, const QJsonObject &jobjResponse);
    void onDeviceMessage(const QByteArray &addr, const QByteArray& msg);

    bool selectCollarByEUI(const QByteArray& addr);


private slots:
    void onDeviceBtnClicked();

    void on_tableDevices_currentItemChanged(QTableWidgetItem *current, QTableWidgetItem *previous);

    void on_btnSend_clicked();


private:
    Ui::DialogDeviceMsg *ui;
};

#endif // DIALOGDEVICEMSG_H
