#pragma once

#include <stdint.h>

enum : uint8_t
{
    ES_UPI_ANET  = 1,
    ES_UPI_CLOCK = 2,
    ES_UPI_LOG   = 3,
};

enum : uint8_t
{
    ES_MSG_TIME = 0x01,
};

#pragma pack(push, 1)
typedef struct
{
    uint8_t type;
    double  unix_s;
} es_msg_time_t;
#pragma pack(pop)
