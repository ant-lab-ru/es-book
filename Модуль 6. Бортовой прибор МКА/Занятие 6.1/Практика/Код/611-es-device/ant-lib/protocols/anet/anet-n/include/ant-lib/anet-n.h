#pragma once

#include "ant-lib/anet-c.h"
#include "ant-lib/anet-n-proto-if.h"
#include "ant-lib/anet-n-types.h"
#include "ant-lib/anet-ni-if.h"
#include "ant-lib/pif-mutex.h"

#include <stdint.h>

typedef struct
{
    /// @brief Receive buffer: a packet is read into it and handled in place (decision 38).
    ///        Not smaller than the MTU of any interface
    uint8_t* rx_buf;
    uint16_t rx_buf_size;

    /// @brief Transmit buffer: a packet is assembled in it (decision 37).
    ///        Not smaller than the MTU of any interface
    uint8_t* tx_buf;
    uint16_t tx_buf_size;

    /// @brief Guards the transmit path when packets are sent from several threads (decision 35).
    ///        nullptr: packets are sent and handle() is called from one thread
    IMutex* tx_mutex;

    /// @brief Waiting for tx_mutex longer than this is an error
    uint32_t tx_lock_timeout_ms;

    /// @brief TTL when the user gives none (section 8), recommended 7
    uint8_t ttl_default;

    /// @brief Priority when the user gives none (section 8), 0..3, recommended 2
    uint8_t prio_default;
} anet_n_cfg_t;

enum
{
    ANET_N_OK = 0,

    ANET_N_ERR_InvInput    = 1,
    ANET_N_ERR_NotInited   = 2,
    ANET_N_ERR_Full        = 3,
    ANET_N_ERR_Exists      = 4,
    ANET_N_ERR_NoNi        = 5,
    ANET_N_ERR_TooBig      = 6,
    ANET_N_ERR_Unsupported = 7,
    ANET_N_ERR_NoRoute     = 8,
    ANET_N_ERR_TxLock      = 9,
    ANET_N_ERR_NotFound    = 10,
};

/**
 * @brief ANET network layer ANET-N (section 4): host and router, addressed delivery
 *
 * Interfaces and routes are added after init(). The network layer keeps the ANET address of
 * each interface and tells it to the interface (decisions 29-31). Interfaces are named by the
 * user and numbered inside (decision 40).
 *
 * ANET-C is built in and registered by init() (decision 34): echo requests are answered.
 *
 * Not yet: forwarding, sending to all nodes of the link, extension headers, the queue of data
 * (Type 00), ANET-C error messages.
 */
class AnetN
{
public:
    int init(const anet_n_cfg_t* cfg);

    /**
     * @brief Add a network interface
     *
     * @param name        unique name, shorter than ANET_N_NAME_MAX; copied
     * @param ni          interface; its MTU must fit the buffers
     * @param addr        ANET address of the interface: subnet prefix | node number;
     *                    the prefix is 0 if it is not configured (decision 17)
     * @param prefix_len  length of the subnet prefix, 1..16
     * @return >= 0 number of the interface, < 0 error; an error of IAnetNi::set_addr is returned as is
     */
    int add_ni(const char* name, IAnetNi* ni, uint16_t addr, uint8_t prefix_len);

    /**
     * @brief Add a route. Subnets of the interfaces are routes already
     * @return >= 0 added, < 0 error
     */
    int add_route(const anet_n_route_t* route);

    /**
     * @brief Send a packet to an ANET address: N-UNITDATA.request (sections 3.2, 4.4.1)
     *
     * The route with the longest prefix gives the outgoing interface: its subnet, or an entry
     * of the routing table; of equal length the subnet of an interface wins. The source is the
     * address of the outgoing interface. data1 and data2 follow the network header one after
     * the other (decision 41); either may be empty.
     *
     * @param dst   ANET address of the destination; not ANET_ADDR_BCAST yet, not an own address
     * @param type  user of the network layer at the destination
     * @param prio  0..3 or ANET_N_PRIO_DEFAULT
     * @param ttl   0..255 or ANET_N_TTL_DEFAULT
     * @return >= 0 octets of data sent (size1 + size2), < 0 error; an error of IAnetNi::write is
     *         returned as is
     */
    int write(uint16_t dst, anet_type_t type, int prio, int ttl, const uint8_t* data1, uint16_t size1,
              const uint8_t* data2, uint16_t size2);

