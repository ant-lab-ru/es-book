#pragma once

#include <stdint.h>

class ILoggerElog
{
public:
    virtual void log(const char* data, uint16_t size) = 0;
};
