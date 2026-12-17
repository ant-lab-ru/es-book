// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ES-VD virtual device interface
 */

#include "ant-lib/es-vd-dpi.h"

//==============================================================================
// Stubs
//==============================================================================

int EsVdDpi::temperature_c_get(float*)
{
    return -DPI_ERR_Unsupported;
}

int EsVdDpi::pressure_pa_get(float*)
{
    return -DPI_ERR_Unsupported;
}

int EsVdDpi::humidity_pct_get(float*)
{
    return -DPI_ERR_Unsupported;
}

int EsVdDpi::sensor_valid_get(bool*)
{
    return -DPI_ERR_Unsupported;
}

int EsVdDpi::led_period_ms_get(uint16_t*)
{
    return -DPI_ERR_Unsupported;
}

int EsVdDpi::led_period_ms_set(const uint16_t*)
{
    return -DPI_ERR_Unsupported;
}

int EsVdDpi::tc_count_get(uint32_t*)
{
    return -DPI_ERR_Unsupported;
}

// clang-format on
