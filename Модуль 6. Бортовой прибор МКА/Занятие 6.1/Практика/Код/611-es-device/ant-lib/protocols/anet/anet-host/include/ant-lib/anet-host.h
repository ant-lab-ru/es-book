#pragma once

#include "ant-lib/anet-n.h"
#include "ant-lib/anet-sock.h"
#include "ant-lib/anet-t.h"
#include "ant-lib/mif-sock.h"

#include <stdint.h>

/// @brief Number of sockets of ANET ports of a node
#ifndef ANET_HOST_PORT_SOCK_MAX
#define ANET_HOST_PORT_SOCK_MAX 16
#endif

/// @brief Number of sockets of topics of a node
#ifndef ANET_HOST_TOPIC_SOCK_MAX
#define ANET_HOST_TOPIC_SOCK_MAX 16
#endif

#define ANET_HOST_SOCK_MAX (ANET_HOST_PORT_SOCK_MAX + ANET_HOST_TOPIC_SOCK_MAX)

/// @brief port_rx_buf for n datagrams of size octets of data in each socket
#define ANET_HOST_PORT_RX_BUF_SIZE(size, n) (ANET_HOST_PORT_SOCK_MAX * ANET_SOCK_RX_SIZE(size, n))

/// @brief topic_rx_buf for n datagrams of size octets of data in each socket
#define ANET_HOST_TOPIC_RX_BUF_SIZE(size, n) (ANET_HOST_TOPIC_SOCK_MAX * ANET_SOCK_RX_SIZE(size, n))

static_assert(ANET_HOST_PORT_SOCK_MAX >= 1 && ANET_HOST_TOPIC_SOCK_MAX >= 1, "a node has sockets of both kinds");
static_assert(ANET_N_TOPIC_SUB_MAX >= ANET_HOST_TOPIC_SOCK_MAX, "each socket of a topic takes a subscription");

typedef struct
{
    /// @brief Network layer
    anet_n_cfg_t net;

    /// @brief Queues of the sockets of ports: split equally among ANET_HOST_PORT_SOCK_MAX.
    ///        ANET_HOST_PORT_RX_BUF_SIZE. Size 0: a socket needs set_rx_buf() before bind()
    uint8_t* port_rx_buf;
    uint32_t port_rx_buf_size;

    /// @brief Queues of the sockets of topics: split equally among ANET_HOST_TOPIC_SOCK_MAX.
    ///        ANET_HOST_TOPIC_RX_BUF_SIZE. Size 0: a socket needs set_rx_buf() before bind();
    ///        publishing needs no queue
    uint8_t* topic_rx_buf;
    uint32_t topic_rx_buf_size;
} anet_host_cfg_t;

enum
{
    ANET_HOST_OK = 0,

    ANET_HOST_ERR_InvInput = 1,
    ANET_HOST_ERR_Full     = 2,
};

/**
 * @brief ANET node with sockets: AnetN, AnetT and the sockets over them, the ISocket of the node
 *
 * The sockets live here, AnetN and AnetT know nothing about them. The owner adds interfaces and
 * routes through net() and calls handle(), and handle() of the interfaces that need it.
 */
class AnetHost : public ISocket
{
public:
    int init(const anet_host_cfg_t* cfg);

    /// @brief The network layer: add_ni(), add_route(), ping() and direct access to the network
    AnetN* net();

    /// @brief AnetN::handle()
    int handle();

    /// @brief AF_ANET, SOCK_DGRAM only, PROTOCOL_DEFAULT or PROTOCOL_ANET_TOPIC; nullptr — anything
    ///        else, no free socket, not inited. Not guarded against handle(), as AnetSock
    ISock* socket(sock_family_t family, sock_type_t type, sock_protocol_t protocol = PROTOCOL_DEFAULT) override;

    /// @brief Datagrams dropped because the queue of their socket was full
    uint32_t dropped() const;

private:
    bool  _init_done = false;
    AnetN _net;
    AnetT _t;

    AnetPortSock  _port[ANET_HOST_PORT_SOCK_MAX];
    AnetTopicSock _topic[ANET_HOST_TOPIC_SOCK_MAX];
};
