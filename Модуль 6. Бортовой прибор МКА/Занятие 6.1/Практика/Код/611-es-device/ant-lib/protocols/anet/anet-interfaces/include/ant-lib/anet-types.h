#pragma once

#include <stdint.h>

/// @brief Width of an ANET address in bits (decision 20)
#define ANET_ADDR_BITS 16

/// @brief Unspecified ANET address (decision 20)
#define ANET_ADDR_ANY ((uint16_t)0x0000)

/// @brief "All nodes of the link" ANET address. Never forwarded by a router (decision 20)
#define ANET_ADDR_BCAST ((uint16_t)0xFFFF)

/// @brief Largest topic id: a topic is 10 bits (decision 3)
#define ANET_TOPIC_MAX 0x3FF

/// @brief Size of the network header (section 4.2)
#define ANET_HDR_SIZE 6

/// @brief "Mode" field values
typedef enum : uint8_t
{
    ANET_MODE_ADDR  = 0,
    ANET_MODE_TOPIC = 1,
} anet_mode_t;

/// @brief "Type" field values (appendix A.2)
typedef enum : uint8_t
{
    ANET_TYPE_DATA = 0,
    ANET_TYPE_C    = 1,
    ANET_TYPE_T    = 2,
} anet_type_t;

/**
 * @brief Network header as it is in a packet (section 4.2): the first ANET_HDR_SIZE octets
 *        of what crosses IAnetNi (decision 24)
 *
 * Octet 0 fields are listed from the least significant bit. Addresses are octet arrays, high
 * octet first, so the layout does not depend on the processor.
 */
#pragma pack(push, 1)
typedef struct
{
    uint8_t n : 1;    // N: payload starts with extension headers
    uint8_t type : 2; // Type, anet_type_t
    uint8_t mode : 1; // Mode, anet_mode_t
    uint8_t prio : 2; // Priority, 0 is the highest
    uint8_t ver : 2;  // Version, 0
    uint8_t ttl;      // Time to live
    uint8_t dst[2];   // Destination ANET address, or topic id when mode is ANET_MODE_TOPIC
    uint8_t src[2];   // Source ANET address
} anet_hdr_wire_t;
#pragma pack(pop)

static_assert(sizeof(anet_hdr_wire_t) == ANET_HDR_SIZE, "network header must be 6 octets");
