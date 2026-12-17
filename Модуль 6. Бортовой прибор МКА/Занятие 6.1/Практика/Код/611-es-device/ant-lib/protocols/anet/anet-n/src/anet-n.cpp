#include "ant-lib/anet-n.h"

#include "ant-lib/elog.h"

#include <string.h>

ELOG_NAME("ANET");

// Subnet mask of a prefix length 0..16
static uint16_t prefix_mask(uint8_t prefix_len)
{
    return (uint16_t)(0xFFFF0000u >> prefix_len);
}

// Header fields to the network header as it is in a packet (section 4.2)
static void hdr_pack(const anet_hdr_t* h, uint8_t* p)
{
    anet_hdr_wire_t* w = (anet_hdr_wire_t*)p;

    w->ver    = h->ver;
    w->prio   = h->prio;
    w->mode   = h->mode;
    w->type   = h->type;
    w->n      = h->n;
    w->ttl    = h->ttl;
    w->dst[0] = (uint8_t)(h->dst >> 8);
    w->dst[1] = (uint8_t)h->dst;
    w->src[0] = (uint8_t)(h->src >> 8);
    w->src[1] = (uint8_t)h->src;
}

// Network header as it is in a packet to header fields (section 4.2)
static void hdr_unpack(const uint8_t* p, anet_hdr_t* h)
{
    const anet_hdr_wire_t* w = (const anet_hdr_wire_t*)p;

    h->ver  = w->ver;
    h->prio = w->prio;
    h->mode = (anet_mode_t)w->mode;
    h->type = (anet_type_t)w->type;
    h->n    = w->n;
    h->ttl  = w->ttl;
    h->dst  = (uint16_t)((w->dst[0] << 8) | w->dst[1]);
    h->src  = (uint16_t)((w->src[0] << 8) | w->src[1]);
}

//=============================================================================
//      PUBLIC FUNCTIONS
//=============================================================================

int AnetN::init(const anet_n_cfg_t* cfg)
{
    if (!cfg)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "null cfg");
        return -ANET_N_ERR_InvInput;
    }

    // A packet is the header and at least one octet of data
    if (!cfg->rx_buf || cfg->rx_buf_size <= ANET_HDR_SIZE || !cfg->tx_buf || cfg->tx_buf_size <= ANET_HDR_SIZE)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "buf %u %u", cfg->rx_buf_size, cfg->tx_buf_size);
        return -ANET_N_ERR_InvInput;
    }

    if (cfg->prio_default > 3)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "prio %u", cfg->prio_default);
        return -ANET_N_ERR_InvInput;
    }

    _cfg       = *cfg;
    _ni_cnt    = 0;
    _route_cnt = 0;
    memset(_proto, 0, sizeof(_proto));
    memset(_topic_sub, 0, sizeof(_topic_sub));
    _c.init(this);
    _proto[ANET_TYPE_C] = &_c;
    _init_done          = true;

    return ANET_N_OK;
}

