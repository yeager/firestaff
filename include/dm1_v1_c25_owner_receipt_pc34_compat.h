/* ReDMCSB PROJEXPL.C F0213:157-165 publishes EVENT.C.Slot as the
 * exact packed C15 Thing; F0220:876-877 retires that same owner. */
#ifndef DM1_V1_C25_OWNER_RECEIPT_PC34_COMPAT_H
#define DM1_V1_C25_OWNER_RECEIPT_PC34_COMPAT_H
#include <stdint.h>
#include <string.h>
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#define DM1_C25_OWNER_PRESENT_PC34 UINT32_C(0x01000000)
#define DM1_C25_OWNER_ALLOWED_PC34 UINT32_C(0x01ffffff)
/* aux4/sourceC25Priority: [24 presence][23..8 packed Thing][7..0 priority].
 * Bits25..31 reserved zero. aux2 remains the existing Attack mirror.
 * This tag is C25-specific, never a C24 or source-priority comparator flag. */
static inline int dm1_v1_c25_owner_receipt_valid_pc34(int receipt)
{
    uint32_t bits = (uint32_t)receipt;
    unsigned int thing;
    if (receipt < 0 || (bits & ~DM1_C25_OWNER_ALLOWED_PC34)) return 0;
    if (!(bits & DM1_C25_OWNER_PRESENT_PC34)) return bits <= 0xffu;
    thing = (bits >> 8) & 0xffffu;
    return thing != 0xffffu && thing != 0xfffeu &&
           ((thing >> 10) & 15u) == 15u;
}
static inline int dm1_v1_c25_owner_receipt_pack_pc34(
    unsigned short thing, int priority, int* out)
{
    uint32_t bits;
    if (!out || priority < 0 || priority > 255) return 0;
    bits = DM1_C25_OWNER_PRESENT_PC34 | ((uint32_t)thing << 8) |
           (uint32_t)priority;
    if (!dm1_v1_c25_owner_receipt_valid_pc34((int)bits)) return 0;
    *out = (int)bits; return 1;
}
static inline int dm1_v1_c25_owner_receipt_unpack_pc34(
    int receipt, unsigned short* out_thing, unsigned char* out_priority)
{
    if (!out_thing || !out_priority ||
        !dm1_v1_c25_owner_receipt_valid_pc34(receipt) ||
        !((uint32_t)receipt & DM1_C25_OWNER_PRESENT_PC34)) return 0;
    *out_thing = (unsigned short)(((uint32_t)receipt >> 8) & 0xffffu);
    *out_priority = (unsigned char)((uint32_t)receipt & 0xffu);
    return 1;
}
/* Resolve an explicitly named C15 on its physical square. Generic.Next is
 * mutable list topology, not a birth-identity hash. PROJEXPL.C F0220:876-877. */
static inline int dm1_v1_c25_owner_resolve_pc34(
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things, int receipt,
    int map, int x, int y, int cell, int type, int centered, int attack,
    unsigned short* out_thing)
{
    unsigned short expected, thing;
    unsigned char priority, seen[2048];
    int capacity = 0, traversed = 0, found = 0;
    if (!out_thing || !dm1_v1_c25_owner_receipt_unpack_pc34(
            receipt, &expected, &priority) || !dungeon || !things ||
        !things->loaded || !things->explosions ||
        !things->rawThingData[THING_TYPE_EXPLOSION] ||
        map < 0 || map >= dungeon->header.mapCount || x < 0 || y < 0 ||
        !dungeon->maps || x >= dungeon->maps[map].width ||
        y >= dungeon->maps[map].height || cell < 0 || cell > 3 ||
        (int)THING_GET_CELL(expected) != cell || type < 0 || type > 127 ||
        centered < 0 || centered > 1 || attack < 0 || attack > 255) return 0;
    for (int i = 0; i < 16; ++i) {
        if (things->thingCounts[i] > 1024) return 0;
        capacity += things->thingCounts[i];
    }
    memset(seen, 0, sizeof(seen));
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(dungeon, things, map, x, y);
    while (thing != THING_NONE && thing != THING_ENDOFLIST) {
        unsigned int bare = thing & 0x3fffu;
        const unsigned char* raw;
        if (++traversed > capacity || (seen[bare >> 3] & (1u << (bare & 7)))) return 0;
        seen[bare >> 3] |= (unsigned char)(1u << (bare & 7));
        raw = dm1_v1_dungeon_get_thing_data_pc34(things, thing);
        if (!raw) return 0;
        if (thing == expected) {
            int index = THING_GET_INDEX(thing);
            const struct DungeonExplosion_Compat* source;
            if (index >= things->explosionCount ||
                index >= things->thingCounts[THING_TYPE_EXPLOSION]) return 0;
            source = &things->explosions[index];
            if (source->next == THING_NONE || source->next != (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8)) ||
                source->type != type || (raw[2] & 127) != type ||
                source->centered != centered || (raw[2] >> 7) != centered ||
                source->attack != attack || raw[3] != attack) return 0;
            found++;
        }
        thing = F0512_DUNGEON_GetThingNext_Compat(things, thing);
    }
    if (thing != THING_ENDOFLIST || found != 1) return 0;
    *out_thing = expected; return 1;
}

#endif
