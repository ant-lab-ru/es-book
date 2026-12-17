#pragma once

#include "es-mif.h"

#include "ant-lib/elog-dpi-impl.h"
#include "ant-lib/es-vd-dpi.h"
#include "ant-lib/service-des.h"
#include "ant-lib/service-mac.h"

enum : int16_t
{
    ES_LOGIC_OK                      = 0,
    ES_LOGIC_INIT_ERR                = 1,
    ES_LOGIC_MAC_XCP_SOCK_CREATE_ERR = 2,
    ES_LOGIC_MAC_XCP_SOCK_BIND_ERR   = 3,
    ES_LOGIC_MAC_INIT_ERR            = 4,
    ES_LOGIC_DES_SOCK_CREATE_ERR     = 10,
    ES_LOGIC_DES_SOCK_BIND_ERR       = 11,
    ES_LOGIC_DES_INIT_ERR            = 12,
    ES_LOGIC_DES_ADD_MAC_ERR         = 13,
    ES_LOGIC_TM_SOCK_ERR             = 15,
    ES_LOGIC_TC_RANGE_ERR            = 20,
};

class EsLogic : public EsVdDpi
{
public:
    static constexpr uint16_t TM_TOPIC      = 293;
    static constexpr uint32_t TM_PERIOD_MS  = 1000;
    static constexpr uint16_t LED_PERIOD_MIN = 50;
    static constexpr uint16_t LED_PERIOD_MAX = 5000;

    int temperature_c_get(float* value) override;
    int pressure_pa_get(float* value) override;
    int humidity_pct_get(float* value) override;
    int sensor_valid_get(bool* value) override;
    int led_period_ms_get(uint16_t* value) override;
    int led_period_ms_set(const uint16_t* value) override;
    int tc_count_get(uint32_t* value) override;

    int init(es_mif_t mif, const char* device_name, uint32_t anet_addr);
    int handle();

private:
    void log_tm();

    es_mif_t _mif = {};

    const char* _device_name = nullptr;
    uint32_t    _anet_addr   = 0;

    ServiceMac  _mac;
    ServiceDes  _des;
    ElogDpiImpl _elog;

    uint16_t _led_period_ms = 1000;
    uint32_t _tc_count      = 0;
    uint32_t _tm_log_due_ms = 0;
};
