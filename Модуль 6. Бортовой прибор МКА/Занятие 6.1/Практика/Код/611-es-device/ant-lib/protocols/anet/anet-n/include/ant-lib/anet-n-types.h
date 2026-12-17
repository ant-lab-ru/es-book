#pragma once

#include "ant-lib/anet-ni-if.h"
#include "ant-lib/anet-types.h"

#include <stdint.h>

/// @brief Maximum number of network interfaces of a node
#ifndef ANET_N_NI_MAX
#define ANET_N_NI_MAX 4
#endif

/// @brief Size of an interface name, the terminating zero included
#ifndef ANET_N_NAME_MAX
#define ANET_N_NAME_MAX 8
#endif

/// @brief Maximum number of entries of the routing table (subnets of the interfaces not counted)
#ifndef ANET_N_ROUTE_MAX
#define ANET_N_ROUTE_MAX 8
#endif

/// @brief Maximum number of packets read from each interface per handle() call
#ifndef ANET_N_HANDLE_PKTS
#define ANET_N_HANDLE_PKTS 8
#endif

/// @brief Maximum number of subscriptions to topics of a node, one per topic and subscriber
#ifndef ANET_N_TOPIC_SUB_MAX
#define ANET_N_TOPIC_SUB_MAX 20
#endif

/// @brief Octets of data of an echo reply kept for the user; the rest is cut off
#ifndef ANET_N_PING_DATA
#define ANET_N_PING_DATA 16
#endif

/// @brief Priority or TTL not given by the user: the default of the configuration is used
#define ANET_N_PRIO_DEFAULT (-1)
#define ANET_N_TTL_DEFAULT  (-1)

static_assert(ANET_N_NI_MAX >= 1 && ANET_N_NI_MAX <= 255, "interface number must fit uint8_t");
static_assert(ANET_N_NAME_MAX >= 2, "a name has at least one character");

/// @brief Network header fields (section 4.2)
typedef struct
{
    uint8_t     ver;  // Version, 0
    uint8_t     prio; // Priority, 0 is the highest
    anet_mode_t mode; // Mode
    anet_type_t type; // Type
    bool        n;    // Payload starts with extension headers
    uint8_t     ttl;  // Time to live
    uint16_t    dst;  // Destination ANET address, or topic id when mode is ANET_MODE_TOPIC
    uint16_t    src;  // Source ANET address
} anet_hdr_t;

/**
 * @brief Received packet given to a protocol handler (decision 36)
 *
 * Valid during the call only: data points to the receive buffer of the network layer.
 */
typedef struct
{
    anet_hdr_t     head; // Network header fields
    uint8_t        ni;   // Number of the receiving interface
    const uint8_t* data; // Whole packet: network header, extension headers, content
    uint16_t       size; // Packet length
    uint16_t       poff; // Content offset: content is data + poff, its length is size - poff
} anet_n_rx_t;

/// @brief Routing table entry (section 8, decisions 39, 40)
typedef struct
{
    uint16_t    prefix;     // Destination subnet prefix, bits beyond prefix_len are zero
    uint8_t     prefix_len; // 0..16, 0 is the default route
    const char* ni;         // Name of the outgoing interface
    uint16_t    next_hop;   // ANET address of the router, in the subnet of the outgoing interface
} anet_n_route_t;

/// @brief Echo reply (section 6.4)
typedef struct
{
    uint16_t src;                    // ANET address that answered
    uint8_t  id;                     // Identifier of the request
    uint8_t  seq;                    // Number of the request
    uint16_t size;                   // Octets of data in data, at most ANET_N_PING_DATA
    uint8_t  data[ANET_N_PING_DATA]; // Data of the reply
} anet_n_ping_t;

class IAnetNProto;

/// @brief Subscription to a topic: an entry of the table of subscriptions of a node (section 4.5)
typedef struct
{
    IAnetNProto* user; // nullptr: the entry is free
    uint16_t     topic;
} anet_n_topic_sub_t;

/// @brief Network interface record
typedef struct
{
    char     name[ANET_N_NAME_MAX];
    IAnetNi* ni;
    uint16_t addr;       // ANET address of the interface
    uint8_t  prefix_len; // Length of the subnet prefix
    uint16_t mask;       // Subnet mask made of prefix_len
} anet_n_ni_rec_t;

/// @brief Routing table record
typedef struct
{
    uint16_t prefix;
    uint8_t  prefix_len;
    uint16_t mask;
    uint8_t  ni; // Number of the outgoing interface
    uint16_t next_hop;
} anet_n_route_rec_t;
