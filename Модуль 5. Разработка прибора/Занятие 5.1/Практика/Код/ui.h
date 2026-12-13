#pragma once

#include "weather/weather.h"
#include "mif/display-mif.h"

typedef struct
{
    const display_mif_t *display;
    uint16_t clock_y;
} ui_t;

bool ui_init(ui_t *ui, const display_mif_t *display, const char *github_username);
bool ui_draw_measurements(const ui_t *ui, const weather_sample_t *sample);
bool ui_draw_clock(const ui_t *ui, const char *date, const char *time);
