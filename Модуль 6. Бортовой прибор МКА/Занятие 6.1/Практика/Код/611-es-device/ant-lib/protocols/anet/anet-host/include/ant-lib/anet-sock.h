#pragma once

#include "ant-lib/anet-n.h"
#include "ant-lib/anet-t.h"
#include "ant-lib/mif-sock.h"
#include "ant-lib/queue-atomic-flex.h"

#include <stdint.h>

/// @brief Queue octets taken by a datagram of size octets of data: length 2, source address 2,
///        source port or topic 2, data
#define ANET_SOCK_DGRAM_SIZE(size) (2 + 4 + (size))

/// @brief Queue of one socket for n datagrams of size octets of data
#define ANET_SOCK_RX_SIZE(size, n) ((n) * ANET_SOCK_DGRAM_SIZE(size) + 1)

enum
{
    ANET_SOCK_OK = 0,

    ANET_SOCK_ERR_InvInput = 1,
    ANET_SOCK_ERR_NotOpen  = 2,
    ANET_SOCK_ERR_NotBound = 3,
    ANET_SOCK_ERR_TooBig   = 4,
    ANET_SOCK_ERR_NoBuf    = 5,
};

class AnetHost;

/**
 * @brief What sockets of ANET have in common: the queue of received data
 *
 * recvfrom() does not wait: 0 — no data. A datagram longer than the buffer is an error and is
 * dropped, not to block the following ones.
 *
 * The queue is the piece of the buffer of AnetHost, or the buffer given by set_rx_buf() until the
 * socket is closed.
 *
 * MVP, NOT READY:
 * - socket(), bind(), set_rx_buf() and close() are not guarded against AnetN::handle(): call them
 *   before packets are handled, or from the thread of handle();
 * - an empty datagram is read as "no data": recvfrom() returns 0 for both (ISock);
 * - priority and TTL are the defaults of AnetN, a socket cannot set them;
 * - no statistics except the count of datagrams dropped for a full queue.
 */
class AnetSock : public ISock
{
public:
    int         recvfrom(void* buffer, uint32_t length, sock_addr_t* remote_addr) override;
    sock_addr_t get_addr() const override;

    /// @param size  a queue holds at least one empty datagram: ANET_SOCK_RX_SIZE(0, 1)
    int set_rx_buf(void* buf, uint32_t size) override;

protected:
    bool     _open  = false;
    bool     _bound = false;
    uint16_t _addr  = 0;
    uint16_t _id    = 0; // Port or topic given to bind()

    // Datagrams dropped because the queue was full, since AnetHost::init()
    uint32_t _dropped = 0;

    bool _has_rx() const;
    void _push(uint16_t src_addr, uint16_t src_id, const uint8_t* data, uint16_t size);
    void _setup(uint8_t* buf, uint32_t size);
    void _reopen();

private:
    friend class AnetHost;

    uint8_t*        _def_buf  = nullptr;
    uint32_t        _def_size = 0;
    uint32_t        _rx_size  = 0;
    AtomicFlexQueue _rx;
};

/**
 * @brief Socket of an ANET port: bind() takes a port of AnetT, sendto() sends from it
 *
 * The address given to bind() is kept and not checked: the addresses of the node are on its
 * interfaces.
 */
class AnetPortSock : public AnetSock, public IAnetTUser
{
public:
    int  sendto(const void* data, uint32_t size, sock_addr_t dest_addr) override;
    int  bind(sock_addr_t addr) override;
    int  close() override;
    void input(const anet_t_rx_t* rx) override;

    sock_family_t   get_family() const override { return AF_ANET; }
    sock_type_t     get_type() const override { return SOCK_DGRAM; }
    sock_protocol_t get_protocol() const override { return PROTOCOL_DEFAULT; }

private:
    friend class AnetHost;

    AnetT* _t = nullptr;
};

/**
 * @brief Socket of a topic, PROTOCOL_ANET_TOPIC: a topic is the port in sock_addr_t
 *
 * sendto({ni, topic}) publishes and needs no bind(); ni is the address of the outgoing interface,
 * 0 — every interface. bind({0, topic}) subscribes: the socket receives one topic, from any
 * interface. recvfrom() gives the address of the publisher and the topic. Several sockets of a
 * topic each get a copy.
 */
class AnetTopicSock : public AnetSock, public IAnetNProto
{
public:
    int  sendto(const void* data, uint32_t size, sock_addr_t dest_addr) override;
    int  bind(sock_addr_t addr) override;
    int  close() override;
    void input(const anet_n_rx_t* rx) override;

    sock_family_t   get_family() const override { return AF_ANET; }
    sock_type_t     get_type() const override { return SOCK_DGRAM; }
    sock_protocol_t get_protocol() const override { return PROTOCOL_ANET_TOPIC; }

private:
    friend class AnetHost;

    AnetN* _net = nullptr;
};
