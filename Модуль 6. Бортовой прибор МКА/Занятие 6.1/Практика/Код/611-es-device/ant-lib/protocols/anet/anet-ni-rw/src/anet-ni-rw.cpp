#include "ant-lib/anet-ni-rw.h"

#include "ant-lib/elog.h"

ELOG_NAME("ANRW");

//=============================================================================
//      PUBLIC FUNCTIONS
//=============================================================================

int AnetNiRw::init(IRw* rw, uint16_t mtu)
{
    if (!rw)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_InvInput, "null rw");
        return -ANET_NI_RW_ERR_InvInput;
    }

    _rw        = rw;
    _mtu       = mtu;
    _init_done = true;

    return ANET_NI_RW_OK;
}

int AnetNiRw::write(const uint8_t* data, uint16_t size, uint16_t next_hop)
{
    // Point-to-point link: the only neighbour is the next hop
    (void)next_hop;

    if (!_init_done)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_NotInited, "");
        return -ANET_NI_RW_ERR_NotInited;
    }

    if (!data)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_InvInput, "null data");
        return -ANET_NI_RW_ERR_InvInput;
    }

    if (_mtu && size > _mtu)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_TooBig, "%u", size);
        return -ANET_NI_RW_ERR_TooBig;
    }

    int rc = _rw->write(data, size);
    if (rc < 0)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_Rw, "%d", rc);
        return -ANET_NI_RW_ERR_Rw;
    }

    return size;
}

int AnetNiRw::read(uint8_t* buffer, uint16_t length)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_NotInited, "");
        return -ANET_NI_RW_ERR_NotInited;
    }

    if (!buffer)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_InvInput, "null buffer");
        return -ANET_NI_RW_ERR_InvInput;
    }

    int rc = _rw->read(buffer, length);
    if (rc < 0)
    {
        ELOG_ERROR(-ANET_NI_RW_ERR_Rw, "%d", rc);
        return -ANET_NI_RW_ERR_Rw;
    }

    return rc;
}

uint16_t AnetNiRw::mtu()
{
    return _mtu ? _mtu : (uint16_t)0xFFFF;
}
