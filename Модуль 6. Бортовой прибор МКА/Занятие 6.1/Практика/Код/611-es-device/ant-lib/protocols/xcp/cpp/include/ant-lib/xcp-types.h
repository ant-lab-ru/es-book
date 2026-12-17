#pragma once

#include "ant-lib/mif-sock.h"
#include "stdint.h"
#include "ant-lib/dpi-rc.h"

enum
{
    XCP_OK = 0,

    XCP_ERR_InvInput    = 1,
    XCP_ERR_NotInited   = 2,
    XCP_ERR_Unknown     = 3,
    XCP_ERR_Unsupported = 4,

    XCP_ERR_SockBind = 5,
    XCP_ERR_SockRecv = 6,
    XCP_ERR_SockSend = 7,

    XCP_ERR_InvPackSize    = 8,
    XCP_ERR_InvType        = 9,
    XCP_ERR_InvRespLen     = 10,
    XCP_ERR_InvVrsn        = 11,
    XCP_ERR_InvDirf        = 12,
    XCP_ERR_InvErrf        = 13,
    XCP_ERR_InvPackDir     = 14,
    XCP_ERR_InvPackErrFlag = 15,
    XCP_ERR_InvSystemHash  = 16,
    XCP_ERR_InvSystemIndx  = 17,
    XCP_ERR_InvSystemLen   = 18,
    XCP_ERR_InvSystemSize  = 19,
    XCP_ERR_InvSystemArgs  = 20,

    XCP_ERR_InvActPtype   = 23,
    XCP_ERR_InvNode       = 24,
    XCP_ERR_InvHash       = 25,
    XCP_ERR_InvActionIndx = 26,
    XCP_ERR_InvParamIndx  = 27,
    XCP_ERR_InvSize       = 28,
    XCP_ERR_InvLen        = 29,
    XCP_ERR_InvExecPtr    = 30,
    XCP_ERR_InvExecUrc    = 31,
    XCP_ERR_InvMonRespLen = 32,
    XCP_ERR_RespPloadLen  = 33,
    XCP_ERR_RespErrorLen  = 34,
    XCP_ERR_InvAttr       = 35,
    XCP_ERR_InvGetPtr     = 36,
    XCP_ERR_InvSetPtr     = 37,
    XCP_ERR_InvMemPtr     = 38,
    XCP_ERR_InvGetUrc     = 39,
    XCP_ERR_InvSetUrc     = 40,
    XCP_ERR_InvPmode      = 41,
    XCP_ERR_NodesOvf      = 42,

    XCP_ERR_TmChainInvalidChainErr       = 43,
    XCP_ERR_TmChainInvalidChainIndxErr   = 44,
    XCP_ERR_TmChainParamGetFatalErr      = 45,
    XCP_ERR_TmChainGetParamByNameErr     = 46,
    XCP_ERR_TmTableItemCreateErr         = 47,
    XCP_ERR_TmTableCreateErrTooLongChain = 48,
    XCP_ERR_TmGenerateFail               = 49,
    XCP_ERR_TmSockSendFail               = 50,
    XCP_ERR_TmChainSizeLenErr            = 51,

    XCP_ERR_ClientInitNullPtr         = 52,
    XCP_ERR_ClientNotInited           = 53,
    XCP_ERR_ClientAddDevNulMapOrCache = 54,
    XCP_ERR_ClientAddDevOvefrlow      = 55,
    XCP_ERR_ClientGetNoData           = 56,
    XCP_ERR_ClientReqPending          = 57,
    XCP_ERR_ClientReqBusy             = 58,
    XCP_ERR_ClientReqTimeout          = 59,
    XCP_ERR_ClientRespError           = 60, // the device tried and did not manage
    XCP_ERR_ClientRespMismatch        = 61, // the device does not agree this is the same declaration

    XCP_ERR_ImplNotAssigned = 62, // a table row stands on an implementation the project never handed over
};

