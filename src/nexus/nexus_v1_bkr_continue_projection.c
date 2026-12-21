#include "nexus_v1_bkr_continue_projection.h"
#include "nexus_v1_game.h"
#include "nexus_v1_face_bin.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_world.h"

#include "nexus_v1_saturn_leader.h"
#include <stdlib.h>
#include <string.h>

static void project_word(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value >> 8);
    out[1] = (uint8_t)value;
}

static void project_signed_word(uint8_t *out, const uint8_t *source)
{
    out[0] = out[1] = (source[0] & 0x80U) ? 0xffU : 0U;
    out[2] = source[0];
    out[3] = source[1];
}

int nexus_v1_bkr_continue_project_context(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, uint8_t *context, size_t context_size)
{
    /* FUN_0602eb4c reads the header through the descriptor at payload
     * +0x50. Its direct stores target the context at 0x06080090. */
    static const struct { unsigned source, target, size; } copies[] = {
        {0x08,0x34,6}, {0x0e,0x48,10}, {0x18,0x52,15},
        {0x28,0x1c,2}, {0x2b,0x1e,1}, {0x00,0x1f,1},
        {0x03,0x10,1}, {0x04,0x41,3}, {0x30,0x12,10},
        {0x3a,0x32,2}, {0x50,0x62,2}, {0x56,0x864,1},
        {0x58,0x866,0x60}
    };
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint8_t source[0xb8];
    size_t i;
    if (!context || context_size < NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        receipt.champion_records_offset != 0x11cU ||
        receipt.declared_payload_span < 0x60U + sizeof(source)) return 0;
    /* Copy first so overlapping input and output cannot change later reads. */
    memcpy(source, payload + 0x60U, sizeof(source));
    for (i = 0; i < sizeof(copies) / sizeof(copies[0]); ++i)
        memcpy(context + copies[i].target, source + copies[i].source, copies[i].size);
    project_word(context, (uint16_t)(int16_t)(int8_t)source[2]);
    project_signed_word(context + 4, source + 0x2c);
    project_signed_word(context + 8, source + 0x2e);
    context[0x0c] = context[0x0d] = context[0x0e] =
        (source[1] & 0x80U) ? 0xffU : 0U;
    context[0x0f] = source[1];
    return 1;
}

