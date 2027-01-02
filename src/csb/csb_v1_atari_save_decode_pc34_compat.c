#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_dungeon_tail_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

enum {
    CSB_BLOCK1_BYTES = 256,
    CSB_BLOCK2_BYTES = 256,
    CSB_BLOCK3_BYTES = 128,
    CSB_ITEM16_BYTES = 16,
    CSB_CHARACTER_BYTES = 3328,
    CSB_COMPACT_CHARACTER_BYTES = 1408,
    CSB_CHARACTER_RECORD_BYTES = 800,
    CSB_CHARACTER_PORTRAIT_OFFSET = 336,
    CSB_COMPACT_CHARACTER_RECORD_BYTES = 320,
    CSB_SOURCE_PORTRAIT_COUNT = 4,
    CSB_SOURCE_PORTRAIT_STRIDE_BYTES = 16,
    CSB_SOURCE_PORTRAIT_HEIGHT = 29,
    CSB_TIMER_BYTES = 10,
    CSB_TIMER_QUEUE_BYTES = 2,
    CSB_BLOCK1_BLOCK2_KEY_OFFSET = 58,
    CSB_BLOCK2_BLOCK3_KEY_WORD = 28,
    CSB_BLOCK2_ITEM16_KEY_WORD = 29,
    CSB_BLOCK2_CHARACTER_KEY_WORD = 30,
    CSB_BLOCK2_TIMER_KEY_WORD = 31,
    CSB_BLOCK2_TIMER_QUEUE_KEY_WORD = 32,
    CSB_BLOCK2_BLOCK3_CHECKSUM_WORD = 44,
    CSB_BLOCK2_ITEM16_CHECKSUM_WORD = 45,
    CSB_BLOCK2_CHARACTER_CHECKSUM_WORD = 46,
    CSB_BLOCK2_TIMER_CHECKSUM_WORD = 47,
    CSB_BLOCK2_TIMER_QUEUE_CHECKSUM_WORD = 48,
    CSB_BLOCK2_FORMAT_WORD = 22,
    CSB_BLOCK2_SAVE_AND_PLAY_WORD = 25,
    CSB_BLOCK2_GAME_ID_WORD = 26,
    CSB_BLOCK2_PLATFORM_WORD = 60,
    CSB_BLOCK2_DUNGEON_ID_WORD = 61,
    CSB_PLATFORM_ATARI_ST = 1,
    CSB_PLATFORM_AMIGA = 3,
    CSB_BLOCK3_TIMER_COUNT_WORD = 12,
    CSB_BLOCK3_FIRST_UNUSED_TIMER_WORD = 13,
    CSB_BLOCK3_ITEM16_COUNT_WORD = 15,
    CSB_BLOCK3_TIMER_CAPACITY_WORD = 14,
    CSB_BLOCK3_ITEM16_CAPACITY_WORD = 23
};

static size_t csb_initial_word_bytes(const uint8_t *bytes, size_t size)
{
    /* DMWeb Saved Game Files: these words occur only in original Amiga
     * Utility Disk (0xDEAD) and X68000 / multilingual campaign (0x5223)
     * saves and are explicitly ignored by the original loader. */
    if (bytes && size >= 2u &&
        ((bytes[0] == 0xdeu && bytes[1] == 0xadu) ||
         (bytes[0] == 0x52u && bytes[1] == 0x23u))) {
        return 2u;
    }
    return 0u;
}

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static void write_be16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static uint16_t block1_checksum(const uint8_t *block)
{
    uint16_t sum = 0;
    size_t i;
    for (i = 0; i < CSB_BLOCK1_BYTES; i += 8) {
        sum = (uint16_t)(sum + read_be16(block + i));
        sum ^= read_be16(block + i + 2);
        sum = (uint16_t)(sum - read_be16(block + i + 4));
        sum ^= read_be16(block + i + 6);
    }
    return sum;
}

/* DMWeb's word-oriented save encryption, preserving the source endian. */
static uint16_t decrypt_words(const uint8_t *input, size_t size,
                              uint16_t key, uint16_t *output)
{
    uint16_t temporary = key;
    uint16_t checksum = key;
    size_t count = size / 2u;
    size_t i;
    for (i = 0; i < count; ++i) {
        uint16_t encrypted = read_be16(input + i * 2u);
        checksum = (uint16_t)(checksum + encrypted);
        uint16_t plain = (uint16_t)(encrypted ^ temporary);
        if (output) output[i] = plain;
        checksum = (uint16_t)(checksum + plain);
        temporary = (uint16_t)(temporary + count - i);
    }
    return checksum;
}

/* DMWeb's encryption stream is symmetric only at the word-XOR level. The
 * checksum is calculated over the encrypted and plain words in source order,
 * so writing must explicitly rebuild the stream rather than XORing bytes. */
static uint16_t encrypt_words(const uint16_t *input, size_t size,
                              uint16_t key, uint8_t *output)
{
    uint16_t temporary = key;
    uint16_t checksum = key;
    size_t count = size / 2u;
    size_t i;

    for (i = 0; i < count; ++i) {
        uint16_t encrypted = (uint16_t)(input[i] ^ temporary);
        write_be16(output + i * 2u, encrypted);
        checksum = (uint16_t)(checksum + encrypted);
        checksum = (uint16_t)(checksum + input[i]);
        temporary = (uint16_t)(temporary + count - i);
    }
    return checksum;
}

static int add_size(size_t *offset, size_t count, size_t unit, size_t limit)
{
    if (count > (limit - *offset) / unit) return 0;
    *offset += count * unit;
    return 1;
}

static void copy_text(char *dst, size_t dst_size, const uint8_t *src, size_t src_size)
{
    size_t count = src_size;
    if (!dst || dst_size == 0u || !src) return;
    while (count > 0u && (src[count - 1u] == 0u || src[count - 1u] == ' ')) --count;
    if (count >= dst_size) count = dst_size - 1u;
    memcpy(dst, src, count);
    dst[count] = '\0';
}

/* ReDMCSB PORTRAIT.C F0515/F0516 transpose four Amiga bitplanes
 * into ST words on disk and back. The host portrait uses packed pixels,
 * with the left pixel in the high nibble. A 32x29 portrait has 116 bytes
 * per plane and 464 bytes in either representation. */
static void csb_v1_amiga_portrait_from_st(const uint8_t *source,
                                          uint8_t *packed)
{
    size_t x, y, plane;
    for (y = 0u; y < 29u; ++y) {
        for (x = 0u; x < 32u; ++x) {
            uint8_t color = 0u;
            for (plane = 0u; plane < 4u; ++plane) {
                size_t offset = y * 16u + (x / 16u) * 8u + plane * 2u +
                                (x % 16u) / 8u;
                if (source[offset] & (uint8_t)(0x80u >> (x & 7u)))
                    color |= (uint8_t)(1u << plane);
            }
            if ((x & 1u) == 0u) packed[y * 16u + x / 2u] = (uint8_t)(color << 4);
            else packed[y * 16u + x / 2u] |= color;
        }
    }
}

static void csb_v1_amiga_portrait_to_st(const uint8_t *packed,
                                        uint8_t *destination)
{
    size_t x, y, plane;
    memset(destination, 0, 464u);
    for (y = 0u; y < 29u; ++y) {
        for (x = 0u; x < 32u; ++x) {
            uint8_t pair = packed[y * 16u + x / 2u];
            uint8_t color = (uint8_t)((x & 1u) ? pair & 15u : pair >> 4);
            for (plane = 0u; plane < 4u; ++plane) {
                if (color & (1u << plane)) {
                    size_t offset = y * 16u + (x / 16u) * 8u + plane * 2u +
                                    (x % 16u) / 8u;
                    destination[offset] |= (uint8_t)(0x80u >> (x & 7u));
                }
            }
        }
    }
}

const char *csb_v1_atari_save_decode_source_evidence_pc34_compat(void)
{
    return
        "DMWeb Saved Game Files: CSB MINI.DAT is a native saved game\n"
        "DMWeb Saved Game Files: big-endian encryption/checksum algorithm\n"
        "DMWeb GAMEBLOCK1/GAMEBLOCK2: CSB block offsets and capacities\n"
        "ReDMCSB LOADSAVE.C F0435: source save data owns dungeon handoff\n";
}

