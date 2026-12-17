#pragma once

#include "es-pif.h"

#include "ant-lib/platform-gpio.h"
#include "pico-tick.h"
#include "ant-lib/platform-usb-cdc.h"

class EsPlatform
{
public:
    EsPlatform();

    es_pif_t init();

    PicoTick tick;
    Gpio     led;
    UsbCdc   usb;
};
