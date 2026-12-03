/*
 * dm2_v1_new_game.c — DM2 V1 New Game & Session Management
 *
 * Phase 6: Utility/import flow — DM2-specific load/start flow.
 *
 * Implements source-owned new-game/load boundaries and session save/load.
 *
 * Source locks (SKProject SKWINSPX/src/v5):
 *   sksvgame.cpp::DM2_GAME_LOAD (lines 1415-1546) owns the loaded-session
 *     branch and invokes DM2_LOAD_NEW_DUNGEON for a new game.
 *   sksvgame.cpp::DM2_LOAD_NEW_DUNGEON (lines 616-640) resets party state
 *     before DM2_READ_DUNGEON_STRUCTURE(1).
 *   skhero.cpp::DM2_SELECT_CHAMPION (lines 1054-1168) joins a mirror,
 *     revived c_hero, party leader and source-owned starting objects.
 *   skhero.cpp::DM2_EQUIP_ITEM_TO_HAND (lines 2163-2188) and
 *     DM2_ADD_ITEM_TO_PLAYER (lines 2190-2255) own equipment placement.
 *
 * The legacy convenience-session helpers below are retained solely for
 * read-only diagnostics and explicit tests. They are not an original
 * SKSAVE writer and cannot publish a playable DM2 session.
 */

#include "dm2_v1_new_game.h"
#include "dm2_v1_save_load.h"
#include "dm2_v1_save_record_masks_pc34_compat.h"
#include "dm2_v1_save_suppress_masks_pc34_compat.h"
#include "dm2_v1_save_timers_pc34_compat.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

enum {
    DM2_RAW_DUNGEON_HEADER_SIZE = 44,
    DM2_RAW_MAP_DESC_SIZE = 16,
    DM2_RAW_THING_TYPE_COUNT = 16
};

static const int s_dm2_raw_db_record_size[DM2_RAW_THING_TYPE_COUNT] = {
    0x04, 0x06, 0x04, 0x08, 0x10, 0x04, 0x04, 0x04,
    0x04, 0x08, 0x04, 0x00, 0x00, 0x00, 0x08, 0x04
};

/* Exact PC DOS c_hero SUPPRESS mask, copied from
 * SKWINDOS/src/dm2data.cpp::table1d6356.  Do not replace this with a
 * field-shaped all-ones mask: SUPPRESS consumes only the bits named here. */
static const uint8_t s_dm2_pc_dos_champion_suppress_mask
    [DM2_V1_ORIGINAL_CHAMPION_RECORD_SIZE] = {
    0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x00,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x00,0x03,0x03,0x07,0x00,
    0x3f,0x3f,0x7f,0x7f,0x7f,0x7f,0x00,0x00,0x03,0xff,0xff,0xff,0xff,0x00,0x00,0x00,
    0x00,0x00,0x12,0x00,0x3f,0x00,0xff,0x03,0xff,0x03,0xff,0x3f,0xff,0x3f,0xff,0x03,
    0xff,0x03,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,
    0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xe0,
    0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,
    0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,
    0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,
    0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0xe0,
    0xff,0xff,0x1f,0xe0,0xff,0xff,0x1f,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x3f,0x0f,0x00,0x00,0x00,0x00
};

