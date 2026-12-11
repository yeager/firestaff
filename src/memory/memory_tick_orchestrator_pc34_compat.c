#include "dm1_v1_f0213_fuse_hnm_pc34_compat.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_movement_edition_policy_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_offparty_edition_policy.h"
/*
 * Phase 20 — Tick orchestrator & deterministic harness.
 *
 * Implementation of memory_tick_orchestrator_pc34_compat.h.
 *
 * See header for documented plan deviations (D1..D5).
 */

#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_pc34_c11_native_timeline.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

static void orch_append_tick_result_emissions_compat(
    struct TickResult_Compat* destination,
    const struct TickResult_Compat* source)
{
    int emission;
    if (!destination || !source || destination->emissionCount < 0 ||
        destination->emissionCount > TICK_EMISSION_CAPACITY ||
        source->emissionCount < 0) return;
    for (emission = 0;
         emission < source->emissionCount &&
         emission < TICK_EMISSION_CAPACITY &&
         destination->emissionCount < TICK_EMISSION_CAPACITY;
         ++emission) {
        destination->emissions[destination->emissionCount++] =
            source->emissions[emission];
    }
}

int F0884_WORLD_AwardSkillExperience_Compat(
    struct GameWorld_Compat* world, int championIndex, int skillIndex,
    int experience, int mapDifficulty, struct LevelUpMarker_Compat* marker)
{
    struct ChampionState_Compat* party;
    struct ChampionLifecycleState_Compat* life;
    int before, after, base, attribute, modulus, gained;
    if (!world || championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        skillIndex < 0 || skillIndex >= LIFECYCLE_SKILL_COUNT || experience < 0)
        return -1;
    modulus = world->levelUpAntimagicModulus ? world->levelUpAntimagicModulus : 4;
    if (modulus != 3 && modulus != 4) return -1;
    party = &world->party.champions[championIndex];
    if (!party->present) return -1;
    life = &world->lifecycle.champions[championIndex];
    base = skillIndex < 4 ? skillIndex : (skillIndex - 4) >> 2;
    gained = F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(life, skillIndex,
        experience, mapDifficulty, world->gameTick,
        world->lifecycle.lastCreatureAttackTime, &before, &after,
        world->skillAccumulatorPolicy);
    /* CHAMPION.C F0303:742 and F0304:882-895: resting mastery is one
     * on both sides, so practice does not trigger a level-up while asleep. */
    if (world->partyIsResting || world->lifecycle.rest.isResting) gained = 0;
    if (gained) {
        /* F0304:904-975 uses the champion's actual maxima. Lifecycle owns
         * skill rows; the live party owns vitals/inventory-facing maxima. */
        life->maxHealth = party->hp.maximum;
        life->maxStamina = party->stamina.maximum;
        life->maxMana = party->mana.maximum;
        for (attribute = 0; attribute < CHAMPION_ATTR_COUNT; ++attribute)
            life->statistics[attribute + 1][LIFECYCLE_STAT_MAXIMUM] =
                (uint8_t)(party->attributeMaximums[attribute]
                    ? party->attributeMaximums[attribute] : party->attributes[attribute]);
        (void)F0850_LIFECYCLE_ApplyLevelUpWithAntimagic_Compat(
            life, base, after, modulus, &world->masterRng, marker);
        party->hp.maximum = life->maxHealth;
        party->stamina.maximum = life->maxStamina;
        party->mana.maximum = life->maxMana;
        for (attribute = 0; attribute < CHAMPION_ATTR_COUNT; ++attribute)
            party->attributeMaximums[attribute] =
                life->statistics[attribute + 1][LIFECYCLE_STAT_MAXIMUM];
    }
    party->skillExperience[base] = (unsigned long)life->skills20[base].experience;
    party->skillLevels[base] = (unsigned short)after;
    if (marker) {
        marker->championIndex = championIndex;
        marker->baseSkillIndex = base;
        marker->previousLevel = before;
        marker->newLevel = after;
    }
    return gained;
}

#include "memory_door_action_pc34_compat.h"  /* Pass 38 — door animation stepper */
#include "memory_champion_stamina_adjusted_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_c14_layout_pc34_compat.h"
#include "dm1_v1_projectile_impact_count_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_champion_needs_pc34_compat.h"
#include "dm1_v1_dungeon_light_admission_f0337_pc34_compat.h"
#include "dm1_v1_torch_drain_f0338_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_creature_sound_pc34_compat.h"
#include "dm1_v1_group_active_state_pc34_compat.h"
#include "dm1_v1_group_state_bundle_pc34_compat.h"
#include "dm1_v1_group_los_direction_admission_pc34_compat.h"
#include "dm1_v1_melee_target_admission_pc34_compat.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_f0259_quiver_refill_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "dm1_v1_f0249_timeline_relocation_pc34_compat.h"
#include "dm1_v1_melee_action_f0402_pc34_compat.h"
#include "dm1_v1_movement_pc34_compat.h"
#include "dm1_v1_movement_timing_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_spell_casting_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_teleporter_pit_pc34_compat.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_f0249_timeline_relocation_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "firestaff/dm1/v1/G0492_pc34_compat.h"
#include "firestaff/dm1/v1/G0493_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"        /* DM1_SND_BUZZ for C006 generator audio */
#include "memory_mov05_f0284_cell_rotation_pc34_compat.h"

enum {
    ORCH_CREATURE_BLACK_FLAME_PC34 = 11,
    ORCH_SOUND_WOODEN_THUD_PC34 = 4,
    /* ReDMCSB DATA.C G0060 I34E C04_SOUND_WOODEN_THUD priority. */
    ORCH_SOUND_WOODEN_THUD_PRIORITY_PC34 = 70,
    ORCH_POTION_EMPTY_FLASK_PC34 = 20,
    ORCH_JUNK_ZOKATHRA_PC34 = 51,
    ORCH_TORCH_DECAY_TICK_MASK_PC34 = 511,
    ORCH_BLACK_FLAME_MAX_HEALTH_PC34 = 1000
};

static unsigned short orch_f0165_discard_for_f0166(void* opaque,
                                                   unsigned short thingType);

static const int s_orch_light_power_to_amount_pc34[16] = {
    0, 5, 12, 24, 33, 40, 46, 51, 59, 68, 76, 82, 89, 94, 97, 100
};

static const int s_orch_palette_index_to_light_amount_pc34[6] = {
    99, 75, 50, 25, 1, 0
};

static const unsigned char s_orch_thing_data_byte_count[16] = {
    /* DUNGEON.DAT raw Thing strides; keep aligned with
     * memory_dungeon_dat_pc34_compat.c decode_* offsets and native export. */
    4, 6, 4, 8, 16, 4, 4, 4, 4, 8, 4, 0, 0, 0, 8, 4
};

/* Only active receipts need checkpoint storage. Legacy calls and native
 * calls outside projectile impact/dispatch allocate nothing. Slot zero is
 * the current copied EVENT; slots 1..capacity name queued C14 owners. */
struct OrchProjectileReceiptSetEntryPc34 {
    int location;
    struct DM1ProjectileEventReceiptPc34_Compat receipt;
};
struct OrchProjectileReceiptSetPc34 {
    int native;
    int count;
    unsigned char active[PROJECTILE_LIST_CAPACITY + 1];
    struct OrchProjectileReceiptSetEntryPc34* entries;
};
static int orch_projectile_receipt_set_snapshot_pc34(
    const struct GameWorld_Compat*, struct OrchProjectileReceiptSetPc34*);
static int orch_projectile_receipt_set_restore_pc34(
    struct GameWorld_Compat*, const struct OrchProjectileReceiptSetPc34*);
static void orch_projectile_receipt_set_dispose_pc34(struct OrchProjectileReceiptSetPc34*);
static int orch_projectile_receipt_set_append_progress_pc34(
    struct GameWorld_Compat*, const struct OrchProjectileReceiptSetPc34*, unsigned short);
static int orch_projectile_receipt_set_restore_unlink_progress_pc34(
    struct GameWorld_Compat*, const struct OrchProjectileReceiptSetPc34*,
    unsigned short, unsigned short, unsigned short);
static int orch_link_thing_to_list_receipts_pc34(
    struct GameWorld_Compat*, unsigned short, unsigned short, int, int, int);
static int orch_unlink_thing_from_list_receipts_pc34(
    struct GameWorld_Compat*, unsigned short, unsigned short, int, int, int);

static unsigned short orch_make_thing_ref_compat(int type, int index);
static int orch_cmd_attack_find_door_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int* outDoorIndex);
static int orch_square_first_thing_list_index_compat(
    const struct DungeonDatState_Compat* dungeon,
    int mapIndex,
    int mapX,
    int mapY);
static int orch_plan_group_timeline_c14_indices_compat(
    const struct GameWorld_Compat*, const struct TimelineQueue_Compat*, int planned[1024]);
static void orch_publish_group_timeline_c14_indices_compat(
    struct GameWorld_Compat*, const struct TimelineQueue_Compat*, const int planned[1024]);
static int orch_set_next_thing_compat(
    struct DungeonThings_Compat* things,
    unsigned short thing,
    unsigned short nextThing);
static int orch_cmd_attack_find_door_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int* outDoorIndex);
static void orch_f0267_consume_slot_sensor_receipts_compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveResultPc34Compat* moveResult,
    struct TickResult_Compat* result, int sourceAudioConsumed);
static int orch_f0267_party_floor_pass_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    int isAddition, int partySquare, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context);
static int orch_f0267_party_clear_destination_group_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    struct TickResult_Compat* result);

static int orch_f0249_move_non_group_square_things_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct TickResult_Compat* result);
static int orch_dispatch_wall_event_f0248_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result);
static int orch_dispatch_corridor_event_f0245_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result);
static int orch_f0248_target_square_type_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY);
static int orch_handle_group_generator_trigger_runtime_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result);
static int orch_find_material_group_on_square_compat(
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things,
    int mapIndex,
    int mapX,
    int mapY,
    int* outGroupIndex,
    int* outCreatureHeight);
static int orch_find_teleporter_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct DungeonTeleporter_Compat* outTeleporter);
/* A native command/phase boundary cannot resume a synchronous impact or
 * a terminal dispatch fault. Legacy input behavior is unchanged. */
static int orch_native_input_boundary_ready_pc34(const struct GameWorld_Compat* world)
{
    if (!world) return 0;
    if (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) return 1;
    if (world->pc34NativeTimelineFault ||
        world->pc34CurrentProjectileEvent.phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    for (int owner = 0; owner < PROJECTILE_LIST_CAPACITY; ++owner)
        if (world->pc34QueuedProjectileImpacts[owner].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    return 1;
}

static int orch_delete_native_queued_projectile_event_pc34(
    struct GameWorld_Compat* world, int projectileIndex);
static int orch_schedule_projectile_move_f0219_compat(
    struct GameWorld_Compat* world,
    int projectileIndex,
    const struct TimelineEvent_Compat* event);
static int orch_plan_native_nonprojectile_c14_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged);
static int orch_projectile_move_schedule_admissible_f0219_compat(
    const struct GameWorld_Compat* world,
    int projectileIndex,
    const struct TimelineEvent_Compat* event);
static int orch_cmd_attack_map_difficulty_compat(
    const struct GameWorld_Compat* world);
static int orch_f0245_sensor_source_bound_compat(
    const struct DungeonThings_Compat* things, int sensorIndex);
static void orch_f0245_write_raw_sensor_type_compat(
    struct DungeonThings_Compat* things, int sensorIndex, int sensorType);

int DM1_V1_F0330_ScheduleEnableChampionActionPc34Compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int ticks);

/* ================================================================
 *  Local LE helpers
 * ================================================================ */

static void w_u32(unsigned char* p, uint32_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}
static uint32_t r_u32(const unsigned char* p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}
static void w_i32(unsigned char* p, int32_t v) { w_u32(p, (uint32_t)v); }
static int32_t r_i32(const unsigned char* p) { return (int32_t)r_u32(p); }
static void w_u16(unsigned char* p, uint16_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}
static uint16_t r_u16(const unsigned char* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/* CRC32 (reuse of Phase 15 poly). */
static uint32_t crc32_ieee(const unsigned char* buf, size_t len) {
    return F0770_SAVEGAME_CRC32_Compat(buf, len);
}

/* Compute fingerprint of a DUNGEON.DAT file on disk. 0 on failure. */
static uint32_t dungeon_file_fingerprint(const char* path) {
    FILE* f = fopen(path, "rb");
    unsigned char buf[4096];
    uint32_t c = 0xFFFFFFFFu;
    size_t got;
    int k;
    size_t i;
    if (!f) return 0u;
    while ((got = fread(buf, 1, sizeof buf, f)) > 0) {
        for (i = 0; i < got; i++) {
            c ^= (uint32_t)buf[i];
            for (k = 0; k < 8; k++) {
                uint32_t mask = (uint32_t)(-(int32_t)(c & 1u));
                c = (c >> 1) ^ (0xEDB88320u & mask);
            }
        }
    }
    fclose(f);
    return c ^ 0xFFFFFFFFu;
}


/* Emit a single emission into the result, ignoring overflow. */
static void emit(struct TickResult_Compat* r, uint8_t kind,
                 int32_t a, int32_t b, int32_t c, int32_t d) {
    struct TickEmission_Compat* e;
    if (!r) return;
    if (r->emissionCount >= TICK_EMISSION_CAPACITY) return;
    e = &r->emissions[r->emissionCount++];
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    e->payloadSize = 16;
    e->payload[0] = a;
    e->payload[1] = b;
    e->payload[2] = c;
    e->payload[3] = d;
}

void DM1_RuntimeEventReceiptPublish_Compat(
    struct GameWorld_Compat* world,
    const DM1RuntimeEventReceipt_Compat* source)
{
    DM1RuntimeEventReceipt_Compat* destination;
    uint64_t sequence;
    if (!world || !source) return;
    sequence = ++world->dm1RuntimeEventSequence;
    if (world->dm1RuntimeEventCount < DM1_RUNTIME_EVENT_RECEIPT_CAPACITY)
        ++world->dm1RuntimeEventCount;
    else
        ++world->dm1RuntimeEventDropped;
    destination = &world->dm1RuntimeEvents[
        (size_t)((sequence - 1u) % DM1_RUNTIME_EVENT_RECEIPT_CAPACITY)];
    *destination = *source;
    destination->sequence = sequence;
    destination->gameTick = world->gameTick;
}

size_t DM1_RuntimeEventReceiptsSince_Compat(
    const struct GameWorld_Compat* world,
    uint64_t* inOutSequence,
    DM1RuntimeEventReceipt_Compat* outReceipts,
    size_t capacity,
    uint64_t* outDropped)
{
    uint64_t cursor;
    uint64_t oldest;
    uint64_t next;
    size_t count = 0;
    uint64_t dropped = 0;
    if (outDropped) *outDropped = 0;
    if (!world || !inOutSequence || (!outReceipts && capacity)) return 0;
    cursor = *inOutSequence;
    oldest = world->dm1RuntimeEventCount
        ? world->dm1RuntimeEventSequence - world->dm1RuntimeEventCount + 1u
        : world->dm1RuntimeEventSequence + 1u;
    if (cursor + 1u < oldest) {
        dropped = oldest - (cursor + 1u);
        cursor = oldest - 1u;
    }
    next = cursor + 1u;
    while (next <= world->dm1RuntimeEventSequence && count < capacity) {
        const DM1RuntimeEventReceipt_Compat* event =
            &world->dm1RuntimeEvents[
                (size_t)((next - 1u) % DM1_RUNTIME_EVENT_RECEIPT_CAPACITY)];
        if (event->sequence != next) {
            ++dropped;
            ++next;
            continue;
        }
        outReceipts[count++] = *event;
        ++next;
    }
    *inOutSequence = next - 1u;
    if (outDropped) *outDropped = dropped;
    return count;
}

/* GROUP.C F0179 can request sound while it mutates an ACTIVE_GROUP aspect.
 * Preserve the source ordering, but publish the request only after the
 * surrounding reaction/fanout transaction has committed. */
struct OrchF0179SoundList_Compat {
    int count;
    int soundIndices[8];
};

static void orch_record_f0179_sounds_compat(
    struct OrchF0179SoundList_Compat* list,
    const DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34* receipt)
{
    int i;
    if (!list || !receipt || !receipt->valid) return;
    for (i = 0; i < receipt->emitted_sound_count &&
                i < (int)(sizeof(receipt->emitted_sound_indices) /
                          sizeof(receipt->emitted_sound_indices[0])); ++i) {
        if (list->count >= (int)(sizeof(list->soundIndices) /
                                 sizeof(list->soundIndices[0]))) return;
        list->soundIndices[list->count++] = receipt->emitted_sound_indices[i];
    }
}

static void orch_emit_f0179_sounds_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    const struct OrchF0179SoundList_Compat* list)
{
    int i;
    if (!world || !ev || !result || !list) return;
    for (i = 0; i < list->count; ++i) {
        int soundIndex = list->soundIndices[i];
        /* F0514_MOVE_GetSound suppresses the Couatl movement request while
         * resting; the Animated Armour combat request is unaffected. */
        if (soundIndex == DM1_SND_MOVE_COUATL_WASP &&
            (world->partyIsResting || world->lifecycle.rest.isResting)) {
            continue;
        }
        emit(result, EMIT_SOUND_REQUEST, soundIndex,
             ev->mapX, ev->mapY, ev->mapIndex);
    }
}

static void orch_award_skill_experience_compat(
    struct GameWorld_Compat* world, int champion, int skill, int experience,
    int difficulty, struct TickResult_Compat* result)
{
    struct LevelUpMarker_Compat marker;
    if (F0884_WORLD_AwardSkillExperience_Compat(
            world, champion, skill, experience, difficulty, &marker) == 1)
        emit(result, EMIT_LEVEL_UP, champion, marker.baseSkillIndex,
             marker.previousLevel, marker.newLevel);
}

struct OrchTeleporterBuzz_Compat {
    int mapIndex;
    int mapX;
    int mapY;
};

struct OrchTeleporterBuzzList_Compat {
    int count;
    struct OrchTeleporterBuzz_Compat items[TICK_EMISSION_CAPACITY];
};

static void orch_teleporter_buzz_list_init_compat(
    struct OrchTeleporterBuzzList_Compat* list)
{
    if (list) memset(list, 0, sizeof(*list));
}

static void orch_record_teleporter_buzz_compat(
    struct OrchTeleporterBuzzList_Compat* list,
    int mapIndex,
    int mapX,
    int mapY)
{
    struct OrchTeleporterBuzz_Compat* item;
    if (!list || list->count >= TICK_EMISSION_CAPACITY) return;
    item = &list->items[list->count++];
    item->mapIndex = mapIndex;
    item->mapX = mapX;
    item->mapY = mapY;
}

static void orch_emit_teleporter_buzzes_compat(
    struct TickResult_Compat* result,
    const struct OrchTeleporterBuzzList_Compat* list)
{
    int i;
    if (!result || !list) return;
    for (i = 0; i < list->count; ++i) {
        emit(result, EMIT_SOUND_REQUEST, DM1_SND_BUZZ,
             list->items[i].mapX, list->items[i].mapY,
             list->items[i].mapIndex);
    }
}

/* ================================================================
 *  Small-struct serialisers
 * ================================================================ */

int F0897a_TickInput_Serialize_Compat(
    const struct TickInput_Compat* in,
    unsigned char* outBuf, int outBufSize)
{
    if (!in || !outBuf || outBufSize < TICK_INPUT_SERIALIZED_SIZE) return 0;
    memset(outBuf, 0, TICK_INPUT_SERIALIZED_SIZE);
    w_u32(outBuf + 0, in->tick);
    outBuf[4] = in->command;
    outBuf[5] = in->commandArg1;
    outBuf[6] = in->commandArg2;
    outBuf[7] = in->reserved;
    w_u32(outBuf + 8, in->forcedRngAdvance);
    w_u32(outBuf + 12, in->reserved2);
    return 1;
}

int F0897a_TickInput_Deserialize_Compat(
    struct TickInput_Compat* out,
    const unsigned char* buf, int bufSize)
{
    if (!out || !buf || bufSize < TICK_INPUT_SERIALIZED_SIZE) return 0;
    memset(out, 0, sizeof(*out));
    out->tick = r_u32(buf + 0);
    out->command = buf[4];
    out->commandArg1 = buf[5];
    out->commandArg2 = buf[6];
    out->reserved = buf[7];
    out->forcedRngAdvance = r_u32(buf + 8);
    out->reserved2 = r_u32(buf + 12);
    return 1;
}

int F0897b_TickEmission_Serialize_Compat(
    const struct TickEmission_Compat* in,
    unsigned char* outBuf, int outBufSize)
{
    int i;
    if (!in || !outBuf || outBufSize < TICK_EMISSION_SERIALIZED_SIZE) return 0;
    memset(outBuf, 0, TICK_EMISSION_SERIALIZED_SIZE);
    outBuf[0] = in->kind;
    outBuf[1] = in->reserved;
    w_u16(outBuf + 2, in->payloadSize);
    for (i = 0; i < 4; i++) w_i32(outBuf + 4 + 4*i, in->payload[i]);
    return 1;
}
int F0897b_TickEmission_Deserialize_Compat(
    struct TickEmission_Compat* out,
    const unsigned char* buf, int bufSize)
{
    int i;
    if (!out || !buf || bufSize < TICK_EMISSION_SERIALIZED_SIZE) return 0;
    memset(out, 0, sizeof(*out));
    out->kind = buf[0];
    out->reserved = buf[1];
    out->payloadSize = r_u16(buf + 2);
    for (i = 0; i < 4; i++) out->payload[i] = r_i32(buf + 4 + 4*i);
    return 1;
}

int F0897c_TickStreamRecord_Serialize_Compat(
    const struct TickStreamRecord_Compat* in,
    unsigned char* outBuf, int outBufSize)
{
    if (!in || !outBuf || outBufSize < TICK_STREAM_RECORD_SERIALIZED_SIZE) return 0;
    memset(outBuf, 0, TICK_STREAM_RECORD_SERIALIZED_SIZE);
    if (!F0897a_TickInput_Serialize_Compat(&in->input, outBuf, TICK_INPUT_SERIALIZED_SIZE))
        return 0;
    w_u32(outBuf + 16, in->worldHashPost);
    w_u16(outBuf + 20, in->emissionCount);
    w_u16(outBuf + 22, in->reserved);
    return 1;
}
int F0897c_TickStreamRecord_Deserialize_Compat(
    struct TickStreamRecord_Compat* out,
    const unsigned char* buf, int bufSize)
{
    if (!out || !buf || bufSize < TICK_STREAM_RECORD_SERIALIZED_SIZE) return 0;
    memset(out, 0, sizeof(*out));
    if (!F0897a_TickInput_Deserialize_Compat(&out->input, buf, TICK_INPUT_SERIALIZED_SIZE))
        return 0;
    out->worldHashPost = r_u32(buf + 16);
    out->emissionCount = r_u16(buf + 20);
    out->reserved = r_u16(buf + 22);
    return 1;
}

int F0897d_GameConfig_Serialize_Compat(
    const struct GameConfig_Compat* in,
    unsigned char* outBuf, int outBufSize)
{
    if (!in || !outBuf || outBufSize < GAME_CONFIG_SERIALIZED_SIZE) return 0;
    memset(outBuf, 0, GAME_CONFIG_SERIALIZED_SIZE);
    memcpy(outBuf + 0, in->dungeonPath, 48);
    /* NUL-terminate defensively even though caller should provide it */
    outBuf[47] = (unsigned char)(in->dungeonPath[47] == 0 ? 0 : in->dungeonPath[47]);
    w_u32(outBuf + 48, in->startingSeed);
    w_u32(outBuf + 52, in->flags);
    w_u32(outBuf + 56, in->reserved[0]);
    w_u32(outBuf + 60, in->reserved[1]);
    return 1;
}
int F0897d_GameConfig_Deserialize_Compat(
    struct GameConfig_Compat* out,
    const unsigned char* buf, int bufSize)
{
    if (!out || !buf || bufSize < GAME_CONFIG_SERIALIZED_SIZE) return 0;
    memset(out, 0, sizeof(*out));
    memcpy(out->dungeonPath, buf + 0, 48);
    out->dungeonPath[47] = 0; /* ensure NUL term */
    out->startingSeed = r_u32(buf + 48);
    out->flags = r_u32(buf + 52);
    out->reserved[0] = r_u32(buf + 56);
    out->reserved[1] = r_u32(buf + 60);
    return 1;
}

/* ================================================================
 *  Group F — Serialise / Deserialise GameWorld (F0897-F0899)
 *
 *  Section framing: [tag u32][size u32][payload bytes].
 *  See plan §2.1 for serialisation order.
 * ================================================================ */

#define SEC_TAG_ORCH_SCALARS      0x20000001u
#define SEC_TAG_DUNGEON_FP        0x20000002u
#define SEC_TAG_PARTY             0x20000010u
#define SEC_TAG_TIMELINE          0x20000011u
#define SEC_TAG_COMBAT_RESULT     0x20000012u
#define SEC_TAG_MAGIC             0x20000013u
#define SEC_TAG_DUNGEON_MUTATIONS 0x20000014u
#define SEC_TAG_CREATURE_AI       0x20000015u
#define SEC_TAG_PROJECTILES       0x20000016u
#define SEC_TAG_EXPLOSIONS        0x20000017u
#define SEC_TAG_LIFECYCLE         0x20000018u
#define SEC_TAG_SENSOR_PENDING    0x20000019u
#define SEC_TAG_SAVE_HEADER       0x2000001Au
#define SEC_TAG_CHAMPION_COMBAT   0x2000001Bu
#define SEC_TAG_PC34_EXPORT_RECEIPT 0x2000001Cu

#define ORCH_SCALARS_PAYLOAD_SIZE 52  /* 13 × int32: gameTick, partyDead,
                                         gameWon, partyMapIndex,
                                         newPartyMapIndex, masterRng.seed,
                                         partyIsResting, freezeLifeTicks,
                                         disabledMovementTicks,
                                         projectileDisabledMovementTicks,
                                         lastProjectileDisabledMovementDirection,
                                         creatureAICount, pending target receipt */

#define ORCH_PENDING_DAMAGE_RECEIPT_VALID_PC34 0x100
#define ORCH_PENDING_DAMAGE_NO_SOUND_PC34 0x200
#define ORCH_PENDING_DAMAGE_RECEIPT_CHAMPION_MASK_PC34 0x003

#define ORCH_PC34_EXPORT_RECEIPT_PAYLOAD_SIZE \
    (52 + GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP + \
     GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP)
#define ORCH_PENDING_DAMAGE_RECEIPT_CELL_SHIFT_PC34 2
#define ORCH_PENDING_DAMAGE_RECEIPT_CELL_MASK_PC34 0x00C

static int orch_make_pending_damage_receipt_compat(int championIndex,
                                                    int targetCell)
{
    return ORCH_PENDING_DAMAGE_RECEIPT_VALID_PC34 |
           (championIndex & ORCH_PENDING_DAMAGE_RECEIPT_CHAMPION_MASK_PC34) |
           ((targetCell & 3) << ORCH_PENDING_DAMAGE_RECEIPT_CELL_SHIFT_PC34);
}

static int orch_read_pending_damage_receipt_compat(int receipt,
                                                    int* outChampionIndex,
                                                    int* outTargetCell)
{
    if (!(receipt & ORCH_PENDING_DAMAGE_RECEIPT_VALID_PC34)) return 0;
    if (outChampionIndex) {
        *outChampionIndex = receipt & ORCH_PENDING_DAMAGE_RECEIPT_CHAMPION_MASK_PC34;
    }
    if (outTargetCell) {
        *outTargetCell =
            (receipt & ORCH_PENDING_DAMAGE_RECEIPT_CELL_MASK_PC34) >>
            ORCH_PENDING_DAMAGE_RECEIPT_CELL_SHIFT_PC34;
    }
    return 1;
}

static void orch_stage_champion_combat_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int targetCell,
    const struct CombatResult_Compat* combat)
{
    struct CombatResult_Compat* pending;
    if (!world || !combat || championIndex < 0 ||
        championIndex >= CHAMPION_MAX_PARTY || combat->damageApplied <= 0) {
        return;
    }

    /* ReDMCSB CHAMPION.C F0321:1909 adds the resolved attack to
     * G0409_ai_ChampionPendingDamage[champion], while F0321:1901 ORs the
     * selected wound into G0410.  F0320 later consumes the staged totals. */
    pending = &world->pendingChampionCombat[championIndex];
    pending->damageApplied += combat->damageApplied;
    pending->woundMaskAdded |= combat->woundMaskAdded;
    pending->poisonAttackPending += combat->poisonAttackPending;
    pending->outcome = combat->outcome;
    world->pendingChampionCombatTargetReceipt[championIndex] =
        orch_make_pending_damage_receipt_compat(championIndex, targetCell);
}

/* F0322 NORMAL and F0217 projectile damage do not request F0230's
 * champion hurt sound. Preserve an earlier physical hit's real cue. */
static void orch_stage_champion_combat_silent_compat(
    struct GameWorld_Compat* world, int championIndex, int targetCell,
    const struct CombatResult_Compat* combat)
{
    int hadPending, oldTarget;
    if (!world || !combat || championIndex < 0 ||
        championIndex >= CHAMPION_MAX_PARTY || combat->damageApplied <= 0) return;
    hadPending = world->pendingChampionCombat[championIndex].damageApplied > 0;
    oldTarget = world->pendingChampionCombatTargetReceipt[championIndex];
    orch_stage_champion_combat_compat(world, championIndex, targetCell, combat);
    world->pendingChampionCombatTargetReceipt[championIndex] = hadPending
        ? oldTarget : world->pendingChampionCombatTargetReceipt[championIndex] |
            ORCH_PENDING_DAMAGE_NO_SOUND_PC34;
}

static int orch_schedule_native_c20_compat(
    struct GameWorld_Compat *world, const struct TimelineEvent_Compat *event);

int DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(
    struct GameWorld_Compat* world, int championIndex)
{
    struct TimelineEvent_Compat event;
    const int nativeIndex = 9 + championIndex;
    int priority = -1;
    const int semantic = DM1_AtariSoundReceipt(nativeIndex, &priority);
    if (!world || championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        semantic < 0 || priority < 0) return 0;
    memset(&event, 0, sizeof(event));
    /* ReDMCSB PROJEXPL.C F0230:1404-1408 requests C09+championIndex
     * with C02_MODE_PLAY_ONE_TICK_LATER before the poison branch. SOUND.C
     * F0064 serializes it as C20 at GameTime+1, retaining location, native
     * SoundIndex and DATA.C priority for the normal authenticated dispatcher. */
    event.kind = TIMELINE_EVENT_PLAY_SOUND;
    event.fireAtTick = world->gameTick + 1u;
    event.mapIndex = world->partyMapIndex;
    event.mapX = world->party.mapX;
    event.mapY = world->party.mapY;
    event.aux0 = semantic;
    event.aux1 = nativeIndex;
    event.aux2 = DM1_EVENT_PLAY_SOUND;
    event.aux3 = DM1_ATARI_C20_RECEIPT;
    event.aux4 = priority;
    return orch_schedule_native_c20_compat(world, &event);
}

/* F0230 calls F0304 for Parry before its damage roll.  Keep that award on
 * the live C38/C39 owner rather than letting a presentation/action helper
 * manufacture combat XP later.  The receipt is deliberately short-lived:
 * its raw C04 bytes, event coordinates/time and pre-hit champion state must
 * still agree at consumption, otherwise no XP is admitted. */
struct OrchF0230ParryReceipt_Compat {
    uint32_t sourceIdentity;
    int championIndex;
    int creatureIndex;
    int experience;
    int championHealth;
    unsigned short championWounds;
    int valid;
};

static uint32_t orch_f0230_parry_mix_byte_compat(uint32_t value,
                                                  unsigned char byte)
{
    return (value ^ (uint32_t)byte) * 16777619u;
}

static uint32_t orch_f0230_parry_source_identity_compat(
    const struct TimelineEvent_Compat* ev,
    const unsigned char* rawGroup,
    const struct ChampionState_Compat* champion,
    int championIndex,
    int creatureIndex,
    const struct CombatResult_Compat* combat)
{
    uint32_t hash = 2166136261u;
    int i;
    const int values[] = {
        ev ? ev->kind : -1, ev ? ev->mapIndex : -1, ev ? ev->mapX : -1,
        ev ? ev->mapY : -1, ev ? ev->aux0 : -1, ev ? ev->aux1 : -1,
        ev ? ev->aux2 : -1, ev ? ev->aux3 : -1, ev ? ev->aux4 : -1,
        ev ? (int)ev->fireAtTick : -1, championIndex, creatureIndex,
        champion ? champion->present : 0,
        champion ? champion->hp.current : -1,
        champion ? champion->hp.maximum : -1,
        champion ? champion->stamina.current : -1,
        champion ? champion->wounds : -1,
        combat ? combat->outcome : -1,
        combat ? combat->damageApplied : -1,
        combat ? combat->woundMaskAdded : -1,
        combat ? combat->poisonAttackPending : -1,
        combat ? combat->rngCallCount : -1
    };

    for (i = 0; i < 16; ++i) {
        hash = orch_f0230_parry_mix_byte_compat(hash,
                                                 rawGroup ? rawGroup[i] : 0);
    }
    for (i = 0; i < (int)(sizeof(values) / sizeof(values[0])); ++i) {
        unsigned int value = (unsigned int)values[i];
        hash = orch_f0230_parry_mix_byte_compat(hash, (unsigned char)value);
        hash = orch_f0230_parry_mix_byte_compat(hash, (unsigned char)(value >> 8));
        hash = orch_f0230_parry_mix_byte_compat(hash, (unsigned char)(value >> 16));
        hash = orch_f0230_parry_mix_byte_compat(hash, (unsigned char)(value >> 24));
    }
    return hash;
}

static int orch_consume_f0230_parry_source_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    const struct DungeonGroup_Compat* group,
    const struct CombatantCreatureSnapshot_Compat* attacker,
    int championIndex,
    int creatureIndex,
    const struct CombatResult_Compat* combat,
    struct TickResult_Compat* result)
{
    struct OrchF0230ParryReceipt_Compat receipt;
    const struct ChampionState_Compat* champion;
    const unsigned char* rawGroup;
    int experience;
    int baseSkillIndex;

    if (!world || !ev || !group || !attacker || !world->things ||
        championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        creatureIndex < 0 || creatureIndex >= 4 ||
        ev->kind != TIMELINE_EVENT_CREATURE_REACTION ||
        (ev->aux2 < DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 ||
         ev->aux2 > DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) ||
        creatureIndex != ev->aux2 - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 ||
        ev->aux0 < 0 || ev->aux0 >= world->things->groupCount ||
        ev->aux1 != group->creatureType ||
        !world->things->rawThingData[THING_TYPE_GROUP] ||
        ev->aux0 >= world->things->thingCounts[THING_TYPE_GROUP]) {
        return 0;
    }

    champion = &world->party.champions[championIndex];
    rawGroup = world->things->rawThingData[THING_TYPE_GROUP] + ev->aux0 * 16;
    if (!champion->present || champion->hp.current <= 0 ||
        rawGroup[4] != group->creatureType) {
        return 0;
    }

    /* CREATURE_INFO.Properties bits 11:8 are M058_EXPERIENCE. */
    experience = (int)(((unsigned int)attacker->properties >> 8) & 0x0fu);
    if (experience <= 0) return 1; /* Source F0304 receives a zero no-op. */

    memset(&receipt, 0, sizeof(receipt));
    receipt.championIndex = championIndex;
    receipt.creatureIndex = creatureIndex;
    receipt.experience = experience;
    receipt.championHealth = champion->hp.current;
    receipt.championWounds = champion->wounds;
    receipt.sourceIdentity = orch_f0230_parry_source_identity_compat(
        ev, rawGroup, champion, championIndex, creatureIndex, combat);
    receipt.valid = 1; /* A valid source owner may legitimately hash to zero. */

    /* Revalidate immediately at the F0230/F0304 boundary.  This is
     * intentionally fail-closed: no action/menu fallback can award XP when
     * C04 or the selected champion changed under a stale C38/C39 event. */
    if (!receipt.valid || champion->hp.current != receipt.championHealth ||
        champion->wounds != receipt.championWounds ||
        receipt.sourceIdentity != orch_f0230_parry_source_identity_compat(
            ev, rawGroup, champion, championIndex, creatureIndex, combat)) {
        return 0;
    }

    baseSkillIndex = dm1_skill_get_base_index(DM1_SKILL_IDX_PARRY);
    if (baseSkillIndex < 0 || baseSkillIndex >= CHAMPION_SKILL_COUNT) return 0;
    orch_award_skill_experience_compat(
        world, championIndex, DM1_SKILL_IDX_PARRY,
        receipt.experience, orch_cmd_attack_map_difficulty_compat(world), result);
    world->party.champions[championIndex].skillExperience[baseSkillIndex] =
        (unsigned long)world->lifecycle.champions[championIndex]
            .skills20[baseSkillIndex].experience;
    emit(result, EMIT_XP_AWARD, championIndex, DM1_SKILL_IDX_PARRY,
         receipt.experience, (int)(receipt.sourceIdentity & 0x7fffffffu));
    return 1;
}

int F0890a_ORCH_ConsumeF0230F0304Parry_Compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    const struct DungeonGroup_Compat* group,
    const struct CombatantCreatureSnapshot_Compat* attacker,
    int championIndex, int creatureIndex,
    const struct CombatResult_Compat* combat, struct TickResult_Compat* result)
{
    if (!combat) return 0;
    return orch_consume_f0230_parry_source_compat(world, ev, group, attacker,
        championIndex, creatureIndex, combat, result);
}

/* Subsystem serialised sizes (predicted). */
static int party_size(void)     { return PARTY_SERIALIZED_SIZE; }
static int timeline_size(void)  { return TIMELINE_QUEUE_SERIALIZED_SIZE; }
static int combat_res_size(void){ return COMBAT_RESULT_SERIALIZED_SIZE; }
static int magic_size(void)     { return MAGIC_STATE_SERIALIZED_SIZE; }
static int mutations_size(void) { return DUNGEON_MUTATION_LIST_SERIALIZED_SIZE; }
static int ai_size(void)        { return CREATURE_AI_STATE_SERIALIZED_SIZE; }
static int proj_list_size(void) { return PROJECTILE_LIST_SERIALIZED_SIZE; }
static int expl_list_size(void) { return EXPLOSION_LIST_SERIALIZED_SIZE; }
static int lifecycle_size(void) { return LIFECYCLE_STATE_SERIALIZED_SIZE; }
static int sensor_size(void)    { return SENSOR_EFFECT_LIST_SERIALIZED_SIZE; }
static int save_hdr_size(void)  { return SAVEGAME_HEADER_SERIALIZED_SIZE; }
static int champion_combat_size(void) {
    return CHAMPION_MAX_PARTY * (combat_res_size() + 4);
}

int F0899_WORLD_SerializedSize_Compat(const struct GameWorld_Compat* world) {
    int total = 0;
    int aiPayload;
    int ai_count;
    if (!world) return 0;
    ai_count = world->creatureAICount;
    if (ai_count < 0) ai_count = 0;
    if (ai_count > GAMEWORLD_CREATURE_AI_CAPACITY)
        ai_count = GAMEWORLD_CREATURE_AI_CAPACITY;
    aiPayload = 4 + (ai_count * ai_size()); /* int32 count + items */

    /* Each section: 8-byte header + payload. */
    total += 8 + ORCH_SCALARS_PAYLOAD_SIZE;
    total += 8 + 4; /* dungeon fingerprint (uint32) */
    total += 8 + party_size();
    total += 8 + timeline_size();
    total += 8 + combat_res_size();
    total += 8 + champion_combat_size();
    total += 8 + magic_size();
    total += 8 + mutations_size();
    total += 8 + aiPayload;
    total += 8 + proj_list_size();
    total += 8 + expl_list_size();
    total += 8 + lifecycle_size();
    total += 8 + sensor_size();
    total += 8 + save_hdr_size();
    total += 8 + ORCH_PC34_EXPORT_RECEIPT_PAYLOAD_SIZE;
    return total;
}

static int write_section(unsigned char* out, int outSize, int* off,
                         uint32_t tag, int payloadSize,
                         int (*writer)(const void*, unsigned char*, int),
                         const void* source)
{
    if (*off + 8 + payloadSize > outSize) return 0;
    w_u32(out + *off, tag);
    w_u32(out + *off + 4, (uint32_t)payloadSize);
    *off += 8;
    if (writer) {
        if (!writer(source, out + *off, payloadSize)) return 0;
    } else if (source) {
        memcpy(out + *off, source, (size_t)payloadSize);
    } else {
        memset(out + *off, 0, (size_t)payloadSize);
    }
    *off += payloadSize;
    return 1;
}

/* Adapters that return 1/0 and call the real subsystem serialisers. */
static int ad_party(const void* src, unsigned char* buf, int sz) {
    int rc = F0604_PARTY_Serialize_Compat((const struct PartyState_Compat*)src, buf, sz);
    return rc > 0 ? 1 : 0;
}
static int ad_timeline(const void* src, unsigned char* buf, int sz) {
    return F0727_TIMELINE_QueueSerialize_Compat((const struct TimelineQueue_Compat*)src, buf, sz);
}
static int ad_combat_res(const void* src, unsigned char* buf, int sz) {
    return F0742_COMBAT_ResultSerialize_Compat((const struct CombatResult_Compat*)src, buf, sz);
}
static int ad_magic(const void* src, unsigned char* buf, int sz) {
    return F0768a_MAGIC_MagicStateSerialize_Compat((const struct MagicState_Compat*)src, buf, sz);
}
static int ad_mutations(const void* src, unsigned char* buf, int sz) {
    int outBytes = 0;
    return F0782_SAVEGAME_SerializeDungeonDelta_Compat(
        (const struct DungeonMutationList_Compat*)src, buf, sz, &outBytes) == SAVEGAME_OK;
}
static int ad_proj_list(const void* src, unsigned char* buf, int sz) {
    return F0829_PROJECTILE_ListSerialize_Compat((const struct ProjectileList_Compat*)src, buf, sz);
}
static int ad_expl_list(const void* src, unsigned char* buf, int sz) {
    return F0829_EXPLOSION_ListSerialize_Compat((const struct ExplosionList_Compat*)src, buf, sz);
}
static int ad_lifecycle(const void* src, unsigned char* buf, int sz) {
    return F0857_LIFECYCLE_Serialize_Compat((const struct LifecycleState_Compat*)src, buf, sz);
}
static int ad_sensor(const void* src, unsigned char* buf, int sz) {
    return F0713_SENSOR_ListSerialize_Compat((const struct SensorEffectList_Compat*)src, buf, sz);
}

static int orch_c25_event_source_bound_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev);
static int orch_c24_event_source_bound_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev);

/* F0829 carries the F0828 list through Firestaff-native quicksave.  It is
 * never original-save evidence by itself: an entry with an F0435 C15 receipt
 * must still have exactly one raw C15/C25 owner in the current world. */
static int orch_pc34_c25_snapshot_admissible(
    const struct GameWorld_Compat* world)
{
    int i, native, slots;

    if (!world || !world->things || !world->things->loaded) return 0;
    native = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    if (native && !F0729a_TIMELINE_ValidateNativePC34_Compat(&world->timeline)) return 0;
    slots = native ? world->timeline.capacity : world->timeline.count;
    for (i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
        const struct ExplosionInstance_Compat* live =
            &world->explosions.entries[i];
        int event_index;
        int matches = 0;

        if (live->reserved0 == 0 || live->sourceC15Fingerprint == 0u) {
            continue;
        }
        if (live->slotIndex != i || !dm1_v1_c25_owner_receipt_valid_pc34(live->sourceC25Priority)) {
            return 0;
        }
        for (event_index = 0; event_index < slots; ++event_index) {
            const struct TimelineEvent_Compat* event =
                &world->timeline.events[event_index];
            if (native && world->timeline.nativePool.events[event_index].type == DM1_EVENT_NONE)
                continue;
            if (event->aux0 != i ||
                (event->kind != TIMELINE_EVENT_EXPLOSION_ADVANCE &&
                 event->kind != TIMELINE_EVENT_REMOVE_FLUXCAGE)) {
                continue;
            }
            if (!((event->kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
                   orch_c25_event_source_bound_compat(world, event)) ||
                  (event->kind == TIMELINE_EVENT_REMOVE_FLUXCAGE &&
                   orch_c24_event_source_bound_compat(world, event))) ||
                ++matches > 1) {
                return 0;
            }
        }
        if (matches != 1) return 0;
    }
    return 1;
}

static int orch_world_serialize_with_timeline_authority_pc34(
    const struct GameWorld_Compat* world,
    const struct GameWorld_Compat* timelineAuthority,
    unsigned char* outBuf,
    int outBufSize,
    int* outBytesWritten)
{
    int off = 0;
    int ai_count, i;
    int aiPayloadSize;
    unsigned char scalars[ORCH_SCALARS_PAYLOAD_SIZE];
    unsigned char fp[4];

    if (!world || !outBuf) return 0;
    if (outBufSize < F0899_WORLD_SerializedSize_Compat(world)) return 0;
    if (world->things && world->things->loaded &&
        !orch_pc34_c25_snapshot_admissible(timelineAuthority)) {
        return 0;
    }

    ai_count = world->creatureAICount;
    if (ai_count < 0) ai_count = 0;
    if (ai_count > GAMEWORLD_CREATURE_AI_CAPACITY) ai_count = GAMEWORLD_CREATURE_AI_CAPACITY;
    aiPayloadSize = 4 + ai_count * ai_size();

    /* 1. Orchestrator scalars */
    memset(scalars, 0, sizeof(scalars));
    w_u32(scalars + 0, world->gameTick);
    w_i32(scalars + 4, world->partyDead);
    w_i32(scalars + 8, world->gameWon);
    w_i32(scalars + 12, world->partyMapIndex);
    w_i32(scalars + 16, world->newPartyMapIndex);
    w_u32(scalars + 20, world->masterRng.seed);
    w_i32(scalars + 24, world->partyIsResting);
    w_i32(scalars + 28, world->freezeLifeTicks);
    w_i32(scalars + 32, world->disabledMovementTicks);
    w_i32(scalars + 36, world->projectileDisabledMovementTicks);
    w_i32(scalars + 40, world->lastProjectileDisabledMovementDirection);
    w_i32(scalars + 44, ai_count);
    w_i32(scalars + 48, world->pendingCombatTargetReceipt);

    w_u32(outBuf + off, SEC_TAG_ORCH_SCALARS); off += 4;
    w_u32(outBuf + off, ORCH_SCALARS_PAYLOAD_SIZE); off += 4;
    memcpy(outBuf + off, scalars, ORCH_SCALARS_PAYLOAD_SIZE);
    off += ORCH_SCALARS_PAYLOAD_SIZE;

    /* 2. Dungeon fingerprint */
    w_u32(fp, world->dungeonFingerprint);
    w_u32(outBuf + off, SEC_TAG_DUNGEON_FP); off += 4;
    w_u32(outBuf + off, 4); off += 4;
    memcpy(outBuf + off, fp, 4); off += 4;

    /* 3. Party */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_PARTY,
                       party_size(), ad_party, &world->party)) return 0;

    /* 4. Timeline */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_TIMELINE,
                       timeline_size(), ad_timeline, &world->timeline)) return 0;

    /* 5. Combat result */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_COMBAT_RESULT,
                       combat_res_size(), ad_combat_res, &world->pendingCombat)) return 0;

    /* 6. Magic */
    w_u32(outBuf + off, SEC_TAG_CHAMPION_COMBAT); off += 4;
    w_u32(outBuf + off, (uint32_t)champion_combat_size()); off += 4;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        if (!F0742_COMBAT_ResultSerialize_Compat(
                &world->pendingChampionCombat[i], outBuf + off,
                combat_res_size())) return 0;
        off += combat_res_size();
        w_i32(outBuf + off, world->pendingChampionCombatTargetReceipt[i]);
        off += 4;
    }

    /* 7. Magic */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_MAGIC,
                       magic_size(), ad_magic, &world->magic)) return 0;

    /* 8. Dungeon mutations */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_DUNGEON_MUTATIONS,
                       mutations_size(), ad_mutations, &world->dungeonMutations)) return 0;

    /* 9. Creature AI list */
    w_u32(outBuf + off, SEC_TAG_CREATURE_AI); off += 4;
    w_u32(outBuf + off, (uint32_t)aiPayloadSize); off += 4;
    w_i32(outBuf + off, ai_count); off += 4;
    for (i = 0; i < ai_count; i++) {
        if (off + ai_size() > outBufSize) return 0;
        if (!F0805_CREATURE_AIStateSerialize_Compat(&world->creatureAI[i],
                                                    outBuf + off, ai_size())) return 0;
        off += ai_size();
    }

    /* 10. Projectile list */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_PROJECTILES,
                       proj_list_size(), ad_proj_list, &world->projectiles)) return 0;

    /* 11. Explosion list */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_EXPLOSIONS,
                       expl_list_size(), ad_expl_list, &world->explosions)) return 0;

    /* 12. Lifecycle */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_LIFECYCLE,
                       lifecycle_size(), ad_lifecycle, &world->lifecycle)) return 0;

    /* 13. Pending sensor effects */
    if (!write_section(outBuf, outBufSize, &off, SEC_TAG_SENSOR_PENDING,
                       sensor_size(), ad_sensor, &world->pendingSensorEffects)) return 0;

    /* 14. Save header — raw write of the 64-byte SaveGameHeader_Compat */
    if (off + 8 + save_hdr_size() > outBufSize) return 0;
    w_u32(outBuf + off, SEC_TAG_SAVE_HEADER); off += 4;
    w_u32(outBuf + off, (uint32_t)save_hdr_size()); off += 4;
    {
        const struct SaveGameHeader_Compat* h = &world->saveHeader;
        unsigned char* p = outBuf + off;
        memset(p, 0, save_hdr_size());
        memcpy(p + 0, h->magic, 8);
        w_u32(p + 8, h->formatVersion);
        w_u32(p + 12, h->endianSentinel);
        w_u32(p + 16, h->totalFileSize);
        w_u32(p + 20, h->sectionCount);
        w_u32(p + 24, h->bodyCRC32);
        memcpy(p + 28, h->reserved, 36);
    }
    off += save_hdr_size();

    /* An F0435-resumed tail-less PC34 save has authenticated C03/C04 bytes
     * that F0433 must retain exactly while the live event heap is unchanged.
     * A Firestaff quicksave is an intervening host format, so persist this
     * source receipt instead of reconstructing its union payloads. */
    if (off + 8 + ORCH_PC34_EXPORT_RECEIPT_PAYLOAD_SIZE > outBufSize) return 0;
    w_u32(outBuf + off, SEC_TAG_PC34_EXPORT_RECEIPT); off += 4;
    w_u32(outBuf + off, ORCH_PC34_EXPORT_RECEIPT_PAYLOAD_SIZE); off += 4;
    w_i32(outBuf + off, world->pc34ActiveGroupSourceCount); off += 4;
    w_i32(outBuf + off, world->pc34OriginalC3C4ReceiptValid); off += 4;
    w_u32(outBuf + off, world->pc34OriginalC3RawEventByteCount); off += 4;
    w_u32(outBuf + off, world->pc34OriginalC4RawHeapByteCount); off += 4;
    w_u32(outBuf + off, world->pc34OriginalC3RawEventFingerprint); off += 4;
    w_u32(outBuf + off, world->pc34OriginalC4RawHeapFingerprint); off += 4;
    w_u32(outBuf + off, world->pc34OriginalC3C4RuntimeEventCount); off += 4;
    w_u32(outBuf + off, world->pc34OriginalTimelineFingerprint); off += 4;
    w_i32(outBuf + off, world->pc34OriginalFirstUnusedEventIndex); off += 4;
    w_i32(outBuf + off, world->party.pc34PoisonEventCountReceiptValid); off += 4;
    memcpy(outBuf + off, world->party.pc34OriginalPoisonEventCounts,
           CHAMPION_MAX_PARTY);
    off += CHAMPION_MAX_PARTY;
    w_u32(outBuf + off, world->party.pc34PoisonEventCountRuntimeEventCount);
    off += 4;
    w_u32(outBuf + off, world->party.pc34PoisonEventCountTimelineFingerprint);
    off += 4;
    memcpy(outBuf + off, world->pc34OriginalC3RawEventBytes,
           GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP);
    off += GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP;
    memcpy(outBuf + off, world->pc34OriginalC4RawHeapBytes,
           GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP);
    off += GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP;

    if (outBytesWritten) *outBytesWritten = off;
    return 1;
}

int F0897_WORLD_Serialize_Compat(
    const struct GameWorld_Compat* world,
    unsigned char* outBuf, int outBufSize, int* outBytesWritten)
{
    return orch_world_serialize_with_timeline_authority_pc34(
        world, world, outBuf, outBufSize, outBytesWritten);
}

static int read_section_hdr(const unsigned char* buf, int bufSize, int* off,
                            uint32_t expectedTag, uint32_t* outSize)
{
    uint32_t tag, size;
    if (*off + 8 > bufSize) return 0;
    tag = r_u32(buf + *off);
    size = r_u32(buf + *off + 4);
    if (tag != expectedTag) return 0;
    if (*off + 8 + (int)size > bufSize) return 0;
    *off += 8;
    *outSize = size;
    return 1;
}

int F0898_WORLD_Deserialize_Compat(
    struct GameWorld_Compat* world,
    const unsigned char* buf,
    int bufSize,
    int* outBytesRead)
{
    int off = 0;
    uint32_t sz;
    int i, ai_count;
    const unsigned char* p;

    if (!world || !buf) return 0;

    /* Preserve pointer fields that aren't serialised. */
    struct DungeonDatState_Compat* keep_dungeon = world->dungeon;
    struct DungeonThings_Compat*   keep_things  = world->things;
    int keep_owns = world->ownsDungeon;

    /* 1. Scalars */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_ORCH_SCALARS, &sz)) return 0;
    if (sz != ORCH_SCALARS_PAYLOAD_SIZE) return 0;
    world->gameTick = r_u32(buf + off + 0);
    world->partyDead = r_i32(buf + off + 4);
    world->gameWon   = r_i32(buf + off + 8);
    world->partyMapIndex = r_i32(buf + off + 12);
    world->newPartyMapIndex = r_i32(buf + off + 16);
    world->masterRng.seed = r_u32(buf + off + 20);
    world->partyIsResting = r_i32(buf + off + 24);
    world->freezeLifeTicks = r_i32(buf + off + 28);
    world->disabledMovementTicks = r_i32(buf + off + 32);
    world->projectileDisabledMovementTicks = r_i32(buf + off + 36);
    world->lastProjectileDisabledMovementDirection = r_i32(buf + off + 40);
    ai_count = r_i32(buf + off + 44);
    world->pendingCombatTargetReceipt = r_i32(buf + off + 48);
    off += ORCH_SCALARS_PAYLOAD_SIZE;

    /* 2. Fingerprint */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_DUNGEON_FP, &sz)) return 0;
    if (sz != 4) return 0;
    world->dungeonFingerprint = r_u32(buf + off);
    off += 4;

    /* 3. Party */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_PARTY, &sz)) return 0;
    if ((int)sz != party_size() && (int)sz != PARTY_SERIALIZED_V1_SIZE)
        return 0;
    if (F0605_PARTY_Deserialize_Compat(&world->party, buf + off, sz) <= 0) return 0;
    off += sz;

    /* 4. Timeline */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_TIMELINE, &sz)) return 0;
    if ((int)sz != timeline_size()) return 0;
    if (!F0728_TIMELINE_QueueDeserialize_Compat(&world->timeline, buf + off, sz)) return 0;
    off += sz;

    /* 5. Combat result */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_COMBAT_RESULT, &sz)) return 0;
    if ((int)sz != combat_res_size()) return 0;
    if (!F0743_COMBAT_ResultDeserialize_Compat(&world->pendingCombat, buf + off, sz)) return 0;
    off += sz;

    /* 6. F0321 per-champion pending damage/wound staging. */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_CHAMPION_COMBAT, &sz)) return 0;
    if ((int)sz != champion_combat_size()) return 0;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        if (!F0743_COMBAT_ResultDeserialize_Compat(
                &world->pendingChampionCombat[i], buf + off,
                combat_res_size())) return 0;
        off += combat_res_size();
        world->pendingChampionCombatTargetReceipt[i] = r_i32(buf + off);
        off += 4;
    }

    /* 7. Magic */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_MAGIC, &sz)) return 0;
    if ((int)sz != magic_size()) return 0;
    if (!F0768b_MAGIC_MagicStateDeserialize_Compat(&world->magic, buf + off, sz)) return 0;
    off += sz;

    /* 7. Dungeon mutations */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_DUNGEON_MUTATIONS, &sz)) return 0;
    if ((int)sz != mutations_size()) return 0;
    if (F0782b_SAVEGAME_DeserializeDungeonDelta_Compat(
            &world->dungeonMutations, buf + off, sz) != SAVEGAME_OK) return 0;
    off += sz;

    /* 8. Creature AI list */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_CREATURE_AI, &sz)) return 0;
    {
        int count_read = r_i32(buf + off);
        if (count_read < 0 || count_read > GAMEWORLD_CREATURE_AI_CAPACITY) return 0;
        if ((int)sz != 4 + count_read * ai_size()) return 0;
        if (count_read != ai_count) return 0;
        off += 4;
        for (i = 0; i < count_read; i++) {
            if (!F0806_CREATURE_AIStateDeserialize_Compat(
                    &world->creatureAI[i], buf + off, ai_size())) return 0;
            off += ai_size();
        }
        /* Zero tail */
        for (i = count_read; i < GAMEWORLD_CREATURE_AI_CAPACITY; i++) {
            memset(&world->creatureAI[i], 0, sizeof(world->creatureAI[i]));
        }
        world->creatureAICount = count_read;
    }

    /* 9. Projectile list */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_PROJECTILES, &sz)) return 0;
    if ((int)sz != proj_list_size()) return 0;
    if (!F0829_PROJECTILE_ListDeserialize_Compat(&world->projectiles, buf + off, sz)) return 0;
    off += sz;

    /* 10. Explosion list */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_EXPLOSIONS, &sz)) return 0;
    if ((int)sz != expl_list_size()) return 0;
    if (!F0829_EXPLOSION_ListDeserialize_Compat(&world->explosions, buf + off, sz)) return 0;
    off += sz;

    /* 11. Lifecycle */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_LIFECYCLE, &sz)) return 0;
    if ((int)sz != lifecycle_size()) return 0;
    if (!F0858_LIFECYCLE_Deserialize_Compat(&world->lifecycle, buf + off, sz)) return 0;
    off += sz;

    /* 12. Sensor pending */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_SENSOR_PENDING, &sz)) return 0;
    if ((int)sz != sensor_size()) return 0;
    if (!F0714_SENSOR_ListDeserialize_Compat(&world->pendingSensorEffects, buf + off, sz)) return 0;
    off += sz;

    /* 13. Save header */
    if (!read_section_hdr(buf, bufSize, &off, SEC_TAG_SAVE_HEADER, &sz)) return 0;
    if ((int)sz != save_hdr_size()) return 0;
    p = buf + off;
    memcpy(world->saveHeader.magic, p + 0, 8);
    world->saveHeader.formatVersion  = r_u32(p + 8);
    world->saveHeader.endianSentinel = r_u32(p + 12);
    world->saveHeader.totalFileSize  = r_u32(p + 16);
    world->saveHeader.sectionCount   = r_u32(p + 20);
    world->saveHeader.bodyCRC32      = r_u32(p + 24);
    memcpy(world->saveHeader.reserved, p + 28, 36);
    off += sz;

    /* Older native quicksaves predate this optional source receipt. They
     * remain readable, but cannot claim PC34 C03/C04 byte preservation. */
    if (off < bufSize) {
        if (!read_section_hdr(buf, bufSize, &off,
                              SEC_TAG_PC34_EXPORT_RECEIPT, &sz) ||
            sz != ORCH_PC34_EXPORT_RECEIPT_PAYLOAD_SIZE) return 0;
        world->pc34ActiveGroupSourceCount = r_i32(buf + off); off += 4;
        world->pc34OriginalC3C4ReceiptValid = r_i32(buf + off); off += 4;
        world->pc34OriginalC3RawEventByteCount = r_u32(buf + off); off += 4;
        world->pc34OriginalC4RawHeapByteCount = r_u32(buf + off); off += 4;
        world->pc34OriginalC3RawEventFingerprint = r_u32(buf + off); off += 4;
        world->pc34OriginalC4RawHeapFingerprint = r_u32(buf + off); off += 4;
        world->pc34OriginalC3C4RuntimeEventCount = r_u32(buf + off); off += 4;
        world->pc34OriginalTimelineFingerprint = r_u32(buf + off); off += 4;
        world->pc34OriginalFirstUnusedEventIndex = r_i32(buf + off); off += 4;
        world->party.pc34PoisonEventCountReceiptValid = r_i32(buf + off);
        off += 4;
        memcpy(world->party.pc34OriginalPoisonEventCounts, buf + off,
               CHAMPION_MAX_PARTY);
        off += CHAMPION_MAX_PARTY;
        world->party.pc34PoisonEventCountRuntimeEventCount = r_u32(buf + off);
        off += 4;
        world->party.pc34PoisonEventCountTimelineFingerprint = r_u32(buf + off);
        off += 4;
        if (world->pc34ActiveGroupSourceCount < 0 ||
            world->pc34ActiveGroupSourceCount > GAMEWORLD_CREATURE_AI_CAPACITY ||
            world->pc34OriginalC3C4ReceiptValid < 0 ||
            world->pc34OriginalC3C4ReceiptValid > 1 ||
            world->pc34OriginalFirstUnusedEventIndex < 0 ||
            world->pc34OriginalFirstUnusedEventIndex >
                GAMEWORLD_PC34_ORIGINAL_EVENT_RECEIPT_CAPACITY ||
            world->party.pc34PoisonEventCountReceiptValid < 0 ||
            world->party.pc34PoisonEventCountReceiptValid > 1 ||
            world->pc34OriginalC3RawEventByteCount >
                GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP ||
            world->pc34OriginalC4RawHeapByteCount >
                GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP) return 0;
        memcpy(world->pc34OriginalC3RawEventBytes, buf + off,
               GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP);
        off += GAMEWORLD_PC34_ORIGINAL_C3_RECEIPT_BYTE_CAP;
        memcpy(world->pc34OriginalC4RawHeapBytes, buf + off,
               GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP);
        off += GAMEWORLD_PC34_ORIGINAL_C4_RECEIPT_BYTE_CAP;
    }

    /* Restore non-serialised pointer fields. */
    world->dungeon = keep_dungeon;
    world->things  = keep_things;
    world->ownsDungeon = keep_owns;

    if (world->things && world->things->loaded &&
        !orch_pc34_c25_snapshot_admissible(world)) {
        return 0;
    }

    /* The legacy wire has no in-flight native EVENT or dispatch fault. A
     * successfully adopted snapshot starts at a stable handler boundary. */
    memset(&world->pc34CurrentProjectileEvent, 0, sizeof(world->pc34CurrentProjectileEvent));
    memset(world->pc34QueuedProjectileImpacts, 0, sizeof(world->pc34QueuedProjectileImpacts));
    world->pc34NativeTimelineFault = 0;
    if (outBytesRead) *outBytesRead = off;
    return 1;
}

/* ================================================================
 *  Group D — World hash + determinism (F0891-F0893)
 * ================================================================ */

int F0891_ORCH_WorldHash_Compat(
    const struct GameWorld_Compat* world,
    uint32_t* outHash)
{
    int bufSize, written;
    unsigned char* buf;
    struct GameWorld_Compat* legacyHashWorld = NULL;
    const struct GameWorld_Compat* serializeWorld;
    uint32_t h;
    int timelineCapacity;
    int nativeTimeline;
    int eventIndex;
    if (!world || !outHash) return 0;
    nativeTimeline = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    /* F0239/F0261's current EVENT is a handler-local source state, not a
     * resumable input-phase boundary. Do not silently omit its authority
     * (or a terminal source fault) from a successful stable-world hash. */
    if (nativeTimeline && (!F0729a_TIMELINE_ValidateNativePC34_Compat(&world->timeline) ||
        world->pc34NativeTimelineFault ||
        world->pc34CurrentProjectileEvent.phase != DM1_CURRENT_PROJECTILE_EVENT_NONE)) return 0;
    if (nativeTimeline) for (int owner = 0; owner < PROJECTILE_LIST_CAPACITY; ++owner)
        if (world->pc34QueuedProjectileImpacts[owner].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    timelineCapacity = F0720c_TIMELINE_GetCapacity_Compat(&world->timeline);
    if (world->timeline.count < 0 || world->timeline.count > timelineCapacity ||
        timelineCapacity < 1 ||
        timelineCapacity > TIMELINE_QUEUE_STORAGE_CAPACITY) return 0;

    /* F0897's legacy timeline section is fixed at 256 events. Preserve the
     * exact historical hash for those worlds; for native or wider queues hash
     * the same legacy world sections with an empty timeline, then append a
     * canonical queue digest below. This is hash-only adaptation: the saved
     * world and its wire framing are never changed here. */
    serializeWorld = world;
    if (nativeTimeline || timelineCapacity != TIMELINE_QUEUE_CAPACITY) {
        legacyHashWorld = malloc(sizeof(*legacyHashWorld));
        if (!legacyHashWorld) return 0;
        *legacyHashWorld = *world;
        if (!F0720_TIMELINE_Init_Compat(
                &legacyHashWorld->timeline, world->timeline.nowTick)) {
            free(legacyHashWorld);
            return 0;
        }
        serializeWorld = legacyHashWorld;
    }
    bufSize = F0899_WORLD_SerializedSize_Compat(serializeWorld);
    if (bufSize <= 0) {
        free(legacyHashWorld);
        return 0;
    }
    buf = (unsigned char*)malloc((size_t)bufSize);
    if (!buf) {
        free(legacyHashWorld);
        return 0;
    }
    /* The hash-only empty legacy timeline is not the C15 owner authority.
     * Authenticate against the actual physical queue, retaining every real
     * explosion field in the serialized projection. Native save stays closed. */
    if (!orch_world_serialize_with_timeline_authority_pc34(
            serializeWorld, world, buf, bufSize, &written)) {
        free(buf);
        free(legacyHashWorld);
        return 0;
    }
    h = crc32_ieee(buf, (size_t)written);
    free(buf);
    if (nativeTimeline) {
        const struct DM1_EventQueue_V1* pool = &world->timeline.nativePool;
        /* F0236-F0238 history is functional state: C4 physical slot order
         * and the LIFO free chain can change the next dispatched/allocated
         * owner even with identical logical active events. Hash canonical
         * fields, never host padding or unused EVENT payload remnants. */
#define ORCH_HASH_NATIVE_WORD(value) do { \
        uint32_t word_ = (uint32_t)(value); \
        unsigned shift_; \
        for (shift_ = 0; shift_ < 32u; shift_ += 8u) \
            h = (h ^ ((word_ >> shift_) & 255u)) * 16777619u; \
    } while (0)
        ORCH_HASH_NATIVE_WORD(0x33514c54u); /* TLQ3 */
        ORCH_HASH_NATIVE_WORD(timelineCapacity);
        ORCH_HASH_NATIVE_WORD(pool->gameTick);
        ORCH_HASH_NATIVE_WORD(pool->eventCount);
        ORCH_HASH_NATIVE_WORD(pool->firstUnusedIndex);
        ORCH_HASH_NATIVE_WORD(pool->orderingPolicy);
        ORCH_HASH_NATIVE_WORD(pool->pc34FreeListValid);
        ORCH_HASH_NATIVE_WORD(pool->allocationHistoryPresent);
        for (eventIndex = 0; eventIndex < pool->eventCount; ++eventIndex)
            ORCH_HASH_NATIVE_WORD(pool->timeline[eventIndex]);
        for (eventIndex = 0; eventIndex < timelineCapacity; ++eventIndex) {
            const struct DM1_Event_V1* event = &pool->events[eventIndex];
            ORCH_HASH_NATIVE_WORD(event->type);
            ORCH_HASH_NATIVE_WORD(pool->pc34FreeNext[eventIndex]);
            if (event->type != DM1_EVENT_NONE) {
                unsigned char payload[TIMELINE_EVENT_SERIALIZED_SIZE];
                int byteIndex;
                ORCH_HASH_NATIVE_WORD(event->map_time);
                ORCH_HASH_NATIVE_WORD(event->priority);
                ORCH_HASH_NATIVE_WORD(event->b_mapX);
                ORCH_HASH_NATIVE_WORD(event->b_mapY);
                ORCH_HASH_NATIVE_WORD(event->c_cell);
                ORCH_HASH_NATIVE_WORD(event->c_effect);
                if (!F0725_TIMELINE_EventSerialize_Compat(
                        &world->timeline.events[eventIndex], payload,
                        (int)sizeof(payload))) {
                    free(legacyHashWorld);
                    return 0;
                }
                for (byteIndex = 0; byteIndex < (int)sizeof(payload); ++byteIndex)
                    h = (h ^ payload[byteIndex]) * 16777619u;
            }
        }
#undef ORCH_HASH_NATIVE_WORD
    } else if (timelineCapacity != TIMELINE_QUEUE_CAPACITY) {
        const uint32_t marker = 0x32514c54u; /* "TLQ2", little-endian */
        const uint32_t fields[] = {
            marker, (uint32_t)timelineCapacity,
            (uint32_t)world->timeline.count
        };
        size_t fieldIndex;
        for (fieldIndex = 0;
             fieldIndex < sizeof(fields) / sizeof(fields[0]); ++fieldIndex) {
            unsigned shift;
            for (shift = 0; shift < 32u; shift += 8u)
                h = (h ^ ((fields[fieldIndex] >> shift) & 255u)) * 16777619u;
        }
        for (eventIndex = 0; eventIndex < world->timeline.count; ++eventIndex) {
            unsigned char eventBytes[TIMELINE_EVENT_SERIALIZED_SIZE];
            int byteIndex;
            if (!F0725_TIMELINE_EventSerialize_Compat(
                    &world->timeline.events[eventIndex], eventBytes,
                    (int)sizeof(eventBytes))) {
                free(legacyHashWorld);
                return 0;
            }
            for (byteIndex = 0; byteIndex < (int)sizeof(eventBytes); ++byteIndex)
                h = (h ^ eventBytes[byteIndex]) * 16777619u;
        }
    }
    free(legacyHashWorld);
    /* Native profiles are edition configuration, not a new save section.
     * Include canonical scalar values in GS hashes without changing any
     * existing default-world hash or hashing C struct padding. */
    if (world->iigsCreatureProfileBound) {
        int i;
        h = (h ^ 0x47533237U) * 16777619U;
        for (i = 0; i < 27; ++i) {
            const DM1_V1_IigsCreatureInfo* r = world->iigsCreatureInfo + i;
            const uint32_t values[] = {
                r->creature_aspect_index, r->attack_sound_ordinal,
                r->attributes, r->graphic_info, r->movement_ticks,
                r->attack_ticks, r->defense, r->base_health, r->attack,
                r->poison_attack, r->dexterity, r->a_unreferenced,
                r->ranges, r->properties, r->resistances, r->animation_ticks,
                r->wound_probabilities, r->attack_type, r->b_unreferenced
            };
            size_t j;
            for (j = 0; j < sizeof(values)/sizeof(values[0]); ++j) {
                unsigned shift;
                for (shift = 0; shift < 32U; shift += 8U)
                    h = (h ^ ((values[j] >> shift) & 255U)) * 16777619U;
            }
        }
    }
    *outHash = h;
    return 1;
}

int F0892_ORCH_VerifyDeterminism_Compat(
    const struct GameWorld_Compat* initialWorld,
    const struct TickInput_Compat* inputs,
    int tickCount)
{
    struct GameWorld_Compat a, b;
    uint32_t hashA = 0, hashB = 0;
    int ok;
    int i;
    int rca, rcb;
    struct TickResult_Compat resultA, resultB;

    if (!initialWorld || !inputs || tickCount < 0) return 0;

    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    if (!F0880b_WORLD_Clone_Compat(initialWorld, &a)) return 0;
    if (!F0880b_WORLD_Clone_Compat(initialWorld, &b)) {
        F0883_WORLD_Free_Compat(&a);
        return 0;
    }

    ok = 1;
    for (i = 0; i < tickCount; i++) {
        rca = F0884_ORCH_AdvanceOneTick_Compat(&a, &inputs[i], &resultA);
        rcb = F0884_ORCH_AdvanceOneTick_Compat(&b, &inputs[i], &resultB);
        if (rca != rcb) { ok = 0; break; }
        if (resultA.worldHashPost != resultB.worldHashPost) { ok = 0; break; }
        if (rca != ORCH_OK) break; /* party dead or won — short-circuit */
    }

    if (ok) {
        if (!F0891_ORCH_WorldHash_Compat(&a, &hashA)) ok = 0;
        if (!F0891_ORCH_WorldHash_Compat(&b, &hashB)) ok = 0;
        if (hashA != hashB) ok = 0;
    }

    F0883_WORLD_Free_Compat(&a);
    F0883_WORLD_Free_Compat(&b);
    return ok;
}

int F0893_ORCH_VerifyResumeEquivalence_Compat(
    const struct GameWorld_Compat* initialWorld,
    const struct TickInput_Compat* inputs,
    int tickCount,
    int resumeAtTick)
{
    struct GameWorld_Compat straight, part, resumed;
    uint32_t hashA = 0, hashC = 0;
    int ok = 1, rc;
    int size, written;
    unsigned char* blob = NULL;

    if (!initialWorld || !inputs || tickCount < 0) return 0;
    if (resumeAtTick < 0 || resumeAtTick > tickCount) return 0;

    memset(&straight, 0, sizeof(straight));
    memset(&part,     0, sizeof(part));
    memset(&resumed,  0, sizeof(resumed));

    if (!F0880b_WORLD_Clone_Compat(initialWorld, &straight)) return 0;
    if (!F0880b_WORLD_Clone_Compat(initialWorld, &part)) {
        F0883_WORLD_Free_Compat(&straight); return 0;
    }

    /* Run straight through. */
    rc = F0885_ORCH_RunNTicks_Compat(&straight, inputs, tickCount, NULL, &hashA);
    if (rc < 0) { ok = 0; goto cleanup; }

    /* Run first K ticks on part, then serialise + deserialise + continue. */
    rc = F0885_ORCH_RunNTicks_Compat(&part, inputs, resumeAtTick, NULL, NULL);
    if (rc < 0) { ok = 0; goto cleanup; }

    size = F0899_WORLD_SerializedSize_Compat(&part);
    if (size <= 0) { ok = 0; goto cleanup; }
    blob = (unsigned char*)malloc((size_t)size);
    if (!blob) { ok = 0; goto cleanup; }
    if (!F0897_WORLD_Serialize_Compat(&part, blob, size, &written)) { ok = 0; goto cleanup; }

    /* Deserialise into a fresh world — reuse the same dungeon pointer. */
    memset(&resumed, 0, sizeof(resumed));
    resumed.dungeon = part.dungeon;
    resumed.things = part.things;
    resumed.ownsDungeon = 0; /* never own when transplanted */
    if (!F0898_WORLD_Deserialize_Compat(&resumed, blob, size, NULL)) { ok = 0; goto cleanup; }

    rc = F0885_ORCH_RunNTicks_Compat(&resumed, inputs + resumeAtTick,
                                     tickCount - resumeAtTick, NULL, &hashC);
    if (rc < 0) { ok = 0; goto cleanup; }

    if (hashA != hashC) ok = 0;

cleanup:
    if (blob) free(blob);
    F0883_WORLD_Free_Compat(&straight);
    F0883_WORLD_Free_Compat(&part);
    /* resumed shares dungeon pointers; ownsDungeon=0 so free is safe */
    F0883_WORLD_Free_Compat(&resumed);
    return ok;
}

/* ================================================================
 *  Group A — Construct / Destruct / Clone
 * ================================================================ */

struct GameWorld_Compat* F0880_WORLD_AllocDefault_Compat(void) {
    struct GameWorld_Compat* w = (struct GameWorld_Compat*)calloc(1, sizeof(*w));
    return w;
}

static void init_save_header(struct GameWorld_Compat* w) {
    memset(&w->saveHeader, 0, sizeof(w->saveHeader));
    w->saveHeader.magic[0] = 'R'; w->saveHeader.magic[1] = 'D';
    w->saveHeader.magic[2] = 'M'; w->saveHeader.magic[3] = 'C';
    w->saveHeader.magic[4] = 'S'; w->saveHeader.magic[5] = 'B';
    w->saveHeader.magic[6] = '2'; w->saveHeader.magic[7] = '0';
    w->saveHeader.formatVersion = 1;
    w->saveHeader.endianSentinel = SAVEGAME_ENDIAN_SENTINEL;
    w->saveHeader.sectionCount = SAVEGAME_SECTION_COUNT;
}

static int world_init_default_with_seed_policy_compat(
    struct GameWorld_Compat* world, uint32_t seed, int preserveZeroSeed)
{
    int i;
    if (!world) return 0;
    /* Preserve any dungeon pointers the caller set up before init. */
    {
        struct DungeonDatState_Compat* keep_dungeon = world->dungeon;
        struct DungeonThings_Compat* keep_things = world->things;
        int keep_owns = world->ownsDungeon;
        uint32_t keep_fp = world->dungeonFingerprint;
        memset(world, 0, sizeof(*world));
        world->dungeon = keep_dungeon;
        world->things = keep_things;
        world->ownsDungeon = keep_owns;
        world->dungeonFingerprint = keep_fp;
    }

    world->gameTick = 0;
    world->partyDead = 0;
    world->gameWon = 0;
    /* GROUP.C:15 static-storage initialization. F0881 and native zero-seed
     * construction share this boot phase; same-process save adoption needs
     * a separate explicit receipt carry, not another constructor reset. */
    world->pc34F0209CurrentGroupThing = 0;
    world->pc34F0209CurrentGroupPhase = DM1_G0380_PHASE_BOOT_ZERO;
    world->partyMapIndex = 0;
    world->newPartyMapIndex = -1;
    world->partyIsResting = 0;
    world->freezeLifeTicks = 0;
    world->disabledMovementTicks = 0;
    world->projectileDisabledMovementTicks = 0;
    world->lastProjectileDisabledMovementDirection = 0;
    world->pendingCombatTargetReceipt = 0;

    F0720_TIMELINE_Init_Compat(&world->timeline, 0);
    F0730_COMBAT_RngInit_Compat(
        &world->masterRng,
        preserveZeroSeed ? seed : (seed ? seed : 1u));
    memset(&world->pc34F0165DiscardState, 0,
           sizeof(world->pc34F0165DiscardState));
    memset(&world->party, 0, sizeof(world->party));
    for (i = 0; i < CHAMPION_MAX_PARTY; i++)
        F0600_CHAMPION_InitEmpty_Compat(&world->party.champions[i]);
    world->party.activeChampionIndex = -1;

    memset(&world->pendingCombat, 0, sizeof(world->pendingCombat));
    memset(world->pendingChampionCombat, 0, sizeof(world->pendingChampionCombat));
    memset(world->pendingChampionCombatTargetReceipt, 0,
           sizeof(world->pendingChampionCombatTargetReceipt));
    memset(&world->magic, 0, sizeof(world->magic));
    memset(&world->dungeonMutations, 0, sizeof(world->dungeonMutations));
    memset(&world->pendingSensorEffects, 0, sizeof(world->pendingSensorEffects));
    memset(&world->projectiles, 0, sizeof(world->projectiles));
    memset(&world->explosions, 0, sizeof(world->explosions));
    if (!F0196_DM1_GROUP_InitializeActiveGroups_Compat(world)) return 0;
    memset(&world->lifecycle, 0, sizeof(world->lifecycle));
    F0859_LIFECYCLE_Init_Compat(&world->lifecycle, &world->party);

    init_save_header(world);
    return 1;
}

int F0881_WORLD_InitDefault_Compat(struct GameWorld_Compat* world, uint32_t seed) {
    return world_init_default_with_seed_policy_compat(world, seed, 0);
}

int F0882_WORLD_InitFromDungeonDatWithResult_Compat(
    const char* dungeonPath,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result)
{
    struct DungeonDatState_Compat* dungeon = NULL;
    struct DungeonThings_Compat* things = NULL;
    struct TickResult_Compat stagedResult;
    int direction = 0, py = 0, px = 0;

    if (!dungeonPath || !outWorld) return 0;

    dungeon = (struct DungeonDatState_Compat*)calloc(1, sizeof(*dungeon));
    things = (struct DungeonThings_Compat*)calloc(1, sizeof(*things));
    if (!dungeon || !things) goto fail;

    if (!F0500_DUNGEON_LoadDatHeader_Compat(dungeonPath, dungeon)) goto fail;
    { const char* lp = dungeon->decompressedPath[0] ? dungeon->decompressedPath : dungeonPath; if (!F0502_DUNGEON_LoadTileData_Compat(lp, dungeon)) goto fail;
    if (!F0504_DUNGEON_LoadThingData_Compat(lp, dungeon, things)) goto fail; }

    /* DUN-05 (audit, v2.7.x): surface BUG0_08 overfill divergence
     * by emitting a one-shot warning if the dungeon has more
     * thing-bearing squares than the SFT buffer can hold. Defensive
     * behaviour is preserved; the warning makes the divergence
     * observable. Ref: ReDMCSB DUNGEON.C:F0163_DUNGEON_LinkThingToList. */
    (void)F0502b_DUNGEON_CheckBug0_08SftOverfill_Compat(dungeon, things);

    if (result) memset(&stagedResult, 0, sizeof(stagedResult));

    /* Set up the world to own these. */
    memset(outWorld, 0, sizeof(*outWorld));
    outWorld->dungeon = dungeon;
    outWorld->things = things;
    outWorld->ownsDungeon = 1;
    outWorld->dungeonFingerprint = dungeon_file_fingerprint(dungeonPath);
    if (!F0881_WORLD_InitDefault_Compat(outWorld, seed)) goto fail;

    /* Initial party location from dungeon header. */
    F0501_DUNGEON_DecodePartyLocation_Compat(
        dungeon->header.initialPartyLocation, &direction, &py, &px);
    outWorld->party.mapIndex = 0;
    outWorld->party.mapX = px;
    outWorld->party.mapY = py;
    (void)F0284_CHAMPION_SetPartyDirection_Compat(&outWorld->party, direction);
    outWorld->partyMapIndex = 0;

    /* ReDMCSB STARTUP2.C:1183 calls NEWMAP.C F0003 after the initial party
     * location is decoded. F0003 invokes GROUP.C F0195; return its staged
     * F0183/F0179 sounds so M11 can publish them after binding the source
     * sound bank. The bounded-buffer adapters share this F0003/F0195 route. */
    if (F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
            outWorld, result ? &stagedResult : NULL) < 0) goto fail;

    if (result) orch_append_tick_result_emissions_compat(result, &stagedResult);

    return 1;

fail:
    if (dungeon) {
        F0502_DUNGEON_FreeTileData_Compat(dungeon);
        F0500_DUNGEON_FreeDatHeader_Compat(dungeon);
        free(dungeon);
    }
    if (things) {
        F0504_DUNGEON_FreeThingData_Compat(things);
        free(things);
    }
    return 0;
}

int F0882_WORLD_InitFromDungeonDat_Compat(
    const char* dungeonPath,
    uint32_t seed,
    struct GameWorld_Compat* outWorld)
{
    return F0882_WORLD_InitFromDungeonDatWithResult_Compat(
        dungeonPath, seed, outWorld, NULL);
}

static int orch_bind_iigs_creature_profile(struct GameWorld_Compat* world,
    const DM1_V1_IigsCreatureInfo* rows)
{
    int i;
    /* ReDMCSB DUNGEON.C:439-498 GS G0243, DEFS.H:1573-1594.
     * Copy every native field; only host AI implementation policy remains
     * from the existing kernel's per-type implementation tier/aggression. */
    for (i = 0; i < 27; ++i) {
        const DM1_V1_IigsCreatureInfo* r = rows + i;
        const struct CreatureBehaviorProfile_Compat* base = CREATURE_GetProfile_Compat(i);
        struct CreatureBehaviorProfile_Compat* p = world->iigsCreatureProfiles + i;
        if (!base || r->creature_aspect_index >= 27) return 0;
        world->iigsCreatureInfo[i] = *r;
        *p = *base;
        p->creatureType = i;
        p->sightRange = r->ranges & 15;
        p->smellRange = (r->ranges >> 8) & 15;
        p->movementTicks = r->movement_ticks;
        p->attackTicks = r->attack_ticks;
        p->baseAttack = r->attack;
        p->baseDefense = r->defense;
        p->baseHealth = r->base_health;
        p->dexterity = r->dexterity;
        p->poisonAttack = r->poison_attack;
        p->attackType = r->attack_type;
        p->woundProbabilities = r->wound_probabilities;
        p->attributes = r->attributes;
        p->properties = r->properties;
    }
    world->iigsCreatureProfileBound = 1;
    /* CHAMPION.C F0304 MEDIA029 uses RANDOM(3); F0306:1095 identifies
     * MPW IIGS as second-operand-first. F0307's Megamax bug is Atari-only. */
    world->levelUpAntimagicModulus = 3;
    world->skillAccumulatorPolicy = DM1_SKILL_ACCUMULATOR_SIGNED_EARLY;
    world->pc34F0306FirstOperandFirst = 0;
    world->pc34PreserveMegamaxF0307Bug = 0;
    return 1;
}

static int world_init_from_dungeon_dat_buffer_compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld,
    int originalBodyFormat,
    const DM1_V1_IigsCreatureInfo* nativeRows,
    struct TickResult_Compat* result)
{
    struct DungeonDatState_Compat* dungeon = NULL;
    struct DungeonThings_Compat* things = NULL;
    struct TickResult_Compat stagedResult;
    int direction = 0, py = 0, px = 0;
    int dungeon_loaded = 0;

    if (!dungeonBytes || dungeonByteCount <= 0 || !outWorld) return 0;
    if (result) memset(&stagedResult, 0, sizeof(stagedResult));
    dungeon = (struct DungeonDatState_Compat*)calloc(1, sizeof(*dungeon));
    things = (struct DungeonThings_Compat*)calloc(1, sizeof(*things));
    if (!dungeon || !things) goto fail;
    if (originalBodyFormat == 1) {
        dungeon_loaded = F0504J_DUNGEON_LoadTailBufferFmTownsJp_Compat(
            dungeonBytes, dungeonByteCount, dungeon, things);
    } else if (originalBodyFormat == 2) {
        dungeon_loaded = F0504M_DUNGEON_LoadPcMultilangBodyBuffer_Compat(
            dungeonBytes, dungeonByteCount, dungeon, things);
    } else if (originalBodyFormat == 3) {
        dungeon_loaded = F0504_DUNGEON_LoadAuthenticatedBodyBuffer_Compat(
            dungeonBytes, dungeonByteCount, dungeon, things);
    } else {
        dungeon_loaded = F0504_DUNGEON_LoadTailBuffer_Compat(
            dungeonBytes, dungeonByteCount, dungeon, things);
    }
    if (!dungeon_loaded) goto fail;
    (void)F0502b_DUNGEON_CheckBug0_08SftOverfill_Compat(dungeon, things);
    memset(outWorld, 0, sizeof(*outWorld));
    outWorld->dungeon = dungeon;
    outWorld->things = things;
    outWorld->ownsDungeon = 1;
    outWorld->dungeonFingerprint = dungeon_file_fingerprint(
        "dm1-fmtowns-dungeon-buffer");
    if (!(nativeRows
              ? world_init_default_with_seed_policy_compat(outWorld, seed, 1)
              : F0881_WORLD_InitDefault_Compat(outWorld, seed))) goto fail;
    if (nativeRows && !orch_bind_iigs_creature_profile(outWorld, nativeRows)) goto fail;
    F0501_DUNGEON_DecodePartyLocation_Compat(
        dungeon->header.initialPartyLocation, &direction, &py, &px);
    outWorld->party.mapIndex = 0;
    outWorld->party.mapX = px;
    outWorld->party.mapY = py;
    (void)F0284_CHAMPION_SetPartyDirection_Compat(&outWorld->party, direction);
    outWorld->partyMapIndex = 0;
    if (F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
            outWorld, result ? &stagedResult : NULL) < 0) goto fail;
    if (result) orch_append_tick_result_emissions_compat(result, &stagedResult);
    return 1;

fail:
    if (dungeon) {
        F0502_DUNGEON_FreeTileData_Compat(dungeon);
        F0500_DUNGEON_FreeDatHeader_Compat(dungeon);
        free(dungeon);
    }
    if (things) {
        F0504_DUNGEON_FreeThingData_Compat(things);
        free(things);
    }
    if (nativeRows && outWorld) memset(outWorld, 0, sizeof(*outWorld));
    return 0;
}

int F0882G_WORLD_InitFromIigsDungeonDatBuffer_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    const DM1_V1_IigsCreatureInfo* rows, size_t rowCount,
    struct GameWorld_Compat* outWorld)
{
    if (!rows || rowCount != 27U) return 0;
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 0, rows, NULL);
}

int F0882G_WORLD_InitFromIigsDungeonDatBufferWithResult_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    const DM1_V1_IigsCreatureInfo* rows, size_t rowCount,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result)
{
    if (!rows || rowCount != 27U) return 0;
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 0, rows, result);
}

int F0882_WORLD_InitFromDungeonDatBuffer_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 0, NULL, NULL);
}

int F0882_WORLD_InitFromAuthenticatedRuntimeDungeonBodyBuffer_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 3, NULL, NULL);
}

int F0882_WORLD_InitFromDungeonDatBufferWithResult_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 0, NULL, result);
}

int F0882M_WORLD_InitFromPcMultilangBodyBuffer_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 2, NULL, NULL);
}

int F0882M_WORLD_InitFromPcMultilangBodyBufferWithResult_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 2, NULL, result);
}

int F0882J_WORLD_InitFromDungeonDatBufferFmTownsJp_Compat(
    const unsigned char* dungeonBytes,
    int dungeonByteCount,
    uint32_t seed,
    struct GameWorld_Compat* outWorld)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 1, NULL, NULL);
}

int F0882J_WORLD_InitFromDungeonDatBufferFmTownsJpWithResult_Compat(
    const unsigned char* dungeonBytes, int dungeonByteCount, uint32_t seed,
    struct GameWorld_Compat* outWorld,
    struct TickResult_Compat* result)
{
    return world_init_from_dungeon_dat_buffer_compat(
        dungeonBytes, dungeonByteCount, seed, outWorld, 1, NULL, result);
}

void F0883_WORLD_Free_Compat(struct GameWorld_Compat* world) {
    if (!world) return;
    if (world->ownsDungeon) {
        if (world->things) {
            F0504_DUNGEON_FreeThingData_Compat(world->things);
            free(world->things);
        }
        if (world->dungeon) {
            F0502_DUNGEON_FreeTileData_Compat(world->dungeon);
            F0500_DUNGEON_FreeDatHeader_Compat(world->dungeon);
            free(world->dungeon);
        }
    }
    world->dungeon = NULL;
    world->things = NULL;
    world->ownsDungeon = 0;
    world->iigsCreatureProfileBound = 0;
    memset(world->iigsCreatureInfo, 0, sizeof(world->iigsCreatureInfo));
    memset(world->iigsCreatureProfiles, 0, sizeof(world->iigsCreatureProfiles));
}

int F0880b_WORLD_Clone_Compat(
    const struct GameWorld_Compat* src,
    struct GameWorld_Compat* dst)
{
    if (!src || !dst) return 0;
    /* Structural copy: pointer fields share ownership with src (dst
     * must set ownsDungeon=0 so we don't double-free). */
    memcpy(dst, src, sizeof(*src));
    dst->ownsDungeon = 0;
    return 1;
}

/* ================================================================
 *  Group B — Tick Orchestrator
 * ================================================================ */

/* Translate a player command to a movement action (0..5) and/or
 * party-direction change. Returns movement-action or -1 if not a
 * movement command. */

/* ReDMCSB DUNGEON.C G0243 Attributes word (field 2, PC 3.4 / MEDIA385). */
static const unsigned short s_dm1_i34_creature_attributes[27] = {
    0x0482, 0x0480, 0x4510, 0x04B4, 0x0701, 0x0581, 0x070C,
    0x0300, 0x5864, 0x0282, 0x1480, 0x18C6, 0x1280, 0x14A2,
    0x05B8, 0x0381, 0x0680, 0x04A0, 0x0280, 0x4060, 0x10DE,
    0x0082, 0x1480, 0x78AA, 0x068A, 0x78AA, 0x78AA
};

/* ReDMCSB DUNGEON.C G0243 GraphicInfo word (field 3, PC 3.4 / MEDIA385).
 * Used by F0179 for creature aspect update timing (maxHorizontal/maxVertical
 * from bits 12-15) and by DUNVIEW.C for flip/side/back/attack bitmap selection. */
static const unsigned short s_dm1_i34_creature_graphicInfo[27] = {
    0x623D, 0xA625, 0x6198, 0xB225, 0xA3B8, 0x539D, 0x0020,
    0x0220, 0x5225, 0x71B8, 0x11B8, 0x0225, 0x6038, 0xB23D,
    0x1638, 0x523D, 0xA038, 0xF23D, 0xA3BD, 0xE23D, 0x0225,
    0xA3BD, 0x53BD, 0x0038, 0x97BD, 0x0000, 0x0000
};

/* ReDMCSB DUNGEON.C G0243 CreatureAspectIndex (field 0, PC 3.4 / MEDIA385). */
static const unsigned char s_dm1_i34_creature_aspect_index[27] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
    14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26
};

/* ReDMCSB DUNGEON.C G0243 AttackSoundOrdinal (field 1, PC 3.4 / MEDIA385). */
static const unsigned char s_dm1_i34_creature_attack_sound[27] = {
    4, 14, 6, 0, 18, 17, 3, 7, 2, 10, 13, 0, 11, 9,
    16, 5, 10, 15, 12, 0, 8, 3, 16, 0, 1, 0, 0
};

/* ReDMCSB DUNGEON.C G0243_as_Graphic559_CreatureInfo (PC 3.4 rows).
 * The Phase-16 profile owns combat values; F0209 additionally needs these
 * packed range/animation words when it schedules C29-C41 events. */
static const unsigned short s_dm1_i34_creature_ranges[27] = {
    0x1153, 0x3132, 0x1376, 0x320A, 0x1554, 0x1232, 0x1111,
    0x1463, 0x1423, 0x1023, 0x1224, 0x1312, 0x1013, 0x1343,
    0x4335, 0x1AA1, 0x1343, 0x1432, 0x1005, 0x3258, 0x1381,
    0x1592, 0x4344, 0x6369, 0x3645, 0x6369, 0x6369
};

/* ReDMCSB DUNGEON.C G0243 AnimationTicks word (field 15, PC 3.4 I34E). */
static const unsigned short s_dm1_i34_creature_animation_ticks[27] = {
    0x0254, 0x0384, 0x0222, 0x0113, 0x0143, 0x0265, 0x02F2,
    0x01F4, 0x0116, 0x04F3, 0x0483, 0x0114, 0x0132, 0x0112,
    0x0664, 0x0253, 0x0332, 0x0112, 0x0143, 0x0117, 0x0345,
    0x0224, 0x0124, 0x0564, 0x0445, 0x0564, 0x0564
};

/* ReDMCSB DUNGEON.C G0243 Properties word (field 13, PC 3.4 I34E).
 * Encodes M062_FIRE_RESISTANCE (bits 15-12), M060_LEVEL (bits 3-0),
 * and other packed creature properties. */
static const unsigned short s_dm1_i34_creature_properties[27] = {
    0x29AB, 0x33A9, 0x710A, 0x96AA, 0x58FF, 0x4338, 0x10F1,
    0x25C4, 0x4684, 0x3BFF, 0x5497, 0x55A5, 0x6596, 0x5745,
    0xD952, 0x15AB, 0x2148, 0x19FD, 0x7AFF, 0xAC97, 0x7699,
    0x696A, 0xBDF9, 0xFFA7, 0xBFBC, 0xFFBC, 0xFFF0
};

/* ReDMCSB DUNGEON.C G0243 Resistances word (field 14, PC 3.4 I34E).
 * Encodes poison resistance (bits 7-4) and other resistance flags. */
static const unsigned short s_dm1_i34_creature_resistances[27] = {
    0x0876, 0x0E42, 0x0235, 0x0B3C, 0x0A34, 0x0583, 0x0764,
    0x06E3, 0x0FC8, 0x0FF7, 0x0F15, 0x0FF9, 0x0F63, 0x0638,
    0x035B, 0x0B93, 0x0321, 0x0004, 0x0FFA, 0x0F56, 0x0EA7,
    0x0859, 0x0A5D, 0x0FBF, 0x06CD, 0x0FBF, 0x0FBF
};

int F0890d_ORCH_GetCreatureInfoPc34Compat(
    int creatureType,
    struct DM1CreatureInfo_Compat* out)
{
    const struct CreatureBehaviorProfile_Compat* profile;

    if (!out || creatureType < 0 || creatureType >= CREATURE_TYPE_COUNT) return 0;
    profile = CREATURE_GetProfile_Compat(creatureType);
    if (!profile) return 0;
    memset(out, 0, sizeof(*out));
    out->creatureAspectIndex = s_dm1_i34_creature_aspect_index[creatureType];
    out->attackSoundOrdinal = s_dm1_i34_creature_attack_sound[creatureType];
    out->attributes = s_dm1_i34_creature_attributes[creatureType];
    out->graphicInfo = s_dm1_i34_creature_graphicInfo[creatureType];
    out->movementTicks = profile->movementTicks;
    out->attackTicks = profile->attackTicks;
    out->attack = profile->baseAttack;
    out->defense = profile->baseDefense;
    out->baseHealth = profile->baseHealth;
    out->poisonAttack = profile->poisonAttack;
    out->dexterity = profile->dexterity;
    out->ranges = s_dm1_i34_creature_ranges[creatureType];
    out->properties = s_dm1_i34_creature_properties[creatureType];
    out->resistances = s_dm1_i34_creature_resistances[creatureType];
    out->animationTicks = s_dm1_i34_creature_animation_ticks[creatureType];
    out->woundProbabilities = profile->woundProbabilities;
    out->attackType = profile->attackType;
    return 1;
}

const struct CreatureBehaviorProfile_Compat*
F0890e_ORCH_GetCreatureProfileForWorld_Compat(
    const struct GameWorld_Compat* world, int creatureType)
{
    if (creatureType < 0 || creatureType >= 27) return NULL;
    if (world && world->iigsCreatureProfileBound)
        return world->iigsCreatureProfiles + creatureType;
    return CREATURE_GetProfile_Compat(creatureType);
}

int F0890d_ORCH_GetCreatureInfoForWorld_Compat(
    const struct GameWorld_Compat* world, int creatureType,
    struct DM1CreatureInfo_Compat* out)
{
    const DM1_V1_IigsCreatureInfo* r;
    if (!out || creatureType < 0 || creatureType >= 27) return 0;
    if (!world || !world->iigsCreatureProfileBound)
        return F0890d_ORCH_GetCreatureInfoPc34Compat(creatureType, out);
    r = world->iigsCreatureInfo + creatureType;
    memset(out, 0, sizeof(*out));
    out->creatureAspectIndex = r->creature_aspect_index;
    out->attackSoundOrdinal = r->attack_sound_ordinal;
    out->attributes = r->attributes;
    out->graphicInfo = r->graphic_info;
    out->movementTicks = r->movement_ticks;
    out->attackTicks = r->attack_ticks;
    out->defense = r->defense;
    out->baseHealth = r->base_health;
    out->attack = r->attack;
    out->poisonAttack = r->poison_attack;
    out->dexterity = r->dexterity;
    out->ranges = r->ranges;
    out->properties = r->properties;
    out->resistances = r->resistances;
    out->animationTicks = r->animation_ticks;
    out->woundProbabilities = r->wound_probabilities;
    out->attackType = r->attack_type;
    return 1;
}

static unsigned short orch_next_thing_compat(
    const struct DungeonThings_Compat* things,
    unsigned short thing)
{
    int type;
    int index;
    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) return THING_NONE;
    type = THING_GET_TYPE(thing);
    index = THING_GET_INDEX(thing);
    if (index < 0) return THING_NONE;
    switch (type) {
    case THING_TYPE_DOOR:
        return (index < things->doorCount) ? things->doors[index].next : THING_NONE;
    case THING_TYPE_TELEPORTER:
        return (index < things->teleporterCount) ? things->teleporters[index].next : THING_NONE;
    case THING_TYPE_TEXTSTRING:
        return (index < things->textStringCount) ? things->textStrings[index].next : THING_NONE;
    case THING_TYPE_SENSOR:
        return (index < things->sensorCount) ? things->sensors[index].next : THING_NONE;
    case THING_TYPE_GROUP:
        return (index < things->groupCount) ? things->groups[index].next : THING_NONE;
    case THING_TYPE_WEAPON:
        return (index < things->weaponCount) ? things->weapons[index].next : THING_NONE;
    case THING_TYPE_ARMOUR:
        return (index < things->armourCount) ? things->armours[index].next : THING_NONE;
    case THING_TYPE_SCROLL:
        return (index < things->scrollCount) ? things->scrolls[index].next : THING_NONE;
    case THING_TYPE_POTION:
        return (index < things->potionCount) ? things->potions[index].next : THING_NONE;
    case THING_TYPE_CONTAINER:
        return (index < things->containerCount) ? things->containers[index].next : THING_NONE;
    case THING_TYPE_JUNK:
        return (index < things->junkCount) ? things->junks[index].next : THING_NONE;
    case THING_TYPE_PROJECTILE:
        return (index < things->projectileCount) ? things->projectiles[index].next : THING_NONE;
    case THING_TYPE_EXPLOSION:
        return (index < things->explosionCount) ? things->explosions[index].next : THING_NONE;
    default:
        return THING_NONE;
    }
}

static void orch_set_thing_next_compat(
    struct DungeonThings_Compat* things,
    unsigned short thing,
    unsigned short next)
{
    int type;
    int index;
    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) return;
    type = THING_GET_TYPE(thing);
    index = THING_GET_INDEX(thing);
    if (index < 0) return;
    switch (type) {
    case THING_TYPE_DOOR:
        if (things->doors && index < things->doorCount) things->doors[index].next = next;
        break;
    case THING_TYPE_TELEPORTER:
        if (things->teleporters && index < things->teleporterCount) things->teleporters[index].next = next;
        break;
    case THING_TYPE_TEXTSTRING:
        if (things->textStrings && index < things->textStringCount) things->textStrings[index].next = next;
        break;
    case THING_TYPE_SENSOR:
        if (things->sensors && index < things->sensorCount) things->sensors[index].next = next;
        break;
    case THING_TYPE_GROUP:
        if (things->groups && index < things->groupCount) things->groups[index].next = next;
        break;
    case THING_TYPE_WEAPON:
        if (things->weapons && index < things->weaponCount) things->weapons[index].next = next;
        break;
    case THING_TYPE_ARMOUR:
        if (things->armours && index < things->armourCount) things->armours[index].next = next;
        break;
    case THING_TYPE_SCROLL:
        if (things->scrolls && index < things->scrollCount) things->scrolls[index].next = next;
        break;
    case THING_TYPE_POTION:
        if (things->potions && index < things->potionCount) things->potions[index].next = next;
        break;
    case THING_TYPE_CONTAINER:
        if (things->containers && index < things->containerCount) things->containers[index].next = next;
        break;
    case THING_TYPE_JUNK:
        if (things->junks && index < things->junkCount) things->junks[index].next = next;
        break;
    case THING_TYPE_PROJECTILE:
        if (things->projectiles && index < things->projectileCount) things->projectiles[index].next = next;
        break;
    case THING_TYPE_EXPLOSION:
        if (things->explosions && index < things->explosionCount) things->explosions[index].next = next;
        break;
    default:
        break;
    }
}

static void orch_write_raw_next_compat(
    struct DungeonThings_Compat* things,
    unsigned short thing)
{
    int type;
    int index;
    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) return;
    type = THING_GET_TYPE(thing);
    index = THING_GET_INDEX(thing);
    if (type < 0 || type >= 16 || index < 0 ||
        index >= things->thingCounts[type] || !things->rawThingData[type] ||
        s_orch_thing_data_byte_count[type] < 2) {
        return;
    }
    w_u16(things->rawThingData[type] +
          (index * s_orch_thing_data_byte_count[type]),
          orch_next_thing_compat(things, thing));
}

static void orch_write_raw_group_compat(
    struct DungeonThings_Compat* things,
    int groupIndex)
{
    struct DungeonGroup_Compat* group;
    unsigned char* raw;
    uint16_t bitfield;
    if (!things || !things->groups || groupIndex < 0 ||
        groupIndex >= things->groupCount ||
        groupIndex >= things->thingCounts[THING_TYPE_GROUP] ||
        !things->rawThingData[THING_TYPE_GROUP]) {
        return;
    }
    group = &things->groups[groupIndex];
    raw = things->rawThingData[THING_TYPE_GROUP] + (groupIndex * 16);
    bitfield = (uint16_t)(raw[14] | ((uint16_t)raw[15] << 8));
    bitfield = (uint16_t)((bitfield & 0xf890u) |
                          ((uint16_t)(group->behavior & 0x0Fu)) |
                          ((uint16_t)(group->count & 0x03u) << 5) |
                          ((uint16_t)(group->direction & 0x03u) << 8) |
                          ((uint16_t)(group->doNotDiscard & 0x01u) << 10));
    w_u16(raw + 0, group->next);
    w_u16(raw + 2, group->slot);
    raw[4] = group->creatureType;
    raw[5] = group->cells;
    w_u16(raw + 6, group->health[0]);
    w_u16(raw + 8, group->health[1]);
    w_u16(raw + 10, group->health[2]);
    w_u16(raw + 12, group->health[3]);
    w_u16(raw + 14, bitfield);
}

static void orch_write_raw_weapon_compat(
    struct DungeonThings_Compat* things,
    int weaponIndex)
{
    struct DungeonWeapon_Compat* weapon;
    unsigned char* raw;
    uint16_t bitfield;
    if (!things || !things->weapons || weaponIndex < 0 ||
        weaponIndex >= things->weaponCount ||
        weaponIndex >= things->thingCounts[THING_TYPE_WEAPON] ||
        !things->rawThingData[THING_TYPE_WEAPON]) {
        return;
    }
    weapon = &things->weapons[weaponIndex];
    raw = things->rawThingData[THING_TYPE_WEAPON] + (weaponIndex * 4);
    bitfield = (uint16_t)(((uint16_t)(weapon->type & 0x7Fu)) |
                          ((uint16_t)(weapon->doNotDiscard & 0x01u) << 7) |
                          ((uint16_t)(weapon->cursed & 0x01u) << 8) |
                          ((uint16_t)(weapon->poisoned & 0x01u) << 9) |
                          ((uint16_t)(weapon->chargeCount & 0x0Fu) << 10) |
                          ((uint16_t)(weapon->broken & 0x01u) << 14) |
                          ((uint16_t)(weapon->lit & 0x01u) << 15));
    w_u16(raw + 0, weapon->next);
    w_u16(raw + 2, bitfield);
}

static int orch_decrease_torches_light_power_f0338_compat(
    struct GameWorld_Compat* world)
{
    int championIndex;
    unsigned short handThings[DM1_V1_F0338_HAND_COUNT_PC34];
    DM1_V1_TorchDrainReceiptF0338Pc34 receipt;
    if (!world || !world->things) return 0;
    for (championIndex = 0;
         championIndex < DM1_V1_F0338_HAND_COUNT_PC34;
         ++championIndex) handThings[championIndex] = THING_NONE;
    for (championIndex = 0;
         championIndex < world->party.championCount &&
             championIndex < CHAMPION_MAX_PARTY;
         championIndex++) {
        struct ChampionState_Compat* champion =
            &world->party.champions[championIndex];
        handThings[championIndex * 2] =
            champion->inventory[CHAMPION_SLOT_ACTION_HAND];
        handThings[championIndex * 2 + 1] =
            champion->inventory[CHAMPION_SLOT_HAND_LEFT];
    }
    memset(&receipt, 0, sizeof(receipt));
    if (!dm1_v1_torch_drain_f0338_pc34(
            world->things, handThings, world->party.championCount, &receipt) ||
        !receipt.valid) return 0;
    return receipt.changedCount;
}

int F0890b_ORCH_ComputeDungeonViewLight_Compat(
    const struct GameWorld_Compat* world,
    struct DungeonViewLight_Compat* outLight)
{
    int i, j;
    int multiplier = 6;
    int totalLight = 0;
    unsigned short handThings[DM1_V1_F0337_HAND_COUNT_PC34];
    DM1_V1_DungeonLightReceiptF0337Pc34 receipt;
    if (!outLight) return 0;
    memset(outLight, 0, sizeof(*outLight));
    outLight->paletteIndex = 5;
    if (!world) return 0;

    if (world->dungeon &&
        world->party.mapIndex >= 0 &&
        world->party.mapIndex < (int)world->dungeon->header.mapCount &&
        world->dungeon->maps[world->party.mapIndex].difficulty == 0) {
        /* ReDMCSB: PANEL.C F0337 lines 367-372 forces maps with
         * Difficulty == 0 to the brightest dungeon-view palette. */
        outLight->paletteIndex = 0;
        outLight->refreshPaletteRequested = 1;
        outLight->forcedBrightMap = 1;
        return 1;
    }

    /* ReDMCSB: PANEL.C F0337 lines 373-386 inspects two hand slots for
     * all four champion records, even when fewer party members are live.
     * The owner admits raw C05 identities before this calculation consumes
     * a power value; no palette/render fallback is allowed on drift. */
    for (i = 0; i < CHAMPION_MAX_PARTY; i++) {
        const struct ChampionState_Compat* champion =
            &world->party.champions[i];
        if (champion->present) {
            handThings[i * 2] = champion->inventory[CHAMPION_SLOT_ACTION_HAND];
            handThings[i * 2 + 1] = champion->inventory[CHAMPION_SLOT_HAND_LEFT];
        } else {
            handThings[i * 2] = THING_NONE;
            handThings[i * 2 + 1] = THING_NONE;
        }
    }
    memset(&receipt, 0, sizeof(receipt));
    if (!dm1_v1_dungeon_light_admit_f0337_pc34(
            world->things, handThings, &receipt) || !receipt.valid) return 0;
    for (i = 0; i < DM1_V1_F0337_HAND_COUNT_PC34; ++i) {
        outLight->torchLightPower[i] = receipt.torchLightPower[i];
        if (receipt.torchLightPower[i] > 0) outLight->litTorchCount++;
    }

    /* ReDMCSB: PANEL.C F0337 lines 388-404 selection-sorts only the
     * first four entries; the fifth summed torch may be any lower slot. */
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 8; j++) {
            if (outLight->torchLightPower[j] > outLight->torchLightPower[i]) {
                int tmp = outLight->torchLightPower[j];
                outLight->torchLightPower[j] = outLight->torchLightPower[i];
                outLight->torchLightPower[i] = tmp;
            }
        }
    }

    for (i = 0; i < 5; i++) {
        int power = outLight->torchLightPower[i];
        if (power > 0) {
            totalLight += (s_orch_light_power_to_amount_pc34[power] << multiplier) >> 6;
            if (multiplier > 0) multiplier--;
        }
    }
    totalLight += world->magic.magicalLightAmount;
    outLight->totalLightAmount = totalLight;

    if (totalLight > 0) {
        int paletteIndex = 0;
        while (paletteIndex < 5 &&
               s_orch_palette_index_to_light_amount_pc34[paletteIndex] > totalLight) {
            paletteIndex++;
        }
        outLight->paletteIndex = paletteIndex;
    } else {
        outLight->paletteIndex = 5;
    }
    outLight->refreshPaletteRequested = 1;
    return 1;
}

static void orch_write_raw_armour_compat(
    struct DungeonThings_Compat* things,
    int armourIndex)
{
    struct DungeonArmour_Compat* armour;
    unsigned char* raw;
    uint16_t bitfield;
    if (!things || !things->armours || armourIndex < 0 ||
        armourIndex >= things->armourCount ||
        armourIndex >= things->thingCounts[THING_TYPE_ARMOUR] ||
        !things->rawThingData[THING_TYPE_ARMOUR]) {
        return;
    }
    armour = &things->armours[armourIndex];
    raw = things->rawThingData[THING_TYPE_ARMOUR] + (armourIndex * 4);
    bitfield = (uint16_t)(((uint16_t)(armour->type & 0x7Fu)) |
                          ((uint16_t)(armour->doNotDiscard & 0x01u) << 7) |
                          ((uint16_t)(armour->cursed & 0x01u) << 8) |
                          ((uint16_t)(armour->chargeCount & 0x0Fu) << 9) |
                          ((uint16_t)(armour->broken & 0x01u) << 13));
    w_u16(raw + 0, armour->next);
    w_u16(raw + 2, bitfield);
}

static void orch_write_raw_junk_compat(
    struct DungeonThings_Compat* things,
    int junkIndex)
{
    struct DungeonJunk_Compat* junk;
    unsigned char* raw;
    uint16_t bitfield;
    if (!things || !things->junks || junkIndex < 0 ||
        junkIndex >= things->junkCount ||
        junkIndex >= things->thingCounts[THING_TYPE_JUNK] ||
        !things->rawThingData[THING_TYPE_JUNK]) {
        return;
    }
    junk = &things->junks[junkIndex];
    raw = things->rawThingData[THING_TYPE_JUNK] + (junkIndex * 4);
    bitfield = (uint16_t)(((uint16_t)(junk->type & 0x7Fu)) |
                          ((uint16_t)(junk->doNotDiscard & 0x01u) << 7) |
                          ((uint16_t)(junk->cursed & 0x01u) << 8) |
                          ((uint16_t)(junk->chargeCount & 0x03u) << 14));
    w_u16(raw + 0, junk->next);
    w_u16(raw + 2, bitfield);
}

static int orch_cmd_cast_spell_empty_flask_slot_compat(
    const struct TickInput_Compat* input)
{
    if (!input ||
        (input->reserved2 & CMD_CAST_SPELL_RESERVED2_HAS_EMPTY_FLASK) == 0u) {
        return -1;
    }
    return (int)((input->reserved2 &
                  CMD_CAST_SPELL_RESERVED2_EMPTY_FLASK_SLOT_MASK) >>
                 CMD_CAST_SPELL_RESERVED2_EMPTY_FLASK_SLOT_SHIFT);
}

static int orch_cmd_cast_spell_has_magic_map_compat(
    const struct TickInput_Compat* input)
{
    return input &&
        (input->reserved2 & CMD_CAST_SPELL_RESERVED2_HAS_MAGIC_MAP) != 0u;
}

static int orch_cmd_cast_spell_xp_compat(
    const struct TickInput_Compat* input,
    const struct SpellDefinition_Compat* spell,
    int powerOrdinal,
    struct RngState_Compat* rng)
{
    if (input &&
        (input->reserved2 & CMD_CAST_SPELL_RESERVED2_HAS_SPELL_XP) != 0u) {
        return (int)((input->reserved2 &
                      CMD_CAST_SPELL_RESERVED2_SPELL_XP_MASK) >>
                     CMD_CAST_SPELL_RESERVED2_SPELL_XP_SHIFT);
    }
    if (!spell) {
        return powerOrdinal > 0 ? powerOrdinal : 1;
    }
    /* ReDMCSB: MENU.C F0412 line 1826 draws RANDOM(8) before
     * computing L1273_ui_Experience. Direct M10 callers without the
     * M11 prevalidation handoff draw it here. */
    return (int)dm1_spell_experience(
        powerOrdinal,
        spell->baseRequiredSkillLevel,
        F0732_COMBAT_RngRandom_Compat(rng, 8));
}

static int orch_cmd_cast_spell_build_dm1_stats_f0412_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    DM1_ChampionSpellStats* outStats)
{
    const struct ChampionState_Compat* champion;
    int i;
    if (!world || !outStats) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    if (!champion->present) return 0;

    memset(outStats, 0, sizeof(*outStats));
    outStats->currentMana = (int16_t)champion->mana.current;
    outStats->maximumMana = (int16_t)champion->mana.maximum;
    outStats->currentHealth = (int16_t)champion->hp.current;
    outStats->wisdom = (uint8_t)(champion->attributes[CHAMPION_ATTR_WISDOM] > 255
                                     ? 255
                                     : champion->attributes[CHAMPION_ATTR_WISDOM]);
    for (i = 0; i < 20; ++i) {
        int level = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
            world, championIndex, i);
        if (level < 0) level = 0;
        if (level > 255) level = 255;
        outStats->skillLevels[i] = (uint8_t)level;
    }
    return 1;
}

static int orch_cmd_cast_spell_mutate_empty_flask_f0411_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int slotIndex,
    int potionType,
    int potionPower)
{
    struct ChampionState_Compat* champion;
    struct DungeonPotion_Compat* potion;
    unsigned short thing;
    int potionIndex;

    if (!world || !world->things || !world->things->potions) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    if (slotIndex < 0 || slotIndex >= CHAMPION_SLOT_COUNT) return 0;
    champion = &world->party.champions[championIndex];
    if (!champion->present) return 0;

    thing = champion->inventory[slotIndex];
    if (thing == THING_NONE || THING_GET_TYPE(thing) != THING_TYPE_POTION) {
        return 0;
    }
    potionIndex = (int)THING_GET_INDEX(thing);
    if (potionIndex < 0 || potionIndex >= world->things->potionCount) {
        return 0;
    }
    potion = &world->things->potions[potionIndex];
    if ((int)potion->type != ORCH_POTION_EMPTY_FLASK_PC34) {
        return 0;
    }

    /* ReDMCSB MENU.C F0411/F0412 lines 1721-1749 and 1845-1855:
     * potion spells mutate the empty-flask POTION object in hand. */
    potion->type = (unsigned char)(potionType & 0x7F);
    potion->power = (unsigned char)(potionPower & 0xFF);
    if (world->things->rawThingData[THING_TYPE_POTION] &&
        potionIndex < world->things->thingCounts[THING_TYPE_POTION]) {
        unsigned char* raw =
            world->things->rawThingData[THING_TYPE_POTION] + (potionIndex * 4);
        raw[2] = potion->power;
        raw[3] = (unsigned char)((potion->type & 0x7Fu) |
                                 (potion->doNotDiscard ? 0x80u : 0u));
    }
    return 1;
}

static int orch_link_thing_to_party_square_compat(
    struct GameWorld_Compat* world,
    unsigned short thing)
{
    int sftIndex;
    unsigned short current;
    int safety = 0;
    if (!world || !world->dungeon || !world->things ||
        !world->things->squareFirstThings) {
        return 0;
    }
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, world->party.mapIndex, world->party.mapX,
        world->party.mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    current = world->things->squareFirstThings[sftIndex];
    if (current == THING_NONE || current == THING_ENDOFLIST) {
        world->things->squareFirstThings[sftIndex] = thing;
        orch_set_thing_next_compat(world->things, thing, THING_ENDOFLIST);
        orch_write_raw_next_compat(world->things, thing);
        return 1;
    }
    while (current != THING_NONE && current != THING_ENDOFLIST && safety++ < 64) {
        unsigned short next = orch_next_thing_compat(world->things, current);
        if (next == THING_NONE || next == THING_ENDOFLIST) {
            orch_set_thing_next_compat(world->things, current, thing);
            orch_set_thing_next_compat(world->things, thing, THING_ENDOFLIST);
            orch_write_raw_next_compat(world->things, current);
            orch_write_raw_next_compat(world->things, thing);
            return 1;
        }
        current = next;
    }
    return 0;
}

static int orch_cmd_cast_spell_materialize_zokathra_f0412_compat(
    struct GameWorld_Compat* world,
    int championIndex)
{
    struct ChampionState_Compat* champion;
    struct DungeonJunk_Compat* junk;
    unsigned short thing;
    int junkIndex;
    int slotIndex = -1;

    if (!world || !world->things || !world->things->junks) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    if (!champion->present) return 0;
    /* ReDMCSB DUNGEON.C F0166:2077-2137 accepts only raw Next==FFFF,
     * reserves the final three junk records for bones, clears/decode-resets
     * the selected record, and calls F0165 when that ordinary pool is full.
     * Reuse the shared source allocator so nested ownership chains and cell
     * aliases cannot make a live record look free. */
    thing = F0516_DUNGEON_GetUnusedThing_Compat(
        world->things, THING_TYPE_JUNK, orch_f0165_discard_for_f0166, world);
    if (thing == THING_NONE) return 0;

    junkIndex = (int)THING_GET_INDEX(thing);
    if (junkIndex < 0 || junkIndex >= world->things->junkCount) return 0;
    junk = &world->things->junks[junkIndex];

    /* ReDMCSB MENU.C F0412 lines 1994-2025: Zokathra allocates an
     * unused JUNK thing, sets Type=C51_JUNK_ZOKATHRA, then tries ready
     * hand, action hand, and finally moves the object to the party square. */
    junk->next = THING_ENDOFLIST;
    junk->type = ORCH_JUNK_ZOKATHRA_PC34;
    junk->doNotDiscard = 0;
    junk->cursed = 0;
    junk->chargeCount = 0;
    orch_write_raw_junk_compat(world->things, junkIndex);

    if (champion->inventory[CHAMPION_SLOT_HAND_LEFT] == THING_NONE) {
        slotIndex = CHAMPION_SLOT_HAND_LEFT;
    } else if (champion->inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE) {
        slotIndex = CHAMPION_SLOT_ACTION_HAND;
    }

    if (slotIndex >= 0) {
        champion->inventory[slotIndex] = thing;
        return 1;
    }

    return orch_link_thing_to_party_square_compat(world, thing);
}

static int orch_normalize_status_timeout_aux0_pc34_compat(int aux0)
{
    switch (aux0) {
        case TIMELINE_AUX_THIEVES_EYE:
            return LIFECYCLE_STATUS_THIEVES_EYE;
        case TIMELINE_AUX_INVISIBILITY:
            return LIFECYCLE_STATUS_INVISIBILITY;
        case TIMELINE_AUX_PARTY_SHIELD:
            return LIFECYCLE_STATUS_PARTY_SHIELD;
        case TIMELINE_AUX_FIRESHIELD:
            return LIFECYCLE_STATUS_FIRE_SHIELD;
        case TIMELINE_AUX_FOOTPRINTS:
            return LIFECYCLE_STATUS_FOOTPRINTS;
        case TIMELINE_AUX_SPELL_SHIELD:
            return LIFECYCLE_STATUS_SPELL_SHIELD;
        default:
            return aux0;
    }
}

static int orch_spell_tick_has_typed_status_receipt_pc34_compat(
    const struct TimelineEvent_Compat* ev)
{
    if (!ev) return 0;

    /* ReDMCSB TIMELINE.C F0261:1953-1999 owns C71/C73/C74/C77/C78/C79
     * directly.  The richer F0412/F0763 tags are Firestaff's typed
     * compatibility receipts for exactly those source events.  Do not let
     * arbitrary legacy C05 payloads become status effects. */
    switch (ev->aux0) {
    case TIMELINE_AUX_THIEVES_EYE:
    case TIMELINE_AUX_INVISIBILITY:
    case TIMELINE_AUX_PARTY_SHIELD:
    case TIMELINE_AUX_FIRESHIELD:
    case TIMELINE_AUX_FOOTPRINTS:
    case TIMELINE_AUX_SPELL_SHIELD:
        return 1;
    case DM1_EVENT_INVISIBILITY:
    case DM1_EVENT_THIEVES_EYE:
    case DM1_EVENT_FOOTPRINTS:
        return ev->aux2 == ev->aux0 && ev->aux1 == 0 && ev->aux4 == 0;
    case DM1_EVENT_PARTY_SHIELD:
    case DM1_EVENT_SPELLSHIELD:
    case DM1_EVENT_FIRESHIELD:
        return ev->aux2 == ev->aux0 && ev->aux1 > 0 && ev->aux4 == 0;
    default:
        return 0;
    }
}

static int orch_status_timeout_defense_pc34_compat(
    const struct TimelineEvent_Compat* ev,
    int normalizedStatus)
{
    if (!ev) return 0;
    if (normalizedStatus == LIFECYCLE_STATUS_SPELL_SHIELD &&
        ev->aux0 == TIMELINE_AUX_SPELL_SHIELD) {
        return ev->aux2;
    }
    if (normalizedStatus == LIFECYCLE_STATUS_FIRE_SHIELD &&
        ev->aux0 == TIMELINE_AUX_FIRESHIELD) {
        return ev->aux3;
    }
    if (normalizedStatus == LIFECYCLE_STATUS_PARTY_SHIELD &&
        ev->aux0 == TIMELINE_AUX_PARTY_SHIELD) {
        return ev->aux4;
    }
    return ev->aux1;
}

static void orch_mirror_other_spell_lifecycle_status_pc34_compat(
    struct GameWorld_Compat* world,
    const struct SpellEffect_Compat* effect)
{
    int delta;
    if (!world || !effect) return;
    if (effect->spellKind != C3_SPELL_KIND_OTHER_COMPAT) return;

    /* ReDMCSB MENU.C F0412 updates the single G0407_s_Party status state.
     * Firestaff keeps a MagicState copy for spell/combat bookkeeping and a
     * Lifecycle copy for status rendering/expiry, so the F0412 start edge
     * must seed both mirrors before the matching C71/C73/C74/C78/C79 timeout
     * subtracts or decrements them. */
    if (effect->magicStateDelta[2] > 0) {
        world->lifecycle.status.partyShieldDefense =
            (int16_t)(world->lifecycle.status.partyShieldDefense +
                      effect->magicStateDelta[2]);
    }
    if (effect->magicStateDelta[1] > 0) {
        world->lifecycle.status.partyFireShieldDefense =
            (int16_t)(world->lifecycle.status.partyFireShieldDefense +
                      effect->magicStateDelta[1]);
    }
    if (effect->magicStateDelta[0] > 0) {
        world->lifecycle.status.partySpellShieldDefense =
            (int16_t)(world->lifecycle.status.partySpellShieldDefense +
                      effect->magicStateDelta[0]);
    }

    delta = effect->magicStateDelta[5];
    if (delta <= 0) return;
    switch (effect->spellType) {
        case C2_SPELL_TYPE_OTHER_THIEVES_EYE_COMPAT:
            world->lifecycle.status.thievesEyeCount =
                (uint16_t)(world->lifecycle.status.thievesEyeCount + delta);
            break;
        case C3_SPELL_TYPE_OTHER_INVISIBILITY_COMPAT:
            world->lifecycle.status.invisibilityCount =
                (uint16_t)(world->lifecycle.status.invisibilityCount + delta);
            break;
        case C6_SPELL_TYPE_OTHER_FOOTPRINTS_COMPAT:
            world->lifecycle.status.footprintsCount =
                (uint16_t)(world->lifecycle.status.footprintsCount + delta);
            break;
        default:
            break;
    }
}

int F0888_ORCH_GetChampionF0303SkillLevel_Compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    int skillIndex)
{
    const struct ChampionState_Compat* champion;
    const struct ChampionLifecycleState_Compat* lifecycleChampion;
    DM1_ChampionSkillState skillState;
    DM1_SkillLevelQuery query;
    int partyIsResting;
    int i;

    if (!world) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    if (skillIndex < 0 || skillIndex >= DM1_TOTAL_SKILL_COUNT) return 0;

    champion = &world->party.champions[championIndex];
    if (!champion->present) return 0;

    lifecycleChampion = &world->lifecycle.champions[championIndex];
    memset(&skillState, 0, sizeof(skillState));
    for (i = 0; i < DM1_TOTAL_SKILL_COUNT && i < LIFECYCLE_SKILL_COUNT; ++i) {
        skillState.skills[i].experience = lifecycleChampion->skills20[i].experience;
        skillState.skills[i].temporaryExperience =
            lifecycleChampion->skills20[i].temporaryExperience;
    }

    partyIsResting = world->partyIsResting || world->lifecycle.rest.isResting;
    if (!dm1_skill_build_query_from_champion_inventory(
            champion, world->things, partyIsResting, &query)) {
        return F0848_LIFECYCLE_ComputeSkillLevelWithPolicy_Compat(
            lifecycleChampion, skillIndex, 0, world->skillAccumulatorPolicy);
    }

    /* ReDMCSB: COMMAND/MENU spell/action execution queries live levels via
     * CHAMPION.C F0303, which includes temporary XP, resting and equipped
     * action-hand/neck object modifiers. */
    return dm1_skill_get_level_policy(&skillState, skillIndex, 0, &query,
        world->skillAccumulatorPolicy);
}

int F0888_ORCH_GetChampionF0312SkillBonus_Compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    int weaponClass)
{
    int swingLevel;
    int throwLevel;
    int shootLevel;
    if (!world) return 0;
    /* ReDMCSB CHAMPION.C F0312 lines 1285-1296 asks F0303 for the
     * weapon-class-specific Swing/Throw/Shoot levels before adding
     * skillLevel << 1 to strength.  Keep the class rule in the DM1 combat
     * helper and make the orchestrator own the live F0303 lookup. */
    swingLevel = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        world, championIndex, DM1_SKILL_IDX_SWING);
    throwLevel = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        world, championIndex, DM1_SKILL_IDX_THROW);
    shootLevel = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        world, championIndex, DM1_SKILL_IDX_SHOOT);
    return dm1_champion_f0312_skill_level_bonus_pc34(
        weaponClass, swingLevel, throwLevel, shootLevel);
}

int F0888_ORCH_GetChampionActionHandWeaponClass_Compat(
    const struct GameWorld_Compat* world,
    int championIndex)
{
    DM1_WeaponInfo info;
    if (F0888_ORCH_GetChampionActionHandWeaponInfo_Compat(
            world, championIndex, &info) <= 0) {
        return -1;
    }
    return info.weaponClass;
}

int F0888_ORCH_GetChampionActionHandWeaponInfo_Compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    DM1_WeaponInfo* outInfo)
{
    const struct ChampionState_Compat* champion;
    unsigned short thing;
    unsigned short cursor;
    int index;
    int matches = 0;
    int safety = 0;

    if (outInfo) {
        memset(outInfo, 0, sizeof(*outInfo));
        outInfo->weaponClass = -1;
    }
    if (!outInfo || !world || !world->things) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    if (!champion->present) return 0;

    thing = champion->inventory[CHAMPION_SLOT_ACTION_HAND];
    if (thing == THING_NONE || thing == THING_ENDOFLIST) return 0;
    if (THING_GET_TYPE(thing) != THING_TYPE_WEAPON) return 0;
    index = (int)THING_GET_INDEX(thing);
    if (index < 0 || index >= world->things->weaponCount || !world->things->weapons) {
        return 0;
    }

    /* ReDMCSB: CHAMPION.C F0312 line 1282 asks F0158_DUNGEON_GetWeaponInfo
     * for the live action-hand WEAPON.Type, then consumes WEAPON_INFO fields. */
    return dm1_weapon_info_pc34(world->things->weapons[index].type, outInfo) > 0;
}

int F0888_ORCH_GetCreatureSnapshot_Compat(
    const struct GameWorld_Compat* world,
    int groupIndex,
    int creatureIndex,
    int doubledMapDifficulty,
    struct CombatantCreatureSnapshot_Compat* outSnapshot)
{
    const struct DungeonGroup_Compat* group;
    const struct CreatureBehaviorProfile_Compat* profile;
    DM1_MeleeF0231CreatureSnapshotInputPc34 in;
    DM1_MeleeF0231CreatureSnapshotPlanPc34 plan;

    if (outSnapshot) {
        memset(outSnapshot, 0, sizeof(*outSnapshot));
        outSnapshot->creatureType = -1;
        outSnapshot->creatureIndex = -1;
    }
    if (!outSnapshot || !world || !world->things || !world->things->groups) return 0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    if (creatureIndex < 0 || creatureIndex > 3) return 0;

    group = &world->things->groups[groupIndex];
    if (creatureIndex > (int)group->count) return 0;
    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, group->creatureType);
    if (!profile) return 0;

    memset(&in, 0, sizeof(in));
    in.groupIndex = groupIndex;
    in.groupCount = group->count;
    in.groupCreatureType = group->creatureType;
    in.creatureIndex = creatureIndex;
    in.creatureHealth = group->health[creatureIndex];
    in.profileAttack = profile->baseAttack;
    in.profileDefense = profile->baseDefense;
    in.profileDexterity = profile->dexterity;
    in.profileBaseHealth = profile->baseHealth;
    in.profilePoisonAttack = profile->poisonAttack;
    in.profileAttackType = profile->attackType;
    in.profileAttributes = profile->attributes;
    in.profileWoundProbabilities = profile->woundProbabilities;
    in.profileProperties = profile->properties;
    in.doubledMapDifficulty = doubledMapDifficulty;
    if (world->magic.event71CountInvisibility > 0 &&
        !(profile->attributes & DM1_ATTR_SEE_INVISIBLE)) {
        in.creatureDifficulty = 16;
    } else if (profile->attributes & DM1_ATTR_NIGHT_VISION) {
        in.creatureDifficulty = 0;
    } else {
        struct DungeonViewLight_Compat light;
        if (!F0890b_ORCH_ComputeDungeonViewLight_Compat(world, &light)) {
            return 0;
        }
        in.creatureDifficulty = light.paletteIndex << 1;
    }
    in.candidateInvulnerableEnabled =
        world->candidateAttackInvulnerableEnabled;
    in.candidateInvulnerableGroupIndex =
        world->candidateAttackInvulnerableGroupIndex;
    in.candidateInvulnerableCreatureIndex =
        world->candidateAttackInvulnerableCreatureIndex;
    if (!dm1_v1_melee_creature_snapshot_plan_f0231_pc34(&in, &plan) ||
        !plan.valid) {
        return 0;
    }
    *outSnapshot = plan.snapshot;
    return 1;
}

static int orch_f0312_stamina_adjusted_value_compat(
    const struct GameWorld_Compat* world,
    const struct ChampionState_Compat* champion,
    int value)
{
    int currentStamina;
    int halfMaximumStamina;

    if (!champion) return value;
    currentStamina = (int)champion->stamina.current;
    halfMaximumStamina = (int)champion->stamina.maximum >> 1;
    return F0306_CHAMPION_GetStaminaAdjustedValueForSource_Compat(
        currentStamina, halfMaximumStamina, value,
        world && world->pc34F0306FirstOperandFirst != 0);
}

static int orch_dm1_armour_defense_f0143_compat(
                                                 const struct GameWorld_Compat* world,
                                                 unsigned short armourThing,
                                                 int useSharpDefense,
                                                 int* outDefense,
                                                 int* outIsShield,
                                                 int* outWeight)
{
    DM1_ArmourInfoPc34 info;
    int defense;
    if (!outDefense) return 0;
    *outDefense = 0;
    if (outIsShield) *outIsShield = 0;
    if (outWeight) *outWeight = 0;
    if (!world || !world->things ||
        !dm1_v1_dungeon_get_armour_info_pc34(world->things, armourThing,
                                             &info)) {
        return 0;
    }
    defense = info.defense;
    if (useSharpDefense) {
        /* ReDMCSB DUNGEON.C F0143 lines 1240-1244:
         * F0030_MAIN_GetScaledProduct(Defense, 3, sharp + 4). */
        defense = (defense * ((info.attributes & 0x07) + 4)) >> 3;
    }
    *outDefense = defense;
    if (outIsShield) *outIsShield = (info.attributes & 0x80) ? 1 : 0;
    if (outWeight) *outWeight = info.weight;
    return 1;
}

static int orch_defender_inventory_slot_for_wound_index_compat(int woundIndex)
{
    switch (woundIndex) {
    case 0: return CHAMPION_SLOT_HAND_LEFT;    /* COMBAT_WOUND_READY_HAND */
    case 1: return CHAMPION_SLOT_HEAD;         /* COMBAT_WOUND_HEAD */
    case 2: return CHAMPION_SLOT_TORSO;        /* COMBAT_WOUND_TORSO */
    case 3: return CHAMPION_SLOT_ACTION_HAND;  /* COMBAT_WOUND_ACTION_HAND */
    case 4: return CHAMPION_SLOT_LEGS;         /* COMBAT_WOUND_LEGS */
    case 5: return CHAMPION_SLOT_FEET;         /* COMBAT_WOUND_FEET */
    default: return -1;
    }
}

static int orch_defender_armour_defense_for_thing_compat(
    const struct GameWorld_Compat* world,
    unsigned short thing,
    int useSharpDefense,
    int* outDefense,
    int* outIsShield,
    int* outWeight)
{
    int thingIndex;

    if (outDefense) *outDefense = 0;
    if (outIsShield) *outIsShield = 0;
    if (outWeight) *outWeight = 0;
    if (!world || !world->things || !world->things->armours ||
        !outDefense) {
        return 0;
    }
    if (thing == THING_NONE || thing == THING_ENDOFLIST ||
        THING_GET_TYPE(thing) != THING_TYPE_ARMOUR) {
        return 0;
    }
    thingIndex = (int)THING_GET_INDEX(thing);
    if (thingIndex < 0 || thingIndex >= world->things->armourCount) {
        return 0;
    }
    return orch_dm1_armour_defense_f0143_compat(
        world, thing, useSharpDefense, outDefense, outIsShield, outWeight);
}

static int orch_f0312_hand_strength_from_raw_compat(
    const struct GameWorld_Compat* world,
    const struct ChampionState_Compat* champion,
    int handWoundIndex,
    int objectWeight,
    int rawStrength)
{
    int strength;
    int maxLoad;
    int oneSixteenthMaximumLoad;
    int loadThreshold;

    if (!champion) return 0;

    /* ReDMCSB CHAMPION.C F0312 lines 1264-1306 starts with RANDOM(16)
     * plus current strength, adjusts for held-object weight, stamina, and
     * hand wounds, then returns bounded strength >> 1. The public baseline
     * supplies plain STR; source F0313 supplies STR plus its real draw. */
    /* F0312 adds RANDOM16 in an int16 temporary, not in the stored
     * byte statistic. F0309 below must still observe the original STR. */
    strength = rawStrength;
    /* CHAMPION.C F0312 calls F0309 for every shield contribution. The
     * cached maxLoad can be stale after stamina, wounds, strength or feet
     * equipment changes, so derive it from the current source state here. */
    if (world && world->things && world->things->loaded) {
        maxLoad = (int)F0309_CHAMPION_GetMaximumLoadForSource_Compat(
            champion,
            dm1_v1_dungeon_get_object_icon_index_pc34(
                world->things,
                champion->inventory[CHAMPION_SLOT_FEET],
                world->party.direction),
            world->pc34F0306FirstOperandFirst);
    } else {
        /* Partial, data-free M10 callers have no source object tables from
         * which to resolve footwear. Preserve their established fallback;
         * actual DM1 worlds always take the authentic F0309 path above. */
        maxLoad = (int)champion->maxLoad;
        if (maxLoad <= 0) maxLoad = ((int)champion->attributes[CHAMPION_ATTR_STRENGTH] << 3) + 100;
    }
    oneSixteenthMaximumLoad = maxLoad >> 4;
    if (objectWeight <= oneSixteenthMaximumLoad) {
        strength += objectWeight - 12;
    } else {
        loadThreshold =
            oneSixteenthMaximumLoad + ((oneSixteenthMaximumLoad - 12) >> 1);
        if (objectWeight <= loadThreshold) {
            strength += (objectWeight - oneSixteenthMaximumLoad) >> 1;
        } else {
            strength -= (objectWeight - loadThreshold) << 1;
        }
    }
    strength = orch_f0312_stamina_adjusted_value_compat(
        world, champion, strength);
    if ((champion->wounds & (1u << handWoundIndex)) != 0) {
        strength >>= 1;
    }
    strength >>= 1;
    if (strength < 0) return 0;
    if (strength > 100) return 100;
    return strength;
}

int F0312_CHAMPION_HandStrengthBaseline_Compat(
    const struct GameWorld_Compat* world,
    const struct ChampionState_Compat* champion,
    int handWoundIndex, int objectWeight)
{
    if (!champion) return 0;
    return orch_f0312_hand_strength_from_raw_compat(world, champion,
        handWoundIndex, objectWeight,
        (int)champion->attributes[CHAMPION_ATTR_STRENGTH]);
}

static void orch_fill_defender_wound_defense_baseline_compat(
    const struct GameWorld_Compat* world,
    const struct ChampionState_Compat* champion,
    int useSharpDefense,
    struct CombatantChampionSnapshot_Compat* outChampion)
{
    static const int s_woundDefenseFactor[6] = { 5, 5, 4, 6, 3, 1 };
    int woundIndex;

    if (!world || !champion || !outChampion) return;

    for (woundIndex = 0; woundIndex < 6; ++woundIndex) {
        int inventorySlot;
        int bodyDefense = 0;
        int ignoredShield = 0;
        int baseline = 0;

        /* ReDMCSB CHAMPION.C F0313 lines 1336-1346: shields in
         * ready/action hands contribute F0312 hand strength plus armour
         * defense, weighted by the target wound slot. */
        {
            static const int s_handSlots[2] = {
                CHAMPION_SLOT_HAND_LEFT,
                CHAMPION_SLOT_ACTION_HAND
            };
            static const int s_handWoundIndexes[2] = { 0, 3 };
            int hand;
            for (hand = 0; hand < 2; ++hand) {
                int shieldDefense = 0;
                int isShield = 0;
                int shieldWeight = 0;
                if (orch_defender_armour_defense_for_thing_compat(
                        world, champion->inventory[s_handSlots[hand]],
                        useSharpDefense,
                        &shieldDefense, &isShield, &shieldWeight) &&
                    isShield) {
                    int handStrength =
                        F0312_CHAMPION_HandStrengthBaseline_Compat(
                            world, champion, s_handWoundIndexes[hand], shieldWeight);
                    baseline +=
                        ((handStrength + shieldDefense) *
                         s_woundDefenseFactor[woundIndex]) >>
                        ((s_handWoundIndexes[hand] == woundIndex) ? 4 : 5);
                }
            }
        }

        inventorySlot =
            orch_defender_inventory_slot_for_wound_index_compat(woundIndex);
        if (inventorySlot >= 0 && inventorySlot < CHAMPION_SLOT_COUNT &&
            woundIndex != 0 && woundIndex != 3 &&
            orch_defender_armour_defense_for_thing_compat(
                world, champion->inventory[inventorySlot], useSharpDefense,
                &bodyDefense, &ignoredShield, NULL)) {
            /* ReDMCSB CHAMPION.C F0313 lines 1355-1361 adds body-slot
             * armour defense for wound slots past the two hand slots. */
            baseline += bodyDefense;
        }
        outChampion->woundDefense[woundIndex] = baseline;
    }
}

static int orch_cmd_attack_f0312_strength_action_hand_compat(
    struct GameWorld_Compat* world,
    const struct ChampionState_Compat* champion,
    int championIndex,
    const DM1_WeaponInfo* weaponInfo,
    int hasActionHandWeapon)
{
    DM1_MeleeF0312StrengthInputPc34 in;
    DM1_MeleeF0312StrengthPlanPc34 plan;

    if (!world || !champion || !weaponInfo) return 0;

    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.championStrength = (int)champion->attributes[CHAMPION_ATTR_STRENGTH];
    in.currentStamina = (int)champion->stamina.current;
    in.maximumStamina = (int)champion->stamina.maximum;
    in.maximumLoad = (int)champion->maxLoad;
    in.random16 = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 16);
    in.objectWeight = weaponInfo->weight;
    in.hasActionHandWeapon = hasActionHandWeapon;
    in.weaponStrength = weaponInfo->strength;
    in.weaponSkillBonus = F0888_ORCH_GetChampionF0312SkillBonus_Compat(
        world, championIndex, weaponInfo->weaponClass);
    in.actionHandWounded =
        (champion->wounds & COMBAT_WOUND_ACTION_HAND) != 0;
    if (!dm1_v1_melee_strength_plan_f0312_pc34(&in, &plan) ||
        !plan.valid) {
        return 0;
    }
    return plan.strengthActionHand;
}

static int orch_build_cmd_attack_champion_snapshot_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    const DM1_WeaponInfo* weaponInfo,
    int weaponType,
    int hasActionHandWeapon,
    int actionSkillIndex,
    int nativeMeleePc34,
    struct CombatantChampionSnapshot_Compat* outChampion)
{
    const struct ChampionState_Compat* champion;
    DM1_MeleeF0231ChampionSnapshotInputPc34 in;
    DM1_MeleeF0231ChampionSnapshotPlanPc34 plan;
    int normalizedActionSkillIndex;

    if (!outChampion || !world || !weaponInfo) return 0;
    memset(outChampion, 0, sizeof(*outChampion));
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];

    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.championIndex = championIndex;
    in.championPresent = champion->present;
    in.currentHealth = champion->hp.current;
    in.actionSkillIndex = actionSkillIndex;
    in.weaponClass = weaponInfo->weaponClass;
    if (!dm1_v1_melee_champion_snapshot_plan_f0231_pc34(&in, &plan)) {
        return 0;
    }
    normalizedActionSkillIndex = plan.normalizedActionSkillIndex;

    in.dexterity = champion->attributes[CHAMPION_ATTR_DEXTERITY];
    in.strengthActionHand = nativeMeleePc34 ? 0 :
        orch_cmd_attack_f0312_strength_action_hand_compat(
            world, champion, championIndex, weaponInfo, hasActionHandWeapon);
    in.skillLevelParry = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        world, championIndex, DM1_SKILL_IDX_PARRY);
    in.skillLevelAction = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        world, championIndex, normalizedActionSkillIndex);
    in.statisticVitality = champion->attributes[CHAMPION_ATTR_VITALITY];
    in.statisticAntifire = champion->attributes[CHAMPION_ATTR_ANTIFIRE];
    in.statisticAntimagic = champion->attributes[CHAMPION_ATTR_ANTIMAGIC];
    in.statisticWisdom = champion->attributes[CHAMPION_ATTR_WISDOM];
    in.statisticLuck = (int)world->lifecycle.champions[championIndex]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT];
    in.statisticLuckMax = (int)world->lifecycle.champions[championIndex]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM];
    in.statisticLuckMin = (int)world->lifecycle.champions[championIndex]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM];
    in.actionHandIcon = weaponType;
    in.wounds = champion->wounds;
    in.isResting = world->partyIsResting || world->lifecycle.rest.isResting;
    in.partyShieldDefense = champion->actionDefense;
    if (!dm1_v1_melee_champion_snapshot_plan_f0231_pc34(&in, &plan) ||
        !plan.valid) {
        return 0;
    }
    *outChampion = plan.snapshot;
    return 1;
}

static void orch_writeback_cmd_attack_luck_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    const struct CombatantChampionSnapshot_Compat* championSnapshot)
{
    DM1_MeleeF0231LuckWritebackInputPc34 in;
    DM1_MeleeF0231LuckWritebackPlanPc34 plan;
    if (!world || !championSnapshot) return;
    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.championIndex = championIndex;
    in.snapshotLuck = championSnapshot->statisticLuck;
    in.championCount = CHAMPION_MAX_PARTY;
    if (!dm1_v1_melee_luck_writeback_plan_f0231_pc34(&in, &plan) ||
        !plan.valid || !plan.shouldWriteBack) {
        return;
    }
    world->lifecycle.champions[plan.championIndex]
        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] =
            (uint8_t)plan.clampedLuck;
}

static int orch_build_defender_champion_snapshot_compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    int attackType,
    struct CombatantChampionSnapshot_Compat* outChampion)
{
    const struct ChampionState_Compat* champion;

    if (!world || !outChampion) return 0;
    memset(outChampion, 0, sizeof(*outChampion));
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    if (!champion->present || champion->hp.current == 0) return 0;

    outChampion->championIndex = championIndex;
    outChampion->currentHealth = champion->hp.current;
    outChampion->dexterity = champion->attributes[CHAMPION_ATTR_DEXTERITY];
    outChampion->skillLevelParry = F0888_ORCH_GetChampionF0303SkillLevel_Compat(
        world, championIndex, DM1_SKILL_IDX_PARRY);
    outChampion->statisticVitality = champion->attributes[CHAMPION_ATTR_VITALITY];
    outChampion->statisticAntifire = champion->attributes[CHAMPION_ATTR_ANTIFIRE];
    outChampion->statisticAntimagic = champion->attributes[CHAMPION_ATTR_ANTIMAGIC];
    outChampion->statisticWisdom = champion->attributes[CHAMPION_ATTR_WISDOM];
    outChampion->preserveMegamaxF0307Bug =
        world->pc34PreserveMegamaxF0307Bug != 0;
    outChampion->wounds = champion->wounds;
    orch_fill_defender_wound_defense_baseline_compat(
        world, champion, attackType == COMBAT_ATTACK_SHARP, outChampion);
    outChampion->isResting =
        world->partyIsResting || world->lifecycle.rest.isResting;

    /* ReDMCSB CHAMPION.C F0321 lines 1878-1888 subtracts the
     * attack-specific party spell/fire shield before the common
     * F0313 body-defense scale.  For physical/lightning projectile
     * paths, fold the champion action defense and party shield into
     * the deterministic F0313 snapshot field. */
    /* CHAMPION.C F0313:1354 applies this body layer independently of
     * F0321:1879-1883's spell/fire shield attack subtraction. */
    outChampion->separateBodyShield = 1;
    outChampion->bodyShieldDefense = champion->actionDefense +
        world->lifecycle.champions[championIndex].shieldDefense +
        world->magic.partyShieldDefense;
    if (attackType == COMBAT_ATTACK_MAGIC) {
        outChampion->partyShieldDefense = world->magic.spellShieldDefense;
    } else if (attackType == COMBAT_ATTACK_FIRE) {
        outChampion->partyShieldDefense = world->magic.fireShieldDefense;
    } else {
        outChampion->partyShieldDefense =
            champion->actionDefense +
            world->lifecycle.champions[championIndex].shieldDefense +
            world->magic.partyShieldDefense;
    }
    return 1;
}

/* MOVESENS/CHAMPION's native six wound slots are ready/action/head/torso/
 * legs/feet. Keep the older generic snapshot ordering above on its legacy
 * callers; F0321 below evaluates each actual slot in original RNG order. */
static int orch_f0313_wound_defense_source_compat(
    const struct GameWorld_Compat* world, int championIndex, int slot,
    int sharp, struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, int* rngCalls, int* outDefense)
{
    static const int nativeSlots[6] = {
        CHAMPION_SLOT_HAND_LEFT, CHAMPION_SLOT_ACTION_HAND, CHAMPION_SLOT_HEAD,
        CHAMPION_SLOT_TORSO, CHAMPION_SLOT_LEGS, CHAMPION_SLOT_FEET
    };
    static const int factors[6] = {5,5,4,6,3,1};
    const struct ChampionState_Compat* champion = &world->party.champions[championIndex];
    int baseline = 0, calls = 0;
    if (slot < 0 || slot > 5) return 0;
    for (int hand = 0; hand < 2; ++hand) {
        int defense = 0, shield = 0, weight = 0;
        unsigned short thing = champion->inventory[nativeSlots[hand]];
        if (thing == THING_NONE || THING_GET_TYPE(thing) != THING_TYPE_ARMOUR) continue;
        if (!orch_defender_armour_defense_for_thing_compat(world, thing, sharp,
                &defense, &shield, &weight)) return 0;
        if (shield) {
            int rawStrength = (int)champion->attributes[CHAMPION_ATTR_STRENGTH] +
                F0732_COMBAT_RngRandom_Compat(rng, 16);
            int strength;
            ++*rngCalls;
            strength = orch_f0312_hand_strength_from_raw_compat(world,
                champion, hand, weight, rawStrength);
            baseline += ((strength + defense) * factors[slot]) >>
                (hand == slot ? 4 : 5);
        }
    }
    if (slot > 1) {
        unsigned short thing = champion->inventory[nativeSlots[slot]];
        if (thing != THING_NONE && THING_GET_TYPE(thing) == THING_TYPE_ARMOUR) {
            int defense = 0;
            if (!orch_defender_armour_defense_for_thing_compat(world, thing,
                    sharp, &defense, NULL, NULL)) return 0;
            baseline += defense;
        }
    }
    defender->woundDefense[slot] = baseline;
    /* F0733b owns this slot's VIT random, sharp half, body shields,
     * existing-wound RANDOM4, rest half and final bounded half. It follows
     * BOTH F0312 shield draws, rather than a precomputed random snapshot. */
    if (!F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(defender, slot,
            sharp, rng, outDefense, &calls)) return 0;
    *rngCalls += calls;
    return 1;
}

/* CHAMPION.C F0321:1826-1926, resolve-only. The caller owns staging,
 * wake-up and F0322 after this complete native damage/wound sequence.
 * PC_FIX_CODE_SIZE-only padding increments are not a gameplay policy. */
static int orch_resolve_champion_damage_f0321_source_compat(
    const struct GameWorld_Compat* world, int championIndex, int rawAttack,
    int allowedWounds, int attackType, int candidateOrdinal,
    struct RngState_Compat* rng, DM1ChampionDamageResult_Compat* out)
{
    struct CombatantChampionSnapshot_Compat defender;
    const struct ChampionState_Compat* champion;
    int defense = 0, count = 0, attack = rawAttack, calls = 0;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!world || !rng) return 0;
    /* Source guard paths consume no RNG and do not wake a resting party. */
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        championIndex + 1 == candidateOrdinal || world->gameWon || attack <= 0)
        return 1;
    champion = &world->party.champions[championIndex];
    if (!champion->present || champion->hp.current <= 0) return 1;
    if (attackType < COMBAT_ATTACK_NORMAL || attackType > COMBAT_ATTACK_LIGHTNING)
        return 0;
    if (attackType == COMBAT_ATTACK_NORMAL) {
        out->damage = attack;
        return 1;
    }
    if (!orch_build_defender_champion_snapshot_compat(world, championIndex,
            attackType, &defender)) return 0;
    for (int slot = 0; slot < 6; ++slot) if (allowedWounds & (1 << slot)) {
        int slotDefense;
        if (!orch_f0313_wound_defense_source_compat(world, championIndex,
                slot, attackType == COMBAT_ATTACK_SHARP, &defender,
                rng, &out->rngCallCount, &slotDefense)) return 0;
        defense += slotDefense;
        ++count;
    }
    if (count) defense /= count;
    switch (attackType) {
    case COMBAT_ATTACK_PSYCHIC: {
        int factor = 115 - (int)champion->attributes[CHAMPION_ATTR_WISDOM];
        attack = factor <= 0 ? 0 : (attack * factor) >> 6;
        break;
    }
    case COMBAT_ATTACK_MAGIC:
        if (!F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
                champion->attributes[CHAMPION_ATTR_ANTIMAGIC],
                champion->attributes[CHAMPION_ATTR_ANTIMAGIC], attack,
                world->pc34PreserveMegamaxF0307Bug, &attack)) return 0;
        attack -= world->magic.spellShieldDefense;
        break;
    default:
        if (attackType == COMBAT_ATTACK_FIRE) {
            if (!F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
                    champion->attributes[CHAMPION_ATTR_ANTIFIRE],
                    champion->attributes[CHAMPION_ATTR_ANTIFIRE], attack,
                    world->pc34PreserveMegamaxF0307Bug, &attack)) return 0;
            attack -= world->magic.fireShieldDefense;
        } else if (attackType == COMBAT_ATTACK_SELF) {
            defense >>= 1;
            /* MEDIA720 includes PC34 and the later Amiga packages but
             * excludes the separately bound Apple IIGS source profile. */
            if (!world->iigsCreatureProfileBound)
                defense += F0888_ORCH_GetChampionF0303SkillLevel_Compat(
                    world, championIndex, DM1_SKILL_IDX_NINJA);
        }
        if (attack <= 0) return 1;
        attack = (attack * (130 - defense)) >> 6;
        break;
    }
    if (attack <= 0) return 1;
    if (!F0739c_COMBAT_SelectChampionWoundsF0321ForSourceRng_Compat(
            attack, allowedWounds, &defender, rng, &out->wounds, &calls)) return 0;
    out->rngCallCount += calls;
    out->damage = attack;
    out->wakeFromRest = defender.isResting;
    return 1;
}

/* GS F0313 uses the original inventory wound indexes, unlike the older
 * generic combat snapshot's reordered hand/head/torso labels. Build only
 * the two native wall-bump slots here; do not alter other media policies. */
static int orch_iigs_bump_wound_defense_compat(
    const struct GameWorld_Compat* world, int championIndex, int slot,
    struct CombatantChampionSnapshot_Compat* defender,
    struct RngState_Compat* rng, int* rngCalls, int* outDefense)
{
    static const int hands[2] = {CHAMPION_SLOT_HAND_LEFT, CHAMPION_SLOT_ACTION_HAND};
    static const int factors[6] = {5,5,4,6,3,1};
    const struct ChampionState_Compat* champion = &world->party.champions[championIndex];
    int baseline = 0, hand, bodySlot, bodyDefense = 0, isShield = 0;
    for (hand = 0; hand < 2; ++hand) {
        int defense = 0, weight = 0;
        if (orch_defender_armour_defense_for_thing_compat(world,
                champion->inventory[hands[hand]], 0, &defense, &isShield, &weight) && isShield) {
            int strength;
            /* F0313:1345 calls F0312 once per shield per wound slot,
             * BEFORE that slot's random vitality and old-wound penalty.
             * A shield is armour, so F0312's weapon-skill branch is absent. */
            int rawStrength = (int)champion->attributes[CHAMPION_ATTR_STRENGTH] +
                F0732_COMBAT_RngRandom_Compat(rng,16);
            ++*rngCalls;
            strength = orch_f0312_hand_strength_from_raw_compat(world,
                champion,hand,weight,rawStrength);
            baseline += ((strength+defense)*factors[slot]) >> (hand == slot ? 4 : 5);
        }
    }
    bodySlot = slot == 3 ? CHAMPION_SLOT_TORSO : CHAMPION_SLOT_LEGS;
    (void)orch_defender_armour_defense_for_thing_compat(world,
        champion->inventory[bodySlot],0,&bodyDefense,&isShield,NULL);
    defender->woundDefense[slot] = baseline+bodyDefense;
    {
        int calls = 0;
        if (!F0733b_COMBAT_GetChampionWoundDefenseRng_Compat(defender,slot,0,
                rng,outDefense,&calls)) return 0;
        *rngCalls += calls;
    }
    return 1;
}

int F0321G_WORLD_StageIigsWallBump_Compat(
    struct GameWorld_Compat* world, int targetMapX, int targetMapY,
    unsigned firstCell, unsigned secondCell,
    DM1IigsWallBumpResult_Compat* outResult)
{
    DM1IigsWallBumpResult_Compat result;
    struct CombatantChampionSnapshot_Compat defenders[CHAMPION_MAX_PARTY];
    struct CombatResult_Compat combats[2];
    struct RngState_Compat rng;
    int i, distanceX, distanceY;
    const struct DungeonMapDesc_Compat* map;
    memset(&result,0,sizeof(result));
    result.championIndex[0] = result.championIndex[1] = -1;
    if (outResult) *outResult = result;
    if (!world || !outResult || !world->iigsCreatureProfileBound ||
        !world->dungeon || !world->dungeon->loaded || !world->dungeon->maps ||
        !world->things || !world->things->loaded || world->gameWon ||
        world->party.mapIndex < 0 || world->party.mapIndex >= world->dungeon->header.mapCount ||
        world->party.championCount < 0 || world->party.championCount > CHAMPION_MAX_PARTY ||
        firstCell > 3U || secondCell != ((firstCell+1U)&3U)) return 0;
    map = &world->dungeon->maps[world->party.mapIndex];
    /* A blocked destination can be just outside the map. F0286 needs
     * its adjacent source coordinates, not a readable destination tile. */
    if (world->party.mapX < 0 || world->party.mapY < 0 ||
        world->party.mapX >= map->width || world->party.mapY >= map->height ||
        targetMapX < -1 || targetMapY < -1 || targetMapX > map->width || targetMapY > map->height)
        return 0;
    distanceX = targetMapX-world->party.mapX;
    distanceY = targetMapY-world->party.mapY;
    if (distanceX < 0) distanceX = -distanceX;
    if (distanceY < 0) distanceY = -distanceY;
    if (distanceX+distanceY != 1) return 0;
    if (!world->party.championCount) return 1;
    /* Validate source equipment before consuming any random numbers. Retain
     * snapshots per champion; pending damage never changes selector-two HP. */
    for (i = 0; i < world->party.championCount; ++i) {
        static const int slots[5] = {CHAMPION_SLOT_HAND_LEFT,CHAMPION_SLOT_ACTION_HAND,
            CHAMPION_SLOT_TORSO,CHAMPION_SLOT_LEGS,CHAMPION_SLOT_FEET};
        int j;
        if (!world->party.champions[i].present || !world->party.champions[i].hp.current) continue;
        if (world->pendingChampionCombat[i].damageApplied < 0 ||
            world->pendingChampionCombat[i].damageApplied > INT_MAX-2 ||
            !orch_build_defender_champion_snapshot_compat(world,i,COMBAT_ATTACK_SELF,&defenders[i])) return 0;
        for (j = 0; j < 5; ++j) {
            unsigned short thing = world->party.champions[i].inventory[slots[j]];
            if (thing == THING_NONE) continue;
            if (dm1_v1_dungeon_get_object_type_pc34(world->things,thing) < 0) return 0;
            if (THING_GET_TYPE(thing) == THING_TYPE_ARMOUR) {
                int defense, shield;
                if (!orch_defender_armour_defense_for_thing_compat(world,thing,0,
                        &defense,&shield,NULL)) return 0;
            }
        }
    }
    rng = world->masterRng;
    memset(combats,0,sizeof(combats));
    /* CLIKMENU.C:293-308: selector-one -> complete F0321 -> selector-two
     * -> distinct F0321. Even one living champion consumes selector two's
     * F0228 random draw. Empty parties above consume none. */
    for (i = 0; i < 2; ++i) {
        int champion, defense3, defense4, damage, calls = 0;
        unsigned cell = i ? secondCell : firstCell;
        champion = F0286_CHAMPION_GetTargetChampionIndex_Compat(&world->party,
            targetMapX,targetMapY,cell,&rng);
        ++result.rngCallCount; /* Adjacent F0228 always draws once. */
        result.championIndex[i] = champion;
        if (champion < 0 || (i && champion == result.championIndex[0])) continue;
        if (!orch_iigs_bump_wound_defense_compat(world,champion,3,&defenders[champion],
                &rng,&result.rngCallCount,&defense3) ||
            !orch_iigs_bump_wound_defense_compat(world,champion,4,&defenders[champion],
                &rng,&result.rngCallCount,&defense4)) return 0;
        /* F0321:1884-1888 SELF halves the average F0313 defense. GS is
         * excluded from MEDIA720's later Ninja-defense addition. */
        damage = (130-(((defense3+defense4)/2)/2)) >> 6;
        if (damage <= 0) continue;
        if (!F0739c_COMBAT_SelectChampionWoundsF0321Rng_Compat(damage,0x18,
                &defenders[champion],&rng,&result.woundMask[i],&calls)) return 0;
        result.rngCallCount += calls;
        result.damage[i] = damage;
        result.totalDamage += damage;
        combats[i].outcome = COMBAT_OUTCOME_HIT_DAMAGE;
        combats[i].damageApplied = damage;
        combats[i].woundMaskAdded = result.woundMask[i];
    }
    world->masterRng = rng;
    for (i = 0; i < 2; ++i) if (result.damage[i] > 0)
        orch_stage_champion_combat_compat(world,result.championIndex[i],
            world->party.champions[result.championIndex[i]].cell,&combats[i]);
    result.damagePositive = result.totalDamage > 0;
    *outResult = result;
    return 1;
}

static int orch_build_cmd_attack_weapon_profile_compat(
    const DM1_WeaponInfo* weaponInfo,
    int weaponType,
    int actionIndex,
    int actionSkillIndex,
    struct WeaponProfile_Compat* outWeapon)
{
    DM1_MeleeWeaponProfileInputPc34 in;
    DM1_MeleeWeaponProfilePlanPc34 plan;
    if (!weaponInfo || !outWeapon) return 0;
    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.weaponType = weaponType;
    in.weaponClass = weaponInfo->weaponClass;
    in.weaponStrength = weaponInfo->strength;
    in.kineticEnergy = weaponInfo->kineticEnergy;
    in.weaponAttributes = weaponInfo->attributes;
    in.actionIndex = actionIndex;
    in.actionSkillIndex = actionSkillIndex;
    if (!dm1_v1_melee_weapon_profile_plan_f0402_f0231_pc34(&in, &plan) ||
        !plan.valid) {
        memset(outWeapon, 0, sizeof(*outWeapon));
        return 0;
    }
    *outWeapon = plan.weaponProfile;
    return 1;
}

static int orch_cmd_attack_has_live_group_table_compat(
    const struct GameWorld_Compat* world)
{
    return world && world->things && world->things->groups &&
        world->things->groupCount > 0;
}

static int orch_cmd_attack_action_hand_is_empty_compat(
    const struct GameWorld_Compat* world,
    int championIndex)
{
    unsigned short thing;
    if (!world) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    if (!world->party.champions[championIndex].present) return 0;
    thing = world->party.champions[championIndex]
        .inventory[CHAMPION_SLOT_ACTION_HAND];
    return thing == THING_NONE || thing == THING_ENDOFLIST;
}

static void orch_cmd_attack_empty_hand_weapon_info_compat(
    DM1_WeaponInfo* outInfo)
{
    if (!outInfo) return;
    memset(outInfo, 0, sizeof(*outInfo));
    outInfo->weaponClass = 255;
}

static int orch_cmd_attack_map_difficulty_compat(
    const struct GameWorld_Compat* world)
{
    int mapIndex;
    if (!world || !world->dungeon || !world->dungeon->maps) return 0;

    mapIndex = world->party.mapIndex;
    if (mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount) {
        mapIndex = world->partyMapIndex;
    }
    if (mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount) {
        return 0;
    }

    return (int)world->dungeon->maps[mapIndex].difficulty;
}

static void orch_cmd_cast_spell_award_f0412_experience_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int skillIndex,
    int experience,
    int successfulCast,
    struct TickResult_Compat* result)
{
    int baseSkillIndex;

    if (!world || championIndex < 0 ||
        championIndex >= CHAMPION_MAX_PARTY || experience <= 0 ||
        skillIndex < 0 || skillIndex >= DM1_TOTAL_SKILL_COUNT) {
        return;
    }

    baseSkillIndex = dm1_skill_get_base_index(skillIndex);
    if (baseSkillIndex < 0 || baseSkillIndex >= CHAMPION_SKILL_COUNT) {
        return;
    }

    /* ReDMCSB MENU.C F0412 lines 1835-1841 calls F0304 with the
     * shifted experience before returning NEEDS_MORE_PRACTICE.  Use the
     * same live lifecycle/F0304 bridge as command-side action XP; a failed
     * spell must not silently discard the receipt's source-owned partial XP. */
    orch_award_skill_experience_compat(
        world, championIndex, skillIndex, experience,
        orch_cmd_attack_map_difficulty_compat(world), result);
    world->party.champions[championIndex].skillExperience[baseSkillIndex] =
        (unsigned long)world->lifecycle.champions[championIndex]
            .skills20[baseSkillIndex].experience;
    emit(result, EMIT_XP_AWARD, championIndex, skillIndex, experience,
         successfulCast ? 1 : 0);
}

static int orch_cmd_attack_doubled_map_difficulty_compat(
    const struct GameWorld_Compat* world)
{
    int difficulty = orch_cmd_attack_map_difficulty_compat(world);
    if (difficulty <= 0) return 0;

    /* ReDMCSB: PROJEXPL.C F0231 lines 1477-1491 builds
     * L0567_i_DoubledMapDifficulty as CurrentMap.Difficulty << 1 before
     * applying creature dexterity/defense in champion melee resolution. */
    return difficulty << 1;
}

static int orch_unlink_thing_from_square_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short thingToUnlink);

static int orch_c24_find_fluxcage_thing_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    unsigned short* outThing);

static void orch_remove_active_group_state_compat(
    struct GameWorld_Compat* world,
    int groupIndex);
static void orch_cmd_attack_cleanup_f0190_killed_all_events_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY);

static unsigned short orch_make_thing_ref_compat(int type, int index);

static int orch_group_creature_cell_compat(
    const struct DungeonGroup_Compat* group,
    int creatureIndex);
static int orch_find_active_group_state_index_compat(
    const struct GameWorld_Compat* world,
    int groupIndex);
static int orch_pack_group_directions_compat(int direction, int creatureCount);
static int orch_active_group_directions_compat(
    const struct CreatureAIState_Compat* ai,
    const struct DungeonGroup_Compat* group);
static int orch_apply_f0205_active_creature_direction_compat(
    struct GameWorld_Compat* world,
    struct CreatureAIState_Compat* ai,
    struct DungeonGroup_Compat* group,
    struct DM1ActiveGroup_Compat* activeGroup,
    int direction,
    int creatureIndex,
    int creatureSize);
static int orch_ai_state_to_dm1_behavior_compat(int stateKind);

static void orch_cmd_attack_apply_f0231_side_effects_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int actionSkillIndex,
    const struct CombatantCreatureSnapshot_Compat* creature,
    int damageApplied,
    int nativeMeleePc34,
    struct TickResult_Compat* result)
{
    struct ChampionState_Compat* champion;
    DM1_MeleeF0231SideEffectInputPc34 in;
    DM1_MeleeF0231SideEffectPlanPc34 plan;

    if (!world) return;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return;
    champion = &world->party.champions[championIndex];
    if (!champion->present || champion->hp.current <= 0) return;

    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.championIndex = championIndex;
    in.actionSkillIndex = actionSkillIndex;
    in.damageApplied = damageApplied;
    in.creatureProperties = creature ? creature->properties : 0;
    in.mapDifficulty = orch_cmd_attack_map_difficulty_compat(world);
    in.currentTick = world->gameTick;
    in.lastCreatureAttackTime = world->lifecycle.lastCreatureAttackTime;
    in.currentStamina = champion->stamina.current;
    in.maximumStamina = champion->stamina.maximum;
    in.currentHealth = champion->hp.current;
    if (!dm1_v1_melee_side_effect_plan_f0231_pc34(&in, &plan) ||
        !plan.valid) {
        return;
    }
    /* Source PROJEXPL.C F0231:1534-1540 and PC34 image2B85..2BD2:
     * F0190 already committed; XP may level up real maxima before stamina RNG.
     * Keep legacy snapshot/timing unchanged for old callers. */
    if (nativeMeleePc34) {
        if (plan.shouldAwardXp) {
            orch_award_skill_experience_compat(world, plan.xpChampionIndex,
                plan.skillIndex, plan.experienceGain, plan.xpMapDifficulty, result);
        }
        in.currentStamina = champion->stamina.current;
        in.maximumStamina = champion->stamina.maximum;
        in.currentHealth = champion->hp.current;
    }
    in.staminaRandomValue = (int)F0732_COMBAT_RngRandom_Compat(
        &world->masterRng, plan.staminaRandomModulus);
    if (!dm1_v1_melee_side_effect_plan_f0231_pc34(&in, &plan) ||
        !plan.valid) {
        return;
    }
    if (!nativeMeleePc34 && plan.shouldAwardXp) {
        orch_award_skill_experience_compat(
            world, plan.xpChampionIndex,
            plan.skillIndex,
            plan.experienceGain,
            plan.xpMapDifficulty,
            result);
    }
    if (plan.shouldWriteChampionState) {
        world->party.champions[plan.championIndex].stamina.current =
            (unsigned short)plan.currentStaminaAfter;
        world->party.champions[plan.championIndex].hp.current =
            (int16_t)plan.currentHealthAfter;
        if (plan.currentHealthAfter <= 0) {
            /* ReDMCSB CHAMPION.C F0319 is reached when F0325/F0231 stamina
             * underflow drains the last HP; keep the M10 event stream aligned. */
            emit(result, EMIT_CHAMPION_DOWN, plan.championIndex, 0, 0, 0);
        }
    }
}

static int orch_commit_group_timeline_c14_indices_compat(
    struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged);

/* ReDMCSB GROUP.C F0181: only C29..C41 reactions on the exact current-map
 * square are deleted.  F0182 and F0195 share this primitive. */
static int orch_delete_group_reaction_queue_f0181_compat(
    struct TimelineQueue_Compat* queue,
    int mapIndex,
    int mapX,
    int mapY)
{
    int oldEventCount;
    int readIndex;
    int writeIndex = 0;

    if (!queue || queue->count < 0 ||
        queue->count > F0720c_TIMELINE_GetCapacity_Compat(queue)) {
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(queue)) {
        if (F0720c_TIMELINE_GetCapacity_Compat(queue) <= 0 ||
            mapIndex < 0 || mapIndex > 255 || mapX < 0 || mapX > 255 ||
            mapY < 0 || mapY > 255) return 0;
        /* GROUP.C F0181:340-371 deletes in physical EVENT order, leaving
         * unrelated C14 owners at their original slots. */
        (void)F0739_TIMELINE_NativeDeleteGroupEventsF0181_Compat(
            queue, mapIndex, mapX, mapY);
        return 1;
    }
    oldEventCount = queue->count;
    for (readIndex = 0; readIndex < oldEventCount; ++readIndex) {
        const struct TimelineEvent_Compat* event =
            &queue->events[readIndex];

        if (event->kind == TIMELINE_EVENT_CREATURE_REACTION &&
            event->mapIndex == mapIndex && event->mapX == mapX &&
            event->mapY == mapY &&
            event->aux2 >= DM1_EVENT_REACTION_DANGER_ON_SQUARE &&
            event->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
            continue;
        }
        queue->events[writeIndex++] = *event;
    }
    queue->count = writeIndex;
    while (writeIndex < oldEventCount) {
        memset(&queue->events[writeIndex], 0,
               sizeof(queue->events[writeIndex]));
        ++writeIndex;
    }
    return 1;
}

static int orch_delete_group_reaction_events_f0181_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY)
{
    struct TimelineQueue_Compat staged;
    if (!world) return 0;
    staged = world->timeline;
    if (!orch_delete_group_reaction_queue_f0181_compat(
            &staged, mapIndex, mapX, mapY)) return 0;
    return orch_commit_group_timeline_c14_indices_compat(world, &staged);
}

/* GROUP.C F0182:374-381 aspect half, reusable by a staged queue
 * transaction without publishing its intermediate F0181 queue twice. */
static void orch_clear_attack_aspects_f0182_compat(
    struct DM1ActiveGroup_Compat* activeGroup)
{
    int i;
    for (i = 0; i < 4; ++i) activeGroup->aspect[i] &= ~0x80;
}

int F0182_DM1_GROUP_StopAttacking_Compat(
    struct GameWorld_Compat* world,
    struct DM1ActiveGroup_Compat* activeGroup,
    int mapIndex,
    int mapX,
    int mapY)
{
    if (!world || !activeGroup) return 0;

    /* GROUP.C F0182:374-381 clears only MASK0x0080 in all four Aspect
     * bytes, then delegates the square-local C29..C41 removal to F0181. */
    orch_clear_attack_aspects_f0182_compat(activeGroup);
    return orch_delete_group_reaction_events_f0181_compat(
        world, mapIndex, mapX, mapY);
}

static void orch_cmd_attack_target_square_compat(
    const struct GameWorld_Compat* world,
    int direction,
    int* outMapIndex,
    int* outMapX,
    int* outMapY)
{
    int mapIndex = 0;
    int mapX = 0;
    int mapY = 0;
    if (world) {
        /* ReDMCSB MENU.C F0407:1266-1272 derives L1251/L1252 from the
         * champion-facing direction before it invokes F0402.  This helper
         * needs that coordinate only; rebuilding a F0402 receipt here lost
         * its action-owner fields and fail-closed to (0,0). */
        mapIndex = world->party.mapIndex;
        mapX = world->party.mapX;
        mapY = world->party.mapY;
        switch (direction & 3) {
        case DIR_NORTH: --mapY; break;
        case DIR_EAST:  ++mapX; break;
        case DIR_SOUTH: ++mapY; break;
        case DIR_WEST:  --mapX; break;
        }
    }
    if (outMapIndex) *outMapIndex = mapIndex;
    if (outMapX) *outMapX = mapX;
    if (outMapY) *outMapY = mapY;
}

/* F0231 ends by asking F0209 to create C31.  F0209 then owns the live
 * C38/C39 recoil/attack progression.  Do not schedule that bridge from a
 * decoded-only group: PC34 C04 and the physical SFT owner must still agree. */
int F0890b_ORCH_AdmitF0231ReactionSource_Compat(
    const struct GameWorld_Compat* world,
    int groupIndex,
    int mapIndex,
    int mapX,
    int mapY)
{
    const struct DungeonGroup_Compat* group;
    const unsigned char* raw;
    unsigned short thing;
    int matches = 0;
    int guard = 0;
    /* GROUP.C F0175:63-66 scans through structural rows until the group.
     * Four type bits and ten index bits bound the complete physical chain;
     * a valid C31 owner must not disappear behind an arbitrary 64-row cap. */
    enum { BARE_THING_CAPACITY = 1 << 14 };

    if (!world || !world->dungeon || !world->things ||
        !world->dungeon->loaded || !world->dungeon->tilesLoaded ||
        !world->things->loaded || !world->things->groups ||
        !world->things->rawThingData[THING_TYPE_GROUP] ||
        groupIndex < 0 || groupIndex >= world->things->groupCount ||
        groupIndex >= world->things->thingCounts[THING_TYPE_GROUP] ||
        mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount ||
        orch_find_active_group_state_index_compat(world, groupIndex) < 0) {
        return 0;
    }
    group = &world->things->groups[groupIndex];
    raw = world->things->rawThingData[THING_TYPE_GROUP] + groupIndex * 16;
    if (group->next == THING_NONE || r_u16(raw) != group->next ||
        r_u16(raw + 2) != group->slot || raw[4] != group->creatureType) {
        return 0;
    }
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, mapIndex, mapX, mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < BARE_THING_CAPACITY) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
            THING_GET_INDEX(thing) == groupIndex) {
            ++matches;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    return matches == 1 && thing == THING_ENDOFLIST;
}

static int orch_cmd_attack_schedule_f0231_reaction_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    const struct CombatantCreatureSnapshot_Compat* creature,
    int targetDirection,
    int outcome)
{
    struct TimelineEvent_Compat reaction;
    DM1_MeleeF0231ReactionInputPc34 in;
    DM1_MeleeF0231ReactionPlanPc34 plan;
    int mapIndex;
    int mapX;
    int mapY;

    if (!world || groupIndex < 0) return 0;

    orch_cmd_attack_target_square_compat(
        world, targetDirection, &mapIndex, &mapX, &mapY);
    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.groupIndex = groupIndex;
    in.creatureType = creature ? creature->creatureType : -1;
    in.mapIndex = mapIndex;
    in.mapX = mapX;
    in.mapY = mapY;
    in.currentTick = world->gameTick;
    in.outcome = outcome;
    if (!dm1_v1_melee_reaction_plan_f0231_pc34(&in, &plan) ||
        !plan.valid || !plan.shouldSchedule ||
        !F0890b_ORCH_AdmitF0231ReactionSource_Compat(
            world, plan.groupIndex, plan.mapIndex, plan.mapX, plan.mapY)) {
        return 0;
    }
    memset(&reaction, 0, sizeof(reaction));
    reaction.kind = TIMELINE_EVENT_CREATURE_REACTION;
    reaction.fireAtTick = plan.fireAtTick;
    reaction.mapIndex = plan.mapIndex;
    reaction.mapX = plan.mapX;
    reaction.mapY = plan.mapY;
    reaction.aux0 = plan.groupIndex;
    reaction.aux1 = plan.creatureType;
    reaction.aux2 = plan.eventKind;
    return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &reaction);
}

static void orch_cmd_attack_apply_group_kill_side_effects_plan_f0190_compat(
    struct GameWorld_Compat* world,
    const DM1_MeleeF0190KilledAllStatePlanPc34* plan);
static int orch_group_floor_weight_context_f0276_compat(
    const struct GameWorld_Compat* world,
    int mapIndex, int mapX, int mapY, int groupIndex,
    struct FloorSensorContext_Compat* context);

static int orch_reaction_group_floor_sensor_pass_f0276_compat(
    struct GameWorld_Compat* world,
    int mapIndex, int mapX, int mapY, int groupIndex, int isAddition,
    struct F0267ThingMoveResultPc34Compat* move);

static int orch_f0267_sensor_pass_dispatch_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short movingThing,
    int isAddition,
    struct F0267ThingMoveResultPc34Compat* moveResult);

static void orch_cmd_attack_apply_group_kill_side_effects_plan_f0190_compat(
    struct GameWorld_Compat* world,
    const DM1_MeleeF0190KilledAllStatePlanPc34* plan)
{
    DM1_MeleeF0190KilledAllStateApplyPlanPc34 applyPlan;

    if (!world || !world->things || !plan || !plan->valid) return;
    memset(&applyPlan, 0, sizeof(applyPlan));
    if (!dm1_v1_melee_killed_all_state_apply_plan_f0190_pc34(
            plan, &applyPlan) ||
        !applyPlan.valid) {
        return;
    }
    if (applyPlan.shouldClearGroupHealth &&
        applyPlan.groupIndex >= 0 &&
        applyPlan.groupIndex < world->things->groupCount &&
        world->things->groups) {
        /* ReDMCSB GROUP.C F0189:759-761 clears every C04 Health slot before
         * F0267 unlinks the group, even after F0190 killed its members. */
        memset(world->things->groups[applyPlan.groupIndex].health, 0,
               sizeof(world->things->groups[applyPlan.groupIndex].health));
    }
    if (applyPlan.shouldUnlinkGroupFromSquare) {
        (void)orch_unlink_thing_from_square_compat(
            world, applyPlan.mapIndex, applyPlan.mapX, applyPlan.mapY,
            applyPlan.groupThing);
    }
    if (applyPlan.shouldUnlinkGroupFromSquare) {
        struct F0267ThingMoveResultPc34Compat sourceRemovalResult;
        memset(&sourceRemovalResult, 0, sizeof(sourceRemovalResult));
        /* ReDMCSB F0276 unlinks first (MOVESENS.C:1615-1617), then evaluates
         * the source-square sensors from F0267 (MOVESENS.C:799-807). */
        (void)orch_f0267_sensor_pass_dispatch_compat(
            world, applyPlan.mapIndex, applyPlan.mapX, applyPlan.mapY,
            applyPlan.groupThing, 0, &sourceRemovalResult);
    }
    if (applyPlan.shouldClearGroupNext &&
        applyPlan.groupIndex >= 0 &&
        applyPlan.groupIndex < world->things->groupCount &&
        world->things->groups) {
        world->things->groups[applyPlan.groupIndex].next =
            applyPlan.clearedNextThing;
        /* ReDMCSB GROUP.C F0189:760-761 clears GROUP.Next but leaves
         * GROUP.Slot as written by F0188's moves. Persist raw C04 for export. */
        orch_write_raw_group_compat(world->things, applyPlan.groupIndex);
    }
    /* ReDMCSB GROUP.C F0189 lines 759-766 retires ACTIVE_GROUP only while
     * the killed group is on the party's current map. The unlink, Next clear,
     * and F0181 event cleanup remain source-square operations even off-map. */
    if (applyPlan.shouldRemoveActiveGroupState &&
        applyPlan.mapIndex == world->partyMapIndex) {
        orch_remove_active_group_state_compat(world, applyPlan.groupIndex);
    }
    if (applyPlan.shouldDeleteGroupEvents) {
        orch_cmd_attack_cleanup_f0190_killed_all_events_compat(
            world, applyPlan.mapIndex, applyPlan.mapX, applyPlan.mapY);
    }
}

static int orch_square_first_thing_list_index_compat(
    const struct DungeonDatState_Compat* dungeon,
    int mapIndex,
    int mapX,
    int mapY);

static int orch_cmd_attack_find_group_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int* outGroupIndex)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;

    if (outGroupIndex) *outGroupIndex = -1;
    if (!world || !world->dungeon || !world->things ||
        !world->things->squareFirstThings) {
        return 0;
    }

    /* GROUP.C F0177:123-147 -> F0175 -> DUNGEON.C F0161: a native
     * unflagged square owns END, never its compact insertion neighbour.
     * Preserve the explicit dense-table adapter for legacy unit worlds. */
    if (world->dungeon->columnsCumulativeSquareFirstThingCount &&
        world->dungeon->dungeonColumnCount > 0) {
        thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            world->dungeon, world->things, mapIndex, mapX, mapY);
    } else {
        sftIndex = orch_square_first_thing_list_index_compat(
            world->dungeon, mapIndex, mapX, mapY);
        if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount)
            return 0;
        thing = world->things->squareFirstThings[sftIndex];
    }
    /* Four type bits and ten row-index bits bound all distinct physical
     * identities. A legitimate structural prefix may exceed64 records;
     * malformed loops terminate without inventing a target. */
    while (thing != THING_NONE && thing != THING_ENDOFLIST &&
           safety++ < (1 << 14)) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_GROUP &&
            index >= 0 && index < world->things->groupCount) {
            if (outGroupIndex) *outGroupIndex = index;
            return 1;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    return 0;
}

/* ReDMCSB GROUP.C F0209:2173-2185 reaches MOVESENS.C F0267 only after
 * F0202 has selected a legal LoS/target step.  A Firestaff-side record
 * capacity failure must therefore leave that source C04 chain untouched:
 * F0267 did not complete, so F0209 does not commit its active-group move.
 * Keep the exact predecessor/successor pair so rollback preserves record
 * order instead of reinserting the group at the square head. */
struct OrchThingUnlinkReceipt_Compat {
    int valid;
    int sourceFirstThingIndex;
    int sourceMapIndex, sourceMapX, sourceMapY;
    int sourceRowRemoved;
    unsigned short thing;
    unsigned short previousThing;
    unsigned short nextThing;
};

static int orch_unlink_thing_from_square_with_receipt_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short thingToUnlink,
    struct OrchThingUnlinkReceipt_Compat* outReceipt)
{
    int sftIndex;
    unsigned short thing;
    unsigned short previous = THING_NONE;
    unsigned short target = (unsigned short)(thingToUnlink & 0x3FFFu);
    /* ReDMCSB DUNGEON.C F0164:1909-1917 searches the actual list.
     * Four type bits plus ten index bits identify each physical Thing.
     * Cells do not create another row. This derived finite bound also
     * supports legacy typed-only pools whose raw counts are absent. */
    enum { BARE_THING_CAPACITY = 1 << 14 };
    int safety = 0;

    if (outReceipt) memset(outReceipt, 0, sizeof(*outReceipt));
    if (!world || !world->dungeon || !world->things || !outReceipt ||
        thingToUnlink == THING_NONE || thingToUnlink == THING_ENDOFLIST) {
        return 0;
    }
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    thing = world->things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < BARE_THING_CAPACITY) {
        unsigned short nextThing = orch_next_thing_compat(world->things, thing);
        if ((unsigned short)(thing & 0x3FFFu) == target) {
            /* DUNGEON.C F0164:1888-1903 removes a sole owner's compact
             * row, clears THING_LIST_PRESENT and decrements later columns.
             * Keeping an empty flagged row here exhausts the fixed table
             * during normal creature movement. Retain coordinates so a
             * rejected destination can reinsert that exact source row. */
            if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
                if (!orch_unlink_thing_from_list_receipts_pc34(world,
                        thing, THING_ENDOFLIST, mapIndex, mapX, mapY)) return 0;
                outReceipt->sourceRowRemoved = previous == THING_NONE && nextThing == THING_ENDOFLIST;
            } else if (previous == THING_NONE && nextThing == THING_ENDOFLIST &&
                world->dungeon->columnsCumulativeSquareFirstThingCount &&
                world->dungeon->dungeonColumnCount > 0) {
                if (!orch_unlink_thing_from_list_receipts_pc34(world, thing, THING_ENDOFLIST,
                        mapIndex, mapX, mapY)) return 0;
                outReceipt->sourceRowRemoved = 1;
            } else if (previous == THING_NONE) {
                world->things->squareFirstThings[sftIndex] = nextThing;
            } else if (!orch_set_next_thing_compat(world->things, previous, nextThing)) {
                return 0;
            }
            if (!orch_set_next_thing_compat(world->things, thingToUnlink,
                                            THING_ENDOFLIST)) {
                return 0;
            }
            outReceipt->valid = 1;
            outReceipt->sourceFirstThingIndex = sftIndex;
            outReceipt->sourceMapIndex = mapIndex;
            outReceipt->sourceMapX = mapX;
            outReceipt->sourceMapY = mapY;
            /* Preserve the physical Thing's cell bits as well as identity. */
            outReceipt->thing = thing;
            outReceipt->previousThing = previous;
            outReceipt->nextThing = nextThing;
            return 1;
        }
        previous = thing;
        thing = nextThing;
    }
    return 0;
}

static int orch_restore_unlinked_thing_receipt_compat(
    struct GameWorld_Compat* world,
    const struct OrchThingUnlinkReceipt_Compat* receipt)
{
    if (!world || !world->things || !receipt || !receipt->valid) return 0;
    if (receipt->sourceRowRemoved) {
        /* F0163:1801-1833 restores sorted compact placement and subsequent
         * column offsets; no stale pre-compaction SFT index is reused. */
        return orch_link_thing_to_list_receipts_pc34(world, receipt->thing, THING_ENDOFLIST,
            receipt->sourceMapIndex, receipt->sourceMapX, receipt->sourceMapY);
    }
    if (receipt->sourceFirstThingIndex < 0 ||
        receipt->sourceFirstThingIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        struct OrchProjectileReceiptSetPc34 before;
        int ok, sourceIndex = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(world->dungeon,
            receipt->sourceMapIndex, receipt->sourceMapX, receipt->sourceMapY);
        /* Restore precisely the removed middle/head link. Reject a changed
         * successor instead of overwriting another nested source insertion. */
        if (sourceIndex < 0 || sourceIndex >= world->things->squareFirstThingCount ||
            F0512_DUNGEON_GetThingNext_Compat(world->things, receipt->thing) != THING_ENDOFLIST ||
            (receipt->previousThing == THING_NONE
                ? world->things->squareFirstThings[sourceIndex] != receipt->nextThing
                : F0512_DUNGEON_GetThingNext_Compat(world->things, receipt->previousThing) != receipt->nextThing)) {
            world->pc34NativeTimelineFault = 1;
            return 0;
        }
        if (!orch_projectile_receipt_set_snapshot_pc34(world, &before)) return 0;
        ok = orch_set_next_thing_compat(world->things, receipt->thing, receipt->nextThing);
        if (ok) {
            if (receipt->previousThing == THING_NONE)
                world->things->squareFirstThings[sourceIndex] = receipt->thing;
            else ok = orch_set_next_thing_compat(world->things, receipt->previousThing, receipt->thing);
        }
        if (ok) ok = orch_projectile_receipt_set_restore_unlink_progress_pc34(world, &before,
            receipt->thing, receipt->previousThing, receipt->nextThing);
        if (!ok) world->pc34NativeTimelineFault = 1;
        orch_projectile_receipt_set_dispose_pc34(&before);
        return ok;
    }
    if (!orch_set_next_thing_compat(
            world->things, receipt->thing, receipt->nextThing)) {
        return 0;
    }
    if (receipt->previousThing == THING_NONE) {
        world->things->squareFirstThings[receipt->sourceFirstThingIndex] =
            receipt->thing;
        return 1;
    }
    return orch_set_next_thing_compat(
        world->things, receipt->previousThing, receipt->thing);
}

static int orch_cmd_attack_first_living_creature_compat(
    const struct DungeonGroup_Compat* group)
{
    int i;
    if (!group) return -1;
    for (i = 0; i <= (int)group->count && i < 4; ++i) {
        if (group->health[i] > 0) return i;
    }
    return -1;
}

static int orch_cmd_attack_f0177_creature_slot_compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int groupIndex,
    int groupMapX,
    int groupMapY)
{
    const struct DungeonGroup_Compat* group;
    DM1_MeleeF0177TargetCreatureInputPc34 in;
    DM1_MeleeF0177TargetCreaturePlanPc34 plan;
    int i;

    if (!world || !world->things || !world->things->groups) return -1;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return -1;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return -1;

    group = &world->things->groups[groupIndex];
    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.groupCount = (int)group->count;
    in.groupCells = (int)group->cells;
    in.groupDirection = (int)group->direction;
    in.creatureSize = 0;
    {
        const struct CreatureBehaviorProfile_Compat* profile =
            F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, (int)group->creatureType);
        if (profile) {
            in.creatureSize = (int)(profile->attributes & DM1_ATTR_SIZE_MASK);
        }
    }
    for (i = 0; i <= (int)group->count && i < 4; ++i) {
        in.creatureHealth[i] = (int)group->health[i];
    }
    in.championCell = (int)(world->party.champions[championIndex].cell & 3);
    if (!F0229_DM1_GROUP_SetOrderedCellsToAttack_Compat(
            in.orderedCells, groupMapX, groupMapY,
            world->party.mapX, world->party.mapY,
            (unsigned int)in.championCell, &world->masterRng)) {
        return -1;
    }
    in.hasOrderedCells = 1;

    if (!dm1_v1_melee_target_creature_plan_f0177_pc34(&in, &plan) ||
        !plan.valid) {
        return -1;
    }
    return plan.selectedCreatureIndex;
}

static int orch_cmd_attack_champion_reach_blocked_f0407_compat(
    const struct GameWorld_Compat* world,
    int championIndex,
    int targetDirection)
{
    DM1_MeleeReachGateInputPc34 in;
    DM1_MeleeReachGatePlanPc34 plan;
    const struct ChampionState_Compat* champion;
    int i;

    if (!world) return 0;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.championIndex = championIndex;
    in.championPresent = champion->present;
    in.championCurrentHealth = champion->hp.current;
    in.championCell = (int)champion->cell;
    in.targetDirection = targetDirection;
    in.partyChampionCount = CHAMPION_MAX_PARTY;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        const struct ChampionState_Compat* other = &world->party.champions[i];
        in.otherChampionPresent[i] = other->present;
        in.otherChampionCurrentHealth[i] = other->hp.current;
        in.otherChampionCell[i] = (int)other->cell;
    }
    return dm1_v1_melee_reach_gate_plan_f0402_pc34(&in, &plan) &&
           plan.valid && plan.blocked;
}

static int orch_cmd_attack_disrupt_material_blocked_f0407_compat(
    const struct GameWorld_Compat* world,
    int actionIndex,
    int groupIndex)
{
    DM1_MeleeDisruptMaterialGateInputPc34 in;
    DM1_MeleeDisruptMaterialGatePlanPc34 plan;
    const struct CreatureBehaviorProfile_Compat* profile;
    int creatureType;

    if (!world || !world->things) return 0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;

    creatureType = world->things->groups[groupIndex].creatureType;
    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, creatureType);
    if (!profile) return 0;

    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.actionIndex = actionIndex;
    in.targetCreatureAttributes = profile->attributes;
    return dm1_v1_melee_disrupt_material_gate_plan_f0402_pc34(&in, &plan) &&
           plan.valid && plan.blocked;
}

static int orch_cmd_attack_resolve_target_compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    const DM1_MeleeF0402CommandDecodePlanPc34* decodePlan,
    int nativeMeleePc34,
    int* outGroupIndex,
    int* outCreatureIndex)
{
    int groupIndex;
    int creatureIndex;

    if (outGroupIndex) *outGroupIndex = -1;
    if (outCreatureIndex) *outCreatureIndex = -1;
    if (!world || !input || !decodePlan || !world->things) return 0;

    groupIndex = decodePlan->directGroupIndex;
    creatureIndex = decodePlan->directCreatureIndex;
    if (decodePlan->requestedAutoTarget) {
        if (!orch_cmd_attack_find_group_on_square_compat(
                world, decodePlan->targetMapIndex, decodePlan->targetMapX,
                decodePlan->targetMapY, &groupIndex)) {
            return 0;
        }
    }

    if (groupIndex < 0 || groupIndex >= world->things->groupCount ||
        !world->things->groups) {
        return 0;
    }
    if (nativeMeleePc34) {
        /* Admit the same genuine raw C04/SFT/current-map active owner used
         * by its later C31, before F0177/F0229 consumes source RNG. Raw cell5
         * can encode an active slot, so never compare it with decoded cells. */
        if (!F0890b_ORCH_AdmitF0231ReactionSource_Compat(world,groupIndex,
                decodePlan->targetMapIndex,decodePlan->targetMapX,decodePlan->targetMapY)) return 0;
        const struct DungeonGroup_Compat* group=&world->things->groups[groupIndex];
        const unsigned char* raw=world->things->rawThingData[THING_TYPE_GROUP]+groupIndex*16;
        if (group->count>3 || ((r_u16(raw+14)>>5)&3)!=group->count) return 0;
        for (int creature=0;creature<=group->count;++creature)
            if (r_u16(raw+6+creature*2)!=group->health[creature]) return 0;
    }
    if (decodePlan->requestedAutoCreature) {
        creatureIndex = orch_cmd_attack_f0177_creature_slot_compat(
            world, (int)input->commandArg1, groupIndex,
            decodePlan->targetMapX, decodePlan->targetMapY);
        if (creatureIndex < 0 ||
            creatureIndex > (int)world->things->groups[groupIndex].count) {
            return 0;
        }
    } else if (
        creatureIndex < 0 || creatureIndex > (int)world->things->groups[groupIndex].count) {
        return 0;
    }
    if (creatureIndex < 0) return 0;

    if (outGroupIndex) *outGroupIndex = groupIndex;
    if (outCreatureIndex) *outCreatureIndex = creatureIndex;
    return 1;
}

static int orch_square_first_thing_list_index_compat(
    const struct DungeonDatState_Compat* dungeon,
    int mapIndex,
    int mapX,
    int mapY)
{
    const struct DungeonMapDesc_Compat* map;
    int sftIndex = 0;
    int m;
    int squareIndex;
    if (!dungeon || !dungeon->tilesLoaded || !dungeon->tiles || !dungeon->maps) return -1;
    if (mapIndex < 0 || mapIndex >= (int)dungeon->header.mapCount) return -1;
    map = &dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= map->width || mapY < 0 || mapY >= map->height) return -1;
    for (m = 0; m < mapIndex; ++m) {
        int i;
        int count = dungeon->maps[m].width * dungeon->maps[m].height;
        if (!dungeon->tiles[m].squareData) return -1;
        for (i = 0; i < count; ++i) {
            if (dungeon->tiles[m].squareData[i] & DUNGEON_SQUARE_MASK_THING_LIST) ++sftIndex;
        }
    }
    squareIndex = mapX * map->height + mapY;
    if (!dungeon->tiles[mapIndex].squareData) return -1;
    {
        int i;
        for (i = 0; i < squareIndex; ++i) {
            if (dungeon->tiles[mapIndex].squareData[i] & DUNGEON_SQUARE_MASK_THING_LIST) ++sftIndex;
        }
    }
    return sftIndex;
}

static void orch_projectile_step_compat(int direction, int* dx, int* dy)
{
    if (!dx || !dy) return;
    switch (direction & 3) {
        case 0: *dx = 0;  *dy = -1; break;
        case 1: *dx = 1;  *dy = 0;  break;
        case 2: *dx = 0;  *dy = 1;  break;
        case 3: *dx = -1; *dy = 0;  break;
        default: *dx = 0; *dy = 0;  break;
    }
}

static int orch_read_square_byte_compat(
    const struct DungeonDatState_Compat* dungeon,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned char* outSquare)
{
    const struct DungeonMapDesc_Compat* map;
    const struct DungeonMapTiles_Compat* tiles;
    if (outSquare) *outSquare = 0;
    if (!dungeon || !dungeon->tilesLoaded || !dungeon->maps || !dungeon->tiles) return 0;
    if (mapIndex < 0 || mapIndex >= (int)dungeon->header.mapCount) return 0;
    map = &dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= (int)map->width ||
        mapY < 0 || mapY >= (int)map->height) return 0;
    tiles = &dungeon->tiles[mapIndex];
    if (!tiles->squareData) return 0;
    if (outSquare) {
        *outSquare = tiles->squareData[(mapX * (int)map->height) + mapY];
    }
    return 1;
}

static int orch_f0200_closed_door_blocks_view_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned char squareByte)
{
    const struct DungeonMapDesc_Compat* map;
    int doorIndex = -1;
    int doorSet;

    if ((squareByte & DUNGEON_SQUARE_MASK_TYPE) !=
        (DUNGEON_ELEMENT_DOOR << 5) ||
        ((squareByte & 0x07u) != 3u && (squareByte & 0x07u) != 4u)) {
        return 0;
    }
    if (!world || !world->dungeon || !world->dungeon->maps ||
        mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount) {
        return 1;
    }

    /* ReDMCSB GROUP.C F0197 lines 1200-1207 asks the active map's
     * DoorInfo whether a three-quarter or closed door is see-through.
     * DUNGEON.C lines 560-565 defines Portcullis (0) and Ra (3) as the
     * two see-through DM1 door types. */
    map = &world->dungeon->maps[mapIndex];
    if (orch_cmd_attack_find_door_on_square_compat(
            world, mapIndex, mapX, mapY, &doorIndex) &&
        doorIndex >= 0 && world->things && world->things->doors &&
        doorIndex < world->things->doorCount) {
        doorSet = world->things->doors[doorIndex].type ? map->doorSet1
                                                        : map->doorSet0;
        return (doorSet & 3) != 0 && (doorSet & 3) != 3;
    }
    return 1;
}

static int orch_f0199_square_blocks_view_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY)
{
    unsigned char squareByte;
    int squareType;

    if (!orch_read_square_byte_compat(
            world ? world->dungeon : NULL, mapIndex, mapX, mapY,
            &squareByte)) {
        return 1;
    }
    squareType = (squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    /* ReDMCSB GROUP.C F0197 lines 1191-1207: walls, closed fakewalls,
     * and opaque three-quarter/closed doors stop creature sight. */
    return squareType == DUNGEON_ELEMENT_WALL ||
           (squareType == DUNGEON_ELEMENT_FAKEWALL &&
            !(squareByte & 0x04u)) ||
           orch_f0200_closed_door_blocks_view_compat(
               world, mapIndex, mapX, mapY, squareByte);
}

/* GROUP.C F0198 differs from F0197 only at its blockers: doors and imaginary
 * fake walls do not stop smell.  This reads the loaded raw square on every
 * F0199 step; absent/unsupported data remains blocking. */
static int orch_f0198_square_blocks_smell_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY)
{
    unsigned char squareByte;
    int squareType;

    if (!orch_read_square_byte_compat(
            world ? world->dungeon : NULL, mapIndex, mapX, mapY,
            &squareByte)) {
        return 1;
    }
    squareType = (squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    return squareType == DUNGEON_ELEMENT_WALL ||
           (squareType == DUNGEON_ELEMENT_FAKEWALL &&
            !(squareByte & 0x04u) && !(squareByte & 0x01u));
}

static int orch_f0198_square_blocks_smell_callback_compat(
    int mapX, int mapY, void* context)
{
    const struct GameWorld_Compat* world =
        (const struct GameWorld_Compat*)context;
    if (!world) return 1;
    return orch_f0198_square_blocks_smell_compat(
        world, world->party.mapIndex, mapX, mapY);
}

static uint32_t orch_party_scent_fingerprint_compat(
    const DM1_V1_NeedsScentListPc34Compat* scents)
{
    uint32_t hash = 2166136261u;
    uint16_t index;
    if (!scents) return 0;
#define ORCH_SCENT_FNV_BYTE(value) \
    do { hash ^= (uint8_t)(value); hash *= 16777619u; } while (0)
    ORCH_SCENT_FNV_BYTE(scents->count);
    ORCH_SCENT_FNV_BYTE(scents->count >> 8);
    ORCH_SCENT_FNV_BYTE(scents->firstScentIndex);
    ORCH_SCENT_FNV_BYTE(scents->firstScentIndex >> 8);
    ORCH_SCENT_FNV_BYTE(scents->lastScentIndex);
    ORCH_SCENT_FNV_BYTE(scents->lastScentIndex >> 8);
    for (index = 0; index < scents->count; ++index) {
        const DM1_V1_NeedsScentPc34Compat* scent = &scents->entries[index];
        ORCH_SCENT_FNV_BYTE(scent->mapX);
        ORCH_SCENT_FNV_BYTE(scent->mapX >> 8);
        ORCH_SCENT_FNV_BYTE(scent->mapY);
        ORCH_SCENT_FNV_BYTE(scent->mapY >> 8);
        ORCH_SCENT_FNV_BYTE(scent->mapIndex);
        ORCH_SCENT_FNV_BYTE(scent->mapIndex >> 8);
        ORCH_SCENT_FNV_BYTE(scent->strength);
    }
#undef ORCH_SCENT_FNV_BYTE
    return hash;
}

int F0890d_ORCH_PublishPartyScentReceipt_Compat(
    struct GameWorld_Compat* world,
    const DM1_V1_NeedsScentListPc34Compat* sourceScents,
    uint32_t sourceFingerprint)
{
    uint16_t index;

    if (!world || !sourceScents || !world->dungeon ||
        sourceScents->count == 0 ||
        sourceScents->count > DM1_V1_NEEDS_SCENT_CAPACITY ||
        sourceScents->firstScentIndex > sourceScents->count ||
        sourceScents->lastScentIndex > sourceScents->count ||
        sourceFingerprint == 0 ||
        orch_party_scent_fingerprint_compat(sourceScents) != sourceFingerprint) {
        return 0;
    }
    for (index = 0; index < sourceScents->count; ++index) {
        const DM1_V1_NeedsScentPc34Compat* scent = &sourceScents->entries[index];
        const struct DungeonMapDesc_Compat* map;
        if (scent->strength == 0 ||
            scent->mapIndex >= world->dungeon->header.mapCount) {
            return 0;
        }
        map = &world->dungeon->maps[scent->mapIndex];
        if (scent->mapX >= map->width || scent->mapY >= map->height) return 0;
    }
    world->pc34PartyScentReceipt = *sourceScents;
    world->pc34PartyScentReceiptFingerprint = sourceFingerprint;
    world->pc34PartyScentReceiptValid = 1;
    return 1;
}

int F0890d_ORCH_PublishCurrentPartyScents_Compat(
    struct GameWorld_Compat* world,
    const DM1_V1_NeedsScentListPc34Compat* sourceScents)
{
    if (!sourceScents) return 0;
    return F0890d_ORCH_PublishPartyScentReceipt_Compat(world, sourceScents,
        orch_party_scent_fingerprint_compat(sourceScents));
}

int F0890e_ORCH_BuildGroupSmellDirectionPlan_Compat(
    struct GameWorld_Compat* world,
    const struct DM1GroupBehaviorContext_Compat* context,
    struct DM1GroupSmellDirectionPlan_Compat* outPlan)
{
    struct DM1GroupBehaviorContext_Compat sourceContext;
    struct DM1GroupScent_Compat scent;
    const struct DM1GroupScent_Compat* scentPtr = NULL;
    int scentOrdinal;

    if (!world || !context || !outPlan || !world->dungeon ||
        context->currentMapIndex != world->party.mapIndex ||
        context->partyMapIndex != world->party.mapIndex) {
        return 0;
    }
    memset(&sourceContext, 0, sizeof(sourceContext));
    memset(&scent, 0, sizeof(scent));
    sourceContext = *context;
    sourceContext.isSmellSquareBlocked =
        orch_f0198_square_blocks_smell_callback_compat;
    sourceContext.smellBlockerContext = world;

    if (world->pc34PartyScentReceiptValid &&
        orch_party_scent_fingerprint_compat(&world->pc34PartyScentReceipt) ==
            world->pc34PartyScentReceiptFingerprint) {
        scentOrdinal = DM1_V1_Needs_GetScentOrdinalPc34Compat(
            &world->pc34PartyScentReceipt,
            (uint16_t)context->currentMapIndex,
            (uint16_t)context->currentGroupMapX,
            (uint16_t)context->currentGroupMapY);
        if (scentOrdinal > 0) {
            const DM1_V1_NeedsScentPc34Compat* entry;
            const DM1_V1_NeedsScentPc34Compat* next;
            /* CHAMPION.C F0315:1436-1447 returns index+1. GROUP.C
             * F0201:1445-1452 takes strength[ordinal-1], but follows the
             * NEXT trail entry Scents[ordinal], not the group's own square.
             * A receipt without that next owner cannot prove native bytes;
             * reject boundedly rather than replaying uninitialized/OOB data. */
            if (scentOrdinal >= (int)world->pc34PartyScentReceipt.count) {
                memset(outPlan, 0, sizeof(*outPlan));
                return 0;
            }
            entry = &world->pc34PartyScentReceipt.entries[scentOrdinal - 1];
            next = &world->pc34PartyScentReceipt.entries[scentOrdinal];
            scent.present = 1;
            scent.strength = entry->strength;
            scent.mapX = next->mapX;
            scent.mapY = next->mapY;
            scentPtr = &scent;
        }
    }
    return F0819c_DM1_GROUP_BuildSmelledPartyDirectionPlanWithRoute_Compat(
        &sourceContext, scentPtr, &world->masterRng, outPlan);
}

/* ReDMCSB GROUP.C F0199 lines 1239-1320.  This is deliberately not a
 * generic Bresenham walk: equal-axis paths test both orthogonal corners,
 * while non-equal paths retain F0199's fixed-point tie behavior. */
static int orch_f0199_distance_between_unblocked_squares_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY)
{
    int distanceX;
    int distanceY;
    int pathMapX;
    int pathMapY;
    int xAxisStep;
    int yAxisStep;
    int largestAxisDistance;
    int valueA;
    int valueB;
    int valueC;
    int distanceXSmallerThanDistanceY;
    int distanceXEqualsDistanceY;
    int distance;

    distance = abs(sourceMapX - destinationMapX) +
               abs(sourceMapY - destinationMapY);
    if (distance <= 1) return 1;

    distanceX = abs(destinationMapX - sourceMapX);
    distanceY = abs(destinationMapY - sourceMapY);
    distanceXSmallerThanDistanceY = distanceX < distanceY;
    distanceXEqualsDistanceY = distanceX == distanceY;
    pathMapX = destinationMapX;
    pathMapY = destinationMapY;
    xAxisStep = (pathMapX - sourceMapX) > 0 ? -1 : 1;
    yAxisStep = (pathMapY - sourceMapY) > 0 ? -1 : 1;

    largestAxisDistance = distanceXSmallerThanDistanceY
        ? pathMapY - sourceMapY : pathMapX - sourceMapX;
    valueC = largestAxisDistance != 0
        ? ((distanceXSmallerThanDistanceY
                ? pathMapX - sourceMapX : pathMapY - sourceMapY) * 64) /
              largestAxisDistance
        : 0x80;

    do {
        if (distanceXEqualsDistanceY) {
            if ((orch_f0199_square_blocks_view_compat(
                     world, mapIndex, pathMapX + xAxisStep, pathMapY) &&
                 orch_f0199_square_blocks_view_compat(
                     world, mapIndex, pathMapX, pathMapY + yAxisStep)) ||
                orch_f0199_square_blocks_view_compat(
                    world, mapIndex, pathMapX += xAxisStep,
                    pathMapY += yAxisStep)) {
                return 0;
            }
        } else {
            int candidateXAxis;
            int candidateYAxis;

            largestAxisDistance = distanceXSmallerThanDistanceY
                ? pathMapY - sourceMapY : pathMapX + xAxisStep - sourceMapX;
            candidateXAxis = largestAxisDistance != 0
                ? ((distanceXSmallerThanDistanceY
                        ? pathMapX + xAxisStep - sourceMapX
                        : pathMapY - sourceMapY) * 64) / largestAxisDistance
                : 0x80;
            valueA = abs(candidateXAxis - valueC);

            largestAxisDistance = distanceXSmallerThanDistanceY
                ? pathMapY + yAxisStep - sourceMapY : pathMapX - sourceMapX;
            candidateYAxis = largestAxisDistance != 0
                ? ((distanceXSmallerThanDistanceY
                        ? pathMapX - sourceMapX
                        : pathMapY + yAxisStep - sourceMapY) * 64) /
                      largestAxisDistance
                : 0x80;
            valueB = abs(candidateYAxis - valueC);

            if (valueA < valueB) pathMapX += xAxisStep;
            else pathMapY += yAxisStep;

            if (orch_f0199_square_blocks_view_compat(
                    world, mapIndex, pathMapX, pathMapY) &&
                (valueA != valueB ||
                 orch_f0199_square_blocks_view_compat(
                     world, mapIndex, pathMapX += xAxisStep,
                     pathMapY -= yAxisStep))) {
                return 0;
            }
        }
    } while (abs(pathMapX - sourceMapX) + abs(pathMapY - sourceMapY) > 1);

    return distance;
}

static int orch_f0200_get_distance_to_visible_party_compat(
    struct GameWorld_Compat* world,
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DungeonGroup_Compat* group)
{
    struct DungeonViewLight_Compat dungeonLight;
    int dx;
    int dy;
    int distance;
    int direction;
    int sightRange;
    if (!world || !ctx || !group || !world->dungeon ||
        ctx->currentMapIndex != ctx->partyMapIndex) {
        return 0;
    }
    dx = ctx->partyMapX - ctx->currentGroupMapX;
    dy = ctx->partyMapY - ctx->currentGroupMapY;
    distance = abs(dx) + abs(dy);

    direction = (int)group->direction & 3;
    if (!(ctx->creatureInfo.attributes & DM1_ATTR_SIDE_ATTACK) &&
        !F0227_DM1_GROUP_IsDestinationVisibleFromSource_Compat(
            direction, ctx->currentGroupMapX, ctx->currentGroupMapY,
            ctx->partyMapX, ctx->partyMapY)) {
        return 0;
    }

    /* ReDMCSB GROUP.C F0200 lines 1367-1405: PC34 first applies the
     * invisibility hard gate, then dims ordinary sight by the current
     * dungeon-view palette. Adjacent detection retains the source's bounded
     * random awareness exception, so this path advances only masterRng. */
    sightRange = DM1_SIGHT_RANGE(ctx->creatureInfo.ranges);
    if (world->magic.event71CountInvisibility > 0 &&
        !(ctx->creatureInfo.attributes & DM1_ATTR_SEE_INVISIBLE)) {
        sightRange = -10;
    } else if (!(ctx->creatureInfo.attributes & DM1_ATTR_NIGHT_VISION)) {
        memset(&dungeonLight, 0, sizeof(dungeonLight));
        if (F0890b_ORCH_ComputeDungeonViewLight_Compat(world, &dungeonLight)) {
            sightRange -= dungeonLight.paletteIndex >> 1;
        }
    }
    if (distance > sightRange) {
        if (distance == 1) {
            sightRange += F0732_COMBAT_RngRandom_Compat(
                              &world->masterRng,
                              DM1_XXX_RANGE(ctx->creatureInfo.ranges) + 1) +
                          F0732_COMBAT_RngRandom_Compat(
                              &world->masterRng,
                              DM1_SMELL_RANGE(ctx->creatureInfo.ranges) + 1);
            if (F0732_COMBAT_RngRandom_Compat(&world->masterRng, 8) == 0) {
                sightRange += F0732_COMBAT_RngRandom_Compat(
                    &world->masterRng, 1) + 5;
            }
        }
        if (distance > sightRange +
                           F0732_COMBAT_RngRandom_Compat(
                               &world->masterRng, 8) - 3) {
            return 0;
        }
    }

    return orch_f0199_distance_between_unblocked_squares_compat(
        world, ctx->currentMapIndex, ctx->currentGroupMapX,
        ctx->currentGroupMapY, ctx->partyMapX, ctx->partyMapY);
}

int F0890c_ORCH_GetGroupVisibleDistance_Compat(
    struct GameWorld_Compat* world,
    const struct DM1GroupBehaviorContext_Compat* context,
    const struct DungeonGroup_Compat* group)
{
    return orch_f0200_get_distance_to_visible_party_compat(
        world, context, group);
}

struct OrchF0200ViewRouteContext_Compat {
    const struct GameWorld_Compat* world;
    int mapIndex;
};

static int orch_f0200_view_square_blocked_callback_compat(
    int mapX, int mapY, void* opaque)
{
    const struct OrchF0200ViewRouteContext_Compat* context =
        (const struct OrchF0200ViewRouteContext_Compat*)opaque;
    if (!context || !context->world) return 1;
    return orch_f0199_square_blocks_view_compat(
        context->world, context->mapIndex, mapX, mapY);
}

int F0890f_ORCH_GetActiveGroupVisibleDistance_Compat(
    struct GameWorld_Compat* world,
    const struct DM1GroupBehaviorContext_Compat* context,
    const struct DM1ActiveGroup_Compat* activeGroup)
{
    struct DM1GroupBehaviorContext_Compat sourceContext;
    struct OrchF0200ViewRouteContext_Compat routeContext;
    struct DungeonViewLight_Compat dungeonLight;
    int distance = 0;

    if (!world || !context || !activeGroup || !world->dungeon ||
        context->currentMapIndex != context->partyMapIndex) {
        return 0;
    }
    sourceContext = *context;
    routeContext.world = world;
    routeContext.mapIndex = context->currentMapIndex;
    sourceContext.isViewSquareBlocked =
        orch_f0200_view_square_blocked_callback_compat;
    sourceContext.viewBlockerContext = &routeContext;
    sourceContext.partyInvisibilityEventCount =
        world->magic.event71CountInvisibility;
    if (!(sourceContext.creatureInfo.attributes & DM1_ATTR_NIGHT_VISION)) {
        memset(&dungeonLight, 0, sizeof(dungeonLight));
        if (F0890b_ORCH_ComputeDungeonViewLight_Compat(world, &dungeonLight)) {
            sourceContext.dungeonViewPaletteIndex = dungeonLight.paletteIndex;
        }
    }
    if (!F0818a_DM1_GROUP_GetDistanceToVisiblePartyWithRoute_Compat(
            &sourceContext, activeGroup, -1, &world->masterRng, &distance)) {
        return 0;
    }
    return distance;
}

static int orch_cmd_attack_find_door_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int* outDoorIndex)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;

    if (outDoorIndex) *outDoorIndex = -1;
    if (!world || !world->dungeon || !world->things ||
        !world->things->squareFirstThings || !world->things->doors) {
        return 0;
    }

    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) {
        return 0;
    }

    thing = world->things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_DOOR &&
            index >= 0 && index < world->things->doorCount) {
            if (outDoorIndex) *outDoorIndex = index;
            return 1;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    return 0;
}

static int orch_cmd_attack_door_defense_pc34_compat(
    const struct GameWorld_Compat* world,
    const struct DungeonDoor_Compat* door)
{
    int doorSet;
    int doorInfoIndex;
    static const unsigned char s_i34_door_defense[4] = {
        110, 42, 230, 255
    };

    if (!door || !world || !world->dungeon || !world->dungeon->maps) {
        return 255;
    }
    if (world->party.mapIndex < 0 ||
        world->party.mapIndex >= (int)world->dungeon->header.mapCount) {
        return 255;
    }
    doorSet = door->type ? world->dungeon->maps[world->party.mapIndex].doorSet1
                         : world->dungeon->maps[world->party.mapIndex].doorSet0;
    doorInfoIndex = doorSet & 3;
    /* ReDMCSB DUNGEON.C G0254_as_Graphic559_DoorInfo lines 560-566:
     * portcullis=110, wooden=42, iron=230, Ra=255.  F0174 copies the
     * active map's two door sets into G0275 before F0232 compares Defense. */
    return (int)s_i34_door_defense[doorInfoIndex];
}

static int orch_set_door_state_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int doorState)
{
    const struct DungeonMapDesc_Compat* map;
    struct DungeonMapTiles_Compat* tiles;
    int squareIndex;
    int squareByte;

    if (!world || !world->dungeon || !world->dungeon->maps ||
        !world->dungeon->tiles) {
        return 0;
    }
    if (mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount) {
        return 0;
    }
    map = &world->dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= (int)map->width ||
        mapY < 0 || mapY >= (int)map->height) {
        return 0;
    }
    tiles = &world->dungeon->tiles[mapIndex];
    if (!tiles->squareData) return 0;

    squareIndex = (mapX * (int)map->height) + mapY;
    squareByte = (int)tiles->squareData[squareIndex];
    if (((squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
        DUNGEON_ELEMENT_DOOR) {
        return 0;
    }
    tiles->squareData[squareIndex] =
        (unsigned char)((squareByte & ~0x07) | (doorState & 0x07));
    return 1;
}

static int orch_f0245_f0248_door_source_bound_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY)
{
    const struct DungeonDoor_Compat* door;
    const unsigned char* raw;
    unsigned short bits;
    int doorIndex = -1;

    if (!world || !world->things || !world->things->loaded ||
        !orch_cmd_attack_find_door_on_square_compat(
            world, mapIndex, mapX, mapY, &doorIndex) ||
        doorIndex < 0 || doorIndex >= world->things->doorCount ||
        doorIndex >= world->things->thingCounts[THING_TYPE_DOOR]) {
        return 0;
    }
    raw = dm1_v1_dungeon_get_thing_data_pc34(
        world->things, orch_make_thing_ref_compat(THING_TYPE_DOOR, doorIndex));
    if (!raw) return 0;
    door = &world->things->doors[doorIndex];
    bits = (unsigned short)((unsigned short)raw[2] |
                            ((unsigned short)raw[3] << 8));
    return (unsigned short)((unsigned short)raw[0] |
                            ((unsigned short)raw[1] << 8)) == door->next &&
           (bits & 1u) == door->type &&
           ((bits >> 1) & 0x0fu) == door->ornamentOrdinal &&
           ((bits >> 5) & 1u) == door->vertical &&
           ((bits >> 6) & 1u) == door->button &&
           ((bits >> 7) & 1u) == door->magicDestructible &&
           ((bits >> 8) & 1u) == door->meleeDestructible;
}

/* Deliver only newly produced F0276 sound receipts in source order.
 * Existing local XP handling stays at its established owner boundary. */
static int orch_group_sensor_sounds_compat(struct GameWorld_Compat* world,
    const struct F0267ThingMoveResultPc34Compat* effects, int* cursor,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context)
{
    if (!context || !context->sourceSoundRuntime) return 1;
    if (!cursor || *cursor < 0 || effects->sensorReceiptCount < *cursor ||
        effects->sensorReceiptCount > F0267_SENSOR_RECEIPT_CAPACITY) return 0;
    for (; *cursor < effects->sensorReceiptCount; ++*cursor) {
        const struct F0267SensorReceiptPc34Compat* r = &effects->sensorReceipts[*cursor];
        if (r->kind == F0267_SENSOR_RECEIPT_SOUND &&
            !F0064_ORCH_RequestSourceSoundWithContext_Compat(world, r->value,
                1, r->mapIndex, r->mapX, r->mapY, result, context)) return 0;
    }
    return 1;
}

/* MOVESENS.C F0267:847-853: C01 at the actual destination before floor aftermath. */
static int orch_group_move_sound_compat(struct GameWorld_Compat* world,
    const struct DM1CreatureInfo_Compat* info, int map, int x, int y,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context)
{
    int sound;
    if (!context || !context->sourceSoundRuntime) return 1;
    sound = world->partyIsResting ? -1 :
        DM1_CreatureSound_MovementIndexForOrdinal(info->attackSoundOrdinal);
    return F0064_ORCH_RequestSourceSoundWithContext_Compat(
        world, sound, 1, map, x, y, result, context);
}
static void orch_group_move_observation_compat(struct TickResult_Compat* result,
    int index, int type, int x, int y, const DM1RuntimeContext_Compat* context)
{
    int before = result ? result->emissionCount : 0;
    emit(result, EMIT_CREATURE_MOVED, index, type, x, y);
    if (result && result->emissionCount > before && context && context->sourceSoundRuntime)
        result->emissions[before].reserved |= DM1_MOVE_EMISSION_SOUND_OWNED;
}

static int orch_f0249_move_group_first_square_thing_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* runtimeContext);

/* Shared party F0267 kernel: F0249 submits its physical source square;
 * GAMELOOP submits source(-1,0) after F0003. Both resolve the environment
 * before committing rotation, audio, scent and floor ownership. */
static int orch_f0267_party_environment_compat(
    struct GameWorld_Compat* world, int sourceMapIndex, int sourceX, int sourceY,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context)
{
    struct PostMoveResolution_Compat postMove;
    int sourceDirection = world->party.direction;

    memset(&postMove, 0, sizeof(postMove));
    if (F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
            world->dungeon, world->things, &world->party,
            world->gameTick, &postMove)) {
        world->party.mapIndex = postMove.finalMapIndex;
        world->party.mapX = postMove.finalMapX;
        world->party.mapY = postMove.finalMapY;
        (void)F0284_CHAMPION_SetPartyDirection_Compat(
            &world->party, postMove.finalDirection);
        for (int hop = 0; hop < postMove.teleporterAudibleCount; ++hop)
            emit(result, EMIT_SOUND_REQUEST_IMMEDIATE, DM1_SND_BUZZ,
                postMove.teleporterAudibleHops[hop].mapX,
                postMove.teleporterAudibleHops[hop].mapY,
                postMove.teleporterAudibleHops[hop].mapIndex);
        /* F0267:752-760 suppresses a genuine unchanged
         * same-square result (including scope rejection). */
        if (sourceX < 0 || postMove.finalMapIndex != sourceMapIndex ||
            postMove.finalMapX != sourceX ||
             postMove.finalMapY != sourceY ||
             postMove.finalDirection != sourceDirection) {
            int sameSquare = sourceX >= 0 && postMove.finalMapIndex == sourceMapIndex &&
                postMove.finalMapX == sourceX &&
                postMove.finalMapY == sourceY;
            if (!sameSquare && context && context->partyMoveCommitted) {
                DM1PartyMoveReceipt_Compat receipt;
                receipt.sourceMapIndex = sourceMapIndex;
                receipt.sourceX = sourceX; receipt.sourceY = sourceY;
                receipt.destinationMapIndex = postMove.finalMapIndex;
                receipt.destinationX = postMove.finalMapX;
                receipt.destinationY = postMove.finalMapY;
                receipt.gameTick = world->gameTick;
                context->partyMoveCommitted(context->user, world, &receipt);
            }
            if (sourceX >= 0 && !orch_f0267_party_floor_pass_compat(world,
                    sourceMapIndex, sourceX, sourceY,
                    0, sameSquare, result, context)) return 0;
            if (!orch_f0267_party_clear_destination_group_compat(world,
                    postMove.finalMapIndex, postMove.finalMapX,
                    postMove.finalMapY, result)) return 0;
            if (postMove.finalMapIndex == sourceMapIndex) {
                if (!orch_f0267_party_floor_pass_compat(world,
                    postMove.finalMapIndex, postMove.finalMapX,
                    postMove.finalMapY, 1, sameSquare, result, context)) return 0;
            } else {
                /* F0267:818-822 defers destination addition
                 * until GAMELOOP's F0003/PARTY(-1) handoff. */
                world->newPartyMapIndex = postMove.finalMapIndex;
            }
        }
        for (int championIndex = 0;
             championIndex < CHAMPION_MAX_PARTY;
             ++championIndex) {
            int damage = postMove.championFallDamage[championIndex];
            if (damage > 0 &&
                world->party.champions[championIndex].present &&
                world->party.champions[championIndex].hp.current > 0) {
                int health = world->party.champions[championIndex].hp.current -
                             damage;
                world->party.champions[championIndex].hp.current =
                    (int16_t)(health > 0 ? health : 0);
            }
        }
    }
    return 1;
}

/* Native C05..C10 square effects extracted by F0261. */
static int orch_dispatch_square_state_event_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context)
{
    const struct DungeonMapDesc_Compat* map;
    struct DungeonMapTiles_Compat* tiles;
    unsigned char* square;
    int index;
    int effect;

    if (!world || !world->dungeon || !ev || !world->dungeon->maps ||
        !world->dungeon->tiles || ev->mapIndex < 0 ||
        ev->mapIndex >= (int)world->dungeon->header.mapCount) return 0;
    map = &world->dungeon->maps[ev->mapIndex];
    if (ev->mapX < 0 || ev->mapX >= (int)map->width ||
        ev->mapY < 0 || ev->mapY >= (int)map->height) return 0;
    tiles = &world->dungeon->tiles[ev->mapIndex];
    if (!tiles->squareData) return 0;
    index = ev->mapX * (int)map->height + ev->mapY;
    square = &tiles->squareData[index];
    effect = ev->aux1;
    if (effect < DOOR_EFFECT_SET || effect > DOOR_EFFECT_TOGGLE) return 0;

    switch (ev->aux0) {
    case DM1_EVENT_CORRIDOR:
        return orch_dispatch_corridor_event_f0245_compat(world, ev, result);
    case DM1_EVENT_WALL:
        return orch_dispatch_wall_event_f0248_compat(world, ev, result);
    case DM1_EVENT_DOOR: {
        int resolvedEffect = -1;
        struct TimelineEvent_Compat animation;
        /* F0244 only resolves the requested effect and requeues the same
         * record as C01; F0241 owns the actual state transition. */
        if (!orch_f0245_f0248_door_source_bound_compat(
                world, ev->mapIndex, ev->mapX, ev->mapY) ||
            !F0714_DOOR_ResolveAnimationEffect_Compat(
                world->dungeon, ev->mapIndex, ev->mapX, ev->mapY,
                effect, &resolvedEffect, NULL) ||
            !F0713_DOOR_BuildAnimationEvent_Compat(
                ev->mapIndex, ev->mapX, ev->mapY, resolvedEffect,
                ev->fireAtTick, &animation)) return 0;
        return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &animation);
    }
    case DM1_EVENT_FAKEWALL:
        /* ReDMCSB TIMELINE.C F0242:820-870 defers a CLEAR while either the
         * party or a material group occupies the fakewall square. It does
         * not relocate or mutate that group; the same C07 retries next tick. */
        if (((*square & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
            DUNGEON_ELEMENT_FAKEWALL) {
            return 0;
        }
        if (effect == DOOR_EFFECT_TOGGLE) effect = (*square & 0x04) ?
            DOOR_EFFECT_CLEAR : DOOR_EFFECT_SET;
        if (effect == DOOR_EFFECT_CLEAR && world->party.mapIndex == ev->mapIndex &&
            world->party.mapX == ev->mapX && world->party.mapY == ev->mapY) {
            struct TimelineEvent_Compat retry = *ev;
            retry.fireAtTick = world->gameTick + 1u;
            return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &retry);
        }
        if (effect == DOOR_EFFECT_CLEAR &&
            orch_find_material_group_on_square_compat(
                world->dungeon, world->things, ev->mapIndex, ev->mapX,
                ev->mapY, NULL, NULL)) {
            struct TimelineEvent_Compat retry = *ev;
            retry.fireAtTick = world->gameTick + 1u;
            return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &retry);
        }
        if (effect == DOOR_EFFECT_SET) *square |= 0x04u;
        else *square &= (unsigned char)~0x04u;
        return 1;
    case DM1_EVENT_TELEPORTER:
    case DM1_EVENT_PIT:
        /* ReDMCSB TIMELINE.C F0250/F0251 opens the square before F0249
         * re-submits party and its resident Things to F0267 at the same
         * coordinates. The group branch retains its dedicated active-group
         * F0267 owner. */
        /* A C08/C09 receipt names its own physical square kind.  Accepting
         * a cross-kind or cache-only event here would mutate a real corridor
         * through an invented sensor route.  F0250/F0251 then reopen from
         * that exact raw square before F0249 walks its thing chain. */
        if (((*square & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
            (ev->aux0 == DM1_EVENT_TELEPORTER
                 ? DUNGEON_ELEMENT_TELEPORTER : DUNGEON_ELEMENT_PIT)) {
            return 0;
        }
        if (ev->aux0 == DM1_EVENT_TELEPORTER) {
            struct DungeonTeleporter_Compat sourceTeleporter;
            if (!orch_find_teleporter_on_square_compat(
                    world, ev->mapIndex, ev->mapX, ev->mapY,
                    &sourceTeleporter)) {
                return 0;
            }
        }
        if (effect == DOOR_EFFECT_TOGGLE) effect = (*square & 0x08) ?
            DOOR_EFFECT_CLEAR : DOOR_EFFECT_SET;
        if (effect == DOOR_EFFECT_SET) {
            *square |= 0x08u;
            /* ReDMCSB TIMELINE.C F0249:1382-1385 re-enters F0267 with
             * THING_PARTY before it walks the group/object chain. Reuse the
             * existing party F0267 environment resolver so opening a square
             * below the party immediately applies its original destination,
             * rotation, and pit damage. */
            if (world->party.mapIndex == ev->mapIndex &&
                world->party.mapX == ev->mapX &&
                world->party.mapY == ev->mapY) {
                if (!orch_f0267_party_environment_compat(world,
                        ev->mapIndex, ev->mapX, ev->mapY, result, context))
                    return 0;
            }
            /* ReDMCSB TIMELINE.C F0249 moves C04 before it snapshots the
             * ordinary C05..C15 list.  A source-square group move must keep
             * F0266's projectile-impact preflight; the C60/C61 insertion
             * owner handles only the later blocked-destination retry. */
            if (!orch_f0249_move_group_first_square_thing_compat(
                    world, ev->mapIndex, ev->mapX, ev->mapY, result, context)) {
                return 0;
            }
            return orch_f0249_move_non_group_square_things_compat(
                world, ev->mapIndex, ev->mapX, ev->mapY, result);
        }
        *square &= (unsigned char)~0x08u;
        return 1;
    default:
        return 0;
    }
}

/* F0245 owns C02/C03 mutations in the raw PC34 Thing tables.  The decoded
 * mirrors are only a cache: accepting them without their source record lets a
 * stale save/event create text or a generator from host-only state. */
static int orch_f0245_text_source_bound_compat(
    const struct DungeonThings_Compat* things, int textIndex)
{
    const unsigned char* raw;
    const struct DungeonTextString_Compat* text;
    unsigned short bits;

    if (!things || !things->textStrings || textIndex < 0 ||
        textIndex >= things->textStringCount ||
        textIndex >= things->thingCounts[THING_TYPE_TEXTSTRING]) {
        return 0;
    }
    raw = dm1_v1_dungeon_get_thing_data_pc34(
        things, orch_make_thing_ref_compat(THING_TYPE_TEXTSTRING, textIndex));
    if (!raw) return 0;
    text = &things->textStrings[textIndex];
    bits = r_u16(raw + 2);
    return r_u16(raw) == text->next &&
           (unsigned int)(bits & 1u) == (unsigned int)(text->visible != 0) &&
           (unsigned int)((bits >> 3) & 0x1fffu) ==
               (unsigned int)text->textDataWordOffset;
}

static int orch_f0245_sensor_source_bound_compat(
    const struct DungeonThings_Compat* things, int sensorIndex)
{
    const unsigned char* raw;
    const struct DungeonSensor_Compat* sensor;
    unsigned short typeData;
    unsigned short common;
    unsigned short local;

    if (!things || !things->sensors || sensorIndex < 0 ||
        sensorIndex >= things->sensorCount ||
        sensorIndex >= things->thingCounts[THING_TYPE_SENSOR]) {
        return 0;
    }
    raw = dm1_v1_dungeon_get_thing_data_pc34(
        things, orch_make_thing_ref_compat(THING_TYPE_SENSOR, sensorIndex));
    if (!raw) return 0;
    sensor = &things->sensors[sensorIndex];
    typeData = r_u16(raw + 2);
    common = r_u16(raw + 4);
    local = r_u16(raw + 6);
    return r_u16(raw) == sensor->next &&
           (unsigned int)(typeData & 0x7fu) == sensor->sensorType &&
           (unsigned int)(typeData >> 7) == sensor->sensorData &&
           (unsigned int)((common >> 2) & 1u) == sensor->onceOnly &&
           (unsigned int)((common >> 3) & 3u) == sensor->effect &&
           (unsigned int)((common >> 5) & 1u) == sensor->revertEffect &&
           (unsigned int)((common >> 6) & 1u) == sensor->audible &&
           (unsigned int)((common >> 7) & 0x0fu) == sensor->value &&
           (unsigned int)((common >> 11) & 1u) == sensor->localEffect &&
           (unsigned int)((common >> 12) & 0x0fu) == sensor->ornamentOrdinal &&
           (unsigned int)(local >> 4) == sensor->localMultiple;
}

static int orch_f0245_preflight_corridor_owner_compat(
    const struct GameWorld_Compat* world, int squareIndex)
{
    unsigned short thing;
    int safety = 0;

    if (!world || !world->things || squareIndex < 0 ||
        squareIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    thing = world->things->squareFirstThings[squareIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        unsigned short next = orch_next_thing_compat(world->things, thing);

        if ((type == THING_TYPE_TEXTSTRING &&
             !orch_f0245_text_source_bound_compat(world->things, index)) ||
            (type == THING_TYPE_SENSOR && world->things->sensors &&
             index >= 0 && index < world->things->sensorCount &&
             world->things->sensors[index].sensorType ==
                 DM1_SENSOR_FLOOR_GROUP_GENERATOR &&
             !orch_f0245_sensor_source_bound_compat(world->things, index))) {
            return 0;
        }
        thing = next;
    }
    return safety < 64;
}

static void orch_f0245_write_raw_text_visible_compat(
    struct DungeonThings_Compat* things, int textIndex, int visible)
{
    unsigned char* raw;
    unsigned short bits;

    raw = (unsigned char*)dm1_v1_dungeon_get_thing_data_pc34(
        things, orch_make_thing_ref_compat(THING_TYPE_TEXTSTRING, textIndex));
    if (!raw) return;
    bits = r_u16(raw + 2);
    bits = (unsigned short)((bits & (unsigned short)~1u) |
                            (visible ? 1u : 0u));
    w_u16(raw + 2, bits);
}

static void orch_f0245_write_raw_sensor_type_compat(
    struct DungeonThings_Compat* things, int sensorIndex, int sensorType)
{
    unsigned char* raw;
    unsigned short typeData;

    raw = (unsigned char*)dm1_v1_dungeon_get_thing_data_pc34(
        things, orch_make_thing_ref_compat(THING_TYPE_SENSOR, sensorIndex));
    if (!raw) return;
    typeData = r_u16(raw + 2);
    typeData = (unsigned short)((typeData & (unsigned short)~0x007fu) |
                                ((unsigned int)sensorType & 0x7fu));
    w_u16(raw + 2, typeData);
}

/* ReDMCSB TIMELINE.C F0245:920-1006 walks every corridor Thing in source
 * list order. TextStrings are not cell-filtered here, unlike F0248 wall
 * text. Each C006 is consumed immediately through the established F0185
 * runtime materializer, with aux4 carrying an explicit 1-based sensor index
 * so a later C006 cannot accidentally reuse the first one on the square. */
static int orch_dispatch_corridor_event_f0245_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result)
{
    int squareIndex;
    unsigned short thing;
    int safety = 0;
    int applied = 0;

    if (!world || !world->dungeon || !world->things || !ev || !result ||
        !world->things->loaded || !world->things->squareFirstThings ||
        ev->aux1 < DM1_EFFECT_SET || ev->aux1 > DM1_EFFECT_TOGGLE ||
        orch_f0248_target_square_type_compat(
            world, ev->mapIndex, ev->mapX, ev->mapY) != DM1_SQUARE_CORRIDOR) {
        return 0;
    }
    squareIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, ev->mapIndex, ev->mapX, ev->mapY);
    if (squareIndex < 0 || squareIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    if (!orch_f0245_preflight_corridor_owner_compat(world, squareIndex)) {
        return 0;
    }

    thing = world->things->squareFirstThings[squareIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int thingIndex = THING_GET_INDEX(thing);
        unsigned short next = orch_next_thing_compat(world->things, thing);

        if (type == THING_TYPE_TEXTSTRING &&
            thingIndex >= 0 && thingIndex < world->things->textStringCount) {
            struct DungeonTextString_Compat* text =
                &world->things->textStrings[thingIndex];
            int wasVisible = text->visible != 0;
            text->visible = (unsigned char)(ev->aux1 == DM1_EFFECT_TOGGLE ?
                !text->visible : ev->aux1 == DM1_EFFECT_SET);
            orch_f0245_write_raw_text_visible_compat(
                world->things, thingIndex, text->visible);
            /* ReDMCSB TIMELINE.C F0245:949-954 prints exactly when a
             * corridor TextString changes from hidden to visible on the
             * current party square.  M10 carries the original Thing index;
             * M11 decodes it through F0168's MESSAGE path. */
            if (!wasVisible && text->visible &&
                ev->mapIndex == world->party.mapIndex &&
                ev->mapX == world->party.mapX &&
                ev->mapY == world->party.mapY) {
                emit(result, EMIT_TEXT_MESSAGE, thingIndex, ev->mapIndex,
                     ev->mapX, ev->mapY);
            }
            applied = 1;
        } else if (type == THING_TYPE_SENSOR &&
                   thingIndex >= 0 && thingIndex < world->things->sensorCount &&
                   world->things->sensors[thingIndex].sensorType ==
                       DM1_SENSOR_FLOOR_GROUP_GENERATOR) {
            struct TimelineEvent_Compat generatorEvent = *ev;

            generatorEvent.kind = TIMELINE_EVENT_GROUP_GENERATOR;
            generatorEvent.aux0 = GENERATOR_EVENT_AUX0_TRIGGER;
            generatorEvent.aux4 = thingIndex + 1;
            applied |= orch_handle_group_generator_trigger_runtime_compat(
                world, &generatorEvent, result);
        }
        thing = next;
    }
    return applied;
}

static int orch_f0248_target_square_type_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY)
{
    const struct DungeonMapDesc_Compat* map;
    const struct DungeonMapTiles_Compat* tiles;
    int squareIndex;

    if (!world || !world->dungeon || !world->dungeon->maps ||
        !world->dungeon->tiles || mapIndex < 0 ||
        mapIndex >= (int)world->dungeon->header.mapCount) {
        return -1;
    }
    map = &world->dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= (int)map->width ||
        mapY < 0 || mapY >= (int)map->height) {
        return -1;
    }
    tiles = &world->dungeon->tiles[mapIndex];
    if (!tiles->squareData) return -1;
    squareIndex = mapX * (int)map->height + mapY;
    return (tiles->squareData[squareIndex] & DUNGEON_SQUARE_MASK_TYPE) >> 5;
}

/* ReDMCSB MOVESENS.C F0271: the last local rotation effect from a
 * processed sensor batch moves the first matching sensor behind the last
 * matching sensor in the contiguous sensor run. */
int F0271_SENSOR_ProcessRotation_Compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int cell,
    int effect)
{
    int squareIndex;
    unsigned short thing;
    unsigned short previous = THING_NONE;
    unsigned short first = THING_NONE;
    unsigned short firstPrevious = THING_NONE;
    unsigned short last = THING_NONE;
    unsigned short nextFirst;
    unsigned short nextLast;
    int safety = 0;

    if (!world || !world->dungeon || !world->things ||
        !world->things->squareFirstThings ||
        (effect != DM1_EFFECT_CLEAR && effect != DM1_EFFECT_TOGGLE)) {
        return 0;
    }
    squareIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (squareIndex < 0 || squareIndex >= world->things->squareFirstThingCount) {
        return 0;
    }

    thing = world->things->squareFirstThings[squareIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        unsigned short next = orch_next_thing_compat(world->things, thing);

        if (first == THING_NONE) {
            if (type == THING_TYPE_SENSOR &&
                (cell < 0 || THING_GET_CELL(thing) == (unsigned int)(cell & 3))) {
                first = thing;
                firstPrevious = previous;
                last = thing;
            }
        } else {
            /* F0271 only extends the candidate run while Things remain
             * sensors; a later group/object is not part of the rotation. */
            if (type != THING_TYPE_SENSOR) break;
            if (cell < 0 || THING_GET_CELL(thing) == (unsigned int)(cell & 3)) {
                last = thing;
            }
        }
        previous = thing;
        thing = next;
    }
    if (first == THING_NONE || first == last) return 0;

    nextFirst = orch_next_thing_compat(world->things, first);
    nextLast = orch_next_thing_compat(world->things, last);
    if (firstPrevious == THING_NONE) {
        world->things->squareFirstThings[squareIndex] = nextFirst;
    } else {
        orch_set_thing_next_compat(world->things, firstPrevious, nextFirst);
        orch_write_raw_next_compat(world->things, firstPrevious);
    }
    orch_set_thing_next_compat(world->things, first, nextLast);
    orch_set_thing_next_compat(world->things, last, first);
    orch_write_raw_next_compat(world->things, first);
    orch_write_raw_next_compat(world->things, last);
    return 1;
}

int F0272_SENSOR_DisableOnceOnly_Compat(
    struct GameWorld_Compat* world,
    int sensorIndex)
{
    struct DungeonThings_Compat* things;
    struct DungeonSensor_Compat* sensor;
    int stride;
    if (!world || !world->things || sensorIndex < 0) return 0;
    things = world->things;
    if (!things->sensors || sensorIndex >= things->sensorCount) return 0;
    sensor = &things->sensors[sensorIndex];
    if (!sensor->onceOnly) return 0;

    /* ReDMCSB MOVESENS.C:F0272 calls M044_SET_TYPE_DISABLED, which clears
     * only M039_TYPE and preserves the sensor's nine data bits and flags. */
    sensor->sensorType = DM1_SENSOR_DISABLED;
    stride = s_orch_thing_data_byte_count[THING_TYPE_SENSOR];
    if (things->rawThingData[THING_TYPE_SENSOR] && stride >= 4 &&
        sensorIndex < things->thingCounts[THING_TYPE_SENSOR]) {
        unsigned char* raw = things->rawThingData[THING_TYPE_SENSOR] +
            sensorIndex * stride + 2;
        raw[0] &= 0x80u;
    }
    return 1;
}

static int orch_f0248_build_remote_effect_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* source,
    const struct SensorTriggerResult_Compat* trigger,
    struct TimelineEvent_Compat* outEvent)
{
    struct TimelineEvent_Compat event;
    int priority;

    if (!world || !world->dungeon || !source || !trigger || !outEvent || !trigger->triggered ||
        trigger->isLocal ||
        (trigger->targetEventType != DM1_EVENT_WALL &&
         (trigger->targetEventType < DM1_EVENT_FAKEWALL ||
          trigger->targetEventType > DM1_EVENT_DOOR))) {
        return 0;
    }
    /* MOVESENS.C F0272:1194/F0268:1000-1035 uses GameTime + Value.
     * A zero-delay C005 result remains due in this dispatch pass. */
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick = world->gameTick + (uint32_t)trigger->delayTicks;
    event.mapIndex = source->mapIndex;
    event.mapX = trigger->targetMapX;
    event.mapY = trigger->targetMapY;
    event.cell = trigger->targetCell;
    event.aux0 = trigger->targetEventType;
    event.aux1 = trigger->resolvedEffect;
    if (!DM1_V1_F0268_EventPriority_Compat(
            trigger->resolvedEffect,
            world->dungeon->dm1SensorF0268PriorityByEffect,
            &priority)) return 0;
    event.aux4 = priority;
    *outEvent = event;
    return 1;
}


/* ReDMCSB TIMELINE.C F0247:1033-1133 creates C008/C010 launcher
 * projectiles from a Fontanel explosion Thing.  These two launcher forms
 * need no object allocation or linked-list transfer, so M10 can consume
 * them directly without guessing at C007/C009/C014/C015 ownership. */
static int orch_f0248_explosion_launcher_subtype_compat(
    unsigned short associatedThing)
{
    unsigned int explosionType;

    if (associatedThing < DM1_THING_FIRST_EXPLOSION) {
        return PROJECTILE_SUBTYPE_FIREBALL;
    }
    explosionType = (unsigned int)(associatedThing - DM1_THING_FIRST_EXPLOSION);
    switch (explosionType) {
    case C000_EXPLOSION_FIREBALL:          return PROJECTILE_SUBTYPE_FIREBALL;
    case C001_EXPLOSION_SLIME:             return PROJECTILE_SUBTYPE_SLIME;
    case C002_EXPLOSION_LIGHTNING_BOLT:    return PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
    case C003_EXPLOSION_HARM_NON_MATERIAL: return PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    case C004_EXPLOSION_OPEN_DOOR:         return PROJECTILE_SUBTYPE_OPEN_DOOR;
    case C007_EXPLOSION_POISON_CLOUD:      return PROJECTILE_SUBTYPE_POISON_CLOUD;
    default:                               return PROJECTILE_SUBTYPE_FIREBALL;
    }
}

static int orch_f0248_explosion_launcher_attack_type_compat(int subtype)
{
    switch (subtype) {
    case PROJECTILE_SUBTYPE_FIREBALL:
        return COMBAT_ATTACK_FIRE;
    case PROJECTILE_SUBTYPE_LIGHTNING_BOLT:
        return COMBAT_ATTACK_LIGHTNING;
    case PROJECTILE_SUBTYPE_HARM_NON_MATERIAL:
    case PROJECTILE_SUBTYPE_OPEN_DOOR:
        return COMBAT_ATTACK_MAGIC;
    default:
        return COMBAT_ATTACK_NORMAL;
    }
}

/* PROJEXPL.C F0212:80-92: caller's source grace flag selects C48/C49;
 * native Thing/cell comes from the actual reservation. Legacy F0810 stays
 * generic; this binder is used only after native pool admission. */
static void orch_bind_source_first_projectile_event_f0212_compat(
    const struct ProjectileCreateInput_Compat* input, unsigned short thing,
    struct TimelineEvent_Compat* event)
{
    event->aux1=(int)(unsigned short)(thing | ((input->cell & 3) << 14));
    event->aux2=input->firstMoveGraceFlag
        ? DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS : DM1_EVENT_MOVE_PROJECTILE;
    event->aux4=0; /* Original F0212 EVENT.Priority, never guessed owner. */
}

/* PROJEXPL.C F0212:43-92 links the reserved C14 before publishing its
 * first C48/C49 and stores F0238's physical slot in EventIndex. This helper
 * is called only inside the reservation transaction below, never as an
 * exception for an arbitrary allocated C14 with an FFFF event index. */
static int orch_publish_native_projectile_birth_f0212_compat(
    struct GameWorld_Compat* world, int projectileIndex,
    const struct TimelineEvent_Compat* event)
{
    struct TimelineQueue_Compat staged, before;
    struct DM1_Event_V1 source;
    const struct ProjectileInstance_Compat* live;
    struct DungeonProjectile_Compat* owner;
    unsigned char* raw;
    unsigned int thing, motion;
    int physicalSlot;

    if (!world || !event ||
        !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) ||
        !world->things || !world->things->projectiles ||
        !world->things->rawThingData[THING_TYPE_PROJECTILE] ||
        projectileIndex < 0 || projectileIndex >= PROJECTILE_LIST_CAPACITY ||
        projectileIndex >= world->things->projectileCount ||
        event->kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
        event->aux0 != projectileIndex || event->aux4 != 0) return 0;
    live = &world->projectiles.entries[projectileIndex];
    owner = &world->things->projectiles[projectileIndex];
    raw = world->things->rawThingData[THING_TYPE_PROJECTILE] +
        (size_t)projectileIndex * 8u;
    if (!live->reserved3 || live->slotIndex != projectileIndex ||
        owner->eventIndex != 0xffffu || r_u16(raw + 6) != 0xffffu ||
        live->mapIndex < 0 || live->mapIndex > 255 ||
        live->mapX < 0 || live->mapX > 31 || live->mapY < 0 || live->mapY > 31 ||
        live->cell < 0 || live->cell > 3 ||
        live->direction < 0 || live->direction > 3 ||
        live->stepEnergy < 0 || live->stepEnergy > 15 ||
        event->fireAtTick > 0x00ffffffu ||
        event->fireAtTick != (uint32_t)live->scheduledAtTick ||
        event->fireAtTick != world->gameTick + 1u ||
        event->mapIndex != live->mapIndex || event->mapX != live->mapX ||
        event->mapY != live->mapY || event->cell != live->cell ||
        event->aux2 != (live->firstMoveGraceFlag
            ? DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS : DM1_EVENT_MOVE_PROJECTILE))
        return 0;
    thing = (unsigned int)(THING_TYPE_PROJECTILE << 10) |
        (unsigned int)projectileIndex | ((unsigned int)live->cell << 14);
    if ((unsigned int)event->aux1 != thing) return 0;
    motion = (unsigned int)live->mapX | ((unsigned int)live->mapY << 5) |
        ((unsigned int)live->direction << 10) | ((unsigned int)live->stepEnergy << 12);
    memset(&source, 0, sizeof(source));
    source.map_time = DM1_MAP_TIME_MAKE(live->mapIndex, event->fireAtTick);
    source.type = (unsigned char)event->aux2;
    source.b_mapX = (unsigned char)thing;
    source.b_mapY = (unsigned char)(thing >> 8);
    source.c_cell = (unsigned char)motion;
    source.c_effect = (unsigned char)(motion >> 8);
    before = world->timeline;
    staged = before;
    if (!F0733_TIMELINE_NativeSchedule_Compat(
            &staged, &source, event, &physicalSlot)) return 0;

    owner->eventIndex = (unsigned short)physicalSlot;
    raw[6] = (unsigned char)physicalSlot;
    raw[7] = (unsigned char)((unsigned int)physicalSlot >> 8);
    world->timeline = staged;
    /* Validate the completed graph, including both directions of every old
     * C14 owner. No compact rebase or non-projectile admission is involved.
     * The caller owns rollback of reservation, floor link and runtime list. */
    if (!orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) {
        world->timeline = before;
        owner->eventIndex = 0xffffu;
        raw[6] = raw[7] = 0xffu;
        return 0;
    }
    return 1;
}

/* PROJEXPL.C F0212:55-92 owns champion/creature C48 and launcher C49
 * publication. Preserve the caller's firstMoveGraceFlag: do not infer a
 * launcher from the frontend. C14/SFT/runtime/event form one transaction;
 * ownerless host entries must not escape when native publication fails. */
int F0212_ORCH_CreateSourceProjectile_Compat(
    struct GameWorld_Compat* world,
    const struct ProjectileCreateInput_Compat* input,
    int* outSlot)
{
    DM1_C14PoolReservationPc34 c14;
    struct ProjectileList_Compat projectilesBefore;
    struct TimelineQueue_Compat timelineBefore;
    struct TimelineEvent_Compat firstMove;
    struct OrchProjectileReceiptSetPc34 receiptSet;
    struct ProjectileCreateInput_Compat normalizedInput;
    const struct ProjectileCreateInput_Compat* createInput = input;
    int slot = -1;
    int native, faultBefore;

    if (outSlot) *outSlot = -1;
    if (!world || !input || !world->dungeon || !world->things ||
        !world->things->loaded || input->associatedThing < 0 ||
        input->associatedThing > 0xffff || input->associatedThing == THING_NONE ||
        input->associatedThing == THING_ENDOFLIST) return 0;
    native = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    faultBefore = world->pc34NativeTimelineFault;
    if (native) {
        int capacity = F0720c_TIMELINE_GetCapacity_Compat(&world->timeline);
        if (world->pc34NativeTimelineFault || capacity <= 0 || world->timeline.count >= capacity ||
            world->timeline.nowTick != world->gameTick ||
            input->currentTick < 0 || (uint32_t)input->currentTick != world->gameTick ||
            world->gameTick >= 0x00ffffffu ||
            input->stepEnergy < 0 || input->stepEnergy > 255 ||
            !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline))
            return 0;
        /* PROJEXPL.C F0212:90 assigns the byte argument to DEFS.H
         * EVENT.C.Projectile.StepEnergy:4. Keep that truncation in the
         * native runtime mirror; F0810's generic field is byte-wide. */
        normalizedInput = *input;
        normalizedInput.stepEnergy = input->stepEnergy & 15;
        createInput = &normalizedInput;
    }
    if (!orch_projectile_receipt_set_snapshot_pc34(world, &receiptSet)) return 0;
    if (!dm1_v1_c14_pool_reserve_pc34(world->things, &c14)) {
        orch_projectile_receipt_set_dispose_pc34(&receiptSet);
        return 0;
    }
    projectilesBefore = world->projectiles;
    timelineBefore = world->timeline;
    memset(&firstMove, 0, sizeof(firstMove));
    if (!F0810_PROJECTILE_Create_Compat(
            createInput, &world->projectiles, &slot, &firstMove) ||
        THING_GET_INDEX(c14.thing) != slot) {
        world->projectiles = projectilesBefore;
        if (!dm1_v1_c14_pool_rollback_pc34(&c14) ||
            !orch_projectile_receipt_set_restore_pc34(world, &receiptSet)) {
            if (native) world->pc34NativeTimelineFault = 1;
        }
        orch_projectile_receipt_set_dispose_pc34(&receiptSet);
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        /* Native THING 0 is a reference, not F0810's generic zero sentinel. */
        world->projectiles.entries[slot].reserved1 = input->associatedThing;
    }
    orch_bind_source_first_projectile_event_f0212_compat(input,c14.thing,&firstMove);
    if (!dm1_v1_c14_pool_initialize_and_link_pc34(
            &c14, world->dungeon, (unsigned short)input->associatedThing,
            input->kineticEnergy, input->attack, 0xffffu, input->cell,
            input->mapIndex, input->mapX, input->mapY) ||
        (native && !orch_projectile_receipt_set_append_progress_pc34(world, &receiptSet,
            (unsigned short)(c14.thing | ((unsigned)(input->cell & 3) << 14)))) ||
        !(native
            ? orch_publish_native_projectile_birth_f0212_compat(world, slot, &firstMove)
            : orch_schedule_projectile_move_f0219_compat(world, slot, &firstMove))) {
        world->projectiles = projectilesBefore;
        world->timeline = timelineBefore;
        if ((c14.active && !dm1_v1_c14_pool_rollback_pc34(&c14)) ||
            !orch_projectile_receipt_set_restore_pc34(world, &receiptSet)) {
            if (native) world->pc34NativeTimelineFault = 1;
        } else if (native) world->pc34NativeTimelineFault = faultBefore;
        orch_projectile_receipt_set_dispose_pc34(&receiptSet);
        return 0;
    }
    orch_projectile_receipt_set_dispose_pc34(&receiptSet);
    if (outSlot) *outSlot = slot;
    return 1;
}

static int orch_f0248_consume_explosion_launcher_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct DungeonSensor_Compat* sensor,
    int sensorCell)
{
    struct ProjectileLauncherContext_Compat context;
    struct ProjectileLauncherResult_Compat launcher;
    int launchIndex;
    int applied = 0;

    if (!world || !ev || !sensor ||
        (sensor->sensorType != DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_EXPLOSION &&
         sensor->sensorType != DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_EXPLOSION)) {
        return 0;
    }
    /* F0248 reaches F0247 only after the wall-event cell selects this
     * sensor.  In particular, a C008 on another cell must not consume
     * M005_RANDOM(2). */
    if ((sensorCell & 3) != (ev->cell & 3)) return 0;
    memset(&context, 0, sizeof(context));
    context.newObjectThings[0] = THING_NONE;
    context.newObjectThings[1] = THING_NONE;
    /* F0247 calls M005_RANDOM(2) only for C008 after it has selected the
     * explosion Thing; C010 must not advance the source RNG. */
    if (sensor->sensorType == DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_EXPLOSION) {
        context.randomBit = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2);
    }
    memset(&launcher, 0, sizeof(launcher));
    if (!F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
            sensor, sensorCell, ev->mapX, ev->mapY, ev->cell,
            &context, &launcher) || !launcher.triggered) {
        return 0;
    }
    if (launcher.sensorDisabled) {
        sensor->sensorType = DM1_SENSOR_DISABLED;
        applied = 1;
    }
    for (launchIndex = 0; launchIndex < launcher.launchCount; ++launchIndex) {
        const struct ProjectileLauncherLaunch_Compat* launch =
            &launcher.launches[launchIndex];
        struct ProjectileCreateInput_Compat input;
        int slot = -1;
        int subtype;

        if (!launch->valid) continue;
        subtype = orch_f0248_explosion_launcher_subtype_compat(
            launch->associatedThing);
        memset(&input, 0, sizeof(input));
        input.category = PROJECTILE_CATEGORY_MAGICAL;
        input.subtype = subtype;
        input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        input.ownerIndex = -1;
        input.mapIndex = ev->mapIndex;
        input.mapX = launch->mapX;
        input.mapY = launch->mapY;
        input.cell = launch->cell;
        input.direction = launch->direction;
        input.kineticEnergy = launch->kineticEnergy;
        input.attack = launch->attack;
        input.launcherStrength = launch->attack;
        input.stepEnergy = launch->stepEnergy;
        input.currentTick = (int)world->gameTick;
        input.poisonAttack = subtype == PROJECTILE_SUBTYPE_POISON_CLOUD
            ? launch->attack : 0;
        input.attackTypeCode =
            orch_f0248_explosion_launcher_attack_type_compat(subtype);
        input.associatedThing = (int)launch->associatedThing;
        input.firstMoveGraceFlag = 0;
        if (F0212_ORCH_CreateSourceProjectile_Compat(
                world, &input, &slot)) {
            applied = 1;
        }
    }
    return applied;
}

/* ReDMCSB TIMELINE.C F0247:1066-1100 walks the live square chain for
 * C014/C015, selects ordinary Things on the event/next cell, and unlinks
 * each selected Thing through F0164 before F0212 turns it into a kinetic
 * projectile.  Keep that ownership transfer inside M10. */
static int orch_f0248_collect_square_launcher_things_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct ProjectileLauncherSquareThing_Compat* outThings,
    int capacity)
{
    int squareIndex;
    unsigned short thing;
    int count = 0;
    int safety = 0;

    if (!world || !world->dungeon || !world->things || !outThings ||
        capacity <= 0 || !world->things->squareFirstThings) {
        return 0;
    }
    squareIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (squareIndex < 0 || squareIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    thing = world->things->squareFirstThings[squareIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST &&
           count < capacity && safety++ < 64) {
        outThings[count].thing = thing;
        outThings[count].cell = (int)THING_GET_CELL(thing);
        outThings[count].thingType = (int)THING_GET_TYPE(thing);
        ++count;
        thing = orch_next_thing_compat(world->things, thing);
    }
    return count;
}

static int orch_f0248_consume_square_object_launcher_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct DungeonSensor_Compat* sensor,
    int sensorCell)
{
    struct ProjectileLauncherSquareThing_Compat squareThings[64];
    struct ProjectileLauncherContext_Compat context;
    struct ProjectileLauncherResult_Compat launcher;
    int squareThingCount;
    int unlinkIndex;
    int launchIndex;
    int applied = 0;

    if (!world || !ev || !sensor ||
        (sensor->sensorType != DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_SQUARE_OBJ &&
         sensor->sensorType != DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_SQUARE_OBJ) ||
        (sensorCell & 3) != (ev->cell & 3)) {
        return 0;
    }
    squareThingCount = orch_f0248_collect_square_launcher_things_compat(
        world, ev->mapIndex, ev->mapX, ev->mapY, squareThings,
        (int)(sizeof(squareThings) / sizeof(squareThings[0])));
    if (squareThingCount <= 0) return 0;
    memset(&context, 0, sizeof(context));
    context.newObjectThings[0] = THING_NONE;
    context.newObjectThings[1] = THING_NONE;
    context.squareThings = squareThings;
    context.squareThingCount = squareThingCount;
    memset(&launcher, 0, sizeof(launcher));
    /* First evaluate without RNG so an empty C014/C015 selection does not
     * advance M005_RANDOM(2). A one-object C015 collapses to the source's
     * single-launch path and therefore consumes exactly one random bit. */
    if (!F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
            sensor, sensorCell, ev->mapX, ev->mapY, ev->cell,
            &context, &launcher) || !launcher.triggered ||
        launcher.launchCount <= 0) {
        return 0;
    }
    if (launcher.launchSingleProjectile) {
        context.randomBit = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2);
        if (!F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
                sensor, sensorCell, ev->mapX, ev->mapY, ev->cell,
                &context, &launcher) || !launcher.triggered) {
            return 0;
        }
    }
    if (launcher.sensorDisabled) {
        sensor->sensorType = DM1_SENSOR_DISABLED;
        applied = 1;
    }
    for (unlinkIndex = 0; unlinkIndex < launcher.unlinkCount; ++unlinkIndex) {
        applied |= orch_unlink_thing_from_square_compat(
            world, ev->mapIndex, ev->mapX, ev->mapY,
            launcher.unlinkThings[unlinkIndex]);
    }
    for (launchIndex = 0; launchIndex < launcher.launchCount; ++launchIndex) {
        const struct ProjectileLauncherLaunch_Compat* launch =
            &launcher.launches[launchIndex];
        struct ProjectileCreateInput_Compat input;
        int slot = -1;

        if (!launch->valid) continue;
        memset(&input, 0, sizeof(input));
        input.category = PROJECTILE_CATEGORY_KINETIC;
        input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        input.ownerIndex = -1;
        input.mapIndex = ev->mapIndex;
        input.mapX = launch->mapX;
        input.mapY = launch->mapY;
        input.cell = launch->cell;
        input.direction = launch->direction;
        input.kineticEnergy = launch->kineticEnergy;
        input.attack = launch->attack;
        input.launcherStrength = launch->attack;
        input.stepEnergy = launch->stepEnergy;
        input.currentTick = (int)world->gameTick;
        input.attackTypeCode = COMBAT_ATTACK_BLUNT;
        input.associatedThing = (int)launch->associatedThing;
        if (F0212_ORCH_CreateSourceProjectile_Compat(
                world, &input, &slot)) {
            applied = 1;
        }
    }
    return applied;
}

/* ReDMCSB DUNGEON.C F0167:2140-2200 is the only object factory used by
 * C007/C009.  Keep its exact launcher-icon subset here rather than inventing
 * an item from a generic icon or allocating a new host-side record. */
static int orch_f0248_launcher_icon_to_object_compat(
    int iconIndex,
    int* outThingType,
    int* outObjectType)
{
    int thingType = THING_TYPE_WEAPON;
    int objectType;

    if (iconIndex >= 4 && iconIndex <= 7) iconIndex = 4;
    switch (iconIndex) {
    case 4:   objectType = 2; break;   /* C004 torch -> C02 weapon torch */
    case 32:  objectType = 8; break;   /* C032 dagger */
    case 51:  objectType = 27; break;  /* C051 arrow */
    case 52:  objectType = 28; break;  /* C052 slayer */
    case 54:  objectType = 30; break;  /* C054 rock */
    case 55:  objectType = 31; break;  /* C055 poison dart */
    case 56:  objectType = 32; break;  /* C056 throwing star */
    case 128:
        objectType = 25;               /* C128 boulder */
        thingType = THING_TYPE_JUNK;
        break;
    default:
        return 0;
    }
    if (outThingType) *outThingType = thingType;
    if (outObjectType) *outObjectType = objectType;
    return 1;
}

static int orch_f0248_allocate_new_launcher_object_compat(
    struct GameWorld_Compat* world,
    int iconIndex,
    unsigned short* outThing)
{
    int thingType;
    int objectType;
    int i;

    if (outThing) *outThing = THING_NONE;
    if (!world || !world->things || !outThing ||
        !orch_f0248_launcher_icon_to_object_compat(
            iconIndex, &thingType, &objectType)) {
        return 0;
    }
    if (thingType == THING_TYPE_WEAPON) {
        if (!world->things->weapons) return 0;
        for (i = 0; i < world->things->weaponCount; ++i) {
            struct DungeonWeapon_Compat* weapon = &world->things->weapons[i];
            if (weapon->next != THING_NONE) continue;
            /* F0166 clears the complete source record before F0167 assigns
             * Type; an unlit generator torch consequently has no charges. */
            memset(weapon, 0, sizeof(*weapon));
            weapon->next = THING_ENDOFLIST;
            weapon->type = (unsigned char)objectType;
            orch_write_raw_weapon_compat(world->things, i);
            *outThing = orch_make_thing_ref_compat(THING_TYPE_WEAPON, i);
            return 1;
        }
    } else if (thingType == THING_TYPE_JUNK) {
        if (!world->things->junks) return 0;
        for (i = 0; i < world->things->junkCount; ++i) {
            struct DungeonJunk_Compat* junk = &world->things->junks[i];
            if (junk->next != THING_NONE) continue;
            memset(junk, 0, sizeof(*junk));
            junk->next = THING_ENDOFLIST;
            junk->type = (unsigned char)objectType;
            orch_write_raw_junk_compat(world->things, i);
            *outThing = orch_make_thing_ref_compat(THING_TYPE_JUNK, i);
            return 1;
        }
    }
    return 0;
}

static int orch_f0248_consume_new_object_launcher_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct DungeonSensor_Compat* sensor,
    int sensorCell)
{
    struct ProjectileLauncherContext_Compat context;
    struct ProjectileLauncherResult_Compat launcher;
    int launchIndex;
    int applied = 0;

    if (!world || !ev || !sensor ||
        (sensor->sensorType != DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_NEW_OBJ &&
         sensor->sensorType != DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_NEW_OBJ) ||
        (sensorCell & 3) != (ev->cell & 3)) {
        return 0;
    }
    memset(&context, 0, sizeof(context));
    context.newObjectThings[0] = THING_NONE;
    context.newObjectThings[1] = THING_NONE;
    if (!orch_f0248_allocate_new_launcher_object_compat(
            world, sensor->sensorData, &context.newObjectThings[0])) {
        /* F0248 disables an once-only source sensor after F0247 returns,
         * including F0167 allocation failure. */
        if (sensor->onceOnly) {
            sensor->sensorType = DM1_SENSOR_DISABLED;
            return 1;
        }
        return 0;
    }
    if (sensor->sensorType == DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_NEW_OBJ) {
        (void)orch_f0248_allocate_new_launcher_object_compat(
            world, sensor->sensorData, &context.newObjectThings[1]);
    }
    memset(&launcher, 0, sizeof(launcher));
    if (!F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
            sensor, sensorCell, ev->mapX, ev->mapY, ev->cell,
            &context, &launcher) || !launcher.triggered) {
        return 0;
    }
    if (launcher.launchSingleProjectile) {
        context.randomBit = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2);
        if (!F0730_SENSOR_EvaluateWallProjectileLauncherEvent_Compat(
                sensor, sensorCell, ev->mapX, ev->mapY, ev->cell,
                &context, &launcher) || !launcher.triggered) {
            return 0;
        }
    }
    if (launcher.sensorDisabled) {
        sensor->sensorType = DM1_SENSOR_DISABLED;
        applied = 1;
    }
    for (launchIndex = 0; launchIndex < launcher.launchCount; ++launchIndex) {
        const struct ProjectileLauncherLaunch_Compat* launch =
            &launcher.launches[launchIndex];
        struct ProjectileCreateInput_Compat input;
        int slot = -1;

        if (!launch->valid) continue;
        memset(&input, 0, sizeof(input));
        input.category = PROJECTILE_CATEGORY_KINETIC;
        input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        input.ownerIndex = -1;
        input.mapIndex = ev->mapIndex;
        input.mapX = launch->mapX;
        input.mapY = launch->mapY;
        input.cell = launch->cell;
        input.direction = launch->direction;
        input.kineticEnergy = launch->kineticEnergy;
        input.attack = launch->attack;
        input.launcherStrength = launch->attack;
        input.stepEnergy = launch->stepEnergy;
        input.currentTick = (int)world->gameTick;
        input.attackTypeCode = COMBAT_ATTACK_BLUNT;
        input.associatedThing = (int)launch->associatedThing;
        if (F0212_ORCH_CreateSourceProjectile_Compat(
                world, &input, &slot)) {
            applied = 1;
        }
    }
    return applied;
}

/* ReDMCSB MOVESENS.C F0269/F0270:1043-1097 awards C10 local-effect
 * Steal XP through F0304. Wall events always carry a real cell, so F0270
 * selects G0411_i_LeaderIndex rather than splitting the award across party
 * members. Firestaff's lifecycle state is the F0304 owner; ChampionState
 * persists only the four base skills, so mirror Ninja while keeping hidden
 * Steal experience in the lifecycle's 20-skill source state. */
static int orch_f0248_award_steal_skill_xp_compat(
    struct GameWorld_Compat* world,
    int eventCell,
    struct TickResult_Compat* result)
{
    int championIndex;
    struct ChampionState_Compat* champion;
    struct ChampionLifecycleState_Compat* lifecycleChampion;

    if (!world || (eventCell & 3) != eventCell) return 0;
    championIndex = world->party.activeChampionIndex;
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    lifecycleChampion = &world->lifecycle.champions[championIndex];
    if (!champion->present) return 0;
    orch_award_skill_experience_compat(
        world, championIndex, DM1_SKILL_IDX_STEAL, 300,
        orch_cmd_attack_map_difficulty_compat(world), result);
    champion->skillExperience[DM1_SKILL_IDX_NINJA] =
        (unsigned long)lifecycleChampion->skills20[DM1_SKILL_IDX_NINJA].experience;
    emit(result, EMIT_XP_AWARD, championIndex, DM1_SKILL_IDX_STEAL, 300, 1);
    return 1;
}

/* ReDMCSB COMMAND.C F0380:2308-2312 forwards an action-area click only when
 * the command layer has a valid party-panel owner; MENU.C F0407 then reaches
 * F0330 with that selected Party.Champion. Imported/corrupt state can retain
 * a typed C11 for a slot no longer in Party.ChampionCount; compact only that
 * stale owner before a later invalid input leaves it pending until its due
 * tick. F0407 can schedule C04 and C11 from the same action, but C04's
 * SOUND.C C20 layout has no champion owner and is deliberately outside this
 * cleanup. */
static void orch_cleanup_invalid_action_enable_receipts_compat(
    struct GameWorld_Compat* world,
    int championIndex)
{
    struct TimelineQueue_Compat staged;
    int partyChampionCount;
    int newEventCount;
    int readIndex;
    int writeIndex = 0;

    if (!world || championIndex < 0) return;
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        (void)DM1_PC34_C11_ClearRemovedOwner(world, championIndex);
        return;
    }
    partyChampionCount = world->party.championCount;
    if (partyChampionCount < 0) partyChampionCount = 0;
    if (partyChampionCount > CHAMPION_MAX_PARTY) {
        partyChampionCount = CHAMPION_MAX_PARTY;
    }
    staged = world->timeline;
    for (readIndex = 0; readIndex < staged.count; ++readIndex) {
        const struct TimelineEvent_Compat* event =
            &staged.events[readIndex];
        if (event->kind == TIMELINE_EVENT_ENABLE_CHAMPION_ACTION &&
            event->aux0 == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
            event->aux2 == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
            event->aux4 == championIndex &&
            (championIndex >= CHAMPION_MAX_PARTY ||
             championIndex >= partyChampionCount)) {
            continue;
        }
        staged.events[writeIndex++] = *event;
    }
    newEventCount = writeIndex;
    while (writeIndex < staged.count) {
        memset(&staged.events[writeIndex++], 0,
               sizeof(staged.events[0]));
    }
    staged.count = newEventCount;
    (void)F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
}

void DM1_V1_F0407_ClearRemovedChampionActionReceiptsPc34Compat(
    struct GameWorld_Compat* world,
    int championIndex)
{
    /* ReDMCSB REVIVE.C F0282 C162 removes the candidate from the party;
     * TIMELINE.C C11 later dispatches solely by its stored Priority.  The
     * original event has no generation field, so the host must discard it
     * while the removed slot is absent, before a different mirror can take
     * the same party ordinal. */
    orch_cleanup_invalid_action_enable_receipts_compat(world, championIndex);
}

/* ReDMCSB CHAMPION.C F0330:2233-2255 owns the single pending C11 event
 * per champion. A later disable replaces its prior event using the source
 * half-distance timing rule. MENU.C F0407 alone changes SlotOrdinal to
 * C01's ordinal after a successful throw; this producer must not invent a
 * refill target for every disabled action. */
int DM1_V1_F0330_ScheduleEnableChampionActionPc34Compat(
    struct GameWorld_Compat* world,
    int championIndex,
    int ticks)
{
    struct TimelineEvent_Compat event;
    struct TimelineQueue_Compat staged;
    uint32_t targetTick;
    int i;

    if (!world || championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        championIndex >= world->party.championCount || ticks <= 0) {
        orch_cleanup_invalid_action_enable_receipts_compat(world, championIndex);
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        return DM1_PC34_C11_Schedule(world, championIndex, ticks);
    targetTick = world->gameTick + (uint32_t)ticks;
    staged = world->timeline;
    for (i = 0; i < staged.count; ++i) {
        struct TimelineEvent_Compat* prior = &staged.events[i];
        uint32_t currentTick;

        if (prior->kind != TIMELINE_EVENT_ENABLE_CHAMPION_ACTION ||
            prior->aux0 != DM1_EVENT_ENABLE_CHAMPION_ACTION ||
            prior->aux2 != DM1_EVENT_ENABLE_CHAMPION_ACTION ||
            prior->aux4 != championIndex) {
            continue;
        }
        currentTick = prior->fireAtTick;
        if (targetTick >= currentTick) {
            targetTick += (currentTick - world->gameTick) >> 1;
        } else {
            targetTick = currentTick + ((uint32_t)ticks >> 1);
        }
        memmove(prior, prior + 1,
                (size_t)(staged.count - i - 1) * sizeof(*prior));
        --staged.count;
        memset(&staged.events[staged.count], 0,
               sizeof(staged.events[staged.count]));
        break;
    }
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_ENABLE_CHAMPION_ACTION;
    event.fireAtTick = targetTick;
    event.mapIndex = world->party.mapIndex;
    event.mapX = world->party.mapX;
    event.mapY = world->party.mapY;
    /* F0330 writes EVENT.Priority plus B.SlotOrdinal == 0. A proven
     * MENU.C F0407 throw route may later set ordinal two on this C11. */
    event.aux0 = DM1_EVENT_ENABLE_CHAMPION_ACTION;
    event.aux1 = 0;
    event.aux2 = DM1_EVENT_ENABLE_CHAMPION_ACTION;
    event.aux4 = championIndex;
    if (!F0721_TIMELINE_Schedule_Compat(&staged, &event)) return 0;
    return F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
}

int DM1_V1_F0407_MarkPendingThrowActionHandPc34Compat(
    struct GameWorld_Compat* world,
    int championIndex)
{
    int found = -1;
    int i;

    if (!world || championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        championIndex >= world->party.championCount) {
        orch_cleanup_invalid_action_enable_receipts_compat(world, championIndex);
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        return DM1_PC34_C11_MarkActionHand(world, championIndex);
    /* ReDMCSB MENU.C F0407:1613-1617 reaches this only after F0328 has
     * accepted the action-hand throw. It writes the indexed F0330 event's
     * B.SlotOrdinal to M000_INDEX_TO_ORDINAL(C01_SLOT_ACTION_HAND) == 2.
     * Firestaff has no Champion.EnableActionEventIndex mirror, so accept
     * exactly one still-pending typed C11 owner and fail closed otherwise. */
    for (i = 0; i < world->timeline.count; ++i) {
        const struct TimelineEvent_Compat* event = &world->timeline.events[i];

        if (event->kind != TIMELINE_EVENT_ENABLE_CHAMPION_ACTION ||
            event->aux0 != DM1_EVENT_ENABLE_CHAMPION_ACTION ||
            event->aux2 != DM1_EVENT_ENABLE_CHAMPION_ACTION ||
            event->aux4 != championIndex || event->aux1 != 0 ||
            event->fireAtTick < world->gameTick) {
            continue;
        }
        if (found >= 0) return 0;
        found = i;
    }
    if (found < 0) return 0;
    world->timeline.events[found].aux1 = 2;
    return 1;
}

static void orch_f0330_schedule_action_disabled_emissions_compat(
    struct GameWorld_Compat* world,
    const struct TickResult_Compat* result)
{
    int i;

    if (!world || !result) return;
    for (i = 0; i < result->emissionCount; ++i) {
        const struct TickEmission_Compat* emission = &result->emissions[i];
        if (emission->kind != EMIT_ACTION_DISABLED) continue;
        (void)DM1_V1_F0330_ScheduleEnableChampionActionPc34Compat(
            world, emission->payload[0], emission->payload[1]);
    }
}

/* ReDMCSB TIMELINE.C F0248:1136-1350 walks the complete wall list in
 * order, changes only TextStrings on the event cell, evaluates C005/C006,
 * consumes C007/C009 F0167 materialized, C008/C010 explosion, and C014/C015
 * live-object launchers, then calls F0271 once after the batch. */
static int orch_dispatch_wall_event_f0248_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result)
{
    int squareIndex;
    unsigned short thing;
    int rotationEffect = DM1_EFFECT_NONE;
    int safety = 0;
    int applied = 0;

    if (!world || !world->dungeon || !world->things || !ev ||
        !world->things->loaded || !world->things->squareFirstThings ||
        ev->aux1 < DM1_EFFECT_SET || ev->aux1 > DM1_EFFECT_TOGGLE ||
        orch_f0248_target_square_type_compat(
            world, ev->mapIndex, ev->mapX, ev->mapY) != DM1_SQUARE_WALL) {
        return 0;
    }
    squareIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, ev->mapIndex, ev->mapX, ev->mapY);
    if (squareIndex < 0 || squareIndex >= world->things->squareFirstThingCount) {
        return 0;
    }

    thing = world->things->squareFirstThings[squareIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int thingIndex = THING_GET_INDEX(thing);
        unsigned short next = orch_next_thing_compat(world->things, thing);

        if (type == THING_TYPE_TEXTSTRING &&
            thingIndex >= 0 && thingIndex < world->things->textStringCount &&
            THING_GET_CELL(thing) == (unsigned int)(ev->cell & 3)) {
            struct DungeonTextString_Compat* text =
                &world->things->textStrings[thingIndex];
            text->visible = (unsigned char)(ev->aux1 == DM1_EFFECT_TOGGLE ?
                !text->visible : ev->aux1 == DM1_EFFECT_SET);
            /* F0248 changes the native TextString.Visible bit, just as
             * F0245 does; the decoded view must not leave raw C02 stale. */
            orch_f0245_write_raw_text_visible_compat(
                world->things, thingIndex, text->visible);
            applied = 1;
        } else if (type == THING_TYPE_SENSOR &&
                   thingIndex >= 0 && thingIndex < world->things->sensorCount) {
            struct DungeonSensor_Compat* sensor = &world->things->sensors[thingIndex];
            struct SensorTriggerResult_Compat trigger;
            int targetSquareType = -1;
            int evaluated = 0;
            int wallRemotePlannedC14[1024];
            struct TimelineQueue_Compat wallRemoteTimeline;

            memset(&trigger, 0, sizeof(trigger));
            if (sensor->sensorType == DM1_SENSOR_WALL_COUNTDOWN) {
                /* F0248 passes the event cell, not the sensor Thing cell,
                 * through F0272 to F0270/F0271. */
                evaluated = F0729_SENSOR_EvaluateWallCountdownEvent_Compat(
                    sensor, ev->aux1, ev->mapX, ev->mapY, ev->cell, &trigger);
                if (evaluated && trigger.triggered && !trigger.isLocal) {
                    /* MOVESENS.C F0272:1198-1207 resolves the destination
                     * square and canonical non-wall cell before F0268. */
                    targetSquareType = orch_f0248_target_square_type_compat(
                        world, ev->mapIndex, sensor->targetMapX, sensor->targetMapY);
                    if (targetSquareType >= 0) {
                        (void)F0724_SENSOR_ResolveEffectDispatch_Compat(
                            sensor, trigger.resolvedEffect, targetSquareType,
                            ev->mapX, ev->mapY, &trigger);
                    }
                }
            } else if (sensor->sensorType == DM1_SENSOR_WALL_AND_OR_GATE) {
                targetSquareType = orch_f0248_target_square_type_compat(
                    world, ev->mapIndex, sensor->targetMapX, sensor->targetMapY);
                if (targetSquareType >= 0) {
                    evaluated = F0730_SENSOR_EvaluateWallAndOrGateEvent_Compat(
                        sensor, ev->cell, ev->aux1, targetSquareType,
                        ev->mapX, ev->mapY, &trigger);
                }
            } else if (sensor->sensorType ==
                           DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_EXPLOSION ||
                       sensor->sensorType ==
                           DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_EXPLOSION) {
                applied |= orch_f0248_consume_explosion_launcher_compat(
                    world, ev, sensor, THING_GET_CELL(thing));
            } else if (sensor->sensorType ==
                           DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_SQUARE_OBJ ||
                       sensor->sensorType ==
                           DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_SQUARE_OBJ) {
                applied |= orch_f0248_consume_square_object_launcher_compat(
                    world, ev, sensor, THING_GET_CELL(thing));
            } else if (sensor->sensorType ==
                           DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_NEW_OBJ ||
                       sensor->sensorType ==
                           DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_NEW_OBJ) {
                applied |= orch_f0248_consume_new_object_launcher_compat(
                    world, ev, sensor, THING_GET_CELL(thing));
            } else if (sensor->sensorType == DM1_SENSOR_WALL_END_GAME) {
                /* ReDMCSB TIMELINE.C F0248:1317-1339 does not cell-filter
                 * C018.  Its M10-visible state transition is immediate;
                 * the F0444/F0446 presentation sequence remains the M11
                 * consumer of world->gameWon. */
                if (F0731_SENSOR_EvaluateWallEndGameEvent_Compat(
                        sensor, THING_GET_CELL(thing), ev->aux1, ev->cell,
                        &trigger) && trigger.triggered &&
                    trigger.endGameGameWon) {
                    world->gameWon = 1;
                    applied = 1;
                }
            }
            if (evaluated && trigger.triggered && !trigger.isLocal) {
                struct TimelineEvent_Compat outgoing;
                wallRemoteTimeline = world->timeline;
                /* F0248:1211/1288 and F0272 require the C006 count or
                 * C005 mask transition and its outgoing effect. Admit the
                 * actual F0721 permutation and affected C14 owners before
                 * updating the native counter or mask.
                 * Earlier wall owners and the dispatcher pop are outside
                 * this per-sensor transaction, not rolled back here. */
                if (!orch_f0248_build_remote_effect_compat(world, ev, &trigger, &outgoing) ||
                    !F0721_TIMELINE_Schedule_Compat(&wallRemoteTimeline, &outgoing) ||
                    !orch_plan_group_timeline_c14_indices_compat(world,
                        &wallRemoteTimeline, wallRemotePlannedC14)) {
                    thing = next;
                    continue;
                }
            }
            if (evaluated) {
                if (trigger.sensorDataChanged) {
                    sensor->sensorData = (unsigned short)trigger.sensorDataAfter;
                    /* TIMELINE.C F0248:1211 (C006) and :1288 (C005)
                     * M041_SET_DATA change only the nine data bits in
                     * the original Type_Data word. */
                    if (world->things->rawThingData[THING_TYPE_SENSOR] &&
                        thingIndex < world->things->thingCounts[THING_TYPE_SENSOR]) {
                        unsigned char* raw = world->things->rawThingData[THING_TYPE_SENSOR] +
                            thingIndex * s_orch_thing_data_byte_count[THING_TYPE_SENSOR] + 2;
                        w_u16(raw, (uint16_t)((r_u16(raw) & 0x007fu) |
                            ((sensor->sensorData & 0x01ffu) << 7)));
                    }
                    applied = 1;
                }
                if (trigger.triggered && trigger.sensorDisabled) {
                    /* F0272 M044 clears only Type, retaining Data/Remote. */
                    applied |= F0272_SENSOR_DisableOnceOnly_Compat(world, thingIndex);
                }
                if (trigger.triggered && trigger.isLocal &&
                    trigger.localEffectValue == DM1_EFFECT_ADD_300XP_STEAL_SKILL) {
                    applied |= orch_f0248_award_steal_skill_xp_compat(
                        world, ev->cell, result);
                } else if (trigger.triggered && trigger.isLocal) {
                    /* F0270 stores the last non-XP local effect. */
                    rotationEffect = trigger.localEffectValue;
                }
                if (trigger.triggered && !trigger.isLocal) {
                    orch_publish_group_timeline_c14_indices_compat(world,
                        &wallRemoteTimeline, wallRemotePlannedC14);
                    applied = 1;
                }
            }
        }
        thing = next;
    }

    if (rotationEffect != DM1_EFFECT_NONE) {
        applied |= F0271_SENSOR_ProcessRotation_Compat(
            world, ev->mapIndex, ev->mapX, ev->mapY, ev->cell,
            rotationEffect);
    }
    return applied;
}

static int orch_cmd_attack_f0407_closed_door_compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    const DM1_WeaponInfo* weaponInfo,
    int hasActionHandWeapon,
    int actionIndex,
    int targetDirection,
    struct TickResult_Compat* result)
{
    const struct DungeonMapDesc_Compat* map;
    struct DungeonMapTiles_Compat* tiles;
    struct DungeonDoor_Compat* door;
    const struct ChampionState_Compat* champion;
    int mapIndex;
    int mapX;
    int mapY;
    int squareIndex;
    int squareByte;
    int doorIndex = -1;
    int attack;
    DM1_ActionClosedDoorMeleeInputPc34 doorPlanIn;
    DM1_ActionClosedDoorMeleePlanPc34 doorPlan;
    DM1_ActionClosedDoorDestructionInputPc34 destructionIn;
    DM1_ActionClosedDoorDestructionPlanPc34 destructionPlan;

    if (!world || !input || !weaponInfo || !world->dungeon ||
        !world->dungeon->tiles || !world->dungeon->maps) {
        return 0;
    }
    memset(&doorPlanIn, 0, sizeof(doorPlanIn));
    memset(&doorPlan, 0, sizeof(doorPlan));
    doorPlanIn.actionIndex = actionIndex;
    if (!dm1_v1_action_closed_door_melee_plan_f0407_pc34(
            &doorPlanIn, &doorPlan) ||
        !doorPlan.valid ||
        !doorPlan.isClosedDoorMeleeAction) {
        return 0;
    }

    orch_cmd_attack_target_square_compat(
        world, targetDirection, &mapIndex, &mapX, &mapY);
    if (mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount) {
        return 0;
    }
    map = &world->dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= (int)map->width ||
        mapY < 0 || mapY >= (int)map->height) {
        return 0;
    }
    tiles = &world->dungeon->tiles[mapIndex];
    if (!tiles->squareData) return 0;

    squareIndex = (mapX * (int)map->height) + mapY;
    squareByte = (int)tiles->squareData[squareIndex];
    if (((squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
        DUNGEON_ELEMENT_DOOR) {
        return 0;
    }
    if ((squareByte & 0x07) != 4) {
        return 0;
    }
    if (!orch_cmd_attack_find_door_on_square_compat(
            world, mapIndex, mapX, mapY, &doorIndex)) {
        return 1;
    }
    door = &world->things->doors[doorIndex];
    if ((int)input->commandArg1 < 0 ||
        (int)input->commandArg1 >= CHAMPION_MAX_PARTY ||
        (int)input->commandArg1 >= world->party.championCount) {
        return 1;
    }
    champion = &world->party.champions[(int)input->commandArg1];
    if (!champion->present || champion->hp.current == 0) {
        return 1;
    }

    doorPlanIn.observedWoodenThudSound = 1;
    (void)dm1_v1_action_closed_door_melee_plan_f0407_pc34(
        &doorPlanIn, &doorPlan);
    /* MENU.C F0407:1276/1308-1317 keeps ActionPerformed TRUE and uses
     * disable6 independently of F0232 destruction or queue capacity. */
    if (result && champion->hp.current > 0 &&
        orch_f0245_f0248_door_source_bound_compat(world, mapIndex, mapX, mapY)) {
        result->closedDoorMelee.valid = 1;
        result->closedDoorMelee.championIndex = input->commandArg1;
        result->closedDoorMelee.actionIndex = actionIndex;
        result->closedDoorMelee.doorThingIndex = doorIndex;
        result->closedDoorMelee.disabledTicks = doorPlan.disabledTicksOverride;
    }

    /* ReDMCSB MENU.C F0407 lines 1308-1317 handles closed-door melee
     * before F0402/F0231 creature melee.  DM1 owns the branch action/delay
     * plan; M10 keeps live door lookup, F0312 strength, and event scheduling. */
    {
        struct TimelineEvent_Compat thud;
        memset(&thud, 0, sizeof(thud));
        thud.kind = TIMELINE_EVENT_PLAY_SOUND;
        thud.fireAtTick = world->gameTick + 1u;
        thud.mapIndex = mapIndex;
        thud.mapX = mapX;
        thud.mapY = mapY;
        thud.aux0 = ORCH_SOUND_WOODEN_THUD_PC34;
        /* ReDMCSB SOUND.C F0064:1536-1543 schedules the delayed thud as
         * native C20 with B.Location, C.SoundIndex and Sound->Priority.
         * Keep the full receipt so M11 cannot confuse another sound-4
         * producer with F0407's closed-door branch. */
        thud.aux2 = DM1_EVENT_PLAY_SOUND;
        thud.aux4 = ORCH_SOUND_WOODEN_THUD_PRIORITY_PC34;
        (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &thud);
    }

    attack = orch_cmd_attack_f0312_strength_action_hand_compat(
        world, champion, (int)input->commandArg1, weaponInfo,
        hasActionHandWeapon);
    memset(&destructionIn, 0, sizeof(destructionIn));
    memset(&destructionPlan, 0, sizeof(destructionPlan));
    destructionIn.closedDoorState = 1;
    destructionIn.meleeDestructible = door->meleeDestructible;
    destructionIn.attack = attack;
    destructionIn.defense = orch_cmd_attack_door_defense_pc34_compat(world, door);
    destructionIn.destructionDelayTicks = doorPlan.destructionDelayTicks;
    destructionIn.currentTick = world->gameTick;
    destructionIn.mapIndex = mapIndex;
    destructionIn.mapX = mapX;
    destructionIn.mapY = mapY;
    if (dm1_v1_action_closed_door_destruction_plan_f0232_pc34(
            &destructionIn, &destructionPlan) &&
        destructionPlan.valid &&
        destructionPlan.shouldScheduleDestruction) {
        struct TimelineEvent_Compat destruction;
        memset(&destruction, 0, sizeof(destruction));
        destruction.kind = TIMELINE_EVENT_DOOR_DESTRUCTION;
        destruction.fireAtTick = destructionPlan.fireAtTick;
        destruction.mapIndex = destructionPlan.mapIndex;
        destruction.mapX = destructionPlan.mapX;
        destruction.mapY = destructionPlan.mapY;
        destruction.aux0 = destructionPlan.destroyedDoorState;
        (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &destruction);
    }
    return 1;
}

static int orch_reenable_generator_sensor_on_square_compat(
    const struct DungeonDatState_Compat* dungeon,
    struct DungeonThings_Compat* things,
    int mapIndex,
    int mapX,
    int mapY)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;

    if (!dungeon || !things || !things->loaded || !things->squareFirstThings) return 0;
    sftIndex = orch_square_first_thing_list_index_compat(dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= things->squareFirstThingCount) return 0;

    /* ReDMCSB TIMELINE.C:1009-1027, F0246: event C65 scans the
     * target square's thing list and changes the first disabled sensor
     * back to C006_SENSOR_FLOOR_GROUP_GENERATOR.  The full C05 trigger
     * and F0185 insertion path remain separate; this helper only owns
     * the source-locked C65 re-enable mutation. */
    thing = things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_SENSOR && index >= 0 && index < things->sensorCount) {
            struct DungeonSensor_Compat* sensor = &things->sensors[index];
            if (sensor->sensorType == RUNTIME_SENSOR_TYPE_DISABLED &&
                orch_f0245_sensor_source_bound_compat(things, index)) {
                sensor->sensorType = RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR;
                orch_f0245_write_raw_sensor_type_compat(
                    things, index, RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR);
                return 1;
            }
        }
        thing = orch_next_thing_compat(things, thing);
    }
    return 0;
}

static int orch_find_generator_sensor_on_square_compat(
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things,
    int mapIndex,
    int mapX,
    int mapY,
    int* outSensorIndex)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;

    if (outSensorIndex) *outSensorIndex = -1;
    if (!dungeon || !things || !things->loaded || !things->squareFirstThings) return 0;
    sftIndex = orch_square_first_thing_list_index_compat(dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= things->squareFirstThingCount) return 0;

    thing = things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_SENSOR && index >= 0 && index < things->sensorCount) {
            const struct DungeonSensor_Compat* sensor = &things->sensors[index];
            if (sensor->sensorType == RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR) {
                if (outSensorIndex) *outSensorIndex = index;
                return 1;
            }
        }
        thing = orch_next_thing_compat(things, thing);
    }
    return 0;
}

static unsigned short orch_make_thing_ref_compat(int type, int index) {
    return (unsigned short)(((type & 0x0F) << 10) | (index & 0x03FF));
}

static int orch_find_unused_group_slot_compat(
    const struct DungeonThings_Compat* things)
{
    int i;
    if (!things || !things->groups || things->groupCount <= 0) return -1;

    /* ReDMCSB DUNGEON.C:F0166:2077-2137 scans the fixed thing-data
     * array from index 0 and takes the first entry whose Next word is
     * C0xFFFF_THING_NONE.  GROUP.C:F0185:512-521 calls that allocator
     * before initializing a generated group, so C006 generation must
     * reuse an unused source slot instead of growing the group array. */
    for (i = 0; i < things->groupCount; ++i) {
        if (things->groups[i].next == THING_NONE) return i;
    }
    return -1;
}

static int orch_square_has_group_or_party_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY)
{
    unsigned short thing;
    int safety = 0;

    if (!world || !world->dungeon || !world->things) return 0;
    if (world->partyMapIndex == mapIndex &&
        world->party.mapX == mapX && world->party.mapY == mapY) {
        return 1;
    }
    /* GROUP.C F0203:1553 -> F0175:52-67 uses F0161/F0160;
     * DUNGEON.C:1717-1741 gates compact SFT lookup on the Thing-list flag.
     * Counting preceding lists alone aliases an empty destination to the
     * next occupied square, incorrectly blocking a genuine group move. */
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, mapIndex, mapX, mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_GROUP && index >= 0 && index < world->things->groupCount) {
            return 1;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    return 0;
}

/* Materialize exactly the F0202 input record from the loaded DUNGEON square
 * and its C00/C04/C15 chain.  A missing list owner, malformed chain, or an
 * unsupported raw square leaves `available` clear; GROUP.C must not treat it
 * as a walkable corridor. */
static int orch_build_group_movement_facts_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct DM1GroupMovementFacts_Compat* outFacts)
{
    const struct DungeonMapDesc_Compat* map;
    unsigned char square;
    unsigned short thing;
    int squareType;
    int sftIndex;
    int safety = 0;

    if (!outFacts) return 0;
    memset(outFacts, 0, sizeof(*outFacts));
    if (!world || !world->dungeon || !world->things ||
        mapIndex < 0 || mapIndex >= (int)world->dungeon->header.mapCount) {
        return 0;
    }
    map = &world->dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= (int)map->width ||
        mapY < 0 || mapY >= (int)map->height ||
        !orch_read_square_byte_compat(
            world->dungeon, mapIndex, mapX, mapY, &square)) {
        return 0;
    }
    squareType = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    if (squareType < DUNGEON_ELEMENT_WALL ||
        squareType >= DUNGEON_ELEMENT_COUNT) {
        return 0;
    }

    outFacts->available = 1;
    outFacts->inBounds = 1;
    outFacts->isWall = squareType == DUNGEON_ELEMENT_WALL;
    outFacts->isStairs = squareType == DUNGEON_ELEMENT_STAIRS;
    outFacts->isOpenPit = squareType == DUNGEON_ELEMENT_PIT &&
        (square & 0x08u) && !(square & 0x01u);
    outFacts->isImaginaryPit = squareType == DUNGEON_ELEMENT_PIT &&
        (square & 0x01u);
    outFacts->isFakeWall = squareType == DUNGEON_ELEMENT_FAKEWALL;
    outFacts->isOpenFakeWall = outFacts->isFakeWall && (square & 0x04u);
    outFacts->isImaginaryFakeWall = outFacts->isFakeWall &&
        (square & 0x01u);
    outFacts->doorBlocksCreature = squareType == DUNGEON_ELEMENT_DOOR &&
        !F0707_MOVEMENT_IsSquarePassableForContext_Compat(
            world->dungeon, mapIndex, mapX, mapY,
            MOVEMENT_PASS_CTX_CREATURE);
    outFacts->occupiedByParty = world->party.mapIndex == mapIndex &&
        world->party.mapX == mapX && world->party.mapY == mapY;

    if (!(square & DUNGEON_SQUARE_MASK_THING_LIST)) return 1;
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount ||
        !world->things->squareFirstThings) {
        memset(outFacts, 0, sizeof(*outFacts));
        return 0;
    }
    thing = world->things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        unsigned short next = orch_next_thing_compat(world->things, thing);

        if (type == THING_TYPE_GROUP) {
            if (index < 0 || index >= world->things->groupCount ||
                !world->things->groups) goto malformed;
            outFacts->occupiedByGroup = 1;
        } else if (type == THING_TYPE_EXPLOSION) {
            if (index < 0 || index >= world->things->explosionCount ||
                !world->things->explosions) goto malformed;
            if (world->things->explosions[index].type == C050_EXPLOSION_FLUXCAGE) {
                outFacts->hasFluxcage = 1;
            }
        } else if (type < THING_TYPE_DOOR || type > THING_TYPE_EXPLOSION ||
                   index < 0 || index >= world->things->thingCounts[type] ||
                   !world->things->rawThingData[type]) {
            goto malformed;
        }
        if (next == THING_NONE) goto malformed;
        thing = next;
    }
    if (safety >= 64) goto malformed;
    return 1;

malformed:
    memset(outFacts, 0, sizeof(*outFacts));
    return 0;
}

/* Exported form of the F0202 fact builder.  See the header for the contract;
 * M11's creature tick loop drives F0810/F0811 through this same snapshot. */
int F0890g_ORCH_BuildGroupMovementFacts_Compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct DM1GroupMovementFacts_Compat* outFacts)
{
    return orch_build_group_movement_facts_compat(
        world, mapIndex, mapX, mapY, outFacts);
}


/* MOVESENS.C F0267 consumes the C01 record that is physically linked to
 * the open C08 square.  A decoded DungeonTeleporter cache is useful for
 * routing, but it is not an authority: imports and live mutations can leave
 * it stale.  Keep every teleporter route behind the six source bytes. */
static int orch_teleporter_source_bound_compat(
    const struct DungeonThings_Compat* things,
    int teleporterIndex)
{
    const struct DungeonTeleporter_Compat* teleporter;
    const unsigned char* raw;
    unsigned short fields;
    unsigned short destination;

    if (!things || !things->teleporters || teleporterIndex < 0 ||
        teleporterIndex >= things->teleporterCount ||
        teleporterIndex >= things->thingCounts[THING_TYPE_TELEPORTER]) {
        return 0;
    }
    raw = dm1_v1_dungeon_get_thing_data_pc34(
        things, orch_make_thing_ref_compat(THING_TYPE_TELEPORTER,
                                            teleporterIndex));
    if (!raw) return 0;
    teleporter = &things->teleporters[teleporterIndex];
    fields = r_u16(raw + 2);
    destination = r_u16(raw + 4);
    return r_u16(raw) == teleporter->next &&
           (unsigned int)(fields & 0x1fu) == teleporter->targetMapX &&
           (unsigned int)((fields >> 5) & 0x1fu) == teleporter->targetMapY &&
           (unsigned int)((fields >> 10) & 0x03u) == teleporter->rotation &&
           (unsigned int)((fields >> 12) & 0x01u) ==
               teleporter->absoluteRotation &&
           (unsigned int)((fields >> 13) & 0x03u) == teleporter->scope &&
           (unsigned int)((fields >> 15) & 0x01u) == teleporter->audible &&
           (unsigned int)((destination >> 8) & 0xffu) ==
               teleporter->targetMapIndex;
}

static int orch_find_teleporter_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct DungeonTeleporter_Compat* outTeleporter)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;

    if (!world || !world->dungeon || !world->things || !outTeleporter) return 0;
    if (!world->things->teleporters || world->things->teleporterCount <= 0) return 0;
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    thing = world->things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_TELEPORTER &&
            index >= 0 && index < world->things->teleporterCount) {
            if (!orch_teleporter_source_bound_compat(world->things, index)) {
                return 0;
            }
            *outTeleporter = world->things->teleporters[index];
            return 1;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    return 0;
}

static int orch_resolve_group_f0267_teleporter_destination_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    int* inOutMapIndex,
    int* inOutMapX,
    int* inOutMapY,
    struct OrchTeleporterBuzzList_Compat* outTeleporterBuzzes)
{
    int remaining;

    orch_teleporter_buzz_list_init_compat(outTeleporterBuzzes);
    if (!world || !world->dungeon || !inOutMapIndex || !inOutMapX || !inOutMapY) return 0;

    /* ReDMCSB MOVESENS.C:F0267_MOVE_GetMoveResult_CPSCE source lock:
     * - lines 453-454 choose MASK0x0001_SCOPE_CREATURES for group moves.
     * - lines 469-472 bound chained teleporter/pit moves (PC34 branch: 100).
     * - lines 474-492 require an open teleporter, creature scope, and then
     *   switch to TargetMapIndex/TargetMapX/TargetMapY.
     * - lines 520-524 request M560 at the target on each audible group teleporter hop.
     * This helper intentionally owns only the C006/F0185 and event60/61
     * group-teleporter destination subcase. GROUP.C:F0185:543 and
     * TIMELINE.C:F0252:1534 pass CM1_MAPX_NOT_ON_A_SQUARE, so the
     * MOVESENS.C:F0267:432-435 projectile-impact precheck is not entered
     * for generated/deferred insertion. F0262 still rotates every C04
     * creature as each admitted teleporter hop is consumed. */
    for (remaining = 100; remaining > 0; --remaining) {
        const struct DungeonMapDesc_Compat* map;
        unsigned char squareByte;
        int squareIndex;
        int squareType;
        struct DungeonTeleporter_Compat tp;
        int teleporterFound;
        DM1_V1_GroupTeleporterDestinationPlanPc34 plan;

        if (*inOutMapIndex < 0 || *inOutMapIndex >= (int)world->dungeon->header.mapCount) break;
        map = &world->dungeon->maps[*inOutMapIndex];
        if (*inOutMapX < 0 || *inOutMapX >= map->width ||
            *inOutMapY < 0 || *inOutMapY >= map->height) break;
        if (!world->dungeon->tiles || !world->dungeon->tiles[*inOutMapIndex].squareData) break;

        squareIndex = (*inOutMapX * map->height) + *inOutMapY;
        squareByte = world->dungeon->tiles[*inOutMapIndex].squareData[squareIndex];
        squareType = (squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        memset(&tp, 0, sizeof(tp));
        teleporterFound = orch_find_teleporter_on_square_compat(
            world, *inOutMapIndex, *inOutMapX, *inOutMapY, &tp);
        if (!DM1_V1_PlanGroupTeleporterDestinationF0267Pc34Compat(
                squareType, DUNGEON_ELEMENT_TELEPORTER,
                (squareByte & 0x08) ? 1 : 0, teleporterFound,
                (int)tp.scope, (int)tp.audible, (int)tp.targetMapIndex,
                (int)tp.targetMapX, (int)tp.targetMapY, *inOutMapIndex,
                *inOutMapX, *inOutMapY,
                (int)world->dungeon->header.mapCount, &plan) ||
            !plan.valid || !plan.shouldTeleport) {
            break;
        }

        if (groupIndex >= 0 && world->things && world->things->groups &&
            groupIndex < world->things->groupCount) {
            struct DungeonGroup_Compat* group = &world->things->groups[groupIndex];
            const struct CreatureBehaviorProfile_Compat* profile =
                F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, (int)group->creatureType);
            DM1_V1_TeleporterDefPc34 rotationTeleporter;
            unsigned int rotatedDirections;
            unsigned int rotatedCells;
            unsigned int directions;
            unsigned int cells;
            int creatureSize;
            int activeIndex = -1;

            if (!profile) return 0;
            creatureSize = profile->attributes & DM1_ATTR_SIZE_MASK;

            memset(&rotationTeleporter, 0, sizeof(rotationTeleporter));
            rotationTeleporter.destFacing = (int)tp.rotation;
            rotationTeleporter.absoluteRotation = tp.absoluteRotation ? 1 : 0;
            if (*inOutMapIndex == world->partyMapIndex) {
                int active;
                for (active = 0; active < world->creatureAICount; ++active) {
                    if (world->creatureAI[active].reserved0 == groupIndex) {
                        activeIndex = active;
                        break;
                    }
                }
            }
            /* F0185 creates a raw C04 before F0267 links it or F0183 adds
             * ACTIVE_GROUP state. F0145/F0147 correctly require the active
             * row for an existing party-map group, so seed this new/unlinked
             * case from its source C04 fields and write the F0262 rotation
             * back to that raw record. */
            if (*inOutMapIndex == world->partyMapIndex && activeIndex < 0) {
                static const unsigned char directionsByIndex[4] = {
                    0x00u, 0x55u, 0xaau, 0xffu
                };
                directions = directionsByIndex[group->direction & 0x03u];
                cells = group->cells;
            } else if (!dm1_v1_dungeon_get_group_directions_f0147_pc34(
                           world->things, world->creatureAI, world->creatureAICount,
                           world->partyMapIndex, *inOutMapIndex, groupIndex,
                           &directions) ||
                       !dm1_v1_dungeon_get_group_cells_f0145_pc34(
                           world->things, world->creatureAI, world->creatureAICount,
                           world->partyMapIndex, *inOutMapIndex, groupIndex,
                           &cells)) {
                return 0;
            }
            if (!DM1_V1_ApplyGroupTeleporterRotationF0262Pc34Compat(
                    &rotationTeleporter, (int)group->count, creatureSize,
                    directions, cells,
                    &rotatedDirections, &rotatedCells)) {
                return 0;
            }
            if (*inOutMapIndex == world->partyMapIndex && activeIndex < 0) {
                group->direction = (unsigned char)(rotatedDirections & 0x03u);
                group->cells = (unsigned char)(rotatedCells & 0xffu);
                orch_write_raw_group_compat(world->things, groupIndex);
            } else if (!dm1_v1_dungeon_set_group_directions_f0148_pc34(
                           world->things, world->creatureAI, world->creatureAICount,
                           world->partyMapIndex, *inOutMapIndex, groupIndex,
                           rotatedDirections) ||
                       !dm1_v1_dungeon_set_group_cells_f0146_pc34(
                           world->things, world->creatureAI, world->creatureAICount,
                           world->partyMapIndex, *inOutMapIndex, groupIndex,
                           rotatedCells)) {
                return 0;
            }
        }

        *inOutMapIndex = plan.targetMapIndex;
        *inOutMapX = plan.targetMapX;
        *inOutMapY = plan.targetMapY;
        if (plan.shouldEmitAudibleBuzz) {
            orch_record_teleporter_buzz_compat(
                outTeleporterBuzzes, *inOutMapIndex, *inOutMapX, *inOutMapY);
        }
        if (plan.shouldStopChain) break;
    }
    return 1;
}


static int orch_group_level_change_location_compat(
    const struct DungeonDatState_Compat* dungeon,
    int sourceMapIndex,
    int levelDelta,
    int* mapX,
    int* mapY)
{
    const struct DungeonMapDesc_Compat* sourceMap;
    int globalX;
    int globalY;
    int targetLevel;
    int i;

    if (!dungeon || !dungeon->maps || !mapX || !mapY ||
        sourceMapIndex < 0 || sourceMapIndex >= (int)dungeon->header.mapCount) {
        return -1;
    }

    sourceMap = &dungeon->maps[sourceMapIndex];
    globalX = (int)sourceMap->offsetMapX + *mapX;
    globalY = (int)sourceMap->offsetMapY + *mapY;
    targetLevel = (int)sourceMap->level + levelDelta;

    for (i = 0; i < (int)dungeon->header.mapCount; ++i) {
        const struct DungeonMapDesc_Compat* targetMap = &dungeon->maps[i];
        if ((int)targetMap->level == targetLevel &&
            globalX >= (int)targetMap->offsetMapX &&
            globalX < (int)targetMap->offsetMapX + (int)targetMap->width &&
            globalY >= (int)targetMap->offsetMapY &&
            globalY < (int)targetMap->offsetMapY + (int)targetMap->height) {
            *mapX = globalX - (int)targetMap->offsetMapX;
            *mapY = globalY - (int)targetMap->offsetMapY;
            return i;
        }
    }
    return -1;
}

static unsigned short orch_thing_with_cell_compat(unsigned short thing, int cell)
{
    return (unsigned short)((thing & 0x3FFFu) | (unsigned short)((cell & 0x03) << 14));
}

static int orch_set_next_thing_compat(
    struct DungeonThings_Compat* things,
    unsigned short thing,
    unsigned short nextThing)
{
    int type = THING_GET_TYPE(thing);
    int index = THING_GET_INDEX(thing);

    if (!things || index < 0) return 0;
    switch (type) {
        case THING_TYPE_DOOR:
            if (index >= things->doorCount || !things->doors) return 0;
            things->doors[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_TELEPORTER:
            if (index >= things->teleporterCount || !things->teleporters) return 0;
            things->teleporters[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_TEXTSTRING:
            if (index >= things->textStringCount || !things->textStrings) return 0;
            things->textStrings[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_SENSOR:
            if (index >= things->sensorCount || !things->sensors) return 0;
            things->sensors[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_GROUP:
            if (index >= things->groupCount || !things->groups) return 0;
            things->groups[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_WEAPON:
            if (index >= things->weaponCount || !things->weapons) return 0;
            things->weapons[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_ARMOUR:
            if (index >= things->armourCount || !things->armours) return 0;
            things->armours[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_SCROLL:
            if (index >= things->scrollCount || !things->scrolls) return 0;
            things->scrolls[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_POTION:
            if (index >= things->potionCount || !things->potions) return 0;
            things->potions[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_CONTAINER:
            if (index >= things->containerCount || !things->containers) return 0;
            things->containers[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_JUNK:
            if (index >= things->junkCount || !things->junks) return 0;
            things->junks[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_PROJECTILE:
            if (index >= things->projectileCount || !things->projectiles) return 0;
            things->projectiles[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        case THING_TYPE_EXPLOSION:
            if (index >= things->explosionCount || !things->explosions) return 0;
            things->explosions[index].next = nextThing;
            orch_write_raw_next_compat(things, thing);
            return 1;
        default:
            return 0;
    }
}


static int orch_unlink_thing_from_square_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short thingToUnlink)
{
    int sftIndex;
    unsigned short thing;
    unsigned short previous = THING_NONE;
    unsigned short target = (unsigned short)(thingToUnlink & 0x3FFFu);
    int safety = 0;

    if (!world || !world->dungeon || !world->things) return 0;
    if (thingToUnlink == THING_NONE || thingToUnlink == THING_ENDOFLIST) return 0;
    /* DUNGEON.C F0164 also removes an empty square's SFT entry, clears
     * its list flag and adjusts subsequent column offsets. Merely writing
     * END_OF_LIST strands the square and prevents later source insertion. */
    if (world->dungeon->columnsCumulativeSquareFirstThingCount &&
        world->dungeon->dungeonColumnCount > 0) {
        return orch_unlink_thing_from_list_receipts_pc34(world, thingToUnlink, THING_ENDOFLIST,
            mapIndex, mapX, mapY);
    }
    sftIndex = orch_square_first_thing_list_index_compat(world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    thing = world->things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        unsigned short nextThing = orch_next_thing_compat(world->things, thing);
        if ((unsigned short)(thing & 0x3FFFu) == target) {
            if (previous == THING_NONE) {
                world->things->squareFirstThings[sftIndex] = nextThing;
            } else if (!orch_set_next_thing_compat(world->things, previous, nextThing)) {
                return 0;
            }
            (void)orch_set_next_thing_compat(world->things, thingToUnlink, THING_ENDOFLIST);
            return 1;
        }
        previous = thing;
        thing = nextThing;
    }
    return 0;
}

static int orch_c24_find_fluxcage_thing_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    unsigned short* outThing)
{
    unsigned short thing;
    unsigned short expected;
    int matches = 0;
    /* TIMELINE.C F0261:1906-1916 owns the exact linked C15;
     * DUNGEON.C F0164:1909-1917 searches through the native chain.
     * Four type bits plus ten index bits bound physical rows; cells alias. */
    enum { C24_BARE_THING_CAPACITY = 1 << 14 };
    int safety = 0;

    if (outThing) *outThing = THING_NONE;
    if (!world || !world->dungeon || !world->things || !ev ||
        ev->kind != TIMELINE_EVENT_REMOVE_FLUXCAGE ||
        ev->aux0 < 0 || ev->aux0 >= EXPLOSION_LIST_CAPACITY ||
        ev->aux1 != C050_EXPLOSION_FLUXCAGE || ev->aux2 < 0 ||
        ev->aux2 > 0xffff || ev->aux4 != 0 || ev->cell != 0 ||
        ev->mapIndex < 0 ||
        ev->mapIndex >= (int)world->dungeon->header.mapCount ||
        ev->mapX < 0 || ev->mapY < 0 ||
        ev->mapX >= (int)world->dungeon->maps[ev->mapIndex].width ||
        ev->mapY >= (int)world->dungeon->maps[ev->mapIndex].height ||
        world->explosions.entries[ev->aux0].reserved0 == 0 ||
        world->explosions.entries[ev->aux0].explosionType !=
            C050_EXPLOSION_FLUXCAGE ||
        world->explosions.entries[ev->aux0].mapIndex != ev->mapIndex ||
        world->explosions.entries[ev->aux0].mapX != ev->mapX ||
        world->explosions.entries[ev->aux0].mapY != ev->mapY ||
        !world->things->loaded ||
        !world->things->rawThingData[THING_TYPE_EXPLOSION]) {
        return 0;
    }
    expected = (unsigned short)ev->aux2;
    if (THING_GET_TYPE(expected) != THING_TYPE_EXPLOSION ||
        THING_GET_CELL(expected) != 0) {
        return 0;
    }
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < C24_BARE_THING_CAPACITY) {
        const unsigned char* genericRaw = dm1_v1_dungeon_get_thing_data_pc34(
            world->things, thing);
        unsigned short next = orch_next_thing_compat(world->things, thing);
        /* Admit the same native Next chain F0515 will later unlink before
         * any runtime retirement; typed-only legacy rows retain their path. */
        if (world->things->rawThingData[THING_GET_TYPE(thing)] &&
            (!genericRaw || (unsigned short)(genericRaw[0] |
                ((unsigned short)genericRaw[1] << 8)) != next)) return 0;
        int index = (int)THING_GET_INDEX(thing);
        if (thing == expected && THING_GET_TYPE(thing) == THING_TYPE_EXPLOSION &&
            index >= 0 && index < world->things->explosionCount &&
            world->things->explosions &&
            world->things->explosions[index].type ==
                C050_EXPLOSION_FLUXCAGE) {
            const unsigned char* raw = dm1_v1_dungeon_get_thing_data_pc34(
                world->things, thing);
            const struct DungeonExplosion_Compat* source =
                &world->things->explosions[index];
            if (!raw || raw[0] != (unsigned char)(source->next & 0xffu) ||
                raw[1] != (unsigned char)(source->next >> 8) ||
                (raw[2] & 0x7fu) != source->type ||
                ((raw[2] >> 7) & 1u) != source->centered ||
                /* FNV-1a is a uint32_t receipt. Its high bit is valid when
                 * carried through the signed TimelineEvent compatibility
                 * field, so only the all-zero fingerprint is unbound. */
                raw[3] != source->attack || ev->aux3 == 0 ||
                world->explosions.entries[ev->aux0].slotIndex != ev->aux0 ||
                world->explosions.entries[ev->aux0].sourceC15Fingerprint != (uint32_t)ev->aux3 ||
                world->explosions.entries[ev->aux0].sourceC25Priority != 0 ||
                world->explosions.entries[ev->aux0].centered != source->centered ||
                world->explosions.entries[ev->aux0].attack != source->attack ||
                (uint32_t)ev->aux3 != dm1_v1_c24_fluxcage_owner_fingerprint_pc34(raw, 4u)) {
                return 0;
            }
            ++matches;
        }
        thing = next;
    }
    if (thing != THING_ENDOFLIST || safety > C24_BARE_THING_CAPACITY ||
        matches != 1) return 0;
    if (outThing) *outThing = expected;
    return 1;
}

static int orch_c13_find_vi_altar_bones_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    unsigned short* out_thing)
{
    unsigned short thing;
    int safety = 0;

    if (out_thing) *out_thing = THING_NONE;
    if (!world || !world->dungeon || !world->things || !ev ||
        ev->aux4 < 0 || ev->aux4 >= CHAMPION_MAX_PARTY || ev->cell < 0 ||
        ev->cell > 3 || ev->mapIndex < 0 ||
        ev->mapIndex >= (int)world->dungeon->header.mapCount ||
        ev->mapX < 0 || ev->mapY < 0 ||
        ev->mapX >= (int)world->dungeon->maps[ev->mapIndex].width ||
        ev->mapY >= (int)world->dungeon->maps[ev->mapIndex].height) {
        return 0;
    }
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int index = (int)THING_GET_INDEX(thing);
        if (THING_GET_TYPE(thing) == THING_TYPE_JUNK &&
            (int)THING_GET_CELL(thing) == ev->cell &&
            index >= 0 && index < world->things->junkCount &&
            world->things->junks &&
            world->things->junks[index].type == DM1_JUNK_TYPE_BONES &&
            world->things->junks[index].chargeCount == ev->aux4) {
            const unsigned char* raw = dm1_v1_dungeon_get_thing_data_pc34(
                world->things, thing);
            const struct DungeonJunk_Compat* junk = &world->things->junks[index];
            unsigned short bits;
            if (!raw) return 0;
            bits = (unsigned short)((unsigned short)raw[2] |
                                    ((unsigned short)raw[3] << 8));
            if ((unsigned short)((unsigned short)raw[0] |
                                 ((unsigned short)raw[1] << 8)) != junk->next ||
                (bits & 0x7fu) != junk->type ||
                ((bits >> 7) & 1u) != junk->doNotDiscard ||
                ((bits >> 8) & 1u) != junk->cursed ||
                /* ReDMCSB DEFS.H:1499-1515 MEDIA016 JUNK.ChargeCount
                 * occupies bits15:14, matching canonical decode_junk. */
                ((bits >> 14) & 0x03u) != junk->chargeCount) {
                return 0;
            }
            if (out_thing) *out_thing = thing;
            return 1;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    return 0;
}

static int orch_c25_find_source_thing_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    unsigned short* outThing)
{
    unsigned short thing;
    unsigned short matchedThing = THING_NONE;
    const struct ExplosionInstance_Compat* live;
    int matches = 0;
    int safety = 0;

    if (!world || !world->dungeon || !world->things || !ev ||
        !world->things->loaded || !world->things->explosions ||
        !world->things->rawThingData[THING_TYPE_EXPLOSION] ||
        ev->kind != TIMELINE_EVENT_EXPLOSION_ADVANCE ||
        ev->aux0 < 0 || ev->aux0 >= EXPLOSION_LIST_CAPACITY ||
        ev->aux1 < 0 || ev->aux2 < 0 || ev->aux3 == 0 ||
        !dm1_v1_c25_owner_receipt_valid_pc34(ev->aux4) ||
        world->explosions.entries[ev->aux0].reserved0 == 0) {
        return 0;
    }
    live = &world->explosions.entries[ev->aux0];
    if ((uint32_t)ev->aux4 & DM1_C25_OWNER_PRESENT_PC34) {
        unsigned short exact;
        if (live->slotIndex != ev->aux0 ||
            live->sourceC15Fingerprint != (uint32_t)ev->aux3 ||
            live->sourceC25Priority != ev->aux4 ||
            live->explosionType != ev->aux1 || live->attack != ev->aux2 ||
            live->mapIndex != ev->mapIndex || live->mapX != ev->mapX ||
            live->mapY != ev->mapY || live->cell != ev->cell ||
            !dm1_v1_c25_owner_resolve_pc34(world->dungeon, world->things,
                ev->aux4, ev->mapIndex, ev->mapX, ev->mapY, ev->cell,
                ev->aux1, live->centered, ev->aux2, &exact)) return 0;
        if (outThing) *outThing = exact;
        return 1;
    }
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int index = THING_GET_INDEX(thing);
        if (THING_GET_TYPE(thing) == THING_TYPE_EXPLOSION &&
            THING_GET_CELL(thing) == (unsigned int)(ev->cell & 3) &&
            index >= 0 && index < world->things->explosionCount &&
            index < world->things->thingCounts[THING_TYPE_EXPLOSION]) {
            const unsigned char* raw = dm1_v1_dungeon_get_thing_data_pc34(
                world->things, thing);
            const struct DungeonExplosion_Compat* source =
                &world->things->explosions[index];
            if (raw && (unsigned short)(raw[0] |
                        ((unsigned short)raw[1] << 8)) == source->next &&
                (raw[2] & 0x7fu) == source->type &&
                ((raw[2] >> 7) & 1u) == source->centered &&
                raw[3] == source->attack &&
                live->slotIndex == ev->aux0 &&
                live->sourceC15Fingerprint == (uint32_t)ev->aux3 &&
                live->sourceC25Priority == ev->aux4 &&
                live->explosionType == source->type &&
                live->centered == source->centered &&
                live->attack == source->attack &&
                live->mapIndex == ev->mapIndex && live->mapX == ev->mapX &&
                live->mapY == ev->mapY && live->cell == (ev->cell & 3) &&
                source->type == ev->aux1 && source->attack == ev->aux2 &&
                (uint32_t)ev->aux3 ==
                    dm1_v1_c15_layout_fingerprint_pc34(raw, 4u)) {
                ++matches;
                matchedThing = thing;
            }
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    if (matches != 1) return 0;
    if (outThing) *outThing = matchedThing;
    return 1;
}

static int orch_c25_event_source_bound_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev)
{
    return orch_c25_find_source_thing_compat(world, ev, NULL);
}

/* ReDMCSB PROJEXPL.C F0224 keeps C24's C15 Slot until the timer removes the
 * fluxcage. Unlike C25, C24 has no continuation priority; its zero priority
 * and exact raw C15 record are the only admissible F0828/F0829 owner. */
static int orch_c24_event_source_bound_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev)
{
    const struct ExplosionInstance_Compat* live;
    const struct DungeonExplosion_Compat* source;
    const unsigned char* raw;
    unsigned short thing;
    unsigned short cursor;
    int index;
    int matches = 0;
    /* TIMELINE.C F0261:1906-1916 owns the exact linked C15;
     * DUNGEON.C F0164:1909-1917 searches through the native chain.
     * Four type bits plus ten index bits bound physical rows; cells alias. */
    enum { C24_BARE_THING_CAPACITY = 1 << 14 };
    int safety = 0;

    if (!world || !world->dungeon || !world->things || !ev ||
        !world->things->loaded || !world->things->explosions ||
        !world->things->rawThingData[THING_TYPE_EXPLOSION] ||
        ev->kind != TIMELINE_EVENT_REMOVE_FLUXCAGE || ev->aux0 < 0 ||
        ev->aux0 >= EXPLOSION_LIST_CAPACITY || ev->aux1 != C050_EXPLOSION_FLUXCAGE ||
        ev->aux2 < 0 || ev->aux2 > 0xffff || ev->aux3 == 0 || ev->aux4 != 0 ||
        ev->mapIndex < 0 || ev->mapIndex >= (int)world->dungeon->header.mapCount ||
        ev->mapX < 0 || ev->mapY < 0 ||
        ev->mapX >= (int)world->dungeon->maps[ev->mapIndex].width ||
        ev->mapY >= (int)world->dungeon->maps[ev->mapIndex].height) {
        return 0;
    }
    thing = (unsigned short)ev->aux2;
    index = THING_GET_INDEX(thing);
    if (THING_GET_TYPE(thing) != THING_TYPE_EXPLOSION || index < 0 ||
        index >= world->things->explosionCount ||
        index >= world->things->thingCounts[THING_TYPE_EXPLOSION]) {
        return 0;
    }
    cursor = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (cursor != THING_NONE && cursor != THING_ENDOFLIST && safety++ < C24_BARE_THING_CAPACITY) {
        const unsigned char* genericRaw = dm1_v1_dungeon_get_thing_data_pc34(
            world->things, cursor);
        unsigned short next = orch_next_thing_compat(world->things, cursor);
        /* Admit the same native Next chain F0515 will later unlink before
         * any runtime retirement; typed-only legacy rows retain their path. */
        if (world->things->rawThingData[THING_GET_TYPE(cursor)] &&
            (!genericRaw || (unsigned short)(genericRaw[0] |
                ((unsigned short)genericRaw[1] << 8)) != next)) return 0;
        if (cursor == thing) ++matches;
        cursor = next;
    }
    if (cursor != THING_ENDOFLIST || safety > C24_BARE_THING_CAPACITY ||
        matches != 1) return 0;
    raw = dm1_v1_dungeon_get_thing_data_pc34(world->things, thing);
    source = &world->things->explosions[index];
    live = &world->explosions.entries[ev->aux0];
    return raw && source->type == C050_EXPLOSION_FLUXCAGE &&
        (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8)) == source->next &&
        (raw[2] & 0x7fu) == source->type && raw[3] == source->attack &&
        dm1_v1_c24_fluxcage_owner_fingerprint_pc34(raw, 4u) == (uint32_t)ev->aux3 &&
        live->reserved0 != 0 && live->slotIndex == ev->aux0 &&
        live->sourceC15Fingerprint == (uint32_t)ev->aux3 &&
        live->sourceC25Priority == 0 &&
        live->explosionType == C050_EXPLOSION_FLUXCAGE &&
        live->attack == source->attack && live->mapIndex == ev->mapIndex &&
        live->mapX == ev->mapX && live->mapY == ev->mapY;
}

static int orch_c25_prepare_continuation_owner_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct ExplosionInstance_Compat* next)
{
    unsigned short thing;
    int safety = 0;

    if (!world || !world->dungeon || !world->things || !ev || !next ||
        ev->aux3 == 0 || !dm1_v1_c25_owner_receipt_valid_pc34(ev->aux4) ||
        next->sourceC15Fingerprint != (uint32_t)ev->aux3) {
        return 0;
    }
    if ((uint32_t)ev->aux4 & DM1_C25_OWNER_PRESENT_PC34) {
        unsigned char* writable;
        int index;
        if (next->attack < 0 || next->attack > 255 ||
            next->explosionType < 0 || next->explosionType > 127 ||
            !orch_c25_find_source_thing_compat(world, ev, &thing)) return 0;
        index = THING_GET_INDEX(thing);
        writable = world->things->rawThingData[THING_TYPE_EXPLOSION] + (size_t)index * 4u;
        /* F0220:850 increments C100 Type before publishing its C101
         * successor. Preserve Centered and the exact packed owner. */
        writable[2] = (unsigned char)((writable[2] & 0x80u) | next->explosionType);
        world->things->explosions[index].type = (unsigned char)next->explosionType;
        writable[3] = (unsigned char)next->attack;
        world->things->explosions[index].attack = (unsigned char)next->attack;
        next->sourceC15Fingerprint = dm1_v1_c15_layout_fingerprint_pc34(writable, 4u);
        next->sourceC25Priority = ev->aux4;
        return next->sourceC15Fingerprint != 0u;
    }
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        const unsigned char* raw;
        struct DungeonExplosion_Compat* source;
        unsigned char* writable;
        int index = THING_GET_INDEX(thing);
        if (THING_GET_TYPE(thing) != THING_TYPE_EXPLOSION ||
            THING_GET_CELL(thing) != (unsigned int)(ev->cell & 3) ||
            index < 0 || index >= world->things->explosionCount ||
            index >= world->things->thingCounts[THING_TYPE_EXPLOSION]) {
            thing = orch_next_thing_compat(world->things, thing);
            continue;
        }
        raw = dm1_v1_dungeon_get_thing_data_pc34(world->things, thing);
        source = &world->things->explosions[index];
        if (!raw) return 0;
        if (source->type != ev->aux1 || source->attack != ev->aux2 ||
            dm1_v1_c15_layout_fingerprint_pc34(raw, 4u) != (uint32_t)ev->aux3) {
            /* F0220 updates the event's C15, not the first explosion
             * sharing its cell. Other live effects are not owner failures. */
            thing = orch_next_thing_compat(world->things, thing);
            continue;
        }
        writable = world->things->rawThingData[THING_TYPE_EXPLOSION] +
            (size_t)index * 4u;
        writable[3] = (unsigned char)next->attack;
        source->attack = (unsigned char)next->attack;
        next->sourceC15Fingerprint = dm1_v1_c15_layout_fingerprint_pc34(
            writable, 4u);
        next->sourceC25Priority = ev->aux4;
        return next->sourceC15Fingerprint != 0u;
    }
    return 0;
}

static int orch_c13_apply_vi_altar_rebirth_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev)
{
    struct TimelineEvent_Compat next;
    struct ChampionState_Compat* champion;
    unsigned short bones;
    int i;

    if (!world || !ev || ev->aux0 != DM1_EVENT_VI_ALTAR_REBIRTH ||
        ev->aux4 < 0 || ev->aux4 >= CHAMPION_MAX_PARTY || ev->aux1 < 0 ||
        ev->aux1 > 2) {
        return 0;
    }
    champion = &world->party.champions[ev->aux4];
    if (!champion->present) return 0;

    /* ReDMCSB TIMELINE.C F0255:1665-1699 has three separate transitions.
     * Each successor is staged before this handler reports success, so a
     * full queue cannot publish a partial C13 sequence. */
    if (ev->aux1 == 2) {
        struct ExplosionCreateInput_Compat input;
        struct TimelineEvent_Compat explosion_advance;
        int explosion_slot = -1;

        if (world->timeline.count >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline) - 2) return 0;
        memset(&input, 0, sizeof(input));
        input.explosionType = C100_EXPLOSION_REBIRTH_STEP1;
        input.mapIndex = ev->mapIndex;
        input.mapX = ev->mapX;
        input.mapY = ev->mapY;
        input.cell = ev->cell;
        input.currentTick = (int)world->gameTick;
        input.ownerKind = -1;
        input.ownerIndex = ev->aux4;
        input.creatorProjectileSlot = -1;
        if (!F0213_EXPLOSION_Create_Compat(&input, &world->explosions,
                                            &explosion_slot,
                                            &explosion_advance)) {
            return 0;
        }
        next = *ev;
        next.fireAtTick = world->gameTick + 5u;
        next.aux1 = 1;
        if (!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
                world, &explosion_advance) ||
            !F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &next)) {
            return 0;
        }
        return 1;
    }

    if (ev->aux1 == 1) {
        /* The original ends this branch if the matching bones have gone;
         * it does not revive a champion without the exact square-chain hit. */
        if (!orch_c13_find_vi_altar_bones_compat(world, ev, &bones)) return 1;
        if (world->timeline.count >=
                F0720c_TIMELINE_GetCapacity_Compat(&world->timeline) ||
            !orch_unlink_thing_from_square_compat(world, ev->mapIndex,
                                                   ev->mapX, ev->mapY, bones)) {
            return 0;
        }
        /* TIMELINE.C F0255:1684-1687 enables CHANGE8_03_FIX only for
         * MEDIA346. Other or unbound executables retain source orphan bones. */
        if (world->dm1RebirthBonesPolicy == DM1_REBIRTH_BONES_RECLAIM &&
            !orch_set_next_thing_compat(world->things, bones, THING_NONE)) return 0;
        next = *ev;
        next.fireAtTick = world->gameTick + 1u;
        next.aux1 = 0;
        return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &next);
    }

    /* ReDMCSB REVIVE.C F0283:915-937: relocate only if the old cell is
     * occupied by a living champion, clear slots/load, reduce health, and
     * align direction with the party. The M10 state has no UI attribute mask;
     * M11 redraw remains the presentation owner. */
    if (champion->cell <= 3) {
        int occupied = 0;
        for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
            if (i != ev->aux4 && world->party.champions[i].present &&
                world->party.champions[i].hp.current > 0 &&
                world->party.champions[i].cell == champion->cell) {
                occupied = 1;
                break;
            }
        }
        if (occupied) {
            for (i = 0; i < 4; ++i) {
                int used = 0;
                int j;
                for (j = 0; j < CHAMPION_MAX_PARTY; ++j) {
                    if (j != ev->aux4 && world->party.champions[j].present &&
                        world->party.champions[j].hp.current > 0 &&
                        world->party.champions[j].cell == i) {
                        used = 1;
                        break;
                    }
                }
                if (!used) {
                    champion->cell = (unsigned char)i;
                    break;
                }
            }
            if (i == 4) return 0;
        }
    }
    champion->load = 0;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) champion->inventory[i] = THING_NONE;
    {
        RebirthHealthResult_Compat health =
            F0863_RESURRECTION_ComputeRebirthHealth_Compat(
                (int16_t)champion->hp.maximum);
        champion->hp.maximum = (unsigned short)health.newMaxHealth;
        champion->hp.current = (unsigned short)health.newCurrentHealth;
        champion->hp.shifted = (unsigned short)(champion->hp.maximum << 1);
    }
    champion->direction = (unsigned char)world->party.direction;
    return 1;
}

static int orch_write_raw_projectile_f0219_compat(
    struct DungeonThings_Compat* things,
    int projectileIndex);

/* ReDMCSB TIMELINE.C F0255:1665-1699 owns the live C13 rebirth state
 * machine: step 2 stages the rebirth explosion, step 1 consumes the
 * authenticated bones and step 0 applies REVIVE.C F0283.  F0887 is the
 * F0435 save/HOC boundary and deliberately consumes external C13 receipts
 * without chaining, so live hosts (M11) drive the source sequence
 * through this boundary before their general queue dispatch. */
int DM1_V1_F0255_DispatchDueViAltarRebirthPc34Compat(
    struct GameWorld_Compat* world)
{
    int dispatched = 0;
    int i;

    if (!world) return 0;
    for (i = world->timeline.count - 1; i >= 0; --i) {
        struct TimelineEvent_Compat ev;
        struct TimelineQueue_Compat staged;

        if (world->timeline.events[i].kind !=
                TIMELINE_EVENT_VI_ALTAR_REBIRTH ||
            world->timeline.events[i].fireAtTick > world->gameTick) {
            continue;
        }
        ev = world->timeline.events[i];
        staged = world->timeline;
        memmove(&staged.events[i], &staged.events[i + 1],
                (size_t)(staged.count - i - 1) * sizeof(staged.events[0]));
        --staged.count;
        memset(&staged.events[staged.count], 0, sizeof(staged.events[0]));
        /* This removes C13 only. Rebase other physical C49 owners through
         * the strict non-projectile commit; never infer or repair a stale
         * raw/typed receipt from its former numeric index. */
        if (!F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged))
            return dispatched;
        if (orch_c13_apply_vi_altar_rebirth_compat(world, &ev)) {
            ++dispatched;
        }
    }
    return dispatched;
}

/* ReDMCSB PROJEXPL.C F0214:207-223 deletes exactly the Timeline record
 * named by the raw C14 PROJECTILE.EventIndex.  The old compat route swept
 * every C49 with the same host slot, which can discard a distinct queued
 * movement receipt.  The compact host queue has no native event allocator,
 * so accept its physical index only when it still names the exact C49 owner;
 * malformed/imported indexes fail closed. */
static int orch_delete_projectile_event_f0214_compat(
    struct GameWorld_Compat* world,
    int projectileIndex)
{
    const struct TimelineEvent_Compat* event;
    const struct DungeonProjectile_Compat* projectile;
    int i;
    int eventIndex;

    if (!world || projectileIndex < 0 ||
        world->timeline.count < 0 ||
        world->timeline.count >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline)) {
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        return orch_delete_native_queued_projectile_event_pc34(world, projectileIndex);
    eventIndex = -1;
    if (world->things && world->things->projectiles &&
        projectileIndex < world->things->projectileCount) {
        projectile = &world->things->projectiles[projectileIndex];
        eventIndex = (int)projectile->eventIndex;
    }
    if (eventIndex < 0 || eventIndex >= world->timeline.count ||
        world->timeline.events[eventIndex].kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
        world->timeline.events[eventIndex].aux0 != projectileIndex) {
        eventIndex = -1;
        for (i = 0; i < world->timeline.count; ++i) {
            if (world->timeline.events[i].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                world->timeline.events[i].aux0 == projectileIndex) {
                eventIndex = i;
                break;
            }
        }
    }
    if (eventIndex < 0) return 1;
    event = &world->timeline.events[eventIndex];

    for (i = eventIndex + 1; i < world->timeline.count; ++i) {
        world->timeline.events[i - 1] = world->timeline.events[i];
    }
    --world->timeline.count;
    memset(&world->timeline.events[world->timeline.count], 0,
           sizeof(world->timeline.events[world->timeline.count]));

    /* Queue compaction changes only later host positions.  Preserve the
     * native C14 owner relation for every live record that named one. */
    for (i = 0; i < world->things->projectileCount; ++i) {
        struct DungeonProjectile_Compat* candidate =
            &world->things->projectiles[i];
        if (candidate->eventIndex != 0xFFFFu &&
            candidate->eventIndex > (unsigned short)eventIndex) {
            --candidate->eventIndex;
            if (!orch_write_raw_projectile_f0219_compat(world->things, i)) {
                return 0;
            }
        }
    }
    return 1;
}

/* The host queue is ordered rather than the original fixed EVENT pool.  Keep
 * a decoded C14 EventIndex coherent whenever its physical owner moves left
 * after dispatch.  An index of zero may name the event being dispatched, so
 * it is retained until F0214/F0215 or F0219 resolves that owner. */
static void orch_shift_projectile_event_indexes_after_pop_compat(
    struct GameWorld_Compat* world)
{
    int i;

    if (!world || !world->things || !world->things->projectiles) return;
    for (i = 0; i < world->things->projectileCount; ++i) {
        struct DungeonProjectile_Compat* projectile =
            &world->things->projectiles[i];
        if (projectile->eventIndex != 0xFFFFu && projectile->eventIndex > 0) {
            --projectile->eventIndex;
            (void)orch_write_raw_projectile_f0219_compat(world->things, i);
        }
    }
}

/* ReDMCSB PROJEXPL.C F0219 owns one C14 record and one live projectile.
 * A loaded raw record is authoritative: do not advance a diverged decoded
 * mirror and then overwrite the original bytes with a synthetic state. */
static int orch_validate_raw_projectile_f0219_compat(
    const struct DungeonThings_Compat* things,
    int projectileIndex)
{
    const struct DungeonProjectile_Compat* projectile;
    const unsigned char* raw;
    unsigned short value;

    if (!things || projectileIndex < 0) {
        return 0;
    }
    if (!things->projectiles || projectileIndex >= things->projectileCount) {
        return 1;
    }
    raw = things->rawThingData[THING_TYPE_PROJECTILE];
    if (!raw) return 1;
    if (things->thingCounts[THING_TYPE_PROJECTILE] < things->projectileCount) {
        return 0;
    }
    projectile = &things->projectiles[projectileIndex];
    raw += (size_t)projectileIndex * 8u;
    value = (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
    if (value != projectile->next) return 0;
    value = (unsigned short)(raw[2] | ((unsigned short)raw[3] << 8));
    if (value != projectile->slot || raw[4] != projectile->kineticEnergy ||
        raw[5] != projectile->attack) {
        return 0;
    }
    value = (unsigned short)(raw[6] | ((unsigned short)raw[7] << 8));
    return value == projectile->eventIndex;
}

static const struct DM1ProjectileEventReceiptPc34_Compat*
orch_projectile_event_receipt_pc34(const struct GameWorld_Compat* world, int owner, int* queued)
{
    const struct DM1ProjectileEventReceiptPc34_Compat *current, *impact;
    int hasCurrent, hasQueued;
    if (!world || owner < 0 || owner >= PROJECTILE_LIST_CAPACITY) return NULL;
    current = &world->pc34CurrentProjectileEvent;
    impact = &world->pc34QueuedProjectileImpacts[owner];
    hasCurrent = current->phase != DM1_CURRENT_PROJECTILE_EVENT_NONE && current->projectileIndex == owner;
    hasQueued = impact->phase != DM1_CURRENT_PROJECTILE_EVENT_NONE;
    if (hasCurrent && hasQueued) return NULL;
    if (hasCurrent) { if (queued) *queued = 0; return current; }
    if (hasQueued && impact->projectileIndex == owner) {
        if (queued) *queued = 1;
        return impact;
    }
    return NULL;
}

static int orch_projectile_source_event_equal_pc34(
    const struct DM1_Event_V1* a, const struct DM1_Event_V1* b)
{
    return a->map_time == b->map_time && a->type == b->type && a->priority == b->priority &&
        a->b_mapX == b->b_mapX && a->b_mapY == b->b_mapY &&
        a->c_cell == b->c_cell && a->c_effect == b->c_effect;
}

/* TIMELINE.C F0239:678-679 copies and frees the EVENT before F0261.
 * Compare the exact checkpoint, not a vacant EVENT slot: nested producers
 * are allowed to reuse sourceEvent's physical address immediately. */
static int orch_current_projectile_checkpoint_matches_pc34(
    const struct GameWorld_Compat* world, int owner)
{
    const struct DM1ProjectileEventReceiptPc34_Compat* receipt;
    int queued;
    if (!world || !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) ||
        !world->things || !world->things->projectiles ||
        !world->things->rawThingData[THING_TYPE_PROJECTILE] ||
        owner < 0 || owner >= PROJECTILE_LIST_CAPACITY ||
        owner >= world->things->projectileCount) return 0;
    receipt = orch_projectile_event_receipt_pc34(world, owner, &queued);
    if (!receipt) return 0;
    if ((receipt->phase != DM1_CURRENT_PROJECTILE_EVENT_POPPED &&
         receipt->phase != DM1_CURRENT_PROJECTILE_EVENT_RETIRING &&
         receipt->phase != DM1_CURRENT_PROJECTILE_EVENT_CONSUMED) ||
        receipt->projectileIndex != owner || receipt->physicalSlot < 0 ||
        receipt->physicalSlot >= world->timeline.capacity ||
        receipt->eventPayload.kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
        receipt->eventPayload.aux0 != owner ||
        (receipt->sourceEvent.type != DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
         receipt->sourceEvent.type != DM1_EVENT_MOVE_PROJECTILE) ||
        world->things->projectiles[owner].eventIndex != receipt->physicalSlot ||
        !orch_validate_raw_projectile_f0219_compat(world->things, owner)) return 0;
    if (queued) {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        if (!F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline,
                receipt->physicalSlot, &source, &payload) ||
            !orch_projectile_source_event_equal_pc34(&source, &receipt->sourceEvent) ||
            memcmp(&payload, &receipt->eventPayload, sizeof(payload))) return 0;
    }
    return !memcmp(receipt->acceptedRaw,
                   world->things->rawThingData[THING_TYPE_PROJECTILE] + (size_t)owner * 8u, 8u) &&
           !memcmp(&receipt->acceptedLive, &world->projectiles.entries[owner],
                   sizeof(receipt->acceptedLive));
}

/* Private progress hook. Each caller first authenticates the previous
 * checkpoint and applies one source transition; arbitrary census callers
 * can only compare, never refresh a divergent owner. Copy object bytes so
 * padding cannot become an independently reconstructed equality oracle. */
static int orch_current_projectile_checkpoint_capture_pc34(
    struct GameWorld_Compat* world, int owner, int phase)
{
    struct DM1ProjectileEventReceiptPc34_Compat* receipt;
    int queued;
    if (!world || !world->things || !world->things->projectiles ||
        !world->things->rawThingData[THING_TYPE_PROJECTILE] ||
        owner < 0 || owner >= PROJECTILE_LIST_CAPACITY ||
        owner >= world->things->projectileCount ||
        !orch_validate_raw_projectile_f0219_compat(world->things, owner)) return 0;
    if (!orch_projectile_event_receipt_pc34(world, owner, &queued)) return 0;
    receipt = queued ? &world->pc34QueuedProjectileImpacts[owner] : &world->pc34CurrentProjectileEvent;
    if (receipt->projectileIndex != owner ||
        receipt->phase == DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    receipt->phase = phase;
    memcpy(&receipt->acceptedOwner, &world->things->projectiles[owner],
           sizeof(receipt->acceptedOwner));
    memcpy(&receipt->acceptedLive, &world->projectiles.entries[owner],
           sizeof(receipt->acceptedLive));
    memcpy(receipt->acceptedRaw,
           world->things->rawThingData[THING_TYPE_PROJECTILE] + (size_t)owner * 8u, 8u);
    return 1;
}

/* PROJEXPL.C F0218:632-638 deletes the still-queued EVENT only after
 * F0217/F0215 returned. Unlike current F0219, this must consume that exact
 * occupied physical slot; C14.EventIndex remains the original stale value. */
static int orch_delete_native_queued_projectile_event_pc34(
    struct GameWorld_Compat* world, int owner)
{
    const struct DM1ProjectileEventReceiptPc34_Compat* receipt;
    struct TimelineQueue_Compat staged;
    struct DM1_Event_V1 removedSource;
    struct TimelineEvent_Compat removedPayload;
    int queued;
    if (!world || !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) ||
        !(receipt = orch_projectile_event_receipt_pc34(world, owner, &queued)) || !queued ||
        receipt->phase != DM1_CURRENT_PROJECTILE_EVENT_CONSUMED ||
        !orch_current_projectile_checkpoint_matches_pc34(world, owner) ||
        world->things->projectiles[owner].next != THING_NONE ||
        !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) return 0;
    staged = world->timeline;
    if (!F0734_TIMELINE_NativeRemove_Compat(&staged, receipt->physicalSlot,
            &removedSource, &removedPayload) ||
        !orch_projectile_source_event_equal_pc34(&removedSource, &receipt->sourceEvent) ||
        memcmp(&removedPayload, &receipt->eventPayload, sizeof(removedPayload))) return 0;
    /* The synchronous F0218 caller immediately retires its live projection
     * and clears the receipt before the next census; there are no callbacks
     * between these operations. No non-projectile commit may delete a C49. */
    world->timeline = staged;
    return 1;
}

/* An EVENT's pose also names one exact linked C14 Thing (including cell).
 * Check the complete claimed square chain, rejecting aliases and cycles. */
static int orch_native_projectile_square_owner_pc34(
    const struct GameWorld_Compat* world, int owner)
{
    const struct ProjectileInstance_Compat* live;
    unsigned short thing, wanted;
    int found = 0, limit = 0;
    if (!world || !world->dungeon || !world->things || owner < 0 ||
        owner >= PROJECTILE_LIST_CAPACITY) return 0;
    live = &world->projectiles.entries[owner];
    wanted = (unsigned short)((THING_TYPE_PROJECTILE << 10) | owner | (live->cell << 14));
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon, world->things,
        live->mapIndex, live->mapX, live->mapY);
    for (int type = 0; type < DUNGEON_THING_TYPE_COUNT; ++type) {
        if (world->things->thingCounts[type] < 0 || world->things->thingCounts[type] > 1024) return 0;
        limit += world->things->thingCounts[type];
    }
    for (int step = 0; thing != THING_ENDOFLIST; ++step) {
        unsigned short next;
        if (thing == THING_NONE || step >= limit) return 0;
        if ((thing & 0x3fffu) == (wanted & 0x3fffu)) {
            if (thing != wanted || ++found != 1) return 0;
        }
        next = F0512_DUNGEON_GetThingNext_Compat(world->things, thing);
        if (next == thing) return 0;
        thing = next;
    }
    return found == 1;
}

static struct DM1ProjectileEventReceiptPc34_Compat*
orch_projectile_receipt_location_pc34(struct GameWorld_Compat* world, int location)
{
    return location == 0 ? &world->pc34CurrentProjectileEvent :
        &world->pc34QueuedProjectileImpacts[location - 1];
}

static void orch_projectile_receipt_set_dispose_pc34(struct OrchProjectileReceiptSetPc34* set)
{
    if (!set) return;
    free(set->entries);
    memset(set, 0, sizeof(*set));
}

static int orch_projectile_receipt_set_snapshot_pc34(
    const struct GameWorld_Compat* world, struct OrchProjectileReceiptSetPc34* set)
{
    int count = 0;
    if (!world || !set) return 0;
    memset(set, 0, sizeof(*set));
    set->native = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    if (!set->native) return 1;
    if (world->pc34NativeTimelineFault) return 0;
    for (int location = 0; location <= PROJECTILE_LIST_CAPACITY; ++location) {
        const struct DM1ProjectileEventReceiptPc34_Compat* receipt = location == 0
            ? &world->pc34CurrentProjectileEvent : &world->pc34QueuedProjectileImpacts[location - 1];
        if (receipt->phase == DM1_CURRENT_PROJECTILE_EVENT_NONE) continue;
        if ((location && receipt->projectileIndex != location - 1) ||
            !orch_current_projectile_checkpoint_matches_pc34(world, receipt->projectileIndex)) return 0;
        set->active[location] = 1;
        ++count;
    }
    if (!count) return 1;
    set->entries = malloc((size_t)count * sizeof(*set->entries));
    if (!set->entries) return 0;
    for (int location = 0; location <= PROJECTILE_LIST_CAPACITY; ++location) {
        const struct DM1ProjectileEventReceiptPc34_Compat* receipt;
        if (!set->active[location]) continue;
        receipt = location == 0 ? &world->pc34CurrentProjectileEvent :
            &world->pc34QueuedProjectileImpacts[location - 1];
        set->entries[set->count].location = location;
        memcpy(&set->entries[set->count].receipt, receipt, sizeof(*receipt));
        ++set->count;
    }
    return 1;
}

/* Rollback callers first restore the exact source list writes. Never erase
 * a new owner or mint authority from a sentinel while restoring checkpoints. */
static int orch_projectile_receipt_set_restore_pc34(
    struct GameWorld_Compat* world, const struct OrchProjectileReceiptSetPc34* set)
{
    if (!world || !set) return 0;
    if (!set->native) return !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    if (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) return 0;
    for (int location = 0; location <= PROJECTILE_LIST_CAPACITY; ++location)
        if (!set->active[location] && orch_projectile_receipt_location_pc34(world, location)->phase !=
                DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    for (int i = 0; i < set->count; ++i)
        memcpy(orch_projectile_receipt_location_pc34(world, set->entries[i].location),
               &set->entries[i].receipt, sizeof(set->entries[i].receipt));
    for (int i = 0; i < set->count; ++i)
        if (!orch_current_projectile_checkpoint_matches_pc34(
                world, set->entries[i].receipt.projectileIndex)) return 0;
    return 1;
}

enum OrchProjectileNextProgressPc34 {
    ORCH_PROJECTILE_NEXT_APPEND = 0,
    ORCH_PROJECTILE_NEXT_UNLINK = 1,
    ORCH_PROJECTILE_NEXT_RESTORE_UNLINK = 2
};

/* F0163/F0164 may change two active owners' list topology, but never their
 * EVENT proof, C14 payload or live flight state. Validate every active
 * receipt before publishing any refreshed checkpoint. */
static int orch_projectile_receipt_set_next_progress_pc34(
    struct GameWorld_Compat* world, const struct OrchProjectileReceiptSetPc34* before,
    int operation, unsigned short target, unsigned short predecessor, unsigned short targetNext)
{
    int changed = 0;
    if (!world || !before) return 0;
    if (!before->native) return !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    if (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) return 0;
    for (int location = 0; location <= PROJECTILE_LIST_CAPACITY; ++location)
        if (!before->active[location] && orch_projectile_receipt_location_pc34(world, location)->phase !=
                DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    for (int i = 0; i < before->count; ++i) {
        const struct OrchProjectileReceiptSetEntryPc34* entry = &before->entries[i];
        const struct DM1ProjectileEventReceiptPc34_Compat* saved = &entry->receipt;
        struct DM1ProjectileEventReceiptPc34_Compat* current =
            orch_projectile_receipt_location_pc34(world, entry->location);
        const unsigned char* raw;
        unsigned short next, expected, ownerThing;
        int owner = saved->projectileIndex;
        if (owner < 0 || owner >= PROJECTILE_LIST_CAPACITY || !world->things ||
            !world->things->projectiles || owner >= world->things->projectileCount ||
            !world->things->rawThingData[THING_TYPE_PROJECTILE] ||
            memcmp(current, saved, sizeof(*saved)) ||
            orch_projectile_event_receipt_pc34(world, owner, NULL) != current ||
            !orch_validate_raw_projectile_f0219_compat(world->things, owner) ||
            memcmp(&world->projectiles.entries[owner], &saved->acceptedLive,
                   sizeof(saved->acceptedLive))) return 0;
        if (entry->location) {
            struct DM1_Event_V1 source;
            struct TimelineEvent_Compat payload;
            if (!F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline, saved->physicalSlot,
                    &source, &payload) ||
                !orch_projectile_source_event_equal_pc34(&source, &saved->sourceEvent) ||
                memcmp(&payload, &saved->eventPayload, sizeof(payload))) return 0;
        }
        raw = world->things->rawThingData[THING_TYPE_PROJECTILE] + (size_t)owner * 8u;
        if (memcmp(raw + 2, saved->acceptedRaw + 2, 6u)) return 0;
        next = r_u16(raw);
        expected = r_u16(saved->acceptedRaw);
        ownerThing = (unsigned short)((THING_TYPE_PROJECTILE << 10) | owner);
        if (operation == ORCH_PROJECTILE_NEXT_APPEND) {
            if (next != expected) {
                if (expected != THING_ENDOFLIST || next != target ||
                    (target & 0x3fffu) == ownerThing || ++changed > 1) return 0;
                expected = target;
            }
        } else if (operation == ORCH_PROJECTILE_NEXT_UNLINK) {
            if ((target & 0x3fffu) == ownerThing) expected = THING_ENDOFLIST;
            else if (predecessor != THING_NONE && (predecessor & 0x3fffu) == ownerThing) {
                if (expected != target) return 0;
                expected = targetNext;
            }
        } else if (operation == ORCH_PROJECTILE_NEXT_RESTORE_UNLINK) {
            if ((target & 0x3fffu) == ownerThing) {
                if (expected != THING_ENDOFLIST) return 0;
                expected = targetNext;
            } else if (predecessor != THING_NONE && (predecessor & 0x3fffu) == ownerThing) {
                if (expected != targetNext) return 0;
                expected = target;
            }
        } else return 0;
        if (next != expected) return 0;
    }
    for (int i = 0; i < before->count; ++i)
        if (!orch_current_projectile_checkpoint_capture_pc34(world,
                before->entries[i].receipt.projectileIndex, before->entries[i].receipt.phase)) return 0;
    return 1;
}

static int orch_projectile_receipt_set_append_progress_pc34(
    struct GameWorld_Compat* world, const struct OrchProjectileReceiptSetPc34* before,
    unsigned short appendedThing)
{
    return orch_projectile_receipt_set_next_progress_pc34(world, before,
        ORCH_PROJECTILE_NEXT_APPEND, appendedThing, THING_NONE, THING_ENDOFLIST);
}

static int orch_projectile_receipt_set_restore_unlink_progress_pc34(
    struct GameWorld_Compat* world, const struct OrchProjectileReceiptSetPc34* before,
    unsigned short target, unsigned short predecessor, unsigned short targetNext)
{
    return orch_projectile_receipt_set_next_progress_pc34(world, before,
        ORCH_PROJECTILE_NEXT_RESTORE_UNLINK, target, predecessor, targetNext);
}

/* Capture the actual packed target and predecessor before F0164 mutates
 * them. Bounded raw traversal rejects an absent target or malformed chain. */
static int orch_projectile_unlink_topology_pc34(
    const struct GameWorld_Compat* world, unsigned short wanted, unsigned short inList,
    int map, int x, int y, unsigned short* target, unsigned short* previous, unsigned short* next)
{
    unsigned short cursor, predecessor = THING_NONE;
    int limit = 0;
    if (!world || !world->things || !world->dungeon) return 0;
    cursor = x >= 0 ? F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, map, x, y) : inList;
    for (int type = 0; type < DUNGEON_THING_TYPE_COUNT; ++type) {
        if (world->things->thingCounts[type] < 0 || world->things->thingCounts[type] > 1024) return 0;
        limit += world->things->thingCounts[type];
    }
    for (int step = 0; cursor != THING_ENDOFLIST; ++step) {
        unsigned short following;
        if (cursor == THING_NONE || step >= limit) return 0;
        following = F0512_DUNGEON_GetThingNext_Compat(world->things, cursor);
        if ((cursor & 0x3fffu) == (wanted & 0x3fffu)) {
            *target = cursor; *previous = predecessor; *next = following;
            return following != THING_NONE && following != cursor;
        }
        if (following == cursor) return 0;
        predecessor = cursor;
        cursor = following;
    }
    return 0;
}

static int orch_link_thing_to_list_receipts_pc34(
    struct GameWorld_Compat* world, unsigned short thing, unsigned short inList,
    int map, int x, int y)
{
    struct OrchProjectileReceiptSetPc34 before;
    int ok;
    if (!world || !world->dungeon || !world->things) return 0;
    if (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        return F0514_DUNGEON_LinkThingToList_Compat(world->dungeon, world->things, thing, inList, map, x, y);
    if (thing == THING_ENDOFLIST) return 1;
    if (!orch_projectile_receipt_set_snapshot_pc34(world, &before)) return 0;
    ok = F0514_DUNGEON_LinkThingToList_Compat(world->dungeon, world->things, thing, inList, map, x, y);
    if (ok) ok = orch_projectile_receipt_set_append_progress_pc34(world, &before, thing);
    if (!ok) world->pc34NativeTimelineFault = 1;
    orch_projectile_receipt_set_dispose_pc34(&before);
    return ok;
}

static int orch_unlink_thing_from_list_receipts_pc34(
    struct GameWorld_Compat* world, unsigned short thing, unsigned short inList,
    int map, int x, int y)
{
    struct OrchProjectileReceiptSetPc34 before;
    unsigned short target, previous, next;
    int ok;
    if (!world || !world->dungeon || !world->things) return 0;
    if (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        return F0515_DUNGEON_UnlinkThingFromList_Compat(world->dungeon, world->things, thing, inList, map, x, y);
    if (thing == THING_ENDOFLIST) return 1;
    if (!orch_projectile_unlink_topology_pc34(world, thing, inList, map, x, y,
            &target, &previous, &next) ||
        !orch_projectile_receipt_set_snapshot_pc34(world, &before)) return 0;
    ok = F0515_DUNGEON_UnlinkThingFromList_Compat(world->dungeon, world->things, thing, inList, map, x, y);
    if (ok) ok = orch_projectile_receipt_set_next_progress_pc34(world, &before,
        ORCH_PROJECTILE_NEXT_UNLINK, target, previous, next);
    if (!ok) world->pc34NativeTimelineFault = 1;
    orch_projectile_receipt_set_dispose_pc34(&before);
    return ok;
}

/* GROUP.C F0209 reaches PROJEXPL.C F0218 while the C14 remains linked to
 * the struck square.  The physical host queue is not an original EVENT
 * pool, so its index is admissible only when it still names the exact C48/C49
 * receipt for this raw C14 owner. */
int F0890g_ORCH_ValidateF0218ImpactOwner_Compat(
    const struct GameWorld_Compat* world,
    int projectileIndex)
{
    const struct DungeonProjectile_Compat* projectile;
    const struct TimelineEvent_Compat* event;
    int eventIndex;

    if (!world || !world->things || !world->things->projectiles ||
        projectileIndex < 0 ||
        projectileIndex >= world->things->projectileCount ||
        !orch_validate_raw_projectile_f0219_compat(
            world->things, projectileIndex) ||
        world->timeline.count < 0 ||
        world->timeline.count >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline)) {
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        if (projectileIndex >= PROJECTILE_LIST_CAPACITY || world->pc34NativeTimelineFault ||
            world->pc34QueuedProjectileImpacts[projectileIndex].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE ||
            (world->pc34CurrentProjectileEvent.phase != DM1_CURRENT_PROJECTILE_EVENT_NONE &&
             world->pc34CurrentProjectileEvent.projectileIndex == projectileIndex) ||
            !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) return 0;
        projectile = &world->things->projectiles[projectileIndex];
        return F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline,
                projectile->eventIndex, &source, &payload) &&
            (source.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS ||
             source.type == DM1_EVENT_MOVE_PROJECTILE) &&
            payload.kind == TIMELINE_EVENT_PROJECTILE_MOVE && payload.aux0 == projectileIndex;
    }
    projectile = &world->things->projectiles[projectileIndex];
    eventIndex = (int)projectile->eventIndex;
    if (eventIndex < 0 || eventIndex >= world->timeline.count) return 1;
    event = &world->timeline.events[eventIndex];
    if (event->kind != TIMELINE_EVENT_PROJECTILE_MOVE) return 1;
    return event->aux0 == projectileIndex;
}

static int orch_write_raw_projectile_f0219_compat(
    struct DungeonThings_Compat* things,
    int projectileIndex)
{
    struct DungeonProjectile_Compat* projectile;
    unsigned char* raw;

    if (!things || projectileIndex < 0) {
        return 0;
    }
    if (!things->projectiles || projectileIndex >= things->projectileCount) {
        return 1;
    }
    projectile = &things->projectiles[projectileIndex];
    raw = things->rawThingData[THING_TYPE_PROJECTILE];
    if (!raw) return 1;
    if (things->thingCounts[THING_TYPE_PROJECTILE] < things->projectileCount) {
        return 0;
    }
    raw += (size_t)projectileIndex * 8u;
    raw[0] = (unsigned char)(projectile->next & 0xffu);
    raw[1] = (unsigned char)(projectile->next >> 8);
    raw[2] = (unsigned char)(projectile->slot & 0xffu);
    raw[3] = (unsigned char)(projectile->slot >> 8);
    raw[4] = projectile->kineticEnergy;
    raw[5] = projectile->attack;
    raw[6] = (unsigned char)(projectile->eventIndex & 0xffu);
    raw[7] = (unsigned char)(projectile->eventIndex >> 8);
    return 1;
}

static int orch_plan_group_timeline_c14_indices_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged,int planned[1024]);
static void orch_publish_group_timeline_c14_indices_compat(
    struct GameWorld_Compat* world,const struct TimelineQueue_Compat* staged,
    const int planned[1024]);

/* F0212:92 / F0219:755-762: run the ACTUAL comparator before deriving any
 * compact queue index. The newly created/just-consumed owner is separate
 * from every unchanged pending C14; no native EVENT address is invented. */
static int orch_plan_projectile_move_insertion_f0219_compat(
    const struct GameWorld_Compat* world,int projectileIndex,
    const struct TimelineEvent_Compat* event,
    struct TimelineQueue_Compat* staged,int planned[1024])
{
    int i,newIndex=-1,matches=0;
    if(!world||!event||!staged||!planned||
       event->kind!=TIMELINE_EVENT_PROJECTILE_MOVE||event->aux0!=projectileIndex||
       projectileIndex<0||projectileIndex>=PROJECTILE_LIST_CAPACITY||
       world->timeline.count<0||world->timeline.count>=
           F0720c_TIMELINE_GetCapacity_Compat(&world->timeline))return 0;
    for(i=0;i<world->timeline.count;i++)
        if(world->timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
           world->timeline.events[i].aux0==projectileIndex)return 0;
    *staged=world->timeline;
    if(!F0721_TIMELINE_Schedule_Compat(staged,event))return 0;
    for(i=0;i<staged->count;i++)
        if(staged->events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
           staged->events[i].aux0==projectileIndex){
            if(memcmp(staged->events+i,event,sizeof(*event)))return 0;
            newIndex=i;++matches;
        }
    if(matches!=1)return 0;
    if(!orch_plan_group_timeline_c14_indices_compat(world,staged,planned))return 0;
    if(!world->things||!world->things->rawThingData[THING_TYPE_PROJECTILE])return 1;
    if(!world->things->projectiles||
       projectileIndex>=world->things->projectileCount||
       world->things->projectileCount>1024||
       world->things->thingCounts[THING_TYPE_PROJECTILE]!=world->things->projectileCount||
       !orch_validate_raw_projectile_f0219_compat(world->things,projectileIndex)||
       world->things->projectiles[projectileIndex].next==THING_NONE)return 0;
    planned[projectileIndex]=newIndex;
    return 1;
}
static int orch_projectile_move_schedule_admissible_f0219_compat(
    const struct GameWorld_Compat* world,int projectileIndex,
    const struct TimelineEvent_Compat* event)
{
    if (world && F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        return projectileIndex >= 0 && projectileIndex < PROJECTILE_LIST_CAPACITY &&
            world->pc34CurrentProjectileEvent.phase == DM1_CURRENT_PROJECTILE_EVENT_POPPED &&
            world->pc34CurrentProjectileEvent.projectileIndex == projectileIndex &&
            world->pc34QueuedProjectileImpacts[projectileIndex].phase == DM1_CURRENT_PROJECTILE_EVENT_NONE &&
            event && event->kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
            event->aux0 == projectileIndex && event->aux2 == DM1_EVENT_MOVE_PROJECTILE &&
            event->fireAtTick <= 0x00ffffffu &&
            world->timeline.count < world->timeline.capacity &&
            orch_current_projectile_checkpoint_matches_pc34(world, projectileIndex) &&
            orch_plan_native_nonprojectile_c14_compat(world, &world->timeline);
    }
    struct TimelineQueue_Compat staged;int planned[1024];
    return orch_plan_projectile_move_insertion_f0219_compat(
        world,projectileIndex,event,&staged,planned);
}
int F0890h_ORCH_AdmitF0219Reschedule_Compat(
    const struct GameWorld_Compat* world,int projectileIndex,
    const struct TimelineEvent_Compat* event)
{
    return orch_projectile_move_schedule_admissible_f0219_compat(world,projectileIndex,event);
}
static int orch_schedule_projectile_move_f0219_compat(
    struct GameWorld_Compat* world,int projectileIndex,
    const struct TimelineEvent_Compat* event)
{
    if (world && F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        struct TimelineQueue_Compat staged, before;
        struct DM1_Event_V1 source;
        struct DM1ProjectileEventReceiptPc34_Compat receipt;
        struct DungeonProjectile_Compat* owner;
        const struct ProjectileInstance_Compat* live;
        unsigned int motion, thing;
        int physical;
        if (!orch_projectile_move_schedule_admissible_f0219_compat(
                world, projectileIndex, event)) return 0;
        live = &world->projectiles.entries[projectileIndex];
        owner = &world->things->projectiles[projectileIndex];
        if (live->mapIndex < 0 || live->mapIndex > 255 ||
            live->mapX < 0 || live->mapX > 31 || live->mapY < 0 || live->mapY > 31 ||
            live->cell < 0 || live->cell > 3 || live->direction < 0 || live->direction > 3 ||
            live->stepEnergy < 0 || live->stepEnergy > 15 ||
            live->firstMoveGraceFlag || event->mapIndex != live->mapIndex ||
            event->mapX != live->mapX || event->mapY != live->mapY ||
            event->cell != live->cell || event->fireAtTick != (uint32_t)live->scheduledAtTick ||
            event->aux4 != world->pc34CurrentProjectileEvent.sourceEvent.priority) return 0;
        thing = (unsigned int)(THING_TYPE_PROJECTILE << 10) |
            (unsigned int)projectileIndex | ((unsigned int)live->cell << 14);
        if ((unsigned int)event->aux1 != thing) return 0;
        motion = (unsigned int)live->mapX | ((unsigned int)live->mapY << 5) |
            ((unsigned int)live->direction << 10) | ((unsigned int)live->stepEnergy << 12);
        /* PROJEXPL.C F0219:675,755-762 edits the copied EVENT and stores
         * F0238's returned physical slot. The popped slot may now belong
         * to a nested C20/C25, so never remove or overwrite it by old index. */
        source = world->pc34CurrentProjectileEvent.sourceEvent;
        source.map_time = DM1_MAP_TIME_MAKE(event->mapIndex, event->fireAtTick);
        source.type = DM1_EVENT_MOVE_PROJECTILE;
        source.b_mapX = (unsigned char)thing;
        source.b_mapY = (unsigned char)(thing >> 8);
        source.c_cell = (unsigned char)motion;
        source.c_effect = (unsigned char)(motion >> 8);
        before = world->timeline;
        staged = before;
        receipt = world->pc34CurrentProjectileEvent;
        if (!F0733_TIMELINE_NativeSchedule_Compat(&staged, &source, event, &physical)) return 0;
        owner->eventIndex = (unsigned short)physical;
        if (!orch_write_raw_projectile_f0219_compat(world->things, projectileIndex)) {
            owner->eventIndex = (unsigned short)receipt.physicalSlot;
            return 0;
        }
        world->timeline = staged;
        memset(&world->pc34CurrentProjectileEvent, 0, sizeof(world->pc34CurrentProjectileEvent));
        if (!orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) {
            world->timeline = before;
            world->pc34CurrentProjectileEvent = receipt;
            owner->eventIndex = (unsigned short)receipt.physicalSlot;
            (void)orch_write_raw_projectile_f0219_compat(world->things, projectileIndex);
            return 0;
        }
        return 1;
    }
    struct TimelineQueue_Compat staged;int planned[1024];
    if(!orch_plan_projectile_move_insertion_f0219_compat(
            world,projectileIndex,event,&staged,planned))return 0;
    orch_publish_group_timeline_c14_indices_compat(world,&staged,planned);
    return 1;
}

/* PROJEXPL.C F0212:92/F0219:762 stores an EVENT-pool index in C14.
 * Native admission preserves those physical owners. The legacy compact
 * adapter below still preflights every C14 affected by an insertion.
 * Admission is read-only and precedes C15, damage and RNG publication. */
static int orch_native_c25_schedule_admissible_compat(
    const struct GameWorld_Compat* world,
    uint32_t fireAtTick,
    int* outInsertIndex)
{
    const struct DungeonThings_Compat* things;
    int insertIndex, i;
    int planned[1024];
    if (!world || world->timeline.count < 0 ||
        world->timeline.count >=
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline)) return 0;
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        /* PROJEXPL.C F0213:157-165 and TIMELINE.C F0238:649-660
         * allocate a physical EVENT slot; no compact insertion index or
         * C14 rebase belongs to this backend. */
        if (fireAtTick > 0x00ffffffu ||
            world->timeline.nowTick != world->gameTick ||
            !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) return 0;
        if (outInsertIndex) *outInsertIndex = world->timeline.nativePool.firstUnusedIndex;
        return 1;
    }
    if (!orch_plan_group_timeline_c14_indices_compat(world,&world->timeline,planned)) return 0;
    for (i = 1; i < world->timeline.count; ++i)
        if (world->timeline.events[i - 1].fireAtTick >
            world->timeline.events[i].fireAtTick) return 0;
    insertIndex = world->timeline.count;
    while (insertIndex > 0 &&
           world->timeline.events[insertIndex - 1].fireAtTick > fireAtTick)
        --insertIndex;
    things = world->things;
    if (things && things->rawThingData[THING_TYPE_PROJECTILE]) {
        if (things->projectileCount < 0 || things->projectileCount > 1024 ||
            things->projectileCount != things->thingCounts[THING_TYPE_PROJECTILE] ||
            (things->projectileCount && !things->projectiles)) return 0;
        for (i = 0; i < things->projectileCount; ++i) {
            const struct DungeonProjectile_Compat* candidate = &things->projectiles[i];
            const unsigned char* raw = things->rawThingData[THING_TYPE_PROJECTILE] + (size_t)i * 8u;
            const struct TimelineEvent_Compat* owner;
            const struct ProjectileInstance_Compat* live;
            unsigned short rawNext = r_u16(raw), rawIndex = r_u16(raw + 6);
            int eventIndex = candidate->eventIndex;
            /* Free source rows retain stale payload, including EventIndex.
             * Only congruent free Next values establish that exemption. */
            if (candidate->next == THING_NONE && rawNext == THING_NONE) continue;
            if (eventIndex == 0xffff && rawIndex == 0xffff) {
                int queued;
                /* F0214 retires the just-popped owner before F0213 creates
                 * its C15. An allocated sentinel row is legitimate only
                 * when its raw mirror agrees and no C48/C49 still names it.
                 * FFFF alone must not hide a queued or diverged C14. */
                if (!orch_validate_raw_projectile_f0219_compat(things, i)) return 0;
                for (queued = 0; queued < world->timeline.count; ++queued)
                    if (world->timeline.events[queued].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                        world->timeline.events[queued].aux0 == i) return 0;
                continue;
            }
            if (eventIndex < insertIndex && rawIndex < insertIndex) continue;
            if (!orch_validate_raw_projectile_f0219_compat(things, i) ||
                eventIndex < 0 || eventIndex >= world->timeline.count ||
                i >= PROJECTILE_LIST_CAPACITY) return 0;
            owner = &world->timeline.events[eventIndex];
            live = &world->projectiles.entries[i];
            if (owner->kind != TIMELINE_EVENT_PROJECTILE_MOVE || owner->aux0 != i ||
                !live->reserved3 || live->slotIndex != i ||
                live->reserved1 != candidate->slot ||
                owner->fireAtTick != (uint32_t)live->scheduledAtTick ||
                owner->mapIndex != live->mapIndex || owner->mapX != live->mapX ||
                owner->mapY != live->mapY || owner->cell != live->cell) return 0;
        }
    }
    if (outInsertIndex) *outInsertIndex = insertIndex;
    return 1;
}

static int orch_schedule_native_nonmerge_with_c14_compat(
    struct GameWorld_Compat* world,const struct TimelineEvent_Compat* event)
{
    struct TimelineQueue_Compat staged;int planned[1024];
    if(!event||(event->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE&&
               event->kind!=TIMELINE_EVENT_PLAY_SOUND)||
       !orch_native_c25_schedule_admissible_compat(world,event->fireAtTick,NULL))return 0;
    staged=world->timeline;
    if(!F0721_TIMELINE_Schedule_Compat(&staged,event)||
       !orch_plan_group_timeline_c14_indices_compat(world,&staged,planned))return 0;
    orch_publish_group_timeline_c14_indices_compat(world,&staged,planned);
    return 1;
}

static int orch_schedule_native_c25_compat(
    struct GameWorld_Compat *world, const struct TimelineEvent_Compat *event)
{
    if (world && F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        struct TimelineQueue_Compat staged;
        struct DM1_Event_V1 source;
        unsigned short thing, resolved;
        unsigned char priority;
        int physical;
        /* PROJEXPL.C F0213:157-165/F0220:870-872: B.Location and the
         * exact C15 Thing in C.Slot. The runtime index is not that Thing.
         * Require the explicit C15 receipt and its live fingerprint; the
         * legacy coordinate/fingerprint search is not native admission. */
        if (!event || event->kind != TIMELINE_EVENT_EXPLOSION_ADVANCE ||
            event->mapIndex < 0 || event->mapIndex > 255 ||
            event->mapX < 0 || event->mapX > 255 ||
            event->mapY < 0 || event->mapY > 255 ||
            !dm1_v1_c25_owner_receipt_unpack_pc34(event->aux4, &thing, &priority) ||
            !orch_c25_find_source_thing_compat(world, event, &resolved) ||
            resolved != thing ||
            world->explosions.entries[event->aux0].scheduledAtTick != (int)event->fireAtTick ||
            !orch_native_c25_schedule_admissible_compat(world, event->fireAtTick, NULL)) return 0;
        memset(&source, 0, sizeof(source));
        source.map_time = DM1_MAP_TIME_MAKE(event->mapIndex, event->fireAtTick);
        source.type = DM1_EVENT_EXPLOSION;
        source.priority = priority;
        source.b_mapX = (unsigned char)event->mapX;
        source.b_mapY = (unsigned char)event->mapY;
        source.c_cell = (unsigned char)thing;
        source.c_effect = (unsigned char)(thing >> 8);
        staged = world->timeline;
        return F0733_TIMELINE_NativeSchedule_Compat(&staged, &source, event, &physical) &&
            F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
    }
    return event && event->kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
        orch_schedule_native_nonmerge_with_c14_compat(world, event);
}

static int orch_schedule_native_c20_compat(
    struct GameWorld_Compat *world, const struct TimelineEvent_Compat *event)
{
    if (world && F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        struct TimelineQueue_Compat staged;
        struct DM1_Event_V1 source;
        int priority = -1, semantic, physicalSlot;
        /* SOUND.C F0064:1523-1543: B.Location and signed C.SoundIndex,
         * with SOUND_DATA.Priority. F0230's authenticated hurt receipt
         * retains the native index separately from its host sound meaning. */
        if (!event || event->kind != TIMELINE_EVENT_PLAY_SOUND ||
            event->aux2 != DM1_EVENT_PLAY_SOUND ||
            event->aux3 != DM1_ATARI_C20_RECEIPT || event->cell != 0 ||
            event->mapIndex < 0 || event->mapIndex > 255 ||
            event->mapX < 0 || event->mapX > 255 ||
            event->mapY < 0 || event->mapY > 255 ||
            event->aux1 < 0 || event->aux1 > 0x7fff) return 0;
        semantic = DM1_AtariSoundReceipt(event->aux1, &priority);
        if (semantic < 0 || event->aux0 != semantic ||
            priority < 0 || priority > 255 || event->aux4 != priority) return 0;
        memset(&source, 0, sizeof(source));
        source.map_time = DM1_MAP_TIME_MAKE(event->mapIndex, event->fireAtTick);
        source.type = DM1_EVENT_PLAY_SOUND;
        source.priority = (unsigned char)priority;
        source.b_mapX = (unsigned char)event->mapX;
        source.b_mapY = (unsigned char)event->mapY;
        source.c_cell = (unsigned char)event->aux1;
        source.c_effect = (unsigned char)((unsigned)event->aux1 >> 8);
        staged = world->timeline;
        return F0733_TIMELINE_NativeSchedule_Compat(
                &staged, &source, event, &physicalSlot) &&
            F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
    }
    /* SOUND.C F0064's C20 and PROJEXPL.C F0213's C25 do not merge.
     * Both must preserve the exact live C14 owner across host insertion. */
    return event && event->kind == TIMELINE_EVENT_PLAY_SOUND &&
        orch_schedule_native_nonmerge_with_c14_compat(world, event);
}

static int orch_projectile_landing_cell_f0219_compat(
    const struct ProjectileInstance_Compat* projectile)
{
    if (!projectile) return -1;
    if ((projectile->direction & 1) == (projectile->cell & 1)) {
        return (projectile->cell - 1) & 3;
    }
    return (projectile->cell + 1) & 3;
}

static int orch_projectile_instance_active_compat(
    const struct ProjectileInstance_Compat* projectile)
{
    return projectile && projectile->slotIndex >= 0 && projectile->reserved3 != 0;
}

/* The native EVENT pool keeps stable indices, whereas this adapter compacts
 * its queue. F0180/F0181 and F0248 remote effects share this transaction. Run
 * the existing F0721 comparator first on a clone (including same-time source
 * type/priority), then authenticate each C48/C49 whose physical index moves.
 * Do not infer the result from a time-only insertion position. */
/* TIMELINE.C F0237/F0238 and PROJEXPL.C F0214/F0219 retain physical
 * EVENT identities. A native non-projectile transaction must leave every
 * C48/C49 at the same slot, including source bytes, rather than rebase C14.
 * Check both pools: an added projectile is not a non-projectile edit. */
static int orch_plan_native_nonprojectile_c14_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged)
{
    const struct TimelineQueue_Compat* oldQueue = &world->timeline;
    const struct DungeonThings_Compat* things = world->things;
    unsigned char seen[1024] = {0};
    int slot, capacity = F0720c_TIMELINE_GetCapacity_Compat(oldQueue);
    if (world->pc34NativeTimelineFault || capacity < 1 || capacity > TIMELINE_QUEUE_STORAGE_CAPACITY ||
        !F0729a_TIMELINE_ValidateNativePC34_Compat(oldQueue) ||
        !F0729a_TIMELINE_ValidateNativePC34_Compat(staged) ||
        F0720c_TIMELINE_GetCapacity_Compat(staged) != capacity ||
        staged->nowTick != oldQueue->nowTick) return 0;
    if (world->pc34CurrentProjectileEvent.phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) {
        int current = world->pc34CurrentProjectileEvent.projectileIndex;
        if (!orch_current_projectile_checkpoint_matches_pc34(world, current)) return 0;
        seen[current] = 1;
    }
    for (int owner = 0; owner < PROJECTILE_LIST_CAPACITY; ++owner) {
        if (world->pc34QueuedProjectileImpacts[owner].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE &&
            !orch_current_projectile_checkpoint_matches_pc34(world, owner)) return 0;
    }
    for (slot = 0; slot < capacity; ++slot) {
        struct DM1_Event_V1 oldSource, newSource;
        struct TimelineEvent_Compat oldPayload, newPayload;
        const struct DungeonProjectile_Compat* rawOwner;
        const struct ProjectileInstance_Compat* live;
        int owner, oldProjectile, newProjectile;
        /* Both complete pools were validated once above. Revalidating the
         * whole free chain for each vacant slot is unnecessary and obscures
         * invalid-empty queues as ordinary lookup misses. */
        int oldPresent = oldQueue->nativePool.events[slot].type != DM1_EVENT_NONE;
        int newPresent = staged->nativePool.events[slot].type != DM1_EVENT_NONE;
        oldSource = oldQueue->nativePool.events[slot];
        newSource = staged->nativePool.events[slot];
        oldPayload = oldQueue->events[slot];
        newPayload = staged->events[slot];
        oldProjectile = oldPresent &&
            (oldPayload.kind == TIMELINE_EVENT_PROJECTILE_MOVE ||
             oldSource.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS ||
             oldSource.type == DM1_EVENT_MOVE_PROJECTILE);
        newProjectile = newPresent &&
            (newPayload.kind == TIMELINE_EVENT_PROJECTILE_MOVE ||
             newSource.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS ||
             newSource.type == DM1_EVENT_MOVE_PROJECTILE);
        if (!oldProjectile && !newProjectile) continue;
        if (!oldProjectile || !newProjectile ||
            oldPayload.kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
            (oldSource.type != DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
             oldSource.type != DM1_EVENT_MOVE_PROJECTILE) ||
            memcmp(&oldPayload, &newPayload, sizeof(oldPayload)) ||
            oldSource.map_time != newSource.map_time ||
            oldSource.type != newSource.type ||
            oldSource.priority != newSource.priority ||
            oldSource.b_mapX != newSource.b_mapX ||
            oldSource.b_mapY != newSource.b_mapY ||
            oldSource.c_cell != newSource.c_cell ||
            oldSource.c_effect != newSource.c_effect) return 0;
        owner = oldPayload.aux0;
        if (owner < 0 || owner >= 1024 || owner >= PROJECTILE_LIST_CAPACITY ||
            seen[owner] || !things || !things->projectiles ||
            !things->rawThingData[THING_TYPE_PROJECTILE] ||
            things->projectileCount < 0 || things->projectileCount > 1024 ||
            things->thingCounts[THING_TYPE_PROJECTILE] != things->projectileCount ||
            owner >= things->projectileCount ||
            !orch_validate_raw_projectile_f0219_compat(things, owner)) return 0;
        seen[owner] = 1;
        if (world->pc34QueuedProjectileImpacts[owner].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) {
            /* F0218 retains its exact EVENT while F0217/F0215 may detach
             * and finally free the raw C14. Only its registered checkpoint
             * admits this temporary queue/source asymmetry. */
            if (world->pc34QueuedProjectileImpacts[owner].physicalSlot != slot ||
                !orch_current_projectile_checkpoint_matches_pc34(world, owner)) return 0;
            continue;
        }
        rawOwner = &things->projectiles[owner];
        live = &world->projectiles.entries[owner];
        if (rawOwner->next == THING_NONE || rawOwner->eventIndex != slot ||
            live->mapIndex < 0 || live->mapIndex > 255 ||
            live->mapX < 0 || live->mapX > 31 || live->mapY < 0 || live->mapY > 31 ||
            live->cell < 0 || live->cell > 3 || live->direction < 0 || live->direction > 3 ||
            live->stepEnergy < 0 || live->stepEnergy > 15 ||
            !live->reserved3 || live->slotIndex != owner ||
            live->reserved1 != rawOwner->slot ||
            live->kineticEnergy != rawOwner->kineticEnergy || live->attack != rawOwner->attack ||
            (live->firstMoveGraceFlag != 0) !=
                (oldSource.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS) ||
            !orch_native_projectile_square_owner_pc34(world, owner) ||
            oldPayload.fireAtTick != (uint32_t)live->scheduledAtTick ||
            oldPayload.mapIndex != live->mapIndex ||
            oldPayload.mapX != live->mapX || oldPayload.mapY != live->mapY ||
            oldPayload.cell != live->cell) return 0;
        /* PROJEXPL.C F0212/F0219: B is the projectile THING, C its
         * packed X/Y/direction/step-energy word (not MapXY bytes). */
        if (oldSource.type != oldPayload.aux2 ||
            oldPayload.aux4 < 0 || oldPayload.aux4 > 255 ||
            oldSource.priority != oldPayload.aux4 ||
            oldSource.map_time != DM1_MAP_TIME_MAKE(
                oldPayload.mapIndex, oldPayload.fireAtTick) ||
            (unsigned)oldPayload.aux1 !=
                ((unsigned)(THING_TYPE_PROJECTILE << 10) |
                 (unsigned)owner | ((unsigned)live->cell << 14)) ||
            (unsigned)(oldSource.b_mapX | ((unsigned)oldSource.b_mapY << 8)) !=
                (unsigned)oldPayload.aux1 ||
            (unsigned)(oldSource.c_cell | ((unsigned)oldSource.c_effect << 8)) !=
                ((unsigned)live->mapX | ((unsigned)live->mapY << 5) |
                 ((unsigned)live->direction << 10) |
                 ((unsigned)live->stepEnergy << 12))) return 0;
    }
    for (int owner = 0; owner < PROJECTILE_LIST_CAPACITY; ++owner)
        if (world->pc34QueuedProjectileImpacts[owner].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE &&
            !seen[owner]) return 0;
    /* Also census the reverse direction: dropping a C49 from both input
     * queues must not hide an allocated C14. Native dispatch will require
     * an explicit authenticated in-flight exception, never an FFFF guess. */
    if (things && things->projectileCount > 0 &&
        !things->rawThingData[THING_TYPE_PROJECTILE]) return 0;
    if (things && things->rawThingData[THING_TYPE_PROJECTILE]) {
        int owner;
        if (things->projectileCount < 0 || things->projectileCount > 1024 ||
            things->thingCounts[THING_TYPE_PROJECTILE] != things->projectileCount ||
            (things->projectileCount && !things->projectiles)) return 0;
        for (owner = 0; owner < things->projectileCount; ++owner) {
            const unsigned char* raw = things->rawThingData[THING_TYPE_PROJECTILE] +
                (size_t)owner * 8u;
            if (things->projectiles[owner].next == THING_NONE &&
                r_u16(raw) == THING_NONE) continue;
            if (!seen[owner] ||
                !orch_validate_raw_projectile_f0219_compat(things, owner)) return 0;
        }
    }
    {
        int owner;
        for (owner = 0; owner < PROJECTILE_LIST_CAPACITY; ++owner) {
            const struct ProjectileInstance_Compat* live =
                &world->projectiles.entries[owner];
            if (!live->reserved3) continue;
            if (!things || owner >= things->projectileCount || !seen[owner] ||
                live->slotIndex != owner) return 0;
        }
    }
    return 1;
}

static int orch_plan_group_timeline_c14_indices_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged, int planned[1024])
{
    int oldIndex;
    struct DungeonThings_Compat* things;
    unsigned char seen[1024];
    if (!world || !staged || world->timeline.count < 0 ||
        world->timeline.count >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline) ||
        staged->count < 0 || staged->count >
            F0720c_TIMELINE_GetCapacity_Compat(staged)) return 0;
    memset(seen, 0, sizeof(seen));
    for (oldIndex = 0; oldIndex < 1024; ++oldIndex) planned[oldIndex] = -1;
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) ||
        F0729_TIMELINE_IsNativePC34_Compat(staged))
        return orch_plan_native_nonprojectile_c14_compat(world, staged);
    things = world->things;
    if (!things || !things->rawThingData[THING_TYPE_PROJECTILE]) {
        return 1;
    }
    for (oldIndex = 0; oldIndex < world->timeline.count; ++oldIndex) {
        const struct TimelineEvent_Compat* old = &world->timeline.events[oldIndex];
        const struct ProjectileInstance_Compat* live;
        int newIndex = -1, matches = 0, j, slot;
        if (old->kind != TIMELINE_EVENT_PROJECTILE_MOVE) continue;
        for (j = 0; j < staged->count; ++j)
            if (staged->events[j].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                staged->events[j].aux0 == old->aux0) {
                ++matches;
                if (!memcmp(old, &staged->events[j], sizeof(*old))) newIndex = j;
            }
        /* F0180/F0181 never remove or mutate a C48/C49 event. */
        if (matches != 1 || newIndex < 0) return 0;
        /* ReDMCSB PROJEXPL.C F0213 creates and links a C15/C25 then calls
         * TIMELINE.C F0238; F0238 allocates a stable event-pool slot and
         * inserts that slot into the ordered timeline (PC34 F0238:649-660).
         * It does not rewrite an unrelated C14's EventIndex. This adapter's
         * compact queue uses queue positions instead, so validate/rebase a
         * C14 only when its existing C49 actually changes position. */
        slot = old->aux0;
        if (slot < 0 || slot >= 1024 || slot >= PROJECTILE_LIST_CAPACITY ||
            !things->projectiles || things->projectileCount < 0 ||
            things->projectileCount > 1024 ||
            things->thingCounts[THING_TYPE_PROJECTILE] != things->projectileCount ||
            slot >= things->projectileCount || seen[slot]) return 0;
        seen[slot] = 1;
        if (newIndex == oldIndex) continue;
        /* When host compaction moves the C49, require the stored raw and
         * decoded index to authenticate its exact old position. Never repair
         * an allocated sentinel or stale index from a queue-only match. */
        if (things->projectiles[slot].eventIndex != (unsigned short)oldIndex ||
            !orch_validate_raw_projectile_f0219_compat(things, slot) ||
            things->projectiles[slot].next == THING_NONE) return 0;
        live = &world->projectiles.entries[slot];
        if (!live->reserved3 || live->slotIndex != slot ||
            live->reserved1 != things->projectiles[slot].slot ||
            old->fireAtTick != (uint32_t)live->scheduledAtTick ||
            old->mapIndex != live->mapIndex || old->mapX != live->mapX ||
            old->mapY != live->mapY || old->cell != live->cell) return 0;
        planned[slot] = newIndex;
    }
    return 1;
}

static void orch_publish_group_timeline_c14_indices_compat(
    struct GameWorld_Compat* world, const struct TimelineQueue_Compat* staged,
    const int planned[1024])
{
    int oldIndex;
    struct DungeonThings_Compat* things = world->things;
    world->timeline = *staged;
    /* Only the index bytes change; all payload and allocation bytes were
     * admitted above. No fallible operation follows queue publication. */
    for (oldIndex = 0; oldIndex < 1024; ++oldIndex)
        if (planned[oldIndex] >= 0) {
            unsigned char* raw = things->rawThingData[THING_TYPE_PROJECTILE] +
                (size_t)oldIndex * 8u;
            things->projectiles[oldIndex].eventIndex = (unsigned short)planned[oldIndex];
            raw[6] = (unsigned char)planned[oldIndex];
            raw[7] = (unsigned char)(planned[oldIndex] >> 8);
        }
}

static int orch_commit_group_timeline_c14_indices_compat(
    struct GameWorld_Compat* world, const struct TimelineQueue_Compat* staged)
{
    int planned[1024];
    if (!orch_plan_group_timeline_c14_indices_compat(world, staged, planned)) return 0;
    orch_publish_group_timeline_c14_indices_compat(world, staged, planned);
    return 1;
}

/* A compact host-queue insertion can relocate every later C49 even when the
 * source caller only creates a delayed square event. Keep that insertion and all
 * authenticated raw/typed C14 rebases atomic; F0219 has a separate owner
 * transaction because it must also bind the newly-created projectile. */
int F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* event)
{
    struct TimelineQueue_Compat staged;
    if (!world || !event || event->kind == TIMELINE_EVENT_PROJECTILE_MOVE)
        return 0;
    staged = world->timeline;
    return F0721_TIMELINE_Schedule_Compat(&staged, event) &&
        F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
}

int F0890j_ORCH_CommitNonProjectileTimeline_Compat(
    struct GameWorld_Compat* world,
    const struct TimelineQueue_Compat* staged)
{
    int capacity, stagedCapacity, i, j, planned[1024];
    if (!world || !staged) return 0;
    capacity = F0720c_TIMELINE_GetCapacity_Compat(&world->timeline);
    stagedCapacity = F0720c_TIMELINE_GetCapacity_Compat(staged);
    if (capacity <= 0 || stagedCapacity != capacity ||
        staged->nowTick != world->timeline.nowTick ||
        world->timeline.count < 0 || world->timeline.count > capacity ||
        staged->count < 0 || staged->count > capacity) return 0;

    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) ||
        F0729_TIMELINE_IsNativePC34_Compat(staged)) {
        if (!orch_plan_group_timeline_c14_indices_compat(world, staged, planned))
            return 0;
        orch_publish_group_timeline_c14_indices_compat(world, staged, planned);
        return 1;
    }

    /* This adapter is not another C49 admission/removal path. Require the
     * exact same multiset of projectile records before invoking the strict
     * queue-position planner for other event edits. */
    for (i = 0; i < world->timeline.count; ++i) {
        int matches = 0;
        const struct TimelineEvent_Compat* old = &world->timeline.events[i];
        if (old->kind != TIMELINE_EVENT_PROJECTILE_MOVE) continue;
        for (j = 0; j < staged->count; ++j)
            if (staged->events[j].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                !memcmp(old, &staged->events[j], sizeof(*old))) ++matches;
        if (matches != 1) return 0;
    }
    for (i = 0; i < staged->count; ++i) {
        int matches = 0;
        const struct TimelineEvent_Compat* next = &staged->events[i];
        if (next->kind != TIMELINE_EVENT_PROJECTILE_MOVE) continue;
        for (j = 0; j < world->timeline.count; ++j)
            if (world->timeline.events[j].kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                !memcmp(next, &world->timeline.events[j], sizeof(*next))) ++matches;
        if (matches != 1) return 0;
    }
    if (!orch_plan_group_timeline_c14_indices_compat(world, staged, planned))
        return 0;
    orch_publish_group_timeline_c14_indices_compat(world, staged, planned);
    return 1;
}

/* Stage one source F0208/F0238 insertion without publishing the queue.
 * F0209:2103-2127 creates a descending creature fanout; every insertion
 * must mutate the same private physical heap before the single commit. */
static int orch_stage_group_source_event_pc34(
    const struct GameWorld_Compat* world, struct TimelineQueue_Compat* staged,
    const struct TimelineEvent_Compat* event)
{
    if (!world || !staged || !event ||
        F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) !=
            F0729_TIMELINE_IsNativePC34_Compat(staged)) return 0;
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        struct DM1_Event_V1 source;
        int physicalSlot;
        /* GROUP.C F0180:332-338 and F0209 retain B.Location, C.Ticks
         * and the source priority. Missing priority metadata is not a
         * license to manufacture native C4 history with priority zero. */
        if (world->pc34NativeTimelineFault ||
            event->fireAtTick > 0x00ffffffu ||
            staged->nowTick != world->timeline.nowTick ||
            event->kind != TIMELINE_EVENT_CREATURE_REACTION ||
            event->aux2 < DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE ||
            event->aux2 > DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3 ||
            !(event->aux4 & TIMELINE_AUX4_SOURCE_PRIORITY_VALID) ||
            event->aux3 < 0 || event->aux3 > 0xffff ||
            event->mapIndex < 0 || event->mapIndex > 255 ||
            event->mapX < 0 || event->mapX > 255 ||
            event->mapY < 0 || event->mapY > 255 ||
            !world->things || !world->things->groups || event->aux0 < 0 ||
            event->aux0 >= world->things->groupCount ||
            world->things->groups[event->aux0].creatureType != event->aux1)
            return 0;
        memset(&source, 0, sizeof(source));
        source.map_time = DM1_MAP_TIME_MAKE(event->mapIndex, event->fireAtTick);
        source.type = (unsigned char)event->aux2;
        source.priority = (unsigned char)(event->aux4 & 0xff);
        source.b_mapX = (unsigned char)event->mapX;
        source.b_mapY = (unsigned char)event->mapY;
        source.c_cell = (unsigned char)event->aux3;
        source.c_effect = (unsigned char)((unsigned)event->aux3 >> 8);
        return F0733_TIMELINE_NativeSchedule_Compat(
                staged, &source, event, &physicalSlot);
    }
    return F0721_TIMELINE_Schedule_Compat(staged, event);
}

static int orch_schedule_group_wander_with_c14_indices_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* event)
{
    struct TimelineQueue_Compat staged;
    if (!world || !event) return 0;
    staged = world->timeline;
    return orch_stage_group_source_event_pc34(world, &staged, event) &&
        orch_commit_group_timeline_c14_indices_compat(world, &staged);
}

static int orch_find_projectile_collision_peer_compat(
    const struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile,
    int projectileIndex,
    const struct CellContentDigest_Compat* digest)
{
    int i;
    int landingCell;

    if (!world || !projectile || !digest) return -1;
    /* PROJEXPL.C F0219:687-764 has no projectile/projectile impact.
     * Only retain that host-only extension without source C14 records. */
    if (world->things && world->things->loaded &&
        world->things->rawThingData[THING_TYPE_PROJECTILE]) return -1;
    for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        const struct ProjectileInstance_Compat* other =
            &world->projectiles.entries[i];
        if (i == projectileIndex || !orch_projectile_instance_active_compat(other)) continue;
        if (other->mapIndex == projectile->mapIndex &&
            other->mapX == projectile->mapX &&
            other->mapY == projectile->mapY &&
            other->cell == projectile->cell) {
            return i;
        }
    }

    landingCell = orch_projectile_landing_cell_f0219_compat(projectile);
    if (landingCell < 0) return -1;
    for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        const struct ProjectileInstance_Compat* other =
            &world->projectiles.entries[i];
        if (i == projectileIndex || !orch_projectile_instance_active_compat(other)) continue;
        if (other->mapIndex == digest->destMapIndex &&
            other->mapX == digest->destMapX &&
            other->mapY == digest->destMapY &&
            other->cell == landingCell) {
            return i;
        }
    }
    return -1;
}

static int orch_find_active_group_state_index_compat(
    const struct GameWorld_Compat* world,
    int groupIndex)
{
    int i;
    if (!world || groupIndex < 0) return -1;
    for (i = 0; i < world->creatureAICount; ++i) {
        if (world->creatureAI[i].reserved0 == groupIndex) return i;
    }
    return -1;
}

/* GROUP.C F0179 stores one aspect per creature. Runtime AI uses bytes,
 * while the behavior adapter uses ints: memcpy would mix creature slots. */
static void orch_read_group_aspects_compat(
    struct DM1ActiveGroup_Compat* active, const struct CreatureAIState_Compat* ai)
{
    int i;
    for (i = 0; i < 4; ++i) active->aspect[i] = ai->aspect[i];
}

static void orch_write_group_aspects_compat(
    struct CreatureAIState_Compat* ai, const struct DM1ActiveGroup_Compat* active)
{
    int i;
    for (i = 0; i < 4; ++i) ai->aspect[i] = (uint8_t)active->aspect[i];
}

int F0209_DM1_GROUP_ReadHistory_Compat(
    const struct GameWorld_Compat* world, int groupIndex,
    struct DM1ActiveGroup_Compat* outActiveGroup)
{
    int index;
    const struct DM1GroupMoveHistory_Compat* history;
    if (!world || !outActiveGroup || !world->things ||
        groupIndex < 0 || groupIndex >= world->things->groupCount ||
        world->creatureAICount < 0 ||
        world->creatureAICount > GAMEWORLD_CREATURE_AI_CAPACITY) return 0;
    index = orch_find_active_group_state_index_compat(world, groupIndex);
    if (index < 0) return 0;
    history = &world->pc34ActiveGroupHistory[index];
    if (!history->valid || history->groupThingIndex != groupIndex) return 0;
    outActiveGroup->priorMapX = history->priorMapX;
    outActiveGroup->priorMapY = history->priorMapY;
    outActiveGroup->lastMoveTime = history->lastMoveTime;
    return 1;
}

int F0209_DM1_GROUP_CommitMoveHistory_Compat(
    struct GameWorld_Compat* world, int groupIndex,
    int sourceMapX, int sourceMapY)
{
    struct DM1ActiveGroup_Compat active;
    int index;
    if (sourceMapX < 0 || sourceMapX > 255 ||
        sourceMapY < 0 || sourceMapY > 255 ||
        !F0209_DM1_GROUP_ReadHistory_Compat(world, groupIndex, &active)) return 0;
    index = orch_find_active_group_state_index_compat(world, groupIndex);
    /* GROUP.C F0209:2179-2181, only after the caller's F0267 success. */
    world->pc34ActiveGroupHistory[index].priorMapX = (uint8_t)sourceMapX;
    world->pc34ActiveGroupHistory[index].priorMapY = (uint8_t)sourceMapY;
    world->pc34ActiveGroupHistory[index].lastMoveTime = (uint8_t)world->gameTick;
    return 1;
}

static void orch_remove_active_group_state_compat(
    struct GameWorld_Compat* world,
    int groupIndex)
{
    int i;
    int writeIndex = 0;
    int oldCount;
    int retainedCount;
    if (!world || groupIndex < 0) return;
    oldCount = world->creatureAICount;
    for (i = 0; i < oldCount; ++i) {
        if (world->creatureAI[i].reserved0 == groupIndex) continue;
        /* GROUP.C F0189 retires the whole ACTIVE_GROUP owner. Keep our
         * split runtime arrays aligned when its active row is compacted. */
        if (writeIndex != i) {
            world->creatureAI[writeIndex] = world->creatureAI[i];
            world->pc34ActiveGroupHistory[writeIndex] = world->pc34ActiveGroupHistory[i];
            world->pc34ActiveGroupDirections[writeIndex] = world->pc34ActiveGroupDirections[i];
            world->pc34ActiveGroupHomeMapX[writeIndex] = world->pc34ActiveGroupHomeMapX[i];
            world->pc34ActiveGroupHomeMapY[writeIndex] = world->pc34ActiveGroupHomeMapY[i];
            world->pc34ActiveGroupSourceSlot[writeIndex] =
                world->pc34ActiveGroupSourceSlot[i];
            world->pc34ActiveGroupSourceSlotValid[writeIndex] =
                world->pc34ActiveGroupSourceSlotValid[i];
        }
        ++writeIndex;
    }
    retainedCount = writeIndex;
    while (writeIndex < oldCount) {
        memset(&world->creatureAI[writeIndex], 0, sizeof(world->creatureAI[writeIndex]));
        memset(&world->pc34ActiveGroupHistory[writeIndex], 0,
               sizeof(world->pc34ActiveGroupHistory[writeIndex]));
        world->pc34ActiveGroupDirections[writeIndex] = 0;
        world->pc34ActiveGroupHomeMapX[writeIndex] = 0;
        world->pc34ActiveGroupHomeMapY[writeIndex] = 0;
        world->pc34ActiveGroupSourceSlot[writeIndex] = -1;
        world->pc34ActiveGroupSourceSlotValid[writeIndex] = 0;
        ++writeIndex;
    }
    world->creatureAICount = retainedCount;
    /* SourceCount is the admitted storage capacity, not the live count.
     * Retirement must leave free rows available for subsequent admission. */
}

static int orch_group_creature_cell_compat(
    const struct DungeonGroup_Compat* group,
    int creatureIndex)
{
    if (!group) return 0xFF;
    if (group->cells == 0xFFu) return 0xFF;
    return (group->cells >> (creatureIndex << 1)) & 0x03;
}

static int orch_pack_group_directions_compat(int direction, int creatureCount)
{
    int packed = 0;
    int creatureIndex;
    if (creatureCount < 0) creatureCount = 0;
    if (creatureCount > 3) creatureCount = 3;
    for (creatureIndex = 0; creatureIndex <= creatureCount; ++creatureIndex) {
        packed |= (direction & 0x03) << (creatureIndex << 1);
    }
    return packed;
}

static int orch_active_group_directions_compat(
    const struct CreatureAIState_Compat* ai,
    const struct DungeonGroup_Compat* group)
{
    int packed;
    if (!group) return 0;
    packed = ai ? ai->groupDirection : 0;
    /* Older in-memory/save records held only GROUP.Direction.  Promote that
     * scalar at the M10 boundary instead of treating missing high slots as
     * North-facing creatures. */
    if ((packed & ~0x03) == 0) {
        packed = orch_pack_group_directions_compat(packed, (int)group->count);
    }
    return packed & 0xff;
}

/* ReDMCSB GROUP.C F0205:1602-1623 keys its static G0396 memo by the
 * ACTIVE_GROUP array address.  Firestaff deliberately compacts its host AI
 * rows, so retain a separate source slot rather than treating a row index or
 * C04 thing index as that address.  Legacy fixtures which predate this
 * transient sidecar retain the old row-index identity until admission gives
 * them a source slot. */
static int orch_active_group_source_slot_compat(
    const struct GameWorld_Compat* world, int activeIndex)
{
    if (!world || activeIndex < 0 ||
        activeIndex >= GAMEWORLD_CREATURE_AI_CAPACITY) return -1;
    if (world->pc34ActiveGroupSourceSlotValid[activeIndex] &&
        world->pc34ActiveGroupSourceSlot[activeIndex] >= 0 &&
        world->pc34ActiveGroupSourceSlot[activeIndex] <
            DM1_PC34_ACTIVE_GROUP_CAPACITY) {
        return world->pc34ActiveGroupSourceSlot[activeIndex];
    }
    return activeIndex < DM1_PC34_ACTIVE_GROUP_CAPACITY ? activeIndex : -1;
}

static int orch_allocate_active_group_source_slot_compat(
    const struct GameWorld_Compat* world)
{
    int candidate;
    int i;
    if (!world) return -1;
    for (candidate = 0; candidate < DM1_PC34_ACTIVE_GROUP_CAPACITY; ++candidate) {
        int used = 0;
        for (i = 0; i < world->creatureAICount; ++i) {
            if (orch_active_group_source_slot_compat(world, i) == candidate) {
                used = 1;
                break;
            }
        }
        if (!used) return candidate;
    }
    return -1;
}

static int orch_f0205_set_direction_with_source_owner_compat(
    struct DM1ActiveGroup_Compat* activeGroup, int direction,
    int creatureIndex, int creatureSize, int creatureCount,
    struct RngState_Compat* rng, int sourceSlot, uint32_t gameTick,
    int* ownerValid, int* ownerSlot, uint32_t* ownerTick)
{
    int paired;
    if (!activeGroup || !rng || !ownerValid || !ownerSlot || !ownerTick ||
        sourceSlot < 0) return 0;
    paired = creatureSize == DM1_SIZE_HALF_SQUARE && creatureCount > 0;
    if (paired && *ownerValid && *ownerTick == gameTick &&
        *ownerSlot == sourceSlot) {
        return 1; /* Exact F0205 early return: no direction or RNG mutation. */
    }
    if (!F0817b_DM1_GROUP_SetCreatureDirectionWithRng_Compat(
            activeGroup, direction, creatureIndex, creatureSize,
            creatureCount, rng)) return 0;
    if (paired) {
        *ownerValid = 1;
        *ownerSlot = sourceSlot;
        *ownerTick = gameTick;
    }
    return 1;
}


static int orch_apply_f0205_active_creature_direction_compat(
    struct GameWorld_Compat* world,
    struct CreatureAIState_Compat* ai,
    struct DungeonGroup_Compat* group,
    struct DM1ActiveGroup_Compat* activeGroup,
    int direction,
    int creatureIndex,
    int creatureSize)
{
    int sourceSlot;
    if (!world || !ai || !group || !activeGroup || direction < 0 || direction > 3 ||
        (sourceSlot = orch_find_active_group_state_index_compat(
             world, activeGroup->groupThingIndex)) < 0) {
        return 0;
    }
    sourceSlot = orch_active_group_source_slot_compat(world, sourceSlot);
    if (!orch_f0205_set_direction_with_source_owner_compat(
            activeGroup, direction, creatureIndex, creatureSize,
            (int)group->count, &world->masterRng, sourceSlot, world->gameTick,
            &world->pc34F0205LastHalfPairOwnerValid,
            &world->pc34F0205LastHalfPairOwnerSlot,
            &world->pc34F0205LastHalfPairOwnerTick)) return 0;
    ai->groupDirection = activeGroup->directions & 0xff;
    group->direction = (unsigned char)(activeGroup->directions & 0x03);
    return 1;
}

static int orch_group_set_creature_cell_compat(
    int cells,
    int creatureIndex,
    int cell)
{
    int shift = creatureIndex << 1;
    return (cells & ~(0x03 << shift)) | ((cell & 0x03) << shift);
}

static void orch_build_group_projectile_impact_cells_compat(
    const struct DungeonGroup_Compat* group,
    unsigned char ordinalInCell[4])
{
    int i;
    if (!ordinalInCell) return;
    memset(ordinalInCell, 0, 4);
    if (!group) return;
    for (i = 0; i < 4; ++i) {
        int index = dm1_v1_group_creature_index_for_cell_pc34(group, i);
        if (index >= 0) ordinalInCell[i] = (unsigned char)(index + 1);
    }
}

/* MOVESENS.C F0266:268-270 stores the occupied SOURCE CELL ordinal,
 * not F0176's current creature ordinal. F0217:524 re-reads the occupant
 * after each earlier impact may have compacted the group through F0190. */
static void orch_build_source_group_projectile_impact_cells_compat(
    const struct DungeonGroup_Compat* group,
    unsigned char ordinalInCell[4])
{
    int cell;
    if (!ordinalInCell) return;
    memset(ordinalInCell, 0, 4);
    if (!group) return;
    for (cell = 0; cell < 4; ++cell)
        if (dm1_v1_group_creature_index_for_cell_pc34(group, cell) >= 0)
            ordinalInCell[cell] = (unsigned char)(cell + 1);
}

/* ReDMCSB GROUP.C:F0190 lines 892-917 compacts the packed direction and
 * ACTIVE_GROUP aspect entries alongside Health/Cells after a single creature
 * dies.  The projectile precheck owns the raw Health/Count/Cells mutation;
 * M10 owns this live-party ACTIVE_GROUP counterpart. */
static void orch_compact_active_group_after_f0190_killed_some_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int mapIndex,
    int killedCreatureIndex,
    int originalGroupCount)
{
    struct CreatureAIState_Compat* ai;
    int activeIndex;
    int i;

    if (!world || !group || killedCreatureIndex < 0 ||
        killedCreatureIndex >= originalGroupCount ||
        mapIndex != world->partyMapIndex) {
        return;
    }
    activeIndex = orch_find_active_group_state_index_compat(
        world, (int)(group - world->things->groups));
    if (activeIndex < 0) return;

    ai = &world->creatureAI[activeIndex];
    for (i = killedCreatureIndex; i < originalGroupCount; ++i) {
        int nextDirection = (ai->groupDirection >> ((i + 1) << 1)) & 0x03;
        ai->groupDirection =
            (ai->groupDirection & ~(0x03 << (i << 1))) |
            (nextDirection << (i << 1));
        ai->aspect[i] = ai->aspect[i + 1];
    }
    /* F0184/F0148 expose only creature zero in raw GROUP.Direction. */
    group->direction = (unsigned char)(ai->groupDirection & 0x03);
}

static int orch_maybe_attach_projectile_weapon_to_group_slot_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const struct ProjectileInstance_Compat* projectile,
    int damageOutcome);

static int orch_cmd_attack_apply_f0190_mutation_dispatch_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190MutationDispatchPlanPc34* plan,
    struct TickResult_Compat* result);

static void orch_schedule_group_reaction_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    const struct DungeonGroup_Compat* group,
    const struct CombatAction_Compat* action,
    int reactionKind);

static int orch_apply_projectile_creature_precheck_with_plan_compat(
    const struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    const struct ProjectileInstance_Compat* projectile,
    DM1_ProjectileCreaturePrecheckDamagePlanPc34* outPlan)
{
    const struct CreatureBehaviorProfile_Compat* profile;
    int defense;
    int i;
    DM1_ProjectileCreaturePrecheckDamagePlanPc34 plan;

    if (!group || !projectile || creatureIndex < 0 || creatureIndex > 3) return 0;
    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, group->creatureType);
    if (profile && (profile->attributes & CREATURE_ATTR_MASK_ARCHENEMY)) return 0;

    defense = (profile && profile->baseDefense > 0) ? profile->baseDefense : 64;
    memset(&plan, 0, sizeof(plan));
    if (!dm1_v1_projectile_creature_precheck_damage_plan_pc34(
            projectile, group, creatureIndex, defense,
            profile ? profile->attributes : 0, &plan) ||
        !plan.valid || !plan.handled) {
        return 0;
    }
    if (!plan.shouldWriteGroup) return 0;
    for (i = 0; i < 4; ++i) group->health[i] = plan.newHealth[i];
    group->count = plan.newCount;
    group->cells = plan.newCells;
    if (outPlan) *outPlan = plan;
    return plan.outcomeCode;
}

int F0890a_ORCH_ApplyProjectileCreatureImpact_Compat(
    struct DungeonGroup_Compat* group,
    int creatureIndex,
    const struct ProjectileInstance_Compat* projectile)
{
    return orch_apply_projectile_creature_precheck_with_plan_compat(
        NULL, group, creatureIndex, projectile, NULL);
}

static void orch_build_precheck_projectile_instance_compat(
    const struct DungeonProjectile_Compat* projectile,
    int projectileIndex,
    struct ProjectileInstance_Compat* out)
{
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->slotIndex = projectileIndex;
    if (!projectile) return;
    out->projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    out->projectileSubtype = projectile->slot & 0x00FFu;
    out->kineticEnergy = projectile->kineticEnergy;
    out->attack = projectile->attack;
    out->reserved1 = projectile->slot;
}

static int orch_projectile_associated_weapon_type_compat(
    const struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile)
{
    unsigned short associatedThing;
    int weaponIndex;

    if (!world || !world->things || !projectile || !world->things->weapons) {
        return -1;
    }
    associatedThing = (unsigned short)projectile->reserved1;
    if (associatedThing == THING_NONE ||
        associatedThing == THING_ENDOFLIST ||
        THING_GET_TYPE(associatedThing) != THING_TYPE_WEAPON) {
        return -1;
    }
    weaponIndex = (int)THING_GET_INDEX(associatedThing);
    if (weaponIndex < 0 || weaponIndex >= world->things->weaponCount) {
        return -1;
    }
    return (int)world->things->weapons[weaponIndex].type;
}

static int orch_process_native_f0266_impact_compat(
    struct GameWorld_Compat* world, struct DungeonGroup_Compat* group,
    int projectileIndex, int groupMapX, int groupMapY, int sourceCell, int skipFirstFlight,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext);

static int orch_process_group_projectile_impacts_on_square_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int mapIndex,
    int mapX,
    int mapY,
    const unsigned char ordinalInCell[4],
    int groupMapX, int groupMapY, int skipFirstFlight,
    int* outKilledGroup,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    int sftIndex;
    int restart;
    int hasProjectileOnSquare = 0;

    if (outKilledGroup) *outKilledGroup = 0;
    if (!world || !group || !ordinalInCell || !world->dungeon || !world->things) return 0;
    sftIndex = orch_square_first_thing_list_index_compat(world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 1;

    /* MOVESENS.C F0266:286 uses F0161: an empty source/destination
     * square has no projectile impacts. The compact SFT insertion index
     * points at the next occupied square, not an owner on this empty one.
     * Keep dense legacy fixtures on their separate list representation. */
    if (world->dungeon->columnsCumulativeSquareFirstThingCount &&
        world->dungeon->dungeonColumnCount > 0 &&
        !(world->dungeon->tiles[mapIndex].squareData[
            mapX * world->dungeon->maps[mapIndex].height + mapY] &
          DUNGEON_SQUARE_MASK_THING_LIST)) return 1;

    /* F0209 calls F0218 before the deferred C38 cell write. A loaded C14
     * chain is authoritative when the square actually contains a C14.
     * Empty projectile chains are not malformed PC34 state and must not
     * block an otherwise authenticated C04/SFT group transition. */
    {
        int cell;
        unsigned short thing = world->things->squareFirstThings[sftIndex];
        /* ReDMCSB MOVESENS.C F0266:292-303 traverses through END.
         * F0161/F0159 may traverse every representable physical row;
         * type4bits + index10bits, excluding reference cell bits. */
        enum { BARE_THING_CAPACITY = 1 << 14 };
        int safety = 0;

        while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < BARE_THING_CAPACITY) {
            if (THING_GET_TYPE(thing) == THING_TYPE_PROJECTILE) {
                hasProjectileOnSquare = 1;
                break;
            }
            thing = orch_next_thing_compat(world->things, thing);
        }
        if (safety > BARE_THING_CAPACITY) return 0;
        if (!hasProjectileOnSquare) goto authenticated_projectile_scan_complete;
        for (cell = 0; cell < 4; ++cell) {
            int count;
            if (ordinalInCell[cell] &&
                !dm1_v1_f0218_count_authenticated_c14_at_cell_pc34(
                    world->dungeon, world->things, &world->projectiles,
                    mapIndex, mapX, mapY, cell, &count)) return 0;
        }
    }

authenticated_projectile_scan_complete:

    do {
        unsigned short thing = world->things->squareFirstThings[sftIndex];
        /* MOVESENS.C F0266:286-305 scans through END, including every
         * physical row: 4 type bits + 10 index bits, no cell-bit aliases. */
        enum { IMPACT_BARE_THING_CAPACITY = 1 << 14 };
        int safety = 0;
        restart = 0;
        while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < IMPACT_BARE_THING_CAPACITY) {
            int type = THING_GET_TYPE(thing);
            int index = THING_GET_INDEX(thing);
            int cell = THING_GET_CELL(thing);
            if (type == THING_TYPE_PROJECTILE && index >= 0 &&
                index < world->things->projectileCount && world->things->projectiles &&
                ordinalInCell[cell]) {
                struct DungeonProjectile_Compat* projectile = &world->things->projectiles[index];
                struct ProjectileInstance_Compat compatProjectile;
                const struct CreatureBehaviorProfile_Compat* profile;
                DM1_ProjectileCreaturePrecheckDamagePlanPc34 precheckPlan;
                DM1_ProjectileCreatureImpactAftermathPc34 aftermath;
                DM1_MeleeF0190MutationDispatchInputPc34 dispatchIn;
                DM1_MeleeF0190MutationDispatchPlanPc34 dispatchPlan;
                struct CombatAction_Compat reactionAction;
                int creatureIndex = (int)ordinalInCell[cell] - 1;
                int associatedWeaponMovedToGroup = 0;
                int outcome;
                int combatOutcome;
                int creatureAttributes = 0;
                int creatureProperties = 0;
                int originalGroupCount = (int)group->count;
                int associatedWeaponType = -1;
                int creatureHpBefore = creatureIndex <= 3
                    ? group->health[creatureIndex] : 0;

                if (runtimeContext && runtimeContext->projectileSourceProfileBound &&
                    world->things->loaded &&
                    world->things->rawThingData[THING_TYPE_PROJECTILE]) {
                    int native = orch_process_native_f0266_impact_compat(
                        world, group, index, groupMapX, groupMapY,
                        (int)ordinalInCell[cell] - 1, skipFirstFlight, result, runtimeContext);
                    if (native < 0) return 0;
                    if (native == 2) {
                        if (outKilledGroup) *outKilledGroup = 1;
                        return 1;
                    }
                    if (native == 1) { restart = 1; break; }
                    thing = orch_next_thing_compat(world->things, thing);
                    continue;
                }
                orch_build_precheck_projectile_instance_compat(
                    projectile, index, &compatProjectile);
                profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, (int)group->creatureType);
                if (profile) {
                    creatureAttributes = profile->attributes;
                    creatureProperties = profile->properties;
                }
                associatedWeaponType =
                    orch_projectile_associated_weapon_type_compat(
                        world, &compatProjectile);
                /* MOVESENS.C:F0266:292-301 calls F0217 on matching projectile
                 * cells, then F0214 deletes exactly C14.EventIndex before
                 * F0217/PROJEXPL.C:607-608 unlinks/deletes the Thing. */
                /* F0218 reaches F0217 only through the exact C14-owned
                 * C48/C49 event that F0214 can delete. A raw C14 whose
                 * physical queue owner drifted is not an impact receipt. */
                if (!F0890g_ORCH_ValidateF0218ImpactOwner_Compat(
                        world, index) ||
                    !orch_delete_projectile_event_f0214_compat(world, index)) {
                    return 0;
                }
                (void)orch_unlink_thing_from_square_compat(world, mapIndex, mapX, mapY, thing);
                projectile->next = THING_NONE;
                projectile->eventIndex = 0xFFFFu;
                /* PROJEXPL.C F0215:248-260 frees the same C14 Next word
                 * that F0166 later scans. Keep the raw pool and decoded
                 * owner together, including the host retired-event sentinel;
                 * otherwise F0212 cannot reuse the inactive runtime slot. */
                if (!orch_write_raw_projectile_f0219_compat(world->things, index)) {
                    return 0;
                }
                /* F0217/F0214 have consumed the authenticated C14/C49 pair
                 * before C38 commits its deferred C04 cell write. Retire the
                 * matching M10 projection here as well: leaving it live lets
                 * a later dispatcher re-run an already-resolved impact. */
                F0813_PROJECTILE_Despawn_Compat(&world->projectiles, index);
                memset(&precheckPlan, 0, sizeof(precheckPlan));
                outcome = orch_apply_projectile_creature_precheck_with_plan_compat(
                    world, group, creatureIndex, &compatProjectile, &precheckPlan);
                if (outcome == 1) { /* F0190 C1 killed some */
                    orch_compact_active_group_after_f0190_killed_some_compat(
                        world, group, mapIndex, creatureIndex,
                        originalGroupCount);
                }
                /* The F0217 precheck keeps the original C0/C1/C2 outcome
                 * ordinal.  Convert once for M10 F0190 dispatch consumers. */
                combatOutcome = (outcome == 2) ? COMBAT_OUTCOME_KILLED_ALL_CREATURES :
                    ((outcome == 1) ? COMBAT_OUTCOME_KILLED_SOME_CREATURES :
                                      COMBAT_OUTCOME_KILLED_NO_CREATURES);
                if (compatProjectile.ownerKind == PROJECTILE_OWNER_CHAMPION) {
                    DM1RuntimeEventReceipt_Compat receipt;
                    memset(&receipt, 0, sizeof(receipt));
                    receipt.kind = DM1_RUNTIME_EVENT_PLAYER_ATTACK;
                    receipt.mapIndex = mapIndex;
                    receipt.groupIndex = (int)(group - world->things->groups);
                    receipt.creatureIndex = creatureIndex;
                    receipt.creatureType = group->creatureType;
                    receipt.championIndex = compatProjectile.ownerIndex;
                    receipt.outcome = combatOutcome;
                    receipt.damage = precheckPlan.damageApplied;
                    receipt.hpBefore = creatureHpBefore;
                    receipt.hpAfter = precheckPlan.shouldWriteGroup
                        ? (int)precheckPlan.newHealth[creatureIndex]
                        : (creatureIndex <= (int)group->count
                            ? (int)group->health[creatureIndex] : 0);
                    receipt.fromX = compatProjectile.mapX;
                    receipt.fromY = compatProjectile.mapY;
                    receipt.toX = mapX;
                    receipt.toY = mapY;
                    DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
                }
                memset(&aftermath, 0, sizeof(aftermath));
                if (dm1_v1_projectile_creature_precheck_aftermath_pc34(
                        &precheckPlan, &compatProjectile, creatureAttributes,
                        associatedWeaponType, &aftermath) &&
                    aftermath.keepSharpWeaponInGroup) {
                    /* ReDMCSB PROJEXPL.C:F0217 lines 540-553 can pass
                     * GROUP.Slot to F0215 so F0266 source/destination
                     * projectile prechecks preserve thrown sharp weapons as
                     * group possessions when no creature is killed. */
                    associatedWeaponMovedToGroup =
                        orch_maybe_attach_projectile_weapon_to_group_slot_compat(
                        world, group, &compatProjectile, combatOutcome);
                }
                if (outcome == 1 || outcome == 2) {
                    /* ReDMCSB PROJEXPL.C F0217 calls GROUP.C F0190 after a
                     * projectile kill.  F0266 and C38 both use this helper,
                     * so one source-owned dispatch must provide possession
                     * drops, C29-C41 cleanup, fear, unlink and raw writeback. */
                    memset(&dispatchIn, 0, sizeof(dispatchIn));
                    memset(&dispatchPlan, 0, sizeof(dispatchPlan));
                    dispatchIn.outcome = combatOutcome;
                    dispatchIn.groupIndex = (int)(group - world->things->groups);
                    dispatchIn.groupBehavior = (int)group->behavior;
                    dispatchIn.killedCreatureIndex = creatureIndex;
                    dispatchIn.originalGroupCount = originalGroupCount;
                    dispatchIn.creatureType = (int)group->creatureType;
                    dispatchIn.creatureAttributes = creatureAttributes;
                    dispatchIn.creatureProperties = creatureProperties;
                    dispatchIn.killedCell = precheckPlan.killedCell;
                    dispatchIn.mapIndex = mapIndex;
                    dispatchIn.mapX = mapX;
                    dispatchIn.mapY = mapY;
                    dispatchIn.partyMapIndex = world->partyMapIndex;
                    dispatchIn.partyMapX = world->party.mapX;
                    dispatchIn.partyMapY = world->party.mapY;
                    if (!dm1_v1_melee_mutation_dispatch_plan_f0190_pc34(
                            &dispatchIn, &dispatchPlan) || !dispatchPlan.valid) {
                        return 0;
                    }
                    /* This helper returns whether F0190 fear triggered, not
                     * a success code; a calm survivor is still a valid hit. */
                    (void)orch_cmd_attack_apply_f0190_mutation_dispatch_compat(
                        world, group, &dispatchPlan, result);
                }
                /* ReDMCSB PROJEXPL.C:F0217 calls F0209 C30 after every
                 * creature impact except a whole-group kill.  This includes
                 * F0190 C1 killed-some: compaction/fear happens first, then
                 * the surviving group receives its projectile reaction. */
                if (outcome != 2 && aftermath.scheduleReaction) {
                    memset(&reactionAction, 0, sizeof(reactionAction));
                    reactionAction.targetMapIndex = mapIndex;
                    reactionAction.targetMapX = mapX;
                    reactionAction.targetMapY = mapY;
                    orch_schedule_group_reaction_compat(
                        world, (int)(group - world->things->groups), group,
                        &reactionAction, DM1_CM2_REACTION_HIT_BY_PROJECTILE);
                }
                /* PROJEXPL.C F0217:607-608 -> F0215:248-260 moves an
                 * ordinary weapon to the impact square unless GROUP.Slot
                 * retained it. The early F0266/F0218 path must perform the
                 * same CM2 move as the timed C49 path, including real floor
                 * sensors. This is the projectile square, not the moving
                 * creature's destination. Potion/explosion effects retain
                 * their separate impact handling. */
                if (associatedWeaponType >= 0 && !associatedWeaponMovedToGroup) {
                    struct F0267ThingMoveRequestPc34Compat request;
                    struct F0267ThingMoveResultPc34Compat moved;
                    memset(&request, 0, sizeof(request));
                    request.thing = (unsigned short)(
                        ((unsigned short)compatProjectile.reserved1 & 0x3fffu) |
                        ((unsigned short)cell << 14));
                    request.sourceMapIndex = mapIndex;
                    request.sourceMapX = -2;
                    request.destinationMapIndex = mapIndex;
                    request.destinationMapX = mapX;
                    request.destinationMapY = mapY;
                    if (!F0267_MOVE_DropProjectileSlotThingOnLoadedChain_Compat(
                            world, &request, &moved) || !moved.moved) return 0;
                    orch_f0267_consume_slot_sensor_receipts_compat(world, &moved, result, 0);
                }
                orch_write_raw_group_compat(
                    world->things, (int)(group - world->things->groups));
                if (outcome == 2) {
                    if (outKilledGroup) *outKilledGroup = 1;
                    return 1;
                }
                restart = 1;
                break;
            }
            thing = orch_next_thing_compat(world->things, thing);
        }
    } while (restart);
    return 1;
}

static int orch_apply_f0266_group_projectile_precheck_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    int sourceMapIndex,
    int sourceMapX,
    int sourceMapY,
    int destinationMapX,
    int destinationMapY,
    int* outKilledGroup,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    struct DungeonGroup_Compat* group;
    unsigned char sourceOrdinalInCell[4];
    unsigned char destinationOrdinalInCell[4];
    unsigned char intermediaryOrdinalInCell[4];
    int checkDestination;

    if (outKilledGroup) *outKilledGroup = 0;
    if (!world || !world->things || groupIndex < 0 ||
        groupIndex >= world->things->groupCount || !world->things->groups) return 0;
    if (sourceMapX < 0) return 1;
    if (sourceMapIndex != world->partyMapIndex) return 1;

    /* MOVESENS.C:F0267:432-435 enters F0266 only for party moves or
     * groups moving on the party map from a real source square.  Non-square
     * C006/F0185/event60 insertion remains the no-impact preservation path. */
    group = &world->things->groups[groupIndex];
    if (runtimeContext && runtimeContext->projectileSourceProfileBound &&
        world->things->loaded && world->things->rawThingData[THING_TYPE_PROJECTILE])
        orch_build_source_group_projectile_impact_cells_compat(group, sourceOrdinalInCell);
    else
        orch_build_group_projectile_impact_cells_compat(group, sourceOrdinalInCell);
    checkDestination = F0709_MOVEMENT_BuildIntermediaryProjectileImpactCells_Compat(
        sourceMapX, sourceMapY, destinationMapX, destinationMapY,
        sourceOrdinalInCell, destinationOrdinalInCell, intermediaryOrdinalInCell);
    if (!orch_process_group_projectile_impacts_on_square_compat(
            world, group, sourceMapIndex, sourceMapX, sourceMapY,
            sourceOrdinalInCell, sourceMapX, sourceMapY, 1,
            outKilledGroup, result, runtimeContext)) {
        return 0;
    }
    if (outKilledGroup && *outKilledGroup) return 1;
    if (checkDestination) {
        if (!orch_process_group_projectile_impacts_on_square_compat(
                world, group, sourceMapIndex, destinationMapX, destinationMapY,
                intermediaryOrdinalInCell, sourceMapX, sourceMapY, 1,
                outKilledGroup, result, runtimeContext)) {
            return 0;
        }
    }
    return 1;
}

static int orch_build_projectile_digest_compat(
    const struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile,
    int projectileIndex,
    int sourcePhase,
    struct CellContentDigest_Compat* out)
{
    const struct DungeonMapDesc_Compat* map;
    unsigned char sourceSquare = 0;
    unsigned char destSquare = 0;
    int dx = 0;
    int dy = 0;
    int destX;
    int destY;
    int i;

    if (!world || !projectile || !out || !world->dungeon) return 0;
    if (projectile->mapIndex < 0 ||
        projectile->mapIndex >= (int)world->dungeon->header.mapCount) return 0;
    if (!orch_read_square_byte_compat(world->dungeon, projectile->mapIndex,
                                      projectile->mapX, projectile->mapY,
                                      &sourceSquare)) {
        return 0;
    }

    map = &world->dungeon->maps[projectile->mapIndex];
    /* F0219:714-744 looks ahead only when crossing a square edge.
     * The intra-square door test uses the current square/new cell. */
    if (!sourcePhase || projectile->cell == projectile->direction ||
        projectile->cell == ((projectile->direction + 1) & 3))
        orch_projectile_step_compat(projectile->direction, &dx, &dy);
    destX = projectile->mapX + dx;
    destY = projectile->mapY + dy;

    memset(out, 0, sizeof(*out));
    out->sourceMapIndex = projectile->mapIndex;
    out->sourceMapX = projectile->mapX;
    out->sourceMapY = projectile->mapY;
    out->sourceSquareType = (sourceSquare & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    out->destTeleporterNewDirection = PROJECTILE_TELEPORTER_ROTATION_NONE;

    /* PROJEXPL.C F0219:687-697 checks the current cell before motion,
     * except C48's first-move grace. A destination-only digest silently
     * missed these occupants. Return a same-square collision digest only
     * for an actual hit; rejected/nonmaterial cells still need normal flight. */
    if (!projectile->firstMoveGraceFlag) {
        int hitParty = 0, hitGroup = 0, groupIndex = -1;
        int creatureType = 0, nonMaterial = 0;
        if (world->party.mapIndex == projectile->mapIndex &&
            world->party.mapX == projectile->mapX && world->party.mapY == projectile->mapY) {
            for (i = 0; i < world->party.championCount && i < CHAMPION_MAX_PARTY; ++i) {
                const struct ChampionState_Compat* champion = &world->party.champions[i];
                if (champion->present && champion->hp.current > 0 &&
                    champion->cell == (projectile->cell & 3)) hitParty = 1;
            }
        }
        if (!hitParty && orch_cmd_attack_find_group_on_square_compat(world,
                projectile->mapIndex, projectile->mapX, projectile->mapY, &groupIndex) &&
            world->things && world->things->groups && groupIndex >= 0 &&
            groupIndex < world->things->groupCount) {
            unsigned char cells[4];
            const struct DungeonGroup_Compat* group = &world->things->groups[groupIndex];
            const struct CreatureBehaviorProfile_Compat* profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, group->creatureType);
            orch_build_group_projectile_impact_cells_compat(group, cells);
            creatureType = group->creatureType;
            nonMaterial = profile && (profile->attributes & CREATURE_ATTR_MASK_NON_MATERIAL);
            hitGroup = cells[projectile->cell & 3] &&
                (!nonMaterial || projectile->projectileSubtype == PROJECTILE_SUBTYPE_HARM_NON_MATERIAL ||
                 (creatureType == CREATURE_TYPE_BLACK_FLAME &&
                  projectile->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL));
        }
        if (hitParty || hitGroup) {
            out->destMapIndex = projectile->mapIndex;
            out->destMapX = projectile->mapX;
            out->destMapY = projectile->mapY;
            out->destSquareType = out->sourceSquareType;
            out->destHasChampion = hitParty;
            out->destPartyDirection = world->party.direction & 3;
            out->destChampionCellMask = hitParty ? 1 << (projectile->cell & 3) : 0;
            out->destHasCreatureGroup = hitGroup;
            out->destCreatureType = creatureType;
            out->destCreatureIsNonMaterial = nonMaterial != 0;
            out->destCreatureCellMask = hitGroup ? 1 << (projectile->cell & 3) : 0;
            return 1;
        }
    }

    for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        const struct ProjectileInstance_Compat* other =
            &world->projectiles.entries[i];
        if (i == projectileIndex || !orch_projectile_instance_active_compat(other)) continue;
        if (other->mapIndex == projectile->mapIndex &&
            other->mapX == projectile->mapX &&
            other->mapY == projectile->mapY &&
            other->cell == projectile->cell) {
            /* ReDMCSB PROJEXPL.C F0219/F0217 carries M011_CELL through
             * projectile impact checks; another projectile on the same
             * dungeon square but in a different cell is not the current
             * cell impact. */
            /* F0219 has no peer collision for source-backed C14. */
            out->sourceHasOtherProjectile = !(world->things && world->things->loaded &&
                world->things->rawThingData[THING_TYPE_PROJECTILE]);
            break;
        }
    }

    out->destMapIndex = projectile->mapIndex;
    out->destMapX = destX;
    out->destMapY = destY;
    if (destX < 0 || destY < 0 ||
        destX >= (int)map->width || destY >= (int)map->height ||
        !orch_read_square_byte_compat(world->dungeon, projectile->mapIndex,
                                      destX, destY, &destSquare)) {
        out->destIsMapBoundary = 1;
        out->destSquareType = PROJECTILE_ELEMENT_WALL;
        out->destDoorState = PROJECTILE_DOOR_STATE_NONE;
        return 1;
    }

    out->destSquareType = (destSquare & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    /* PROJEXPL.C F0219:721-724: imaginary (01) or open (04) fake
     * walls allow passage. Preserve both flags from the original tile. */
    out->destFakeWallIsImaginaryOrOpen =
        out->destSquareType == PROJECTILE_ELEMENT_FAKEWALL && (destSquare & 0x05);
    /* PROJEXPL.C F0219:687-764 never tests Fluxcage. F0221 belongs
     * to the Lord Chaos/fusion callers at 997-1082, not C14 flight. */
    if (world->things && world->things->loaded &&
        !world->things->rawThingData[THING_TYPE_PROJECTILE] &&
        (destSquare & DUNGEON_SQUARE_MASK_THING_LIST) &&
        !dm1_v1_f0221_fluxcage_on_square_pc34(
            world->dungeon, world->things, projectile->mapIndex, destX, destY,
            &out->destHasFluxcage)) {
        /* Legacy host-only contract; not source projectile parity. */
        return 0;
    }
    if (out->destSquareType == PROJECTILE_ELEMENT_DOOR) {
        int doorState = destSquare & 0x07;
        if (doorState == 0) {
            out->destDoorState = PROJECTILE_DOOR_STATE_OPEN;
        } else if (doorState <= 4) {
            out->destDoorState = doorState;
        } else if (doorState == 5) {
            out->destDoorState = PROJECTILE_DOOR_STATE_DESTROYED;
        } else {
            out->destDoorState = PROJECTILE_DOOR_STATE_NONE;
        }
        {
            int doorIndex = -1;
            if (orch_cmd_attack_find_door_on_square_compat(
                    world, projectile->mapIndex, destX, destY, &doorIndex) &&
                world->things && world->things->doors &&
                doorIndex >= 0 && doorIndex < world->things->doorCount) {
                /* ReDMCSB PROJEXPL.C:F0217 lines 485-488 only lets an
                 * Open Door projectile schedule C10/C02 when Door->Button
                 * is set on the impacted door thing. */
                out->destDoorHasButton =
                    world->things->doors[doorIndex].button ? 1 : 0;
                {
                    const struct DungeonDoor_Compat* door =
                        &world->things->doors[doorIndex];
                    int doorSet = door->type ? map->doorSet1 : map->doorSet0;
                    int doorInfoIndex = doorSet & 3;
                    /* ReDMCSB DUNGEON.C:G0254 lines 560-565: only the
                     * portcullis DoorInfo row (index 0) has
                     * MASK0x0002_PROJECTILES_CAN_PASS_THROUGH. */
                    out->destDoorAllowsProjectilePassThrough =
                        (doorInfoIndex == 0) ? 1 : 0;
                }
            }
        }
    } else {
        out->destDoorState = PROJECTILE_DOOR_STATE_NONE;
    }

    /* PROJEXPL.C F0219:687-697,721-739: source C14 checks occupants
     * before movement, then relinks and schedules. Landing occupants are
     * checked by the next event, not during this crossing. Keep the legacy
     * host-only digest contract separate from source-record timing. */
    if (!(world->things && world->things->loaded &&
          world->things->rawThingData[THING_TYPE_PROJECTILE])) {
    if (world->party.mapIndex == projectile->mapIndex &&
        world->party.mapX == destX && world->party.mapY == destY) {
        out->destHasChampion = 1;
        out->destPartyDirection = world->party.direction & 3;
        out->destChampionCellMask = 0x0F;
    }

    for (i = 0; i < world->creatureAICount &&
                i < GAMEWORLD_CREATURE_AI_CAPACITY; ++i) {
        const struct CreatureAIState_Compat* ai = &world->creatureAI[i];
        if (ai->groupMapIndex == projectile->mapIndex &&
            ai->groupMapX == destX && ai->groupMapY == destY) {
            const struct CreatureBehaviorProfile_Compat* profile =
                F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, ai->creatureType);
            out->destHasCreatureGroup = 1;
            out->destCreatureType = ai->creatureType;
            out->destCreatureCellMask = 0x0F;
            out->destCreatureIsNonMaterial =
                profile &&
                ((profile->attributes & CREATURE_ATTR_MASK_NON_MATERIAL) != 0);
            break;
        }
    }

    }

    for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        const struct ProjectileInstance_Compat* other =
            &world->projectiles.entries[i];
        if (i == projectileIndex || !orch_projectile_instance_active_compat(other)) continue;
        if (other->mapIndex == projectile->mapIndex &&
            other->mapX == destX && other->mapY == destY) {
            int newCell;
            if ((projectile->direction & 1) == (projectile->cell & 1)) {
                newCell = (projectile->cell - 1) & 3;
            } else {
                newCell = (projectile->cell + 1) & 3;
            }
            if (!(world->things && world->things->loaded &&
                  world->things->rawThingData[THING_TYPE_PROJECTILE]) &&
                other->cell == newCell) {
                /* ReDMCSB F0219 lines 721-725 applies the parity cell step
                 * before relinking the projectile.  Only a projectile in that
                 * landing cell is a same-cell projectile collision. */
                out->destHasOtherProjectile = 1;
                break;
            }
        }
    }

    /* ReDMCSB MOVESENS.C F0267:454-486 admits a C14 through any open
     * teleporter except creatures-only scope1 after F0219 crosses the edge;
     * lines 526-531 apply F0263 to that landing cell.  Keep the landing
     * square's blockers for this C48 pass, then publish only the real target
     * and packed rotation for the next continuation. */
    if (out->destSquareType == DUNGEON_ELEMENT_TELEPORTER &&
        (destSquare & 0x08) && world->things && world->things->loaded) {
        struct DungeonTeleporter_Compat teleporter;
        int landingCell;
        int rotatedDirection;
        int rotatedCell;
        DM1_V1_TeleporterDefPc34 rotationTeleporter;
        const struct DungeonMapDesc_Compat* targetMap;

        if ((projectile->direction == projectile->cell ||
             ((projectile->direction + 1) & 3) == projectile->cell) &&
            orch_find_teleporter_on_square_compat(
                world, projectile->mapIndex, destX, destY, &teleporter) &&
            teleporter.scope != 1 &&
            teleporter.targetMapIndex < world->dungeon->header.mapCount) {
            targetMap = &world->dungeon->maps[teleporter.targetMapIndex];
            if (teleporter.targetMapX < targetMap->width &&
                teleporter.targetMapY < targetMap->height) {
                landingCell = ((projectile->direction & 1) ==
                               (projectile->cell & 1))
                    ? ((projectile->cell - 1) & 3)
                    : ((projectile->cell + 1) & 3);
                memset(&rotationTeleporter, 0, sizeof(rotationTeleporter));
                rotationTeleporter.destFacing = (int)teleporter.rotation;
                rotationTeleporter.absoluteRotation =
                    teleporter.absoluteRotation ? 1 : 0;
                if (!DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
                        DM1_V1_TELEPORTER_ROTATE_THING_PROJECTILE_PC34,
                        projectile->mapX, &rotationTeleporter,
                        projectile->direction, landingCell,
                        &rotatedDirection, &rotatedCell)) {
                    return 0;
                }
                out->destMapIndex = teleporter.targetMapIndex;
                out->destMapX = teleporter.targetMapX;
                out->destMapY = teleporter.targetMapY;
                out->destTeleporterNewDirection =
                    PROJECTILE_TELEPORTER_DIRECTION_CELL(
                        rotatedDirection, rotatedCell);
            }
        }
    }
    return 1;
}

static int orch_apply_projectile_champion_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    const struct ProjectileInstance_Compat* projectile,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext);
static int orch_apply_projectile_group_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    const struct ProjectileInstance_Compat* projectile,
    struct TickResult_Compat* result);
static int orch_maybe_attach_projectile_weapon_to_group_slot_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const struct ProjectileInstance_Compat* projectile,
    int damageOutcome);
static void orch_schedule_group_reaction_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    const struct DungeonGroup_Compat* group,
    const struct CombatAction_Compat* action,
    int reactionKind);
static unsigned short orch_allocate_fixed_possession_thing_compat(
    struct GameWorld_Compat* world,
    const struct DM1FixedPossessionDrop_Compat* drop);
static int orch_link_thing_to_square_tail_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    unsigned short thing);

struct OrchFixedDropContext {
    struct GameWorld_Compat* world;
    int mapIndex, mapX, mapY, droppedAny;
    unsigned short thing;
};

enum {
    ORCH_F0267_SOURCE_SQUARE = 0,
    ORCH_F0267_SOURCE_FRESH_DROP = 1,
    ORCH_F0267_SOURCE_DETACHED_SLOT = 2,
    ORCH_F0267_SOURCE_PROJECTILE_SLOT = 3
};

static int orch_f0267_move_owned_thing_compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult,
    int sourceKind);

static int orch_reserve_fixed_drop(void* opaque,
    const struct DM1FixedPossessionDrop_Compat* drop)
{
    struct OrchFixedDropContext* ctx = opaque;
    ctx->thing = orch_allocate_fixed_possession_thing_compat(ctx->world, drop);
    return ctx->thing != THING_NONE;
}

static void orch_publish_fixed_drop(void* opaque,
    const struct DM1FixedPossessionDrop_Compat* drop)
{
    struct OrchFixedDropContext* ctx = opaque;
    unsigned short thing = (unsigned short)((ctx->thing & 0x3FFFu) |
                                           ((unsigned)drop->cell << 14));
    struct F0267ThingMoveRequestPc34Compat request = {0};
    request.thing = thing;
    request.sourceMapX = -1;
    request.destinationMapIndex = ctx->mapIndex;
    request.destinationMapX = ctx->mapX;
    request.destinationMapY = ctx->mapY;
    /* GROUP.C F0186:625-643: this callback owns the record just reserved
     * above; the source kind admits its off-square F0267 path. */
    if (orch_f0267_move_owned_thing_compat(
            ctx->world, &request, NULL, ORCH_F0267_SOURCE_FRESH_DROP))
        ++ctx->droppedAny;
    else {
        (void)orch_set_next_thing_compat(ctx->world->things, thing, THING_NONE);
        orch_write_raw_next_compat(ctx->world->things, thing);
    }
    ctx->thing = THING_NONE;
}

static int orch_drop_creature_fixed_possessions_compat(
    struct GameWorld_Compat* world,
    int creatureType,
    int cell,
    int mapIndex,
    int mapX,
    int mapY,
    int* outSoundId);
static int orch_drop_group_slot_possessions_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int mapIndex,
    int mapX,
    int mapY,
    int* outSoundId,
    struct TickResult_Compat* result);
static int orch_link_thing_to_square_tail_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short thing);
static void orch_cmd_attack_cleanup_f0190_creature_events_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int killedCreatureIndex, int nativeMeleePc34);
static int orch_cmd_attack_apply_f0190_fear_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190MutationDispatchPlanPc34* dispatchPlan, int nativeMeleePc34);
static int orch_cmd_attack_apply_f0190_mutation_dispatch_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190MutationDispatchPlanPc34* plan,
    struct TickResult_Compat* result);

/* MOVESENS.C F0276:1782-1785 -> F0270/F0269: consume presentation
 * and local XP once after the common move has already dispatched remote
 * events and the final local rotation. Detached moves have one final pass. */
static void orch_f0267_consume_slot_sensor_receipts_compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveResultPc34Compat* moveResult,
    struct TickResult_Compat* result, int sourceAudioConsumed)
{
    int i, champion, championCount, amount;
    if (!world || !moveResult) return;
    championCount = world->party.championCount;
    amount = championCount > 0 && championCount <= CHAMPION_MAX_PARTY
        ? 300 / championCount : 0;
    for (i = 0; i < moveResult->sensorReceiptCount &&
                i < F0267_SENSOR_RECEIPT_CAPACITY; ++i) {
        const struct F0267SensorReceiptPc34Compat* receipt = &moveResult->sensorReceipts[i];
        if (receipt->kind == F0267_SENSOR_RECEIPT_SOUND) {
            if (!sourceAudioConsumed)
                emit(result, EMIT_SOUND_REQUEST, receipt->value,
                     receipt->mapX, receipt->mapY, receipt->mapIndex);
        } else if (receipt->kind == F0267_SENSOR_RECEIPT_LOCAL_STEAL_XP &&
                   receipt->value == DM1_EFFECT_ADD_300XP_STEAL_SKILL && amount > 0) {
            for (champion = 0; champion < championCount; ++champion) {
                const struct ChampionState_Compat* member = &world->party.champions[champion];
                if (!member->present || member->hp.current <= 0) continue;
                orch_award_skill_experience_compat(world, champion, LIFECYCLE_SKILL_STEAL,
                    amount, orch_cmd_attack_map_difficulty_compat(world), result);
            }
        }
    }
}

static int orch_materialize_projectile_associated_thing_compat(
    struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile,
    const struct ProjectileTickResult_Compat* tickResult,
    int associatedThingMovedToGroup,
    struct TickResult_Compat* result)
{
    int sftIndex;
    DM1_ProjectileMaterializationReceiptPc34 receipt;
    unsigned short chainThings[64];
    unsigned short current;
    int chainCount = 0;
    int mapIndex;
    int mapX;
    int mapY;
    int associatedIndex;
    int nativeCurrent;
    const struct DM1ProjectileEventReceiptPc34_Compat* eventReceipt;

    /* F0215:248-260 still frees C14 after Slot transfers to a group.
     * The receipt suppresses a floor drop, not projectile retirement. */
    if (!world || !projectile) return 1;
    if (!world->things || !world->dungeon) return 1;
    nativeCurrent = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    eventReceipt = nativeCurrent ? orch_projectile_event_receipt_pc34(world, projectile->slotIndex, NULL) : NULL;
    if (nativeCurrent &&
        (!eventReceipt || eventReceipt->phase != DM1_CURRENT_PROJECTILE_EVENT_RETIRING ||
         !orch_current_projectile_checkpoint_matches_pc34(world, projectile->slotIndex) ||
         !world->dungeon->columnsCumulativeSquareFirstThingCount ||
         world->dungeon->dungeonColumnCount <= 0)) return 0;

    mapIndex = projectile->mapIndex;
    mapX = projectile->mapX;
    mapY = projectile->mapY;
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) {
        return 1;
    }

    memset(&receipt, 0, sizeof(receipt));
    if (!dm1_v1_projectile_materialization_receipt_f0215_pc34(
            projectile, tickResult, associatedThingMovedToGroup,
            world->things->potionCount,
            world->things->squareFirstThings[sftIndex],
            NULL, 0, &receipt) ||
        !receipt.valid || !receipt.handled) {
        return 1;
    }

    /* PROJEXPL.C F0217 consumes a thrown potion before its F0215 tail.  The
     * receipt carries that earlier ownership decision so the M10 consumer
     * can update the same authenticated C05 record rather than merely hide
     * it in M11.  Preflight before C14/chain mutation. */
    if (receipt.shouldConsumePotion) {
        associatedIndex = (int)THING_GET_INDEX(
            receipt.materialization.associatedThing);
        if (THING_GET_TYPE(receipt.materialization.associatedThing) !=
                THING_TYPE_POTION ||
            !world->things->potions || associatedIndex < 0 ||
            associatedIndex >= world->things->potionCount) {
            return 0;
        }
        if (world->things->projectiles &&
            projectile->slotIndex >= 0 &&
            projectile->slotIndex < world->things->projectileCount &&
            (world->things->projectiles[projectile->slotIndex].slot & 0x3fffu) !=
                (receipt.materialization.associatedThing & 0x3fffu)) {
            return 0;
        }
    }

    if (nativeCurrent && receipt.shouldConsumePotion) {
        struct DungeonProjectile_Compat* owner = &world->things->projectiles[projectile->slotIndex];
        struct ProjectileInstance_Compat* live = &world->projectiles.entries[projectile->slotIndex];
        int potionType = world->things->potions[associatedIndex].type;
        /* PROJEXPL.C F0217:444-455,603-605: consume VEN/FUL first and
         * replace C14.Slot with FF87/FF80 before unlink and F0215. */
        if ((potionType != DM1_POTION_VEN_PC34 && potionType != DM1_POTION_FUL_BOMB_PC34) ||
            !orch_set_next_thing_compat(world->things,
                receipt.materialization.associatedThing, THING_NONE)) return 0;
        owner->slot = (unsigned short)(potionType == DM1_POTION_VEN_PC34 ? 0xff87u : 0xff80u);
        live->reserved1 = owner->slot;
        if (!orch_write_raw_projectile_f0219_compat(world->things, projectile->slotIndex) ||
            !orch_current_projectile_checkpoint_capture_pc34(world, projectile->slotIndex,
                DM1_CURRENT_PROJECTILE_EVENT_RETIRING)) return 0;
    }

    if (world->dungeon->columnsCumulativeSquareFirstThingCount &&
        world->dungeon->dungeonColumnCount > 0) {
        /* PROJEXPL.C F0217:607-608 unlinks C14 before F0215 frees it
         * and attaches Slot. Preserve any following C15 and compact an
         * empty SFT before re-inserting an ordinary dropped object. */
        if (!receipt.shouldUnlinkProjectileFromSquare ||
            !orch_unlink_thing_from_list_receipts_pc34(world, receipt.projectileThing, THING_ENDOFLIST,
                receipt.cleanupMapIndex, receipt.cleanupMapX, receipt.cleanupMapY)) return 0;
        /* F0164 leaves Next=END; F0215:261 frees it only after the Slot
         * move and all nested F0267 sensors/launchers have returned. */
        if (nativeCurrent) {
            if (world->things->projectiles[projectile->slotIndex].next != THING_ENDOFLIST ||
                !orch_current_projectile_checkpoint_capture_pc34(world, projectile->slotIndex,
                    DM1_CURRENT_PROJECTILE_EVENT_RETIRING)) return 0;
        } else if (!orch_set_next_thing_compat(world->things, receipt.projectileThing,
                receipt.projectileNextAfterDelete)) return 0;
        if (!nativeCurrent && receipt.shouldConsumePotion && !orch_set_next_thing_compat(
                world->things, receipt.materialization.associatedThing, THING_NONE)) return 0;
        if (receipt.shouldMaterialize) {
            struct F0267ThingMoveRequestPc34Compat request;
            struct F0267ThingMoveResultPc34Compat moved;
            memset(&request, 0, sizeof(request));
            request.thing = receipt.materialization.droppedThing;
            request.sourceMapIndex = receipt.cleanupMapIndex;
            request.sourceMapX = -2; /* PROJEXPL.C F0215:258, not hand-drop CM1 */
            request.destinationMapIndex = receipt.mapIndex;
            request.destinationMapX = receipt.mapX;
            request.destinationMapY = receipt.mapY;
            if (!F0267_MOVE_DropProjectileSlotThingOnLoadedChain_Compat(
                    world, &request, &moved) || !moved.moved) return 0;
            orch_f0267_consume_slot_sensor_receipts_compat(world, &moved, result, 0);
        }
        if (nativeCurrent) {
            if (!orch_current_projectile_checkpoint_matches_pc34(world, projectile->slotIndex) ||
                !orch_set_next_thing_compat(world->things, receipt.projectileThing, THING_NONE) ||
                !orch_current_projectile_checkpoint_capture_pc34(world, projectile->slotIndex,
                    DM1_CURRENT_PROJECTILE_EVENT_CONSUMED)) return 0;
        }
        return 1;
    }

    if (receipt.shouldMaterialize) {
        if (receipt.mapIndex != mapIndex ||
            receipt.mapX != mapX ||
            receipt.mapY != mapY) {
            sftIndex = orch_square_first_thing_list_index_compat(
                world->dungeon, receipt.mapIndex, receipt.mapX, receipt.mapY);
            if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) {
                return 1;
            }
        }
        current = world->things->squareFirstThings[sftIndex];
        while (current != THING_NONE &&
               current != THING_ENDOFLIST &&
               chainCount < (int)(sizeof(chainThings) / sizeof(chainThings[0]))) {
            chainThings[chainCount++] = current;
            current = orch_next_thing_compat(world->things, current);
        }
        if (chainCount < (int)(sizeof(chainThings) / sizeof(chainThings[0]))) {
            chainThings[chainCount++] = current;
        }

        if (!dm1_v1_projectile_materialization_receipt_f0215_pc34(
                projectile, tickResult, associatedThingMovedToGroup,
                world->things->potionCount,
                world->things->squareFirstThings[sftIndex],
                chainThings, chainCount, &receipt) ||
            !receipt.valid || !receipt.handled || !receipt.shouldMaterialize) {
            return 1;
        }
    }

    /* ReDMCSB PROJEXPL.C:F0215 lines 248-260 moves Projectile.Slot to
     * the projectile map square when F0217 does not pass a GROUP.Slot
     * pointer.  F0219 lines 687-743 can retarget champion impacts before
     * delete/materialization reaches F0215.  DUNGEON.C:F0163 lines
     * 1798-1837 owns the empty-square vs append-after-tail writeback; M10
     * now applies DM1's combined delete/materialize receipt instead of
     * rebuilding link or projectile-delete decisions locally. */
    if (!receipt.shouldDeleteProjectile || !receipt.shouldClearProjectileNext) {
        return 0;
    }
    if (world->things->projectiles &&
        world->things->projectileCount >
            (int)THING_GET_INDEX(receipt.projectileThing) &&
        !orch_set_next_thing_compat(
            world->things, receipt.projectileThing,
            receipt.projectileNextAfterDelete)) {
        return 0;
    }
    if (receipt.shouldConsumePotion && !orch_set_next_thing_compat(
            world->things, receipt.materialization.associatedThing,
            THING_NONE)) {
        return 0;
    }
    if (!receipt.shouldMaterialize) {
        return 1;
    }
    if (receipt.squareAttach.chainOverflow ||
        !receipt.squareAttach.shouldSetDroppedNextEnd ||
        !orch_set_next_thing_compat(
            world->things, receipt.squareAttach.baseThing, THING_ENDOFLIST)) {
        return 0;
    }
    if (receipt.squareAttach.shouldSetSquareFirstThing) {
        world->things->squareFirstThings[sftIndex] =
            receipt.squareAttach.droppedThing;
        return 1;
    }
    if (receipt.squareAttach.shouldAppendAfterTail &&
        receipt.squareAttach.foundTail) {
        return orch_set_next_thing_compat(
            world->things, receipt.squareAttach.tailThing,
            receipt.squareAttach.droppedThing);
    }
    return 0;
}

static int orch_projectile_associated_icon_index_compat(
    const struct DungeonThings_Compat* things,
    unsigned short thing)
{
    int type;
    int index;
    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) {
        return -1;
    }
    type = (int)THING_GET_TYPE(thing);
    index = (int)THING_GET_INDEX(thing);
    if (index < 0) return -1;

    /* F0033 returns the ObjectInfo icon, not the raw subtype: for
     * example JUNK subtype9 is Iron Key icon176. PROJEXPL.C F0217:500-501
     * compares that icon against the late-edition key range. */
    if (things->loaded && things->rawThingData[type])
        return dm1_v1_dungeon_get_object_icon_index_pc34(things, thing, 0);

    /* ReDMCSB PROJEXPL.C:F0217 lines 496-501 calls
     * F0033_OBJECT_GetIconIndex for the PC 3.4 key-through-door fix.  The
     * orchestrator only needs the decoded icon/type value before F0811; the
     * projectile save blob keeps using reserved0 as transient scratch. */
    if (type == THING_TYPE_WEAPON) {
        if (!things->weapons || index >= things->weaponCount) return -1;
        return (int)things->weapons[index].type;
    }
    if (type == THING_TYPE_JUNK) {
        if (!things->junks || index >= things->junkCount) return -1;
        return (int)things->junks[index].type;
    }
    return -1;
}

static int orch_projectile_object_info_index_compat(
    const struct DungeonThings_Compat* things,
    unsigned short thing)
{
    int type;
    int index;
    int subtype;
    if (!things || thing == THING_NONE || thing == THING_ENDOFLIST) return -1;
    type = (int)THING_GET_TYPE(thing);
    index = (int)THING_GET_INDEX(thing);
    if (index < 0) return -1;

    /* ReDMCSB DUNGEON.C:F0141 maps thing type/subtype to
     * G0237_as_Graphic559_ObjectInfo before F0217 reads AllowedSlots. */
    switch (type) {
    case THING_TYPE_SCROLL:
        return 0;
    case THING_TYPE_CONTAINER:
        if (!things->containers || index >= things->containerCount) return -1;
        subtype = things->containers[index].type;
        if (subtype < 0 || subtype > 0) subtype = 0;
        return 1 + subtype;
    case THING_TYPE_POTION:
        if (!things->potions || index >= things->potionCount) return -1;
        subtype = things->potions[index].type;
        if (subtype < 0 || subtype > 20) subtype = 0;
        return 2 + subtype;
    case THING_TYPE_WEAPON:
        if (!things->weapons || index >= things->weaponCount) return -1;
        subtype = things->weapons[index].type;
        if (subtype < 0 || subtype > 45) subtype = 0;
        return 23 + subtype;
    case THING_TYPE_ARMOUR:
        if (!things->armours || index >= things->armourCount) return -1;
        subtype = things->armours[index].type;
        if (subtype < 0 || subtype > 57) subtype = 0;
        return 69 + subtype;
    case THING_TYPE_JUNK:
        if (!things->junks || index >= things->junkCount) return -1;
        subtype = things->junks[index].type;
        if (subtype < 0 || subtype > 52) subtype = 0;
        return 127 + subtype;
    default:
        return -1;
    }
}

static int orch_projectile_associated_allowed_slots_compat(
    const struct DungeonThings_Compat* things,
    unsigned short thing)
{
    static const unsigned short s_object_info_allowed_slots[180] = {
        0x0500, 0x0200, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500,
        0x0501, 0x0501, 0x0501, 0x0501, 0x0501, 0x0501, 0x0501, 0x0501,
        0x0501, 0x0501, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500,
        0x0500, 0x0400, 0x0400, 0x0040, 0x0040, 0x0040, 0x0040, 0x05C0,
        0x0040, 0x0040, 0x0040, 0x0040, 0x0040, 0x0040, 0x0040, 0x0040,
        0x0040, 0x0040, 0x0040, 0x0040, 0x0040, 0x0440, 0x0040, 0x0040,
        0x0040, 0x0040, 0x05C0, 0x05C0, 0x0440, 0x05C0, 0x05C0, 0x05C0,
        0x0040, 0x0040, 0x0540, 0x0540, 0x0040, 0x0040, 0x0040, 0x0040,
        0x0440, 0x0040, 0x0440, 0x0040, 0x0040, 0x040C, 0x040C, 0x0410,
        0x0420, 0x0420, 0x0408, 0x0410, 0x0408, 0x0410, 0x0408, 0x0408,
        0x0410, 0x0410, 0x0408, 0x0410, 0x0420, 0x0408, 0x0410, 0x0420,
        0x0410, 0x0408, 0x0408, 0x0410, 0x0402, 0x0402, 0x0402, 0x0402,
        0x0402, 0x0400, 0x0200, 0x0200, 0x0200, 0x0408, 0x0410, 0x0408,
        0x0410, 0x0402, 0x0420, 0x0402, 0x0008, 0x0010, 0x0420, 0x0200,
        0x0402, 0x0008, 0x0010, 0x0420, 0x0200, 0x0402, 0x0008, 0x0010,
        0x0420, 0x0200, 0x0402, 0x0408, 0x0010, 0x0420, 0x0408, 0x0500,
        0x0501, 0x0504, 0x0504, 0x0500, 0x0400, 0x0500, 0x0500, 0x0500,
        0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500,
        0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500, 0x0500,
        0x0200, 0x0500, 0x0500, 0x0500, 0x0501, 0x0501, 0x0501, 0x0501,
        0x0401, 0x0401, 0x0501, 0x0501, 0x0504, 0x0504, 0x0504, 0x0504,
        0x0504, 0x0500, 0x0500, 0x0500, 0x0400, 0x0500, 0x0500, 0x0504,
        0x0500, 0x0500, 0x0000, 0x0400
    };
    int objectInfoIndex = orch_projectile_object_info_index_compat(things, thing);
    if (objectInfoIndex < 0 || objectInfoIndex >= 180) return 0;
    return (int)s_object_info_allowed_slots[objectInfoIndex];
}

static int orch_validate_f0217_thrown_potion_receipt_compat(
    const struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile,
    int projectileIndex,
    const struct ProjectileTickResult_Compat* tickResult,
    const struct ExplosionCreateInput_Compat* explosionIn,
    int* outC15Cell)
{
    const struct DungeonProjectile_Compat* sourceProjectile;
    const struct DungeonPotion_Compat* potion;
    const unsigned char* rawPotion;
    unsigned short potionThing;
    unsigned short rawNext;
    int potionIndex;

    if (!world || !world->things || !projectile || !tickResult ||
        !explosionIn || !outC15Cell ||
        !(projectile->flags & PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT) ||
        projectileIndex < 0 || projectileIndex >= world->things->projectileCount ||
        !world->things->projectiles ||
        tickResult->outExplosion.creatorProjectileSlot != projectile->slotIndex ||
        projectile->slotIndex != projectileIndex ||
        !orch_validate_raw_projectile_f0219_compat(world->things, projectileIndex)) {
        return 0;
    }

    sourceProjectile = &world->things->projectiles[projectileIndex];
    potionThing = sourceProjectile->slot;
    if (potionThing != (unsigned short)projectile->reserved1 ||
        potionThing == THING_NONE || THING_GET_TYPE(potionThing) != THING_TYPE_POTION) {
        return 0;
    }
    potionIndex = THING_GET_INDEX(potionThing);
    if (!world->things->potions ||
        !world->things->rawThingData[THING_TYPE_POTION] ||
        potionIndex < 0 || potionIndex >= world->things->potionCount ||
        potionIndex >= world->things->thingCounts[THING_TYPE_POTION]) {
        return 0;
    }
    potion = &world->things->potions[potionIndex];
    rawPotion = world->things->rawThingData[THING_TYPE_POTION] +
        (size_t)potionIndex * 4u;
    rawNext = (unsigned short)(rawPotion[0] | ((unsigned short)rawPotion[1] << 8));
    if (rawNext != potion->next || rawPotion[2] != potion->power ||
        (rawPotion[3] & 0x7fu) != potion->type ||
        ((rawPotion[3] >> 7) & 0x01u) != potion->doNotDiscard ||
        projectile->associatedPotionPower != potion->power ||
        explosionIn->attack != potion->power) {
        return 0;
    }

    if (potion->type == DM1_POTION_VEN_PC34) {
        if (projectile->projectileSubtype != PROJECTILE_SUBTYPE_POISON_CLOUD ||
            explosionIn->explosionType != C007_EXPLOSION_POISON_CLOUD ||
            explosionIn->centered != 1 ||
            explosionIn->cell != EXPLOSION_CELL_CENTERED) {
            return 0;
        }
        /* F0213 stores centered state in the C15 high bit; C.Slot remains
         * a legal square cell rather than the runtime-only 0xFF sentinel. */
        *outC15Cell = 0;
        return 1;
    }
    if (potion->type == DM1_POTION_FUL_BOMB_PC34) {
        if (projectile->projectileSubtype != PROJECTILE_SUBTYPE_FIREBALL ||
            explosionIn->explosionType != C000_EXPLOSION_FIREBALL ||
            explosionIn->centered != 0 || explosionIn->cell < 0 ||
            explosionIn->cell > 3) {
            return 0;
        }
        *outC15Cell = explosionIn->cell;
        return 1;
    }
    return 0;
}

/* PROJEXPL.C F0213:133-143/165-190: C15/C25 placement and the
 * initial burst's target are distinct for F0266 destination impacts. */
struct OrchExplosionBurstTarget_Compat {
    int mapX;
    int mapY;
};

static int orch_apply_initial_explosion_burst_compat(
    struct GameWorld_Compat* world,
    const struct ExplosionInstance_Compat* explosion,
    const struct OrchExplosionBurstTarget_Compat* target);

static int orch_create_source_explosion_prelink_compat(
    struct GameWorld_Compat* world,
    const struct ExplosionCreateInput_Compat* sourceInput,
    int c15Cell,DM1_C15PrelinkCallbackPc34 beforeLink,void* user,
    const struct OrchExplosionBurstTarget_Compat* burstTarget)
{
    struct TimelineEvent_Compat firstExplosionAdvance;
    struct ExplosionList_Compat explosionsBefore;
    struct TimelineQueue_Compat timelineBefore;
    struct OrchProjectileReceiptSetPc34 receiptSet;
    DM1_C15PoolReservationPc34 reservation;
    DM1_C15C25PublicationReceiptPc34 publication;
    uint32_t fireAtTick;
    int explosionSlot = -1;
    int native;

    /* F0821 has no valid production publication without an original C15
     * owner.  Do not turn a runtime-only effect into a synthetic C25. */
    if (!world || !sourceInput || !world->things || !world->things->loaded ||
        !world->dungeon || !world->dungeon->loaded ||
        sourceInput->currentTick != (int)world->gameTick ||
        sourceInput->mapIndex < 0 || sourceInput->mapX < 0 ||
        sourceInput->mapY < 0 || c15Cell < 0 || c15Cell > 3 ||
        world->gameTick >= 0x00ffffffu) {
        return 0;
    }
    if (burstTarget) {
        unsigned char square;
        if (!orch_read_square_byte_compat(world->dungeon,
                sourceInput->mapIndex, burstTarget->mapX, burstTarget->mapY,
                &square)) return 0;
    }
    fireAtTick = world->gameTick +
        (sourceInput->explosionType == C100_EXPLOSION_REBIRTH_STEP1 ? 5u : 1u);
    if (!orch_native_c25_schedule_admissible_compat(world, fireAtTick, NULL))
        return 0;
    native = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    if (!orch_projectile_receipt_set_snapshot_pc34(world, &receiptSet)) return 0;
    if (!dm1_v1_c15_pool_reserve_pc34(world->things, &reservation) ||
        !dm1_v1_c15_c25_publish_prelink_pc34(
            &reservation, world->dungeon, sourceInput->explosionType,
            sourceInput->attack, sourceInput->centered, c15Cell,
            sourceInput->mapIndex, sourceInput->mapX, sourceInput->mapY,
            fireAtTick, 0, &publication,beforeLink,user)) {
        if (!orch_projectile_receipt_set_restore_pc34(world, &receiptSet) && native)
            world->pc34NativeTimelineFault = 1;
        orch_projectile_receipt_set_dispose_pc34(&receiptSet);
        return 0;
    }
    explosionsBefore = world->explosions;
    timelineBefore = world->timeline;
    /* F0213 links C15 before F0238 publishes C25. F0163 may append the
     * C15 after the current C14 and change only that owner's Next word.
     * Accept precisely this authenticated link transition before nested
     * queue validation, never refresh an arbitrary divergent checkpoint. */
    if (publication.c15Fingerprint == 0u ||
        (native && !orch_projectile_receipt_set_append_progress_pc34(
            world, &receiptSet, publication.slot))) goto rollback;
    {
        struct ExplosionCreateInput_Compat runtimeInput = *sourceInput;
        runtimeInput.cell = c15Cell;
        if (!F0213_EXPLOSION_Create_Compat(
                &runtimeInput, &world->explosions, &explosionSlot,
                &firstExplosionAdvance) ||
            firstExplosionAdvance.fireAtTick != (publication.mapTime & 0x00ffffffu) ||
            firstExplosionAdvance.mapIndex != (int)(publication.mapTime >> 24) ||
            firstExplosionAdvance.mapX != publication.mapX ||
            firstExplosionAdvance.mapY != publication.mapY ||
            firstExplosionAdvance.cell != c15Cell) {
            goto rollback;
        }
        world->explosions.entries[explosionSlot].sourceC15Fingerprint =
            publication.c15Fingerprint;
        if (!dm1_v1_c25_owner_receipt_pack_pc34(publication.slot,
                publication.priority,
                &world->explosions.entries[explosionSlot].sourceC25Priority)) {
            goto rollback;
        }
    }
    firstExplosionAdvance.aux3 = (int)publication.c15Fingerprint;
    firstExplosionAdvance.aux4 = world->explosions.entries[explosionSlot].sourceC25Priority;
    if (!orch_schedule_native_c25_compat(world, &firstExplosionAdvance)) {
        goto rollback;
    }
    orch_projectile_receipt_set_dispose_pc34(&receiptSet);
    /* PROJEXPL.C F0213:165-192 applies the burst only after publication;
     * failed allocation must not consume damage RNG or hurt any target. */
    (void)orch_apply_initial_explosion_burst_compat(
        world, &world->explosions.entries[explosionSlot], burstTarget);
    return 1;

rollback:
    world->explosions = explosionsBefore;
    world->timeline = timelineBefore;
    if (!dm1_v1_c15_pool_rollback_pc34(&reservation) ||
        !orch_projectile_receipt_set_restore_pc34(world, &receiptSet)) {
        if (native) world->pc34NativeTimelineFault = 1;
    }
    orch_projectile_receipt_set_dispose_pc34(&receiptSet);
    return 0;
}

int F0887_ORCH_CreateSourceExplosion_Compat(
    struct GameWorld_Compat* world,
    const struct ExplosionCreateInput_Compat* sourceInput,
    int c15Cell)
{
    return orch_create_source_explosion_prelink_compat(world,sourceInput,c15Cell,NULL,NULL,NULL);
}

struct OrchFuseHnmSoundPc34 {
    struct GameWorld_Compat* world;
    int map,x,y,soundIndex;
    struct TickResult_Compat* result;
    const DM1RuntimeContext_Compat* context;
};
static int orch_fuse_hnm_prelink_sound_pc34(void* user)
{
    const struct OrchFuseHnmSoundPc34* sound=user;
    /* PROJEXPL.C F0213:151-159: HNM requests M542 SPELL after C15
     * Type/Centered/Attack initialization and before F0163/C25. */
    return F0064_ORCH_RequestSourceSoundWithContext_Compat(sound->world,
        sound->soundIndex,1,sound->map,sound->x,sound->y,sound->result,sound->context);
}
int F0213_ORCH_CreateCenteredFuseBurstWithContext_Compat(
    struct GameWorld_Compat* world,int map,int x,int y,int explosionType,int attack,
    struct TickResult_Compat* result,const DM1RuntimeContext_Compat* context,
    int* outCreated)
{
    struct DungeonThings_Compat* things;
    struct ExplosionCreateInput_Compat input;
    struct OrchFuseHnmSoundPc34 sound;
    int freeCount=0,count;
    if(outCreated)*outCreated=-1;
    if((explosionType!=C000_EXPLOSION_FIREBALL&&explosionType!=C003_EXPLOSION_HARM_NON_MATERIAL)||
       attack<0||attack>255)return 0;
    if(!world||!result||!outCreated||!world->dungeon||!world->dungeon->loaded||
       !world->dungeon->tilesLoaded||!world->dungeon->maps||!world->dungeon->tiles||
       map<0||map>=world->dungeon->header.mapCount||x<0||y<0||
       x>=world->dungeon->maps[map].width||y>=world->dungeon->maps[map].height||
       !world->dungeon->tiles[map].squareData||!(things=world->things)||!things->loaded||
       !things->explosions||!things->rawThingData[15])return 0;
    count=things->thingCounts[15];
    if(count<=0||count>1024||things->explosionCount!=count||
       world->dungeon->header.thingCounts[15]!=count)return 0;
    /* Distinguish genuine raw pool exhaustion from malformed projection.
     * DUNGEON.C F0165:1970-1972 never discards an allocated C15; F0166
     * then returns NONE, and F0213:133-135 returns void without sound. */
    for(int i=0;i<count;i++){
        const unsigned char* raw=things->rawThingData[15]+4*i;
        const struct DungeonExplosion_Compat* decoded=things->explosions+i;
        if(r_u16(raw)!=decoded->next||(raw[2]&127)!=decoded->type||
           (raw[2]>>7)!=decoded->centered||raw[3]!=decoded->attack)return 0;
        freeCount+=r_u16(raw)==THING_NONE;
    }
    if(!freeCount){*outCreated=0;return 1;}
    if(!context||!context->sourceSoundRuntime||!context->sourceSoundRuntime->request)return 0;
    memset(&input,0,sizeof(input));
    input.explosionType=explosionType;input.attack=attack;
    input.centered=1;input.cell=EXPLOSION_CELL_CENTERED;
    input.mapIndex=map;input.mapX=x;input.mapY=y;input.currentTick=(int)world->gameTick;
    input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=world->party.activeChampionIndex;
    input.creatorProjectileSlot=-1;
    sound.world=world;sound.map=map;sound.x=x;sound.y=y;sound.result=result;sound.context=context;
    sound.soundIndex=explosionType==C000_EXPLOSION_FIREBALL
        ? (attack>80?DM1_SND_STRONG_EXPLOSION:DM1_SND_WEAK_EXPLOSION):DM1_SND_SPELL;
    /* A fresh centered Thing has cell bits0. Runtime centered sentinel FF
     * remains a distinct input field, not native packed Thing cell bits. */
    if(!orch_create_source_explosion_prelink_compat(world,&input,0,
            orch_fuse_hnm_prelink_sound_pc34,&sound,NULL))return 0;
    *outCreated=1;return 1;
}


int F0213_ORCH_CreateFuseHnmWithContext_Compat(
    struct GameWorld_Compat* world,int map,int x,int y,
    struct TickResult_Compat* result,const DM1RuntimeContext_Compat* context,
    int* outCreated)
{
    return F0213_ORCH_CreateCenteredFuseBurstWithContext_Compat(world,map,x,y,
        C003_EXPLOSION_HARM_NON_MATERIAL,255,result,context,outCreated);
}


static int orch_create_explosion_with_fallback_compat(
    struct GameWorld_Compat* world,
    const struct ExplosionCreateInput_Compat* input,
    int c15Cell)
{
    int hasAuthenticatedRawThings = 0;

    if (world && world->things && world->things->loaded &&
        world->dungeon && world->dungeon->loaded &&
        world->things->rawThingData[THING_TYPE_EXPLOSION] &&
        world->things->thingCounts[THING_TYPE_EXPLOSION] > 0 &&
        world->things->explosions &&
        world->things->explosionCount > 0) {
        hasAuthenticatedRawThings = 1;
    }
    if (hasAuthenticatedRawThings) {
        /* A loaded PC34 Thing table is authoritative.  ReDMCSB F0217/F0220
         * always publishes the effect through its C14/C15/C25 owner; making
         * an unowned host explosion here produces the exact false projectile
         * and smoke artifacts seen in HoC when a raw owner is malformed or
         * stale.  Real-data sessions therefore fail closed. */
        return F0887_ORCH_CreateSourceExplosion_Compat(
            world, input, c15Cell);
    }

    /* Unit probes and legacy callers without authenticated raw Thing bytes do
     * not have a source owner to publish. Retain their isolated runtime
     * exercise path, but never allow it to run beside real PC34 data. */
    {
        struct TimelineEvent_Compat adv;
        int slot = -1;
        if (F0821_EXPLOSION_Create_Compat(input, &world->explosions, &slot, &adv)) {
            return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &adv);
        }
    }
    return 0;
}

static int orch_materialize_projectile_tick_explosion_with_target_compat(
    struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile,
    int projectileIndex,
    const struct ProjectileTickResult_Compat* tickResult,
    const struct OrchExplosionBurstTarget_Compat* burstTarget)
{
    struct ExplosionCreateInput_Compat explosionIn;
    int c15Cell;
    int sourceOwnedPotion;

    if (!world || !tickResult || !tickResult->emittedExplosion) return 0;

    if (!dm1_v1_projectile_explosion_create_input_pc34(
            tickResult, (int)world->gameTick, &explosionIn)) {
        return 0;
    }

    sourceOwnedPotion = projectile &&
        (projectile->flags & PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT);
    if (sourceOwnedPotion && world->things && world->things->loaded) {
        if (!orch_validate_f0217_thrown_potion_receipt_compat(
                world, projectile, projectileIndex, tickResult, &explosionIn,
                &c15Cell)) {
            return 0;
        }
    } else {
        /* A centered C15 still has a real square-cell owner in PC34's
         * C25 union.  The runtime-only 0xff sentinel is never exported. */
        c15Cell = explosionIn.centered ? 0 : explosionIn.cell;
    }

    if (world->things && world->things->loaded) {
        return orch_create_source_explosion_prelink_compat(
            world, &explosionIn, c15Cell, NULL, NULL, burstTarget);
    }
    {
        struct TimelineEvent_Compat advanceEvent;
        int explosionSlot = -1;
        if (!F0821_EXPLOSION_Create_Compat(
                &explosionIn, &world->explosions, &explosionSlot,
                &advanceEvent)) {
            return 0;
        }
        return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &advanceEvent);
    }
}

static int orch_materialize_projectile_tick_explosion_compat(
    struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile,
    int projectileIndex,
    const struct ProjectileTickResult_Compat* tickResult)
{
    return orch_materialize_projectile_tick_explosion_with_target_compat(
        world, projectile, projectileIndex, tickResult, NULL);
}

static void orch_sync_live_projectile_c14_f0219_compat(
    struct GameWorld_Compat* world,
    const struct ProjectileInstance_Compat* projectile)
{
    struct DungeonProjectile_Compat* source;
    int projectileIndex;

    if (!world || !projectile || !world->things ||
        !world->things->projectiles) {
        return;
    }
    projectileIndex = projectile->slotIndex;
    if (projectileIndex < 0 ||
        projectileIndex >= world->things->projectileCount) {
        return;
    }

    /* ReDMCSB PROJEXPL.C F0219:687-714 mutates PROJECTILE.KineticEnergy
     * and PROJECTILE.Attack before it relinks and requeues the C49 event.
     * The M10 runtime projection owns those values while the original C14
     * array remains the F0802 save source; keep the decoded source record
     * coherent after a successful flight step.  EVENT index ownership stays
     * with F0802's reconstructed EVENTS/TIMELINE heap because TimelineQueue
     * deliberately has no PC34 slot allocator. */
    source = &world->things->projectiles[projectileIndex];
    source->kineticEnergy = (unsigned char)projectile->kineticEnergy;
    source->attack = (unsigned char)projectile->attack;
}

/* F0214 normally removes a queued C48/C49 by its C14 EventIndex. When the
 * dispatcher has already popped that exact event, F0217 still retires the
 * same C14 owner before F0215 deletes or materializes its associated Thing. */
static int orch_retire_dispatched_projectile_event_owner_compat(
    struct GameWorld_Compat* world,
    int projectileIndex)
{
    struct DungeonProjectile_Compat* source;

    if (!world || !world->things || !world->things->projectiles) return 1;
    if (projectileIndex < 0 || projectileIndex >= world->things->projectileCount) {
        return 0;
    }
    source = &world->things->projectiles[projectileIndex];
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        if (!orch_current_projectile_checkpoint_matches_pc34(world, projectileIndex)) return 0;
        /* F0219 invokes F0217/F0215 directly, never F0214 on the slot
         * already freed by F0239. Keep the original stale EventIndex. */
        world->pc34CurrentProjectileEvent.phase = DM1_CURRENT_PROJECTILE_EVENT_RETIRING;
        return 1;
    }
    source->eventIndex = 0xFFFFu;
    return orch_write_raw_projectile_f0219_compat(world->things, projectileIndex);
}

/* PROJEXPL.C F0232:1575-1592 checks the requested destruction flag,
 * target map's door defense and exactly CLOSED before a delay-zero attack
 * changes the square immediately. F0217:506-507 passes FALSE; F0220:827
 * passes TRUE. Both callers have already drawn their own attack roll. */
static int orch_apply_source_door_attack_f0232_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    int attack, int magicAttack)
{
    static const unsigned char defense[4] = {110, 42, 230, 255};
    const struct DungeonMapDesc_Compat* map;
    const struct DungeonDoor_Compat* door;
    int doorIndex, square, doorSet;
    if (!orch_f0245_f0248_door_source_bound_compat(
            world, mapIndex, mapX, mapY) ||
        !orch_cmd_attack_find_door_on_square_compat(
            world, mapIndex, mapX, mapY, &doorIndex) ||
        !world->dungeon || !world->dungeon->maps || !world->dungeon->tiles ||
        mapIndex < 0 || mapIndex >= world->dungeon->header.mapCount) return 0;
    map = &world->dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= map->width || mapY < 0 || mapY >= map->height ||
        !world->dungeon->tiles[mapIndex].squareData) return 0;
    square = world->dungeon->tiles[mapIndex].squareData[mapX * map->height + mapY];
    if (((square & DUNGEON_SQUARE_MASK_TYPE) >> 5) != DUNGEON_ELEMENT_DOOR) return 0;
    door = &world->things->doors[doorIndex];
    doorSet = door->type ? map->doorSet1 : map->doorSet0;
    if (doorSet < 0 || doorSet >= 4) return 0;
    if ((square & 7) == 4 &&
        (magicAttack ? door->magicDestructible : door->meleeDestructible) &&
        attack >= defense[doorSet])
        return orch_set_door_state_compat(world, mapIndex, mapX, mapY, 5);
    return 1;
}

/* F0217:506-507 calls F0232(FALSE,0) before F0215 cleanup. Native
 * delay zero destroys immediately (:1580-1592); the legacy descriptor
 * remains a queued approximation for callers without source admission. */
static int orch_schedule_projectile_door_impact_followup_compat(
    struct GameWorld_Compat* world,
    const struct ProjectileTickResult_Compat* tickResult,
    int sourceBound,
    struct TickResult_Compat* result)
{
    struct TimelineEvent_Compat event;
    int priority;
    (void)result; /* Native F0232 mutates the square, without a sound. */
    if (!world || !tickResult) return 0;
    if (!tickResult->emittedDoorDestructionEvent &&
        !tickResult->emittedDoorToggleEvent) {
        return 1;
    }
    if (tickResult->outNextTick.kind == TIMELINE_EVENT_INVALID ||
        tickResult->outNextTick.kind == 0) {
        return 0;
    }
    event = tickResult->outNextTick;
    if (sourceBound && tickResult->emittedDoorDestructionEvent) {
        /* F0232 receives FALSE even for a spell projectile: use melee,
         * never MagicDestructible. F0819 already drew the attack roll. */
        return orch_apply_source_door_attack_f0232_compat(world,
            event.mapIndex, event.mapX, event.mapY, event.aux0, 0);
    }
    if (tickResult->emittedDoorToggleEvent) {
        if (!world->dungeon ||
            !DM1_V1_F0268_EventPriority_Compat(
                event.aux1,
                world->dungeon->dm1SensorF0268PriorityByEffect,
                &priority)) return 0;
        event.aux4 = priority;
    }
    return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &event);
}

struct OrchProjectileSourceImpactContext {
    struct GameWorld_Compat* world;
    struct ProjectileInstance_Compat before;
    struct ProjectileInstance_Compat impact;
    DM1_F0216SourceProfilePc34 profile;
    int impactValid;
    int allowFirstMoveGrace;
};

/* PROJEXPL.C F0219:692-744 resolves current hits before decay, solid
 * crossing hits after decay/pre-flip, and intra-door hits on the new cell.
 * Commit that real C14 energy transition before F0216:283-347 reads it;
 * the dispatched C48/C49 owner is still live until F0217's cleanup. */
static int orch_projectile_source_impact_f0216_compat(
    void* opaque, const struct ProjectileInstance_Compat* impact,
    int target, struct RngState_Compat* rng,
    DM1ProjectileImpactReceipt_Compat* out)
{
    struct OrchProjectileSourceImpactContext* context = opaque;
    struct DungeonProjectile_Compat* source;
    struct DungeonProjectile_Compat sourceBefore;
    struct ProjectileInstance_Compat* live;
    DM1_F0216ImpactReceiptPc34 attack;
    const struct ProjectileInstance_Compat* before;
    int index, expectedEnergy, expectedAttack, expectedCell, currentHit;
    if (!context || !context->world || !impact || !rng || !out) return 0;
    memset(out, 0, sizeof(*out));
    before = &context->before;
    index = before->slotIndex;
    if (!context->world->things || !context->world->things->loaded ||
        !context->world->things->projectiles || index < 0 ||
        index >= context->world->things->projectileCount ||
        !orch_validate_raw_projectile_f0219_compat(context->world->things, index) ||
        impact->slotIndex != index || impact->reserved1 != before->reserved1 ||
        impact->mapIndex != before->mapIndex || impact->mapX != before->mapX ||
        impact->mapY != before->mapY || impact->direction != before->direction ||
        before->stepEnergy < 0 ||
        (context->profile != DM1_F0216_SOURCE_PC34 &&
         context->profile != DM1_F0216_SOURCE_LEGACY)) return 0;
    if (F0729_TIMELINE_IsNativePC34_Compat(&context->world->timeline) &&
        !orch_current_projectile_checkpoint_matches_pc34(context->world, index)) return 0;
    source = &context->world->things->projectiles[index];
    if (source->slot != (unsigned short)before->reserved1 ||
        source->kineticEnergy != before->kineticEnergy || source->attack != before->attack)
        return 0;
    currentHit = target == PROJECTILE_RESULT_HIT_CHAMPION ||
        target == PROJECTILE_RESULT_HIT_CREATURE;
    expectedCell = before->cell;
    expectedEnergy = before->kineticEnergy;
    expectedAttack = before->attack;
    if (currentHit) {
        if (before->firstMoveGraceFlag && !context->allowFirstMoveGrace) return 0;
    } else if (target == PROJECTILE_RESULT_HIT_DOOR ||
               target == PROJECTILE_RESULT_HIT_WALL) {
        int crosses = before->cell == before->direction ||
            before->cell == ((before->direction + 1) & 3);
        if (target == PROJECTILE_RESULT_HIT_DOOR) {
            if (crosses) return 0;
            expectedCell = ((before->direction & 1) == (before->cell & 1))
                ? (before->cell - 1) & 3 : (before->cell + 1) & 3;
        } else if (!crosses) return 0;
        if (!before->firstMoveGraceFlag) {
            if (before->kineticEnergy <= before->stepEnergy) return 0;
            expectedEnergy -= before->stepEnergy;
            expectedAttack -= before->attack < before->stepEnergy
                ? before->attack : before->stepEnergy;
        }
    } else return 0;
    if (impact->cell != expectedCell || impact->kineticEnergy != expectedEnergy ||
        impact->attack != expectedAttack || expectedEnergy < 0 || expectedEnergy > 255 ||
        expectedAttack < 0 || expectedAttack > 255) return 0;
    sourceBefore = *source;
    source->kineticEnergy = (unsigned char)expectedEnergy;
    source->attack = (unsigned char)expectedAttack;
    if (!orch_write_raw_projectile_f0219_compat(context->world->things, index)) return 0;
    memset(&attack, 0, sizeof(attack));
    if ((currentHit || (target == PROJECTILE_RESULT_HIT_DOOR &&
             impact->projectileSubtype != PROJECTILE_SUBTYPE_OPEN_DOOR)) &&
        !dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
            context->world->things, source, context->profile, rng, &attack)) {
        *source = sourceBefore;
        (void)orch_write_raw_projectile_f0219_compat(context->world->things, index);
        return 0;
    }
    live = &context->world->projectiles.entries[index];
    live->kineticEnergy = expectedEnergy;
    live->attack = expectedAttack;
    if (F0729_TIMELINE_IsNativePC34_Compat(&context->world->timeline) &&
        !orch_current_projectile_checkpoint_capture_pc34(context->world, index,
            DM1_CURRENT_PROJECTILE_EVENT_POPPED)) return 0;
    out->impactAttack = attack.impactAttack;
    out->poisonAttack = attack.poisonAttack;
    out->attackTypeCode = attack.attackTypeCode;
    context->impact = *impact;
    context->impact.poisonAttack = attack.poisonAttack;
    context->impact.attackTypeCode = attack.attackTypeCode;
    context->impactValid = 1;
    return 1;
}

/* MOVESENS.C F0266:294-307 calls F0217 before deleting the live
 * C14's event. Group coordinates remain the source square; only the
 * projectile/explosion coordinates change for a destination-square hit.
 * Return -1 on invalid ownership, 0 on passage/C48, 1 on consumption,
 * and 2 when F0190 removed the moving group. */
static int orch_process_native_f0266_impact_compat(
    struct GameWorld_Compat* world, struct DungeonGroup_Compat* group,
    int projectileIndex, int groupMapX, int groupMapY, int sourceCell, int skipFirstFlight,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    struct OrchProjectileSourceImpactContext source;
    struct ProjectileInstance_Compat projectile;
    struct ProjectileTickResult_Compat impact;
    struct CellContentDigest_Compat digest;
    const struct CreatureBehaviorProfile_Compat* profile;
    const struct DungeonProjectile_Compat* c14;
    struct DM1_Event_V1 queuedSource;
    struct TimelineEvent_Compat queuedPayload;
    struct DM1ProjectileEventReceiptPc34_Compat* queuedReceipt = NULL;
    int native, registered = 0;
    int retained = 0;
    int creatureIndex;
    if (!world || !group || !runtimeContext || projectileIndex < 0 ||
        projectileIndex >= PROJECTILE_LIST_CAPACITY || sourceCell < 0 || sourceCell > 3 ||
        !F0890g_ORCH_ValidateF0218ImpactOwner_Compat(world, projectileIndex)) return -1;
    native = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
    if (native && (!runtimeContext->projectileSourceProfileBound ||
        runtimeContext->projectileSourceProfile != DM1_F0216_SOURCE_PC34)) return -1;
    creatureIndex = dm1_v1_group_creature_index_for_cell_pc34(group, sourceCell);
    if (creatureIndex < 0) return 0; /* F0217:524: this cell is now empty. */
    c14 = &world->things->projectiles[projectileIndex];
    if (native) {
        if (!F0731_TIMELINE_NativeSlotLookup_Compat(&world->timeline, c14->eventIndex,
                &queuedSource, &queuedPayload)) return -1;
        if (skipFirstFlight && queuedSource.type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS) return 0;
    } else {
        if (c14->eventIndex >= world->timeline.count ||
            world->timeline.events[c14->eventIndex].kind != TIMELINE_EVENT_PROJECTILE_MOVE ||
            world->timeline.events[c14->eventIndex].aux0 != projectileIndex) return -1;
        if (skipFirstFlight && world->timeline.events[c14->eventIndex].aux2 == 48) return 0;
    }
    projectile = world->projectiles.entries[projectileIndex];
    if (!orch_projectile_instance_active_compat(&projectile) ||
        projectile.slotIndex != projectileIndex || (skipFirstFlight && projectile.firstMoveGraceFlag))
        return -1;
    projectile.reserved0 = orch_projectile_associated_icon_index_compat(
        world->things, (unsigned short)projectile.reserved1);
    projectile.reserved2 = orch_projectile_associated_allowed_slots_compat(
        world->things, (unsigned short)projectile.reserved1);
    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, group->creatureType);
    if (!profile) return -1;
    memset(&digest, 0, sizeof(digest));
    digest.sourceMapIndex = digest.destMapIndex = projectile.mapIndex;
    digest.sourceMapX = digest.destMapX = projectile.mapX;
    digest.sourceMapY = digest.destMapY = projectile.mapY;
    digest.destHasCreatureGroup = 1;
    digest.destCreatureType = group->creatureType;
    digest.destCreatureIsNonMaterial = !!(profile->attributes & CREATURE_ATTR_MASK_NON_MATERIAL);
    digest.destCreatureCellMask = 1 << (projectile.cell & 3);
    memset(&source, 0, sizeof(source));
    source.world = world;
    source.before = projectile;
    source.allowFirstMoveGrace = !skipFirstFlight;
    source.profile = (DM1_F0216SourceProfilePc34)runtimeContext->projectileSourceProfile;
    if (native) {
        /* F0218 keeps this EVENT occupied through all F0217/F0215 work.
         * Registration follows read-only admission and precedes F0216 RNG. */
        queuedReceipt = &world->pc34QueuedProjectileImpacts[projectileIndex];
        if (queuedReceipt->phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) return -1;
        memset(queuedReceipt, 0, sizeof(*queuedReceipt));
        queuedReceipt->phase = DM1_QUEUED_PROJECTILE_IMPACT_LINKED;
        queuedReceipt->physicalSlot = c14->eventIndex;
        queuedReceipt->projectileIndex = projectileIndex;
        queuedReceipt->sourceEvent = queuedSource;
        queuedReceipt->eventPayload = queuedPayload;
        registered = 1;
        if (!orch_current_projectile_checkpoint_capture_pc34(world, projectileIndex,
                DM1_QUEUED_PROJECTILE_IMPACT_LINKED)) goto queued_failure;
    }
    memset(&impact, 0, sizeof(impact));
    if (!F0820_PROJECTILE_ResolveCollisionForSource_Compat(
            &projectile, &digest, PROJECTILE_RESULT_HIT_CREATURE,
            world->gameTick, source.profile == DM1_F0216_SOURCE_PC34,
            &world->masterRng, &impact,
            orch_projectile_source_impact_f0216_compat, &source)) goto queued_failure;
    if (!impact.despawn) {
        if (registered) {
            memset(queuedReceipt, 0, sizeof(*queuedReceipt));
            registered = 0;
            if (!orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) goto queued_failure;
        }
        return 0;
    }
    if (!source.impactValid) goto queued_failure;
    if (registered) queuedReceipt->phase = DM1_QUEUED_PROJECTILE_IMPACT_RETIRING;
    world->pc34M10ProjectileDispatchMask |= UINT64_C(1) << projectileIndex;
    world->pc34M10ProjectileDispatchTick = world->gameTick;
    if (impact.emittedCombatAction && impact.outAction.rawAttackValue > 0) {
        /* F0266's intermediary ordinal names a source cell. F0217's
         * current F0176 occupant owns the damage, not its old group slot. */
        impact.outAction.targetMapX = groupMapX;
        impact.outAction.targetMapY = groupMapY;
        impact.outAction.targetCell = sourceCell;
        int applied = orch_apply_projectile_group_action_compat(
            world, &impact.outAction, &source.impact, result);
        if (!applied) goto queued_failure;
        retained = applied == 2;
    }
    if (impact.emittedExplosion) {
        const struct OrchExplosionBurstTarget_Compat target = {groupMapX, groupMapY};
        (void)orch_materialize_projectile_tick_explosion_with_target_compat(
            world, &source.impact, projectileIndex, &impact, &target);
    }
    /* PROJEXPL.C F0217:559-600: physical/Slime impacts request a thud;
     * Black Flame's Fireball branch jumps past both explosion and sound.
     * Poison Bolt has its own PC34 explosion branch even at zero strength. */
    if (!(projectile.projectileCategory == PROJECTILE_CATEGORY_MAGICAL &&
          projectile.projectileSubtype != PROJECTILE_SUBTYPE_SLIME) &&
        !(projectile.flags & PROJECTILE_FLAG_REMOVE_POTION_ON_IMPACT)) {
        int sound = THING_GET_TYPE((unsigned short)projectile.reserved1) ==
            THING_TYPE_WEAPON ? DM1_SND_METALLIC_THUD : DM1_SND_WOODEN_THUD;
        if (!F0064_ORCH_RequestSourceSoundWithContext_Compat(
                world, sound, 1, projectile.mapIndex, projectile.mapX,
                projectile.mapY, result, runtimeContext)) goto queued_failure;
    }
    if (native) {
        /* PROJEXPL.C F0218 calls F0217 (including F0215) before F0214.
         * Preserve the source slot until object movement/sensor callbacks
         * complete, then delete exactly its unchanged queued EVENT. */
        if (!orch_materialize_projectile_associated_thing_compat(
                world, &source.impact, &impact, retained, result) ||
            !orch_delete_projectile_event_f0214_compat(world, projectileIndex) ||
            !F0813_PROJECTILE_Despawn_Compat(&world->projectiles, projectileIndex)) goto queued_failure;
        memset(queuedReceipt, 0, sizeof(*queuedReceipt));
        registered = 0;
        if (!orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) goto queued_failure;
        return group->next == THING_NONE ? 2 : 1;
    }
    /* F0213/C25 and F0190 reactions may have reindexed the live C14 owner. */
    if (!F0890g_ORCH_ValidateF0218ImpactOwner_Compat(world, projectileIndex) ||
        !orch_delete_projectile_event_f0214_compat(world, projectileIndex)) return -1;
    world->things->projectiles[projectileIndex].eventIndex = 0xffffu;
    if (!orch_write_raw_projectile_f0219_compat(world->things, projectileIndex) ||
        !orch_materialize_projectile_associated_thing_compat(
            world, &source.impact, &impact, retained, result)) return -1;
    F0813_PROJECTILE_Despawn_Compat(&world->projectiles, projectileIndex);
    return group->next == THING_NONE ? 2 : 1;

queued_failure:
    if (registered) memset(queuedReceipt, 0, sizeof(*queuedReceipt));
    if (native) world->pc34NativeTimelineFault = 1;
    return -1;
}

/* F0164/F0163 change only list heads, column offsets, square flags and
 * at most the source predecessor/destination tail plus C14.Next. Keep those
 * exact writes transactional; a failed F0163 must not publish a flying C14
 * whose new square never acquired it. No game-data payload is copied. */
static int orch_native_flight_chain_ends_pc34(
    const struct GameWorld_Compat* world, int map, int x, int y,
    unsigned short target, unsigned short* predecessor, unsigned short* tail)
{
    unsigned short cursor, previous = THING_NONE;
    int limit = 0;
    *predecessor = *tail = THING_NONE;
    cursor = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon, world->things, map, x, y);
    if (cursor == THING_NONE) return 1;
    for (int type = 0; type < DUNGEON_THING_TYPE_COUNT; ++type)
        limit += world->things->thingCounts[type];
    for (int step = 0; cursor != THING_ENDOFLIST; ++step) {
        unsigned short next;
        if (cursor == THING_NONE || step >= limit) return 0;
        if (cursor == target) *predecessor = previous;
        *tail = cursor;
        next = F0512_DUNGEON_GetThingNext_Compat(world->things, cursor);
        if (next == cursor) return 0;
        previous = cursor;
        cursor = next;
    }
    return 1;
}

static int orch_native_flight_relink_pc34(
    struct GameWorld_Compat* world,
    const DM1_ProjectileFlightRelinkReceiptPc34* move)
{
    struct { unsigned short thing, next; } links[3];
    struct OrchProjectileReceiptSetPc34 receiptSet;
    unsigned short *saved, ignored, previous, tail;
    unsigned char *sourceSquare, *destinationSquare, sourceByte, destinationByte;
    int heads, columns, ok = 0, faultBefore;
    if (!world || !move || !world->things || !world->dungeon ||
        !world->dungeon->maps || !world->dungeon->tiles ||
        !world->things->squareFirstThings ||
        !world->dungeon->columnsCumulativeSquareFirstThingCount ||
        !move->valid || !move->shouldApply ||
        !orch_current_projectile_checkpoint_matches_pc34(
            world, world->pc34CurrentProjectileEvent.projectileIndex)) return 0;
    heads = world->things->squareFirstThingCount;
    columns = world->dungeon->dungeonColumnCount;
    if (heads <= 0 || heads > 65535 || columns <= 0 || columns > 8192) return 0;
    for (int destination = 0; destination < 2; ++destination) {
        int map = destination ? move->destinationMapIndex : move->sourceMapIndex;
        int x = destination ? move->destinationMapX : move->sourceMapX;
        int y = destination ? move->destinationMapY : move->sourceMapY;
        if (map < 0 || map >= world->dungeon->header.mapCount || x < 0 || y < 0 ||
            x >= world->dungeon->maps[map].width || y >= world->dungeon->maps[map].height ||
            !world->dungeon->tiles[map].squareData) return 0;
    }
    if (!orch_native_flight_chain_ends_pc34(world,
            move->sourceMapIndex, move->sourceMapX, move->sourceMapY,
            move->sourceProjectileThing, &previous, &ignored) ||
        !orch_native_flight_chain_ends_pc34(world,
            move->destinationMapIndex, move->destinationMapX, move->destinationMapY,
            move->sourceProjectileThing, &ignored, &tail)) return 0;
    links[0].thing = move->sourceProjectileThing;
    links[1].thing = previous;
    links[2].thing = tail;
    for (int i = 0; i < 3; ++i)
        links[i].next = links[i].thing == THING_NONE ? THING_NONE :
            F0512_DUNGEON_GetThingNext_Compat(world->things, links[i].thing);
    if (!orch_projectile_receipt_set_snapshot_pc34(world, &receiptSet)) return 0;
    faultBefore = world->pc34NativeTimelineFault;
    saved = malloc(((size_t)heads + (size_t)columns) * sizeof(*saved));
    if (!saved) {
        orch_projectile_receipt_set_dispose_pc34(&receiptSet);
        return 0;
    }
    memcpy(saved, world->things->squareFirstThings, (size_t)heads * sizeof(*saved));
    memcpy(saved + heads, world->dungeon->columnsCumulativeSquareFirstThingCount,
           (size_t)columns * sizeof(*saved));
    sourceSquare = &world->dungeon->tiles[move->sourceMapIndex].squareData[
        move->sourceMapX * world->dungeon->maps[move->sourceMapIndex].height + move->sourceMapY];
    destinationSquare = &world->dungeon->tiles[move->destinationMapIndex].squareData[
        move->destinationMapX * world->dungeon->maps[move->destinationMapIndex].height + move->destinationMapY];
    sourceByte = *sourceSquare;
    destinationByte = *destinationSquare;
    if ((!move->shouldUnlinkSourceSquare || orch_unlink_thing_from_square_compat(world,
            move->sourceMapIndex, move->sourceMapX, move->sourceMapY, move->sourceProjectileThing)) &&
        (!move->shouldLinkDestinationSquare || orch_link_thing_to_square_tail_compat(world,
            move->destinationMapIndex, move->destinationMapX, move->destinationMapY,
            move->destinationProjectileThing))) ok = 1;
    if (!ok) {
        int restored = 1;
        memcpy(world->things->squareFirstThings, saved, (size_t)heads * sizeof(*saved));
        memcpy(world->dungeon->columnsCumulativeSquareFirstThingCount, saved + heads,
               (size_t)columns * sizeof(*saved));
        *sourceSquare = sourceByte;
        *destinationSquare = destinationByte;
        for (int i = 0; i < 3; ++i)
            if (links[i].thing != THING_NONE)
                if (!orch_set_next_thing_compat(world->things, links[i].thing, links[i].next)) restored = 0;
        if (!orch_projectile_receipt_set_restore_pc34(world, &receiptSet)) restored = 0;
        world->pc34NativeTimelineFault = restored ? faultBefore : 1;
    }
    free(saved);
    orch_projectile_receipt_set_dispose_pc34(&receiptSet);
    return ok;
}

static int orch_handle_projectile_move_event_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* event,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    struct ProjectileInstance_Compat* projectile;
    struct ProjectileInstance_Compat projectileForAdvance;
    struct OrchProjectileSourceImpactContext sourceImpact;
    const struct ProjectileInstance_Compat* impactProjectile;
    struct ProjectileInstance_Compat newState;
    struct ProjectileTickResult_Compat tickResult;
    struct CellContentDigest_Compat digest;
    DM1_ProjectileFlightRelinkReceiptPc34 relinkReceipt;
    int projectileIndex;
    int associatedThingMovedToGroup = 0;
    int sourceBound, advanced;

    if (!world || !event) return 0;
    projectileIndex = event->aux0;
    if (projectileIndex < 0 || projectileIndex >= PROJECTILE_LIST_CAPACITY) return 0;
    projectile = &world->projectiles.entries[projectileIndex];
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
        (!orch_current_projectile_checkpoint_matches_pc34(world, projectileIndex) ||
         memcmp(event, &world->pc34CurrentProjectileEvent.eventPayload, sizeof(*event)))) return 0;
    if (projectile->slotIndex < 0 || projectile->reserved3 == 0) return 1;
    if (world->things && !orch_validate_raw_projectile_f0219_compat(
            world->things, projectileIndex)) {
        return 0;
    }
    sourceBound = runtimeContext && runtimeContext->projectileSourceProfileBound &&
        world->things && world->things->loaded &&
        world->things->rawThingData[THING_TYPE_PROJECTILE];
    if (!orch_build_projectile_digest_compat(
            world, projectile, projectileIndex, sourceBound, &digest)) {
        return 0;
    }
    projectileForAdvance = *projectile;
    projectileForAdvance.reserved0 =
        orch_projectile_associated_icon_index_compat(
            world->things, (unsigned short)projectile->reserved1);
    projectileForAdvance.reserved2 =
        orch_projectile_associated_allowed_slots_compat(
            world->things, (unsigned short)projectile->reserved1);

    memset(&sourceImpact, 0, sizeof(sourceImpact));
    if (sourceBound) {
        sourceImpact.world = world;
        sourceImpact.before = *projectile;
        sourceImpact.profile = (DM1_F0216SourceProfilePc34)
            runtimeContext->projectileSourceProfile;
        advanced = F0219_PROJECTILE_ProcessEvents48To49ForSource_Compat(
            &projectileForAdvance, &digest, world->gameTick, world->partyMapIndex,
            sourceImpact.profile == DM1_F0216_SOURCE_PC34,
            &world->masterRng, &newState, &tickResult,
            orch_projectile_source_impact_f0216_compat, &sourceImpact);
    } else advanced = F0219_PROJECTILE_ProcessEvents48To49_Compat(
        &projectileForAdvance, &digest, world->gameTick, &world->masterRng,
        &newState, &tickResult);
    if (!advanced) {
        if (sourceBound) return 0;
        F0813_PROJECTILE_Despawn_Compat(&world->projectiles, projectileIndex);
        return 1;
    }
    /* PROJEXPL.C F0219:755-762 advances the consumed EVENT.Map_Time.
     * Only continued flight uses that clock. F0217's new C10 and F0213's
     * impact effects still use current GameTime, supplied to the solver. */
    if (sourceBound && !tickResult.despawn &&
        tickResult.resultKind == PROJECTILE_RESULT_FLEW &&
        tickResult.outNextTick.kind == TIMELINE_EVENT_PROJECTILE_MOVE) {
        uint32_t stepTicks = tickResult.outNextTick.fireAtTick - world->gameTick;
        tickResult.outNextTick.fireAtTick = event->fireAtTick + stepTicks;
    }
    impactProjectile = sourceImpact.impactValid ? &sourceImpact.impact : projectile;
    if (!tickResult.despawn &&
        !orch_projectile_move_schedule_admissible_f0219_compat(
            world, projectile->slotIndex, &tickResult.outNextTick)) {
        return 0;
    }

    /* F0219 has consumed this C48/C49 slot for the current dispatch pass.
     * Publish the one-frame ownership receipt before either the impact or
     * flight branch mutates the live C14 projection. */
    world->pc34M10ProjectileDispatchMask |= UINT64_C(1) << projectileIndex;
    world->pc34M10ProjectileDispatchTick = world->gameTick;

    if (tickResult.despawn) {
        if (!orch_schedule_projectile_door_impact_followup_compat(
                world, &tickResult, sourceBound, result)) {
            return 0;
        }
        if (!orch_retire_dispatched_projectile_event_owner_compat(
                world, projectileIndex)) {
            return 0;
        }
        if (tickResult.emittedCombatAction &&
            tickResult.outAction.kind == COMBAT_ACTION_APPLY_DAMAGE_CHAMPION) {
            (void)orch_apply_projectile_champion_action_compat(
                world, &tickResult.outAction, impactProjectile, result, runtimeContext);
        }
        if (tickResult.emittedCombatAction &&
            tickResult.outAction.kind == COMBAT_ACTION_APPLY_DAMAGE_GROUP) {
            int groupApplyResult = orch_apply_projectile_group_action_compat(
                world, &tickResult.outAction, impactProjectile, result);
            if (groupApplyResult == 2) {
                associatedThingMovedToGroup = 1;
            }
        }
        if (tickResult.emittedExplosion) {
            (void)orch_materialize_projectile_tick_explosion_compat(
                world, impactProjectile, projectileIndex, &tickResult);
        }
        if (tickResult.resultKind == PROJECTILE_RESULT_HIT_WALL &&
            tickResult.emittedSoundRequest) {
            /* ReDMCSB PROJEXPL.C:F0217 lines 587-600 requests the
             * non-explosion impact thud at the projectile source square.
             * Metallic thud is sound index 0, so resultKind/explosion is
             * the validity gate rather than the sound value. */
            emit(result, EMIT_SOUND_REQUEST, tickResult.emittedSoundCode,
                 projectile->mapX, projectile->mapY, projectile->mapIndex);
        }
        if (tickResult.resultKind == PROJECTILE_RESULT_HIT_DOOR &&
            tickResult.emittedSoundRequest) {
            /* ReDMCSB PROJEXPL.C:F0217 lines 485-508 handle Open Door and
             * door attack side effects, then lines 587-600 request the
             * non-explosion impact thud before deleting the projectile. */
            emit(result, EMIT_SOUND_REQUEST, tickResult.emittedSoundCode,
                 projectile->mapX, projectile->mapY, projectile->mapIndex);
        }
        if (tickResult.resultKind == PROJECTILE_RESULT_HIT_OTHER_PROJECTILE &&
            tickResult.emittedSoundRequest) {
            /* ReDMCSB PROJEXPL.C:F0218 lines 621-638 dispatches F0217 for
             * projectile interactions; F0217 lines 587-600 then requests the
             * ordinary non-explosion impact sound at the projectile square. */
            emit(result, EMIT_SOUND_REQUEST, tickResult.emittedSoundCode,
                 projectile->mapX, projectile->mapY, projectile->mapIndex);
        }
        if (tickResult.resultKind == PROJECTILE_RESULT_HIT_OTHER_PROJECTILE) {
            int otherIndex = orch_find_projectile_collision_peer_compat(
                world, projectile, projectileIndex, &digest);
            if (otherIndex >= 0) {
                struct ProjectileInstance_Compat* other =
                    &world->projectiles.entries[otherIndex];
                struct CellContentDigest_Compat peerDigest = digest;
                struct ProjectileTickResult_Compat peerImpact;
                /* Legacy Phase17 synthetic peer collision, not native
                 * F0218/F0219 behavior. The peer finder above rejects
                 * loaded raw C14 worlds; preserve this host-only paired
                 * despawn without claiming source projectile parity. */
                peerDigest.destMapIndex = other->mapIndex;
                peerDigest.destMapX = other->mapX;
                peerDigest.destMapY = other->mapY;
                peerDigest.destSquareType = digest.sourceSquareType;
                memset(&peerImpact, 0, sizeof(peerImpact));
                if (F0820_PROJECTILE_ResolveCollision_Compat(
                        other, &peerDigest,
                        PROJECTILE_RESULT_HIT_OTHER_PROJECTILE,
                        world->gameTick, &world->masterRng, &peerImpact)) {
                    (void)orch_materialize_projectile_tick_explosion_compat(
                        world, other, otherIndex, &peerImpact);
                    if (peerImpact.emittedSoundRequest) {
                        emit(result, EMIT_SOUND_REQUEST,
                             peerImpact.emittedSoundCode,
                             other->mapX, other->mapY, other->mapIndex);
                    }
                }
                (void)orch_materialize_projectile_associated_thing_compat(
                    world, other, &peerImpact, 0, result);
                /* The runtime projection's slotIndex is the raw C14 owner;
                 * F0214 must consume that owner's EventIndex, never every
                 * C49 that happens to carry otherIndex in aux0. */
                (void)orch_delete_projectile_event_f0214_compat(
                    world, other->slotIndex);
                (void)F0813_PROJECTILE_Despawn_Compat(
                    &world->projectiles, otherIndex);
            }
        }
        /* F0219:743 passes the new hit cell separately from the original
         * ProjectileThing. F0215:258 drops its Slot with that original
         * Thing's cell bits, even for an intra-door hit on the new cell. */
        {
            int materialized = orch_materialize_projectile_associated_thing_compat(
                world, projectile, &tickResult, associatedThingMovedToGroup, result);
            if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) && !materialized) return 0;
        }
        F0813_PROJECTILE_Despawn_Compat(&world->projectiles, projectileIndex);
        if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
            !orch_current_projectile_checkpoint_capture_pc34(world, projectileIndex,
                DM1_CURRENT_PROJECTILE_EVENT_CONSUMED)) return 0;
        return 1;
    }

    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
        !orch_current_projectile_checkpoint_matches_pc34(world, projectileIndex)) return 0;
    memset(&relinkReceipt, 0, sizeof(relinkReceipt));
    if (!dm1_v1_projectile_flight_relink_receipt_f0219_pc34(
            projectile, &newState, &tickResult, &relinkReceipt) ||
        !relinkReceipt.valid || !relinkReceipt.shouldApply) {
        return 0;
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        /* -1 identifies this fully rolled-back list transition. F0887 may
         * restore the popped EVENT only if owner/queue snapshots still agree. */
        if (!orch_native_flight_relink_pc34(world, &relinkReceipt)) return -1;
    } else {
    if (relinkReceipt.shouldUnlinkSourceSquare) {
        (void)orch_unlink_thing_from_square_compat(
            world,
            relinkReceipt.sourceMapIndex,
            relinkReceipt.sourceMapX,
            relinkReceipt.sourceMapY,
            relinkReceipt.sourceProjectileThing);
    }
    if (relinkReceipt.shouldLinkDestinationSquare) {
        (void)orch_link_thing_to_square_tail_compat(
            world,
            relinkReceipt.destinationMapIndex,
            relinkReceipt.destinationMapX,
            relinkReceipt.destinationMapY,
            relinkReceipt.destinationProjectileThing);
    }
    }
    if (relinkReceipt.shouldWriteProjectileState) {
        /* ReDMCSB PROJEXPL.C:F0219 lines 735-762 commits the live
         * projectile's moved cell/square/direction/energy fields before
         * requeueing its C48/C49 move event.  The field set is now selected
         * by the DM1 flight relink receipt rather than by this M10 adapter. */
        *projectile = newState;
        projectile->scheduledAtTick = (int)tickResult.outNextTick.fireAtTick;
        if (world->things && world->things->projectiles &&
            projectileIndex >= 0 && projectileIndex < world->things->projectileCount) {
            world->things->projectiles[projectileIndex].kineticEnergy =
                (unsigned char)newState.kineticEnergy;
            world->things->projectiles[projectileIndex].attack =
                (unsigned char)newState.attack;
            if (!orch_write_raw_projectile_f0219_compat(
                    world->things, projectileIndex)) {
                return 0;
            }
        }
    }
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
        !orch_current_projectile_checkpoint_capture_pc34(world, projectileIndex,
            DM1_CURRENT_PROJECTILE_EVENT_POPPED)) return 0;
    if (relinkReceipt.shouldScheduleNextMove) {
        if (!orch_schedule_projectile_move_f0219_compat(
                world, projectile->slotIndex, &tickResult.outNextTick)) {
            return 0;
        }
    }
    return 1;
}

static int orch_apply_projectile_champion_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    const struct ProjectileInstance_Compat* projectile,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    struct CombatantChampionSnapshot_Compat defender;
    struct ChampionState_Compat* champion;
    int championIndex;
    DM1_ProjectileChampionImpactPlanPc34 impactPlan;
    DM1_ProjectileChampionDamageApplyPlanPc34 damagePlan;

    if (!world || !action) return 0;
    if (!dm1_v1_projectile_champion_action_plan_pc34(
            projectile, action, 1, &impactPlan) ||
        !impactPlan.handled) {
        return 0;
    }
    if (impactPlan.rawAttackValue <= 0) return 0;
    championIndex = impactPlan.championIndex;
    if (projectile && world->things && world->things->loaded &&
        world->things->rawThingData[THING_TYPE_PROJECTILE]) {
        int i;
        /* PROJEXPL.C F0217:509-514 calls F0285: a dungeon cell is
         * not a champion roster index after formation changes. */
        championIndex = -1;
        for (i = 0; i < world->party.championCount && i < CHAMPION_MAX_PARTY; ++i) {
            if (world->party.champions[i].present &&
                world->party.champions[i].hp.current > 0 &&
                world->party.champions[i].cell == (projectile->cell & 3)) {
                championIndex = i;
                break;
            }
        }
        impactPlan.championIndex = championIndex;
        impactPlan.impactCell = projectile->cell & 3;
    }
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champion = &world->party.champions[championIndex];
    if (!champion->present || champion->hp.current == 0) return 0;

    if (projectile && world->things && world->things->loaded &&
        world->things->rawThingData[THING_TYPE_PROJECTILE]) {
        DM1ChampionDamageResult_Compat damage;
        struct CombatResult_Compat staged;
        int candidate = runtimeContext ? runtimeContext->candidateChampionOrdinal : 0;
        /* PROJEXPL.C F0217:557-558 uses native HEAD|TORSO, calls F0321
         * before the poison coin, and passes the raw projectile poison
         * attack to F0322 (unlike F0230's Vitality-adjusted creature bite). */
        if (!orch_resolve_champion_damage_f0321_source_compat(world,
                championIndex, impactPlan.rawAttackValue, 0x000c,
                impactPlan.attackTypeCode, candidate, &world->masterRng,
                &damage)) return 0;
        if (damage.damage <= 0) return 1;
        memset(&staged, 0, sizeof(staged));
        staged.outcome = COMBAT_OUTCOME_HIT_DAMAGE;
        staged.damageApplied = damage.damage;
        staged.woundMaskAdded = damage.wounds;
        orch_stage_champion_combat_silent_compat(world, championIndex,
            impactPlan.impactCell, &staged);
        if (damage.wakeFromRest) {
            world->partyIsResting = 0;
            world->lifecycle.rest.isResting = 0;
        }
        if (projectile->poisonAttack &&
            F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2))
            return F0322_ORCH_PoisonChampionWithContext_Compat(world,
                championIndex, (uint16_t)projectile->poisonAttack, result,
                runtimeContext);
        return 1;
    }

    if (!orch_build_defender_champion_snapshot_compat(
            world, championIndex, impactPlan.attackTypeCode, &defender) ||
        !dm1_v1_projectile_champion_damage_apply_pc34(
            &impactPlan, &defender, &world->masterRng, champion,
            &damagePlan)) {
        return 0;
    }
    if (damagePlan.scaledAttack <= 0) {
        return 1;
    }
    if (damagePlan.killed) {
        emit(result, EMIT_CHAMPION_DOWN, championIndex, 0, 0, 0);
    }

    if (!damagePlan.killed && projectile && projectile->poisonAttack > 0) {
        DM1_ProjectileChampionPoisonApplyPlanPc34 poisonApply;

        if (!dm1_v1_projectile_champion_poison_apply_pc34(
                &impactPlan, projectile, damagePlan.damage.damageApplied,
                F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2),
                world->gameTick, impactPlan.impactMapIndex,
                impactPlan.impactMapX, impactPlan.impactMapY,
                champion, &poisonApply)) {
            return 0;
        }
        if (!poisonApply.shouldApply) {
            return 1;
        }
        if (poisonApply.schedulePoisonEvent) {
            int nextPoisonEventCount = 0;
            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &poisonApply.poisonEvent);
            if (!dm1_v1_projectile_champion_poison_event_count_after_pc34(
                    &poisonApply,
                    world->lifecycle.champions[championIndex].poisonEventCount,
                    &nextPoisonEventCount)) {
                return 0;
            }
            world->lifecycle.champions[championIndex].poisonEventCount =
                (uint8_t)nextPoisonEventCount;
        }
        if (poisonApply.championDown) {
            emit(result, EMIT_CHAMPION_DOWN, championIndex, 0, 0, 0);
        }
    }
    return 1;
}

static int orch_find_group_creature_index_for_cell_compat(
    const struct DungeonGroup_Compat* group,
    int targetCell)
{
    int i;

    if (!group) return -1;
    if (group->cells == 0xFFu) {
        return group->health[0] ? 0 : -1;
    }
    for (i = 0; i <= (int)group->count && i < 4; ++i) {
        if (group->health[i] == 0) continue;
        if (orch_group_creature_cell_compat(group, i) == (targetCell & 3)) {
            return i;
        }
    }
    return -1;
}

static int orch_maybe_attach_projectile_weapon_to_group_slot_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const struct ProjectileInstance_Compat* projectile,
    int damageOutcome)
{
    const struct CreatureBehaviorProfile_Compat* profile;
    DM1_ProjectileGroupSlotMaterializationPlanPc34 plan;
    DM1_ProjectileGroupSlotAttachReceiptPc34 attachReceipt;
    unsigned short chainThings[64];
    unsigned short associatedThing;
    unsigned short current;
    int chainCount = 0;
    int weaponIndex;
    int weaponType;

    if (!world || !group || !projectile || !world->things) return 0;

    associatedThing = (unsigned short)projectile->reserved1;
    if (associatedThing == THING_NONE || associatedThing == THING_ENDOFLIST) return 0;
    if (THING_GET_TYPE(associatedThing) != THING_TYPE_WEAPON) return 0;

    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, (int)group->creatureType);

    weaponIndex = THING_GET_INDEX(associatedThing);
    if (!world->things->weapons ||
        weaponIndex < 0 ||
        weaponIndex >= world->things->weaponCount) {
        return 0;
    }
    weaponType = (int)world->things->weapons[weaponIndex].type;
    memset(&plan, 0, sizeof(plan));
    if (!dm1_v1_projectile_group_slot_materialization_plan_pc34(
            projectile, damageOutcome,
            profile ? profile->attributes : 0,
            weaponType, &plan) ||
        !plan.valid || !plan.shouldAttachToGroupSlot) {
        return 0;
    }

    /* ReDMCSB PROJEXPL.C:F0217 lines 540-553 selects GROUP.Slot as the
     * projectile-delete target for non-exploding sharp weapon projectiles
     * that survive impact against KEEP_THROWN_SHARP_WEAPONS creatures.
     * F0215 lines 248-256 then uses DUNGEON.C:F0163 lines 1798-1837:
     * empty possession lists get the thrown weapon as head; existing lists
     * keep their head and append the thrown weapon at the tail. */
    current = group->slot;
    while (current != THING_NONE &&
           current != THING_ENDOFLIST &&
           chainCount < (int)(sizeof(chainThings) / sizeof(chainThings[0]))) {
        chainThings[chainCount++] = current;
        current = orch_next_thing_compat(world->things, current);
    }
    if (chainCount < (int)(sizeof(chainThings) / sizeof(chainThings[0]))) {
        chainThings[chainCount++] = current;
    }

    memset(&attachReceipt, 0, sizeof(attachReceipt));
    if (!dm1_v1_projectile_group_slot_attach_receipt_f0215_pc34(
            associatedThing, group->slot, chainThings, chainCount,
            &attachReceipt) ||
        !attachReceipt.valid ||
        !attachReceipt.shouldSetAssociatedNextEnd ||
        attachReceipt.chainOverflow ||
        !orch_set_next_thing_compat(
            world->things, attachReceipt.associatedThing,
            THING_ENDOFLIST)) {
        return 0;
    }
    if (attachReceipt.shouldSetGroupSlotHead) {
        group->slot = attachReceipt.associatedThing;
        return 1;
    }
    if (attachReceipt.shouldAppendAfterTail && attachReceipt.foundTail) {
        return orch_set_next_thing_compat(
            world->things, attachReceipt.tailThing,
            attachReceipt.associatedThing);
    }
    return 0;
}

static int orch_apply_projectile_group_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    const struct ProjectileInstance_Compat* projectile,
    struct TickResult_Compat* result)
{
    struct DungeonGroup_Compat* group;
    struct CombatantCreatureSnapshot_Compat creatureSnapshot;
    int groupIndex = -1;
    int creatureIndex;
    int killedCell;
    int originalCreatureType;
    int originalGroupCount;
    int associatedThingMovedToGroup = 0;
    int creatureAttributes = 0;
    int associatedWeaponType = -1;
    DM1_ProjectileCreatureActionPlanPc34 actionPlan;
    DM1_ProjectileCreatureActionApplyPlanPc34 applyPlan;
    DM1_ProjectileCreatureImpactAftermathPc34 aftermath;
    DM1_MeleeF0231AftermathInputPc34 f0231AftermathIn;
    DM1_MeleeF0231AftermathPlanPc34 f0231AftermathPlan;
    DM1_MeleeF0231AftermathApplyPlanPc34 f0231ApplyPlan;
    DM1_MeleeF0190KilledAllAfterplayReceiptPc34 killedAllAfterplay;

    if (!world || !action || !world->things || !world->things->groups) return 0;
    if (action->kind != COMBAT_ACTION_APPLY_DAMAGE_GROUP) return 0;
    if (action->rawAttackValue <= 0) return 0;
    if (!orch_cmd_attack_find_group_on_square_compat(
            world, action->targetMapIndex, action->targetMapX,
            action->targetMapY, &groupIndex)) {
        return 0;
    }
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    group = &world->things->groups[groupIndex];
    originalCreatureType = (int)group->creatureType;
    associatedWeaponType =
        orch_projectile_associated_weapon_type_compat(world, projectile);
    {
        const struct CreatureBehaviorProfile_Compat* profile =
            F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, originalCreatureType);
        if (profile) creatureAttributes = profile->attributes;
    }
    memset(&actionPlan, 0, sizeof(actionPlan));
    if (!dm1_v1_projectile_creature_action_plan_pc34(
            projectile, action, group, creatureAttributes, &actionPlan) ||
        !actionPlan.handled) {
        return 0;
    }
    if (actionPlan.blockedByNonMaterial) {
        return 1;
    }
    if (actionPlan.healsBlackFlame) {
        group->health[actionPlan.slotIndex] =
            (unsigned short)actionPlan.newHealth;
        orch_write_raw_group_compat(world->things, groupIndex);
        return 1;
    }
    if (!actionPlan.shouldApplyDamage || actionPlan.slotIndex < 0) {
        return 0;
    }
    creatureIndex = actionPlan.slotIndex;
    killedCell = actionPlan.killedCell;
    originalGroupCount = actionPlan.originalGroupCount;
    memset(&creatureSnapshot, 0, sizeof(creatureSnapshot));
    if (!F0888_ORCH_GetCreatureSnapshot_Compat(
            world, groupIndex, creatureIndex, 0, &creatureSnapshot)) {
        const struct CreatureBehaviorProfile_Compat* profile =
            F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, originalCreatureType);
        creatureSnapshot.creatureType = originalCreatureType;
        if (profile) {
            creatureSnapshot.attributes = profile->attributes;
            creatureSnapshot.properties = profile->properties;
        }
    }

    if (!dm1_v1_projectile_creature_action_apply_pc34(
            &actionPlan, group, &applyPlan) ||
        !applyPlan.handled) {
        return 0;
    }
    if (applyPlan.outcomeCode == COMBAT_OUTCOME_KILLED_SOME_CREATURES) {
        int activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        if (activeIndex >= 0) {
            struct CreatureAIState_Compat* ai = &world->creatureAI[activeIndex];
            unsigned int directions = activeIndex < world->pc34ActiveGroupSourceCount
                ? world->pc34ActiveGroupDirections[activeIndex] : ai->groupDirection;
            int i;
            /* GROUP.C F0190:892-899 shifts directions and aspects with
             * surviving HP/cells before any later behavior consumes them. */
            for (i = creatureIndex; i < originalGroupCount; ++i) {
                unsigned int value = (directions >> ((i + 1) * 2)) & 3u;
                directions = (directions & ~(3u << (i * 2))) | (value << (i * 2));
                ai->aspect[i] = ai->aspect[i + 1];
            }
            ai->groupDirection = (int)directions;
            if (activeIndex < world->pc34ActiveGroupSourceCount)
                world->pc34ActiveGroupDirections[activeIndex] = (unsigned char)directions;
            group->direction = directions & 3u;
        }
    }
    memset(&aftermath, 0, sizeof(aftermath));
    if (!dm1_v1_projectile_creature_action_aftermath_pc34(
            &actionPlan, projectile, creatureAttributes, (int)group->behavior,
            applyPlan.outcomeCode, associatedWeaponType, &aftermath)) {
        return 0;
    }
    if (applyPlan.outcomeCode == COMBAT_OUTCOME_KILLED_SOME_CREATURES ||
        applyPlan.outcomeCode == COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
        memset(&f0231AftermathIn, 0, sizeof(f0231AftermathIn));
        memset(&f0231AftermathPlan, 0, sizeof(f0231AftermathPlan));
        memset(&f0231ApplyPlan, 0, sizeof(f0231ApplyPlan));
        f0231AftermathIn.groupIndex = groupIndex;
        f0231AftermathIn.creatureIndex = creatureIndex;
        f0231AftermathIn.creatureType = originalCreatureType;
        f0231AftermathIn.creatureAttributes = creatureSnapshot.attributes;
        f0231AftermathIn.creatureProperties = creatureSnapshot.properties;
        f0231AftermathIn.groupBehavior = (int)group->behavior;
        f0231AftermathIn.originalGroupCount = originalGroupCount;
        f0231AftermathIn.partyMapIndex = world->partyMapIndex;
        f0231AftermathIn.partyMapX = world->party.mapX;
        f0231AftermathIn.partyMapY = world->party.mapY;
        f0231AftermathIn.targetMapIndex = action->targetMapIndex;
        f0231AftermathIn.targetMapX = action->targetMapX;
        f0231AftermathIn.targetMapY = action->targetMapY;
        f0231AftermathIn.currentTick = world->gameTick;
        f0231AftermathIn.killedCell = killedCell;
        f0231AftermathIn.damageOutcome = applyPlan.outcomeCode;
        f0231AftermathIn.fallbackCombatOutcome = applyPlan.outcomeCode;
        (void)dm1_v1_melee_aftermath_plan_f0231_pc34(
            &f0231AftermathIn, &f0231AftermathPlan);
        (void)dm1_v1_melee_aftermath_apply_plan_f0231_pc34(
            &f0231AftermathPlan, &f0231ApplyPlan);
        memset(&killedAllAfterplay, 0, sizeof(killedAllAfterplay));
        (void)dm1_v1_melee_killed_all_afterplay_receipt_f0190_pc34(
            &f0231ApplyPlan, &killedAllAfterplay);
        if (f0231ApplyPlan.shouldApplyMutationDispatch) {
            (void)orch_cmd_attack_apply_f0190_mutation_dispatch_compat(
                world, group, &f0231ApplyPlan.mutationDispatchPlan, result);
        }
        if (killedAllAfterplay.shouldPresentSourceSmoke) {
            (void)orch_create_explosion_with_fallback_compat(
                world, &killedAllAfterplay.sourceSmokeCreateInput,
                killedAllAfterplay.sourceSmokeCreateInput.centered ? 0 :
                killedAllAfterplay.sourceSmokeCreateInput.cell);
        } else if (f0231ApplyPlan.shouldCreateDeathSmoke) {
            (void)orch_create_explosion_with_fallback_compat(
                world, &f0231ApplyPlan.smokeCreateInput,
                f0231ApplyPlan.smokeCreateInput.centered ? 0 :
                f0231ApplyPlan.smokeCreateInput.cell);
        }
        if (f0231ApplyPlan.shouldEmitKillNotify) {
            emit(result, EMIT_KILL_NOTIFY,
                 f0231ApplyPlan.killNotifyGroupIndex,
                 f0231ApplyPlan.killNotifyCreatureIndex,
                 f0231ApplyPlan.killNotifyOutcome,
                 f0231ApplyPlan.killNotifyCreatureType);
        }
        if (applyPlan.outcomeCode != COMBAT_OUTCOME_KILLED_ALL_CREATURES &&
            aftermath.scheduleReaction) {
            orch_schedule_group_reaction_compat(
                world, groupIndex, group, action,
                DM1_CM2_REACTION_HIT_BY_PROJECTILE);
        }
    } else {
        if (aftermath.keepSharpWeaponInGroup) {
            if (orch_maybe_attach_projectile_weapon_to_group_slot_compat(
                    world, group, projectile, applyPlan.outcomeCode)) {
                associatedThingMovedToGroup = 1;
            }
        }
        if (aftermath.scheduleReaction) {
            orch_schedule_group_reaction_compat(
                world, groupIndex, group, action,
                DM1_CM2_REACTION_HIT_BY_PROJECTILE);
        }
    }
    /* ReDMCSB GROUP.C:F0190 lines 892-917 mutates the live group record
     * after projectile damage: surviving groups carry compacted HP/cells and
     * all-kill groups are unlinked.  Mirror those decoded changes into the
     * raw DUNGEON.DAT record used by save/export and later raw inspections. */
    if (applyPlan.outcomeCode != COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
        int activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        /* GROUP.C F0190:892-904 compacts surviving cells. Keep the
         * normalized active mirror consumed by map removal in sync. */
        if (activeIndex >= 0) world->creatureAI[activeIndex].groupCells = group->cells;
    }
    orch_write_raw_group_compat(world->things, groupIndex);
    return associatedThingMovedToGroup ? 2 : 1;
}

static void orch_schedule_group_reaction_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    const struct DungeonGroup_Compat* group,
    const struct CombatAction_Compat* action,
    int reactionKind)
{
    int activeIndex;
    int ticksSinceLastMove = 0;
    const struct CreatureBehaviorProfile_Compat* profile;
    struct DM1GroupBehaviorContext_Compat ctx;
    struct DM1ActiveGroup_Compat activeGroup;
    struct DM1BehaviorResult_Compat behavior;
    struct DM1BehaviorReactionSchedulePlan_Compat schedulePlan;
    struct TimelineEvent_Compat reaction;

    if (!world || !group || !action || groupIndex < 0) return;

    activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, (int)group->creatureType);

    memset(&ctx, 0, sizeof(ctx));
    memset(&activeGroup, 0, sizeof(activeGroup));
    memset(&behavior, 0, sizeof(behavior));
    memset(&schedulePlan, 0, sizeof(schedulePlan));

    ctx.currentMapIndex = action->targetMapIndex;
    ctx.currentGroupMapX = action->targetMapX;
    ctx.currentGroupMapY = action->targetMapY;
    ctx.partyMapIndex = world->party.mapIndex;
    ctx.partyMapX = world->party.mapX;
    ctx.partyMapY = world->party.mapY;
    ctx.partyChampionCount = world->party.championCount;
    ctx.creatureType = (int)group->creatureType;
    ctx.groupBehavior = (activeIndex >= 0)
        ? orch_ai_state_to_dm1_behavior_compat(world->creatureAI[activeIndex].stateKind)
        : (int)group->behavior;
    ctx.creatureCount = group->count;
    ctx.movementTicks = profile ? profile->movementTicks : 1;
    if (ctx.movementTicks < 1) ctx.movementTicks = 1;
    if (activeIndex >= 0 && world->creatureAI[activeIndex].lastSeenPartyTick >= 0) {
        ticksSinceLastMove = (int)world->gameTick -
            world->creatureAI[activeIndex].lastSeenPartyTick;
        if (ticksSinceLastMove < 0) ticksSinceLastMove = 0;
    }
    ctx.ticksSinceLastMove = ticksSinceLastMove;
    ctx.currentTickLow = (int)world->gameTick;
    ctx.eventType = reactionKind;
    ctx.eventTicks = (int)world->gameTick;

    activeGroup.groupThingIndex = groupIndex;
    activeGroup.cells = group->cells;
    activeGroup.directions = (activeIndex >= 0)
        ? orch_active_group_directions_compat(&world->creatureAI[activeIndex], group)
        : orch_pack_group_directions_compat(group->direction, (int)group->count);
    activeGroup.lastMoveTime = (activeIndex >= 0)
        ? world->creatureAI[activeIndex].lastSeenPartyTick : 0;
    activeGroup.priorMapX = action->targetMapX;
    activeGroup.priorMapY = action->targetMapY;
    if (F0209_DM1_GROUP_ReadHistory_Compat(world, groupIndex, &activeGroup)) {
        /* GROUP.C:1955-1957 subtracts byte-shaped LastMoveTime. */
        ctx.ticksSinceLastMove = (int)(uint8_t)(
            (uint8_t)world->gameTick - (uint8_t)activeGroup.lastMoveTime);
    }

    /* ReDMCSB GROUP.C:F0209 creates a concrete C29-C31 reaction from the
     * source event kind.  Projectile impacts pass CM2; F0241 door hazards
     * pass CM3 after F0191 leaves a survivor. */
    if (!F0810_DM1_GROUP_DispatchBehavior_Compat(
            &ctx, &activeGroup, &world->masterRng, &behavior)) {
        return;
    }
    if (!F0810c_DM1_GROUP_PlanReactionSchedule_Compat(
            &behavior, groupIndex, (int)group->creatureType,
            action->targetMapIndex, action->targetMapX, action->targetMapY,
            world->gameTick, &schedulePlan) ||
        !schedulePlan.shouldSchedule) {
        return;
    }

    memset(&reaction, 0, sizeof(reaction));
    reaction.kind = TIMELINE_EVENT_CREATURE_REACTION;
    reaction.fireAtTick = schedulePlan.fireAtTick;
    reaction.mapIndex = schedulePlan.mapIndex;
    reaction.mapX = schedulePlan.mapX;
    reaction.mapY = schedulePlan.mapY;
    reaction.aux0 = schedulePlan.groupIndex;
    reaction.aux1 = schedulePlan.creatureType;
    reaction.aux2 = schedulePlan.eventType;
    if (reaction.aux2 == DM1_EVENT_REACTION_DANGER_ON_SQUARE) {
        struct DM1CreatureInfo_Compat sourceInfo;
        /* GROUP.C F0209:1972-1978 documents BUG0_68: generated reaction
         * C.Ticks is uninitialized in the original. Preserve Firestaff's
         * existing defined zero, explicitly native rather than the absolute
         * fireAtTick fallback used by legacy synthetic event records. */
        reaction.aux3 = 0;
        reaction.aux4 = 0x100;
        if (F0890d_ORCH_GetCreatureInfoForWorld_Compat(
                world, group->creatureType, &sourceInfo) &&
            sourceInfo.movementTicks >= 0 && sourceInfo.movementTicks <= 255) {
            /* GROUP.C:1919 keeps the source EVENT priority even though
             * F0209:1959 normalizes immobile movement for delay arithmetic. */
            reaction.aux4 |= TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                             (255 - sourceInfo.movementTicks);
        }
    }
    (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &reaction);
}

static int orch_build_explosion_digest_compat(
    const struct GameWorld_Compat* world,
    const struct ExplosionInstance_Compat* explosion,
    struct CellContentDigest_Compat* out)
{
    unsigned char square = 0;
    int hasSquare;
    int i;
    int groupIndex = -1;

    if (!world || !explosion || !out) return 0;
    memset(out, 0, sizeof(*out));
    out->sourceMapIndex = explosion->mapIndex;
    out->sourceMapX = explosion->mapX;
    out->sourceMapY = explosion->mapY;
    out->destMapIndex = explosion->mapIndex;
    out->destMapX = explosion->mapX;
    out->destMapY = explosion->mapY;
    out->destTeleporterNewDirection = -1;

    hasSquare = orch_read_square_byte_compat(
        world->dungeon, explosion->mapIndex, explosion->mapX,
        explosion->mapY, &square);
    if (!hasSquare) {
        out->sourceSquareType = PROJECTILE_ELEMENT_WALL;
        out->destSquareType = PROJECTILE_ELEMENT_WALL;
        out->destDoorState = PROJECTILE_DOOR_STATE_NONE;
        out->destIsMapBoundary = 1;
        return 1;
    }

    out->sourceSquareType = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    out->destSquareType = out->sourceSquareType;
    if (out->destSquareType == PROJECTILE_ELEMENT_DOOR) {
        int doorState = square & 0x07;
        if (doorState == 0) {
            out->destDoorState = PROJECTILE_DOOR_STATE_OPEN;
        } else if (doorState <= 4) {
            out->destDoorState = doorState;
        } else if (doorState == 5) {
            out->destDoorState = PROJECTILE_DOOR_STATE_DESTROYED;
        } else {
            out->destDoorState = PROJECTILE_DOOR_STATE_NONE;
        }
    } else {
        out->destDoorState = PROJECTILE_DOOR_STATE_NONE;
    }

    if (world->party.mapIndex == explosion->mapIndex &&
        world->party.mapX == explosion->mapX &&
        world->party.mapY == explosion->mapY) {
        out->destHasChampion = 1;
        out->destPartyDirection = world->party.direction & 3;
        out->destChampionCellMask = 0x0F;
    }

    /* ReDMCSB PROJEXPL.C F0220 resolves the creature group on the impact
     * square.  The active-AI list is only a scheduling cache: off-party
     * groups still occupy their source C04 square and must receive the C25
     * effect.  Preserve the AI fallback for isolated worlds without decoded
     * Dungeon Things, but prefer the authoritative floor chain whenever it
     * is available. */
    if (orch_cmd_attack_find_group_on_square_compat(
            world, explosion->mapIndex, explosion->mapX,
            explosion->mapY, &groupIndex) &&
        groupIndex >= 0 && groupIndex < world->things->groupCount &&
        world->things->groups) {
        const struct DungeonGroup_Compat* group =
            &world->things->groups[groupIndex];
        struct DM1CreatureInfo_Compat info;
        out->destHasCreatureGroup = 1;
        out->destCreatureType = group->creatureType;
        out->destCreatureCellMask = 0x0F;
        if (F0890d_ORCH_GetCreatureInfoForWorld_Compat(
                world, group->creatureType, &info)) {
            out->destCreatureIsNonMaterial =
                (info.attributes & CREATURE_ATTR_MASK_NON_MATERIAL) != 0;
        }
        return 1;
    }

    for (i = 0; i < world->creatureAICount &&
                i < GAMEWORLD_CREATURE_AI_CAPACITY; ++i) {
        const struct CreatureAIState_Compat* ai = &world->creatureAI[i];
        if (ai->groupMapIndex == explosion->mapIndex &&
            ai->groupMapX == explosion->mapX &&
            ai->groupMapY == explosion->mapY) {
            const struct CreatureBehaviorProfile_Compat* profile =
                F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, ai->creatureType);
            out->destHasCreatureGroup = 1;
            out->destCreatureType = ai->creatureType;
            out->destCreatureCellMask = 0x0F;
            out->destCreatureIsNonMaterial =
                profile &&
                ((profile->attributes & CREATURE_ATTR_MASK_NON_MATERIAL) != 0);
            break;
        }
    }
    return 1;
}

static int orch_apply_door_group_damage_f0191_compat(
    struct GameWorld_Compat* world, int groupIndex, int mapIndex,
    int mapX, int mapY, int attack, int* outKilledAll,
    struct TickResult_Compat* result);
static int orch_apply_explosion_group_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    struct TickResult_Compat* result);

static int orch_apply_explosion_party_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    struct TickResult_Compat* result);

static int orch_apply_initial_explosion_burst_compat(
    struct GameWorld_Compat* world,
    const struct ExplosionInstance_Compat* explosion,
    const struct OrchExplosionBurstTarget_Compat* target)
{
    struct ExplosionInstance_Compat burstExplosion;
    struct CellContentDigest_Compat digest;
    struct ExplosionTickResult_Compat burst;
    struct DM1CreatureInfo_Compat info;
    int groupIndex = -1;
    int resistance = 0;
    if (explosion->explosionType != C000_EXPLOSION_FIREBALL &&
        explosion->explosionType != C002_EXPLOSION_LIGHTNING_BOLT) return 1;
    /* Select damage coordinates on a local projection only. The published
     * C15, its fingerprint and C25 retain the real projectile square. */
    if (target) {
        burstExplosion = *explosion;
        burstExplosion.mapX = target->mapX;
        burstExplosion.mapY = target->mapY;
        explosion = &burstExplosion;
    }
    if (!orch_build_explosion_digest_compat(world, explosion, &digest)) return 0;
    /* F0175 reads the burst target's GROUP, including inactive groups;
     * the active AI list is not an authoritative inventory of occupants. */
    digest.destHasCreatureGroup = orch_cmd_attack_find_group_on_square_compat(
        world, explosion->mapIndex, explosion->mapX, explosion->mapY,
        &groupIndex);
    if (!digest.destHasChampion && digest.destHasCreatureGroup) {
        if (!world->things || groupIndex < 0 || groupIndex >= world->things->groupCount ||
            !F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,
                world->things->groups[groupIndex].creatureType, &info)) return 0;
        resistance = (info.resistances >> 4) & 15;
        digest.destCreatureIsNonMaterial = (info.attributes & 0x0040) != 0;
    }
    if (!F0213_EXPLOSION_ComputeInitialBurst_Compat(explosion, &digest,
            resistance, &world->masterRng, &burst)) return 0;
    if (burst.emittedCombatActionPartyCount)
        (void)orch_apply_explosion_party_action_compat(world, &burst.outActionParty, NULL);
    if (burst.emittedCombatActionGroupCount)
        (void)orch_apply_explosion_group_action_compat(
            world, &burst.outActionGroup, NULL);
    return 1;
}

static int orch_handle_explosion_advance_event_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* event,
    struct TickResult_Compat* result)
{
    struct ExplosionInstance_Compat* explosion;
    struct ExplosionInstance_Compat newState;
    struct ExplosionTickResult_Compat tickResult;
    struct CellContentDigest_Compat digest;
    int explosionSlot, nativeC25;
    struct RngState_Compat stagedRng;
    unsigned short sourceThing = THING_NONE;

    if (!world || !event) return 0;
    if (world->things && world->things->loaded &&
        world->things->explosions &&
        world->things->rawThingData[THING_TYPE_EXPLOSION] &&
        !orch_c25_find_source_thing_compat(world, event, &sourceThing)) {
        return 0;
    }
    explosionSlot = event->aux0;
    if (explosionSlot < 0 || explosionSlot >= EXPLOSION_LIST_CAPACITY) return 0;
    explosion = &world->explosions.entries[explosionSlot];
    if (explosion->slotIndex < 0 || explosion->reserved0 == 0) return 1;
    if (!orch_build_explosion_digest_compat(world, explosion, &digest)) {
        return 0;
    }
    if (sourceThing != THING_NONE &&
        (explosion->explosionType == C000_EXPLOSION_FIREBALL ||
         explosion->explosionType == C002_EXPLOSION_LIGHTNING_BOLT) &&
        digest.destSquareType == PROJECTILE_ELEMENT_DOOR &&
        !orch_f0245_f0248_door_source_bound_compat(world,
            explosion->mapIndex, explosion->mapX, explosion->mapY)) return 0;
    nativeC25 = sourceThing != THING_NONE &&
        ((uint32_t)event->aux4 & DM1_C25_OWNER_PRESENT_PC34);
    stagedRng = world->masterRng;
    /* PROJEXPL.C F0220:870-872 copies the popped EVENT and increments
     * its Map_Time. An overdue native effect catches up in this same
     * F0261 due-drain; legacy unbound receipts retain caller-tick timing. */
    if (!F0220_EXPLOSION_ProcessEvent25_Compat(
            explosion, &digest, nativeC25 ? event->fireAtTick : world->gameTick,
            nativeC25 ? &stagedRng : &world->masterRng,
            &newState, &tickResult)) {
        F0824_EXPLOSION_Despawn_Compat(&world->explosions, explosionSlot);
        return 1;
    }
    /* PROJEXPL.C F0220:866-872 requeues its native C25. Reject a bad
     * affected C14 or full queue before publishing Attack/Type, damage or
     * the mandatory AoE draw. The clone is the one actual draw, not a
     * second random decision or a repaired world seed. */
    if (nativeC25 && tickResult.outNextTick.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
        !orch_native_c25_schedule_admissible_compat(
            world, tickResult.outNextTick.fireAtTick, NULL)) return 0;
    if (tickResult.outNextTick.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
        world->things && world->things->loaded &&
        !orch_c25_prepare_continuation_owner_compat(world, event, &newState)) {
        return 0;
    }
    if (tickResult.outNextTick.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
        sourceThing != THING_NONE) {
        /* F0220:866-872 changes C15 Attack before rescheduling its event.
         * The event was built before that raw publication; bind it to the
         * updated owner fingerprint, not the previous cloud strength. */
        tickResult.outNextTick.aux3 = (int)newState.sourceC15Fingerprint;
        tickResult.outNextTick.aux4 = newState.sourceC25Priority;
    }

    if (nativeC25) world->masterRng = stagedRng;

    if (sourceThing != THING_NONE &&
        explosion->explosionType == C100_EXPLOSION_REBIRTH_STEP1) {
        /* PROJEXPL.C F0220:851: F0064 strong explosion, prioritized. */
        emit(result, EMIT_SOUND_REQUEST, DM1_SND_STRONG_EXPLOSION,
            event->mapX, event->mapY, event->mapIndex);
    }

    if (tickResult.emittedCombatActionPartyCount > 0) {
        (void)orch_apply_explosion_party_action_compat(
            world, &tickResult.outActionParty, result);
    }
    if (tickResult.emittedCombatActionGroupCount > 0) {
        (void)orch_apply_explosion_group_action_compat(
            world, &tickResult.outActionGroup, result);
    }

    if (tickResult.emittedDoorDestructionEvent) {
        if (sourceThing != THING_NONE) {
            /* F0220:827 calls F0232(TRUE,0), not a delayed C02. The
             * common AoE draw still occurs for an indestructible door. */
            if (!orch_apply_source_door_attack_f0232_compat(world,
                    event->mapIndex, event->mapX, event->mapY,
                    tickResult.outNextTick.aux0, 1)) return 0;
        } else {
            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &tickResult.outNextTick);
        }
    }

    if (tickResult.despawn) {
        /* ReDMCSB PROJEXPL.C F0220:876-877: remove the exact original
         * C15 from its square and mark Next unused before retiring the
         * host instance. Otherwise every one-shot leaks a source slot. */
        if (sourceThing != THING_NONE &&
            (!orch_unlink_thing_from_square_compat(world, event->mapIndex,
                event->mapX, event->mapY, sourceThing) ||
             !orch_set_next_thing_compat(world->things, sourceThing,
                THING_NONE))) {
            return 0;
        }
        F0824_EXPLOSION_Despawn_Compat(&world->explosions, explosionSlot);
        return 1;
    }

    *explosion = newState;
    if (tickResult.outNextTick.kind != TIMELINE_EVENT_INVALID &&
        tickResult.outNextTick.kind != 0) {
        explosion->scheduledAtTick = (int)tickResult.outNextTick.fireAtTick;
        if (nativeC25) {
            if (!orch_schedule_native_c25_compat(world, &tickResult.outNextTick))
                return 0;
        } else {
            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &tickResult.outNextTick);
        }
    }
    return 1;
}

static int orch_apply_explosion_party_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    struct TickResult_Compat* result)
{
    DM1_ExplosionPartyDamageFanoutPlanPc34 fanoutPlan;
    int i;
    int applied = 0;

    if (!world || !action) return 0;
    if (!dm1_v1_explosion_party_damage_fanout_plan_pc34(
            action->rawAttackValue,
            action->attackTypeCode,
            action->allowedWounds,
            &fanoutPlan)) {
        return 0;
    }
    if (!fanoutPlan.handled) return 0;

    /* ReDMCSB PROJEXPL.C:F0213 line 173 and F0220 line 861 route
     * party-square fireball/lightning and poison-cloud explosions through
     * CHAMPION.C:F0324.  F0324 randomizes attack per champion by +/- 1/8
     * and then calls F0321.  DM1 owns the F0324 fanout plan; M10 applies
     * the live F0321 shield/defense/wound mutation. */
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        DM1_ExplosionPartyChampionDamagePlanPc34 championPlan;
        DM1_ExplosionPartyChampionApplyPlanPc34 applyPlan;
        struct CombatantChampionSnapshot_Compat defender;
        struct ChampionState_Compat* champion = &world->party.champions[i];

        if (!champion->present || champion->hp.current == 0) {
            continue;
        }
        if (!dm1_v1_explosion_party_champion_damage_plan_pc34(
                &fanoutPlan, i, champion->present, champion->hp.current,
                F0732_COMBAT_RngRandom_Compat(&world->masterRng,
                                              fanoutPlan.rngModulus),
                &championPlan)) {
            return 0;
        }
        if (!championPlan.shouldAttemptDamage) continue;

        if (!orch_build_defender_champion_snapshot_compat(
                world, i, championPlan.attackTypeCode, &defender) ||
            !dm1_v1_explosion_party_champion_apply_pc34(
                &championPlan, &defender, &world->masterRng, champion,
                &applyPlan) ||
            applyPlan.scaledAttack <= 0) {
            continue;
        }
        if (applyPlan.valid) {
            applied++;
            if (applyPlan.killed) emit(result, EMIT_CHAMPION_DOWN, i, 0, 0, 0);
        }
    }
    return applied > 0;
}

static int orch_apply_explosion_group_action_compat(
    struct GameWorld_Compat* world,
    const struct CombatAction_Compat* action,
    struct TickResult_Compat* result)
{
    struct DungeonGroup_Compat* group;
    DM1_ExplosionGroupApplyPlanPc34 applyPlan;
    int groupIndex = -1;

    if (!world || !action || !world->things || !world->things->groups) return 0;
    if (!orch_cmd_attack_find_group_on_square_compat(
            world, action->targetMapIndex, action->targetMapX,
            action->targetMapY, &groupIndex)) {
        return 0;
    }
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    group = &world->things->groups[groupIndex];

    if (world->things->rawThingData[THING_TYPE_GROUP]) {
        /* PROJEXPL.C F0213/F0220 uses GROUP.C F0191:956-980, the
         * same per-creature randomized transaction as door damage. */
        return orch_apply_door_group_damage_f0191_compat(world, groupIndex,
            action->targetMapIndex, action->targetMapX, action->targetMapY,
            action->rawAttackValue, NULL, result);
    }
    if (!dm1_v1_explosion_group_apply_pc34(action, group, &applyPlan)) {
        return 0;
    }
    return applyPlan.handled && applyPlan.appliedCount > 0;
}

/* ReDMCSB TIMELINE.C F0241:761-770 calls CHAMPION.C F0324 directly when
 * a closing door catches the party.  The F0324/F0321 owner is shared with
 * party-square explosions because its fanout and mutation contract is the
 * same; this wrapper keeps the door's C2_ATTACK_SELF source identity local. */
static int orch_apply_door_party_damage_f0324_compat(
    struct GameWorld_Compat* world,
    int attack,
    int wounds,
    struct TickResult_Compat* result)
{
    struct CombatAction_Compat action;
    if (!world) return 0;
    memset(&action, 0, sizeof(action));
    action.kind = COMBAT_ACTION_APPLY_DAMAGE_CHAMPION;
    action.rawAttackValue = attack;
    action.allowedWounds = wounds;
    action.attackTypeCode = COMBAT_ATTACK_SELF;
    return orch_apply_explosion_party_action_compat(world, &action, result);
}

/* ReDMCSB TIMELINE.C F0241:783 calls GROUP.C F0191.  Its attack is
 * randomized independently for each creature before the F0190/F0738 slot
 * mutation; descending traversal is required because a killed slot compacts
 * the remaining group entries. */
static int orch_apply_door_group_damage_f0191_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    int mapIndex,
    int mapX,
    int mapY,
    int attack,
    int* outKilledAll,
    struct TickResult_Compat* result)
{
    struct CombatResult_Compat damage;
    struct DungeonGroup_Compat* group;
    struct DM1CreatureInfo_Compat creatureInfo;
    int baseAttack;
    int rngModulus;
    int creatureIndex;
    int outcome = COMBAT_OUTCOME_KILLED_NO_CREATURES;
    int killedAll = 0;

    if (outKilledAll) *outKilledAll = 0;
    if (!world || !world->things || !world->things->groups ||
        groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    group = &world->things->groups[groupIndex];
    if (attack <= 0) return 1;
    memset(&creatureInfo, 0, sizeof(creatureInfo));
    if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,
            (int)group->creatureType, &creatureInfo)) {
        return 0;
    }
    baseAttack = attack - ((attack >> 3) + 1);
    rngModulus = ((attack >> 3) + 1) << 1;
    for (creatureIndex = (int)group->count;
         creatureIndex >= 0 && creatureIndex < 4;
         --creatureIndex) {
        DM1_MeleeF0190GroupDamageApplyPlanPc34 damageApplyPlan;
        memset(&damage, 0, sizeof(damage));
        damage.damageApplied = baseAttack +
            F0732_COMBAT_RngRandom_Compat(&world->masterRng, rngModulus);
        if (damage.damageApplied < 1) damage.damageApplied = 1;
        memset(&damageApplyPlan, 0, sizeof(damageApplyPlan));
        if (!dm1_v1_melee_apply_group_damage_plan_f0190_pc34(
                &damage, group, creatureIndex, &damageApplyPlan) ||
            !damageApplyPlan.valid || !damageApplyPlan.shouldApplyDamage) {
            return 0;
        }
        outcome = damageApplyPlan.outcome;
        if (outcome == COMBAT_OUTCOME_KILLED_SOME_CREATURES) {
            int activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
            if (activeIndex >= 0) {
                struct CreatureAIState_Compat* ai = &world->creatureAI[activeIndex];
                unsigned int directions = activeIndex < world->pc34ActiveGroupSourceCount
                    ? world->pc34ActiveGroupDirections[activeIndex] : ai->groupDirection;
                int i;
                /* GROUP.C F0190:892-904: F0191 deaths must compact
                 * active directions/aspects along with the decoded cells. */
                for (i = creatureIndex; i < damageApplyPlan.originalGroupCount; ++i) {
                    unsigned int value = (directions >> ((i + 1) * 2)) & 3u;
                    directions = (directions & ~(3u << (i * 2))) | (value << (i * 2));
                    ai->aspect[i] = ai->aspect[i + 1];
                }
                ai->groupCells = group->cells;
                ai->groupDirection = (int)directions;
                if (activeIndex < world->pc34ActiveGroupSourceCount)
                    world->pc34ActiveGroupDirections[activeIndex] = (unsigned char)directions;
                group->direction = directions & 3u;
            }
        }
        if (outcome == COMBAT_OUTCOME_KILLED_SOME_CREATURES ||
            outcome == COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
            DM1_MeleeF0190DeathSmokeInputPc34 smokeIn;
            DM1_MeleeF0190DeathSmokePlanPc34 smokePlan;
            DM1_MeleeF0190MutationDispatchInputPc34 dispatchIn;
            DM1_MeleeF0190MutationDispatchPlanPc34 dispatchPlan;

            /* ReDMCSB: GROUP.C F0191 lines 956-980 calls F0190 for each
             * descending slot.  F0190 lines 824-917 owns the per-kill
             * possessions, smoke, unlink, and active-group aftermath. */
            memset(&dispatchIn, 0, sizeof(dispatchIn));
            memset(&dispatchPlan, 0, sizeof(dispatchPlan));
            dispatchIn.outcome = outcome;
            dispatchIn.groupIndex = groupIndex;
            dispatchIn.groupBehavior = (int)group->behavior;
            dispatchIn.killedCreatureIndex = creatureIndex;
            dispatchIn.originalGroupCount = damageApplyPlan.originalGroupCount;
            dispatchIn.creatureType = (int)group->creatureType;
            dispatchIn.creatureAttributes = creatureInfo.attributes;
            dispatchIn.creatureProperties = creatureInfo.properties;
            dispatchIn.killedCell = damageApplyPlan.killedCell;
            dispatchIn.mapIndex = mapIndex;
            dispatchIn.mapX = mapX;
            dispatchIn.mapY = mapY;
            dispatchIn.partyMapIndex = world->partyMapIndex;
            dispatchIn.partyMapX = world->party.mapX;
            dispatchIn.partyMapY = world->party.mapY;
            if (!dm1_v1_melee_mutation_dispatch_plan_f0190_pc34(
                    &dispatchIn, &dispatchPlan) || !dispatchPlan.valid) {
                return 0;
            }
            (void)orch_cmd_attack_apply_f0190_mutation_dispatch_compat(
                world, group, &dispatchPlan, result);

            memset(&smokeIn, 0, sizeof(smokeIn));
            memset(&smokePlan, 0, sizeof(smokePlan));
            smokeIn.shouldCreate = 1;
            smokeIn.smokeAttack = dm1_v1_melee_death_smoke_attack_f0190_pc34(
                creatureInfo.attributes);
            smokeIn.smokeCell = damageApplyPlan.killedCell;
            smokeIn.mapIndex = mapIndex;
            smokeIn.mapX = mapX;
            smokeIn.mapY = mapY;
            smokeIn.currentTick = (int)world->gameTick;
            if (dm1_v1_melee_death_smoke_plan_f0190_pc34(
                    &smokeIn, &smokePlan) &&
                smokePlan.valid && smokePlan.shouldCreate) {
                /* GROUP.C F0190:916 calls F0213, including its source
                 * C15 allocation/C25 owner. Never invent a host-only smoke
                 * when the original record pool is present or exhausted. */
                (void)orch_create_explosion_with_fallback_compat(world,
                    &smokePlan.createInput,
                    smokePlan.createInput.centered ? 0 : smokePlan.createInput.cell);
            }
        }
        if (outcome == COMBAT_OUTCOME_KILLED_ALL_CREATURES) {
            killedAll = 1;
            break;
        }
    }
    orch_write_raw_group_compat(world->things, groupIndex);
    if (outKilledAll) *outKilledAll = killedAll;
    (void)mapIndex;
    (void)mapX;
    (void)mapY;
    return 1;
}


struct OrchF0165DiscardContext {
    struct GameWorld_Compat* world;
};

static int orch_f0165_get_map_bounds(void* opaque, uint16_t mapIndex,
                                      uint16_t* outMaxX, uint16_t* outMaxY)
{
    struct OrchF0165DiscardContext* ctx = opaque;
    const struct DungeonMapDesc_Compat* map;
    if (!ctx || !ctx->world || !ctx->world->dungeon || !outMaxX || !outMaxY ||
        mapIndex >= ctx->world->dungeon->header.mapCount ||
        !ctx->world->dungeon->maps) return 0;
    map = &ctx->world->dungeon->maps[mapIndex];
    if (!map->width || !map->height) return 0;
    *outMaxX = (uint16_t)(map->width - 1);
    *outMaxY = (uint16_t)(map->height - 1);
    return 1;
}

static uint16_t orch_f0165_get_first_thing(void* opaque, uint16_t mapIndex,
                                            uint16_t mapX, uint16_t mapY)
{
    struct OrchF0165DiscardContext* ctx = opaque;
    int squareIndex;
    unsigned char square;
    if (!ctx || !ctx->world || !ctx->world->dungeon || !ctx->world->things ||
        !orch_read_square_byte_compat(ctx->world->dungeon, mapIndex,
                                      mapX, mapY, &square) ||
        !(square & DUNGEON_SQUARE_MASK_THING_LIST)) {
        return THING_ENDOFLIST;
    }
    squareIndex = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(
        ctx->world->dungeon, mapIndex, mapX, mapY);
    if (squareIndex < 0 || squareIndex >= ctx->world->things->squareFirstThingCount ||
        !ctx->world->things->squareFirstThings) return THING_NONE;
    return ctx->world->things->squareFirstThings[squareIndex];
}

static uint16_t orch_f0165_get_next_thing(void* opaque, uint16_t thing)
{
    struct OrchF0165DiscardContext* ctx = opaque;
    if (!ctx || !ctx->world || !ctx->world->things) return THING_NONE;
    return orch_next_thing_compat(ctx->world->things, thing);
}

static uint8_t orch_f0165_get_thing_type(void* opaque, uint16_t thing)
{
    (void)opaque;
    return (uint8_t)THING_GET_TYPE(thing);
}

static int orch_f0165_sensor_is_enabled(void* opaque, uint16_t thing)
{
    struct OrchF0165DiscardContext* ctx = opaque;
    int index = (int)THING_GET_INDEX(thing);
    if (!ctx || !ctx->world || !ctx->world->things ||
        THING_GET_TYPE(thing) != THING_TYPE_SENSOR ||
        index < 0 || index >= ctx->world->things->sensorCount ||
        !ctx->world->things->sensors) return 0;
    return ctx->world->things->sensors[index].sensorType !=
        RUNTIME_SENSOR_TYPE_DISABLED;
}

static int orch_f0165_thing_is_protected(void* opaque, uint16_t thing)
{
    struct OrchF0165DiscardContext* ctx = opaque;
    const struct DungeonThings_Compat* things;
    int index = (int)THING_GET_INDEX(thing);
    if (!ctx || !ctx->world || !(things = ctx->world->things) || index < 0)
        return 1;
    switch (THING_GET_TYPE(thing)) {
        case THING_TYPE_WEAPON:
            return !things->weapons || index >= things->weaponCount ||
                things->weapons[index].doNotDiscard;
        case THING_TYPE_ARMOUR:
            return !things->armours || index >= things->armourCount ||
                things->armours[index].doNotDiscard;
        case THING_TYPE_JUNK:
            return !things->junks || index >= things->junkCount ||
                things->junks[index].doNotDiscard;
        default:
            return 1;
    }
}

static int orch_f0165_discard_thing(void* opaque,
                                    enum DM1_CSB_F0165_DiscardAction action,
                                    uint16_t thing,
                                    uint16_t mapIndex,
                                    uint16_t mapX,
                                    uint16_t mapY)
{
    struct OrchF0165DiscardContext* ctx = opaque;
    struct F0267ThingMoveResultPc34Compat moveResult;
    int type = THING_GET_TYPE(thing);
    if (!ctx || !ctx->world || action != DM1_CSB_F0165_DISCARD_OBJECT ||
        (type != THING_TYPE_WEAPON && type != THING_TYPE_ARMOUR &&
         type != THING_TYPE_JUNK)) return 0;
    memset(&moveResult, 0, sizeof(moveResult));
    /* ReDMCSB DUNGEON.C F0165 calls F0267 with an off-square destination.
     * Run source sensors before unlinking, so their live effects are visible
     * to the next F0186 table entry. */
    (void)orch_f0267_sensor_pass_dispatch_compat(
        ctx->world, mapIndex, mapX, mapY, thing, 0, &moveResult);
    return orch_unlink_thing_from_list_receipts_pc34(ctx->world, thing, THING_NONE,
        mapIndex, mapX, mapY);
}

static const DM1_CSB_F0165_DungeonOps g_orchF0165DiscardOps = {
    orch_f0165_get_map_bounds,
    orch_f0165_get_first_thing,
    orch_f0165_get_next_thing,
    orch_f0165_get_thing_type,
    orch_f0165_sensor_is_enabled,
    orch_f0165_thing_is_protected,
    orch_f0165_discard_thing
};

static unsigned short orch_f0165_discard_for_f0166(void* opaque,
                                                    unsigned short thingType)
{
    struct GameWorld_Compat* world = opaque;
    struct OrchF0165DiscardContext ctx;
    DM1_CSB_F0165_DiscardState state;
    uint16_t result;
    if (!world || !world->dungeon || !world->things ||
        world->partyMapIndex < 0 ||
        world->partyMapIndex >= (int)world->dungeon->header.mapCount) {
        return THING_NONE;
    }
    ctx.world = world;
    state = world->pc34F0165DiscardState;
    result = F0165_DUNGEON_GetDiscardedThingWithPolicy_Compat(
        &state, &g_orchF0165DiscardOps, &ctx, thingType,
        world->dungeon->header.mapCount, (uint16_t)world->partyMapIndex,
        (int16_t)world->party.mapX, (int16_t)world->party.mapY, 1, 1);
    world->pc34F0165DiscardState = state;
    return result;
}

static unsigned short orch_allocate_fixed_possession_thing_compat(
    struct GameWorld_Compat* world,
    const struct DM1FixedPossessionDrop_Compat* drop)
{
    struct DungeonThings_Compat* things;
    unsigned short thing;
    int index;
    if (!world || !(things = world->things) || !drop) return THING_NONE;
    switch (drop->thingType) {
        case DM1_DROP_THING_TYPE_WEAPON:
            if (!things->weapons) return THING_NONE;
            break;
        case DM1_DROP_THING_TYPE_ARMOUR:
            if (!things->armours) return THING_NONE;
            break;
        case DM1_DROP_THING_TYPE_JUNK:
            if (!things->junks) return THING_NONE;
            break;
        default:
            return THING_NONE;
    }

    /* ReDMCSB DUNGEON.C F0166:2077-2137 reserves the last three JUNK
     * records for champion bones, then delegates exhausted pools to F0165. */
    thing = F0516_DUNGEON_GetUnusedThing_Compat(
        things, (unsigned short)drop->thingType,
        orch_f0165_discard_for_f0166, world);
    if (thing == THING_NONE) return THING_NONE;
    index = (int)THING_GET_INDEX(thing);
    switch (THING_GET_TYPE(thing)) {
        case THING_TYPE_WEAPON:
            if (index >= things->weaponCount) return THING_NONE;
            memset(&things->weapons[index], 0, sizeof(things->weapons[index]));
            things->weapons[index].next = THING_ENDOFLIST;
            things->weapons[index].type = (unsigned char)(drop->itemType & 0x7f);
            things->weapons[index].cursed = (unsigned char)(drop->cursed ? 1 : 0);
            orch_write_raw_weapon_compat(things, index);
            break;
        case THING_TYPE_ARMOUR:
            if (index >= things->armourCount) return THING_NONE;
            memset(&things->armours[index], 0, sizeof(things->armours[index]));
            things->armours[index].next = THING_ENDOFLIST;
            things->armours[index].type = (unsigned char)(drop->itemType & 0x7f);
            things->armours[index].cursed = (unsigned char)(drop->cursed ? 1 : 0);
            orch_write_raw_armour_compat(things, index);
            break;
        case THING_TYPE_JUNK:
            if (index >= things->junkCount) return THING_NONE;
            memset(&things->junks[index], 0, sizeof(things->junks[index]));
            things->junks[index].next = THING_ENDOFLIST;
            things->junks[index].type = (unsigned char)(drop->itemType & 0x7f);
            things->junks[index].cursed = (unsigned char)(drop->cursed ? 1 : 0);
            orch_write_raw_junk_compat(things, index);
            break;
        default:
            return THING_NONE;
    }
    return orch_thing_with_cell_compat(thing, drop->cell);
}

static int orch_link_thing_to_square_tail_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short thing)
{
    int sftIndex;
    DM1_ProjectileSquareAttachReceiptPc34 attachReceipt;
    unsigned short chainThings[64];
    unsigned short current;
    int safety = 0;
    int chainCount = 0;

    if (!world || !world->dungeon || !world->things) return 0;
    if (thing == THING_NONE || thing == THING_ENDOFLIST) return 0;
    /* DUNGEON.C F0163:1798-1837 inserts an SFT entry and updates its
     * column offsets when the destination square was empty.
     * PROJEXPL.C F0219:735-762's preceding F0164 can compact
     * the table: treating the next global entry as this square's head
     * links a native projectile into an unrelated square (or itself). */
    if (world->dungeon->columnsCumulativeSquareFirstThingCount &&
        world->dungeon->dungeonColumnCount > 0) {
        return orch_link_thing_to_list_receipts_pc34(world, thing, THING_ENDOFLIST,
            mapIndex, mapX, mapY);
    }
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    current = world->things->squareFirstThings[sftIndex];
    while (current != THING_NONE &&
           current != THING_ENDOFLIST &&
           chainCount < (int)(sizeof(chainThings) / sizeof(chainThings[0]))) {
        chainThings[chainCount++] = current;
        current = orch_next_thing_compat(world->things, current);
        ++safety;
        if (safety >= 64) break;
    }
    if (chainCount < (int)(sizeof(chainThings) / sizeof(chainThings[0]))) {
        chainThings[chainCount++] = current;
    }

    memset(&attachReceipt, 0, sizeof(attachReceipt));
    /* ReDMCSB MOVESENS.C:F0267 keeps C15 in the ordinary square chain;
     * TIMELINE.C:F0249 then updates only its C25 coordinate. C15 owns Next
     * directly, so F0215's C14/C05 projectile-drop receipt must not admit it. */
    if (THING_GET_TYPE(thing) == THING_TYPE_EXPLOSION) {
        if (!orch_set_next_thing_compat(
                world->things, thing, THING_ENDOFLIST)) {
            return 0;
        }
        orch_write_raw_next_compat(world->things, thing);
        if (world->things->squareFirstThings[sftIndex] == THING_NONE ||
            world->things->squareFirstThings[sftIndex] == THING_ENDOFLIST) {
            world->things->squareFirstThings[sftIndex] = thing;
            return 1;
        }
        if (current != THING_ENDOFLIST || chainCount < 2 ||
            !orch_set_next_thing_compat(
                world->things, chainThings[chainCount - 2], thing)) {
            return 0;
        }
        orch_write_raw_next_compat(world->things, chainThings[chainCount - 2]);
        return 1;
    }

    if (!dm1_v1_projectile_square_attach_receipt_f0215_pc34(
            thing, world->things->squareFirstThings[sftIndex],
            chainThings, chainCount, &attachReceipt) ||
        !attachReceipt.valid ||
        !attachReceipt.shouldSetDroppedNextEnd ||
        attachReceipt.chainOverflow) {
        return 0;
    }
    if (!orch_set_next_thing_compat(
            world->things, attachReceipt.baseThing, THING_ENDOFLIST)) {
        return 0;
    }
    orch_write_raw_next_compat(world->things, attachReceipt.baseThing);
    if (attachReceipt.shouldSetSquareFirstThing) {
        world->things->squareFirstThings[sftIndex] =
            attachReceipt.droppedThing;
        return 1;
    }
    if (attachReceipt.shouldAppendAfterTail && attachReceipt.foundTail) {
        if (!orch_set_next_thing_compat(
                world->things, attachReceipt.tailThing,
                attachReceipt.droppedThing)) {
            return 0;
        }
        orch_write_raw_next_compat(world->things, attachReceipt.tailThing);
        return 1;
    }
    return 0;
}

static int orch_f0267_thing_is_present_on_square_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short needle)
{
    int sftIndex;
    unsigned short current;
    int safety = 0;

    if (!world || !world->dungeon || !world->things) return 0;
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;
    current = world->things->squareFirstThings[sftIndex];
    while (current != THING_NONE && current != THING_ENDOFLIST && safety++ < 64) {
        if ((current & 0x3fffu) == (needle & 0x3fffu)) return 1;
        current = orch_next_thing_compat(world->things, current);
    }
    return 0;
}

/* F0249 reaches the ordinary F0267 chain only with a real C14/C15 owner.
 * The C14 event relation is checked separately by F0219/F0214; this helper
 * keeps F0267 from moving a decoded-only projectile or explosion and then
 * making raw ownership appear valid through a later writeback. */
static int orch_f0267_validate_raw_live_thing_owner_compat(
    const struct DungeonThings_Compat *things,
    unsigned short thing)
{
    const unsigned char *raw;
    int type;
    int index;

    if (!things) return 0;
    type = THING_GET_TYPE(thing);
    index = THING_GET_INDEX(thing);
    if (type != THING_TYPE_PROJECTILE && type != THING_TYPE_EXPLOSION) {
        return 1;
    }
    if (index < 0 || index >= things->thingCounts[type] ||
        !things->rawThingData[type]) {
        return things->loaded ? 0 : 1;
    }
    raw = things->rawThingData[type] +
        (size_t)index * (type == THING_TYPE_PROJECTILE ? 8u : 4u);
    if (type == THING_TYPE_PROJECTILE) {
        const struct DungeonProjectile_Compat *projectile;
        if (!things->projectiles || index >= things->projectileCount) return 0;
        projectile = &things->projectiles[index];
        return r_u16(raw) == projectile->next &&
               r_u16(raw + 2) == projectile->slot &&
               raw[4] == projectile->kineticEnergy &&
               raw[5] == projectile->attack &&
               r_u16(raw + 6) == projectile->eventIndex;
    }
    {
        const struct DungeonExplosion_Compat *explosion;
        if (!things->explosions || index >= things->explosionCount) return 0;
        explosion = &things->explosions[index];
        return r_u16(raw) == explosion->next &&
               (raw[2] & 0x7fu) == explosion->type &&
               ((raw[2] >> 7) & 0x01u) == explosion->centered &&
               raw[3] == explosion->attack;
    }
}

static int orch_f0276_trigger_source_for_thing_type_compat(int thingType)
{
    /* ReDMCSB MOVESENS.C F0276 stores C04+ types, while F0722 evaluates its
     * distinct PARTY/CREATURE/OBJECT/PROJECTILE trigger-source namespace. */
    if (thingType == THING_TYPE_GROUP) return DM1_TRIGGER_SOURCE_CREATURE;
    if (thingType == THING_TYPE_PROJECTILE ||
        thingType == THING_TYPE_EXPLOSION) {
        return DM1_TRIGGER_SOURCE_PROJECTILE;
    }
    if (thingType > THING_TYPE_GROUP &&
        thingType < THING_TYPE_PROJECTILE) {
        return DM1_TRIGGER_SOURCE_OBJECT;
    }
    return -1;
}

static int orch_f0267_sensor_pass_count_compat(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short movingThing,
    int isAddition)
{
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    struct FloorSensorContext_Compat context;
    struct SensorTriggerResultList_Compat results;
    int type;
    int index;
    int objectType = -1;
    int sensorCount;
    int triggerSource;

    if (!world || !world->dungeon || !world->things) return 0;
    type = THING_GET_TYPE(movingThing);
    index = THING_GET_INDEX(movingThing);
    triggerSource = orch_f0276_trigger_source_for_thing_type_compat(type);
    if (triggerSource < 0) return 0;
    if (type > THING_TYPE_GROUP && type < THING_TYPE_PROJECTILE &&
        index >= 0 && index < world->things->thingCounts[type] &&
        world->things->rawThingData[type] &&
        s_orch_thing_data_byte_count[type] >= 4) {
        objectType = dm1_v1_dungeon_get_object_type_pc34(
            world->things, movingThing);
    }

    memset(&context, 0, sizeof(context));
    context.mapX = mapX;
    context.mapY = mapY;
    context.thingType = triggerSource;
    context.objectType = objectType;
    context.partyOnSquare = (world->partyMapIndex == mapIndex &&
        world->party.mapX == mapX && world->party.mapY == mapY);
    context.partyChampionCount = world->party.championCount;
    context.isAddition = isAddition ? 1 : 0;
    context.editionPolicyBound = world->dungeon->dm1SensorEditionPolicyBound;
    context.floorC005PartyTypeFix = world->dungeon->dm1SensorFloorC005PartyTypeFix;
    context.floorC009Supported = world->dungeon->dm1SensorFloorC009Supported;
    context.floorC009VersionLimit = world->dungeon->dm1SensorFloorC009VersionLimit;
    if (type == THING_TYPE_GROUP &&
        !orch_group_floor_weight_context_f0276_compat(world,
            mapIndex, mapX, mapY, index, &context)) return 0;
    if (type == THING_TYPE_EXPLOSION) {
        if (!F0276_SENSOR_EvaluateExplosionChangeWithParty_Compat(world->dungeon,
            world->things,mapIndex,mapX,mapY,movingThing,isAddition,context.partyOnSquare,&results)) return -1;
        return results.count;
    }
    sensorCount = F0717_SENSOR_EnumerateOnSquare_Compat(
        world->dungeon, world->things, mapIndex, mapX, mapY, sensors);
    if (sensorCount <= 0) return 0;
    memset(&results, 0, sizeof(results));
    if (!F0725_SENSOR_ProcessFloorSquare_Compat(
            sensors, sensorCount, world->things->sensors,
            world->things->sensorCount, &context, &results)) {
        return 0;
    }
    return results.count;
}

static void orch_f0267_dispatch_sensor_results_compat(
    struct GameWorld_Compat* world,
    const struct SensorTriggerResultList_Compat* results,
    int sourceMapIndex,
    int sourceMapX,
    int sourceMapY,
    struct F0267ThingMoveResultPc34Compat* moveResult)
{
    int i;

    if (!world || !results || !moveResult) return;
    /* ReDMCSB MOVESENS.C F0276 lines 1771-1785 sends each evaluated
     * remote result to F0268 in list order.  The common M10 route owns
     * the supported remote-event receipt; local rotation remains owned by
     * the corresponding party/group movement paths. */
    for (i = 0; i < results->count; ++i) {
        const struct SensorTriggerResult_Compat* trigger = &results->results[i];
        struct SensorTriggerResult_Compat resolved;
        struct SensorEffect_Compat* effect;
        const struct DungeonSensor_Compat* sensor;
        const struct DungeonMapDesc_Compat* map;
        int targetSquareType;
        int targetIndex;
        if (!trigger->triggered || !world->dungeon || !world->things ||
            !world->dungeon->maps ||
            !world->dungeon->tiles || sourceMapIndex < 0 ||
            sourceMapIndex >= (int)world->dungeon->header.mapCount ||
            trigger->sensorIndex < 0 ||
            trigger->sensorIndex >= world->things->sensorCount ||
            !world->things->sensors) {
            continue;
        }
        /* ReDMCSB MOVESENS.C F0272 disables OnceOnly before dispatching
         * either F0270's local effect or F0268's remote square event. Keep
         * the decoded sensor and loaded raw Type_Data in sync on this path. */
        if (trigger->sensorDisabled) {
            (void)F0272_SENSOR_DisableOnceOnly_Compat(
                world, trigger->sensorIndex);
        }
        if (trigger->audible) {
            if (moveResult->sensorReceiptCount <
                F0267_SENSOR_RECEIPT_CAPACITY) {
                struct F0267SensorReceiptPc34Compat* receipt =
                    &moveResult->sensorReceipts[
                        moveResult->sensorReceiptCount++];
                receipt->kind = F0267_SENSOR_RECEIPT_SOUND;
                receipt->value = DM1_SND_SWITCH;
                receipt->mapIndex = sourceMapIndex;
                receipt->mapX = sourceMapX;
                receipt->mapY = sourceMapY;
            } else {
                moveResult->sensorDispatchOverflow = 1;
            }
        }
        if (trigger->isLocal) {
            if (trigger->effectKind == SENSOR_EFFECT_ADD_XP) {
                if (moveResult->sensorReceiptCount <
                    F0267_SENSOR_RECEIPT_CAPACITY) {
                    struct F0267SensorReceiptPc34Compat* receipt =
                        &moveResult->sensorReceipts[
                            moveResult->sensorReceiptCount++];
                    receipt->kind = F0267_SENSOR_RECEIPT_LOCAL_STEAL_XP;
                    receipt->value = trigger->localEffectValue;
                } else {
                    moveResult->sensorDispatchOverflow = 1;
                }
            }
            continue;
        }
        map = &world->dungeon->maps[sourceMapIndex];
        if (!world->dungeon->tiles[sourceMapIndex].squareData ||
            trigger->targetMapX < 0 || trigger->targetMapX >= map->width ||
            trigger->targetMapY < 0 || trigger->targetMapY >= map->height) {
            continue;
        }
        targetIndex = trigger->targetMapX * map->height + trigger->targetMapY;
        targetSquareType = (world->dungeon->tiles[sourceMapIndex].squareData[
            targetIndex] & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        sensor = &world->things->sensors[trigger->sensorIndex];
        memset(&resolved, 0, sizeof(resolved));
        if (!F0724_SENSOR_ResolveEffectDispatch_Compat(sensor,
                trigger->resolvedEffect, targetSquareType, sourceMapX,
                sourceMapY, &resolved) ||
            resolved.targetEventType == DM1_EVENT_NONE) {
            continue;
        }
        moveResult->sensorDispatches++;
        /* MOVESENS.C F0276:1771-1785 queues F0268 independently of this
         * bounded host receipt. Truncate diagnostics without rejecting the
         * physical move. Required sensor/sound receipt and native timeline
         * failures still set sensorDispatchOverflow at their own guards. */
        if (world->pendingSensorEffects.count < SENSOR_EFFECT_LIST_MAX_COUNT) {
            effect = &world->pendingSensorEffects.effects[
                world->pendingSensorEffects.count++];
            memset(effect, 0, sizeof(*effect));
            effect->kind = SENSOR_EFFECT_TOGGLE_REMOTE;
            effect->sensorType = resolved.effectKind;
            effect->destMapIndex = -1;
            effect->destMapX = resolved.targetMapX;
            effect->destMapY = resolved.targetMapY;
            effect->destCell = resolved.targetCell;
            effect->textIndex = resolved.resolvedEffect;
        }

        /* ReDMCSB MOVESENS.C F0268 queues the remote square event after
         * F0276 has evaluated the sensor. Remote floor sensors do not carry
         * a target map, so F0272 keeps the triggering map context.
         * MOVESENS.C F0272:1194 uses GameTime + Value, including zero. */
        if (resolved.targetEventType >= DM1_EVENT_CORRIDOR &&
            resolved.targetEventType <= DM1_EVENT_DOOR) {
            struct TimelineEvent_Compat event;
            int priority;
            if (!DM1_V1_F0268_EventPriority_Compat(
                    resolved.resolvedEffect,
                    world->dungeon->dm1SensorF0268PriorityByEffect,
                    &priority)) continue;
            memset(&event, 0, sizeof(event));
            event.kind = TIMELINE_EVENT_SQUARE_STATE;
            event.fireAtTick = world->gameTick + (uint32_t)resolved.delayTicks;
            event.mapIndex = sourceMapIndex;
            event.mapX = resolved.targetMapX;
            event.mapY = resolved.targetMapY;
            event.cell = resolved.targetCell;
            event.aux0 = resolved.targetEventType;
            event.aux1 = resolved.resolvedEffect;
            event.aux4 = priority;
            if (!orch_schedule_group_wander_with_c14_indices_compat(world, &event)) {
                moveResult->sensorDispatchOverflow = 1;
            }
        }
    }
}

static int orch_f0267_sensor_pass_dispatch_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    unsigned short movingThing,
    int isAddition,
    struct F0267ThingMoveResultPc34Compat* moveResult)
{
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    struct FloorSensorContext_Compat context;
    struct SensorTriggerResultList_Compat results;
    int type;
    int index;
    int objectType = -1;
    int sensorCount;
    int triggerSource;

    if (!world || !world->dungeon || !world->things || !moveResult) return 0;
    type = THING_GET_TYPE(movingThing);
    index = THING_GET_INDEX(movingThing);
    triggerSource = orch_f0276_trigger_source_for_thing_type_compat(type);
    if (triggerSource < 0) return 0;
    if (type == THING_TYPE_GROUP) {
        /* MOVESENS.C F0276:1615-1641 unlinks the departing C04 before
         * counting remaining floor weight. F0190 death and occupied
         * landing cleanup need the same census as ordinary group moves;
         * a retained object must suppress C001's release at 1665-1668. */
        if (index >= world->things->groupCount) return 0;
        return orch_reaction_group_floor_sensor_pass_f0276_compat(world,
            mapIndex, mapX, mapY, index, isAddition, moveResult);
    }
    if (type > THING_TYPE_GROUP && type < THING_TYPE_PROJECTILE &&
        index >= 0 && index < world->things->thingCounts[type] &&
        world->things->rawThingData[type] &&
        s_orch_thing_data_byte_count[type] >= 4) {
        objectType = dm1_v1_dungeon_get_object_type_pc34(
            world->things, movingThing);
    }
    memset(&context, 0, sizeof(context));
    context.mapX = mapX;
    context.mapY = mapY;
    context.thingType = triggerSource;
    context.objectType = objectType;
    context.partyOnSquare = (world->partyMapIndex == mapIndex &&
        world->party.mapX == mapX && world->party.mapY == mapY);
    context.partyChampionCount = world->party.championCount;
    context.isAddition = isAddition ? 1 : 0;
    context.editionPolicyBound = world->dungeon->dm1SensorEditionPolicyBound;
    context.floorC005PartyTypeFix = world->dungeon->dm1SensorFloorC005PartyTypeFix;
    context.floorC009Supported = world->dungeon->dm1SensorFloorC009Supported;
    context.floorC009VersionLimit = world->dungeon->dm1SensorFloorC009VersionLimit;
    if (type >= THING_TYPE_WEAPON && type <= THING_TYPE_JUNK) {
        /* Share F0276's one raw-F0032 census with the frontend adapter;
         * wall-cell addition/removal is distinct from F0275 clicks. */
        if (!F0276_SENSOR_EvaluateObjectChangeWithParty_Compat(
                world->dungeon, world->things, mapIndex, mapX, mapY,
                movingThing, isAddition, context.partyOnSquare, &results)) return 0;
        goto dispatch_object_results;
    }
    if (type == THING_TYPE_EXPLOSION) {
        if (!F0276_SENSOR_EvaluateExplosionChangeWithParty_Compat(world->dungeon,
            world->things,mapIndex,mapX,mapY,movingThing,isAddition,context.partyOnSquare,&results)) return 0;
        goto dispatch_object_results;
    }
    sensorCount = F0717_SENSOR_EnumerateOnSquare_Compat(
        world->dungeon, world->things, mapIndex, mapX, mapY, sensors);
    if (sensorCount <= 0) return 0;
    memset(&results, 0, sizeof(results));
    if (!F0725_SENSOR_ProcessFloorSquare_Compat(
            sensors, sensorCount, world->things->sensors,
            world->things->sensorCount, &context, &results)) {
        return 0;
    }
dispatch_object_results:
    orch_f0267_dispatch_sensor_results_compat(
        world, &results, mapIndex, mapX, mapY, moveResult);
    if (results.rotationPending &&
        (results.rotationEffect == DM1_EFFECT_CLEAR ||
         results.rotationEffect == DM1_EFFECT_TOGGLE) &&
        F0271_SENSOR_ProcessRotation_Compat(
            world, mapIndex, results.rotationMapX, results.rotationMapY,
            results.rotationCell, results.rotationEffect)) {
        moveResult->localSensorRotations++;
        moveResult->lastLocalSensorRotation.effect = results.rotationEffect;
        moveResult->lastLocalSensorRotation.mapX = results.rotationMapX;
        moveResult->lastLocalSensorRotation.mapY = results.rotationMapY;
        moveResult->lastLocalSensorRotation.cell = results.rotationCell;
    }
    return results.count;
}

static int orch_f0267_party_floor_pass_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    int isAddition, int partySquare, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context)
{
    struct SensorEffectList_Compat effects;
    struct SensorTriggerResultList_Compat triggers;
    struct F0267ThingMoveResultPc34Compat receipts;
    const struct SensorEffect_Compat* rotation = NULL;
    int i, eventsNeeded = 0;
    memset(&effects, 0, sizeof(effects));
    memset(&triggers, 0, sizeof(triggers));
    memset(&receipts, 0, sizeof(receipts));
    if (!world || !F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
            world->dungeon, world->things, mapIndex, mapX, mapY,
            isAddition ? SENSOR_EVENT_WALK_ON : SENSOR_EVENT_WALK_OFF,
            partySquare, &world->party,
            context ? context->leaderHandThing : THING_NONE, &effects)) return 0;
    for (i = 0; i < effects.count; ++i) {
        const struct SensorEffect_Compat* effect = &effects.effects[i];
        struct SensorTriggerResult_Compat* trigger;
        const struct DungeonSensor_Compat* sensor;
        if (effect->sourceSensorIndex < 0 ||
            effect->sourceSensorIndex >= world->things->sensorCount) return 0;
        sensor = &world->things->sensors[effect->sourceSensorIndex];
        if (effect->kind != SENSOR_EFFECT_TOGGLE_REMOTE &&
            effect->kind != SENSOR_EFFECT_LOCAL_STEAL_XP &&
            effect->kind != SENSOR_EFFECT_LOCAL_DEFERRED) {
            emit(result, EMIT_SENSOR_EFFECT, effect->kind, effect->sensorType,
                isAddition ? SENSOR_EVENT_WALK_ON : SENSOR_EVENT_WALK_OFF,
                effect->textIndex);
            continue;
        }
        trigger = &triggers.results[triggers.count++];
        trigger->triggered = 1;
        trigger->sensorIndex = effect->sourceSensorIndex;
        trigger->sensorDisabled = effect->sourceOnceOnly;
        trigger->audible = effect->sourceAudible;
        trigger->isLocal = sensor->localEffect;
        trigger->effectKind = effect->kind == SENSOR_EFFECT_LOCAL_STEAL_XP
            ? SENSOR_EFFECT_ADD_XP : effect->kind;
        trigger->localEffectValue = effect->textIndex;
        trigger->resolvedEffect = effect->textIndex;
        trigger->delayTicks = effect->delayTicks;
        trigger->targetMapX = effect->destMapX;
        trigger->targetMapY = effect->destMapY;
        trigger->targetCell = effect->destCell;
        if (effect->kind == SENSOR_EFFECT_LOCAL_DEFERRED) rotation = effect;
    }
    /* The pendingSensorEffects array is a presentation ledger, not the
     * native timeline. Exhausting it must not suppress resident movement.
     * Preflight the actual supported F0268 queue rows separately. */
    for (i = 0; i < triggers.count; ++i) {
        const struct SensorTriggerResult_Compat* trigger = &triggers.results[i];
        struct SensorTriggerResult_Compat resolved;
        const struct DungeonMapDesc_Compat* map = &world->dungeon->maps[mapIndex];
        int squareType;
        if (trigger->isLocal) continue;
        if (trigger->targetMapX < 0 || trigger->targetMapX >= map->width ||
            trigger->targetMapY < 0 || trigger->targetMapY >= map->height) return 0;
        squareType = world->dungeon->tiles[mapIndex].squareData[
            trigger->targetMapX * map->height + trigger->targetMapY] >> 5;
        memset(&resolved, 0, sizeof(resolved));
        if (!F0724_SENSOR_ResolveEffectDispatch_Compat(
                &world->things->sensors[trigger->sensorIndex],
                trigger->resolvedEffect, squareType, mapX, mapY, &resolved)) return 0;
        if (resolved.targetEventType >= DM1_EVENT_CORRIDOR &&
            resolved.targetEventType <= DM1_EVENT_DOOR) ++eventsNeeded;
    }
    if (eventsNeeded > F0720c_TIMELINE_GetCapacity_Compat(&world->timeline) ||
        world->timeline.count >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline) - eventsNeeded)
        return 0;
    orch_f0267_dispatch_sensor_results_compat(world, &triggers,
        mapIndex, mapX, mapY, &receipts);
    if (rotation && (rotation->textIndex == DM1_EFFECT_CLEAR ||
                     rotation->textIndex == DM1_EFFECT_TOGGLE))
        (void)F0271_SENSOR_ProcessRotation_Compat(world,
            mapIndex, mapX, mapY, rotation->destCell, rotation->textIndex);
    orch_f0267_consume_slot_sensor_receipts_compat(world, &receipts, result, 0);
    return 1;
}

static int orch_f0267_stairs_exit_direction_compat(
    const struct DungeonDatState_Compat* dungeon,
    int mapIndex,
    int mapX,
    int mapY)
{
    const struct DungeonMapDesc_Compat* map;
    unsigned char square;
    int northSouth;
    int checkX;
    int checkY;
    int blocked = 1;

    if (!dungeon || !dungeon->maps || !dungeon->tiles ||
        mapIndex < 0 || mapIndex >= (int)dungeon->header.mapCount) return 0;
    map = &dungeon->maps[mapIndex];
    if (!dungeon->tiles[mapIndex].squareData || mapX < 0 || mapX >= map->width ||
        mapY < 0 || mapY >= map->height) return 0;
    square = dungeon->tiles[mapIndex].squareData[mapX * map->height + mapY];
    northSouth = (square & 0x08) ? 0 : 1;
    checkX = mapX + (northSouth ? 1 : 0);
    checkY = mapY + (northSouth ? 0 : -1);
    if (checkX >= 0 && checkX < map->width && checkY >= 0 && checkY < map->height) {
        int type = (dungeon->tiles[mapIndex].squareData[
            checkX * map->height + checkY] & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        blocked = (type == DUNGEON_ELEMENT_WALL || type == DUNGEON_ELEMENT_STAIRS);
    }
    return (blocked << 1) + northSouth;
}

static int orch_f0267_resolve_non_group_chain_compat(
    const struct GameWorld_Compat* world,
    unsigned short* inOutThing,
    int sourceMapX,
    int* inOutMapIndex,
    int* inOutMapX,
    int* inOutMapY,
    struct F0267ThingMoveResultPc34Compat* result)
{
    int remaining;
    int type;

    if (!world || !world->dungeon || !inOutThing || !inOutMapIndex ||
        !inOutMapX || !inOutMapY || !result) return 0;
    type = THING_GET_TYPE(*inOutThing);
    for (remaining = 100; remaining > 0; --remaining) {
        const struct DungeonMapDesc_Compat* map;
        unsigned char square;
        int squareType;
        if (*inOutMapIndex < 0 ||
            *inOutMapIndex >= (int)world->dungeon->header.mapCount) return 0;
        map = &world->dungeon->maps[*inOutMapIndex];
        if (!world->dungeon->tiles || !world->dungeon->tiles[*inOutMapIndex].squareData ||
            *inOutMapX < 0 || *inOutMapX >= map->width ||
            *inOutMapY < 0 || *inOutMapY >= map->height) return 0;
        square = world->dungeon->tiles[*inOutMapIndex].squareData[
            *inOutMapX * map->height + *inOutMapY];
        squareType = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        if (squareType == DUNGEON_ELEMENT_TELEPORTER && (square & 0x08)) {
            struct DungeonTeleporter_Compat teleporter;
            int selfTarget;
            if (!orch_find_teleporter_on_square_compat(
                    world, *inOutMapIndex, *inOutMapX, *inOutMapY,
                    &teleporter) ||
                /* MOVESENS.C F0267:454-486 gives all non-group Things the
                 * combined required scope: only CREATURES-only (1) is
                 * excluded, including the valid objects-only scope0. */
                teleporter.scope == 1 ||
                teleporter.targetMapIndex >= world->dungeon->header.mapCount) break;
            selfTarget = teleporter.targetMapIndex == *inOutMapIndex &&
                teleporter.targetMapX == *inOutMapX &&
                teleporter.targetMapY == *inOutMapY;
            *inOutMapIndex = teleporter.targetMapIndex;
            *inOutMapX = teleporter.targetMapX;
            *inOutMapY = teleporter.targetMapY;
            /* ReDMCSB MOVESENS.C F0267:454-486 admits these non-group
             * Things through scope0/2/3, never creatures-only scope1.
             * Lines 526-531 then apply F0263: a relative
             * rotation changes the placed C14 cell and direction; absolute
             * rotation changes only the direction.  The final F0249 handoff
             * publishes that direction to the authenticated M10 projection
             * while its C48/C49 receipt keeps the packed cell. */
            if (type == THING_TYPE_PROJECTILE) {
                DM1_V1_TeleporterDefPc34 rotationTeleporter;
                int rotatedDirection;
                int rotatedCell;

                memset(&rotationTeleporter, 0, sizeof(rotationTeleporter));
                rotationTeleporter.destFacing = (int)teleporter.rotation;
                rotationTeleporter.absoluteRotation = teleporter.absoluteRotation ? 1 : 0;
                if (!DM1_V1_ApplyTeleporterRotationF0267Pc34Compat(
                        DM1_V1_TELEPORTER_ROTATE_THING_PROJECTILE_PC34,
                        *inOutMapX, &rotationTeleporter,
                        result->projectileTeleporterDirectionValid
                            ? result->projectileTeleporterDirection : 0,
                        THING_GET_CELL(*inOutThing),
                        &rotatedDirection, &rotatedCell)) {
                    return 0;
                }
                *inOutThing = orch_thing_with_cell_compat(*inOutThing, rotatedCell);
                if (result->projectileTeleporterDirectionValid) {
                    result->projectileTeleporterDirection = rotatedDirection;
                }
            } else if (!teleporter.absoluteRotation && sourceMapX != -2) {
                /* MOVESENS.C F0267:529: F0215's associated object already
                 * inherited the projectile cell; CM2 prevents rotating twice. */
                *inOutThing = orch_thing_with_cell_compat(
                    *inOutThing, THING_GET_CELL(*inOutThing) + teleporter.rotation);
            }
            result->teleporterChainCount++;
            if (selfTarget) break;
            continue;
        }
        /* MOVESENS.C F0267:538 uses F0264's levitation result. In PC34
         * MEDIA593 this includes C15, so death smoke stays above a pit. */
        if (squareType == DUNGEON_ELEMENT_PIT && !result->levitates &&
            (square & 0x08) && !(square & 0x01)) {
            int target = orch_group_level_change_location_compat(
                world->dungeon, *inOutMapIndex, 1, inOutMapX, inOutMapY);
            if (target < 0) break;
            *inOutMapIndex = target;
            result->pitChainCount++;
            continue;
        }
        if (squareType == DUNGEON_ELEMENT_STAIRS && type != THING_TYPE_PROJECTILE &&
            !(square & 0x04)) {
            int exitDirection;
            int target = orch_group_level_change_location_compat(
                world->dungeon, *inOutMapIndex, 1, inOutMapX, inOutMapY);
            if (target < 0) break;
            *inOutMapIndex = target;
            exitDirection = orch_f0267_stairs_exit_direction_compat(
                world->dungeon, *inOutMapIndex, *inOutMapX, *inOutMapY);
            if (exitDirection == 0) --*inOutMapY;
            else if (exitDirection == 1) ++*inOutMapX;
            else if (exitDirection == 2) ++*inOutMapY;
            else --*inOutMapX;
            exitDirection = (exitDirection + 2) & 3;
            *inOutThing = orch_thing_with_cell_compat(*inOutThing,
                ((((THING_GET_CELL(*inOutThing) - exitDirection + 1) & 2) >> 1) +
                 exitDirection));
            result->stairsChainCount++;
            continue;
        }
        break;
    }
    if (remaining == 0) result->chainedMoveLimitHit = 1;
    return 1;
}

static int orch_f0267_move_owned_thing_compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult,
    int sourceKind)
{
    struct F0267ThingMoveResultPc34Compat result;
    struct F0267ThingMoveRequestPc34Compat resolvedRequest;
    int type;
    int thingIndex;
    int movedC25RuntimeIndex = -1;

    memset(&result, 0, sizeof(result));
    if (!world || !world->dungeon || !world->things || !request ||
        !world->things->loaded || request->thing == THING_NONE ||
        request->thing == THING_ENDOFLIST) {
        if (outResult) *outResult = result;
        return 0;
    }
    resolvedRequest = *request;
    type = THING_GET_TYPE(request->thing);
    thingIndex = THING_GET_INDEX(request->thing);
    result.thingType = type;
    if (type == THING_TYPE_PROJECTILE) {
        int projectileIndex = THING_GET_INDEX(request->thing);
        if (projectileIndex >= 0 && projectileIndex < PROJECTILE_LIST_CAPACITY) {
            const struct ProjectileInstance_Compat* live =
                &world->projectiles.entries[projectileIndex];
            if (live->reserved3 != 0 && live->slotIndex == projectileIndex) {
                result.projectileTeleporterDirectionValid = 1;
                result.projectileTeleporterDirection = live->direction & 3;
            }
        }
    }
    /* C04 owns active-group state, collision deferral and C04 rotation in
     * the existing F0267 branch.  Keeping it there prevents this common
     * object route from changing source C04 move ordering. */
    if (type == THING_TYPE_GROUP || type < THING_TYPE_WEAPON ||
        type > THING_TYPE_EXPLOSION ||
        !orch_f0267_validate_raw_live_thing_owner_compat(
            world->things, request->thing) ||
        (sourceKind == ORCH_F0267_SOURCE_SQUARE &&
         !orch_f0267_thing_is_present_on_square_compat(
            world, request->sourceMapIndex, request->sourceMapX,
            request->sourceMapY, request->thing)) ||
        (sourceKind != ORCH_F0267_SOURCE_SQUARE &&
         sourceKind != ORCH_F0267_SOURCE_FRESH_DROP &&
         sourceKind != ORCH_F0267_SOURCE_DETACHED_SLOT &&
         sourceKind != ORCH_F0267_SOURCE_PROJECTILE_SLOT) ||
        ((sourceKind == ORCH_F0267_SOURCE_DETACHED_SLOT ||
          sourceKind == ORCH_F0267_SOURCE_PROJECTILE_SLOT) &&
         (type < THING_TYPE_WEAPON || type > THING_TYPE_JUNK ||
          thingIndex < 0 || thingIndex >= world->things->thingCounts[type] ||
          !world->things->rawThingData[type] ||
          r_u16(world->things->rawThingData[type] +
                thingIndex * s_orch_thing_data_byte_count[type]) !=
              orch_next_thing_compat(world->things, request->thing)))) {
        if (outResult) *outResult = result;
        return 0;
    }
    if (sourceKind == ORCH_F0267_SOURCE_FRESH_DROP &&
        ((type != THING_TYPE_WEAPON && type != THING_TYPE_ARMOUR &&
          type != THING_TYPE_JUNK) ||
         !world->things->rawThingData[type] ||
         THING_GET_INDEX(request->thing) >= world->things->thingCounts[type] ||
         r_u16(world->things->rawThingData[type] +
               THING_GET_INDEX(request->thing) * 4) != THING_ENDOFLIST ||
         orch_next_thing_compat(world->things, request->thing) != THING_ENDOFLIST)) {
        if (outResult) *outResult = result;
        return 0;
    }

    result.levitates = F0264_DM1_MOVE_IsLevitating_Compat(type, 0);
    /* MOVESENS.C F0264:151-157: C15 levitation is edition-sensitive.
     * Resolve before physical/sensor/RNG work; unknown is not PC34. */
    if (type == THING_TYPE_EXPLOSION &&
        !DM1_V1_MoveExplosionLevitatesForPolicy_Compat(
            world->dungeon->dm1MoveExplosionLevitationPolicy,
            &result.levitates)) {
        if (outResult) *outResult = result;
        return 0;
    }
    /* F0249:1434-1452 relocates C25.C.Slot. Authenticate the matching
     * compact runtime projection before unlinking, while its source square
     * still owns that exact C15. Projection slots need not equal C15 slots. */
    if (type == THING_TYPE_EXPLOSION && sourceKind == ORCH_F0267_SOURCE_SQUARE) {
        for (int i = 0; i < world->timeline.count; ++i) {
            unsigned short sourceThing;
            const struct TimelineEvent_Compat *event = &world->timeline.events[i];
            if (event->kind == TIMELINE_EVENT_EXPLOSION_ADVANCE &&
                orch_c25_find_source_thing_compat(world, event, &sourceThing) &&
                sourceThing == request->thing) {
                if (movedC25RuntimeIndex >= 0) {
                    if (outResult) *outResult = result;
                    return 0;
                }
                movedC25RuntimeIndex = event->aux0;
            }
        }
    }
    result.valid = 1;
    if (!orch_f0267_resolve_non_group_chain_compat(
            world, &resolvedRequest.thing, request->sourceMapX,
            &resolvedRequest.destinationMapIndex,
            &resolvedRequest.destinationMapX, &resolvedRequest.destinationMapY, &result)) {
        if (outResult) *outResult = result;
        return 0;
    }
    result.finalMapIndex = resolvedRequest.destinationMapIndex;
    result.finalMapX = resolvedRequest.destinationMapX;
    result.finalMapY = resolvedRequest.destinationMapY;
    result.finalThing = resolvedRequest.thing;
    if (sourceKind != ORCH_F0267_SOURCE_SQUARE) {
        unsigned char square;
        int sftIndex, used = 0, m, i, count = 0, column = 0;
        unsigned short cursor;
        if (!world->things->squareFirstThings ||
            !orch_read_square_byte_compat(world->dungeon, result.finalMapIndex,
                result.finalMapX, result.finalMapY, &square)) return 0;
        /* F0514 uses cumulative column bases even when the destination
         * was empty. Validate those bases before any F0276 sensor effects. */
        if (!world->dungeon->columnsCumulativeSquareFirstThingCount) return 0;
        for (m = 0; m < world->dungeon->header.mapCount; ++m) {
            int x, height = world->dungeon->maps[m].height;
            if (!world->dungeon->tiles[m].squareData ||
                world->dungeon->maps[m].width * height >
                    world->dungeon->tiles[m].squareCount) return 0;
            for (x = 0; x < world->dungeon->maps[m].width; ++x, ++column) {
                if (column >= world->dungeon->dungeonColumnCount ||
                    world->dungeon->columnsCumulativeSquareFirstThingCount[column] != used)
                    return 0;
                for (i = 0; i < height; ++i)
                    used += !!(world->dungeon->tiles[m].squareData[x * height + i] &
                               DUNGEON_SQUARE_MASK_THING_LIST);
            }
        }
        if (column != world->dungeon->dungeonColumnCount ||
            used > world->things->squareFirstThingCount) return 0;
        sftIndex = orch_square_first_thing_list_index_compat(world->dungeon,
            result.finalMapIndex, result.finalMapX, result.finalMapY);
        if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;
        if (!(square & DUNGEON_SQUARE_MASK_THING_LIST)) {
            if (!world->dungeon->columnsCumulativeSquareFirstThingCount ||
                world->things->squareFirstThings[world->things->squareFirstThingCount - 1] != THING_NONE)
                return 0;
            if (used >= world->things->squareFirstThingCount) return 0;
        } else {
            cursor = world->things->squareFirstThings[sftIndex];
            while (cursor != THING_ENDOFLIST && cursor != THING_NONE && count++ < 63) {
                if ((cursor & 0x3fffu) == (request->thing & 0x3fffu)) return 0;
                cursor = orch_next_thing_compat(world->things, cursor);
            }
            if (cursor != THING_ENDOFLIST) return 0;
        }
    }
    if (type == THING_TYPE_EXPLOSION) {
        struct SensorTriggerResultList_Compat admitted;
        if ((!result.levitates && sourceKind == ORCH_F0267_SOURCE_SQUARE &&
             !F0276_SENSOR_EvaluateExplosionChangeWithParty_Compat(world->dungeon,
                world->things,request->sourceMapIndex,request->sourceMapX,request->sourceMapY,
                request->thing,0,world->partyMapIndex==request->sourceMapIndex &&
                world->party.mapX==request->sourceMapX && world->party.mapY==request->sourceMapY,&admitted)) ||
            !F0276_SENSOR_EvaluateExplosionChangeWithParty_Compat(world->dungeon,
                world->things,result.finalMapIndex,result.finalMapX,result.finalMapY,
                result.finalThing,1,world->partyMapIndex==result.finalMapIndex &&
                world->party.mapX==result.finalMapX && world->party.mapY==result.finalMapY,&admitted)) {
            if (outResult) *outResult=result;
            return 0;
        }
    }
    /* ReDMCSB MOVESENS.C:F0267 lines 799-807 runs F0276 before the
     * source unlink for ordinary things. C14 always levitates; C15 follows
     * its independently bound F0264 edition policy at departure. */
    if (sourceKind == ORCH_F0267_SOURCE_SQUARE && !result.levitates) {
        result.sourceSensorPasses = orch_f0267_sensor_pass_dispatch_compat(
            world, resolvedRequest.sourceMapIndex, resolvedRequest.sourceMapX,
            resolvedRequest.sourceMapY, resolvedRequest.thing, 0, &result);
    }
    if (sourceKind == ORCH_F0267_SOURCE_SQUARE &&
        !orch_unlink_thing_from_square_compat(
            world, resolvedRequest.sourceMapIndex, resolvedRequest.sourceMapX,
            resolvedRequest.sourceMapY, resolvedRequest.thing)) {
        if (outResult) *outResult = result;
        return 0;
    }
    result.sourceUnlinked = sourceKind == ORCH_F0267_SOURCE_SQUARE;

    /* MOVESENS.C F0267:893 excludes C14 only at the destination.
     * Preserve BUG0_29: even a levitating C15 can trigger a floor/wall sensor.
     * Source departure still uses the separate F0264 levitation rule. */
    if (type != THING_TYPE_PROJECTILE) {
        result.destinationSensorPasses = orch_f0267_sensor_pass_dispatch_compat(
            world, resolvedRequest.destinationMapIndex, resolvedRequest.destinationMapX,
            resolvedRequest.destinationMapY, resolvedRequest.thing, 1, &result);
    }
    if (!(sourceKind != ORCH_F0267_SOURCE_SQUARE &&
          world->dungeon->columnsCumulativeSquareFirstThingCount
        ? orch_link_thing_to_list_receipts_pc34(world, resolvedRequest.thing, THING_ENDOFLIST,
            resolvedRequest.destinationMapIndex, resolvedRequest.destinationMapX,
            resolvedRequest.destinationMapY)
        : orch_link_thing_to_square_tail_compat(
            world, resolvedRequest.destinationMapIndex, resolvedRequest.destinationMapX,
            resolvedRequest.destinationMapY, resolvedRequest.thing))) {
        /* A failed destination link is not allowed to discard an original
         * Thing. Restore its source position before reporting failure. */
        if (sourceKind == ORCH_F0267_SOURCE_SQUARE)
            (void)orch_link_thing_to_square_tail_compat(
            world, resolvedRequest.sourceMapIndex, resolvedRequest.sourceMapX,
            resolvedRequest.sourceMapY, resolvedRequest.thing);
        result.sourceUnlinked = 0;
        if (outResult) *outResult = result;
        return 0;
    }
    result.destinationLinked = 1;
    result.moved = 1;
    if (type == THING_TYPE_PROJECTILE || type == THING_TYPE_EXPLOSION) {
        result.timelineRelocationCount =
            DM1_V1_F0249_RelocateTimelineForMovedThingPc34Compat(
                world->timeline.events, world->timeline.count, type,
                THING_GET_INDEX(resolvedRequest.thing),
                result.finalMapIndex, result.finalMapX, result.finalMapY,
                THING_GET_CELL(result.finalThing));
        if (result.timelineRelocationCount < 0) {
            /* F0249 is a post-move event-coordinate repair only. A malformed
             * timeline must not turn a successful source-list move into an
             * invented event or mutate an unrelated queue entry. */
            result.timelineRelocationCount = 0;
        }
    }
    if (movedC25RuntimeIndex >= 0) {
        struct ExplosionInstance_Compat *live =
            &world->explosions.entries[movedC25RuntimeIndex];
        live->mapIndex = result.finalMapIndex;
        live->mapX = result.finalMapX;
        live->mapY = result.finalMapY;
        live->cell = THING_GET_CELL(result.finalThing);
        for (int i = 0; i < world->timeline.count; ++i) {
            struct TimelineEvent_Compat *event = &world->timeline.events[i];
            if (event->kind != TIMELINE_EVENT_EXPLOSION_ADVANCE ||
                event->aux0 != movedC25RuntimeIndex) continue;
            live->sourceC25Priority = event->aux4;
            if (!((uint32_t)event->aux4 & DM1_C25_OWNER_PRESENT_PC34)) {
                const unsigned char *raw = dm1_v1_dungeon_get_thing_data_pc34(
                    world->things, result.finalThing);
                /* A legacy full-record receipt includes mutable Next. Only
                 * this authenticated move may publish its new layout. */
                live->sourceC15Fingerprint = dm1_v1_c15_layout_fingerprint_pc34(raw, 4u);
                event->aux3 = (int)live->sourceC15Fingerprint;
            }
        }
    }
    if (type == THING_TYPE_PROJECTILE) {
        int projectileIndex = THING_GET_INDEX(result.finalThing);
        if (projectileIndex >= 0 && projectileIndex < PROJECTILE_LIST_CAPACITY) {
            struct ProjectileInstance_Compat* live =
                &world->projectiles.entries[projectileIndex];
            /* F0249 has already moved the authenticated C14 and its C48/C49
             * receipt. Keep the matching live M10 projection on that same
             * teleporter/materialized square so the next F0217 damage pass
             * cannot resolve at the old location. */
            if (live->reserved3 != 0 && live->slotIndex == projectileIndex) {
                live->mapIndex = result.finalMapIndex;
                live->mapX = result.finalMapX;
                live->mapY = result.finalMapY;
                live->cell = THING_GET_CELL(result.finalThing);
            }
        }
    }
    if (type == THING_TYPE_PROJECTILE &&
        result.projectileTeleporterDirectionValid) {
        int projectileIndex = THING_GET_INDEX(result.finalThing);
        if (projectileIndex >= 0 && projectileIndex < PROJECTILE_LIST_CAPACITY) {
            struct ProjectileInstance_Compat* live =
                &world->projectiles.entries[projectileIndex];
            if (live->reserved3 != 0 && live->slotIndex == projectileIndex) {
                live->direction = result.projectileTeleporterDirection;
            }
        }
    }
    if (outResult) *outResult = result;
    return 1;
}

int F0267_MOVE_MoveThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult)
{
    return orch_f0267_move_owned_thing_compat(
        world, request, outResult, ORCH_F0267_SOURCE_SQUARE);
}

int F0267_MOVE_DropGroupSlotThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult)
{
    return orch_f0267_move_owned_thing_compat(
        world, request, outResult, ORCH_F0267_SOURCE_DETACHED_SLOT);
}

int F0267_MOVE_DropDetachedSlotThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult)
{
    if (!request || request->sourceMapX != -1) {
        if (outResult) memset(outResult, 0, sizeof(*outResult));
        return 0;
    }
    return orch_f0267_move_owned_thing_compat(
        world, request, outResult, ORCH_F0267_SOURCE_DETACHED_SLOT);
}

int F0267_MOVE_DropProjectileSlotThingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,
    const struct F0267ThingMoveRequestPc34Compat* request,
    struct F0267ThingMoveResultPc34Compat* outResult)
{
    if (!request || request->sourceMapX != -2) {
        if (outResult) memset(outResult, 0, sizeof(*outResult));
        return 0;
    }
    return orch_f0267_move_owned_thing_compat(
        world, request, outResult, ORCH_F0267_SOURCE_PROJECTILE_SLOT);
}

/* ReDMCSB TIMELINE.C F0249:1352-1465 snapshots the source square before
 * moving its Things through F0267, because a move can unlink a later entry
 * or loop back onto the same square. Party and GROUP use their own F0267
 * branches; this helper owns only the ordinary type C05..C15 chain that the
 * public F0267 object route can faithfully materialize today. */
static int orch_f0249_move_non_group_square_things_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct TickResult_Compat* result)
{
    unsigned short snapshot[64];
    unsigned short thing;
    int squareFirstThingIndex;
    int snapshotCount = 0;
    int safety = 0;
    int i;
    unsigned char square;

    if (!world || !world->dungeon || !world->things ||
        !world->things->loaded || !world->things->squareFirstThings) {
        return 0;
    }
    /* TIMELINE.C F0249:1390-1401 re-reads F0162 after the group move.
     * F0164 can remove the last source owner and compact SFT. The insertion
     * index then belongs to a later square, not to this now-empty source. */
    if (!orch_read_square_byte_compat(world->dungeon, mapIndex, mapX, mapY,
                                      &square)) return 0;
    if (!(square & DUNGEON_SQUARE_MASK_THING_LIST)) return 1;
    squareFirstThingIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (squareFirstThingIndex < 0 ||
        squareFirstThingIndex >= world->things->squareFirstThingCount) {
        return 0;
    }

    thing = world->things->squareFirstThings[squareFirstThingIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST &&
           safety++ < (int)(sizeof(snapshot) / sizeof(snapshot[0]))) {
        int type = THING_GET_TYPE(thing);
        unsigned short nextThing = orch_next_thing_compat(world->things, thing);

        /* F0249 moves the GROUP before later Things. Its active-group,
         * fall-damage and timeline work belongs to the existing group F0267
         * route, so do not misroute it through the ordinary object path. */
        if (type > THING_TYPE_GROUP && type <= THING_TYPE_EXPLOSION) {
            snapshot[snapshotCount++] = thing;
        }
        thing = nextThing;
    }

    for (i = 0; i < snapshotCount; ++i) {
        struct F0267ThingMoveRequestPc34Compat request;
        struct F0267ThingMoveResultPc34Compat moveResult;
        int thingType = THING_GET_TYPE(snapshot[i]);

        memset(&request, 0, sizeof(request));
        memset(&moveResult, 0, sizeof(moveResult));
        request.thing = snapshot[i];
        request.sourceMapIndex = mapIndex;
        request.sourceMapX = mapX;
        request.sourceMapY = mapY;
        request.destinationMapIndex = mapIndex;
        request.destinationMapX = mapX;
        request.destinationMapY = mapY;
        /* A prior F0249 move can have consumed this snapshot entry. F0267
         * validates source membership and makes that case a no-op. */
        if (!F0267_MOVE_MoveThingOnLoadedChain_Compat(
                world, &request, &moveResult) || !moveResult.moved) continue;
        /* MOVESENS.C F0276:1782 emits the audible move receipt even for
         * ordinary C05..C10 Things moved by TIMELINE.C F0249. */
        orch_f0267_consume_slot_sensor_receipts_compat(world, &moveResult, result, 0);
        if (thingType == DM1_F0249_THING_PROJECTILE_PC34 ||
            thingType == DM1_F0249_THING_EXPLOSION_PC34) {
            /* ReDMCSB TIMELINE.C F0249:1420-1452 repairs runtime event
             * coordinates only after F0267 has published the final chain
             * location and cell. Fluxcage removal remains source-faithfully
             * excluded inside the DM1-owned relocation helper. */
            (void)DM1_V1_F0249_RelocateTimelineForMovedThingPc34Compat(
                world->timeline.events, world->timeline.count, thingType,
                THING_GET_INDEX(snapshot[i]), moveResult.finalMapIndex,
                moveResult.finalMapX, moveResult.finalMapY,
                THING_GET_CELL(moveResult.finalThing));
        }
    }
    return 1;
}

static int orch_drop_creature_fixed_possessions_compat(
    struct GameWorld_Compat* world,
    int creatureType,
    int sourceCell,
    int mapIndex,
    int mapX,
    int mapY,
    int* outSoundId)
{
    struct OrchFixedDropContext ctx = {world, mapIndex, mapX, mapY, 0, THING_NONE};
    int weaponDropped = 0;

    if (outSoundId) *outSoundId = -1;
    if (!world || !world->things) return 0;
    if (!F0824_DM1_GROUP_MaterializeFixedPossessionDrops_Compat(
            creatureType, sourceCell, &world->masterRng,
            orch_reserve_fixed_drop, orch_publish_fixed_drop, &ctx, &weaponDropped)) {
        return 0;
    }
    /* ReDMCSB GROUP.C F0186:644 requests the classified sound even when
     * every F0166 allocation failed; materialized count is independent. */
    if (outSoundId && F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, creatureType) &&
        (F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, creatureType)->attributes & CREATURE_ATTR_MASK_DROP_FIXED)) {
        *outSoundId = weaponDropped ? 0 : ORCH_SOUND_WOODEN_THUD_PC34;
    }
    return ctx.droppedAny;
}

int F0186_GROUP_MaterializeFixedDropsOnWorld_Compat(
    struct GameWorld_Compat* world, int creatureType, int sourceCell,
    int mapIndex, int mapX, int mapY, int* outSoundId)
{
    unsigned char square;
    if (outSoundId) *outSoundId = -1;
    if (!world || !world->things || !world->things->loaded ||
        !orch_read_square_byte_compat(world->dungeon, mapIndex, mapX, mapY, &square))
        return -1;
    return orch_drop_creature_fixed_possessions_compat(
        world, creatureType, sourceCell, mapIndex, mapX, mapY, outSoundId);
}

static int orch_drop_moving_fixed_possessions_compat(
    struct GameWorld_Compat* world,
    int creatureType,
    const unsigned char* cells,
    int cellCount,
    int mapIndex,
    int mapX,
    int mapY)
{
    int i;
    int droppedAny = 0;
    DM1_MeleeF0190FixedDropCellsPlanPc34 plan;

    memset(&plan, 0, sizeof(plan));
    if (!dm1_v1_melee_moving_fixed_drop_cells_plan_f0187_pc34(
            cells, cellCount, &plan) ||
        !plan.valid) {
        return 0;
    }
    for (i = 0; i < plan.dropCellCount; ++i) {
        droppedAny |= orch_drop_creature_fixed_possessions_compat(
            world, creatureType, plan.dropCells[i], mapIndex, mapX, mapY,
            NULL);
    }
    return droppedAny || plan.dropCellCount == 0;
}

static int orch_drop_group_slot_possessions_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int mapIndex,
    int mapX,
    int mapY,
    int* outSoundId,
    struct TickResult_Compat* result);

static int orch_drop_group_f0267_rejection_possessions_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const unsigned char* movingFixedDropCells,
    int movingFixedDropCellCount,
    int mapIndex,
    int mapX,
    int mapY)
{
    if (!world || !group) return 0;
    (void)orch_drop_moving_fixed_possessions_compat(
        world, group->creatureType, movingFixedDropCells,
        movingFixedDropCellCount, mapIndex, mapX, mapY);
    /* ReDMCSB MOVESENS.C:F0267:656-663 calls F0187 for recorded moving
     * creature cells, then F0188 for GROUP.Slot. It does not drop fixed
     * possessions for every remaining C04 cell during route rejection. */
    return orch_drop_group_slot_possessions_compat(
        world, group, mapIndex, mapX, mapY, NULL, NULL);
}

static int orch_apply_group_move_removal_plan_f0267_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const unsigned char* movingFixedDropCells,
    int movingFixedDropCellCount,
    int fallKilledGroup,
    int creatureAllowedOnDestinationMap,
    int sourceMapX,
    int sourceMapY,
    int destinationMapIndex,
    int destinationMapX,
    int destinationMapY,
    struct TickResult_Compat* result)
{
    DM1_V1_GroupMoveRemovalPlanPc34 plan;

    if (!world || !group) return 0;
    memset(&plan, 0, sizeof(plan));
    if (!DM1_V1_PlanGroupMoveRemovalAfterPitTeleporterF0267Pc34Compat(
            fallKilledGroup, creatureAllowedOnDestinationMap,
            sourceMapX, sourceMapY, destinationMapX, destinationMapY,
            &plan)) {
        return 0;
    }
    if (!plan.movePrevented) return 1;
    if (plan.dropMovingCreatureFixedPossessions) {
        (void)orch_drop_moving_fixed_possessions_compat(
            world, group->creatureType, movingFixedDropCells,
            movingFixedDropCellCount, destinationMapIndex,
            plan.dropMapX, plan.dropMapY);
    }
    if (plan.dropGroupPossessions) {
        /* MOVESENS.C:F0267:656-663 routes fixed drops only through the
         * recorded F0187 moving-cell receipt above; F0188 owns GROUP.Slot. */
        return orch_drop_group_slot_possessions_compat(
            world, group, destinationMapIndex, plan.dropMapX, plan.dropMapY,
            NULL, result);
    }
    return 1;
}

static void orch_apply_moving_killed_all_afterplay_f0190_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    const struct DungeonGroup_Compat* group,
    int sourceSquareKnown,
    int sourceMapIndex,
    int sourceMapX,
    int sourceMapY,
    int sourceCell,
    int destinationMapIndex,
    int destinationMapX,
    int destinationMapY)
{
    struct DM1CreatureInfo_Compat creatureInfo;
    DM1_MeleeF0190MovingKilledAllAfterplayInputPc34 input;
    DM1_MeleeF0190MovingKilledAllAfterplayPlanPc34 plan;

    if (!world || !group || !sourceSquareKnown) return;
    if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,
            (int)group->creatureType, &creatureInfo)) {
        return;
    }
    memset(&input, 0, sizeof(input));
    memset(&plan, 0, sizeof(plan));
    input.outcome = COMBAT_OUTCOME_KILLED_ALL_CREATURES;
    input.groupIndex = groupIndex;
    input.creatureAttributes = creatureInfo.attributes;
    input.sourceMapIndex = sourceMapIndex;
    input.sourceMapX = sourceMapX;
    input.sourceMapY = sourceMapY;
    input.sourceCell = sourceCell;
    input.destinationMapIndex = destinationMapIndex;
    input.destinationMapX = destinationMapX;
    input.destinationMapY = destinationMapY;
    input.currentTick = world->gameTick;

    /* ReDMCSB GROUP.C F0190:834-839 defers F0188/F0189 for a moving
     * final creature, while lines 907-917 still call F0213 at P0371/P0372.
     * MOVESENS.C F0267:656-663 owns the later destination drops/delete.
     * Do not invent a source coordinate for C60/C61 or C006 routes. */
    if (!dm1_v1_melee_moving_killed_all_afterplay_plan_f0190_pc34(
            &input, &plan) || !plan.valid ||
        !plan.shouldPresentSourceSmoke ||
        !plan.requiresDeferredDestinationCleanup) {
        return;
    }
    (void)orch_create_explosion_with_fallback_compat(
        world, &plan.sourceSmokeCreateInput,
        plan.sourceSmokeCreateInput.centered ? 0 :
        plan.sourceSmokeCreateInput.cell);
}

static int orch_damage_group_by_pit_fall_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    unsigned char movingFixedDropCells[4],
    int* movingFixedDropCellCount,
    int* outFinalKillCell)
{
    int originalCount;
    int creatureIndex;
    int killedAny = 0;

    if (outFinalKillCell) *outFinalKillCell = EXPLOSION_CELL_CENTERED;
    if (!world || !group) return 0;
    if (movingFixedDropCellCount) *movingFixedDropCellCount = 0;
    originalCount = group->count;
    if (originalCount < 0) originalCount = 0;
    if (originalCount > 3) originalCount = 3;

    /* ReDMCSB GROUP.C:F0191:958-968 resets the moving fixed-drop cell
     * accumulator, then damages each creature from Count down to 0 with
     * attack 20 adjusted by random(6). GROUP.C:F0190:831-847 records the
     * killed creature cell for moving fixed-possession drops instead of
     * dropping them on the source map; F0190:892-905 then compacts HP/cells. */
    for (creatureIndex = originalCount; creatureIndex >= 0; --creatureIndex) {
        int damage = 17 + F0732_COMBAT_RngRandom_Compat(&world->masterRng, 6);
        if (creatureIndex > group->count) continue;
        if ((int)group->health[creatureIndex] <= damage) {
            int currentCount = group->count;
            int shiftIndex;
            int killedCell = orch_group_creature_cell_compat(group, creatureIndex);
            killedAny = 1;
            if (currentCount <= 0) {
                group->health[0] = 0;
                if (outFinalKillCell) *outFinalKillCell = killedCell;
                return 2;
            }
            if (movingFixedDropCells && movingFixedDropCellCount &&
                *movingFixedDropCellCount < 4) {
                movingFixedDropCells[(*movingFixedDropCellCount)++] =
                    (unsigned char)(killedCell & 0xFF);
            }
            for (shiftIndex = creatureIndex; shiftIndex < currentCount; ++shiftIndex) {
                group->health[shiftIndex] = group->health[shiftIndex + 1];
                if (group->cells != 0xFFu) {
                    int nextCell = orch_group_creature_cell_compat(group, shiftIndex + 1);
                    group->cells = (unsigned char)orch_group_set_creature_cell_compat(
                        group->cells, shiftIndex, nextCell);
                }
            }
            group->health[currentCount] = 0;
            if (group->cells != 0xFFu) {
                group->cells = (unsigned char)(group->cells & 0x3Fu);
            }
            group->count = (unsigned char)(currentCount - 1);
        } else {
            group->health[creatureIndex] = (unsigned short)(group->health[creatureIndex] - damage);
        }
    }
    return killedAny ? 1 : 0;
}

static int orch_drop_group_slot_possessions_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int mapIndex,
    int mapX,
    int mapY,
    int* outSoundId,
    struct TickResult_Compat* result)
{
    int sftIndex;
    unsigned short thing;
    int i;
    DM1_MeleeF0188GroupSlotDropInputPc34 in;
    DM1_MeleeF0188GroupSlotDropPlanPc34 plan;

    if (outSoundId) *outSoundId = -1;
    if (!world || !group || !world->dungeon || !world->things) return 0;
    thing = group->slot;
    if (thing == THING_NONE || thing == THING_ENDOFLIST) return 1;

    sftIndex = orch_square_first_thing_list_index_compat(world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    memset(&in, 0, sizeof(in));
    memset(&plan, 0, sizeof(plan));
    in.slotHead = thing;
    while (thing != THING_NONE && thing != THING_ENDOFLIST &&
           in.chainEntryCount < DM1_MELEE_F0188_GROUP_SLOT_DROP_MAX_PC34) {
        unsigned short nextThing;
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);

        /* Validate the complete source chain before the first RNG draw or
         * move. F0267's raw-owner guard only covers projectiles/explosions;
         * ReDMCSB GROUP.C F0188:724-732 assumes each Slot link is a live item. */
        if (type < THING_TYPE_WEAPON || type > THING_TYPE_JUNK ||
            index < 0 || index >= world->things->thingCounts[type] ||
            !world->things->rawThingData[type]) {
            return 0;
        }
        nextThing = orch_next_thing_compat(world->things, thing);
        if (r_u16(world->things->rawThingData[type] + index * 4) != nextThing) {
            return 0;
        }
        in.chain[in.chainEntryCount].thing = thing;
        in.chain[in.chainEntryCount].nextThing = nextThing;
        ++in.chainEntryCount;
        thing = nextThing;
    }
    if (!dm1_v1_melee_group_slot_drop_plan_f0188_pc34(&in, &plan) ||
        !plan.valid || !plan.shouldDrop || plan.truncated) {
        return 0;
    }
    for (i = 0; i < plan.stepCount; ++i) {
        struct F0267ThingMoveRequestPc34Compat request;
        struct F0267ThingMoveResultPc34Compat moveResult;
        int cell = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 4);

        memset(&request, 0, sizeof(request));
        memset(&moveResult, 0, sizeof(moveResult));
        request.thing = (unsigned short)((plan.steps[i].sourceThing & 0x3fffu) |
                                         ((unsigned short)cell << 14));
        request.sourceMapIndex = mapIndex;
        request.sourceMapX = -1;
        request.sourceMapY = 0;
        request.destinationMapIndex = mapIndex;
        request.destinationMapX = mapX;
        request.destinationMapY = mapY;
        /* ReDMCSB GROUP.C F0188:724-732 snapshots Next, draws one cell, then
         * calls MOVESENS.C F0267 with CM1_MAPX_NOT_ON_A_SQUARE before the next
         * cell draw. F0267 owns the off-square item and destination sensors,
         * including teleporter/pit/stairs chains. */
        if (!orch_f0267_move_owned_thing_compat(
                world, &request, &moveResult,
                ORCH_F0267_SOURCE_DETACHED_SLOT) || !moveResult.moved) {
            /* F0188's source path assumes F0267 can place every valid Slot
             * entry. If the bounded native route rejects one, retain that
             * entry and its unprocessed tail instead of clearing them below. */
            group->slot = plan.steps[i].sourceThing;
            return 0;
        }
        orch_f0267_consume_slot_sensor_receipts_compat(world, &moveResult, result, 0);
    }
    if (outSoundId) *outSoundId = plan.soundId;
    return 1;
}

/* GROUP.C F0189:759-766. Keep this independent of F0188: ENDGAME.C
 * F0446:915-922 deletes other groups without dropping their possessions. */
static int orch_delete_group_f0189_compat(
    struct GameWorld_Compat* world, unsigned short thing,
    int mapIndex, int mapX, int mapY, struct TickResult_Compat* result)
{
    int index = THING_GET_INDEX(thing);
    struct DungeonGroup_Compat* group = &world->things->groups[index];
    struct F0267ThingMoveResultPc34Compat removal;
    memset(group->health, 0, sizeof(group->health));
    /* Raw and decoded C04 are the same source object. Publish the cleared
     * health before F0276 inspects the departing group. */
    orch_write_raw_group_compat(world->things, index);
    if (!orch_unlink_thing_from_square_compat(world, mapIndex, mapX, mapY, thing)) return 0;
    memset(&removal, 0, sizeof(removal));
    (void)orch_f0267_sensor_pass_dispatch_compat(world,
        mapIndex, mapX, mapY, thing, 0, &removal);
    orch_f0267_consume_slot_sensor_receipts_compat(world, &removal, result, 0);
    group->next = THING_NONE;
    orch_write_raw_group_compat(world->things, index);
    if (mapIndex == world->partyMapIndex) orch_remove_active_group_state_compat(world, index);
    return orch_delete_group_reaction_events_f0181_compat(world, mapIndex, mapX, mapY);
}

int F0189_ORCH_DeleteGroup_Compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    struct TickResult_Compat* result)
{
    unsigned short thing;
    int index;
    const struct DungeonGroup_Compat* group;
    const unsigned char* raw;
    if (!world || !result || !world->dungeon || !world->things ||
        !world->dungeon->maps || mapIndex < 0 ||
        mapIndex >= world->dungeon->header.mapCount || mapX < 0 || mapY < 0 ||
        mapX >= world->dungeon->maps[mapIndex].width ||
        mapY >= world->dungeon->maps[mapIndex].height) return 0;
    thing = dm1_v1_group_get_thing_f0175_pc34(
        world->dungeon, world->things, mapIndex, mapX, mapY);
    if (thing == THING_ENDOFLIST) return 1;
    index = THING_GET_INDEX(thing);
    if (thing == THING_NONE || THING_GET_TYPE(thing) != THING_TYPE_GROUP ||
        !world->things->groups || index >= world->things->groupCount ||
        index >= world->things->thingCounts[THING_TYPE_GROUP] ||
        !world->things->rawThingData[THING_TYPE_GROUP]) return 0;
    group = &world->things->groups[index];
    raw = world->things->rawThingData[THING_TYPE_GROUP] + index * 16;
    if (group->next == THING_NONE || r_u16(raw) != group->next ||
        r_u16(raw + 2) != group->slot || raw[4] != group->creatureType ||
        group->count > 3 || ((r_u16(raw + 14) >> 5) & 3) != group->count)
        return 0;
    for (int i = 0; i < 4; ++i)
        if (r_u16(raw + 6 + i * 2) != group->health[i]) return 0;
    if (mapIndex == world->partyMapIndex &&
        orch_find_active_group_state_index_compat(world, index) < 0) return 0;
    return orch_delete_group_f0189_compat(world, thing, mapIndex, mapX, mapY, result);
}

static int orch_f0267_party_clear_destination_group_compat(
    struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    struct TickResult_Compat* result)
{
    unsigned short thing = dm1_v1_group_get_thing_f0175_pc34(
        world->dungeon, world->things, mapIndex, mapX, mapY);
    struct DungeonGroup_Compat* group;
    const unsigned char* raw;
    const struct CreatureBehaviorProfile_Compat* profile;
    unsigned int cells;
    int index, sound = -1;
    if (thing == THING_ENDOFLIST) return 1;
    index = THING_GET_INDEX(thing);
    if (THING_GET_TYPE(thing) != THING_TYPE_GROUP || !world->things->groups ||
        index >= world->things->groupCount ||
        index >= world->things->thingCounts[THING_TYPE_GROUP] ||
        !world->things->rawThingData[THING_TYPE_GROUP]) return 0;
    group = &world->things->groups[index];
    raw = world->things->rawThingData[THING_TYPE_GROUP] + index * 16;
    /* The F0175 identity above is a genuine square-list owner. Admit its
     * native allocated C04 only when immutable/link payload agrees with
     * the decoded record, as in the other native group adapters. */
    if (group->next == THING_NONE || r_u16(raw) != group->next ||
        r_u16(raw + 2) != group->slot || raw[4] != group->creatureType)
        return 0;
    if (group->count > 3) return 0;
    profile = F0890e_ORCH_GetCreatureProfileForWorld_Compat(world, group->creatureType);
    if (!profile) return 0;
    /* GROUP.C F0188:718-727 drops every creature's fixed possessions
     * before the carried Slot chain, descending original creature order. */
    if (profile->attributes & CREATURE_ATTR_MASK_DROP_FIXED) {
        if (!dm1_v1_dungeon_get_group_cells_f0145_pc34(world->things,
                world->creatureAI, world->creatureAICount,
                world->partyMapIndex, mapIndex, index, &cells)) return 0;
        for (int creature = group->count; creature >= 0; --creature) {
            int cell = cells == 0xffu ? 0xff : (cells >> (creature * 2)) & 3;
            /* F0186 is void: exhausted native item slots do not cancel
             * F0188/F0189; its sound still follows the source request. */
            (void)orch_drop_creature_fixed_possessions_compat(world,
                group->creatureType, cell, mapIndex, mapX, mapY, &sound);
            if (sound >= 0) emit(result, EMIT_SOUND_REQUEST, sound, mapX, mapY, mapIndex);
        }
    }
    sound = -1;
    if (!orch_drop_group_slot_possessions_compat(world, group,
            mapIndex, mapX, mapY, &sound, result)) return 0;
    if (sound >= 0) emit(result, EMIT_SOUND_REQUEST, sound, mapX, mapY, mapIndex);
    return orch_delete_group_f0189_compat(world, thing, mapIndex, mapX, mapY, result);
}

static void orch_cmd_attack_apply_f0190_possession_drop_plan_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190PossessionDropPlanPc34* dropPlan,
    struct TickResult_Compat* result)
{
    DM1_MeleeF0190PossessionDropApplyPlanPc34 applyPlan;
    int slotDropSoundId = -1;
    int i;

    if (!world || !group || !dropPlan || !dropPlan->valid) return;
    memset(&applyPlan, 0, sizeof(applyPlan));
    if (!dm1_v1_melee_possession_drop_apply_plan_f0190_pc34(
            dropPlan, group, &applyPlan) ||
        !applyPlan.valid) {
        return;
    }
    if (applyPlan.shouldDropGroupFixedPossessions) {
        for (i = 0; i < applyPlan.groupFixedCellCount; ++i) {
            int fixedDropSoundId = -1;

            (void)orch_drop_creature_fixed_possessions_compat(
                world, group->creatureType, applyPlan.groupFixedCells[i],
                applyPlan.mapIndex, applyPlan.mapX, applyPlan.mapY,
                &fixedDropSoundId);
            if (fixedDropSoundId >= 0) {
                struct TimelineEvent_Compat sound;
                memset(&sound, 0, sizeof(sound));
                sound.kind = TIMELINE_EVENT_PLAY_SOUND;
                sound.fireAtTick = world->gameTick + 1u;
                sound.mapIndex = applyPlan.mapIndex;
                sound.mapX = applyPlan.mapX;
                sound.mapY = applyPlan.mapY;
                sound.aux0 = fixedDropSoundId;
                (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &sound);
            }
        }
    }
    if (applyPlan.shouldDropGroupSlotPossessions) {
        if (orch_drop_group_slot_possessions_compat(
                world, group, applyPlan.mapIndex, applyPlan.mapX,
                applyPlan.mapY, &slotDropSoundId, result) &&
            slotDropSoundId >= 0) {
            struct TimelineEvent_Compat sound;

            /* ReDMCSB GROUP.C F0188 lines 724-736 requests one thud using
             * C02_MODE_PLAY_ONE_TICK_LATER after the whole Slot chain has
             * entered the square list. Keep it as a timeline event so M10's
             * sound dispatcher owns the delayed request. */
            memset(&sound, 0, sizeof(sound));
            sound.kind = TIMELINE_EVENT_PLAY_SOUND;
            sound.fireAtTick = world->gameTick + 1u;
            sound.mapIndex = applyPlan.mapIndex;
            sound.mapX = applyPlan.mapX;
            sound.mapY = applyPlan.mapY;
            sound.aux0 = slotDropSoundId;
            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &sound);
        }
    }
    if (applyPlan.shouldDropCreatureFixedPossessions) {
        int fixedDropSoundId = -1;

        (void)orch_drop_creature_fixed_possessions_compat(
            world, applyPlan.creatureType, applyPlan.creatureCell,
            applyPlan.mapIndex, applyPlan.mapX, applyPlan.mapY,
            &fixedDropSoundId);
        if (fixedDropSoundId >= 0) {
            struct TimelineEvent_Compat sound;
            memset(&sound, 0, sizeof(sound));
            sound.kind = TIMELINE_EVENT_PLAY_SOUND;
            sound.fireAtTick = world->gameTick + 1u;
            sound.mapIndex = applyPlan.mapIndex;
            sound.mapX = applyPlan.mapX;
            sound.mapY = applyPlan.mapY;
            sound.aux0 = fixedDropSoundId;
            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &sound);
        }
    }
}

static void orch_cmd_attack_cleanup_f0190_creature_events_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    int killedCreatureIndex, int nativeMeleePc34)
{
    struct TimelineQueue_Compat staged;
    int oldEventCount;
    int readIndex;
    int writeIndex = 0;
    int newEventCount;

    if (!world) return;
    if (killedCreatureIndex < 0 || killedCreatureIndex > 3) return;
    oldEventCount = world->timeline.count;
    if (oldEventCount < 0 || oldEventCount >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline)) {
        return;
    }
    staged = world->timeline;
    /* Avoid the historical fixed-256 batch scratch arrays here. F0190's
     * single-event planner has the same source decision and lets this caller
     * compact the full per-world queue in place. */
    for (readIndex = 0; readIndex < oldEventCount; ++readIndex) {
        struct TimelineEvent_Compat event =
            world->timeline.events[readIndex];
        DM1_MeleeF0190TimelineCleanupInputPc34 cleanupIn;
        DM1_MeleeF0190TimelineCleanupPlanPc34 cleanupPlan;
        memset(&cleanupIn, 0, sizeof(cleanupIn));
        memset(&cleanupPlan, 0, sizeof(cleanupPlan));
        cleanupIn.eventKind = event.kind;
        cleanupIn.eventMapIndex = event.mapIndex;
        cleanupIn.eventMapX = event.mapX;
        cleanupIn.eventMapY = event.mapY;
        cleanupIn.eventType = event.aux2;
        cleanupIn.targetMapIndex = mapIndex;
        cleanupIn.targetMapX = mapX;
        cleanupIn.targetMapY = mapY;
        cleanupIn.killedCreatureIndex = killedCreatureIndex;
        if ((nativeMeleePc34
                ? dm1_v1_melee_timeline_cleanup_plan_f0190_source_i34e(
                      &cleanupIn, &cleanupPlan)
                : dm1_v1_melee_timeline_cleanup_plan_f0190_pc34(
                      &cleanupIn, &cleanupPlan)) && cleanupPlan.valid) {
            if (!cleanupPlan.shouldKeepEvent) continue;
            event.aux2 = cleanupPlan.newEventType;
        }
        staged.events[writeIndex++] = event;
    }
    newEventCount = writeIndex;
    while (writeIndex < oldEventCount) {
        memset(&staged.events[writeIndex], 0,
               sizeof(staged.events[writeIndex]));
        ++writeIndex;
    }
    staged.count = newEventCount;
    (void)F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
}

static void orch_cmd_attack_cleanup_f0190_killed_all_events_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY)
{
    struct TimelineQueue_Compat staged;
    int oldEventCount;
    int readIndex;
    int writeIndex = 0;

    if (!world) return;
    oldEventCount = world->timeline.count;
    if (oldEventCount < 0 || oldEventCount >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline)) {
        return;
    }
    staged = world->timeline;
    for (readIndex = 0; readIndex < oldEventCount; ++readIndex) {
        struct TimelineEvent_Compat event =
            world->timeline.events[readIndex];
        DM1_MeleeF0190TimelineCleanupInputPc34 cleanupIn;
        DM1_MeleeF0190TimelineCleanupPlanPc34 cleanupPlan;

        memset(&cleanupIn, 0, sizeof(cleanupIn));
        memset(&cleanupPlan, 0, sizeof(cleanupPlan));
        cleanupIn.eventKind = event.kind;
        cleanupIn.eventMapIndex = event.mapIndex;
        cleanupIn.eventMapX = event.mapX;
        cleanupIn.eventMapY = event.mapY;
        cleanupIn.eventType = event.aux2;
        cleanupIn.targetMapIndex = mapIndex;
        cleanupIn.targetMapX = mapX;
        cleanupIn.targetMapY = mapY;
        cleanupIn.killedCreatureIndex = 0;
        if (dm1_v1_melee_timeline_cleanup_plan_f0190_pc34(
                &cleanupIn, &cleanupPlan) && cleanupPlan.valid) {
            if (!cleanupPlan.shouldKeepEvent) continue;
            event.aux2 = cleanupPlan.newEventType;
        }

        /* ReDMCSB GROUP.C F0181 lines 340-371 deletes every C29..C41
         * entry on the dead group's square. This is intentionally broader
         * than F0190 killed-some's per-creature timeline compaction. */
        if (event.kind == TIMELINE_EVENT_CREATURE_REACTION &&
            event.mapIndex == mapIndex && event.mapX == mapX &&
            event.mapY == mapY &&
            event.aux2 >= DM1_EVENT_REACTION_DANGER_ON_SQUARE &&
            event.aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
            continue;
        }
        staged.events[writeIndex++] = event;
    }
    staged.count = writeIndex;
    while (writeIndex < oldEventCount) {
        memset(&staged.events[writeIndex], 0,
               sizeof(staged.events[writeIndex]));
        ++writeIndex;
    }
    (void)F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, &staged);
}

static int orch_cmd_attack_apply_f0190_fear_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190MutationDispatchPlanPc34* dispatchPlan, int nativeMeleePc34)
{
    DM1_MeleeF0190FearRollPlanPc34 rollPlan;
    DM1_MeleeF0190KilledSomeStatePlanPc34 applyPlan;
    int activeIndex;
    int shouldFlee = 0;
    int fleeDelay = 0;

    if (!world || !group || !dispatchPlan) {
        return 0;
    }
    memset(&rollPlan, 0, sizeof(rollPlan));
    if (!dm1_v1_melee_mutation_dispatch_fear_roll_plan_f0190_pc34(
            dispatchPlan, &rollPlan) ||
        !rollPlan.valid || !rollPlan.shouldEvaluateFear) {
        return 0;
    }

    if (nativeMeleePc34) {
        if (!dm1_v1_melee_f0190_fear_for_source_pc34(
                &rollPlan.fearContext, rollPlan.originalGroupCount,
                &world->masterRng, &shouldFlee, &fleeDelay)) return 0;
    } else if (!F0821_DM1_GROUP_ShouldFrighten_Compat(
            &rollPlan.fearContext, rollPlan.originalGroupCount,
            &world->masterRng,
            &shouldFlee, &fleeDelay)) {
        return 0;
    }
    memset(&applyPlan, 0, sizeof(applyPlan));
    if (!dm1_v1_melee_mutation_dispatch_fear_apply_plan_f0190_pc34(
            dispatchPlan, shouldFlee, fleeDelay, &applyPlan) ||
        !applyPlan.valid) {
        return 0;
    }
    {
        DM1_MeleeF0190KilledSomeStateApplyPlanPc34 receipt;
        memset(&receipt, 0, sizeof(receipt));
        if (!dm1_v1_melee_killed_some_state_apply_plan_f0190_pc34(
                &applyPlan, &receipt) ||
            !receipt.valid || !receipt.shouldApplyFear) {
            return 0;
        }
        group->behavior = (unsigned char)receipt.newGroupBehavior;
        activeIndex =
            orch_find_active_group_state_index_compat(
                world, receipt.groupIndex);
        if (activeIndex >= 0) {
            world->creatureAI[activeIndex].stateKind =
                receipt.newAiStateKind;
            world->creatureAI[activeIndex].fearCounter =
                receipt.fearCounter;
        }
    }
    return 1;
}

static int orch_cmd_attack_apply_killed_some_receipt_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190KilledSomeStatePlanPc34* statePlan,
    int nativeMeleePc34)
{
    DM1_MeleeF0190KilledSomeStateApplyPlanPc34 receipt;
    int activeIndex;

    if (!world || !group || !statePlan) return 0;
    memset(&receipt, 0, sizeof(receipt));
    if (!dm1_v1_melee_killed_some_state_apply_plan_f0190_pc34(
            statePlan, &receipt) ||
        !receipt.valid) {
        return 0;
    }
    if (receipt.shouldCleanupCreatureEvents) {
        orch_cmd_attack_cleanup_f0190_creature_events_compat(
            world, receipt.mapIndex, receipt.mapX, receipt.mapY,
            receipt.killedCreatureIndex, nativeMeleePc34);
    }
    if (receipt.shouldApplyFear) {
        group->behavior = (unsigned char)receipt.newGroupBehavior;
        activeIndex =
            orch_find_active_group_state_index_compat(
                world, receipt.groupIndex);
        if (activeIndex >= 0) {
            world->creatureAI[activeIndex].stateKind =
                receipt.newAiStateKind;
            world->creatureAI[activeIndex].fearCounter =
                receipt.fearCounter;
        }
    }
    return receipt.shouldApplyFear;
}

static int orch_cmd_attack_apply_f0190_mutation_dispatch_policy_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190MutationDispatchPlanPc34* plan,
    struct TickResult_Compat* result, int nativeMeleePc34)
{
    DM1_MeleeF0190MutationDispatchApplyPlanPc34 applyPlan;
    int fearTriggered = 0;

    if (!world || !group || !plan) return 0;

    memset(&applyPlan, 0, sizeof(applyPlan));
    if (!dm1_v1_melee_mutation_dispatch_apply_plan_f0190_pc34(
            plan, &applyPlan) ||
        !applyPlan.valid) {
        return 0;
    }
    if (applyPlan.shouldDropPossessions) {
        orch_cmd_attack_apply_f0190_possession_drop_plan_compat(
            world, group, &applyPlan.possessionDropPlan, result);
    }
    if (applyPlan.shouldApplyKilledSomeState) {
        (void)orch_cmd_attack_apply_killed_some_receipt_compat(
            world, group, &applyPlan.killedSomeStatePlan, nativeMeleePc34);
        if (applyPlan.shouldEvaluateFear) {
            fearTriggered =
                orch_cmd_attack_apply_f0190_fear_compat(
                    world, group, plan, nativeMeleePc34);
        }
    }
    if (applyPlan.shouldApplyKilledAllSideEffects) {
        orch_cmd_attack_apply_group_kill_side_effects_plan_f0190_compat(
            world, &applyPlan.killedAllStatePlan);
    }
    return fearTriggered;
}

static int orch_cmd_attack_apply_f0190_mutation_dispatch_compat(
    struct GameWorld_Compat* world, struct DungeonGroup_Compat* group,
    const DM1_MeleeF0190MutationDispatchPlanPc34* plan,
    struct TickResult_Compat* result)
{ return orch_cmd_attack_apply_f0190_mutation_dispatch_policy_compat(world,group,plan,result,0); }

static int orch_resolve_group_f0267_pit_destination_compat(
    struct GameWorld_Compat* world,
    struct DungeonGroup_Compat* group,
    int* inOutMapIndex,
    int* inOutMapX,
    int* inOutMapY,
    int* outFallKilledGroup,
    unsigned char movingFixedDropCells[4],
    int* movingFixedDropCellCount,
    int* outFinalKillCell)
{
    int remaining;

    if (outFallKilledGroup) *outFallKilledGroup = 0;
    if (movingFixedDropCellCount) *movingFixedDropCellCount = 0;
    if (outFinalKillCell) *outFinalKillCell = EXPLOSION_CELL_CENTERED;
    if (!world || !world->dungeon || !group || !inOutMapIndex || !inOutMapX || !inOutMapY) return 0;

    /* ReDMCSB MOVESENS.C:F0267:538-574 follows open, non-imaginary pits
     * for non-levitating groups through F0154 level-change coordinates.
     * Lines 608-624 damage the group by attack 20 at each fall and stop the
     * chain if all creatures die; lines 656-663 then drop possessions at the
     * final destination and prevent insertion. */
    for (remaining = 100; remaining > 0; --remaining) {
        const struct DungeonMapDesc_Compat* map;
        unsigned char squareByte;
        int squareType;
        int targetMapIndex;
        DM1_V1_GroupPitFallSquarePlanPc34 pitPlan;

        if (*inOutMapIndex < 0 || *inOutMapIndex >= (int)world->dungeon->header.mapCount) break;
        map = &world->dungeon->maps[*inOutMapIndex];
        if (*inOutMapX < 0 || *inOutMapX >= map->width ||
            *inOutMapY < 0 || *inOutMapY >= map->height) break;
        if (!world->dungeon->tiles || !world->dungeon->tiles[*inOutMapIndex].squareData) break;

        squareByte = world->dungeon->tiles[*inOutMapIndex].squareData[*inOutMapX * map->height + *inOutMapY];
        squareType = (squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        memset(&pitPlan, 0, sizeof(pitPlan));
        if (!DM1_V1_PlanGroupPitFallSquareF0267Pc34Compat(
                squareType, DUNGEON_ELEMENT_PIT,
                (squareByte & 0x08) != 0, (squareByte & 0x01) != 0,
                &pitPlan) ||
            !pitPlan.valid) {
            return 0;
        }
        if (!pitPlan.shouldFall) break;

        targetMapIndex = orch_group_level_change_location_compat(
            world->dungeon, *inOutMapIndex, 1, inOutMapX, inOutMapY);
        if (targetMapIndex < 0 || targetMapIndex >= (int)world->dungeon->header.mapCount) break;
        *inOutMapIndex = targetMapIndex;

        {
            unsigned char fallDropCells[4];
            int fallDropCellCount = 0;
            int finalKillCell = EXPLOSION_CELL_CENTERED;
            int fallOutcome = orch_damage_group_by_pit_fall_compat(
                world, group, fallDropCells, &fallDropCellCount,
                &finalKillCell);
            int i;
            for (i = 0; movingFixedDropCells && movingFixedDropCellCount &&
                        i < fallDropCellCount && *movingFixedDropCellCount < 4; ++i) {
                movingFixedDropCells[(*movingFixedDropCellCount)++] = fallDropCells[i];
            }
            if (fallOutcome == 2) {
                if (outFallKilledGroup) *outFallKilledGroup = 1;
                if (outFinalKillCell) *outFinalKillCell = finalKillCell;
                return 1;
            }
        }
    }
    return 1;
}

static int orch_is_group_creature_allowed_on_map_compat(
    const struct GameWorld_Compat* world,
    const struct DungeonGroup_Compat* group,
    int mapIndex)
{
    unsigned short groupThing;
    DM1_V1_F0139_CreatureAllowedOnMapReceipt_PC34 receipt;
    int groupIndex;

    if (!world || !world->things || !world->dungeon || !group ||
        !world->things->groups) {
        return 0;
    }
    for (groupIndex = 0; groupIndex < world->things->groupCount; ++groupIndex) {
        if (&world->things->groups[groupIndex] == group) break;
    }
    if (groupIndex >= world->things->groupCount) return 0;
    groupThing = orch_make_thing_ref_compat(THING_TYPE_GROUP, groupIndex);

    /* ReDMCSB DUNGEON.C:F0139:1050-1079 reads the group creature type and
     * scans the target map metadata creature list. MOVESENS.C:F0267:656-663
     * performs this check after teleporter/pit resolution even when the source
     * map X sentinel is CM1_MAPX_NOT_ON_A_SQUARE. */
    return dm1_v1_dungeon_is_creature_allowed_on_map_f0139_pc34(
        world->things, world->dungeon, groupThing, mapIndex, &receipt);
}

static int orch_is_lord_chaos_allowed_square_compat(
    const struct DungeonDatState_Compat* dungeon,
    int mapIndex,
    int mapX,
    int mapY)
{
    const struct DungeonMapDesc_Compat* map;
    unsigned char squareByte;
    int squareType;

    if (!dungeon || !dungeon->tilesLoaded || !dungeon->maps || !dungeon->tiles) return 0;
    if (mapIndex < 0 || mapIndex >= (int)dungeon->header.mapCount) return 0;
    map = &dungeon->maps[mapIndex];
    if (mapX < 0 || mapX >= map->width || mapY < 0 || mapY >= map->height) return 0;
    if (!dungeon->tiles[mapIndex].squareData) return 0;

    /* ReDMCSB GROUP.C:F0223:162-170 allows Lord Chaos on raw square
     * types corridor, teleporter, pit, and door during event60/61 retry. */
    squareByte = dungeon->tiles[mapIndex].squareData[mapX * map->height + mapY];
    squareType = (squareByte & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    return squareType == DUNGEON_ELEMENT_CORRIDOR ||
           squareType == DUNGEON_ELEMENT_TELEPORTER ||
           squareType == DUNGEON_ELEMENT_PIT ||
           squareType == DUNGEON_ELEMENT_DOOR;
}

static int orch_try_lord_chaos_random_adjacent_retry_compat(
    struct GameWorld_Compat* world,
    const struct DungeonGroup_Compat* group,
    const struct TimelineEvent_Compat* ev,
    int* outMapX,
    int* outMapY)
{
    int candidateX;
    int candidateY;
    int randomGate;
    int randomDirection;
    DM1_V1_LordChaosAdjacentRetryPlanPc34 plan;

    if (!world || !group || !ev || !outMapX || !outMapY) return 0;
    /* TIMELINE.C F0252:1539 short-circuits the RNG behind the C23 test. */
    if (group->creatureType != CREATURE_TYPE_LORD_CHAOS) return 0;
    randomGate = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 4);
    memset(&plan, 0, sizeof(plan));
    if (!DM1_V1_PlanLordChaosAdjacentRetryF0252Pc34Compat(
            group->creatureType, randomGate, 0,
            ev->mapX, ev->mapY, -1, -1, &plan) ||
        !plan.valid || !plan.shouldAttempt) {
        return 0;
    }
    randomDirection = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 4);
    memset(&plan, 0, sizeof(plan));
    if (!DM1_V1_PlanLordChaosAdjacentRetryF0252Pc34Compat(
            group->creatureType, randomGate, randomDirection,
            ev->mapX, ev->mapY, -1, -1, &plan) ||
        !plan.valid || !plan.shouldAttempt) {
        return 0;
    }
    candidateX = plan.candidateMapX;
    candidateY = plan.candidateMapY;
    memset(&plan, 0, sizeof(plan));
    if (!DM1_V1_PlanLordChaosAdjacentRetryF0252Pc34Compat(
            group->creatureType, randomGate, randomDirection,
            ev->mapX, ev->mapY,
            orch_is_lord_chaos_allowed_square_compat(
                world->dungeon, ev->mapIndex, candidateX, candidateY),
            orch_square_has_group_or_party_compat(
                world, ev->mapIndex, candidateX, candidateY),
            &plan) ||
        !plan.valid || !plan.shouldInsertAdjacent) {
        return 0;
    }

    *outMapX = candidateX;
    *outMapY = candidateY;
    return 1;
}

static int orch_add_generated_group_active_state_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    const struct DungeonGroup_Compat* group,
    int mapIndex,
    int mapX,
    int mapY,
    int activeGroupCapacity,
    struct TickResult_Compat* result)
{
    struct CreatureAIState_Compat* ai;
    DM1_V1_GeneratedGroupPlacementPlanPc34 plan;
    int sourceSlot;
    if (!world || !group) return 0;
    memset(&plan, 0, sizeof(plan));
    if (!DM1_V1_PlanGeneratedGroupPlacementF0183F0180Pc34Compat(
            world->partyMapIndex, mapIndex, mapX, mapY, groupIndex,
            group->creatureType, group->cells, group->direction,
            world->creatureAICount, activeGroupCapacity,
            world->gameTick, &plan) ||
        !plan.valid) {
        return 0;
    }
    if (!plan.shouldCreateActiveState) return 1;

    /* GROUP.C F0183:414-435 takes the first vacant ACTIVE_GROUP array
     * element. Allocate this before consuming F0179 RNG, but publish it only
     * with the fully admitted row below. */
    sourceSlot = orch_allocate_active_group_source_slot_compat(world);
    if (sourceSlot < 0) return 0;

    /* GROUP.C F0183:444-447 clears live aspects and calls F0179(-1,false).
     * Use I34 metadata and the shared stream, never an independent seed.
     * Validate before publishing either the row or its RNG consumption. */
    {
        struct DM1ActiveGroup_Compat active;
        struct DM1CreatureInfo_Compat info;
        struct RngState_Compat rng = world->masterRng;
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 receipt;
        int creature;
        memset(&active, 0, sizeof(active));
        active.groupThingIndex = groupIndex;
        if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world, group->creatureType, &info) ||
            !F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                &active, group, &info, -1, 0, world->gameTick, &rng, &receipt) ||
            !receipt.valid) return 0;
        /* F0183 discards the returned aspect deadline; F0180 independently
         * schedules the first behavior event at game time plus one. */
        world->masterRng = rng;
        ai = &world->creatureAI[world->creatureAICount];
        memset(ai, 0, sizeof(*ai));
        for (creature = 0; creature < 4; ++creature)
            ai->aspect[creature] = (uint8_t)active.aspect[creature];
        if (result && receipt.emitted_sound_count > 0) {
            struct OrchF0179SoundList_Compat sounds;
            struct TimelineEvent_Compat event;
            memset(&sounds, 0, sizeof(sounds));
            memset(&event, 0, sizeof(event));
            orch_record_f0179_sounds_compat(&sounds, &receipt);
            event.mapIndex = mapIndex;
            event.mapX = mapX;
            event.mapY = mapY;
            orch_emit_f0179_sounds_compat(world, &event, result, &sounds);
        }
    }

    /* ReDMCSB GROUP.C:414-447/F0183 creates ACTIVE_GROUP state for a
     * group that arrives on the party map.  Phase 20 stores the closest
     * persistent active-group analogue in creatureAI[]. */
    ai = &world->creatureAI[world->creatureAICount++];
    ai->stateKind = plan.activeStateKind;
    /* GROUP.C F0183 preserves C04 behavior; F0180:328-330 only resets
     * values >= C4_BEHAVIOR_USELESS. Do not turn an admitted attacking,
     * approaching or fleeing group into a wandering one. */
    switch (group->behavior) {
        case DM1_BEHAVIOR_ATTACK: ai->stateKind = AI_STATE_ATTACK; break;
        case DM1_BEHAVIOR_APPROACH: ai->stateKind = AI_STATE_APPROACH; break;
        case DM1_BEHAVIOR_FLEE: ai->stateKind = AI_STATE_FLEE; break;
        default: break;
    }
    ai->creatureType = plan.activeCreatureType;
    ai->groupMapIndex = plan.activeMapIndex;
    ai->groupMapX = plan.activeMapX;
    ai->groupMapY = plan.activeMapY;
    ai->groupCells = plan.activeCells;
    ai->groupDirection = orch_pack_group_directions_compat(
        plan.activeDirection, (int)group->count);
    ai->targetChampionIndex = plan.activeTargetChampionIndex;
    ai->lastSeenPartyMapX = plan.activeLastSeenPartyMapX;
    ai->lastSeenPartyMapY = plan.activeLastSeenPartyMapY;
    ai->lastSeenPartyTick = plan.activeLastSeenPartyTick;
    ai->reserved0 = plan.activeReservedGroupIndex;
    /* GROUP.C F0183:436-447 initializes home and each live creature's
     * direction alongside history. Publish the newly admitted row, but do
     * not promote gaps belonging to unadmitted legacy AI into source rows. */
    world->pc34ActiveGroupDirections[world->creatureAICount - 1] =
        (uint8_t)ai->groupDirection;
    world->pc34ActiveGroupHomeMapX[world->creatureAICount - 1] = (uint8_t)mapX;
    world->pc34ActiveGroupHomeMapY[world->creatureAICount - 1] = (uint8_t)mapY;
    world->pc34ActiveGroupSourceSlot[world->creatureAICount - 1] =
        (int16_t)sourceSlot;
    world->pc34ActiveGroupSourceSlotValid[world->creatureAICount - 1] = 1;
    if (world->pc34ActiveGroupSourceCount == world->creatureAICount - 1) {
        ++world->pc34ActiveGroupSourceCount;
    }
    /* GROUP.C F0183:436-438: admission resets history, including C04 reuse. */
    world->pc34ActiveGroupHistory[world->creatureAICount - 1].valid = 1;
    world->pc34ActiveGroupHistory[world->creatureAICount - 1].groupThingIndex = groupIndex;
    world->pc34ActiveGroupHistory[world->creatureAICount - 1].priorMapX = (uint8_t)mapX;
    world->pc34ActiveGroupHistory[world->creatureAICount - 1].priorMapY = (uint8_t)mapY;
    world->pc34ActiveGroupHistory[world->creatureAICount - 1].lastMoveTime =
        (uint8_t)(world->gameTick - 127u);
    return 1;
}

static void orch_schedule_generated_group_wandering_event_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    struct DungeonGroup_Compat* group,
    int mapIndex,
    int mapX,
    int mapY)
{
    struct TimelineEvent_Compat wander;
    struct DM1CreatureInfo_Compat creatureInfo;
    DM1_V1_GeneratedGroupPlacementPlanPc34 plan;
    if (!world || !group) return;

    /* ReDMCSB GROUP.C:311-338/F0180: newly placed groups start
     * wandering by scheduling C37 for game time +1 on their square. */
    memset(&plan, 0, sizeof(plan));
    if (!DM1_V1_PlanGeneratedGroupPlacementF0183F0180Pc34Compat(
            world->partyMapIndex, mapIndex, mapX, mapY, groupIndex,
            group->creatureType, group->cells, group->direction,
            -1, 0,
            world->gameTick, &plan) ||
        !plan.valid || !plan.shouldScheduleWanderEvent) {
        return;
    }
    memset(&wander, 0, sizeof(wander));
    wander.kind = TIMELINE_EVENT_CREATURE_REACTION;
    wander.fireAtTick = plan.wanderFireAtTick;
    wander.mapIndex = plan.wanderMapIndex;
    wander.mapX = plan.wanderMapX;
    wander.mapY = plan.wanderMapY;
    wander.aux0 = plan.wanderGroupIndex;
    wander.aux1 = plan.wanderCreatureType;
    /* GROUP.C F0180:332-334 publishes C37, not the WANDER AI state.
     * Mark C.Ticks=0 explicitly so F0209 does not substitute fireAtTick. */
    wander.aux2 = plan.wanderEventType;
    wander.aux3 = 0;
    wander.aux4 = 0x100;
    /* GROUP.C F0180:332-338 stores C37 and Priority=255-MovementTicks.
     * The C37 must still be scheduled if creature metadata is unavailable;
     * only the comparator hint is optional. */
    if (F0890d_ORCH_GetCreatureInfoForWorld_Compat(
            world, group->creatureType, &creatureInfo) &&
        creatureInfo.movementTicks >= 0 && creatureInfo.movementTicks <= 255) {
        wander.aux4 |= TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                       (255 - creatureInfo.movementTicks);
    }
    if (orch_schedule_group_wander_with_c14_indices_compat(world, &wander) &&
        group->behavior >= DM1_BEHAVIOR_USELESS4) {
        /* GROUP.C F0180:328-330 resets only nonpersistent behaviors. */
        int activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        group->behavior = DM1_BEHAVIOR_WANDER;
        /* GROUP.C F0180:328-330 also changes the behavior used by the
         * next F0209. Keep its active projection in step after C61 admits
         * a formerly detached FLEE/ATTACK group through F0183. */
        if (activeIndex >= 0)
            world->creatureAI[activeIndex].stateKind = AI_STATE_WANDER;
        orch_write_raw_group_compat(world->things, groupIndex);
    }
}

int F0196_DM1_GROUP_InitializeActiveGroups_Compat(
    struct GameWorld_Compat* world)
{
    return dm1_v1_group_state_initialize_f0196_pc34(world, NULL);
}

static int orch_f0195_add_all_active_groups_with_result_compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result)
{
    const struct DungeonMapDesc_Compat* map;
    const struct DungeonMapTiles_Compat* tiles;
    int mapX;
    int mapY;
    int added = 0;

    if (!world || !world->dungeon || !world->things ||
        !world->dungeon->tilesLoaded || !world->dungeon->maps ||
        !world->dungeon->tiles || !world->things->loaded ||
        world->things->groupCount < 0 ||
        world->creatureAICount < 0 ||
        world->creatureAICount > DM1_PC34_ACTIVE_GROUP_CAPACITY) {
        return -1;
    }
    if (world->partyMapIndex < 0 ||
        world->partyMapIndex >= (int)world->dungeon->header.mapCount) {
        return -1;
    }
    map = &world->dungeon->maps[world->partyMapIndex];
    tiles = &world->dungeon->tiles[world->partyMapIndex];
    if (!tiles->squareData || map->width == 0 || map->height == 0 ||
        tiles->squareCount < (int)map->width * (int)map->height ||
        world->things->squareFirstThingCount < 0) {
        return -1;
    }

    /* GROUP.C F0195: G0271 and G0283 are walked in X-major/Y-minor order.
     * For a square with a Thing list, only the first C04 reached in that
     * native chain receives F0181/F0183/F0180. */
    for (mapX = 0; mapX < (int)map->width; ++mapX) {
        for (mapY = 0; mapY < (int)map->height; ++mapY) {
            unsigned short thing;
            int sftIndex;
            int guard;

            if (!(tiles->squareData[mapX * (int)map->height + mapY] &
                  DUNGEON_SQUARE_MASK_THING_LIST)) {
                continue;
            }
            if (!world->things->squareFirstThings) return -1;
            sftIndex = orch_square_first_thing_list_index_compat(
                world->dungeon, world->partyMapIndex, mapX, mapY);
            if (sftIndex < 0 ||
                sftIndex >= world->things->squareFirstThingCount) {
                return -1;
            }
            thing = world->things->squareFirstThings[sftIndex];
            for (guard = 0; guard < 1024 && thing != THING_NONE &&
                 thing != THING_ENDOFLIST; ++guard) {
                int groupIndex;
                struct DungeonGroup_Compat* group;
                int wasActive;
                int eventCount;

                if (THING_GET_TYPE(thing) != THING_TYPE_GROUP) {
                    unsigned short next = orch_next_thing_compat(
                        world->things, thing);
                    if (next == THING_NONE) return -1;
                    thing = next;
                    continue;
                }
                groupIndex = (int)THING_GET_INDEX(thing);
                if (!world->things->groups || groupIndex < 0 ||
                    groupIndex >= world->things->groupCount) {
                    return -1;
                }
                group = &world->things->groups[groupIndex];
                wasActive = orch_find_active_group_state_index_compat(
                    world, groupIndex) >= 0;
                if (!orch_delete_group_reaction_events_f0181_compat(
                        world, world->partyMapIndex, mapX, mapY)) {
                    return -1;
                }
                if (world->creatureAICount < DM1_PC34_ACTIVE_GROUP_CAPACITY) {
                    if (!orch_add_generated_group_active_state_compat(
                            world, groupIndex, group, world->partyMapIndex,
                            mapX, mapY, DM1_PC34_ACTIVE_GROUP_CAPACITY,
                            result)) {
                        return -1;
                    }
                }
                if (!wasActive && orch_find_active_group_state_index_compat(
                        world, groupIndex) >= 0) {
                    ++added;
                }
                eventCount = world->timeline.count;
                orch_schedule_generated_group_wandering_event_compat(
                    world, groupIndex, group, world->partyMapIndex,
                    mapX, mapY);
                if (world->timeline.count != eventCount + 1) return -1;
                break;
            }
            if (guard == 1024 && thing != THING_NONE &&
                thing != THING_ENDOFLIST) {
                return -1;
            }
        }
    }
    return added;
}

int F0195_DM1_GROUP_AddAllActiveGroups_Compat(
    struct GameWorld_Compat* world)
{
    return orch_f0195_add_all_active_groups_with_result_compat(world, NULL);
}

int F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result)
{
    struct TickResult_Compat stagedResult;
    int added;
    if (!result) return F0195_DM1_GROUP_AddAllActiveGroups_Compat(world);
    memset(&stagedResult, 0, sizeof(stagedResult));
    added = orch_f0195_add_all_active_groups_with_result_compat(
        world, &stagedResult);
    if (added >= 0) orch_append_tick_result_emissions_compat(result, &stagedResult);
    return added;
}

/* ReDMCSB NEWMAP.C F0003 changes the party map between GROUP.C F0194 and
 * F0195.  Both sides write source-owned state (C04 and the event heap), so
 * stage the complete ownership boundary before publishing it to M10. */
int F0003_WORLD_TransitionPartyMapWithResult_Compat(
    struct GameWorld_Compat* world,
    int destinationMapIndex,
    struct TickResult_Compat* result)
{
    struct GameWorld_Compat staged;
    struct DungeonThings_Compat stagedThings;
    struct DungeonGroup_Compat* stagedGroups = NULL;
    struct DungeonProjectile_Compat* stagedProjectiles = NULL;
    unsigned char* stagedRawProjectiles = NULL;
    struct DM1ActiveGroup_Compat activeGroups[DM1_PC34_ACTIVE_GROUP_CAPACITY];
    struct TickResult_Compat stagedResult;
    int activeCount;
    int i;

    if (!world || !world->dungeon || !world->things ||
        !world->dungeon->maps || !world->dungeon->tiles ||
        !world->dungeon->tilesLoaded || !world->things->loaded ||
        destinationMapIndex < 0 ||
        destinationMapIndex >= (int)world->dungeon->header.mapCount ||
        world->things->groupCount < 0 ||
        world->creatureAICount < 0 ||
        world->creatureAICount > DM1_PC34_ACTIVE_GROUP_CAPACITY) {
        return 0;
    }

    activeCount = world->creatureAICount;
    if (activeCount > 0 && (!world->things->groups ||
                            world->things->groupCount == 0)) {
        return 0;
    }
    if (world->things->groupCount > 0) {
        stagedGroups = (struct DungeonGroup_Compat*)malloc(
            (size_t)world->things->groupCount * sizeof(*stagedGroups));
        if (!stagedGroups) return 0;
        memcpy(stagedGroups, world->things->groups,
               (size_t)world->things->groupCount * sizeof(*stagedGroups));
    }

    /* F0195 now maintains compact C14 EventIndex while changing its
     * staged queue. Those pointed-to pools must share the same transaction
     * boundary as World/C04; never leak indices from an abandoned map. */
    if (world->things->rawThingData[THING_TYPE_PROJECTILE]) {
        int count = world->things->projectileCount;
        if (count < 0 || count > 1024 ||
            count != world->things->thingCounts[THING_TYPE_PROJECTILE] ||
            (count && !world->things->projectiles)) {
            free(stagedGroups);
            return 0;
        }
        if (count) {
            stagedProjectiles = malloc((size_t)count * sizeof(*stagedProjectiles));
            stagedRawProjectiles = malloc((size_t)count * 8u);
            if (!stagedProjectiles || !stagedRawProjectiles) {
                free(stagedProjectiles); free(stagedRawProjectiles);
                free(stagedGroups);
                return 0;
            }
            memcpy(stagedProjectiles, world->things->projectiles,
                   (size_t)count * sizeof(*stagedProjectiles));
            memcpy(stagedRawProjectiles,
                   world->things->rawThingData[THING_TYPE_PROJECTILE],
                   (size_t)count * 8u);
        }
    }

    staged = *world;
    if (result) memset(&stagedResult, 0, sizeof(stagedResult));
    stagedThings = *world->things;
    stagedThings.groups = stagedGroups;
    if (stagedRawProjectiles) {
        stagedThings.projectiles = stagedProjectiles;
        stagedThings.rawThingData[THING_TYPE_PROJECTILE] = stagedRawProjectiles;
    }
    /* F0194/F0180 may change decoded C04 fields. Defer raw publication
     * until the entire destination admission succeeds; raw storage is shared. */
    stagedThings.rawThingData[THING_TYPE_GROUP] = NULL;
    staged.things = &stagedThings;
    memset(activeGroups, 0, sizeof(activeGroups));
    for (i = 0; i < DM1_PC34_ACTIVE_GROUP_CAPACITY; ++i) {
        activeGroups[i].groupThingIndex = -1;
    }

    /* F0194's raw C04 index must be a resolved original group table index.
     * Validate every live owner before F0184 gets an opportunity to write. */
    for (i = 0; i < activeCount; ++i) {
        const struct CreatureAIState_Compat* ai = &world->creatureAI[i];
        if (ai->reserved0 < 0 || ai->reserved0 >= world->things->groupCount) {
            free(stagedProjectiles); free(stagedRawProjectiles);
            free(stagedGroups);
            return 0;
        }
        activeGroups[i].groupThingIndex = ai->reserved0;
        activeGroups[i].directions =
            i < world->pc34ActiveGroupSourceCount
                ? world->pc34ActiveGroupDirections[i]
                : (ai->groupDirection & 0x03);
        activeGroups[i].cells = ai->groupCells;
        activeGroups[i].lastMoveTime = ai->lastSeenPartyTick;
        activeGroups[i].delayFleeingFromTarget = ai->fearCounter;
        activeGroups[i].targetMapX = ai->lastSeenPartyMapX;
        activeGroups[i].targetMapY = ai->lastSeenPartyMapY;
        activeGroups[i].priorMapX = ai->groupMapX;
        activeGroups[i].priorMapY = ai->groupMapY;
        (void)F0209_DM1_GROUP_ReadHistory_Compat(
            world, ai->reserved0, &activeGroups[i]);
        activeGroups[i].homeMapX = world->pc34ActiveGroupHomeMapX[i];
        activeGroups[i].homeMapY = world->pc34ActiveGroupHomeMapY[i];
        orch_read_group_aspects_compat(&activeGroups[i], ai);
    }
    if (activeCount > 0 &&
        !F0817c_DM1_GROUP_RemoveAllActiveGroups_Compat(
            activeGroups, DM1_PC34_ACTIVE_GROUP_CAPACITY, &activeCount,
            stagedThings.groups, stagedThings.groupCount)) {
        free(stagedProjectiles); free(stagedRawProjectiles);
        free(stagedGroups);
        return 0;
    }
    if (activeCount != 0) {
        free(stagedProjectiles); free(stagedRawProjectiles);
        free(stagedGroups);
        return 0;
    }

    for (i = 0; i < DM1_PC34_ACTIVE_GROUP_CAPACITY; ++i) {
        memset(&staged.creatureAI[i], 0, sizeof(staged.creatureAI[i]));
        staged.creatureAI[i].reserved0 = -1;
    }
    staged.creatureAICount = 0;
    memset(staged.pc34ActiveGroupHistory, 0, sizeof(staged.pc34ActiveGroupHistory));
    staged.pc34ActiveGroupSourceCount = 0;
    memset(staged.pc34ActiveGroupDirections, 0,
           sizeof(staged.pc34ActiveGroupDirections));
    memset(staged.pc34ActiveGroupHomeMapX, 0,
           sizeof(staged.pc34ActiveGroupHomeMapX));
    memset(staged.pc34ActiveGroupHomeMapY, 0,
           sizeof(staged.pc34ActiveGroupHomeMapY));
    for (i = 0; i < GAMEWORLD_CREATURE_AI_CAPACITY; ++i)
        staged.pc34ActiveGroupSourceSlot[i] = -1;
    memset(staged.pc34ActiveGroupSourceSlotValid, 0,
           sizeof(staged.pc34ActiveGroupSourceSlotValid));
    staged.partyMapIndex = destinationMapIndex;
    staged.party.mapIndex = destinationMapIndex;
    staged.newPartyMapIndex = -1;
    if (orch_f0195_add_all_active_groups_with_result_compat(
            &staged, result ? &stagedResult : NULL) < 0) {
        free(stagedProjectiles); free(stagedRawProjectiles);
        free(stagedGroups);
        return 0;
    }

    if (world->things->groupCount > 0) {
        memcpy(world->things->groups, stagedGroups,
               (size_t)world->things->groupCount * sizeof(*stagedGroups));
        for (i = 0; i < world->things->groupCount; ++i)
            orch_write_raw_group_compat(world->things, i);
    }
    if (stagedRawProjectiles) {
        memcpy(world->things->projectiles, stagedProjectiles,
               (size_t)world->things->projectileCount * sizeof(*stagedProjectiles));
        memcpy(world->things->rawThingData[THING_TYPE_PROJECTILE],
               stagedRawProjectiles, (size_t)world->things->projectileCount * 8u);
    }
    free(stagedProjectiles); free(stagedRawProjectiles);
    free(stagedGroups);
    world->partyMapIndex = staged.partyMapIndex;
    world->party.mapIndex = staged.party.mapIndex;
    world->newPartyMapIndex = staged.newPartyMapIndex;
    memcpy(world->creatureAI, staged.creatureAI, sizeof(world->creatureAI));
    memcpy(world->pc34ActiveGroupHistory, staged.pc34ActiveGroupHistory,
           sizeof(world->pc34ActiveGroupHistory));
    world->creatureAICount = staged.creatureAICount;
    memcpy(world->pc34ActiveGroupDirections, staged.pc34ActiveGroupDirections,
           sizeof(world->pc34ActiveGroupDirections));
    memcpy(world->pc34ActiveGroupHomeMapX, staged.pc34ActiveGroupHomeMapX,
           sizeof(world->pc34ActiveGroupHomeMapX));
    memcpy(world->pc34ActiveGroupHomeMapY, staged.pc34ActiveGroupHomeMapY,
           sizeof(world->pc34ActiveGroupHomeMapY));
    memcpy(world->pc34ActiveGroupSourceSlot, staged.pc34ActiveGroupSourceSlot,
           sizeof(world->pc34ActiveGroupSourceSlot));
    memcpy(world->pc34ActiveGroupSourceSlotValid,
           staged.pc34ActiveGroupSourceSlotValid,
           sizeof(world->pc34ActiveGroupSourceSlotValid));
    world->pc34ActiveGroupSourceCount = staged.pc34ActiveGroupSourceCount;
    world->timeline = staged.timeline;
    world->masterRng = staged.masterRng;
    if (result) {
        int emission;
        for (emission = 0; emission < stagedResult.emissionCount; ++emission) {
            if (result->emissionCount >= TICK_EMISSION_CAPACITY) break;
            result->emissions[result->emissionCount++] =
                stagedResult.emissions[emission];
        }
    }
    return 1;
}

int F0003_WORLD_TransitionPartyMap_Compat(
    struct GameWorld_Compat* world,
    int destinationMapIndex)
{
    return F0003_WORLD_TransitionPartyMapWithResult_Compat(
        world, destinationMapIndex, NULL);
}

static int orch_link_existing_group_thing_to_square_list_only_compat(
    struct GameWorld_Compat* world,
    unsigned short groupThing,
    int mapIndex,
    int mapX,
    int mapY)
{
    int sftIndex;
    int groupIndex=THING_GET_INDEX(groupThing);

    if (!world || !world->dungeon || !world->things) return 0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    if (!world->dungeon->maps || !world->dungeon->tiles || mapIndex < 0 ||
        mapIndex >= world->dungeon->header.mapCount || mapX < 0 || mapY < 0 ||
        mapX >= world->dungeon->maps[mapIndex].width ||
        mapY >= world->dungeon->maps[mapIndex].height ||
        !world->dungeon->tiles[mapIndex].squareData) return 0;
    if ((world->dungeon->columnsCumulativeSquareFirstThingCount &&
         world->dungeon->dungeonColumnCount > 0) ||
        !(world->dungeon->tiles[mapIndex].squareData[
              mapX * world->dungeon->maps[mapIndex].height + mapY] &
          DUNGEON_SQUARE_MASK_THING_LIST)) {
        /* DUNGEON.C F0163:1798-1837 appends to every occupied native
         * list as well as creating empty compact SFT entries. Prepending
         * C04 before C00 hides the door owner from source button/timer
         * dispatch. Dense legacy fixtures retain their old branch below. */
        return orch_link_thing_to_list_receipts_pc34(world, groupThing,
            THING_NONE, mapIndex, mapX, mapY);
    }
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    /* Match the decoded and raw C04 links for F0209's next source event. */
    if (!orch_set_next_thing_compat(
            world->things,
            groupThing,
            world->things->squareFirstThings[sftIndex])) {
        return 0;
    }
    world->things->squareFirstThings[sftIndex] =
        groupThing;
    return 1;
}

static int orch_link_existing_group_to_square_list_only_compat(
    struct GameWorld_Compat* world,int index,int map,int x,int y)
{
    return orch_link_existing_group_thing_to_square_list_only_compat(world,
        orch_make_thing_ref_compat(THING_TYPE_GROUP,index),map,x,y);
}

static int orch_link_existing_group_to_square_compat(
    struct GameWorld_Compat* world,
    int groupIndex,
    int mapIndex,
    int mapX,
    int mapY,
    struct TickResult_Compat* result)
{
    struct DungeonGroup_Compat* group;

    if (!world || !world->dungeon || !world->things) return 0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;

    group = &world->things->groups[groupIndex];
    if (!orch_link_existing_group_to_square_list_only_compat(
            world, groupIndex, mapIndex, mapX, mapY)) return 0;

    (void)orch_add_generated_group_active_state_compat(
        world, groupIndex, group, mapIndex, mapX, mapY,
        GAMEWORLD_CREATURE_AI_CAPACITY, result);
    orch_schedule_generated_group_wandering_event_compat(
        world, groupIndex, group, mapIndex, mapX, mapY);
    return 1;
}

static int orch_schedule_deferred_group_move_at_compat(
    struct GameWorld_Compat* world,
    int destinationMapIndex, int destinationMapX, int destinationMapY,
    unsigned short groupThing, int audible, int nativeCommit)
{
    struct TimelineEvent_Compat deferred;
    struct DM1_Event_V1 sourceEvent;
    int groupIndex=THING_GET_INDEX(groupThing);

    if (!world || groupIndex < 0) return 0;

    /* ReDMCSB MOVESENS.C:F0265:169-192 creates C60/C61 at
     * G0313_ul_GameTime + 5 with destination map/x/y and the group thing
     * slot; MOVESENS.C:F0267:830-844 calls it when insertion is blocked
     * by the party or another group. */
    if (!dm1v1_f0265_build_move_group_event(
            world->gameTick, (uint8_t)destinationMapIndex, (uint8_t)destinationMapX,
            (uint8_t)destinationMapY, groupThing, audible, &sourceEvent)) {
        return 0;
    }
    memset(&deferred, 0, sizeof(deferred));
    deferred.kind = sourceEvent.type == DM1_EVENT_MOVE_GROUP_AUDIBLE
        ? TIMELINE_EVENT_MOVE_GROUP_AUDIBLE
        : TIMELINE_EVENT_MOVE_GROUP_SILENT;
    deferred.fireAtTick = DM1_MAP_TIME_TIME(sourceEvent.map_time);
    deferred.mapIndex = DM1_MAP_TIME_MAP(sourceEvent.map_time);
    deferred.mapX = sourceEvent.b_mapX;
    deferred.mapY = sourceEvent.b_mapY;
    deferred.aux0 = groupIndex;
    deferred.aux1 = (int)(uint16_t)(sourceEvent.c_cell |
                                    ((uint16_t)sourceEvent.c_effect << 8));
    deferred.aux2 = sourceEvent.type;
    if (nativeCommit) {
        struct TimelineQueue_Compat staged=world->timeline;
        if (!F0721_TIMELINE_Schedule_Compat(&staged,&deferred)) return 0;
        return orch_commit_group_timeline_c14_indices_compat(world,&staged);
    }
    return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &deferred);
}

static int orch_schedule_deferred_group_move_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    int groupIndex, int audible)
{
    if (!ev) return 0;
    return orch_schedule_deferred_group_move_at_compat(world, ev->mapIndex,
        ev->mapX, ev->mapY, orch_make_thing_ref_compat(THING_TYPE_GROUP,groupIndex), audible,0);
}

static int orch_materialize_generated_group_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    const struct GeneratorResult_Compat* generator,
    struct TickResult_Compat* result,
    int* outGroupIndex)
{
    struct DungeonGroup_Compat* group;
    struct OrchTeleporterBuzzList_Compat teleporterBuzzes;
    int sftIndex;
    int groupIndex;
    int i;

    if (outGroupIndex) *outGroupIndex = -1;
    orch_teleporter_buzz_list_init_compat(&teleporterBuzzes);
    if (!world || !ev || !generator || !result ||
        !world->dungeon || !world->things) return 0;
    if (!generator->spawned) return 0;

    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, ev->mapIndex, ev->mapX, ev->mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) return 0;

    groupIndex = orch_find_unused_group_slot_compat(world->things);
    if (groupIndex < 0) return 0;
    group = &world->things->groups[groupIndex];
    memset(group, 0, sizeof(*group));

    group->next = THING_ENDOFLIST;
    group->slot = THING_ENDOFLIST;
    group->creatureType = (unsigned char)(generator->spawnedCreatureType & 0xFF);
    group->cells = (unsigned char)(generator->spawnedGroupCells & 0xFF);
    for (i = 0; i < 4; ++i) {
        int hp = generator->spawnedGroupHealth[i];
        if (hp < 0) hp = 0;
        if (hp > 0xFFFF) hp = 0xFFFF;
        group->health[i] = (unsigned short)hp;
    }
    group->behavior = 0; /* C0_BEHAVIOR_WANDER */
    group->count = (unsigned char)(generator->spawnedCreatureCount & 0x03);
    group->direction = (unsigned char)(generator->spawnedDirection & 0x03);
    group->doNotDiscard = 0;
    orch_write_raw_group_compat(world->things, groupIndex);

    /* ReDMCSB GROUP.C:F0185:543-545 keeps the initialized group slot
     * referenced by the deferred move event instead of linking it when
     * F0267 reports a blocked destination. */
    {
        int destMapIndex = ev->mapIndex;
        int destMapX = ev->mapX;
        int destMapY = ev->mapY;
        int fallKilledGroup = 0;
        int creatureAllowed = 0;
        int destinationBlocked = 0;
        unsigned char movingFixedDropCells[4];
        int movingFixedDropCellCount = 0;
        struct TimelineEvent_Compat resolvedEvent = *ev;
        DM1_V1_GroupMoveRoutePlanPc34 routePlan;

        (void)orch_resolve_group_f0267_teleporter_destination_compat(
            world, groupIndex, &destMapIndex, &destMapX, &destMapY,
            &teleporterBuzzes);
        if (!orch_resolve_group_f0267_pit_destination_compat(
                world, group, &destMapIndex, &destMapX, &destMapY,
                &fallKilledGroup, movingFixedDropCells,
                &movingFixedDropCellCount, NULL)) {
            return 0;
        }
        resolvedEvent.mapIndex = destMapIndex;
        resolvedEvent.mapX = destMapX;
        resolvedEvent.mapY = destMapY;
        creatureAllowed =
            orch_is_group_creature_allowed_on_map_compat(
                world, group, destMapIndex);
        destinationBlocked =
            !fallKilledGroup && creatureAllowed &&
            orch_square_has_group_or_party_compat(
                world, destMapIndex, destMapX, destMapY);
        memset(&routePlan, 0, sizeof(routePlan));
        if (!DM1_V1_PlanDeferredGroupMoveRouteF0267Pc34Compat(
                fallKilledGroup, creatureAllowed, destinationBlocked,
                0, 0, world->gameTick, destMapX, destMapY, 0, 0,
                &routePlan) ||
            !routePlan.valid) {
            return 0;
        }

        /* MOVESENS.C F0267:521-524 requests each audible teleporter buzz
         * while traversing the destination chain, before linking the group.
         * The link then enters GROUP.C F0183:414-447/F0179:242,270-280;
         * GROUP.C F0185:543-547 requests the independent generation buzz
         * after F0267 returns. Preserve that order in the live TickResult. */
        orch_emit_teleporter_buzzes_compat(result, &teleporterBuzzes);

        if (routePlan.route == DM1_V1_GROUP_MOVE_ROUTE_REMOVE_PC34) {
            if (!fallKilledGroup) {
                (void)orch_drop_moving_fixed_possessions_compat(
                    world, group->creatureType, movingFixedDropCells,
                    movingFixedDropCellCount, destMapIndex,
                    routePlan.mapX, routePlan.mapY);
            }
            if (!orch_apply_group_move_removal_plan_f0267_compat(
                    world, group,
                    fallKilledGroup ? movingFixedDropCells : NULL,
                    fallKilledGroup ? movingFixedDropCellCount : 0,
                    fallKilledGroup, creatureAllowed, -1, 0,
                    destMapIndex, routePlan.mapX, routePlan.mapY,
                    result)) {
                return 0;
            }
            if (outGroupIndex) *outGroupIndex = groupIndex;
            return 0;
        }
        (void)orch_drop_moving_fixed_possessions_compat(
            world, group->creatureType, movingFixedDropCells,
            movingFixedDropCellCount, destMapIndex, destMapX, destMapY);

        if (routePlan.route == DM1_V1_GROUP_MOVE_ROUTE_RETRY_PC34) {
            if (!orch_schedule_deferred_group_move_compat(world, &resolvedEvent, groupIndex, 0)) {
                return 0;
            }
            if (outGroupIndex) *outGroupIndex = groupIndex;
            return 0;
        }

        if (!orch_link_existing_group_to_square_compat(
                world, groupIndex, destMapIndex,
                routePlan.mapX, routePlan.mapY, result)) {
            return 0;
        }
        if (outGroupIndex) *outGroupIndex = groupIndex;
        return 1;
    }
}

static int orch_handle_deferred_group_move_event_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    int sourceSquareKnown, const DM1RuntimeContext_Compat* context)
{
    int groupIndex;
    int targetMapX;
    int targetMapY;
    struct DungeonGroup_Compat* group;
    struct TimelineEvent_Compat retry;
    struct OrchTeleporterBuzzList_Compat teleporterBuzzes;

    if (!world || !ev || !result || !world->things) return 0;
    groupIndex = ev->aux0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    group = &world->things->groups[groupIndex];
    retry = *ev;
    targetMapX = ev->mapX;
    targetMapY = ev->mapY;

    /* TIMELINE.C F0252:1527-1567 checks the EVENT's B.Location before
     * F0267 may inspect a teleporter or pit. Its blocked retry copies the
     * original EVENT and adds five to EVENT time, not current GameTime.
     * Only C23 may draw the one random adjacent attempt. */
    if (orch_square_has_group_or_party_compat(
            world, ev->mapIndex, ev->mapX, ev->mapY)) {
        if (!orch_try_lord_chaos_random_adjacent_retry_compat(
                world, group, ev, &targetMapX, &targetMapY)) {
            retry.fireAtTick = ev->fireAtTick + 5u;
            return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &retry);
        }
    }
    /* F0252:1530-1534 requests the audible buzz at the admitted EVENT
     * square (or Chaos's adjacent square), before F0267 transforms it. */
    if (ev->kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE &&
        !F0064_ORCH_RequestSourceSoundWithContext_Compat(world, DM1_SND_BUZZ, 1,
            ev->mapIndex, targetMapX, targetMapY, result, context)) return 0;
    (void)orch_resolve_group_f0267_teleporter_destination_compat(
        world, groupIndex, &retry.mapIndex, &targetMapX, &targetMapY,
        &teleporterBuzzes);
    {
        int fallKilledGroup = 0;
        int creatureAllowed = 0;
        int destinationBlocked = 0;
        int finalKillCell = EXPLOSION_CELL_CENTERED;
        unsigned char movingFixedDropCells[4];
        int movingFixedDropCellCount = 0;
        DM1_V1_GroupMoveRoutePlanPc34 routePlan;
        if (!orch_resolve_group_f0267_pit_destination_compat(
                world, group, &retry.mapIndex, &targetMapX, &targetMapY,
                &fallKilledGroup, movingFixedDropCells,
                &movingFixedDropCellCount, &finalKillCell)) {
            return 0;
        }
        creatureAllowed =
            orch_is_group_creature_allowed_on_map_compat(
                world, group, retry.mapIndex);
        if (!fallKilledGroup && creatureAllowed) {
            (void)orch_drop_moving_fixed_possessions_compat(
                world, group->creatureType, movingFixedDropCells,
                movingFixedDropCellCount, retry.mapIndex,
                targetMapX, targetMapY);
        }
        destinationBlocked =
            !fallKilledGroup && creatureAllowed &&
            orch_square_has_group_or_party_compat(
                world, retry.mapIndex, targetMapX, targetMapY);
        memset(&routePlan, 0, sizeof(routePlan));
        if (!DM1_V1_PlanDeferredGroupMoveRouteF0267Pc34Compat(
                fallKilledGroup, creatureAllowed, destinationBlocked,
                0, 0, ev->fireAtTick, targetMapX,
                targetMapY, targetMapX, targetMapY,
                &routePlan) ||
            !routePlan.valid) {
            return 0;
        }
        if (routePlan.route == DM1_V1_GROUP_MOVE_ROUTE_REMOVE_PC34) {
            if (routePlan.shouldEmitAudibleBuzz) {
                emit(result, EMIT_SOUND_REQUEST, DM1_SND_BUZZ,
                     routePlan.mapX, routePlan.mapY, retry.mapIndex);
            }
            orch_emit_teleporter_buzzes_compat(result, &teleporterBuzzes);
            if (fallKilledGroup) {
                orch_apply_moving_killed_all_afterplay_f0190_compat(
                    world, groupIndex, group, sourceSquareKnown,
                    ev->mapIndex, ev->mapX, ev->mapY, finalKillCell,
                    retry.mapIndex, routePlan.mapX, routePlan.mapY);
            }
            return orch_apply_group_move_removal_plan_f0267_compat(
                world, group,
                fallKilledGroup ? movingFixedDropCells : NULL,
                fallKilledGroup ? movingFixedDropCellCount : 0,
                fallKilledGroup, creatureAllowed, -1, 0,
                retry.mapIndex, routePlan.mapX, routePlan.mapY, result);
        }
        if (routePlan.route == DM1_V1_GROUP_MOVE_ROUTE_RETRY_PC34) {
            retry.fireAtTick = routePlan.retryFireAtTick;
            retry.mapX = routePlan.mapX;
            retry.mapY = routePlan.mapY;
            return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &retry);
        }
        if (routePlan.shouldEmitAudibleBuzz) {
            int buzzMapIndex =
                routePlan.route == DM1_V1_GROUP_MOVE_ROUTE_CHAOS_ADJACENT_INSERT_PC34
                    ? ev->mapIndex
                    : retry.mapIndex;
            emit(result, EMIT_SOUND_REQUEST, DM1_SND_BUZZ,
                 routePlan.mapX, routePlan.mapY, buzzMapIndex);
        }
        if (routePlan.route != DM1_V1_GROUP_MOVE_ROUTE_CHAOS_ADJACENT_INSERT_PC34) {
            orch_emit_teleporter_buzzes_compat(result, &teleporterBuzzes);
        }
        return orch_link_existing_group_to_square_compat(
            world, groupIndex,
            routePlan.route == DM1_V1_GROUP_MOVE_ROUTE_CHAOS_ADJACENT_INSERT_PC34
                ? ev->mapIndex
                : retry.mapIndex,
            routePlan.mapX, routePlan.mapY, result);
    }
}


static int orch_reaction_group_special_destination_f0267_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    int groupIndex, int mapX, int mapY,
    const struct DM1CreatureInfo_Compat* info, struct TickResult_Compat* result, const DM1RuntimeContext_Compat* runtimeContext);

/* ReDMCSB TIMELINE.C F0249:1387-1401 locates the C04 group before every
 * ordinary Thing, then re-enters MOVESENS.C F0267 from its real source
 * square.  That distinction matters: F0267 invokes F0266 on a group moving
 * on the party map, whereas C006/C60/C61 use MAPX_NOT_ON_A_SQUARE and skip
 * that projectile preflight.  After the source group is unlinked, the
 * existing C60/C61 owner performs the same teleporter/pit, destination and
 * retry handoff as the remainder of F0267. */
static int orch_f0249_move_group_first_square_thing_compat(
    struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* runtimeContext)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;
    int groupIndex = -1;
    int killedByProjectile = 0;
    struct TimelineEvent_Compat groupMove;
    unsigned char square;

    if (!world || !world->dungeon || !world->things || !result) {
        return 0;
    }
    /* F0175/F0161 observe the square's list-present bit; an empty square
     * has no group even when its insertion offset names a later SFT row. */
    if (!orch_read_square_byte_compat(world->dungeon, mapIndex, mapX, mapY,
                                      &square)) return 0;
    if (!(square & DUNGEON_SQUARE_MASK_THING_LIST)) return 1;
    sftIndex = orch_square_first_thing_list_index_compat(
        world->dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= world->things->squareFirstThingCount) {
        return 0;
    }
    thing = world->things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP) {
            int index = THING_GET_INDEX(thing);
            /* A native dungeon may have no C04 pool at all. Only an
             * actual C04 square owner requires a decoded group record;
             * an empty pool must not suppress later ordinary Things. */
            if (!world->things->groups || index >= world->things->groupCount)
                return 0;
            groupIndex = index;
            break;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    if (groupIndex < 0) return 1;

    if (!orch_apply_f0266_group_projectile_precheck_compat(
            world, groupIndex, mapIndex, mapX, mapY, mapX, mapY,
            &killedByProjectile, result, runtimeContext)) {
        return 0;
    }
    if (killedByProjectile) {
        /* F0217's shared F0190 aftermath has already unlinked the group,
         * cleaned C29-C41, and retired active state.  F0249 must not try to
         * relink or delete the now-dead source record a second time. */
        return 1;
    }

    /* TIMELINE.C F0249:1387-1401 passes a real square source to F0267.
     * MOVESENS.C:857-885 preserves the existing ACTIVE_GROUP on same-map
     * transport, starts its new C37, then deletes old-square reactions.
     * Do not turn this resident move into a detached F0183 insertion. */
    {
        struct DM1CreatureInfo_Compat info;
        int outcome;
        memset(&groupMove, 0, sizeof(groupMove));
        groupMove.mapIndex = mapIndex;
        groupMove.mapX = mapX;
        groupMove.mapY = mapY;
        groupMove.aux0 = groupIndex;
        if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,
                world->things->groups[groupIndex].creatureType, &info)) return 0;
        outcome = orch_reaction_group_special_destination_f0267_compat(
            world, &groupMove, groupIndex, mapX, mapY, &info, result, runtimeContext);
        return outcome != 0;
    }
}

/* ReDMCSB TIMELINE.C F0249 moves the resident C04 before C05..C15 when a
 * C08/C09 square opens. This narrow runtime owner consumes only an admitted
 * loaded C04 and the existing F0267 teleporter resolver; blocked or
 * disallowed destinations remain untouched for their C60/C61 owner. */
/* GROUP.C F0202:1517-1521 genuine tested C050 receipt. Not a scan-time
 * count: callback runs only when the party behavior actually calls F0202. */
static int orch_f0202_find_floor_fluxcage_compat(
    const struct GameWorld_Compat*,int,int,int,int*);
struct OrchF0202FluxObserver_Compat {struct GameWorld_Compat *world;int failed;};
static void orch_f0202_party_flux_hit_compat(void *user,int map,int x,int y,int direction)
{
    struct OrchF0202FluxObserver_Compat *state=user;
    int found=0;
    if (!state || direction<0 || direction>3 ||
        !orch_f0202_find_floor_fluxcage_compat(state->world,map,x,y,&found) || !found) {
        if (state) state->failed=1;
        return;
    }
    state->world->pc34F0202FluxCages[direction]=1;
    state->world->pc34F0202FluxCageCount=(uint16_t)(state->world->pc34F0202FluxCageCount+1u);
}

static int orch_handle_creature_reaction_event_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext);

/* ReDMCSB GROUP.C F0209 rejects off-party-map C29-C41 entries before it
 * reads C04. Only C32, C33, C37 and C38 reach the native off-map path. */
static int orch_f0209_off_party_map_event_is_admitted_compat(int eventType)
{
    return eventType == DM1_EVENT_UPDATE_ASPECT_GROUP ||
           eventType == DM1_EVENT_UPDATE_ASPECT_CREATURE_0 ||
           eventType == DM1_EVENT_UPDATE_BEHAVIOR_GROUP ||
           eventType == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
}

/* ReDMCSB GROUP.C F0209 reaches MOVESENS.C F0267 after C29-C36 and
 * C38-C41 select an ordinary one-square move.  C37 already has its own
 * tick route below; keep these reaction branches in M10 so their source
 * event plan, rather than the C37 retry owner, controls the next event. */

/* ReDMCSB GROUP.C F0209 lines 2173-2185 selects a direction through the
 * visibility/behavior chain, then enters MOVESENS.C F0267 from the source
 * square.  Keep the physical half separate from timeline routing so C37 can
 * consume that decision without re-dispatching F0209. */
/* Distinguish a valid local move from F0267's nonzero source return.
 * GROUP.C:2173-2186 must not run F0206/F0208 after a teleporter, map
 * handoff, death, or detached C60/C61 insertion owner has taken over. */
enum OrchReactionPhysicalMoveOutcome {
    ORCH_REACTION_MOVE_REJECTED = 0,
    ORCH_REACTION_MOVE_LOCAL = 1,
    ORCH_REACTION_MOVE_SOURCE_RETURN = 2,
    ORCH_REACTION_MOVE_LOCAL_RETRY = 3
};

/* F0276:1608-1653 excludes the moving Thing while counting existing
 * floor weight. A second object, group, or party must suppress a false
 * release/press; merely passing CREATURE to a zeroed context is insufficient. */
static int orch_group_floor_weight_context_f0276_compat(
    const struct GameWorld_Compat* world,
    int mapIndex, int mapX, int mapY, int groupIndex,
    struct FloorSensorContext_Compat* context)
{
    unsigned short thing;
    unsigned char square;
    int safety = 0;
    if (!world || !world->dungeon || !world->things || !context ||
        !orch_read_square_byte_compat(world->dungeon, mapIndex, mapX, mapY, &square)) return 0;
    context->squareType = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
    context->squareHasGroup = context->squareHasObject = 0;
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, mapIndex, mapX, mapY);
    while (thing != THING_ENDOFLIST && thing != THING_NONE && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        if (type == THING_TYPE_GROUP && THING_GET_INDEX(thing) != groupIndex)
            context->squareHasGroup = 1;
        else if (type > THING_TYPE_GROUP && type < THING_TYPE_PROJECTILE)
            context->squareHasObject = 1;
        thing = orch_next_thing_compat(world->things, thing);
    }
    return safety < 64 && thing == THING_ENDOFLIST;
}

static int orch_reaction_group_floor_sensor_pass_f0276_compat(
    struct GameWorld_Compat* world,
    int mapIndex, int mapX, int mapY, int groupIndex, int isAddition,
    struct F0267ThingMoveResultPc34Compat* move)
{
    struct FloorSensorContext_Compat context;
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    struct SensorTriggerResultList_Compat triggers;
    int count;
    if (!world || !world->dungeon || !world->things || !move) return 0;
    memset(&context, 0, sizeof(context));
    context.mapX = mapX; context.mapY = mapY;
    context.thingType = DM1_TRIGGER_SOURCE_CREATURE;
    context.objectType = -1;
    context.isAddition = isAddition;
    context.partyOnSquare = world->partyMapIndex == mapIndex &&
        world->party.mapX == mapX && world->party.mapY == mapY;
    context.partyChampionCount = world->party.championCount;
    context.editionPolicyBound = world->dungeon->dm1SensorEditionPolicyBound;
    context.floorC005PartyTypeFix = world->dungeon->dm1SensorFloorC005PartyTypeFix;
    context.floorC009Supported = world->dungeon->dm1SensorFloorC009Supported;
    context.floorC009VersionLimit = world->dungeon->dm1SensorFloorC009VersionLimit;
    if (!orch_group_floor_weight_context_f0276_compat(world,
            mapIndex, mapX, mapY, groupIndex, &context)) {
        move->sensorDispatchOverflow = 1;
        return 0;
    }
    count = F0717_SENSOR_EnumerateOnSquare_Compat(
        world->dungeon, world->things, mapIndex, mapX, mapY, sensors);
    if (count <= 0) return 0;
    memset(&triggers, 0, sizeof(triggers));
    if (!F0725_SENSOR_ProcessFloorSquare_Compat(sensors, count,
            world->things->sensors, world->things->sensorCount, &context, &triggers)) {
        move->sensorDispatchOverflow = 1;
        return 0;
    }
    orch_f0267_dispatch_sensor_results_compat(world, &triggers, mapIndex, mapX, mapY, move);
    if (triggers.rotationPending &&
        (triggers.rotationEffect == DM1_EFFECT_CLEAR || triggers.rotationEffect == DM1_EFFECT_TOGGLE) &&
        F0271_SENSOR_ProcessRotation_Compat(world, mapIndex, triggers.rotationMapX,
            triggers.rotationMapY, triggers.rotationCell, triggers.rotationEffect)) {
        ++move->localSensorRotations;
        move->lastLocalSensorRotation.effect = triggers.rotationEffect;
        move->lastLocalSensorRotation.mapX = triggers.rotationMapX;
        move->lastLocalSensorRotation.mapY = triggers.rotationMapY;
        move->lastLocalSensorRotation.cell = triggers.rotationCell;
    }
    return triggers.count;
}

/* MOVESENS.C F0267:799-807: actual departure only. No F0209 legality,
 * history, facing choice, event requeue or F0180 is owned by this primitive. */
static int orch_group_departure_physical_f0267_compat(
    struct GameWorld_Compat* world, int groupIndex, unsigned short groupThing, int mapIndex, int mapX, int mapY,
    int levitates, int shouldUnlink, struct F0267ThingMoveResultPc34Compat* sensors,
    int* soundCursor, struct OrchThingUnlinkReceipt_Compat* unlinkReceipt,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context)
{
    if (!levitates && shouldUnlink)
        (void)orch_reaction_group_floor_sensor_pass_f0276_compat(
            world,mapIndex,mapX,mapY,groupIndex,0,sensors);
    if (!orch_group_sensor_sounds_compat(world,sensors,soundCursor,result,context) ||
        sensors->sensorDispatchOverflow) return 0;
    if (shouldUnlink && !orch_unlink_thing_from_square_with_receipt_compat(
            world,mapIndex,mapX,mapY,groupThing,
            unlinkReceipt)) return 0;
    return 1;
}
/* MOVESENS.C F0267:848-873: insertion/sound/sensors only; no AI history. */
static int orch_group_arrival_physical_f0267_compat(
    struct GameWorld_Compat* world,int groupIndex,unsigned short groupThing,int mapIndex,int mapX,int mapY,
    const struct DM1CreatureInfo_Compat* info,int shouldLink,int shouldRestore,
    struct F0267ThingMoveResultPc34Compat* sensors,int* soundCursor,
    struct OrchThingUnlinkReceipt_Compat* unlinkReceipt,struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context)
{
    if (shouldLink && !orch_group_move_sound_compat(world,info,mapIndex,mapX,mapY,result,context)) {
        if (shouldRestore) (void)orch_restore_unlinked_thing_receipt_compat(world,unlinkReceipt);
        return 0;
    }
    if (!(info->attributes & DM1_ATTR_LEVITATION) && shouldLink)
        (void)orch_reaction_group_floor_sensor_pass_f0276_compat(world,mapIndex,mapX,mapY,groupIndex,1,sensors);
    if (!orch_group_sensor_sounds_compat(world,sensors,soundCursor,result,context)) return 0;
    if (sensors->sensorDispatchOverflow || (shouldLink &&
        !orch_link_existing_group_thing_to_square_list_only_compat(world,groupThing,mapIndex,mapX,mapY))) {
        if (shouldRestore) (void)orch_restore_unlinked_thing_receipt_compat(world,unlinkReceipt);
        return 0;
    }
    return 1;
}

static int orch_group_destination_physical_f0267_compat(
    struct GameWorld_Compat* world,
    const DM1_F0267GroupPhysicalRequestPc34* move,
    int groupIndex,
    int mapX,
    int mapY, int requireSpecial,
    const struct DM1CreatureInfo_Compat* info,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* runtimeContext)
{
    int soundCursor = 0;
    struct DungeonGroup_Compat* group = &world->things->groups[groupIndex];
    struct F0267ThingMoveResultPc34Compat sensors;
    struct OrchThingUnlinkReceipt_Compat unlinkReceipt;
    unsigned char dropCells[4];
    int dropCount = 0, fallKilled = 0, finalKillCell = EXPLOSION_CELL_CENTERED;
    int mapIndex = move->sourceMapIndex, teleported = 0, lastAudible = 0;
    int activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
    int wasAttacking = group->behavior == DM1_BEHAVIOR_ATTACK;
    int levitates = (info->attributes & DM1_ATTR_LEVITATION) != 0;
    int remaining;

    int previousActiveIndex=activeIndex;
    memset(&sensors, 0, sizeof(sensors));
    memset(&unlinkReceipt, 0, sizeof(unlinkReceipt));
    for (remaining = 100; remaining > 0; --remaining) {
        unsigned char square;
        int type;
        if (!orch_read_square_byte_compat(world->dungeon, mapIndex, mapX, mapY, &square))
            return ORCH_REACTION_MOVE_REJECTED;
        type = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        if (type == DUNGEON_ELEMENT_TELEPORTER && (square & 8)) {
            struct DungeonTeleporter_Compat tp;
            DM1_V1_TeleporterDefPc34 rotation;
            unsigned int directions, cells, rotatedDirections, rotatedCells;
            int selfTarget;
            if (!orch_find_teleporter_on_square_compat(world, mapIndex, mapX, mapY, &tp))
                return ORCH_REACTION_MOVE_REJECTED;
            if (!(tp.scope & 1)) break;
            if (tp.targetMapIndex >= world->dungeon->header.mapCount)
                return ORCH_REACTION_MOVE_REJECTED;
            /* MOVESENS.C F0267:524 passes the ORIGINAL source map to
             * F0262 for every hop, retaining its ACTIVE_GROUP direction owner. */
            if (!dm1_v1_dungeon_get_group_directions_f0147_pc34(
                    world->things, world->creatureAI, world->creatureAICount,
                    world->partyMapIndex, move->sourceMapIndex, groupIndex, &directions) ||
                !dm1_v1_dungeon_get_group_cells_f0145_pc34(
                    world->things, world->creatureAI, world->creatureAICount,
                    world->partyMapIndex, move->sourceMapIndex, groupIndex, &cells))
                return ORCH_REACTION_MOVE_REJECTED;
            memset(&rotation, 0, sizeof(rotation));
            rotation.destFacing = tp.rotation;
            rotation.absoluteRotation = tp.absoluteRotation;
            if (!DM1_V1_ApplyGroupTeleporterRotationF0262Pc34Compat(
                    &rotation, group->count, info->attributes & DM1_ATTR_SIZE_MASK,
                    directions, cells, &rotatedDirections, &rotatedCells) ||
                !dm1_v1_dungeon_set_group_directions_f0148_pc34(
                    world->things, world->creatureAI, world->creatureAICount,
                    world->partyMapIndex, move->sourceMapIndex, groupIndex, rotatedDirections) ||
                !dm1_v1_dungeon_set_group_cells_f0146_pc34(
                    world->things, world->creatureAI, world->creatureAICount,
                    world->partyMapIndex, move->sourceMapIndex, groupIndex, rotatedCells))
                return ORCH_REACTION_MOVE_REJECTED;
            group->direction = (unsigned char)(rotatedDirections & 3);
            group->cells = (unsigned char)rotatedCells;
            if (activeIndex >= 0)
                world->pc34ActiveGroupDirections[activeIndex] = (unsigned char)rotatedDirections;
            selfTarget = mapIndex == tp.targetMapIndex && mapX == tp.targetMapX && mapY == tp.targetMapY;
            mapIndex = tp.targetMapIndex; mapX = tp.targetMapX; mapY = tp.targetMapY;
            teleported = 1; lastAudible = tp.audible;
            if (tp.audible && !F0064_ORCH_RequestSourceSoundWithContext_Compat(
                world, DM1_SND_BUZZ, 1, mapIndex, mapX, mapY, result, runtimeContext))
                return ORCH_REACTION_MOVE_REJECTED;
            if (selfTarget) break;
            continue;
        }
        if (type == DUNGEON_ELEMENT_PIT && (square & 8) && !(square & 1) && !levitates) {
            unsigned char cells[4];
            int count = 0, priorMap = mapIndex;
            if (!orch_resolve_group_f0267_pit_destination_compat(
                    world, group, &mapIndex, &mapX, &mapY, &fallKilled,
                    cells, &count, &finalKillCell)) return ORCH_REACTION_MOVE_REJECTED;
            for (int i = 0; i < count && dropCount < 4; ++i) dropCells[dropCount++] = cells[i];
            if (fallKilled) break;
            if (mapIndex == priorMap) return ORCH_REACTION_MOVE_REJECTED;
            continue;
        }
        break;
    }
    if (!remaining) return ORCH_REACTION_MOVE_REJECTED;
    if (requireSpecial && !teleported && mapIndex == move->sourceMapIndex && !fallKilled)
        return ORCH_REACTION_MOVE_LOCAL; /* No admitted special route. */

    if (fallKilled || !orch_is_group_creature_allowed_on_map_compat(world, group, mapIndex)) {
        int allowed = orch_is_group_creature_allowed_on_map_compat(world, group, mapIndex);
        if (fallKilled)
            orch_apply_moving_killed_all_afterplay_f0190_compat(
                world, groupIndex, group, 1, move->sourceMapIndex, move->sourceMapX, move->sourceMapY,
                finalKillCell, mapIndex, mapX, mapY);
        if (!orch_apply_group_move_removal_plan_f0267_compat(
                world, group, dropCells, dropCount, fallKilled, allowed,
                move->sourceMapX, move->sourceMapY, mapIndex, mapX, mapY, result) ||
            !orch_unlink_thing_from_square_compat(world, move->sourceMapIndex, move->sourceMapX,
                move->sourceMapY, move->groupThing) ||
            !orch_delete_group_reaction_events_f0181_compat(world, move->sourceMapIndex,
                move->sourceMapX, move->sourceMapY)) return ORCH_REACTION_MOVE_REJECTED;
        orch_remove_active_group_state_compat(world, groupIndex);
        group->next = THING_NONE;
        orch_write_raw_group_compat(world->things, groupIndex);
        return ORCH_REACTION_MOVE_SOURCE_RETURN;
    }
    (void)orch_drop_moving_fixed_possessions_compat(world, group->creatureType,
        dropCells, dropCount, mapIndex, mapX, mapY);
    /* MOVESENS.C:799-807 runs source F0276 before unlink and :831-843
     * transfers blocked final insertion to the detached C60/C61 owner. */
    if (!orch_group_departure_physical_f0267_compat(world,groupIndex,move->groupThing,
            move->sourceMapIndex,move->sourceMapX,move->sourceMapY,levitates,1,
            &sensors,&soundCursor,&unlinkReceipt,result,runtimeContext))
        return ORCH_REACTION_MOVE_REJECTED;
    if (orch_square_has_group_or_party_compat(world, mapIndex, mapX, mapY)) {
        if (!orch_delete_group_reaction_events_f0181_compat(world, move->sourceMapIndex,
                move->sourceMapX, move->sourceMapY)) return ORCH_REACTION_MOVE_REJECTED;
        /* Native :831-843 removes ACTIVE before creating C60/61. Legacy
         * reaction adapter retains its existing scheduling/removal order. */
        if (!requireSpecial) orch_remove_active_group_state_compat(world,groupIndex);
        if (!orch_schedule_deferred_group_move_at_compat(world,mapIndex,mapX,mapY,
                move->groupThing,lastAudible,!requireSpecial)) return ORCH_REACTION_MOVE_REJECTED;
        if (requireSpecial) orch_remove_active_group_state_compat(world, groupIndex);
        group->next = THING_ENDOFLIST;
        orch_write_raw_group_compat(world->things, groupIndex);
        orch_f0267_consume_slot_sensor_receipts_compat(world, &sensors, result, runtimeContext && runtimeContext->sourceSoundRuntime);
        return ORCH_REACTION_MOVE_SOURCE_RETURN;
    }
    if (!orch_group_arrival_physical_f0267_compat(world,groupIndex,move->groupThing,mapIndex,mapX,mapY,
            info,1,1,&sensors,&soundCursor,&unlinkReceipt,result,runtimeContext))
        return ORCH_REACTION_MOVE_REJECTED;
    orch_f0267_consume_slot_sensor_receipts_compat(world, &sensors, result, runtimeContext && runtimeContext->sourceSoundRuntime);
    if (requireSpecial) orch_group_move_observation_compat(result, groupIndex, group->creatureType, mapX, mapY, runtimeContext);
    if (mapIndex != world->partyMapIndex) {
        orch_remove_active_group_state_compat(world, groupIndex);
    } else {
        activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        if (activeIndex < 0 && move->sourceMapIndex != world->partyMapIndex) {
            /* MOVESENS.C:861-864: only a true arrival from off-party-map
             * creates F0183 state. Detached C60/C61 insertion stays separate. */
            if (!orch_add_generated_group_active_state_compat(world, groupIndex,
                    group, mapIndex, mapX, mapY, GAMEWORLD_CREATURE_AI_CAPACITY,
                    result)) return ORCH_REACTION_MOVE_REJECTED;
            activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        }
        if (activeIndex < 0) return ORCH_REACTION_MOVE_REJECTED;
        world->creatureAI[activeIndex].groupMapIndex = mapIndex;
        world->creatureAI[activeIndex].groupMapX = mapX;
        world->creatureAI[activeIndex].groupMapY = mapY;
        world->creatureAI[activeIndex].groupCells = group->cells;
        if (requireSpecial && teleported && wasAttacking)
            for (int i = 0; i < 4; ++i) world->creatureAI[activeIndex].aspect[i] &= ~0x80;
    }
    if (!requireSpecial)
        orch_group_move_observation_compat(result,groupIndex,group->creatureType,mapX,mapY,runtimeContext);
    if (requireSpecial || teleported || mapIndex != move->sourceMapIndex) {
        /* F0262:101-112 returns nonzero for EVERY admitted group TP.
         * F0267:873-886 then owns F0180 and old-square event cleanup. */
        {
            if (!requireSpecial) {
                /* Publish decoded TP rotation before authenticating the new
                 * physical chain; this is C04 projection, not event creation. */
                orch_write_raw_group_compat(world->things,groupIndex);
                if (!F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
                        world,move->groupThing,mapIndex,mapX,mapY)) return ORCH_REACTION_MOVE_REJECTED;
            } else {
                int before = world->timeline.count;
                orch_schedule_generated_group_wandering_event_compat(world,groupIndex,group,mapIndex,mapX,mapY);
                if (world->timeline.count != before+1) return ORCH_REACTION_MOVE_REJECTED;
            }
        }
        /* Preserve :873-885 ordering: F0180 creates the new event before
         * F0181/F0182 removes old-square events, even for self-targeting TPs. */
        /* F0182 targets the PREVIOUS ACTIVE slot, only for same-party-map
         * attacking TP result>1. Off-party-map departure has native result1. */
        if (!requireSpecial && teleported && wasAttacking && mapIndex==world->partyMapIndex) {
            if (previousActiveIndex<0 || previousActiveIndex>=world->creatureAICount)
                return ORCH_REACTION_MOVE_REJECTED;
            for (int i=0;i<4;++i) world->creatureAI[previousActiveIndex].aspect[i]&=~0x80;
        }
        if (!orch_delete_group_reaction_events_f0181_compat(world, move->sourceMapIndex,
                move->sourceMapX, move->sourceMapY)) return ORCH_REACTION_MOVE_REJECTED;
        activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        if (activeIndex >= 0 && group->behavior == DM1_BEHAVIOR_WANDER)
            world->creatureAI[activeIndex].stateKind = AI_STATE_WANDER;
    }
    orch_write_raw_group_compat(world->things, groupIndex);
    return requireSpecial || teleported || mapIndex != move->sourceMapIndex
        ? ORCH_REACTION_MOVE_SOURCE_RETURN : ORCH_REACTION_MOVE_LOCAL;
}

static int orch_reaction_group_special_destination_f0267_compat(
    struct GameWorld_Compat* world,const struct TimelineEvent_Compat* ev,
    int groupIndex,int mapX,int mapY,const struct DM1CreatureInfo_Compat* info,
    struct TickResult_Compat* result,const DM1RuntimeContext_Compat* context)
{
    DM1_F0267GroupPhysicalRequestPc34 move;
    memset(&move,0,sizeof(move));
    move.groupThing=orch_make_thing_ref_compat(THING_TYPE_GROUP,groupIndex);
    move.sourceMapIndex=ev->mapIndex;move.sourceMapX=ev->mapX;move.sourceMapY=ev->mapY;
    move.destinationMapX=mapX;move.destinationMapY=mapY;
    return orch_group_destination_physical_f0267_compat(world,&move,groupIndex,
        mapX,mapY,1,info,result,context);
}

static int orch_apply_creature_tick_group_move_f0267_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    int selectedMoveDirection,
    int sourceOwnsContinuation, const DM1RuntimeContext_Compat* runtimeContext)
{
    int soundCursor = 0;
    int groupIndex;
    int activeIndex;
    int direction;
    int destMapX;
    int destMapY;
    int killedByProjectile = 0;
    int destinationPassable;
    int destinationBlocked;
    struct DungeonGroup_Compat* group;
    struct DM1CreatureInfo_Compat creatureInfo;
    struct TimelineEvent_Compat nextEvent;
    DM1_V1_OrdinaryGroupMovePlanPc34 movePlan;
    DM1_V1_OrdinaryGroupMoveApplyPlanPc34 applyPlan;
    struct OrchThingUnlinkReceipt_Compat unlinkReceipt;
    struct F0267ThingMoveResultPc34Compat sensors;

    if (!world || !ev || !world->things || !world->dungeon) return 0;

    groupIndex = ev->aux0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount || !world->things->groups) return 0;
    activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
    /* GROUP.C F0209:1923-1931 has no ACTIVE_GROUP off the party map.
     * Only the authenticated early branch supplies an explicit direction. */
    if (activeIndex < 0 && (ev->mapIndex == world->partyMapIndex ||
            selectedMoveDirection < 0 || selectedMoveDirection > 3))
        return ORCH_REACTION_MOVE_SOURCE_RETURN;
    group = &world->things->groups[groupIndex];
    /* GROUP.C F0209:2162-2176 moves along the selected candidate, not
     * the packed creature facing subsequently published by F0206. */
    direction = selectedMoveDirection >= 0 && selectedMoveDirection < 4
        ? selectedMoveDirection : (activeIndex >= 0
            ? (world->creatureAI[activeIndex].groupDirection & 3)
            : (group->direction & 3));
    memset(&movePlan, 0, sizeof(movePlan));
    if (!DM1_V1_PlanOrdinaryGroupMoveF0267Pc34Compat(
            ev->mapX, ev->mapY, direction, 1, 0, 0,
            world->gameTick, &movePlan) ||
        !movePlan.valid) {
        return 0;
    }
    destMapX = movePlan.destinationMapX;
    destMapY = movePlan.destinationMapY;

    memset(&creatureInfo, 0, sizeof(creatureInfo));
    if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,
            (int)group->creatureType, &creatureInfo)) {
        return 0;
    }
    {
        unsigned short firstThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            world->dungeon, world->things, ev->mapIndex, destMapX, destMapY);
        int doorVertical = 0;
        if (firstThing != THING_NONE && firstThing != THING_ENDOFLIST &&
            THING_GET_TYPE(firstThing) == THING_TYPE_DOOR &&
            THING_GET_INDEX(firstThing) >= 0 &&
            THING_GET_INDEX(firstThing) < world->things->doorCount &&
            world->things->doors) {
            doorVertical = world->things->doors[THING_GET_INDEX(firstThing)].vertical;
        }
        /* ReDMCSB GROUP.C F0203:1491-1551 owns terrain legality.  The
         * previous context-only check admitted every creature onto an open
         * pit and used a universal door threshold, bypassing the authentic
         * G0243 Attributes word and destination DOOR orientation. */
        destinationPassable = F0708_MOVEMENT_IsSquarePassableForCreature_Compat(
            world->dungeon, ev->mapIndex, destMapX, destMapY,
            creatureInfo.attributes, doorVertical, 1);
    }
    destinationBlocked = orch_square_has_group_or_party_compat(
        world, ev->mapIndex, destMapX, destMapY);
    if (!DM1_V1_PlanOrdinaryGroupMoveF0267Pc34Compat(
            ev->mapX, ev->mapY, direction, destinationPassable,
            destinationBlocked, 0, world->gameTick, &movePlan) ||
        !movePlan.valid) {
        return 0;
    }
    if (movePlan.route != DM1_V1_GROUP_MOVE_ROUTE_RETRY_PC34) {
        if (!orch_apply_f0266_group_projectile_precheck_compat(
                world, groupIndex, ev->mapIndex, ev->mapX, ev->mapY,
                destMapX, destMapY, &killedByProjectile, result, runtimeContext)) {
            return 0;
        }
        if (!DM1_V1_PlanOrdinaryGroupMoveF0267Pc34Compat(
                ev->mapX, ev->mapY, direction, destinationPassable,
                destinationBlocked, killedByProjectile, world->gameTick,
                &movePlan) ||
            !movePlan.valid) {
            return 0;
        }
        if (killedByProjectile) return ORCH_REACTION_MOVE_SOURCE_RETURN;
        {
            int special = orch_reaction_group_special_destination_f0267_compat(
                world, ev, groupIndex, destMapX, destMapY, &creatureInfo, result, runtimeContext);
            if (special != ORCH_REACTION_MOVE_LOCAL) return special;
        }
    }
    memset(&applyPlan, 0, sizeof(applyPlan));
    if (!DM1_V1_PlanOrdinaryGroupMoveApplyF0267Pc34Compat(
            &movePlan, ev->mapIndex, ev->mapX, ev->mapY, direction, group->cells,
            world->gameTick, &applyPlan) ||
        !applyPlan.valid) {
        return 0;
    }
    if (applyPlan.shouldRemoveActiveGroup) {
        (void)orch_unlink_thing_from_square_compat(
            world, applyPlan.sourceMapIndex, applyPlan.sourceMapX,
            applyPlan.sourceMapY,
            orch_make_thing_ref_compat(THING_TYPE_GROUP, groupIndex));
        group->next = THING_NONE;
        orch_remove_active_group_state_compat(world, groupIndex);
        return ORCH_REACTION_MOVE_SOURCE_RETURN;
    }
    if (movePlan.route == DM1_V1_GROUP_MOVE_ROUTE_RETRY_PC34) {
        if (!sourceOwnsContinuation) {
            nextEvent = *ev;
            nextEvent.fireAtTick = world->gameTick + 1u;
            if (!orch_schedule_group_wander_with_c14_indices_compat(world, &nextEvent))
                return ORCH_REACTION_MOVE_REJECTED;
        }
        return ORCH_REACTION_MOVE_LOCAL_RETRY;
    }

    memset(&unlinkReceipt, 0, sizeof(unlinkReceipt));
    memset(&sensors, 0, sizeof(sensors));
    if (!orch_group_departure_physical_f0267_compat(world,groupIndex,
            orch_make_thing_ref_compat(THING_TYPE_GROUP,groupIndex),applyPlan.sourceMapIndex,applyPlan.sourceMapX,applyPlan.sourceMapY,
            (creatureInfo.attributes & DM1_ATTR_LEVITATION)!=0,applyPlan.shouldUnlinkSource,
            &sensors,&soundCursor,&unlinkReceipt,result,runtimeContext) ||
        !orch_group_arrival_physical_f0267_compat(world,groupIndex,
            orch_make_thing_ref_compat(THING_TYPE_GROUP,groupIndex),applyPlan.activeMapIndex,applyPlan.activeMapX,applyPlan.activeMapY,&creatureInfo,
            applyPlan.shouldLinkDestination,applyPlan.shouldUnlinkSource,
            &sensors,&soundCursor,&unlinkReceipt,result,runtimeContext))
        return ORCH_REACTION_MOVE_REJECTED;
    orch_f0267_consume_slot_sensor_receipts_compat(world, &sensors, result, runtimeContext && runtimeContext->sourceSoundRuntime);
    /* F0209:1923-1931 translates an off-map group without F0206: its
     * raw packed facing/cells remain unchanged on an ordinary move. */
    if (activeIndex >= 0) {
        group->direction = (unsigned char)applyPlan.groupDirection;
        world->creatureAI[activeIndex].groupMapIndex = applyPlan.activeMapIndex;
        world->creatureAI[activeIndex].groupMapX = applyPlan.activeMapX;
        world->creatureAI[activeIndex].groupMapY = applyPlan.activeMapY;
        world->creatureAI[activeIndex].groupCells = applyPlan.activeCells;
    }

    if (applyPlan.shouldLinkDestination &&
        applyPlan.activeMapIndex == ev->mapIndex &&
        (applyPlan.activeMapX != ev->mapX || applyPlan.activeMapY != ev->mapY)) {
        if (activeIndex >= 0)
            (void)F0209_DM1_GROUP_CommitMoveHistory_Compat(
                world, groupIndex, ev->mapX, ev->mapY);
        {
            DM1RuntimeEventReceipt_Compat receipt;
            memset(&receipt, 0, sizeof(receipt));
            receipt.kind = DM1_RUNTIME_EVENT_CREATURE_MOVED;
            receipt.mapIndex = applyPlan.activeMapIndex;
            receipt.groupIndex = groupIndex;
            receipt.creatureIndex = -1;
            receipt.creatureType = group->creatureType;
            receipt.championIndex = -1;
            receipt.fromX = ev->mapX;
            receipt.fromY = ev->mapY;
            receipt.toX = applyPlan.activeMapX;
            receipt.toY = applyPlan.activeMapY;
            DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
        }
    }

    orch_group_move_observation_compat(result,
         groupIndex, (int32_t)group->creatureType,
         applyPlan.activeMapX, applyPlan.activeMapY, runtimeContext);

    /* GROUP.C F0209:2173-2185 only commits F0267's destination here;
     * its common tail at 2463 schedules the single F0208 continuation.
     * Requeueing the consumed C29/C37 as well duplicates each move/retry
     * and eventually starves unrelated door and sensor events. The legacy
     * creature-tick and other reaction routes retain their existing retry
     * owner below until their separate continuation plans are complete. */
    if (!applyPlan.shouldRequeue || sourceOwnsContinuation) return 1;
    nextEvent = *ev;
    nextEvent.fireAtTick = applyPlan.nextFireAtTick;
    nextEvent.mapIndex = applyPlan.nextEventMapIndex;
    nextEvent.mapX = applyPlan.nextEventMapX;
    nextEvent.mapY = applyPlan.nextEventMapY;
    return orch_schedule_group_wander_with_c14_indices_compat(world, &nextEvent);
}

static int orch_handle_creature_tick_group_move_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    /* C37 is the F0180 wander event as well as a F0209 behavior update.
     * ReDMCSB GROUP.C F0209 owns the decision first; only its selected move
     * enters MOVESENS.C F0267. */
    if (ev && ev->aux2 >= DM1_EVENT_REACTION_DANGER_ON_SQUARE &&
        ev->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        return orch_handle_creature_reaction_event_compat(world, ev, result, runtimeContext);
    }
    return orch_apply_creature_tick_group_move_f0267_compat(world, ev, result, -1, 0, runtimeContext);
}

static int orch_ai_state_to_dm1_behavior_compat(int stateKind)
{
    switch (stateKind) {
        case AI_STATE_ATTACK: return DM1_BEHAVIOR_ATTACK;
        case AI_STATE_APPROACH: return DM1_BEHAVIOR_APPROACH;
        case AI_STATE_FLEE: return DM1_BEHAVIOR_FLEE;
        case AI_STATE_WANDER:
        case AI_STATE_IDLE:
        default:
            return DM1_BEHAVIOR_WANDER;
    }
}

static int orch_apply_f0206_active_group_directions_compat(
    struct GameWorld_Compat* world,
    struct CreatureAIState_Compat* ai,
    struct DungeonGroup_Compat* group,
    struct DM1ActiveGroup_Compat* activeGroup,
    int activeIndex,
    int direction,
    int creatureSize)
{
    int creatureIndex;
    int twoHalfSquareCreatures;
    int sourceSlot;
    if (!world || !ai || !group || !activeGroup || activeIndex < 0 ||
        direction < 0 || direction > 3) {
        return 0;
    }
    sourceSlot = orch_active_group_source_slot_compat(world, activeIndex);
    /* GROUP.C F0206:1626-1636.  It calls F0205 for every admitted turn,
     * thereby sharing F0205's cross-dispatch owner memo. */
    twoHalfSquareCreatures = group->count != 0 &&
        creatureSize == DM1_SIZE_HALF_SQUARE;
    creatureIndex = twoHalfSquareCreatures ? (int)group->count - 1 :
        (int)group->count;
    do {
        if (creatureIndex != 0 &&
            F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2) == 0) {
            continue;
        }
        if (!orch_f0205_set_direction_with_source_owner_compat(
                activeGroup, direction, creatureIndex, creatureSize,
                (int)group->count, &world->masterRng, sourceSlot,
                world->gameTick, &world->pc34F0205LastHalfPairOwnerValid,
                &world->pc34F0205LastHalfPairOwnerSlot,
                &world->pc34F0205LastHalfPairOwnerTick)) return 0;
    } while (creatureIndex-- != 0);
    /* C04 holds its primary direction, while ACTIVE_GROUP retains all four
     * F0205-packed creature directions between C29-C41 events. */
    group->direction = (unsigned char)(activeGroup->directions & 0x03);
    ai->groupDirection = group->direction;
    if (activeIndex < world->pc34ActiveGroupSourceCount) {
        world->pc34ActiveGroupDirections[activeIndex] =
            (unsigned char)activeGroup->directions;
    }
    /* F0206 updates C04's primary direction together with ACTIVE_GROUP's
     * packed F0205 directions. C30 can take this route after a projectile
     * impact, before the next C38 reads the active-group receipt. */
    orch_write_raw_group_compat(world->things, activeGroup->groupThingIndex);
    return 1;
}

static int orch_apply_f0205_creature_turn_retry_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    struct CreatureAIState_Compat* ai, struct DungeonGroup_Compat* group,
    struct DM1ActiveGroup_Compat* activeGroup, int activeIndex,
    int creatureIndex, int direction, int creatureSize)
{
    struct DM1ActiveGroup_Compat staged;
    struct RngState_Compat stagedRng;
    struct TimelineEvent_Compat retry;
    int ownerValid;
    int ownerSlot;
    uint32_t ownerTick;
    int sourceSlot;

    if (!world || !ev || !ai || !group || !activeGroup || activeIndex < 0 ||
        creatureIndex < 0 || creatureIndex > (int)group->count ||
        direction < 0 || direction > 3) return 0;
    if (((activeGroup->directions >> (creatureIndex * 2)) & 3) == direction) return 0;
    staged = *activeGroup;
    stagedRng = world->masterRng;
    ownerValid = world->pc34F0205LastHalfPairOwnerValid;
    ownerSlot = world->pc34F0205LastHalfPairOwnerSlot;
    ownerTick = world->pc34F0205LastHalfPairOwnerTick;
    sourceSlot = orch_active_group_source_slot_compat(world, activeIndex);
    if (!orch_f0205_set_direction_with_source_owner_compat(
            &staged, direction, creatureIndex, creatureSize, (int)group->count,
            &stagedRng, sourceSlot, world->gameTick, &ownerValid, &ownerSlot,
            &ownerTick)) return 0;
    retry = *ev;
    retry.fireAtTick = world->gameTick + 2u;
    if (!orch_schedule_group_wander_with_c14_indices_compat(world, &retry)) return 0;
    *activeGroup = staged;
    world->masterRng = stagedRng;
    world->pc34F0205LastHalfPairOwnerValid = ownerValid;
    world->pc34F0205LastHalfPairOwnerSlot = ownerSlot;
    world->pc34F0205LastHalfPairOwnerTick = ownerTick;
    group->direction = (unsigned char)(staged.directions & 3);
    ai->groupDirection = group->direction;
    if (activeIndex < world->pc34ActiveGroupSourceCount)
        world->pc34ActiveGroupDirections[activeIndex] = (unsigned char)staged.directions;
    orch_write_raw_group_compat(world->things, activeGroup->groupThingIndex);
    return 1;
}

static int orch_apply_f0209_reaction_move_f0267_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    int groupIndex,
    const struct DM1BehaviorResult_Compat* behavior,
    struct TickResult_Compat* result,
    int* outReactionMoveHandled,
    int* outSourceMustReturn, const DM1RuntimeContext_Compat* runtimeContext)
{
    if (outReactionMoveHandled) *outReactionMoveHandled = 0;
    if (outSourceMustReturn) *outSourceMustReturn = 0;
    if (!world || !ev || !behavior || groupIndex != ev->aux0) return 0;
    if (behavior->actionKind != DM1_ACTION_MOVE &&
        behavior->actionKind != DM1_ACTION_FLEE_MOVE) {
        return 1;
    }

    /* GROUP.C F0209 reaches MOVESENS.C F0267 only after its authenticated
     * C29-C41 direction decision.  Do not manufacture a group move when
     * the physical source owner refuses the loaded C04/SFT state. */
    int outcome = orch_apply_creature_tick_group_move_f0267_compat(
            world, ev, result, behavior->moveDirection,
            ev->aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP ||
                behavior->deferDangerMoveContinuation ||
                behavior->deferFleeContinuation, runtimeContext);
    if (outcome == ORCH_REACTION_MOVE_REJECTED) return 0;
    if (outReactionMoveHandled)
        *outReactionMoveHandled = outcome == ORCH_REACTION_MOVE_LOCAL;
    if (outSourceMustReturn)
        *outSourceMustReturn = outcome == ORCH_REACTION_MOVE_SOURCE_RETURN;
    return 1;
}

/* GROUP.C F0209 consumes an event only when its C04 owner is still the
 * group on the event square.  The runtime mirror is not sufficient: a
 * stale timeline entry must not create ACTIVE_GROUP state or reanimate a
 * raw group that no longer owns that SFT chain. */
static int orch_f0209_authenticate_reaction_source_compat(
    const struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    int groupIndex,
    int activeIndex,
    unsigned short* outActualThing)
{
    const struct DungeonGroup_Compat* group;
    const unsigned char* raw;
    unsigned short thing, actualThing = THING_NONE;
    int groupMatches = 0;
    int safety = 0;

    if (outActualThing) *outActualThing = THING_NONE;
    if (!world || !ev || !world->dungeon || !world->things ||
        !world->dungeon->loaded || !world->things->loaded ||
        !world->things->groups || activeIndex < 0 ||
        ev->kind != TIMELINE_EVENT_CREATURE_REACTION ||
        ev->aux2 < DM1_EVENT_REACTION_DANGER_ON_SQUARE ||
        ev->aux2 > DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3 ||
        ev->aux0 != groupIndex || groupIndex < 0 ||
        groupIndex >= world->things->groupCount ||
        !world->things->rawThingData[THING_TYPE_GROUP] ||
        groupIndex >= world->things->thingCounts[THING_TYPE_GROUP] ||
        world->creatureAI[activeIndex].reserved0 != groupIndex ||
        world->creatureAI[activeIndex].groupMapIndex != ev->mapIndex ||
        world->creatureAI[activeIndex].groupMapX != ev->mapX ||
        world->creatureAI[activeIndex].groupMapY != ev->mapY ||
        activeIndex >= world->pc34ActiveGroupSourceCount) {
        return 0;
    }

    group = &world->things->groups[groupIndex];
    raw = world->things->rawThingData[THING_TYPE_GROUP] + groupIndex * 16;
    /* The C04 Thing identity is immutable for the lifetime of this event.
     * Its mutable cells/health/behavior bytes may have been changed by an
     * earlier authenticated event in the same dispatch pass. */
    if (r_u16(raw) != group->next || r_u16(raw + 2) != group->slot ||
        raw[4] != group->creatureType || ev->aux1 != group->creatureType) {
        return 0;
    }

    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        world->dungeon, world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
            THING_GET_INDEX(thing) == groupIndex) {
            ++groupMatches;
            actualThing = thing;
        }
        thing = orch_next_thing_compat(world->things, thing);
    }
    if (groupMatches != 1 || safety >= 64) return 0;
    if (outActualThing) *outActualThing = actualThing;
    return 1;
}

/* Explicit source authentication: no reaction event is manufactured. */
static int orch_f0267_loaded_group_owner_compat(
    const struct GameWorld_Compat* world,unsigned short requested,int map,int x,int y,
    int* outIndex,int* outActive)
{
    int index=THING_GET_INDEX(requested),active=-1,matches=0,groupTypeCount=0,steps=0;
    unsigned short cursor;
    if(!world||!world->dungeon||!world->things||!world->dungeon->loaded||
       !world->things->loaded||!world->dungeon->tilesLoaded||THING_GET_TYPE(requested)!=THING_TYPE_GROUP||
       !world->things->groups||!world->things->rawThingData[4]||
       index>=world->things->groupCount||index>=world->things->thingCounts[4]||
       map<0||world->dungeon->header.mapCount>256||map>=world->dungeon->header.mapCount||!world->dungeon->maps||
       !world->dungeon->tiles||x<0||y<0||x>=world->dungeon->maps[map].width||
       y>=world->dungeon->maps[map].height)return 0;
    /* Admit compact source layout explicitly; never F0511's dense fallback. */
    const struct DungeonDatState_Compat* d=world->dungeon;
    const struct DungeonThings_Compat* t=world->things;
    int column=0,heads=0;
    if(!d->columnsCumulativeSquareFirstThingCount||d->dungeonColumnCount<=0||
       !t->squareFirstThings||t->squareFirstThingCount<=0||
       d->header.squareFirstThingCount!=t->squareFirstThingCount||
       world->creatureAICount<0||world->creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY||
       world->pc34ActiveGroupSourceCount<0||
       world->pc34ActiveGroupSourceCount>GAMEWORLD_CREATURE_AI_CAPACITY)return 0;
    for(int m=0;m<d->header.mapCount;m++){
        int width=d->maps[m].width,height=d->maps[m].height;
        if(width<=0||height<=0||width>32||height>32||!d->tiles[m].squareData||
           d->tiles[m].squareCount<width*height)return 0;
        for(int cx=0;cx<width;cx++){
            if(column>=d->dungeonColumnCount||
               d->columnsCumulativeSquareFirstThingCount[column++]!=heads)return 0;
            for(int cy=0;cy<height;cy++)if(d->tiles[m].squareData[cx*height+cy]&DUNGEON_SQUARE_MASK_THING_LIST){
                if(heads>=t->squareFirstThingCount||t->squareFirstThings[heads]==THING_NONE||
                   t->squareFirstThings[heads]==THING_ENDOFLIST)return 0;
                ++heads;
            }
        }
    }
    if(column!=d->dungeonColumnCount)return 0;
    const struct DungeonGroup_Compat* group=world->things->groups+index;
    const unsigned char* raw=world->things->rawThingData[4]+16*index;
    unsigned bits=r_u16(raw+14);
    if(r_u16(raw)!=group->next||r_u16(raw+2)!=group->slot||raw[4]!=group->creatureType||
       raw[5]!=group->cells||(bits&15)!=group->behavior||((bits>>5)&3)!=group->count||
       ((bits>>8)&3)!=group->direction||((bits>>10)&1)!=group->doNotDiscard)return 0;
    for(int c=0;c<4;c++)if(r_u16(raw+6+2*c)!=group->health[c])return 0;
    cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon,world->things,map,x,y);
    while(cursor!=THING_ENDOFLIST&&cursor!=THING_NONE&&steps++<(1<<14)){
        if(cursor==requested)++matches;
        if(THING_GET_TYPE(cursor)==THING_TYPE_GROUP)++groupTypeCount;
        cursor=F0512_DUNGEON_GetThingNext_Compat(world->things,cursor);
    }
    if(cursor!=THING_ENDOFLIST||steps>=(1<<14)||matches!=1||groupTypeCount!=1)return 0;
    if(map==world->partyMapIndex){
        active=orch_find_active_group_state_index_compat(world,index);
        if(active<0||active>=world->pc34ActiveGroupSourceCount||
           world->pc34ActiveGroupSourceSlotValid[active]!=1||
           world->pc34ActiveGroupSourceSlot[active]<0||
           world->pc34ActiveGroupSourceSlot[active]>=DM1_PC34_ACTIVE_GROUP_CAPACITY||
           world->creatureAI[active].reserved0!=index||world->creatureAI[active].groupMapIndex!=map||
           world->creatureAI[active].groupMapX!=x||world->creatureAI[active].groupMapY!=y)return 0;
        for(int i=0;i<world->creatureAICount;i++)if(i!=active&&
            (world->creatureAI[i].reserved0==index||
             (world->pc34ActiveGroupSourceSlotValid[i]&&
              world->pc34ActiveGroupSourceSlot[i]==world->pc34ActiveGroupSourceSlot[active])))return 0;
    }
    *outIndex=index;*outActive=active;return 1;
}

int F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
    struct GameWorld_Compat* world,const DM1_F0267GroupPhysicalRequestPc34* move,
    struct TickResult_Compat* result,const DM1RuntimeContext_Compat* context,
    int* outSourceReturnNonzero)
{
    int index,active,killed=0,outcome;
    struct DM1CreatureInfo_Compat info;
    if(outSourceReturnNonzero)*outSourceReturnNonzero=-1;
    if(!move||!result||!outSourceReturnNonzero||!world||move->sourceMapIndex!=world->partyMapIndex||
       !orch_f0267_loaded_group_owner_compat(world,move->groupThing,move->sourceMapIndex,
            move->sourceMapX,move->sourceMapY,&index,&active)||
       move->destinationMapX<0||move->destinationMapY<0||
       move->destinationMapX>=world->dungeon->maps[move->sourceMapIndex].width||
       move->destinationMapY>=world->dungeon->maps[move->sourceMapIndex].height)return 0;
    memset(&info,0,sizeof(info));
    if(!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,world->things->groups[index].creatureType,&info))return 0;
    if(!orch_apply_f0266_group_projectile_precheck_compat(world,index,move->sourceMapIndex,
        move->sourceMapX,move->sourceMapY,move->destinationMapX,move->destinationMapY,&killed,result,context))return 0;
    if(killed){*outSourceReturnNonzero=1;return 1;}
    outcome=orch_group_destination_physical_f0267_compat(world,move,index,
        move->destinationMapX,move->destinationMapY,0,&info,result,context);
    if(outcome==ORCH_REACTION_MOVE_REJECTED)return 0;
    *outSourceReturnNonzero=outcome==ORCH_REACTION_MOVE_LOCAL?0:1;
    return 1;
}

int F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
    struct GameWorld_Compat* world,unsigned short groupThing,int map,int x,int y)
{
    int index,active,planned[1024];
    struct DM1CreatureInfo_Compat info;
    struct TimelineEvent_Compat event;
    struct TimelineQueue_Compat staged;
    if(!orch_f0267_loaded_group_owner_compat(world,groupThing,map,x,y,&index,&active))return 0;
    struct DungeonGroup_Compat* group=world->things->groups+index;
    memset(&info,0,sizeof(info));
    if(!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world,group->creatureType,&info)||
       info.movementTicks<0||info.movementTicks>255)return 0;
    memset(&event,0,sizeof(event));
    event.kind=TIMELINE_EVENT_CREATURE_REACTION;event.fireAtTick=world->gameTick+1u;
    event.mapIndex=map;event.mapX=x;event.mapY=y;event.aux0=index;event.aux1=group->creatureType;
    event.aux2=DM1_EVENT_UPDATE_BEHAVIOR_GROUP;event.aux3=0;
    event.aux4=0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|(255-info.movementTicks);
    staged=world->timeline;
    /* Modern reject-before-publish policy: validate real comparator/C14
     * relocation first. No mutable source state is published on rejection. */
    if(!orch_stage_group_source_event_pc34(world,&staged,&event)||
       !orch_plan_group_timeline_c14_indices_compat(world,&staged,planned))return 0;
    /* GROUP.C:328-338 commits Behavior BEFORE AddEvent. The queue above is
     * still a private validation copy, not a published native event. */
    if(group->behavior>=DM1_BEHAVIOR_USELESS4){
        group->behavior=DM1_BEHAVIOR_WANDER;
        if(active>=0)world->creatureAI[active].stateKind=AI_STATE_WANDER;
        orch_write_raw_group_compat(world->things,index);
    }
    orch_publish_group_timeline_c14_indices_compat(world,&staged,planned);
    return 1;
}

/* ReDMCSB GROUP.C F0208 prepares EVENT.Map_Time/C.Ticks and TIMELINE.C
 * F0238 inserts that exact event. A C38-C41 dispatch passes its already
 * applied F0179 timestamp for the delayed C33-C36 handoff; C32-C36 pass
 * their separately resolved aspect deadline. Queue failure restores the
 * state captured at insertion entry, not the whole F0209 transaction. */
static int orch_f0209_insert_next_event_f0238_compat(
    struct GameWorld_Compat* world,
    const struct DM1BehaviorReactionApplyPlan_Compat* applyPlan,
    struct DM1ActiveGroup_Compat* activeGroup,
    struct CreatureAIState_Compat* ai,
    const struct DungeonGroup_Compat* group,
    uint32_t f0179UpdateTime)
{
    struct TimelineEvent_Compat next;
    struct DM1CreatureInfo_Compat creatureInfo;
    struct TimelineQueue_Compat timelineBefore;
    struct RngState_Compat rngBefore;
    struct DM1GroupAddEventPlan_Compat addPlan;
    int aspectBefore[4];
    uint32_t requestedTime;
    int sourcePriorityValid;

    if (!world || !applyPlan || !activeGroup || !ai || !group ||
        !applyPlan->shouldScheduleNextEvent ||
        applyPlan->nextEventType < DM1_EVENT_REACTION_DANGER_ON_SQUARE ||
        applyPlan->nextEventType > DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        return 0;
    }

    memset(&creatureInfo, 0, sizeof(creatureInfo));
    sourcePriorityValid = F0890d_ORCH_GetCreatureInfoForWorld_Compat(
        world, group->creatureType, &creatureInfo) &&
        creatureInfo.movementTicks >= 0 && creatureInfo.movementTicks <= 255;

    requestedTime = applyPlan->nextEventFireAtTick;
    timelineBefore = world->timeline;
    rngBefore = world->masterRng;
    memcpy(aspectBefore, activeGroup->aspect, sizeof(aspectBefore));
    if (f0179UpdateTime != 0u) {
        requestedTime = f0179UpdateTime;
        /* GROUP.C F0209:2458-2463 adds incoming aspect-event C.Ticks
         * to the behavior deadline, already carried by F0810, rather
         * than to F0179's independently resolved aspect deadline. */
    }

    if (!F0208_DM1_GROUP_BuildAddEventPlan_Compat(
            applyPlan->nextEventType, applyPlan->nextEventFireAtTick,
            requestedTime, &addPlan) || !addPlan.valid ||
        addPlan.eventType < DM1_EVENT_REACTION_DANGER_ON_SQUARE ||
        addPlan.eventType > DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        world->masterRng = rngBefore;
        memcpy(activeGroup->aspect, aspectBefore, sizeof(aspectBefore));
        return 0;
    }

    memset(&next, 0, sizeof(next));
    next.kind = TIMELINE_EVENT_CREATURE_REACTION;
    next.fireAtTick = addPlan.mapTime;
    next.mapIndex = applyPlan->nextEventMapIndex;
    next.mapX = applyPlan->nextEventMapX;
    next.mapY = applyPlan->nextEventMapY;
    next.aux0 = applyPlan->nextEventGroupIndex;
    next.aux1 = applyPlan->nextEventCreatureType;
    next.aux2 = addPlan.eventType;
    next.aux3 = (int)addPlan.ticks;
    next.aux4 = 0x100; /* EVENT.C.Ticks is source-owned, never inferred. */
    if (sourcePriorityValid) {
        next.aux4 |= TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                     (255 - creatureInfo.movementTicks);
    }
    if (!orch_schedule_group_wander_with_c14_indices_compat(world, &next)) {
        world->timeline = timelineBefore;
        world->masterRng = rngBefore;
        memcpy(activeGroup->aspect, aspectBefore, sizeof(aspectBefore));
        return 0;
    }

    orch_write_group_aspects_compat(ai, activeGroup);
    return 1;
}

/* ReDMCSB GROUP.C F0207 lines 1695-1815 performs the action selected by
 * F0209's C38-C41 branch.  F0810 already owns the behavior decision; this
 * M10 bridge owns only the live projectile/champion mutation and receipt. */
/* GROUP.C F0209 T0209044: prepare every creature's first attack event in
 * descending slot order. Publish the queue, RNG and group only together. */
static int orch_f0209_begin_attack_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    struct DungeonGroup_Compat* group, struct CreatureAIState_Compat* ai,
    int activeIndex, const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1ActiveGroup_Compat* active,
    struct TickResult_Compat* result)
{
    struct TimelineQueue_Compat queue = world->timeline;
    struct RngState_Compat rng = world->masterRng;
    struct DM1ActiveGroup_Compat staged = *active;
    int ownerValid = world->pc34F0205LastHalfPairOwnerValid;
    int ownerSlot = world->pc34F0205LastHalfPairOwnerSlot;
    uint32_t ownerTick = world->pc34F0205LastHalfPairOwnerTick;
    int sourceSlot = orch_active_group_source_slot_compat(world, activeIndex);
    struct OrchF0179SoundList_Compat sounds;
    int i;
    memset(&sounds, 0, sizeof(sounds));
    /* GROUP.C:2012: C31 removes this square's old C29-C41 events
     * before attack entry. Keep deletion inside the staged transaction. */
    if (ev->aux2 == DM1_EVENT_REACTION_PARTY_IS_ADJACENT &&
        !orch_delete_group_reaction_queue_f0181_compat(
            &queue, ev->mapIndex, ev->mapX, ev->mapY)) return 0;
    for (i = group->count; i >= 0; --i) {
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        struct DM1GroupAddEventPlan_Compat plan;
        struct TimelineEvent_Compat next;
        uint32_t time = world->gameTick + 1u;
        if (((staged.directions >> (i * 2)) & 3) != ctx->currentGroupPrimaryDirToParty &&
            !(i && F0732_COMBAT_RngRandom_Compat(&rng, 2))) {
            /* GROUP.C F0205:1606-1620 suppresses repeated pair turns at
             * the same game time. All calls in this fanout share a tick.
             * F0209 still draws the turn delay after a suppressed call. */
            if (!orch_f0205_set_direction_with_source_owner_compat(
                    &staged, ctx->currentGroupPrimaryDirToParty, i,
                    ctx->creatureSize, group->count, &rng, sourceSlot,
                    world->gameTick, &ownerValid, &ownerSlot, &ownerTick)) return 0;
            time = world->gameTick + F0732_COMBAT_RngRandom_Compat(&rng, 4) + 2u;
        }
        /* GROUP.C:2094,2123: C37 does not draw or add the incoming
         * non-behavior-event delay. C32-C36 does, even for zero ticks. */
        if (ev->aux2 < DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {
            int delay = (ctx->creatureInfo.attackTicks >> 1) +
                F0732_COMBAT_RngRandom_Compat(&rng, 4);
            if (delay > ctx->eventTicks) delay = ctx->eventTicks;
            time += delay;
        }
        if (!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                &staged, group, &ctx->creatureInfo, i, 0, world->gameTick,
                &rng, &aspect) || !aspect.valid ||
            !F0208_DM1_GROUP_BuildAddEventPlan_Compat(
                DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 + i, time,
                aspect.next_update_time, &plan) || !plan.valid) return 0;
        orch_record_f0179_sounds_compat(&sounds, &aspect);
        memset(&next, 0, sizeof(next));
        next.kind = TIMELINE_EVENT_CREATURE_REACTION;
        next.fireAtTick = plan.mapTime;
        next.mapIndex = ev->mapIndex;
        next.mapX = ev->mapX;
        next.mapY = ev->mapY;
        next.aux0 = staged.groupThingIndex;
        next.aux1 = group->creatureType;
        next.aux2 = plan.eventType;
        next.aux3 = plan.ticks;
        next.aux4 = 0x100;
        next.aux4 |= TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                     (255 - ctx->creatureInfo.movementTicks);
        if (!orch_stage_group_source_event_pc34(world, &queue, &next)) return 0;
    }
    if (!orch_commit_group_timeline_c14_indices_compat(world,&queue)) return 0;
    world->masterRng = rng;
    world->pc34F0205LastHalfPairOwnerValid = ownerValid;
    world->pc34F0205LastHalfPairOwnerSlot = ownerSlot;
    world->pc34F0205LastHalfPairOwnerTick = ownerTick;
    ai->stateKind = AI_STATE_ATTACK;
    ai->lastSeenPartyMapX = ctx->partyMapX;
    ai->lastSeenPartyMapY = ctx->partyMapY;
    ai->groupDirection = staged.directions & 3;
    world->pc34ActiveGroupDirections[activeIndex] = (unsigned char)staged.directions;
    orch_write_group_aspects_compat(ai, &staged);
    group->behavior = DM1_BEHAVIOR_ATTACK;
    group->direction = staged.directions & 3;
    orch_write_raw_group_compat(world->things, staged.groupThingIndex);
    orch_emit_f0179_sounds_compat(world, ev, result, &sounds);
    return 1;
}

static void orch_emit_f0207_attack_sound_compat(
    const struct DungeonGroup_Compat* group,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result)
{
    int soundIndex;
    if (!group || !ev || !result) return;
    /* GROUP.C F0207:1802-1815 requests the attack ordinal after melee or
     * projectile work, including a resolved miss. The event owns the
     * coordinates before a later C04 move can change the group square.
     * F20 has no spell-sound fallback for a missing attack ordinal. */
    soundIndex = DM1_CreatureSound_AttackIndexForType(group->creatureType, 0);
    if (soundIndex != DM1_SND_NONE)
        emit(result, EMIT_SOUND_REQUEST, soundIndex,
             ev->mapX, ev->mapY, ev->mapIndex);
}

struct OrchSourceChampionDamageContext_Compat {
    const struct GameWorld_Compat* world;
    int championIndex;
    int candidateOrdinal;
};

static int orch_resolve_f0230_champion_damage_source_compat(
    void* opaque, int rawAttack, int allowedWounds, int attackType,
    struct RngState_Compat* rng, DM1ChampionDamageResult_Compat* damage)
{
    const struct OrchSourceChampionDamageContext_Compat* context = opaque;
    if (!context) return 0;
    return orch_resolve_champion_damage_f0321_source_compat(
        context->world, context->championIndex, rawAttack, allowedWounds,
        attackType, context->candidateOrdinal, rng, damage);
}

static int orch_apply_f0207_creature_attack_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct DungeonGroup_Compat* group,
    const struct DM1GroupBehaviorContext_Compat* ctx,
    const struct DM1ActiveGroup_Compat* activeGroup,
    const struct DM1BehaviorResult_Compat* behavior,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    int creatureIndex;

    if (!world || !ev || !group || !ctx || !activeGroup || !behavior) return 0;
    if (behavior->actionKind != DM1_ACTION_ATTACK) return 1;
    creatureIndex = ev->aux2 - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    if (creatureIndex < 0 || creatureIndex > (int)group->count) return 1;

    /* ReDMCSB GROUP.C F0207:1691 updates G0361 at attack entry, before
     * either melee or projectile resolution (including failed attacks). */
    world->lifecycle.lastCreatureAttackTime = world->gameTick;

    if (behavior->attackIsProjectile) {
        DM1_CreatureProjectileCreateRequestPc34 request;
        struct ProjectileCreateInput_Compat input;
        struct TimelineEvent_Compat firstMove;
        struct ProjectileList_Compat projectilesBefore;
        struct TimelineQueue_Compat timelineBefore;
        DM1_C14PoolReservationPc34 c14;
        int slot = -1;

        memset(&request, 0, sizeof(request));
        request.creatureGroupIndex = ev->aux0;
        request.partyMapIndex = ev->mapIndex;
        request.groupMapX = ev->mapX;
        request.groupMapY = ev->mapY;
        request.projectileThing = behavior->projectileThing;
        request.targetCell = behavior->attackTargetCell;
        request.direction = behavior->projectileDirection;
        request.kineticEnergy = behavior->projectileKineticEnergy;
        request.attack = behavior->projectileAttack;
        request.stepEnergy = behavior->projectileStepEnergy;
        request.gameTick = (int)world->gameTick;
        memset(&input, 0, sizeof(input));
        memset(&firstMove, 0, sizeof(firstMove));
        if (!world->things || !world->dungeon ||
            !dm1_v1_c14_pool_reserve_pc34(world->things, &c14)) return 0;
        projectilesBefore = world->projectiles;
        timelineBefore = world->timeline;
        if (!dm1_v1_build_creature_projectile_create_input_pc34(&request, &input) ||
            !F0810_PROJECTILE_Create_Compat(
                &input, &world->projectiles, &slot, &firstMove)) {
            (void)dm1_v1_c14_pool_rollback_pc34(&c14);
            return 0;
        }
        if (THING_GET_INDEX(c14.thing) != slot) {
            world->projectiles = projectilesBefore;
            (void)dm1_v1_c14_pool_rollback_pc34(&c14);
            return 0;
        }
        /* F0212 publishes C14 before F0238 inserts its C48/C49.  Use the
         * same F0219 insertion handoff for that first receipt: in the host's
         * ordered queue it rebases every later authenticated C14.EventIndex,
         * rather than leaving a shifted owner behind for a later C38 sweep. */
        orch_bind_source_first_projectile_event_f0212_compat(&input,c14.thing,&firstMove);
        if (!dm1_v1_c14_pool_initialize_and_link_pc34(
                &c14, world->dungeon, (unsigned short)behavior->projectileThing,
                input.kineticEnergy, input.attack, 0xffffu,
                input.cell, input.mapIndex, input.mapX, input.mapY) ||
            !orch_schedule_projectile_move_f0219_compat(
                world, slot, &firstMove)) {
            world->projectiles = projectilesBefore;
            world->timeline = timelineBefore;
            (void)dm1_v1_c14_pool_rollback_pc34(&c14);
            return 0;
        }
        {
            DM1RuntimeEventReceipt_Compat receipt;
            memset(&receipt, 0, sizeof(receipt));
            receipt.kind = DM1_RUNTIME_EVENT_CREATURE_PROJECTILE_LAUNCHED;
            receipt.mapIndex = ev->mapIndex;
            receipt.groupIndex = ev->aux0;
            receipt.creatureIndex = creatureIndex;
            receipt.creatureType = group->creatureType;
            receipt.championIndex = -1;
            receipt.outcome = COMBAT_OUTCOME_INVALID;
            receipt.attackPower = behavior->projectileAttack;
            receipt.damage = 0;
            receipt.hpBefore = -1;
            receipt.hpAfter = -1;
            receipt.fromX = ev->mapX;
            receipt.fromY = ev->mapY;
            receipt.toX = world->party.mapX;
            receipt.toY = world->party.mapY;
            DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
        }
        emit(result, EMIT_CREATURE_ATTACK, ev->aux0, creatureIndex, slot, 1);
        orch_emit_f0207_attack_sound_compat(group, ev, result);
        return 1;
    }

    {
        int targetCell;
        int targetChampion = -1;
        int i;
        DM1_MeleeTargetAdmissionInputPc34 targetAdmission;
        DM1_MeleeTargetAdmissionReceiptPc34 targetReceipt;
        struct CombatantCreatureSnapshot_Compat attacker;
        struct CombatantChampionSnapshot_Compat defender;
        struct CombatResult_Compat combat;
        struct OrchSourceChampionDamageContext_Compat sourceDamage;
        DM1CreatureMeleePostlude_Compat postlude;

        /* F0229 orders party cells before F0230 begins its damage work.
         * The admission previews that source selection, but deliberately
         * leaves the F0230/F0304 consumer and its live RNG ownership intact. */
        memset(&targetAdmission, 0, sizeof(targetAdmission));
        memset(&targetReceipt, 0, sizeof(targetReceipt));
        targetAdmission.things = world->things;
        targetAdmission.groupIndex = ev->aux0;
        targetAdmission.group = group;
        targetAdmission.activeGroup = activeGroup;
        targetAdmission.event = ev;
        targetAdmission.partyMapIndex = world->partyMapIndex;
        targetAdmission.partyMapX = world->party.mapX;
        targetAdmission.partyMapY = world->party.mapY;
        targetAdmission.creatureIndex = creatureIndex;
        targetAdmission.rng = &world->masterRng;
        if (!dm1_v1_melee_target_admit_f0229_f0230_pc34(
                &targetAdmission, &targetReceipt) || !targetReceipt.valid) {
            return 1;
        }

        /* GROUP.C F0207 derives the party-facing target cell before it
         * branches between ranged and melee. */
        if (activeGroup->cells == DM1_SINGLE_CENTERED_CREATURE_CELL) {
            targetCell = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 2);
        } else {
            targetCell = (((activeGroup->cells >> (creatureIndex * 2)) +
                           5 - ctx->currentGroupPrimaryDirToParty) & 2) >> 1;
        }
        targetCell = (targetCell + ctx->currentGroupPrimaryDirToParty) & 3;

        if (ctx->creatureInfo.attributes & DM1_ATTR_ATTACK_ANY_CHAMPION) {
            targetChampion = F0732_COMBAT_RngRandom_Compat(&world->masterRng, 4);
            for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
                int candidate = (targetChampion + i) & 3;
                if (world->party.champions[candidate].present &&
                    world->party.champions[candidate].hp.current > 0) {
                    targetChampion = candidate;
                    break;
                }
            }
            if (i == CHAMPION_MAX_PARTY) return 1;
        } else {
            targetChampion = F0286_CHAMPION_GetTargetChampionIndex_Compat(
                &world->party, ev->mapX, ev->mapY,
                (unsigned int)targetCell, &world->masterRng);
            if (targetChampion < 0) return 1;
        }

        memset(&attacker, 0, sizeof(attacker));
        memset(&defender, 0, sizeof(defender));
        memset(&combat, 0, sizeof(combat));
        if (!F0888_ORCH_GetCreatureSnapshot_Compat(world, ev->aux0, creatureIndex,
                orch_cmd_attack_doubled_map_difficulty_compat(world), &attacker)) {
            return 0;
        }
        sourceDamage.world = world;
        sourceDamage.championIndex = targetChampion;
        sourceDamage.candidateOrdinal = runtimeContext
            ? runtimeContext->candidateChampionOrdinal : 0;
        /* PROJEXPL.C F0230 awards PARRY before its hit/damage work. A
         * real level-up affects this attack; F0304 excludes the candidate. */
        if (targetChampion + 1 != sourceDamage.candidateOrdinal &&
            !orch_consume_f0230_parry_source_compat(world, ev, group, &attacker,
                targetChampion, creatureIndex, NULL, result)) return 0;
        memset(&postlude, 0, sizeof(postlude));
        if (!orch_build_defender_champion_snapshot_compat(
                world, targetChampion, attacker.attackType, &defender) ||
            !F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
                &attacker, &defender, &world->masterRng, &combat,
                orch_resolve_f0230_champion_damage_source_compat,
                &sourceDamage, &postlude)) {
            return 0;
        }
        orch_writeback_cmd_attack_luck_compat(world, targetChampion, &defender);
        if (combat.wakeFromRest) {
            world->partyIsResting = 0;
            world->lifecycle.rest.isResting = 0;
        }
        /* GROUP.C F0207:1793-1797 records F0230's actual return +1,
         * even on a miss. The source primary direction is already owned
         * by this attack context: recomputing F0228 would spend extra RNG. */
        if (group->creatureType != DM1_CREATURE_TYPE_GIGGLER) {
            (void)DM1_CHAMPION_RecordDamageFacing_Compat(
                &world->party.champions[targetChampion], combat.damageApplied,
                ctx->currentGroupPrimaryDirToParty);
        }
        if (combat.damageApplied > 0) {
            /* ReDMCSB GROUP.C F0207 lines 1788-1797 chooses this champion
             * and cell before F0230 calls F0321.  Keep the receipt until
             * F0889's same-tick damage boundary rather than collapsing it
             * onto PartyState.activeChampionIndex. */
            /* F0230 owns C09+championIndex as delayed native C20. Keep
             * F0889's aggregate damage receipt silent so it cannot play an
             * early duplicate; F0322 poison remains independently silent. */
            orch_stage_champion_combat_silent_compat(world, targetChampion,
                                                      targetCell, &combat);
            (void)DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(
                world, targetChampion);
            if (postlude.poisonTriggered &&
                !F0322_ORCH_PoisonChampionWithContext_Compat(world,
                    targetChampion, (uint16_t)postlude.adjustedPoisonAttack,
                    result, runtimeContext)) return 0;
        }
        {
            DM1RuntimeEventReceipt_Compat receipt;
            memset(&receipt, 0, sizeof(receipt));
            receipt.kind = DM1_RUNTIME_EVENT_CREATURE_ATTACK;
            receipt.mapIndex = ev->mapIndex;
            receipt.groupIndex = ev->aux0;
            receipt.creatureIndex = creatureIndex;
            receipt.creatureType = group->creatureType;
            receipt.championIndex = targetChampion;
            receipt.outcome = combat.outcome;
            receipt.damage = combat.damageApplied;
            receipt.hpBefore = world->party.champions[targetChampion].hp.current;
            receipt.hpAfter = -1; /* F0889 applies staged damage later in this tick. */
            receipt.fromX = ev->mapX;
            receipt.fromY = ev->mapY;
            receipt.toX = world->party.mapX;
            receipt.toY = world->party.mapY;
            DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
        }
        emit(result, EMIT_CREATURE_ATTACK, ev->aux0, creatureIndex,
             combat.damageApplied, 0);
        orch_emit_f0207_attack_sound_compat(group, ev, result);
    }
    return 1;
}

/* MENU.C F0401:978-984 orders ATTACK cleanup/F0180 before final raw
 * C04 FLEE and ACTIVE_GROUP byte assignment. No movement or RNG here. */
int F0401_DM1_GROUP_CommitFrightened_Compat(
    struct GameWorld_Compat* world, int groupIndex,
    int mapIndex, int mapX, int mapY, int delayFleeingFromTarget)
{
    struct DungeonGroup_Compat* group;
    struct CreatureAIState_Compat* ai;
    struct DM1ActiveGroup_Compat active;
    struct DM1CreatureInfo_Compat info;
    struct TimelineEvent_Compat wander;
    struct TimelineQueue_Compat stagedTimeline;
    int index;
    if (!world || !world->things || !world->things->groups ||
        groupIndex < 0 || groupIndex >= world->things->groupCount ||
        (index = orch_find_active_group_state_index_compat(world, groupIndex)) < 0)
        return 0;
    group = &world->things->groups[groupIndex];
    ai = &world->creatureAI[index];
    if (!F0890b_ORCH_AdmitF0231ReactionSource_Compat(
            world, groupIndex, mapIndex, mapX, mapY) ||
        ai->groupMapIndex != mapIndex || ai->groupMapX != mapX || ai->groupMapY != mapY)
        return 0;
    if (group->behavior == DM1_BEHAVIOR_ATTACK) {
        if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world, group->creatureType, &info))
            return 0;
        memset(&wander, 0, sizeof(wander));
        wander.kind = TIMELINE_EVENT_CREATURE_REACTION;
        wander.fireAtTick = world->gameTick + 1u;
        wander.mapIndex = mapIndex; wander.mapX = mapX; wander.mapY = mapY;
        wander.aux0 = groupIndex; wander.aux1 = group->creatureType;
        wander.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        wander.aux4 = 0x100 | TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                      (255 - info.movementTicks);
        /* Admit the whole source handoff before publishing any partial
         * cleanup. A full host queue must not strand ATTACK in WANDER. */
        stagedTimeline = world->timeline;
        if (!orch_delete_group_reaction_queue_f0181_compat(
                &stagedTimeline, mapIndex, mapX, mapY) ||
            !orch_stage_group_source_event_pc34(world, &stagedTimeline, &wander)) return 0;
        memset(&active, 0, sizeof(active));
        orch_read_group_aspects_compat(&active, ai);
        /* F0182's aspect half belongs to the same admitted transaction.
         * Commit the final delete+F0180 queue against its ORIGINAL C14
         * indices once; do not first publish deletion and then overwrite it
         * with a clone whose EventIndex rebasing was never committed. */
        orch_clear_attack_aspects_f0182_compat(&active);
        if (!orch_commit_group_timeline_c14_indices_compat(world, &stagedTimeline))
            return 0;
        orch_write_group_aspects_compat(ai, &active);
        group->behavior = DM1_BEHAVIOR_WANDER;
    }
    group->behavior = DM1_BEHAVIOR_FLEE;
    ai->stateKind = AI_STATE_FLEE;
    ai->fearCounter = delayFleeingFromTarget & 0xff;
    orch_write_raw_group_compat(world->things, groupIndex);
    return 1;
}

/* Scratch PC34-only early branch. ReDMCSB GROUP.C F0209:1908-1943.
 * No ACTIVE_GROUP, FreezeLife, F0179 or F0206 belongs to this branch.
 * Unsupported high-wariness TP/archenemy evidence is not a blocked move. */
/* Private bounded ownership view for GROUP.C F0209:1923-1944 and
 * MOVESENS.C F0267/F0276. Nothing pointed to by the original world is
 * published until physical/sensor work and the FINAL C14 plan both admit.
 * Dispatch's preceding event pop is outside this transaction boundary. */
struct OrchOffpartyStage_Compat {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct TickResult_Compat result;
    struct { void* original; void* copy; size_t bytes; int publish; } pools[320];
    int poolCount;
};

static void* orch_offparty_clone_pool_compat(struct OrchOffpartyStage_Compat* stage,
    void* original, size_t bytes, int publish)
{
    void* copy;
    int i;
    if (!original || stage->poolCount >= 320) return NULL;
    copy = malloc(bytes ? bytes : 1u);
    if (!copy) return NULL;
    if (bytes) memcpy(copy, original, bytes);
    i = stage->poolCount++;
    stage->pools[i].original = original;
    stage->pools[i].copy = copy;
    stage->pools[i].bytes = bytes;
    stage->pools[i].publish = publish;
    return copy;
}

static void orch_offparty_free_stage_compat(struct OrchOffpartyStage_Compat* stage)
{
    if (!stage) return;
    for (int i = 0; i < stage->poolCount; ++i) free(stage->pools[i].copy);
    free(stage);
}

static int orch_offparty_init_stage_compat(struct OrchOffpartyStage_Compat* stage,
    struct GameWorld_Compat* world, const struct TickResult_Compat* result)
{
    int count;
    if (!world || !world->dungeon || !world->things) return 0;
    stage->world = *world;
    stage->dungeon = *world->dungeon;
    stage->things = *world->things;
    stage->world.dungeon = &stage->dungeon;
    stage->world.things = &stage->things;
    stage->world.ownsDungeon = 0;
    if (result) stage->result = *result;
#define ORCH_CLONE_FIELD(owner, field, bytes, publish) do { \
    if ((owner)->field) { \
        (owner)->field = orch_offparty_clone_pool_compat(stage, \
            (owner)->field, (bytes), (publish)); \
        if (!(owner)->field) return 0; \
    } else if (bytes) return 0; \
} while (0)
    count = stage->dungeon.header.mapCount;
    if (count < 1 || count > 256) return 0;
    ORCH_CLONE_FIELD(&stage->dungeon, maps,
        (size_t)count * sizeof(*stage->dungeon.maps), 1);
    /* The descriptor copy contains private tile pointers: never copy those
     * descriptors back into caller-owned pointer tables. */
    ORCH_CLONE_FIELD(&stage->dungeon, tiles,
        (size_t)count * sizeof(*stage->dungeon.tiles), 0);
    for (int i = 0; i < count; ++i) {
        int squares = stage->dungeon.tiles[i].squareCount;
        int width = stage->dungeon.maps[i].width, height = stage->dungeon.maps[i].height;
        if (width < 1 || width > 32 || height < 1 || height > 32 ||
            squares != width * height) return 0;
        ORCH_CLONE_FIELD(&stage->dungeon.tiles[i], squareData, (size_t)squares, 1);
    }
    count = stage->dungeon.dungeonColumnCount;
    if (count < 1 || count > 8192) return 0;
    ORCH_CLONE_FIELD(&stage->dungeon, columnsCumulativeSquareFirstThingCount,
        (size_t)count * sizeof(unsigned short), 1);
    count = stage->things.squareFirstThingCount;
    if (count < 0 || count > 65535) return 0;
    ORCH_CLONE_FIELD(&stage->things, squareFirstThings,
        (size_t)count * sizeof(unsigned short), 1);
    for (int i = 0; i < 16; ++i) {
        count = stage->things.thingCounts[i];
        if (count < 0 || count > 1024) return 0;
        size_t bytes = (size_t)count * s_thingDataByteCount[i];
        ORCH_CLONE_FIELD(&stage->things, rawThingData[i], bytes, 1);
    }
#define ORCH_CLONE_TYPED(field, counter, type) do { \
    count = stage->things.counter; \
    if (count < 0 || count > 1024 || count != stage->things.thingCounts[type]) return 0; \
    ORCH_CLONE_FIELD(&stage->things, field, (size_t)count * sizeof(*stage->things.field), 1); \
} while (0)
    ORCH_CLONE_TYPED(doors, doorCount, THING_TYPE_DOOR);
    ORCH_CLONE_TYPED(teleporters, teleporterCount, THING_TYPE_TELEPORTER);
    ORCH_CLONE_TYPED(textStrings, textStringCount, THING_TYPE_TEXTSTRING);
    ORCH_CLONE_TYPED(sensors, sensorCount, THING_TYPE_SENSOR);
    ORCH_CLONE_TYPED(groups, groupCount, THING_TYPE_GROUP);
    ORCH_CLONE_TYPED(weapons, weaponCount, THING_TYPE_WEAPON);
    ORCH_CLONE_TYPED(armours, armourCount, THING_TYPE_ARMOUR);
    ORCH_CLONE_TYPED(scrolls, scrollCount, THING_TYPE_SCROLL);
    ORCH_CLONE_TYPED(potions, potionCount, THING_TYPE_POTION);
    ORCH_CLONE_TYPED(containers, containerCount, THING_TYPE_CONTAINER);
    ORCH_CLONE_TYPED(junks, junkCount, THING_TYPE_JUNK);
    ORCH_CLONE_TYPED(projectiles, projectileCount, THING_TYPE_PROJECTILE);
    ORCH_CLONE_TYPED(explosions, explosionCount, THING_TYPE_EXPLOSION);
#undef ORCH_CLONE_TYPED
    count = stage->things.textDataWordCount;
    if (count < 0 || count > 65535) return 0;
    ORCH_CLONE_FIELD(&stage->things, textData, (size_t)count * sizeof(unsigned short), 1);
#undef ORCH_CLONE_FIELD
    return 1;
}

/* F0161/F0159 floor walks are bounded by the authenticated allocated
 * pool capacity, not an arbitrary number of objects on one square.
 * No valid acyclic chain can contain more than this many records. */
static int orch_offparty_floor_chain_capacity_compat(
    const struct DungeonThings_Compat* things, int* capacity)
{
    int total = 0;
    if (!things || !capacity) return 0;
    for (int i = 0; i < 16; ++i) {
        if (things->thingCounts[i] < 0 || things->thingCounts[i] > 1024) return 0;
        total += things->thingCounts[i];
    }
    *capacity = total;
    return 1;
}

/* GROUP.C F0202:1504-1523 scans real floor C15 records, not runtime
 * explosion slots or C24 receipts. Preserve that narrow owner contract.
 * Loaded raw/typed divergence is unsupported, never a clear square. */
static int orch_f0202_find_floor_fluxcage_compat(
    const struct GameWorld_Compat* world, int mapIndex, int mapX, int mapY,
    int* found)
{
    unsigned short thing;
    int guard = 0, capacity;
    if (!world || !world->dungeon || !world->things || !found) return 0;
    if (!orch_offparty_floor_chain_capacity_compat(world->things, &capacity)) return 0;
    *found = 0;
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon,
        world->things, mapIndex, mapX, mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < capacity) {
        const unsigned char* raw = dm1_v1_dungeon_get_thing_data_pc34(
            world->things, thing);
        int type = THING_GET_TYPE(thing);
        if (!raw || s_orch_thing_data_byte_count[type] < 2 ||
            r_u16(raw) == THING_NONE) return 0;
        if (type == THING_TYPE_EXPLOSION) {
            int index = THING_GET_INDEX(thing);
            if (!orch_f0267_validate_raw_live_thing_owner_compat(
                    world->things, thing)) return 0;
            if (world->things->explosions[index].type == C050_EXPLOSION_FLUXCAGE) {
                *found = 1;
                return 1; /* Source returns at the FIRST matching C050. */
            }
        }
        thing = r_u16(raw);
    }
    return thing == THING_ENDOFLIST && guard <= capacity;
}

/* DUNGEON.C F0139:1050-1080/BUG0_67: retain exact numeric G0380.
 * Do not weaken the separate strict-C04 F0139 API or substitute this group.
 * A known byte not in the map allowlist is a successful false answer. */
static int orch_g0380_allows_map_compat(const struct GameWorld_Compat* world,
    int mapIndex, int* allowed)
{
    DM1G0380RawPool pools[16];
    DM1G0380ReadReceipt receipt;
    const struct DungeonMapDesc_Compat* map;
    int phase;
    if (allowed) *allowed = 0;
    if (!world || !world->dungeon || !world->things || !allowed ||
        !world->dungeon->loaded || !world->things->loaded ||
        !world->dungeon->maps || mapIndex < 0 ||
        mapIndex >= world->dungeon->header.mapCount) return 0;
    phase = world->pc34F0209CurrentGroupPhase;
    if ((phase != DM1_G0380_PHASE_BOOT_ZERO &&
         phase != DM1_G0380_PHASE_PARTY_1997) ||
        (phase == DM1_G0380_PHASE_BOOT_ZERO && world->pc34F0209CurrentGroupThing != 0) ||
        (phase == DM1_G0380_PHASE_PARTY_1997 &&
         THING_GET_TYPE(world->pc34F0209CurrentGroupThing) != THING_TYPE_GROUP)) return 0;
    for (int i = 0; i < 16; ++i) {
        int count = world->things->thingCounts[i];
        if (count < 0 || count > 1024) return 0;
        pools[i].bytes = world->things->rawThingData[i];
        pools[i].recordCount = count;
        pools[i].stride = s_orch_thing_data_byte_count[i];
        pools[i].byteCount = (size_t)count * (size_t)pools[i].stride;
    }
    map = &world->dungeon->maps[mapIndex];
    if (!dm1_g0380_read_allowed(pools, world->pc34F0209CurrentGroupThing,
            world->dungeon->dm1G0380AddressMode,
            world->dungeon->dm1G0380NativeEndian,
            map->allowedCreatureTypes, map->creatureTypeCount, &receipt)) return 0;
    *allowed = receipt.allowed;
    return 1;
}

static int orch_f0209_offparty_apply_pc34_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* runtimeContext)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    const struct DungeonMapDesc_Compat* map;
    struct DungeonGroup_Compat* group;
    struct DM1CreatureInfo_Compat info;
    struct RngState_Compat rng;
    struct TimelineEvent_Compat next;
    const unsigned char* raw;
    unsigned short thing;
    int groupIndex = ev->aux0, matches = 0, guard = 0, capacity;
    int direction, x, y, canMove = 0;
    uint32_t delay;
    if (!world->dungeon || !world->dungeon->loaded ||
        !world->dungeon->tilesLoaded || !world->dungeon->maps ||
        !world->dungeon->tiles || !world->things->loaded ||
        !world->things->rawThingData[THING_TYPE_GROUP] ||
        ev->kind != TIMELINE_EVENT_CREATURE_REACTION ||
        ev->mapIndex < 0 || ev->mapIndex >= world->dungeon->header.mapCount ||
        groupIndex < 0 || groupIndex >= world->things->groupCount ||
        groupIndex >= world->things->thingCounts[THING_TYPE_GROUP]) return 1;
    map = &world->dungeon->maps[ev->mapIndex];
    if (ev->mapX < 0 || ev->mapX >= map->width ||
        ev->mapY < 0 || ev->mapY >= map->height ||
        !world->dungeon->tiles[ev->mapIndex].squareData) return 1;
    /* A lingering ACTIVE_GROUP is inconsistent residency, not permission
     * to use the party-map behavior machine or rebuild an owner. */
    if (orch_find_active_group_state_index_compat(world, groupIndex) >= 0) return 0;
    group = &world->things->groups[groupIndex];
    raw = world->things->rawThingData[THING_TYPE_GROUP] + (size_t)groupIndex * 16u;
    if (group->next == THING_NONE || r_u16(raw) != group->next ||
        r_u16(raw + 2) != group->slot || raw[4] != group->creatureType ||
        ev->aux1 != group->creatureType) return 1;
    if (!orch_offparty_floor_chain_capacity_compat(world->things, &capacity)) return 0;
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon,
        world->things, ev->mapIndex, ev->mapX, ev->mapY);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < capacity) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
            THING_GET_INDEX(thing) == groupIndex) ++matches;
        const unsigned char* node = dm1_v1_dungeon_get_thing_data_pc34(world->things, thing);
        if (!node || s_orch_thing_data_byte_count[THING_GET_TYPE(thing)] < 2 ||
            r_u16(node) == THING_NONE) return 0;
        thing = r_u16(node);
    }
    if (thing != THING_ENDOFLIST || guard > capacity) return 0;
    if (matches != 1) return 1;
    if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world, group->creatureType, &info) ||
        info.movementTicks < 0 || info.movementTicks > 255) return 0;
    if (!dm1_v1_offparty_policy_delay(
            world->dungeon->dm1OffPartyEditionPolicy, info.movementTicks,
            ev->mapIndex, world->partyMapIndex, &delay)) return 0;
    rng = world->masterRng;
    direction = F0732_COMBAT_RngRandom_Compat(&rng, 4);
    x = ev->mapX + dx[direction]; y = ev->mapY + dy[direction];
    if (info.movementTicks != 255 && x >= 0 && x < map->width &&
        y >= 0 && y < map->height) {
        unsigned char square = world->dungeon->tiles[ev->mapIndex].squareData[x * map->height + y];
        int type = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        int doorVertical = 0;
        /* F0202:1495-1502 rejects basic terrain BEFORE fluxcage,
         * teleporter, door and group tests. Offparty passes FALSE for
         * imaginary pits/fakewalls. No predicate below draws RNG. */
        int basicTerrain = type != DUNGEON_ELEMENT_WALL &&
            type != DUNGEON_ELEMENT_STAIRS &&
            (type != DUNGEON_ELEMENT_PIT || !(square & 8) ||
                (info.attributes & DM1_ATTR_LEVITATION)) &&
            (type != DUNGEON_ELEMENT_FAKEWALL || (square & 4));
        int fluxcage = 0;
        if (basicTerrain && (info.attributes & DM1_ATTR_ARCHENEMY)) {
            if (!orch_f0202_find_floor_fluxcage_compat(world,
                    ev->mapIndex, x, y, &fluxcage)) return 0;
            if (fluxcage) {
                /* F0202:1517-1521 sets even an already true direction
                 * and increments the unsigned16 count on EVERY hit.
                 * Offparty returns before F0209's party-only reset. */
                world->pc34F0202FluxCages[direction] = 1;
                world->pc34F0202FluxCageCount = (uint16_t)(
                    world->pc34F0202FluxCageCount + 1u);
            }
        }
        if (basicTerrain && !fluxcage) {
            int teleporterBlocks = 0;
            /* F0202:1524-1533 uses stale G0380 ONLY for creature-scope
             * TPs. The later real F0267 checks the MOVING group's type. */
            if (type == DUNGEON_ELEMENT_TELEPORTER && (square & 8) &&
                ((info.properties >> 12) & 15) >= 10) {
                struct DungeonTeleporter_Compat tp;
                int allowed;
                if (!orch_find_teleporter_on_square_compat(world,
                        ev->mapIndex, x, y, &tp)) return 0;
                if (tp.scope & 1) {
                    if (!orch_g0380_allows_map_compat(world,
                            tp.targetMapIndex, &allowed)) return 0;
                    teleporterBlocks = !allowed;
                }
            }
            if (!teleporterBlocks && type == DUNGEON_ELEMENT_DOOR) {
                thing = F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon,
                    world->things, ev->mapIndex, x, y);
                if (thing == THING_NONE || thing == THING_ENDOFLIST ||
                    THING_GET_TYPE(thing) != THING_TYPE_DOOR ||
                    !world->things->doors ||
                    THING_GET_INDEX(thing) >= world->things->doorCount) return 0;
                doorVertical = world->things->doors[THING_GET_INDEX(thing)].vertical;
            }
            canMove = !teleporterBlocks && F0708_MOVEMENT_IsSquarePassableForCreature_Compat(
                world->dungeon, ev->mapIndex, x, y, info.attributes,
                doorVertical, 0) && !orch_square_has_group_or_party_compat(
                    world, ev->mapIndex, x, y);
        }
    }
    /* Native RANDOM4 is exactly one draw, including blocked/immobile.
     * This is not a whole-F0267 atomicity claim: real sensors/special
     * destinations can perform effects before a later bounded failure. */
    world->masterRng = rng;
    if (canMove) {
        int outcome = orch_apply_creature_tick_group_move_f0267_compat(
            world, ev, result, direction, 1, runtimeContext);
        if (outcome == ORCH_REACTION_MOVE_REJECTED) return 0;
        if (outcome == ORCH_REACTION_MOVE_SOURCE_RETURN) return 1;
        if (outcome == ORCH_REACTION_MOVE_LOCAL_RETRY) return 0;
    } else { x = ev->mapX; y = ev->mapY; }
    memset(&next, 0, sizeof(next));
    next.kind = TIMELINE_EVENT_CREATURE_REACTION;
    next.fireAtTick = world->gameTick + (uint32_t)delay;
    next.mapIndex = ev->mapIndex; next.mapX = x; next.mapY = y;
    next.aux0 = groupIndex; next.aux1 = group->creatureType;
    next.aux2 = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    /* BUG0_68 has uninitialized source C.Ticks. Retain the engine's
     * explicit zero convention; do not claim stack-byte parity. */
    next.aux3 = 0;
    next.aux4 = 0x100 | TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                (255 - info.movementTicks);
    return orch_schedule_group_wander_with_c14_indices_compat(world, &next);
}

/* One admitted F0267 can visit the bounded teleporter chain and append
 * bounded floor receipts plus one movement request. This is transaction-local
 * capture, independent of the smaller observation-emission capacity. */
enum { ORCH_SOURCE_SOUND_STAGE_CAPACITY =
    MOVEMENT_POST_MOVE_CHAIN_LIMIT + F0267_SENSOR_RECEIPT_CAPACITY + 1 };
struct OrchSourceSoundStage_Compat {
    struct GameWorld_Compat* world;
    int count;
    DM1SourceSoundRequest_Compat requests[ORCH_SOURCE_SOUND_STAGE_CAPACITY];
};
static int orch_source_sound_stage_capture_compat(void* user,
    struct GameWorld_Compat* world, const DM1SourceSoundRequest_Compat* request)
{
    struct OrchSourceSoundStage_Compat* stage = user;
    if (!stage || world != stage->world || !request ||
        request->gameTick != world->gameTick || stage->count >= ORCH_SOURCE_SOUND_STAGE_CAPACITY)
        return 0;
    stage->requests[stage->count++] = *request;
    return 1;
}

static int orch_f0209_offparty_pc34_compat(
    struct GameWorld_Compat* world, const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* runtimeContext)
{
    struct OrchOffpartyStage_Compat* stage = calloc(1, sizeof(*stage));
    int planned[1024], admitted = 0;
    struct OrchSourceSoundStage_Compat sounds;
    DM1SourceSoundRuntime_Compat soundRuntime;
    DM1RuntimeContext_Compat stageContext;
    const DM1RuntimeContext_Compat* stageRuntime = NULL;
    memset(&sounds, 0, sizeof(sounds));
    memset(&soundRuntime, 0, sizeof(soundRuntime));
    memset(&stageContext, 0, sizeof(stageContext));
    if (!stage) return 0;
    if (runtimeContext && runtimeContext->sourceSoundRuntime &&
        !runtimeContext->sourceSoundRuntime->request) {
        free(stage);
        return 0;
    }
    if (runtimeContext && runtimeContext->sourceSoundRuntime) {
        sounds.world = &stage->world;
        soundRuntime.user = &sounds;
        soundRuntime.request = orch_source_sound_stage_capture_compat;
        stageContext.sourceSoundRuntime = &soundRuntime;
        stageRuntime = &stageContext;
    }
    if (!orch_offparty_init_stage_compat(stage, world, result)) goto done;
    if (!orch_f0209_offparty_apply_pc34_compat(&stage->world, ev,
            result ? &stage->result : NULL, stageRuntime)) goto done;
    /* Plan against ORIGINAL entry C14 owners. Private F0276 may already
     * have inserted earlier timers and updated its own compact indices. */
    if (!orch_plan_group_timeline_c14_indices_compat(world,
            &stage->world.timeline, planned)) goto done;
    for (int i = 0; i < 1024; ++i) if (planned[i] >= 0) {
        stage->things.projectiles[i].eventIndex = (unsigned short)planned[i];
        unsigned char* raw = stage->things.rawThingData[THING_TYPE_PROJECTILE] + (size_t)i * 8u;
        raw[6] = (unsigned char)planned[i]; raw[7] = (unsigned char)(planned[i] >> 8);
    }
    /* Every remaining action is non-fallible; retain all caller-owned pool
     * pointers and original World ownership while publishing private bytes. */
    for (int i = 0; i < stage->poolCount; ++i)
        if (stage->pools[i].publish && stage->pools[i].bytes)
            memcpy(stage->pools[i].original, stage->pools[i].copy, stage->pools[i].bytes);
    stage->world.dungeon = world->dungeon;
    stage->world.things = world->things;
    stage->world.ownsDungeon = world->ownsDungeon;
    *world = stage->world;
    if (result) *result = stage->result;
    if (runtimeContext && runtimeContext->sourceSoundRuntime) {
        const DM1SourceSoundRuntime_Compat* owner = runtimeContext->sourceSoundRuntime;
        for (int i = 0; i < sounds.count; ++i)
            if (!owner->request || !owner->request(owner->user, world, &sounds.requests[i]))
                goto done;
    }
    admitted = 1;
done:
    orch_offparty_free_stage_compat(stage);
    return admitted;
}

static int orch_handle_creature_reaction_event_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* runtimeContext)
{
    int groupIndex;
    int activeIndex;
    unsigned short sourceThing = THING_NONE;
    struct DungeonGroup_Compat* group;
    struct CreatureAIState_Compat* ai;
    struct DM1GroupBehaviorContext_Compat ctx;
    struct DM1ActiveGroup_Compat activeGroup;
    struct DM1BehaviorResult_Compat behavior;
    struct DM1BehaviorReactionApplyPlan_Compat applyPlan;
    struct RngState_Compat rngBeforeBehavior;
    uint32_t f0179UpdateTime = 0;
    struct OrchF0179SoundList_Compat f0179Sounds;
    int reactionMoveHandled = 0;
    int cellsBeforeBehavior;
    int creatureCountBeforeBehavior;

    if (!world || !ev || !world->things || !world->things->groups) return 0;
    memset(&f0179Sounds, 0, sizeof(f0179Sounds));
    if (ev->mapIndex != world->partyMapIndex &&
        !orch_f0209_off_party_map_event_is_admitted_compat(ev->aux2)) {
        /* Source-order fence: do not consume RNG or inspect a C04 receipt
         * for an event ReDMCSB ignores before group lookup. */
        return 1;
    }
    /* GROUP.C MEDIA002/MEDIA240 timing belongs to the authenticated
     * dungeon edition, never a projectile profile or optional context.
     * Bound unknown DM1 identities fail closed; unbound/CSB retain the
     * pre-existing legacy path instead of raw-pool auto-enablement. */
    if (ev->mapIndex != world->partyMapIndex && world->dungeon &&
        world->dungeon->dm1OffPartyEditionPolicyBound) {
        if (!dm1_v1_offparty_policy_enabled(
                world->dungeon->dm1OffPartyEditionPolicyBound,
                world->dungeon->dm1OffPartyEditionPolicy)) return 0;
        return orch_f0209_offparty_pc34_compat(world, ev, result, runtimeContext);
    }
    groupIndex = ev->aux0;
    if (groupIndex < 0 || groupIndex >= world->things->groupCount) return 0;
    group = &world->things->groups[groupIndex];
    if (group->next == THING_NONE) return 1;
    cellsBeforeBehavior = group->cells;
    creatureCountBeforeBehavior = group->count;

    activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
    if (activeIndex < 0 ||
        !orch_f0209_authenticate_reaction_source_compat(
            world, ev, groupIndex, activeIndex, &sourceThing)) {
        /* A stale C29-C41 record is consumed without side effects.  F0209
         * may not synthesize ACTIVE_GROUP from a decoded C04 mirror. */
        return 1;
    }

    /* ReDMCSB GROUP.C F0208:3145-3157 is the only producer of the deferred
     * C33-C36 records.  Its EVENT.C.Ticks payload is retained in aux3 and
     * marked source-owned in aux4.  A decoded C04 plus ACTIVE_GROUP receipt
     * cannot authorize a host-made aspect handoff on its own. */
    if (ev->aux2 >= DM1_EVENT_UPDATE_ASPECT_CREATURE_0 &&
        ev->aux2 <= DM1_EVENT_UPDATE_ASPECT_CREATURE_3 &&
        (!(ev->aux4 & 0x100) || ev->aux3 < 0)) {
        return 1;
    }

    ai = &world->creatureAI[activeIndex];
    memset(&ctx, 0, sizeof(ctx));
    memset(&activeGroup, 0, sizeof(activeGroup));
    memset(&behavior, 0, sizeof(behavior));
    memset(&applyPlan, 0, sizeof(applyPlan));

    ctx.currentGroupMapX = ev->mapX;
    ctx.currentGroupMapY = ev->mapY;
    ctx.partyMapX = world->party.mapX;
    ctx.partyMapY = world->party.mapY;
    ctx.partyMapIndex = world->party.mapIndex;
    ctx.currentMapIndex = ev->mapIndex;
    ctx.partyChampionCount = world->party.championCount;
    ctx.creatureType = group->creatureType;
    ctx.groupBehavior = orch_ai_state_to_dm1_behavior_compat(ai->stateKind);
    ctx.creatureCount = group->count;
    if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(world, group->creatureType,
                                                 &ctx.creatureInfo)) {
        return 0;
    }
    ctx.creatureSize = ctx.creatureInfo.attributes & DM1_ATTR_SIZE_MASK;
    ctx.isArchenemy = (ctx.creatureInfo.attributes & DM1_ATTR_ARCHENEMY) != 0;
    /* GROUP.C F0209:1946-1949: after victory Lord Chaos events are
     * consumed without animation, RNG or continuation publication. */
    if (ctx.isArchenemy) {
        if (world->gameWon) return 1;
        /* GROUP.C F0209:1946-1952: ONLY the party-map archenemy
         * branch clears G0385/G0386, after GameWon's early return. */
        memset(world->pc34F0202FluxCages, 0, sizeof(world->pc34F0202FluxCages));
        world->pc34F0202FluxCageCount = 0;
    }
    ctx.freezeLifeTicks = world->freezeLifeTicks;
    /* GROUP.C F0209:1962-1968 (PC34) defers timed events before F0179
     * or visibility RNG. Preserve the original C.Ticks payload verbatim. */
    if (ctx.freezeLifeTicks > 0 && !ctx.isArchenemy) {
        struct TimelineEvent_Compat retry = *ev;
        retry.fireAtTick = world->gameTick + 4u;
        return orch_schedule_group_wander_with_c14_indices_compat(world, &retry);
    }
    ctx.movementTicks = ctx.creatureInfo.movementTicks;
    /* GROUP.C F0209:1997 runs only after the actual source C04 and
     * party-map GameWon/FreezeLife guards admitted this phase. Preserve
     * the EXACT floor Thing, including cell bits; never forge it from aux0. */
    world->pc34F0209CurrentGroupThing = sourceThing;
    world->pc34F0209CurrentGroupPhase = DM1_G0380_PHASE_PARTY_1997;
    ctx.currentGroupDistanceToParty =
        F0226_DM1_GROUP_GetDistanceBetweenSquares_Compat(
            ctx.currentGroupMapX, ctx.currentGroupMapY,
            ctx.partyMapX, ctx.partyMapY);
    if (!F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
            ctx.currentGroupMapX, ctx.currentGroupMapY,
            ctx.partyMapX, ctx.partyMapY, &world->masterRng,
            &ctx.currentGroupPrimaryDirToParty,
            &ctx.currentGroupSecondaryDirToParty)) {
        return 0;
    }
    activeGroup.groupThingIndex = groupIndex;
    activeGroup.cells = group->cells;
    activeGroup.directions = world->pc34ActiveGroupDirections[activeIndex];
    activeGroup.delayFleeingFromTarget = ai->fearCounter & 0xff;
    activeGroup.lastMoveTime = ai->lastSeenPartyTick;
    activeGroup.homeMapX = world->pc34ActiveGroupHomeMapX[activeIndex];
    activeGroup.homeMapY = world->pc34ActiveGroupHomeMapY[activeIndex];
    activeGroup.targetMapX = ai->lastSeenPartyMapX;
    activeGroup.targetMapY = ai->lastSeenPartyMapY;
    activeGroup.priorMapX = ai->groupMapX;
    activeGroup.priorMapY = ai->groupMapY;
    (void)F0209_DM1_GROUP_ReadHistory_Compat(world, groupIndex, &activeGroup);
    orch_read_group_aspects_compat(&activeGroup, ai);

    ctx.distanceToVisibleParty =
        F0890f_ORCH_GetActiveGroupVisibleDistance_Compat(
            world, &ctx, &activeGroup);
    /* GROUP.C:2145-2147 is the only F0201 call: hidden C37 WANDER.
     * Reaction, aspect, ATTACK, APPROACH and FLEE must not sample scent. */
    if (ev->aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
        ctx.groupBehavior == DM1_BEHAVIOR_WANDER && ctx.distanceToVisibleParty == 0) {
        struct DM1GroupSmellDirectionPlan_Compat smellPlan;

        memset(&smellPlan, 0, sizeof(smellPlan));
        if (F0890e_ORCH_BuildGroupSmellDirectionPlan_Compat(
                world, &ctx, &smellPlan) && smellPlan.valid &&
            (smellPlan.usedDirectPartyRoute || smellPlan.usedStoredScent)) {
            ctx.smelledPartyDirectionOrdinal = smellPlan.directionOrdinal;
            ctx.smelledPartySecondaryDirection = smellPlan.secondaryDirection;
        }
    }
    {
        static const int directionDeltaX[4] = { 0, 1, 0, -1 };
        static const int directionDeltaY[4] = { -1, 0, 1, 0 };
        int direction;

        /* GROUP.C F0209 calls F0202 before choosing a reaction move.  The
         * pure decision receives the same loaded-tile and occupancy facts
         * which its later F0267 application will consume. */
        for (direction = 0; direction < 4; ++direction) {
            int destX = ev->mapX + directionDeltaX[direction];
            int destY = ev->mapY + directionDeltaY[direction];

            if (!orch_build_group_movement_facts_compat(
                    world, ev->mapIndex, destX, destY,
                    &ctx.groupMovementFacts[direction])) {
                /* The pure F0202 owner retains `available == 0` and blocks
                 * this direction.  Do not pre-mark it: F0203 owns G0384's
                 * source-order tested-direction write. */
                continue;
            }
            (void)orch_build_group_movement_facts_compat(
                world, ev->mapIndex,
                destX + directionDeltaX[direction],
                destY + directionDeltaY[direction],
                &ctx.archenemySecondStepMovementFacts[direction]);
        }
    }
    ctx.ticksSinceLastMove = (int)world->gameTick - ai->lastSeenPartyTick;
    if (ctx.ticksSinceLastMove < 0) ctx.ticksSinceLastMove = 0;
    if (F0209_DM1_GROUP_ReadHistory_Compat(world, groupIndex, &activeGroup)) {
        ctx.ticksSinceLastMove = (int)((world->gameTick -
            (uint32_t)activeGroup.lastMoveTime) & 0xffu);
    }
    ctx.currentTickLow = (int)world->gameTick;
    ctx.eventType = ev->aux2;
    /* ReDMCSB 2021 DEFS.H:913 EVENT.C.Ticks is one unsigned byte. aux3 retains the full
     * raw C word for source ownership, including its opaque second byte;
     * only the low byte participates in GROUP.C F0209 time arithmetic. */
    ctx.eventTicks = (ev->aux4 & 0x100) ? (ev->aux3 & 0xff) : (int)ev->fireAtTick;

    cellsBeforeBehavior = activeGroup.cells;
    creatureCountBeforeBehavior = (int)group->count;

    if (ev->aux2 >= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
        ev->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        int creatureIndex = ev->aux2 - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
        int currentDirection;

        /* ReDMCSB GROUP.C F0209 lines 2414-2442: a non-side-attacking C38
         * creature that can see the party but is not facing it turns through
         * F0205 and retries C38 two ticks later.  It must not fall through
         * Firestaff's broader attack resolver before that source turn. */
        currentDirection =
            (activeGroup.directions >> (creatureIndex << 1)) & 0x03;
        if (ctx.groupBehavior != DM1_BEHAVIOR_FLEE &&
            creatureIndex <= (int)group->count &&
            !(activeGroup.aspect[creatureIndex] & 0x80) &&
            ctx.distanceToVisibleParty > 0 &&
            !(ctx.creatureInfo.attributes & DM1_ATTR_SIDE_ATTACK) &&
            currentDirection != ctx.currentGroupPrimaryDirToParty) {
            struct TimelineEvent_Compat retry = *ev;
            if (!orch_apply_f0205_active_creature_direction_compat(
                    world, ai, group, &activeGroup,
                    ctx.currentGroupPrimaryDirToParty, creatureIndex,
                    ctx.creatureSize)) {
                return 0;
            }
            /* Keep the loaded ACTIVE_GROUP receipt authoritative across the
             * immediate C38-C41 retry boundary. */
            if (activeIndex < world->pc34ActiveGroupSourceCount) {
                world->pc34ActiveGroupDirections[activeIndex] =
                    (unsigned char)activeGroup.directions;
            }
            ai->lastSeenPartyMapX = world->party.mapX;
            ai->lastSeenPartyMapY = world->party.mapY;
            retry.fireAtTick = world->gameTick + 2u;
            (void)orch_schedule_group_wander_with_c14_indices_compat(world, &retry);
            return 1;
        }
    }

    if (ev->aux2 >= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
        ev->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        int creatureIndex = ev->aux2 - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
        int inAttackLine = ctx.currentGroupDistanceToParty > 0 &&
            ctx.currentGroupDistanceToParty <= DM1_ATTACK_RANGE(ctx.creatureInfo.ranges) &&
            (ctx.currentGroupMapX == ctx.partyMapX || ctx.currentGroupMapY == ctx.partyMapY);
        if (ctx.groupBehavior != DM1_BEHAVIOR_FLEE &&
            inAttackLine && !(activeGroup.aspect[creatureIndex] & 0x80) &&
            orch_apply_f0205_creature_turn_retry_compat(
                world, ev, ai, group, &activeGroup, activeIndex, creatureIndex,
                ctx.currentGroupPrimaryDirToParty, ctx.creatureSize)) {
            return 1;
        }
    }

    /* ReDMCSB: PROJEXPL.C F0231 calls GROUP.C F0209 with
     * CM1_EVENT_CREATE_REACTION_EVENT_31_PARTY_IS_ADJACENT unless the
     * whole group died.  The scheduler has already converted CM1 into the
     * concrete C31 reaction event; this dispatch applies F0209's C31 branch
     * to the active-group analogue. */
    /* F0810 owns source RNG decisions, but an unpublishable attack-entry
     * fanout must leave the input event retryable as if its decision had not
     * started. */
    rngBeforeBehavior = world->masterRng;
    {
        struct OrchF0202FluxObserver_Compat state={world,0};
        DM1GroupMovementObserver_Compat observer={&state,orch_f0202_party_flux_hit_compat};
        uint8_t priorFlags[4];uint16_t priorCount=world->pc34F0202FluxCageCount;
        int sourcePolicy=world->dungeon && dm1_v1_offparty_policy_enabled(
            world->dungeon->dm1OffPartyEditionPolicyBound,world->dungeon->dm1OffPartyEditionPolicy);
        memcpy(priorFlags,world->pc34F0202FluxCages,4);
        int resolved=F0810_DM1_GROUP_DispatchBehaviorWithMovementObserver_Compat(
            &ctx,&activeGroup,&world->masterRng,&behavior,sourcePolicy?&observer:NULL);
        if(state.failed) {
            memcpy(world->pc34F0202FluxCages,priorFlags,4);
            world->pc34F0202FluxCageCount=priorCount;
            world->masterRng=rngBeforeBehavior;
            return 0;
        }
        if(!resolved)return 0;
    }
    if (behavior.deferFleeContinuation) {
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        int sourceMustReturn = 0;
        int direction = behavior.setDirectionOnly ? behavior.newDirectionForGroup : -1;
        /* GROUP.C:2337-2340 performs cleanup before the shared FLEE tail. */
        if (behavior.stopAttacking) {
            if (!F0182_DM1_GROUP_StopAttacking_Compat(
                    world, &activeGroup, ev->mapIndex, ev->mapX, ev->mapY)) return 0;
            orch_write_group_aspects_compat(ai, &activeGroup);
        }
        /* Source ACTIVE_GROUP mutations precede F0267's map/slot handoff. */
        ai->fearCounter = activeGroup.delayFleeingFromTarget & 0xff;
        ai->lastSeenPartyMapX = activeGroup.targetMapX;
        ai->lastSeenPartyMapY = activeGroup.targetMapY;
        if (behavior.actionKind == DM1_ACTION_FLEE_MOVE) {
            if (!orch_apply_f0209_reaction_move_f0267_compat(
                    world, ev, groupIndex, &behavior, result, &reactionMoveHandled,
                    &sourceMustReturn, runtimeContext)) return 0;
            activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
            if (sourceMustReturn || activeIndex < 0 ||
                world->things->groups[groupIndex].next == THING_NONE) return 1;
            group = &world->things->groups[groupIndex];
            ai = &world->creatureAI[activeIndex];
            if (!reactionMoveHandled) {
                behavior.actionKind = DM1_ACTION_NONE;
            } else {
                behavior.moveDestMapX = ai->groupMapX;
                behavior.moveDestMapY = ai->groupMapY;
            }
            activeGroup.cells = group->cells;
            activeGroup.directions = world->pc34ActiveGroupDirections[activeIndex];
            /* Retain post-F0266 compaction aspects unless F0182 cleared them. */
            orch_read_group_aspects_compat(&activeGroup, ai);
            if (behavior.stopAttacking)
                for (int i = 0; i < 4; ++i) activeGroup.aspect[i] &= ~0x80;
            direction = reactionMoveHandled ? behavior.moveDirection : -1;
        }
        if (direction >= 0 && !orch_apply_f0206_active_group_directions_compat(
                world, ai, group, &activeGroup, activeIndex, direction,
                ctx.creatureSize)) return 0;
        /* GROUP.C:2449-2467: physical move/history and F0206 precede
         * deadline RNG, F0179 and F0208. A behavior event's incoming C.Ticks
         * belongs to the aspect deadline, not its new behavior deadline. */
        behavior.nextEventDelayTicks = (int)F0732_COMBAT_RngRandom_Compat(
            &world->masterRng, 4) + behavior.continuationMovementTicks - 1;
        if (behavior.nextEventDelayTicks < 1) behavior.nextEventDelayTicks = 1;
        if (!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                &activeGroup, group, &ctx.creatureInfo, -1, 0,
                world->gameTick, &world->masterRng, &aspect) || !aspect.valid) return 0;
        orch_record_f0179_sounds_compat(&f0179Sounds, &aspect);
        f0179UpdateTime = aspect.next_update_time + (uint32_t)ctx.eventTicks;
        goto apply_behavior;
    }
    if (behavior.deferDangerMoveContinuation) {
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        int sourceMustReturn = 0;
        int movementTicks = ctx.movementTicks == 255 ? 100 : ctx.movementTicks;
        int delay;
        /* GROUP.C F0209:2173-2185 completes F0267 and history before
         * F0206:2217-2222. A projectile death must end this source event
         * before any turn, cleanup or continuation RNG is consumed. */
        if (ev->aux2 != DM1_EVENT_REACTION_DANGER_ON_SQUARE ||
            !orch_apply_f0209_reaction_move_f0267_compat(
                world, ev, groupIndex, &behavior, result, &reactionMoveHandled,
                &sourceMustReturn, runtimeContext)) return 0;
        activeIndex = orch_find_active_group_state_index_compat(world, groupIndex);
        if (sourceMustReturn || activeIndex < 0 ||
            world->things->groups[groupIndex].next == THING_NONE) return 1;
        group = &world->things->groups[groupIndex];
        ai = &world->creatureAI[activeIndex];
        if (ai->groupMapIndex != ev->mapIndex ||
            ai->groupMapX != behavior.moveDestMapX ||
            ai->groupMapY != behavior.moveDestMapY) return 0;
        /* F0266/F0190 may have compacted survivors before the move. */
        activeGroup.cells = group->cells;
        activeGroup.directions = world->pc34ActiveGroupDirections[activeIndex];
        orch_read_group_aspects_compat(&activeGroup, ai);
        if (!orch_apply_f0206_active_group_directions_compat(
                world, ai, group, &activeGroup, activeIndex,
                behavior.moveDirection, ctx.creatureSize) ||
            !F0182_DM1_GROUP_StopAttacking_Compat(
                world, &activeGroup, ev->mapIndex, ev->mapX, ev->mapY)) return 0;
        /* GROUP.C:2233,2449-2467: F0182 owns old-square C29-C41 cleanup;
         * then draw the movement deadline, resolve whole-group F0179 and
         * add incoming native C.Ticks to behavior, never to aspect. */
        delay = (int)F0732_COMBAT_RngRandom_Compat(&world->masterRng, 4) +
                movementTicks - 1;
        if (delay < 1) delay = 1;
        behavior.nextEventDelayTicks = delay + ctx.eventTicks;
        if (!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                &activeGroup, group, &ctx.creatureInfo, -1, 0,
                world->gameTick, &world->masterRng, &aspect) || !aspect.valid)
            return 0;
        orch_record_f0179_sounds_compat(&f0179Sounds, &aspect);
        f0179UpdateTime = aspect.next_update_time;
        goto apply_behavior;
    }
    if (ev->aux2 >= DM1_EVENT_REACTION_PARTY_IS_ADJACENT &&
        ev->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
        behavior.newBehavior == DM1_BEHAVIOR_ATTACK &&
        ctx.groupBehavior != DM1_BEHAVIOR_ATTACK) {
        if (orch_f0209_begin_attack_compat(
                world, ev, group, ai, activeIndex, &ctx, &activeGroup,
                result)) {
            return 1;
        }
        /* F0209's descending C38-C41 fanout is staged against a private
         * queue/RNG/group copy.  A capacity failure therefore has published
         * none of that fanout, but the outer dispatcher has already popped
         * this source event.  Put the exact input record back on the now-free
         * queue slot instead of silently losing the attack transition. */
        {
            struct TimelineEvent_Compat retry = *ev;
            /* The current timeline pass continues dispatching due records.
             * A same-tick reinsertion would re-admit LoS repeatedly against
             * the same full queue.  Retry on the next source game tick. */
            retry.fireAtTick = world->gameTick + 1u;
            world->masterRng = rngBeforeBehavior;
            return orch_schedule_group_wander_with_c14_indices_compat(world, &retry);
        }
    }

    /* GROUP.C F0209:2051-2088,2452-2463: visibility transitions precede
     * animation. Attack entry owns a separate per-creature fanout; this
     * continuation handles existing attack and nonattack aspect updates. */
    if (ev->aux2 >= DM1_EVENT_UPDATE_ASPECT_GROUP &&
        ev->aux2 <= DM1_EVENT_UPDATE_ASPECT_CREATURE_3 &&
        !(behavior.newBehavior == DM1_BEHAVIOR_ATTACK &&
          ctx.groupBehavior != DM1_BEHAVIOR_ATTACK)) {
        int attacking = behavior.newBehavior == DM1_BEHAVIOR_ATTACK;
        int approachEntry = behavior.newBehavior == DM1_BEHAVIOR_APPROACH &&
            ctx.groupBehavior != DM1_BEHAVIOR_APPROACH;
        int dx = abs(ctx.currentGroupMapX - ctx.partyMapX);
        int dy = abs(ctx.currentGroupMapY - ctx.partyMapY);
        if (!attacking && !approachEntry && (dx > 3 || dy > 3)) {
            f0179UpdateTime = world->gameTick +
                DM1_NON_ATTACK_ASPECT_TICKS(ctx.creatureInfo.animationTicks);
        } else {
            DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspectReceipt;
            /* T0209135 updates the whole nonattacking group, including
             * C33-C36. Never reproduce the original C32 Aspect[-1] read. */
            int creatureIndex = attacking && ev->aux2 != DM1_EVENT_UPDATE_ASPECT_GROUP
                ? ev->aux2 - DM1_EVENT_UPDATE_ASPECT_CREATURE_0 : -1;
            if (!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                    &activeGroup, group, &ctx.creatureInfo, creatureIndex,
                    attacking && creatureIndex >= 0 &&
                        (activeGroup.aspect[creatureIndex] & 0x80),
                    world->gameTick, &world->masterRng, &aspectReceipt) ||
                !aspectReceipt.valid) return 0;
            orch_record_f0179_sounds_compat(&f0179Sounds, &aspectReceipt);
            f0179UpdateTime = aspectReceipt.next_update_time;
        }
    }

    /* GROUP.C F0209 calls F0182 whenever this source decision abandons an
     * attack.  The decision already carries that source fact; consume it
     * before any replacement C37/C38 event is scheduled. */
    if (behavior.stopAttacking &&
        !F0182_DM1_GROUP_StopAttacking_Compat(
            world, &activeGroup, ev->mapIndex, ev->mapX, ev->mapY)) {
        return 0;
    }

    /* ReDMCSB GROUP.C F0209 enters F0206 at T0209073 for a movement or
     * reaction turn, and calls F0205 once per creature at T0209044 before
     * scheduling C38-C41 attacks.  Keep that packed ACTIVE_GROUP state in
     * M10 rather than collapsing it to GROUP.Direction after each event. */
    if (behavior.actionKind == DM1_ACTION_MOVE ||
        behavior.actionKind == DM1_ACTION_FLEE_MOVE ||
        ev->aux2 == DM1_EVENT_UPDATE_BEHAVIOR_GROUP ||
        (ev->aux2 == DM1_EVENT_REACTION_HIT_BY_PROJECTILE &&
         behavior.actionKind == DM1_ACTION_SET_DIRECTION)) {
        int direction = -1;
        if (behavior.actionKind == DM1_ACTION_MOVE ||
            behavior.actionKind == DM1_ACTION_FLEE_MOVE) {
            direction = behavior.moveDirection;
        } else if (behavior.actionKind == DM1_ACTION_ATTACK ||
                   behavior.actionKind == DM1_ACTION_SET_DIRECTION ||
                   behavior.setDirectionOnly) {
            direction = behavior.newDirectionForGroup;
        }
        if (direction >= 0 &&
            !orch_apply_f0206_active_group_directions_compat(
                world, ai, group, &activeGroup, activeIndex, direction,
                ctx.creatureSize)) {
            return 0;
        }
    }

    {
        int sourceMustReturn = 0;

        if (!orch_apply_f0209_reaction_move_f0267_compat(
                world, ev, groupIndex, &behavior, result, &reactionMoveHandled,
                &sourceMustReturn, runtimeContext)) {
            return 0;
        }
        if (sourceMustReturn) return 1;
        if (reactionMoveHandled) {
            activeIndex = orch_find_active_group_state_index_compat(
                world, groupIndex);
            if (activeIndex < 0) return 1;
            group = &world->things->groups[groupIndex];
        }
    }

    /* ReDMCSB GROUP.C F0209 lines 2402-2408 calls F0218 against the old
     * packed cells before it writes a quarter-square creature's new cell.
     * A projectile can kill or compact the group in that interval.  Do not
     * let the later cell write resurrect the old slot layout. */
    if (behavior.actionKind == DM1_ACTION_ADJUST_CELL &&
        behavior.meleeCellAdjustment) {
        int killedAllByPendingProjectile = 0;
        int cellsChangedByPendingProjectile = 0;
        unsigned char ordinalInCell[4];

        if (behavior.adjustedCreatureCell >= 0) {
            group->cells = (unsigned char)(cellsBeforeBehavior & 0xff);
            if (runtimeContext && runtimeContext->projectileSourceProfileBound &&
                world->things->loaded && world->things->rawThingData[THING_TYPE_PROJECTILE])
                orch_build_source_group_projectile_impact_cells_compat(group, ordinalInCell);
            else
                orch_build_group_projectile_impact_cells_compat(group, ordinalInCell);
            if (!orch_process_group_projectile_impacts_on_square_compat(
                    world, group, ev->mapIndex, ev->mapX, ev->mapY,
                    ordinalInCell, ev->mapX, ev->mapY, 0,
                    &killedAllByPendingProjectile, result, runtimeContext)) {
                return 0;
            }
            cellsChangedByPendingProjectile =
                ((int)group->count != creatureCountBeforeBehavior);
            if (killedAllByPendingProjectile) {
                /* F0218 has already completed F0190's whole aftermath;
                 * never restore the deferred C38 cell state after a kill. */
                return 1;
            }
        }

        if (!cellsChangedByPendingProjectile) {
            group->cells = (unsigned char)(behavior.updatedGroupCells & 0xff);
        } else {
            /* F0190 shifted the surviving slot before this C38 dispatch
             * reaches F0208.  Do not copy the pre-impact ACTIVE_GROUP back
             * over that source mutation at the common apply-plan tail. */
            activeGroup.directions = ai->groupDirection;
            orch_read_group_aspects_compat(&activeGroup, ai);
        }
        activeGroup.cells = group->cells;
        ai->groupCells = group->cells;
        orch_write_raw_group_compat(world->things, groupIndex);
    }

    if (!orch_apply_f0207_creature_attack_compat(
            world, ev, group, &ctx, &activeGroup, &behavior, result, runtimeContext)) {
        return 0;
    }

    if (ev->aux2 >= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
        ev->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspectReceipt;
        int creatureIndex = ev->aux2 - DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;

        /* GROUP.C:2344 clears the attack latch when C38 is the continuing
         * attack event; line 2415 instead passes F0207's result on a fresh
         * attack. F0810's action distinguishes those two paths. Always
         * setting the latch here strands a living group in its first attack
         * animation and suppresses every later attack. */
        if (!F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                &activeGroup, group, &ctx.creatureInfo, creatureIndex,
                behavior.actionKind == DM1_ACTION_ATTACK,
                world->gameTick, &world->masterRng, &aspectReceipt) ||
            !aspectReceipt.valid) {
            return 0;
        }
        orch_record_f0179_sounds_compat(&f0179Sounds, &aspectReceipt);
        f0179UpdateTime = aspectReceipt.next_update_time;
    }

apply_behavior:
    if (!F0810b_DM1_GROUP_PlanReactionApply_Compat(
            &behavior, &activeGroup, groupIndex, group->creatureType,
            world->creatureAI[activeIndex].groupMapIndex,
            world->creatureAI[activeIndex].groupMapX,
            world->creatureAI[activeIndex].groupMapY, group->cells,
            AI_STATE_WANDER, AI_STATE_ATTACK, AI_STATE_APPROACH,
            AI_STATE_FLEE, world->gameTick, &applyPlan) ||
        !applyPlan.valid) {
        return 0;
    }

    ai->fearCounter = activeGroup.delayFleeingFromTarget & 0xff;
    ai->stateKind = applyPlan.newAiStateKind;
    ai->groupMapIndex = applyPlan.groupMapIndex;
    ai->groupMapX = applyPlan.groupMapX;
    ai->groupMapY = applyPlan.groupMapY;
    ai->groupCells = applyPlan.groupCells;
    ai->lastSeenPartyMapX = applyPlan.lastSeenPartyMapX;
    ai->lastSeenPartyMapY = applyPlan.lastSeenPartyMapY;
    ai->lastSeenPartyTick = applyPlan.lastSeenPartyTick;
    orch_write_group_aspects_compat(ai, &activeGroup);
    group->behavior = (unsigned char)applyPlan.groupBehavior;
    /* GROUP.C assigns the native C04 Behavior even without a physical move. */
    orch_write_raw_group_compat(world->things, groupIndex);

    if (behavior.actionKind == DM1_ACTION_MOVE ||
        behavior.actionKind == DM1_ACTION_FLEE_MOVE) {
        if (reactionMoveHandled) {
            /* C29-C36/C38-C41 already used F0267 above; their source-shaped
             * reaction plan remains responsible for the next event. */
            goto schedule_next;
        }
        /* ReDMCSB GROUP.C F0209 lines 2173-2185: the F0200/F0199 visibility
         * decision supplies this direction, then F0267 commits the move or
         * retains the source square for the next C37 retry. */
        if (behavior.moveDirection < 0 || behavior.moveDirection > 3) {
            return 0;
        }
        /* The F0206 write above owns the persistent packed directions; raw
         * GROUP.Direction is only its low two-bit F0184-compatible view. */
        group->direction = (unsigned char)(ai->groupDirection & 0x03);
        {
            int outcome = orch_apply_creature_tick_group_move_f0267_compat(
                world, ev, result, behavior.moveDirection, 0, runtimeContext);
            if (outcome == ORCH_REACTION_MOVE_LOCAL) {
                orch_emit_f0179_sounds_compat(world, ev, result,
                                               &f0179Sounds);
            }
            return outcome != ORCH_REACTION_MOVE_REJECTED;
        }
    }

schedule_next:
    if (applyPlan.shouldScheduleNextEvent) {
        if (!orch_f0209_insert_next_event_f0238_compat(
                world, &applyPlan, &activeGroup, ai, group, f0179UpdateTime)) {
            return 0;
        }
    }
    orch_emit_f0179_sounds_compat(world, ev, result, &f0179Sounds);
    return 1;
}

static int orch_handle_group_generator_trigger_runtime_compat(
    struct GameWorld_Compat* world,
    const struct TimelineEvent_Compat* ev,
    struct TickResult_Compat* result)
{
    int sensorIndex = -1;
    const struct DungeonSensor_Compat* sensor;
    struct GeneratorContext_Compat ctx;
    struct GeneratorResult_Compat generator;

    if (!world || !ev || !result || !world->dungeon || !world->things) return 0;
    if (ev->aux4 > 0) {
        sensorIndex = ev->aux4 - 1;
        if (sensorIndex < 0 || sensorIndex >= world->things->sensorCount ||
            !world->things->sensors ||
            world->things->sensors[sensorIndex].sensorType !=
                RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR) {
            return 0;
        }
    } else if (!orch_find_generator_sensor_on_square_compat(
                   world->dungeon, world->things, ev->mapIndex, ev->mapX,
                   ev->mapY, &sensorIndex)) {
        return 0;
    }
    if (sensorIndex < 0 || sensorIndex >= world->things->sensorCount) return 0;
    if (!orch_f0245_sensor_source_bound_compat(world->things, sensorIndex)) {
        return 0;
    }

    sensor = &world->things->sensors[sensorIndex];
    memset(&ctx, 0, sizeof(ctx));
    ctx.sensorIndex = sensorIndex;
    ctx.mapIndex = ev->mapIndex;
    ctx.mapX = ev->mapX;
    ctx.mapY = ev->mapY;
    ctx.creatureType = (int)sensor->sensorData;
    ctx.creatureCountRaw = (int)sensor->value;
    ctx.randomizeCount = (sensor->value & 0x08u) ? 1 : 0;
    ctx.healthMultiplier = (int)(sensor->localMultiple & 0x000Fu);
    ctx.ticksRaw = (int)((sensor->localMultiple >> 4) & 0x00FFu);
    ctx.onceOnly = sensor->onceOnly ? 1 : 0;
    ctx.audible = sensor->audible ? 1 : 0;
    ctx.mapDifficulty = (world->dungeon->maps && ev->mapIndex >= 0 &&
                         ev->mapIndex < (int)world->dungeon->header.mapCount)
        ? (int)world->dungeon->maps[ev->mapIndex].difficulty
        : 1;
    ctx.isOnPartyMap = (ev->mapIndex == world->partyMapIndex) ? 1 : 0;
    ctx.currentActiveGroupCount = world->creatureAICount;
    ctx.maxActiveGroupCount = 60;

    if (!F0860_RUNTIME_HandleGroupGenerator_Compat(
            &ctx, &world->masterRng, world->gameTick, &generator)) {
        return 0;
    }

    if (generator.sensorDisabled) {
        world->things->sensors[sensorIndex].sensorType = RUNTIME_SENSOR_TYPE_DISABLED;
        /* F0245/F0185 persist a once-only C03 state in the source table;
         * leaving only the decoded mirror disabled resurrects it on save/load. */
        orch_f0245_write_raw_sensor_type_compat(
            world->things, sensorIndex, RUNTIME_SENSOR_TYPE_DISABLED);
    }
    if (generator.reEnableScheduled) {
        (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &generator.reEnableEvent);
    }

    {
        int placed = orch_materialize_generated_group_compat(
            world, ev, &generator, result, 0);
        if (placed) {
            /* ReDMCSB GROUP.C:543-547/F0185: successful placement requests
             * M560_SOUND_BUZZ independently of the sensor's Audible flag. */
            emit(result, EMIT_SOUND_REQUEST, DM1_SND_BUZZ,
                 ev->mapX, ev->mapY, ev->mapIndex);
        }
    }
    if (generator.soundRequested) {
        /* ReDMCSB TIMELINE.C:975-977/F0245: sensor Audible requests a
         * second prioritized M560_SOUND_BUZZ after generation. */
        emit(result, EMIT_SOUND_REQUEST, DM1_SND_BUZZ, ev->mapX, ev->mapY, ev->mapIndex);
    }
    return 1;
}

static int orch_find_material_group_on_square_compat(
    const struct DungeonDatState_Compat* dungeon,
    const struct DungeonThings_Compat* things,
    int mapIndex,
    int mapX,
    int mapY,
    int* outGroupIndex,
    int* outCreatureHeight)
{
    int sftIndex;
    unsigned short thing;
    int safety = 0;
    if (outGroupIndex) *outGroupIndex = -1;
    if (outCreatureHeight) *outCreatureHeight = 0;
    if (!dungeon || !things || !things->loaded || !things->squareFirstThings) return 0;
    sftIndex = orch_square_first_thing_list_index_compat(dungeon, mapIndex, mapX, mapY);
    if (sftIndex < 0 || sftIndex >= things->squareFirstThingCount) return 0;
    thing = things->squareFirstThings[sftIndex];
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
        int type = THING_GET_TYPE(thing);
        int index = THING_GET_INDEX(thing);
        if (type == THING_TYPE_GROUP && index >= 0 && index < things->groupCount) {
            const struct DungeonGroup_Compat* group = &things->groups[index];
            int creatureType = group->creatureType;
            unsigned short attributes = 0;
            if (creatureType >= 0 && creatureType < 27) {
                attributes = s_dm1_i34_creature_attributes[creatureType];
            }
            if ((attributes & CREATURE_ATTR_MASK_NON_MATERIAL) == 0) {
                if (outGroupIndex) *outGroupIndex = index;
                if (outCreatureHeight) *outCreatureHeight = (int)((attributes >> 7) & 0x0003u);
                return 1;
            }
        }
        thing = orch_next_thing_compat(things, thing);
    }
    return 0;
}

/* ReDMCSB COMMAND.C:2095-2110 movement gate.
 * G0311_i_ProjectileDisabledMovementTicks suppresses only the
 * cardinal movement whose absolute direction matches
 * G0312_i_LastProjectileDisabledMovementDirection. */
static int movement_action_absolute_direction(int partyDirection, int moveAction)
{
    switch (moveAction) {
    case MOVE_FORWARD:  return partyDirection & 3;
    case MOVE_RIGHT:    return (partyDirection + 1) & 3;
    case MOVE_BACKWARD: return (partyDirection + 2) & 3;
    case MOVE_LEFT:     return (partyDirection + 3) & 3;
    default:            return -1;
    }
}

static int movement_command_disabled_redmcsb_compat(
    const struct GameWorld_Compat* world,
    int moveAction)
{
    int absoluteDirection;
    if (!world) return 1;
    if (world->disabledMovementTicks > 0) return 1;
    if (world->projectileDisabledMovementTicks > 0) {
        absoluteDirection = movement_action_absolute_direction(world->party.direction, moveAction);
        if (absoluteDirection >= 0 &&
            (world->lastProjectileDisabledMovementDirection & 3) == absoluteDirection)
            return 1;
    }
    return 0;
}

static int orch_resolve_cmd_melee_runtime_compat(
    struct GameWorld_Compat* world, int nativeMeleePc34, int championIndex,
    const DM1_WeaponInfo* weapon, int hasWeapon,
    struct CombatantChampionSnapshot_Compat* attacker,
    const struct WeaponProfile_Compat* profile,
    const struct CombatantCreatureSnapshot_Compat* defender,
    const DM1_MeleeF0231ResolveRuntimeInputPc34* in,
    DM1_MeleeF0231ResolveRuntimePlanPc34* out)
{
    DM1_MeleeNativeSourceInputPc34 source;
    struct DungeonViewLight_Compat light;
    const struct ChampionState_Compat* champion;
    if (!nativeMeleePc34) return dm1_v1_melee_resolve_runtime_f0231_pc34(
        attacker, profile, defender, &world->masterRng, in, out);
    if (!world->things || !world->things->loaded || !world->dungeon ||
        !F0890b_ORCH_ComputeDungeonViewLight_Compat(world, &light)) return 0;
    champion = &world->party.champions[championIndex];
    memset(&source, 0, sizeof(source));
    source.currentDexterity = champion->attributes[CHAMPION_ATTR_DEXTERITY];
    source.load = champion->load;
    source.maximumLoad = F0309_CHAMPION_GetMaximumLoadForSource_Compat(
        champion, dm1_v1_dungeon_get_object_icon_index_pc34(world->things,
            champion->inventory[CHAMPION_SLOT_FEET], world->party.direction),
        world->pc34F0306FirstOperandFirst);
    source.resting = world->partyIsResting || world->lifecycle.rest.isResting;
    source.paletteIndex = light.paletteIndex;
    source.firstOperandFirst = world->pc34F0306FirstOperandFirst;
    source.strength.championStrength = champion->attributes[CHAMPION_ATTR_STRENGTH];
    source.strength.currentStamina = champion->stamina.current;
    source.strength.maximumStamina = champion->stamina.maximum;
    source.strength.maximumLoad = source.maximumLoad;
    source.strength.hasActionHandWeapon = hasWeapon;
    if (!dm1_v1_dungeon_get_object_weight_f0140_pc34(world->things,
            champion->inventory[CHAMPION_SLOT_ACTION_HAND],
            &source.strength.objectWeight)) return 0;
    /* Source F0033 icon is not the raw WEAPON.Type. */
    attacker->actionHandIcon = dm1_v1_dungeon_get_object_icon_index_pc34(
        world->things, champion->inventory[CHAMPION_SLOT_ACTION_HAND], world->party.direction);
    source.strength.weaponStrength = weapon->strength;
    source.strength.weaponSkillBonus = F0888_ORCH_GetChampionF0312SkillBonus_Compat(
        world, championIndex, weapon->weaponClass);
    /* CHAMPION.C F0312:1301 uses native bit1 (0x0002), not the legacy
     * CombatSnapshot action-hand label (0x0008). F0309 independently owns
     * the any-wound penalty and native legs bit0x0010. */
    source.strength.actionHandWounded = (champion->wounds & 0x0002u) != 0;
    return dm1_v1_melee_resolve_runtime_f0231_for_source_pc34(
        attacker, profile, defender, &world->masterRng, in, &source, out);
}

static int orch_apply_player_input_internal(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    struct TickResult_Compat* result, int nativeMeleePc34)
{
    if (result) memset(&result->closedDoorMelee, 0, sizeof(result->closedDoorMelee));
    if (!world || !input) return 0;
    if (input->command == CMD_NONE) return 0;

    switch (input->command) {
    case CMD_MOVE_NORTH:
    case CMD_MOVE_EAST:
    case CMD_MOVE_SOUTH:
    case CMD_MOVE_WEST:
    case CMD_TURN_LEFT:
    case CMD_TURN_RIGHT: {
        DM1_V1_MovementOrchestratorRoutePlanPc34Compat routePlan;
        int mv;
        memset(&routePlan, 0, sizeof(routePlan));
        if (!DM1_V1_Movement_OrchestratorRoutePlanPc34Compat(
                input->command, world->party.direction,
                world->disabledMovementTicks,
                world->projectileDisabledMovementTicks,
                world->lastProjectileDisabledMovementDirection,
                &routePlan) ||
            !routePlan.valid) {
            return 0;
        }
        if (routePlan.movementDisabledGate) return 0;
        mv = routePlan.moveAction;
        if (!world->dungeon) {
            /* no dungeon: succeed deterministically (unit-test path) */
            if (routePlan.dispatchedTurn) {
                (void)F0284_CHAMPION_SetPartyDirection_Compat(&world->party,
                    F0700_MOVEMENT_TurnDirection_Compat(world->party.direction, mv == MOVE_TURN_RIGHT));
            }
            return 1;
        } else {
            struct MovementResult_Compat mr;
            memset(&mr, 0, sizeof(mr));
            if (F0708_MOVEMENT_IsPartyStepBlockedByGroup_Compat(
                    world->dungeon, world->things, &world->party, mv)) {
                /* ReDMCSB source-lock: CLIKMENU.C:291-318 checks
                 * F0175_GROUP_GetThing after wall/door/fake-wall legality
                 * and before F0267_MOVE_GetMoveResult_CPSCE.  A group
                 * collision discards queued input and returns without moving
                 * or setting G0310_i_DisabledMovementTicks.  This tick
                 * orchestrator has one command at a time, so the equivalent
                 * observable is: reject the command, leave party/cooldowns
                 * unchanged, and emit nothing. */
                return 0;
            }
            F0702_MOVEMENT_TryMove_Compat(world->dungeon, &world->party, mv, &mr);
            if (mr.resultCode == MOVE_TURN_ONLY) {
                /* ReDMCSB source-lock: COMMAND.C:2150-2152 routes
                 * C001/C002 turn commands to F0365_COMMAND_ProcessTypes1To2_TurnParty;
                 * CLIKMENU.C:171-173 processes walk-off/walk-on sensors around
                 * F0284_CHAMPION_SetPartyDirection(M021_NORMALIZE(...)).
                 * A turn therefore mutates G0308_i_PartyDirection without
                 * requiring map-coordinate movement. */
                (void)F0284_CHAMPION_SetPartyDirection_Compat(&world->party, mr.newDirection);
                emit(result, EMIT_PARTY_MOVED,
                     world->party.mapX, world->party.mapY,
                     world->party.direction, world->party.mapIndex);
                return 1;
            }
            if (mr.resultCode == MOVE_OK) {
                struct PartyState_Compat movedParty = world->party;
                struct PostMoveResolution_Compat postMove;
                int oldMapX = world->party.mapX;
                int oldMapY = world->party.mapY;
                int oldMapIndex = world->party.mapIndex;
                int i;

                memset(&postMove, 0, sizeof(postMove));
                movedParty.mapX = mr.newMapX;
                movedParty.mapY = mr.newMapY;
                movedParty.direction = mr.newDirection;
                movedParty.mapIndex = mr.newMapIndex;
                (void)F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
                    world->dungeon,
                    world->things,
                    &movedParty,
                    world->gameTick,
                    &postMove);

                world->party.mapX = postMove.finalMapX;
                world->party.mapY = postMove.finalMapY;
                (void)F0284_CHAMPION_SetPartyDirection_Compat(&world->party, postMove.finalDirection);
                world->party.mapIndex = postMove.finalMapIndex;
                for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
                    if (postMove.championFallDamage[i] > 0 &&
                        world->party.champions[i].present &&
                        world->party.champions[i].hp.current > 0) {
                        int hp = (int)world->party.champions[i].hp.current - postMove.championFallDamage[i];
                        world->party.champions[i].hp.current = (int16_t)((hp > 0) ? hp : 0);
                    }
                }
                if (postMove.pitCount > 0) {
                    emit(result, EMIT_PARTY_FELL,
                         world->party.mapIndex, world->party.mapX,
                         world->party.mapY, postMove.pitCount);
                }
                if (postMove.teleporterCount > 0) {
                    emit(result, EMIT_PARTY_TELEPORTED,
                         world->party.mapIndex, world->party.mapX,
                         world->party.mapY, postMove.teleporterCount);
                }
                for (int hop = 0; hop < postMove.teleporterAudibleCount; ++hop)
                    emit(result, EMIT_SOUND_REQUEST_IMMEDIATE, DM1_SND_BUZZ,
                        postMove.teleporterAudibleHops[hop].mapX,
                        postMove.teleporterAudibleHops[hop].mapY,
                        postMove.teleporterAudibleHops[hop].mapIndex);
                world->disabledMovementTicks =
                    DM1_V1_MovementTiming_ComputePartyStepTicksPc34Compat(
                        &world->party, NULL);
                world->projectileDisabledMovementTicks = 0;
                emit(result, EMIT_PARTY_MOVED,
                     world->party.mapX, world->party.mapY,
                     world->party.direction, world->party.mapIndex);
                /*
                 * Pass 37 — sensor enter/leave runtime wiring.
                 *
                 * Run F0718_SENSOR_ProcessPartyEnterLeave_Compat for the
                 * pre-move square (WALK_OFF) and the post-resolve final
                 * square (WALK_ON) and surface each produced effect as a
                 * distinct EMIT_SENSOR_EFFECT emission.  v1 scope (per
                 * V1_BLOCKERS.md #1):  bounded to the teleport + text
                 * effects F0710 already models; other sensor types flow
                 * through as SENSOR_EFFECT_UNSUPPORTED markers and are
                 * emitted as such so downstream probes can observe them
                 * without side effects on world state.
                 *
                 * The emitted payload is:
                 *   payload[0] = SensorEffect.kind   (SENSOR_EFFECT_*)
                 *   payload[1] = SensorEffect.sensorType
                 *   payload[2] = triggerEvent        (SENSOR_EVENT_*)
                 *   payload[3] = textIndex OR destMapIndex
                 *
                 * This is an EMISSION only; world mutation for teleport
                 * effects is deferred to a dedicated pass (the v1 path
                 * already covers tile-type teleporters through F0704).
                 */
                if (world->things) {
                    struct SensorEffectList_Compat walkOff;
                    struct SensorEffectList_Compat walkOn;
                    int s;

                    memset(&walkOff, 0, sizeof(walkOff));
                    memset(&walkOn, 0, sizeof(walkOn));

                    (void)F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
                        world->dungeon, world->things,
                        oldMapIndex, oldMapX, oldMapY,
                        SENSOR_EVENT_WALK_OFF, 0, &world->party,
                        THING_NONE, &walkOff);
                    for (s = 0; s < walkOff.count; ++s) {
                        const struct SensorEffect_Compat* ef = &walkOff.effects[s];
                        int32_t p3 = (ef->kind == SENSOR_EFFECT_TELEPORT)
                            ? ef->destMapIndex
                            : ef->textIndex;
                        emit(result, EMIT_SENSOR_EFFECT,
                             ef->kind, ef->sensorType,
                             SENSOR_EVENT_WALK_OFF, p3);
                    }

                    (void)F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(
                        world->dungeon, world->things,
                        world->party.mapIndex,
                        world->party.mapX, world->party.mapY,
                        SENSOR_EVENT_WALK_ON, 0, &world->party,
                        THING_NONE, &walkOn);
                    for (s = 0; s < walkOn.count; ++s) {
                        const struct SensorEffect_Compat* ef = &walkOn.effects[s];
                        int32_t p3 = (ef->kind == SENSOR_EFFECT_TELEPORT)
                            ? ef->destMapIndex
                            : ef->textIndex;
                        emit(result, EMIT_SENSOR_EFFECT,
                             ef->kind, ef->sensorType,
                             SENSOR_EVENT_WALK_ON, p3);
                        if (ef->kind == SENSOR_EXEC_EFFECT_GENERATOR) {
                            struct TimelineEvent_Compat genEv;
                            memset(&genEv, 0, sizeof(genEv));
                            genEv.kind = TIMELINE_EVENT_GROUP_GENERATOR;
                            genEv.aux0 = GENERATOR_EVENT_AUX0_TRIGGER;
                            genEv.aux4 = ef->textIndex + 1;
                            genEv.mapIndex = world->party.mapIndex;
                            genEv.mapX = world->party.mapX;
                            genEv.mapY = world->party.mapY;
                            (void)orch_handle_group_generator_trigger_runtime_compat(
                                world, &genEv, result);
                        }
                    }
                }
            }
            return 1;
        }
    }
    case CMD_ATTACK: {
        /* commandArg1 = champion index.  With live target data:
         * commandArg2 = group index or CMD_ATTACK_TARGET_AUTO_GROUP_PC34,
         * reserved = creature slot or CMD_ATTACK_CREATURE_AUTO_PC34.  If the
         * target snapshot is absent, the older marker-only fallback is kept
         * only for explicit legacy-marker callers without live group-table
         * data. */
        DM1_WeaponInfo weaponInfo;
        DM1_MeleeF0402CommandDecodeInputPc34 decodeIn;
        DM1_MeleeF0402CommandDecodePlanPc34 decodePlan;
        int weaponClass;
        DM1_MeleeF0402WeaponAvailabilityInputPc34 availabilityIn;
        DM1_MeleeF0402WeaponAvailabilityPlanPc34 availabilityPlan;
        /* ReDMCSB COMMAND.C F0380:2308-2312 and MENU.C F0407 receive a
         * selected Party.Champion ordinal, not an arbitrary Champion[] slot.
         * Reject a populated out-of-party slot before it can create F0407
         * C04/C11 receipts; cleanup preserves historic valid C11 and C04. */
        if ((int)input->commandArg1 >= CHAMPION_MAX_PARTY ||
            (int)input->commandArg1 >= world->party.championCount) {
            orch_cleanup_invalid_action_enable_receipts_compat(
                world, (int)input->commandArg1);
            return 1;
        }
        int hasWeaponInfo = F0888_ORCH_GetChampionActionHandWeaponInfo_Compat(
            world, (int)input->commandArg1, &weaponInfo) > 0;
        memset(&decodeIn, 0, sizeof(decodeIn));
        memset(&decodePlan, 0, sizeof(decodePlan));
        decodeIn.commandArg2 = input->commandArg2;
        decodeIn.reserved = input->reserved;
        decodeIn.reserved2 = input->reserved2;
        decodeIn.partyMapIndex = world ? world->party.mapIndex : 0;
        decodeIn.partyMapX = world ? world->party.mapX : 0;
        decodeIn.partyMapY = world ? world->party.mapY : 0;
        decodeIn.partyDirection = world ? world->party.direction : 0;
        (void)dm1_v1_melee_command_decode_plan_f0402_pc34(
            &decodeIn, &decodePlan);
        memset(&availabilityIn, 0, sizeof(availabilityIn));
        memset(&availabilityPlan, 0, sizeof(availabilityPlan));
        availabilityIn.hasWeaponInfo = hasWeaponInfo;
        availabilityIn.hasLiveActionIndex = decodePlan.hasLiveActionIndex;
        availabilityIn.actionHandEmpty =
            orch_cmd_attack_action_hand_is_empty_compat(
                world, (int)input->commandArg1);
        (void)dm1_v1_melee_weapon_availability_plan_f0402_pc34(
            &availabilityIn, &availabilityPlan);
        if (availabilityPlan.useEmptyHandWeaponInfo) {
            orch_cmd_attack_empty_hand_weapon_info_compat(&weaponInfo);
        }
        if (availabilityPlan.hasUsableF0231WeaponInfo) {
            struct CombatantChampionSnapshot_Compat championSnapshot;
            struct CombatantCreatureSnapshot_Compat creatureSnapshot;
            struct WeaponProfile_Compat weaponProfile;
            struct CombatResult_Compat combatResult;
            int groupIndex = -1;
            int creatureIndex = -1;
            int applyOutcome = COMBAT_OUTCOME_INVALID;
            int weaponType = -1;
            int actionIndex = decodePlan.actionIndex;
            int actionSkillIndex = decodePlan.actionSkillIndex;
            int killedCell = EXPLOSION_CELL_CENTERED;
            int originalGroupCount = -1;
            int fearTriggered = 0;
            /* Miss receipts also read this plan, without entering F0190. */
            DM1_MeleeF0190GroupDamageApplyPlanPc34 damageApplyPlan = {0};
            DM1_MeleeF0231AftermathInputPc34 aftermathIn;
            DM1_MeleeF0231AftermathPlanPc34 aftermathPlan;
            DM1_MeleeF0231AftermathApplyPlanPc34 aftermathApplyPlan;
            DM1_MeleeF0190KilledAllAfterplayReceiptPc34 killedAllAfterplay;
            DM1_MeleeF0231ResolveRuntimeInputPc34 resolveRuntimeIn;
            DM1_MeleeF0231ResolveRuntimePlanPc34 resolveRuntimePlan;
            DM1_MeleeF0231RuntimeApplyPlanPc34 runtimeApplyPlan;
            struct CombatResult_Compat groupDamageResult;
            int targetDirection = decodePlan.targetDirection;
            int targetResolved;
            int reachBlocked = 0;
            int disruptBlocked = 0;
            int championSnapshotReady = 0;
            int creatureSnapshotReady = 0;
            if (hasWeaponInfo) {
                int weaponThingIndex = THING_GET_INDEX(
                    world->party.champions[(int)input->commandArg1]
                        .inventory[CHAMPION_SLOT_ACTION_HAND]);
                weaponType = world->things->weapons[weaponThingIndex].type;
            }
            weaponClass = weaponInfo.weaponClass;
            if (orch_cmd_attack_f0407_closed_door_compat(
                    world, input, &weaponInfo, hasWeaponInfo, actionIndex,
                    targetDirection, result)) {
                return 1;
            }
            targetResolved = orch_cmd_attack_resolve_target_compat(
                world, input, &decodePlan, nativeMeleePc34, &groupIndex, &creatureIndex);
            if (targetResolved) {
                reachBlocked =
                    orch_cmd_attack_champion_reach_blocked_f0407_compat(
                        world, (int)input->commandArg1, targetDirection);
                disruptBlocked =
                    orch_cmd_attack_disrupt_material_blocked_f0407_compat(
                        world, actionIndex, groupIndex);
            }
            {
                DM1_MeleeF0402PreflightInputPc34 preflightIn;
                DM1_MeleeF0402PreflightPlanPc34 preflightPlan;
                memset(&preflightIn, 0, sizeof(preflightIn));
                memset(&preflightPlan, 0, sizeof(preflightPlan));
                preflightIn.requestedAutoTarget = decodePlan.requestedAutoTarget;
                preflightIn.hasLiveActionIndex = decodePlan.hasLiveActionIndex;
                preflightIn.hasLiveGroupTable =
                    orch_cmd_attack_has_live_group_table_compat(world);
                preflightIn.targetResolved = targetResolved;
                preflightIn.reachBlocked = reachBlocked;
                preflightIn.disruptBlocked = disruptBlocked;
                preflightIn.candidateInvulnerable =
                    targetResolved &&
                    world->candidateAttackInvulnerableEnabled &&
                    world->candidateAttackInvulnerableGroupIndex == groupIndex &&
                    world->candidateAttackInvulnerableCreatureIndex ==
                        creatureIndex;
                preflightIn.championSnapshotReady = targetResolved;
                preflightIn.creatureSnapshotReady = targetResolved;
                (void)dm1_v1_melee_preflight_plan_f0402_pc34(
                    &preflightIn, &preflightPlan);
                if (preflightPlan.shouldEmitDamageDealt) {
                    emit(result, EMIT_DAMAGE_DEALT,
                         input->commandArg1, groupIndex, 0,
                         preflightPlan.emitOutcome);
                }
                if (preflightPlan.shouldReturnHandled) {
                    return 1;
                }
                if (!targetResolved && preflightPlan.canUseLegacyMarker) {
                    goto cmd_attack_legacy_marker;
                }
                if (!targetResolved) {
                    return 1;
                }
            }
            if (targetResolved) {
                creatureSnapshotReady =
                    F0888_ORCH_GetCreatureSnapshot_Compat(
                        world, groupIndex, creatureIndex,
                        orch_cmd_attack_doubled_map_difficulty_compat(world),
                        &creatureSnapshot);
                championSnapshotReady =
                    orch_build_cmd_attack_champion_snapshot_compat(
                        world, (int)input->commandArg1, &weaponInfo, weaponType,
                        hasWeaponInfo, actionSkillIndex, nativeMeleePc34, &championSnapshot);
            }
            {
                DM1_MeleeF0402PreflightInputPc34 preflightIn;
                DM1_MeleeF0402PreflightPlanPc34 preflightPlan;
                memset(&preflightIn, 0, sizeof(preflightIn));
                memset(&preflightPlan, 0, sizeof(preflightPlan));
                preflightIn.requestedAutoTarget = decodePlan.requestedAutoTarget;
                preflightIn.hasLiveActionIndex = decodePlan.hasLiveActionIndex;
                preflightIn.hasLiveGroupTable =
                    orch_cmd_attack_has_live_group_table_compat(world);
                preflightIn.targetResolved = targetResolved;
                preflightIn.reachBlocked = reachBlocked;
                preflightIn.disruptBlocked = disruptBlocked;
                preflightIn.candidateInvulnerable =
                    creatureSnapshotReady &&
                    creatureSnapshot.isCandidateInvulnerable;
                preflightIn.championSnapshotReady = championSnapshotReady;
                preflightIn.creatureSnapshotReady = creatureSnapshotReady;
                (void)dm1_v1_melee_preflight_plan_f0402_pc34(
                    &preflightIn, &preflightPlan);
                if (preflightPlan.shouldReturnHandled) {
                    return 1;
                }
                if (!preflightPlan.canResolveDamage) {
                    return 1;
                }
            }
            {
                if (orch_build_cmd_attack_weapon_profile_compat(
                        &weaponInfo, nativeMeleePc34 ?
                            dm1_v1_dungeon_get_object_icon_index_pc34(world->things,
                                world->party.champions[input->commandArg1]
                                    .inventory[CHAMPION_SLOT_ACTION_HAND],
                                world->party.direction) : weaponType,
                        actionIndex, actionSkillIndex, &weaponProfile) &&
                    (memset(&resolveRuntimeIn, 0, sizeof(resolveRuntimeIn)),
                     memset(&resolveRuntimePlan, 0, sizeof(resolveRuntimePlan)),
                     resolveRuntimeIn.championIndex = (int)input->commandArg1,
                     resolveRuntimeIn.groupIndex = groupIndex,
                     resolveRuntimeIn.creatureIndex = creatureIndex,
                     resolveRuntimeIn.groupCount =
                         world && world->things ? world->things->groupCount : 0,
                     orch_resolve_cmd_melee_runtime_compat(
                        world, nativeMeleePc34, input->commandArg1, &weaponInfo, hasWeaponInfo,
                        &championSnapshot, &weaponProfile, &creatureSnapshot,
                        &resolveRuntimeIn, &resolveRuntimePlan))) {
                    combatResult = resolveRuntimePlan.combatResult;
                    if (!resolveRuntimePlan.valid ||
                        !resolveRuntimePlan.runtimeResultPlan.valid) {
                        return 1;
                    }
                    memset(&runtimeApplyPlan, 0, sizeof(runtimeApplyPlan));
                    if (!dm1_v1_melee_runtime_apply_plan_f0231_pc34(
                            &resolveRuntimePlan.runtimeResultPlan,
                            &runtimeApplyPlan) ||
                        !runtimeApplyPlan.valid) {
                        return 1;
                    }
                    if (runtimeApplyPlan.shouldReturnHandledNoAction) {
                        /* ReDMCSB CLIKCHAM.C F0368 lines 69-71 keeps the
                         * live candidate champion panel from being redrawn
                         * as a normal champion state.  Firestaff carries
                         * the same "candidate is panel-owned" boundary into
                         * F0735 as NO_ACTION; it must not become a F0231 miss
                         * with stamina, reaction, or damage emissions. */
                        return 1;
                    }
                    if (runtimeApplyPlan.shouldWriteBackLuck) {
                        orch_writeback_cmd_attack_luck_compat(
                            world, (int)input->commandArg1, &championSnapshot);
                    }
                    if (!nativeMeleePc34 && runtimeApplyPlan.shouldApplySideEffects) {
                        orch_cmd_attack_apply_f0231_side_effects_compat(
                            world, (int)input->commandArg1, actionSkillIndex,
                            &creatureSnapshot, combatResult.damageApplied, 0,
                            result);
                    }
                    /* ReDMCSB: PROJEXPL.C F0231 line 1534 obtains F0190's
                     * outcome before any F0190/F0231 aftermath. The source
                     * GROUP.Count is an input to the F0190 fear roll, so do
                     * not construct a provisional receipt with an unset count. */
                    memset(&aftermathIn, 0, sizeof(aftermathIn));
                    aftermathIn.groupIndex = groupIndex;
                    aftermathIn.creatureIndex = creatureIndex;
                    aftermathIn.creatureType = creatureSnapshot.creatureType;
                    aftermathIn.creatureAttributes = creatureSnapshot.attributes;
                    aftermathIn.creatureProperties = creatureSnapshot.properties;
                    aftermathIn.groupBehavior =
                        world->things->groups[groupIndex].behavior;
                    aftermathIn.partyMapIndex = world->partyMapIndex;
                    aftermathIn.partyMapX = world->party.mapX;
                    aftermathIn.partyMapY = world->party.mapY;
                    orch_cmd_attack_target_square_compat(
                        world, targetDirection,
                        &aftermathIn.targetMapIndex,
                        &aftermathIn.targetMapX,
                        &aftermathIn.targetMapY);
                    aftermathIn.currentTick = world->gameTick;
                    aftermathIn.fallbackCombatOutcome = combatResult.outcome;
                    if (runtimeApplyPlan.shouldApplyGroupDamage) {
                        memset(&groupDamageResult, 0, sizeof(groupDamageResult));
                        groupDamageResult.outcome =
                            runtimeApplyPlan.groupDamageFallbackOutcome;
                        groupDamageResult.damageApplied =
                            runtimeApplyPlan.groupDamageApplied;
                        memset(&damageApplyPlan, 0, sizeof(damageApplyPlan));
                        (void)dm1_v1_melee_apply_group_damage_plan_f0190_pc34(
                            &groupDamageResult,
                            &world->things->groups[
                                runtimeApplyPlan.groupDamageGroupIndex],
                            runtimeApplyPlan.groupDamageCreatureIndex,
                            &damageApplyPlan);
                        originalGroupCount = damageApplyPlan.originalGroupCount;
                        killedCell = damageApplyPlan.killedCell;
                        applyOutcome = damageApplyPlan.outcome;
                        aftermathIn.originalGroupCount = originalGroupCount;
                        aftermathIn.killedCell = killedCell;
                        aftermathIn.damageOutcome = applyOutcome;
                        (void)dm1_v1_melee_aftermath_plan_f0231_pc34(
                            &aftermathIn, &aftermathPlan);
                        memset(&aftermathApplyPlan, 0,
                               sizeof(aftermathApplyPlan));
                        (void)dm1_v1_melee_aftermath_apply_plan_f0231_pc34(
                            &aftermathPlan, &aftermathApplyPlan);
                        memset(&killedAllAfterplay, 0,
                               sizeof(killedAllAfterplay));
                        (void)dm1_v1_melee_killed_all_afterplay_receipt_f0190_pc34(
                            &aftermathApplyPlan, &killedAllAfterplay);
                        if (aftermathApplyPlan.shouldApplyMutationDispatch) {
                            fearTriggered =
                                orch_cmd_attack_apply_f0190_mutation_dispatch_policy_compat(
                                    world, &world->things->groups[groupIndex],
                                    &aftermathApplyPlan
                                        .mutationDispatchPlan, result, nativeMeleePc34);
                        }
                        if (killedAllAfterplay.shouldPresentSourceSmoke) {
                            (void)orch_create_explosion_with_fallback_compat(
                                world, &killedAllAfterplay.sourceSmokeCreateInput,
                                killedAllAfterplay.sourceSmokeCreateInput.centered ? 0 :
                                killedAllAfterplay.sourceSmokeCreateInput.cell);
                        } else if (aftermathApplyPlan.shouldCreateDeathSmoke) {
                            (void)orch_create_explosion_with_fallback_compat(
                                world, &aftermathApplyPlan.smokeCreateInput,
                                aftermathApplyPlan.smokeCreateInput.centered ? 0 :
                                aftermathApplyPlan.smokeCreateInput.cell);
                        }
                        if (aftermathApplyPlan.shouldWriteRawGroup) {
                            orch_write_raw_group_compat(
                                world->things,
                                aftermathApplyPlan.rawGroupWritebackPlan
                                    .groupIndex);
                        }
                    }
                    aftermathIn.killedCell = killedCell;
                    aftermathIn.damageOutcome = applyOutcome;
                    aftermathIn.fearTriggered = fearTriggered;
                    (void)dm1_v1_melee_aftermath_plan_f0231_pc34(
                        &aftermathIn, &aftermathPlan);
                    memset(&aftermathApplyPlan, 0,
                           sizeof(aftermathApplyPlan));
                    (void)dm1_v1_melee_aftermath_apply_plan_f0231_pc34(
                        &aftermathPlan, &aftermathApplyPlan);
                    if (aftermathApplyPlan.shouldEmitKillNotify) {
                        emit(result, EMIT_KILL_NOTIFY,
                             aftermathApplyPlan.killNotifyGroupIndex,
                             aftermathApplyPlan.killNotifyCreatureIndex,
                             aftermathApplyPlan.killNotifyOutcome,
                             aftermathApplyPlan.killNotifyCreatureType);
                    }
                    if (nativeMeleePc34 && runtimeApplyPlan.shouldApplySideEffects) {
                        orch_cmd_attack_apply_f0231_side_effects_compat(
                            world, (int)input->commandArg1, actionSkillIndex,
                            &creatureSnapshot, combatResult.damageApplied, 1, result);
                    }
                    /* F0231:1548 calls negative F0209 C31 even after fear.
                     * GROUP.C:1960-1980 queues it before testing FLEE/ATTACK;
                     * only frozen non-Archenemy negative requests are ignored.
                     * Preserve the legacy pure-plan suppression contract. */
                    int sourceScheduleReaction =
                        aftermathPlan.outcome != COMBAT_OUTCOME_KILLED_ALL_CREATURES &&
                        (!world->freezeLifeTicks ||
                         (creatureSnapshot.attributes & DM1_ATTR_ARCHENEMY));
                    if (nativeMeleePc34 ? sourceScheduleReaction :
                        aftermathApplyPlan.shouldScheduleReaction) {
                        /* F0231 -> F0209 C31 is the source recoil bridge.
                         * Its later C38/C39 events must originate from an
                         * authenticated PC34 C04/SFT active-group owner. */
                        (void)orch_cmd_attack_schedule_f0231_reaction_compat(
                            world, nativeMeleePc34 ? groupIndex : aftermathApplyPlan.reactionGroupIndex,
                            &creatureSnapshot, targetDirection,
                            aftermathPlan.outcome);
                    }
                    {
                        DM1RuntimeEventReceipt_Compat receipt;
                        const struct DungeonGroup_Compat* liveGroup =
                            &world->things->groups[groupIndex];
                        memset(&receipt, 0, sizeof(receipt));
                        receipt.kind = DM1_RUNTIME_EVENT_PLAYER_ATTACK;
                        receipt.mapIndex = world->party.mapIndex;
                        receipt.groupIndex = groupIndex;
                        receipt.creatureIndex = creatureIndex;
                        receipt.creatureType = creatureSnapshot.creatureType;
                        receipt.championIndex = (int)input->commandArg1;
                        receipt.outcome = applyOutcome != COMBAT_OUTCOME_INVALID
                            ? applyOutcome : combatResult.outcome;
                        receipt.damage = combatResult.damageApplied;
                        receipt.hpBefore = creatureSnapshot.healthBefore;
                        receipt.hpAfter = damageApplyPlan.shouldApplyDamage &&
                                damageApplyPlan.damageApplied >=
                                    creatureSnapshot.healthBefore
                            ? 0
                            : (creatureIndex <= (int)liveGroup->count
                                ? (int)liveGroup->health[creatureIndex] : 0);
                        receipt.fromX = world->party.mapX;
                        receipt.fromY = world->party.mapY;
                        receipt.toX = world->party.mapX;
                        receipt.toY = world->party.mapY;
                        DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
                    }
                    if (runtimeApplyPlan.shouldEmitDamageDealt) {
                        emit(result, EMIT_DAMAGE_DEALT,
                             runtimeApplyPlan.emitChampionIndex,
                             runtimeApplyPlan.emitGroupIndex,
                             runtimeApplyPlan.emitDamageApplied,
                             aftermathPlan.outcome);
                    }
                    return 1;
                }
            }
        } else {
            if (decodePlan.requestedAutoTarget) {
                /* ReDMCSB PROJEXPL.C F0231 lines 1464-1468 rejects invalid
                 * champion ordinals and champions with no current health
                 * before damage/stamina side effects.  Live auto-target
                 * calls must not turn that rejection into legacy marker
                 * damage when no action-hand snapshot can be built. */
                return 1;
            }
            if (orch_cmd_attack_has_live_group_table_compat(world)) {
                /* With live group data present, an unresolved direct target is
                 * a source no-op, not a synthetic marker-damage request. */
                return 1;
            }
            weaponClass = (int)input->commandArg2;
        }
cmd_attack_legacy_marker:
        if (!decodePlan.hasLegacyMarker) {
            /* Marker damage is a synthetic M10 compatibility snapshot, not a
             * ReDMCSB F0402/F0231 live melee path.  Require an explicit marker
             * so unresolved or partially populated runtime calls cannot
             * accidentally manufacture damage. */
            return 1;
        }
        {
            uint32_t r = F0731_COMBAT_RngNextRaw_Compat(&world->masterRng);
            int skillBonus = F0888_ORCH_GetChampionF0312SkillBonus_Compat(
                world, (int)input->commandArg1, weaponClass);
            emit(result, EMIT_DAMAGE_DEALT,
                 input->commandArg1, weaponClass,
                 (int32_t)(r & 0x7FFF), skillBonus);
            return 1;
        }
    }
    case CMD_CAST_SPELL: {
        /* Full spell effect application.
         *   commandArg1 = champion index
         *   commandArg2 = spell table index (0..24)
         *   reserved    = power ordinal (1..6, 0 defaults to 1)
         */
        struct SpellDefinition_Compat spell;
        struct SpellEffect_Compat effect;
        int tableIdx = (int)input->commandArg2;
        int champIdx = (int)input->commandArg1;
        int powerOrd = (int)input->reserved;
        int emptyFlaskSlot = orch_cmd_cast_spell_empty_flask_slot_compat(input);
        int spellExperience = 0;
        int receiptExperience = -1;
        int actionDisabledTicks = 0;
        int failedCastExperience = 0;
        int failedCastSkillIndex = -1;
        uint32_t spellRngRaw;

        emit(result, EMIT_SOUND_REQUEST, tableIdx,
             world->party.mapX, world->party.mapY, world->party.mapIndex);

        if (powerOrd < 1 || powerOrd > 6) powerOrd = 1;

        if (!F0752b_MAGIC_LookupSpellByTableIndex_Compat(tableIdx, &spell)) {
            return 1; /* unknown spell — sound already emitted */
        }

        /* MENU.C F0412:1816-1826 rejects unknown spells before drawing XP,
         * then spends one sample before practice validation. M11 already
         * supplied XP through reserved2; do not repeat its sample. */
        spellRngRaw = (input->reserved2 & CMD_CAST_SPELL_RESERVED2_HAS_SPELL_XP)
            ? 0u : (F0731_COMBAT_RngNextRaw_Compat(&world->masterRng) >> 8);

        memset(&effect, 0, sizeof(effect));

        /* ReDMCSB MENU.C F0412:1837 draws a FRESH M003_RANDOM(128) inside
         * the needs-more-practice loop, ONCE per missing-level iteration,
         * and ONLY when the gate is entered (skillLevel < requiredSkillLevel).
         * When the skill is already sufficient, the reference draws zero
         * probes; drawing them unconditionally here would advance the shared
         * RNG by up to 9 steps that the reference never spends and break
         * every downstream spell whose materialisation reads from the same
         * stream (Light, Darkness, Torch, area spells).  Compute the exact
         * miss count first from the same champion stats the receipt builder
         * would see, then draw until the first failure or all probes pass --
         * zero when the cast will not enter the gate. */
        uint8_t needsPracticeProbes[9] = {0};
        int needsPracticeProbeCount = 0;
        int needsPracticeThreshold = 0;
        int needsPracticeFailed = 0;
        /* MENU.C F0412:1832-1841 performs this gate once. M11 emits the
         * XP handoff only after its gate succeeds; preserve that accepted
         * outcome with the zero-valued receipt input, without fresh probes.
         * Unvalidated direct M10 commands still own their practice draws. */
        if ((input->reserved2 & CMD_CAST_SPELL_RESERVED2_HAS_SPELL_XP) == 0u) {
            DM1_ChampionSpellStats gateStats;
            if (spell.baseRequiredSkillLevel >= 0 &&
                orch_cmd_cast_spell_build_dm1_stats_f0412_compat(
                    world, champIdx, &gateStats)) {
                int requiredLevel =
                    spell.baseRequiredSkillLevel + powerOrd;
                int gateSkillIndex =
                    (spell.skillIndex >= 0 &&
                     spell.skillIndex < DM1_TOTAL_SKILL_COUNT)
                        ? spell.skillIndex
                        : -1;
                int gateSkillLevel = (gateSkillIndex >= 0)
                    ? (int)gateStats.skillLevels[gateSkillIndex]
                    : 0;
                int missing = requiredLevel - gateSkillLevel;
                needsPracticeThreshold = gateStats.wisdom + 15;
                if (needsPracticeThreshold > 115) needsPracticeThreshold = 115;
                if (missing < 0) missing = 0;
                if (missing > 9) missing = 9;
                needsPracticeProbeCount = missing;
            }
            for (int probeIndex = 0;
                 probeIndex < needsPracticeProbeCount; ++probeIndex) {
                uint32_t raw =
                    F0731_COMBAT_RngNextRaw_Compat(&world->masterRng);
                /* BASE.C F0027:1688-1695 returns state >> 8;
                 * DEFS.H M003 masks that sample, never the raw state. */
                needsPracticeProbes[probeIndex] = (uint8_t)((raw >> 8) & 0x7Fu);
                /* MENU.C F0412:1836-1841 returns at the first failed
                 * wisdom probe. Do not consume the remaining level draws. */
                if (needsPracticeProbes[probeIndex] > needsPracticeThreshold) {
                    needsPracticeFailed = 1;
                    break;
                }
            }
        }
        const uint8_t* needsPracticeProbesArg =
            needsPracticeProbeCount > 0 ? needsPracticeProbes : NULL;
        if (getenv("CAST_DIAG")) fprintf(stderr, "CAST tableIdx=%d powerOrd=%d kind=%d base=%d skill=%d probes=%d\n", tableIdx, powerOrd, spell.kind, spell.baseRequiredSkillLevel, spell.skillIndex, needsPracticeProbeCount);

        switch (spell.kind) {
        case C2_SPELL_KIND_PROJECTILE_COMPAT: {
            DM1_ChampionSpellStats dm1Stats;
            DM1_SpellF0412RuntimeReceipt receipt;
            DM1_SpellF0327ProjectileContextPc34 projectileContext;
            struct ProjectileCreateInput_Compat projectileInput;
            struct TimelineEvent_Compat firstMove;
            struct ProjectileList_Compat projectilesBefore;
            struct TimelineQueue_Compat timelineBefore;
            DM1_C14PoolReservationPc34 c14;
            int projectileSlot = -1;

            if (!orch_cmd_cast_spell_build_dm1_stats_f0412_compat(
                    world, champIdx, &dm1Stats) ||
                !dm1_spell_f0412RuntimeReceiptForTableIndexWithProbeCount(
                    tableIdx, powerOrd, champIdx, &dm1Stats,
                    (uint16_t)(spellRngRaw & 0xFFFFu),
                    needsPracticeProbesArg, needsPracticeProbeCount,
                    world->party.champions[champIdx].direction,
                    world->party.direction,
                    world->magic.partyShieldDefense,
                    &receipt)) {
                return 0;
            }

            if (!dm1_spell_f0412ReceiptToSpellEffectPc34(
                    &receipt, world->magic.fireShieldDefense, &effect)) {
                return 0;
            }
            receiptExperience = receipt.experience;
            actionDisabledTicks = receipt.disabledTicks;

            if (receipt.castResult != DM1_SPELL_CAST_SUCCESS &&
                receipt.failureType == DM1_FAILURE_NEEDS_MORE_PRACTICE &&
                receipt.partialExperience > 0) {
                failedCastExperience = receipt.partialExperience;
                failedCastSkillIndex = receipt.skillIndex;
            }

            if (receipt.castResult != DM1_SPELL_CAST_SUCCESS ||
                !receipt.createsProjectile) {
                break;
            }

            if (receipt.rotatesChampion) {
                world->party.champions[champIdx].direction =
                    (unsigned char)(receipt.championDirectionAfter & 3);
            }

            memset(&projectileContext, 0, sizeof(projectileContext));
            projectileContext.championIndex = champIdx;
            projectileContext.championCell =
                world->party.champions[champIdx].cell;
            projectileContext.partyMapIndex = world->party.mapIndex;
            projectileContext.partyMapX = world->party.mapX;
            projectileContext.partyMapY = world->party.mapY;
            projectileContext.gameTick = (int)world->gameTick;

            if (!dm1_v1_build_spell_projectile_create_input_f0327_pc34(
                    &receipt, &projectileContext, &projectileInput)) {
                return 0;
            }
            projectilesBefore = world->projectiles;
            timelineBefore = world->timeline;
            memset(&c14, 0, sizeof(c14));
            /* A loaded DM1 source world must publish F0212's C14/C49 pair
             * atomically.  The memory-only harness has no original C14 pool
             * to authenticate, so it retains the existing isolated route. */
            if (world->things && world->things->loaded &&
                (!world->dungeon ||
                 !dm1_v1_c14_pool_reserve_pc34(world->things, &c14))) {
                return 0;
            }
            if (!F0810_PROJECTILE_Create_Compat(
                    &projectileInput,&world->projectiles,&projectileSlot,&firstMove)||
                (c14.active&&THING_GET_INDEX(c14.thing)!=projectileSlot)) {
                world->projectiles=projectilesBefore;
                if(c14.active)(void)dm1_v1_c14_pool_rollback_pc34(&c14);
                return 0;
            }
            if(c14.active){
                orch_bind_source_first_projectile_event_f0212_compat(&projectileInput,c14.thing,&firstMove);
                if(!dm1_v1_c14_pool_initialize_and_link_pc34(&c14,world->dungeon,
                        (unsigned short)receipt.projectileThing,
                        projectileInput.kineticEnergy,projectileInput.attack,0xffffu,
                        projectileInput.cell,projectileInput.mapIndex,
                        projectileInput.mapX,projectileInput.mapY)||
                   !orch_schedule_projectile_move_f0219_compat(world,projectileSlot,&firstMove)){
                    world->projectiles=projectilesBefore;world->timeline=timelineBefore;
                    (void)dm1_v1_c14_pool_rollback_pc34(&c14);return 0;
                }
            }else if(!F0721_TIMELINE_Schedule_Compat(&world->timeline,&firstMove)){
                world->projectiles=projectilesBefore;world->timeline=timelineBefore;return 0;
            }
            break;
        }
        case C3_SPELL_KIND_OTHER_COMPAT: {
            DM1_ChampionSpellStats dm1Stats;
            DM1_SpellF0412RuntimeReceipt receipt;

            if (!orch_cmd_cast_spell_build_dm1_stats_f0412_compat(
                    world, champIdx, &dm1Stats) ||
                !dm1_spell_f0412RuntimeReceiptForTableIndexWithProbeCount(
                    tableIdx, powerOrd, champIdx, &dm1Stats,
                    (uint16_t)(spellRngRaw & 0xFFFFu),
                    needsPracticeProbesArg, needsPracticeProbeCount,
                    world->party.champions[champIdx].direction,
                    world->party.direction,
                    world->magic.partyShieldDefense,
                    &receipt) ||
                !dm1_spell_f0412ReceiptToSpellEffectPc34(
                    &receipt, world->magic.fireShieldDefense, &effect)) {
                return 0;
            }
            receiptExperience = receipt.experience;
            actionDisabledTicks = receipt.disabledTicks;
            if (receipt.castResult != DM1_SPELL_CAST_SUCCESS &&
                receipt.failureType == DM1_FAILURE_NEEDS_MORE_PRACTICE &&
                receipt.partialExperience > 0) {
                failedCastExperience = receipt.partialExperience;
                failedCastSkillIndex = receipt.skillIndex;
            }
            break;
        }
        case C1_SPELL_KIND_POTION_COMPAT: {
            DM1_ChampionSpellStats dm1Stats;
            DM1_SpellF0412RuntimeReceipt receipt;
            uint16_t potionPowerRng16 = 0;

            if (emptyFlaskSlot >= 0 && !needsPracticeFailed) {
                potionPowerRng16 =
                    (uint16_t)F0732_COMBAT_RngRandom_Compat(
                        &world->masterRng, 16);
            }
            if (!orch_cmd_cast_spell_build_dm1_stats_f0412_compat(
                    world, champIdx, &dm1Stats) ||
                !dm1_spell_f0412PotionReceiptForTableIndexWithProbeCount(
                    tableIdx, powerOrd, champIdx, &dm1Stats,
                    (uint16_t)(spellRngRaw & 0xFFFFu),
                    potionPowerRng16, emptyFlaskSlot >= 0,
                    needsPracticeProbesArg, needsPracticeProbeCount, &receipt) ||
                !dm1_spell_f0412ReceiptToSpellEffectPc34(
                    &receipt, world->magic.fireShieldDefense, &effect)) {
                return 0;
            }
            receiptExperience = receipt.experience;
            actionDisabledTicks = receipt.disabledTicks;
            if (receipt.castResult != DM1_SPELL_CAST_SUCCESS &&
                receipt.failureType == DM1_FAILURE_NEEDS_MORE_PRACTICE &&
                receipt.partialExperience > 0) {
                failedCastExperience = receipt.partialExperience;
                failedCastSkillIndex = receipt.skillIndex;
            }
            break;
        }
        case C4_SPELL_KIND_MAGIC_MAP_COMPAT:
            F0759_MAGIC_ProduceMagicMapEffect_Compat(
                &spell, powerOrd,
                orch_cmd_cast_spell_has_magic_map_compat(input),
                champIdx, world->party.direction, &effect);
            actionDisabledTicks = spell.disabledTicks;
            break;
        default:
            /* Unknown kind — no effect. */
            return 1;
        }

        if (effect.castResult != SPELL_CAST_SUCCESS) {
            orch_cmd_cast_spell_award_f0412_experience_compat(
                world, champIdx, failedCastSkillIndex, failedCastExperience,
                0, result);
            return 1;
        }

        if (effect.castResult == SPELL_CAST_SUCCESS) {
            if (effect.spellKind == C1_SPELL_KIND_POTION_COMPAT) {
                (void)orch_cmd_cast_spell_mutate_empty_flask_f0411_compat(
                    world, champIdx, emptyFlaskSlot,
                    effect.spellType, effect.kineticEnergy);
            } else if (effect.spellKind == C3_SPELL_KIND_OTHER_COMPAT &&
                       effect.spellType == C7_SPELL_TYPE_OTHER_ZOKATHRA_COMPAT) {
                (void)orch_cmd_cast_spell_materialize_zokathra_f0412_compat(
                    world, champIdx);
            }

            /* Apply magic state deltas (light, shields, footprints, etc.) */
            F0760_MAGIC_ApplyStateDelta_Compat(&effect, &world->magic);
            orch_mirror_other_spell_lifecycle_status_pc34_compat(
                world, &effect);
            spellExperience =
                (receiptExperience >= 0 &&
                 (!input ||
                  (input->reserved2 &
                   CMD_CAST_SPELL_RESERVED2_HAS_SPELL_XP) == 0u))
                    ? receiptExperience
                    : orch_cmd_cast_spell_xp_compat(
                          input, &spell, effect.powerOrdinal,
                          &world->masterRng);

            /* Schedule follow-up timeline event if applicable.
             * ReDMCSB MENU.C F0412 T0412033 always adds the status
             * EVENT after T0412032. Status spells use per-family aux tags
             * so the timeout path can undo the matching runtime state. */
            if (effect.followupEventKind != TIMELINE_EVENT_INVALID &&
                (effect.durationTicks > 0 ||
                 effect.followupEventKind == TIMELINE_EVENT_STATUS_TIMEOUT)) {
                struct TimelineEvent_Compat tlEv;
                if (F0763_MAGIC_BuildTimelineEvent_Compat(
                        &effect, world->party.mapIndex,
                        world->party.mapX, world->party.mapY,
                        0 /* partyCell */, world->gameTick, &tlEv)) {
                    F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &tlEv);
                }
            }

            /* F0412:2034-2039 awards XP before disabling the caster.
             * M11 presents the effect without repeating this mutation. */
            orch_cmd_cast_spell_award_f0412_experience_compat(
                world, champIdx, spell.skillIndex, spellExperience, 1, result);
            /* Emit spell effect notification:
             *   payload[0] = champIdx
             *   payload[1] = spellKind
             *   payload[2] = spellType
             *   payload[3] = packed powerOrdinal + G0487 SkillIndex + XP */
            emit(result, EMIT_SPELL_EFFECT, champIdx,
                 effect.spellKind, effect.spellType,
                 EMIT_SPELL_EFFECT_PACK_POWER_SKILL_XP(effect.powerOrdinal,
                                                       spell.skillIndex,
                                                       spellExperience));
            if (actionDisabledTicks > 0) {
                /* ReDMCSB: MENU.C F0412 lines 2034-2039 awards spell XP,
                 * then calls F0330_CHAMPION_DisableAction.  CHAMPION.C
                 * F0330 lines 2233-2255 stores slot ordinal 0 for spell
                 * cooldowns; spells do not bind a Graphic560 action index.
                 * F0884 schedules the canonical C11 receipt from this
                 * emission after player input returns. */
                emit(result, EMIT_ACTION_DISABLED, champIdx,
                     actionDisabledTicks, 0xFF, 0);
            }
        }

        return 1;
    }
    case CMD_USE_ITEM:
    case CMD_EAT:
    case CMD_DRINK:
    case CMD_THROW_ITEM: {
        /* These generic tick tags have no standalone F0884 transaction.
         * ReDMCSB routes inventory mouth actions and throws through their
         * UI owners; in particular CLIKVIEW.C:F0375 dispatches leader-hand
         * throws through CHAMPION.C:F0329/F0328. That live M11 path owns
         * the sound and state changes, so this fallback must not invent a
         * second command-level effect or sound receipt. */
        return 1;
    }
    case CMD_REST_TOGGLE:
        world->partyIsResting = world->partyIsResting ? 0 : 1;
        return 1;
    default:
        return 0;
    }
}

static void orch_refresh_native_poison_marker_compat(
    struct GameWorld_Compat* world, int championIndex)
{
    /* The legacy name is misleading: native CHAMPION byte42 and the save
     * exporter use PoisonEventCount, not a sum/max of the C75 attacks. */
    world->party.champions[championIndex].poisonDose =
        world->lifecycle.champions[championIndex].poisonEventCount;
}

int F0322_ORCH_PoisonChampionWithContext_Compat(
    struct GameWorld_Compat* world, int championIndex, uint16_t attack,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context)
{
    DM1ChampionDamageResult_Compat damage;
    struct CombatResult_Compat staged;
    uint16_t remaining = (uint16_t)(attack - 1u);
    int candidateOrdinal = context ? context->candidateChampionOrdinal : 0;
    (void)result;
    if (!world || championIndex < -1 || championIndex >= CHAMPION_MAX_PARTY)
        return 0;
    /* CHAMPION.C:1945-1946 rejects NONE/candidate before even dirtying stats. */
    if (championIndex == -1 || championIndex + 1 == candidateOrdinal) return 1;
    if (remaining && world->timeline.count >=
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline)) return 0;
    memset(&damage, 0, sizeof(damage));
    if (!orch_resolve_champion_damage_f0321_source_compat(world, championIndex,
            attack >> 6 ? attack >> 6 : 1, 0, COMBAT_ATTACK_NORMAL,
            candidateOrdinal, &world->masterRng, &damage)) return 0;
    if (damage.damage > 0) {
        memset(&staged, 0, sizeof(staged));
        staged.outcome = COMBAT_OUTCOME_HIT_DAMAGE;
        staged.damageApplied = damage.damage;
        orch_stage_champion_combat_silent_compat(world, championIndex,
            world->party.champions[championIndex].cell, &staged);
    }
    /* CHAMPION.C:1953 uses unsigned16 predecrement, including 0 -> 65535.
     * F0321 may ignore a dead/won target; F0322 still owns its source chain. */
    if (remaining) {
        struct TimelineEvent_Compat event;
        memset(&event, 0, sizeof(event));
        event.kind = TIMELINE_EVENT_STATUS_TIMEOUT;
        event.fireAtTick = world->gameTick + 36u;
        event.mapIndex = world->partyMapIndex;
        event.aux0 = event.aux2 = DM1_EVENT_POISON_CHAMPION;
        event.aux1 = remaining;
        event.aux4 = championIndex;
        if (!F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &event)) return 0;
        world->lifecycle.champions[championIndex].poisonEventCount++;
    }
    orch_refresh_native_poison_marker_compat(world, championIndex);
    return 1;
}

int F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context)
{
    int dispatched = 0;
    struct TimelineEvent_Compat peek, ev;
    if (!world) return 0;
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
        world->pc34NativeTimelineFault) return -1;
    world->pc34M10ProjectileDispatchMask = 0;
    world->pc34M10ProjectileDispatchTick = world->gameTick;

    if (world->pc34CurrentProjectileEvent.phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    for (int owner = 0; owner < PROJECTILE_LIST_CAPACITY; ++owner)
        if (world->pc34QueuedProjectileImpacts[owner].phase != DM1_CURRENT_PROJECTILE_EVENT_NONE) return 0;
    for (;;) {
        int native = F0729_TIMELINE_IsNativePC34_Compat(&world->timeline);
        int physical = -1, handlerSucceeded = 1;
        struct DM1_Event_V1 source;
        struct TimelineQueue_Compat beforePop, afterPop;
        struct DM1ProjectileEventReceiptPc34_Compat initialCurrent = {0};
        struct RngState_Compat rngBefore;
        uint64_t dispatchMaskBefore = world->pc34M10ProjectileDispatchMask;
        uint32_t dispatchTickBefore = world->pc34M10ProjectileDispatchTick;
        if (native) {
            if (world->timeline.nowTick != world->gameTick ||
                !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline) ||
                !F0735_TIMELINE_NativePeek_Compat(&world->timeline, &physical, &source, &peek) ||
                peek.fireAtTick > world->gameTick) break;
            if (peek.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                (!context || !context->projectileSourceProfileBound ||
                 context->projectileSourceProfile != DM1_F0216_SOURCE_PC34)) break;
            memcpy(&beforePop, &world->timeline, sizeof(beforePop));
            rngBefore = world->masterRng;
            if (!F0736_TIMELINE_NativePop_Compat(&world->timeline, &physical, &source, &ev)) break;
            memcpy(&afterPop, &world->timeline, sizeof(afterPop));
            if (ev.kind == TIMELINE_EVENT_PROJECTILE_MOVE) {
                struct DM1ProjectileEventReceiptPc34_Compat* receipt =
                    &world->pc34CurrentProjectileEvent;
                receipt->phase = DM1_CURRENT_PROJECTILE_EVENT_POPPED;
                receipt->physicalSlot = physical;
                receipt->projectileIndex = ev.aux0;
                receipt->sourceEvent = source;
                receipt->eventPayload = ev;
                if (!orch_current_projectile_checkpoint_capture_pc34(
                        world, ev.aux0, DM1_CURRENT_PROJECTILE_EVENT_POPPED)) {
                    world->timeline = beforePop;
                    memset(receipt, 0, sizeof(*receipt));
                    break;
                }
                memcpy(&initialCurrent, receipt, sizeof(initialCurrent));
            }
        } else {
            if (!F0722_TIMELINE_Peek_Compat(&world->timeline, &peek) ||
                peek.fireAtTick > world->gameTick ||
                !F0723_TIMELINE_Pop_Compat(&world->timeline, &ev)) break;
            orch_shift_projectile_event_indexes_after_pop_compat(world);
        }
        dispatched++;
        switch (ev.kind) {
        case TIMELINE_EVENT_DOOR_ANIMATE: {
            /* Pass 38 — step animating door through states 1..3.
             *
             * Mirror of F0241_TIMELINE_ProcessEvent1_DoorAnimation in
             * TIMELINE.C (step + rattle sound + reschedule).  Hazard
             * branches (champion damage / creature damage on a closing
             * door) are explicitly out of Pass 38 scope.
             *
             * Event aux encoding (see F0713_DOOR_BuildAnimationEvent_Compat):
             *   aux0 = new door state this step will drive to (set by
             *          the dispatcher after stepping; -1 on the very
             *          first step, where the dispatcher reads from the
             *          square).
             *   aux1 = effect (DOOR_EFFECT_SET=opening, DOOR_EFFECT_CLEAR=closing).
             */
            if (world->dungeon) {
                struct DoorAnimationStep_Compat step;
                int effect = ev.aux1;
                memset(&step, 0, sizeof(step));

                /* Pass 418 — source-locked F0241 closing-door hazard gate.
                 * Before the normal CLEAR (+1) step, ReDMCSB checks whether
                 * the party occupies the door square (TIMELINE.C:759-774).
                 * If so, it forces the door back open, applies F0324 damage,
                 * and reschedules the same event two ticks after the original
                 * fire time. */
                if (effect == DOOR_EFFECT_CLEAR &&
                    F0712_DOOR_StepAnimation_Compat(
                        world->dungeon, ev.mapIndex, ev.mapX, ev.mapY,
                        DOOR_EFFECT_SET, 0 /* read current only */, &step)) {
                    struct DoorClosingObstruction_Compat obstruction;
                    int groupIndex = -1;
                    int creatureHeight = 0;
                    int hasMaterialCreature = orch_find_material_group_on_square_compat(
                        world->dungeon, world->things, ev.mapIndex, ev.mapX, ev.mapY,
                        &groupIndex, &creatureHeight);
                    int partyOnDoor = (world->party.mapIndex == ev.mapIndex &&
                                       world->party.mapX == ev.mapX &&
                                       world->party.mapY == ev.mapY);
                    if (F0717_DOOR_ResolveClosingObstruction_Compat(
                            step.oldDoorState, step.doorVertical,
                            partyOnDoor, world->party.championCount,
                            hasMaterialCreature,
                            creatureHeight, &obstruction) &&
                        obstruction.kind != DOOR_OBSTRUCTION_NONE) {
                        if (obstruction.kind == DOOR_OBSTRUCTION_PARTY) {
                            int guard = 0;
                            while (guard++ < 5) {
                                struct DoorAnimationStep_Compat openStep;
                                memset(&openStep, 0, sizeof(openStep));
                                if (!F0712_DOOR_StepAnimation_Compat(
                                        world->dungeon, ev.mapIndex, ev.mapX, ev.mapY,
                                        DOOR_EFFECT_SET, 1, &openStep)) break;
                                if (openStep.newDoorState == obstruction.newDoorState ||
                                    openStep.kind == DOOR_ANIM_STEP_REACHED_TARGET) break;
                            }
                            (void)orch_apply_door_party_damage_f0324_compat(
                                world, obstruction.damageAmount,
                                obstruction.woundMask, result);
                            emit(result, EMIT_DAMAGE_DEALT,
                                 obstruction.damageAmount, obstruction.woundMask,
                                 world->party.championCount, ev.mapIndex);
                        } else if (obstruction.kind == DOOR_OBSTRUCTION_CREATURE) {
                            int killedAll = 0;
                            struct CombatAction_Compat dangerAction;
                            (void)F0712_DOOR_StepAnimation_Compat(
                                world->dungeon, ev.mapIndex, ev.mapX, ev.mapY,
                                DOOR_EFFECT_SET, 1, &step);
                            if (world->things && groupIndex >= 0 &&
                                groupIndex < world->things->groupCount) {
                                (void)orch_apply_door_group_damage_f0191_compat(
                                    world, groupIndex, ev.mapIndex, ev.mapX, ev.mapY,
                                    obstruction.damageAmount, &killedAll, result);
                                if (!killedAll) {
                                    memset(&dangerAction, 0, sizeof(dangerAction));
                                    dangerAction.targetMapIndex = ev.mapIndex;
                                    dangerAction.targetMapX = ev.mapX;
                                    dangerAction.targetMapY = ev.mapY;
                                    /* ReDMCSB TIMELINE.C F0241:789 invokes
                                     * GROUP.C F0209 CM3 only for survivors. */
                                    orch_schedule_group_reaction_compat(
                                        world, groupIndex,
                                        &world->things->groups[groupIndex],
                                        &dangerAction,
                                        DM1_CM3_REACTION_DANGER_ON_SQUARE);
                                }
                            }
                            emit(result, EMIT_DAMAGE_DEALT,
                                 obstruction.damageAmount, obstruction.woundMask,
                                 groupIndex, ev.mapIndex);
                        }
                        emit(result, EMIT_DOOR_STATE, ev.mapX, ev.mapY,
                             obstruction.newDoorState, ev.mapIndex);
                        emit(result, EMIT_SOUND_REQUEST,
                             obstruction.soundId, ev.mapX, ev.mapY, ev.mapIndex);
                        {
                            struct TimelineEvent_Compat next;
                            memset(&next, 0, sizeof(next));
                            next.kind       = TIMELINE_EVENT_DOOR_ANIMATE;
                            next.fireAtTick = world->gameTick +
                                (uint32_t)obstruction.rescheduleDelayTicks;
                            next.mapIndex   = ev.mapIndex;
                            next.mapX       = ev.mapX;
                            next.mapY       = ev.mapY;
                            next.cell       = ev.cell;
                            next.aux0       = obstruction.newDoorState;
                            next.aux1       = effect;
                            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
                                world, &next);
                        }
                        break;
                    }
                }

                memset(&step, 0, sizeof(step));
                if (F0712_DOOR_StepAnimation_Compat(
                        world->dungeon, ev.mapIndex, ev.mapX, ev.mapY,
                        effect, 1 /* mutateSquare */, &step)) {
                    if (step.kind == DOOR_ANIM_STEP_ADVANCED ||
                        step.kind == DOOR_ANIM_STEP_REACHED_TARGET) {
                        emit(result, EMIT_DOOR_STATE, ev.mapX, ev.mapY,
                             step.newDoorState, ev.mapIndex);
                        /* Rattle sound on every non-final step, mirroring
                         * F0064_SOUND_RequestPlay(C02_SOUND_DOOR_RATTLE)
                         * in F0241. */
                        if (step.kind == DOOR_ANIM_STEP_ADVANCED) {
                            emit(result, EMIT_SOUND_REQUEST,
                                 /* rattle sound id stand-in */ 2,
                                 ev.mapX, ev.mapY, ev.mapIndex);
                            /* Reschedule the same event one tick in the
                             * future, preserving effect.  Mirror of the
                             * F0238_TIMELINE_AddEvent_GetEventIndex_CPSE
                             * tail call in F0241. */
                            {
                                struct TimelineEvent_Compat next;
                                memset(&next, 0, sizeof(next));
                                next.kind       = TIMELINE_EVENT_DOOR_ANIMATE;
                                next.fireAtTick = world->gameTick + 1;
                                next.mapIndex   = ev.mapIndex;
                                next.mapX       = ev.mapX;
                                next.mapY       = ev.mapY;
                                next.cell       = ev.cell;
                                next.aux0       = step.newDoorState;
                                next.aux1       = effect;
                                (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(
                                    world, &next);
                            }
                        }
                    } else {
                        /* NO_CHANGE — destroyed door or invalid state.
                         * Emit nothing and do not reschedule. */
                    }
                }
            } else {
                /* Defensive fallback when the dungeon pointer is NULL
                 * (headless unit-scope orchestrator): preserve the
                 * legacy marker emission so earlier M10 probes that
                 * manually drive the queue still observe a DOOR_STATE
                 * marker for DOOR_ANIMATE events. */
                emit(result, EMIT_DOOR_STATE, ev.mapX, ev.mapY, ev.aux0, ev.mapIndex);
            }
            break;
        }
        case TIMELINE_EVENT_DOOR_DESTRUCTION:
            /* ReDMCSB PROJEXPL.C F0232 lines 1578-1589 schedules C02
             * when Ticks is non-zero; TIMELINE later applies
             * C5_DOOR_STATE_DESTROYED to that door square.  Do not emit a
             * host transition when a malformed caller names another tile. */
            if (orch_set_door_state_compat(
                    world, ev.mapIndex, ev.mapX, ev.mapY, 5)) {
                emit(result, EMIT_DOOR_STATE, ev.mapX, ev.mapY, 5,
                     ev.mapIndex);
            }
            break;
        case TIMELINE_EVENT_ENABLE_CHAMPION_ACTION:
            /* ReDMCSB TIMELINE.C C11:1927-1932 first invokes F0253 for
             * Priority, then F0259 only for MENU.C's C01 ordinal two.
             * COMMAND.C F0380 only gates the action-area route; if imported
             * state loses the C11 owner after it becomes due, consume the
             * receipt without either action. C20 is independently dispatched
             * from its location/sound receipt. C11 Priority is never a C49
             * projectile slot or owner and has no projectile generation or
             * impact-tick field, so pool reuse cannot revive this receipt.
             * MENU.C F0407/F0330 retain this champion index while party cells
             * move, so a party-position swap cannot remap it. A cleared
             * Party slot fails the live owner gate rather than rolling C11
             * onto later slot contents. Imported B/C padding is deliberately
             * not interpreted. */
            if (ev.aux0 == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                ev.aux2 == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                ev.aux4 >= 0 && ev.aux4 < CHAMPION_MAX_PARTY &&
                ev.aux4 < world->party.championCount &&
                world->party.champions[ev.aux4].present &&
                (ev.aux1 == 0 || ev.aux1 == 2)) {
                /* C11's data mutation lives in M10.  F0253's visual lock
                 * completion remains consumed by the host action receipt,
                 * while F0259 may cross inventory slots only from a loaded,
                 * byte-matching PC34 C05 weapon record.  A bad/missing raw
                 * record therefore leaves the quiver untouched. */
                if (ev.aux1 == 2) {
                    struct DM1F0259QuiverRefillPlanPc34 refill;
                    (void)DM1_V1_F0259_ApplyQuiverRefillFromDungeonPc34Compat(
                        &world->party.champions[ev.aux4], ev.aux4,
                        CHAMPION_SLOT_ACTION_HAND, world->things, &refill);
                }
                emit(result, EMIT_ACTION_ENABLED, ev.aux4, ev.aux1, 0, 0);
            }
            break;
        case TIMELINE_EVENT_VI_ALTAR_REBIRTH:
            /* ReDMCSB TIMELINE.C F0255 owns the C13 rebirth state machine
             * for live play.  An F0435-admitted C13 record is an external
             * receipt: the handoff boundary must not synthesize a rebirth
             * follow-up for it, so the dispatcher consumes it here. */
            break;
        case TIMELINE_EVENT_PLAY_SOUND:
            /* ReDMCSB SOUND.C F0064:1536-1543 produces delayed C20 only
             * with a non-negative SoundIndex and its native receipt.  Keep
             * the older generic sound path for non-save callers, but do not
             * let a malformed claimed C20 reach the emission surface.
             * In particular, F0407's C04 uses SOUND_DATA.Priority (70),
             * never a champion owner: a C11 owner encoded there is stale
             * imported data, not a second source C04. */
            if (ev.aux2 == DM1_EVENT_PLAY_SOUND &&
                ev.aux3 == DM1_ATARI_C20_RECEIPT) {
                int priority = -1;
                const int semantic = DM1_AtariSoundReceipt(ev.aux1, &priority);
                if (semantic >= 0 && ev.aux0 == semantic && ev.aux4 == priority && ev.cell == 0)
                    emit(result, EMIT_SOUND_REQUEST, semantic, ev.mapX, ev.mapY, ev.mapIndex);
                break;
            }
            if (ev.aux2 != DM1_EVENT_PLAY_SOUND ||
                (ev.aux0 >= 0 && ev.aux1 == 0 && ev.aux3 == 0 &&
                 ev.cell == 0 && ev.aux4 >= 0 && ev.aux4 <= 0xff &&
                 (ev.aux0 != ORCH_SOUND_WOODEN_THUD_PC34 ||
                  ev.aux4 == ORCH_SOUND_WOODEN_THUD_PRIORITY_PC34))) {
                emit(result, EMIT_SOUND_REQUEST, ev.aux0, ev.mapX, ev.mapY,
                     ev.mapIndex);
            }
            break;
        case TIMELINE_EVENT_CPSE_CHECK:
            /* ReDMCSB TIMELINE.C:1920-1925 dispatches C22 only inside the
             * optional copy-protection path.  Firestaff deliberately has
             * no synthetic fuzzy-sector result: a typed original C22 is
             * consumed as the NOCOPYPROTECTION build does. */
            break;
        case TIMELINE_EVENT_WATCHDOG:
            /* ReDMCSB TIMELINE.C F0256:1710-1715 re-arms C53 only as part
             * of the copy-protection watchdog.  As with C22, Firestaff
             * ships the NOCOPYPROTECTION behavior: an imported C53 receipt
             * is consumed without a host re-arm. */
            break;
        case TIMELINE_EVENT_HUNGER_THIRST: {
            /* Advance RNG deterministically + schedule next. */
            struct TimelineEvent_Compat next;
            memset(&next, 0, sizeof(next));
            next.kind = TIMELINE_EVENT_HUNGER_THIRST;
            next.fireAtTick = world->gameTick + 64;
            next.mapIndex = world->partyMapIndex;
            F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &next);
            break;
        }
        case TIMELINE_EVENT_MAGIC_LIGHT_DECAY: {
            struct LightDecayResult_Compat lr;
            memset(&lr, 0, sizeof(lr));
            if (F0864_RUNTIME_HandleLightDecay_Compat(ev.aux0, world->gameTick,
                                                      world->partyMapIndex, &lr)) {
                int newAmt;
                F0867_RUNTIME_ComputeTotalLightAmount_Compat(
                    world->magic.magicalLightAmount, lr.magicalLightAmountDelta, &newAmt);
                world->magic.magicalLightAmount = newAmt;
                if (lr.followupScheduled) {
                    /* ReDMCSB TIMELINE.C F0257:1761-1765 makes the next
                     * event another native C70. Preserve the original-save
                     * receipt so F0802 can export this source-owned chain. */
                    if (ev.aux1 == DM1_EVENT_LIGHT && ev.aux4 == 0) {
                        lr.followupEvent.aux1 = DM1_EVENT_LIGHT;
                        lr.followupEvent.aux4 = 0;
                    }
                    F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &lr.followupEvent);
                }
            }
            break;
        }
        case TIMELINE_EVENT_SPELL_TICK:
            /* Firestaff's legacy spell-tick queue kind carries the same
             * typed F0412/F0763 status receipt as STATUS_TIMEOUT.  ReDMCSB
             * has no generic C05 spell event here: F0261:1953-1999 dispatches
             * the original C71/C73/C74/C77/C78/C79 bytes directly.  Consume
             * only those already-typed payloads through that source route;
             * unknown payloads remain a no-op instead of becoming a host
             * spell effect. */
            if (!orch_spell_tick_has_typed_status_receipt_pc34_compat(&ev)) {
                break;
            }
            /* fall through */
        case TIMELINE_EVENT_STATUS_TIMEOUT: {
            struct TimelineEvent_Compat resched;
            struct TimelineEvent_Compat statusEvent;
            /* ReDMCSB TIMELINE.C F0254 consumes C12 through Priority only:
             * clear the source damage indicator in M11 and do not route its
             * undefined B/C union bytes through spell-status lifecycle. */
            if (ev.aux0 == DM1_EVENT_HIDE_DAMAGE_RECEIVED) {
                if (ev.aux4 >= 0 && ev.aux4 < CHAMPION_MAX_PARTY &&
                    world->party.champions[ev.aux4].present) {
                    emit(result, EMIT_CHAMPION_DAMAGE_HIDDEN,
                         ev.aux4, 0, 0, 0);
                }
                break;
            }
            if (ev.aux0 == DM1_EVENT_CHAMPION_SHIELD &&
                ev.aux2 == DM1_EVENT_CHAMPION_SHIELD &&
                ev.aux4 >= 0 && ev.aux4 < CHAMPION_MAX_PARTY &&
                world->party.champions[ev.aux4].present) {
                /* ReDMCSB TIMELINE.C C72:1964-1967 subtracts B.Defense
                 * from the selected champion only; do not route C72 through
                 * the host status-lifecycle aliases. */
                world->lifecycle.champions[ev.aux4].shieldDefense -= (int16_t)ev.aux1;
                break;
            }
            if (ev.aux0 == DM1_EVENT_INVISIBILITY &&
                ev.aux2 == DM1_EVENT_INVISIBILITY && ev.aux1 == 0 &&
                ev.aux4 == 0) {
                /* ReDMCSB TIMELINE.C C71:1953-1964 decrements only the
                 * party invisibility count; B/C and Priority are not a
                 * runtime input beyond F0412's required zero Priority. */
                world->magic.event71CountInvisibility--;
                (void)F0839_LIFECYCLE_HandleCounterExpiry_Compat(
                    &world->lifecycle, LIFECYCLE_STATUS_INVISIBILITY);
                break;
            }
            if (ev.aux0 == DM1_EVENT_THIEVES_EYE &&
                ev.aux2 == DM1_EVENT_THIEVES_EYE && ev.aux1 == 0 &&
                ev.aux4 == 0) {
                /* ReDMCSB TIMELINE.C C73:1972-1974 decrements only
                 * Event73Count_ThievesEye; C73 owns no B/C union arm. */
                world->magic.event73CountThievesEye--;
                (void)F0839_LIFECYCLE_HandleCounterExpiry_Compat(
                    &world->lifecycle, LIFECYCLE_STATUS_THIEVES_EYE);
                break;
            }
            if (ev.aux0 == DM1_EVENT_PARTY_SHIELD &&
                ev.aux2 == DM1_EVENT_PARTY_SHIELD && ev.aux1 > 0 &&
                ev.aux4 == 0) {
                /* ReDMCSB TIMELINE.C C74:1975-1976 subtracts the signed
                 * B.Defense from party shield. Keep both M10 mirrors in
                 * lockstep without interpreting C as another payload. */
                world->magic.partyShieldDefense -= (int16_t)ev.aux1;
                world->lifecycle.status.partyShieldDefense -= (int16_t)ev.aux1;
                break;
            }
            if (ev.aux0 == DM1_EVENT_SPELLSHIELD &&
                ev.aux2 == DM1_EVENT_SPELLSHIELD && ev.aux1 > 0 &&
                ev.aux4 == 0) {
                /* ReDMCSB TIMELINE.C C77:1985-1986 subtracts signed
                 * B.Defense from spell shield with no C union payload. */
                world->magic.spellShieldDefense -= (int16_t)ev.aux1;
                world->lifecycle.status.partySpellShieldDefense -= (int16_t)ev.aux1;
                break;
            }
            if (ev.aux0 == DM1_EVENT_FIRESHIELD &&
                ev.aux2 == DM1_EVENT_FIRESHIELD && ev.aux1 > 0 &&
                ev.aux4 == 0) {
                /* ReDMCSB TIMELINE.C C78:1988-1989 subtracts signed
                 * B.Defense from fire shield with no C union payload. */
                world->magic.fireShieldDefense -= (int16_t)ev.aux1;
                world->lifecycle.status.partyFireShieldDefense -= (int16_t)ev.aux1;
                break;
            }
            if (ev.aux0 == DM1_EVENT_FOOTPRINTS &&
                ev.aux2 == DM1_EVENT_FOOTPRINTS && ev.aux1 == 0 && ev.aux4 == 0) {
                /* ReDMCSB TIMELINE.C C79:1998-2000 decrements only count. */
                world->magic.event79CountFootprints--;
                if (world->magic.event79CountFootprints <= 0) world->magic.magicFootprintsActive = 0;
                (void)F0839_LIFECYCLE_HandleCounterExpiry_Compat(&world->lifecycle, LIFECYCLE_STATUS_FOOTPRINTS);
                break;
            }
            int statusKind = orch_normalize_status_timeout_aux0_pc34_compat(ev.aux0);
            int statusDefense =
                orch_status_timeout_defense_pc34_compat(&ev, statusKind);
            memset(&resched, 0, sizeof(resched));
            statusEvent = ev;
            statusEvent.aux0 = statusKind;
            statusEvent.aux1 = statusDefense;
            if (statusKind == LIFECYCLE_STATUS_POISON) {
                if (ev.aux0 == DM1_EVENT_POISON_CHAMPION &&
                    ev.aux2 == DM1_EVENT_POISON_CHAMPION) {
                    int target = ev.aux4;
                    if (target >= 0 && target < CHAMPION_MAX_PARTY) {
                        /* TIMELINE.C:1991-1994 predecrements before F0322;
                         * each sting remains its own native byte-counted chain. */
                        world->lifecycle.champions[target].poisonEventCount--;
                        (void)F0322_ORCH_PoisonChampionWithContext_Compat(
                            world, target, (uint16_t)ev.aux1, result, context);
                        orch_refresh_native_poison_marker_compat(world, target);
                    }
                    break;
                }
                int championIndex = statusEvent.aux4;
                if (championIndex >= 0 && championIndex < CHAMPION_MAX_PARTY) {
                    if (F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                            &world->lifecycle, &statusEvent, championIndex,
                            &resched)) {
                        int damage = resched.aux3;
                        struct ChampionState_Compat* champ =
                            &world->party.champions[championIndex];
                        if (champ->present && champ->hp.current > 0) {
                            if (damage < 0) damage = 0;
                            if (damage > (int)champ->hp.current) {
                                damage = (int)champ->hp.current;
                            }
                            champ->hp.current =
                                (unsigned short)((int)champ->hp.current - damage);
                            if (damage > 0) {
                                /* ReDMCSB TIMELINE.C C75 calls CHAMPION.C
                                 * F0322 for this poison hit. M10 owns the
                                 * HP write above; M11 consumes this existing
                                 * live-damage signal for its panel overlay.
                                 * C75 owns neither a wound mask nor a display
                                 * cell, so those optional payloads are zero. */
                                emit(result,
                                     EMIT_CHAMPION_DAMAGED,
                                     championIndex,
                                     0,
                                     damage,
                                     0);
                            }
                            if (resched.kind == TIMELINE_EVENT_STATUS_TIMEOUT &&
                                    resched.aux0 == LIFECYCLE_STATUS_POISON &&
                                    resched.aux1 > 0) {
                                champ->poisonDose = (unsigned short)resched.aux1;
                            } else {
                                champ->poisonDose = 0;
                            }
                        }
                        if (resched.kind != TIMELINE_EVENT_INVALID) {
                            if (ev.aux0 == DM1_EVENT_POISON_CHAMPION &&
                                ev.aux2 == DM1_EVENT_POISON_CHAMPION) {
                                /* ReDMCSB CHAMPION.C F0322:1954-1960
                                 * requeues native C75 on the party's
                                 * current map with Attack-1. Preserve the
                                 * original-save receipt for native export. */
                                resched.mapIndex = world->partyMapIndex;
                                resched.aux0 = DM1_EVENT_POISON_CHAMPION;
                                resched.aux2 = DM1_EVENT_POISON_CHAMPION;
                                resched.aux4 = championIndex;
                            }
                            (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &resched);
                        }
                    }
                }
            } else if (statusKind == LIFECYCLE_STATUS_INVISIBILITY) {
                /* ReDMCSB TIMELINE.C C71 lines 1953-1962 decrements
                 * G0407_s_Party.Event71Count_Invisibility. */
                world->magic.event71CountInvisibility--;
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            } else if (statusKind == LIFECYCLE_STATUS_THIEVES_EYE) {
                /* ReDMCSB TIMELINE.C C73 lines 1973-1974. */
                world->magic.event73CountThievesEye--;
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            } else if (statusKind == LIFECYCLE_STATUS_PARTY_SHIELD) {
                /* ReDMCSB TIMELINE.C C74 lines 1975-1976 subtracts
                 * the event defense from G0407_s_Party.ShieldDefense. */
                world->magic.partyShieldDefense -= statusDefense;
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            } else if (statusKind == LIFECYCLE_STATUS_SPELL_SHIELD) {
                /* ReDMCSB TIMELINE.C C77 lines 1985-1986 subtracts the
                 * event defense from G0407_s_Party.SpellShieldDefense. */
                world->magic.spellShieldDefense -= statusDefense;
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            } else if (statusKind == LIFECYCLE_STATUS_FIRE_SHIELD) {
                /* ReDMCSB TIMELINE.C C78 lines 1988-1989 subtracts the
                 * event defense from G0407_s_Party.FireShieldDefense. */
                world->magic.fireShieldDefense -= statusDefense;
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            } else if (statusKind == LIFECYCLE_STATUS_FOOTPRINTS) {
                /* ReDMCSB TIMELINE.C C79 lines 1998-1999. */
                world->magic.event79CountFootprints--;
                if (world->magic.event79CountFootprints <= 0) {
                    world->magic.magicFootprintsActive = 0;
                }
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            } else {
                F0835_LIFECYCLE_HandleStatusExpiry_Compat(
                    &world->lifecycle, &statusEvent, statusDefense, &resched);
            }
            break;
        }
        case TIMELINE_EVENT_REMOVE_FLUXCAGE: {
            struct FluxcageRemoveInput_Compat in;
            struct FluxcageRemoveResult_Compat out;
            unsigned short sourceThing;

            /* ReDMCSB TIMELINE.C F0261:1906-1916 removes C24's exact
             * C15 slot only while G0302_B_GameWon is false, then marks
             * the source record unused. An unbound C24 is not allowed to
             * consume a host-only explosion. */
            if (world->gameWon ||
                !orch_c24_find_fluxcage_thing_compat(world, &ev,
                                                      &sourceThing)) {
                break;
            }
            memset(&in, 0, sizeof(in));
            memset(&out, 0, sizeof(out));
            in.explosionSlotIndex = ev.aux0;
            in.mapIndex = ev.mapIndex;
            in.mapX = ev.mapX;
            in.mapY = ev.mapY;
            if (F0868_RUNTIME_HandleRemoveFluxcage_Compat(
                    &in, &world->explosions, &out) && out.removed) {
                if (!orch_unlink_thing_from_square_compat(
                        world, ev.mapIndex, ev.mapX, ev.mapY, sourceThing)) {
                    break;
                }
                (void)orch_set_next_thing_compat(world->things, sourceThing,
                                                  THING_NONE);
            }
            break;
        }
        case TIMELINE_EVENT_GROUP_GENERATOR:
            if (ev.aux0 == GENERATOR_EVENT_AUX0_REENABLE) {
                (void)orch_reenable_generator_sensor_on_square_compat(
                    world->dungeon, world->things, ev.mapIndex, ev.mapX, ev.mapY);
            } else {
                /* ReDMCSB TIMELINE.C:964-977: audible C006 generator
                 * requests M560_SOUND_BUZZ after F0185 generation. */
                (void)orch_handle_group_generator_trigger_runtime_compat(world, &ev, result);
            }
            break;
        case TIMELINE_EVENT_MOVE_GROUP_SILENT:
        case TIMELINE_EVENT_MOVE_GROUP_AUDIBLE:
            (void)orch_handle_deferred_group_move_event_compat(
                world, &ev, result, 0, context);
            break;
        case TIMELINE_EVENT_SQUARE_STATE:
            (void)orch_dispatch_square_state_event_compat(world, &ev, result, context);
            break;
        case TIMELINE_EVENT_MOVE_TIMER:
            break;
        case TIMELINE_EVENT_SENSOR_DELAYED:
            if (ev.aux0 == DM1_EVENT_DOOR) {
                int resolvedEffect = -1;
                struct TimelineEvent_Compat animEvent;
                int doorEffect = ev.aux1;
                if (F0714_DOOR_ResolveAnimationEffect_Compat(
                        world->dungeon, ev.mapIndex, ev.mapX, ev.mapY,
                        doorEffect, &resolvedEffect, NULL) &&
                    F0713_DOOR_BuildAnimationEvent_Compat(
                        ev.mapIndex, ev.mapX, ev.mapY, resolvedEffect,
                        ev.fireAtTick, &animEvent)) {
                    (void)F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(world, &animEvent);
                }
            } else {
                (void)orch_dispatch_square_state_event_compat(
                    world, &ev, result, context);
            }
            break;
        case TIMELINE_EVENT_CREATURE_TICK:
            (void)orch_handle_creature_tick_group_move_compat(world, &ev, result, context);
            break;
        case TIMELINE_EVENT_CREATURE_REACTION:
            {
                DM1_GroupLosDirectionAdmissionInputPc34 losInput;
                DM1_GroupLosDirectionAdmissionReceiptPc34 losReceipt;
                int activeIndex = orch_find_active_group_state_index_compat(
                    world, ev.aux0);

                /* F0227/F0228 selects a group route for C29-C31 and C37.
                 * F0209 sends C32-C36 directly through F0179, while C38-C41
                 * consume the already-published packed ACTIVE_GROUP result;
                 * neither aspect family re-admits a LoS decision. */
                if (ev.aux2 < DM1_EVENT_REACTION_DANGER_ON_SQUARE ||
                    ev.aux2 >= DM1_EVENT_UPDATE_ASPECT_GROUP) {
                    (void)orch_handle_creature_reaction_event_compat(
                        world, &ev, result, context);
                    break;
                }
                memset(&losInput, 0, sizeof(losInput));
                memset(&losReceipt, 0, sizeof(losReceipt));
                if (activeIndex < 0 ||
                    activeIndex >= world->pc34ActiveGroupSourceCount) {
                    break;
                }
                losInput.things = world->things;
                losInput.groupIndex = ev.aux0;
                losInput.activeGroup = &world->creatureAI[activeIndex];
                losInput.activeDirections =
                    world->pc34ActiveGroupDirections[activeIndex];
                losInput.event = &ev;
                losInput.partyMapIndex = world->partyMapIndex;
                losInput.partyMapX = world->party.mapX;
                losInput.partyMapY = world->party.mapY;
                losInput.rng = &world->masterRng;
                if (dm1_v1_group_los_direction_admit_f0227_f0228_pc34(
                        &losInput, &losReceipt) && losReceipt.valid) {
                    (void)orch_handle_creature_reaction_event_compat(
                        world, &ev, result, context);
                }
            }
            break;
        case TIMELINE_EVENT_PROJECTILE_MOVE:
            /* ReDMCSB PROJEXPL.C F0219: C48/C49 events advance one
             * projectile, update its cell/square/energy, then schedule the
             * next move if it still exists.  Full impact side effects remain
             * in the dedicated projectile/M11 paths; this dispatcher closes
             * the old no-op gap for live flight/reschedule. */
            handlerSucceeded = orch_handle_projectile_move_event_compat(world, &ev, result, context);
            break;
        case TIMELINE_EVENT_EXPLOSION_ADVANCE:
            /* ReDMCSB PROJEXPL.C F0220: event 25 advances or removes one
             * explosion and reschedules persistent clouds/smoke. */
            (void)orch_handle_explosion_advance_event_compat(world, &ev, result);
            break;
        default:
            /* v1 accepts these events as a no-op state-advance: the
             * event was popped (queue shrinks) but we do not yet run
             * the full handler. Determinism is preserved because no
             * RNG/hidden state is touched. */
            break;
        }
        if (native && world->pc34NativeTimelineFault) {
            memset(&world->pc34CurrentProjectileEvent, 0, sizeof(world->pc34CurrentProjectileEvent));
            return -1;
        }
        if (native && ev.kind == TIMELINE_EVENT_PROJECTILE_MOVE && handlerSucceeded <= 0) {
            int owner = initialCurrent.projectileIndex;
            if (handlerSucceeded == -1 &&
                orch_current_projectile_checkpoint_matches_pc34(world, owner) &&
                !memcmp(&world->timeline, &afterPop, sizeof(afterPop)) &&
                !memcmp(world->things->rawThingData[THING_TYPE_PROJECTILE] + (size_t)owner * 8u,
                        initialCurrent.acceptedRaw, 8u) &&
                !memcmp(&world->projectiles.entries[owner], &initialCurrent.acceptedLive,
                        sizeof(initialCurrent.acceptedLive))) {
                /* F0164/F0163 rolled back their exact writes; no impact
                 * producer committed. Restore C4, EVENT and free history too. */
                world->timeline = beforePop;
                world->masterRng = rngBefore;
                world->pc34M10ProjectileDispatchMask = dispatchMaskBefore;
                world->pc34M10ProjectileDispatchTick = dispatchTickBefore;
                memset(&world->pc34CurrentProjectileEvent, 0, sizeof(world->pc34CurrentProjectileEvent));
                --dispatched;
                break;
            }
            /* An incomplete source transition is terminal. Never report a
             * successful pop and resume with a missing owner or compact queue. */
            world->pc34NativeTimelineFault = 1;
            memset(&world->pc34CurrentProjectileEvent, 0, sizeof(world->pc34CurrentProjectileEvent));
            return -1;
        }
        /* F0261 owns the copied current EVENT for this handler only, even
         * when transport or an unsupported producer stops this pass. */
        memset(&world->pc34CurrentProjectileEvent, 0, sizeof(world->pc34CurrentProjectileEvent));
        if (native && !handlerSucceeded) break;
        /* TIMELINE F0261 returns to GAMELOOP when party transport needs
         * F0003. Do not process another old-map event before that owner. */
        if (world->newPartyMapIndex >= 0 &&
            world->newPartyMapIndex != world->partyMapIndex) break;
        if (dispatched >
            F0720c_TIMELINE_GetCapacity_Compat(&world->timeline) * 2)
            break; /* safety */
    }
    return dispatched;
}

int F0887_ORCH_DispatchTimelineEvents_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* result)
{
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(world, result, NULL);
}

void F0889_ORCH_ApplyPendingDamage_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result)
{
    int i, alive = 0;
    if (!world) return;
    (void)result;
    /* ReDMCSB CHAMPION.C F0320:1720-1727 loops over all champions after
     * the timeline pass. Each entry is a total of every F0321 call made
     * during this tick, with wounds ORed before HP is reduced. */
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        struct CombatResult_Compat* pending = &world->pendingChampionCombat[i];
        int targetCell = -1;
        int killed = 0;
        if (pending->damageApplied <= 0) continue;
        (void)orch_read_pending_damage_receipt_compat(
            world->pendingChampionCombatTargetReceipt[i], NULL, &targetCell);
        if (world->party.champions[i].present) {
            int hpBefore = world->party.champions[i].hp.current;
            F0737_COMBAT_ApplyDamageToChampion_Compat(
                pending, &world->party.champions[i], &killed);
            if (pending->poisonAttackPending > 0) {
                world->party.champions[i].poisonDose +=
                    (unsigned short)pending->poisonAttackPending;
            }
            emit(result,
                 world->pendingChampionCombatTargetReceipt[i] & ORCH_PENDING_DAMAGE_NO_SOUND_PC34
                     ? EMIT_CHAMPION_DAMAGED_SILENT : EMIT_CHAMPION_DAMAGED,
                 i, targetCell,
                 pending->damageApplied, pending->woundMaskAdded);
            if (killed) emit(result, EMIT_CHAMPION_DOWN, i, 0, 0, 0);
            {
                DM1RuntimeEventReceipt_Compat receipt;
                memset(&receipt, 0, sizeof(receipt));
                receipt.kind = DM1_RUNTIME_EVENT_CHAMPION_DAMAGED;
                receipt.mapIndex = world->party.mapIndex;
                receipt.groupIndex = -1;
                receipt.creatureIndex = -1;
                receipt.creatureType = -1;
                receipt.championIndex = i;
                receipt.outcome = pending->outcome;
                receipt.damage = pending->damageApplied;
                receipt.hpBefore = hpBefore;
                receipt.hpAfter = world->party.champions[i].hp.current;
                receipt.fromX = world->party.mapX;
                receipt.fromY = world->party.mapY;
                receipt.toX = world->party.mapX;
                receipt.toY = world->party.mapY;
                DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
            }
        }
        memset(pending, 0, sizeof(*pending));
        world->pendingChampionCombatTargetReceipt[i] = 0;
    }

    /* Compatibility for pre-DM1-008 producers that still publish one
     * active-champion result instead of the F0321-shaped staging buffer. */
    if (world->pendingCombat.damageApplied > 0 && world->party.championCount > 0) {
        int idx = world->party.activeChampionIndex;
        int targetCell = -1;
        int hasTargetReceipt = orch_read_pending_damage_receipt_compat(
            world->pendingCombatTargetReceipt, &idx, &targetCell);
        /* ReDMCSB GROUP.C F0207 selects the defender before F0230/F0321.
         * Preserve that concrete receipt.  Old producers without a receipt
         * retain the active-champion behavior until they migrate. */
        if (hasTargetReceipt) {
            (void)targetCell; /* retained in state/serialization for M11 receipt use */
        }
        if (idx >= 0 && idx < CHAMPION_MAX_PARTY) {
            int killed = 0;
            int hpBefore = world->party.champions[idx].hp.current;
            F0737_COMBAT_ApplyDamageToChampion_Compat(
                &world->pendingCombat, &world->party.champions[idx], &killed);
            if (world->pendingCombat.poisonAttackPending > 0) {
                world->party.champions[idx].poisonDose +=
                    (unsigned short)world->pendingCombat.poisonAttackPending;
            }
            emit(result, EMIT_CHAMPION_DAMAGED, idx, targetCell,
                 world->pendingCombat.damageApplied,
                 world->pendingCombat.woundMaskAdded);
            if (killed) emit(result, EMIT_CHAMPION_DOWN, idx, 0, 0, 0);
            {
                DM1RuntimeEventReceipt_Compat receipt;
                memset(&receipt, 0, sizeof(receipt));
                receipt.kind = DM1_RUNTIME_EVENT_CHAMPION_DAMAGED;
                receipt.mapIndex = world->party.mapIndex;
                receipt.groupIndex = -1;
                receipt.creatureIndex = -1;
                receipt.creatureType = -1;
                receipt.championIndex = idx;
                receipt.outcome = world->pendingCombat.outcome;
                receipt.damage = world->pendingCombat.damageApplied;
                receipt.hpBefore = hpBefore;
                receipt.hpAfter = world->party.champions[idx].hp.current;
                receipt.fromX = world->party.mapX;
                receipt.fromY = world->party.mapY;
                receipt.toX = world->party.mapX;
                receipt.toY = world->party.mapY;
                DM1_RuntimeEventReceiptPublish_Compat(world, &receipt);
            }
        }
        memset(&world->pendingCombat, 0, sizeof(world->pendingCombat));
        world->pendingCombatTargetReceipt = 0;
    }
    for (i = 0; i < CHAMPION_MAX_PARTY; i++) {
        if (world->party.champions[i].present &&
            world->party.champions[i].hp.current > 0) alive++;
    }
    if (world->party.championCount > 0 && alive == 0) {
        world->partyDead = 1;
    }
}

void F0890_ORCH_ApplyPeriodicEffects_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* result)
{
    (void)result;
    if (!world) return;
    /* ReDMCSB GAMELOOP.C:150-155 decrements movement locks once per tick. */
    if (world->disabledMovementTicks > 0) world->disabledMovementTicks--;
    if (world->projectileDisabledMovementTicks > 0) world->projectileDisabledMovementTicks--;
    if (world->freezeLifeTicks > 0) world->freezeLifeTicks--;
    /* ReDMCSB MAIN.C decrements PARTY.FreezeLifeTicks. Keep the M10 magic
     * mirror on that saved-runtime owner rather than letting a resumed save
     * retain a stale value after its first periodic tick. */
    world->magic.freezeLifeTicks = world->freezeLifeTicks;
    /* ReDMCSB: GAMELOOP.C lines 124-126 increments G0313_ul_GameTime,
     * then calls PANEL.C F0338 lines 434-473 when !(GameTime & 511).
     * F0338 scans party action/ready hands for charged torch weapons and
     * decrements ChargeCount, clearing DoNotDiscard when the torch burns out.
     */
    if (((uint32_t)world->gameTick & ORCH_TORCH_DECAY_TICK_MASK_PC34) == 0u) {
        (void)orch_decrease_torches_light_power_f0338_compat(world);
    }
    world->lifecycle.gameTime = world->gameTick;
}

int F0887_ORCH_CommitPartyMapEntryWithContext_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* result,
    const DM1RuntimeContext_Compat* context)
{
    if (!world || !result || world->partyMapIndex != world->party.mapIndex)
        return 0;
    /* GAMELOOP:61 calls the same F0267 kernel with no source square:
     * resolve environment/rotation/audio before scent and destination F0276. */
    {
        int committed = orch_f0267_party_environment_compat(world,
            world->partyMapIndex, -1, 0, result, context);
        /* GAMELOOP:62 clears G0327 unconditionally after entry F0267;
         * only a later F0261 request owns another pre-timeline handoff. */
        world->newPartyMapIndex = -1;
        return committed;
    }
}

int F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* outResult,
    void (*timelinePrelude)(void*),
    void (*afterPendingDamage)(void*), void* phaseContext,
    const DM1RuntimeContext_Compat* context)
{
    int mapTransitions;

    if (!world || !outResult || !orch_native_input_boundary_ready_pc34(world)) return ORCH_FAIL;

    outResult->preTick = world->gameTick;

    /* The public boundary is the OPEN input phase, a cyclic rotation of
     * GAMELOOP.C. F0380 has just set StopWaiting at time T; F0261(T)
     * sees that command's final square before GameTime becomes T+1. */
    mapTransitions = 0;
    do {
        if (world->newPartyMapIndex != -1) {
            if (world->newPartyMapIndex == world->partyMapIndex) {
                /* F0435 restores a current-map anchor, not a newly entered
                 * map.  Its authenticated ACTIVE_GROUP/timeline state stays
                 * intact until an actual F0003 handoff occurs. */
                world->newPartyMapIndex = -1;
            } else if (!F0003_WORLD_TransitionPartyMapWithResult_Compat(
                           world, world->newPartyMapIndex, outResult)) {
                return ORCH_FAIL;
            } else {
                if (!F0887_ORCH_CommitPartyMapEntryWithContext_Compat(
                        world, outResult, context))
                    return ORCH_FAIL;
            }
            mapTransitions++;
        }
        if (timelinePrelude) timelinePrelude(phaseContext);
        if (F0887_ORCH_DispatchTimelineEventsWithContext_Compat(world, outResult, context) < 0)
            return ORCH_FAIL;
        if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
            world->newPartyMapIndex == -1) {
            struct DM1_Event_V1 source;
            struct TimelineEvent_Compat pending;
            int physical;
            if (!orch_native_input_boundary_ready_pc34(world) ||
                !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline)) return ORCH_FAIL;
            if (F0735_TIMELINE_NativePeek_Compat(&world->timeline, &physical, &source, &pending) &&
                pending.fireAtTick <= world->gameTick) return ORCH_FAIL;
        }
    } while (world->newPartyMapIndex != -1 &&
             mapTransitions < ORCH_MAX_MAP_TRANSITIONS_PER_TICK);

    /* GAMELOOP.C:114-115: source pending audio precedes F0320 and time. */
    if (context && context->sourceSoundRuntime &&
        context->sourceSoundRuntime->flushPending &&
        !context->sourceSoundRuntime->flushPending(context->sourceSoundRuntime->user, world))
        return ORCH_FAIL;

    /* Step 4: apply pending damage */
    F0889_ORCH_ApplyPendingDamage_Compat(world, outResult);
    /* F0320 calls F0319 before GameTime++. Its inventory/bones drops
     * can enqueue F0272 events at this same T, but F0261 has finished:
     * never redispatch those newly created events in this End. */
    if (afterPendingDamage) afterPendingDamage(phaseContext);
    if (!orch_native_input_boundary_ready_pc34(world)) return ORCH_FAIL;

    /* Step 5: party dead? */
    if (world->partyDead) {
        emit(outResult, EMIT_PARTY_DEAD, 0, 0, 0, 0);
        outResult->postTick = world->gameTick;
        F0891_ORCH_WorldHash_Compat(world, &outResult->worldHashPost);
        return ORCH_PARTY_DEAD;
    }
    if (world->gameWon) {
        emit(outResult, EMIT_GAME_WON, 0, 0, 0, 0);
        outResult->postTick = world->gameTick;
        F0891_ORCH_WorldHash_Compat(world, &outResult->worldHashPost);
        return ORCH_GAME_WON;
    }

    /* Step 6: advance the one source GameTime. Native pool bookkeeping
     * mirrors that clock; never update only the compact adapter's field. */
    if (F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
        (world->timeline.nowTick != world->gameTick ||
         !orch_plan_native_nonprojectile_c14_compat(world, &world->timeline) ||
         !F0724_TIMELINE_Tick_Compat(&world->timeline, 1u))) return ORCH_FAIL;
    world->gameTick++;
    outResult->postTick = world->gameTick;

    /* Step 7: periodic effects */
    F0890_ORCH_ApplyPeriodicEffects_Compat(world, outResult);

    /* Step 8: compute world hash */
    F0891_ORCH_WorldHash_Compat(world, &outResult->worldHashPost);

    return ORCH_OK;
}

int F0884_ORCH_EndSourceInputPhaseWithPrelude_Compat(
    struct GameWorld_Compat* world, struct TickResult_Compat* outResult,
    void (*timelinePrelude)(void*), void (*afterPendingDamage)(void*), void* phaseContext)
{
    return F0884_ORCH_EndSourceInputPhaseWithContext_Compat(world, outResult,
        timelinePrelude, afterPendingDamage, phaseContext, NULL);
}

int F0884_ORCH_EndSourceInputPhase_Compat(
    struct GameWorld_Compat* world,
    struct TickResult_Compat* outResult)
{
    return F0884_ORCH_EndSourceInputPhaseWithPrelude_Compat(
        world, outResult, NULL, NULL, NULL);
}

int F0888_ORCH_ApplyPlayerInput_Compat(struct GameWorld_Compat* world,
    const struct TickInput_Compat* input, struct TickResult_Compat* result)
{ return orch_apply_player_input_internal(world, input, result, 0); }
int F0888_ORCH_ApplyPlayerInputForSourceMeleePc34_Compat(
    struct GameWorld_Compat* world, const struct TickInput_Compat* input,
    struct TickResult_Compat* result)
{ return orch_apply_player_input_internal(world, input, result, 1); }

int F0884_ORCH_ApplySourceFrameCommand_Compat(
    struct GameWorld_Compat* world, const struct TickInput_Compat* input,
    struct TickResult_Compat* result)
{ return F0884_ORCH_ApplySourceFrameCommandWithSourceMeleePc34_Compat(world, input, result, 0); }

int F0884_ORCH_ApplySourceFrameCommandWithSourceMeleePc34_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    struct TickResult_Compat* outResult,
    const DM1SourceMeleeCommandContextPc34* context)
{
    if (outResult) memset(&outResult->closedDoorMelee, 0, sizeof(outResult->closedDoorMelee));
    if (!world || !input || !outResult || !orch_native_input_boundary_ready_pc34(world)) return ORCH_FAIL;
    outResult->preTick = world->gameTick;
    outResult->postTick = world->gameTick;
    if (world->partyDead) return ORCH_PARTY_DEAD;
    if (world->gameWon) return ORCH_GAME_WON;
    if (input->command != CMD_NONE) {
        orch_apply_player_input_internal(world, input, outResult,
            context && context->pc34ProgramAdmitted);
        orch_f0330_schedule_action_disabled_emissions_compat(world, outResult);
    }
    /* F0272 only queues; the StopWaiting owner decides when F0261 runs. */
    outResult->postTick = world->gameTick;
    F0891_ORCH_WorldHash_Compat(world, &outResult->worldHashPost);
    return world->partyDead ? ORCH_PARTY_DEAD :
        world->gameWon ? ORCH_GAME_WON : ORCH_OK;
}

int F0884_ORCH_AdvanceOneTick_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* input,
    struct TickResult_Compat* outResult)
{
    uint32_t i;
    int rc;
    if (!world || !input || !outResult || !orch_native_input_boundary_ready_pc34(world)) return ORCH_FAIL;
    for (i = 0; i < input->forcedRngAdvance; ++i)
        (void)F0731_COMBAT_RngNextRaw_Compat(&world->masterRng);
    memset(outResult, 0, sizeof(*outResult));
    outResult->preTick = world->gameTick;
    rc = F0884_ORCH_ApplySourceFrameCommand_Compat(world, input, outResult);
    if (rc != ORCH_OK) return rc;
    return F0884_ORCH_EndSourceInputPhase_Compat(world, outResult);
}

int F0885_ORCH_RunNTicks_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* inputs,
    int tickCount,
    struct TickStreamRecord_Compat* outRecords,
    uint32_t* outFinalHash)
{
    int executed = 0;
    int i;
    struct TickResult_Compat tr;
    if (!world || !inputs || tickCount < 0) return 0;
    for (i = 0; i < tickCount; i++) {
        int rc = F0884_ORCH_AdvanceOneTick_Compat(world, &inputs[i], &tr);
        if (outRecords) {
            memset(&outRecords[i], 0, sizeof(outRecords[i]));
            outRecords[i].input = inputs[i];
            outRecords[i].worldHashPost = tr.worldHashPost;
            outRecords[i].emissionCount =
                (uint16_t)(tr.emissionCount < 0 ? 0 : tr.emissionCount);
        }
        executed++;
        if (rc == ORCH_PARTY_DEAD || rc == ORCH_GAME_WON) break;
        if (rc == ORCH_FAIL) break;
    }
    if (outFinalHash) {
        uint32_t h = 0;
        F0891_ORCH_WorldHash_Compat(world, &h);
        *outFinalHash = h;
    }
    return executed;
}

int F0886_ORCH_RunUntilCondition_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* inputs,
    int maxTicks,
    int (*condition)(const struct GameWorld_Compat*),
    struct TickStreamRecord_Compat* outRecords,
    uint32_t* outFinalHash)
{
    int executed = 0;
    int i;
    struct TickResult_Compat tr;
    if (!world || !inputs || maxTicks < 0 || !condition) return 0;
    for (i = 0; i < maxTicks; i++) {
        int rc = F0884_ORCH_AdvanceOneTick_Compat(world, &inputs[i], &tr);
        if (outRecords) {
            memset(&outRecords[i], 0, sizeof(outRecords[i]));
            outRecords[i].input = inputs[i];
            outRecords[i].worldHashPost = tr.worldHashPost;
            outRecords[i].emissionCount =
                (uint16_t)(tr.emissionCount < 0 ? 0 : tr.emissionCount);
        }
        executed++;
        if (rc == ORCH_PARTY_DEAD || rc == ORCH_GAME_WON) break;
        if (rc == ORCH_FAIL) break;
        if (condition(world)) break;
    }
    if (outFinalHash) {
        uint32_t h = 0;
        F0891_ORCH_WorldHash_Compat(world, &h);
        *outFinalHash = h;
    }
    return executed;
}

/* ================================================================
 *  Group E — Headless driver primitives
 * ================================================================ */

int F0894_DRIVER_LoadTickStream_Compat(
    const char* path,
    struct TickInput_Compat** outInputs,
    int* outCount)
{
    FILE* f;
    char line[256];
    int cap = 64, cnt = 0;
    struct TickInput_Compat* arr;

    if (!path || !outInputs || !outCount) return 0;
    f = fopen(path, "r");
    if (!f) return 0;
    arr = (struct TickInput_Compat*)calloc((size_t)cap, sizeof(*arr));
    if (!arr) { fclose(f); return 0; }

    while (fgets(line, sizeof line, f)) {
        unsigned tick, cmd, a1, a2;
        /* Skip comments / blanks */
        char* s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s == '#' || *s == '\n' || *s == '\0') continue;
        if (sscanf(s, "%x %x %x %x", &tick, &cmd, &a1, &a2) != 4) continue;
        if (cnt == cap) {
            struct TickInput_Compat* na;
            cap *= 2;
            na = (struct TickInput_Compat*)realloc(arr, (size_t)cap * sizeof(*arr));
            if (!na) { free(arr); fclose(f); return 0; }
            arr = na;
        }
        memset(&arr[cnt], 0, sizeof(arr[cnt]));
        arr[cnt].tick = tick;
        arr[cnt].command = (uint8_t)(cmd & 0xFF);
        arr[cnt].commandArg1 = (uint8_t)(a1 & 0xFF);
        arr[cnt].commandArg2 = (uint8_t)(a2 & 0xFF);
        cnt++;
    }
    fclose(f);
    *outInputs = arr;
    *outCount = cnt;
    return 1;
}

int F0895_DRIVER_RunStream_Compat(
    struct GameWorld_Compat* world,
    const struct TickInput_Compat* inputs,
    int inputCount,
    struct TickStreamRecord_Compat* outRecords,
    uint32_t* outFinalHash)
{
    return F0885_ORCH_RunNTicks_Compat(world, inputs, inputCount, outRecords, outFinalHash);
}

void F0896_DRIVER_WriteSummary_Compat(
    const struct GameWorld_Compat* world,
    uint32_t finalHash,
    int ticksRun,
    FILE* outFile)
{
    int alive = 0;
    int i;
    if (!world || !outFile) return;
    for (i = 0; i < CHAMPION_MAX_PARTY; i++) {
        if (world->party.champions[i].present &&
            world->party.champions[i].hp.current > 0) alive++;
    }
    fprintf(outFile, "ReDMCSB headless summary\n");
    fprintf(outFile, "ticks_run: %d\n", ticksRun);
    fprintf(outFile, "final_hash: 0x%08X\n", finalHash);
    fprintf(outFile, "game_tick: %u\n", (unsigned)world->gameTick);
    fprintf(outFile, "champions_alive: %d\n", alive);
    fprintf(outFile, "party_map_index: %d\n", (int)world->partyMapIndex);
    fprintf(outFile, "party_x: %d\n", world->party.mapX);
    fprintf(outFile, "party_y: %d\n", world->party.mapY);
    fprintf(outFile, "party_dir: %d\n", world->party.direction);
    fprintf(outFile, "party_dead: %d\n", (int)world->partyDead);
    fprintf(outFile, "game_won: %d\n", (int)world->gameWon);
    fprintf(outFile, "rng_seed: 0x%08X\n", (unsigned)world->masterRng.seed);
    fprintf(outFile, "dungeon_fingerprint: 0x%08X\n", (unsigned)world->dungeonFingerprint);
}

int F0064_ORCH_RequestSourceSoundWithContext_Compat(
    struct GameWorld_Compat* world, int soundIndex, int mode,
    int sourceMapIndex, int sourceX, int sourceY,
    struct TickResult_Compat* result, const DM1RuntimeContext_Compat* context)
{
    DM1SourceSoundRequest_Compat request;
    if (!world || soundIndex < -1 || soundIndex >= DM1_SND_COUNT ||
        (mode != 0 && mode != 1)) return 0;
    if (soundIndex == -1) return 1;
    /* DEFS.H M029/M033 uses an eight-bit map index; only X/Y are
     * five-bit coordinates. Do not narrow valid map metadata to32 maps. */
    if (sourceMapIndex < 0 || sourceMapIndex > 255 ||
        sourceX < 0 || sourceX > 31 || sourceY < 0 || sourceY > 31)
        return 0;
    memset(&request, 0, sizeof(request));
    request.gameTick = world->gameTick;
    request.soundIndex = soundIndex; request.mode = mode;
    request.sourceMapIndex = sourceMapIndex;
    request.sourceX = sourceX; request.sourceY = sourceY;
    request.partyMapIndex = world->partyMapIndex;
    request.partyX = world->party.mapX; request.partyY = world->party.mapY;
    if (context && context->sourceSoundRuntime) {
        if (!context->sourceSoundRuntime->request ||
            !context->sourceSoundRuntime->request(context->sourceSoundRuntime->user, world, &request))
            return 0;
        return 1;
    }
    /* Unbound engine controls retain observable source requests. No caller
     * may consume a synchronous request again through a generic audio cue. */
    if (soundIndex != -1)
        emit(result, mode ? EMIT_SOUND_REQUEST : EMIT_SOUND_REQUEST_IMMEDIATE,
             soundIndex, sourceX, sourceY, sourceMapIndex);
    return 1;
}
