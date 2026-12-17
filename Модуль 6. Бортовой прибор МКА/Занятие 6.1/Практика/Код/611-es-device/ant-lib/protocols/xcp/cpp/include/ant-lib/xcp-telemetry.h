#pragma once

// Std includes
#include <stdint.h>

// Interfaces
#include "ant-lib/mif-sock.h"
#include "ant-lib/mif-time.h"

#include "ant-lib/xcp-types.h"

#ifndef XCP_TM_TABLE_SIZE
#define XCP_TM_TABLE_SIZE 10
#endif

#ifndef XCP_TM_CHAIN_ELEM_MAX_COUNT
#define XCP_TM_CHAIN_ELEM_MAX_COUNT 16
#endif

/// @brief What all telemetries of a device have in common
typedef struct
{
    ISock* sock; ///< socket to send through, a socket of a topic for example; it is never read
    ITime* time;
} xcp_telemetry_init_t;

/// @brief One telemetry
typedef struct
{
    const char** items;       ///< names of the parameters, sent as one datagram
    uint16_t     items_count; ///< 1..XCP_TM_CHAIN_ELEM_MAX_COUNT
    sock_addr_t  dst;         ///< where to send, as given to sock->sendto()
    uint32_t     period_ms;
} xcp_telemetry_cfg_t;

class XcpServer;

/**
 * @brief The device speaking XCP unasked: parameters sent periodically.
 *
 * A part of XcpServer and not for use on its own: a device is one, and so are the
 * thread that calls its getters and the buffer a packet is made in. Everything
 * here is private, the way in is XcpServer::telemetry_init() and telemetry_cfg().
 *
 * The code is apart from the requests because the work is different: the server
 * answers whoever asks, through the socket it reads; telemetry is started by the
 * device, and no answer comes back.
 */
class XcpTelemetry
{
private:
    friend class XcpServer;

    struct entry_t
    {
        bool        used;
        sock_addr_t dst;
        uint32_t    period_ms;
        uint32_t    next_ms;
        uint16_t    chain[XCP_TM_CHAIN_ELEM_MAX_COUNT];
        uint16_t    chain_size;
    };

    XcpTelemetry() {};

    const xcp_device_t* _device = nullptr;
    ISock*              _sock   = nullptr;
    ITime*              _time   = nullptr;
    uint8_t*            _buf    = nullptr;
    uint16_t            _len    = 0;

    entry_t _table[XCP_TM_TABLE_SIZE] = {};

    /// @brief Starts afresh: telemetries configured before are forgotten
    int init(const xcp_device_t* device, xcp_telemetry_init_t init, uint8_t* buf, uint16_t len);
    int cfg(xcp_telemetry_cfg_t cfg);

    /// @return true when a datagram was sent; false before init()
    bool handle();

    uint16_t _fill_chain(const uint16_t* chain, uint16_t chain_size);
    uint16_t _fill_param(uint16_t indx, uint8_t* buf, uint16_t len);
    bool     _find_param(const char* name, uint16_t* indx);
};
