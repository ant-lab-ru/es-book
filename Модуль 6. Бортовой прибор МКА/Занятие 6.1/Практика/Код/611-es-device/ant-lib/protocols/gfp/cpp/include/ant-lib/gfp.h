#pragma once

#include "stdint.h"
#include "ant-lib/queue-flex.h"

#ifndef GFP_MAX_CHANNELS
#define GFP_MAX_CHANNELS 20
#endif

const uint8_t  GFP_CHEAD_LEN       = 4;
const uint8_t  GFP_PLI_LEN         = 2;
const uint8_t  GFP_cHEC_LEN        = 2;
const uint8_t  GFP_PHEAD_LEN       = 4;
const uint8_t  GFP_TYPE_LEN        = 2;
const uint8_t  GFP_tHEC_LEN        = 2;
const uint8_t  GFP_FCS_LEN         = 4;
const uint16_t GFP_MAX_PAYLOAD_LEN = 65535;

enum : int16_t
{
    GFP_OK = 0,

    GFP_ERR_InvInput      = 1,
    GFP_ERR_NotInited     = 2,
    GFP_ERR_Unknown       = 3,
    GFP_ERR_Unsupported   = 4,
    GFP_ERR_MoreSpace     = 5,
    GFP_ERR_PackSizeOvf   = 6,
    GFP_ERR_PackSizeInv   = 7,
    GFP_ERR_PackCrcErr    = 8,
    GFP_ERR_QueueFull     = 9,
    GFP_ERR_InvState      = 10,
    GFP_ERR_ExpSizeOvf    = 11,
    GFP_ERR_tHECCheckFail = 12,
    GFP_ERR_PackUpiErr    = 13,
};

typedef enum : uint8_t
{
    GFP_WAIT_CORE    = 0,
    GFP_WAIT_PAYLOAD = 1,
    GFP_RECEIVE_DATA = 2,
    GFP_RECEIVE_FCS  = 4,
} gfp_state_t;

typedef struct
{
    bool      inited;
    uint8_t   upi;
    uint16_t  ch_packet_max_lenght;
    FlexQueue q;
} gfp_cfg_ch_t;

typedef struct
{
    uint8_t  upi;
    uint32_t frame_max_size;
    uint8_t* queue_buf;
    uint32_t queue_buf_size;
} gfp_cfg_ch_init_t;

typedef struct
{
    uint16_t PLI;  // PLI - Payload length indicator
    uint16_t cHEC; // cHEC - Core header error check
} gfp_core_header_t;

#pragma pack(push, 1)
typedef struct
{
    uint8_t  EXI : 4;
    uint8_t  PFI : 1;
    uint8_t  PTI : 3;
    uint8_t  UPI;
    uint16_t tHEC; // tHEC - Type header error check
} gfp_payload_header_t;
#pragma pack(pop)

typedef struct
{
    uint16_t size;
    uint8_t  data[];
} gfp_packet_t;

typedef union
{
    gfp_core_header_t head;
    uint32_t          word;
} gfp_cheader_t;

typedef union
{
    gfp_payload_header_t head;
    uint32_t             word;
} gfp_pheader_t;

class Gfp
{
public:
    Gfp() {};

    /**
     * @brief
     *
     * @param ch_cfg
     * @param ch_cfg_count
     * @param buffer
     * @param buffer_lenght
     * @return int
     */
    int init(const gfp_cfg_ch_init_t* ch_cfg, uint8_t ch_cfg_count, uint8_t* frame_buf, uint16_t frame_buf_size);

    int add_channel(gfp_cfg_ch_init_t cfg);

    int process_bytes(void* data, uint32_t size);

    int recv_frame(uint8_t upi, void* buffer, uint16_t lenght);

    int send_frame(void* buffer, uint32_t lenght, uint8_t upi, const void* data, uint16_t size);

    int last_err_frame_get(uint8_t *upi, uint32_t *idx, uint8_t *buffer, uint32_t length, uint32_t* crc, uint32_t* calc_crc);

private:
    int        _process_byte(uint8_t byte);
    FlexQueue* _get_queue_by_upi(uint8_t upi);

    uint8_t _gfp_ch_count = 0;
    gfp_cfg_ch_t _gfp_ch_t[GFP_MAX_CHANNELS];

    // Packet assembling
    gfp_state_t _state           = GFP_WAIT_CORE;
    uint8_t     _PHead_counter   = 0;
    uint8_t     _pFCS_counter    = 0;
    uint8_t     _packet_UPI      = 0;
    uint16_t    _packet_exp_size = 0;

    // Packet assembling buffers
    uint16_t      _packet_size          = 0;
    uint8_t*      _packet_buffer        = nullptr;
    uint16_t      _packet_buffer_lenght = 0;
    gfp_cheader_t _CHead_buffer {0};
    gfp_pheader_t _PHead_buffer {0};
    uint32_t      _pFCS_buffer = 0;
    
    // err stat
    uint8_t _last_err_frame_upi = 0;
    uint32_t _last_err_frame_idx = 0;
    uint32_t _last_err_frame_crc = 0;
    uint32_t _last_err_frame_calc_crc = 0;
    uint16_t _last_err_frame_size = 0;
    uint8_t _last_err_frames_buf[1536] = {0};
};
