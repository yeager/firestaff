/* dm2_v1_spell_timer_handlers_pc34_compat.c — DM2-007 bounded spell-effect
 * timer bodies.
 *
 * Source: skproject/SKULLWIN/c_tim_proc.cpp
 */

#include "dm2_v1_spell_timer_handlers_pc34_compat.h"

#include "dm2_v1_spell.h"
#include "dm2_v1_projectile_pc34_compat.h"

#include <string.h>

static uint32_t spell_timer_pack_ticks_and_map(uint32_t tick, int map_id)
{
    return ((uint32_t)(map_id & 0xff) << 24) |
           (tick & DM2_V1_SOURCE_TIMER_TICK_MASK);
}

/* SKProject SKULLWIN/dm2data.cpp:60-64, table1d6702.  This is original
 * executable data, not a host-selected light curve. */
static const int8_t g_dm2_light_steps[16] = {
    0x00, 0x05, 0x0c, 0x18, 0x21, 0x28, 0x2e, 0x33,
    0x3b, 0x44, 0x4c, 0x52, 0x59, 0x5e, 0x61, 0x64
};

/* 0x46 DM2_PROCESS_TIMER_LIGHT (c_tim_proc.cpp:918-959).
 *
 * The original reads timer A as a signed word, looks up two entries in
 * table1d6702 indexed by |A| and |A|-1, and adds the difference to the global
 * light word ddat.savegames1.w_00.  If the decremented duration word (RG4W)
 * is non-zero it requeues type 0x46 with A=RG4W, actor=0, due tick +8.
 *
 * The source table is reproduced exactly from SKProject dm2data.cpp. */
static int dm2_v1_spell_timer_handle_light(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;
    int16_t a;
    int16_t rg4;
    int abs_a;
    int delta;

    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.light_dispatched++;
    a = timer->value_a;
    if (a == 0) {
        /* Source early-return when A == 0; still count as consumed. */
        ctx->receipt.light_adjustments++;
        return 1;
    }

    abs_a = a < 0 ? -(int)a : (int)a;
    /* c_tim_proc.cpp:932-949 indexes table1d6702 with |A| and |A|-1.
     * A value outside the 16-entry original table has no valid binding. */
    if (abs_a >= (int)(sizeof(g_dm2_light_steps) /
                       sizeof(g_dm2_light_steps[0]))) {
        return 0;
    }
    delta = (int)g_dm2_light_steps[abs_a] -
            (int)g_dm2_light_steps[abs_a - 1];
    if (a > 0) {
        delta *= 2;
    } else {
        delta = -delta;
    }
    ctx->light_level = (int16_t)(ctx->light_level + delta);
    ctx->receipt.light_adjustments++;

    rg4 = (int16_t)(a < 0 ? -(abs_a - 1) : abs_a - 1);
    ctx->light_remaining = rg4;
    if (rg4 != 0 && ctx->queue != NULL) {
        DM2_V1_SourceTimer next;
        memset(&next, 0, sizeof(next));
        next.type = DM2_V1_TIMER_LIGHT;
        next.actor = 0;
        next.value_a = rg4;
        next.ticks_and_map = spell_timer_pack_ticks_and_map(
            ctx->game_tick + DM2_V1_SPELL_TIMER_LIGHT_REQUEUE_DELAY,
            ctx->map_id);
        /* SKW_QUEUE_TIMER allocates a free slot for the next light step. */
        if (dm2_v1_source_timer_enqueue_allocated(ctx->queue, &next, NULL,
                                                   NULL) != DM2_V1_SOURCE_TIMER_OK)
            return 0;
        ctx->receipt.light_requeued++;
    }
    return 1;
}

/* 0x47 hero enchantment flag countdown (c_tim_proc.cpp:4111-4123).
 *
 * The source decrements ddat.savegames1.b_02 once per pop; when it reaches
 * zero and v1e0976 is non-zero it sets party.hero[v1e0976-1].heroflag |=
 * 0x4000.  In the original, b_02 is a refcount incremented by each aura
 * cast (c_events.cpp case 3) and decremented by each 0x47 timer pop.
 *
 * The source owner is ddat.savegames1 plus c_party::hero[].  The bounded
 * session's byte-sized DM2_ChampionRecord is not a compatible substitute:
 * c_hero::heroflag is a 16-bit word and the source writes bit 0x4000.  Keep
 * the ordered pop, but do not decrement a fabricated refcount or truncate
 * the bit into a surrogate record. */
