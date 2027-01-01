#ifndef DM1_V1_ORIGINAL_SAVE_AMIGA_HANDOFF_H
#define DM1_V1_ORIGINAL_SAVE_AMIGA_HANDOFF_H

#include <stddef.h>
#include <stdint.h>

#include "dm1_v1_original_save_classifier.h"

struct GameWorld_Compat;
struct DM1_EventQueue_V1;
struct PartyState_Compat;

#ifdef __cplusplus
extern "C" {
#endif

/* Read-only, big-endian F0435 receipt for original DM 2.x Amiga saves.
 *
 * This is intentionally distinct from the PC 3.4 importer.  The source
 * order below is taken from ReDMCSB's Amiga MEDIA A20 branch:
 *   DEFS.H:468-480, 503-517, 538-587, 838-920
 *   READWRIT.C:F0417/F0419 (191-242)
 *   LOADSAVE.C:F0435 (2665-2827)
 *
 * The reader authenticates the original header, five F0435 save parts, and
 * the following F0434 dungeon stream in memory.  It does not turn those
 * big-endian source bytes into a PC34 world; a later runtime adapter must
 * remain format-specific.
 */
enum {
    DM1_V1_AMIGA_SAVE_F0435_PART_COUNT = 5,
    DM1_V1_AMIGA_SAVE_F0435_HEADER_BYTES = 512,
    DM1_V1_AMIGA_SAVE_F0435_GLOBAL_DATA_BYTES = 128,
    DM1_V1_AMIGA_SAVE_F0435_ACTIVE_GROUP_BYTES = 16,
    /* DEFS.H GAME_HINT documents 128 + 4*320 = 1408 on Amiga.  The
     * PC3.4 compact record is 319 bytes and is deliberately not reused. */
    DM1_V1_AMIGA_SAVE_F0435_PARTY_BYTES = 1408,
    DM1_V1_AMIGA_SAVE_F0435_EVENT_BYTES = 10,
    DM1_V1_AMIGA_SAVE_CHAMPION_BYTES = 320,
    DM1_V1_AMIGA_SAVE_PARTY_INFO_BYTES = 128,
    DM1_V1_AMIGA_SAVE_PORTRAIT_BYTES = 464,
    DM1_V1_AMIGA_SAVE_PORTRAIT_COUNT = 4,
    DM1_V1_AMIGA_SAVE_DUNGEON_HEADER_BYTES = 44,
    DM1_V1_AMIGA_SAVE_DUNGEON_MAP_BYTES = 16
};

typedef enum {
    DM1_V1_AMIGA_SAVE_F0435_OK = 0,
    DM1_V1_AMIGA_SAVE_F0435_ERR_ARGUMENT = -1,
    DM1_V1_AMIGA_SAVE_F0435_ERR_NOT_AMIGA_FORMAT5 = -2,
    DM1_V1_AMIGA_SAVE_F0435_ERR_HEADER = -3,
    DM1_V1_AMIGA_SAVE_F0435_ERR_BODY = -4,
    DM1_V1_AMIGA_SAVE_F0435_ERR_CAPACITY = -5,
    DM1_V1_AMIGA_SAVE_F0435_ERR_TAIL = -6
} Dm1V1AmigaSaveF0435Result;

typedef struct {
    DM1OriginalSaveClassifyResult classify;
    uint16_t expected_checksums[DM1_V1_AMIGA_SAVE_F0435_PART_COUNT];
    uint16_t actual_checksums[DM1_V1_AMIGA_SAVE_F0435_PART_COUNT];
    uint32_t part_offsets[DM1_V1_AMIGA_SAVE_F0435_PART_COUNT];
    uint32_t part_byte_counts[DM1_V1_AMIGA_SAVE_F0435_PART_COUNT];
    uint32_t authenticated_body_end_offset;
    uint32_t trailing_source_byte_count;
    uint32_t portrait_byte_count;
    uint32_t dungeon_offset;
    uint32_t dungeon_byte_count;
    uint32_t dungeon_checksum_offset;
    uint16_t dungeon_expected_checksum;
    uint16_t dungeon_actual_checksum;
    uint16_t dungeon_raw_map_byte_count;
    uint16_t dungeon_text_word_count;
    uint16_t dungeon_square_first_thing_count;
    uint16_t dungeon_column_count;
    uint8_t dungeon_map_count;
    uint32_t game_time;
    uint16_t party_champion_count;
    int16_t party_map_x;
    int16_t party_map_y;
    int16_t party_direction;
    int16_t party_map_index;
    int16_t leader_index;
    uint16_t event_count;
    uint16_t first_unused_event_index;
    uint16_t event_maximum_count;
    uint16_t current_active_group_count;
    uint16_t maximum_active_group_count;
    uint16_t parts_authenticated;
    int header_authenticated;
    int body_authenticated;
    int tail_authenticated;
} Dm1V1AmigaSaveF0435Receipt;

/* Plaintext GLOBAL_DATA after the full original F0435 admission.  This is a
 * format-specific big-endian view, not a PC34 PARTY_INFO substitute.  The
 * later world adapter may consume it only together with its separately
 * authenticated C2/C3/C4 parts and F0434 tail. */
typedef struct {
    uint32_t game_time;
    uint32_t last_random_number;
    uint16_t leader_hand_object;
    uint16_t party_champion_count;
    int16_t party_map_x;
    int16_t party_map_y;
    int16_t party_direction;
    int16_t party_map_index;
    int16_t leader_index;
    int16_t magic_caster_champion_index;
    uint16_t event_count;
    uint16_t first_unused_event_index;
    uint16_t event_maximum_count;
    uint16_t current_active_group_count;
    uint16_t maximum_active_group_count;
    int32_t last_creature_attack_time;
    int32_t last_party_movement_time;
    int16_t disabled_movement_ticks;
    int16_t projectile_disabled_movement_ticks;
    uint16_t last_projectile_disabled_movement_direction;
} Dm1V1AmigaSaveF0435GlobalData;

/* Read-only A20 C2 champion/party receipt.  A20 retains the one byte after
 * Statistics[7][3] that PC 3.4 omits, hence Skills/Slots/Load begin at
 * 92/212/272 rather than the PC offsets 91/211/271. */
typedef struct {
    uint8_t name[8];
    uint8_t title[20];
    uint8_t direction;
    uint8_t action_index;
    uint8_t poison_dose;
    uint16_t wounds;
    uint16_t health_current, health_maximum;
    uint16_t stamina_current, stamina_maximum;
    uint16_t mana_current, mana_maximum;
    int16_t food, water;
    uint8_t attribute_maximums[6];
    uint8_t attributes[6];
    uint32_t skill_experience[4];
    uint16_t inventory[30];
    uint16_t load;
    uint8_t cell;
    uint8_t symbol_step;
    char symbols[5];
    int16_t action_defense, shield_defense;
    uint8_t statistics[7][3]; /* Luck first; maximum, current, minimum */
    int16_t temporary_experience[20];
    int32_t experience[20];
} Dm1V1AmigaSaveChampionReceipt;

typedef struct {
    Dm1V1AmigaSaveChampionReceipt champions[4];
    int16_t magical_light_amount;
    uint8_t thieves_eye_count, footprints_count;
    int16_t shield_defense, fire_shield_defense, spell_shield_defense;
    uint8_t scent_count, freeze_life_ticks, first_scent_index;
    uint8_t last_scent_index;
    uint8_t invisibility_count;
    uint8_t raw_party_info[128];
} Dm1V1AmigaSavePartyReceipt;

/* C1/C3/C4 receipt for the A20 F0435 runtime queues.  It preserves no host
 * queue state: the hashes identify the authenticated plaintext source parts
 * and `timeline_membership_valid` proves that the first EventCount heap
 * entries select distinct non-empty C3 records. */
typedef struct {
    uint32_t active_group_fingerprint;
    uint32_t event_fingerprint;
    uint32_t heap_fingerprint;
    uint16_t active_group_capacity;
    uint16_t active_group_active_count;
    uint16_t event_capacity;
    uint16_t scheduled_event_count;
    uint16_t first_unused_event_index;
    uint32_t first_scheduled_map_time;
    uint8_t first_scheduled_type;
    uint8_t first_scheduled_priority;
    uint8_t first_scheduled_map_x;
    uint8_t first_scheduled_map_y;
    uint8_t first_scheduled_cell;
    uint8_t first_scheduled_effect;
    int timeline_membership_valid;
} Dm1V1AmigaSaveRuntimeQueueReceipt;

int dm1_v1_original_save_amiga_f0435_receipt_bytes(
    const uint8_t *bytes,
    size_t size,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* ReDMCSB LOADSAVE.C F0435:2555-2584 derives the language-matched Amiga
 * backup by replacing the selected DMGAME*.DAT name with DMGAME*.BAK, and
 * probes it only when the primary file cannot be opened. This path helper
 * also handles archive::disk.adf::FILE locators. The returned path is
 * malloc-owned by the caller; NULL means the path is not a supported DAT
 * name or allocation failed. */
char *dm1_v1_original_save_amiga_backup_sibling_path(const char *path);

/* Decodes only GLOBAL_DATA after authenticating the complete original save.
 * The source byte buffer is never modified or written to disk. */
int dm1_v1_original_save_amiga_f0435_global_data_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AmigaSaveF0435GlobalData *out_global,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Copies the original decrypted C2 party part (four 320-byte Amiga
 * CHAMPION_EXCLUDING_PORTRAIT records plus 128-byte PARTY_INFO) after the
 * complete F0435 admission.  This intentionally exposes bytes, not a PC34
 * champion conversion: the A20-only record padding remains source-owned. */
int dm1_v1_original_save_amiga_f0435_party_part_bytes(
    const uint8_t *bytes, size_t size,
    uint8_t out_party[DM1_V1_AMIGA_SAVE_F0435_PARTY_BYTES],
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Copies one complete, authenticated plaintext F0435 part (C0..C4) from an
 * Amiga format-5 save.  The source file remains untouched.  This is the sole
 * byte boundary for the later C1 active-group and C3/C4 timeline adapters. */
int dm1_v1_original_save_amiga_f0435_part_bytes(
    const uint8_t *bytes, size_t size, unsigned int part_index,
    uint8_t *out_part, size_t out_part_capacity, size_t *out_part_size,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Decodes the authenticated A20 C2 records without using PC34 padding or
 * endian rules. This is a receipt only; live-session adoption remains owned
 * by the complete C2/C3/C4 adapter. */
int dm1_v1_original_save_amiga_f0435_party_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AmigaSavePartyReceipt *out_party,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Materializes C0+C2's source-owned party fields into an isolated native
 * PartyState.  This does not publish to M11; it is the party half of the
 * later all-or-nothing session adapter. */
int dm1_v1_original_save_amiga_f0435_materialize_party_bytes(
    const uint8_t *bytes, size_t size,
    struct PartyState_Compat *out_party,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Materializes the authenticated A20 C1 ACTIVE_GROUP table into the loaded
 * native dungeon world. ACTIVE_GROUP is a big-endian on-disk structure, so
 * every live source row must resolve to a used original GROUP record in the
 * already authenticated F0434 tail; host-created owners are never admitted. */
int dm1_v1_original_save_amiga_f0435_materialize_active_groups_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *in_out_world,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

int dm1_v1_original_save_amiga_f0435_runtime_queue_receipt_bytes(
    const uint8_t *bytes, size_t size,
    Dm1V1AmigaSaveRuntimeQueueReceipt *out_queue,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Materialize C3/C4 into Firestaff's native event queue after full A20
 * authentication.  The destination is replaced only after the big-endian
 * heap membership has been proven. */
int dm1_v1_original_save_amiga_f0435_materialize_event_queue_bytes(
    const uint8_t *bytes, size_t size,
    struct DM1_EventQueue_V1 *out_queue,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Copies the authenticated F0434 Amiga dungeon tail, including its original
 * big-endian checksum word.  The caller provides storage and receives the
 * exact required byte count through out_tail_size.  No PC34 loader or endian
 * coercion is involved; this is the input boundary for the Amiga world
 * adapter. */
int dm1_v1_original_save_amiga_f0435_dungeon_tail_bytes(
    const uint8_t *bytes, size_t size,
    uint8_t *out_tail, size_t out_tail_capacity, size_t *out_tail_size,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Materializes only the authenticated F0434 dungeon into an otherwise-empty
 * GameWorld_Compat.  The destination must be zero-initialized: this function
 * is deliberately transactional and will not replace a live session until
 * the source-specific C2/C3/C4 state adapter exists.  `originalSaveTailBytes`
 * retains an exact in-memory copy of the supplied Amiga bytes for a later
 * A20 serializer; it is never converted to a PC34 source stream. */
int dm1_v1_original_save_amiga_f0435_materialize_dungeon_world_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *out_world,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Materializes one authenticated A20 format-5 save into a single isolated
 * native session candidate.  It joins the exact F0434 dungeon world, C0+C2
 * party and C3+C4 event heap only after every component validates.  The
 * destination must be zero-initialized.  It deliberately fails closed for
 * C1 active groups and for event families without an Amiga-specific M10
 * materializer; the supplied v2.0 save has zero active groups and one C53
 * watchdog, which is source-owned and represented in both queues.  This is
 * not an M11 live-session publisher: fields absent from the source are not
 * invented merely to start a game.
 */
int dm1_v1_original_save_amiga_f0435_materialize_session_bytes(
    const uint8_t *bytes, size_t size,
    struct GameWorld_Compat *out_world,
    struct DM1_EventQueue_V1 *out_event_queue,
    Dm1V1AmigaSaveF0435Receipt *out_receipt);

/* Runs the session on the saved EVENT pool and heap themselves, as the
 * original does. `native_edition` is a DM1_NativeEdition_Compat value.
 * Returns 0 and changes nothing when it cannot. */
int dm1_v1_original_save_amiga_f0435_use_event_pool_bytes(
    const uint8_t *bytes, size_t size, int native_edition,
    const struct DM1_EventQueue_V1 *queue, struct GameWorld_Compat *world);

const char *dm1_v1_original_save_amiga_f0435_result_name(int result);

#ifdef __cplusplus
}
#endif

#endif /* DM1_V1_ORIGINAL_SAVE_AMIGA_HANDOFF_H */
