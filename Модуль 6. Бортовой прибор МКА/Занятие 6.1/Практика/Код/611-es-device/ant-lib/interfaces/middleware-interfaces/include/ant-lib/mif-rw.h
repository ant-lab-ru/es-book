#pragma once

#include "stdint.h"

class IRo
{
public:
    virtual int read(void* buffer, uint32_t length) = 0;
};

class IWo
{
public:
    virtual int write(const void* data, uint32_t size) = 0;
};

class IRw : public IRo, public IWo
{
};
