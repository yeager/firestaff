/*
 * dm1_v1_champion_needs_pc34_compat.c — DM1 V1 Champion Needs System
 *
 * Source-locked to ReDMCSB CHAMPION.C F0331_CHAMPION_ApplyTimeEffects_CPSF.
 *
 * === ReDMCSB Source Audit ===
 *
 * F0331 (CHAMPION.C, MEDIA240 branch = DM1 Atari ST 1.2+):
 *
 * FOOD/WATER DEPLETION (per tick, per champion):
 *   AL9995_ui_StaminaGainCycleCount = 4
 *   AL9994_i_StaminaMagnitude = MaximumStamina
 *   while (CurrentStamina < (AL9994 >>= 1)): AL9995 += 2
 *
 *   AL1013_i_StaminaAmount = BoundedValue(1, (MaxStamina >> 8) - 1, 6)
 *   if (resting): AL1013 <<= 1
 *   delay = GameTime - LastPartyMovementTime
 *   if (delay > 80): AL1013++; if (delay > 250): AL1013++
 *
 *   do {
 *     staminaAboveHalf = (cycleCount <= 4)
 *     if (Food < -512):
 *       if (staminaAboveHalf): staminaLoss += staminaAmount; Food -= 2
 *     else:
 *       if (Food >= 0): staminaLoss -= staminaAmount  (gain!)
 *       Food -= staminaAboveHalf ? 2 : cycleCount >> 1
 *
 *     if (Water < -512):
 *       if (staminaAboveHalf): staminaLoss += staminaAmount; Water--
 *     else:
 *       if (Water >= 0): staminaLoss -= staminaAmount
 *       Water -= staminaAboveHalf ? 1 : cycleCount >> 2
 *   } while (--cycleCount && (CurrentStamina - staminaLoss) < MaxStamina)
 *
 *   F0325_DecrementStamina(champIdx, staminaLoss)
 *   If stamina underflows, F0325 adds pending HP damage = (-stamina) >> 1.
 *   Clamp Food to [-1024, ...]  Clamp Water to [-1024, ...]
 *
 * HP HEALING:
 *   if (CurrentHealth < MaxHealth &&
 *       CurrentStamina >= (MaxStamina >> 2) &&
 *       timeCriteria < (Vitality + 12)):
 *     gain = (MaxHealth >> 7) + 1
 *     if (resting): gain <<= 1
 *     if (EkkhardCross): gain += (gain >> 1) + 1
 *     CurrentHealth += min(gain, MaxHealth - CurrentHealth)
 *
 * MANA REGENERATION:
 *   timeCriteria computed from GameTime bit manipulation
 *   if (CurrentMana < MaxMana && timeCriteria < (Wisdom + WizPriestLevel)):
 *     manaGain = MaxMana / 40; if (resting): manaGain <<= 1; manaGain++
 *     staminaCost = manaGain * max(7, 16 - wizPriestLevel)
 *     DecrementStamina(champIdx, staminaCost)
 *     CurrentMana += min(manaGain, MaxMana - CurrentMana)
 *
 * F0325_CHAMPION_DecrementStamina (CHAMPION.C):
 *   CurrentStamina -= decrement
 *   if (stamina <= 0): stamina = 0; pending HP damage = (-stamina) >> 1
 *   if (stamina > MaxStamina): stamina = MaxStamina
 */

#include "dm1_v1_champion_needs_pc34_compat.h"

/* ── Helpers matching ReDMCSB macros ─────────────────────────────── */

