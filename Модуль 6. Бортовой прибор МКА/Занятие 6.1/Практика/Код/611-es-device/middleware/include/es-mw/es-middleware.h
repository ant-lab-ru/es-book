#pragma once

#include "es-mif.h"
#include "es-pif.h"

#include "ant-lib/anet-host.h"
#include "ant-lib/anet-ni-rw.h"
#include "ant-lib/rw-gfp-uart.h"

#include "es-mw/es-link.h"
#include "es-mw/es-screen.h"
#include "es-mw/gfp-logger.h"
#include "es-mw/pico-time.h"

extern "C" {
#include "bme280-driver.h"
}

class EsMiddleware : public IEs
{
public:
    es_mif_t init(es_pif_t pif, uint16_t anet_addr, const char* name);
    int      handle();

    bool sample_get(es_sample_t* sample) override;
    void led_period_set(uint16_t period_ms) override;
    void screen_log(const char* line) override;

    RwGfpUart rw_gfp;
    AnetNiRw  anet_ni;
    AnetHost  anet;
    PicoTime  time;
    GfpLogger logger;
    EsScreen  screen;

private:
    void clock_handle();
    void sensor_handle(uint32_t now_ms);
    void led_handle(uint32_t now_ms);
    void status_handle();

    es_pif_t _pif      = {};
    IRw*     _clock_rw = nullptr;

    bme280_t    _bme280       = {};
    bool        _sensor_valid  = false;
    bool        _sensor_warned = false;
    es_sample_t _sample       = {};

    uint16_t _led_period_ms = 1000;
    uint32_t _led_due_ms    = 0;
    uint32_t _sensor_due_ms = 0;
    uint32_t _status_due_ms = 0;
    bool     _clock_logged  = false;

    uint8_t _rx[64] = {};
};
