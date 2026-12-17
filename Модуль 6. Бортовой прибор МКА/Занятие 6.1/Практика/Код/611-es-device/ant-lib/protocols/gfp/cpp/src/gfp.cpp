#include "ant-lib/gfp.h"
#include "ant-lib/macros.h"
#include "ant-lib/crc32-mpeg2.h"
#include "ant-lib/crc16-ccitt.h"
#include <string.h>

#include "ant-lib/elog.h"

ELOG_NAME("GFP");

// Little endian systems only

#pragma GCC push_options
#pragma GCC optimize("O3")

int Gfp::recv_frame(uint8_t upi, void* buffer, uint16_t lenght)
{
    if (!buffer)
    {
        return -GFP_ERR_InvInput;
    }

    FlexQueue* q = _get_queue_by_upi(upi);
    if (!q)
    {
        ELOG_ERROR(-GFP_ERR_InvInput, "");
        return -GFP_ERR_InvInput;
    }

    if (q->empty())
    {
        return 0;
    }

    uint32_t size = lenght;

    if (!q->remove(buffer, &size))
    {
        ELOG_ERROR(-GFP_ERR_MoreSpace, "");
        return -GFP_ERR_MoreSpace;
    }

    return size;
}

int Gfp::_process_byte(uint8_t byte)
{
    switch (_state)
    {
        case GFP_WAIT_CORE:
        {
            _CHead_buffer.word = (_CHead_buffer.word >> 8) & 0x00FFFFFF;
            _CHead_buffer.word |= (byte << 24) & 0xFF000000;
            uint16_t cHEC = crc16_ccitt((uint8_t*)(&(_CHead_buffer.head)), GFP_cHEC_LEN, CRC16_CCITT_INIT);

            if (cHEC != ANT_SWAP_UINT16(_CHead_buffer.head.cHEC))
            {
                _state = GFP_WAIT_CORE;
                break;
            }

            uint16_t pli = ANT_SWAP_UINT16(_CHead_buffer.head.PLI);

            if (pli <= GFP_FCS_LEN + GFP_PHEAD_LEN)
            {
                _state = GFP_WAIT_CORE;
                break;
            }

            _PHead_counter = 0;
            _PHead_buffer  = {0};

            _packet_exp_size = pli - GFP_FCS_LEN - GFP_PHEAD_LEN;
            if (_packet_exp_size <= _packet_buffer_lenght)
            {
                ELOG_DEBUG("switch to wait payload");
                _state = GFP_WAIT_PAYLOAD;
            }
            else
            {
                ELOG_WARN(-GFP_ERR_ExpSizeOvf, "");
                ELOG_DEBUG("packet expected size > max size: %u>%u", _packet_exp_size, _packet_buffer_lenght);
                _state = GFP_WAIT_CORE;
            }

            break;
        }
        case GFP_WAIT_PAYLOAD:
        {
            _PHead_counter++;

            _PHead_buffer.word = (_PHead_buffer.word >> 8) & 0x00FFFFFF;
            _PHead_buffer.word |= (byte << 24) & 0xFF000000;

            if (_PHead_counter < GFP_PHEAD_LEN)
            {
                break;
            }

            uint16_t tHEC = crc16_ccitt((uint8_t*)&(_PHead_buffer.head), GFP_tHEC_LEN, CRC16_CCITT_INIT);

            if (tHEC == ANT_SWAP_UINT16(_PHead_buffer.head.tHEC))
            {
                _packet_size = 0;
                _packet_UPI  = _PHead_buffer.head.UPI;
                ELOG_DEBUG("switch to recv data, upi: %u", _PHead_buffer.head.UPI);
                _state = GFP_RECEIVE_DATA;
            }
            else
            {
                _CHead_buffer = {0};
                ELOG_WARN(-GFP_ERR_tHECCheckFail, "");
                ELOG_DEBUG("tHEC check fail");
                _state = GFP_WAIT_CORE;
            }
            break;
        }

        case GFP_RECEIVE_DATA:
        {
            if (_packet_size >= _packet_exp_size || _packet_size >= _packet_buffer_lenght)
            {
                _CHead_buffer = {0};
                ELOG_WARN(-GFP_ERR_PackSizeOvf, "");
                _state = GFP_WAIT_CORE;
            }

            _packet_buffer[_packet_size++] = byte;
            if (_packet_size == _packet_exp_size)
            {
                _pFCS_buffer  = 0;
                _pFCS_counter = 0;
                ELOG_DEBUG("switch to receive FCS, upi: %u", _packet_UPI);
                _state = GFP_RECEIVE_FCS;
            }
            break;
        }
        case GFP_RECEIVE_FCS:
        {
            _pFCS_counter++;
            _pFCS_buffer = (_pFCS_buffer >> 8) & 0x00FFFFFF;
            _pFCS_buffer |= (byte << 24) & 0xFF000000;
            if (_pFCS_counter < GFP_RECEIVE_FCS)
            {
                break;
            }

            if (_packet_size != _packet_exp_size)
            {
                _CHead_buffer = {0};
                ELOG_WARN(-GFP_ERR_PackSizeInv, "");
                _state = GFP_WAIT_CORE;
                break;
            }

            uint32_t pFCS = crc32_mpeg2(_packet_buffer, _packet_size, CRC32_MPEG2_INIT);
            if (pFCS != ANT_SWAP_UINT32(_pFCS_buffer))
            {
                uint32_t cp_size = ANT_MIN(_packet_size, sizeof(_last_err_frames_buf));
                memcpy(_last_err_frames_buf, _packet_buffer, cp_size);
                if (cp_size < sizeof(_last_err_frames_buf))
                {
                    memset(&_last_err_frames_buf[cp_size], 0, sizeof(_last_err_frames_buf) - cp_size);
                }

                _last_err_frame_upi = _packet_UPI;
                _last_err_frame_idx++;
                _last_err_frame_size = _packet_size;
                _last_err_frame_calc_crc = pFCS;
                _last_err_frame_crc = ANT_SWAP_UINT32(_pFCS_buffer);

                ELOG_WARN(-GFP_ERR_PackCrcErr, "");
                ELOG_DEBUG("crc error, size: %u, upi: %u", _packet_size, _packet_UPI);
                _CHead_buffer = {0};
                _state        = GFP_WAIT_CORE;
                break;
            }
            FlexQueue* q = _get_queue_by_upi(_packet_UPI);
            if (!q)
            {
                _CHead_buffer = {0};
                ELOG_WARN(-GFP_ERR_PackUpiErr, "");
                ELOG_DEBUG("no queue to upi: %u", _packet_UPI);
                _state = GFP_WAIT_CORE;
                break;
            }
            if (!q->add(_packet_buffer, _packet_size))
            {
                _CHead_buffer = {0};
                ELOG_WARN(-GFP_ERR_QueueFull, "");
                ELOG_DEBUG("queue full to upi: %u", _packet_UPI);
                _state = GFP_WAIT_CORE;
                break;
            }
            ELOG_DEBUG("assembled packet %u bytes, upi: %u", _packet_size, _packet_UPI);

            _CHead_buffer = {0};
            _state        = GFP_WAIT_CORE;
            break;
        }
        default:
            _CHead_buffer = {0};
            ELOG_WARN(-GFP_ERR_InvState, "");
            _state = GFP_WAIT_CORE;
    }

    return GFP_OK;
}

