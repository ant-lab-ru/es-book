#include "ant-lib/anet-c.h"

#include "ant-lib/anet-n.h"

#include <string.h>

//=============================================================================
//      PUBLIC FUNCTIONS
//=============================================================================

void AnetC::init(AnetN* net)
{
    _net = net;
    _full.store(0, std::memory_order_release);
}

// Echo request and reply: Type, Code, identifier, number, data (section 6.4).
// Other messages and short ones are dropped
void AnetC::input(const anet_n_rx_t* rx)
{
    const uint8_t* msg  = rx->data + rx->poff;
    uint16_t       size = (uint16_t)(rx->size - rx->poff);

    if (size < ANET_C_HDR_SIZE + 2)
    {
        return;
    }

    if (msg[0] == ANET_C_ECHO_REQUEST)
    {
        // A broadcast request may be left without an answer (section 6.4)
        if (rx->head.dst == ANET_ADDR_BCAST)
        {
            return;
        }

        // The reply has the priority of the request and a copy of its body
        const uint8_t hdr[ANET_C_HDR_SIZE] = {ANET_C_ECHO_REPLY, 0};
        _net->write(rx->head.src, ANET_TYPE_C, rx->head.prio, ANET_N_TTL_DEFAULT, hdr, ANET_C_HDR_SIZE,
                    msg + ANET_C_HDR_SIZE, (uint16_t)(size - ANET_C_HDR_SIZE));
        return;
    }

    if (msg[0] == ANET_C_ECHO_REPLY)
    {
        if (_full.load(std::memory_order_acquire))
        {
            return;
        }

        uint16_t n = (uint16_t)(size - ANET_C_HDR_SIZE - 2);
        if (n > ANET_N_PING_DATA)
        {
            n = ANET_N_PING_DATA;
        }

        _reply.src  = rx->head.src;
        _reply.id   = msg[2];
        _reply.seq  = msg[3];
        _reply.size = n;
        memcpy(_reply.data, msg + ANET_C_HDR_SIZE + 2, n);

        _full.store(1, std::memory_order_release);
    }
}

int AnetC::read_reply(anet_n_ping_t* reply)
{
    if (!_full.load(std::memory_order_acquire))
    {
        return 0;
    }

    *reply = _reply;
    _full.store(0, std::memory_order_release);

    return 1;
}
