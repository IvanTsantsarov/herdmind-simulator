#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "animal.h"
#include <QMainWindow>
#include <QSettings>
#include <QElapsedTimer>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class Scene;
class SceneView;
class Herd;
class Meadow;
class FocusAnim;
class Network;
class SimTools;
class ApiRest;
class DevManager;
class DialogConsole;
class DialogDeviceMsg;
class DialogCollarSim;
class DialogSettings;
class Media;

class MainWindow : public QMainWindow
{
    Q_OBJECT

    const bool mIsSimulation;

    SimTools* mTools = nullptr;
    Scene* mScene = nullptr;
    Herd* mHerd = nullptr;
    Meadow* mMeadow = nullptr;
    QTimer mUpdateTimer;
    SceneView* mSceneView;
    QTimer* mReminder = nullptr;
    Network* mNetwork = nullptr;
    DevManager* mDevManager = nullptr;
    Media* mMedia = nullptr;

    DialogConsole* mConsole = nullptr;
    DialogDeviceMsg* mDevMsg = nullptr;
    DialogCollarSim* mDlgCollar = nullptr;
    DialogSettings* mDlgSettings = nullptr;

    QSettings& mEnv;
    const QSettings &mSettings;

    bool mIsCreated = false;
    bool create(bool isLoad, const QString &dir = "./");
    void closeEvent(QCloseEvent* e);

    bool mIsFenceSetup = false;

    void updateFenceButtons();

    bool syncDevices();

    bool mCountPercentageRecalc = false;
    bool mCountPercentageToggled = false;

public:
    MainWindow(bool isSim, QSettings &env, QSettings &settings, bool isExternalSettings, QWidget *parent = nullptr);
    ~MainWindow();

    inline bool isSimulation(){ return mIsSimulation; }

    void initGenerationUI();

    inline Herd* herd(){ return mHerd; }
    inline Meadow* meadow(){ return mMeadow; }
    inline DevManager* devManager(){ return mDevManager; }
    inline Network* network(){ return mNetwork; }
    inline SimTools* tools(){ return mTools; }

    // void onMqttConnected();
    void onError(const QString &err);
    void onConsoleClose();
    void onDeviceMsgClose();
    void onDlgCollarClose();
    void onDlgSettingsChanged();
    void setStatus(const QString& txt);
    void onDeviceMessage(const QString& devEUI, const QJsonObject &jobjResponse);
    void onDevicesReady(bool isStore);
    inline DialogConsole* console(){ return mConsole; }
    void errorMsgBox(const QString& msg);
    void infoMsgBox(const QString& msg);
    bool question(const QString& msg);
    void onSceneItemSelected();

    bool registerCollar(Animal* animal, const QString& euiHex, const QString& akeyHex, const QString& nkeyHex);

    void reload();
    bool storeHerd();
    DialogCollarSim* dlgCollar(){ return mDlgCollar; }
    bool playSound(const QString& name);
    bool playSoundRes(const QString& name);


protected:
    void moveEvent(QMoveEvent *);
    void resizeEvent(QResizeEvent *);
private:
    Ui::MainWindow *ui;
private slots:
    void onUpdate();
    void on_btnGenerate_clicked();
    void onRowClicked(int row, int column);
    void on_checkShepard_toggled(bool checked);
    void on_checkParamsHerding_toggled(bool checked);
    void on_checkParamsG_toggled(bool checked);
    void on_btnLoad_clicked();
    void on_actionConsole_toggled(bool arg1);
    void on_actionDeviceMsg_toggled(bool arg1);
    void on_btnRefill_clicked();
    void on_checkGrowingMeadow_toggled(bool checked);
    void on_btnShowInfo_toggled(bool checked);
    void on_btnCopyCenter_clicked();
    void on_actionSave_triggered();
    void on_actionLoad_triggered();
    void on_btnUnitTest_clicked();
    void on_checkPastureGenParams_toggled(bool checked);
    void on_checkFenceAdd_checkStateChanged(const Qt::CheckState &state);
    void on_btnFenceRemoveLast_clicked();
    void on_btnPause_toggled(bool checked);
    void on_actionScene_UI_toggled(bool is);
    void on_actionReset_triggered();
    void on_checkFence_toggled(bool is);
    void on_btnAdd_clicked();
    // void on_btnClearCount_clicked();
    void on_actionDlgCollar_triggered();
    void on_actionSettings_triggered();
    void on_spinFemalesCount_valueChanged(int);
    void on_spinMalesCount_valueChanged(int);
    void on_spinMalesPercentage_valueChanged(int);
    void on_spinFemalesPercentage_valueChanged(int);
    void on_radioAnimalsCount_toggled(bool checked);
    void on_radioAnimalsPercentage_toggled(bool checked);
    void on_spinAnimalsCount_valueChanged(int count);
    void on_actionGenerate_image_array_triggered();
};

extern MainWindow* gMainWindow;
#endif // MAINWINDOW_H