int csb_v1_atari_save_decode_pc34_compat(const uint8_t *bytes,
                                         size_t size,
                                         CSB_V1_AtariSaveInfo *out_info)
{
    uint16_t block2[CSB_BLOCK2_BYTES / 2u];
    uint16_t block3[CSB_BLOCK3_BYTES / 2u];
    size_t offset;
    size_t item16_bytes;
    size_t timer_bytes;
    size_t queue_bytes;
    size_t initial_bytes;
    uint16_t initial_magic;
    size_t character_bytes;
    size_t character_record_bytes;
    size_t portrait_bytes;
    int compact;
    uint16_t key;
    uint16_t checksum;

    if (!bytes || !out_info) return CSB_V1_ATARI_SAVE_ERR_NULL;
    memset(out_info, 0, sizeof(*out_info));
    initial_bytes = csb_initial_word_bytes(bytes, size);
    initial_magic = initial_bytes ? read_be16(bytes) : 0u;
    if (size < initial_bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES +
                   CSB_BLOCK3_BYTES) {
        return CSB_V1_ATARI_SAVE_ERR_TRUNCATED;
    }

    bytes += initial_bytes;
    size -= initial_bytes;
    key = read_be16(bytes + CSB_BLOCK1_BLOCK2_KEY_OFFSET);
    (void)decrypt_words(bytes + CSB_BLOCK1_BYTES, CSB_BLOCK2_BYTES, key, block2);
    {
        uint16_t plaintext_sum = 0;
        size_t i;
        for (i = 0; i < 128u; ++i) plaintext_sum = (uint16_t)(plaintext_sum + block2[i]);
        if (block1_checksum(bytes) != plaintext_sum) {
            return CSB_V1_ATARI_SAVE_ERR_BLOCK2_CHECKSUM;
        }
    }

    /* The Amiga Utility Disk's first English release writes MINI.DAT without
     * any initial word. The header's Platform (LOADSAVE.C F0433:1607) tells
     * its compact 320-byte champions from the Atari ST's 800-byte ones. */
    compact = initial_bytes != 0u ||
        block2[CSB_BLOCK2_PLATFORM_WORD] == CSB_PLATFORM_AMIGA;
    character_bytes = compact ? CSB_COMPACT_CHARACTER_BYTES
                                    : CSB_CHARACTER_BYTES;
    character_record_bytes = compact ? CSB_COMPACT_CHARACTER_RECORD_BYTES
                                           : CSB_CHARACTER_RECORD_BYTES;
    /* ReDMCSB LOADSAVE.C F0435:2800-2816 reads four native 32x29 portrait
     * bitmaps after the encrypted party/events/timeline sections for Amiga
     * and X68000 saves. Width 32 aligns to 16-pixel Amiga or 2-pixel X68000
     * rows alike, yielding 16 bytes x 29 rows per portrait. */
    portrait_bytes = compact
        ? CSB_SOURCE_PORTRAIT_COUNT * CSB_SOURCE_PORTRAIT_STRIDE_BYTES *
              CSB_SOURCE_PORTRAIT_HEIGHT
        : 0u;

    checksum = decrypt_words(bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES,
                             CSB_BLOCK3_BYTES,
                             block2[CSB_BLOCK2_BLOCK3_KEY_WORD], block3);
    if (checksum != block2[CSB_BLOCK2_BLOCK3_CHECKSUM_WORD]) {
        return CSB_V1_ATARI_SAVE_ERR_BLOCK3_CHECKSUM;
    }

    if (block3[CSB_BLOCK3_ITEM16_CAPACITY_WORD] > 1024u ||
        block3[CSB_BLOCK3_TIMER_CAPACITY_WORD] > 4096u ||
        block3[CSB_BLOCK3_ITEM16_COUNT_WORD] > block3[CSB_BLOCK3_ITEM16_CAPACITY_WORD] ||
        block3[CSB_BLOCK3_TIMER_COUNT_WORD] > block3[CSB_BLOCK3_TIMER_CAPACITY_WORD]) {
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }

    item16_bytes = (size_t)block3[CSB_BLOCK3_ITEM16_CAPACITY_WORD] * CSB_ITEM16_BYTES;
    timer_bytes = (size_t)block3[CSB_BLOCK3_TIMER_CAPACITY_WORD] * CSB_TIMER_BYTES;
    queue_bytes = (size_t)block3[CSB_BLOCK3_TIMER_CAPACITY_WORD] * CSB_TIMER_QUEUE_BYTES;
    offset = CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES;
    if (!add_size(&offset, item16_bytes, 1u, size) ||
        !add_size(&offset, character_bytes, 1u, size) ||
        !add_size(&offset, timer_bytes, 1u, size) ||
        !add_size(&offset, queue_bytes, 1u, size) ||
        !add_size(&offset, portrait_bytes, 1u, size)) {
        return CSB_V1_ATARI_SAVE_ERR_TRUNCATED;
    }

    /* Validate encrypted sections before exposing the unencrypted dungeon. */
    checksum = decrypt_words(bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES,
                             item16_bytes, block2[CSB_BLOCK2_ITEM16_KEY_WORD], NULL);
    if (checksum != block2[CSB_BLOCK2_ITEM16_CHECKSUM_WORD]) return CSB_V1_ATARI_SAVE_ERR_ITEM16_CHECKSUM;
    checksum = decrypt_words(bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES + item16_bytes,
                             character_bytes, block2[CSB_BLOCK2_CHARACTER_KEY_WORD], NULL);
    if (checksum != block2[CSB_BLOCK2_CHARACTER_CHECKSUM_WORD]) return CSB_V1_ATARI_SAVE_ERR_CHARACTER_CHECKSUM;
    checksum = decrypt_words(bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES + item16_bytes + character_bytes,
                             timer_bytes, block2[CSB_BLOCK2_TIMER_KEY_WORD], NULL);
    if (checksum != block2[CSB_BLOCK2_TIMER_CHECKSUM_WORD]) return CSB_V1_ATARI_SAVE_ERR_TIMER_CHECKSUM;
    checksum = decrypt_words(bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES + item16_bytes + character_bytes + timer_bytes,
                             queue_bytes, block2[CSB_BLOCK2_TIMER_QUEUE_KEY_WORD], NULL);
    if (checksum != block2[CSB_BLOCK2_TIMER_QUEUE_CHECKSUM_WORD]) return CSB_V1_ATARI_SAVE_ERR_TIMER_QUEUE_CHECKSUM;

    out_info->game_time = ((uint32_t)block3[0] << 16) | block3[1];
    out_info->random_seed = ((uint32_t)block3[2] << 16) | block3[3];
    out_info->leader_hand_thing = (int16_t)block3[4];
    out_info->champion_count = (int16_t)block3[5];
    out_info->party_x = (int16_t)block3[6];
    out_info->party_y = (int16_t)block3[7];
    out_info->party_direction = (int16_t)block3[8];
    out_info->party_map_index = (int16_t)block3[9];
    out_info->timer_count = (int16_t)block3[CSB_BLOCK3_TIMER_COUNT_WORD];
    out_info->item16_count = (int16_t)block3[CSB_BLOCK3_ITEM16_COUNT_WORD];
    out_info->timer_capacity = (int16_t)block3[CSB_BLOCK3_TIMER_CAPACITY_WORD];
    out_info->item16_capacity = (int16_t)block3[CSB_BLOCK3_ITEM16_CAPACITY_WORD];
    /* ReDMCSB LOADSAVE.C F0435 restores these GAMEBLOCK words before
     * returning to the loop. The two longs retain their full bit patterns. */
    out_info->last_monster_attack_time = ((uint32_t)block3[16] << 16) | block3[17];
    out_info->last_party_move_time = ((uint32_t)block3[18] << 16) | block3[19];
    out_info->party_move_disable_timer = block3[20];
    out_info->word11712 = block3[21];
    out_info->word11714 = block3[22];
    out_info->initial_word_bytes = initial_bytes;
    out_info->initial_word_magic = initial_magic;
    out_info->platform = block2[CSB_BLOCK2_PLATFORM_WORD];
    out_info->dungeon_id = block2[CSB_BLOCK2_DUNGEON_ID_WORD];
    out_info->character_data_bytes = character_bytes;
    out_info->character_record_bytes = character_record_bytes;
    out_info->portrait_data_bytes = portrait_bytes;
    out_info->dungeon_offset = initial_bytes + offset;
    out_info->dungeon_size = size - offset;
    return CSB_V1_ATARI_SAVE_OK;
}

