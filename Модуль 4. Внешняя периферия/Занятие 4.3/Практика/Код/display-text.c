#include "display/display-text.h"

#include "display/display.h"

#include <stddef.h>

#include "ascii-font.inc"
#include "cyrillic-font.inc"
#include "symbol-font.inc"

static const uint8_t *next_glyph(const unsigned char **text)
{
    const unsigned char *cursor = *text;
    unsigned char first = cursor[0];
    if (first >= ' ' && first <= '~')
    {
        *text = cursor + 1;
        return ascii_rows[first - ' '];
    }

    if (first != 0xC2 && first != 0xD0 && first != 0xD1)
        return NULL;

    unsigned char second = cursor[1];
    if ((second & 0xC0u) != 0x80u)
        return NULL;

    uint16_t code = (uint16_t)(((first & 0x1Fu) << 6) | (second & 0x3Fu));
    *text = cursor + 2;
    if (code == 0x00B0)
        return degree_rows;
    if (code >= 0x0410 && code <= 0x044F)
        return cyrillic_rows[code - 0x0410];
    if (code == 0x0401)
        return cyrillic_rows[64];
    if (code == 0x0451)
        return cyrillic_rows[65];
    return NULL;
}

static bool write_glyph(const display_mif_t *display, uint16_t x, uint16_t y,
                        const uint8_t *rows, display_mif_color_t foreground,
                        display_mif_color_t background)
{
    display_mif_color_t pixels[DISPLAY_GLYPH_WIDTH * DISPLAY_GLYPH_HEIGHT];
    for (size_t row = 0; row < DISPLAY_GLYPH_HEIGHT; ++row)
    {
        uint8_t bits = rows[row];
        for (size_t col = 0; col < DISPLAY_GLYPH_WIDTH; ++col)
        {
            uint8_t mask = (uint8_t)(1u << (DISPLAY_GLYPH_WIDTH - 1 - col));
            pixels[row * DISPLAY_GLYPH_WIDTH + col] = (bits & mask) ? foreground : background;
        }
    }
    return display->write(display->context, x, y, DISPLAY_GLYPH_WIDTH, DISPLAY_GLYPH_HEIGHT, pixels);
}

bool disp_text(const display_mif_t *display, uint16_t start_x, uint16_t y,
               display_mif_color_t foreground, display_mif_color_t background,
               const char *text)
{
    if (text == NULL || *text == '\0')
        return false;
    if (!display_contains(display, start_x, y, DISPLAY_GLYPH_WIDTH, DISPLAY_GLYPH_HEIGHT))
        return false;

    size_t columns = (display->width - start_x) / DISPLAY_GLYPH_WIDTH;
    size_t rows = (display->height - y) / DISPLAY_GLYPH_HEIGHT;
    size_t capacity = columns * rows;
    const unsigned char *cursor = (const unsigned char *)text;
    const unsigned char *end = cursor;
    size_t count = 0;
    while (count < capacity && *end != '\0')
    {
        if (next_glyph(&end) == NULL)
            return false;
        ++count;
    }

    uint16_t x = start_x;
    for (size_t i = 0; i < count; ++i)
    {
        if ((uint32_t)x + DISPLAY_GLYPH_WIDTH > display->width)
        {
            x = start_x;
            y += DISPLAY_GLYPH_HEIGHT;
        }
        const uint8_t *glyph = next_glyph(&cursor);
        if (!write_glyph(display, x, y, glyph, foreground, background))
            return false;
        x += DISPLAY_GLYPH_WIDTH;
    }
    return *end == '\0';
}
