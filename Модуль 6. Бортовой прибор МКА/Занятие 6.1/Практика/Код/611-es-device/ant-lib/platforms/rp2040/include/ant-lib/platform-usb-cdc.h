#pragma once

#include "ant-lib/pif-uart.h"

class UsbCdc : public IUart
{
public:
    int  init();
    int  read(uint8_t* buffer, uint32_t length) override;
    int  write(const uint8_t* data, uint32_t size) override;
    bool connected();
};
