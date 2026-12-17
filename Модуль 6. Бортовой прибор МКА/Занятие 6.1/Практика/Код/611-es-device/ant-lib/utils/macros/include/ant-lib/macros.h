#pragma once

// Convertion from twos complement format 16bit word to int16_t
#define ANT_UINT16_TO_INT16(u) ((int16_t)(((u) & (1 << 15)) ? (-(~(u) + 1)) : (u)))

#define ANT_INT16_TO_UINT16(s) ((uint16_t)(((s) >= 0) ? ((uint16_t)(s)) : ((~((uint16_t)(-(s))) + 1) | (1 << 15))))

#define ANT_UINTx_TO_INT32(u, x) ((int32_t)(((u) & (1 << ((x)-1))) ? (-(((~(u)) & ((1 << (x)) - 1)) + 1)) : (u)))


// mininum and maximum
#define ANT_MIN(x, y) (((x) < (y)) ? (x) : (y))
#define ANT_MAX(x, y) (((x) > (y)) ? (x) : (y))

#define ANT_SWAP_UINT16(x) ((((x) >> 8) & 0xFF) | (((x) << 8) & 0xFF00))
#define ANT_SWAP_UINT32(x) \
    ((((x) >> 24) & 0xFF) | (((x) << 8) & 0xFF0000) | (((x) >> 8) & 0xFF00) | (((x) << 24) & 0xFF000000))

#define ANT_BYTES_TO_UINT16(msb, lsb) ((((uint16_t)(msb)) << 8) | ((uint16_t)(lsb)))
