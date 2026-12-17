#pragma once
#include <cstdint>

struct sock_addr_t
{
    uint32_t addr;
    uint16_t port;
};

// The numbers of the three enums below reach clients through the des service and are an external
// contract: never renumber them and never reuse a number for another meaning
enum sock_family_t
{
    AF_NONE = 0,
    AF_ANET = 1,
    AF_PIPE = 2,
    AF_CAN  = 3,
};

enum sock_type_t
{
    SOCK_DGRAM = 0,
};

enum sock_protocol_t
{
    PROTOCOL_DEFAULT    = 0,
    PROTOCOL_ANET_TOPIC = 1, // AF_ANET: a socket of a topic; a topic is the port of sock_addr_t. sendto() publishes,
                             // bind() subscribes: it is needed for receiving only
};

class ISock
{
public:
    /**
     * @brief The sendto() function shall send a message through a connection-mode or connectionless-mode socket.
     *
     * If the socket is a connectionless-mode socket, the message shall be sent to the address specified by dest_addr if
     * no pre-specified peer address has been set. If a peer address has been pre-specified, either the message shall be
     * sent to the address specified by dest_addr (overriding the pre-specified peer address). If the socket is
     * connection-mode, dest_addr shall be ignored.
     *
     * @param[in] data Points to a buffer containing the message to be sent.
     * @param[in] size Specifies the size of the message in bytes.
     * @return int
     */
    virtual int sendto(const void* data, uint32_t size, sock_addr_t dest_addr) = 0;

    /**
     * @brief The recvfrom() function shall receive a message from a connection-mode or connectionless-mode socket.
     * It is normally used with connectionless-mode sockets because it permits the application to retrieve the source
     * address of received data.
     *
     * @param[out] buffer Points to a buffer where the message should be stored.
     * @param[in] length Specifies the length in bytes of the buffer pointed to by the buffer argument.
     * @param[out] remote_addr A null pointer, or points to a antsocket_addr_t structure in which the sending address is
     * to be stored.
     * @return int
     */
    virtual int recvfrom(void* buffer, uint32_t length, sock_addr_t* remote_addr) = 0;

    virtual sock_addr_t get_addr() const = 0;

    /**
     * @brief What the socket is, as ISocket::socket() was asked for it: family, type and protocol.
     *
     * The socket knows it about itself, so whoever tells about the socket (the des service, for
     * example) gives these numbers as they are.
     */
    virtual sock_family_t   get_family() const   = 0;
    virtual sock_type_t     get_type() const     = 0;
    virtual sock_protocol_t get_protocol() const = 0;

    /**
     * @brief Fills a ready self-contained transport description block of the socket.
     *
     * The block describes how the socket is really reachable (the transport itself and its
     * address inside that transport), so a client can use the socket knowing more than the
     * opaque local port. The format of the block is defined by the transport, not by the
     * users of this method: everyone who transfers the block (the des service, for example)
     * copies it byte by byte without interpretation.
     *
     * The method is meant to be called once at initialization, not in the data path.
     *
     * @param[out] buffer Points to a buffer where the block should be stored.
     * @param[in] length Specifies the length in bytes of the buffer pointed to by the buffer argument.
     * @return int Number of bytes written, 0 if the socket has no description, negative on error.
     */
    virtual int get_tdesc(void* buffer, uint32_t length) const
    {
        (void)buffer;
        (void)length;
        return 0;
    }

    /**
     * @brief Gives the socket its own memory of the queue of received data, larger or smaller than
     * the one it has by default.
     *
     * Not needed by a socket that is fine with the default. Called before bind(). The buffer
     * must live until close(), the next socket from this object uses the default again.
     *
     * @param[in] buf Points to the memory of the queue.
     * @param[in] size Specifies the size in bytes of the memory.
     * @return int >= 0 on success, negative on error or if the transport does not support it.
     */
    virtual int set_rx_buf(void* buf, uint32_t size)
    {
        (void)buf;
        (void)size;
        return -1;
    }

    virtual int bind(sock_addr_t addr) = 0;
    virtual int close()                = 0;
};

class ISocket
{
public:
    virtual ISock* socket(sock_family_t family, sock_type_t type, sock_protocol_t protocol = PROTOCOL_DEFAULT) = 0;
};
