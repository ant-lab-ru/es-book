#include "es-mw/es-screen.h"

extern "C" {
#include "display/display.h"
#include "display/display-text.h"
}

#include <string.h>

static constexpr uint32_t PAPER   = 0xE7F5E9;
static constexpr uint32_t INK     = 0x152A27;
static constexpr uint32_t ACCENT  = 0x2D65BC;
static constexpr uint32_t RULE    = 0x8DADA1;
static constexpr uint32_t CURSOR  = 0xB8CFC6;
static constexpr uint16_t MARGIN  = 6;
static constexpr uint16_t ROW_H   = 16;
static constexpr uint16_t TITLE_Y = 6;
static constexpr uint16_t STATUS_Y = TITLE_Y + ROW_H + 4;
static constexpr uint16_t RULE_Y  = STATUS_Y + EsScreen::STATUS_ROWS * ROW_H + 2;
static constexpr uint16_t LOG_Y   = RULE_Y + 6;

static uint16_t utf8_chars(const char* text)
{
    uint16_t n = 0;
    for (const unsigned char* p = (const unsigned char*)text; *p; p++)
    {
        if ((*p & 0xC0) != 0x80)
        {
            n++;
        }
    }
    return n;
}

bool EsScreen::init(es_pif_t* pif, const char* title)
{
    ili9341_init(&_lcd, &_display, &pif->lcd_spi, &pif->lcd_cs, &pif->lcd_dc, &pif->lcd_reset, &pif->lcd_backlight,
                 &pif->time);
    _ok = ili9341_start(&_lcd);
    if (!_ok)
    {
        return false;
    }

    display_screen(&_display, PAPER);
    line(TITLE_Y, title, ACCENT);
    _display.fill(_display.context, MARGIN, RULE_Y, ILI9341_WIDTH - 2 * MARGIN, 1, RULE);
    return true;
}

void EsScreen::line(uint16_t y, const char* text, uint32_t ink)
{
    char buf[LINE_CHARS * 2 + 1];
    strncpy(buf, text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    uint16_t max_chars = (ILI9341_WIDTH - 2 * MARGIN) / DISPLAY_GLYPH_WIDTH;
    uint16_t chars     = 0;
    for (char* p = buf; *p; p++)
    {
        if ((*p & 0xC0) != 0x80)
        {
            if (chars == max_chars)
            {
                *p = '\0';
                break;
            }
            chars++;
        }
    }

    disp_text(&_display, MARGIN, y, ink, PAPER, buf);
    uint16_t x = MARGIN + utf8_chars(buf) * DISPLAY_GLYPH_WIDTH;
    if (x < ILI9341_WIDTH - MARGIN)
    {
        _display.fill(_display.context, x, y, ILI9341_WIDTH - MARGIN - x, DISPLAY_GLYPH_HEIGHT, PAPER);
    }
}

void EsScreen::status(uint8_t row, const char* text)
{
    if (!_ok || row >= STATUS_ROWS)
    {
        return;
    }
    line(STATUS_Y + row * ROW_H, text, INK);
}

void EsScreen::log(const char* text)
{
    if (!_ok)
    {
        return;
    }
    line(LOG_Y + _log_row * ROW_H, text, INK);
    _log_row = (uint8_t)((_log_row + 1) % LOG_ROWS);
    uint16_t y = LOG_Y + _log_row * ROW_H;
    _display.fill(_display.context, MARGIN, y, ILI9341_WIDTH - 2 * MARGIN, DISPLAY_GLYPH_HEIGHT, PAPER);
    _display.fill(_display.context, MARGIN, y + DISPLAY_GLYPH_HEIGHT / 2, ILI9341_WIDTH - 2 * MARGIN, 1, CURSOR);
}
