#pragma once

#include <stdint.h>

typedef void (*time_pif_delay_ms_t)(void *context, uint32_t ms);
typedef uint64_t (*time_pif_now_ms_t)(void *context);

typedef struct
{
    void *context;
    time_pif_delay_ms_t delay_ms;
    time_pif_now_ms_t now_ms;
} time_pif_t;