static int bounded_value(int lo, int val, int hi) {
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

static int min_value(int a, int b) { return a < b ? a : b; }
static int max_value(int a, int b) { return a > b ? a : b; }

int DM1_V1_Needs_TimeEffectsPassCountForSource(
    uint32_t game_time, int party_is_resting, DM1_NeedsEditionPolicy policy)
{
    uint16_t mask;
    if (policy < DM1_NEEDS_EDITION_LATER || policy > DM1_NEEDS_EDITION_THERON)
        return 0;
    /* Theron's Quest, file offset 0xB4 of every dungeon: twice as often. */
    if (policy == DM1_NEEDS_EDITION_THERON)
        return ((uint16_t)game_time & (party_is_resting ? 7u : 31u)) == 0u;
    /* GAMELOOP.C:131-143 MEDIA002/240/388. */
    mask = party_is_resting && policy != DM1_NEEDS_EDITION_EARLY_ATARI ? 15u : 63u;
    if (((uint16_t)game_time & mask) != 0u) return 0;
    return party_is_resting && policy == DM1_NEEDS_EDITION_IIGS_G20_G21 ? 2 : 1;
}

int DM1_V1_Needs_TimeEffectsDuePc34Compat(uint32_t game_time,
                                          int party_is_resting)
{
    return DM1_V1_Needs_TimeEffectsPassCountForSource(
        game_time, party_is_resting, DM1_NEEDS_EDITION_LATER) != 0;
}

static void normalize_scent_count(DM1_V1_NeedsScentListPc34Compat* scents)
{
    if (scents->count > DM1_V1_NEEDS_SCENT_CAPACITY) {
        scents->count = DM1_V1_NEEDS_SCENT_CAPACITY;
    }
}

int DM1_V1_Needs_GetScentOrdinalPc34Compat(
    const DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY)
{
    int index;
    uint16_t count;
    if (!scents) return 0;
    count = scents->count;
    if (count > DM1_V1_NEEDS_SCENT_CAPACITY) {
        count = DM1_V1_NEEDS_SCENT_CAPACITY;
    }
    for (index = (int)count - 1; index >= 0; --index) {
        const DM1_V1_NeedsScentPc34Compat* scent = &scents->entries[index];
        if (scent->mapX == mapX &&
            scent->mapY == mapY &&
            scent->mapIndex == currentMapIndex) {
            return index + 1;
        }
    }
    return 0;
}

int DM1_V1_Needs_DeleteScentPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t scentIndex)
{
    uint16_t tail;
    if (!scents) return 0;
    normalize_scent_count(scents);
    if (scentIndex >= scents->count) return 0;

    for (tail = scentIndex; tail + 1u < scents->count; ++tail) {
        scents->entries[tail] = scents->entries[tail + 1u];
    }
    scents->count--;
    if (scents->count < DM1_V1_NEEDS_SCENT_CAPACITY) {
        DM1_V1_NeedsScentPc34Compat empty = {0, 0, 0, 0};
        scents->entries[scents->count] = empty;
    }

    if (scentIndex < scents->firstScentIndex) {
        scents->firstScentIndex--;
    }
    if (scentIndex < scents->lastScentIndex) {
        scents->lastScentIndex--;
    }
    return 1;
}

static int add_scent_strength(
    DM1_V1_NeedsScentListPc34Compat* scents,
    int everyScent,
    int theron,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY,
    uint16_t cycleCount)
{
    int index;
    int cycleCountDefined = 0;
    int merge = 0;
    uint16_t newStrength = 0;

    if (!scents) return 0;
    normalize_scent_count(scents);
    if (scents->count == 0) return 0;

    if (cycleCount & DM1_V1_NEEDS_SCENT_MERGE_CYCLES_PC34) {
        merge = 1;
        cycleCount &= (uint16_t)~DM1_V1_NEEDS_SCENT_MERGE_CYCLES_PC34;
    }
    /* CHAMPION.C F0317:1502-1523 advances the SCENT pointer
     * forward while decrementing the separate strength index. Preserve
     * this source ordering when matching and updating the two arrays. */
    for (index = (int)scents->count - 1; index >= 0; --index) {
        const DM1_V1_NeedsScentPc34Compat* scent =
            &scents->entries[(int)scents->count - 1 - index];
        if (everyScent ||
            (scent->mapX == mapX &&
             scent->mapY == mapY &&
             scent->mapIndex == currentMapIndex)) {
            if (!cycleCountDefined) {
                unsigned strength = scents->entries[index].strength;
                cycleCountDefined = 1;
                if (merge) {
                    newStrength = strength > cycleCount ? (uint16_t)strength : cycleCount;
                } else if (theron) {
                    unsigned sum = (strength + cycleCount) & 0xffu;
                    newStrength = (uint16_t)(sum < 80u ? 80u : sum);
                } else {
                    unsigned sum = strength + cycleCount;
                    newStrength = (uint16_t)(sum > 80u ? 80u : sum);
                }
            }
            scents->entries[index].strength = (uint8_t)newStrength;
        }
    }

    return cycleCountDefined;
}

