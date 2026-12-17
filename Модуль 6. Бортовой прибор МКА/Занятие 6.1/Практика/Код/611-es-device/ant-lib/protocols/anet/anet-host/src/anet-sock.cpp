#include "ant-lib/anet-sock.h"

#include "ant-lib/elog.h"

ELOG_NAME("ASOK");

// Source address 2 octets, source port or topic 2: the fixed part of a datagram in the queue
#define DGRAM_FROM_SIZE 4

//=============================================================================
//      AnetSock
//=============================================================================

int AnetSock::recvfrom(void* buffer, uint32_t length, sock_addr_t* remote_addr)
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }

    uint8_t  from[DGRAM_FROM_SIZE];
    uint16_t size = 0;
    uint16_t cap  = length > 0xFFFF ? 0xFFFF : (uint16_t)length;

    int rc = _rx.pop(from, DGRAM_FROM_SIZE, buffer, cap, &size);
    if (rc == 0)
    {
        return 0;
    }
    if (rc < 0)
    {
        ELOG_ERROR(-ANET_SOCK_ERR_TooBig, "%u: datagram %u > buffer %u, dropped", _id, size, cap);
        return -ANET_SOCK_ERR_TooBig;
    }

    if (remote_addr)
    {
        remote_addr->addr = (uint32_t)((from[0] << 8) | from[1]);
        remote_addr->port = (uint16_t)((from[2] << 8) | from[3]);
    }
    return size;
}

sock_addr_t AnetSock::get_addr() const
{
    return {_addr, _id};
}

int AnetSock::set_rx_buf(void* buf, uint32_t size)
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }

    if (_bound || !buf || size < ANET_SOCK_RX_SIZE(0, 1))
    {
        ELOG_ERROR(-ANET_SOCK_ERR_InvInput, "bound %u size %u", _bound, size);
        return -ANET_SOCK_ERR_InvInput;
    }

    _rx.init((uint8_t*)buf, size);
    _rx_size = size;
    return ANET_SOCK_OK;
}

bool AnetSock::_has_rx() const
{
    return _rx_size != 0;
}

void AnetSock::_push(uint16_t src_addr, uint16_t src_id, const uint8_t* data, uint16_t size)
{
    const uint8_t from[DGRAM_FROM_SIZE] = {(uint8_t)(src_addr >> 8), (uint8_t)src_addr, (uint8_t)(src_id >> 8),
                                           (uint8_t)src_id};

    if (!_rx.push(from, DGRAM_FROM_SIZE, data, size))
    {
        _dropped++;
    }
}

void AnetSock::_setup(uint8_t* buf, uint32_t size)
{
    _def_buf  = buf;
    _def_size = size;
    _open     = false;
    _bound    = false;
    _dropped  = 0;
}

// Datagrams left from the previous use are dropped with the queue
void AnetSock::_reopen()
{
    _open  = true;
    _bound = false;
    _addr  = 0;
    _id    = 0;

    _rx.init(_def_buf, _def_size);
    _rx_size = _def_size;
}

//=============================================================================
//      AnetPortSock
//=============================================================================

int AnetPortSock::sendto(const void* data, uint32_t size, sock_addr_t dest_addr)
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }
    if (!_bound)
    {
        return -ANET_SOCK_ERR_NotBound;
    }
    if (dest_addr.addr > 0xFFFF || dest_addr.port > ANET_T_PORT_MAX || size > 0xFFFF)
    {
        return -ANET_SOCK_ERR_InvInput;
    }

    return _t->send((uint8_t)_id, (uint16_t)dest_addr.addr, (uint8_t)dest_addr.port, (const uint8_t*)data,
                    (uint16_t)size);
}

int AnetPortSock::bind(sock_addr_t addr)
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }
    if (addr.addr > 0xFFFF || addr.port > ANET_T_PORT_MAX || _bound)
    {
        ELOG_ERROR(-ANET_SOCK_ERR_InvInput, "%u:%u", addr.addr, addr.port);
        return -ANET_SOCK_ERR_InvInput;
    }
    if (!_has_rx())
    {
        ELOG_ERROR(-ANET_SOCK_ERR_NoBuf, "port %u", addr.port);
        return -ANET_SOCK_ERR_NoBuf;
    }

    int rc = _t->bind((uint8_t)addr.port, this);
    if (rc < 0)
    {
        return rc;
    }

    _addr  = (uint16_t)addr.addr;
    _id    = addr.port;
    _bound = true;
    return ANET_SOCK_OK;
}

int AnetPortSock::close()
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }

    if (_bound)
    {
        _t->unbind((uint8_t)_id);
    }
    _bound = false;
    _open  = false;
    return ANET_SOCK_OK;
}

void AnetPortSock::input(const anet_t_rx_t* rx)
{
    _push(rx->src_addr, rx->src_port, rx->data, rx->size);
}

//=============================================================================
//      AnetTopicSock
//=============================================================================

int AnetTopicSock::sendto(const void* data, uint32_t size, sock_addr_t dest_addr)
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }
    if (dest_addr.addr > 0xFFFF || dest_addr.port > ANET_TOPIC_MAX || size > 0xFFFF)
    {
        return -ANET_SOCK_ERR_InvInput;
    }

    return _net->publish(dest_addr.port, (uint16_t)dest_addr.addr, ANET_N_PRIO_DEFAULT, ANET_N_TTL_DEFAULT,
                         (const uint8_t*)data, (uint16_t)size);
}

int AnetTopicSock::bind(sock_addr_t addr)
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }
    if (addr.addr != 0 || addr.port > ANET_TOPIC_MAX || _bound)
    {
        ELOG_ERROR(-ANET_SOCK_ERR_InvInput, "topic %u:%u", addr.addr, addr.port);
        return -ANET_SOCK_ERR_InvInput;
    }
    if (!_has_rx())
    {
        ELOG_ERROR(-ANET_SOCK_ERR_NoBuf, "topic %u", addr.port);
        return -ANET_SOCK_ERR_NoBuf;
    }

    int rc = _net->subscribe_topic(addr.port, this);
    if (rc < 0)
    {
        return rc;
    }

    _id    = addr.port;
    _bound = true;
    return ANET_SOCK_OK;
}

int AnetTopicSock::close()
{
    if (!_open)
    {
        return -ANET_SOCK_ERR_NotOpen;
    }

    if (_bound)
    {
        _net->unsubscribe_topic(_id, this);
    }
    _bound = false;
    _open  = false;
    return ANET_SOCK_OK;
}

void AnetTopicSock::input(const anet_n_rx_t* rx)
{
    _push(rx->head.src, rx->head.dst, rx->data + rx->poff, (uint16_t)(rx->size - rx->poff));
}
