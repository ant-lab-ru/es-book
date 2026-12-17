#pragma once

#include "ant-lib/anet-n-proto-if.h"
#include "ant-lib/anet-n-types.h"

#include <atomic>
#include <stdint.h>

/// @brief Size of the ANET-C header: Type, Code (section 6.4)
#define ANET_C_HDR_SIZE 2

/// @brief ANET-C message types (section 6.4)
typedef enum : uint8_t
{
    ANET_C_ECHO_REQUEST = 0,
    ANET_C_ECHO_REPLY   = 1,
    ANET_C_UNREACHABLE  = 2,
    ANET_C_TTL_EXCEEDED = 3,
    ANET_C_TOO_BIG      = 4,
} anet_c_type_t;

class AnetN;

/**
 * @brief Control message protocol ANET-C (section 6.4): part of the network layer, always present
 *
 * Registered by AnetN::init() as the user of Type 01 (decisions 33, 34). Answers a unicast echo
 * request at once from input(); keeps the last echo reply until it is read (AnetN::ping_read).
 *
 * Not yet: error messages, answer to a broadcast echo request.
 */
class AnetC : public IAnetNProto
{
public:
    void init(AnetN* net);

    void input(const anet_n_rx_t* rx) override;

    /// @return 1 a reply is taken, 0 none
    int read_reply(anet_n_ping_t* reply);

private:
    AnetN* _net = nullptr;

    // Last echo reply: written by handle(), read by the user. Full is published after the reply
    // and cleared after it is read; a reply that comes while it is full is dropped
    std::atomic<uint32_t> _full{0};
    anet_n_ping_t         _reply = {};
};