static int dm2_v1_spell_timer_handle_hero_ench_flag(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;

    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.hero_ench_dispatched++;
    ctx->receipt.hero_state_owner_missing = 1;
    return 1;
}

/* 0x48 enchantment power decay (c_tim_proc.cpp:4129-4163).
 *
 * For every hero whose bit is set in the actor bitmask, the source subtracts
 * timer value_a from party.hero[i].ench_power and clamps at zero.  The spell
 * cast player currently emits a single-actor timer.  c_hero::ench_power is
 * a 16-bit word at offset 0x103; body_flag is a different 16-bit field at
 * 0x34.  Never use the session surrogate's byte body_flag as a proxy. */
static int dm2_v1_spell_timer_handle_ench_power(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;
    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.ench_power_dispatched++;
    ctx->receipt.hero_state_owner_missing = 1;
    return 1;
}

/* 0x4b poison tick (c_tim_proc.cpp:4165-4178).
 *
 * The source decrements party.hero[actor].poisoned, subtracts timer value_a
 * from party.hero[actor].poison, then calls DM2_PROCESS_POISON.  The
 * c_hero::poisoned and c_hero::poison fields are distinct source-owned fields.
 * The former implementation decremented the surrogate poison_value and a
 * detached context counter, neither of which is the original state. */
static int dm2_v1_spell_timer_handle_poison(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;
    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.poison_dispatched++;
    ctx->receipt.hero_state_owner_missing = 1;
    return 1;
}

/* 0x19 DM2_PROCESS_TIMER_19 / DM2_PROCESS_TIMER_CLOUD
 * (c_tim_proc.cpp:4195-4213).
 *
 * The source steps an active cloud through its DB14 record.  A reduced timer
 * without that record identity cannot truthfully recreate the cloud state. */
static int dm2_v1_spell_timer_handle_cloud(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;

    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.cloud_dispatched++;
    ctx->receipt.cloud_origin_x = (int)(int8_t)((uint16_t)timer->value_a & 0xffu);
    ctx->receipt.cloud_origin_y = (int)(int8_t)(((uint16_t)timer->value_a >> 8) & 0xffu);
    ctx->receipt.cloud_record_handle = timer->value_b;
    ctx->receipt.cloud_object_effect = -1;
    /* DM2_PROCESS_TIMER_19 advances a pre-existing DB15 record.  Source
     * timer A packs x/y; timer B is the DB15 handle, whose word@2 owns the
     * subtype and lifetime. Never reinterpret B as a second coordinate or
     * reserved as an object effect. Source: c_tim_proc.cpp:4195-4213. */
    ctx->receipt.cloud_record_creation_failed = 1;
    return 1;
}

/* Map DM2_OBJECT_EFFECT_* to a DM2 V1 projectile subtype.
 * Source: skproject/SKWIN/SkWinCore.cpp:27038-27096 (spell→OBJECT_EFFECT and
 *         c_creature.cpp projectile dispatch). */
int dm2_v1_spell_timer_object_effect_to_projectile_subtype(int object_effect)
{
    switch (object_effect) {
    case DM2_OBJECT_EFFECT_FIREBALL:
        return DM2_PROJ_SUBTYPE_MAGICAL_FIREBALL;
    case DM2_OBJECT_EFFECT_LIGHTNING:
        return DM2_PROJ_SUBTYPE_MAGICAL_LIGHTNING;
    case DM2_OBJECT_EFFECT_DISPELL:
        return DM2_PROJ_SUBTYPE_MAGICAL_DISPELL;
    case DM2_OBJECT_EFFECT_POISON_BOLT:
        return DM2_PROJ_SUBTYPE_MAGICAL_POISON_BOLT;
    case DM2_OBJECT_EFFECT_POISON_CLOUD:
        return DM2_PROJ_SUBTYPE_MAGICAL_POISON_CLOUD;
    default:
        return -1;
    }
}

