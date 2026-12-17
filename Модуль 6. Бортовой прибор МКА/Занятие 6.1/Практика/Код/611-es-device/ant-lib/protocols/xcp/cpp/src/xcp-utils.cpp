#include "ant-lib/xcp-utils.h"

#include "ant-lib/elog.h"

#include <string.h>

ELOG_NAME("XCP");

xcp_head_t xcp_parse_head(const uint8_t* data)
{
    uint8_t buf[XCP_PACKET_HEAD_SIZE] = {
        data[1], // |-> Endianess flip
        data[0], // |
        data[2],
    };

    xcp_head_t head = {0};
    memcpy(&head, buf, XCP_PACKET_HEAD_SIZE);

    return head;
}

void xcp_fill_head(uint8_t* data, const xcp_head_t* head)
{
    uint8_t buf[XCP_PACKET_HEAD_SIZE] = {0};
    memcpy(buf, head, XCP_PACKET_HEAD_SIZE);

    data[0] = buf[1];
    data[1] = buf[0];
    data[2] = buf[2];
    return;
}

xcp_packs_head_t xcp_parse_packs_head(const uint8_t* data)
{
    uint8_t buf[XCP_PACKET_PACKS_HEAD_SIZE] = {
        data[0],
        data[1],
    };

    xcp_packs_head_t head = {0};
    memcpy(&head, buf, XCP_PACKET_PACKS_HEAD_SIZE);

    return head;
}

xcp_one_pack_head_t xcp_parse_one_pack_head(const uint8_t* data)
{
    uint8_t buf[XCP_PACKET_ONE_PACK_HEAD_SIZE] = {
        data[0],
        data[2], // |-> the size travels most significant byte first
        data[1], // |
    };

    xcp_one_pack_head_t head = {0};
    memcpy(&head, buf, XCP_PACKET_ONE_PACK_HEAD_SIZE);

    return head;
}

void xcp_fill_packs_head(uint8_t* data, const xcp_packs_head_t* head)
{
    uint8_t buf[XCP_PACKET_PACKS_HEAD_SIZE] = {0};
    memcpy(buf, head, XCP_PACKET_PACKS_HEAD_SIZE);

    data[0] = buf[0];
    data[1] = buf[1];
    return;
}

void xcp_fill_one_pack_head(uint8_t* data, const xcp_one_pack_head_t* head)
{
    uint8_t buf[XCP_PACKET_ONE_PACK_HEAD_SIZE] = {0};
    memcpy(buf, head, XCP_PACKET_ONE_PACK_HEAD_SIZE);

    data[0] = buf[0];
    data[1] = buf[2];
    data[2] = buf[1];
    return;
}

uint16_t xcp_make_pload(uint16_t indx, uint8_t hash, uint8_t* buffer, uint16_t length, uint16_t resp_size,
                        xcp_head_type_t resp_type)
{
    if (length < XCP_PACKET_HEAD_SIZE + resp_size)
    {
        ELOG_ERROR(-XCP_ERR_RespPloadLen, "");
        return 0;
    }

    xcp_head_t resp_head = {0};
    resp_head.hash       = hash;
    resp_head.indx       = indx;
    resp_head.err_f      = false;
    resp_head.dir        = XCP_HEAD_DIR_SERVER_TO_CLIENT;
    resp_head.type       = resp_type;

    xcp_fill_head(buffer, &resp_head);
    return resp_size + XCP_PACKET_HEAD_SIZE;
}

uint16_t xcp_make_error(uint16_t indx, uint8_t hash, uint8_t* buffer, uint16_t length, xp_rc_t rc,
                        xcp_head_type_t resp_type, const char* err_text)
{
    if (length < XCP_PACKET_HEAD_SIZE + 1) // +1 - size of XP_RC
    {
        ELOG_ERROR(-XCP_ERR_RespPloadLen, "");
        return 0;
    }

    xcp_head_t resp_head = {0};

    resp_head.hash  = hash;
    resp_head.indx  = indx;
    resp_head.err_f = true;
    resp_head.dir   = XCP_HEAD_DIR_SERVER_TO_CLIENT;
    resp_head.type  = resp_type;

    xcp_fill_head(buffer, &resp_head);
    uint16_t resp_size = XCP_PACKET_HEAD_SIZE;

    buffer[resp_size++] = (uint8_t)rc;

    if (err_text)
    {
        uint16_t error_copy_size = strnlen(err_text, length - resp_size); // Can be zero

        memcpy(&buffer[resp_size], err_text, error_copy_size);
        resp_size += error_copy_size;
    }

    return resp_size;
}
