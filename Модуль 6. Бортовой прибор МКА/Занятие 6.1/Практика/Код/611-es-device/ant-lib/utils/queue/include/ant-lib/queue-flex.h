#pragma once

#include "stdint.h"

/**
 * @brief Static queue with variable size elements
 *
 * In this queue each element has 4 byte header with its size. This class must be created and initialised by user for
 * using this library by calling init or constructor.
 *
 * Static memory should be provided by user.
 *
 */

class FlexQueue
{
public:
    FlexQueue()
        : _buffer(nullptr)
        , _len(0) {};

    FlexQueue(uint8_t* buffer, uint32_t len)
        : _buffer(buffer)
        , _p_head(0)
        , _p_tail(0)
        , _len(len) {};

    /**
     * @brief Queue initializing
     *
     * @param[in] buffer pointer to allocated memory
     * @param[in] len size of allocated memory
     */
    void init(uint8_t* buffer, uint32_t len);

    /**
     * @brief Check if the queue is empty
     *
     * @return true queue is empty
     * @return false queue is not empty
     */
    bool empty() const;

    /**
     * @brief Push element to the queue
     *
     * @param[in] data pointer to element data array
     * @param[in] size size of the element
     * @return true element pushed successfully
     * @return false element is not pushed to the queue
     */
    bool add(const void* data, uint32_t size);

    /**
     * @brief Pop element from the queue
     *
     * @param[out] data pointer to element data array whish is popped
     * @param[out] size size of the popped element
     * @return true element popped successfully
     * @return false element is not popped from the queue
     */
    bool remove(void* data, uint32_t* size);

    /**
     * @brief Get the avl size of the queue (raw size, header is included)
     *
     * @return uint32_t
     */
    uint32_t get_avl_size();

    /**
     * @brief Get the size of the top element (header is excluded)
     *
     * @return uint32_t
     */
    uint32_t head_size() const;

private:
    void _add(const void* data, uint32_t size, uint32_t* _tmp_p_tail);

    uint8_t* _buffer;
    volatile uint32_t _p_head;
    volatile uint32_t _p_tail;
    uint32_t _len;
};
