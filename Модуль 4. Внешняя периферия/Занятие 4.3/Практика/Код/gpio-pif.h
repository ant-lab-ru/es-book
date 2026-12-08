#pragma once

#include <stdbool.h>

typedef void (*gpio_pif_set_t)(void *context, bool value);
typedef bool (*gpio_pif_get_t)(void *context);

typedef struct
{
    void *context;
    gpio_pif_set_t set;
    gpio_pif_get_t get;
} gpio_pif_t;
