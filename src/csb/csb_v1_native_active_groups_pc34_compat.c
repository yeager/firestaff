#include "csb_v1_native_active_groups_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

enum { BLOCK1 = 256, BLOCK2 = 256, BLOCK3 = 128, ITEM_BYTES = 16,
       KEY_OFFSET = 58, ITEM_KEY = 29, ITEM_CHECKSUM = 45,
       BLOCK3_KEY = 28, BLOCK3_CHECKSUM = 44, ITEM_COUNT = 15 };

static uint16_t be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

/* DMWeb's word stream. Checksum covers both ciphertext and plaintext. */
static uint16_t transform(const uint8_t *input, uint8_t *output,
                          size_t size, uint16_t key, int encrypt)
{
    size_t i, n = size / 2u;
    uint16_t sum = key, stream = key;
    for (i = 0; i < n; ++i) {
        uint16_t a = be16(input + 2u * i);
        uint16_t b = (uint16_t)(a ^ stream);
        sum = (uint16_t)(sum + a + b);
        if (output) put16(output + 2u * i, b);
        stream = (uint16_t)(stream + n - i);
    }
    (void)encrypt;
    return sum;
}

static uint16_t header_sum(const uint8_t *p)
{
    uint16_t sum = 0;
    size_t i;
    for (i = 0; i < BLOCK1; i += 8u) {
        sum = (uint16_t)(sum + be16(p + i));
        sum ^= be16(p + i + 2u);
        sum = (uint16_t)(sum - be16(p + i + 4u));
        sum ^= be16(p + i + 6u);
    }
    return sum;
}

static int table_valid(const CSB_V1_NativeGroupTable *t)
{
    size_t i, j;
    if (!t || t->capacity > 1024u || t->count > CSB_V1_NATIVE_GROUP_CAP ||
        t->count > t->capacity) return 0;
    for (i = 0; i < t->count; ++i) {
        uint16_t index = be16(t->records[i].bytes);
        if (t->records[i].slot >= t->capacity || index > 1023u) return 0;
        for (j = 0; j < i; ++j) {
            if (t->records[j].slot == t->records[i].slot ||
                be16(t->records[j].bytes) == index) return 0;
        }
    }
    return 1;
}

int csb_v1_native_groups_decode_pc34(
    const uint8_t *bytes, size_t size, CSB_V1_NativeGroupTable *out)
{
    CSB_V1_AtariSaveInfo info;
    CSB_V1_NativeGroupTable table;
    uint8_t block2[BLOCK2], *items;
    size_t base, i, item_size;
    int result = -1;
    if (!out || csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
            CSB_V1_ATARI_SAVE_OK) return -1;
    base = info.initial_word_bytes;
    item_size = (size_t)info.item16_capacity * ITEM_BYTES;
    items = (uint8_t *)malloc(item_size ? item_size : 1u);
    if (!items) return -1;
    transform(bytes + base + BLOCK1, block2, BLOCK2,
              be16(bytes + base + KEY_OFFSET), 0);
    transform(bytes + base + BLOCK1 + BLOCK2 + BLOCK3, items, item_size,
              be16(block2 + ITEM_KEY * 2u), 0);
    memset(&table, 0, sizeof(table));
    table.capacity = (uint16_t)info.item16_capacity;
    for (i = 0; i < table.capacity; ++i) {
        const uint8_t *record = items + i * ITEM_BYTES;
        if (be16(record) & 0x8000u) continue;
        if (table.count >= CSB_V1_NATIVE_GROUP_CAP) goto done;
        table.records[table.count].slot = (uint16_t)i;
        memcpy(table.records[table.count++].bytes, record, ITEM_BYTES);
    }
    if (table.count != (uint16_t)info.item16_count || !table_valid(&table))
        goto done;
    *out = table;
    result = 0;
done:
    free(items);
    return result;
}