int AnetN::add_ni(const char* name, IAnetNi* ni, uint16_t addr, uint8_t prefix_len)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (!name || !name[0] || strnlen(name, ANET_N_NAME_MAX) == ANET_N_NAME_MAX || !ni)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "name or ni");
        return -ANET_N_ERR_InvInput;
    }

    // Unspecified and "all nodes of the link" are not interface addresses (decision 20)
    if (prefix_len < 1 || prefix_len > ANET_ADDR_BITS || addr == ANET_ADDR_ANY || addr == ANET_ADDR_BCAST)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "%s %04X/%u", name, addr, prefix_len);
        return -ANET_N_ERR_InvInput;
    }

    if (_ni_cnt == ANET_N_NI_MAX)
    {
        ELOG_ERROR(-ANET_N_ERR_Full, "%s", name);
        return -ANET_N_ERR_Full;
    }

    for (int i = 0; i < _ni_cnt; i++)
    {
        if (_ni[i].ni == ni || strcmp(_ni[i].name, name) == 0)
        {
            ELOG_ERROR(-ANET_N_ERR_Exists, "%s", name);
            return -ANET_N_ERR_Exists;
        }
    }

    // A packet of the interface fits both buffers (decision 38)
    uint16_t mtu = ni->mtu();
    if (mtu <= ANET_HDR_SIZE || mtu > _cfg.rx_buf_size || mtu > _cfg.tx_buf_size)
    {
        ELOG_ERROR(-ANET_N_ERR_TooBig, "%s mtu %u", name, mtu);
        return -ANET_N_ERR_TooBig;
    }

    // The interface may refuse the address; then it is not added
    int rc = ni->set_addr(addr, prefix_len);
    if (rc < 0)
    {
        ELOG_ERROR(rc, "%s set_addr %04X/%u", name, addr, prefix_len);
        return rc;
    }

    anet_n_ni_rec_t* r = &_ni[_ni_cnt];

    strcpy(r->name, name);
    r->ni         = ni;
    r->addr       = addr;
    r->prefix_len = prefix_len;
    r->mask       = prefix_mask(prefix_len);

    return _ni_cnt++;
}

int AnetN::add_route(const anet_n_route_t* route)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (!route || !route->ni)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "null route");
        return -ANET_N_ERR_InvInput;
    }

    int ni = _ni_find(route->ni);
    if (ni < 0)
    {
        ELOG_ERROR(-ANET_N_ERR_NoNi, "%s", route->ni);
        return -ANET_N_ERR_NoNi;
    }

    // Prefix bits beyond its length must be zero, as "Invalid prefix for given prefix length"
    if (route->prefix_len > ANET_ADDR_BITS || (route->prefix & ~prefix_mask(route->prefix_len)))
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "%04X/%u", route->prefix, route->prefix_len);
        return -ANET_N_ERR_InvInput;
    }

    // The next hop is a neighbour on the outgoing interface, as "Nexthop has invalid gateway"
    const anet_n_ni_rec_t* n = &_ni[ni];
    if (route->next_hop == ANET_ADDR_ANY || route->next_hop == ANET_ADDR_BCAST ||
        (route->next_hop & n->mask) != (n->addr & n->mask))
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "hop %04X on %s", route->next_hop, n->name);
        return -ANET_N_ERR_InvInput;
    }

    for (int i = 0; i < _route_cnt; i++)
    {
        if (_route[i].prefix == route->prefix && _route[i].prefix_len == route->prefix_len)
        {
            ELOG_ERROR(-ANET_N_ERR_Exists, "%04X/%u", route->prefix, route->prefix_len);
            return -ANET_N_ERR_Exists;
        }
    }

    if (_route_cnt == ANET_N_ROUTE_MAX)
    {
        ELOG_ERROR(-ANET_N_ERR_Full, "%04X/%u", route->prefix, route->prefix_len);
        return -ANET_N_ERR_Full;
    }

    anet_n_route_rec_t* r = &_route[_route_cnt++];

    r->prefix     = route->prefix;
    r->prefix_len = route->prefix_len;
    r->mask       = prefix_mask(route->prefix_len);
    r->ni         = (uint8_t)ni;
    r->next_hop   = route->next_hop;

    return ANET_N_OK;
}

