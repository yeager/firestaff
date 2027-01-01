/* CSB actions must change the live CSB runtime, not M11's one-time DM1-shaped
 * snapshot. Synthetic dungeon records only; this is not original-media parity.
 * ReDMCSB MENU.C F0383, F0389, F0401, F0402, F0405, F0407; PROJEXPL.C F0231. */
#include "m11_game_view.h"
#include "../src/engine/m11_csb_loss.h"
#include "csb_v1_boot.h"
#include "memory_creature_ai_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ITEM = 256, GROUP = 288, MAP = 100, COLUMNS = 60, FIRST_THINGS = 80 };
enum { GHOST = 8, VORPAL_BLADE = 16, WAND = 35, DIAMOND_EDGE = 15 };

static unsigned char raw[512];
static M11_GameViewState *view;
static CSB_V1_BootProfile *boot;
static CSB_V1_DungeonData *dungeon;
static CSB_V1_Champion *champion;
static CSB_V1_RuntimeActiveGroupState *active;
static int failures;

static void check(int ok, const char *what)
{
    if (ok) return;
    fprintf(stderr, "FAIL: %s\n", what);
    ++failures;
}

static void put(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

static unsigned get(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8; }

static void teardown(void)
{
    free(view);
    free(boot);
    free(dungeon);
}

/* 7x7 corridor map, party at (3,3) facing north, group at (3,2). */
static void setup(CSB_V1_VariantId variant, int item_type, unsigned item_word,
                  int creature, uint32_t experience)
{
    struct ChampionState_Compat *mirror;
    int i;
    view = calloc(1, sizeof(*view));
    boot = calloc(1, sizeof(*boot));
    dungeon = calloc(1, sizeof(*dungeon));
    if (!view || !boot || !dungeon) exit(2);
    memset(raw, 0, sizeof(raw));
    csb_v1_runtime_init(&boot->runtime, NULL);
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = dungeon->level_heights[0] = 7;
    dungeon->level_offsets[0] = MAP;
    dungeon->square_bytes = 1;
    for (i = 0; i < 49; ++i) raw[MAP + i] = 0x20;
    raw[MAP + 3 * 7 + 2] |= 0x10;
    for (i = 4; i < 7; ++i) put(raw + COLUMNS + 2 * i, 1);
    dungeon->square_first_thing_count = 1;
    dungeon->square_first_thing_base = FIRST_THINGS;
    put(raw + FIRST_THINGS, THING_TYPE_GROUP << 10);
    dungeon->thing_data_bases[item_type] = ITEM;
    dungeon->thing_type_counts[item_type] = 1;
    dungeon->thing_data_bases[THING_TYPE_GROUP] = GROUP;
    dungeon->thing_type_counts[THING_TYPE_GROUP] = 1;
    put(raw + ITEM, THING_ENDOFLIST);
    put(raw + ITEM + 2, item_word);
    put(raw + GROUP, THING_ENDOFLIST);
    put(raw + GROUP + 2, THING_ENDOFLIST);
    raw[GROUP + 4] = (unsigned char)creature;
    raw[GROUP + 5] = 0xff;
    put(raw + GROUP + 6, 500);

    boot->variant_id = boot->runtime.variant_id = variant;
    boot->runtime.dungeon_handle = dungeon;
    boot->runtime.party_state_valid = 1;
    boot->runtime.csbwin_random_seed_valid = 1;
    boot->runtime.csbwin_random_seed = 12345;
    boot->runtime.party_state.ChampionCount = boot->runtime.champion_count = 1;
    boot->runtime.party_x = boot->runtime.party_y = 3;
    champion = &boot->runtime.party_state.Champions[0];
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) champion->Slots[i] = THING_NONE;
    champion->Slots[CSB_V1_SLOT_ACTION_HAND] = (uint16_t)(item_type << 10);
    champion->CurrentHealth = champion->MaximumHealth = 100;
    champion->CurrentStamina = champion->MaximumStamina = 1000;
    champion->CurrentMana = champion->MaximumMana = 100;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i)
        champion->Statistics[i][0] = champion->Statistics[i][1] =
            champion->Statistics[i][2] = 100;
    champion->SkillExperienceValid = 1;
    for (i = 0; i < CSB_V1_FULL_SKILL_COUNT; ++i)
        champion->SkillExperience[i] = experience;
    active = &boot->runtime.active_group_state[0];
    active->valid = 1;
    active->group_thing = THING_TYPE_GROUP << 10;
    active->map_x = 3;
    active->map_y = 2;
    active->cells = 0xff;

    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = boot;
    view->active = 1;
    view->world.party.championCount = 1;
    view->world.party.mapX = view->world.party.mapY = 3;
    mirror = &view->world.party.champions[0];
    mirror->present = 1;
    mirror->hp.current = mirror->hp.maximum = 100;
    mirror->stamina.current = mirror->stamina.maximum = 1000;
    mirror->mana.current = mirror->mana.maximum = 100;
    for (i = 0; i < CHAMPION_SLOT_COUNT; ++i) mirror->inventory[i] = THING_NONE;
    mirror->inventory[CHAMPION_SLOT_ACTION_HAND] = (unsigned short)(item_type << 10);
}

