#pragma once

#include "lora.h"

#ifdef ONPC
    #include "tools.h"
#else
    #include <Arduino.h>

    #include "defines.h"

#if USING_LORA == LORA_RADIOLIB
    #include <RadioLib.h>
    #include <TinyGPS++.h>
#elif USING_LORA == LORA_HELTEC
    #include <LoRaWan_APP.h>
    #include <HT_TinyGPS++.h>
#endif

    #include <NimBLEDevice.h>

    #include <esp_mac.h> // Required for ESP32 MAC/ChipID functions
#endif

extern bool gIsDbg;
extern void gPrintDbg(const String &str);
extern void gPrintDbg(const char* str);
extern void gPrintDbgStep(const char *add);
#define DBG(__str__) gPrintDbg(__str__)


#if(1)
    #define DBG_STEP(__str__) gPrintDbgStep(#__str__);
#else
    #define DBG_STEP(__str__)
#endif
