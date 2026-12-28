#include "nexus_v1_title_initial_angle.h"
#include <string.h>

static uint16_t angle_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t angle_long(const uint8_t *p)
{
    return ((uint32_t)angle_word(p) << 16) | angle_word(p + 2);
}

static int angle_dm_verified(const uint8_t *dm, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dm || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x8d82bb551f4c5b67);
}

int nexus_v1_title_outer_loader_copy(const uint8_t *dm, size_t dm_size,
    uint8_t *low_ram, size_t low_size, uint32_t mode)
{
    uint32_t length;
    uintptr_t source = (uintptr_t)dm, dest = (uintptr_t)low_ram;
    if (!low_ram || low_size != 0x100000u || !angle_dm_verified(dm, dm_size) ||
        (source <= dest ? dest - source < dm_size : source - dest < low_size) ||
        angle_long(dm + 0xf460) != 0x00204000u ||
        angle_long(dm + 0xf464) != 0x0020c000u ||
        angle_long(dm + 0xf468) != 0x06041f6cu) return 0;
    if (mode != 2) return 1;
    /* 0601F406..0601F416 passes the source length plus its header to
     * 06041F6C. The addition wraps as a 32-bit SH-2 longword. */
    length = angle_long(low_ram + 0x4000) + UINT32_C(4);
    if (length > low_size - 0x4000u || length > low_size - 0xc000u) return 0;
    memmove(low_ram + 0xc000, low_ram + 0x4000, length);
    return 1;
}

int nexus_v1_title_initial_mode(const uint8_t *dm, size_t size,
    uint32_t state, uint32_t *output)
{
    if (!output || !angle_dm_verified(dm, size)) return 0;
    /* MOV.L @R2,R0; CMP/EQ #2,R0. The delayed branch selects
     * MOV #0,R4 when unequal, or MOV #3,R4 when equal. */
    if (angle_word(dm + 0x100e) != 0x6022 ||
        angle_word(dm + 0x1010) != 0x8802 ||
        angle_word(dm + 0x1012) != 0x8f02 ||
        angle_word(dm + 0x1018) != 0xe403 ||
        angle_word(dm + 0x101a) != 0xe400) return 0;
    *output = state == 2 ? 3u : 0u;
    return 1;
}

Nexus_V1_TitleEntryResult nexus_v1_title_entry_state_from_loader(
    const uint8_t *dm, size_t dm_size, const uint8_t *before, size_t before_size,
    const uint8_t *after_call, size_t after_size, uint32_t *output)
{
    uint32_t state;
    if (!output || !before || before_size < 12 || !angle_dm_verified(dm, dm_size) ||
        angle_word(dm + 0xf14c) != 0x8b12 ||
        angle_word(dm + 0xf158) != 0x8802 ||
        angle_word(dm + 0xf164) != 0x430b ||
        angle_word(dm + 0xf16a) != 0x5002 ||
        angle_long(dm + 0xf2b0) != UINT32_C(0x00200000) ||
        angle_long(dm + 0xf2b8) != UINT32_C(0x0020c004) ||
        angle_long(dm + 0xf2c4) != UINT32_C(0x06041f6c))
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    /* 0601F148..0601F152 tests the two header bytes. The invalid
     * path calls 0601F50E before returning zero. Its effects are unmodeled. */
    if (before[4] != 'L' || before[5] != 'd')
        return NEXUS_V1_TITLE_ENTRY_INVALID_HEADER_CALL;
    state = angle_long(before + 8);
    /* 0601F15C..0601F166 calls 06041F6C for state two, then
     * 0601F168..0601F16A reloads the longword through the saved pointer. */
    if (state == 2) {
        if (!after_call || after_size < 12)
            return NEXUS_V1_TITLE_ENTRY_STATE_TWO_CALL;
        state = angle_long(after_call + 8);
    }
    *output = state;
    return NEXUS_V1_TITLE_ENTRY_READY;
}

Nexus_V1_TitleEntryResult nexus_v1_title_entry_state_apply_loader(
    const uint8_t *dm, size_t dm_size, uint8_t *low_ram, size_t low_size,
    uint32_t *output)
{
    uint32_t state, length;
    Nexus_V1_TitleEntryResult result;
    if (!output || !low_ram || low_size != 0x100000U)
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    result = nexus_v1_title_entry_state_from_loader(dm, dm_size,
        low_ram, low_size, NULL, 0, &state);
    if (result == NEXUS_V1_TITLE_ENTRY_READY) {
        *output = state;
        return result;
    }
    if (result != NEXUS_V1_TITLE_ENTRY_STATE_TWO_CALL) return result;
    /* 06041F6C is a bytewise memmove. The caller passes 00204000,
     * 0020C004 and the long at 0020C000, then reloads 00200008.
     * Keep all accesses within the supplied low RAM image. */
    if (angle_long(dm + 0xf2bc) != UINT32_C(0x00204000) ||
        angle_long(dm + 0xf2c0) != UINT32_C(0x0020c000) ||
        angle_long(dm + 0x31f6c) != UINT32_C(0x3450891c) ||
        angle_long(dm + 0x31faa) != UINT32_C(0x000b6043))
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    length = angle_long(low_ram + 0xc000);
    if ((size_t)length > low_size - 0xc004U ||
        (size_t)length > low_size - 0x4000U)
        return NEXUS_V1_TITLE_ENTRY_UNAVAILABLE;
    memmove(low_ram + 0x4000, low_ram + 0xc004, length);
    *output = angle_long(low_ram + 8);
    return NEXUS_V1_TITLE_ENTRY_READY;
}

int nexus_v1_title_initial_angle(const uint8_t *dm, size_t size,
    uint32_t mode, uint16_t *output)
{
    uint16_t load;
    size_t literal;
    if (!output || mode != 0 || !angle_dm_verified(dm, size)) return 0;
    /* 060110FA MOV.W @(disp,PC),R0, followed by
     * 060110FC MOV.W R0,@(2,R13), R13 = 06064544. */
    load = angle_word(dm + 0x10fa);
    if ((load >> 8) != 0x90 || angle_word(dm + 0x10fc) != 0x81d1)
        return 0;
    literal = 0x10faU + 4U + (load & 255U) * 2U;
    if (literal + 2U > size) return 0;
    *output = angle_word(dm + literal);
    return 1;
}
