#pragma once

#include "ant-lib/mif-sock.h"
#include "ant-lib/mif-time.h"

typedef struct
{
    float temperature_c;
    float pressure_pa;
    float humidity_pct;
} es_sample_t;

class IEs
{
public:
    virtual bool sample_get(es_sample_t* sample)      = 0;
    virtual void led_period_set(uint16_t period_ms)    = 0;
    virtual void screen_log(const char* line)          = 0;
};

struct es_mif_t
{
    ITime*   time;
    ISocket* sockets;
    IEs*     es;
};
