#pragma once

#include "mif/display-mif.h"

bool display_pixel(const display_mif_t *display, uint16_t x, uint16_t y, display_mif_color_t color);
bool display_line(const display_mif_t *display, uint16_t x0, uint16_t y0,
                  uint16_t x1, uint16_t y1, display_mif_color_t color);
bool display_rect(const display_mif_t *display, uint16_t x, uint16_t y,
                  uint16_t width, uint16_t height, display_mif_color_t color);
bool display_frect(const display_mif_t *display, uint16_t x, uint16_t y,
                   uint16_t width, uint16_t height, display_mif_color_t color);
