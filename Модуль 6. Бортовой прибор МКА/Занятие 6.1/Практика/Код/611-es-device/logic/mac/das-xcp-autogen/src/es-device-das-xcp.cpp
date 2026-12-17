// clang-format off

/* DO NOT CHANGE THIS FILE!
 * This is autogen file that describes ES-DEVICE virtual device XCP DAS
 */

#include "ant-lib/es-device-das-xcp.h"

#include "string.h"

//==============================================================================
// What the device says about itself
//==============================================================================

namespace
{

/* The description of this device, zipped, as it is handed out over the
 * system commands. The device never opens it: it only sends the bytes. */
const uint8_t DESCRIPTION[] = {
    0x50, 0x4b, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
    0x21, 0x00, 0xc7, 0x79, 0xc8, 0xea, 0x23, 0x02, 0x00, 0x00, 0xf2, 0x04,
    0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x65, 0x73, 0x2d, 0x64, 0x65, 0x76,
    0x69, 0x63, 0x65, 0x2e, 0x6a, 0x73, 0x6f, 0x6e, 0x95, 0x54, 0xc1, 0x6e,
    0xd3, 0x40, 0x10, 0xbd, 0xf7, 0x2b, 0x56, 0x91, 0x90, 0x12, 0xc9, 0x6a,
    0x4d, 0xa0, 0xa8, 0x82, 0x1b, 0x88, 0x23, 0x5f, 0x10, 0x45, 0x2b, 0x63,
    0x6f, 0xa9, 0xa5, 0xb5, 0xd7, 0x5a, 0xaf, 0x53, 0xa1, 0x28, 0x52, 0x1b,
    0x0e, 0x1c, 0xa8, 0xa8, 0xb8, 0x72, 0x41, 0xfc, 0x81, 0x55, 0x12, 0xb0,
    0xda, 0xa4, 0x48, 0x7c, 0xc1, 0xf8, 0x8f, 0x98, 0x9d, 0x4d, 0x1d, 0xa7,
    0x0d, 0x50, 0x2e, 0xb6, 0xf7, 0xed, 0x9b, 0x37, 0x6f, 0x9e, 0xbd, 0x1e,
    0xef, 0x30, 0xd6, 0x11, 0x69, 0x91, 0xe4, 0x9d, 0xa7, 0x6c, 0x3c, 0xf1,
    0xec, 0x32, 0x37, 0xba, 0x08, 0x0d, 0x01, 0xb8, 0x44, 0x20, 0x54, 0x45,
    0x6a, 0xa4, 0x7a, 0xc3, 0x43, 0x21, 0x25, 0x37, 0xb8, 0x31, 0xa0, 0x0d,
    0xbb, 0x75, 0x14, 0x68, 0x96, 0xa8, 0xa8, 0x90, 0x62, 0xf0, 0x78, 0xd8,
    0xf1, 0x6e, 0xf0, 0x38, 0x35, 0x0f, 0x9f, 0x70, 0xc3, 0x42, 0x15, 0x89,
    0x35, 0x5a, 0xac, 0x61, 0x54, 0xdc, 0xc4, 0x0f, 0x10, 0x96, 0x62, 0x24,
    0xe4, 0x5d, 0x58, 0x8b, 0x5c, 0xe8, 0x91, 0x88, 0x3a, 0xb4, 0x31, 0xc4,
    0xab, 0x33, 0x9a, 0x05, 0x3a, 0x20, 0xe3, 0xce, 0x4e, 0x47, 0x2b, 0x76,
    0x28, 0x55, 0x60, 0x98, 0x11, 0x49, 0x26, 0x74, 0x60, 0x0a, 0x2d, 0x78,
    0xc8, 0xf6, 0xf6, 0x58, 0x3d, 0x85, 0x39, 0x2c, 0xe0, 0x27, 0xcc, 0xeb,
    0x13, 0x28, 0xeb, 0x69, 0xfd, 0xce, 0xde, 0x3d, 0xf6, 0xab, 0x7c, 0xc1,
    0xba, 0xcf, 0x5f, 0xbd, 0xec, 0x1f, 0xf8, 0xbd, 0x55, 0xdf, 0xb5, 0x4a,
    0x86, 0x7d, 0x73, 0x2b, 0x91, 0x05, 0x56, 0x03, 0x66, 0x50, 0xc2, 0x05,
    0x5c, 0xa1, 0xd2, 0x12, 0x2a, 0x98, 0x7b, 0x0c, 0xbe, 0x40, 0xf9, 0xe7,
    0xf2, 0xa3, 0x22, 0x89, 0xa3, 0xd8, 0xbc, 0xe5, 0x59, 0x68, 0xa8, 0xfe,
    0x1a, 0x5d, 0x2c, 0xf1, 0x7a, 0x0a, 0x15, 0xf9, 0xb9, 0xaa, 0xcf, 0x70,
    0x5d, 0xd6, 0xe7, 0x8c, 0x64, 0x4b, 0xf8, 0xee, 0xb6, 0xd1, 0xde, 0x99,
    0xc7, 0x1e, 0x6c, 0x53, 0x7e, 0xad, 0x94, 0x64, 0xb9, 0x48, 0x73, 0xa5,
    0xf9, 0x28, 0x90, 0x71, 0x64, 0x85, 0x1d, 0xcd, 0xe9, 0x5f, 0xe0, 0x84,
    0xef, 0x51, 0x6a, 0x5e, 0x4f, 0xd1, 0x5f, 0x05, 0x3f, 0x70, 0x6a, 0x3b,
    0x33, 0x79, 0xb6, 0x9d, 0x66, 0xae, 0x03, 0x5c, 0x13, 0xf5, 0x04, 0x96,
    0xf5, 0x87, 0x46, 0xff, 0x98, 0x35, 0x2f, 0x48, 0x8a, 0x88, 0x63, 0x84,
    0xb1, 0x8a, 0x78, 0x92, 0x93, 0x7b, 0x97, 0x5d, 0x85, 0x85, 0x33, 0x86,
    0xa2, 0x15, 0x7c, 0xc3, 0x36, 0x4e, 0x14, 0x27, 0xb2, 0x62, 0x56, 0x74,
    0xe6, 0x18, 0x36, 0x5b, 0x58, 0xd4, 0xa7, 0x1e, 0xdb, 0xf7, 0x77, 0x77,
    0xf7, 0x7d, 0xdf, 0x7f, 0xe6, 0xde, 0x81, 0x4d, 0xef, 0x12, 0x19, 0x0b,
    0x2a, 0x46, 0x1e, 0x83, 0xaf, 0xf0, 0x09, 0x3e, 0xb7, 0x66, 0xb4, 0x1e,
    0x1e, 0xf5, 0xd1, 0x83, 0x09, 0x39, 0x7d, 0x27, 0xae, 0x3d, 0x35, 0x5f,
    0xd6, 0xe7, 0xb6, 0xcd, 0x56, 0x2d, 0xb4, 0x61, 0x83, 0xbc, 0xc4, 0x5c,
    0x3f, 0x62, 0x06, 0xab, 0x89, 0x5b, 0xc2, 0xb7, 0x3e, 0x63, 0x26, 0xe8,
    0x79, 0x05, 0x0e, 0xfa, 0xfe, 0xf0, 0x5f, 0x5c, 0xa1, 0xb5, 0xd2, 0xf9,
    0x7d, 0x98, 0xc7, 0x81, 0x4e, 0xef, 0x45, 0xc4, 0x0f, 0x3e, 0x35, 0xb7,
    0x99, 0x4d, 0x02, 0xad, 0xae, 0xbc, 0x7d, 0x64, 0xee, 0x92, 0xa8, 0xe1,
    0x8a, 0x83, 0x94, 0x21, 0x9d, 0x8f, 0x20, 0x34, 0xb1, 0x4a, 0x5b, 0x07,
    0x64, 0xdc, 0x14, 0x11, 0x73, 0xe2, 0x6a, 0x23, 0x21, 0x85, 0x11, 0x4d,
    0x12, 0xdd, 0x9e, 0x0d, 0xdc, 0x81, 0x8d, 0xe9, 0x9b, 0xc6, 0x7f, 0x55,
    0x70, 0x4e, 0x37, 0xea, 0x1d, 0xc4, 0x0e, 0xb5, 0x4a, 0xfe, 0x4f, 0x8b,
    0x06, 0xda, 0x90, 0x22, 0x64, 0xbb, 0x12, 0x15, 0xe6, 0xc2, 0x70, 0x13,
    0x27, 0xf4, 0x4c, 0x3f, 0x92, 0xee, 0xc6, 0x6f, 0xa5, 0x47, 0xb9, 0xec,
    0x4c, 0x7e, 0x03, 0x50, 0x4b, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00,
    0x00, 0x08, 0x00, 0x00, 0x00, 0x21, 0x00, 0xc7, 0x79, 0xc8, 0xea, 0x23,
    0x02, 0x00, 0x00, 0xf2, 0x04, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x65, 0x73, 0x2d, 0x64, 0x65, 0x76, 0x69, 0x63, 0x65, 0x2e, 0x6a,
    0x73, 0x6f, 0x6e, 0x50, 0x4b, 0x05, 0x06, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x3c, 0x00, 0x00, 0x00, 0x4f, 0x02, 0x00, 0x00, 0x00,
    0x00,
};

} // namespace

