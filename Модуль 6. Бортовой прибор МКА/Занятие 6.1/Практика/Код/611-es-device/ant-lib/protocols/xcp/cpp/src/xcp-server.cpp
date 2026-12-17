#include "ant-lib/xcp-server.h"
#include "ant-lib/xcp-utils.h"

#include "ant-lib/elog.h"
#include "ant-lib/macros.h"

#include "string.h"
#include "stdlib.h"

ELOG_NAME("XCP");

//============================================================================================
//  Public
//============================================================================================

spec_t XcpServer::get_spec()
{
    return XCP_SPEC;
}

int XcpServer::init(xcp_server_init_t init)
{
    if (!init.sock)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "");
        ELOG_DEBUG("Nullptr sock");
        return -XCP_ERR_InvInput;
    }

    if (!init.device.api)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "");
        ELOG_DEBUG("Nullptr api");
        return -XCP_ERR_InvInput;
    }

    _api = init.device.api;

    if (!_api->cnta && !_api->cntp)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "");
        ELOG_DEBUG("Empty api");
        return -XCP_ERR_InvInput;
    }

    if (_api->cnta && !_api->xcpa)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "");
        ELOG_DEBUG("Nullptr actions");
        return -XCP_ERR_InvInput;
    }

    if (_api->cntp && !_api->xcpp)
    {
        ELOG_ERROR(-XCP_ERR_InvInput, "");
        ELOG_DEBUG("Nullptr params");
        return -XCP_ERR_InvInput;
    }

    _sock = init.sock;

    if (init.fsys && init.psav_filename)
    {
        _fsys          = init.fsys;
        _psav_filename = init.psav_filename;
        ;
        int add_vfile_rc = _fsys->add_vfile("mac-desc", (void*)_api->description, _api->description_size);
        if (add_vfile_rc != XCP_OK)
        {
            // Add ERROR
        }
    }

    _device = init.device;

    _init_done = true;

    ELOG_INFO("init done");
    return XCP_OK;
}

int XcpServer::handle()
{
    // Chech if not inited
    if (!_init_done)
    {
        return -XCP_ERR_NotInited;
    }

    bool rc = false;

    rc |= _handle_requests();
    rc |= _telemetry.handle();

    return rc;
}

int XcpServer::telemetry_init(xcp_telemetry_init_t init)
{
    if (!_init_done)
    {
        return -XCP_ERR_NotInited;
    }

    return _telemetry.init(&_device, init, _resp, sizeof(_resp));
}

int XcpServer::telemetry_cfg(xcp_telemetry_cfg_t cfg)
{
    if (!_init_done)
    {
        return -XCP_ERR_NotInited;
    }

    return _telemetry.cfg(cfg);
}

bool XcpServer::_handle_requests()
{
    // Read cmd packet
    sock_addr_t rem = {0};
    int         rc  = _sock->recvfrom(_recv, sizeof(_recv), &rem);
    if (rc == 0)
    {
        return false;
    }

    if (rc < 0 || rc > sizeof(_recv))
    {
        ELOG_WARN(-XCP_ERR_SockRecv, "");
        return false;
    }

    uint16_t pack_len = rc;
    ELOG_DEBUG("read %d bytes from %x,%d", pack_len, rem.addr, rem.port);

    // Process cmd packet
    uint16_t resp_size = _process_request(_recv, pack_len, _resp, sizeof(_resp));
    if (resp_size == 0)
    {
        return false; // nothing to response
    }

    // Send cmd packet
    rc = _sock->sendto(_resp, resp_size, rem);
    if (rc != resp_size)
    {
        ELOG_WARN(-XCP_ERR_SockSend, "sock rc: %d != size: %u", rc, resp_size);
        return true;
    }

    ELOG_DEBUG("write %d bytes to %x,%d", resp_size, rem.addr, rem.port);
    return true;
}

uint16_t XcpServer::_process_request(const uint8_t* data, uint16_t size, uint8_t* buffer, uint16_t length)
{
    if (size < XCP_PACKET_HEAD_SIZE)
    {
        ELOG_WARN(-XCP_ERR_InvPackSize, "%u", size);
        // Host shouldn't send response to invalid packet
        return 0;
    }

    xcp_head_t head = xcp_parse_head(data);

    if (head.dir == XCP_HEAD_DIR_SERVER_TO_CLIENT)
    {
        ELOG_WARN(-XCP_ERR_InvPackDir, "");
        // Host shouldn't send response to invalid packet
        return 0;
    }

    if (head.err_f == true)
    {
        ELOG_WARN(-XCP_ERR_InvPackErrFlag, "");
        // Host shouldn't send response to invalid packet
        return 0;
    }

    const uint8_t* pdata = &data[XCP_PACKET_HEAD_SIZE];
    uint16_t       psize = size - XCP_PACKET_HEAD_SIZE;

    switch (head.type)
    {
        case XCP_HEAD_TYPE_SYSTEM:
            return _system(head, pdata, psize, buffer, length);

        case XCP_HEAD_TYPE_EXEC:
            return _action_exec(head, pdata, psize, buffer, length);

        default:
            return _param(head, pdata, psize, buffer, length);
    }
}

