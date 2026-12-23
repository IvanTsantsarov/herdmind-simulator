QT       += core gui widgets positioning network mqtt serialport bluetooth multimedia

CONFIG += c++17

DEFINES += ONPC

CONFIG(debug, debug|release) {
# DEBUG
}

CONFIG(release, debug|release) {
# RELEASE
}


win32 {
    # Add path to your .lib files
    # LIBS += -L"$$PWD/libs/windows"
    LIBS += "C:\dev\OpenSSL\lib\VC\x64\MT\libcrypto.lib"


    # Link the library (e.g., mylib.lib)
    # LIBS += -l

    # Optional: Windows-specific headers
    #INCLUDEPATH += "$$PWD/include/windows"
    INCLUDEPATH += "C:\dev\OpenSSL\include"
}

unix:!macx {
    # Disable warnings
    # QMAKE_CXXFLAGS += -Wclazy-qstring-arg
    QMAKE_CXXFLAGS_WARN_ON += -Wno-unused-parameter

    # Add path to your .so or .a files
    #LIBS += -L"$$PWD/libs/linux"

    # Link OpenSSL
    LIBS += -lcrypto

    # Link the library (e.g., libmylib.so -> omit 'lib' and '.so')
    #LIBS += -lmylib

    # Embed the runtime search path so the executable finds the .so at runtime
    #QMAKE_RPATHDIR += "$$PWD/libs/linux"

    # Optional: Linux-specific headers
    #INCLUDEPATH += "$$PWD/include/linux"
}


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    animal.cpp \
    animal_names.cpp \
    apimqtt.cpp \
    apirest.cpp \
    apirest_response.cpp \
    devmanager.cpp \
    dialogconsole.cpp \
    dialogdevicemsg.cpp \
    dialoginitial.cpp \
    dialogregisteranimal.cpp \
    dialogsettings.cpp \
    grpc.cpp \
    hardware/animatedicons.cpp \
    hardware/bluetooth.cpp \
    hardware/collar//battery.cpp \
    hardware/bolus/accel.cpp \
    hardware/bolus/bolus.cpp \
    hardware/bolus/loradev_bolus.cpp \
    hardware/collar/ble.cpp \
    hardware/collar/button.cpp \
    hardware/collar/cli.cpp \
    hardware/collar/collar.cpp \
    hardware/collar/collar_gps.cpp \
    hardware/collar/collar_hw.cpp \
    hardware/collar/geometry.cpp \
    hardware/collar/gps.cpp \
    hardware/collar/led.cpp \
    hardware/collar/lights.cpp \
    hardware/collar/memory.cpp \
    hardware/collar/radiolib_erros.cpp \
    hardware/collar/res.cpp \
    hardware/collar/shock.cpp \
    hardware/collar/signaling.cpp \
    hardware/collar/sound.cpp \
    hardware/collar/timer.cpp \
    hardware/dialogcollarsim.cpp \
    hardware/collar/screen.cpp \
    hardware/dialogcollarsim_conn.cpp \
    hardware/gateway/gateway.cpp \
    hardware/loradev_sim.cpp \
    hardware/tools.cpp \
    herd.cpp \
    herd_simulation.cpp \
    log.cpp \
    main.cpp \
    mainwindow.cpp \
    mainwindow_simulation.cpp \
    meadow.cpp \
    media.cpp \
    mqtt.cpp \
    network.cpp \
    os.cpp \
    scene.cpp \
    sceneview.cpp \
    shepherd.cpp \
    simtimer.cpp \
    simtools.cpp

HEADERS += \
    animal.h \
    apimqtt.h \
    apirest.h \
    chirpstack.h \
    defines_settings.h \
    devmanager.h \
    dialogconsole.h \
    dialogdevicemsg.h \
    dialoginitial.h \
    dialogregisteranimal.h \
    dialogsettings.h \
    grpc.h \
    hardware/animatedicons.h \
    hardware/arduino.h \
    hardware/bluetooth.h \
    hardware/collar/battery.h \
    hardware/bolus/accel.h \
    hardware/bolus/bolus.h \
    hardware/bolus/includes.h \
    hardware/bolus/loradev.h \
    hardware/bolus/loradev_bolus.h \
    hardware/collar/ble.h \
    hardware/collar/button.h \
    hardware/collar/cli.h \
    hardware/collar/collar.h \
    defines.h \
    hardware/collar/collar_hw.h \
    hardware/collar/defines.h \
    hardware/collar/geometry.h \
    hardware/collar/gps.h \
    hardware/collar/led.h \
    hardware/collar/lights.h \
    hardware/collar/memory.h \
    hardware/collar/res.h \
    hardware/collar/shock.h \
    hardware/collar/signaling.h \
    hardware/collar/sound.h \
    hardware/collar/timer.h \
    hardware/dialogcollarsim.h \
    hardware/collar/screen.h \
    hardware/defines.h \
    hardware/gateway/gateway.h \
    hardware/collar/loradev.h \
    hardware/loradev_def.h \
    hardware/loradev_sim.h \
    hardware/protocol.h \
    hardware/tools.h \
    herd.h \
    log.h \
    macros_str.h \
    mainwindow.h \
    meadow.h \
    media.h \
    mqtt.h \
    network.h \
    os.h \
    scene.h \
    sceneview.h \
    shepherd.h \
    simtimer.h \
    simtools.h

FORMS += \
    dialogconsole.ui \
    dialogdevicemsg.ui \
    dialoginitial.ui \
    dialogregisteranimal.ui \
    dialogsettings.ui \
    hardware/dialogcollarsim.ui \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    README.md \
    bolus_chirpstack.js \
    collar_chirpstack.js \
    deploy.sh \
    deploy_cmake/CMakeLists.txt \
    res/battery_0.pixil \
    res/battery_0.png \
    res/battery_100.pixil \
    res/battery_100.png \
    res/battery_20.png \
    res/battery_40.png \
    res/battery_60.png \
    res/battery_80.png \
    res/battery_no.pixil \
    res/battery_no.png \
    res/cut.mp3 \
    res/environment.ini \
    res/idle.pixil \
    res/idle.png \
    res/lora.png \
    res/pos.pixil \
    res/pos.png \
    res/pos2.pixil \
    res/radar.svg \
    res/rest.pixil \
    res/rest.png \
    res/satellite.pixil \
    res/satellite_no.pixil \
    res/satellite_no.png \
    res/sattelite_no.pixil \
    res/sattelite_no.png \
    res/set-clock.svg \
    res/settings.ini \
    res/settings_external.ini \
    res/start.mp3 \
    res/tower.pixil \
    res/tower.png \
    res/trace.pixil \
    res/track.pixil \
    res/track.png \
    trash.txt

RESOURCES += \
    res/res.qrc
