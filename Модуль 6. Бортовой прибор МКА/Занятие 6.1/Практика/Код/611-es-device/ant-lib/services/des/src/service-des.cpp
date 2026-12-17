#include "ant-lib/service-des.h"
#include "ant-lib/service-des-version.h"
#include "ant-lib/endian.h"
#include "ant-lib/std.h"
#include <string.h>

#include "ant-lib/elog.h"

ELOG_NAME("DES");

static uint16_t request_len(des_msg_type_t type)
{
    switch (type)
    {
        case DES_REQ_DISCOVERY:
            return DES_REQ_DISCOVERY_SIZE;

        case DES_REQ_SERVICES:
            return DES_REQ_SERVICES_SIZE;

        case DES_REQ_PROTOCOLS:
            return DES_REQ_PROTOCOLS_SIZE;

        default:
            return 0;
    }
}

int ServiceDes::init(ISock* sock, const char* device_name, des_half_idx_t device_half, uint8_t device_indx)
{
    if (!sock || !device_name)
    {
        ELOG_ERROR(-DES_ERR_INIT_ARGS, "sock: %p, device name: %p", (void*)sock, (const void*)device_name);
        return -DES_ERR_INIT_ARGS;
    }

    _sock        = sock;
    _device_name = device_name;
    _device_half = device_half;
    _device_indx = device_indx;

    _init_done = true;

    // Create himself introduce. Protocol spec = service spec
    _protocol = des_p_introduce(DES_SPEC, _sock);

    _introduce.spec            = DES_SPEC;
    _introduce.protocols       = &_protocol;
    _introduce.protocols_count = 1;

    // Add himself. Nothing can be added before init(), so the des service is always the first one
    // of the services response, and a client reads the version of DES from it (service-des-types.h)
    int rc = add_service(&_introduce);
    if (rc != DES_OK)
    {
        ELOG_WARN(-DES_ERR_INIT_SELF_ADD, "des himself introduce err: %d", rc);
    }

    ELOG_INFO("init done: device '%s'", _device_name);
    return DES_OK;
}

int ServiceDes::add_service(const des_introduce_t* introduce)
{
    if (!_init_done)
    {
        ELOG_ERROR(-DES_ERR_ADD_NOT_INITED, "add service err: des not inited");
        return -DES_ERR_ADD_NOT_INITED;
    }

    if (!introduce)
    {
        ELOG_ERROR(-DES_ERR_ADD_NULL, "add service err: nullptr introduce");
        return -DES_ERR_ADD_NULL;
    }

    const char* n = introduce->spec.name;

    if (_services_len >= DES_SERVICES_MAX)
    {
        ELOG_ERROR(-DES_ERR_ADD_SERVICES_MAX, "add '%s' service error: services max reached: %u", n, DES_SERVICES_MAX);
        return -DES_ERR_ADD_SERVICES_MAX;
    }

    // A service without sockets at all is a normal case and needs no array: it is told
    // about, it just has nothing to connect to
    if (!introduce->protocols && introduce->protocols_count)
    {
        ELOG_ERROR(-DES_ERR_ADD_PROTOCOLS_NULL, "add '%s' service error: %u protocols with a nullptr array", n,
                   introduce->protocols_count);
        return -DES_ERR_ADD_PROTOCOLS_NULL;
    }

    for (uint8_t i = 0; i < introduce->protocols_count; i++)
    {
        tdesc_t* tdesc = &introduce->protocols[i].tdesc;
        if (tdesc->len > DES_TDESC_MAX_LEN)
        {
            ELOG_ERROR(-DES_ERR_ADD_TDESC_LEN, "add '%s' service error: '%s' protocol with idx %u: tdesc len %u > %u",
                       n, introduce->protocols[i].spec.name, i, tdesc->len, DES_TDESC_MAX_LEN);
            return -DES_ERR_ADD_TDESC_LEN;
        }
    }

    _services[_services_len++] = introduce;

    ELOG_INFO("added service '%s' v%u.%u.%u with %u protocols", n, introduce->spec.vrsn_major,
              introduce->spec.vrsn_minor, introduce->spec.vrsn_patch, introduce->protocols_count);

    return DES_OK;
}