int nexus_v1_bkr_continue_project_packed_context(
    const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *payload,
    size_t payload_size, const uint8_t *dm_bin, size_t dm_size,
    uint8_t *context, size_t context_size)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint8_t pairs[0x800];
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t cursor = 0x11aU, end, i;
    unsigned count;
    if (!context || context_size < NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES ||
        !dm_bin || dm_size != 555144U ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt))
        return 0;
    /* The table at 0x0604aad3 belongs to this authenticated DM.BIN.
     * Each packed index is a byte, so all 256 flag positions must fit. */
    for (i = 0; i < dm_size; ++i) {
        fingerprint ^= dm_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    if (fingerprint != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    end = receipt.champion_records_offset;
    if (end < cursor || end > receipt.declared_payload_span) return 0;
    count = ((unsigned)payload[0x118] << 8) | payload[0x119];
    if (count > sizeof(pairs) / 4U ||
        count > (NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES - 0x64U) / 4U)
        return 0;
    for (i = 0; i < count; ++i) {
        unsigned index, value = 0;
        if (cursor >= end) return 0;
        index = payload[cursor++];
        if (!(dm_bin[0x3aad3U + index] & 0x40U)) {
            if (cursor >= end) return 0;
            value = payload[cursor++];
        }
        pairs[i * 4U] = pairs[i * 4U + 2U] = 0U;
        pairs[i * 4U + 1U] = (uint8_t)index;
        pairs[i * 4U + 3U] = (uint8_t)value;
    }
    memcpy(context + 0x64U, pairs, (size_t)count * 4U);
    return 1;
}

static uint16_t bkr_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int nexus_v1_bkr_continue_level_layout(const uint8_t *section, size_t size,
    Nexus_V1_BkrLevelLayout *layout)
{
    /* Record widths used by the respective FUN_06021844 consumers.
     * Zero marks the two parts whose units are not yet established. */
    static const unsigned widths[NEXUS_V1_BKR_LEVEL_PARTS] =
        {4U, 2U, 1U, 1U, 0U, 8U, 0x2cU, 1U, 0U};
    Nexus_V1_BkrLevelLayout result;
    unsigned i;
    if (!section || !layout || size < 0x28U || size > UINT16_MAX ||
        bkr_word(section) != size) return 0;
    memset(&result, 0, sizeof(result));
    result.section_bytes = (uint16_t)size;
    result.header_word = bkr_word(section + 2U);
    for (i = 0; i < NEXUS_V1_BKR_LEVEL_PARTS; ++i) {
        const uint8_t *pair = section + 4U + i * 4U;
        Nexus_V1_BkrLevelPart *part = &result.parts[i];
        unsigned end = i + 1U < NEXUS_V1_BKR_LEVEL_PARTS
            ? bkr_word(pair + 4U) : (unsigned)size;
        part->offset = bkr_word(pair);
        part->count = bkr_word(pair + 2U);
        if (part->offset < 0x28U || part->offset > end || end > size ||
            (widths[i] && part->count > (end - part->offset) / widths[i]))
            return 0;
        part->span = (uint16_t)(end - part->offset);
    }
    *layout = result;
    return 1;
}

int nexus_v1_bkr_continue_level_objects(const uint8_t *section, size_t size,
    Nexus_V1_BkrLevelObjects *objects)
{
    Nexus_V1_BkrLevelObjects result;
    size_t cursor, i;
    if (!section || !objects || size < 4U || size > UINT16_MAX) return 0;
    /* FUN_060312cc starts at byte 3's offset, consumes five bytes per
     * auxiliary record and one more when bit 7 is set. FUN_0602815c
     * aligns the object stream to four bytes. */
    result.object_count = section[0];
    result.auxiliary_count = section[1];
    result.auxiliary_offset = section[3];
    cursor = result.auxiliary_offset;
    if (cursor < 4U || cursor > size) return 0;
    for (i = 0; i < result.auxiliary_count; ++i) {
        size_t bytes;
        if (cursor >= size) return 0;
        bytes = (section[cursor] & 0x80U) ? 6U : 5U;
        if (bytes > size - cursor) return 0;
        cursor += bytes;
    }
    cursor = (cursor + 3U) & ~(size_t)3U;
    if (cursor > size || (size_t)result.object_count > (size - cursor) / 0x28U)
        return 0;
    result.objects_offset = (uint16_t)cursor;
    cursor += (size_t)result.object_count * 0x28U;
    result.consumed_bytes = (uint16_t)cursor;
    *objects = result;
    return 1;
}

int nexus_v1_bkr_continue_project_level_scratch(const uint8_t *record, size_t size,
    size_t index, uint8_t *scratch, size_t scratch_size)
{
    uint8_t source[4];
    if (!record || size < sizeof(source) || !scratch ||
        scratch_size < NEXUS_V1_BKR_LEVEL_SCRATCH_BYTES) return 0;
    memcpy(source, record, sizeof(source));
    scratch[0] = 0x10U;
    scratch[1] = source[1] & 7U;
    scratch[6] = source[2];
    scratch[7] = (uint8_t)((index & 15U) << 4);
    scratch[8] = (source[1] & 8U) ? 1U : 0U;
    memset(scratch + 9, 0, 5);
    scratch[14] = 0;
    scratch[15] = source[3];
    return 1;
}

int nexus_v1_bkr_continue_project_object_header(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size)
{
    uint8_t source[0x28];
    if (!record || record_size < sizeof(source) || !row ||
        row_size < NEXUS_V1_BKR_OBJECT_HEADER_BYTES) return 0;
    /* FUN_060312cc writes these fields after allocating the object.
     * The write through its +0x54 pointer and the later matrix stores
     * require the live allocation and are deliberately outside this projection. */
    memcpy(source, record, sizeof(source));
    row[6] = source[2];
    row[8] = source[5];
    memcpy(row + 0x0e, source + 6, 2);
    for (unsigned i = 0; i < 2; ++i) {
        uint8_t *coordinate = row + 0x6c + i * 2;
        coordinate[0] = (source[3 + i] & 0x80U) ? 0xffU : 0U;
        coordinate[1] = source[3 + i];
    }
    return 1;
}

int nexus_v1_bkr_continue_project_object_pairs(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size)
{
    uint8_t pairs[8];
    if (!record || record_size < 0x28U || !row || row_size < 0x6cU) return 0;
    memcpy(pairs, record + 8U, sizeof(pairs));
    /* The four unrolled SH-2 branches at 313cc..314d0 test the first
     * byte against 0xff and store each byte as an unsigned word. */
    for (unsigned i = 0; i < 4U; ++i) {
        if (pairs[i * 2U] == 0xffU) continue;
        project_word(row + 0x5cU + i * 4U, pairs[i * 2U]);
        project_word(row + 0x5eU + i * 4U, pairs[i * 2U + 1U]);
    }
    return 1;
}

int nexus_v1_bkr_continue_project_object_flag(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size)
{
    if (!record || record_size < 0x28U || !row || row_size < 0x0eU) return -1;
    if (!(record[0] & 0x80U)) return 0;
    /* 060314d8..060314f8 also updates the pointed-to word and calls a
     * handler. The caller owns those operations and the live pointer. */
    project_word(row + 0x0cU, (uint16_t)(bkr_word(row + 0x0cU) | 0x0200U));
    return 1;
}

int nexus_v1_bkr_continue_project_object_record(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size, uint8_t *indirect_word, size_t word_size,
    uint8_t *indirect_flags, size_t flags_size, int *event_required)
{
    uint8_t source[0x28], next[NEXUS_V1_BKR_OBJECT_HEADER_BYTES], flags[4];
    int event;
    if (!record || record_size < sizeof(source) || !row || row_size < sizeof(next) ||
        !indirect_word || word_size < 2U || !event_required) return 0;
    memcpy(source, record, sizeof(source));
    event = (source[0] & 0x80U) != 0;
    if (event && (!indirect_flags || flags_size < sizeof(flags))) return 0;
    memcpy(next, row, sizeof(next));
    if (!nexus_v1_bkr_continue_project_object_header(source, sizeof(source), next, sizeof(next)) ||
        !nexus_v1_bkr_continue_project_object_pairs(source, sizeof(source), next, sizeof(next)) ||
        nexus_v1_bkr_continue_project_object_flag(source, sizeof(source), next, sizeof(next)) != event)
        return 0;
    if (event) {
        memcpy(flags, indirect_flags, sizeof(flags));
        /* FUN_060312cc ORs 0x00000200 through the +0x58 pointer. */
        flags[2] |= 0x02U;
    }
    memcpy(row, next, sizeof(next));
    memcpy(indirect_word, source + 0x10U, 2U);
    if (event) memcpy(indirect_flags, flags, sizeof(flags));
    *event_required = event;
    return 1;
}

int nexus_v1_bkr_continue_project_global(const uint8_t *section, size_t size,
    Nexus_V1_BkrGlobalState *state)
{
    Nexus_V1_BkrGlobalState result;
    if (!section || size != 12U || !state) return 0;
    /* FUN_060226f8 stores the signed words into 32-bit globals. */
    for (unsigned i = 0; i < 2; ++i) {
        uint16_t word = bkr_word(section + i * 2U);
        result.values[i] = (word & 0x8000U) ? (int32_t)word - 0x10000 : (int32_t)word;
    }
    memcpy(result.bytes, section + 4, sizeof(result.bytes));
    *state = result;
    return 1;
}

int nexus_v1_bkr_continue_project_slot_bytes(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size)
{
    uint8_t *source;
    if (!section || !table || count > size || count > table_size / 16U) return 0;
    if (!count) return 1;
    /* Copy first so overlapping source and destination remain safe. */
    source = malloc(count);
    if (!source) return 0;
    memcpy(source, section, count);
    for (size_t i = 0; i < count; ++i) table[i * 16U + 2U] = source[i];
    free(source);
    return 1;
}

int nexus_v1_bkr_continue_project_entity_pairs(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size)
{
    uint8_t *source;
    size_t slots, available = 0, index = 0;
    if (!section || !table || count > size / 2U ||
        table_size % NEXUS_V1_BKR_ENTITY_SLOT_BYTES) return 0;
    slots = table_size / NEXUS_V1_BKR_ENTITY_SLOT_BYTES;
    for (size_t i = 0; i < slots && available < count; ++i)
        if (table[i * NEXUS_V1_BKR_ENTITY_SLOT_BYTES] == 0x20U) ++available;
    if (available < count) return 0;
    if (!count) return 1;
    source = malloc(count * 2U);
    if (!source) return 0;
    memcpy(source, section, count * 2U);
    for (size_t i = 0; i < slots && index < count; ++i) {
        uint8_t *slot = table + i * NEXUS_V1_BKR_ENTITY_SLOT_BYTES;
        if (slot[0] != 0x20U) continue;
        slot[4] = source[index * 2U];
        slot[6] = 0;
        slot[7] = source[index * 2U + 1U];
        ++index;
    }
    free(source);
    return 1;
}

int nexus_v1_bkr_continue_project_entity_states(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size)
{
    uint8_t *source;
    size_t slots, available = 0, index = 0;
    if (!section || !table || count > size ||
        table_size % NEXUS_V1_BKR_ENTITY_SLOT_BYTES) return 0;
    slots = table_size / NEXUS_V1_BKR_ENTITY_SLOT_BYTES;
    for (size_t i = 0; i < slots && available < count; ++i) {
        uint8_t type = table[i * NEXUS_V1_BKR_ENTITY_SLOT_BYTES];
        if (type == 0x12U || type == 0x22U) ++available;
    }
    if (available < count) return 0;
    if (!count) return 1;
    source = malloc(count);
    if (!source) return 0;
    memcpy(source, section, count);
    for (size_t i = 0; i < slots && index < count; ++i) {
        uint8_t *slot = table + i * NEXUS_V1_BKR_ENTITY_SLOT_BYTES;
        if (slot[0] == 0x12U) slot[9] = source[index++];
        else if (slot[0] == 0x22U) slot[7] = source[index++];
    }
    free(source);
    return 1;
}

int nexus_v1_bkr_continue_project_level_states(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size)
{
    uint8_t *source;
    size_t slots;
    if (!section || !table || count > size ||
        table_size % NEXUS_V1_BKR_LEVEL_ENTRY_BYTES) return 0;
    slots = table_size / NEXUS_V1_BKR_LEVEL_ENTRY_BYTES;
    if (count >= slots || table[count * NEXUS_V1_BKR_LEVEL_ENTRY_BYTES] != 0xffU) return 0;
    for (size_t i = 0; i < count; ++i)
        if (table[i * NEXUS_V1_BKR_LEVEL_ENTRY_BYTES] == 0xffU ||
            (section[i] & 0xf0U) == 0x60U) return 0;
    if (!count) return 1;
    source = malloc(count);
    if (!source) return 0;
    memcpy(source, section, count);
    for (size_t i = 0; i < count; ++i) {
        uint8_t *slot = table + i * NEXUS_V1_BKR_LEVEL_ENTRY_BYTES;
        uint8_t state = source[i] & 0xf0U;
        slot[2] = state | (slot[2] & 0x0fU);
        slot[8] = state == 0x10U ? 1U : 0U;
        slot[9] = slot[10] = slot[11] = 0;
    }
    free(source);
    return 1;
}

static int projection_ranges_overlap(const void *a, size_t a_size,
    const void *b, size_t b_size)
{
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    if (!a_size || !b_size) return 0;
    return x <= y ? y - x < a_size : x - y < b_size;
}

int nexus_v1_bkr_continue_project_level_tables(const uint8_t *section, size_t size,
    uint8_t *entities, size_t entities_size, uint8_t *levels, size_t levels_size,
    uint8_t *slots, size_t slots_size, Nexus_V1_BkrLevelProjection *projection)
{
    Nexus_V1_BkrLevelProjection result = {0};
    uint8_t *entity_copy = NULL, *level_copy = NULL, *slot_copy = NULL;
    const Nexus_V1_BkrLevelPart *parts;
    size_t i, consumed = 0;
    int success = 0;
    if (!entities || !levels || !slots || !projection ||
        entities_size != 512U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES ||
        !levels_size || levels_size > UINT16_MAX ||
        levels_size % NEXUS_V1_BKR_LEVEL_ENTRY_BYTES ||
        !slots_size || slots_size > UINT16_MAX || slots_size % 16U ||
        projection_ranges_overlap(entities, entities_size, levels, levels_size) ||
        projection_ranges_overlap(entities, entities_size, slots, slots_size) ||
        projection_ranges_overlap(levels, levels_size, slots, slots_size) ||
        projection_ranges_overlap(projection, sizeof(*projection), entities, entities_size) ||
        projection_ranges_overlap(projection, sizeof(*projection), levels, levels_size) ||
        projection_ranges_overlap(projection, sizeof(*projection), slots, slots_size) ||
        !nexus_v1_bkr_continue_level_layout(section, size, &result.layout)) return 0;
    parts = result.layout.parts;
    entity_copy = malloc(entities_size);
    level_copy = malloc(levels_size);
    slot_copy = malloc(slots_size);
    if (!entity_copy || !level_copy || !slot_copy) goto done;
    memcpy(entity_copy, entities, entities_size);
    memcpy(level_copy, levels, levels_size);
    memcpy(slot_copy, slots, slots_size);
    if (!nexus_v1_bkr_continue_project_entity_pairs(section + parts[1].offset,
            parts[1].span, parts[1].count, entity_copy, entities_size)) goto done;
    for (i = 0; i < entities_size / NEXUS_V1_BKR_ENTITY_SLOT_BYTES &&
            consumed < parts[2].count; ++i) {
        uint8_t type = entity_copy[i * NEXUS_V1_BKR_ENTITY_SLOT_BYTES];
        if (type == 0x12U || type == 0x22U) {
            if (type == 0x12U) ++result.entity_callbacks;
            ++consumed;
        }
    }
    if (!nexus_v1_bkr_continue_project_entity_states(section + parts[2].offset,
            parts[2].span, parts[2].count, entity_copy, entities_size) ||
        !nexus_v1_bkr_continue_project_level_states(section + parts[3].offset,
            parts[3].span, parts[3].count, level_copy, levels_size) ||
        !nexus_v1_bkr_continue_project_slot_bytes(section + parts[7].offset,
            parts[7].span, parts[7].count, slot_copy, slots_size)) goto done;
    /* Scratch records, entity callbacks and the remaining streams need
     * their own consumers. Preserve their locations in the receipt. */
    if (parts[0].count) result.pending_parts |= 1U << 0;
    if (result.entity_callbacks) result.pending_parts |= 1U << 2;
    for (i = 4; i <= 6; ++i)
        if (parts[i].count) result.pending_parts |= (uint16_t)(1U << i);
    if (parts[8].span) result.pending_parts |= 1U << 8;
    memcpy(entities, entity_copy, entities_size);
    memcpy(levels, level_copy, levels_size);
    memcpy(slots, slot_copy, slots_size);
    *projection = result;
    success = 1;
done:
    free(slot_copy);
    free(level_copy);
    free(entity_copy);
    return success;
}

int nexus_v1_bkr_continue_project_timeline(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, uint8_t *table, size_t table_size,
    unsigned *record_count)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint8_t next[NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES] = {0};
    size_t offset, records_end;
    uint32_t relative;
    unsigned count;
    if (!table || !record_count || table_size < sizeof(next) ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt))
        return 0;
    /* FUN_0602eb4c passes descriptor +0x0c to FUN_0602d5e2.
     * FUN_0602d5e2 clears 0x200 bytes at 0x06079b50 and copies
     * count eight-byte records beginning four bytes after its argument. */
    relative = ((uint32_t)payload[0x5c] << 24) |
        ((uint32_t)payload[0x5d] << 16) | ((uint32_t)payload[0x5e] << 8) | payload[0x5f];
    if (relative > receipt.declared_payload_span - 0x50U) return 0;
    offset = 0x50U + (size_t)relative;
    records_end = receipt.champion_records_offset + receipt.champion_records_bytes;
    if (offset != records_end || offset > receipt.declared_payload_span ||
        4U > receipt.declared_payload_span - offset) return 0;
    count = ((unsigned)payload[offset] << 8) | payload[offset + 1U];
    if (count > sizeof(next) / 8U ||
        (size_t)count * 8U > receipt.declared_payload_span - offset - 4U) return 0;
    memcpy(next, payload + offset + 4U, (size_t)count * 8U);
    memcpy(table, next, sizeof(next));
    *record_count = count;
    return 1;
}

