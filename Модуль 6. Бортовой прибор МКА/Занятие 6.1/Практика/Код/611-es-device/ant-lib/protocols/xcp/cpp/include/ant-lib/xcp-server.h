#pragma once

// Std includes
#include <stdint.h>

// Interfaces
#include "ant-lib/mif-sock.h"
#include "ant-lib/mif-fsys.h"

#include "ant-lib/xcp-telemetry.h"
#include "ant-lib/xcp-types.h"
#include "ant-lib/xcp-version.h"

typedef struct
{
    xcp_device_t device;
    ISock*      sock;
    IFsys*      fsys;
    const char* psav_filename;
} xcp_server_init_t;

class XcpServer
{
public:
    XcpServer() {};

    int init(xcp_server_init_t init);

    /**
     * @brief What all telemetries of the device have in common. After init(), and
     *        needed only by a device that sends telemetry. Calling it again starts
     *        afresh: telemetries configured before are forgotten.
     */
    int telemetry_init(xcp_telemetry_init_t init);

    /**
     * @brief Send the parameters periodically, starting from the next handle(). After
     *        telemetry_init().
     * @return XCP_OK, negative on error; a failed call leaves nothing behind.
     */
    int telemetry_cfg(xcp_telemetry_cfg_t cfg);

    /** One request answered, and the telemetry that is due sent. */
    int handle();

    spec_t get_spec();

private:
    const xcp_api_t* _api  = nullptr;
    ISock*           _sock = nullptr;
    IFsys*           _fsys = nullptr;

    xcp_device_t _device = {};

    const char* _psav_filename = nullptr;

    uint8_t _recv[XCP_PACKET_MAX_SIZE] = {0};
    uint8_t _resp[XCP_PACKET_MAX_SIZE] = {0}; // Answers and telemetry in turn, inside one handle()

    XcpTelemetry _telemetry;

    bool _init_done = false;

    bool     _handle_requests();
    uint16_t _process_request(const uint8_t* data, uint16_t size, uint8_t* buffer, uint16_t length);

    uint16_t _action_exec(xcp_head_t head, const uint8_t* pdata, uint16_t psize, uint8_t* buf, uint16_t len);

    uint16_t _system(xcp_head_t head, const uint8_t* pdata, uint16_t psize, uint8_t* buf, uint16_t len);
    uint16_t _system_echo(xcp_head_t h, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len);
    uint16_t _system_desc_info(xcp_head_t h, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len);
    uint16_t _system_desc_read(xcp_head_t h, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len);

    uint16_t _param(xcp_head_t head, const uint8_t* pdata, uint16_t psize, uint8_t* buf, uint16_t len);
    uint16_t _param_get(uint16_t indx, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len);
    uint16_t _param_set(uint16_t indx, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len);
    uint16_t _param_ctl(uint16_t indx, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len);

    bool _dictionary_insert(xcpp_key_t key, const void* data, uint16_t size);
    bool _dictionary_remove(xcpp_key_t key);
    bool _dictionary_find(xcpp_key_t key, void* buffer, uint16_t lenght);
};