int ServiceDes::handle()
{
    if (!_init_done)
    {
        return -DES_ERR_HANDLE_NOT_INITED;
    }

    uint8_t buf[DES_RD_BUF_SIZE] = {0};

    sock_addr_t addr = {0};

    int rd = _sock->recvfrom(buf, DES_RD_BUF_SIZE, &addr);
    if (rd == 0)
    {
        return DES_OK;
    }

    if (rd < 0 || rd > DES_RD_BUF_SIZE)
    {
        ELOG_WARN(-DES_ERR_RECV, "recv error: sock rc: %d", rd);
        return -DES_ERR_RECV;
    }

    if (rd < DES_REQ_HEAD_SIZE)
    {
        ELOG_ERROR(-DES_ERR_REQ_SIZE, "request error: %d bytes < head size %d, from addr %u", rd, DES_REQ_HEAD_SIZE,
                   addr.addr);
        return -DES_ERR_REQ_SIZE;
    }

    des_req_head_t* head = (des_req_head_t*)&buf[0];

    if (memcmp(head->magic, DES_HEAD_MAGIC, sizeof(DES_HEAD_MAGIC)))
    {
        ELOG_ERROR(-DES_ERR_REQ_HEAD, "request error: head %02X %02X %02X is not 'DES', from addr %u", head->magic[0],
                   head->magic[1], head->magic[2], addr.addr);
        return -DES_ERR_REQ_HEAD;
    }

    uint16_t req_len = request_len(head->msg_type);
    if (req_len == 0)
    {
        ELOG_ERROR(-DES_ERR_REQ_TYPE, "request error: unknown type %u, from addr %u", head->msg_type, addr.addr);
        return -DES_ERR_REQ_TYPE;
    }

    if (rd != req_len)
    {
        ELOG_ERROR(-DES_ERR_REQ_LEN, "request error: invalid size for request type %u: %d != %u, from addr %u",
                   head->msg_type, rd, req_len, addr.addr);
        return -DES_ERR_REQ_LEN;
    }

    int rc = DES_OK;
    switch (head->msg_type)
    {
        case DES_REQ_DISCOVERY:
            rc = _send_discovery_response(addr);
            break;

        case DES_REQ_SERVICES:
            rc = _send_services_response(addr);
            break;

        case DES_REQ_PROTOCOLS:
            rc = _send_protocols_response(addr, (const char*)&buf[DES_REQ_HEAD_SIZE]);
            break;

        default:
            ELOG_ERROR(-DES_ERR_ImpossibleErr, "invalid type %u after check", head->msg_type);
            return -DES_ERR_ImpossibleErr;
    }

    return rc;
}

const des_introduce_t* ServiceDes::_find_service(const char* name)
{
    for (uint8_t i = 0; i < _services_len; i++)
    {
        if (memcmp(_services[i]->spec.name, name, ANT_NAME_LEN) == 0)
        {
            return _services[i];
        }
    }

    return nullptr;
}

int ServiceDes::_send_discovery_response(sock_addr_t addr)
{
    memset(_responce_buf, 0, sizeof(_responce_buf));

    uint16_t bytes_moved = 0;

    des_dresp_head_t* head = (des_dresp_head_t*)&_responce_buf[0];
    head->msg_type         = DES_RESP_DISCOVERY;
    bytes_moved += sizeof(des_dresp_head_t);

    uint16_t name_len = strnlen(_device_name, DES_DEVICE_NAME_MAX_LEN);
    memcpy(&_responce_buf[bytes_moved], _device_name, name_len);
    bytes_moved += name_len;

    _responce_buf[bytes_moved++] = 0;

    int wr = _sock->sendto(_responce_buf, bytes_moved, addr);
    if (wr != bytes_moved)
    {
        ELOG_WARN(-DES_ERR_BROADCAST_SEND, "broadcast response error: sock rc %d != %u to addr %u", wr, bytes_moved,
                  addr.addr);
        return -DES_ERR_BROADCAST_SEND;
    }

    ELOG_INFO("broadcast response done with name '%s' to addr %u", _device_name, addr.addr);

    return DES_OK;
}