int DM1_V1_Needs_AddScentStrengthPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY,
    uint16_t cycleCount)
{
    return add_scent_strength(
        scents, 0, 0, currentMapIndex, mapX, mapY, cycleCount);
}

int DM1_V1_Needs_AddScentStrengthToAllPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t cycleCount)
{
    return add_scent_strength(scents, 1, 0, 0, 0, 0, cycleCount);
}

int DM1_V1_Needs_AddScentStrengthTheronCompat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t currentMapIndex,
    uint16_t mapX,
    uint16_t mapY,
    uint16_t cycleCount)
{
    return add_scent_strength(
        scents, 0, 1, currentMapIndex, mapX, mapY, cycleCount);
}

static void decay_scents(
    DM1_V1_NeedsScentListPc34Compat* scents,
    int keepPartySquare,
    uint16_t partyMapIndex,
    uint16_t partyMapX,
    uint16_t partyMapY)
{
    int index;
    if (!scents) return;
    normalize_scent_count(scents);
    index = 0;
    /* ReDMCSB CHAMPION.C F0331:2311-2330 deliberately stops at count - 1. */
    while (index < (int)scents->count - 1) {
        const DM1_V1_NeedsScentPc34Compat* scent = &scents->entries[index];
        if (keepPartySquare && scent->mapX == partyMapX &&
            scent->mapY == partyMapY && scent->mapIndex == partyMapIndex) {
            index++;
            continue;
        }
        if (scents->entries[index].strength > 0) {
            scents->entries[index].strength--;
        }
        if (scents->entries[index].strength == 0 && index == 0) {
            (void)DM1_V1_Needs_DeleteScentPc34Compat(scents, 0);
            continue;
        }
        index++;
    }
}

void DM1_V1_Needs_DecayScentsPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents)
{
    decay_scents(scents, 0, 0, 0, 0);
}

void DM1_V1_Needs_DecayScentsAwayFromPartyPc34Compat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t partyMapIndex,
    uint16_t partyMapX,
    uint16_t partyMapY)
{
    decay_scents(scents, 1, partyMapIndex, partyMapX, partyMapY);
}

void DM1_V1_Needs_DecayScentsTheronCompat(
    DM1_V1_NeedsScentListPc34Compat* scents,
    uint16_t partyMapIndex,
    uint16_t partyMapX,
    uint16_t partyMapY)
{
    int index = 0;
    if (!scents) return;
    normalize_scent_count(scents);
    while (index < (int)scents->count - 1) {
        DM1_V1_NeedsScentPc34Compat* scent = &scents->entries[index];
        if (scent->mapX == partyMapX && scent->mapY == partyMapY &&
            scent->mapIndex == partyMapIndex) {
            /* A signed byte: 129 and more count as used up too. */
            const unsigned left = (scent->strength - 1u) & 0xffu;
            scent->strength = (uint8_t)(left < 0x80u ? left : 0u);
            if (left >= 0x80u && index > 0) {
                (void)DM1_V1_Needs_DeleteScentPc34Compat(scents, 0);
                continue;
            }
        }
        index++;
    }
}

/* ── dm1_needs_compute_stamina_amount ─────────────────────────────── */
int dm1_needs_compute_stamina_amount(int max_stamina) {
    /* F0331: BoundedValue(1, (MaxStamina >> 8) - 1, 6) */
    return bounded_value(1, (max_stamina >> 8) - 1, 6);
}

