#include "ant-lib/platform-usb-cdc.h"

#include "pico/stdio/driver.h"
#include "pico/stdio_usb.h"
#include "pico/stdlib.h"

int UsbCdc::init()
{
    return stdio_usb_init() ? 0 : -1;
}

int UsbCdc::read(uint8_t* buffer, uint32_t length)
{
    if (length > 0x7FFFFFFF)
    {
        length = 0x7FFFFFFF;
    }
    int rc = stdio_usb.in_chars((char*)buffer, (int)length);
    return rc > 0 ? rc : 0;
}

int UsbCdc::write(const uint8_t* data, uint32_t size)
{
    stdio_usb.out_chars((const char*)data, (int)size);
    return (int)size;
}

bool UsbCdc::connected()
{
    return stdio_usb_connected();
}