static unsigned item_charges(void) { return (get(raw + ITEM + 2) >> 10) & 15u; }

static void check_freeze_life(void)
{
    static const struct { int type; unsigned word; int ticks; } cases[] = {
        {THING_TYPE_JUNK, 42, 30}, {THING_TYPE_JUNK, 43, 125},
        {THING_TYPE_WEAPON, 5u << 10, 70}
    };
    for (unsigned i = 0; i < 3; ++i) {
        int ticks;
        setup(CSB_V1_VARIANT_AMIGA35_EN, cases[i].type, cases[i].word, GHOST, 0);
        check(M11_GameView_TriggerNonMeleeActionByIndex(view, 0, 11) == 1,
              "Freeze Life is performed");
        ticks = boot->runtime.party_state.FreezeLifeTicks;
        /* The action may run one game tick, which spends one. */
        check(ticks == cases[i].ticks || ticks == cases[i].ticks - 1,
              "Freeze Life reaches the live counter");
        if (cases[i].type == THING_TYPE_JUNK) {
            check(champion->Slots[CSB_V1_SLOT_ACTION_HAND] == THING_NONE &&
                  view->world.party.champions[0]
                      .inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE,
                  "the magical box is consumed");
        } else {
            check(item_charges() == 4, "Freeze Life spends a charge");
        }
        teardown();
    }
    setup(CSB_V1_VARIANT_ST21_EN, THING_TYPE_JUNK, 43, GHOST, 0);
    boot->runtime.party_state.FreezeLifeTicks = 150;
    check(csb_v1_runtime_action_freeze_life_f0407_pc34(&boot->runtime, 0) &&
          boot->runtime.party_state.FreezeLifeTicks == 200,
          "Freeze Life is capped at 200");
    teardown();
}

static void check_charges_and_mana(void)
{
    static const int spells[] = {20, 21, 23, 27};
    for (unsigned i = 0; i < sizeof(spells) / sizeof(spells[0]); ++i) {
        setup(spells[i] == 27 /* not on Amiga */ ?
                  CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_AMIGA35_EN,
              THING_TYPE_WEAPON, 5u << 10, GHOST,
              500u << 13);
        check(M11_GameView_TriggerNonMeleeActionByIndex(view, 0, spells[i]) == 1,
              "projectile item action is performed");
        check(item_charges() == 4, "projectile item action spends a charge");
        check(champion->CurrentMana == 99, "a master pays one mana");
        teardown();
    }
    setup(CSB_V1_VARIANT_AMIGA35_EN, THING_TYPE_WEAPON, 5u << 10, GHOST, 0);
    (void)M11_GameView_TriggerNonMeleeActionByIndex(view, 0, 20);
    check(champion->CurrentMana == 94, "a novice pays six mana");
    teardown();
}