static uint16_t dm2_v1_read_u16_le(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void dm2_v1_copy_original_champion_fields(DM2_ChampionRecord *out,
                                                  const uint8_t raw[DM2_V1_ORIGINAL_CHAMPION_RECORD_SIZE])
{
    if (!out || !raw) return;
    memset(out, 0, sizeof(*out));
    memcpy(out->first_name, raw, DM2_CHAMPION_NAME_FIRST_LEN);
    memcpy(out->last_name, raw + 8, DM2_CHAMPION_NAME_LAST_LEN);
    out->absolute_direction = raw[28];
    out->squad_position = raw[29];
    out->runes_count = raw[30];
    out->poison_value = raw[31];
    out->hand_command[0] = raw[32];
    out->hand_command[1] = raw[33];
    memcpy(out->spelled_runes, raw + 34, sizeof(out->spelled_runes));
    out->cur_hp = dm2_v1_read_u16_le(raw + 54);
    out->max_hp = dm2_v1_read_u16_le(raw + 56);
    out->stamina = dm2_v1_read_u16_le(raw + 58);
    out->mana = dm2_v1_read_u16_le(raw + 62);
    out->food = (int16_t)dm2_v1_read_u16_le(raw + 68);
    out->water = (int16_t)dm2_v1_read_u16_le(raw + 70);
    out->portrait_index = raw[257];
}

/* ════════════════════════════════════════════════════════════════
 * Session validation
 * Source: Phase 6 internal consistency checks
 * ════════════════════════════════════════════════════════════════ */

bool dm2_v1_session_validate(const DM2_V1_SessionState *session)
{
    if (!session) return false;

    /* Champion count must be 0-4 */
    if (session->champion_count > 4) return false;

    /* Leader must be valid index */
    if (session->leader_index >= 4) return false;

    /* Party position must be valid */
    if (session->party_x > 63 || session->party_y > 63) return false;
    if (session->party_dir > 3) return false;

    /* Time of day */
    if (session->time_of_day_minutes >= 1440) return false;

    /* Gold should not be negative */
    if (session->gold > 4000000000u) return false;

    /* Bounded WRITE_MINION_ASSOC startup copy. */
    if (session->original_minions.count > DM2_MAX_MINIONS) return false;

    /* Champion records must have non-zero name */
    for (uint8_t i = 0; i < session->champion_count; i++) {
        const DM2_ChampionRecord *rec =
            (const DM2_ChampionRecord *)session->champion_data[i];
        /* At least one character in the first name */
        if (rec->first_name[0] == '\0') return false;
    }

    return true;
}

/* ════════════════════════════════════════════════════════════════
 * Session serialization
 * Legacy Firestaff diagnostic format, never an original SKSAVE format.
 * ════════════════════════════════════════════════════════════════ */

/*
 * Session format on disk (DM2 slot data section):
 *   Offset  Size  Field
 *   ──────  ────  ─────
 *   0       4     game_tick (LE uint32)
 *   4       4     rng_seed (LE uint32)
 *   8       2     champion_count (LE uint16)
 *   10      1     leader_index (uint8)
 *   11      2     party_x (LE uint16)
 *   13      2     party_y (LE uint16)
 *   15      1     party_dir (uint8)
 *   16      1     party_level (uint8)
 *   17      1     outdoor_mode (uint8)
 *   18      2     time_of_day_minutes (LE uint16)
 *   20      2     gold (LE uint16)
 *   22      2     reputation (LE int16)
 *   24      1     rain_intensity (uint8)
 *   25      1     weather_padding (uint8)
 *   26      1     session_version (uint8, =DM2_SESSION_VERSION)
 *   27      235   reserved
 *   29      261   champion[0] record
 *   290     261   champion[1] record
 *   551     261   champion[2] record
 *   812     261   champion[3] record
 *   1073    8     original_global_flags
 *   1081    64    original_global_bytes
 *   1145    128   original_global_words
 *   1273    6     original_spell_effects
 *   1279    1     original_timer_count
 *   1280    320   original_timers[32]
 *   1600    4     original_leader_hand_object
 *   1604    1     original_minions.count
 *   1605    128   original_minions.entries[16] (object_id + owner_champion)
 *   ──────  ────
 *   Total:  1733 bytes
 *
 * Champion records are stored raw (261 bytes each, not SUPPRESS-encoded
 * at this level — the SUPPRESS encoding is done per-field by the
 * dm2_suppress_encode/decode_champion functions when needed).
 *
 * This matches the in-memory DM2_V1_SessionState layout, so we use
 * a direct memory copy for the serialization (zero-copy).
 */

int dm2_v1_session_serialize(const DM2_V1_SessionState *session,
                               uint8_t *buf, size_t buf_size)
{
    if (!session || !buf) return -1;
    enum {
        DM2_SESSION_BASE_SERIALIZED_SIZE = 29 + 4 * 261,
        DM2_SESSION_SERIALIZED_SIZE =
            DM2_SESSION_BASE_SERIALIZED_SIZE +
            DM2_GLOBAL_FLAGS_SIZE +
            DM2_GLOBAL_BYTES_SIZE +
        DM2_GLOBAL_WORDS_SIZE * 2 +
        DM2_GLOBAL_SPELL_EFFECTS_SIZE +
        1 +
        DM2_MAX_TIMERS * DM2_TIMER_ENTRY_SIZE +
        4 +
        1 +
        DM2_MAX_MINIONS * 8
    };
    uint8_t *ext;
    if (buf_size < (size_t)DM2_SESSION_SERIALIZED_SIZE) return -1;
    memset(buf, 0, (size_t)DM2_SESSION_SERIALIZED_SIZE);

    /* Write header */
    uint8_t *p = buf;
    p[0] = (uint8_t)(session->game_tick & 0xFF);
    p[1] = (uint8_t)((session->game_tick >> 8) & 0xFF);
    p[2] = (uint8_t)((session->game_tick >> 16) & 0xFF);
    p[3] = (uint8_t)((session->game_tick >> 24) & 0xFF);

    p[4] = (uint8_t)(session->rng_seed & 0xFF);
    p[5] = (uint8_t)((session->rng_seed >> 8) & 0xFF);
    p[6] = (uint8_t)((session->rng_seed >> 16) & 0xFF);
    p[7] = (uint8_t)((session->rng_seed >> 24) & 0xFF);

    p[8]  = (uint8_t)(session->champion_count & 0xFF);
    p[9]  = (uint8_t)((session->champion_count >> 8) & 0xFF);
    p[10] = session->leader_index;
    p[11] = (uint8_t)(session->party_x & 0xFF);
    p[12] = (uint8_t)((session->party_x >> 8) & 0xFF);
    p[13] = (uint8_t)(session->party_y & 0xFF);
    p[14] = (uint8_t)((session->party_y >> 8) & 0xFF);
    p[15] = session->party_dir;
    p[16] = session->party_level;
    p[17] = session->outdoor_mode;
    p[18] = (uint8_t)(session->time_of_day_minutes & 0xFF);
    p[19] = (uint8_t)((session->time_of_day_minutes >> 8) & 0xFF);
    p[20] = (uint8_t)(session->gold & 0xFF);
    p[21] = (uint8_t)((session->gold >> 8) & 0xFF);
    p[22] = (uint8_t)((session->gold >> 16) & 0xFF);
    p[23] = (uint8_t)((session->gold >> 24) & 0xFF);
    p[24] = (uint8_t)(session->reputation & 0xFF);
    p[25] = (uint8_t)((session->reputation >> 8) & 0xFF);
    p[26] = session->rain_intensity;
    p[27] = session->weather_padding;
    p[28] = DM2_SESSION_VERSION;
    /* p[29..261]: reserved (already zero from calloc) */

    /* Copy champion records (4 × 261 bytes) */
    uint8_t *chp = buf + 29;
    for (int i = 0; i < 4; i++) {
        memcpy(chp, session->champion_data[i], 261);
        chp += 261;
    }

    ext = buf + DM2_SESSION_BASE_SERIALIZED_SIZE;
    memcpy(ext, session->original_global_flags, DM2_GLOBAL_FLAGS_SIZE);
    ext += DM2_GLOBAL_FLAGS_SIZE;
    memcpy(ext, session->original_global_bytes, DM2_GLOBAL_BYTES_SIZE);
    ext += DM2_GLOBAL_BYTES_SIZE;
    for (int i = 0; i < DM2_GLOBAL_WORDS_SIZE; i++) {
        ext[i * 2 + 0] =
            (uint8_t)(session->original_global_words[i] & 0xFFu);
        ext[i * 2 + 1] =
            (uint8_t)((session->original_global_words[i] >> 8) & 0xFFu);
    }
    ext += DM2_GLOBAL_WORDS_SIZE * 2;
    memcpy(ext, session->original_spell_effects,
           DM2_GLOBAL_SPELL_EFFECTS_SIZE);
    ext += DM2_GLOBAL_SPELL_EFFECTS_SIZE;
    *ext++ = session->original_timer_count > DM2_MAX_TIMERS
                 ? DM2_MAX_TIMERS
                 : session->original_timer_count;
    for (int i = 0; i < DM2_MAX_TIMERS; i++) {
        const DM2_TimerEntry *timer = &session->original_timers[i];
        ext[0] = (uint8_t)(timer->timer_id & 0xFFu);
        ext[1] = (uint8_t)((timer->timer_id >> 8) & 0xFFu);
        ext[2] = (uint8_t)(timer->current_tick & 0xFFu);
        ext[3] = (uint8_t)((timer->current_tick >> 8) & 0xFFu);
        ext[4] = (uint8_t)(timer->interval_ticks & 0xFFu);
        ext[5] = (uint8_t)((timer->interval_ticks >> 8) & 0xFFu);
        ext[6] = (uint8_t)(timer->flags & 0xFFu);
        ext[7] = (uint8_t)((timer->flags >> 8) & 0xFFu);
        ext[8] = (uint8_t)(timer->user_data & 0xFFu);
        ext[9] = (uint8_t)((timer->user_data >> 8) & 0xFFu);
        ext += DM2_TIMER_ENTRY_SIZE;
    }
    ext[0] = (uint8_t)(session->original_leader_hand_object & 0xFFu);
    ext[1] = (uint8_t)((session->original_leader_hand_object >> 8) & 0xFFu);
    ext[2] = (uint8_t)((session->original_leader_hand_object >> 16) & 0xFFu);
    ext[3] = (uint8_t)((session->original_leader_hand_object >> 24) & 0xFFu);
    ext += 4;
    *ext++ = session->original_minions.count > DM2_MAX_MINIONS
                 ? DM2_MAX_MINIONS
                 : session->original_minions.count;
    for (int i = 0; i < DM2_MAX_MINIONS; i++) {
        const DM2_MinionAssoc *m = &session->original_minions.entries[i];
        ext[0] = (uint8_t)(m->object_id & 0xFFu);
        ext[1] = (uint8_t)((m->object_id >> 8) & 0xFFu);
        ext[2] = (uint8_t)((m->object_id >> 16) & 0xFFu);
        ext[3] = (uint8_t)((m->object_id >> 24) & 0xFFu);
        ext[4] = (uint8_t)(m->owner_champion & 0xFFu);
        ext[5] = (uint8_t)((m->owner_champion >> 8) & 0xFFu);
        ext[6] = (uint8_t)((m->owner_champion >> 16) & 0xFFu);
        ext[7] = (uint8_t)((m->owner_champion >> 24) & 0xFFu);
        ext += 8;
    }

    return DM2_SESSION_SERIALIZED_SIZE;
}

int dm2_v1_session_deserialize(DM2_V1_SessionState *session,
                                 const uint8_t *buf, size_t buf_size)
{
    if (!session || !buf) return -1;
    enum {
        DM2_SESSION_BASE_SERIALIZED_SIZE = 29 + 4 * 261,
        DM2_SESSION_EXT_V1_SERIALIZED_SIZE =
            DM2_SESSION_BASE_SERIALIZED_SIZE +
            DM2_GLOBAL_FLAGS_SIZE +
            DM2_GLOBAL_BYTES_SIZE +
            DM2_GLOBAL_WORDS_SIZE * 2 +
            DM2_GLOBAL_SPELL_EFFECTS_SIZE +
            1 +
            DM2_MAX_TIMERS * DM2_TIMER_ENTRY_SIZE,
        DM2_SESSION_EXT_V2_SERIALIZED_SIZE =
            DM2_SESSION_EXT_V1_SERIALIZED_SIZE + 4,
        DM2_SESSION_EXT_V3_SERIALIZED_SIZE =
            DM2_SESSION_EXT_V2_SERIALIZED_SIZE + 1 + DM2_MAX_MINIONS * 8
    };
    const uint8_t *ext;
    if (buf_size < (size_t)DM2_SESSION_BASE_SERIALIZED_SIZE) return -1;
    memset(session, 0, sizeof(*session));

    const uint8_t *p = buf;
    session->game_tick =
        ((uint32_t)p[0]) |
        ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) |
        ((uint32_t)p[3] << 24);

    session->rng_seed =
        ((uint32_t)p[4]) |
        ((uint32_t)p[5] << 8) |
        ((uint32_t)p[6] << 16) |
        ((uint32_t)p[7] << 24);

    session->champion_count  = (uint8_t)p[8] | ((uint8_t)p[9] << 8);
    session->leader_index    = p[10];
    session->party_x         = (uint16_t)p[11] | ((uint16_t)p[12] << 8);
    session->party_y         = (uint16_t)p[13] | ((uint16_t)p[14] << 8);
    session->party_dir       = p[15];
    session->party_level     = p[16];
    session->outdoor_mode    = p[17];
    session->time_of_day_minutes = (uint16_t)p[18] | ((uint16_t)p[19] << 8);
    session->gold            = ((uint32_t)p[20]) |
                                 ((uint32_t)p[21] << 8) |
                                 ((uint32_t)p[22] << 16) |
                                 ((uint32_t)p[23] << 24);
    session->reputation      = (int16_t)p[24] | ((int16_t)p[25] << 8);
    session->rain_intensity  = p[26];
    session->weather_padding = p[27];
    /* session_version is an explicit profile marker. Reject stale/mismatched
     * fixtures before accepting loaded state (docs/dm2/dm2_save_format.md § session
     * serialization format, byte 28). */
    if (p[28] != DM2_SESSION_VERSION) {
        return -1;
    }

    /* Copy champion records */
    const uint8_t *chp = buf + 29;
    for (int i = 0; i < 4; i++) {
        memcpy(session->champion_data[i], chp, 261);
        chp += 261;
    }

    if (buf_size >= (size_t)DM2_SESSION_EXT_V1_SERIALIZED_SIZE) {
        ext = buf + DM2_SESSION_BASE_SERIALIZED_SIZE;
        memcpy(session->original_global_flags, ext, DM2_GLOBAL_FLAGS_SIZE);
        ext += DM2_GLOBAL_FLAGS_SIZE;
        memcpy(session->original_global_bytes, ext, DM2_GLOBAL_BYTES_SIZE);
        ext += DM2_GLOBAL_BYTES_SIZE;
        for (int i = 0; i < DM2_GLOBAL_WORDS_SIZE; i++) {
            session->original_global_words[i] =
                (uint16_t)ext[i * 2 + 0] |
                ((uint16_t)ext[i * 2 + 1] << 8);
        }
        ext += DM2_GLOBAL_WORDS_SIZE * 2;
        memcpy(session->original_spell_effects, ext,
               DM2_GLOBAL_SPELL_EFFECTS_SIZE);
        ext += DM2_GLOBAL_SPELL_EFFECTS_SIZE;
        session->original_timer_count = *ext++;
        if (session->original_timer_count > DM2_MAX_TIMERS) {
            return -1;
        }
        for (int i = 0; i < DM2_MAX_TIMERS; i++) {
            DM2_TimerEntry *timer = &session->original_timers[i];
            timer->timer_id =
                (uint16_t)ext[0] | ((uint16_t)ext[1] << 8);
            timer->current_tick =
                (uint16_t)ext[2] | ((uint16_t)ext[3] << 8);
            timer->interval_ticks =
                (uint16_t)ext[4] | ((uint16_t)ext[5] << 8);
            timer->flags =
                (uint16_t)ext[6] | ((uint16_t)ext[7] << 8);
            timer->user_data =
                (uint16_t)ext[8] | ((uint16_t)ext[9] << 8);
            ext += DM2_TIMER_ENTRY_SIZE;
        }
        if (buf_size >= (size_t)DM2_SESSION_EXT_V2_SERIALIZED_SIZE) {
            session->original_leader_hand_object =
                ((uint32_t)ext[0]) |
                ((uint32_t)ext[1] << 8) |
                ((uint32_t)ext[2] << 16) |
                ((uint32_t)ext[3] << 24);
            ext += 4;
        }
        if (buf_size >= (size_t)DM2_SESSION_EXT_V3_SERIALIZED_SIZE) {
            session->original_minions.count = *ext++;
            if (session->original_minions.count > DM2_MAX_MINIONS) {
                return -1;
            }
            for (int i = 0; i < DM2_MAX_MINIONS; i++) {
                DM2_MinionAssoc *m = &session->original_minions.entries[i];
                m->object_id =
                    ((uint32_t)ext[0]) |
                    ((uint32_t)ext[1] << 8) |
                    ((uint32_t)ext[2] << 16) |
                    ((uint32_t)ext[3] << 24);
                m->owner_champion =
                    ((uint32_t)ext[4]) |
                    ((uint32_t)ext[5] << 8) |
                    ((uint32_t)ext[6] << 16) |
                    ((uint32_t)ext[7] << 24);
                ext += 8;
            }
        }
    }

    /* Validate deserialized session */
    if (!dm2_v1_session_validate(session)) return -1;

    return 0;
}

static int dm2_v1_read_payload_i32_le(const uint8_t *buf,
                                      size_t size,
                                      size_t *pos,
                                      int *out)
{
    uint32_t value;
    if (!buf || !pos || !out || *pos > size || size - *pos < 4u) {
        return 0;
    }
    value = ((uint32_t)buf[*pos + 0u]) |
            ((uint32_t)buf[*pos + 1u] << 8) |
            ((uint32_t)buf[*pos + 2u] << 16) |
            ((uint32_t)buf[*pos + 3u] << 24);
    *pos += 4u;
    *out = (int)value;
    return 1;
}

static int dm2_v1_read_payload_tagged_blob(const uint8_t *buf,
                                           size_t size,
                                           size_t *pos,
                                           const char tag[4],
                                           const uint8_t **out_data,
                                           size_t *out_size)
{
    int blob_size;

    if (!buf || !pos || !tag || !out_data || !out_size ||
        *pos > size || size - *pos < 8u) {
        return 0;
    }
    if (memcmp(buf + *pos, tag, 4u) != 0) {
        return 0;
    }
    *pos += 4u;
    if (!dm2_v1_read_payload_i32_le(buf, size, pos, &blob_size) ||
        blob_size < 0 ||
        (size_t)blob_size > size - *pos) {
        return -1;
    }
    *out_data = buf + *pos;
    *out_size = (size_t)blob_size;
    *pos += (size_t)blob_size;
    return 1;
}