int csb_v1_native_groups_restore_pc34(
    const CSB_V1_NativeGroupTable *table, CSB_V1_DungeonData *dungeon,
    int party_map, CSB_V1_RuntimeActiveGroupState *out, size_t out_capacity)
{
    CSB_V1_RuntimeActiveGroupState staged[CSB_V1_NATIVE_GROUP_CAP];
    uint8_t *records[CSB_V1_NATIVE_GROUP_CAP] = {0};
    int x, y;
    size_t i;
    if (!table_valid(table) || !dungeon || !dungeon->raw_data || !out ||
        out_capacity < table->count || party_map < 0 ||
        party_map >= dungeon->level_count) return -1;
    memset(staged, 0, sizeof(staged));
    for (y = 0; y < dungeon->level_heights[party_map]; ++y) {
        for (x = 0; x < dungeon->level_widths[party_map]; ++x) {
            int first = csb_v1_dungeon_get_first_thing(dungeon, party_map, x, y);
            uint16_t thing = (uint16_t)first;
            int guard;
            for (guard = 0; guard < 1024 && thing != THING_NONE &&
                 thing != THING_ENDOFLIST; ++guard) {
                int type, index, size;
                const uint8_t *record = csb_v1_dungeon_get_thing_record(
                    dungeon, thing, &type, &index, &size);
                if (!record || size < 2) return -1;
                if (type == THING_TYPE_GROUP && size >= 16) {
                    for (i = 0; i < table->count; ++i) {
                        const CSB_V1_NativeGroupRecord *item = &table->records[i];
                        CSB_V1_RuntimeActiveGroupState *s = &staged[i];
                        const uint8_t *p = item->bytes;
                        if (be16(p) != (uint16_t)index) continue;
                        if (records[i] || record[5] != item->slot ||
                            p[10] != (uint8_t)x || p[11] != (uint8_t)y)
                            return -1;
                        records[i] = dungeon->raw_data + (record - dungeon->raw_data);
                        s->valid = 1;
                        s->group_thing = thing;
                        s->map_index = party_map;
                        s->map_x = x;
                        s->map_y = y;
                        s->directions = p[2];
                        s->cells = p[3];
                        s->last_move_time = p[4];
                        s->delay_fleeing_from_target = p[5];
                        s->target_map_x = p[6] == 255u ? -1 : (int)p[6];
                        s->target_map_y = p[7] == 255u ? -1 : (int)p[7];
                        s->prior_map_x = p[8] == 255u ? -1 : (int)p[8];
                        s->prior_map_y = p[9] == 255u ? -1 : (int)p[9];
                        /* ITEM16 has no home coordinates. ReDMCSB initializes
                         * them to the group's current position at F0183. */
                        s->home_map_x = x;
                        s->home_map_y = y;
                        /* Both CSBWin SINGLE_MONSTER_STATUS and ReDMCSB
                         * ACTIVE_GROUP.Aspect use 0x80 for attacking and
                         * 0x40 for bitmap flip. Their lower bits encode
                         * different animation state, so retain those only
                         * in the source ITEM16 record. */
                        {
                            size_t creature;
                            for (creature = 0; creature < 4u; ++creature)
                                s->aspect[creature] = p[12u + creature] & 0xc0u;
                        }
                    }
                }
                /* The dungeon loader normalizes thing links to host-order
                 * little-endian words, independently of native save order. */
                thing = (uint16_t)(record[0] | ((uint16_t)record[1] << 8));
            }
            if (guard == 1024) return -1;
        }
    }
    for (i = 0; i < table->count; ++i) if (!records[i]) return -1;
    for (i = 0; i < table->count; ++i) {
        /* Runtime C04 stores cells directly; the native save stores the
         * ITEM16 slot here. Convert only after every link has been checked. */
        records[i][5] = staged[i].cells;
        records[i][15] = (uint8_t)((records[i][15] & ~3u) |
                                  (staged[i].directions & 3u));
    }
    memcpy(out, staged, (size_t)table->count * sizeof(*out));
    return (int)table->count;
}