// clang-format off
/*
 *
 * ======================================================
 *  BASE
 * ======================================================
 * 
 * XCP base packet
 * .------------------------------------------------------------------.
 * |                Head  (xcp_head_t)                  |             |
 * .------------------------------------------------------------------.
 * |         byte 0                   | byte 1 | byte 2 |    bytes    |
 * |-------------------------------------------|--------|-------------|
 * | 1 bit  |  3 bits   |  1 bit  |  11 bits   | 8 bits |    N bits   |
 * |  DIR   |   TYPE    |  ERR F  |   INDX     |  HASH  | PLOAD/ERROR |
 * |--------|-----------|---------|------------|--------|-------------|
 * | 0      | 0 rsrvd   | 0       |            |        |             |
 * | to     | 1 sys cmd | payload |            |        |             |
 * | server | 2 pget    |         |            |        |             |
 * |        | 3 pset    | 1       |            |        |             |
 * | 1      | 4 pctrl   | error   |            |        |             |
 * | from   | 5 ptelem  |         |            |        |             |
 * | server | 6 exec    |         |            |        |             |
 * |        | 7 packs   |         |            |        |             |
 * `------------------------------------------------------------------`
 *
 * 
 * 
 * ======================================================
 *  PACKS
 * ======================================================
 * 
 * One pack structure
 * .-----------------------------------------------------------------------------------------------------.
 * |   One pack head  (xcp_one_pack_head_t)   |                       XCP base packet                    |
 * |------------------------------------------|----------------------------------------------------------|
 * |  byte 0  |     byte 1    |     byte 2    |            byte 3        | byte 4 | byte 5 |    bytes    |
 * |----------|---------------|---------------|-----------------------------------|--------|-------------|
 * |  8 bits  |     8 bits    |     8 bits    | 1 bit | 3 bits | 1 bit | 11 bits  | 8 bits |    N bits   |
 * | pack idx | pack size MSB | pack size LSB |  DIR  |  TYPE  | ERR F |  INDX    |  HASH  | PLOAD/ERROR |
 * `-----------------------------------------------------------------------------------------------------`
 * 
 * Pack conc structure
 * .-----------------------------------------------------------------------------------.
 * |          Packs head  (xcp_packs_head_t)             |            Packs            |
 * |-----------------------------------------------------------------------------------.
 * |                  byte 0               |    byte 1   |  bytes  |  bytes  |  bytes  |
 * |---------------------------------------|-------------|---------|---------|---------|
 * | 1 bit |  3 bits  |  1 bit  |  3 bits  |   8 bits    |  M bits |  K bits |  L bits |
 * |  DIR  |   TYPE   |  ERR F  | reserved | packs count |  Pack 0 |  Pack 1 |  Pack 2 |
 * |       |  7 packs |         |          |             |         |         |         |
 * `-----------------------------------------------------------------------------------`
 *
 * 
 * 
 * ======================================================
 *  CONTROL
 * ======================================================
 * 
 * Control packet to server
 * .-----------------------------------------------------------------------------.
 * |                Head  (xcp_head_t)                  |             |          |
 * .-----------------------------------------------------------------------------.
 * |         byte 0                   | byte 1 | byte 2 |   byte 3    |          |
 * |-------------------------------------------|--------|------------------------|
 * | 1 bit  |  3 bits   |  1 bit  |  11 bits   | 8 bits |    8 bits   |          |
 * |  DIR   |   TYPE    |  ERR F  |   INDX     |  HASH  |  CTRL TYPE  |          |
 * |--------|-----------|---------|------------|--------|------------------------|
 * | = 0    | = 4 pctrl | = 0     | PARAM      | PARAM  |             |          |
 * |        |           |         | INDX       | HASH   |             |          |
 * |        |           |         |            |        |             |          |
 * |        |           |         |            |        |             |          |
 * `-----------------------------------------------------------------------------`
 * 
 * 
 * 
 * 
 */
// clang-format on

typedef enum : uint8_t
{
    XCP_HEAD_TYPE_RSRVD  = 0,
    XCP_HEAD_TYPE_SYSTEM = 1,
    XCP_HEAD_TYPE_PGET   = 2,
    XCP_HEAD_TYPE_PSET   = 3,
    XCP_HEAD_TYPE_PCTRL  = 4,
    XCP_HEAD_TYPE_PTELEM = 5,
    XCP_HEAD_TYPE_EXEC   = 6,
    XCP_HEAD_TYPE_PACKS  = 7,
} xcp_head_type_t;

typedef enum : uint16_t
{
    XCP_SYSTEM_INDX_ECHO      = 1,
    XCP_SYSTEM_INDX_DESC_INFO = 10,
    XCP_SYSTEM_INDX_DESC_READ = 11,
} xcp_system_indx_t;

