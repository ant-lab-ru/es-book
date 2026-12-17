#pragma once

#include "ant-lib/pif-uart.h"
#include "ant-lib/mif-rw.h"

#include "ant-lib/gfp.h"

// 8256 bytes - datalink payload
// +
// 12 bytes - GFP overhead
#ifndef RW_GFP_UART_FRAME_MAX_SIZE
#define RW_GFP_UART_FRAME_MAX_SIZE 8268
#endif

enum : int16_t
{
    RW_GFP_UART_OK                 = 0,
    RW_GFP_UART_UartReadErr        = 1,
    RW_GFP_UART_GfpProcessBytesErr = 2,
    RW_GFP_UART_RwAlreadyOpened    = 3,
    RW_GFP_UART_RwNotFound         = 4,
    RW_GFP_UART_GfpSendFrame       = 5,
    RW_GFP_UART_UartWriteErr       = 6,
    RW_GFP_UART_GfpRecvFrameErr    = 7,
    RW_GFP_UART_NotInited          = 8,
    RW_GFP_UART_NullptrInput       = 9,
    RW_GFP_UART_DuplicatedUpi      = 10,
    RW_GFP_UART_GfpInitErr         = 11,
    RW_GFP_UART_GfpAddChErr        = 12,
};

class RwGfpUart;

class RwGfpUartRW : public IRw
{
public:
    int read(void* buffer, uint32_t lenght) override;
    int write(const void* data, uint32_t size) override;

    bool is_opened();
    void open(RwGfpUart* rw_gfp_uart);
    void close();

    void    upi_set(uint8_t upi);
    uint8_t upi_get();

private:
    uint8_t    _upi         = 0;
    RwGfpUart* _rw_gfp_uart = nullptr;
};

class RwGfpUart
{
public:
    int add_gfp_channel(gfp_cfg_ch_init_t cfg);
    int init(IUart* uart, gfp_cfg_ch_init_t* cfg, uint8_t cfg_count, uint8_t* fbuf, uint16_t fbuf_size);

    int handle();

    int write(uint8_t upi, const void* data, uint32_t size);
    int read(uint8_t upi, void* buffer, uint32_t length);

    RwGfpUartRW* get_rw(uint8_t upi);

    uint64_t uart_rx_bytes  = 0;
    uint64_t uart_tx_bytes  = 0;
    uint64_t uart_rx_chunks = 0;
    uint64_t uart_tx_chunks = 0;

    uint64_t gfp_rx_bytes  = 0;
    uint64_t gfp_tx_bytes  = 0;
    uint64_t gfp_rx_frames = 0;
    uint64_t gfp_tx_frames = 0;

    Gfp    _gfp;
    
private:
    IUart* _uart;

    bool _init_done = false;

    uint8_t     _rw_used = 0;
    RwGfpUartRW _rw[GFP_MAX_CHANNELS];

    uint8_t _tx_buf[RW_GFP_UART_FRAME_MAX_SIZE] = {0};
    uint8_t _rx_buf[RW_GFP_UART_FRAME_MAX_SIZE] = {0};
};
