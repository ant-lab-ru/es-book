#pragma once

#include <stdint.h>

#include "ant-lib/spec.h"

/*
 * ============================================================================
 *   DISCOVERY
 * ============================================================================
 * 
 * DISCOVERY REQUEST (4 bytes)
 * .-----------------------------------.
 * |  0x44  |  0x45  |  0x53  |  0x01  |
 * |--------|--------|--------|--------|
 * |  'D'   |  'E'   |  'S'   | D REQ  |
 * |--------|--------|--------|--------|
 * | 1 byte | 1 byte | 1 byte | 1 byte |
 * `-----------------------------------`
 *
 * DISCOVERY RESPONSE.
 * Device name can be nullterminated or no. End of name can be determined by packet end
 * .----------------------.
 * |  0x02  |    ASCII    |
 * |--------|-------------|
 * | B RESP | DEVICE NAME |
 * |--------|-------------|
 * | 1 byte |   N bytes   |
 * `----------------------`
 *
 * 
 * ============================================================================
 *   SERVICES 
 * ============================================================================
 * 
 * SERVICES REQUEST (4 bytes)
 * .-----------------------------------.
 * |  0x44  |  0x45  |  0x53  |  0x03  |
 * |--------|--------|--------|--------|
 * |  'D'   |  'E'   |  'S'   | S REQ  |
 * |--------|--------|--------|--------|
 * | 1 byte | 1 byte | 1 byte | 1 byte |
 * `-----------------------------------`
 *
 * SERVICES RESPONSE (2 + sum of the N service info structures). The first service is always the des
 * service itself: it registers itself at init(), before anything else can be added. The service info
 * head is the same in all versions of DES, so a client reads the version of DES from the first one
 * and parses the rest by it
 * .--------------------------------------------------------.
 * |  0x04  |   N (UINT8)    |  SERVICE INFO STRUCTURE x N  |
 * |--------|----------------|------------------------------|
 * | S RESP | SERVICES COUNT |         SERVICE INFO         |
 * |--------|----------------|------------------------------|
 * | 1 byte |     1 byte     |       variable length        |
 * `--------------------------------------------------------`
 *
 * SERVICE INFO STRUCTURE ( M = (9 + 9 x K) bytes)
 * .-------------------------------------------------------------------------------------------------------------------.
 * |    UINT8    |    ASCII     |   UINT8    |   UINT8    |   UINT8    |     K (UINT8)   | PROTOCOL INFO STRUCTURE x K |
 * |-------------|--------------|------------|------------|------------|-----------------|-----------------------------|
 * | SERVICE IDX | SERVICE NAME | VRSN MAJOR | VRSN MINOR | VRSN PATCH | PROTOCOLS COUNT |        PROTOCOL INFO        |
 * |-------------|--------------|------------|------------|------------|-----------------|-----------------------------|
 * |   1 byte    |   4 bytes    |   1 byte   |   1 byte   |   1 byte   |      1 byte     |         9 x K bytes         |
 * `-------------------------------------------------------------------------------------------------------------------`
 *
 * PROTOCOL INFO STRUCTURE (9 bytes)
 * .-------------------------------------------------------------------------.
 * |     ASCII     |  UINT8   |   UINT8   |     UINT8     |      UINT16      |
 * |---------------|----------|-----------|---------------|------------------|
 * | PROTOCOL NAME |  FAMILY  | SOCK TYPE | SOCK PROTOCOL |  PROTOCOL PORT   |
 * |---------------|----------|-----------|---------------|------------------|
 * |    4 bytes    |  1 byte  |  1 byte   |    1 byte     |     2 bytes      |
 * `-------------------------------------------------------------------------`
 *
 * FAMILY, SOCK TYPE and SOCK PROTOCOL are sock_family_t, sock_type_t and sock_protocol_t of the
 * socket (mif-sock.h), as the socket tells them: what a client opens to reach it. PROTOCOL PORT is
 * the port of the socket, get_addr().port
 *
 * 
 * ============================================================================
 *   PROTOCOLS
 * ============================================================================
 * 
 * PROTOCOLS REQUEST (8 bytes)
 * .--------------------------------------------------.
 * |  0x44  |  0x45  |  0x53  |  0x05  |    ASCII     |
 * |--------|--------|--------|--------|--------------|
 * |  'D'   |  'E'   |  'S'   | P REQ  | SERVICE NAME |
 * |--------|--------|--------|--------|--------------|
 * | 1 byte | 1 byte | 1 byte | 1 byte |   4 bytes    |
 * `--------------------------------------------------`
 *
 * PROTOCOLS RESPONSE (7 + sum of the K protocol description structures). An unknown service
 * is answered with K of 0
 * .--------------------------------------------------------------------------------------------------.
 * |  0x06  |   BOOL   |  BOOL   |  0x00  |    ASCII     |   K (UINT8)     | PROTOCOL DESC STRUCT x K |
 * |--------|----------|---------|--------|--------------|-----------------|--------------------------|
 * | P RESP | ERR FLAG | CROPPED | RESERV | SERVICE NAME | PROTOCOLS COUNT |      PROTOCOL DESC       |
 * |--------|----------|---------|--------|--------------|-----------------|--------------------------|
 * | 1 byte |  1 bit   |  1 bit  | 6 bits |   4 bytes    |     1 byte      |     variable length      |
 * `--------------------------------------------------------------------------------------------------`
 *
 * PROTOCOL DESC STRUCTURE (13 + TDESC LEN bytes). FAMILY, SOCK TYPE, SOCK PROTOCOL and PROTOCOL PORT are
 * the same as in the protocol info structure
 * .-----------------------------------------------------------------------------------------------------------------.
 * |  ASCII   | UINT8 | UINT8 | UINT8 | UINT8  |   UINT8   |     UINT8     |  UINT16  |   UINT8   |      BYTES       |
 * |----------|-------|-------|-------|--------|-----------|---------------|----------|-----------|------------------|
 * | PROTOCOL | VRSN  | VRSN  | VRSN  | FAMILY | SOCK TYPE | SOCK PROTOCOL | PROTOCOL | TDESC LEN | TRANSPORT DESC   |
 * |   NAME   | MAJOR | MINOR | PATCH |        |           |               |   PORT   |           |                  |
 * |----------|-------|-------|-------|--------|-----------|---------------|----------|-----------|------------------|
 * | 4 bytes  |   1   |   1   |   1   |   1    |     1     |       1       | 2 bytes  |     1     | TDESC LEN bytes  |
 * `-----------------------------------------------------------------------------------------------------------------`
 *
 * TDESC LEN of 0 means protocol transport has no description and the client works by the port alone.
 *
 * All multibyte fields of the responses are big-endian.
 */

