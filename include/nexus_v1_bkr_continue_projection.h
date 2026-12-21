#ifndef NEXUS_V1_BKR_CONTINUE_PROJECTION_H
#define NEXUS_V1_BKR_CONTINUE_PROJECTION_H

#include "nexus_v1_champions.h"
#include "nexus_v1_saturn_bkr.h"
#include "nexus_v1_dungeon.h"

typedef struct {
    int level, x, y, direction;
    int heading;
} Nexus_V1_BkrContinuePose;

/* Preserve the source heading and derive the nearest grid direction using
 * the live pose binding convention. The caller must validate the map cell
 * against the loaded level before entering gameplay. */
int nexus_v1_bkr_continue_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_BkrContinuePose *pose);

/* Resolve the saved pose against the authenticated level loaded by the
 * caller. loaded_level_index must identify that DGN. A mismatched level
 * or blocked cell leaves the destination unchanged. */
int nexus_v1_bkr_continue_resolve_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    const Nexus_V1_Level *loaded_level, int loaded_level_index,
    Nexus_V1_BkrContinuePose *pose);

/* FUN_0602250e copies the 20-byte saved control to WRAM. FUN_06020fee
 * builds the position argument from it. Stack bytes 5..7 remain caller-owned.
 * Failure leaves the argument unchanged. */
int nexus_v1_bkr_continue_position_argument(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, uint8_t *argument, size_t argument_size);

struct Nexus_V1_GameState;
/* Bind the zero-index Continue pose using an authenticated DGN and the
 * caller's stack argument. The game must already have the matching level,
 * grid position and direction. */
int nexus_v1_bkr_continue_bind_game_pose(struct Nexus_V1_GameState *game,
    const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *payload, size_t payload_size,
    const uint8_t *stack_seed, size_t stack_size,
    const Nexus_V1_Level *level, int level_index, const uint8_t *dgn, size_t dgn_size);

/* FUN_0602eb4c copies saved words +0x38..+0x55 into the
 * Saturn champion record. Only the stores at 0602ee76..0602eed8
 * from source +0x38..+0x55 are applied. Other destination bytes remain
 * caller-owned. Failure leaves the record unchanged. */
#define NEXUS_V1_BKR_CHAMPION_RECORD_BYTES 0x13cU
int nexus_v1_bkr_continue_project_champion_words(const uint8_t *saved, size_t saved_size,
    uint8_t *record, size_t record_size);

/* A loaded party owns the original record bytes as well as the native
 * projection. Unmapped fields remain available in the original records. */
#define NEXUS_V1_BKR_CHAMPION_SAVE_BYTES 0xe0U
typedef struct {
    Nexus_V1_ChampionPool pool;
    Nexus_V1_BkrContinuePose pose;
    unsigned record_count;
    uint8_t records[NEXUS_V1_SATURN_BKR_MAX_PARTY][NEXUS_V1_BKR_CHAMPION_SAVE_BYTES];
} Nexus_V1_BkrContinueParty;

/* Create independent active records after the retail roster. The caller
 * authenticates RLOWFIX and the loaded level. The saved face index is not
 * used as a champion identity. Failure leaves the destination unchanged. */
int nexus_v1_bkr_continue_load_party(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const Nexus_V1_Level *level, int level_index, Nexus_V1_BkrContinueParty *party);

/* Restore the supported party fields and names together. The caller
 * authenticates RLOWFIX and binds party slots in save-record order.
 * Failure leaves the pool and pose unchanged. */
int nexus_v1_bkr_continue_apply_party(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const Nexus_V1_Level *level, int level_index, Nexus_V1_ChampionPool *pool,
    Nexus_V1_BkrContinuePose *pose);

/* Apply the saved six-byte name slots through the authenticated TABL.
 * Party slots must already be bound in save-record order. Portrait indices
 * are independent of names. Failure leaves the pool unchanged. */
int nexus_v1_bkr_continue_apply_names(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const uint8_t *rlowfix,
    size_t rlowfix_size, Nexus_V1_ChampionPool *pool);

/* Project the verified health, stamina and mana pairs and leader slot into an already bound
 * roster. The caller must have established that party slots correspond to
 * the retail records in the same order. No other champion fields are changed.
 * Failure leaves the pool unchanged. */
int nexus_v1_bkr_continue_apply_vitals(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_ChampionPool *pool);

/* Apply the saved FACE.BIN indices to an already bound party in record
 * order. Invalid indices or party bindings leave the pool unchanged. */
int nexus_v1_bkr_continue_apply_portraits(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload, Nexus_V1_ChampionPool *pool);

/* Apply the current values of the seven retail statistic triples to an
 * already bound party. The source record order must match the party order.
 * The native champion model does not retain the other two bytes per triple.
 * Failure leaves the pool unchanged. */
int nexus_v1_bkr_continue_apply_statistics(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, Nexus_V1_ChampionPool *pool);