static void check_frighten(void)
{
    static const int actions[] = {4, 8, 22, 37, 41};
    for (unsigned a = 0; a < 5; ++a) {
        int fled = 0, resisted = 0;
        for (int seed = 0; seed < 200; ++seed) {
            uint32_t before;
            int events, has_c37 = 0;
            /* Creature 16 has fear resistance 4. */
            setup(CSB_V1_VARIANT_ST21_EN, THING_TYPE_WEAPON, 5u << 10, 16, 3000);
            put(raw + GROUP + 14, 6); /* C6 attack */
            active->aspect[0] = 0x80;
            boot->runtime.csbwin_random_seed = (uint32_t)seed * 7919u + 1u;
            before = champion->SkillExperience[14];
            events = boot->runtime.timeline_queue.eventCount;
            if (csb_v1_runtime_action_frighten_f0401_pc34(
                    &boot->runtime, 0, actions[a])) {
                ++fled;
                check((get(raw + GROUP + 14) & 15u) == 5u, "the group flees");
                check(active->delay_fleeing_from_target != 0, "fear has a duration");
                check(!(active->aspect[0] & 0x80), "the attack stops");
                for (int i = 0; i < boot->runtime.timeline_queue.eventCount; ++i)
                    has_c37 |= boot->runtime.timeline_queue.events[
                        boot->runtime.timeline_queue.timeline[i]].type == 37;
                check(has_c37 && boot->runtime.timeline_queue.eventCount == events + 1,
                      "the group gets its next behavior event");
            } else {
                ++resisted;
                check((get(raw + GROUP + 14) & 15u) == 6u, "a brave group attacks on");
            }
            check(champion->SkillExperience[14] > before,
                  "Influence experience is awarded either way");
            teardown();
        }
        check(fled > 0, "the frighten action can succeed");
        check(resisted > 0, "the frighten action can fail");
    }
    /* The menu route reaches the same group and spends CONFUSE's charge. */
    setup(CSB_V1_VARIANT_AMIGA35_EN, THING_TYPE_WEAPON, 5u << 10, 16, 500u << 13);
    for (int i = 0; i < 40 && (get(raw + GROUP + 14) & 15u) != 5u; ++i)
        (void)(view->actionDisabledTicks[0] = 0,
               put(raw + ITEM + 2, 5u << 10),
               M11_GameView_TriggerNonMeleeActionByIndex(view, 0, 22));
    check((get(raw + GROUP + 14) & 15u) == 5u, "CONFUSE frightens through M11");
    check(item_charges() == 4, "CONFUSE spends a charge");
    teardown();
}

static void check_menu(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_FMTOWNS_EN
    };
    for (unsigned i = 0; i < 4; ++i) {
        unsigned char rows[3] = {0};
        /* Level 4, empty Wand: CALM, SPELLSHIELD (needs charge), HEAL. */
        setup(variants[i], THING_TYPE_WEAPON, WAND, GHOST, 3000);
        check(M11_GameView_SetActingChampion(view, 0) &&
              M11_GameView_GetActingActionIndices(view, rows) &&
              rows[0] == 37 && rows[1] == 36 && rows[2] == 255,
              "an empty Wand offers CALM and HEAL only");
        check(M11_GameView_TriggerActionRow(view, 2) == 0,
              "the blank third row does nothing");
        teardown();
        setup(variants[i], THING_TYPE_WEAPON, WAND | 1u << 10, GHOST, 3000);
        check(M11_GameView_SetActingChampion(view, 0) &&
              M11_GameView_GetActingActionIndices(view, rows) &&
              rows[0] == 37 && rows[1] == 33 && rows[2] == 36,
              "a charged Wand offers all three actions");
        teardown();
        /* G0489 gives SPELLSHIELD level 2 and HEAL level 3. */
        setup(variants[i], THING_TYPE_WEAPON, WAND | 1u << 10, GHOST, 0);
        check(M11_GameView_SetActingChampion(view, 0) &&
              M11_GameView_GetActingActionIndices(view, rows) &&
              rows[0] == 37 && rows[1] == 255 && rows[2] == 255,
              "a novice with a charged Wand only gets CALM");
        teardown();
    }
}

static int melee_damage(int weapon, int action, int creature, int *hits)
{
    int total = 0;
    *hits = 0;
    for (int seed = 0; seed < 500; ++seed) {
        int damage;
        setup(CSB_V1_VARIANT_ST21_EN, THING_TYPE_WEAPON, (unsigned)weapon,
              creature, 3000);
        boot->runtime.csbwin_random_seed = (uint32_t)seed * 7919u + 1u;
        (void)csb_v1_runtime_perform_melee_action(&boot->runtime, 0, action, NULL);
        damage = 500 - (int)get(raw + GROUP + 6);
        if (damage) ++*hits;
        total += damage;
        teardown();
    }
    return total;
}

static void check_weapons(void)
{
    int hits, special, ordinary;
    const struct CreatureBehaviorProfile_Compat *ghost =
        CREATURE_GetProfile_Compat(GHOST);
    check(ghost && (ghost->attributes & 0x40), "the ghost fixture is non-material");
    (void)melee_damage(VORPAL_BLADE, 16, GHOST, &hits);
    check(hits > 0, "the Vorpal Blade hits non-material creatures");
    (void)melee_damage(DIAMOND_EDGE, 9, GHOST, &hits);
    check(hits == 0, "another blade still misses non-material creatures");
    special = melee_damage(VORPAL_BLADE, 16, 6, &hits);
    ordinary = melee_damage(DIAMOND_EDGE, 16, 6, &hits);
    check(special > 0 && special < ordinary,
          "the Vorpal Blade is halved against material creatures");
}

static unsigned source_random(uint32_t *seed)
{
    *seed = *seed * 0xbb40e62du + 11u; /* BASE.C F0027/F0028 */
    return (*seed >> 8) & 0xffffu;
}