int AnetN::write(uint16_t dst, anet_type_t type, int prio, int ttl, const uint8_t* data1, uint16_t size1,
                 const uint8_t* data2, uint16_t size2)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (type > ANET_TYPE_T || prio < ANET_N_PRIO_DEFAULT || prio > 3 || ttl < ANET_N_TTL_DEFAULT || ttl > 255 ||
        (size1 && !data1) || (size2 && !data2) || dst == ANET_ADDR_ANY)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "dst %04X type %u prio %d ttl %d", dst, type, prio, ttl);
        return -ANET_N_ERR_InvInput;
    }

    // Broadcast is a task of its own; a packet to an own address needs local delivery (not yet)
    bool own = false;
    for (int i = 0; i < _ni_cnt; i++)
    {
        own = own || (_ni[i].addr == dst);
    }
    if (dst == ANET_ADDR_BCAST || own)
    {
        ELOG_ERROR(-ANET_N_ERR_Unsupported, "dst %04X", dst);
        return -ANET_N_ERR_Unsupported;
    }

    uint8_t  ni       = 0;
    uint16_t next_hop = 0;
    if (!_route_find(dst, &ni, &next_hop))
    {
        ELOG_ERROR(-ANET_N_ERR_NoRoute, "dst %04X", dst);
        return -ANET_N_ERR_NoRoute;
    }

    anet_n_ni_rec_t* out = &_ni[ni];

    anet_hdr_t hdr = {};

    hdr.ver  = 0;
    hdr.prio = (uint8_t)((prio == ANET_N_PRIO_DEFAULT) ? _cfg.prio_default : prio);
    hdr.mode = ANET_MODE_ADDR;
    hdr.type = type;
    hdr.n    = false;
    hdr.ttl  = (uint8_t)((ttl == ANET_N_TTL_DEFAULT) ? _cfg.ttl_default : ttl);
    hdr.dst  = dst;
    hdr.src  = out->addr;

    return _send(out, &hdr, next_hop, data1, size1, data2, size2);
}

int AnetN::publish(uint16_t topic, uint16_t ni_addr, int prio, int ttl, const uint8_t* data, uint16_t size)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (topic > ANET_TOPIC_MAX || prio < ANET_N_PRIO_DEFAULT || prio > 3 || ttl < ANET_N_TTL_DEFAULT || ttl > 255 ||
        (size && !data))
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "topic %u prio %d ttl %d", topic, prio, ttl);
        return -ANET_N_ERR_InvInput;
    }

    anet_hdr_t hdr = {};

    hdr.ver  = 0;
    hdr.prio = (uint8_t)((prio == ANET_N_PRIO_DEFAULT) ? _cfg.prio_default : prio);
    hdr.mode = ANET_MODE_TOPIC;
    hdr.type = ANET_TYPE_DATA;
    hdr.n    = false;
    hdr.ttl  = (uint8_t)((ttl == ANET_N_TTL_DEFAULT) ? _cfg.ttl_default : ttl);
    hdr.dst  = topic;

    bool found = false;
    int  rc    = size;
    for (int i = 0; i < _ni_cnt; i++)
    {
        if (ni_addr != ANET_ADDR_ANY && _ni[i].addr != ni_addr)
        {
            continue;
        }
        found   = true;
        hdr.src = _ni[i].addr;

        int sent = _send(&_ni[i], &hdr, ANET_ADDR_BCAST, data, size, nullptr, 0);
        if (sent < 0 && rc >= 0)
        {
            rc = sent;
        }
    }

    if (!found)
    {
        ELOG_ERROR(-ANET_N_ERR_NoNi, "topic %u from %04X", topic, ni_addr);
        return -ANET_N_ERR_NoNi;
    }

    return rc;
}

int AnetN::set_proto(anet_type_t type, IAnetNProto* proto)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (type > ANET_TYPE_T)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "type %u", type);
        return -ANET_N_ERR_InvInput;
    }

    _proto[type] = proto;

    return ANET_N_OK;
}

int AnetN::subscribe_topic(uint16_t topic, IAnetNProto* user)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (topic > ANET_TOPIC_MAX || !user)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "topic %u", topic);
        return -ANET_N_ERR_InvInput;
    }

    anet_n_topic_sub_t* free_sub = nullptr;
    for (int i = 0; i < ANET_N_TOPIC_SUB_MAX; i++)
    {
        anet_n_topic_sub_t* s = &_topic_sub[i];
        if (s->user == user && s->topic == topic)
        {
            ELOG_ERROR(-ANET_N_ERR_Exists, "topic %u", topic);
            return -ANET_N_ERR_Exists;
        }
        if (!s->user && !free_sub)
        {
            free_sub = s;
        }
    }

    if (!free_sub)
    {
        ELOG_ERROR(-ANET_N_ERR_Full, "topic %u", topic);
        return -ANET_N_ERR_Full;
    }

    free_sub->topic = topic;
    free_sub->user  = user;

    return ANET_N_OK;
}

