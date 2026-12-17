#include "board-pif.h"

#include "hardware/i2c.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#include <string.h>

static constexpr uint     LCD_MISO_PIN      = 16;
static constexpr uint     LCD_CS_PIN        = 17;
static constexpr uint     LCD_SCK_PIN       = 18;
static constexpr uint     LCD_MOSI_PIN      = 19;
static constexpr uint     LCD_DC_PIN        = 20;
static constexpr uint     LCD_RESET_PIN     = 21;
static constexpr uint     LCD_BACKLIGHT_PIN = 22;
static constexpr uint     LCD_SPI_HZ        = 10000000;
static constexpr uint     BME280_SDA_PIN    = 8;
static constexpr uint     BME280_SCL_PIN    = 9;
static constexpr uint     BME280_I2C_HZ     = 100000;
static constexpr uint32_t BME280_TIMEOUT_US = 30000;

static uint8_t bme280_address = 0x76;

static uint lcd_cs_pin        = LCD_CS_PIN;
static uint lcd_dc_pin        = LCD_DC_PIN;
static uint lcd_reset_pin     = LCD_RESET_PIN;
static uint lcd_backlight_pin = LCD_BACKLIGHT_PIN;

static void pin_set(void* context, bool high)
{
    gpio_put(*(const uint*)context, high);
}

static bool pin_get(void* context)
{
    return gpio_get(*(const uint*)context);
}

static void pin_out(gpio_pif_t* pif, uint* pin, bool level)
{
    gpio_init(*pin);
    gpio_disable_pulls(*pin);
    gpio_put(*pin, level);
    gpio_set_dir(*pin, GPIO_OUT);
    pif->context = pin;
    pif->set     = pin_set;
    pif->get     = pin_get;
}

static void delay_ms(void* context, uint32_t ms)
{
    (void)context;
    sleep_ms(ms);
}

static uint64_t now_ms(void* context)
{
    (void)context;
    return time_us_64() / 1000u;
}

static bool i2c_read(void* context, uint8_t reg, uint8_t* buffer, size_t length)
{
    uint8_t         address  = *(const uint8_t*)context;
    absolute_time_t deadline = make_timeout_time_us(BME280_TIMEOUT_US);
    if (i2c_write_blocking_until(i2c0, address, &reg, 1, true, deadline) != 1)
    {
        return false;
    }
    return i2c_read_blocking_until(i2c0, address, buffer, length, false, deadline) == (int)length;
}

static bool i2c_write(void* context, uint8_t reg, const uint8_t* data, size_t size)
{
    uint8_t address = *(const uint8_t*)context;
    uint8_t bytes[257];
    if (size == 0 || size > sizeof(bytes) - 1)
    {
        return false;
    }
    bytes[0] = reg;
    memcpy(bytes + 1, data, size);
    return i2c_write_timeout_us(i2c0, address, bytes, size + 1, false, BME280_TIMEOUT_US) == (int)(size + 1);
}

static size_t spi_read(void* context, uint8_t* buffer, size_t length)
{
    return (size_t)spi_read_blocking((spi_inst_t*)context, 0, buffer, length);
}

static size_t spi_write(void* context, const uint8_t* data, size_t size)
{
    return (size_t)spi_write_blocking((spi_inst_t*)context, data, size);
}

void board_pif_init(es_pif_t* pif)
{
    spi_init(spi0, LCD_SPI_HZ);
    gpio_set_function(LCD_MISO_PIN, GPIO_FUNC_SPI);
    gpio_set_function(LCD_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(LCD_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_pull_down(LCD_MISO_PIN);

    pif->lcd_spi.context = spi0;
    pif->lcd_spi.read    = spi_read;
    pif->lcd_spi.write   = spi_write;

    pin_out(&pif->lcd_cs, &lcd_cs_pin, true);
    pin_out(&pif->lcd_dc, &lcd_dc_pin, false);
    pin_out(&pif->lcd_reset, &lcd_reset_pin, true);
    pin_out(&pif->lcd_backlight, &lcd_backlight_pin, false);

    i2c_init(i2c0, BME280_I2C_HZ);
    gpio_disable_pulls(BME280_SDA_PIN);
    gpio_disable_pulls(BME280_SCL_PIN);
    gpio_set_function(BME280_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(BME280_SCL_PIN, GPIO_FUNC_I2C);

    pif->bme280.context = &bme280_address;
    pif->bme280.read    = i2c_read;
    pif->bme280.write   = i2c_write;

    pif->time.context  = nullptr;
    pif->time.delay_ms = delay_ms;
    pif->time.now_ms   = now_ms;
}