static void check_invoke(void)
{
    static const int subtypes[] = {
        PROJECTILE_SUBTYPE_POISON_BOLT, PROJECTILE_SUBTYPE_POISON_CLOUD,
        PROJECTILE_SUBTYPE_HARM_NON_MATERIAL, PROJECTILE_SUBTYPE_FIREBALL,
        PROJECTILE_SUBTYPE_FIREBALL, PROJECTILE_SUBTYPE_FIREBALL
    };
    unsigned seen = 0;
    for (int n = 0; n < 60; ++n) {
        uint32_t seed = (uint32_t)n * 7919u + 1u, m11;
        unsigned roll;
        setup(CSB_V1_VARIANT_ST21_EN, THING_TYPE_WEAPON, 5u << 10, GHOST,
              500u << 13);
        raw[MAP + 3 * 7 + 2] = 0x20;
        boot->runtime.csbwin_random_seed = seed;
        m11 = view->world.masterRng.seed;
        (void)source_random(&seed); /* F0407 stamina, M005_RANDOM(2) */
        (void)source_random(&seed); /* energy, M003_RANDOM(128) */
        roll = source_random(&seed) % 6u;
        check(M11_GameView_TriggerNonMeleeActionByIndex(view, 0, 27) == 1 &&
              boot->runtime.projectiles.count == 1 &&
              boot->runtime.projectiles.entries[0].projectileSubtype ==
                  subtypes[roll],
              "INVOKE picks its spell from G0349");
        check(view->world.masterRng.seed == m11,
              "INVOKE leaves M11's own stream alone");
        seen |= 1u << roll;
        teardown();
    }
    check(seen == 63u, "INVOKE reaches all six rolls");
}

/* The Amiga program has no case for these in F0407: the common tail only. */
static void check_amiga_has_no_firestaff_actions(void)
{
    static const int actions[] = {27, 35, 43}; /* INVOKE, FLUXCAGE, FUSE */
    for (unsigned i = 0; i < 3u; ++i) {
        uint32_t seed = 7919u;
        setup(CSB_V1_VARIANT_AMIGA31_MULTI, THING_TYPE_WEAPON, 5u << 10, GHOST,
              500u << 13);
        raw[MAP + 3 * 7 + 2] = 0x20;
        boot->runtime.csbwin_random_seed = seed;
        (void)source_random(&seed); /* F0407 stamina, M005_RANDOM(2) */
        (void)M11_GameView_TriggerNonMeleeActionByIndex(view, 0, actions[i]);
        check(boot->runtime.projectiles.count == 0 &&
              boot->runtime.explosions.count == 0,
              "Amiga performs no INVOKE, FLUXCAGE or FUSE");
        check(boot->runtime.csbwin_random_seed == seed,
              "Amiga only draws the stamina number for them");
        teardown();
    }
}

static void check_closed_door(void)
{
    uint32_t after[2];
    for (int breakable = 0; breakable < 2; ++breakable) {
        CSB_V1_RuntimeMeleeActionResult result = {0};
        setup(CSB_V1_VARIANT_ST21_EN, THING_TYPE_WEAPON, DIAMOND_EDGE, GHOST,
              3000);
        raw[MAP + 3 * 7 + 2] = 0x94; /* closed door */
        put(raw + FIRST_THINGS, THING_TYPE_DOOR << 10);
        dungeon->thing_data_bases[THING_TYPE_DOOR] = GROUP;
        dungeon->thing_type_counts[THING_TYPE_DOOR] = 1;
        dungeon->thing_type_counts[THING_TYPE_GROUP] = 0;
        put(raw + GROUP + 2, breakable ? 0x0100u : 0u);
        (void)csb_v1_runtime_perform_melee_action(&boot->runtime, 0, 13,
                                                  &result);
        check(result.hit_door, "the attack reaches the closed door");
        check(breakable || !result.door_destroyed,
              "an indestructible door stays closed");
        after[breakable] = boot->runtime.csbwin_random_seed;
        check(after[breakable] != 12345u, "F0312 draws for every closed door");
        teardown();
    }
    check(after[0] == after[1], "F0312 draws before the door is tested");
}

