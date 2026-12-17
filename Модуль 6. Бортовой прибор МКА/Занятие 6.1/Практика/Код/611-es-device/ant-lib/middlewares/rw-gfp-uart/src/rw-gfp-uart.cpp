#include "ant-lib/rw-gfp-uart.h"

#include "ant-lib/elog.h"

ELOG_NAME("RWGU");

//=============================================================================
//           class RwGfpUartRW
//=============================================================================

int RwGfpUartRW::read(void* buffer, uint32_t lenght)
{
    return _rw_gfp_uart->read(_upi, (uint8_t*)buffer, lenght);
}

int RwGfpUartRW::write(const void* data, uint32_t size)
{
    return _rw_gfp_uart->write(_upi, (const uint8_t*)data, size);
}

bool RwGfpUartRW::is_opened()
{
    return (_rw_gfp_uart != nullptr);
}

void RwGfpUartRW::open(RwGfpUart* rw_gfp_uart)
{
    _rw_gfp_uart = rw_gfp_uart;
}

void RwGfpUartRW::close()
{
    _upi         = 0;
    _rw_gfp_uart = nullptr;
}

void RwGfpUartRW::upi_set(uint8_t upi)
{
    _upi = upi;
}

uint8_t RwGfpUartRW::upi_get()
{
    return _upi;
}

//=============================================================================
//           class RwGfpUart
//=============================================================================

int RwGfpUart::add_gfp_channel(gfp_cfg_ch_init_t cfg)
{
    if (_rw_used >= GFP_MAX_CHANNELS)
    {
        ELOG_ERROR(-RW_GFP_UART_GfpAddChErr, "");
        return -RW_GFP_UART_GfpAddChErr;
    }

    int err = _gfp.add_channel(cfg);
    if (err)
    {
        ELOG_WARN(-RW_GFP_UART_GfpAddChErr, "");
        return -RW_GFP_UART_GfpAddChErr;
    }

    _rw[_rw_used].upi_set(cfg.upi);
    _rw_used++;

    return RW_GFP_UART_OK;
}

int RwGfpUart::init(IUart* uart, gfp_cfg_ch_init_t* cfg, uint8_t cfg_count, uint8_t* fbuf, uint16_t fbuf_size)
{
    if (!uart || !cfg || !cfg_count || !fbuf || !fbuf_size)
    {
        ELOG_ERROR(-RW_GFP_UART_NullptrInput, "");
        return -RW_GFP_UART_NullptrInput;
    }

    _uart = uart;

    for (int i = 0; i < cfg_count; i++)
    {
        for (int k = 0; k < i; k++)
        {
            if (cfg[k].upi == cfg[i].upi)
            {
                ELOG_ERROR(-RW_GFP_UART_DuplicatedUpi, "");
                return -RW_GFP_UART_DuplicatedUpi;
            }
        }
    }

    int rc = _gfp.init(cfg, cfg_count, fbuf, fbuf_size);
    if (rc != GFP_OK)
    {
        ELOG_ERROR(-RW_GFP_UART_GfpInitErr, "");
        return -RW_GFP_UART_GfpInitErr;
    }

    _rw_used = 0;
    for (int i = 0; i < GFP_MAX_CHANNELS; i++)
    {
        _rw[i].close();

        if (i < cfg_count)
        {
            _rw[i].upi_set(cfg[i].upi);
            _rw_used++;
        }
    }

    _init_done = true;
    ELOG_INFO("init done");
    return RW_GFP_UART_OK;
}

int RwGfpUart::handle()
{
    if (!_init_done)
    {
        return -RW_GFP_UART_NotInited;
    }

    int rc = _uart->read(_rx_buf, RW_GFP_UART_FRAME_MAX_SIZE);
    if (rc == 0)
    {
        return 0;
    }

    if (rc < 0 || rc > RW_GFP_UART_FRAME_MAX_SIZE)
    {
        ELOG_WARN(-RW_GFP_UART_UartReadErr, "");
        return -RW_GFP_UART_UartReadErr;
    }

    uint32_t frame_size = rc;
    uart_rx_bytes += frame_size;
    uart_rx_chunks += 1;
    ELOG_DEBUG("read %u bytes from uart", frame_size);

    rc = _gfp.process_bytes(_rx_buf, frame_size);
    if (rc != frame_size)
    {
        ELOG_WARN(-RW_GFP_UART_GfpProcessBytesErr, "");
        return -RW_GFP_UART_GfpProcessBytesErr;
    }

    return frame_size;
}

RwGfpUartRW* RwGfpUart::get_rw(uint8_t upi)
{
    if (!_init_done)
    {
        ELOG_ERROR(-RW_GFP_UART_NotInited, "");
        return nullptr;
    }

    for (int i = 0; i < GFP_MAX_CHANNELS; i++)
    {
        if (_rw[i].is_opened() && _rw[i].upi_get() == upi)
        {
            ELOG_ERROR(-RW_GFP_UART_RwAlreadyOpened, "");
            return nullptr;
        }
    }

    for (int i = 0; i < GFP_MAX_CHANNELS; i++)
    {
        if (!_rw[i].is_opened() && _rw[i].upi_get() == upi)
        {
            _rw[i].open(this);
            ELOG_DEBUG("opened RW for UPI: %u", upi);
            return &_rw[i];
        }
    }

    ELOG_ERROR(-RW_GFP_UART_RwNotFound, "");
    return nullptr;
}

int RwGfpUart::write(uint8_t upi, const void* data, uint32_t size)
{
    if (!_init_done)
    {
        ELOG_ERROR(-RW_GFP_UART_NotInited, "");
        return -RW_GFP_UART_NotInited;
    }

    ELOG_DEBUG("get %u bytes to send", size);
    int rc = _gfp.send_frame(_tx_buf, sizeof(_tx_buf), upi, data, size);
    if (rc <= 0 || rc > sizeof(_tx_buf))
    {
        ELOG_ERROR(-RW_GFP_UART_GfpSendFrame, "");
        return -RW_GFP_UART_GfpSendFrame;
    }

    uint32_t frame_len = rc;
    uart_tx_bytes += frame_len;
    uart_tx_chunks += 1;

    rc = _uart->write(_tx_buf, frame_len);
    if (rc != frame_len)
    {
        ELOG_ERROR(-RW_GFP_UART_UartWriteErr, "");
        return -RW_GFP_UART_UartWriteErr;
    }

    gfp_tx_frames += 1;
    gfp_tx_bytes += frame_len;

    ELOG_DEBUG("write %u bytes to uart after GFP encapsulating", frame_len);
    return size;
}

int RwGfpUart::read(uint8_t upi, void* buffer, uint32_t length)
{
    if (!_init_done)
    {
        return -RW_GFP_UART_NotInited;
    }

    int rc = _gfp.recv_frame(upi, buffer, length);
    if (rc == 0)
    {
        return 0;
    }

    if (rc < 0 || rc > length)
    {
        ELOG_ERROR(-RW_GFP_UART_GfpRecvFrameErr, "");
        return -RW_GFP_UART_GfpRecvFrameErr;
    }

    uint32_t packet_size = rc;
    gfp_rx_frames += 1;
    gfp_rx_bytes += packet_size;

    ELOG_DEBUG("read packet %u bytes", packet_size);
    return packet_size;
}