    /**
     * @brief Publish a topic: a topic packet of Type 00 to all nodes of the link (section 2)
     *
     * The source is the address of the outgoing interface. The packet is not given to the node
     * itself.
     *
     * @param topic    0..ANET_TOPIC_MAX
     * @param ni_addr  ANET address of the outgoing interface, ANET_ADDR_ANY: every interface
     * @param prio     0..3 or ANET_N_PRIO_DEFAULT
     * @param ttl      0..255 or ANET_N_TTL_DEFAULT
     * @return >= 0 octets of data sent (size), < 0 error. Every interface is tried; of several
     *         errors the first is returned, and an error of IAnetNi::write is returned as is
     */
    int publish(uint16_t topic, uint16_t ni_addr, int prio, int ttl, const uint8_t* data, uint16_t size);

    /**
     * @brief Register the user of a Type (decision 33); nullptr removes it
     *
     * A received packet of this Type addressed to the node is given to proto->input() from
     * handle(), the transmit mutex not held: the user may send from input().
     */
    int set_proto(anet_type_t type, IAnetNProto* proto);

    /**
     * @brief Subscribe to a topic: an entry of the table of subscriptions of the node (section 4.5)
     *
     * A received packet of the topic is given to user->input() from handle(), the transmit mutex
     * not held: the user may send from input(). Every subscriber of a topic gets the packet, from
     * any interface of the node. The user of Type 00 does not get topics.
     *
     * Not guarded against handle(): call it before packets are handled, or from the thread of
     * handle(), input() included.
     *
     * @param topic  0..ANET_TOPIC_MAX
     * @return >= 0 subscribed, < 0 error
     */
    int subscribe_topic(uint16_t topic, IAnetNProto* user);

    /**
     * @brief Cancel a subscription. Not guarded against handle(), as subscribe_topic()
     * @return >= 0 cancelled, < 0 error
     */
    int unsubscribe_topic(uint16_t topic, IAnetNProto* user);

    /**
     * @brief Read up to ANET_N_HANDLE_PKTS packets from each interface and handle them (section 4.5)
     *
     * A packet addressed to an address of any interface of the node, or to all nodes of the link,
     * goes to the user of its Type; a topic packet goes to the subscribers of its topic; other
     * packets are dropped.
     *
     * @return >= 0 packets read, < 0 error of reading an interface (the others are read anyway)
     */
    int handle();

    /**
     * @brief Send an ANET-C echo request: identifier, number, data (section 6.4)
     * @param prio  0..3 or ANET_N_PRIO_DEFAULT; the reply comes with the same priority
     * @return >= 0 octets of data sent (size), < 0 error as of write()
     */
    int ping(uint16_t dst, uint8_t id, uint8_t seq, const uint8_t* data, uint16_t size, int prio);

    /**
     * @brief Take the echo reply received last and not taken yet. While it is not taken, newer
     *        replies are dropped. May be called from a thread other than handle()
     * @return 1 taken, 0 none, < 0 error
     */
    int ping_read(anet_n_ping_t* reply);

private:
    bool         _init_done = false;
    anet_n_cfg_t _cfg       = {};

    anet_n_ni_rec_t _ni[ANET_N_NI_MAX];
    uint8_t         _ni_cnt = 0;

    anet_n_route_rec_t _route[ANET_N_ROUTE_MAX];
    uint8_t            _route_cnt = 0;

    IAnetNProto* _proto[4] = {}; // By Type; 11 is reserved
    AnetC        _c;

    anet_n_topic_sub_t _topic_sub[ANET_N_TOPIC_SUB_MAX] = {};

    int  _ni_find(const char* name);
    bool _route_find(uint16_t dst, uint8_t* ni, uint16_t* next_hop);
    void _input(uint8_t ni, uint16_t size);
    void _input_topic(const anet_n_rx_t* rx);
    int  _send(anet_n_ni_rec_t* out, const anet_hdr_t* hdr, uint16_t next_hop, const uint8_t* data1, uint16_t size1,
               const uint8_t* data2, uint16_t size2);
};
