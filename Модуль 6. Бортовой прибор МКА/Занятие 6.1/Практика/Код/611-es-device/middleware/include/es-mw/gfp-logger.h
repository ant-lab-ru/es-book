#pragma once

#include "ant-lib/elog-logger-if.h"
#include "ant-lib/rw-gfp-uart.h"

class GfpLogger : public ILoggerElog
{
public:
    void init(RwGfpUart* rw, uint8_t upi);
    void log(const char* data, uint16_t size) override;

private:
    RwGfpUart* _rw  = nullptr;
    uint8_t    _upi = 0;
};