int csb_v1_atari_save_decode_timeline_pc34_compat(
    const uint8_t *bytes, size_t size, struct DM1_EventQueue_V1 *out_queue)
{
    CSB_V1_AtariSaveInfo info;
    struct DM1_EventQueue_V1 queue;
    uint16_t block2[CSB_BLOCK2_BYTES / 2u];
    uint16_t events[DM1_EVENT_MAX_COUNT * (CSB_TIMER_BYTES / 2u)];
    uint16_t timeline[DM1_EVENT_MAX_COUNT];
    uint8_t seen[DM1_EVENT_MAX_COUNT] = { 0 };
    size_t base, event_offset, capacity, count, i;
    int last_free = -1;

    if (!bytes || !out_queue) return CSB_V1_ATARI_SAVE_ERR_NULL;
    if (csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
        CSB_V1_ATARI_SAVE_OK) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    if (info.timer_capacity <= 0 || info.timer_capacity > DM1_EVENT_MAX_COUNT ||
        info.timer_count < 0) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    capacity = (size_t)info.timer_capacity;
    count = (size_t)info.timer_count;
    base = info.initial_word_bytes;
    event_offset = base + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES +
        (size_t)info.item16_capacity * CSB_ITEM16_BYTES + info.character_data_bytes;
    (void)decrypt_words(bytes + base + CSB_BLOCK1_BYTES, CSB_BLOCK2_BYTES,
                        read_be16(bytes + base + CSB_BLOCK1_BLOCK2_KEY_OFFSET), block2);
    (void)decrypt_words(bytes + event_offset, capacity * CSB_TIMER_BYTES,
                        block2[CSB_BLOCK2_TIMER_KEY_WORD], events);
    (void)decrypt_words(bytes + event_offset + capacity * CSB_TIMER_BYTES,
                        capacity * CSB_TIMER_QUEUE_BYTES,
                        block2[CSB_BLOCK2_TIMER_QUEUE_KEY_WORD], timeline);

    memset(&queue, 0, sizeof(queue));
    queue.gameTick = info.game_time;
    queue.maxEvents = (int)capacity;
    queue.eventCount = (int)count;
    /* Atari's 800-byte CHAMPION records identify S12/S13. F0234
     * compares the full Type_Priority word, and F0238 scans for the
     * lowest unused slot. The Amiga editions compare the same way
     * (TIMELINE.C F0234, MEDIA331 lists A31E to A35M; only I34E/I34M
     * use MEDIA707), but take unused slots from a chain. */
    int atari = info.character_record_bytes == 800u;
    queue.orderingPolicy = atari ? DM1_EVENT_ORDER_MEDIA203_STRICT
                                : DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN;
    queue.pc34FreeListValid = !atari;
    queue.allocationHistoryPresent = 1;
    queue.firstUnusedIndex = DM1_EVENT_FREE_SLOT_END;
    for (i = 0u; i < count; ++i) {
        size_t slot = timeline[i];
        if (slot >= capacity || seen[slot] ||
            (events[slot * 5u + 2u] >> 8) == DM1_EVENT_NONE)
            return CSB_V1_ATARI_SAVE_ERR_COUNTS;
        seen[slot] = 1u;
        queue.timeline[i] = (uint16_t)slot;
    }
    for (i = 0u; i < capacity; ++i) {
        const uint16_t *words = events + i * 5u;
        struct DM1_Event_V1 *event = &queue.events[i];
        unsigned type = words[2] >> 8;
        if (!type) {
            if (seen[i]) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
            if (last_free < 0) queue.firstUnusedIndex = (int)i;
            else if (!atari) queue.pc34FreeNext[last_free] = (uint16_t)i;
            queue.pc34FreeNext[i] = DM1_EVENT_FREE_SLOT_END;
            last_free = (int)i;
            if (!atari) continue;
        } else if (!seen[i] || type > 83u) {
            return CSB_V1_ATARI_SAVE_ERR_COUNTS;
        }
        /* F0237 only clears Type. Preserve the remaining unused words
         * when writing the native Atari event array back. */
        event->map_time = ((uint32_t)words[0] << 16) | words[1];
        event->type = (uint8_t)type;
        event->priority = (uint8_t)words[2];
        event->b_mapX = (uint8_t)(words[3] >> 8);
        event->b_mapY = (uint8_t)words[3];
        event->c_cell = (uint8_t)(words[4] >> 8);
        event->c_effect = (uint8_t)words[4];
    }
    if (queue.firstUnusedIndex == DM1_EVENT_FREE_SLOT_END)
        queue.firstUnusedIndex = (int)capacity;
    *out_queue = queue;
    return CSB_V1_ATARI_SAVE_OK;
}

