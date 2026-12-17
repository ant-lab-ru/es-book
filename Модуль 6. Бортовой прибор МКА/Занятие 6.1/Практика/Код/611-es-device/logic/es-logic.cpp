#include "es-logic.h"

#include "ant-lib/elog.h"
#include "ant-lib/es-device-das-xcp.h"

#include <stdio.h>

static const uint16_t DES_SERVICE_PORT     = 1;
static const uint16_t MAC_SERVICE_XCP_PORT = 5;

ELOG_NAME("ESL");

int EsLogic::init(es_mif_t mif, const char* device_name, uint32_t anet_addr)
{
    bool init_err = false;

    _mif         = mif;
    _device_name = device_name;
    _anet_addr   = anet_addr;

    ISock* mac_xcp_sock = mif.sockets->socket(AF_ANET, SOCK_DGRAM, PROTOCOL_DEFAULT);
    if (!mac_xcp_sock)
    {
        ELOG_WARN(-ES_LOGIC_MAC_XCP_SOCK_CREATE_ERR, "");
        init_err = true;
    }
    else if (mac_xcp_sock->bind({_anet_addr, MAC_SERVICE_XCP_PORT}))
    {
        ELOG_WARN(-ES_LOGIC_MAC_XCP_SOCK_BIND_ERR, "");
        init_err = true;
    }

    if (_mac.init(mac_xcp_sock, _mif.time, nullptr, es_device_xcp(this, &_elog)))
    {
        ELOG_WARN(-ES_LOGIC_MAC_INIT_ERR, "");
        init_err = true;
    }

    ISock* des_sock = mif.sockets->socket(AF_ANET, SOCK_DGRAM, PROTOCOL_DEFAULT);
    if (!des_sock)
    {
        ELOG_WARN(-ES_LOGIC_DES_SOCK_CREATE_ERR, "");
        init_err = true;
    }
    else if (des_sock->bind({_anet_addr, DES_SERVICE_PORT}))
    {
        ELOG_WARN(-ES_LOGIC_DES_SOCK_BIND_ERR, "");
        init_err = true;
    }

    if (_des.init(des_sock, _device_name, DES_HALF_IDX_NONE, 0))
    {
        ELOG_WARN(-ES_LOGIC_DES_INIT_ERR, "");
        init_err = true;
    }

    if (_des.add_service(_mac.get_des_introduce()))
    {
        ELOG_WARN(-ES_LOGIC_DES_ADD_MAC_ERR, "");
        init_err = true;
    }

    const char* tm_fields[] = {
        "temperature_c", "pressure_pa", "humidity_pct", "sensor_valid", "led_period_ms", "tc_count",
    };
    ISock* tm_sock = mif.sockets->socket(AF_ANET, SOCK_DGRAM, PROTOCOL_ANET_TOPIC);
    if (!tm_sock)
    {
        ELOG_WARN(-ES_LOGIC_TM_SOCK_ERR, "");
        init_err = true;
    }
    else
    {
        _mac.telemetry_init(tm_sock);
        _mac.telemetry_cfg(tm_fields, sizeof(tm_fields) / sizeof(tm_fields[0]), {0, TM_TOPIC}, TM_PERIOD_MS);
    }

    _mif.es->led_period_set(_led_period_ms);
    _tm_log_due_ms = _mif.time->get_ms() + TM_PERIOD_MS;

    if (init_err)
    {
        ELOG_ERROR(-ES_LOGIC_INIT_ERR, "");
        _mif.es->screen_log("ошибка инициализации");
        return -ES_LOGIC_INIT_ERR;
    }

    ELOG_INFO("init done");
    _mif.es->screen_log("готов, ТМ в тему 293 раз в 1 с");
    return ES_LOGIC_OK;
}

int EsLogic::handle()
{
    _mac.handle();
    _des.handle();

    uint32_t now_ms = _mif.time->get_ms();
    if ((int32_t)(now_ms - _tm_log_due_ms) >= 0)
    {
        _tm_log_due_ms = now_ms + TM_PERIOD_MS;
        log_tm();
    }
    return 0;
}

void EsLogic::log_tm()
{
    es_sample_t s;
    char        line[64];
    if (_mif.es->sample_get(&s))
    {
        snprintf(line, sizeof(line), "ТМ %.1f°C %.0f гПа %.0f%%", (double)s.temperature_c,
                 (double)(s.pressure_pa / 100.0f), (double)s.humidity_pct);
    }
    else
    {
        snprintf(line, sizeof(line), "ТМ датчик недоступен");
    }
    _mif.es->screen_log(line);
}

int EsLogic::temperature_c_get(float* value)
{
    es_sample_t s;
    if (!_mif.es->sample_get(&s))
    {
        return -DPI_ERR_NoData;
    }
    *value = s.temperature_c;
    return DPI_OK;
}

int EsLogic::pressure_pa_get(float* value)
{
    es_sample_t s;
    if (!_mif.es->sample_get(&s))
    {
        return -DPI_ERR_NoData;
    }
    *value = s.pressure_pa;
    return DPI_OK;
}

int EsLogic::humidity_pct_get(float* value)
{
    es_sample_t s;
    if (!_mif.es->sample_get(&s))
    {
        return -DPI_ERR_NoData;
    }
    *value = s.humidity_pct;
    return DPI_OK;
}

int EsLogic::sensor_valid_get(bool* value)
{
    es_sample_t s;
    *value = _mif.es->sample_get(&s);
    return DPI_OK;
}

int EsLogic::led_period_ms_get(uint16_t* value)
{
    *value = _led_period_ms;
    return DPI_OK;
}

int EsLogic::led_period_ms_set(const uint16_t* value)
{
    if (*value < LED_PERIOD_MIN || *value > LED_PERIOD_MAX)
    {
        ELOG_WARN(-ES_LOGIC_TC_RANGE_ERR, "led %u", *value);
        return -DPI_ERR_InvInput;
    }

    _tc_count++;
    if (*value != _led_period_ms)
    {
        _led_period_ms = *value;
        _mif.es->led_period_set(_led_period_ms);

        char line[48];
        snprintf(line, sizeof(line), "ТК светодиод %u мс, всего %lu", _led_period_ms, (unsigned long)_tc_count);
        _mif.es->screen_log(line);
        ELOG_INFO("tc led %u ms", _led_period_ms);
    }
    return DPI_OK;
}

int EsLogic::tc_count_get(uint32_t* value)
{
    *value = _tc_count;
    return DPI_OK;
}
