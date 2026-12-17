#pragma once

#include <stdint.h>

/**
 * @file endian.h
 * @brief Byte order helpers.
 *
 * The host is taken as little-endian by default: every supported platform of the library
 * is little-endian, and a compiler that does not report the byte order at all is much more
 * likely to be little-endian too. A big-endian platform is detected by the compiler macros
 * below, and if some compiler reports nothing, ANT_BIG_ENDIAN can be defined by hand from
 * the build system.
 */

#if !defined(ANT_BIG_ENDIAN)
#if (defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)) || \
    defined(__BIG_ENDIAN__) || defined(__ARMEB__) || defined(__THUMBEB__) || defined(__AARCH64EB__) ||        \
    defined(__MIPSEB__) || defined(_MIPSEB) || defined(__sparc__)
#define ANT_BIG_ENDIAN 1
#else
#define ANT_BIG_ENDIAN 0
#endif
#endif

//===================================================================
// Byte swap
//===================================================================

constexpr uint16_t bswap16(uint16_t x)
{
    return (uint16_t)((((x) & 0xff00u) >> 8) | (((x) & 0x00ffu) << 8));
}

constexpr uint32_t bswap32(uint32_t x)
{
    return ((((x) & 0xff000000u) >> 24) | (((x) & 0x00ff0000u) >> 8) | (((x) & 0x0000ff00u) << 8) |
            (((x) & 0x000000ffu) << 24));
}

constexpr uint64_t bswap64(uint64_t x)
{
    return ((((x) & 0xff00000000000000ull) >> 56) | (((x) & 0x00ff000000000000ull) >> 40) |
            (((x) & 0x0000ff0000000000ull) >> 24) | (((x) & 0x000000ff00000000ull) >> 8) |
            (((x) & 0x00000000ff000000ull) << 8) | (((x) & 0x0000000000ff0000ull) << 24) |
            (((x) & 0x000000000000ff00ull) << 40) | (((x) & 0x00000000000000ffull) << 56));
}

//===================================================================
// Host <-> big endian
//===================================================================

#if !defined(htobe16)
constexpr uint16_t htobe16(uint16_t x)
{
    return ANT_BIG_ENDIAN ? x : bswap16(x);
}
#endif

#if !defined(be16toh)
constexpr uint16_t be16toh(uint16_t x)
{
    return ANT_BIG_ENDIAN ? x : bswap16(x);
}
#endif

#if !defined(htobe32)
constexpr uint32_t htobe32(uint32_t x)
{
    return ANT_BIG_ENDIAN ? x : bswap32(x);
}
#endif

#if !defined(be32toh)
constexpr uint32_t be32toh(uint32_t x)
{
    return ANT_BIG_ENDIAN ? x : bswap32(x);
}
#endif

#if !defined(htobe64)
constexpr uint64_t htobe64(uint64_t x)
{
    return ANT_BIG_ENDIAN ? x : bswap64(x);
}
#endif

#if !defined(be64toh)
constexpr uint64_t be64toh(uint64_t x)
{
    return ANT_BIG_ENDIAN ? x : bswap64(x);
}
#endif

//===================================================================
// Host <-> little endian
//===================================================================

#if !defined(htole16)
constexpr uint16_t htole16(uint16_t x)
{
    return ANT_BIG_ENDIAN ? bswap16(x) : x;
}
#endif

#if !defined(le16toh)
constexpr uint16_t le16toh(uint16_t x)
{
    return ANT_BIG_ENDIAN ? bswap16(x) : x;
}
#endif

#if !defined(htole32)
constexpr uint32_t htole32(uint32_t x)
{
    return ANT_BIG_ENDIAN ? bswap32(x) : x;
}
#endif

#if !defined(le32toh)
constexpr uint32_t le32toh(uint32_t x)
{
    return ANT_BIG_ENDIAN ? bswap32(x) : x;
}
#endif

#if !defined(htole64)
constexpr uint64_t htole64(uint64_t x)
{
    return ANT_BIG_ENDIAN ? bswap64(x) : x;
}
#endif

#if !defined(le64toh)
constexpr uint64_t le64toh(uint64_t x)
{
    return ANT_BIG_ENDIAN ? bswap64(x) : x;
}
#endif
