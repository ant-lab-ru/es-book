#include "ant-lib/queue-atomic-flex.h"

#include <string.h>

#define RING_LEN_SIZE 2

void AtomicFlexQueue::init(uint8_t* buf, uint32_t size)
{
    _buf  = buf;
    _size = size;
    _head.store(0, std::memory_order_relaxed);
    _tail.store(0, std::memory_order_relaxed);
}

bool AtomicFlexQueue::push(const void* a, uint16_t alen, const void* b, uint16_t blen)
{
    uint32_t len  = (uint32_t)alen + blen;
    uint32_t tail = _tail.load(std::memory_order_relaxed);
    // The space is written only after the consumer has finished reading it
    uint32_t head = _head.load(std::memory_order_acquire);
    uint32_t used = (tail + _size - head) % _size;

    if (len > 0xFFFF || RING_LEN_SIZE + len > _size - 1 - used)
    {
        return false;
    }

    uint8_t hdr[RING_LEN_SIZE] = {(uint8_t)(len & 0xFF), (uint8_t)(len >> 8)};

    uint32_t pos = _put(tail, hdr, RING_LEN_SIZE);
    pos          = _put(pos, a, alen);
    pos          = _put(pos, b, blen);

    // Publish the element after its data
    _tail.store(pos, std::memory_order_release);
    return true;
}

int AtomicFlexQueue::pop(void* a, uint16_t alen, void* b, uint16_t bcap, uint16_t* blen)
{
    uint32_t head = _head.load(std::memory_order_relaxed);
    // The data is read only after the producer has published it
    uint32_t tail = _tail.load(std::memory_order_acquire);

    if (head == tail)
    {
        return 0;
    }

    uint8_t  hdr[RING_LEN_SIZE];
    uint32_t pos = _get(head, hdr, RING_LEN_SIZE);
    uint32_t len = (uint32_t)hdr[0] | ((uint32_t)hdr[1] << 8);
    uint32_t end = (pos + len) % _size;

    // Elements are written by push only, so len >= alen
    *blen = (uint16_t)(len - alen);
    if (*blen > bcap)
    {
        _head.store(end, std::memory_order_release);
        return -1;
    }

    pos = _get(pos, a, alen);
    _get(pos, b, *blen);

    // Release the space after the data is copied out
    _head.store(end, std::memory_order_release);
    return 1;
}

int AtomicFlexQueue::front(void* a, uint16_t alen, uint16_t* blen)
{
    uint32_t head = _head.load(std::memory_order_relaxed);
    uint32_t tail = _tail.load(std::memory_order_acquire);

    if (head == tail)
    {
        return 0;
    }

    uint8_t  hdr[RING_LEN_SIZE];
    uint32_t pos = _get(head, hdr, RING_LEN_SIZE);
    uint32_t len = (uint32_t)hdr[0] | ((uint32_t)hdr[1] << 8);

    _get(pos, a, alen);
    *blen = (uint16_t)(len - alen);
    return 1;
}

void AtomicFlexQueue::peek(uint16_t alen, uint16_t offset, void* dst, uint16_t n)
{
    uint32_t pos = (_head.load(std::memory_order_relaxed) + RING_LEN_SIZE + alen + offset) % _size;
    _get(pos, dst, n);
}

void AtomicFlexQueue::drop()
{
    uint32_t head = _head.load(std::memory_order_relaxed);
    uint8_t  hdr[RING_LEN_SIZE];
    uint32_t pos = _get(head, hdr, RING_LEN_SIZE);
    uint32_t len = (uint32_t)hdr[0] | ((uint32_t)hdr[1] << 8);

    // Release the space after the data is read
    _head.store((pos + len) % _size, std::memory_order_release);
}

//=============================================================================
//      PRIVATE FUNCTIONS
//=============================================================================

uint32_t AtomicFlexQueue::_put(uint32_t pos, const void* src, uint32_t n)
{
    if (n == 0)
    {
        return pos;
    }

    uint32_t first = (n < _size - pos) ? n : _size - pos;

    memcpy(&_buf[pos], src, first);
    memcpy(&_buf[0], (const uint8_t*)src + first, n - first);

    return (pos + n) % _size;
}

uint32_t AtomicFlexQueue::_get(uint32_t pos, void* dst, uint32_t n)
{
    if (n == 0)
    {
        return pos;
    }

    uint32_t first = (n < _size - pos) ? n : _size - pos;

    memcpy(dst, &_buf[pos], first);
    memcpy((uint8_t*)dst + first, &_buf[0], n - first);

    return (pos + n) % _size;
}
