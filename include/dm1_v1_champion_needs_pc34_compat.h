/*
 * dm1_v1_champion_needs_pc34_compat.h — DM1 V1 Champion Needs System
 *
 * Source-locked to ReDMCSB: CHAMPION.C (F0331_CHAMPION_ApplyTimeEffects_CPSF,
 * F0325_CHAMPION_DecrementStamina, F0306_CHAMPION_GetStaminaAdjustedValue),
 * GAMELOOP.C (F0002_MAIN_GameLoop_CPSDF), DEFS.H.
 *
 * Implements: food depletion per F0331 time-effects pass, water depletion,
 * stamina
 * regeneration (rest vs active), HP healing, starvation/dehydration damage.
 *
 * DM1 V1 uses signed int16_t for Food/Water with range [-1024, +2048].
 * Negative = hungry/thirsty; below -512 = starving/dehydrated (HP damage).
 */
#ifndef FIRESTAFF_DM1_V1_CHAMPION_NEEDS_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_CHAMPION_NEEDS_PC34_COMPAT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── Constants from DEFS.H / CHAMPION.C ───────────────────────────── */

#define DM1_NEEDS_MAX_CHAMPIONS     4
#define DM1_NEEDS_FOOD_MIN        (-1024)
#define DM1_NEEDS_FOOD_MAX          2048
#define DM1_NEEDS_WATER_MIN       (-1024)
#define DM1_NEEDS_WATER_MAX         2048
#define DM1_NEEDS_STARVATION_THRESH (-512)
#define DM1_NEEDS_MAX_HEALTH         999
#define DM1_NEEDS_MAX_STAMINA       9999
#define DM1_NEEDS_MAX_MANA           900
#define DM1_V1_NEEDS_BAR_COLOR_BLACK  0
#define DM1_V1_NEEDS_BAR_COLOR_RED    8
#define DM1_V1_NEEDS_BAR_COLOR_YELLOW 11

/* ── Champion stat snapshot for needs processing ──────────────────── */
typedef struct {
    int16_t current_health;
    int16_t max_health;
    int16_t current_stamina;
    int16_t max_stamina;
    int16_t current_mana;
    int16_t max_mana;
    int16_t food;
    int16_t water;
    uint8_t vitality_current;
    uint8_t wisdom_current;
    uint16_t wounds;
    uint8_t poison_event_count;
    int     alive;
    int     has_ekkhard_cross;
    int     wizard_skill_level;
    int     priest_skill_level;
} DM1_ChampionNeeds;

/* ── Tick context ─────────────────────────────────────────────────── */
typedef struct {
    uint32_t game_time;
    uint32_t last_movement_time;
    int      party_is_resting;
} DM1_NeedsTickContext;

/* ── Result of a single champion needs tick ───────────────────────── */
typedef struct {
    int16_t stamina_delta;
    int16_t health_delta;
    int16_t mana_delta;
    int16_t pending_health_damage;
    int16_t food_after;
    int16_t water_after;
    int     starvation_damage;
} DM1_NeedsTickResult;

typedef enum DM1_NeedsEditionPolicy {
    DM1_NEEDS_EDITION_LATER = 0,
    DM1_NEEDS_EDITION_EARLY_ATARI = 1, /* S10EA/S10EB/S11E, MEDIA002 */
    DM1_NEEDS_EDITION_IIGS_G20_G21 = 2, /* MEDIA388 extra resting pass */
    DM1_NEEDS_EDITION_THERON = 3 /* every 32 ticks, 8 at rest; cheap mana */
} DM1_NeedsEditionPolicy;

/* GAMELOOP.C:131-143: count complete F0331 calls after GameTime++.
 * The G20/G21 second resting pass is inside the ordinary due gate. */
int DM1_V1_Needs_TimeEffectsPassCountForSource(
    uint32_t game_time, int party_is_resting, DM1_NeedsEditionPolicy policy);

/* GAMELOOP.C increments G0313 before testing this cadence.  PC 3.4 invokes
 * F0331 every 64 active ticks and every 16 resting ticks. */
int DM1_V1_Needs_TimeEffectsDuePc34Compat(uint32_t game_time,
                                          int party_is_resting);

/* ReDMCSB CHAMPION.C F0331:2308-2330.  This is the runtime scent list
 * consumed by Thieves Eye; it is game state, never presentation data. */