//==============================================================================
// The device behind the tables
//==============================================================================

namespace
{

/* Where a value that needs alignment is served. Two unions and not one:
 * an action has both of its sides live at the same time.
 *
 * What travels is the size the description gives, never sizeof: the tail a
 * compiler pads a type with is not on the wire, and writing it would go past
 * what the server set aside for the value. */
union
{
    uint16_t led_period_ms;
} IN;

union
{
    float                               temperature_c;
    float                               pressure_pa;
    float                               humidity_pct;
    uint16_t                            led_period_ms;
    uint32_t                            tc_count;
    countlog_cell_t                     elog_countlog[20];
    countlog_cell_t                     elog_errors[20];
    countlog_cell_t                     elog_warns[20];
    countlog_cell_t                     elog_events[20];
    uint32_t                            elog_errors_count;
    uint32_t                            elog_warns_count;
    elog_vd_elog_delete_countlog_resp_t elog_delete_countlog;
    elog_vd_elog_delete_errors_resp_t   elog_delete_errors;
    elog_vd_elog_delete_warns_resp_t    elog_delete_warns;
} OUT;

int xcp_temperature_c_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((EsVdDpi*)self->impl[0])->temperature_c_get(&OUT.temperature_c);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.temperature_c, 4);
    }

    return rc;
}

