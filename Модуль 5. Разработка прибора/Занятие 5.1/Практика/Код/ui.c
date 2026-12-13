#include "ui.h"

#include "display/display.h"
#include "display/display-geometry.h"
#include "display/display-text.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

enum
{
    PAPER = 0xE7F5E9,
    INK = 0x152A27,
    RULE = 0x8DADA1,
    GRID = 0x728D80,
    WHITE = 0xFFFFFF,
    SCREEN_WIDTH = 240,
    SCREEN_HEIGHT = 320,
    MARGIN = 12,
    TEXT_RIGHT = SCREEN_WIDTH - MARGIN,
    FIELD_LEFT = MARGIN + 1,
    FIELD_RIGHT = TEXT_RIGHT - 2,
    FIELD_TOP = 53,
    FIELD_BOTTOM = 191,
    FIELD_X_SPAN = FIELD_RIGHT - FIELD_LEFT,
    FIELD_Y_SPAN = FIELD_BOTTOM - FIELD_TOP,
    FIELD_COLUMNS = FIELD_X_SPAN + 1,
    GRID_X_20 = FIELD_LEFT + FIELD_X_SPAN / 3,
    GRID_X_25 = FIELD_RIGHT - FIELD_X_SPAN / 3,
    GRID_Y_50 = FIELD_BOTTOM - FIELD_Y_SPAN / 2,
    MARKER_RADIUS = 4,
    UNIT_COLUMNS = 2,
    UNIT_X = TEXT_RIGHT - UNIT_COLUMNS * DISPLAY_GLYPH_WIDTH,
    NUMBER_COLUMNS = 6,
    NUMBER_X = UNIT_X - (NUMBER_COLUMNS + 1) * DISPLAY_GLYPH_WIDTH,
    TEMPERATURE_Y = 206,
    PRESSURE_Y = 225,
    HUMIDITY_Y = 244
};

typedef struct
{
    uint16_t x;
    uint16_t y;
    display_mif_color_t color;
} marker_t;

typedef struct
{
    uint16_t x;
    uint16_t y;
    const char *text;
    uint32_t rows[DISPLAY_GLYPH_HEIGHT];
} axis_label_t;

static const struct
{
    uint32_t position;
    display_mif_color_t color;
} spectrum[] = {
    {0, 0x2D65BC},
    {200, 0x2FA6D7},
    {450, 0x43C5A3},
    {625, 0x86CF58},
    {750, 0xF3DA65},
    {870, 0xF59651},
    {1000, 0xE24742},
};

static uint32_t clamp(uint32_t value, uint32_t minimum, uint32_t maximum)
{
    if (value < minimum)
        return minimum;
    if (value > maximum)
        return maximum;
    return value;
}

static uint32_t divide_rounded(uint32_t numerator, uint32_t denominator)
{
    uint32_t quotient = numerator / denominator;
    uint32_t remainder_twice = 2 * (numerator % denominator);
    return quotient + (remainder_twice > denominator ||
                       (remainder_twice == denominator && (quotient & 1u)));
}

static display_mif_color_t mix_color(display_mif_color_t from, display_mif_color_t to,
                                     uint32_t offset, uint32_t span)
{
    display_mif_color_t color = 0;
    for (unsigned shift = 0; shift < 24; shift += 8)
    {
        uint32_t first = (from >> shift) & 0xFFu;
        uint32_t second = (to >> shift) & 0xFFu;
        uint32_t channel = divide_rounded(first * (span - offset) + second * offset, span);
        color |= channel << shift;
    }
    return color;
}

static display_mif_color_t gradient_color(uint16_t column, uint16_t row)
{
    const uint32_t scale = FIELD_X_SPAN * FIELD_Y_SPAN;
    const uint32_t position = 750u * column * FIELD_Y_SPAN + 250u * row * FIELD_X_SPAN;
    size_t i = 1;
    while (position > spectrum[i].position * scale)
        ++i;

    uint32_t start = spectrum[i - 1].position * scale;
    uint32_t end = spectrum[i].position * scale;
    return mix_color(spectrum[i - 1].color, spectrum[i].color, position - start, end - start);
}

static uint32_t axis_position(uint32_t value, uint32_t minimum, uint32_t maximum, uint32_t span)
{
    uint32_t offset = clamp(value, minimum, maximum) - minimum;
    return divide_rounded(offset * span, maximum - minimum);
}

static marker_t measurement_marker(const weather_sample_t *sample)
{
    uint32_t temperature = sample->temperature_deci_c < 0 ? 0u : (uint32_t)sample->temperature_deci_c;
    uint32_t x = FIELD_LEFT + axis_position(temperature, 150, 300, FIELD_X_SPAN);
    uint32_t y = FIELD_BOTTOM - axis_position(sample->humidity_deci_pct, 0, 1000, FIELD_Y_SPAN);
    uint32_t pressure = clamp(sample->pressure_mm_hg, 675, 825);

    return (marker_t){
        (uint16_t)clamp(x, FIELD_LEFT + MARKER_RADIUS, FIELD_RIGHT - MARKER_RADIUS),
        (uint16_t)clamp(y, FIELD_TOP + MARKER_RADIUS, FIELD_BOTTOM - MARKER_RADIUS),
        mix_color(0xFFB050, 0x9FE7AF, pressure - 675, 150),
    };
}

