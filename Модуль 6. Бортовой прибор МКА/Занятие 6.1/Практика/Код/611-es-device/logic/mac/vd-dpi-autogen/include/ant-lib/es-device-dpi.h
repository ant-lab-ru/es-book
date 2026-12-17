// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ES-DEVICE virtual device interface
 */

#pragma once

#include <stdint.h>

#include "ant-lib/dpi-rc.h"
#include "ant-lib/es-vd-dpi.h"
#include "ant-lib/elog-vd-dpi.h"

//==============================================================================
// Contract
//==============================================================================

/* Folded from what this description declares, by the rules of PSIG 1. */
#define ES_DEVICE_DPI_PSIG 0x00000000u

static_assert(ES_VD_DPI_PSIG == 0x3cbb82d1u,
    "\n"
    "  The interface of es-vd and the description it stands for have drifted apart.\n"
    "\n"
    "  ant-lib/es-vd-dpi.h was generated from a different es-vd.json than the one\n"
    "  read while generating es-device.\n"
    "\n"
    "  Usually this means es-vd.json was edited and the interface was never\n"
    "  generated from it again.\n"
    "\n"
    "  To fix: generate es-vd again, then rebuild es-device.\n"
    "\n"
    "  CAREFUL: es-vd lives in ant-lib and is included in more than this one place.\n"
    "  Editing it changes the contract for every device and every driver that\n"
    "  includes it, and is not something to do in passing.\n");

static_assert(ELOG_VD_DPI_PSIG == 0xaea4e12au,
    "\n"
    "  The interface of elog-vd and the description it stands for have drifted apart.\n"
    "\n"
    "  ant-lib/elog-vd-dpi.h was generated from a different elog-vd.json than the one\n"
    "  read while generating es-device.\n"
    "\n"
    "  Usually this means elog-vd.json was edited and the interface was never\n"
    "  generated from it again.\n"
    "\n"
    "  To fix: generate elog-vd again, then rebuild es-device.\n"
    "\n"
    "  CAREFUL: elog-vd lives in ant-lib and is included in more than this one place.\n"
    "  Editing it changes the contract for every device and every driver that\n"
    "  includes it, and is not something to do in passing.\n");

//==============================================================================
// EsDeviceDpi definition
//==============================================================================

class EsDeviceDpi
{
public:
};

// clang-format on