/* ── dm1_needs_compute_health_gain ────────────────────────────────── */
int dm1_needs_compute_health_gain(int max_health, int is_resting,
                                   int has_ekkhard_cross) {
    /* F0331: gain = (MaxHealth >> 7) + 1 */
    int gain = (max_health >> 7) + 1;
    /* if resting: gain <<= 1 */
    if (is_resting) gain <<= 1;
    /* Ekkhard Cross: gain += (gain >> 1) + 1 */
    if (has_ekkhard_cross) gain += (gain >> 1) + 1;
    return gain;
}

/* ── dm1_needs_decrement_stamina ──────────────────────────────────── */
int dm1_needs_decrement_stamina(int16_t *current_stamina,
                                 int16_t max_stamina,
                                 int16_t decrement) {
    int damage = 0;
    int stamina = *current_stamina - decrement;
    if (stamina <= 0) {
        *current_stamina = 0;
        damage = (-stamina) >> 1;
    } else if (stamina > max_stamina) {
        *current_stamina = max_stamina;
    } else {
        *current_stamina = (int16_t)stamina;
    }
    return damage;
}

int DM1_V1_Needs_BarWidthPc34Compat(int amount, int fullWidth) {
    int scaled;
    int proportion;
    if (fullWidth <= 0) return 0;
    scaled = amount + 1024;
    if (scaled <= 0) return 0;
    if (scaled > 3072) scaled = 3072; /* a full 2048 fills the whole bar */
    /* PANEL.C F0344:1546-1558 truncates the 0..10000 proportion first;
     * COORD.C F0637:2451-2484 then scales layout-696 C102's width.
     * A direct multiply rounds one pixel higher at source thresholds. */
    proportion = (int)(((long long)scaled * 10000) / 3072);
    return (int)(((long long)proportion * fullWidth) / 10000);
}

int DM1_V1_Needs_BarColorPc34Compat(int amount, int normalColor) {
    if (amount < DM1_NEEDS_STARVATION_THRESH) {
        return DM1_V1_NEEDS_BAR_COLOR_RED;
    }
    if (amount < 0) {
        return DM1_V1_NEEDS_BAR_COLOR_YELLOW;
    }
    return normalColor;
}

int DM1_V1_Needs_BuildBarRenderCommandPc34Compat(
    int x, int y, int width, int height, int shadowOffset,
    int amount, int normalColor,
    DM1_V1_NeedsBarRenderCommandPc34Compat* outCommand) {
    int drawWidth;
    if (!outCommand) return 0;
    outCommand->draw = 0;
    outCommand->x = x;
    outCommand->y = y;
    outCommand->width = 0;
    outCommand->height = height;
    outCommand->shadowX = x + shadowOffset;
    outCommand->shadowY = y + shadowOffset;
    outCommand->shadowWidth = 0;
    outCommand->shadowHeight = height;
    outCommand->shadowColor = DM1_V1_NEEDS_BAR_COLOR_BLACK;
    outCommand->fillColor = DM1_V1_Needs_BarColorPc34Compat(amount, normalColor);

    drawWidth = DM1_V1_Needs_BarWidthPc34Compat(amount, width);
    if (drawWidth <= 0 || height <= 0) {
        return 1;
    }
    outCommand->draw = 1;
    outCommand->width = drawWidth;
    outCommand->shadowWidth = drawWidth;
    return 1;
}

/* ── dm1_needs_apply_time_effects ─────────────────────────────────── */
void dm1_needs_apply_time_effects(
    const DM1_ChampionNeeds *champ, const DM1_NeedsTickContext *ctx,
    DM1_NeedsTickResult *out)
{
    dm1_needs_apply_time_effects_with_policy(champ, ctx, out, DM1_NEEDS_EDITION_LATER);
}

