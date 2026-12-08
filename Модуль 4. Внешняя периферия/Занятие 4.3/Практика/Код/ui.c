#include "ui/ui.h"

#include <stddef.h>

bool ui_bands(const display_mif_t *display)
{
    if (display == NULL)
        return false;

    uint16_t band = display->width / 3;

    display->fill(display->context, 0, 0, band, display->height, 0xFF0000);
    display->fill(display->context, band, 0, band, display->height, 0x00FF00);
    display->fill(display->context, 2 * band, 0, display->width - 2 * band, display->height, 0x0000FF);

    return true;
}
