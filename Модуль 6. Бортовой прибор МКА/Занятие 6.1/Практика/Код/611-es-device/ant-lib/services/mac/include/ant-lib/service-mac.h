#pragma once

#include "ant-lib/mif-sock.h"
#include "ant-lib/mif-time.h"
#include "ant-lib/mif-fsys.h"

#include "ant-lib/service-des.h"
#include "ant-lib/xcp-server.h"

enum
{
    MAC_PROTOCOL_IDX_XCP  = 0,
    MAC_PROTOCOL_IDX_XCPT = 1, // the socket of telemetry, told about after telemetry_init()
    MAC_PROTOCOL_NumberOfTypes,
};

// The name in DES of the socket of telemetry: XCP the device sends unasked
constexpr const char* MAC_DES_NAME_XCPT = "XCPT";

class ServiceMac
{
public:
    int init(ISock* xcp_sock, ITime* time, IFsys* fsys, xcp_device_t device);
    int handle();

    /// @param sock  socket of all telemetries of the service, a socket of a topic for example. The des
    ///              service tells about it as XCPT, without the topics: they are the settings of
    ///              telemetry, not of the socket
    int telemetry_init(ISock* sock);

    /**
     * @brief Send the parameters periodically. After telemetry_init()
     *
     * @param dst  where to send, as given to sock->sendto(): an address and a port, or an interface
     *             and a topic
     * @return >= 0 created, < 0 error
     */
    int telemetry_cfg(const char** names, uint16_t count, sock_addr_t dst, uint32_t period_ms);

    const des_introduce_t* get_des_introduce();

private:
    XcpServer _xcp;
    ITime*    _time = nullptr;

    des_p_introduce_t _protocols[MAC_PROTOCOL_NumberOfTypes] = {0};
    des_introduce_t   _introduce                             = {0};
};