static bool capture_label(void *context, uint16_t x, uint16_t y, uint16_t width,
                          uint16_t height, const display_mif_color_t *pixels)
{
    axis_label_t *label = context;
    for (uint16_t row = 0; row < height; ++row)
    {
        for (uint16_t col = 0; col < width; ++col)
        {
            if (pixels[row * width + col] != 0)
                label->rows[y - label->y + row] |= 1u << (x - label->x + col);
        }
    }
    return true;
}

static void paint_mask(display_mif_color_t *pixels, uint16_t column, uint32_t mask,
                       display_mif_color_t color)
{
    for (; mask != 0; mask >>= 1, ++column)
    {
        if (mask & 1u)
            pixels[column] = color;
    }
}

static void paint_label(display_mif_color_t *pixels, uint16_t y, const axis_label_t *label)
{
    if (y < label->y || y > label->y + DISPLAY_GLYPH_HEIGHT)
        return;

    uint16_t row = y - label->y;
    uint16_t column = label->x - FIELD_LEFT;
    if (row > 0)
        paint_mask(pixels, column + 1, label->rows[row - 1], INK);
    if (row < DISPLAY_GLYPH_HEIGHT)
        paint_mask(pixels, column, label->rows[row], WHITE);
}

static void paint_marker(display_mif_color_t *pixels, uint16_t y, const marker_t *marker)
{
    uint16_t column = marker->x - FIELD_LEFT;
    if (y == marker->y)
    {
        for (uint16_t x = 0; x < FIELD_COLUMNS; ++x)
            pixels[x] = INK;
    }
    else
    {
        pixels[column] = INK;
    }

    int dy = (int)y - marker->y;
    if (dy < -MARKER_RADIUS || dy > MARKER_RADIUS)
        return;

    for (int dx = -MARKER_RADIUS; dx <= MARKER_RADIUS; ++dx)
    {
        bool edge = dx == -MARKER_RADIUS || dx == MARKER_RADIUS ||
                    dy == -MARKER_RADIUS || dy == MARKER_RADIUS;
        pixels[column + dx] = edge ? INK : marker->color;
    }
}

static bool draw_plot(const display_mif_t *display, const marker_t *marker)
{
    axis_label_t labels[] = {
        {FIELD_LEFT + 4, FIELD_TOP + 1, "100", {0}},
        {FIELD_LEFT + 4, GRID_Y_50 + 1, "50", {0}},
        {GRID_X_20 - 2 * DISPLAY_GLYPH_WIDTH - 2, FIELD_BOTTOM - 15, "20", {0}},
        {FIELD_RIGHT - 2 * DISPLAY_GLYPH_WIDTH - 2, FIELD_BOTTOM - 15, "30", {0}},
    };
    const size_t label_count = sizeof labels / sizeof labels[0];
    display_mif_t raster = {
        .width = display->width, .height = display->height, .write = capture_label,
    };
    for (size_t i = 0; i < label_count; ++i)
    {
        raster.context = &labels[i];
        if (!disp_text(&raster, labels[i].x, labels[i].y, WHITE, 0, labels[i].text))
            return false;
    }

    display_mif_color_t pixels[FIELD_COLUMNS];
    for (uint16_t y = FIELD_TOP; y <= FIELD_BOTTOM; ++y)
    {
        bool grid_row = y == GRID_Y_50 ||
                        y == FIELD_TOP + (FIELD_Y_SPAN + 1) / 4 ||
                        y == FIELD_BOTTOM - (FIELD_Y_SPAN + 1) / 4;
        for (uint16_t x = 0; x < FIELD_COLUMNS; ++x)
            pixels[x] = grid_row ? GRID : gradient_color(x, y - FIELD_TOP);
        pixels[GRID_X_20 - FIELD_LEFT] = GRID;
        pixels[GRID_X_25 - FIELD_LEFT] = GRID;

        if (marker != NULL)
            paint_marker(pixels, y, marker);
        for (size_t i = 0; i < label_count; ++i)
            paint_label(pixels, y, &labels[i]);

        if (!display->write(display->context, FIELD_LEFT, y, FIELD_COLUMNS, 1, pixels))
            return false;
    }
    return true;
}

static uint16_t text_width(const char *text)
{
    uint16_t width = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p != 0; ++p)
    {
        if ((*p & 0xC0u) != 0x80u)
            width += DISPLAY_GLYPH_WIDTH;
    }
    return width;
}

static bool draw_text(const display_mif_t *display, uint16_t x, uint16_t y, const char *text)
{
    return disp_text(display, x, y, INK, PAPER, text);
}

static bool draw_centered(const display_mif_t *display, uint16_t y, const char *text)
{
    return draw_text(display, display->width / 2 - text_width(text) / 2, y, text);
}