int nexus_v1_bkr_continue_describe_world(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, Nexus_V1_BkrContinueWorld *world)
{
    Nexus_V1_BkrContinueWorld next = {0};
    const Nexus_V1_SaturnBkrSection *global;
    unsigned i;
    if (!world || !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size,
            &next.payload)) return 0;
    global = &next.payload.global_section;
    if (global->offset > next.payload.declared_payload_span ||
        global->bytes > next.payload.declared_payload_span - global->offset ||
        !nexus_v1_bkr_continue_project_global(payload + global->offset, global->bytes,
            &next.global) ||
        !nexus_v1_bkr_continue_project_timeline(entry, payload, payload_size,
            next.timeline, sizeof(next.timeline), &next.timeline_count)) return 0;
    for (i = 0; i < 8U; ++i) {
        const Nexus_V1_SaturnBkrSection *section = &next.payload.level_sections[i];
        const Nexus_V1_BkrLevelPart *objects;
        if (!section->bytes) continue;
        if (section->offset > next.payload.declared_payload_span ||
            section->bytes > next.payload.declared_payload_span - section->offset ||
            !nexus_v1_bkr_continue_level_layout(payload + section->offset, section->bytes,
                &next.levels[i])) return 0;
        objects = &next.levels[i].parts[8];
        if (!nexus_v1_bkr_continue_level_objects(
                payload + section->offset + objects->offset, objects->span,
                &next.objects[i])) return 0;
        next.level_mask |= 1U << i;
    }
    memcpy(next.source, payload, sizeof(next.source));
    *world = next;
    return 1;
}