void dm1_needs_apply_time_effects_with_policy(
    const DM1_ChampionNeeds *champ, const DM1_NeedsTickContext *ctx,
    DM1_NeedsTickResult *out, DM1_NeedsEditionPolicy policy)
{
    if (!champ || !ctx || !out) return;

    out->stamina_delta = 0;
    out->health_delta = 0;
    out->mana_delta = 0;
    out->pending_health_damage = 0;
    out->food_after = champ->food;
    out->water_after = champ->water;
    out->starvation_damage = 0;

    if (!champ->alive) return;

    /* ── Local copies for mutation during tick ──────────────────────── */
    int16_t food = champ->food;
    int16_t water = champ->water;
    int16_t cur_stamina = champ->current_stamina;
    int16_t max_stamina = champ->max_stamina;

    /*
     * ── Mana regeneration ──────────────────────────────────────────────
     * F0331: timeCriteria computed from GameTime bits.
     * (((GT & 0x80) + ((GT & 0x100) >> 2) + ((GT & 0x40) << 2)) >> 2
     */
    uint16_t gt = (uint16_t)ctx->game_time;
    uint16_t time_criteria = (((gt & 0x0080) + ((gt & 0x0100) >> 2)
                             + ((gt & 0x0040) << 2)) >> 2);

    int wiz_priest_level = champ->wizard_skill_level + champ->priest_skill_level;
    /* F0331 in Theron's Quest is at file offset 0xD8EF of every dungeon. */
    int theron = policy == DM1_NEEDS_EDITION_THERON;

    if (champ->current_mana < champ->max_mana &&
        time_criteria < (unsigned)(champ->wisdom_current + wiz_priest_level + theron)) {
        /* CHAMPION.C:2336-2351 MEDIA002 spends one stamina cost for
         * (MaxMana>>6)+1; MEDIA240 scales cost by its larger mana gain. */
        int early = policy == DM1_NEEDS_EDITION_EARLY_ATARI;
        int mana_gain = early ? (champ->max_mana >> 6) : champ->max_mana / 40;
        if (!early && ctx->party_is_resting) mana_gain <<= 1;
        mana_gain++;
        int stamina_cost = max_value(7, 16 - wiz_priest_level);
        if (!early) stamina_cost *= mana_gain;
        /* 0xD9B1: one byte, at most 7, whatever the gain. */
        if (theron) stamina_cost = min_value(7, (16 - wiz_priest_level) & 0xFF);
        /* Apply stamina cost (may cause damage) */
        int mana_damage = dm1_needs_decrement_stamina(&cur_stamina, max_stamina,
                                                       (int16_t)stamina_cost);
        out->stamina_delta -= (int16_t)stamina_cost;
        if (mana_damage > 0) {
            out->pending_health_damage += (int16_t)mana_damage;
            out->starvation_damage = 1;
        }
        /* Mana gain clamped */
        int actual_mana = min_value(mana_gain, champ->max_mana - champ->current_mana);
        out->mana_delta = (int16_t)actual_mana;
    } else if (champ->current_mana > champ->max_mana) {
        out->mana_delta = -1;
    }
    if (theron) {
        /* 0xD9EA: only the low bytes are compared before the excess is taken
         * away, so a hero with 256 mana or more can lose one here. */
        int mana = champ->current_mana +
            (out->mana_delta > 0 ? out->mana_delta : 0);
        if ((champ->max_mana & 0xFF) < (mana & 0xFF)) --mana;
        out->mana_delta = (int16_t)(mana - champ->current_mana);
    }

    /*
     * ── Food/Water/Stamina cycle ──────────────────────────────────────
     * F0331: AL9995_ui_StaminaGainCycleCount starts at 4.
     */
    int cycle_count = 4;
    {
        int magnitude = max_stamina;
        while (cur_stamina < (magnitude >>= 1)) {
            cycle_count += 2;
        }
    }

    int stamina_loss = 0;
    int stamina_amount = dm1_needs_compute_stamina_amount(max_stamina);
    /* 0xDA50: below 256 the byte wraps, and 255 is bounded to 6. */
    if (theron && max_stamina < 256) stamina_amount = 6;

    /* CHAMPION.C:2370-2384 keeps both early resting gain and delays. */
    int early = policy == DM1_NEEDS_EDITION_EARLY_ATARI;
    if (ctx->party_is_resting) {
        if (early) stamina_amount += max_value(1, stamina_amount >> 1);
        else stamina_amount <<= 1;
    }

    /* CHAMPION.C F0331:2370-2384 assigns the difference to the
     * unsigned 16-bit AL1008_ui_Delay before comparing thresholds. */
    uint16_t delay = (uint16_t)(ctx->game_time - ctx->last_movement_time);
    if (delay > (early ? 100u : theron ? 79u : 80u)) {
        stamina_amount++;
        if (delay > (early ? 500u : theron ? 255u : 250u)) stamina_amount++;
    }

    do {
        int stamina_above_half = (cycle_count <= 4);

        /* ── Food processing ────────────────────────────────────────── */
        if (food < DM1_NEEDS_STARVATION_THRESH) {
            /* Starving: lose stamina, food keeps dropping */
            if (stamina_above_half) {
                stamina_loss += stamina_amount;
                food -= 2;
            }
        } else {
            /* Normal: if food >= 0, gain stamina (loss is negative) */
            if (food >= 0) {
                stamina_loss -= stamina_amount;
            }
            food -= stamina_above_half ? 2 : (cycle_count >> 1);
        }

        /* ── Water processing ───────────────────────────────────────── */
        if (water < DM1_NEEDS_STARVATION_THRESH) {
            if (stamina_above_half) {
                stamina_loss += stamina_amount;
                water--;
            }
        } else {
            if (water >= 0) {
                stamina_loss -= stamina_amount;
            }
            water -= stamina_above_half ? 1 : (cycle_count >> 2);
        }
    /* 0xDB1F compares without sign: below zero also ends the loop. */
    } while (--cycle_count && (theron
        ? (uint16_t)(cur_stamina - stamina_loss) < (uint16_t)max_stamina
        : (cur_stamina - stamina_loss) < max_stamina));

    /* Apply net stamina change */
    int stam_damage = dm1_needs_decrement_stamina(&cur_stamina, max_stamina,
                                                   (int16_t)stamina_loss);
    out->stamina_delta += (int16_t)(-stamina_loss);  /* net: negative loss = gain */
    /* Correction: stamina_delta tracks actual change. DecrementStamina subtracts
       stamina_loss, so the actual delta is -stamina_loss (but clamped). */
    /* Recalculate precisely: */
    out->stamina_delta = cur_stamina - champ->current_stamina;
    if (stam_damage > 0) {
        out->pending_health_damage += (int16_t)stam_damage;
        out->starvation_damage = 1;
    }

    /* Clamp food/water to minimum */
    if (food < DM1_NEEDS_FOOD_MIN) food = (int16_t)DM1_NEEDS_FOOD_MIN;
    if (water < DM1_NEEDS_WATER_MIN) water = (int16_t)DM1_NEEDS_WATER_MIN;
    out->food_after = food;
    out->water_after = water;

    /*
     * ── HP Healing ────────────────────────────────────────────────────
     * F0331: if (CurrentHealth < MaxHealth &&
     *            CurrentStamina >= (MaxStamina >> 2) &&
     *            timeCriteria < (Vitality + 12))
     * Note: use cur_stamina which was updated by food/water cycle above.
     */
    if (champ->current_health < champ->max_health &&
        cur_stamina >= (max_stamina >> 2) &&
        time_criteria < (unsigned)(champ->vitality_current + 12)) {
        int gain;
        if (early) {
            /* CHAMPION.C:2419-2441 MEDIA002: rest adds half (at least1),
             * and the Ekkhard Cross adds1 instead of the later multiplier. */
            gain = (champ->max_health >> 7) + 1;
            if (ctx->party_is_resting) gain += max_value(1, gain >> 1);
            if (champ->has_ekkhard_cross) gain++;
        } else {
            gain = dm1_needs_compute_health_gain(champ->max_health,
                ctx->party_is_resting, champ->has_ekkhard_cross);
        }
        gain = min_value(gain, champ->max_health - champ->current_health);
        out->health_delta = (int16_t)gain;
    }
}
