#pragma once

#include "mif/display-mif.h"
#include "stdio-text-protocol/stdio-text-protocol.h"

bool api_parse_backlight(const command_t *command, bool *enabled);
bool api_parse_screen(const command_t *command, display_mif_color_t *rgb);
bool api_parse_pixel(const command_t *command, uint16_t *x, uint16_t *y,
                     display_mif_color_t *rgb);
bool api_parse_shape(const command_t *command, uint16_t *x, uint16_t *y,
                     uint16_t *a, uint16_t *b, display_mif_color_t *rgb);
bool api_parse_text(const command_t *command, uint16_t *x, uint16_t *y,
                    display_mif_color_t *fg, display_mif_color_t *bg, const char **text);
