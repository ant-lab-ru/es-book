#pragma once

#include "ant-lib/anet-n-types.h"

/**
 * @brief User of the network layer: by the Type field (ANET-C, ANET-T, data, decision 33) or by a
 *        topic
 *
 * Registered in the network layer; called from AnetN::handle() for each received packet of its
 * Type addressed to this node, or of the topic it is subscribed to: rx->head.dst is the topic.
 */
class IAnetNProto
{
public:
    /**
     * @brief Received packet
     * @param rx  valid during the call only; what is kept must be copied
     */
    virtual void input(const anet_n_rx_t* rx) = 0;
};
