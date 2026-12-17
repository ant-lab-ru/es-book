#include "ant-lib/xcp-telemetry.h"
#include "ant-lib/xcp-utils.h"

#include "ant-lib/elog.h"

#include "string.h"

ELOG_NAME("XCP");

int XcpTelemetry::init(const xcp_device_t* device, xcp_telemetry_init_t init, uint8_t* buf, uint16_t len)
{
    if (!init.sock || !init.time)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "sock %p, time %p", init.sock, init.time);
        return -XCP_ERR_InvInput;
    }

    _device = device;
    _sock   = init.sock;
    _time   = init.time;
    _buf    = buf;
    _len    = len;
    memset(_table, 0, sizeof(_table));

    return XCP_OK;
}

int XcpTelemetry::cfg(xcp_telemetry_cfg_t cfg)
{
    if (!_device)
    {
        return -XCP_ERR_NotInited;
    }

    if (!cfg.items || !cfg.items_count)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "items %p, count %u", cfg.items, cfg.items_count);
        return -XCP_ERR_InvInput;
    }

    if (cfg.items_count > XCP_TM_CHAIN_ELEM_MAX_COUNT)
    {
        ELOG_ERROR(-XCP_ERR_TmTableCreateErrTooLongChain, "");
        return -XCP_ERR_TmTableCreateErrTooLongChain;
    }

    entry_t* e = nullptr;
    for (int i = 0; i < XCP_TM_TABLE_SIZE && !e; i++)
    {
        e = _table[i].used ? nullptr : &_table[i];
    }
    if (!e)
    {
        ELOG_ERROR(-XCP_ERR_TmTableItemCreateErr, "");
        return -XCP_ERR_TmTableItemCreateErr;
    }

    for (uint16_t i = 0; i < cfg.items_count; i++)
    {
        if (!_find_param(cfg.items[i], &e->chain[i]))
        {
            ELOG_ERROR(-XCP_ERR_TmChainGetParamByNameErr, "");
            return -XCP_ERR_TmChainGetParamByNameErr;
        }
    }

    // A moment ago: the first datagram goes on the next handle()
    e->dst        = cfg.dst;
    e->period_ms  = cfg.period_ms;
    e->next_ms    = _time->get_ms() - 1;
    e->chain_size = cfg.items_count;
    e->used       = true;

    return XCP_OK;
}

bool XcpTelemetry::handle()
{
    if (!_device)
    {
        return false;
    }

    bool rc = false;

    for (int i = 0; i < XCP_TM_TABLE_SIZE; i++)
    {
        entry_t* e = &_table[i];

        // The difference and not the readings: the clock wraps around every 49 days
        if (!e->used || (int32_t)(_time->get_ms() - e->next_ms) <= 0)
        {
            continue;
        }

        e->next_ms = _time->get_ms() + e->period_ms;

        uint16_t size = _fill_chain(e->chain, e->chain_size);
        if (size == 0)
        {
            ELOG_WARN(-XCP_ERR_TmGenerateFail, "");
            continue;
        }

        int sock_rc = _sock->sendto(_buf, size, e->dst);
        if (sock_rc != size)
        {
            ELOG_WARN(-XCP_ERR_TmSockSendFail, "sock rc: %d != size: %u", sock_rc, size);
        }

        rc = true;
    }

    return rc;
}

uint16_t XcpTelemetry::_fill_chain(const uint16_t* chain, uint16_t chain_size)
{
    uint8_t* buf = _buf;
    uint16_t len = _len;

    uint32_t         size       = 0;
    xcp_packs_head_t packs_head = {0};
    bool             pack       = chain_size > 1;

    if (pack)
    {
        packs_head.err_f = false;
        packs_head.type  = XCP_HEAD_TYPE_PACKS;
        packs_head.dir   = XCP_HEAD_DIR_SERVER_TO_CLIENT;
        packs_head.cnt   = 0;

        size += XCP_PACKET_PACKS_HEAD_SIZE;
    }

    for (int i = 0; i < chain_size; i++)
    {
        uint16_t indx = chain[i];

        if (size >= len)
        {
            ELOG_ERROR(-XCP_ERR_TmChainSizeLenErr, "");
            return 0;
        }

        xcp_one_pack_head_t one_pack_head = {0};
        if (pack)
        {
            // one pack head
            one_pack_head.pack_indx = i;
            one_pack_head.size      = 0; // fills after the parameter is read

            // space for one pack head
            size += XCP_PACKET_ONE_PACK_HEAD_SIZE;

            // inc packs head counter
            packs_head.cnt += 1;
        }

        uint16_t param_packet_size = _fill_param(indx, &buf[size], len - size);

        if (param_packet_size == 0)
        {
            ELOG_ERROR(-XCP_ERR_TmChainParamGetFatalErr, "");
            return 0;
        }

        if (pack)
        {
            // fills one pack head
            one_pack_head.size = param_packet_size;
            xcp_fill_one_pack_head(&buf[size - XCP_PACKET_ONE_PACK_HEAD_SIZE], &one_pack_head);
        }

        size += param_packet_size;
    }

    if (pack)
    {
        xcp_fill_packs_head(&buf[0], &packs_head);
    }

    return size;
}

uint16_t XcpTelemetry::_fill_param(uint16_t indx, uint8_t* buf, uint16_t len)
{
    const xcpp_item_t* i = &_device->api->xcpp[indx];

    uint16_t plen = len - XCP_PACKET_HEAD_SIZE;
    uint8_t* pbuf = &buf[XCP_PACKET_HEAD_SIZE];

    if (i->attr == XCPP_ATTR_WO)
    {
        ELOG_WARN(-XCP_ERR_InvAttr, "");
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_TELEM_NOT_PERMITTED, XCP_HEAD_TYPE_PTELEM);
    }

    if (plen < i->size)
    {
        ELOG_WARN(-XCP_ERR_InvLen, "%u<%u", plen, i->size);
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_TELEM_BUFFER_TOO_SMALL, XCP_HEAD_TYPE_PTELEM);
    }

    // Call only one getter
    if (i->get)
    {
        int rc = i->get(_device, pbuf);
        if (rc == -DPI_ERR_NotAssigned)
        {
            ELOG_WARN(-XCP_ERR_ImplNotAssigned, "param %u", indx);
            return xcp_make_error(indx, i->hash, buf, len, XCP_RC_IMPL_NOT_ASSIGNED, XCP_HEAD_TYPE_PTELEM);
        }
        if (rc != DPI_OK)
        {
            ELOG_WARN(-XCP_ERR_InvGetUrc, "");
            return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_TELEM_USER_CALLBACK_RETURNED_ERROR,
                                  XCP_HEAD_TYPE_PTELEM);
        }
    }
    else
    {
        ELOG_WARN(-XCP_ERR_InvGetPtr, "");
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_TELEM_USER_CALLBACK_NOT_ASSIGNED,
                              XCP_HEAD_TYPE_PTELEM, "");
    }

    ELOG_INFO("param %u get done", indx);
    return xcp_make_pload(indx, i->hash, buf, len, i->size, XCP_HEAD_TYPE_PTELEM);
}

bool XcpTelemetry::_find_param(const char* name, uint16_t* indx)
{
    for (int i = 0; i < _device->api->cntp; i++)
    {
        if (strncmp(_device->api->xcpp[i].name, name, UINT8_MAX))
        {
            continue;
        }

        *indx = i;
        return true;
    }

    return false;
}