uint16_t XcpServer::_system(xcp_head_t head, const uint8_t* pdata, uint16_t psize, uint8_t* buf, uint16_t len)
{
    if (head.hash != XCP_SYSTEM_HASH)
    {
        ELOG_WARN(-XCP_ERR_InvSystemHash, "%u!=%u", head.hash, XCP_SYSTEM_HASH);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_SYSTEM_CMD_INVALID_HASH, XCP_HEAD_TYPE_SYSTEM);
    }

    switch (head.indx)
    {
        case XCP_SYSTEM_INDX_ECHO:
            return _system_echo(head, pdata, psize, buf, len);

        case XCP_SYSTEM_INDX_DESC_INFO:
            return _system_desc_info(head, pdata, psize, buf, len);

        case XCP_SYSTEM_INDX_DESC_READ:
            return _system_desc_read(head, pdata, psize, buf, len);

        default:
            ELOG_WARN(-XCP_ERR_InvSystemIndx, "%u", head.indx);
            return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_SYSTEM_CMD_INVALID_INDEX, XCP_HEAD_TYPE_SYSTEM);
    }
}

uint16_t XcpServer::_system_echo(xcp_head_t h, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len)
{
    uint16_t plen = len - XCP_PACKET_HEAD_SIZE;
    uint8_t* pbuf = &buf[XCP_PACKET_HEAD_SIZE];

    if (plen < ps)
    {
        ELOG_WARN(-XCP_ERR_InvSystemLen, "%u<%u", plen, ps);
        return xcp_make_error(h.indx, h.hash, buf, len, XCP_RC_SYSTEM_CMD_BUFFER_TOO_SMALL, XCP_HEAD_TYPE_SYSTEM);
    }

    memcpy(pbuf, pd, ps);
    return xcp_make_pload(h.indx, h.hash, buf, len, ps, XCP_HEAD_TYPE_SYSTEM);
}

uint16_t XcpServer::_system_desc_info(xcp_head_t h, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len)
{
    uint16_t plen = len - XCP_PACKET_HEAD_SIZE;
    uint8_t* pbuf = &buf[XCP_PACKET_HEAD_SIZE];

    uint16_t response_psize = sizeof(xcp_system_desc_info_t);

    if (plen < response_psize)
    {
        ELOG_WARN(-XCP_ERR_InvSystemLen, "%u<%u", plen, response_psize);
        return xcp_make_error(h.indx, h.hash, buf, len, XCP_RC_SYSTEM_CMD_BUFFER_TOO_SMALL, XCP_HEAD_TYPE_SYSTEM);
    }

    xcp_system_desc_info_t* info = (xcp_system_desc_info_t*)pbuf;
    info->desc_crc32             = 0;
    info->desc_size              = _device.api->description_size;

    return xcp_make_pload(h.indx, h.hash, buf, len, response_psize, XCP_HEAD_TYPE_SYSTEM);
}

uint16_t XcpServer::_system_desc_read(xcp_head_t h, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len)
{
    uint16_t plen = len - XCP_PACKET_HEAD_SIZE;
    uint8_t* pbuf = &buf[XCP_PACKET_HEAD_SIZE];

    if (ps != sizeof(xcp_system_desc_read_head_t))
    {
        ELOG_WARN(-XCP_ERR_InvSystemSize, "%u!=%u", ps, sizeof(xcp_system_desc_read_head_t));
        return xcp_make_error(h.indx, h.hash, buf, len, XCP_RC_SYSTEM_CMD_INVALID_ARGS_SIZE, XCP_HEAD_TYPE_SYSTEM);
    }

    xcp_system_desc_read_head_t* req_head = (xcp_system_desc_read_head_t*)pd;

    uint32_t       desc_size = _device.api->description_size;
    const uint8_t* desc_data = _device.api->description;

    if (req_head->chunk_offset >= desc_size || req_head->chunk_size == 0)
    {
        ELOG_WARN(-XCP_ERR_InvSystemArgs, "%u!=%u", ps, sizeof(xcp_system_desc_read_head_t));
        return xcp_make_error(h.indx, h.hash, buf, len, XCP_RC_SYSTEM_CMD_INVALID_ARGS_VALUES, XCP_HEAD_TYPE_SYSTEM);
    }

    uint32_t resp_chunk_size = ANT_MIN(desc_size - req_head->chunk_offset, req_head->chunk_size);

    uint32_t response_psize = sizeof(xcp_system_desc_read_head_t) + resp_chunk_size;

    if (plen < response_psize)
    {
        ELOG_WARN(-XCP_ERR_InvSystemLen, "%u<%u", plen, response_psize);
        return xcp_make_error(h.indx, h.hash, buf, len, XCP_RC_SYSTEM_CMD_BUFFER_TOO_SMALL, XCP_HEAD_TYPE_SYSTEM);
    }

    xcp_system_desc_read_head_t* res_head = (xcp_system_desc_read_head_t*)pbuf;
    res_head->chunk_offset                = req_head->chunk_offset;
    res_head->chunk_size                  = resp_chunk_size;
    memcpy(pbuf + sizeof(xcp_system_desc_read_head_t), &desc_data[req_head->chunk_offset], resp_chunk_size);

    return xcp_make_pload(h.indx, h.hash, buf, len, response_psize, XCP_HEAD_TYPE_SYSTEM);
}

