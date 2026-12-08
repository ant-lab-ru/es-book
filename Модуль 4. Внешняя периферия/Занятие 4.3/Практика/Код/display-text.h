#pragma once

#include "mif/display-mif.h"

#define DISPLAY_GLYPH_WIDTH 7
#define DISPLAY_GLYPH_HEIGHT 13

bool disp_text(const display_mif_t *display, uint16_t start_x, uint16_t y,
               display_mif_color_t foreground, display_mif_color_t background,
               const char *text);