constexpr uint8_t  DES_SERVICES_MAX        = 16;
constexpr uint16_t DES_RD_BUF_SIZE         = 16;
constexpr uint16_t DES_WR_BUF_SIZE         = 512;
constexpr uint8_t  DES_DEVICE_NAME_MAX_LEN = 32;

// Types of the requests and the responses, see the packet description above
typedef enum : uint8_t
{
    DES_REQ_DISCOVERY  = 0x01,
    DES_RESP_DISCOVERY = 0x02,
    DES_REQ_SERVICES   = 0x03,
    DES_RESP_SERVICES  = 0x04,
    DES_REQ_PROTOCOLS  = 0x05,
    DES_RESP_PROTOCOLS = 0x06,
} des_msg_type_t;

constexpr uint8_t DES_REQ_HEAD_SIZE      = 4;
constexpr uint8_t DES_REQ_DISCOVERY_SIZE = 4;
constexpr uint8_t DES_REQ_SERVICES_SIZE  = 4;
constexpr uint8_t DES_REQ_PROTOCOLS_SIZE = 8;

constexpr uint8_t DES_HEAD_MAGIC[3] = {0x44, 0x45, 0x53}; // 'D' 'E' 'S'

// An a priori limit on the size of a transport description block: the des service does not
// know the transports and cannot derive it from any of their formats. A block that does not
// fit is rejected at registration
constexpr uint8_t DES_TDESC_MAX_LEN = 67;

#pragma pack(push, 1)
typedef struct
{
    uint8_t        magic[3];
    des_msg_type_t msg_type;
} des_req_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    des_msg_type_t msg_type;
} des_dresp_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    des_msg_type_t msg_type;
    uint8_t        services_count;
} des_sresp_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    uint8_t idx;
    char    name[ANT_NAME_LEN];
    uint8_t vrsn_major;
    uint8_t vrsn_minor;
    uint8_t vrsn_patch;
    uint8_t protocols_count;
} des_sresp_service_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    char     name[ANT_NAME_LEN];
    uint8_t  family;
    uint8_t  type;
    uint8_t  protocol;
    uint16_t port;
} des_sresp_protocol_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    des_msg_type_t msg_type;
    uint8_t        flags;
    char           service_name[ANT_NAME_LEN];
    uint8_t        protocols_count;
} des_presp_head_t;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct
{
    char     name[ANT_NAME_LEN];
    uint8_t  vrsn_major;
    uint8_t  vrsn_minor;
    uint8_t  vrsn_patch;
    uint8_t  family;
    uint8_t  type;
    uint8_t  protocol;
    uint16_t port;
    uint8_t  tdesc_len;
} des_presp_protocol_head_t;
#pragma pack(pop)

constexpr uint8_t DES_PRESP_HEAD_FLAG_NO_SERVICE = 1 << 0;
constexpr uint8_t DES_PRESP_HEAD_FLAG_CROPPED    = 1 << 1;

static_assert(sizeof(des_req_head_t) == DES_REQ_HEAD_SIZE, "Invalid des_req_head_t size");
static_assert(sizeof(des_sresp_head_t) == 2, "Invalid des_sresp_head_t size");
static_assert(sizeof(des_sresp_service_head_t) == 9, "Invalid des_sresp_service_head_t size");
static_assert(sizeof(des_sresp_protocol_t) == 9, "Invalid des_sresp_protocol_t size");
static_assert(sizeof(des_presp_head_t) == 7, "Invalid des_presp_head_t size");
static_assert(sizeof(des_presp_protocol_head_t) == 13, "Invalid des_presp_protocol_head_t size");
