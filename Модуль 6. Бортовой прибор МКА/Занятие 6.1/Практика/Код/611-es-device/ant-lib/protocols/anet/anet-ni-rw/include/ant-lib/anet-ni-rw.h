#pragma once

#include "ant-lib/anet-ni-if.h"
#include "ant-lib/mif-rw.h"

#include <stdint.h>

enum
{
    ANET_NI_RW_OK = 0,

    ANET_NI_RW_ERR_InvInput  = 1,
    ANET_NI_RW_ERR_NotInited = 2,
    ANET_NI_RW_ERR_TooBig    = 3,
    ANET_NI_RW_ERR_Rw        = 4,
};

/**
 * @brief ANET network interface over IRw: a point-to-point link that keeps frame boundaries
 *
 * A packet goes as it is, network header included (decision 24): one packet is one IRw frame.
 * The link has no addressing, so the next hop is not used. Queues and servicing are inside the
 * IRw implementation; the network header is checked by the network layer (section 4.5).
 */
class AnetNiRw : public IAnetNi
{
public:
    /**
     * @param rw   link
     * @param mtu  largest packet, not more than the largest IRw frame; 0 — no limit of its own
     */
    int init(IRw* rw, uint16_t mtu = 0);

    int      write(const uint8_t* data, uint16_t size, uint16_t next_hop) override;
    int      read(uint8_t* buffer, uint16_t length) override;
    uint16_t mtu() override;

private:
    bool     _init_done = false;
    IRw*     _rw        = nullptr;
    uint16_t _mtu       = 0;
};
