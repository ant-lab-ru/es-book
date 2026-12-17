#pragma once

#include "ant-lib/spec.h"

constexpr spec_t DES_SPEC = {
    "DES", // module name
    0,     // version major
    2,     // version minor
    0,     // version patch
};

//===================================================================
// Change log
//===================================================================

// v0.2.0 - family, type and protocol of the socket in the protocol records of 0x04 and 0x06
// v0.1.0 - protocols request and response added (0x05 / 0x06)
// v0.0.0 - development