int xcp_pressure_pa_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((EsVdDpi*)self->impl[0])->pressure_pa_get(&OUT.pressure_pa);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.pressure_pa, 4);
    }

    return rc;
}

int xcp_humidity_pct_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((EsVdDpi*)self->impl[0])->humidity_pct_get(&OUT.humidity_pct);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.humidity_pct, 4);
    }

    return rc;
}

int xcp_sensor_valid_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    return ((EsVdDpi*)self->impl[0])->sensor_valid_get((bool*)value);
}

int xcp_led_period_ms_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((EsVdDpi*)self->impl[0])->led_period_ms_get(&OUT.led_period_ms);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.led_period_ms, 2);
    }

    return rc;
}

int xcp_led_period_ms_set(const xcp_device_t* self, const void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    memcpy(&IN.led_period_ms, value, 2);
    return ((EsVdDpi*)self->impl[0])->led_period_ms_set(&IN.led_period_ms);
}

int xcp_tc_count_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[0])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((EsVdDpi*)self->impl[0])->tc_count_get(&OUT.tc_count);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.tc_count, 4);
    }

    return rc;
}

int xcp_elog_countlog_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_countlog_get(OUT.elog_countlog);
    if (rc == DPI_OK)
    {
        memcpy(value, OUT.elog_countlog, 200);
    }

    return rc;
}

int xcp_elog_errors_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_errors_get(OUT.elog_errors);
    if (rc == DPI_OK)
    {
        memcpy(value, OUT.elog_errors, 200);
    }

    return rc;
}

int xcp_elog_warns_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_warns_get(OUT.elog_warns);
    if (rc == DPI_OK)
    {
        memcpy(value, OUT.elog_warns, 200);
    }

    return rc;
}

int xcp_elog_events_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_events_get(OUT.elog_events);
    if (rc == DPI_OK)
    {
        memcpy(value, OUT.elog_events, 200);
    }

    return rc;
}

int xcp_elog_errors_count_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_errors_count_get(&OUT.elog_errors_count);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.elog_errors_count, 4);
    }

    return rc;
}

int xcp_elog_warns_count_get(const xcp_device_t* self, void* value)
{
    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_warns_count_get(&OUT.elog_warns_count);
    if (rc == DPI_OK)
    {
        memcpy(value, &OUT.elog_warns_count, 4);
    }

    return rc;
}

int xcp_elog_delete_countlog_exec(const xcp_device_t* self, const void* args, void* resp)
{
    (void)args;

    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_delete_countlog_exec(&OUT.elog_delete_countlog, 0);
    if (rc == DPI_OK)
    {
        memcpy(resp, &OUT.elog_delete_countlog, 4);
    }

    return rc;
}