/* Apply the seven saved item pairs using the same ordinal convention as
 * the PLRD loader. Nonzero secondary values cannot yet be represented by
 * the native slot model and cause failure without modifying the pool. */
int nexus_v1_bkr_continue_apply_items(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, Nexus_V1_ChampionPool *pool);

/* Validate the card payload and apply its verified party fields, host
 * liveness and pose together. The caller binds the authenticated level and roster in retail
 * record order. This does not restore the remaining world state. Failure
 * leaves both destinations unchanged. */
int nexus_v1_bkr_continue_apply_party_pose(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, const Nexus_V1_Level *loaded_level,
    int loaded_level_index, Nexus_V1_ChampionPool *pool, Nexus_V1_BkrContinuePose *pose);

/* Project the direct header stores from retail FUN_0602eb4c into an
 * existing Saturn-order world context. The caller supplies the initial
 * context and owns indirect initialization and all unmapped bytes. This
 * projection does not restore a playable world. Failure leaves it unchanged. */
#define NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES 0x8c6U
int nexus_v1_bkr_continue_project_context(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, uint8_t *context, size_t context_size);

/* Decode the packed context pairs using the authenticated Japanese DM.BIN
 * flag table. FUN_06027b80 writes consecutive big-endian word pairs at
 * context +0x64. Unwritten bytes remain unchanged. The current payload
 * probe admits the observed descriptor layout only. Failure leaves the
 * context unchanged. */
int nexus_v1_bkr_continue_project_packed_context(
    const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *payload,
    size_t payload_size, const uint8_t *dm_bin, size_t dm_size,
    uint8_t *context, size_t context_size);

/* FUN_06021844 consumes nine offset/count pairs in a saved level
 * section. Offsets and spans are relative to the start of that section.
 * Some consumers use different record widths. The fifth pair supplies a
 * returned pointer and the ninth has a separate consumer. */
#define NEXUS_V1_BKR_LEVEL_PARTS 9U
typedef struct {
    uint16_t offset, count, span;
} Nexus_V1_BkrLevelPart;
typedef struct {
    uint16_t section_bytes, header_word;
    Nexus_V1_BkrLevelPart parts[NEXUS_V1_BKR_LEVEL_PARTS];
} Nexus_V1_BkrLevelLayout;

/* Validate a single level section from a probed payload. Failure leaves
 * layout unchanged. The caller owns the source bytes and their lifetime. */
int nexus_v1_bkr_continue_level_layout(const uint8_t *section, size_t size,
    Nexus_V1_BkrLevelLayout *layout);

/* Direct stores only. The caller supplies initialized Saturn-order tables.
 * pending_parts identifies sections that still require their runtime consumers.
 * All tables and the receipt remain unchanged on failure. */
typedef struct {
    uint16_t pending_parts;
    uint16_t entity_callbacks;
    Nexus_V1_BkrLevelLayout layout;
} Nexus_V1_BkrLevelProjection;
int nexus_v1_bkr_continue_project_level_tables(const uint8_t *section, size_t size,
    uint8_t *entities, size_t entities_size, uint8_t *levels, size_t levels_size,
    uint8_t *slots, size_t slots_size, Nexus_V1_BkrLevelProjection *projection);


/* FUN_060312cc reads the ninth level part as variable-size auxiliary
 * records followed by four-byte-aligned, 0x28-byte object records.
 * Offsets are relative to a section beginning on a four-byte boundary. */
typedef struct {
    uint16_t auxiliary_offset, objects_offset, consumed_bytes;
    uint8_t auxiliary_count, object_count;
} Nexus_V1_BkrLevelObjects;
int nexus_v1_bkr_continue_level_objects(const uint8_t *section, size_t size,
    Nexus_V1_BkrLevelObjects *objects);

/* Direct scratch-record stores in FUN_06021926. Bytes +2..+5 come from
 * indirect callbacks and remain unchanged. index is the record ordinal. */
#define NEXUS_V1_BKR_LEVEL_SCRATCH_BYTES 16U
int nexus_v1_bkr_continue_project_level_scratch(const uint8_t *record, size_t size,
    size_t index, uint8_t *scratch, size_t scratch_size);

/* Apply the direct header stores from FUN_060312cc to an existing
 * Saturn-order object. Allocation, indirect stores and the remaining
 * object fields are owned by the caller. Failure leaves the row unchanged. */
#define NEXUS_V1_BKR_OBJECT_HEADER_BYTES 0x70U
int nexus_v1_bkr_continue_project_object_header(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size);

/* FUN_060312cc copies four optional byte pairs to words at +0x5c.
 * A first byte of 0xff preserves that pair. The remaining object bytes
 * and allocation state are caller-owned. */
int nexus_v1_bkr_continue_project_object_pairs(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size);

/* Apply the direct +0x0c flag store in FUN_060312cc. Return 1 when the
 * caller must also update the pointed-to flags and dispatch the callback,
 * 0 for the skipped branch, or -1 for invalid arguments. */