int csb_v1_atari_save_patch_timeline_pc34_compat(
    uint8_t *bytes, size_t size, const struct DM1_EventQueue_V1 *queue)
{
    CSB_V1_AtariSaveInfo info;
    struct DM1_EventQueue_V1 verified;
    uint16_t block2[CSB_BLOCK2_BYTES / 2u], block3[CSB_BLOCK3_BYTES / 2u];
    uint16_t events[DM1_EVENT_MAX_COUNT * (CSB_TIMER_BYTES / 2u)];
    uint16_t timeline[DM1_EVENT_MAX_COUNT];
    uint8_t seen[DM1_EVENT_MAX_COUNT] = { 0 };
    uint16_t block2_sum = 0u, header_base;
    size_t base, offset, capacity, i;
    int free_slot;

    if (!bytes || !queue) return CSB_V1_ATARI_SAVE_ERR_NULL;
    if (csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
            CSB_V1_ATARI_SAVE_OK || info.timer_capacity <= 0 ||
        info.timer_capacity > DM1_EVENT_MAX_COUNT ||
        queue->maxEvents != info.timer_capacity || queue->eventCount < 0 ||
        queue->eventCount > queue->maxEvents ||
        (info.character_record_bytes == 800u
            ? queue->orderingPolicy != DM1_EVENT_ORDER_MEDIA203_STRICT
            : !queue->pc34FreeListValid))
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    capacity = (size_t)queue->maxEvents;
    for (i = 0u; i < (size_t)queue->eventCount; ++i) {
        size_t slot = queue->timeline[i];
        if (slot >= capacity || seen[slot] || !queue->events[slot].type ||
            queue->events[slot].type > 83u) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
        seen[slot] = 1u;
    }
    if (info.character_record_bytes == 800u) {
        /* Atari F0238 scans from FirstUnusedEventIndex. The saved slot
         * array, not a PC-style linked list, owns the free entries. */
        free_slot = queue->maxEvents;
        for (i = 0u; i < capacity; ++i) {
            if (!seen[i]) {
                if (queue->events[i].type) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
                if (free_slot == queue->maxEvents) free_slot = (int)i;
            }
        }
        if (queue->firstUnusedIndex != free_slot)
            return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    } else {
        free_slot = queue->firstUnusedIndex;
        while (free_slot != DM1_EVENT_FREE_SLOT_END) {
            if (free_slot < 0 || (size_t)free_slot >= capacity || seen[free_slot] ||
                queue->events[free_slot].type) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
            seen[free_slot] = 2u;
            free_slot = queue->pc34FreeNext[free_slot];
        }
        for (i = 0u; i < capacity; ++i)
            if (!seen[i]) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }

    base = info.initial_word_bytes;
    offset = base + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES +
        (size_t)info.item16_capacity * CSB_ITEM16_BYTES + info.character_data_bytes;
    (void)decrypt_words(bytes + base + CSB_BLOCK1_BYTES, CSB_BLOCK2_BYTES,
                        read_be16(bytes + base + CSB_BLOCK1_BLOCK2_KEY_OFFSET), block2);
    (void)decrypt_words(bytes + base + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES,
                        CSB_BLOCK3_BYTES, block2[CSB_BLOCK2_BLOCK3_KEY_WORD], block3);
    (void)decrypt_words(bytes + offset, capacity * CSB_TIMER_BYTES,
                        block2[CSB_BLOCK2_TIMER_KEY_WORD], events);
    (void)decrypt_words(bytes + offset + capacity * CSB_TIMER_BYTES,
                        capacity * CSB_TIMER_QUEUE_BYTES,
                        block2[CSB_BLOCK2_TIMER_QUEUE_KEY_WORD], timeline);
    for (i = 0u; i < capacity; ++i) {
        uint16_t *words = events + i * 5u;
        const struct DM1_Event_V1 *event = &queue->events[i];
        if (info.character_record_bytes != 800u && seen[i] == 2u) {
            words[0] = queue->pc34FreeNext[i];
            words[2] &= 0x00ffu;
        } else {
            words[0] = (uint16_t)(event->map_time >> 16);
            words[1] = (uint16_t)event->map_time;
            words[2] = (uint16_t)(((uint16_t)event->type << 8) | event->priority);
            words[3] = (uint16_t)(((uint16_t)event->b_mapX << 8) | event->b_mapY);
            words[4] = (uint16_t)(((uint16_t)event->c_cell << 8) | event->c_effect);
        }
    }
    memcpy(timeline, queue->timeline, (size_t)queue->eventCount * sizeof(timeline[0]));
    block3[CSB_BLOCK3_TIMER_COUNT_WORD] = (uint16_t)queue->eventCount;
    block3[CSB_BLOCK3_FIRST_UNUSED_TIMER_WORD] = (uint16_t)queue->firstUnusedIndex;
    block2[CSB_BLOCK2_TIMER_CHECKSUM_WORD] = encrypt_words(
        events, capacity * CSB_TIMER_BYTES, block2[CSB_BLOCK2_TIMER_KEY_WORD], bytes + offset);
    block2[CSB_BLOCK2_TIMER_QUEUE_CHECKSUM_WORD] = encrypt_words(
        timeline, capacity * CSB_TIMER_QUEUE_BYTES, block2[CSB_BLOCK2_TIMER_QUEUE_KEY_WORD],
        bytes + offset + capacity * CSB_TIMER_BYTES);
    block2[CSB_BLOCK2_BLOCK3_CHECKSUM_WORD] = encrypt_words(
        block3, CSB_BLOCK3_BYTES, block2[CSB_BLOCK2_BLOCK3_KEY_WORD],
        bytes + base + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES);
    for (i = 0u; i < CSB_BLOCK2_BYTES / 2u; ++i)
        block2_sum = (uint16_t)(block2_sum + block2[i]);
    (void)encrypt_words(block2, CSB_BLOCK2_BYTES,
        read_be16(bytes + base + CSB_BLOCK1_BLOCK2_KEY_OFFSET),
        bytes + base + CSB_BLOCK1_BYTES);
    write_be16(bytes + base + CSB_BLOCK1_BYTES - 2u, 0u);
    header_base = block1_checksum(bytes + base);
    write_be16(bytes + base + CSB_BLOCK1_BYTES - 2u, (uint16_t)(header_base ^ block2_sum));
    return csb_v1_atari_save_decode_timeline_pc34_compat(bytes, size, &verified);
}