/* 0x1e DM2_STEP_MISSILE (c_tim_proc.cpp:442-563).
 *
 * The source reads the DB14 flying-item record referenced by the timer and
 * either steps it or deletes it.  Its record handle, owner, direction and
 * energy are not present in this reduced timer contract, so this route must
 * not create a substitute DB14/DB10 pair. */
static int dm2_v1_spell_timer_handle_projectile(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;
    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.missile_dispatched++;
    ctx->receipt.missile_record_handle = timer->value_a;
    {
        const uint16_t packed = (uint16_t)timer->value_b;
        ctx->receipt.missile_origin_x = (int)(packed & 0x1fu);
        ctx->receipt.missile_origin_y = (int)((packed >> 5) & 0x1fu);
    }
    ctx->receipt.missile_object_effect = -1;
    ctx->receipt.missile_projectile_slot = -1;
    /* c_tim::A is the DB14 handle. c_tim::B packs x/y, direction and the
     * source energy step; the DB14 record supplies object identity. */
    return 1;
}

/* 0x5e DM2_ALLOC_NEW_CREATURE (c_tim_proc.cpp:4268-4280).
 *
 * The source creates a DB4 record through its complete allocation and CAII
 * handoff.  This reduced timer lacks the source-owned map/record context, so
 * it cannot construct a creature from a spell-effect value alone. */
static int dm2_v1_spell_timer_handle_summon(
    void *context,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    DM2_V1_SpellTimerHandlerContext *ctx =
        (DM2_V1_SpellTimerHandlerContext *)context;
    (void)source_index;
    (void)receipt;
    if (!ctx || !timer) return 0;

    ctx->receipt.summon_dispatched++;
    /* c_tim_proc.cpp:4268-4280 reads the packed target cell from value A
     * and the creature type from value B.  Do not reinterpret value B as a
     * second coordinate; that was the old reduced spell envelope. */
    ctx->receipt.summon_origin_x =
        (int)(int8_t)((uint16_t)timer->value_a & 0xffu);
    ctx->receipt.summon_origin_y =
        (int)(int8_t)(((uint16_t)timer->value_a >> 8) & 0xffu);
    ctx->receipt.summon_object_effect = (int)timer->value_b;
    ctx->receipt.summon_failed_no_data = 1;
    return 1;
}

void dm2_v1_spell_timer_handler_context_init(
    DM2_V1_SpellTimerHandlerContext *ctx,
    DM2_ChampionRecord *champions,
    int champion_count,
    DM2_V1_SourceTimerQueue *queue,
    uint32_t game_tick,
    int map_id)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
    ctx->champions = champions;
    ctx->champion_count = champion_count;
    ctx->queue = queue;
    ctx->game_tick = game_tick;
    ctx->map_id = map_id;
    ctx->receipt.valid = 1;
}

void dm2_v1_spell_timer_handler_context_init_ex(
    DM2_V1_SpellTimerHandlerContext *ctx,
    DM2_ChampionRecord *champions,
    int champion_count,
    DM2_V1_SourceTimerQueue *queue,
    uint32_t game_tick,
    int map_id,
    struct DM2_V1_RecordPoolSet *pool_set,
    struct DM2_V1_DungeonData *dungeon,
    void *caii)
{
    if (!ctx) return;
    dm2_v1_spell_timer_handler_context_init(
        ctx, champions, champion_count, queue, game_tick, map_id);
    ctx->record_pool_set = pool_set;
    ctx->dungeon = dungeon;
    ctx->caii = caii;
}

