#include "es-mw/es-middleware.h"

#include "ant-lib/elog.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

ELOG_NAME("MIDL");

constexpr uint16_t ES_ANET_MTU         = 538;
constexpr uint8_t  ES_ANET_PREFIX_LEN  = 9;
constexpr uint32_t ES_PORT_DGRAMS      = 4;
constexpr uint32_t ES_GFP_ANET_QUEUE   = 8192;
constexpr uint32_t ES_GFP_CLOCK_QUEUE  = 256;
constexpr uint32_t ES_GFP_FRAME_BUF    = 1024;
constexpr uint32_t ES_SENSOR_PERIOD_MS = 1000;
constexpr uint32_t ES_SENSOR_RETRY_MS  = 5000;
constexpr uint32_t ES_STATUS_PERIOD_MS = 1000;

constexpr uint32_t ES_ANET_PORT_RX_BUF_SIZE =
    ANET_HOST_PORT_RX_BUF_SIZE(ES_ANET_MTU - ANET_HDR_SIZE - ANET_T_HDR_SIZE, ES_PORT_DGRAMS);

static uint8_t es_anet_rx_buf[ES_ANET_MTU];
static uint8_t es_anet_tx_buf[ES_ANET_MTU];
static uint8_t es_anet_port_rx_buf[ES_ANET_PORT_RX_BUF_SIZE];

static uint8_t es_gfp_anet_queue[ES_GFP_ANET_QUEUE];
static uint8_t es_gfp_clock_queue[ES_GFP_CLOCK_QUEUE];
static uint8_t es_gfp_frame_buf[ES_GFP_FRAME_BUF];

static bool bme280_read(void* interface, uint8_t reg, uint8_t* buffer, size_t length)
{
    const es_pif_t* pif = (const es_pif_t*)interface;
    return pif->bme280.read(pif->bme280.context, reg, buffer, length);
}

static bool bme280_write(void* interface, uint8_t reg, const uint8_t* data, size_t size)
{
    const es_pif_t* pif = (const es_pif_t*)interface;
    return pif->bme280.write(pif->bme280.context, reg, data, size);
}

static uint64_t bme280_time_us(void* interface)
{
    const es_pif_t* pif = (const es_pif_t*)interface;
    return pif->tick->get_us();
}

es_mif_t EsMiddleware::init(es_pif_t pif, uint16_t anet_addr, const char* name)
{
    _pif = pif;

    time.init(_pif.tick);

    gfp_cfg_ch_init_t gfp_cfg[2] = {};
    gfp_cfg[0].upi               = ES_UPI_ANET;
    gfp_cfg[0].frame_max_size    = ES_ANET_MTU;
    gfp_cfg[0].queue_buf         = es_gfp_anet_queue;
    gfp_cfg[0].queue_buf_size    = sizeof(es_gfp_anet_queue);
    gfp_cfg[1].upi               = ES_UPI_CLOCK;
    gfp_cfg[1].frame_max_size    = 64;
    gfp_cfg[1].queue_buf         = es_gfp_clock_queue;
    gfp_cfg[1].queue_buf_size    = sizeof(es_gfp_clock_queue);

    rw_gfp.init(_pif.usb, gfp_cfg, 2, es_gfp_frame_buf, sizeof(es_gfp_frame_buf));

    logger.init(&rw_gfp, ES_UPI_LOG);
    elog_timelog_init(&logger, _pif.tick, ELOG_INFO_LEVEL);

    _clock_rw = rw_gfp.get_rw(ES_UPI_CLOCK);
    anet_ni.init(rw_gfp.get_rw(ES_UPI_ANET), ES_ANET_MTU);

    anet_host_cfg_t anet_cfg        = {};
    anet_cfg.net.rx_buf             = es_anet_rx_buf;
    anet_cfg.net.rx_buf_size        = sizeof(es_anet_rx_buf);
    anet_cfg.net.tx_buf             = es_anet_tx_buf;
    anet_cfg.net.tx_buf_size        = sizeof(es_anet_tx_buf);
    anet_cfg.net.tx_mutex           = nullptr;
    anet_cfg.net.tx_lock_timeout_ms = 0;
    anet_cfg.net.ttl_default        = 7;
    anet_cfg.net.prio_default       = 2;
    anet_cfg.port_rx_buf            = es_anet_port_rx_buf;
    anet_cfg.port_rx_buf_size       = sizeof(es_anet_port_rx_buf);
    anet_cfg.topic_rx_buf           = nullptr;
    anet_cfg.topic_rx_buf_size      = 0;

    int rc = anet.init(&anet_cfg);
    if (rc < 0)
    {
        ELOG_ERROR(-1, "anet init %d", rc);
    }
    rc = anet.net()->add_ni("usb", &anet_ni, anet_addr, ES_ANET_PREFIX_LEN);
    if (rc < 0)
    {
        ELOG_ERROR(-2, "anet add_ni %d", rc);
    }

    char title[EsScreen::LINE_CHARS];
    snprintf(title, sizeof(title), "ВС %s, ANET %u", name, anet_addr);
    if (!screen.init(&_pif, title))
    {
        ELOG_WARN(-3, "lcd");
    }

    _bme280.interface = &_pif;
    _bme280.read      = bme280_read;
    _bme280.write     = bme280_write;
    _bme280.time_us   = bme280_time_us;

    uint32_t now   = _pif.tick->get_ms();
    _led_due_ms    = now;
    _sensor_due_ms = now;
    _status_due_ms = now;

    es_mif_t mif = {};
    mif.time     = &time;
    mif.sockets  = &anet;
    mif.es       = this;

    ELOG_INFO("init done, anet %u", anet_addr);
    return mif;
}