static uint16_t dm2_v1_read_u16_le_at(const uint8_t *buf, size_t offset)
{
    return (uint16_t)buf[offset] | ((uint16_t)buf[offset + 1u] << 8);
}

static uint16_t dm2_v1_read_u16_at_order(const uint8_t *buf, size_t offset,
                                         int words_big_endian)
{
    if (words_big_endian) {
        return (uint16_t)(((uint16_t)buf[offset] << 8) |
                          (uint16_t)buf[offset + 1u]);
    }
    return dm2_v1_read_u16_le_at(buf, offset);
}

static uint32_t dm2_v1_read_u32_le_at(const uint8_t *buf, size_t offset)
{
    return ((uint32_t)buf[offset]) |
           ((uint32_t)buf[offset + 1u] << 8) |
           ((uint32_t)buf[offset + 2u] << 16) |
           ((uint32_t)buf[offset + 3u] << 24);
}

static uint32_t dm2_v1_read_u32_at_order(const uint8_t *buf, size_t offset,
                                         int words_big_endian)
{
    if (words_big_endian) {
        return ((uint32_t)buf[offset] << 24) |
               ((uint32_t)buf[offset + 1u] << 16) |
               ((uint32_t)buf[offset + 2u] << 8) |
               (uint32_t)buf[offset + 3u];
    }
    return dm2_v1_read_u32_le_at(buf, offset);
}

static int dm2_v1_import_original_minion_blob(DM2_V1_SessionState *session,
                                              const uint8_t *blob,
                                              size_t blob_size)
{
    size_t pos = 0u;
    int count;

    if (!session || !blob || blob_size < 4u) return -1;
    if (!dm2_v1_read_payload_i32_le(blob, blob_size, &pos, &count) ||
        count < 0 || count > DM2_MAX_MINIONS) {
        return -1;
    }
    if ((size_t)count * 8u > blob_size - pos) return -1;
    memset(&session->original_minions, 0, sizeof(session->original_minions));
    session->original_minions.count = (uint8_t)count;
    for (int i = 0; i < count; i++) {
        session->original_minions.entries[i].object_id =
            dm2_v1_read_u32_le_at(blob, pos);
        session->original_minions.entries[i].owner_champion =
            dm2_v1_read_u32_le_at(blob, pos + 4u);
        pos += 8u;
    }
    return pos == blob_size ? 0 : -1;
}

static int dm2_v1_import_original_optional_sections(
    DM2_V1_SessionState *session,
    const uint8_t *buf,
    size_t size,
    size_t *pos)
{
    const uint8_t *blob = NULL;
    size_t blob_size = 0u;
    int r;

    if (!session || !buf || !pos) return -1;

    while (*pos < size) {
        if (size - *pos < 8u) return -1;

        r = dm2_v1_read_payload_tagged_blob(buf, size, pos, "GFLG",
                                            &blob, &blob_size);
        if (r < 0) return -1;
        if (r > 0) {
            if (dm2_suppress_decode_global_flags(
                    blob, blob_size, session->original_global_flags, 0) !=
                (int)blob_size) {
                return -1;
            }
            continue;
        }

        r = dm2_v1_read_payload_tagged_blob(buf, size, pos, "GBYT",
                                            &blob, &blob_size);
        if (r < 0) return -1;
        if (r > 0) {
            if (dm2_suppress_decode_global_bytes(
                    blob, blob_size, session->original_global_bytes, 0) !=
                (int)blob_size) {
                return -1;
            }
            continue;
        }

        r = dm2_v1_read_payload_tagged_blob(buf, size, pos, "GWRD",
                                            &blob, &blob_size);
        if (r < 0) return -1;
        if (r > 0) {
            if (dm2_suppress_decode_global_words(
                    blob, blob_size, session->original_global_words, 0) !=
                (int)blob_size) {
                return -1;
            }
            continue;
        }

        r = dm2_v1_read_payload_tagged_blob(buf, size, pos, "SPFX",
                                            &blob, &blob_size);
        if (r < 0) return -1;
        if (r > 0) {
            if (dm2_suppress_decode_spell_effects(
                    blob, blob_size, session->original_spell_effects, 0) !=
                (int)blob_size) {
                return -1;
            }
            continue;
        }

        r = dm2_v1_read_payload_tagged_blob(buf, size, pos, "TMR0",
                                            &blob, &blob_size);
        if (r < 0) return -1;
        if (r > 0) {
            size_t timer_pos = 0u;
            int timer_count;

            if (!dm2_v1_read_payload_i32_le(blob, blob_size,
                                            &timer_pos, &timer_count) ||
                timer_count < 0 ||
                timer_count > DM2_MAX_TIMERS) {
                return -1;
            }
            session->original_timer_count = (uint8_t)timer_count;
            for (int i = 0; i < timer_count; i++) {
                int timer_size;
                if (!dm2_v1_read_payload_i32_le(blob, blob_size,
                                                &timer_pos, &timer_size) ||
                    timer_size <= 0 ||
                    (size_t)timer_size > blob_size - timer_pos ||
                    dm2_suppress_decode_timer(
                        blob + timer_pos,
                        (size_t)timer_size,
                        &session->original_timers[i],
                        0) != timer_size) {
                    return -1;
                }
                timer_pos += (size_t)timer_size;
            }
            if (timer_pos != blob_size) return -1;
            continue;
        }

        r = dm2_v1_read_payload_tagged_blob(buf, size, pos, "MIN0",
                                            &blob, &blob_size);
        if (r < 0) return -1;
        if (r > 0) {
            if (dm2_v1_import_original_minion_blob(session, blob,
                                                  blob_size) != 0) {
                return -1;
            }
            continue;
        }

        return -1;
    }
    return 0;
}

static void dm2_v1_apply_original_gamestate(DM2_V1_SessionState *session,
                                            const DM2_GameStateBlock *gs)
{
    if (!session || !gs) return;

    /* GAME_LOAD/SKLOAD restores the saved game-state and its following
     * SUPPRESS champion records.  Do not seed that import with
     * The test-only session fixture's fixed party, gold and entrance pose are
     * not values owned by this original payload.
     * A later malformed champion section must therefore leave no invented
     * party behind. Source: SKWINSPX/src/v4/skcore.cpp GAME_LOAD/SKLOAD
     * reads the game-state block and saved records as one transaction. */
    memset(session, 0, sizeof(*session));
    session->game_tick = gs->dwGameTick;
    session->rng_seed = gs->dwRandomSeed;
    session->party_x = gs->wPlayerPosX;
    session->party_y = gs->wPlayerPosY;
    session->party_dir = (uint8_t)(gs->wPlayerDir & 3u);
    session->party_level = (uint8_t)(gs->wPlayerMap & 0xFFu);
    session->leader_index = (uint8_t)(gs->wChampionLeader & 3u);
    /* c_savegame.cpp:1504-1509 maps byte 44 to v1e1483. The old byte-22
     * "rain_state" array overlapped unrelated dw22/dw26 state. */
    session->rain_intensity = gs->bRainStrength;
}

static int dm2_v1_decode_original_champions(DM2_V1_SessionState *session,
                                            const uint8_t *buf,
                                            size_t buf_size,
                                            size_t *pos,
                                            int length_prefixed,
                                            int requested_champions)
{
    int decoded_champions = 0;

    if (!session || !buf || !pos || *pos > buf_size) return -1;
    if (requested_champions < 0) requested_champions = 0;
    if (requested_champions > 4) requested_champions = 4;

    while (*pos < buf_size && decoded_champions < requested_champions) {
        int champ_size;
        DM2_ChampionRecord *champ =
            (DM2_ChampionRecord *)session->champion_data[decoded_champions];
        uint8_t *raw = session->original_champion_records[decoded_champions];

        if (length_prefixed) {
            if (!dm2_v1_read_payload_i32_le(buf, buf_size, pos,
                                            &champ_size) ||
                champ_size <= 0 ||
                (size_t)champ_size > buf_size - *pos) {
                return -1;
            }
        } else {
            champ_size = (int)(buf_size - *pos);
        }

        /* SKWINDOS c_savegame.cpp calls SKW_SUPPRESS_READER directly over
         * c_hero (0x107 bytes) with table1d6356.  Decode that source record
         * first, then copy only independently proven fields into the legacy
         * convenience view. */
        memset(raw, 0, DM2_V1_ORIGINAL_CHAMPION_RECORD_SIZE);
        champ_size = dm2_suppress_decode(buf + *pos, (size_t)champ_size,
                                         s_dm2_pc_dos_champion_suppress_mask,
                                         DM2_V1_ORIGINAL_CHAMPION_RECORD_SIZE,
                                         raw, 0);
        if (champ_size <= 0) return -1;
        dm2_v1_copy_original_champion_fields(champ, raw);
        *pos += (size_t)champ_size;
        decoded_champions++;
    }

    if (decoded_champions <= 0) return -1;
    session->champion_count = (uint8_t)decoded_champions;
    session->original_champion_records_valid = 1u;
    if (session->leader_index >= session->champion_count) {
        session->leader_index = 0;
    }
    return 0;
}