int nexus_v1_bkr_continue_world_level(const Nexus_V1_BkrContinueWorld *world,
    unsigned index, const uint8_t **section, size_t *size)
{
    const Nexus_V1_SaturnBkrSection *part;
    size_t limit;
    if (!world || !section || !size || index >= 8U ||
        !(world->level_mask & (1U << index))) return 0;
    part = &world->payload.level_sections[index];
    limit = world->payload.declared_payload_span;
    if (!part->bytes || limit > sizeof(world->source) || part->offset > limit ||
        part->bytes > limit - part->offset ||
        part->bytes != world->levels[index].section_bytes) return 0;
    *section = world->source + part->offset;
    *size = part->bytes;
    return 1;
}

int nexus_v1_bkr_continue_world_project_level(const Nexus_V1_BkrContinueWorld *world,
    unsigned index, uint8_t *entities, size_t entities_size,
    uint8_t *levels, size_t levels_size, uint8_t *slots, size_t slots_size,
    Nexus_V1_BkrLevelProjection *projection)
{
    const uint8_t *section;
    size_t size;
    if (!nexus_v1_bkr_continue_world_level(world, index, &section, &size)) return 0;
    return nexus_v1_bkr_continue_project_level_tables(section, size,
        entities, entities_size, levels, levels_size, slots, slots_size, projection);
}

