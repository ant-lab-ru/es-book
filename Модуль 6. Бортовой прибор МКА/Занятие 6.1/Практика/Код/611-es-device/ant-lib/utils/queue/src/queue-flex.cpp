// std includes
#include "string.h"

// queue includes
#include "ant-lib/queue-flex.h"

// ant-lib includes
#include "ant-lib/macros.h"

void FlexQueue::init(uint8_t* buffer, uint32_t len)
{
    _buffer = buffer;
    _len    = len;
    _p_head = 0;
    _p_tail = 0;
}

bool FlexQueue::empty() const
{
    return _p_head == _p_tail;
}

void FlexQueue::_add(const void* data, uint32_t size, uint32_t* _tmp_p_tail)
{
    // check if it is necessary to split header (part to the end, part to the beginning)
    if ((*_tmp_p_tail % _len) + size > _len)
    {
        uint32_t ovf_in_bytes = (*_tmp_p_tail % _len) + size - _len;
        // copy first part of the element
        memcpy(&_buffer[(*_tmp_p_tail % _len)], data, size - ovf_in_bytes);
        // copy second part of the element
        memcpy(&_buffer[0], &((uint8_t*)data)[size - ovf_in_bytes], ovf_in_bytes);
    }
    else
    {
        memcpy(&_buffer[(*_tmp_p_tail % _len)], data, size);
        // update _p_tail
    }

    *_tmp_p_tail += size;
}

bool FlexQueue::add(const void* data, uint32_t size)
{
    // process pushing zero size element
    if (size == 0)
    {
        return false;
    }

    // check if it is possible push element
    uint32_t element_size = size + sizeof(uint32_t);
    uint32_t avl_bytes    = get_avl_size();
    if (avl_bytes < element_size)
    {
        return false;
    }

    uint32_t _tmp_p_tail = _p_tail;

    // push header of the elements
    _add(&size, sizeof(size), &_tmp_p_tail);
    // push data of the element
    _add(data, size, &_tmp_p_tail);
    // update avl_size

    _p_tail = _tmp_p_tail;

    return true;
}

uint32_t FlexQueue::head_size() const
{
    uint8_t head_size[4] = {0};

    if (empty())
    {
        return 0;
    }

    if ((_p_head % _len) + sizeof(uint32_t) > _len)
    {
        uint32_t bias = (_p_head % _len) + sizeof(uint32_t) - _len;
        // copy first part of the header
        memcpy(&head_size[0], &_buffer[(_p_head % _len)], sizeof(uint32_t) - bias);
        // copy second part of the header
        memcpy(&head_size[sizeof(uint32_t) - bias], &_buffer[0], bias);
    }
    else
    {
        memcpy(head_size, &_buffer[(_p_head % _len)], sizeof(uint32_t));
    }

    return *(uint32_t*)head_size;
}

bool FlexQueue::remove(void* data, uint32_t* size)
{
    uint32_t remove_size = head_size();
    // check if users buffer is big enough
    if (!remove_size || *size < remove_size)
    {
        return false;
    }

    *size = remove_size;

    uint32_t _tmp_p_head = _p_head;

    _tmp_p_head += sizeof(uint32_t);

    // remove element from the queue and copy it to users buffer
    if ((_tmp_p_head % _len) + *size > _len)
    {
        uint32_t bias = (_tmp_p_head % _len) + *size - _len;
        // copy first part of data
        memcpy(data, &_buffer[(_tmp_p_head % _len)], *size - bias);
        // copy second part of the data
        memcpy((uint8_t*)data + *size - bias, &_buffer[0], bias);
    }
    else
    {
        memcpy(data, &_buffer[(_tmp_p_head % _len)], *size);
    }

    _tmp_p_head += *size;

    _p_head = _tmp_p_head;

    return true;
}

uint32_t FlexQueue::get_avl_size()
{
    if (_p_tail - _p_head == _len)
    {
        return 0;
    }

    return _len - ((_p_tail - _p_head) % _len);
}