int csb_v1_atari_save_decode_party_pc34_compat(
    const uint8_t *bytes, size_t size, CSB_V1_PartyState *out_party,
    CSB_V1_AtariSaveInfo *out_info)
{
    CSB_V1_AtariSaveInfo info;
    uint16_t block2[128];
    uint16_t block3[CSB_BLOCK3_BYTES / 2u];
    uint16_t character_words[CSB_CHARACTER_BYTES / 2u];
    uint8_t characters[CSB_CHARACTER_BYTES];
    size_t character_offset;
    int i;
    static const int k_source_stat_to_firestaff[CSB_V1_STAT_COUNT] = { 6, 0, 1, 2, 3, 4, 5 };

    if (!out_party) return CSB_V1_ATARI_SAVE_ERR_NULL;
    if (csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) != CSB_V1_ATARI_SAVE_OK) {
        return CSB_V1_ATARI_SAVE_ERR_BLOCK2_CHECKSUM;
    }
    if (info.champion_count < 1 || info.champion_count > CSB_V1_MAX_CHAMPIONS) {
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }
    bytes += info.initial_word_bytes;
    (void)decrypt_words(bytes + CSB_BLOCK1_BYTES, CSB_BLOCK2_BYTES,
                        read_be16(bytes + CSB_BLOCK1_BLOCK2_KEY_OFFSET), block2);
    (void)decrypt_words(bytes + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES,
                        CSB_BLOCK3_BYTES, block2[CSB_BLOCK2_BLOCK3_KEY_WORD], block3);
    character_offset = CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES +
                       (size_t)info.item16_capacity * CSB_ITEM16_BYTES;
    if (info.initial_word_bytes > size || character_offset > size - info.initial_word_bytes ||
        info.character_data_bytes > size - info.initial_word_bytes - character_offset) {
        return CSB_V1_ATARI_SAVE_ERR_TRUNCATED;
    }
    (void)decrypt_words(bytes + character_offset, info.character_data_bytes,
                        block2[CSB_BLOCK2_CHARACTER_KEY_WORD], character_words);
    for (i = 0; i < (int)(info.character_data_bytes / 2u); ++i) {
        characters[(size_t)i * 2u] = (uint8_t)(character_words[i] >> 8);
        characters[(size_t)i * 2u + 1u] = (uint8_t)character_words[i];
    }

    memset(out_party, 0, sizeof(*out_party));
    out_party->ChampionCount = info.champion_count;
    out_party->PartyDirection = info.party_direction & 3;
    out_party->PartyMapX = info.party_x;
    out_party->PartyMapY = info.party_y;
    out_party->LeaderHandThing = (uint16_t)info.leader_hand_thing;
    out_party->LeaderIndex = block3[10] < info.champion_count ? (int)block3[10] : -1;
    out_party->MagicCasterIndex = block3[11] < info.champion_count ? (int)block3[11] : -1;
    /* PARTY_INFO follows all four native CHAMPION records, even when
     * fewer champions are present. The decrypted bytes are source order. */
    out_party->MagicalLightAmount = (int16_t)read_be16(
        characters + 4u * info.character_record_bytes);
    out_party->ShieldDefense = (int16_t)read_be16(
        characters + 4u * info.character_record_bytes + 4u);
    out_party->FireShieldDefense = (int16_t)read_be16(
        characters + 4u * info.character_record_bytes + 6u);
    out_party->SpellShieldDefense = (int16_t)read_be16(
        characters + 4u * info.character_record_bytes + 8u);
    out_party->Event73CountThievesEye =
        characters[4u * info.character_record_bytes + 2u];
    out_party->Event71CountInvisibility =
        characters[4u * info.character_record_bytes + 86u];
    {
        const uint8_t *tail = characters + 4u * info.character_record_bytes;
        out_party->ScentStateValid = 1u;
        out_party->Event79CountFootprints = tail[3u];
        out_party->ScentCount = tail[10u];
        out_party->FreezeLifeTicks = tail[11u];
        out_party->FirstScentIndex = tail[12u];
        out_party->LastScentIndex = tail[13u];
        for (i = 0; i < 24; ++i) {
            out_party->ScentWords[i] = read_be16(tail + 14u + i * 2u);
            out_party->ScentStrengths[i] = tail[62u + i];
        }
    }
    for (i = 0; i < info.champion_count; ++i) {
        const uint8_t *source = characters +
            (size_t)i * info.character_record_bytes;
        CSB_V1_Champion *champion = &out_party->Champions[i];
        int stat;
        csb_v1_champion_init(champion);
        copy_text(champion->Name, sizeof(champion->Name), source, 8u);
        /* ReDMCSB DEFS.H CHAMPION begins with Name[8], Title[20],
         * Direction and Cell. Bytes 24..27 are still part of Title. */
        copy_text(champion->Title, sizeof(champion->Title), source + 8u, 20u);
        champion->Direction = source[28u] & 3u;
        champion->Cell = source[29u] & 3u;
        champion->CsbWinByte30 = source[30u];
        champion->CsbWinByte31 = source[31u];
        champion->ActionIndex = source[32u];
        champion->CsbWinByte33 = (int8_t)source[33u];
        memcpy(champion->Incantation, source + 34u, 4u);
        champion->CsbWinFacing3 = source[40u] & 3u;
        champion->PoisonEventCount = source[42u];
        champion->CsbWinUByte43 = source[43u];
        champion->EnableActionEventIndex = (int16_t)read_be16(source + 44u);
        champion->HideDamageReceivedEventIndex = (int16_t)read_be16(source + 46u);
        champion->Attributes = read_be16(source + 48u);
        champion->Wounds = read_be16(source + 50u);
        champion->CurrentHealth = (int16_t)read_be16(source + 52u);
        champion->MaximumHealth = (int16_t)read_be16(source + 54u);
        champion->CurrentStamina = (int16_t)read_be16(source + 56u);
        champion->MaximumStamina = (int16_t)read_be16(source + 58u);
        champion->CurrentMana = (int16_t)read_be16(source + 60u);
        champion->MaximumMana = (int16_t)read_be16(source + 62u);
        /* ReDMCSB DEFS.H CHAMPION.ActionDefense is a signed word at +64.
         * Preserve its full bit pattern in the runtime's uint16_t field. */
        champion->ActionDefense = read_be16(source + 64u);
        champion->Food = (int16_t)read_be16(source + 66u);
        champion->Water = (int16_t)read_be16(source + 68u);
        for (stat = 0; stat < CSB_V1_STAT_COUNT; ++stat) {
            int target = k_source_stat_to_firestaff[stat];
            champion->Statistics[target][CSB_V1_STAT_MAX] = source[70u + stat * 3u];
            champion->Statistics[target][CSB_V1_STAT_CUR] = source[71u + stat * 3u];
            champion->Statistics[target][CSB_V1_STAT_MIN] = source[72u + stat * 3u];
        }
        for (stat = 0; stat < CSB_V1_FULL_SKILL_COUNT; ++stat) {
            champion->SkillTemporaryExperience[stat] =
                (int16_t)read_be16(source + 92u + (size_t)stat * 6u);
            champion->SkillExperience[stat] = ((uint32_t)read_be16(source + 94u + (size_t)stat * 6u) << 16) |
                                               read_be16(source + 96u + (size_t)stat * 6u);
        }
        champion->SkillExperienceValid = 1u;
        for (stat = 0; stat < CSB_V1_SLOT_COUNT; ++stat) {
            champion->Slots[stat] = read_be16(source + 212u + (size_t)stat * 2u);
        }
        champion->Load = read_be16(source + 272u);
        champion->ShieldStrength = read_be16(source + 274u);
        champion->MagicMapWizardSpellCount = source[280u];
        champion->MagicMapNinjaSpellCount = source[281u];
        champion->MagicMapFighterSpellCount = source[282u];
        champion->MagicMapPriestSpellDirectionOrdinal = source[283u];
        champion->MagicMapPriestLocationWord = read_be16(source + 284u);
        /* DEFS.H: the 800-byte S20/S21 CHAMPION ends in its own ST-planar
         * Portrait[464]. */
        if (info.character_record_bytes == CSB_CHARACTER_RECORD_BYTES)
            csb_v1_amiga_portrait_from_st(
                source + CSB_CHARACTER_PORTRAIT_OFFSET, champion->Portrait);
    }
    if (info.portrait_data_bytes &&
            (info.initial_word_magic == 0xdeadu ||
             info.platform == CSB_PLATFORM_AMIGA)) {
        const uint8_t *portraits = bytes + info.dungeon_offset -
            info.initial_word_bytes - info.portrait_data_bytes;
        /* F0435 reads four ST-planar portraits, then F0516 converts the
         * active Amiga champions. The encrypted CHAMPION contains pointers,
         * not the portrait pixels. */
        for (i = 0; i < info.champion_count; ++i)
            csb_v1_amiga_portrait_from_st(portraits + (size_t)i * 464u,
                                         out_party->Champions[i].Portrait);
    }
    {
        /* F0303 derives mastery from base/hidden experience and temporary
         * experience. The on-disk SKILL word is never a mastery level.
         * Ignore equipment here because Skills is the unmodified cache. */
        CSB_V1_RuntimeProfile *profile =
            (CSB_V1_RuntimeProfile *)calloc(1u, sizeof(*profile));
        int skill;
        if (!profile) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
        profile->variant_id = info.initial_word_bytes ? CSB_V1_VARIANT_AMIGA35_EN
                                             : CSB_V1_VARIANT_ST20_EN;
        profile->party_state_valid = 1;
        profile->party_state.ChampionCount = 1;
        for (i = 0; i < info.champion_count; ++i) {
            profile->party_state.Champions[0] = out_party->Champions[i];
            for (skill = 0; skill < CSB_V1_SKILL_COUNT; ++skill) {
                int level = csb_v1_runtime_get_champion_skill_level(
                    profile, 0, skill | 0x4000);
                if (level < 1 || level > 255) {
                    free(profile);
                    return CSB_V1_ATARI_SAVE_ERR_COUNTS;
                }
                out_party->Champions[i].Skills[skill] = (uint8_t)level;
            }
        }
        free(profile);
    }
    if (out_info) *out_info = info;
    return CSB_V1_ATARI_SAVE_OK;
}

static int csb_v1_atari_save_dungeon_checksum_valid(
    const uint8_t *bytes, size_t size)
{
    uint16_t checksum = 0u;
    size_t i;
    if (!bytes || size < 4u) return 0;
    for (i = 0u; i < size - 2u; ++i)
        checksum = (uint16_t)(checksum + bytes[i]);
    return checksum == read_be16(bytes + size - 2u);
}

int csb_v1_atari_save_load_dungeon_pc34_compat(
    const uint8_t *bytes, size_t size, CSB_V1_DungeonData *out_dungeon,
    CSB_V1_AtariSaveInfo *out_info)
{
    CSB_V1_AtariSaveInfo info;
    uint8_t *little_endian;
    int result;

    if (!out_dungeon) return CSB_V1_ATARI_SAVE_ERR_NULL;
    result = csb_v1_atari_save_decode_pc34_compat(bytes, size, &info);
    if (result != CSB_V1_ATARI_SAVE_OK) return result;
    if (info.dungeon_size < 4u || info.dungeon_size > (size_t)0x7fffffff) {
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }
    if (!csb_v1_atari_save_dungeon_checksum_valid(
            bytes + info.dungeon_offset, info.dungeon_size))
        return CSB_V1_ATARI_SAVE_ERR_DUNGEON_CHECKSUM;
    /* F0422 writes the checksum after the dungeon; it is not map data. */
    info.dungeon_size -= 2u;
    little_endian = (uint8_t *)malloc(info.dungeon_size);
    if (!little_endian) return CSB_V1_ATARI_SAVE_ERR_TRUNCATED;
    memcpy(little_endian, bytes + info.dungeon_offset, info.dungeon_size);
    if (!csb_v1_dungeon_normalize_big_endian_tail_pc34_compat(
            little_endian, (int)info.dungeon_size)) {
        free(little_endian);
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }
    /* This is a decoded original Atari save payload, not a unit fixture.
     * The strict byte boundary rejects the retired 16-bit fixture layout
     * after its Atari word-order normalization. ReDMCSB LOADSAVE.C F0435. */
    result = csb_v1_dungeon_load_source_bytes(out_dungeon, little_endian,
                                              (int)info.dungeon_size);
    free(little_endian);
    if (result != 0) return result;
    info.dungeon_size += 2u;
    if (out_info) *out_info = info;
    return CSB_V1_ATARI_SAVE_OK;
}