int AnetN::unsubscribe_topic(uint16_t topic, IAnetNProto* user)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (!user)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "topic %u", topic);
        return -ANET_N_ERR_InvInput;
    }

    for (int i = 0; i < ANET_N_TOPIC_SUB_MAX; i++)
    {
        anet_n_topic_sub_t* s = &_topic_sub[i];
        if (s->user == user && s->topic == topic)
        {
            // Entries do not move: a subscriber may cancel from input(), during _input_topic
            s->user = nullptr;
            return ANET_N_OK;
        }
    }

    ELOG_ERROR(-ANET_N_ERR_NotFound, "topic %u", topic);
    return -ANET_N_ERR_NotFound;
}

int AnetN::handle()
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    int n   = 0;
    int err = 0;

    for (int i = 0; i < _ni_cnt; i++)
    {
        for (int k = 0; k < ANET_N_HANDLE_PKTS; k++)
        {
            int rc = _ni[i].ni->read(_cfg.rx_buf, _cfg.rx_buf_size);

            if (rc < 0)
            {
                ELOG_ERROR(rc, "read on %s", _ni[i].name);
                err = err ? err : rc;
                break;
            }

            // No more packets
            if (rc == 0)
            {
                break;
            }

            _input((uint8_t)i, (uint16_t)rc);
            n++;
        }
    }

    return err ? err : n;
}

int AnetN::ping(uint16_t dst, uint8_t id, uint8_t seq, const uint8_t* data, uint16_t size, int prio)
{
    const uint8_t hdr[ANET_C_HDR_SIZE + 2] = {ANET_C_ECHO_REQUEST, 0, id, seq};

    int rc = write(dst, ANET_TYPE_C, prio, ANET_N_TTL_DEFAULT, hdr, sizeof(hdr), data, size);

    return (rc < 0) ? rc : size;
}

int AnetN::ping_read(anet_n_ping_t* reply)
{
    if (!_init_done)
    {
        ELOG_ERROR(-ANET_N_ERR_NotInited, "");
        return -ANET_N_ERR_NotInited;
    }

    if (!reply)
    {
        ELOG_ERROR(-ANET_N_ERR_InvInput, "null reply");
        return -ANET_N_ERR_InvInput;
    }

    return _c.read_reply(reply);
}

//=============================================================================
//      PRIVATE FUNCTIONS
//=============================================================================

// A packet in the receive buffer: checks of section 4.5, then local delivery or drop
void AnetN::_input(uint8_t ni, uint16_t size)
{
    if (size < ANET_HDR_SIZE)
    {
        return;
    }

    anet_hdr_t hdr;
    hdr_unpack(_cfg.rx_buf, &hdr);

    // Type 11 is reserved in the network header; a topic packet is of Type 00 only
    if (hdr.ver != 0 || hdr.type > ANET_TYPE_T || (hdr.mode == ANET_MODE_TOPIC && hdr.type != ANET_TYPE_DATA))
    {
        return;
    }

    // Not yet: extension headers
    if (hdr.n)
    {
        return;
    }

    anet_n_rx_t rx;

    rx.head = hdr;
    rx.ni   = ni;
    rx.data = _cfg.rx_buf;
    rx.size = size;
    rx.poff = ANET_HDR_SIZE;

    if (hdr.mode == ANET_MODE_TOPIC)
    {
        _input_topic(&rx);
        return;
    }

    // An address of any interface of the node, as the weak host model, or all nodes of the link
    bool local = (hdr.dst == ANET_ADDR_BCAST);
    for (int i = 0; i < _ni_cnt && !local; i++)
    {
        local = (_ni[i].addr == hdr.dst);
    }

    // Not yet: forwarding
    if (!local)
    {
        return;
    }

    IAnetNProto* proto = _proto[hdr.type];
    if (!proto)
    {
        return;
    }

    proto->input(&rx);
}

