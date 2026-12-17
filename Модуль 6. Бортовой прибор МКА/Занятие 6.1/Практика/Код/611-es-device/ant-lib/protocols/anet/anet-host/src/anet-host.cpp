#include "ant-lib/anet-host.h"

#include "ant-lib/elog.h"

ELOG_NAME("AHST");

// A piece of the buffer for one of cnt sockets; a buffer of size 0 gives no pieces
static bool piece_get(const uint8_t* buf, uint32_t size, uint32_t cnt, uint32_t* piece)
{
    *piece = size / cnt;
    return size == 0 || (buf && *piece >= ANET_SOCK_RX_SIZE(0, 1));
}

int AnetHost::init(const anet_host_cfg_t* cfg)
{
    if (!cfg)
    {
        ELOG_ERROR(-ANET_HOST_ERR_InvInput, "null cfg");
        return -ANET_HOST_ERR_InvInput;
    }

    uint32_t port_piece  = 0;
    uint32_t topic_piece = 0;
    if (!piece_get(cfg->port_rx_buf, cfg->port_rx_buf_size, ANET_HOST_PORT_SOCK_MAX, &port_piece) ||
        !piece_get(cfg->topic_rx_buf, cfg->topic_rx_buf_size, ANET_HOST_TOPIC_SOCK_MAX, &topic_piece))
    {
        ELOG_ERROR(-ANET_HOST_ERR_InvInput, "port %u topic %u", cfg->port_rx_buf_size, cfg->topic_rx_buf_size);
        return -ANET_HOST_ERR_InvInput;
    }

    int rc = _net.init(&cfg->net);
    if (rc < 0)
    {
        return rc;
    }

    rc = _t.init(&_net);
    if (rc < 0)
    {
        return rc;
    }

    for (uint32_t i = 0; i < ANET_HOST_PORT_SOCK_MAX; i++)
    {
        _port[i]._t = &_t;
        _port[i]._setup(port_piece ? cfg->port_rx_buf + i * port_piece : nullptr, port_piece);
    }
    for (uint32_t i = 0; i < ANET_HOST_TOPIC_SOCK_MAX; i++)
    {
        _topic[i]._net = &_net;
        _topic[i]._setup(topic_piece ? cfg->topic_rx_buf + i * topic_piece : nullptr, topic_piece);
    }

    _init_done = true;
    return ANET_HOST_OK;
}

AnetN* AnetHost::net()
{
    return &_net;
}

int AnetHost::handle()
{
    return _net.handle();
}

ISock* AnetHost::socket(sock_family_t family, sock_type_t type, sock_protocol_t protocol)
{
    if (!_init_done || family != AF_ANET || type != SOCK_DGRAM)
    {
        return nullptr;
    }

    if (protocol == PROTOCOL_DEFAULT)
    {
        for (int i = 0; i < ANET_HOST_PORT_SOCK_MAX; i++)
        {
            if (!_port[i]._open)
            {
                _port[i]._reopen();
                return &_port[i];
            }
        }
    }
    else if (protocol == PROTOCOL_ANET_TOPIC)
    {
        for (int i = 0; i < ANET_HOST_TOPIC_SOCK_MAX; i++)
        {
            if (!_topic[i]._open)
            {
                _topic[i]._reopen();
                return &_topic[i];
            }
        }
    }
    else
    {
        return nullptr;
    }

    ELOG_ERROR(-ANET_HOST_ERR_Full, "no free socket of protocol %d", (int)protocol);
    return nullptr;
}

uint32_t AnetHost::dropped() const
{
    uint32_t cnt = 0;

    for (int i = 0; i < ANET_HOST_PORT_SOCK_MAX; i++)
    {
        cnt += _port[i]._dropped;
    }
    for (int i = 0; i < ANET_HOST_TOPIC_SOCK_MAX; i++)
    {
        cnt += _topic[i]._dropped;
    }
    return cnt;
}
