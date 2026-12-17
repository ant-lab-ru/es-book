#include "ant-lib/anet-t.h"

#include "ant-lib/elog.h"

#include <string.h>

ELOG_NAME("ANTT");

int AnetT::init(AnetN* net)
{
    if (!net)
    {
        ELOG_ERROR(-ANET_T_ERR_InvInput, "null net");
        return -ANET_T_ERR_InvInput;
    }

    _net = net;
    memset(_user, 0, sizeof(_user));

    int rc = _net->set_proto(ANET_TYPE_T, this);
    if (rc < 0)
    {
        ELOG_ERROR(rc, "set_proto");
        return rc;
    }

    _init_done = true;
    return ANET_T_OK;
}

int AnetT::bind(uint8_t port, IAnetTUser* user)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_T_ERR_NotInited, "");
        return -ANET_T_ERR_NotInited;
    }

    if (port == 0 || port > ANET_T_PORT_MAX || !user)
    {
        ELOG_ERROR(-ANET_T_ERR_InvInput, "port %u", port);
        return -ANET_T_ERR_InvInput;
    }

    if (_user[port])
    {
        ELOG_ERROR(-ANET_T_ERR_PortUsed, "port %u", port);
        return -ANET_T_ERR_PortUsed;
    }

    _user[port] = user;
    return ANET_T_OK;
}

int AnetT::unbind(uint8_t port)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_T_ERR_NotInited, "");
        return -ANET_T_ERR_NotInited;
    }

    if (port == 0 || port > ANET_T_PORT_MAX)
    {
        ELOG_ERROR(-ANET_T_ERR_InvInput, "port %u", port);
        return -ANET_T_ERR_InvInput;
    }

    _user[port] = nullptr;
    return ANET_T_OK;
}

int AnetT::send(uint8_t src_port, uint16_t dst_addr, uint8_t dst_port, const uint8_t* data, uint16_t size)
{
    if (!_init_done)
    {
        return -ANET_T_ERR_NotInited;
    }

    if (src_port == 0 || src_port > ANET_T_PORT_MAX || dst_port == 0 || dst_port > ANET_T_PORT_MAX)
    {
        return -ANET_T_ERR_InvInput;
    }

    uint16_t      word                 = (uint16_t)((src_port << 10) | (dst_port << 4));
    const uint8_t hdr[ANET_T_HDR_SIZE] = {(uint8_t)(word >> 8), (uint8_t)word};

    int rc = _net->write(dst_addr, ANET_TYPE_T, ANET_N_PRIO_DEFAULT, ANET_N_TTL_DEFAULT, hdr, ANET_T_HDR_SIZE, data,
                         size);
    if (rc < 0)
    {
        return rc;
    }
    return size;
}

// Datagrams shorter than the header or to port 0 are dropped, as those to a port nobody is
// bound to (section 5)
void AnetT::input(const anet_n_rx_t* rx)
{
    const uint8_t* dgram = rx->data + rx->poff;
    uint16_t       size  = (uint16_t)(rx->size - rx->poff);

    if (size < ANET_T_HDR_SIZE)
    {
        return;
    }

    uint8_t src_port = (uint8_t)(dgram[0] >> 2);
    uint8_t dst_port = (uint8_t)(((dgram[0] & 0x03) << 4) | (dgram[1] >> 4));

    // Port 0 never has a user
    IAnetTUser* user = _user[dst_port];
    if (!user)
    {
        return;
    }

    anet_t_rx_t t_rx;

    t_rx.src_addr = rx->head.src;
    t_rx.src_port = src_port;
    t_rx.dst_port = dst_port;
    t_rx.data     = dgram + ANET_T_HDR_SIZE;
    t_rx.size     = (uint16_t)(size - ANET_T_HDR_SIZE);

    user->input(&t_rx);
}