void dm2_v1_spell_timer_handlers_install(
    DM2_V1_TimerDispatcher *dispatcher,
    DM2_V1_SpellTimerHandlerContext *ctx)
{
    if (!dispatcher || !ctx) return;
    /* Do NOT overwrite dispatcher->context here.  In the live runtime the
     * dispatcher is shared between spell-effect handlers (which need ctx) and
     * other handlers (door-step, actuator, weather) that need the runtime
     * state.  Callers must set dispatcher->context to ctx explicitly when
     * spell handlers are the only consumers, or use dm2_v1_spell_timer_dispatch
     * to forward with an explicit context. */
    dispatcher->handlers[DM2_V1_TIMER_LIGHT] = dm2_v1_spell_timer_handle_light;
    dispatcher->handlers[DM2_V1_TIMER_HERO_ENCH_FLAG] =
        dm2_v1_spell_timer_handle_hero_ench_flag;
    dispatcher->handlers[DM2_V1_TIMER_ENCH_POWER] =
        dm2_v1_spell_timer_handle_ench_power;
    dispatcher->handlers[DM2_V1_TIMER_POISON] = dm2_v1_spell_timer_handle_poison;
    dispatcher->handlers[DM2_V1_TIMER_PROCESS_CLOUD] =
        dm2_v1_spell_timer_handle_cloud;
    dispatcher->handlers[DM2_V1_TIMER_STEP_MISSILE] =
        dm2_v1_spell_timer_handle_projectile;
    dispatcher->handlers[DM2_V1_TIMER_STEP_MISSILE_ALT] =
        dm2_v1_spell_timer_handle_projectile;
    dispatcher->handlers[DM2_V1_TIMER_ALLOC_NEW_CREATURE] =
        dm2_v1_spell_timer_handle_summon;
}

int dm2_v1_spell_timer_dispatch(
    DM2_V1_SpellTimerHandlerContext *ctx,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt)
{
    if (!ctx || !timer) return 0;
    switch (timer->type) {
    case DM2_V1_TIMER_LIGHT:
        return dm2_v1_spell_timer_handle_light(ctx, timer, source_index, receipt);
    case DM2_V1_TIMER_HERO_ENCH_FLAG:
        return dm2_v1_spell_timer_handle_hero_ench_flag(
            ctx, timer, source_index, receipt);
    case DM2_V1_TIMER_ENCH_POWER:
        return dm2_v1_spell_timer_handle_ench_power(
            ctx, timer, source_index, receipt);
    case DM2_V1_TIMER_POISON:
        return dm2_v1_spell_timer_handle_poison(
            ctx, timer, source_index, receipt);
    case DM2_V1_TIMER_PROCESS_CLOUD:
        return dm2_v1_spell_timer_handle_cloud(
            ctx, timer, source_index, receipt);
    case DM2_V1_TIMER_STEP_MISSILE:
    case DM2_V1_TIMER_STEP_MISSILE_ALT:
        return dm2_v1_spell_timer_handle_projectile(
            ctx, timer, source_index, receipt);
    case DM2_V1_TIMER_ALLOC_NEW_CREATURE:
        return dm2_v1_spell_timer_handle_summon(
            ctx, timer, source_index, receipt);
    default:
        return 0;
    }
}

const DM2_V1_SpellTimerHandlerReceipt *dm2_v1_spell_timer_handler_receipt(
    const DM2_V1_SpellTimerHandlerContext *ctx)
{
    if (!ctx) return NULL;
    return &ctx->receipt;
}

const char *dm2_v1_spell_timer_handlers_source_evidence(void)
{
    return
        "DM2 V1 spell-effect timer handlers — source-bound timer slice\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:918-959 DM2_PROCESS_TIMER_LIGHT\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:4111-4123 hero-flag 0x47 slice\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:4129-4163 0x48 ench_power decay\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:4165-4178 0x4b poison tick\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:4195-4213 DM2_PROCESS_TIMER_19 cloud\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:442-563 DM2_STEP_MISSILE (0x1e)\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:4268-4280 DM2_ALLOC_NEW_CREATURE (0x5e)\n"
        "Source: skproject/SKULLWIN/c_tim_proc.cpp:3980-4230 DM2_PROCEED_TIMERS\n"
        "Source: skproject/SKULLWIN/c_record.cpp:1076-1139 DM2_ALLOC_NEW_RECORD\n"
        "Source: skproject/SKULLWIN/c_record.cpp:1142-1165 DM2_ALLOC_NEW_DBITEM\n"
        "Source: skproject/SKULLWIN/c_1c9a.cpp:5772-5894 DM2_ALLOC_CAII_TO_CREATURE\n";
}