static void check_endgame(void)
{
    setup(CSB_V1_VARIANT_ST21_EN, THING_TYPE_WEAPON, WAND, GHOST, 0);
    boot->runtime.victory = 1;
    boot->runtime.endgame_delay_vblanks = 2;
    (void)M11_GameView_AdvanceIdleTick(view);
    (void)M11_GameView_AdvanceIdleTick(view);
    check(!view->gameWon, "the ending waits for the sensor's VBlanks");
    (void)M11_GameView_AdvanceIdleTick(view);
    check(view->gameWon, "the end-game sensor wins the game in the view");
    check(view->csbStVictoryStep == 0u, "F0436 starts from the dungeon page");
    for (int i = 0; i < 16; ++i)
        check(M11_GameView_AdvanceIdleTick(view) == M11_GAME_INPUT_REDRAW,
              "each VBlank of the two fades redraws");
    check(view->csbStVictoryStep == 16u &&
              M11_GameView_AdvanceIdleTick(view) == M11_GAME_INPUT_IGNORED,
          "the champion page then stays");
    check(M11_GameView_HandleInput(view, M12_MENU_INPUT_BACK) ==
              M11_GAME_INPUT_RETURN_TO_MENU,
          "the back key leaves the Atari ending");
    teardown();
}

static int loss_steps(M11_CsbLossSequence *loss, unsigned int fade,
                      int restart, int phase)
{
    int n = 0;
    while (loss->phase != phase && n < 5000) {
        m11_csb_loss_vblank(loss, fade, restart);
        ++n;
    }
    return n;
}

static void check_party_death(void)
{
    /* ENDGAME.C F0444: Delay(240), fade, THE END, Delay(300), then the
     * restart box for 899 VBlanks when G0524 allows it. */
    M11_CsbLossSequence loss = { M11_CSB_LOSS_SCREAM, 0u, 0 };
    check(loss_steps(&loss, 8u, 1, M11_CSB_LOSS_END) == 256 &&
              loss_steps(&loss, 8u, 1, M11_CSB_LOSS_BUTTONS) == 308 &&
              loss_steps(&loss, 8u, 1, M11_CSB_LOSS_END_OUT) == 899 &&
              loss_steps(&loss, 8u, 1, M11_CSB_LOSS_CREDITS) == 16,
          "the loss screen follows F0444's delays");
    m11_csb_loss_vblank(&loss, 8u, 1);
    check(loss.phase == M11_CSB_LOSS_CREDITS, "the credits wait for a key");
    loss.skipEndDelay = 1;
    m11_csb_loss_enter(&loss, M11_CSB_LOSS_CREDITS_OUT);
    check(loss_steps(&loss, 8u, 1, M11_CSB_LOSS_BUTTONS) == 25,
          "the second THE END skips Delay(300)");
    check(m11_csb_loss_fade_color(0x777u, 0x002u, 3u, 0) == 0x444u &&
              m11_csb_loss_fade_color(0x777u, 0x002u, 8u, 0) == 0x002u &&
              m11_csb_loss_fade_color(0xfffu, 0x004u, 15u, 1) == 0x004u,
          "F0436 reaches its target color");

    for (int variant = 0; variant < 2; ++variant) {
        int n;
        setup(variant ? CSB_V1_VARIANT_AMIGA31_MULTI : CSB_V1_VARIANT_ST21_EN,
              THING_TYPE_WEAPON, WAND, GHOST, 0);
        for (int i = 0; i < boot->runtime.party_state.ChampionCount; ++i) {
            boot->runtime.party_state.Champions[i].CurrentHealth = 1;
            boot->runtime.champion_pending_damage[i] = 5;
        }
        for (n = 0; n < 20 && !view->csbLossPhase; ++n)
            (void)M11_GameView_AdvanceIdleTick(view);
        check(view->csbLossPhase == M11_CSB_LOSS_SCREAM && view->partyDead,
              "the death of the last champion starts F0444");
        check(M11_GameView_QuickSave(view) == 0 &&
                  M11_GameView_HandleInput(view, M12_MENU_INPUT_UP) ==
                      M11_GAME_INPUT_IGNORED,
              "a dead party can neither save nor move");
        for (n = 0; n < 2000 && view->csbLossPhase != M11_CSB_LOSS_CREDITS; ++n) {
            check(view->csbLossPhase != M11_CSB_LOSS_BUTTONS,
                  "an unsaved game has no restart box");
            (void)M11_GameView_AdvanceIdleTick(view);
        }
        check(view->csbLossPhase == M11_CSB_LOSS_CREDITS &&
                  M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
                      M11_GAME_INPUT_RETURN_TO_MENU,
              "a key leaves the credits of an unsaved game");
        teardown();
    }
}

int main(void)
{
    check_party_death();
    check_invoke();
    check_amiga_has_no_firestaff_actions();
    check_closed_door();
    check_endgame();
    check_freeze_life();
    check_charges_and_mana();
    check_frighten();
    check_menu();
    check_weapons();
    if (failures) return 1;
    puts("CSB native action ownership: PASS");
    return 0;
}