int nexus_v1_bkr_continue_append_object_event(uint8_t *table, size_t table_size,
    uint32_t object_flags)
{
    if (!table || table_size < NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES ||
        !object_flags || (object_flags & 3U)) return -1;
    /* FUN_060312cc calls FUN_0602d650 with (0x80, object+0x58, 0, 1).
     * The caller resolves the source pointer and owns subsequent dispatch. */
    for (size_t i = 0; i < NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES; i += 8U) {
        uint8_t *slot = table + i;
        if (slot[0]) continue;
        slot[0] = 0x80U;
        slot[1] = 0;
        project_word(slot + 2, 1U);
        slot[4] = (uint8_t)(object_flags >> 24);
        slot[5] = (uint8_t)(object_flags >> 16);
        slot[6] = (uint8_t)(object_flags >> 8);
        slot[7] = (uint8_t)object_flags;
        return 1;
    }
    return 0;
}

int nexus_v1_bkr_continue_project_row(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, unsigned champion,
    uint8_t *row, size_t row_size)
{
    static const struct { unsigned source, target, size; } copies[] = {
        {0x00,0x2c,6}, {0x06,0x32,1}, {0x07,0x1c,1}, {0x08,0x1d,1},
        {0x09,0x35,1}, {0x0c,0x5a,0x15}, {0x32,0x3e,6}, {0x2f,0x4c,1}, {0x30,0x3c,2},
        {0xd0,0x34,1}, {0xd1,0x12c,6}
    };
    static const unsigned signed_words[][2] = {
        {0x38,0x00}, {0x3a,0x04}, {0x3c,0x08}, {0x3e,0x0c},
        {0x40,0x10}, {0x42,0x14}, {0x48,0x20}, {0x4a,0x24}
    };
    static const unsigned unsigned_words[][2] = {
        {0x44,0x18}, {0x46,0x1a}, {0x4c,0x28}, {0x4e,0x2a},
        {0x50,0x44}, {0x52,0x48}, {0x54,0x4a}, {0x56,0x58}, {0xd8,0x46}
    };
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint8_t source[0xe0], next[NEXUS_SATURN_CHAMPION_STRIDE];
    size_t i;
    if (!row || row_size < sizeof(next) ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        champion >= receipt.champion_count || receipt.champion_record_stride != sizeof(source))
        return 0;
    memcpy(source, payload + receipt.champion_records_offset + champion * sizeof(source),
           sizeof(source));
    memcpy(next, row, sizeof(next));
    for (i = 0; i < sizeof(copies) / sizeof(copies[0]); ++i)
        memcpy(next + copies[i].target, source + copies[i].source, copies[i].size);
    for (i = 0; i < 2; ++i)
        project_word(next + 0x36 + i * 2, source[0x0a + i]);
    for (i = 0; i < 14; ++i) {
        unsigned value = source[0x21 + i];
        if (!(i & 1U) && value == 0xffU) value = 0xffffU;
        project_word(next + 0x110 + i * 2, (uint16_t)value);
    }
    for (i = 0; i < 10; ++i) {
        memcpy(next + 0x70 + i * 0x10, source + 0x58 + i * 4, 2);
        memcpy(next + 0x78 + i * 0x10, source + 0x5a + i * 4, 2);
        memcpy(next + 0x74 + i * 0x10, source + 0x80 + i * 8, 4);
        memcpy(next + 0x7c + i * 0x10, source + 0x84 + i * 8, 4);
    }
    for (i = 0; i < sizeof(signed_words) / sizeof(signed_words[0]); ++i) {
        const uint8_t *p = source + signed_words[i][0];
        uint8_t *q = next + signed_words[i][1];
        q[0] = q[1] = (p[0] & 0x80U) ? 0xffU : 0U;
        q[2] = p[0];
        q[3] = p[1];
    }
    for (i = 0; i < sizeof(unsigned_words) / sizeof(unsigned_words[0]); ++i)
        memcpy(next + unsigned_words[i][1], source + unsigned_words[i][0], 2);
    memcpy(row, next, sizeof(next));
    return 1;
}

