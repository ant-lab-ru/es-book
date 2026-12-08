#pragma once

#include "mif/display-mif.h"

bool display_contains(const display_mif_t *display, uint16_t x, uint16_t y, uint16_t width, uint16_t height);
bool display_screen(const display_mif_t *display, display_mif_color_t color);