// A topic packet: to every subscriber of its topic, or dropped (section 4.5). Every node of a bus
// gets the topics of the others, so a drop is not an event worth more than a debug line
void AnetN::_input_topic(const anet_n_rx_t* rx)
{
    // The upper 6 bits of the field are zero (section 4.2)
    if (rx->head.dst > ANET_TOPIC_MAX)
    {
        return;
    }

    bool found = false;
    for (int i = 0; i < ANET_N_TOPIC_SUB_MAX; i++)
    {
        const anet_n_topic_sub_t* s = &_topic_sub[i];
        if (s->user && s->topic == rx->head.dst)
        {
            found = true;
            s->user->input(rx);
        }
    }

    if (!found)
    {
        ELOG_DEBUG("topic %u from %04X: no subscriber, dropped", rx->head.dst, rx->head.src);
    }
}


// Assemble a packet in the transmit buffer and give it to the interface
int AnetN::_send(anet_n_ni_rec_t* out, const anet_hdr_t* hdr, uint16_t next_hop, const uint8_t* data1, uint16_t size1,
                 const uint8_t* data2, uint16_t size2)
{
    // The MTU does not change: checked before the copy. It fits the buffer (add_ni)
    uint32_t size = (uint32_t)ANET_HDR_SIZE + size1 + size2;
    if (size > out->ni->mtu())
    {
        ELOG_ERROR(-ANET_N_ERR_TooBig, "%u on %s", (unsigned)size, out->name);
        return -ANET_N_ERR_TooBig;
    }

    // The transmit buffer and the interfaces have one writer at a time (decision 35)
    if (_cfg.tx_mutex && !_cfg.tx_mutex->lock(_cfg.tx_lock_timeout_ms))
    {
        ELOG_ERROR(-ANET_N_ERR_TxLock, "%u ms", (unsigned)_cfg.tx_lock_timeout_ms);
        return -ANET_N_ERR_TxLock;
    }

    hdr_pack(hdr, _cfg.tx_buf);
    if (size1)
    {
        memcpy(&_cfg.tx_buf[ANET_HDR_SIZE], data1, size1);
    }
    if (size2)
    {
        memcpy(&_cfg.tx_buf[ANET_HDR_SIZE + size1], data2, size2);
    }

    int rc = out->ni->write(_cfg.tx_buf, (uint16_t)size, next_hop);

    if (_cfg.tx_mutex)
    {
        _cfg.tx_mutex->unlock();
    }

    if (rc < 0)
    {
        ELOG_ERROR(rc, "write on %s", out->name);
        return rc;
    }

    return size1 + size2;
}

// Outgoing interface and next hop of the longest prefix that matches dst; of equal length the
// subnet of an interface wins: it is checked first and only a longer prefix replaces it
bool AnetN::_route_find(uint16_t dst, uint8_t* ni, uint16_t* next_hop)
{
    int best = -1;

    for (int i = 0; i < _ni_cnt; i++)
    {
        const anet_n_ni_rec_t* r = &_ni[i];
        if ((dst & r->mask) == (r->addr & r->mask) && r->prefix_len > best)
        {
            best      = r->prefix_len;
            *ni       = (uint8_t)i;
            *next_hop = dst;
        }
    }

    for (int i = 0; i < _route_cnt; i++)
    {
        const anet_n_route_rec_t* r = &_route[i];
        if ((dst & r->mask) == r->prefix && r->prefix_len > best)
        {
            best      = r->prefix_len;
            *ni       = r->ni;
            *next_hop = r->next_hop;
        }
    }

    return best >= 0;
}

// Number of the interface with this name, -1 if there is none
int AnetN::_ni_find(const char* name)
{
    for (int i = 0; i < _ni_cnt; i++)
    {
        if (strcmp(_ni[i].name, name) == 0)
        {
            return i;
        }
    }

    return -1;
}
