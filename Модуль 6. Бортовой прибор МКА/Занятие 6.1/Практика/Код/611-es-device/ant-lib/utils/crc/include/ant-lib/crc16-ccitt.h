#pragma once

#include <stdint.h>

#define CRC16_CCITT_INIT ((uint16_t)0xFFFF)

/**
 * Algorithm: CRC-16/CCITT
 * Input (ASCII): 123456789
 * Result: 	0x29B1
 * Check: 0x29B1
 * Poly: 0x1021
 * Init: 0xFFFF
 * RefIn: false
 * RefOut: false
 * XorOut: 0x0000
 */

uint16_t crc16_ccitt(const uint8_t* data, uint32_t size, uint16_t init = CRC16_CCITT_INIT);
