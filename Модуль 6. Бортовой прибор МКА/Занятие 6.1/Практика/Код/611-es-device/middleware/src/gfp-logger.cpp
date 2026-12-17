#include "es-mw/gfp-logger.h"

void GfpLogger::init(RwGfpUart* rw, uint8_t upi)
{
    _rw  = rw;
    _upi = upi;
}

void GfpLogger::log(const char* data, uint16_t size)
{
    if (_rw)
    {
        _rw->write(_upi, data, size);
    }
}
