#pragma once

#include "ant-lib/anet-types.h"

#include <stdint.h>

/**
 * @brief ANET network interface: the boundary between the network layer and a link (decision 24)
 *
 * A packet crosses it whole: network header (anet_hdr_wire_t) and data. The buffer belongs to
 * the caller. Polling only; servicing (queues, timeouts) is done by the concrete class, its owner
 * calls it.
 */
class IAnetNi
{
public:
    /**
     * @brief Send a packet
     *
     * data is valid for the duration of the call only; the interface copies what it keeps.
     *
     * @param data      network header and data of the packet
     * @param size      packet length, not more than mtu()
     * @param next_hop  ANET address of the next hop, or ANET_ADDR_BCAST for all nodes of the link
     * @return >= 0 accepted for sending, < 0 error
     */
    virtual int write(const uint8_t* data, uint16_t size, uint16_t next_hop) = 0;

    /**
     * @brief Receive a packet
     *
     * @param buffer  caller's buffer for the network header and data of the packet
     * @param length  capacity of buffer
     * @return 0 no packet, > 0 packet length, < 0 error
     */
    virtual int read(uint8_t* buffer, uint16_t length) = 0;

    /// @brief Largest packet the interface can send, network header included (decision 19)
    virtual uint16_t mtu() = 0;

    /**
     * @brief ANET address of the interface, kept by the network layer (decisions 29-31)
     *
     * The network layer tells it to an interface that needs it (filtering, header compression)
     * and may call again at any time. Interfaces that do not need it keep the default.
     *
     * @param addr        ANET address of the interface: subnet prefix | node number
     * @param prefix_len  length of the subnet prefix in bits
     * @return >= 0 accepted, < 0 the interface cannot use this address
     */
    virtual int set_addr(uint16_t addr, uint8_t prefix_len)
    {
        (void)addr;
        (void)prefix_len;
        return 0;
    }
};