static uint32_t dm2_v1_raw_sksave_hash(const uint8_t *data, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;

    if (!data || size == 0u) return 0u;
    for (i = 0u; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

static uint32_t dm2_v1_raw_sksave_hash_extend(uint32_t hash,
                                               const uint8_t *data,
                                               size_t size)
{
    size_t i;

    if (!data) return 0u;
    for (i = 0u; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

static int dm2_v1_parse_raw_sksave_dungeon_prefix(
    const uint8_t *buf,
    size_t buf_size,
    int words_big_endian,
    DM2_V1_OriginalRawDungeonReceipt *out_receipt)
{
    int map_count;
    size_t column_index_base;
    size_t total_columns = 0u;
    size_t minimum_map_data_bytes = 0u;
    size_t map_data_bytes;
    size_t sft_count;
    size_t text_words;
    size_t cursor;
    DM2_V1_OriginalRawDungeonReceipt candidate;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!buf || !out_receipt ||
        buf_size < (size_t)(DM2_RAW_DUNGEON_HEADER_SIZE +
                            DM2_RAW_MAP_DESC_SIZE)) {
        return 0;
    }
    memset(&candidate, 0, sizeof(candidate));
    candidate.words_big_endian = words_big_endian ? 1u : 0u;

    /* docs/dm2/dm2_save_format.md: original SKSave bodies start with a 44-byte
     * dungeon header and 16-byte map descriptors. This bounded locator mirrors
     * dm2_v1_dungeon_loader.c's skproject-layout math, then hands off at the
     * documented game-state SUPPRESS block. */
    map_count = (int)buf[4];
    if (map_count < 1 || map_count > 64) return 0;
    column_index_base = (size_t)DM2_RAW_DUNGEON_HEADER_SIZE +
                        (size_t)map_count * DM2_RAW_MAP_DESC_SIZE;
    if (column_index_base > buf_size) return 0;

    for (int i = 0; i < map_count; i++) {
        const size_t desc_off = (size_t)DM2_RAW_DUNGEON_HEADER_SIZE +
                                (size_t)i * DM2_RAW_MAP_DESC_SIZE;
        const uint16_t w8 = dm2_v1_read_u16_at_order(buf, desc_off + 8u,
                                                     words_big_endian);
        const size_t rel = dm2_v1_read_u16_at_order(buf, desc_off + 0u,
                                                    words_big_endian);
        const size_t width = (size_t)(((w8 >> 6) & 0x1Fu) + 1u);
        const size_t height = (size_t)(((w8 >> 11) & 0x1Fu) + 1u);
        size_t end;

        if (width == 0u || width > 64u || height == 0u || height > 64u) {
            return 0;
        }
        end = rel + width * height;
        if (end < rel) return 0;
        if (end > minimum_map_data_bytes) minimum_map_data_bytes = end;
        total_columns += width;
        if (total_columns > 4096u) return 0;
        candidate.map_widths[i] = (uint8_t)width;
        candidate.map_heights[i] = (uint8_t)height;
        candidate.map_level_numbers[i] = (uint8_t)(w8 & 0x3fu);
        candidate.map_data_relative_offsets[i] = (uint16_t)rel;
    }
    if (minimum_map_data_bytes == 0u) return 0;

    /* SKProject c_savegame.cpp::DM2_READ_DUNGEON_STRUCTURE reads the
     * 44-byte File_header at savegamep4 and assigns w8 from byte offset 8
     * after changing to map 0. Keep this saved pose distinct from the
     * mounted DUNGEON.DAT File_header pose. */
    {
        const uint16_t start_pose = dm2_v1_read_u16_at_order(
            buf, 8u, words_big_endian);
        const uint8_t x = (uint8_t)(start_pose & 0x1fu);
        const uint8_t y = (uint8_t)((start_pose >> 5) & 0x1fu);
        candidate.start_x = x;
        candidate.start_y = y;
        candidate.start_direction = (uint8_t)((start_pose >> 10) & 0x03u);
        candidate.start_pose_valid =
            x < candidate.map_widths[0] && y < candidate.map_heights[0];
    }

    sft_count = dm2_v1_read_u16_at_order(buf, 10u, words_big_endian);
    text_words = dm2_v1_read_u16_at_order(buf, 6u, words_big_endian);
    map_data_bytes = dm2_v1_read_u16_at_order(buf, 2u, words_big_endian);
    /* c_savegame.cpp::DM2_READ_DUNGEON_STRUCTURE reads warr_00[1] bytes
     * into v1e03e0. Descriptor geometry proves only a lower bound; it must
     * never replace this source-owned saved length. */
    if (map_data_bytes < minimum_map_data_bytes) return 0;
    cursor = column_index_base + total_columns * 2u +
             sft_count * 2u + text_words * 2u;
    if (cursor < column_index_base || cursor > buf_size) return 0;

    candidate.map_count = (uint8_t)map_count;
    candidate.map_data_byte_count = (uint16_t)map_data_bytes;
    candidate.column_index_count = (uint16_t)total_columns;
    candidate.ground_stack_count = (uint16_t)sft_count;
    candidate.text_word_count = (uint16_t)text_words;
    candidate.text_data_offset = column_index_base + total_columns * 2u +
                                 sft_count * 2u;
    candidate.descriptor_hash = dm2_v1_raw_sksave_hash(
        buf + DM2_RAW_DUNGEON_HEADER_SIZE,
        (size_t)map_count * DM2_RAW_MAP_DESC_SIZE);
    candidate.column_index_hash = dm2_v1_raw_sksave_hash(
        buf + column_index_base, total_columns * 2u);
    candidate.ground_stack_hash = dm2_v1_raw_sksave_hash(
        buf + column_index_base + total_columns * 2u, sft_count * 2u);
    candidate.text_hash = dm2_v1_raw_sksave_hash(
        buf + column_index_base + total_columns * 2u + sft_count * 2u,
        text_words * 2u);

    for (int i = 0; i < DM2_RAW_THING_TYPE_COUNT; i++) {
        const size_t count = dm2_v1_read_u16_at_order(
            buf, 12u + (size_t)i * 2u, words_big_endian);
        const size_t bytes = (size_t)s_dm2_raw_db_record_size[i];
        const size_t pool_bytes = count * bytes;
        if (bytes != 0u && pool_bytes / bytes != count) return 0;
        if (pool_bytes > buf_size - cursor) return 0;
        candidate.db_record_counts[i] = (uint16_t)count;
        candidate.db_pool_offsets[i] = cursor;
        candidate.db_pool_hashes[i] = dm2_v1_raw_sksave_hash(
            buf + cursor, pool_bytes);
        cursor += pool_bytes;
    }
    if (map_data_bytes > buf_size - cursor) return 0;
    candidate.map_data_offset = cursor;
    candidate.map_data_base = (uint32_t)cursor;
    candidate.map_data_hash = dm2_v1_raw_sksave_hash(buf + cursor,
                                                     map_data_bytes);
    for (int i = 0; i < map_count; ++i) {
        const size_t offset = (size_t)candidate.map_data_relative_offsets[i];
        const size_t bytes = (size_t)candidate.map_widths[i] *
                             (size_t)candidate.map_heights[i];
        if (offset > map_data_bytes || bytes > map_data_bytes - offset)
            return 0;
        candidate.map_data_raw_hashes[i] = dm2_v1_raw_sksave_hash(
            buf + cursor + offset, bytes);
    }
    cursor += map_data_bytes;
    /* A receipt consumer may deliberately retain only the exact dungeon
     * prefix.  Full raw-SKSave ingestion still requires the following
     * SUPPRESS stream in dm2_v1_session_import_raw_sksave_payload(). */
    if (cursor > buf_size) return 0;

    candidate.prefix_hash = dm2_v1_raw_sksave_hash(buf, cursor);
    candidate.suppress_state_offset = cursor;
    candidate.valid = candidate.descriptor_hash != 0u &&
                      candidate.column_index_hash != 0u &&
                      candidate.map_data_hash != 0u;
    if (!candidate.valid) return 0;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_dungeon_receipt(
    const uint8_t *buf,
    size_t buf_size,
    DM2_V1_OriginalRawDungeonReceipt *out_receipt)
{
    return dm2_v1_parse_raw_sksave_dungeon_prefix(buf, buf_size,
                                                   0, out_receipt);
}

int dm2_v1_original_raw_sksave_dungeon_receipt_ordered(
    const uint8_t *buf, size_t buf_size, int words_big_endian,
    DM2_V1_OriginalRawDungeonReceipt *out_receipt)
{
    return dm2_v1_parse_raw_sksave_dungeon_prefix(
        buf, buf_size, words_big_endian ? 1 : 0, out_receipt);
}

int dm2_v1_original_raw_sksave_map_receipt(
    const uint8_t *buf,
    size_t buf_size,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon,
    int map,
    DM2_V1_OriginalRawMapReceipt *out_receipt)
{
    DM2_V1_OriginalRawMapReceipt candidate;
    size_t offset;
    size_t byte_count;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!buf || !dungeon || !dungeon->valid || !out_receipt ||
        map < 0 || map >= (int)dungeon->map_count ||
        map >= DM2_RAW_SKSAVE_MAX_MAPS) {
        return 0;
    }
    offset = (size_t)dungeon->map_data_base +
             (size_t)dungeon->map_data_relative_offsets[map];
    byte_count = (size_t)dungeon->map_widths[map] *
                 (size_t)dungeon->map_heights[map];
    if (offset > buf_size || byte_count > buf_size - offset ||
        byte_count == 0u ||
        dm2_v1_raw_sksave_hash(buf + offset, byte_count) !=
            dungeon->map_data_raw_hashes[map]) {
        return 0;
    }
    candidate.valid = 1;
    candidate.map = (uint8_t)map;
    candidate.width = dungeon->map_widths[map];
    candidate.height = dungeon->map_heights[map];
    candidate.raw_offset = (uint32_t)offset;
    candidate.byte_count = (uint32_t)byte_count;
    candidate.raw_hash = dungeon->map_data_raw_hashes[map];
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_tile_record_link(
    const uint8_t *buf,
    size_t buf_size,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon,
    int map,
    int x,
    int y,
    uint16_t *out_link)
{
    size_t column_index_base;
    size_t ground_stack_base;
    size_t column_base = 0u;
    size_t object_index;
    size_t prior_y;
    size_t i;
    uint8_t tile;

    if (out_link) *out_link = 0xfffeu;
    if (!buf || !dungeon || !dungeon->valid || !out_link || map < 0 ||
        map >= (int)dungeon->map_count || x < 0 || y < 0 ||
        x >= (int)dungeon->map_widths[map] ||
        y >= (int)dungeon->map_heights[map]) {
        return 0;
    }
    column_index_base = (size_t)DM2_RAW_DUNGEON_HEADER_SIZE +
                        (size_t)dungeon->map_count * DM2_RAW_MAP_DESC_SIZE;
    ground_stack_base = column_index_base +
                        (size_t)dungeon->column_index_count * 2u;
    if (column_index_base > buf_size ||
        (size_t)dungeon->column_index_count >
            (buf_size - column_index_base) / 2u ||
        ground_stack_base > buf_size ||
        (size_t)dungeon->ground_stack_count >
            (buf_size - ground_stack_base) / 2u) {
        return 0;
    }
    for (i = 0u; i < (size_t)map; ++i) {
        column_base += dungeon->map_widths[i];
    }
    if (column_base + (size_t)x >= (size_t)dungeon->column_index_count) {
        return 0;
    }
    tile = buf[(size_t)dungeon->map_data_base +
               (size_t)dungeon->map_data_relative_offsets[map] +
               (size_t)x * dungeon->map_heights[map] + (size_t)y];
    if ((tile & 0x10u) == 0u) {
        *out_link = 0xfffeu;
        return 1;
    }
    object_index = (size_t)dm2_v1_read_u16_at_order(
        buf, column_index_base + (column_base + (size_t)x) * 2u,
        dungeon->words_big_endian);
    for (prior_y = 0u; prior_y < (size_t)y; ++prior_y) {
        uint8_t prior_tile = buf[(size_t)dungeon->map_data_base +
            (size_t)dungeon->map_data_relative_offsets[map] +
            (size_t)x * dungeon->map_heights[map] + prior_y];
        if ((prior_tile & 0x10u) != 0u) ++object_index;
    }
    if (object_index >= (size_t)dungeon->ground_stack_count) return 0;
    *out_link = dm2_v1_read_u16_at_order(
        buf, ground_stack_base + object_index * 2u,
        dungeon->words_big_endian);
    if (*out_link != 0xfffeu) {
        const unsigned int pool = ((unsigned int)*out_link >> 10) & 0x0fu;
        const unsigned int index = (unsigned int)*out_link & 0x03ffu;
        /* DM2_GET_ADDRESS_OF_RECORD accepts only an allocated source pool
         * and its 10-bit record index.  A corrupt saved ground-stack link
         * must fail before READ_SKSAVE_DUNGEON consumes a single record bit. */
        if (pool >= DM2_RAW_SKSAVE_DB_POOL_COUNT ||
            index >= dungeon->db_record_counts[pool]) {
            *out_link = 0xfffeu;
            return 0;
        }
    }
    return 1;
}

/* GAME_LOAD's three fixed globals sections (sksvgame.cpp:1512-1514):
 * (1 x 8), (1 x 0x40) and (2 x 0x40) = 8, 64 and 128 bytes, matching the
 * writer at :2235-2239. dm2_suppress_reader_read indexes mask[i] for
 * i < count, so count is a byte total and the mask must be that long; the
 * all-ones mask here is 2 bytes, so the sections are read element by element
 * exactly as the writer emits them. */
static int dm2_new_game_read_fixed_globals(
    DM2_SuppressReader *reader, const uint8_t *full_mask,
    uint8_t *v1e0104, size_t v1e0104_len,
    uint8_t *globalb, size_t globalb_len,
    uint8_t *globalw, size_t globalw_len)
{
    size_t i;
    for (i = 0u; i < v1e0104_len; ++i)
        if (dm2_suppress_reader_read(reader, full_mask, 1u, v1e0104 + i, 0u))
            return 1;
    for (i = 0u; i < globalb_len; ++i)
        if (dm2_suppress_reader_read(reader, full_mask, 1u, globalb + i, 0u))
            return 1;
    for (i = 0u; i + 1u < globalw_len; i += 2u)
        if (dm2_suppress_reader_read(reader, full_mask, 2u, globalw + i, 0u))
            return 1;
    return 0;
}

static int dm2_v1_original_raw_sksave_fixed_state_receipt_ordered_impl(
    const uint8_t *buf, size_t buf_size,
    int words_big_endian,
    DM2_V1_OriginalRawSaveStateReceipt *out_receipt)
{
    DM2_V1_OriginalRawSaveStateReceipt candidate;
    DM2_SuppressReader reader;
    uint8_t savegame_buffer[60];
    uint8_t full_mask[2] = { 0xffu, 0xffu };
    uint8_t v1e0104[8];
    uint8_t globalb[64];
    uint8_t globalw[128];
    uint8_t hero[263];
    uint8_t save_state[DM2_V1_ORIGINAL_SAVEGAMES1_SIZE];
    uint8_t timer[12];
    const uint8_t *hero_mask;
    const uint8_t *save_state_mask;
    const uint8_t *timer_mask;
    size_t timer_mask_size = 0u;
    uint32_t fixed_hash = 2166136261u;
    uint32_t heroes_hash = 2166136261u;
    uint32_t timers_hash = 2166136261u;
    uint16_t hero_count;
    uint16_t timer_count;
    uint16_t i;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!buf || !out_receipt ||
        !dm2_v1_parse_raw_sksave_dungeon_prefix(buf, buf_size,
                                                words_big_endian,
                                                &candidate.dungeon) ||
        !candidate.dungeon.valid ||
        candidate.dungeon.suppress_state_offset >= buf_size) {
        return 0;
    }
    hero_mask = dm2_v1_save_mask_hero();
    save_state_mask = dm2_v1_save_mask_save_state();
    timer_mask = dm2_v1_save_vsgame_raw(&timer_mask_size);
    if (!hero_mask || !save_state_mask || !timer_mask || timer_mask_size < sizeof(timer)) {
        return 0;
    }

    /* ReDMCSB/SKProject sksvgame.cpp::DM2_GAME_LOAD lines 1482-1525:
     * every read below deliberately shares this one MSB-first reader. */
    dm2_suppress_reader_init(&reader,
                             buf + candidate.dungeon.suppress_state_offset,
                             buf_size - candidate.dungeon.suppress_state_offset);
    /* SUPPRESS only writes mask-selected bits.  A receipt must never hash
     * whatever happened to be on Firestaff's stack for the unselected bits;
     * zero gives those non-serialised bits one canonical, non-source value.
     * The original destination structs are already owned by GAME_LOAD here;
     * this read-only decoder has no such live owner. */
    memset(savegame_buffer, 0, sizeof(savegame_buffer));
    if (dm2_suppress_reader_read(&reader,
                                 dm2_v1_save_mask_savegame_buffer(),
                                 sizeof(savegame_buffer), savegame_buffer,
                                 0u) != 0) {
        return 0;
    }
    hero_count = dm2_v1_read_u16_at_order(savegame_buffer, 8u,
                                          words_big_endian);
    timer_count = dm2_v1_read_u16_at_order(savegame_buffer, 20u,
                                           words_big_endian);
    /* The original party is limited to four. Keep timer work bounded for a
     * malformed external file; this receipt is never a resume admission. */
    if (hero_count > 4u || timer_count > 4096u) return 0;
    candidate.game_tick = dm2_v1_read_u32_at_order(savegame_buffer, 0u,
                                                   words_big_endian);
    candidate.random_seed = dm2_v1_read_u32_at_order(savegame_buffer, 4u,
                                                     words_big_endian);
    candidate.champion_count = hero_count;
    candidate.party_x = dm2_v1_read_u16_at_order(savegame_buffer, 10u,
                                                 words_big_endian);
    candidate.party_y = dm2_v1_read_u16_at_order(savegame_buffer, 12u,
                                                 words_big_endian);
    candidate.party_direction = dm2_v1_read_u16_at_order(savegame_buffer, 14u,
                                                         words_big_endian);
    candidate.party_map = dm2_v1_read_u16_at_order(savegame_buffer, 16u,
                                                   words_big_endian);
    candidate.leader_index = dm2_v1_read_u16_at_order(savegame_buffer, 18u,
                                                      words_big_endian);
    candidate.timer_count = timer_count;
    /* SKProject sksvgame.cpp:47/1415 DM2_GAME_LOAD reads this exact 0x3c-byte
     * s_savegamebuffer. Keep its identity
     * explicit: the buffer has no scalar gold/reputation field, while
     * gametime is maintained separately from this save buffer. */
    candidate.savegame_buffer_hash =
        dm2_v1_raw_sksave_hash(savegame_buffer, sizeof(savegame_buffer));
    if (candidate.savegame_buffer_hash == 0u) return 0;
    fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, savegame_buffer,
                                                sizeof(savegame_buffer));

    memset(v1e0104, 0, sizeof(v1e0104));
    memset(globalb, 0, sizeof(globalb));
    memset(globalw, 0, sizeof(globalw));
    /* sksvgame.cpp:1512-1514 reads (1 x 8), (1 x 0x40) and (2 x 0x40) = 8,
     * 64 and 128 bytes. Passing the element sizes as the count read only the
     * first element of each section, leaving the stream 1568 bits short.
     * dm2_suppress_reader_read indexes mask[i] for i < count, so the totals
     * cannot be passed either -- loop per element, like the writer. */
    if (dm2_new_game_read_fixed_globals(&reader, full_mask,
                                        v1e0104, sizeof(v1e0104),
                                        globalb, sizeof(globalb),
                                        globalw, sizeof(globalw)) != 0) {
        return 0;
    }
    candidate.v1e0104_hash = dm2_v1_raw_sksave_hash(v1e0104, sizeof(v1e0104));
    candidate.globalb_hash = dm2_v1_raw_sksave_hash(globalb, sizeof(globalb));
    candidate.globalw_hash = dm2_v1_raw_sksave_hash(globalw, sizeof(globalw));
    fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, v1e0104,
                                                sizeof(v1e0104));
    fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, globalb,
                                                sizeof(globalb));
    fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, globalw,
                                                sizeof(globalw));
    for (i = 0u; i < hero_count; ++i) {
        memset(hero, 0, sizeof(hero));
        if (dm2_suppress_reader_read(&reader, hero_mask, sizeof(hero), hero,
                                     0u) != 0) {
            return 0;
        }
        candidate.hero_hashes[i] = dm2_v1_raw_sksave_hash(hero, sizeof(hero));
        if (candidate.hero_hashes[i] == 0u) {
            return 0;
        }
        fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, hero,
                                                    sizeof(hero));
        heroes_hash = dm2_v1_raw_sksave_hash_extend(heroes_hash, hero,
                                                     sizeof(hero));
    }
    candidate.heroes_hash = heroes_hash ? heroes_hash : 1u;
    memset(save_state, 0, sizeof(save_state));
    if (dm2_suppress_reader_read(&reader, save_state_mask, sizeof(save_state),
                                 save_state, 0u) != 0) {
        return 0;
    }
    candidate.save_state_hash = dm2_v1_raw_sksave_hash(save_state,
                                                        sizeof(save_state));
    fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, save_state,
                                                sizeof(save_state));
    /* SKProject sksvgame.cpp::DM2_GAME_LOAD reads the six-byte c_wbbb
     * (ddat.savegames1) before c_tim, without flushing SUPPRESS. This is a
     * bitstream boundary; retain only the raw hash because no source field
     * here owns session gold, reputation, or time. */
    candidate.timer_bitstream_offset =
        candidate.dungeon.suppress_state_offset + reader.position;
    candidate.timer_bitstream_bits_remaining = reader.bits_remaining;
    candidate.timer_bitstream_current_byte = reader.current_byte;
    for (i = 0u; i < timer_count; ++i) {
        memset(timer, 0, sizeof(timer));
        if (dm2_suppress_reader_read(&reader, timer_mask, sizeof(timer), timer,
                                     0u) != 0) {
            return 0;
        }
        fixed_hash = dm2_v1_raw_sksave_hash_extend(fixed_hash, timer,
                                                    sizeof(timer));
        timers_hash = dm2_v1_raw_sksave_hash_extend(timers_hash, timer,
                                                     sizeof(timer));
    }
    candidate.timers_hash = timers_hash ? timers_hash : 1u;
    candidate.fixed_sections_hash = fixed_hash ? fixed_hash : 1u;
    candidate.record_link_bitstream_offset =
        candidate.dungeon.suppress_state_offset + reader.position;
    candidate.record_link_bitstream_bits_remaining = reader.bits_remaining;
    candidate.valid = candidate.v1e0104_hash != 0u &&
                      candidate.globalb_hash != 0u &&
                      candidate.globalw_hash != 0u &&
                      candidate.savegame_buffer_hash != 0u &&
                      candidate.save_state_hash != 0u &&
                      candidate.fixed_sections_hash != 0u &&
                      candidate.record_link_bitstream_offset <= buf_size;
    if (!candidate.valid) return 0;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_fixed_state_receipt(
    const uint8_t *buf, size_t buf_size,
    DM2_V1_OriginalRawSaveStateReceipt *out_receipt)
{
    return dm2_v1_original_raw_sksave_fixed_state_receipt_ordered_impl(
        buf, buf_size, 0, out_receipt);
}