int xcp_elog_delete_errors_exec(const xcp_device_t* self, const void* args, void* resp)
{
    (void)args;

    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_delete_errors_exec(&OUT.elog_delete_errors, 0);
    if (rc == DPI_OK)
    {
        memcpy(resp, &OUT.elog_delete_errors, 4);
    }

    return rc;
}

int xcp_elog_delete_warns_exec(const xcp_device_t* self, const void* args, void* resp)
{
    (void)args;

    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    int rc = ((ElogVdDpi*)self->impl[1])->elog_delete_warns_exec(&OUT.elog_delete_warns, 0);
    if (rc == DPI_OK)
    {
        memcpy(resp, &OUT.elog_delete_warns, 4);
    }

    return rc;
}

int xcp_elog_set_timelog_level_exec(const xcp_device_t* self, const void* args, void* resp)
{
    (void)resp;

    if (!self->impl[1])
    {
        return -DPI_ERR_NotAssigned;
    }

    return ((ElogVdDpi*)self->impl[1])->elog_set_timelog_level_exec((const elog_vd_elog_set_timelog_level_args_t*)args, 0);
}

// name, get, set, size, attr, hash
const xcpp_item_t PARAMS[] = {
    {"temperature_c",     xcp_temperature_c_get,     nullptr,               4,   XCPP_ATTR_RO, 0xb1},
    {"pressure_pa",       xcp_pressure_pa_get,       nullptr,               4,   XCPP_ATTR_RO, 0x58},
    {"humidity_pct",      xcp_humidity_pct_get,      nullptr,               4,   XCPP_ATTR_RO, 0x0f},
    {"sensor_valid",      xcp_sensor_valid_get,      nullptr,               1,   XCPP_ATTR_RO, 0x78},
    {"led_period_ms",     xcp_led_period_ms_get,     xcp_led_period_ms_set, 2,   XCPP_ATTR_RW, 0x10},
    {"tc_count",          xcp_tc_count_get,          nullptr,               4,   XCPP_ATTR_RO, 0x03},
    {"elog_countlog",     xcp_elog_countlog_get,     nullptr,               200, XCPP_ATTR_RO, 0x3c},
    {"elog_errors",       xcp_elog_errors_get,       nullptr,               200, XCPP_ATTR_RO, 0xff},
    {"elog_warns",        xcp_elog_warns_get,        nullptr,               200, XCPP_ATTR_RO, 0xf8},
    {"elog_events",       xcp_elog_events_get,       nullptr,               200, XCPP_ATTR_RO, 0x68},
    {"elog_errors_count", xcp_elog_errors_count_get, nullptr,               4,   XCPP_ATTR_RO, 0xf0},
    {"elog_warns_count",  xcp_elog_warns_count_get,  nullptr,               4,   XCPP_ATTR_RO, 0xa8},
};

// name, exec, args size, response size, hash, reserved
const xcpa_item_t ACTIONS[] = {
    {"elog_delete_countlog",   xcp_elog_delete_countlog_exec,   0, 4, 0x6f, 0, 0, 0},
    {"elog_delete_errors",     xcp_elog_delete_errors_exec,     0, 4, 0x4b, 0, 0, 0},
    {"elog_delete_warns",      xcp_elog_delete_warns_exec,      0, 4, 0xd2, 0, 0, 0},
    {"elog_set_timelog_level", xcp_elog_set_timelog_level_exec, 1, 0, 0x5b, 0, 0, 0},
};

const xcp_api_t API = {
    sizeof(PARAMS) / sizeof(PARAMS[0]),
    sizeof(ACTIONS) / sizeof(ACTIONS[0]),
    PARAMS,
    ACTIONS,
    DESCRIPTION,
    sizeof(DESCRIPTION),
};

} // namespace

//==============================================================================
// Runtime
//==============================================================================

static_assert(2 <= XCP_DEVICE_IMPL_MAX,
    "ES-DEVICE is made of 2 implementations, more than XCP_DEVICE_IMPL_MAX allows: raise XCP_DEVICE_IMPL_MAX in the project");

xcp_device_t es_device_xcp(EsVdDpi* es_vd, ElogVdDpi* elog_vd)
{
    xcp_device_t built = {};

    built.api = &API;
    built.impl[0] = es_vd;
    built.impl[1] = elog_vd;

    return built;
}

// clang-format on