int nexus_v1_bkr_continue_project_object_flag(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size);

/* Apply the direct and indirect data stores in FUN_060312cc after the
 * caller has allocated an object and resolved its two pointed-to fields.
 * Buffers use Saturn byte order and must be distinct. The caller owns
 * allocation and dispatch of the requested timeline event. Failure leaves
 * every destination unchanged. */
int nexus_v1_bkr_continue_project_object_record(const uint8_t *record, size_t record_size,
    uint8_t *row, size_t row_size, uint8_t *indirect_word, size_t word_size,
    uint8_t *indirect_flags, size_t flags_size, int *event_required);

/* FUN_060226f8 sign-extends two words and copies six following bytes.
 * The final two bytes of the 12-byte global section are not consumed here. */
typedef struct {
    int32_t values[2];
    uint8_t bytes[6];
} Nexus_V1_BkrGlobalState;
int nexus_v1_bkr_continue_project_global(const uint8_t *section, size_t size,
    Nexus_V1_BkrGlobalState *state);

/* FUN_06021c72 copies one byte to offset 2 of each 16-byte slot.
 * Other slot bytes are preserved. Failure leaves the table unchanged. */
int nexus_v1_bkr_continue_project_slot_bytes(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size);

/* FUN_060219e6 fills successive blank (first byte 0x20) 20-byte slots
 * with the saved byte and unsigned byte-to-word pair. The caller supplies
 * the current Saturn-order slot table. Failure leaves it unchanged. */
#define NEXUS_V1_BKR_ENTITY_SLOT_BYTES 20U
int nexus_v1_bkr_continue_project_entity_pairs(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size);

/* FUN_06021a22 consumes one byte for each 0x12 or 0x22 slot.
 * The type-0x12 callback remains the caller's responsibility. */
int nexus_v1_bkr_continue_project_entity_states(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size);

/* FUN_06021ac4 updates 16-byte entries preceding the 0xff terminator.
 * The 0x60 source branch requires an indirect callback and is rejected. */
#define NEXUS_V1_BKR_LEVEL_ENTRY_BYTES 16U
int nexus_v1_bkr_continue_project_level_states(const uint8_t *section, size_t size,
    size_t count, uint8_t *table, size_t table_size);

/* Project the retail timeline's eight-byte records into its 512-byte
 * Saturn-order table. The retail loader clears unused entries. The caller
 * owns the count and interprets the records. Failure leaves both unchanged. */
#define NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES 0x200U
int nexus_v1_bkr_continue_project_timeline(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, uint8_t *table, size_t table_size,
    unsigned *record_count);

/* Validated saved-world directory and source-relative level layouts.
 * Level indices correspond to the eight directory entries. The caller retains
 * the payload and owns allocation and interpretation of the saved records. */
typedef struct {
    Nexus_V1_SaturnBkrNexusPayloadReceipt payload;
    Nexus_V1_BkrGlobalState global;
    Nexus_V1_BkrLevelLayout levels[8];
    Nexus_V1_BkrLevelObjects objects[8];
    unsigned level_mask, timeline_count;
    uint8_t timeline[NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES];
    /* Own the validated source for later level and runtime consumers. */
    uint8_t source[NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES];
} Nexus_V1_BkrContinueWorld;

/* Validate all present level sections and the global and timeline records.
 * Failure leaves the destination unchanged. No live world state is modified. */
int nexus_v1_bkr_continue_describe_world(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, Nexus_V1_BkrContinueWorld *world);

/* Return a borrowed section from the prepared world. Its lifetime is that of
 * the world. Failure leaves both output arguments unchanged. */
int nexus_v1_bkr_continue_world_level(const Nexus_V1_BkrContinueWorld *world,
    unsigned index, const uint8_t **section, size_t *size);

/* Project one prepared level into caller-owned initialized tables.
 * Missing levels and failed projections leave all destinations unchanged. */
int nexus_v1_bkr_continue_world_project_level(const Nexus_V1_BkrContinueWorld *world,
    unsigned index, uint8_t *entities, size_t entities_size,
    uint8_t *levels, size_t levels_size, uint8_t *slots, size_t slots_size,
    Nexus_V1_BkrLevelProjection *projection);

/* FUN_0602d650 called by the flagged object path appends an eight-byte
 * event to the first free timeline slot. object_flags is the source pointer
 * from object +0x58. Return 1 on append, 0 when full, or -1 on invalid input. */
int nexus_v1_bkr_continue_append_object_event(uint8_t *table, size_t table_size,
    uint32_t object_flags);

/* Apply the decompiled Continue record copies to an existing Saturn-order
 * runtime row. Unmapped bytes are preserved. This does not initialize the
 * entire row or apply the surrounding world state. The payload is validated
 * against its card entry before any write. */
int nexus_v1_bkr_continue_project_row(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, unsigned champion,
    uint8_t *row, size_t row_size);

#endif