int EsMiddleware::handle()
{
    rw_gfp.handle();
    clock_handle();
    int rc = anet.handle();

    uint32_t now_ms = _pif.tick->get_ms();
    led_handle(now_ms);
    sensor_handle(now_ms);
    if ((int32_t)(now_ms - _status_due_ms) >= 0)
    {
        _status_due_ms = now_ms + ES_STATUS_PERIOD_MS;
        status_handle();
    }
    return rc;
}

void EsMiddleware::clock_handle()
{
    if (!_clock_rw)
    {
        return;
    }
    while (true)
    {
        int n = _clock_rw->read(_rx, sizeof(_rx));
        if (n <= 0)
        {
            return;
        }
        if (_rx[0] == ES_MSG_TIME && n == (int)sizeof(es_msg_time_t))
        {
            es_msg_time_t m;
            memcpy(&m, _rx, sizeof(m));
            time.set_unix_s(m.unix_s);
            if (!_clock_logged)
            {
                _clock_logged = true;
                screen_log("время задано мостом");
            }
        }
    }
}

void EsMiddleware::sensor_handle(uint32_t now_ms)
{
    if ((int32_t)(now_ms - _sensor_due_ms) < 0)
    {
        return;
    }

    if (!_bme280._init)
    {
        bme280_status_t rc = bme280_init(&_bme280);
        if (rc != BME280_OK)
        {
            if (!_sensor_warned)
            {
                _sensor_warned = true;
                ELOG_WARN(-4, "bme280 init %d", rc);
                screen_log("BME280 нет ответа");
            }
            _sensor_valid  = false;
            _sensor_due_ms = now_ms + ES_SENSOR_RETRY_MS;
            return;
        }
        _sensor_warned = false;
        screen_log("BME280 на связи");
    }

    bme280_sample_t s;
    bme280_status_t rc = bme280_measure(&_bme280, &s);
    if (rc != BME280_OK)
    {
        ELOG_WARN(-5, "bme280 measure %d", rc);
        screen_log("BME280 нет ответа");
        _sensor_warned = true;
        _sensor_valid  = false;
        _bme280._init  = false;
        _sensor_due_ms = now_ms + ES_SENSOR_RETRY_MS;
        return;
    }

    _sample.temperature_c = (float)s.temperature_centi_c / 100.0f;
    _sample.pressure_pa   = (float)s.pressure_pa;
    _sample.humidity_pct  = (float)s.humidity_milli_pct / 1000.0f;
    _sensor_valid         = true;
    _sensor_due_ms        = now_ms + ES_SENSOR_PERIOD_MS;
}

void EsMiddleware::led_handle(uint32_t now_ms)
{
    if ((int32_t)(now_ms - _led_due_ms) >= 0)
    {
        _led_due_ms = now_ms + _led_period_ms / 2;
        _pif.led->toggle();
    }
}

void EsMiddleware::status_handle()
{
    char line[EsScreen::LINE_CHARS * 2];

    time_ccs_t t = time.get_ccs_time();
    if (time.synced())
    {
        snprintf(line, sizeof(line), "%04u-%02u-%02u %02u:%02u:%02u UTC", t.year, t.month, t.day, t.hour, t.minute,
                 t.second);
    }
    else
    {
        snprintf(line, sizeof(line), "время не задано, %lu с", (unsigned long)(_pif.tick->get_ms() / 1000));
    }
    screen.status(0, line);

    if (_sensor_valid)
    {
        snprintf(line, sizeof(line), "Температура %6.2f °C", (double)_sample.temperature_c);
        screen.status(1, line);
        snprintf(line, sizeof(line), "Давление    %7.1f гПа", (double)(_sample.pressure_pa / 100.0f));
        screen.status(2, line);
        snprintf(line, sizeof(line), "Влажность   %6.1f %%", (double)_sample.humidity_pct);
        screen.status(3, line);
    }
    else
    {
        screen.status(1, "Температура  -");
        screen.status(2, "Давление     -");
        screen.status(3, "Влажность    -");
    }

    snprintf(line, sizeof(line), "Светодиод   %u мс", _led_period_ms);
    screen.status(4, line);
}

bool EsMiddleware::sample_get(es_sample_t* sample)
{
    *sample = _sample;
    return _sensor_valid;
}

void EsMiddleware::led_period_set(uint16_t period_ms)
{
    _led_period_ms = period_ms;
    _led_due_ms    = _pif.tick->get_ms();
}

void EsMiddleware::screen_log(const char* line)
{
    screen.log(line);
}