int nexus_v1_bkr_continue_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_BkrContinuePose *pose)
{
    Nexus_V1_BkrContinuePose result;
    const Nexus_V1_SaturnBkrLoaderTupleReceipt *tuple;
    if (!payload || !payload->valid || !pose) return 0;
    tuple = &payload->loader_tuple;
    if (!tuple->valid || tuple->level < NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
        tuple->level >= NEXUS_MAX_LEVELS || tuple->x >= NEXUS_MAX_MAP_SIZE ||
        tuple->y >= NEXUS_MAX_MAP_SIZE) return 0;
    result.level = tuple->level;
    result.x = tuple->x;
    result.y = tuple->y;
    result.heading = tuple->heading;
    result.direction = (int)(((uint16_t)(0x8000U - tuple->heading + 0x2000U)) >> 14);
    *pose = result;
    return 1;
}

int nexus_v1_bkr_continue_position_argument(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, uint8_t *argument, size_t argument_size)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    if (!argument || argument_size < 20U ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        receipt.declared_payload_span < 0x24U) return 0;
    /* FUN_0602250e copies five longs from payload +0x10 to 06064544.
     * The position helper preserves the caller's unwritten stack bytes. */
    return nexus_v1_saturn_position_argument(payload + 0x10U, 20U,
        NEXUS_V1_RETAIL_NEW_GAME_VERTICAL_OFFSET, argument, argument_size);
}

int nexus_v1_bkr_continue_bind_game_pose(Nexus_V1_GameState *game,
    const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *payload, size_t payload_size,
    const uint8_t *stack_seed,
    size_t stack_size, const Nexus_V1_Level *level, int level_index,
    const uint8_t *dgn, size_t dgn_size)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    Nexus_V1_BkrContinuePose pose;
    uint8_t argument[20];
    if (!game || !stack_seed || stack_size < sizeof(argument) || !dgn ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        !nexus_v1_bkr_continue_resolve_pose(&receipt, level, level_index, &pose) ||
        game->current_level != pose.level || game->party_x != pose.x ||
        game->party_y != pose.y || game->party_dir != pose.direction) return 0;
    memcpy(argument, stack_seed, sizeof(argument));
    if (!nexus_v1_bkr_continue_position_argument(entry, payload, payload_size,
            argument, sizeof(argument))) return 0;
    /* The zero-index slot initializer clears the placement control byte
     * at +4 after copying the stack argument, before resolving height. */
    argument[4] = 0;
    return nexus_v1_game_bind_saturn_pose_from_level(game, dgn, dgn_size,
        argument, 16U, NEXUS_V1_RETAIL_NEW_GAME_VERTICAL_OFFSET, pose.heading);
}

