#include "ant-lib/platform-uart.h"

int Uart::read(uint8_t* buffer, uint32_t lenght)
{
    uint32_t bytes_moved = 0;

    while (bytes_moved < lenght && uart_is_readable(_uart))
    {
        buffer[bytes_moved] = uart_getc(_uart);
        bytes_moved++;
    }

    return bytes_moved;
}

int Uart::write(const uint8_t* data, uint32_t size)
{
    uart_write_blocking(_uart, data, size);
    return size;
}

bool Uart::wait_read_data(uint32_t timeout_us)
{
    return uart_is_readable_within_us(_uart, timeout_us);
}

void Uart::flush()
{
    while (uart_is_readable_within_us(_uart, 10))
    {
        char c = uart_getc(_uart);
    }
}