uint16_t XcpServer::_action_exec(xcp_head_t head, const uint8_t* pdata, uint16_t psize, uint8_t* buf, uint16_t len)
{
    if (head.indx >= _api->cnta)
    {
        ELOG_WARN(-XCP_ERR_InvActionIndx, "%u>=%u", head.indx, _api->cnta);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_ACTION_EXEC_INVALID_INDEX, XCP_HEAD_TYPE_EXEC);
    }

    const xcpa_item_t* i = &_api->xcpa[head.indx];

    if (head.hash != i->hash)
    {
        ELOG_WARN(-XCP_ERR_InvHash, "%u!=%u", head.hash, i->hash);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_ACTION_EXEC_INVALID_HASH, XCP_HEAD_TYPE_EXEC);
    }

    uint8_t* pbuf = &buf[XCP_PACKET_HEAD_SIZE];
    uint16_t plen = len - XCP_PACKET_HEAD_SIZE;

    if (psize != i->size)
    {
        ELOG_WARN(-XCP_ERR_InvSize, "%u!=%u", psize, i->size);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_ACTION_EXEC_INVALID_ARGS_SIZE, XCP_HEAD_TYPE_EXEC);
    }

    if (plen < i->len)
    {
        ELOG_WARN(-XCP_ERR_InvLen, "%u<%u", plen, i->len);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_ACTION_EXEC_BUFFER_TOO_SMALL, XCP_HEAD_TYPE_EXEC);
    }

    if (!i->exec)
    {
        ELOG_WARN(-XCP_ERR_InvExecPtr, "");
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_ACTION_EXEC_USER_CALLBACK_NOT_ASSIGNED,
                          XCP_HEAD_TYPE_EXEC);
    }

    int rc = i->exec(&_device, pdata, pbuf);

    if (rc == -DPI_ERR_NotAssigned)
    {
        ELOG_WARN(-XCP_ERR_ImplNotAssigned, "action %u", head.indx);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_IMPL_NOT_ASSIGNED, XCP_HEAD_TYPE_EXEC);
    }

    if (rc != DPI_OK)
    {
        ELOG_WARN(-XCP_ERR_InvExecUrc, "");
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_ACTION_EXEC_USER_CALLBACK_RETURNED_ERROR,
                          XCP_HEAD_TYPE_EXEC);
    }

    return xcp_make_pload(head.indx, head.hash, buf, len, i->len, XCP_HEAD_TYPE_EXEC);
}

uint16_t XcpServer::_param(xcp_head_t head, const uint8_t* pdata, uint16_t psize, uint8_t* buf, uint16_t len)
{
    if (head.indx >= _api->cntp)
    {
        ELOG_WARN(-XCP_ERR_InvParamIndx, "%u>=%u", head.indx, _api->cntp);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_PARAM_INVALID_INDEX, (xcp_head_type_t)head.type);
    }

    const xcpp_item_t* item = &_api->xcpp[head.indx];

    if (head.hash != item->hash)
    {
        ELOG_WARN(-XCP_ERR_InvHash, "%u!=%u", head.hash, item->hash);
        return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_PARAM_INVALID_HASH, (xcp_head_type_t)head.type);
    }

    switch (head.type)
    {
        case XCP_HEAD_TYPE_PGET:
            return _param_get(head.indx, pdata, psize, buf, len);
        case XCP_HEAD_TYPE_PSET:
            return _param_set(head.indx, pdata, psize, buf, len);
        case XCP_HEAD_TYPE_PCTRL:
            return _param_ctl(head.indx, pdata, psize, buf, len);
        default:
            ELOG_WARN(-XCP_ERR_InvType, "%u", head.type);
            return xcp_make_error(head.indx, head.hash, buf, len, XCP_RC_PARAM_INVALID_HEAD_TYPE,
                              (xcp_head_type_t)head.type);
    }
}