#define DM1_V1_NEEDS_SCENT_CAPACITY 24
typedef struct {
    uint16_t mapX;
    uint16_t mapY;
    uint16_t mapIndex;
    uint8_t strength;
} DM1_V1_NeedsScentPc34Compat;

typedef struct {
    DM1_V1_NeedsScentPc34Compat entries[DM1_V1_NEEDS_SCENT_CAPACITY];
    uint16_t count;
    uint16_t firstScentIndex;
    uint16_t lastScentIndex;
} DM1_V1_NeedsScentListPc34Compat;

#define DM1_V1_NEEDS_SCENT_MERGE_CYCLES_PC34 0x8000u

/* F0315 returns a 1-based scent ordinal or 0 when absent. */
int DM1_V1_Needs_GetScentOrdinalPc34Compat(
    const DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY);

/* F0316 deletes a zero-based scent index, shifts both arrays, and adjusts the
 * Footprints first/last scent window exactly as the source does. */
int DM1_V1_Needs_DeleteScentPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t scentIndex);

/* F0317 updates an existing scent at (mapX,mapY,currentMapIndex).  Without
 * MASK0x8000_MERGE_CYCLES it adds cycleCount and caps at 80; with the mask it
 * stores max(existing, cycleCount).  The source does not append new scents. */
int DM1_V1_Needs_AddScentStrengthPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY,
    uint16_t cycleCount);

/* F0317 in the Atari ST editions (MEDIA007): the location comparison's result
 * is not used there, so every scent takes the strength computed from the
 * newest one. */
int DM1_V1_Needs_AddScentStrengthToAllPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t cycleCount);

typedef struct {
    int draw;
    int x;
    int y;
    int width;
    int height;
    int shadowX;
    int shadowY;
    int shadowWidth;
    int shadowHeight;
    int shadowColor;
    int fillColor;
} DM1_V1_NeedsBarRenderCommandPc34Compat;

void dm1_needs_apply_time_effects(
    const DM1_ChampionNeeds *champ,
    const DM1_NeedsTickContext *ctx,
    DM1_NeedsTickResult *out
);

/* CHAMPION.C F0331 MEDIA002 versus MEDIA240: preserve early mana,
 * stamina-delay/rest and health/cross formulae without changing ctx ABI. */
void dm1_needs_apply_time_effects_with_policy(
    const DM1_ChampionNeeds *champ, const DM1_NeedsTickContext *ctx,
    DM1_NeedsTickResult *out, DM1_NeedsEditionPolicy policy);

/* F0331 decays every scent except the newest entry.  When entry zero reaches
 * zero it is removed through the source F0316 shift-and-decrement route.
 * The Atari ST editions (MEDIA007) do exactly this. */
void DM1_V1_Needs_DecayScentsPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents);

/* F0331 in the other editions (MEDIA353 and MEDIA529): older scents on the
 * square where the party stands keep their strength. */
void DM1_V1_Needs_DecayScentsAwayFromPartyPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t partyMapIndex,
    uint16_t partyMapX,
    uint16_t partyMapY);

/* Theron's Quest turns two tests of F0317 and F0331 around.  A scent that is
 * walked over again gets at least 80 instead of at most 80 (0xD1A5-0xD1AE),
 * and only the older scents on the party's own square fade; when one of them
 * is used up, the oldest scent of all is removed (0xD8EF-0xD928). */
int DM1_V1_Needs_AddScentStrengthTheronCompat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY,
    uint16_t cycleCount);
void DM1_V1_Needs_DecayScentsTheronCompat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t partyMapIndex,
    uint16_t partyMapX,
    uint16_t partyMapY);

int dm1_needs_compute_stamina_amount(int max_stamina);

int dm1_needs_compute_health_gain(int max_health, int is_resting,
                                   int has_ekkhard_cross);

int dm1_needs_decrement_stamina(int16_t *current_stamina,
                                 int16_t max_stamina,
                                 int16_t decrement);

int DM1_V1_Needs_BarWidthPc34Compat(int amount, int fullWidth);
int DM1_V1_Needs_BarColorPc34Compat(int amount, int normalColor);
int DM1_V1_Needs_BuildBarRenderCommandPc34Compat(
    int x, int y, int width, int height, int shadowOffset,
    int amount, int normalColor,
    DM1_V1_NeedsBarRenderCommandPc34Compat* outCommand);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM1_V1_CHAMPION_NEEDS_PC34_COMPAT_H */
