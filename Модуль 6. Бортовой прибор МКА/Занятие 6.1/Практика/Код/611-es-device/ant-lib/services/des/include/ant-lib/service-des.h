#pragma once

/**
 * @file service-des.h
 * @author Egor Denisov
 * @brief
 * @version 0.1
 * @date 2024-06-18
 *
 * @copyright Copyright (c) 2024
 *
 * @addtogroup ant_servers
 * @{
 */

#include "service-des-types.h"

#include "ant-lib/mif-sock.h"

typedef enum : int16_t
{
    DES_OK = 0,

    DES_ERR_INIT_ARGS     = 1,
    DES_ERR_INIT_SELF_ADD = 2,

    DES_ERR_ADD_NOT_INITED     = 3,
    DES_ERR_ADD_NULL           = 4,
    DES_ERR_ADD_SERVICES_MAX   = 5,
    DES_ERR_ADD_PROTOCOLS_NULL = 6,
    DES_ERR_ADD_TDESC_LEN      = 7,
    DES_ERR_HANDLE_NOT_INITED  = 8,
    DES_ERR_RECV               = 9,
    DES_ERR_REQ_SIZE           = 10,
    DES_ERR_REQ_HEAD           = 11,
    DES_ERR_REQ_TYPE           = 12,
    DES_ERR_REQ_LEN            = 13,
    DES_ERR_BROADCAST_SEND     = 14,
    DES_ERR_SERVICE_SKIPPED    = 15,
    DES_ERR_SERVICE_HEAD_SPACE = 16,
    DES_ERR_PROTOCOL_SKIPPED   = 17,
    DES_ERR_PROTOCOL_SPACE     = 18,
    DES_ERR_SERVICES_SEND      = 19,
    DES_ERR_TDESC_SKIPPED      = 20,
    DES_ERR_TDESC_LEN          = 21,
    DES_ERR_TDESC_SPACE        = 22,
    DES_ERR_PROTOCOLS_SEND     = 23,
    DES_ERR_ImpossibleErr      = 24,
    DES_ERR_SERVICE_NULL_PTR   = 25,
    DES_ERR_SERVICE_NOT_FOUND  = 26,
    DES_ERR_PROTOCOLS_ERR_SEND = 27,
} des_rc_t;

// Transport description block of the socket, len of 0 means there is no description
typedef struct
{
    uint8_t len;
    uint8_t data[DES_TDESC_MAX_LEN];
} tdesc_t;

// A socket of a service as the des service tells about it. family, type and protocol are
// sock_family_t, sock_type_t and sock_protocol_t of the socket, des_p_introduce() takes them from it
typedef struct
{
    spec_t   spec;
    uint8_t  family;
    uint8_t  type;
    uint8_t  protocol;
    uint16_t port;
    tdesc_t  tdesc;
} des_p_introduce_t;

// helper for DES and other services
inline tdesc_t tdesc_get(const ISock* sock)
{
    tdesc_t tdesc = {0};

    if (!sock)
    {
        return tdesc;
    }

    int rc = sock->get_tdesc(tdesc.data, DES_TDESC_MAX_LEN);
    if (rc > 0 && rc <= DES_TDESC_MAX_LEN)
    {
        tdesc.len = (uint8_t)rc;
    }

    return tdesc;
}

// helper for services: the record of a socket, everything but the name and the version of the
// protocol is told by the socket itself. A nullptr socket gives a record with the spec only
inline des_p_introduce_t des_p_introduce(spec_t spec, const ISock* sock)
{
    des_p_introduce_t protocol = {};

    protocol.spec = spec;

    if (!sock)
    {
        return protocol;
    }

    protocol.family   = (uint8_t)sock->get_family();
    protocol.type     = (uint8_t)sock->get_type();
    protocol.protocol = (uint8_t)sock->get_protocol();
    protocol.port     = sock->get_addr().port;
    protocol.tdesc    = tdesc_get(sock);

    return protocol;
}

typedef enum : uint8_t
{
    DES_HALF_IDX_NONE = 0,
    DES_HALF_IDX_1    = 1,
    DES_HALF_IDX_2    = 2,
} des_half_idx_t;

// A device that is not one of a numbered set has no index
constexpr uint8_t DES_DEVICE_INDEX_NONE = UINT8_MAX;

// Belongs to the service and is read at every request: must live no less than ServiceDes
typedef struct
{
    spec_t             spec;
    des_p_introduce_t* protocols;
    uint8_t            protocols_count;
} des_introduce_t;

/**
 * @brief Device enumeration service server
 * Description...
 */
class ServiceDes
{
public:
    int init(ISock* sock, const char* device_name, des_half_idx_t device_half, uint8_t device_indx);

    int add_service(const des_introduce_t* introduce);
    int handle();

private:
    const des_introduce_t* _services[DES_SERVICES_MAX] = {0};
    uint8_t                _services_len               = 0;

    // DES himself indroduce
    des_introduce_t   _introduce = {0};
    des_p_introduce_t _protocol  = {0};

    uint8_t _responce_buf[DES_WR_BUF_SIZE] = {0};

    ISock* _sock = nullptr;

    const char*    _device_name;
    des_half_idx_t _device_half;
    uint8_t        _device_indx;

    bool _init_done = false;

    const des_introduce_t* _find_service(const char* name);

    int _send_discovery_response(sock_addr_t addr);
    int _send_services_response(sock_addr_t addr);
    int _send_protocols_response(sock_addr_t addr, const char* name);

    int _fill_service_info(uint8_t* buffer, uint16_t lenght, const des_introduce_t* service, uint8_t service_idx);
    int _fill_protocol_info(uint8_t* buffer, uint16_t lenght, const des_p_introduce_t* protocol);
    int _fill_protocol_desc(uint8_t* buffer, uint16_t lenght, const des_p_introduce_t* protocol);
};

/** @} */