int csb_v1_native_groups_patch_pc34(
    const uint8_t *bytes, size_t size, const CSB_V1_NativeGroupTable *table,
    uint8_t *out, size_t out_size)
{
    CSB_V1_AtariSaveInfo info, verified;
    uint8_t block2[BLOCK2], block3[BLOCK3], *items;
    size_t base, item_size, i;
    uint16_t sum = 0, key;
    if (!bytes || !out || bytes == out || out_size < size ||
        !table_valid(table) ||
        csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
            CSB_V1_ATARI_SAVE_OK || table->capacity != info.item16_capacity)
        return -1;
    base = info.initial_word_bytes;
    item_size = (size_t)table->capacity * ITEM_BYTES;
    items = (uint8_t *)malloc(item_size ? item_size : 1u);
    if (!items) return -1;
    key = be16(bytes + base + KEY_OFFSET);
    transform(bytes + base + BLOCK1, block2, BLOCK2, key, 0);
    transform(bytes + base + BLOCK1 + BLOCK2, block3, BLOCK3,
              be16(block2 + BLOCK3_KEY * 2u), 0);
    transform(bytes + base + BLOCK1 + BLOCK2 + BLOCK3, items, item_size,
              be16(block2 + ITEM_KEY * 2u), 0);
    /* Preserve unused bytes, but free formerly occupied slots. */
    for (i = 0; i < table->capacity; ++i)
        if (!(be16(items + i * ITEM_BYTES) & 0x8000u))
            put16(items + i * ITEM_BYTES, 0xffffu);
    for (i = 0; i < table->count; ++i)
        memcpy(items + (size_t)table->records[i].slot * ITEM_BYTES,
               table->records[i].bytes, ITEM_BYTES);
    put16(block3 + ITEM_COUNT * 2u, table->count);
    memcpy(out, bytes, size);
    put16(block2 + ITEM_CHECKSUM * 2u,
          transform(items, out + base + BLOCK1 + BLOCK2 + BLOCK3, item_size,
                    be16(block2 + ITEM_KEY * 2u), 1));
    put16(block2 + BLOCK3_CHECKSUM * 2u,
          transform(block3, out + base + BLOCK1 + BLOCK2, BLOCK3,
                    be16(block2 + BLOCK3_KEY * 2u), 1));
    for (i = 0; i < BLOCK2; i += 2u) sum = (uint16_t)(sum + be16(block2 + i));
    transform(block2, out + base + BLOCK1, BLOCK2, key, 1);
    put16(out + base + BLOCK1 - 2u, 0);
    put16(out + base + BLOCK1 - 2u, (uint16_t)(header_sum(out + base) ^ sum));
    free(items);
    return csb_v1_atari_save_decode_pc34_compat(out, size, &verified) ==
           CSB_V1_ATARI_SAVE_OK ? 0 : -1;
}

static int state_valid(const CSB_V1_RuntimeActiveGroupState *s, int map)
{
    return s->valid && s->map_index == map &&
        THING_GET_TYPE(s->group_thing) == THING_TYPE_GROUP &&
        s->map_x >= 0 && s->map_x <= 255 && s->map_y >= 0 && s->map_y <= 255 &&
        s->prior_map_x >= -1 && s->prior_map_x <= 255 &&
        s->prior_map_y >= -1 && s->prior_map_y <= 255 &&
        s->target_map_x >= -1 && s->target_map_x <= 255 &&
        s->target_map_y >= -1 && s->target_map_y <= 255 &&
        s->directions <= 255u;
}

int csb_v1_native_groups_capture_pc34(
    const CSB_V1_NativeGroupTable *original,
    const CSB_V1_RuntimeActiveGroupState *states, size_t state_count,
    int party_map, CSB_V1_NativeGroupTable *out)
{
    CSB_V1_NativeGroupTable staged;
    uint8_t used[256] = {0}, seen[1024] = {0};
    size_t i, j;
    int pass;
    if (!table_valid(original) || !states || !out ||
        state_count > CSB_V1_NATIVE_GROUP_CAP) return -1;
    memset(&staged, 0, sizeof(staged));
    staged.capacity = original->capacity;
    for (i = 0; i < state_count; ++i) {
        unsigned index;
        if (!states[i].valid) continue;
        if (!state_valid(&states[i], party_map)) return -1;
        index = THING_GET_INDEX(states[i].group_thing);
        if (seen[index]++) return -1;
    }
    /* Preserve surviving source slot numbers before assigning new groups. */
    for (pass = 0; pass < 2; ++pass) {
        for (i = 0; i < state_count; ++i) {
            const CSB_V1_RuntimeActiveGroupState *s = &states[i];
            const CSB_V1_NativeGroupRecord *old = NULL;
            CSB_V1_NativeGroupRecord *r;
            unsigned index, slot;
            if (!s->valid) continue;
            index = THING_GET_INDEX(s->group_thing);
            for (j = 0; j < original->count; ++j) {
                if (be16(original->records[j].bytes) == index) {
                    old = &original->records[j];
                    break;
                }
            }
            if ((pass == 0) != (old != NULL)) continue;
            if (staged.count >= CSB_V1_NATIVE_GROUP_CAP) return -1;
            if (old) {
                slot = old->slot;
                if (slot >= sizeof(used) || used[slot]) return -1;
            } else {
                for (slot = 0; slot < staged.capacity && slot < sizeof(used) &&
                     used[slot]; ++slot) {}
                if (slot >= staged.capacity || slot >= sizeof(used)) return -1;
            }
            used[slot] = 1u;
            r = &staged.records[staged.count++];
            r->slot = (uint16_t)slot;
            if (old) memcpy(r->bytes, old->bytes, ITEM_BYTES);
            put16(r->bytes, (uint16_t)index);
            r->bytes[2] = (uint8_t)s->directions;
            r->bytes[3] = s->cells;
            r->bytes[4] = (uint8_t)s->last_move_time;
            r->bytes[5] = s->delay_fleeing_from_target;
            r->bytes[6] = (uint8_t)s->target_map_x;
            r->bytes[7] = (uint8_t)s->target_map_y;
            r->bytes[8] = (uint8_t)s->prior_map_x;
            r->bytes[9] = (uint8_t)s->prior_map_y;
            r->bytes[10] = (uint8_t)s->map_x;
            r->bytes[11] = (uint8_t)s->map_y;
            for (j = 0; j < 4u; ++j)
                r->bytes[12u + j] = (uint8_t)((r->bytes[12u + j] & 0x3fu) |
                                               (s->aspect[j] & 0xc0u));
        }
    }
    if (!table_valid(&staged)) return -1;
    *out = staged;
    return 0;
}