int dm2_v1_original_raw_sksave_fixed_state_receipt_ordered(
    const uint8_t *buf, size_t buf_size, int words_big_endian,
    DM2_V1_OriginalRawSaveStateReceipt *out_receipt)
{
    return dm2_v1_original_raw_sksave_fixed_state_receipt_ordered_impl(
        buf, buf_size, words_big_endian ? 1 : 0, out_receipt);
}

int dm2_v1_original_raw_sksave_materialize_heroes(
    const uint8_t *buf,
    size_t buf_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state_receipt,
    DM2_V1_Hero *out_heroes,
    size_t hero_capacity)
{
    DM2_SuppressReader reader;
    uint8_t discard[128];
    const uint8_t *hero_mask;
    uint8_t full_mask[2] = { 0xffu, 0xffu };
    uint16_t i;

    if (!buf || !state_receipt || !state_receipt->valid ||
        state_receipt->champion_count > hero_capacity ||
        (state_receipt->champion_count > 0u && !out_heroes) ||
        state_receipt->dungeon.suppress_state_offset >= buf_size) {
        return 0;
    }
    hero_mask = dm2_v1_save_mask_hero();
    if (!hero_mask) return 0;

    /* Re-enter the one original GAME_LOAD SUPPRESS stream.  Do not seek to
     * a guessed c_hero offset: savegamebuffer and the three preceding global
     * sections may end mid-byte.  These reads intentionally mirror
     * dm2_v1_original_raw_sksave_fixed_state_receipt and SKProject
     * sksvgame.cpp::DM2_GAME_LOAD lines 1482-1504. */
    dm2_suppress_reader_init(&reader,
                             buf + state_receipt->dungeon.suppress_state_offset,
                             buf_size - state_receipt->dungeon.suppress_state_offset);
    memset(discard, 0, sizeof(discard));
    if (dm2_suppress_reader_read(&reader,
                                 dm2_v1_save_mask_savegame_buffer(),
                                 60u, discard, 0u) != 0 ||
        /* Same three sections as sksvgame.cpp:1512-1514. They are skipped
         * rather than retained, but must still be *consumed* in full or the
         * hero reads below start 1568 bits early. */
        dm2_new_game_read_fixed_globals(&reader, full_mask,
                                        discard, 8u,
                                        discard, 64u,
                                        discard, 128u) != 0) {
        return 0;
    }
    for (i = 0u; i < state_receipt->champion_count; ++i) {
        memset(&out_heroes[i], 0, sizeof(out_heroes[i]));
        if (dm2_suppress_reader_read(&reader, hero_mask,
                                     sizeof(out_heroes[i]),
                                     (uint8_t *)&out_heroes[i], 0u) != 0 ||
            dm2_v1_raw_sksave_hash((const uint8_t *)&out_heroes[i],
                                    sizeof(out_heroes[i])) !=
                state_receipt->hero_hashes[i]) {
            memset(out_heroes, 0,
                   (size_t)state_receipt->champion_count * sizeof(*out_heroes));
            return 0;
        }
    }
    return 1;
}