typedef enum : uint8_t
{
    XCP_HEAD_DIR_CLIENT_TO_SERVER = 0,
    XCP_HEAD_DIR_SERVER_TO_CLIENT = 1,
} xcp_head_dir_t;

typedef enum : uint8_t
{
    XCP_PCTRL_TYPE_SAVE   = 10,
    XCP_PCTRL_TYPE_DELETE = 11,

    XCP_PCTRL_TYPE_TELEM_CREATE = 20,
    XCP_PCTRL_TYPE_TELEM_DELETE = 21,
    XCP_PCTRL_TYPE_TELEM_PAUSE  = 22,
    XCP_PCTRL_TYPE_TELEM_RUN    = 23,
    XCP_PCTRL_TYPE_TELEM_CONFIG = 24,
} xcp_pctrl_type_t;

constexpr uint8_t XCP_SYSTEM_HASH = 0x55;

#pragma pack(push, 1)
typedef struct
{
    uint32_t desc_size;
    uint32_t desc_crc32;
} xcp_system_desc_info_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    uint32_t chunk_offset;
    uint16_t chunk_size;
} xcp_system_desc_read_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    uint16_t indx : 11; // param or action index
    uint16_t err_f : 1; // error flag
    uint16_t type : 3;  // type
    uint16_t dir : 1;   // direction
    uint8_t  hash;      // node hash
} xcp_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    uint8_t  pack_indx;
    uint16_t size;
} xcp_one_pack_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    uint8_t : 3;       // reserved
    uint8_t err_f : 1; // error flag
    uint8_t type : 3;  // type
    uint8_t dir : 1;   // direction
    uint8_t cnt;
} xcp_packs_head_t;
#pragma pack(pop)

#ifndef XCP_PACKET_MAX_SIZE
#define XCP_PACKET_MAX_SIZE 2048
#endif

#ifndef XCP_MONITORS_MAX
#define XCP_MONITORS_MAX 10
#endif

#define XCP_PACKET_HEAD_SIZE          3
#define XCP_PACKET_ONE_PACK_HEAD_SIZE 3
#define XCP_PACKET_PACKS_HEAD_SIZE    2

#define XCP_PACKET_DATA_MAX_SIZE (XCP_PACKET_MAX_SIZE - XCP_PACKET_HEAD_SIZE)

static_assert(sizeof(xcp_head_t) == XCP_PACKET_HEAD_SIZE, "Invalid xcp_head_t size");
static_assert(sizeof(xcp_packs_head_t) == XCP_PACKET_PACKS_HEAD_SIZE, "Invalid xcp_packs_head_t size");
static_assert(sizeof(xcp_one_pack_head_t) == XCP_PACKET_ONE_PACK_HEAD_SIZE, "Invalid xcp_one_pack_head_t size");

/* How many implementations one device may be made of: its own logic, and one
 * per description it included. Overflowing this is an error of the build, not
 * of the flight: the generated code says so with a static_assert. */
#ifndef XCP_DEVICE_IMPL_MAX
#define XCP_DEVICE_IMPL_MAX 16
#endif

struct xcp_device_t;

/* A node is reached through a plain function: the tables are one type, and the
 * devices behind them are not — a composed device answers for several
 * interfaces at once, and no pointer to member could name them all. Casting
 * back is written out where it can be read, in the generated trampoline.
 *
 * They answer in the codes of the device interface, DPI_OK or a negated
 * DPI_ERR_. What the code was belongs to the log of the layer that made it: on
 * the wire there is room for one byte of xp_rc_t and no more. */
typedef int (*xcpp_get_t)(const xcp_device_t*, void*);
typedef int (*xcpp_set_t)(const xcp_device_t*, const void*);
typedef int (*xcpa_exec_t)(const xcp_device_t*, const void*, void*);

struct xcpa_item_t
{
    const char* name;
    xcpa_exec_t exec;
    uint16_t    size;
    uint16_t    len;
    uint8_t     hash;
    uint8_t     res1;
    uint8_t     res2;
    uint8_t     res3;
}; // 16 bytes

enum xcpp_attr_t : uint8_t
{
    XCPP_ATTR_RO  = 0,
    XCPP_ATTR_WO  = 1,
    XCPP_ATTR_RW  = 2,
    XCPP_ATTR_RWS = 3,
};