FlexQueue* Gfp::_get_queue_by_upi(uint8_t upi)
{
    for (int i = 0; i < GFP_MAX_CHANNELS; i++)
    {
        if (_gfp_ch_t[i].upi == upi)
        {
            return &_gfp_ch_t[i].q;
        }
    }

    return nullptr;
}

int Gfp::process_bytes(void* data, uint32_t size)
{
    for (int i = 0; i < size; i++)
    {
        uint8_t rc = _process_byte(((uint8_t*)data)[i]);
        if (rc != GFP_OK)
        {
            return rc;
        }
    }

    return size;
}
int Gfp::send_frame(void* buffer, uint32_t lenght, uint8_t upi, const void* data, uint16_t size)
{
    uint16_t payload_len = size + GFP_PHEAD_LEN + GFP_FCS_LEN;
    uint32_t packet_len  = payload_len + GFP_CHEAD_LEN;

    if (payload_len > GFP_MAX_PAYLOAD_LEN)
    {
        return -GFP_ERR_InvInput;
    }
    if (lenght < packet_len)
    {
        return -GFP_ERR_MoreSpace;
    }
    uint16_t pli  = ANT_SWAP_UINT16(payload_len);
    uint16_t cHEC = crc16_ccitt((uint8_t*)&(pli), GFP_cHEC_LEN, CRC16_CCITT_INIT);
    uint8_t  core_header[GFP_CHEAD_LEN];
    core_header[0] = (payload_len >> 8);
    core_header[1] = payload_len & 0xff;
    core_header[2] = (cHEC >> 8);
    core_header[3] = cHEC & 0xff;

    uint8_t  pti_pfi_exi = 0x10;
    uint16_t type        = ANT_SWAP_UINT16(((uint16_t)pti_pfi_exi << 8) | upi);

    uint16_t tHEC = crc16_ccitt((uint8_t*)(&type), GFP_cHEC_LEN, CRC16_CCITT_INIT);
    uint8_t  payload_header[GFP_PHEAD_LEN];
    payload_header[0] = pti_pfi_exi;
    payload_header[1] = upi;
    payload_header[2] = (tHEC >> 8);
    payload_header[3] = tHEC & 0xff;

    uint32_t pFCS = crc32_mpeg2((uint8_t*)data, size, CRC32_MPEG2_INIT);
    uint8_t  fcs[GFP_FCS_LEN];
    fcs[0] = (pFCS & 0xff000000) >> 24;
    fcs[1] = (pFCS & 0x00ff0000) >> 16;
    fcs[2] = (pFCS & 0x0000ff00) >> 8;
    fcs[3] = (pFCS & 0x000000ff);
    // send core header //
    memcpy(buffer, core_header, GFP_CHEAD_LEN);
    memcpy(&((uint8_t*)buffer)[GFP_CHEAD_LEN], payload_header, GFP_PHEAD_LEN);
    memcpy(&((uint8_t*)buffer)[GFP_CHEAD_LEN + GFP_PHEAD_LEN], data, size);
    memcpy(&((uint8_t*)buffer)[GFP_CHEAD_LEN + GFP_PHEAD_LEN + size], fcs, GFP_FCS_LEN);

    return packet_len;
}

