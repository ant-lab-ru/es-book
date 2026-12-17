#pragma once

#include <atomic>
#include <stdint.h>

/**
 * @brief Queue of variable length elements for one producer and one consumer
 *
 * Unlike FlexQueue: the order of data and positions is guaranteed by atomics, an element is two
 * parts copied without an intermediate buffer, it can be read piece by piece, and an element
 * longer than the buffer of the reader is dropped instead of blocking the queue.
 *
 * The producer (push) and the consumer (pop, front, peek, drop) may run in different threads,
 * cores or a thread and an interrupt. Each position is written by one side only. A position is
 * published by a release store after the data and read by an acquire load before the data, so
 * the other side never sees a position before the data it covers.
 *
 * Only load and store of std::atomic<uint32_t> are used: on every Cortex-M they are inline
 * (ldr/str + dmb). Read-modify-write operations would need libatomic on ARMv6-M (Cortex-M0/M0+);
 * a compiler that calls it instead of inlining fails to link, it never produces wrong code.
 *
 * An element is a fixed part a and a variable part b, stored as: length (2 octets) | a | b.
 * The memory is provided by the user; any size, one octet is kept free to tell full from empty.
 */
class AtomicFlexQueue
{
public:
    void init(uint8_t* buf, uint32_t size);

    /**
     * @brief Producer: append an element
     * @return true appended, false not enough space
     */
    bool push(const void* a, uint16_t alen, const void* b, uint16_t blen);

    /**
     * @brief Consumer: take the oldest element
     *
     * @param a     buffer for the fixed part, exactly alen octets
     * @param b     buffer for the variable part
     * @param bcap  capacity of b
     * @param blen  length of the variable part of the element
     * @return 1 taken, 0 empty, -1 the variable part does not fit bcap: the element is dropped,
     *         not to block the following ones
     */
    int pop(void* a, uint16_t alen, void* b, uint16_t bcap, uint16_t* blen);

    /**
     * @brief Consumer: look at the oldest element without taking it
     *
     * @param a     buffer for the fixed part, exactly alen octets
     * @param blen  length of the variable part
     * @return 1 there is an element, 0 empty
     */
    int front(void* a, uint16_t alen, uint16_t* blen);

    /**
     * @brief Consumer: copy n octets of the variable part of the oldest element from offset.
     *        Only after front() returned 1, with the same alen
     */
    void peek(uint16_t alen, uint16_t offset, void* dst, uint16_t n);

    /// @brief Consumer: drop the oldest element. Only after front() returned 1
    void drop();

private:
    uint8_t* _buf  = nullptr;
    uint32_t _size = 0;

    std::atomic<uint32_t> _head{0}; // Written by the consumer only
    std::atomic<uint32_t> _tail{0}; // Written by the producer only

    uint32_t _put(uint32_t pos, const void* src, uint32_t n);
    uint32_t _get(uint32_t pos, void* dst, uint32_t n);
};