static bool draw_author(ui_t *ui, const char *username)
{
    if (*username == '@')
        ++username;

    enum { COLUMNS = (TEXT_RIGHT - MARGIN) / DISPLAY_GLYPH_WIDTH };
    const char prefix[] = "GitHub @";
    size_t length = strlen(username);
    size_t first_line = length;
    if (length + sizeof prefix - 1 > COLUMNS)
        first_line = (length + 1) / 2;
    if (length == 0 || first_line + sizeof prefix - 1 > COLUMNS)
        return false;

    char author[COLUMNS + 1];
    snprintf(author, sizeof author, "%s%.*s", prefix, (int)first_line, username);
    if (first_line == length)
        return draw_centered(ui->display, 6, author);

    ui->clock_y = 27;
    return draw_centered(ui->display, 0, author) &&
           draw_centered(ui->display, DISPLAY_GLYPH_HEIGHT, username + first_line);
}

static bool draw_value(const display_mif_t *display, uint16_t y, const char *value)
{
    char text[NUMBER_COLUMNS + 1];
    snprintf(text, sizeof text, "%*.*s", NUMBER_COLUMNS, NUMBER_COLUMNS, value);
    return draw_text(display, NUMBER_X, y, text);
}

bool ui_draw_measurements(const ui_t *ui, const weather_sample_t *sample)
{
    if (ui == NULL || ui->display == NULL)
        return false;

    const display_mif_t *display = ui->display;
    if (sample == NULL)
    {
        return draw_plot(display, NULL) &&
               draw_value(display, TEMPERATURE_Y, "--") &&
               draw_value(display, PRESSURE_Y, "--") &&
               draw_value(display, HUMIDITY_Y, "--");
    }

    marker_t marker = measurement_marker(sample);
    if (!draw_plot(display, &marker))
        return false;

    char value[16];
    bool negative = sample->temperature_deci_c < 0;
    uint32_t deci = (uint32_t)sample->temperature_deci_c;
    uint32_t temperature = negative ? 0u - deci : deci;
    snprintf(value, sizeof value, "%s%" PRIu32 ".%" PRIu32,
             negative ? "-" : "", temperature / 10u, temperature % 10u);
    if (!draw_value(display, TEMPERATURE_Y, value))
        return false;

    snprintf(value, sizeof value, "%" PRIu32, sample->pressure_mm_hg);
    if (!draw_value(display, PRESSURE_Y, value))
        return false;

    uint32_t humidity = sample->humidity_deci_pct;
    snprintf(value, sizeof value, "%" PRIu32 ".%" PRIu32, humidity / 10u, humidity % 10u);
    return draw_value(display, HUMIDITY_Y, value);
}

bool ui_draw_clock(const ui_t *ui, const char *date, const char *time)
{
    if (ui == NULL || ui->display == NULL)
        return false;

    const display_mif_t *display = ui->display;
    uint16_t y = ui->clock_y;
    if (!display_frect(display, MARGIN, y, TEXT_RIGHT - MARGIN, DISPLAY_GLYPH_HEIGHT, PAPER))
        return false;
    if (date == NULL || time == NULL)
        return draw_text(display, MARGIN, y, "Время не задано");

    uint16_t time_width = text_width(time);
    if (text_width(date) + DISPLAY_GLYPH_WIDTH + time_width > TEXT_RIGHT - MARGIN)
        return false;
    return draw_text(display, MARGIN, y, date) &&
           draw_text(display, TEXT_RIGHT - time_width, y, time);
}

bool ui_init(ui_t *ui, const display_mif_t *display, const char *github_username)
{
    if (ui == NULL || display == NULL || github_username == NULL ||
        display->width != SCREEN_WIDTH || display->height != SCREEN_HEIGHT ||
        display->write == NULL || display->fill == NULL)
        return false;

    ui_t screen = {.display = display, .clock_y = 24};
    if (!display_screen(display, PAPER) ||
        !draw_author(&screen, github_username) ||
        !display_line(display, MARGIN, 43, TEXT_RIGHT - 1, 43, RULE) ||
        !display_rect(display, FIELD_LEFT - 1, FIELD_TOP - 1,
                      FIELD_COLUMNS + 2, FIELD_Y_SPAN + 3, INK) ||
        !display_line(display, MARGIN, 200, TEXT_RIGHT - 1, 200, RULE) ||
        !draw_text(display, MARGIN, TEMPERATURE_Y, "Температура") ||
        !draw_text(display, UNIT_X, TEMPERATURE_Y, "°C") ||
        !draw_text(display, MARGIN, PRESSURE_Y, "Давление, рт. ст.") ||
        !draw_text(display, UNIT_X, PRESSURE_Y, "мм") ||
        !draw_text(display, MARGIN, HUMIDITY_Y, "Влажность") ||
        !draw_text(display, UNIT_X, HUMIDITY_Y, "%") ||
        !display_line(display, MARGIN, 273, TEXT_RIGHT - 1, 273, RULE) ||
        !draw_centered(display, 283, "Встраиваемые системы") ||
        !draw_centered(display, 298, "от команды ant-lab") ||
        !ui_draw_clock(&screen, NULL, NULL) ||
        !ui_draw_measurements(&screen, NULL))
        return false;

    *ui = screen;
    return true;
}
