#include <QSettings>
#include <QMessageBox>
#include <QApplication>
#include <QFile>
#include <QDir>

#include "simtimer.h"
#include "mainwindow.h"
#include "dialogconsole.h"
#include "simtools.h"

#include "defines.h"
#include "defines_settings.h"

#include "dialoginitial.h"

#include "log.h"

#define ENVIRONMENT_INI "environment.ini"


Log gLog("system", false, false);


SimTimer gSimTimerObject;
SimTools* gSimTools = nullptr;

QtMessageHandler gOoriginalHandler = nullptr;

void gMessagehHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    Q_UNUSED(context);
    if( !gMainWindow || !gMainWindow->console() ) {
        if( gOoriginalHandler ) {
            gOoriginalHandler(type, context, msg);
        }
        return;
    }

    DialogConsole* console = gMainWindow->console();

    switch (type) {
    case QtDebugMsg:
        if( console->isDebugInfo() ) {
            console->debug(msg);
        }
        gLog << "DBG:" << msg;
        break;
    case QtInfoMsg:
        console->info(msg);
        gLog << "INF:" << msg;
        break;
    case QtWarningMsg:
        console->warning(msg);
        gLog << "WAR:" << msg;
        break;
    case QtCriticalMsg:
        console->error(msg);
        gMainWindow->onError(msg);
        gLog << "ERR:" << msg;
        break;
    case QtFatalMsg:
        console->fatal(msg);
        gMainWindow->errorMsgBox(msg);
        gLog << "FAT:" << msg;
        break;
    }
}

int main(int argc, char *argv[])
{
    if( !gLog.create(false)) {
        printf("\n*** Log fatal error. Bye! ***\n");
        return -1;
    }

    gLog << "edno" << "dve" << "tri";

    gOoriginalHandler = qInstallMessageHandler(gMessagehHandler);

    gLog << "4etiri" << "pet" << "shes";

    CLI::initCommands();

    // restore environemnt
    if( !SimTools::fileExists(ENVIRONMENT_INI) ) {
        if( !SimTools::fileRestoreResources(ENVIRONMENT_INI) ) {
            qWarning() << "Cannot restore file" << ENVIRONMENT_INI;
        }
    }

    QDir currentDir = QDir::current();
    if( !currentDir.exists(SAVE_DIR) ) {
        if( !currentDir.mkdir(SAVE_DIR) ) {
            qWarning() << "Cannot create save directory:" << SAVE_DIR;
        }
    }


    QApplication a(argc, argv);

    qInfo() << "Gegga herdmind simulator v. " << VERSION;
    qInfo() << "Compilation time:" << QString("%1T%2").arg(__DATE__).arg(__TIME__);
    qInfo() << "by Ivan Tsantsarov " << 2025;
    qInfo() << "Qt version:" << qVersion();
    qInfo() << "Current dir:" << QDir::current().absolutePath();
    qInfo() << "Executable:" << QDir::currentPath();

    a.setWindowIcon(QIcon(":/gegga_logo.png"));

    if( !SimTools::fileRestoreResources(SETTINGS_NAME) ) {
        return 1;
    }

    if( !SimTools::fileRestoreResources(SETTINGS_NAME_EXTERNAL) ) {
        return 2;
    }

    QSettings env(ENVIRONMENT_INI);
    DialogInitial dlgInit(env);
    dlgInit.exec();

    if( !dlgInit.isOk() )  {
        return 0;
    }


    QString settingsName = dlgInit.isLocal() ? SETTINGS_NAME : SETTINGS_NAME_EXTERNAL;

    Q_ASSERT( QFile::exists(settingsName) );

    // TODO: Messagebox to ask external
    QSettings settings(settingsName, QSettings::IniFormat);

    gSimTools = new SimTools(settings);

    MainWindow w(dlgInit.isSimulation(),env,settings);
    w.show();

    return a.exec();
}