int csb_v1_atari_save_patch_dungeon_pc34_compat(
    uint8_t *bytes, size_t size, const CSB_V1_DungeonData *dungeon)
{
    CSB_V1_AtariSaveInfo info;
    if (!bytes || !dungeon) return CSB_V1_ATARI_SAVE_ERR_NULL;
    if (csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) != CSB_V1_ATARI_SAVE_OK)
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    if (!csb_v1_atari_save_dungeon_checksum_valid(
            bytes + info.dungeon_offset, info.dungeon_size))
        return CSB_V1_ATARI_SAVE_ERR_DUNGEON_CHECKSUM;
    if (!csb_v1_dungeon_encode_be_tail_pc34_compat(
            dungeon, bytes + info.dungeon_offset, info.dungeon_size))
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    return CSB_V1_ATARI_SAVE_OK;
}

static void csb_v1_atari_save_copy_text_field(uint8_t *dst, size_t bytes,
                                              const char *src)
{
    size_t count = 0u;
    if (!dst || !src) return;
    memset(dst, 0, bytes);
    while (count < bytes && src[count] != '\0') {
        dst[count] = (uint8_t)src[count];
        ++count;
    }
}

static void csb_v1_atari_save_write_owned_champion(uint8_t *dst,
                                                    const CSB_V1_Champion *champion)
{
    static const int k_source_stat_to_firestaff[CSB_V1_STAT_COUNT] =
        { 6, 0, 1, 2, 3, 4, 5 };
    int i;
    if (!dst || !champion) return;
    csb_v1_atari_save_copy_text_field(dst, 8u, champion->Name);
    csb_v1_atari_save_copy_text_field(dst + 8u, 20u, champion->Title);
    dst[28u] = champion->Direction & 3u;
    dst[29u] = champion->Cell & 3u;
    dst[30u] = champion->CsbWinByte30;
    dst[31u] = champion->CsbWinByte31;
    dst[32u] = champion->ActionIndex;
    dst[33u] = (uint8_t)champion->CsbWinByte33;
    memcpy(dst + 34u, champion->Incantation, 4u);
    dst[40u] = champion->CsbWinFacing3 & 3u;
    dst[42u] = champion->PoisonEventCount;
    dst[43u] = champion->CsbWinUByte43;
    write_be16(dst + 44u, (uint16_t)champion->EnableActionEventIndex);
    write_be16(dst + 46u, (uint16_t)champion->HideDamageReceivedEventIndex);
    write_be16(dst + 48u, champion->Attributes);
    write_be16(dst + 50u, champion->Wounds);
    write_be16(dst + 52u, (uint16_t)champion->CurrentHealth);
    write_be16(dst + 54u, (uint16_t)champion->MaximumHealth);
    write_be16(dst + 56u, (uint16_t)champion->CurrentStamina);
    write_be16(dst + 58u, (uint16_t)champion->MaximumStamina);
    write_be16(dst + 60u, (uint16_t)champion->CurrentMana);
    write_be16(dst + 62u, (uint16_t)champion->MaximumMana);
    write_be16(dst + 64u, champion->ActionDefense);
    write_be16(dst + 66u, (uint16_t)champion->Food);
    write_be16(dst + 68u, (uint16_t)champion->Water);
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        int source_stat = k_source_stat_to_firestaff[i];
        dst[70u + (size_t)i * 3u] = (uint8_t)
            champion->Statistics[source_stat][CSB_V1_STAT_MAX];
        dst[71u + (size_t)i * 3u] = (uint8_t)
            champion->Statistics[source_stat][CSB_V1_STAT_CUR];
        dst[72u + (size_t)i * 3u] = (uint8_t)
            champion->Statistics[source_stat][CSB_V1_STAT_MIN];
    }
    for (i = 0; i < CSB_V1_FULL_SKILL_COUNT; ++i) {
        write_be16(dst + 92u + (size_t)i * 6u,
                   (uint16_t)champion->SkillTemporaryExperience[i]);
        write_be16(dst + 94u + (size_t)i * 6u,
                   (uint16_t)(champion->SkillExperience[i] >> 16));
        write_be16(dst + 96u + (size_t)i * 6u,
                   (uint16_t)champion->SkillExperience[i]);
    }
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) {
        write_be16(dst + 212u + (size_t)i * 2u, champion->Slots[i]);
    }
    write_be16(dst + 272u, champion->Load);
    write_be16(dst + 274u, champion->ShieldStrength);
    dst[280u] = champion->MagicMapWizardSpellCount;
    dst[281u] = champion->MagicMapNinjaSpellCount;
    dst[282u] = champion->MagicMapFighterSpellCount;
    dst[283u] = champion->MagicMapPriestSpellDirectionOrdinal;
    write_be16(dst + 284u, champion->MagicMapPriestLocationWord);
}