int nexus_v1_bkr_continue_resolve_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    const Nexus_V1_Level *loaded_level, int loaded_level_index,
    Nexus_V1_BkrContinuePose *pose)
{
    Nexus_V1_BkrContinuePose candidate;
    if (!pose || !loaded_level ||
        !nexus_v1_bkr_continue_pose(payload, &candidate) ||
        candidate.level != loaded_level_index ||
        !nexus_v1_level_move_allowed(loaded_level, candidate.x, candidate.y,
                                     candidate.x, candidate.y)) return 0;
    *pose = candidate;
    return 1;
}

int nexus_v1_bkr_continue_project_champion_words(const uint8_t *saved, size_t saved_size,
    uint8_t *record, size_t record_size)
{
    static const unsigned offsets[] = {
        0x00, 0x04, 0x08, 0x0c, 0x10, 0x14, 0x18, 0x1a,
        0x20, 0x24, 0x28, 0x2a, 0x44, 0x48, 0x4a
    };
    uint8_t source[0x1e];
    if (!saved || saved_size < 0x56U || !record ||
        record_size < NEXUS_V1_BKR_CHAMPION_RECORD_BYTES) return 0;
    /* Read first so overlapping source and destination remain safe. */
    memcpy(source, saved + 0x38U, sizeof(source));
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        uint16_t word = bkr_word(source + 2U * i);
        unsigned target = offsets[i];
        if (i < 6U || i == 8U || i == 9U) {
            record[target] = record[target + 1U] = (word & 0x8000U) ? 0xffU : 0U;
            target += 2U;
        }
        project_word(record + target, word);
    }
    return 1;
}

static int bkr_continue_party_valid(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_ChampionPool *pool)
{
    uint32_t i, j;
    if (!payload || !payload->valid || !pool || payload->champion_count == 0 ||
        payload->champion_count > NEXUS_V1_SATURN_BKR_MAX_PARTY ||
        payload->party_leader_index >= payload->champion_count ||
        pool->party_count != (int)payload->champion_count ||
        pool->champion_count < pool->party_count ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS) return 0;
    for (i = 0; i < payload->champion_count; ++i) {
        int index = pool->party[i];
        if (index < 0 || index >= pool->champion_count) return 0;
        for (j = 0; j < i; ++j)
            if (pool->party[j] == index) return 0;
    }
    return 1;
}

int nexus_v1_bkr_continue_apply_names(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const uint8_t *rlowfix,
    size_t rlowfix_size, Nexus_V1_ChampionPool *pool)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    Nexus_V1_ChampionPool next;
    if (!pool || !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        !bkr_continue_party_valid(&receipt, pool) || receipt.champion_record_stride != 0xe0U)
        return 0;
    next = *pool;
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        const uint8_t *saved = payload + receipt.champion_records_offset +
            i * receipt.champion_record_stride;
        if (!nexus_v1_champion_set_saturn_name(&next.champions[next.party[i]],
                saved, rlowfix, rlowfix_size)) return 0;
    }
    *pool = next;
    return 1;
}

int nexus_v1_bkr_continue_apply_portraits(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload, Nexus_V1_ChampionPool *pool)
{
    uint32_t i;
    if (!bkr_continue_party_valid(payload, pool)) return 0;
    for (i = 0; i < payload->champion_count; ++i)
        if (payload->champion_face_index[i] >= NEXUS_FACE_BIN_PORTRAIT_COUNT) return 0;
    for (i = 0; i < payload->champion_count; ++i)
        pool->champions[pool->party[i]].portrait_index = payload->champion_face_index[i];
    return 1;
}

int nexus_v1_bkr_continue_apply_vitals(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload, Nexus_V1_ChampionPool *pool)
{
    uint32_t i;
    if (!bkr_continue_party_valid(payload, pool)) return 0;
    for (i = 0; i < payload->champion_count; ++i) {
        Nexus_V1_Champion *champion = &pool->champions[pool->party[i]];
        champion->health = payload->champion_health_current[i];
        champion->max_health = payload->champion_max_health[i];
        champion->mana = payload->champion_mana_current[i];
        champion->max_mana = payload->champion_max_mana[i];
        champion->stamina = payload->champion_stamina_current[i];
        champion->max_stamina = payload->champion_stamina_max[i];
    }
    pool->leader_index = (int)payload->party_leader_index;
    return 1;
}

int nexus_v1_bkr_continue_apply_statistics(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, Nexus_V1_ChampionPool *pool)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint8_t values[NEXUS_V1_SATURN_BKR_MAX_PARTY][7];
    if (!nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        !bkr_continue_party_valid(&receipt, pool) || receipt.champion_record_stride != 0xe0U)
        return 0;
    /* The importer copies 21 bytes from record +0x0c to runtime +0x5a.
     * The New Game initializer writes the PLRD statistics to the same
     * seven triples, in PLRD order. The current value is byte 1 of
     * each triple, following the Dungeon Master statistic layout. */
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        const uint8_t *record = payload + receipt.champion_records_offset +
            i * receipt.champion_record_stride;
        for (unsigned j = 0; j < 7; ++j) values[i][j] = record[0x0dU + j * 3U];
    }
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        Nexus_V1_Champion *c = &pool->champions[pool->party[i]];
        c->luck = values[i][0];
        c->strength = values[i][1];
        c->dexterity = values[i][2];
        c->wisdom = values[i][3];
        c->vitality = values[i][4];
        c->anti_magic = values[i][5];
        c->anti_fire = values[i][6];
    }
    return 1;
}