int ServiceDes::_send_services_response(sock_addr_t addr)
{
    memset(_responce_buf, 0, sizeof(_responce_buf));

    uint16_t bytes_moved = 0;

    des_sresp_head_t* head = (des_sresp_head_t*)&_responce_buf[0];
    head->msg_type         = DES_RESP_SERVICES;
    bytes_moved += sizeof(des_sresp_head_t);

    for (uint8_t i = 0; i < _services_len; i++)
    {
        uint16_t bytes_left = DES_WR_BUF_SIZE - bytes_moved;

        int rc = _fill_service_info(&_responce_buf[bytes_moved], bytes_left, _services[i], i);
        if (rc <= 0)
        {
            ELOG_WARN(-DES_ERR_SERVICE_SKIPPED, "services response: service '%s' skipped, rc: %d, bytes left: %u",
                      _services[i]->spec.name, rc, bytes_left);
            continue;
        }

        bytes_moved += rc;
        head->services_count++;
    }

    int sock_rc = _sock->sendto(_responce_buf, bytes_moved, addr);
    if (sock_rc != bytes_moved)
    {
        ELOG_WARN(-DES_ERR_SERVICES_SEND, "services response error: sock rc %d != %u to addr %u", sock_rc, bytes_moved,
                  addr.addr);
        return -DES_ERR_SERVICES_SEND;
    }

    ELOG_INFO("sent services response with %u of %u services to addr %u", head->services_count, _services_len,
              addr.addr);

    return DES_OK;
}

int ServiceDes::_fill_service_info(uint8_t* buffer, uint16_t lenght, const des_introduce_t* service,
                                   uint8_t service_idx)
{
    if (!service)
    {
        ELOG_ERROR(-DES_ERR_SERVICE_NULL_PTR, "fill service error: service nullptr");
        return -DES_ERR_SERVICE_NULL_PTR;
    }

    if (lenght < sizeof(des_sresp_service_head_t))
    {
        ELOG_ERROR(-DES_ERR_SERVICE_HEAD_SPACE, "fill service error: '%s' head needs %u bytes, left %u",
                   service->spec.name, sizeof(des_sresp_service_head_t), lenght);
        return -DES_ERR_SERVICE_HEAD_SPACE;
    }

    uint16_t bytes_moved = 0;

    des_sresp_service_head_t* head = (des_sresp_service_head_t*)&buffer[0];

    head->idx             = service_idx;
    head->protocols_count = service->protocols_count;
    head->vrsn_major      = service->spec.vrsn_major;
    head->vrsn_minor      = service->spec.vrsn_minor;
    head->vrsn_patch      = service->spec.vrsn_patch;
    memcpy(head->name, service->spec.name, ANT_NAME_LEN);

    bytes_moved += sizeof(des_sresp_service_head_t);

    for (uint8_t i = 0; i < service->protocols_count; i++)
    {
        int rc = _fill_protocol_info(&buffer[bytes_moved], lenght - bytes_moved, &service->protocols[i]);
        if (rc <= 0)
        {
            ELOG_WARN(-DES_ERR_PROTOCOL_SKIPPED, "fill service error: '%s' protocol %u not filled, rc: %d",
                      service->spec.name, i, rc);
            return -DES_ERR_PROTOCOL_SKIPPED;
        }
        bytes_moved += rc;
    }

    return bytes_moved;
}

int ServiceDes::_fill_protocol_info(uint8_t* buffer, uint16_t lenght, const des_p_introduce_t* protocol)
{
    if (lenght < sizeof(des_sresp_protocol_t))
    {
        ELOG_ERROR(-DES_ERR_PROTOCOL_SPACE, "fill protocol error: '%s' needs %u bytes, left %u", protocol->spec.name,
                   sizeof(des_sresp_protocol_t), lenght);
        return -DES_ERR_PROTOCOL_SPACE;
    }

    des_sresp_protocol_t* p = (des_sresp_protocol_t*)&buffer[0];

    p->family   = protocol->family;
    p->type     = protocol->type;
    p->protocol = protocol->protocol;
    p->port     = htobe16(protocol->port);
    memcpy(p->name, protocol->spec.name, ANT_NAME_LEN);

    return sizeof(des_sresp_protocol_t);
}