int dm2_v1_original_raw_sksave_decode_timer_stream(
    const uint8_t *buf,
    size_t buf_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state_receipt,
    uint8_t *out_records,
    size_t record_capacity,
    DM2_V1_OriginalRawTimerStreamReceipt *out_receipt)
{
    DM2_V1_OriginalRawTimerStreamReceipt candidate;
    DM2_SuppressReader reader;
    const uint8_t *timer_mask;
    size_t timer_mask_size = 0u;
    uint16_t i;
    uint32_t raw_hash = 2166136261u;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!buf || !state_receipt || !state_receipt->valid || !out_receipt ||
        state_receipt->timer_count > record_capacity ||
        (state_receipt->timer_count > 0u && !out_records) ||
        state_receipt->timer_bitstream_offset > buf_size ||
        state_receipt->record_link_bitstream_offset > buf_size ||
        state_receipt->timer_bitstream_bits_remaining > 7u) {
        return 0;
    }
    timer_mask = dm2_v1_save_vsgame_raw(&timer_mask_size);
    if (!timer_mask || timer_mask_size < DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE) {
        return 0;
    }

    /* The fixed-state receipt records the exact carry byte and bit count at
     * the c_tim boundary.  Re-enter the same MSB-first reader instead of
     * treating the section as byte-aligned. Source: SKProject
     * SKWINSPX/src/v5/sksvgame.cpp:1504-1519. */
    reader.data = buf;
    reader.size = buf_size;
    reader.position = state_receipt->timer_bitstream_offset;
    reader.current_byte = state_receipt->timer_bitstream_current_byte;
    reader.bits_remaining = state_receipt->timer_bitstream_bits_remaining;
    candidate.start_offset = reader.position;
    candidate.start_bits_remaining = reader.bits_remaining;
    candidate.timer_count = state_receipt->timer_count;
    for (i = 0u; i < state_receipt->timer_count; ++i) {
        uint8_t *record = out_records +
            (size_t)i * DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE;
        memset(record, 0, DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE);
        if (dm2_suppress_reader_read(
                &reader, timer_mask,
                DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE,
                record, 0u) != 0) {
            return 0;
        }
        raw_hash = dm2_v1_raw_sksave_hash_extend(
            raw_hash, record, DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE);
    }
    if (reader.position != state_receipt->record_link_bitstream_offset ||
        reader.bits_remaining !=
            state_receipt->record_link_bitstream_bits_remaining) {
        return 0;
    }
    candidate.end_offset = reader.position;
    candidate.end_bits_remaining = reader.bits_remaining;
    candidate.raw_hash = raw_hash ? raw_hash : 1u;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_game_load_prefix_receipt(
    const uint8_t *buf,
    size_t buf_size,
    DM2_V1_OriginalRawGameLoadPrefixReceipt *out_receipt)
{
    DM2_V1_OriginalRawGameLoadPrefixReceipt candidate;
    DM2_V1_SaveTimerRecord *timer_records = NULL;
    int16_t *timer_indices = NULL;
    size_t timer_bytes;
    uint16_t party_root = 0xfffeu;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!buf || !out_receipt ||
        !dm2_v1_original_raw_sksave_dungeon_receipt(
            buf, buf_size, &candidate.dungeon) ||
        !dm2_v1_original_raw_sksave_fixed_state_receipt(
            buf, buf_size, &candidate.fixed_state) ||
        !candidate.dungeon.valid || !candidate.fixed_state.valid ||
        candidate.dungeon.prefix_hash != candidate.fixed_state.dungeon.prefix_hash ||
        candidate.dungeon.suppress_state_offset !=
            candidate.fixed_state.dungeon.suppress_state_offset) {
        return 0;
    }

    timer_bytes = (size_t)candidate.fixed_state.timer_count *
        DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE;
    if (timer_bytes != 0u) {
        timer_records = (DM2_V1_SaveTimerRecord *)malloc(timer_bytes);
        timer_indices = (int16_t *)malloc(
            (size_t)candidate.fixed_state.timer_count * sizeof(*timer_indices));
        if (!timer_records || !timer_indices) {
            free(timer_indices);
            free(timer_records);
            return 0;
        }
    }
    if (!dm2_v1_original_raw_sksave_decode_timer_stream(
            buf, buf_size, &candidate.fixed_state, (uint8_t *)timer_records,
            candidate.fixed_state.timer_count, &candidate.timers) ||
        !candidate.timers.valid ||
        candidate.timers.raw_hash != candidate.fixed_state.timers_hash ||
        candidate.timers.end_offset !=
            candidate.fixed_state.record_link_bitstream_offset ||
        candidate.timers.end_bits_remaining !=
            candidate.fixed_state.record_link_bitstream_bits_remaining) {
        free(timer_indices);
        free(timer_records);
        return 0;
    }
    /* SKProject c_savegame.cpp:1517-1525 restores c_tim then invokes
     * DM2_SORT_TIMERS.  Keep the original c_timer.cpp comparator and heap
     * order beside this read-only receipt, but do not publish it as a live
     * queue before READ_SKSAVE_DUNGEON has supplied record ownership. */
    dm2_v1_save_timer_sort(timer_records, candidate.fixed_state.timer_count,
                           timer_indices);
    candidate.timer_queue_index_hash = 2166136261u;
    for (uint16_t i = 0u; i < candidate.fixed_state.timer_count; ++i) {
        uint8_t encoded_index[2];
        encoded_index[0] = (uint8_t)((uint16_t)timer_indices[i] & 0xffu);
        encoded_index[1] = (uint8_t)((uint16_t)timer_indices[i] >> 8);
        candidate.timer_queue_index_hash = dm2_v1_raw_sksave_hash_extend(
            candidate.timer_queue_index_hash, encoded_index,
            sizeof(encoded_index));
    }
    candidate.timer_queue_sorted = 1;
    free(timer_indices);
    free(timer_records);

    if (candidate.fixed_state.party_map < candidate.dungeon.map_count) {
        uint8_t width = candidate.dungeon.map_widths[candidate.fixed_state.party_map];
        uint8_t height = candidate.dungeon.map_heights[candidate.fixed_state.party_map];
        candidate.party_pose_in_map_bounds =
            candidate.fixed_state.party_x < width &&
            candidate.fixed_state.party_y < height;
        if (candidate.party_pose_in_map_bounds &&
            dm2_v1_original_raw_sksave_tile_record_link(
                buf, buf_size, &candidate.dungeon,
                candidate.fixed_state.party_map,
                candidate.fixed_state.party_x,
                candidate.fixed_state.party_y, &party_root)) {
            candidate.party_tile_root = party_root;
            candidate.party_tile_root_resolved = party_root != 0xfffeu;
        }
    }

    /* Use source byte identities only.  This is a transaction receipt, not a
     * host session checksum.  SKProject sorts c_tim before it starts
     * DM2_READ_SKSAVE_DUNGEON, so an unmatched queue or carry boundary must
     * reject the whole prefix. */
    candidate.transaction_hash = dm2_v1_raw_sksave_hash(
        buf, candidate.fixed_state.record_link_bitstream_offset);
    /* DM2_GAME_LOAD copies the saved pose before it calls
     * DM2_READ_SKSAVE_DUNGEON.  The latter is the source owner that decides
     * whether that pose can enter a live map; do not pre-empt it with a
     * Firestaff coordinate admission rule. */
    candidate.valid = candidate.timer_queue_sorted &&
        candidate.timer_queue_index_hash != 0u &&
        candidate.transaction_hash != 0u;
    if (!candidate.valid) return 0;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_db_record_receipt(
    const uint8_t *buf, size_t buf_size, int db_pool, int record_index,
    DM2_V1_OriginalRawDbRecordReceipt *out_receipt)
{
    return dm2_v1_original_raw_sksave_db_record_receipt_ordered(
        buf, buf_size, 0, db_pool, record_index, out_receipt);
}