static int csb_v1_atari_save_patch_gameblock2_internal(
    const uint8_t *bytes, size_t size,
    const CSB_V1_AtariSaveGameBlock2Patch *patch,
    const CSB_V1_PartyState *party,
    uint8_t *out_bytes, size_t out_size,
    CSB_V1_AtariSaveInfo *out_info)
{
    CSB_V1_AtariSaveInfo info;
    CSB_V1_AtariSaveInfo verified;
    uint16_t block2[CSB_BLOCK2_BYTES / 2u];
    uint16_t block3[CSB_BLOCK3_BYTES / 2u];
    uint16_t character_words[CSB_CHARACTER_BYTES / 2u];
    uint8_t characters[CSB_CHARACTER_BYTES];
    uint16_t block2_sum = 0u;
    uint16_t header_base;
    size_t character_offset;
    size_t i;
    int result;

    if (!bytes || !patch || !out_bytes) return CSB_V1_ATARI_SAVE_ERR_NULL;
    if (out_size < size || patch->party_x < 0 || patch->party_y < 0 ||
        patch->party_direction < 0 || patch->party_direction > 3 ||
        patch->party_map_index < 0) {
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }
    result = csb_v1_atari_save_decode_pc34_compat(bytes, size, &info);
    if (result != CSB_V1_ATARI_SAVE_OK) return result;

    memcpy(out_bytes, bytes, size);
    (void)decrypt_words(bytes + info.initial_word_bytes + CSB_BLOCK1_BYTES,
                        CSB_BLOCK2_BYTES,
                        read_be16(bytes + info.initial_word_bytes +
                                  CSB_BLOCK1_BLOCK2_KEY_OFFSET),
                        block2);
    (void)decrypt_words(bytes + info.initial_word_bytes + CSB_BLOCK1_BYTES +
                        CSB_BLOCK2_BYTES,
                        CSB_BLOCK3_BYTES,
                        block2[CSB_BLOCK2_BLOCK3_KEY_WORD], block3);

    if (party && (party->ChampionCount < 1 ||
                  party->ChampionCount > CSB_V1_MAX_CHAMPIONS)) {
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }

    block3[0] = (uint16_t)(patch->game_time >> 16);
    block3[1] = (uint16_t)patch->game_time;
    block3[2] = (uint16_t)(patch->random_seed >> 16);
    block3[3] = (uint16_t)patch->random_seed;
    block3[4] = (uint16_t)patch->leader_hand_thing;
    if (party) block3[5] = (uint16_t)party->ChampionCount;
    block3[6] = (uint16_t)patch->party_x;
    block3[7] = (uint16_t)patch->party_y;
    block3[8] = (uint16_t)patch->party_direction;
    block3[9] = (uint16_t)patch->party_map_index;
    if (patch->timing_valid) {
        /* ReDMCSB F0433 writes the last attack/movement times and both
         * movement-disable counters plus the projectile direction. */
        block3[16] = (uint16_t)(patch->last_monster_attack_time >> 16);
        block3[17] = (uint16_t)patch->last_monster_attack_time;
        block3[18] = (uint16_t)(patch->last_party_move_time >> 16);
        block3[19] = (uint16_t)patch->last_party_move_time;
        block3[20] = patch->party_move_disable_timer;
        block3[21] = patch->word11712;
        block3[22] = patch->word11714;
    }
    if (party) {
        block3[10] = party->LeaderIndex >= 0 && party->LeaderIndex < party->ChampionCount
            ? (uint16_t)party->LeaderIndex : UINT16_MAX;
        block3[11] = party->MagicCasterIndex >= 0 && party->MagicCasterIndex < party->ChampionCount
            ? (uint16_t)party->MagicCasterIndex : UINT16_MAX;
    }

    if (party) {
        character_offset = info.initial_word_bytes + CSB_BLOCK1_BYTES +
            CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES +
            (size_t)info.item16_capacity * CSB_ITEM16_BYTES;
        (void)decrypt_words(bytes + character_offset, info.character_data_bytes,
                            block2[CSB_BLOCK2_CHARACTER_KEY_WORD], character_words);
        for (i = 0u; i < info.character_data_bytes / 2u; ++i) {
            characters[i * 2u] = (uint8_t)(character_words[i] >> 8);
            characters[i * 2u + 1u] = (uint8_t)character_words[i];
        }
        for (i = 0u; i < (size_t)party->ChampionCount; ++i) {
            csb_v1_atari_save_write_owned_champion(
                characters + i * info.character_record_bytes,
                &party->Champions[i]);
            if (info.character_record_bytes == CSB_CHARACTER_RECORD_BYTES)
                csb_v1_amiga_portrait_to_st(
                    party->Champions[i].Portrait,
                    characters + i * info.character_record_bytes +
                        CSB_CHARACTER_PORTRAIT_OFFSET);
        }
        write_be16(characters + 4u * info.character_record_bytes + 4u,
                   (uint16_t)party->ShieldDefense);
        write_be16(characters + 4u * info.character_record_bytes + 6u,
                   (uint16_t)party->FireShieldDefense);
        write_be16(characters + 4u * info.character_record_bytes + 8u,
                   (uint16_t)party->SpellShieldDefense);
        characters[4u * info.character_record_bytes + 2u] =
            party->Event73CountThievesEye;
        characters[4u * info.character_record_bytes + 86u] =
            party->Event71CountInvisibility;
        if (party->ScentStateValid) {
            uint8_t *tail = characters + 4u * info.character_record_bytes;
            tail[3u] = party->Event79CountFootprints;
            tail[10u] = party->ScentCount;
            tail[11u] = party->FreezeLifeTicks;
            tail[12u] = party->FirstScentIndex;
            tail[13u] = party->LastScentIndex;
            for (i = 0u; i < 24u; ++i) {
                write_be16(tail + 14u + i * 2u, party->ScentWords[i]);
                tail[62u + i] = party->ScentStrengths[i];
            }
        }
        for (i = 0u; i < info.character_data_bytes / 2u; ++i) {
            character_words[i] = read_be16(characters + i * 2u);
        }
        block2[CSB_BLOCK2_CHARACTER_CHECKSUM_WORD] = encrypt_words(
            character_words, info.character_data_bytes,
            block2[CSB_BLOCK2_CHARACTER_KEY_WORD], out_bytes + character_offset);
        if (info.portrait_data_bytes &&
            (info.initial_word_magic == 0xdeadu ||
             info.platform == CSB_PLATFORM_AMIGA)) {
            size_t portrait_offset = info.dungeon_offset - info.portrait_data_bytes;
            /* F0433 converts active Amiga portraits before writing all four
             * raw portrait blocks. Keep inactive blocks byte-exact. */
            for (i = 0u; i < (size_t)party->ChampionCount; ++i)
                csb_v1_amiga_portrait_to_st(party->Champions[i].Portrait,
                    out_bytes + portrait_offset + i * 464u);
        }
    }

    block2[CSB_BLOCK2_BLOCK3_CHECKSUM_WORD] = encrypt_words(
        block3, CSB_BLOCK3_BYTES, block2[CSB_BLOCK2_BLOCK3_KEY_WORD],
        out_bytes + info.initial_word_bytes + CSB_BLOCK1_BYTES +
        CSB_BLOCK2_BYTES);
    for (i = 0u; i < CSB_BLOCK2_BYTES / 2u; ++i) {
        block2_sum = (uint16_t)(block2_sum + block2[i]);
    }
    (void)encrypt_words(block2, CSB_BLOCK2_BYTES,
                        read_be16(bytes + info.initial_word_bytes +
                                  CSB_BLOCK1_BLOCK2_KEY_OFFSET),
                        out_bytes + info.initial_word_bytes + CSB_BLOCK1_BYTES);

    /* DMWeb Block1 checksum folds its final word with XOR. Preserve all
     * random source words and solve only that documented checksum word. */
    write_be16(out_bytes + info.initial_word_bytes + CSB_BLOCK1_BYTES - 2u, 0u);
    header_base = block1_checksum(out_bytes + info.initial_word_bytes);
    write_be16(out_bytes + info.initial_word_bytes + CSB_BLOCK1_BYTES - 2u,
               (uint16_t)(header_base ^ block2_sum));

    result = csb_v1_atari_save_decode_pc34_compat(out_bytes, size, &verified);
    if (result != CSB_V1_ATARI_SAVE_OK) return result;
    if (verified.dungeon_offset != info.dungeon_offset ||
        verified.dungeon_size != info.dungeon_size ||
        memcmp(out_bytes + verified.dungeon_offset,
               bytes + info.dungeon_offset, info.dungeon_size) != 0) {
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }
    if (out_info) *out_info = verified;
    return CSB_V1_ATARI_SAVE_OK;
}

int csb_v1_atari_save_patch_gameblock2_pc34_compat(
    const uint8_t *bytes, size_t size,
    const CSB_V1_AtariSaveGameBlock2Patch *patch,
    uint8_t *out_bytes, size_t out_size,
    CSB_V1_AtariSaveInfo *out_info)
{
    return csb_v1_atari_save_patch_gameblock2_internal(
        bytes, size, patch, NULL, out_bytes, out_size, out_info);
}

int csb_v1_atari_save_patch_gameblock2_and_party_pc34_compat(
    const uint8_t *bytes, size_t size,
    const CSB_V1_AtariSaveGameBlock2Patch *patch,
    const CSB_V1_PartyState *party,
    uint8_t *out_bytes, size_t out_size,
    CSB_V1_AtariSaveInfo *out_info)
{
    if (!party) return CSB_V1_ATARI_SAVE_ERR_NULL;
    return csb_v1_atari_save_patch_gameblock2_internal(
        bytes, size, patch, party, out_bytes, out_size, out_info);
}

/* ReDMCSB LOADSAVE.C F0433:1550-1720 writes a save of a game that was never
 * loaded from one (New Game). SAVE_HEADER holds 128 noise words whose last
 * word solves the header checksum, then keys, checksums and identity words.
 * F0196 leaves every active group record free (0xFFFF). The caller patches
 * party, groups, events and the live dungeon into the returned container. */
