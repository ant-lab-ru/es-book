#pragma once

#include <stdint.h>

#define CRC32_MPEG2_INIT ((uint32_t)(0xFFFFFFFF))

/**
 * Algorithm: CRC-32/MPEG-2
 * Input (ASCII): 123456789
 * Result: 0x0376E6E7
 * Check: 0x0376E6E7
 * Poly: 0x04C11DB7
 * Init: 0xFFFFFFFF
 * RefIn: false
 * RefOut: false
 * XorOut: 0x00000000
 */

uint32_t crc32_mpeg2(const uint8_t* data, uint32_t size, uint32_t init = CRC32_MPEG2_INIT);
