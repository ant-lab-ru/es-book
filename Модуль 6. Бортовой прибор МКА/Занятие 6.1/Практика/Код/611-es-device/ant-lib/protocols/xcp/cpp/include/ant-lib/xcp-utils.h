#pragma once

#include <stdint.h>
#include "xcp-types.h"

xcp_head_t          xcp_parse_head(const uint8_t* data);
xcp_packs_head_t    xcp_parse_packs_head(const uint8_t* data);
xcp_one_pack_head_t xcp_parse_one_pack_head(const uint8_t* data);
void       xcp_fill_head(uint8_t* data, const xcp_head_t* head);
void       xcp_fill_packs_head(uint8_t* data, const xcp_packs_head_t* head);
void       xcp_fill_one_pack_head(uint8_t* data, const xcp_one_pack_head_t* head);

/**
 * @brief Head of a packet with a payload already in place behind it.
 * @return Size of the packet, 0 if it does not fit.
 */
uint16_t xcp_make_pload(uint16_t indx, uint8_t hash, uint8_t* buffer, uint16_t length, uint16_t resp_size,
                        xcp_head_type_t resp_type);

/**
 * @brief A packet saying what went wrong.
 * @return Size of the packet, 0 if it does not fit.
 */
uint16_t xcp_make_error(uint16_t indx, uint8_t hash, uint8_t* buffer, uint16_t length, xp_rc_t rc,
                        xcp_head_type_t resp_type, const char* err_text = nullptr);
