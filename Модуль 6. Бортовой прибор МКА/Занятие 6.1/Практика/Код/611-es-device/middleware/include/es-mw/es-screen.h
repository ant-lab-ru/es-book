#pragma once

#include "es-pif.h"

extern "C" {
#include "ili9341/ili9341-driver.h"
#include "mif/display-mif.h"
}

#include <stdint.h>

class EsScreen
{
public:
    static constexpr uint8_t STATUS_ROWS = 5;
    static constexpr uint8_t LOG_ROWS    = 12;
    static constexpr uint8_t LINE_CHARS  = 48;

    bool init(es_pif_t* pif, const char* title);
    void status(uint8_t row, const char* text);
    void log(const char* text);

private:
    void line(uint16_t y, const char* text, uint32_t ink);

    bool             _ok = false;
    ili9341_driver_t _lcd = {};
    display_mif_t    _display = {};
    uint8_t          _log_row = 0;
};
