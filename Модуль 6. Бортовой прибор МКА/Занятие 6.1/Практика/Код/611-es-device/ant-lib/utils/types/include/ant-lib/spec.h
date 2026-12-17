#pragma once

#include <stdint.h>

constexpr uint8_t ANT_NAME_LEN = 4;

typedef struct
{
    char    name[ANT_NAME_LEN + 1];
    uint8_t vrsn_major;
    uint8_t vrsn_minor;
    uint8_t vrsn_patch;
} spec_t;