uint16_t XcpServer::_param_get(uint16_t indx, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len)
{
    const xcpp_item_t* i = &_api->xcpp[indx];

    uint16_t plen = len - XCP_PACKET_HEAD_SIZE;
    uint8_t* pbuf = &buf[XCP_PACKET_HEAD_SIZE];

    if (i->attr == XCPP_ATTR_WO)
    {
        ELOG_WARN(-XCP_ERR_InvAttr, "");
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_GET_NOT_PERMITTED, XCP_HEAD_TYPE_PGET);
    }

    if (ps != 0)
    {
        ELOG_WARN(-XCP_ERR_InvSize, "%u!=0", ps);
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_GET_INVALID_ARGS_SIZE, XCP_HEAD_TYPE_PGET);
    }

    if (plen < i->size)
    {
        ELOG_WARN(-XCP_ERR_InvLen, "%u<%u", plen, i->size);
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_GET_BUFFER_TOO_SMALL, XCP_HEAD_TYPE_PGET);
    }

    // Call only one getter
    if (i->get)
    {
        int rc = i->get(&_device, pbuf);
        if (rc == -DPI_ERR_NotAssigned)
        {
            ELOG_WARN(-XCP_ERR_ImplNotAssigned, "param %u", indx);
            return xcp_make_error(indx, i->hash, buf, len, XCP_RC_IMPL_NOT_ASSIGNED, XCP_HEAD_TYPE_PGET);
        }
        if (rc != DPI_OK)
        {
            ELOG_WARN(-XCP_ERR_InvGetUrc, "");
            return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_GET_USER_CALLBACK_RETURNED_ERROR,
                              XCP_HEAD_TYPE_PGET);
        }
    }
    else
    {
        ELOG_WARN(-XCP_ERR_InvGetPtr, "");
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_GET_USER_CALLBACK_NOT_ASSIGNED, XCP_HEAD_TYPE_PGET, "");
    }

    ELOG_INFO("param %u get done", indx);
    return xcp_make_pload(indx, i->hash, buf, len, i->size, XCP_HEAD_TYPE_PGET);
}

uint16_t XcpServer::_param_set(uint16_t indx, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len)
{
    const xcpp_item_t* i = &_api->xcpp[indx];

    if (i->attr == XCPP_ATTR_RO)
    {
        ELOG_WARN(-XCP_ERR_InvAttr, "");
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_SET_NOT_PERMITTED, XCP_HEAD_TYPE_PSET);
    }

    if (ps != i->size)
    {
        ELOG_WARN(-XCP_ERR_InvSize, "%u!=%u", ps, i->size);
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_SET_INVALID_ARGS_SIZE, XCP_HEAD_TYPE_PSET);
    }

    if (!i->set)
    {
        ELOG_WARN(-XCP_ERR_InvSetPtr, "");
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_SET_USER_CALLBACK_NOT_ASSIGNED, XCP_HEAD_TYPE_PSET);
    }

    int rc = i->set(&_device, pd);
    if (rc == -DPI_ERR_NotAssigned)
    {
        ELOG_WARN(-XCP_ERR_ImplNotAssigned, "param %u", indx);
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_IMPL_NOT_ASSIGNED, XCP_HEAD_TYPE_PSET);
    }
    if (rc != DPI_OK)
    {
        ELOG_WARN(-XCP_ERR_InvSetUrc, "rc %d", rc);
        return xcp_make_error(indx, i->hash, buf, len, XCP_RC_PARAM_SET_USER_CALLBACK_RETURNED_ERROR, XCP_HEAD_TYPE_PSET);
    }

    return xcp_make_pload(indx, i->hash, buf, len, 0, XCP_HEAD_TYPE_PSET);
}

uint16_t XcpServer::_param_ctl(uint16_t indx, const uint8_t* pd, uint16_t ps, uint8_t* buf, uint16_t len)
{
    return 0;
}

bool XcpServer::_dictionary_insert(xcpp_key_t key, const void* data, uint16_t size)
{
    return false;
}
bool XcpServer::_dictionary_remove(xcpp_key_t key)
{
    return false;
}
bool XcpServer::_dictionary_find(xcpp_key_t key, void* buffer, uint16_t lenght)
{
    int fid = _fsys->open(_psav_filename, FSYS_MODE_R, 0);
    if (fid < 0)
    {
        return false;
    }

    _fsys->close(fid);
    return false;
}