int ServiceDes::_send_protocols_response(sock_addr_t addr, const char* name)
{
    memset(_responce_buf, 0, sizeof(_responce_buf));

    int      rc          = 0;
    uint16_t bytes_moved = 0;

    des_presp_head_t* head = (des_presp_head_t*)&_responce_buf[0];
    head->msg_type         = DES_RESP_PROTOCOLS;
    memcpy(head->service_name, name, ANT_NAME_LEN);
    bytes_moved += sizeof(des_presp_head_t);

    const des_introduce_t* service = _find_service(name);
    if (!service)
    {
        ELOG_WARN(-DES_ERR_SERVICE_NOT_FOUND, "protocols response error: service '%.4s' not found", name);

        head->flags |= DES_PRESP_HEAD_FLAG_NO_SERVICE;
        rc = _sock->sendto(_responce_buf, bytes_moved, addr);
        if (rc != bytes_moved)
        {
            ELOG_WARN(-DES_ERR_PROTOCOLS_ERR_SEND, "protocols response error: sock rc %d != %u to addr %u", rc,
                      bytes_moved, addr.addr);
            return -DES_ERR_PROTOCOLS_ERR_SEND;
        }
        return DES_OK;
    }

    for (uint8_t i = 0; i < service->protocols_count; i++)
    {
        rc = _fill_protocol_desc(&_responce_buf[bytes_moved], DES_WR_BUF_SIZE - bytes_moved, &service->protocols[i]);
        if (rc <= 0)
        {
            head->flags |= DES_PRESP_HEAD_FLAG_CROPPED;
            ELOG_WARN(-DES_ERR_TDESC_SKIPPED, "protocols response: '%.4s' protocol %u skipped, rc: %d", name, i, rc);
            continue;
        }

        bytes_moved += rc;
        head->protocols_count++;
    }

    rc = _sock->sendto(_responce_buf, bytes_moved, addr);
    if (rc != bytes_moved)
    {
        ELOG_WARN(-DES_ERR_PROTOCOLS_SEND, "protocols response error: sock rc %d != %u to addr %u", rc, bytes_moved,
                  addr.addr);
        return -DES_ERR_PROTOCOLS_SEND;
    }

    ELOG_INFO("sent protocols response for '%.4s' with %u protocols", name, head->protocols_count);

    return DES_OK;
}

int ServiceDes::_fill_protocol_desc(uint8_t* buffer, uint16_t lenght, const des_p_introduce_t* protocol)
{
    if (protocol->tdesc.len > DES_TDESC_MAX_LEN)
    {
        ELOG_ERROR(-DES_ERR_TDESC_LEN, "fill protocol desc error: '%s' tdesc len %u > %u", protocol->spec.name,
                   protocol->tdesc.len, DES_TDESC_MAX_LEN);
        return -DES_ERR_TDESC_LEN;
    }

    uint16_t size = sizeof(des_presp_protocol_head_t) + protocol->tdesc.len;
    if (lenght < size)
    {
        ELOG_ERROR(-DES_ERR_TDESC_SPACE, "fill protocol desc error: '%s' needs %u bytes, left %u", protocol->spec.name,
                   size, lenght);
        return -DES_ERR_TDESC_SPACE;
    }

    des_presp_protocol_head_t* p = (des_presp_protocol_head_t*)&buffer[0];

    p->vrsn_major = protocol->spec.vrsn_major;
    p->vrsn_minor = protocol->spec.vrsn_minor;
    p->vrsn_patch = protocol->spec.vrsn_patch;
    p->family     = protocol->family;
    p->type       = protocol->type;
    p->protocol   = protocol->protocol;
    p->port       = htobe16(protocol->port);
    p->tdesc_len  = protocol->tdesc.len;
    memcpy(p->name, protocol->spec.name, ANT_NAME_LEN);

    memcpy(&buffer[sizeof(des_presp_protocol_head_t)], protocol->tdesc.data, protocol->tdesc.len);

    return size;
}