struct xcpp_item_t
{
    const char* name;
    xcpp_get_t  get;
    xcpp_set_t  set;
    uint16_t    size;
    xcpp_attr_t attr;
    uint8_t     hash;
};

struct xcp_api_t
{
    uint16_t cntp;
    uint16_t cnta;

    const xcpp_item_t* xcpp;
    const xcpa_item_t* xcpa;

    const uint8_t* description;
    uint32_t       description_size;
};

/* What a device turns towards the server: its tables, and one pointer per
 * implementation standing behind them.
 *
 * It is held by value, and that is the whole point: a generated function builds
 * one and returns it, the server keeps the copy, and there is no object anybody
 * has to declare, own, or keep alive. The pointers inside are to things that
 * outlive the server anyway — the logic of the device, and whatever it was
 * assembled from.
 *
 * Which implementation lies under which index is decided by the generator that
 * wrote both this array and the trampolines that read it. Nothing outside the
 * generated file ever needs to know. */
struct xcp_device_t
{
    const xcp_api_t* api;
    void*            impl[XCP_DEVICE_IMPL_MAX];
};

enum xp_rc_t : uint8_t
{
    XCP_RC_OK                             = 0,
    XCP_RC_SYSTEM_CMD_INVALID_HASH        = 1,
    XCP_RC_SYSTEM_CMD_INVALID_INDEX       = 2,
    XCP_RC_SYSTEM_CMD_BUFFER_TOO_SMALL    = 3,
    XCP_RC_SYSTEM_CMD_INVALID_ARGS_SIZE   = 4,
    XCP_RC_SYSTEM_CMD_INVALID_ARGS_VALUES = 5,

    XCP_RC_PARAM_INVALID_INDEX                      = 100,
    XCP_RC_PARAM_INVALID_HASH                       = 101,
    XCP_RC_PARAM_INVALID_HEAD_TYPE                  = 102,
    XCP_RC_PARAM_GET_NOT_PERMITTED                  = 103,
    XCP_RC_PARAM_GET_INVALID_ARGS_SIZE              = 104,
    XCP_RC_PARAM_GET_BUFFER_TOO_SMALL               = 105,
    XCP_RC_PARAM_GET_USER_CALLBACK_RETURNED_ERROR   = 106,
    XCP_RC_PARAM_GET_USER_CALLBACK_NOT_ASSIGNED     = 107,
    XCP_RC_PARAM_SET_NOT_PERMITTED                  = 108,
    XCP_RC_PARAM_SET_INVALID_ARGS_SIZE              = 109,
    XCP_RC_PARAM_SET_USER_CALLBACK_RETURNED_ERROR   = 110,
    XCP_RC_PARAM_SET_USER_CALLBACK_NOT_ASSIGNED     = 111,
    XCP_RC_PARAM_SAVE_NOT_PERMITTED                 = 112,
    XCP_RC_PARAM_SAVE_INVALID_ARGS_SIZE             = 113,
    XCP_RC_PARAM_SAVE_READ_CACHE_ERROR              = 114,
    XCP_RC_PARAM_TELEM_NOT_PERMITTED                = 115,
    XCP_RC_PARAM_TELEM_BUFFER_TOO_SMALL             = 116,
    XCP_RC_PARAM_TELEM_USER_CALLBACK_RETURNED_ERROR = 117,
    XCP_RC_PARAM_TELEM_USER_CALLBACK_NOT_ASSIGNED   = 118,

    /* The row is answered for by an implementation the device was never given:
     * the declaration is here, the object behind it is not. One code for get,
     * set, telemetry and exec alike — which of them it was is in the head of
     * the response, and repeating it in the code would say nothing new. */
    XCP_RC_IMPL_NOT_ASSIGNED                        = 119,

    XCP_RC_ACTION_EXEC_INVALID_INDEX                = 200,
    XCP_RC_ACTION_EXEC_INVALID_HASH                 = 201,
    XCP_RC_ACTION_EXEC_INVALID_ARGS_SIZE            = 202,
    XCP_RC_ACTION_EXEC_BUFFER_TOO_SMALL             = 203,
    XCP_RC_ACTION_EXEC_USER_CALLBACK_NOT_ASSIGNED   = 204,
    XCP_RC_ACTION_EXEC_USER_CALLBACK_RETURNED_ERROR = 205,

    XCP_RC_UNKNOWN = 255,
};

struct xcpp_key_t
{
    uint16_t indx;
    uint8_t  hash;
};
