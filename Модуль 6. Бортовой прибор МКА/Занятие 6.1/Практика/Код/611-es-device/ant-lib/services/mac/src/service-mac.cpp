#include "ant-lib/service-mac.h"
#include "ant-lib/service-mac-version.h"
#include "ant-lib/elog.h"

#include <string.h>

ELOG_NAME("MAC");

int ServiceMac::init(ISock* xcp_sock, ITime* time, IFsys* fsys, xcp_device_t device)
{
    xcp_server_init_t xcp_init = {};

    xcp_init.sock   = xcp_sock;
    xcp_init.fsys   = fsys;
    xcp_init.device = device;

    int rc = 0;

    rc = _xcp.init(xcp_init);
    if (rc != XCP_OK)
    {
        ELOG_DEBUG("init error");
    }
    _time = time;

    _protocols[MAC_PROTOCOL_IDX_XCP] = des_p_introduce(_xcp.get_spec(), xcp_sock);

    // XCPT is added by telemetry_init()
    _introduce.spec            = MAC_SPEC;
    _introduce.protocols       = _protocols;
    _introduce.protocols_count = MAC_PROTOCOL_IDX_XCP + 1;

    ELOG_INFO("init done");
    return 0;
}

int ServiceMac::handle()
{
    _xcp.handle();
    return 0;
}

const des_introduce_t* ServiceMac::get_des_introduce()
{
    return &_introduce;
}

int ServiceMac::telemetry_init(ISock* sock)
{
    xcp_telemetry_init_t init = {};

    init.sock = sock;
    init.time = _time;

    int rc = _xcp.telemetry_init(init);
    if (rc < 0)
    {
        return rc;
    }

    // The language is XCP, the name tells the client that the device speaks it unasked
    spec_t spec = _xcp.get_spec();
    memset(spec.name, 0, sizeof(spec.name));
    strncpy(spec.name, MAC_DES_NAME_XCPT, ANT_NAME_LEN);

    _protocols[MAC_PROTOCOL_IDX_XCPT] = des_p_introduce(spec, sock);
    _introduce.protocols_count        = MAC_PROTOCOL_NumberOfTypes;

    return rc;
}

int ServiceMac::telemetry_cfg(const char** names, uint16_t count, sock_addr_t dst, uint32_t period_ms)
{
    xcp_telemetry_cfg_t cfg = {};

    cfg.items       = names;
    cfg.items_count = count;
    cfg.dst         = dst;
    cfg.period_ms   = period_ms;

    return _xcp.telemetry_cfg(cfg);
}