int dm2_v1_original_raw_sksave_db_record_receipt_ordered(
    const uint8_t *buf, size_t buf_size, int words_big_endian,
    int db_pool, int record_index,
    DM2_V1_OriginalRawDbRecordReceipt *out_receipt)
{
    DM2_V1_OriginalRawDungeonReceipt dungeon;
    DM2_V1_OriginalRawDbRecordReceipt candidate;
    size_t record_size;
    size_t offset;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!buf || db_pool < 0 || db_pool >= DM2_RAW_SKSAVE_DB_POOL_COUNT ||
        record_index < 0 ||
        !dm2_v1_parse_raw_sksave_dungeon_prefix(
            buf, buf_size, words_big_endian ? 1 : 0, &dungeon) ||
        !dungeon.valid || record_index >= dungeon.db_record_counts[db_pool]) {
        return 0;
    }
    record_size = (size_t)s_dm2_raw_db_record_size[db_pool];
    if (record_size == 0u || (size_t)record_index > SIZE_MAX / record_size) {
        return 0;
    }
    offset = dungeon.db_pool_offsets[db_pool] + (size_t)record_index * record_size;
    if (offset < dungeon.db_pool_offsets[db_pool] ||
        record_size > dungeon.suppress_state_offset - offset ||
        offset + record_size > buf_size) return 0;
    memset(&candidate, 0, sizeof(candidate));
    candidate.db_pool = (uint8_t)db_pool;
    candidate.record_index = (uint16_t)record_index;
    candidate.record_size = (uint16_t)record_size;
    candidate.record_offset = offset;
    candidate.pool_hash = dungeon.db_pool_hashes[db_pool];
    candidate.record_hash = dm2_v1_raw_sksave_hash(buf + offset, record_size);
    candidate.valid = candidate.pool_hash != 0u && candidate.record_hash != 0u;
    if (!candidate.valid) return 0;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_door_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawDoorReceipt *out_receipt)
{
    DM2_V1_OriginalRawDoorReceipt candidate;
    uint16_t attributes;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, 0, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 4u ||
        candidate.record.record_offset > buf_size - 4u) return 0;
    /* DME.h Door: w0 remains opaque; w2 owns these exact fields. */
    attributes = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 2u);
    candidate.attributes = attributes;
    candidate.button = (uint8_t)((attributes >> 6) & 1u);
    candidate.door_type = (uint8_t)(attributes & 1u);
    candidate.button_state = (uint8_t)((attributes >> 11) & 1u);
    candidate.opening_dir = (uint8_t)((attributes >> 5) & 1u);
    candidate.ornate_index = (uint8_t)((attributes >> 1) & 0x0fu);
    candidate.destroyable_by_fireball = (uint8_t)((attributes >> 7) & 1u);
    candidate.bashable_by_chopping = (uint8_t)((attributes >> 8) & 1u);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_actuator_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawActuatorReceipt *out_receipt)
{
    DM2_V1_OriginalRawActuatorReceipt candidate;
    uint16_t w2, w4, w6;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, 3, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 8u ||
        candidate.record.record_offset > buf_size - 8u) return 0;
    w2 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 2u);
    w4 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 4u);
    w6 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 6u);
    candidate.actuator_type = (uint8_t)(w2 & 0x007fu);
    candidate.actuator_data = (uint16_t)((w2 >> 7) & 0x01ffu);
    candidate.graphic_number = (uint8_t)((w4 >> 12) & 0x000fu);
    candidate.disabled = (uint8_t)((w4 >> 11) & 1u);
    candidate.delay = (uint8_t)((w4 >> 7) & 0x000fu);
    candidate.sound_effect = (uint8_t)((w4 >> 6) & 1u);
    candidate.revert_effect = (uint8_t)((w4 >> 5) & 1u);
    candidate.action_type = (uint8_t)((w4 >> 3) & 3u);
    candidate.once_only = (uint8_t)((w4 >> 2) & 1u);
    candidate.active_status = (uint8_t)(w4 & 1u);
    candidate.target_direction = (uint8_t)((w6 >> 4) & 3u);
    candidate.target_x = (uint8_t)((w6 >> 6) & 0x001fu);
    candidate.target_y = (uint8_t)((w6 >> 11) & 0x001fu);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_creature_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawCreatureReceipt *out_receipt)
{
    DM2_V1_OriginalRawCreatureReceipt candidate;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, 4, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 16u ||
        candidate.record.record_offset > buf_size - 16u) return 0;
    /* SKWIN/DME.h Creature: possession w2 stays opaque. */
    candidate.creature_type = buf[candidate.record.record_offset + 4u];
    candidate.hp1 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 6u);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_text_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawTextReceipt *out_receipt)
{
    return dm2_v1_original_raw_sksave_text_receipt_ordered(
        buf, buf_size, 0, record_index, out_receipt);
}