int csb_v1_atari_save_create_pc34_compat(
    const CSB_V1_DungeonData *dungeon, int amiga, uint16_t dungeon_id,
    uint16_t group_capacity, uint16_t event_capacity, uint32_t game_id,
    uint8_t **out_bytes, size_t *out_size)
{
    enum { HEADERS = CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES + CSB_BLOCK3_BYTES };
    static const int k_part_keys[5] = {
        CSB_BLOCK2_BLOCK3_KEY_WORD, CSB_BLOCK2_ITEM16_KEY_WORD,
        CSB_BLOCK2_CHARACTER_KEY_WORD, CSB_BLOCK2_TIMER_KEY_WORD,
        CSB_BLOCK2_TIMER_QUEUE_KEY_WORD };
    CSB_V1_AtariSaveInfo info;
    uint16_t block2[CSB_BLOCK2_BYTES / 2u] = { 0 };
    uint16_t sum = 0u, *plain = NULL;
    uint32_t noise = game_id ? game_id : 1u;
    size_t part_bytes[5], base, offset, total, i, part;
    uint8_t *bytes;

    if (!dungeon || !out_bytes || !out_size) return CSB_V1_ATARI_SAVE_ERR_NULL;
    *out_bytes = NULL;
    *out_size = 0u;
    if (dungeon->raw_size < 2 || group_capacity == 0u ||
        group_capacity > 1024u || event_capacity == 0u ||
        event_capacity > DM1_EVENT_MAX_COUNT) return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    base = amiga ? 2u : 0u;
    part_bytes[0] = CSB_BLOCK3_BYTES;
    part_bytes[1] = (size_t)group_capacity * CSB_ITEM16_BYTES;
    part_bytes[2] = amiga ? CSB_COMPACT_CHARACTER_BYTES : CSB_CHARACTER_BYTES;
    part_bytes[3] = (size_t)event_capacity * CSB_TIMER_BYTES;
    part_bytes[4] = (size_t)event_capacity * CSB_TIMER_QUEUE_BYTES;
    total = base + HEADERS + part_bytes[1] + part_bytes[2] + part_bytes[3] +
        part_bytes[4] + (size_t)dungeon->raw_size + 2u;
    if (amiga) total += (size_t)CSB_SOURCE_PORTRAIT_COUNT *
        CSB_SOURCE_PORTRAIT_STRIDE_BYTES * CSB_SOURCE_PORTRAIT_HEIGHT;
    bytes = (uint8_t *)calloc(1u, total);
    plain = (uint16_t *)malloc(65536u);
    if (!bytes || !plain) {
        free(bytes);
        free(plain);
        return CSB_V1_ATARI_SAVE_ERR_TRUNCATED;
    }
    if (amiga) write_be16(bytes, 0xdeadu);
#define CSB_SAVE_NOISE() (noise = noise * 1103515245u + 12345u, \
                          (uint16_t)(noise >> 16))
    for (i = 0u; i < CSB_BLOCK1_BYTES; i += 2u)
        write_be16(bytes + base + i, CSB_SAVE_NOISE());
    block2[CSB_BLOCK2_FORMAT_WORD] = amiga ? 0x0105u : 0x0102u; /* Useless 1, FormatID 5 or 2. */
    block2[CSB_BLOCK2_SAVE_AND_PLAY_WORD] = 1u; /* SaveAndPlayChoice. */
    block2[CSB_BLOCK2_GAME_ID_WORD] = (uint16_t)(game_id >> 16);
    block2[CSB_BLOCK2_GAME_ID_WORD + 1] = (uint16_t)game_id;
    block2[CSB_BLOCK2_PLATFORM_WORD] =
        amiga ? CSB_PLATFORM_AMIGA : CSB_PLATFORM_ATARI_ST;
    block2[CSB_BLOCK2_DUNGEON_ID_WORD] = dungeon_id;
    offset = base + CSB_BLOCK1_BYTES + CSB_BLOCK2_BYTES;
    for (part = 0u; part < 5u; ++part) {
        uint16_t key = CSB_SAVE_NOISE();
        memset(plain, 0, part_bytes[part]);
        if (part == 0u) {
            plain[4] = 0xffffu;             /* Empty leader hand. */
            plain[10] = plain[11] = 0xffffu;
            plain[CSB_BLOCK3_FIRST_UNUSED_TIMER_WORD] = 0u;
            plain[CSB_BLOCK3_TIMER_CAPACITY_WORD] = event_capacity;
            plain[CSB_BLOCK3_ITEM16_CAPACITY_WORD] = group_capacity;
        } else if (part == 1u) {
            for (i = 0u; i < group_capacity; ++i) plain[i * 8u] = 0xffffu;
        }
        block2[k_part_keys[part]] = key;
        block2[CSB_BLOCK2_BLOCK3_CHECKSUM_WORD + part] =
            encrypt_words(plain, part_bytes[part], key, bytes + offset);
        offset += part_bytes[part];
    }
#undef CSB_SAVE_NOISE
    free(plain);
    for (i = 0u; i < CSB_BLOCK2_BYTES / 2u; ++i)
        sum = (uint16_t)(sum + block2[i]);
    (void)encrypt_words(block2, CSB_BLOCK2_BYTES,
        read_be16(bytes + base + CSB_BLOCK1_BLOCK2_KEY_OFFSET),
        bytes + base + CSB_BLOCK1_BYTES);
    write_be16(bytes + base + CSB_BLOCK1_BYTES - 2u, 0u);
    write_be16(bytes + base + CSB_BLOCK1_BYTES - 2u,
               (uint16_t)(block1_checksum(bytes + base) ^ sum));
    if (csb_v1_atari_save_decode_pc34_compat(bytes, total, &info) !=
            CSB_V1_ATARI_SAVE_OK ||
        info.dungeon_size != (size_t)dungeon->raw_size + 2u ||
        !csb_v1_dungeon_encode_be_tail_pc34_compat(
            dungeon, bytes + info.dungeon_offset, info.dungeon_size)) {
        free(bytes);
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    }
    *out_bytes = bytes;
    *out_size = total;
    return CSB_V1_ATARI_SAVE_OK;
}

/* CEDTINCI.C F7090:128-134 (both saves in the CSB header format). */
int csb_v1_atari_save_adopt_identity_pc34_compat(
    uint8_t *bytes, size_t size, const uint8_t *source, size_t source_size)
{
    CSB_V1_AtariSaveInfo info, source_info;
    uint16_t block2[CSB_BLOCK2_BYTES / 2u], from[CSB_BLOCK2_BYTES / 2u];
    uint16_t sum = 0u, key;
    uint32_t game_id;
    uint8_t *base;
    size_t i;

    if (!bytes || !source) return CSB_V1_ATARI_SAVE_ERR_NULL;
    if (csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
            CSB_V1_ATARI_SAVE_OK ||
        csb_v1_atari_save_decode_pc34_compat(source, source_size,
                                             &source_info) !=
            CSB_V1_ATARI_SAVE_OK || info.platform != source_info.platform)
        return CSB_V1_ATARI_SAVE_ERR_COUNTS;
    base = bytes + info.initial_word_bytes;
    source += source_info.initial_word_bytes;
    key = read_be16(base + CSB_BLOCK1_BLOCK2_KEY_OFFSET);
    (void)decrypt_words(base + CSB_BLOCK1_BYTES, CSB_BLOCK2_BYTES, key, block2);
    (void)decrypt_words(source + CSB_BLOCK1_BYTES, CSB_BLOCK2_BYTES,
                        read_be16(source + CSB_BLOCK1_BLOCK2_KEY_OFFSET), from);
    /* Header bytes [256,296), then GameID + 1 and Useless 2. */
    memcpy(block2, from, 40u);
    game_id = (((uint32_t)from[CSB_BLOCK2_GAME_ID_WORD] << 16) |
               from[CSB_BLOCK2_GAME_ID_WORD + 1]) + 1u;
    block2[CSB_BLOCK2_GAME_ID_WORD] = (uint16_t)(game_id >> 16);
    block2[CSB_BLOCK2_GAME_ID_WORD + 1] = (uint16_t)game_id;
    if (info.platform == CSB_PLATFORM_AMIGA)
        block2[CSB_BLOCK2_FORMAT_WORD] = (uint16_t)(
            0x0200u | (block2[CSB_BLOCK2_FORMAT_WORD] & 0xffu));
    for (i = 0u; i < CSB_BLOCK2_BYTES / 2u; ++i)
        sum = (uint16_t)(sum + block2[i]);
    (void)encrypt_words(block2, CSB_BLOCK2_BYTES, key, base + CSB_BLOCK1_BYTES);
    write_be16(base + CSB_BLOCK1_BYTES - 2u, 0u);
    write_be16(base + CSB_BLOCK1_BYTES - 2u,
               (uint16_t)(block1_checksum(base) ^ sum));
    return csb_v1_atari_save_decode_pc34_compat(bytes, size, &info);
}