int nexus_v1_bkr_continue_apply_items(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, Nexus_V1_ChampionPool *pool)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    int items[NEXUS_V1_SATURN_BKR_MAX_PARTY][7];
    if (!nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        !bkr_continue_party_valid(&receipt, pool) || receipt.champion_record_stride != 0xe0U)
        return 0;
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        const uint8_t *record = payload + receipt.champion_records_offset +
            i * receipt.champion_record_stride + 0x21U;
        for (unsigned j = 0; j < 7; ++j) {
            if (record[j * 2U + 1U] != 0) return 0;
            items[i][j] = record[j * 2U] == 0xffU ? -1 : record[j * 2U];
        }
    }
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        Nexus_V1_Champion *c = &pool->champions[pool->party[i]];
        for (unsigned j = 0; j < NEXUS_SLOT_COUNT; ++j) c->slots[j] = -1;
        for (unsigned j = 0; j < 7U; ++j)
            c->slots[nexus_v1_saturn_equipment_slot(j)] = items[i][j];
        nexus_champion_recalc_load(c);
    }
    return 1;
}

int nexus_v1_bkr_continue_apply_party_pose(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const Nexus_V1_Level *loaded_level,
    int loaded_level_index, Nexus_V1_ChampionPool *pool, Nexus_V1_BkrContinuePose *pose)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    Nexus_V1_ChampionPool next_pool;
    Nexus_V1_BkrContinuePose next_pose;
    if (!pool || !pose ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        !nexus_v1_bkr_continue_resolve_pose(&receipt, loaded_level, loaded_level_index, &next_pose))
        return 0;
    next_pool = *pool;
    if (!nexus_v1_bkr_continue_apply_statistics(entry, payload, payload_size, &next_pool) ||
        !nexus_v1_bkr_continue_apply_items(entry, payload, payload_size, &next_pool) ||
        !nexus_v1_bkr_continue_apply_portraits(&receipt, &next_pool) ||
        !nexus_v1_bkr_continue_apply_vitals(&receipt, &next_pool)) return 0;
    /* The retail leader selector skips zero-health records. Rebuild the
     * host liveness flag from the loaded health, including dead members. */
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        Nexus_V1_Champion *c = &next_pool.champions[next_pool.party[i]];
        c->alive = c->health != 0;
    }
    *pool = next_pool;
    *pose = next_pose;
    return 1;
}

int nexus_v1_bkr_continue_apply_party(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const Nexus_V1_Level *level, int level_index, Nexus_V1_ChampionPool *pool,
    Nexus_V1_BkrContinuePose *pose)
{
    Nexus_V1_ChampionPool next_pool;
    Nexus_V1_BkrContinuePose next_pose;
    if (!pool || !pose) return 0;
    next_pool = *pool;
    if (!nexus_v1_bkr_continue_apply_party_pose(entry, payload, payload_size,
            level, level_index, &next_pool, &next_pose) ||
        !nexus_v1_bkr_continue_apply_names(entry, payload, payload_size,
            rlowfix, rlowfix_size, &next_pool)) return 0;
    *pool = next_pool;
    *pose = next_pose;
    return 1;
}

int nexus_v1_bkr_continue_load_party(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const Nexus_V1_Level *level, int level_index, Nexus_V1_BkrContinueParty *party)
{
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    Nexus_V1_BkrContinueParty next = {0};
    unsigned base;
    if (!party || !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        receipt.champion_record_stride != NEXUS_V1_BKR_CHAMPION_SAVE_BYTES ||
        !nexus_v1_champions_init_from_rlowfix(&next.pool, rlowfix, rlowfix_size)) return 0;
    base = (unsigned)next.pool.champion_count;
    if (base > NEXUS_MAX_CHAMPIONS ||
        receipt.champion_count > NEXUS_MAX_CHAMPIONS - base) return 0;
    next.pool.party_count = (int)receipt.champion_count;
    next.pool.champion_count += (int)receipt.champion_count;
    next.record_count = receipt.champion_count;
    for (unsigned i = 0; i < receipt.champion_count; ++i) {
        next.pool.party[i] = (int)(base + i);
        memcpy(next.records[i], payload + receipt.champion_records_offset +
            i * receipt.champion_record_stride, NEXUS_V1_BKR_CHAMPION_SAVE_BYTES);
        /* These are save records, never selectable New Game mirror rows. */
        next.pool.champions[base + i].primary_class = NEXUS_CLASS_COUNT;
    }
    if (!nexus_v1_bkr_continue_apply_party(entry, payload, payload_size, rlowfix,
            rlowfix_size, level, level_index, &next.pool, &next.pose)) return 0;
    *party = next;
    return 1;
}
