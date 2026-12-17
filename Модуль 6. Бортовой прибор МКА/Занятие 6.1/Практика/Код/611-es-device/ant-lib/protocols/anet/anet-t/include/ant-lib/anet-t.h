#pragma once

#include "ant-lib/anet-n.h"

#include <stdint.h>

/// @brief Size of the ANET-T header: source port, destination port, reserve (section 5)
#define ANET_T_HDR_SIZE 2

/// @brief Largest ANET port: ports are 6 bits (section 5, E1)
#define ANET_T_PORT_MAX 63

enum
{
    ANET_T_OK = 0,

    ANET_T_ERR_InvInput  = 1,
    ANET_T_ERR_NotInited = 2,
    ANET_T_ERR_PortUsed  = 3,
};

/**
 * @brief Received datagram given to the user of a port
 *
 * Valid during the call only: data points to the receive buffer of the network layer.
 */
typedef struct
{
    uint16_t       src_addr; // ANET address of the sender
    uint8_t        src_port; // Port of the sender
    uint8_t        dst_port; // Port of this node
    const uint8_t* data;     // Data of the datagram, without the ANET-T header
    uint16_t       size;     // Length of the data
} anet_t_rx_t;

/**
 * @brief User of an ANET port. Registered in AnetT; called from AnetN::handle() for each received
 *        datagram of its port
 */
class IAnetTUser
{
public:
    /// @param rx  valid during the call only; what is kept must be copied
    virtual void input(const anet_t_rx_t* rx) = 0;
};

/**
 * @brief Transport layer ANET-T (section 5): datagrams of the node by ANET ports, as UDP
 *
 * The ports and the header only: no sockets and no queues. Sockets are in AnetHost.
 *
 * Not done yet: ANET-C "port unreachable" (section 5: may); priority and TTL are the defaults of
 * AnetN.
 */
class AnetT : public IAnetNProto
{
public:
    /// @brief Registers itself in the network layer as the user of Type 10
    int init(AnetN* net);

    /**
     * @brief Give the datagrams of a port to a user
     *
     * Not guarded against AnetN::handle(): call it before packets are handled, or from the thread
     * of handle().
     *
     * @param port  1..ANET_T_PORT_MAX
     * @return >= 0 bound, < 0 error; -ANET_T_ERR_PortUsed if the port has a user
     */
    int bind(uint8_t port, IAnetTUser* user);

    /// @brief Free a port. Not guarded against AnetN::handle(), as bind()
    int unbind(uint8_t port);

    /**
     * @brief Send a datagram
     * @param src_port  1..ANET_T_PORT_MAX, not checked to be bound
     * @param dst_port  1..ANET_T_PORT_MAX
     * @return >= 0 octets of data sent (size), < 0 error; an error of AnetN::write is returned as is
     */
    int send(uint8_t src_port, uint16_t dst_addr, uint8_t dst_port, const uint8_t* data, uint16_t size);

    /// @brief Datagram from the network layer: to the user of its port
    void input(const anet_n_rx_t* rx) override;

private:
    bool        _init_done = false;
    AnetN*      _net       = nullptr;
    IAnetTUser* _user[ANET_T_PORT_MAX + 1] = {}; // By port; 0 is not a port
};
