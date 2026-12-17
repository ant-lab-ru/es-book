#pragma once
#include "stdint.h"
#include "hardware/uart.h"

// Interfaces
#include "ant-lib/pif-uart.h"

class Uart : public IUart
{
public:
    Uart(uart_inst_t* uart) : _uart(uart) {};

    int  read(uint8_t* buffer, uint32_t lenght) override;
    int  write(const uint8_t* data, uint32_t size) override;
    bool wait_read_data(uint32_t timeout_us);
    void flush();

private:
    uart_inst_t* _uart;
};