int dm2_v1_original_raw_sksave_text_receipt_ordered(
    const uint8_t *buf, size_t buf_size, int words_big_endian,
    int record_index, DM2_V1_OriginalRawTextReceipt *out_receipt)
{
    DM2_V1_OriginalRawTextReceipt candidate;
    uint16_t attributes;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt_ordered(
            buf, buf_size, words_big_endian, 2, record_index,
            &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 4u ||
        candidate.record.record_offset > buf_size - 4u) {
        return 0;
    }
    /* SKProject SKWIN/DME.h::Text stores visibility, TextMode, and TextIndex
     * in w2. Decode that word with the order admitted by the raw dungeon
     * prefix; the legacy receipt is the DOS little-endian wrapper. */
    attributes = dm2_v1_read_u16_at_order(
        buf, candidate.record.record_offset + 2u,
        words_big_endian ? 1 : 0);
    candidate.visible = (uint8_t)(attributes & 1u);
    candidate.mode = (uint8_t)((attributes >> 1) & 3u);
    candidate.text_index = (uint16_t)((attributes >> 3) & 0x1fffu);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_teleporter_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawTeleporterReceipt *out_receipt)
{
    DM2_V1_OriginalRawTeleporterReceipt candidate;
    uint16_t w2;
    uint16_t w4;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, 1, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 6u ||
        candidate.record.record_offset > buf_size - 6u) {
        return 0;
    }
    /* DME.h::Teleporter keeps the next ObjectID in w0. Read only the direct
     * destination and transform fields used by the source map route. */
    w2 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 2u);
    w4 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 4u);
    candidate.destination_x = (uint8_t)(w2 & 0x001fu);
    candidate.destination_y = (uint8_t)((w2 >> 5) & 0x001fu);
    candidate.destination_map = (uint8_t)(w4 >> 8);
    candidate.scope = (uint8_t)((w2 >> 13) & 3u);
    candidate.sound = (uint8_t)((w2 >> 15) & 1u);
    candidate.rotation = (uint8_t)((w2 >> 10) & 3u);
    candidate.rotation_type = (uint8_t)((w2 >> 12) & 1u);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_container_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawContainerReceipt *out_receipt)
{
    DM2_V1_OriginalRawContainerReceipt candidate;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, 9, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 8u ||
        candidate.record.record_offset > buf_size - 8u) {
        return 0;
    }
    candidate.opened = (uint8_t)(buf[candidate.record.record_offset + 4u] & 1u);
    candidate.container_type = (uint8_t)(
        (buf[candidate.record.record_offset + 4u] >> 1) & 3u);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_weapon_receipt(
    const uint8_t *buf, size_t buf_size, int record_index,
    DM2_V1_OriginalRawWeaponReceipt *out_receipt)
{
    DM2_V1_OriginalRawWeaponReceipt candidate;
    uint16_t w2;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, 5, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 4u ||
        candidate.record.record_offset > buf_size - 4u) return 0;
    w2 = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 2u);
    candidate.item_type = (uint8_t)(w2 & 0x007fu);
    candidate.important = (uint8_t)((w2 >> 7) & 1u);
    candidate.charges = (uint8_t)((w2 >> 10) & 0x0fu);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_original_raw_sksave_item_receipt(
    const uint8_t *buf, size_t buf_size, int db_pool, int record_index,
    DM2_V1_OriginalRawItemReceipt *out_receipt)
{
    DM2_V1_OriginalRawItemReceipt candidate;
    uint16_t attributes;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if ((db_pool != 5 && db_pool != 6 && db_pool != 7 && db_pool != 10) ||
        !dm2_v1_original_raw_sksave_db_record_receipt(
            buf, buf_size, db_pool, record_index, &candidate.record) ||
        !candidate.record.valid || candidate.record.record_size != 4u ||
        candidate.record.record_offset > buf_size - 4u) {
        return 0;
    }
    /* DME.h Weapon::ItemType, Cloth::ItemType, Scroll::ItemType, and
     * Miscellaneous_item::ItemType all read w2 bits 0..6. */
    attributes = dm2_v1_read_u16_le_at(buf, candidate.record.record_offset + 2u);
    candidate.item_type = (uint8_t)(attributes & 0x007fu);
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_session_import_raw_sksave_payload(DM2_V1_SessionState *session,
                                             const uint8_t *buf,
                                             size_t buf_size)
{
    DM2_V1_OriginalRawDungeonReceipt dungeon_receipt;

    if (!session || !buf) return -1;
    if (!dm2_v1_parse_raw_sksave_dungeon_prefix(buf, buf_size, 0,
                                                &dungeon_receipt)) {
        return -1;
    }

    /* SKProject/SKWINSPX/src/v5/sksvgame.cpp::DM2_GAME_LOAD (1476-1526)
     * reads c_hex2a, the complete raw dungeon structure, then one continuous
     * SUPPRESS stream beginning with s_savegamebuffer.  The former bridge
     * treated that stream as an unrelated GameStateBlock and appended a
     * Firestaff-only inventory/minion tail.  It could therefore admit a
     * fabricated byte sequence while not decoding an original SKSave.
     *
     * Retain the authenticated prefix receipt above, but do not publish any
     * session until the complete source order (including
     * DM2_READ_SKSAVE_DUNGEON) has a live owner.  The caller's session stays
     * untouched, as required for a failed resume. */
    (void)dungeon_receipt;
    return -1;
}

int dm2_v1_session_parse_save_candidate(DM2_V1_SaveCandidate *out_candidate,
                                         const uint8_t *buf,
                                         size_t buf_size)
{
    DM2_V1_SaveCandidate candidate;

    if (!out_candidate || !buf || buf_size == 0u) return -1;
    memset(&candidate, 0, sizeof(candidate));

    if (dm2_v1_session_deserialize(&candidate.session, buf, buf_size) == 0) {
        candidate.kind = DM2_V1_SAVE_CANDIDATE_FIRESTAFF_SESSION;
    } else if (dm2_v1_session_import_original_payload(&candidate.session,
                                                       buf, buf_size) == 0) {
        candidate.kind = DM2_V1_SAVE_CANDIDATE_ORIGINAL_ENVELOPE;
    } else {
        /* skproject/SKULLWIN/skgame.cpp's load path restores the dungeon DB
         * before applying global/party state. The raw SKSave prefix is kept
         * as caller-owned bytes here so runtime can enforce that same order
         * without accepting a partial or differently-sized dungeon. */
        DM2_V1_OriginalRawDungeonReceipt dungeon_receipt;
        if (!dm2_v1_parse_raw_sksave_dungeon_prefix(buf, buf_size, 0,
                                                    &dungeon_receipt) ||
            dungeon_receipt.suppress_state_offset == 0u ||
            dm2_v1_session_import_raw_sksave_payload(&candidate.session,
                                                      buf, buf_size) != 0) {
            return -1;
        }
        candidate.kind = DM2_V1_SAVE_CANDIDATE_ORIGINAL_RAW;
        candidate.dungeon_bytes = buf;
        candidate.dungeon_size = dungeon_receipt.suppress_state_offset;
        candidate.dungeon_receipt = dungeon_receipt;
    }

    if (!dm2_v1_session_validate(&candidate.session)) return -1;
    *out_candidate = candidate;
    return 0;
}

int dm2_v1_session_import_original_payload(DM2_V1_SessionState *session,
                                           const uint8_t *buf,
                                           size_t buf_size)
{
    DM2_V1_SessionState candidate;
    DM2_GameStateBlock gs;
    size_t pos = 0u;
    int gs_size;
    int requested_champions;

    if (!session || !buf || buf_size < 12u) {
        return -1;
    }
    if (memcmp(buf, "D2RS", 4) != 0) {
        return -1;
    }
    pos = 4u;
    if (!dm2_v1_read_payload_i32_le(buf, buf_size, &pos, &gs_size) ||
        gs_size <= 0 ||
        (size_t)gs_size > buf_size - pos) {
        return -1;
    }
    memset(&gs, 0, sizeof(gs));
    if (dm2_suppress_decode_gamestate(buf + pos,
                                      (size_t)gs_size,
                                      &gs,
                                      0) != gs_size) {
        return -1;
    }
    pos += (size_t)gs_size;

    /* SKProject SKWINSPX/src/v4/skcore.cpp::GAME_LOAD (lines 9823-9970)
     * reads the state, global rows, champions, effects and timers as one
     * ordered save sequence. Keep the Firestaff envelope atomic so an
     * optional malformed SUPPRESS section cannot replace only part of a
     * live party. */
    memset(&candidate, 0, sizeof(candidate));
    dm2_v1_apply_original_gamestate(&candidate, &gs);
    requested_champions = (int)gs.wChampionsCount;
    if (dm2_v1_decode_original_champions(&candidate, buf, buf_size, &pos, 1,
                                         requested_champions) != 0) {
        return -1;
    }
    if (pos < buf_size &&
        dm2_v1_import_original_optional_sections(&candidate, buf,
                                                 buf_size, &pos) != 0) {
        return -1;
    }
    if (pos != buf_size) {
        return -1;
    }
    if (!dm2_v1_session_validate(&candidate)) {
        return -1;
    }
    *session = candidate;
    return 0;
}

/* ════════════════════════════════════════════════════════════════
 * Session → slot manager integration
 * Source: dm2_v1_save_load.h dm2_sl_save/dm2_sl_load
 *         docs/dm2/dm2_save_slots.md — 10-slot SKSave%02u.dat layout
 * ════════════════════════════════════════════════════════════════ */

/*
 * Slot data format:
 *   [42-byte slot header from dm2_sl_save]
 *   [session data — 1306 bytes]
 *
 * Total slot data size = 42 + 1306 = 1348 bytes
 */
enum { DM2_SLOT_SESSION_DATA_SIZE = 26 + 4 * 261 };

int dm2_v1_session_save_slot(const char *save_base, uint8_t slot,
                               const char *name,
                               const DM2_V1_SessionState *session)
{
    (void)save_base;
    (void)slot;
    (void)name;
    (void)session;
    /* SKProject: SKWINSPX/src/v5/sksvgame.cpp::DM2_GAME_SAVE emits the
     * complete globals/hero/timer/dungeon graph.  The old compact D2RS
     * session serializer is import support only and cannot be presented as
     * an original SKSaveNN.dat. */
    return DM2_V1_SESSION_WRITE_ORIGINAL_WRITER_REQUIRED;
}

int dm2_v1_session_save_last_session(const char *save_base,
                                      const char *name,
                                      const DM2_V1_SessionState *session)
{
    (void)save_base;
    (void)name;
    (void)session;
    return DM2_V1_SESSION_WRITE_ORIGINAL_WRITER_REQUIRED;
}

int dm2_v1_session_load_slot(const char *save_base, uint8_t slot,
                               DM2_V1_SessionState *session)
{
    if (!save_base || !session) return -1;

    /* Load raw data from slot */
    uint8_t buf[DM2_SESSION_MAX_SIZE];
    size_t out_size = 0;
    int r = dm2_sl_load(save_base, slot, buf, sizeof(buf), &out_size);
    if (r != 0) return r;

    {
        DM2_V1_SaveCandidate candidate;
        if (dm2_v1_session_parse_save_candidate(&candidate, buf, out_size) != 0)
            return -1;
        /* SKProject's DM2_GAME_LOAD consumes an original SKSave stream.  A
         * D2RS blob is only retained for decoder diagnostics; accepting it
         * through a public slot loader would make a Firestaff-private
         * fixture look like a playable save. */
        /* D2RS is a Firestaff decoder fixture, never an original SKSave
         * payload.  A raw candidate carries authenticated receipt facts but
         * its SessionState is deliberately zeroed: GAME_LOAD has not yet
         * restored c_record links, possessions, heroes, actuators or timers.
         * Returning success here used to copy that zeroed placeholder to the
         * caller, which made an incomplete original save look loadable.
         *
         * SKProject: sksvgame.cpp::DM2_GAME_LOAD continues with
         * DM2_READ_SKSAVE_DUNGEON after this prefix.  Until that transaction
         * is owned end-to-end, every player-facing slot load must fail without
         * mutating the caller's state. */
        (void)candidate;
        return -1;
    }

    return 0;
}

int dm2_v1_session_load_last_session(const char *save_base,
                                      DM2_V1_SessionState *session)
{
    if (!save_base || !session) return -1;

    uint8_t buf[DM2_SESSION_MAX_SIZE];
    size_t out_size = 0;
    int r = dm2_sl_load_last_session(save_base, buf, sizeof(buf), &out_size);
    if (r != 0) return r;

    {
        DM2_V1_SaveCandidate candidate;
        if (dm2_v1_session_parse_save_candidate(&candidate, buf, out_size) != 0)
            return -1;
        /* See dm2_v1_session_load_slot(): neither a diagnostic D2RS
         * envelope nor an incomplete raw GAME_LOAD prefix is a resumable
         * session. Keep the caller's state untouched. */
        (void)candidate;
        return -1;
    }

    return 0;
}

int dm2_v1_session_delete_slot(const char *save_base, uint8_t slot)
{
    if (!save_base) return -1;
    return dm2_sl_delete(save_base, slot);
}

/* ════════════════════════════════════════════════════════════════
 * New game flow
 * Source: SKProject sksvgame.cpp::DM2_GAME_LOAD (1415-1546),
 * DM2_LOAD_NEW_DUNGEON (616-640), and skhero.cpp::DM2_SELECT_CHAMPION
 * (1054-1168).  The source-owned transaction is intentionally not projected
 * onto this legacy convenience-session structure.
 * ════════════════════════════════════════════════════════════════ */

DM2_FlowResult dm2_v1_new_game_flow(DM2_V1_SessionState *session,
                                      const DM2_V1_BootProfile *boot)
{
    if (!session) return DM2_FLOW_BAD_SESSION;
    if (!boot)    return DM2_FLOW_NO_ASSETS;

    /* A readiness bit or an arbitrary directory is not a New Game source.
     * M12/M11 must first retain the exact hash-admitted GRAPHICS.DAT and
     * File_header DUNGEON.DAT pair in this boot profile.  In particular, do
     * not re-scan a caller-controlled path here: a later match could select a
     * different edition than the menu selected, and neither route supplies
     * the missing GAME_LOAD session graph.  Source: SKProject
     * sksvgame.cpp::DM2_LOAD_NEW_DUNGEON opens the already selected medium
     * before it clears party state and reads the dungeon structure. */
    if (!boot->assets_verified || !boot->graphics_dat ||
        !boot->dungeon_data || boot->graphics_path[0] == '\0' ||
        boot->dungeon_path[0] == '\0') {
        return DM2_FLOW_NO_ASSETS;
    }

    /* SKWINSPX SkWinCore.cpp::SHOW_MENU_SCREEN returns to INIT, then
     * GAME_LOAD()/LOAD_NEW_DUNGEON owns the original records, party choice,
     * random seed and entrance pose. Test fixtures must never substitute for
     * that transaction. */
    return DM2_FLOW_GAME_LOAD_REQUIRED;
}

/* ════════════════════════════════════════════════════════════════
 * Load game flow
 * Source: dm2_v1_save_load.h dm2_sl_load
 *         docs/dm2/dm2_save_format.md — save slot layout
 * ════════════════════════════════════════════════════════════════ */

DM2_FlowResult dm2_v1_load_game_flow(DM2_V1_SessionState *session,
                                      const DM2_V1_BootProfile *boot,
                                      uint8_t slot)
{
    if (!session) return DM2_FLOW_BAD_SESSION;
    if (!boot || !boot->assets_verified) return DM2_FLOW_NO_ASSETS;
    if (!dm2_v1_save_slot_valid(slot)) return DM2_FLOW_SLOT_ERROR;

    /* SKProject c_savegame.cpp::DM2_GAME_LOAD:1447-1529 reads the selected
     * SKSAVE stream, restores the dungeon structure, c_hero records and
     * timers, then calls DM2_READ_SKSAVE_DUNGEON before it can return a live
     * session. Firestaff deliberately has no partial equivalent. In
     * particular, do not call dm2_v1_session_load_slot() here: that API
     * retains diagnostic source receipts but must never publish a
     * DM2_V1_SessionState before the complete original owner exists. */
    if (!boot->source_game_load_session_ready) {
        return DM2_FLOW_GAME_LOAD_REQUIRED;
    }

    /* A future GAME_LOAD owner must install a source-shaped session handoff
     * here atomically. Returning success without that handoff would turn a
     * boolean admission bit into a synthetic save loader. */
    return DM2_FLOW_GAME_LOAD_REQUIRED;
}

/* ════════════════════════════════════════════════════════════════
 * Source evidence
 * ════════════════════════════════════════════════════════════════ */

const char *dm2_v1_new_game_source_evidence(void)
{
    return
        "DM2 New Game source evidence\n"
        "SKProject SKWINSPX/src/v5/sksvgame.cpp::DM2_GAME_LOAD lines 1415-1546\n"
        "  — selects resume versus DM2_LOAD_NEW_DUNGEON and owns the load boundary\n"
        "SKProject SKWINSPX/src/v5/sksvgame.cpp::DM2_LOAD_NEW_DUNGEON lines 616-640\n"
        "  — clears party count and leader possession before reading the dungeon\n"
        "SKProject SKWINSPX/src/v5/skhero.cpp::DM2_SELECT_CHAMPION lines 1054-1168\n"
        "  — mirror selection, hero revival, party leader and source item traversal\n"
        "SKProject SKWINSPX/src/v5/skhero.cpp::DM2_EQUIP_ITEM_TO_HAND lines 2163-2188\n"
        "  — source item slot/leader-hand routing and item-bonus processing\n"
        "SKProject SKWINSPX/src/v5/skhero.cpp::DM2_ADD_ITEM_TO_PLAYER lines 2190-2255\n"
        "  — source possession placement for the selected champion\n"
        "SKULL.ASM remains disassembly evidence only; it is not a substitute source owner.\n";
}