int csb_v1_native_groups_mark_slots_pc34(
    const CSB_V1_NativeGroupTable *table, CSB_V1_DungeonData *clone,
    int party_map)
{
    uint8_t *records[CSB_V1_NATIVE_GROUP_CAP] = {0};
    size_t i;
    if (!table_valid(table) || !clone || !clone->raw_data ||
        party_map < 0 || party_map >= clone->level_count) return -1;
    for (i = 0; i < table->count; ++i) {
        const CSB_V1_NativeGroupRecord *item = &table->records[i];
        const uint8_t *p = item->bytes;
        uint16_t thing;
        int guard;
        if (item->slot > 255u || p[10] >= clone->level_widths[party_map] ||
            p[11] >= clone->level_heights[party_map]) return -1;
        thing = (uint16_t)csb_v1_dungeon_get_first_thing(clone, party_map,
                                                        p[10], p[11]);
        for (guard = 0; guard < 1024 && thing != THING_NONE &&
             thing != THING_ENDOFLIST; ++guard) {
            int type, index, size;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                clone, thing, &type, &index, &size);
            if (!record || size < 2) return -1;
            if (type == THING_TYPE_GROUP && index == be16(p) && size >= 16) {
                records[i] = clone->raw_data + (record - clone->raw_data);
                break;
            }
            thing = (uint16_t)(record[0] | ((uint16_t)record[1] << 8));
        }
        if (!records[i]) return -1;
    }
    /* Every group on the party map needs a slot. Otherwise its packed
     * cells would be misinterpreted as a slot on the next native load. */
    {
        int x, y;
        for (y = 0; y < clone->level_heights[party_map]; ++y) {
            for (x = 0; x < clone->level_widths[party_map]; ++x) {
                uint16_t thing = (uint16_t)csb_v1_dungeon_get_first_thing(
                    clone, party_map, x, y);
                int guard;
                for (guard = 0; guard < 1024 && thing != THING_NONE &&
                     thing != THING_ENDOFLIST; ++guard) {
                    int type, index, size, found = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        clone, thing, &type, &index, &size);
                    if (!record || size < 2) return -1;
                    if (type == THING_TYPE_GROUP) {
                        for (i = 0; i < table->count; ++i)
                            if (records[i] == record &&
                                table->records[i].bytes[10] == x &&
                                table->records[i].bytes[11] == y) ++found;
                        if (found != 1) return -1;
                    }
                    thing = (uint16_t)(record[0] | ((uint16_t)record[1] << 8));
                }
                if (guard == 1024) return -1;
            }
        }
    }
    for (i = 0; i < table->count; ++i) {
        records[i][5] = (uint8_t)table->records[i].slot;
        records[i][15] = (uint8_t)((records[i][15] & ~3u) |
                                  (table->records[i].bytes[2] & 3u));
    }
    return 0;
}