int Gfp::add_channel(gfp_cfg_ch_init_t cfg)
{
    if (_gfp_ch_count >= GFP_MAX_CHANNELS)
    {
        return -GFP_ERR_InvInput;
    }

    if (cfg.frame_max_size > _packet_buffer_lenght)  
    {
        return -GFP_ERR_InvInput;
    }

    _gfp_ch_t[_gfp_ch_count].upi                  = cfg.upi;
    _gfp_ch_t[_gfp_ch_count].ch_packet_max_lenght = cfg.frame_max_size;

    _gfp_ch_t[_gfp_ch_count].q.init(cfg.queue_buf, cfg.queue_buf_size);

    _gfp_ch_count++;

    return 0;
}

int Gfp::init(const gfp_cfg_ch_init_t* ch_cfg, uint8_t ch_cfg_count, uint8_t* frame_buf, uint16_t frame_buf_size)
{
    if (!ch_cfg || !ch_cfg_count)
    {
        return -GFP_ERR_InvInput;
    }

    _packet_buffer = frame_buf;
    _packet_buffer_lenght = frame_buf_size;

    for (int i = 0; i < ch_cfg_count; i++)
    {
        add_channel(ch_cfg[i]);
    }

    return GFP_OK;
}

int Gfp::last_err_frame_get(uint8_t *upi, uint32_t *idx, uint8_t *buffer, uint32_t length, uint32_t* crc, uint32_t* calc_crc)
{
    *upi = _last_err_frame_upi;
    *idx = _last_err_frame_idx;
    *crc = _last_err_frame_crc;
    *calc_crc = _last_err_frame_calc_crc;

    uint32_t cp_size = ANT_MIN(sizeof(_last_err_frames_buf), length);
    memcpy(buffer, _last_err_frames_buf, cp_size);

    return _last_err_frame_size;
}

#pragma GCC pop_options