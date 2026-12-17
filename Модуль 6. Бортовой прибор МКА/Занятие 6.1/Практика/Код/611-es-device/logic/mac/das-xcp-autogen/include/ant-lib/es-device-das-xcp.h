// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ES-DEVICE virtual device XCP DAS
 */

#pragma once

#include "ant-lib/es-device-dpi.h"
#include "ant-lib/es-vd-dpi.h"
#include "ant-lib/elog-vd-dpi.h"

#include "ant-lib/xcp-types.h"

//==============================================================================
// What the device answers for
//
//   name                       indx   hash   size   attr   from
//   temperature_c                 0   0xb1      4   ro     es-vd
//   pressure_pa                   1   0x58      4   ro     es-vd
//   humidity_pct                  2   0x0f      4   ro     es-vd
//   sensor_valid                  3   0x78      1   ro     es-vd
//   led_period_ms                 4   0x10      2   rw     es-vd
//   tc_count                      5   0x03      4   ro     es-vd
//   elog_countlog                 6   0x3c    200   ro     elog-vd
//   elog_errors                   7   0xff    200   ro     elog-vd
//   elog_warns                    8   0xf8    200   ro     elog-vd
//   elog_events                   9   0x68    200   ro     elog-vd
//   elog_errors_count            10   0xf0      4   ro     elog-vd
//   elog_warns_count             11   0xa8      4   ro     elog-vd
//   elog_delete_countlog()        0   0x6f      0   exec   elog-vd
//   elog_delete_errors()          1   0x4b      0   exec   elog-vd
//   elog_delete_warns()           2   0xd2      0   exec   elog-vd
//   elog_set_timelog_level()      3   0x5b      1   exec   elog-vd
//==============================================================================

//==============================================================================
// es_device_xcp definition
//==============================================================================

/* The device as the server takes it, built from what implements it: its own
 * interface, and one object for every description it included, in the order
 * they were included.
 *
 * What comes back is a value, so there is nothing here for anyone to declare,
 * own or keep alive — the server holds the copy, and the pointers inside point
 * at what was going to outlive it anyway. */
xcp_device_t es_device_xcp(EsVdDpi* es_vd, ElogVdDpi* elog_vd);

// clang-format on
