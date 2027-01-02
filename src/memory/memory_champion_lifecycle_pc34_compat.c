/*
 * Phase 18 of M10 — Champion lifecycle data layer (pure C).
 *
 * See memory_champion_lifecycle_pc34_compat.h + PHASE18_PLAN.md.
 */

#include "memory_champion_lifecycle_pc34_compat.h"

#include <string.h>
#include <limits.h>

/* ---------------- LSB-first helpers (MEDIA016 / PC) ---------------- */

static void write_u8(unsigned char* p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFFu);
}

static unsigned int read_u8(const unsigned char* p) {
    return (unsigned int)p[0];
}

static void write_i16_le(unsigned char* p, int16_t v) {
    uint16_t u = (uint16_t)v;
    p[0] = (unsigned char)(u & 0xFFu);
    p[1] = (unsigned char)((u >> 8) & 0xFFu);
}

static int16_t read_i16_le(const unsigned char* p) {
    uint16_t u = (uint16_t)p[0] | ((uint16_t)p[1] << 8);
    return (int16_t)u;
}

static void write_u16_le(unsigned char* p, uint16_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static uint16_t read_u16_le(const unsigned char* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void write_i32_le(unsigned char* p, int32_t v) {
    uint32_t u = (uint32_t)v;
    p[0] = (unsigned char)(u & 0xFFu);
    p[1] = (unsigned char)((u >> 8) & 0xFFu);
    p[2] = (unsigned char)((u >> 16) & 0xFFu);
    p[3] = (unsigned char)((u >> 24) & 0xFFu);
}

static int32_t read_i32_le(const unsigned char* p) {
    uint32_t u = (uint32_t)p[0]
               | ((uint32_t)p[1] << 8)
               | ((uint32_t)p[2] << 16)
               | ((uint32_t)p[3] << 24);
    return (int32_t)u;
}

static void write_u32_le(unsigned char* p, uint32_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

static uint32_t read_u32_le(const unsigned char* p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

/* ---------------- Small math helpers ---------------- */

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Bounded RNG call; delegates to Phase 13's F0732 which tolerates mod<=0. */
static int rng_next_mod(struct RngState_Compat* rng, int modulus) {
    if (rng == 0 || modulus <= 0) return 0;
    return F0732_COMBAT_RngRandom_Compat(rng, modulus);
}

/* ================================================================
 *  Group A — Hunger / thirst / stamina
 * ================================================================ */

uint16_t F0830_LIFECYCLE_ComputeTimeCriteria_Compat(uint32_t gameTime) {
    /* ReDMCSB CHAMPION.C:2334 (F0331 time-criteria decode).
     *   L1012_ui_TimeCriteria = (((AL9998_ui_GameTime & 0x0080)
     *                           + ((AL9998_ui_GameTime & 0x0100) >> 2))
     *                           + ((AL9998_ui_GameTime & 0x0040) << 2)) >> 2;
     * PC 3.4 / I34E bit-mask, verbatim port. The result drives
     * mana-regeneration and stat-drift gates inside F0331.
     */
    uint32_t a = gameTime & 0x0080u;
    uint32_t b = (gameTime & 0x0100u) >> 2;
    uint32_t c = (gameTime & 0x0040u) << 2;
    return (uint16_t)(((a + b + c) >> 2) & 0xFFFFu);
}

int16_t F0831_LIFECYCLE_ComputeStaminaAmount_Compat(
    int16_t maxStamina,
    int isResting,
    uint32_t lastMovementTime,
    uint32_t gameTime)
{
    int base = ((int)maxStamina >> 8) - 1;
    uint32_t delay;
    if (base < 1) base = 1;
    if (base > 6) base = 6;
    if (isResting) base <<= 1;

    /* Idle bonus: only meaningful when gameTime >= lastMovementTime. */
    if (gameTime >= lastMovementTime) {
        delay = gameTime - lastMovementTime;
        if (delay > (uint32_t)LIFECYCLE_IDLE_STAMINA_BONUS_1_DELAY) {
            base += 1;
            if (delay > (uint32_t)LIFECYCLE_IDLE_STAMINA_BONUS_2_DELAY) {
                base += 1;
            }
        }
    }

    if (base > INT16_MAX) base = INT16_MAX;
    return (int16_t)base;
}

int F0834_LIFECYCLE_ClampFoodWater_Compat(int16_t* food, int16_t* water) {
    if (food == 0 || water == 0) return 0;
    if (*food < LIFECYCLE_FOOD_FLOOR) *food = (int16_t)LIFECYCLE_FOOD_FLOOR;
    if (*water < LIFECYCLE_WATER_FLOOR) *water = (int16_t)LIFECYCLE_WATER_FLOOR;
    return 1;
}

int16_t F0832_LIFECYCLE_TickHungerThirst_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int16_t staminaAmount,
    int16_t currentStamina)
{
    /* Port of F0331's inner do-while, CHAMPION.C:2360..2415. */
    int staminaGainCycleCount = 4;
    int staminaMagnitude;
    int staminaLoss = 0;
    int cycles = 0;

    if (champ == 0) return 0;

    staminaMagnitude = (int)champ->maxStamina;
    /* ReDMCSB CHAMPION.C:2360..2364 (F0331 gain-cycle expansion).
     *   AL9995_ui_StaminaGainCycleCount = 4;
     *   AL9994_i_StaminaMagnitude = L1010_ps_Champion->MaximumStamina;
     *   while (L1010_ps_Champion->CurrentStamina <
     *          (AL9994_i_StaminaMagnitude >>= 1)) {
     *       AL9995_ui_StaminaGainCycleCount += 2;
     *   }
     * The 64-tick loop-guard is a v1 safety bound matching the
     * original loop's natural termination when currentStamina
     * eventually meets the halving magnitude.
     */
    while (1) {
        staminaMagnitude >>= 1;
        if (staminaMagnitude <= 0) break;
        if ((int)currentStamina >= staminaMagnitude) break;
        staminaGainCycleCount += 2;
        if (staminaGainCycleCount >= 64) break; /* hard loop-guard */
    }

    do {
        int aboveHalf = (staminaGainCycleCount <= 4);

        /* FOOD -------------------------------------------------- */
        if (champ->food < LIFECYCLE_FOOD_WATER_STARVE_THRESHOLD) {
            if (aboveHalf) {
                staminaLoss += staminaAmount;
                champ->food -= 2;
            }
        } else {
            if (champ->food >= 0) {
                staminaLoss -= staminaAmount;
            }
            if (aboveHalf) {
                champ->food -= 2;
            } else {
                champ->food -= (int16_t)(staminaGainCycleCount >> 1);
            }
        }

        /* WATER -------------------------------------------------- */
        if (champ->water < LIFECYCLE_FOOD_WATER_STARVE_THRESHOLD) {
            if (aboveHalf) {
                staminaLoss += staminaAmount;
                champ->water -= 1;
            }
        } else {
            if (champ->water >= 0) {
                staminaLoss -= staminaAmount;
            }
            if (aboveHalf) {
                champ->water -= 1;
            } else {
                champ->water -= (int16_t)(staminaGainCycleCount >> 2);
            }
        }

        cycles++;
        staminaGainCycleCount--;
        if (staminaGainCycleCount <= 0) break;
        if ((int)currentStamina - staminaLoss >= (int)champ->maxStamina) break;
        if (cycles > 64) break; /* loop guard */
    } while (1);

    F0834_LIFECYCLE_ClampFoodWater_Compat(&champ->food, &champ->water);

    if (staminaLoss > INT16_MAX) staminaLoss = INT16_MAX;
    if (staminaLoss < INT16_MIN) staminaLoss = INT16_MIN;
    return (int16_t)staminaLoss;
}

int F0833_LIFECYCLE_ApplyHungerThirstFull_Compat(
    struct ChampionLifecycleState_Compat* champ,
    const struct HungerThirstInput_Compat* in,
    struct HungerThirstResult_Compat* out)
{
    int16_t staminaAmount;
    int16_t staminaLoss;
    int stamina;
    int damage = 0;

    if (champ == 0 || in == 0 || out == 0) return 0;

    staminaAmount = F0831_LIFECYCLE_ComputeStaminaAmount_Compat(
        (uint16_t)in->maxStamina, in->isResting,
        in->lastMovementTime, in->gameTime);
    staminaLoss = F0832_LIFECYCLE_TickHungerThirst_Compat(
        champ, staminaAmount, in->currentStamina);

    stamina = (int)in->currentStamina - (int)staminaLoss;

    /* Stamina overflow rules (F0325 mirror): */
    if (stamina < 0) {
        damage = (-stamina) >> 1;
        stamina = 0;
    } else if (stamina > (int)in->maxStamina) {
        stamina = (int)in->maxStamina;
    }

    out->newFood = champ->food;
    out->newWater = champ->water;
    out->netStaminaChange = (int16_t)(clamp_int(
        (int)in->currentStamina - stamina, INT16_MIN, INT16_MAX));
    out->healthDamage = (int16_t)clamp_int(damage, 0, INT16_MAX);
    return 1;
}

/* ================================================================
 *  Group B — Status expiry (F0835-F0840)
 * ================================================================ */

int F0836_LIFECYCLE_HandlePoisonTick_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int poisonAttackBefore,
    uint32_t currentTick,
    int* outDamage,
    int* outNewAttack,
    struct TimelineEvent_Compat* outReschedule)
{
    int damage;
    int newAttack;
    if (champ == 0 || outDamage == 0 || outNewAttack == 0
        || outReschedule == 0) return 0;

    /* F0322: damage = max(1, attack >> 6); attack -= 1. */
    damage = poisonAttackBefore >> 6;
    if (damage < 1) damage = 1;
    newAttack = poisonAttackBefore - 1;

    *outDamage = damage;
    *outNewAttack = newAttack;

    memset(outReschedule, 0, sizeof(*outReschedule));
    outReschedule->kind = TIMELINE_EVENT_INVALID;

    if (newAttack > 0) {
        outReschedule->kind = TIMELINE_EVENT_STATUS_TIMEOUT;
        outReschedule->fireAtTick = currentTick
            + (uint32_t)LIFECYCLE_POISON_RESCHEDULE_TICKS;
        outReschedule->aux0 = LIFECYCLE_STATUS_POISON;
        outReschedule->aux1 = newAttack; /* carry attack through chain */
        return 1; /* reschedule */
    }

    /* Chain terminated — decrement the per-champion counter. */
    if (champ->poisonEventCount > 0) {
        champ->poisonEventCount--;
    }
    return 2; /* terminal tick */
}

int F0837_LIFECYCLE_HandleShieldExpiry_Compat(
    struct LifecycleState_Compat* state,
    int championIndex,
    int isChampionShield,
    int defense)
{
    if (state == 0) return 0;
    if (isChampionShield) {
        if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
        state->champions[championIndex].shieldDefense -= (int16_t)defense;
    } else {
        state->status.partyShieldDefense -= (int16_t)defense;
    }
    return 1;
}

int F0838_LIFECYCLE_HandleMagicExpiry_Compat(
    struct LifecycleState_Compat* state,
    int isFireShield,
    int defense)
{
    if (state == 0) return 0;
    if (isFireShield) {
        state->status.partyFireShieldDefense -= (int16_t)defense;
    } else {
        state->status.partySpellShieldDefense -= (int16_t)defense;
    }
    return 1;
}

int F0839_LIFECYCLE_HandleCounterExpiry_Compat(
    struct LifecycleState_Compat* state,
    int statusKind)
{
    if (state == 0) return 0;
    switch (statusKind) {
    case LIFECYCLE_STATUS_INVISIBILITY:
        if (state->status.invisibilityCount > 0)
            state->status.invisibilityCount--;
        return 1;
    case LIFECYCLE_STATUS_THIEVES_EYE:
        if (state->status.thievesEyeCount > 0)
            state->status.thievesEyeCount--;
        return 1;
    case LIFECYCLE_STATUS_FOOTPRINTS:
        if (state->status.footprintsCount > 0)
            state->status.footprintsCount--;
        return 1;
    default:
        return 0;
    }
}

int F0840_LIFECYCLE_HandleLightExpiry_Compat(
    struct LifecycleState_Compat* state)
{
    if (state == 0) return 0;
    /* Status-expiry counter for C70 light events.  The real light decay
     * physics (F0257/F0864 magicalLightAmount delta + followup scheduling)
     * runs via TIMELINE_EVENT_MAGIC_LIGHT_DECAY in the tick orchestrator.
     * This counter tracks how many C70 status receipts have been consumed
     * by the lifecycle dispatcher. */
    if (state->status.lightEventCount > 0) state->status.lightEventCount--;
    return 1;
}

int F0835_LIFECYCLE_HandleStatusExpiry_Compat(
    struct LifecycleState_Compat* state,
    const struct TimelineEvent_Compat* expired,
    int championIndex,
    struct TimelineEvent_Compat* outRescheduled)
{
    int statusKind;
    if (state == 0 || expired == 0 || outRescheduled == 0) return 0;

    memset(outRescheduled, 0, sizeof(*outRescheduled));
    outRescheduled->kind = TIMELINE_EVENT_INVALID;

    statusKind = expired->aux0;

    switch (statusKind) {
    case LIFECYCLE_STATUS_LIGHT:
        F0840_LIFECYCLE_HandleLightExpiry_Compat(state);
        return 1;
    case LIFECYCLE_STATUS_INVISIBILITY:
    case LIFECYCLE_STATUS_THIEVES_EYE:
    case LIFECYCLE_STATUS_FOOTPRINTS:
        F0839_LIFECYCLE_HandleCounterExpiry_Compat(state, statusKind);
        return 1;
    case LIFECYCLE_STATUS_CHAMPION_SHIELD:
        /* aux1 carries the Defense value assigned at cast time. */
        F0837_LIFECYCLE_HandleShieldExpiry_Compat(
            state, championIndex, /*isChampionShield=*/1, expired->aux1);
        return 1;
    case LIFECYCLE_STATUS_PARTY_SHIELD:
        F0837_LIFECYCLE_HandleShieldExpiry_Compat(
            state, championIndex, /*isChampionShield=*/0, expired->aux1);
        return 1;
    case LIFECYCLE_STATUS_SPELL_SHIELD:
        F0838_LIFECYCLE_HandleMagicExpiry_Compat(
            state, /*isFireShield=*/0, expired->aux1);
        return 1;
    case LIFECYCLE_STATUS_FIRE_SHIELD:
        F0838_LIFECYCLE_HandleMagicExpiry_Compat(
            state, /*isFireShield=*/1, expired->aux1);
        return 1;
    case LIFECYCLE_STATUS_POISON: {
        int damage = 0;
        int newAttack = 0;
        int rc;
        struct ChampionLifecycleState_Compat* champ = 0;
        if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
        champ = &state->champions[championIndex];
        rc = F0836_LIFECYCLE_HandlePoisonTick_Compat(
            champ, expired->aux1, expired->fireAtTick,
            &damage, &newAttack, outRescheduled);
        if (rc > 0) {
            outRescheduled->aux3 = damage;
            outRescheduled->aux4 = championIndex;
        }
        if (rc == 1) {
            outRescheduled->mapIndex = expired->mapIndex;
            outRescheduled->mapX = expired->mapX;
            outRescheduled->mapY = expired->mapY;
            outRescheduled->cell = expired->cell;
        }
        return rc > 0 ? 1 : 0;
    }
    default:
        if (statusKind >= LIFECYCLE_STATUS_MAGIC_MAP_LO
            && statusKind <= LIFECYCLE_STATUS_MAGIC_MAP_HI) {
            /* ReDMCSB CHAMPION.C timeline C80..C83: per-champion
             * magic-map refresh counters (CSB-only extension).
             * aux1 carries the per-champion cell index (0..3)
             * set at cast time by the C18 magic-map spell.  When
             * the timer fires, we decrement the counter and
             * re-emit a refresh event so the map panel keeps
             * drawing the latest scouted layout.  In DM1 PC 3.4
             * the spell is per-party (C18 spell effect); CSB's
             * per-champion split is back-ported here for parity. */
            {
                int cell = (int)expired->aux1;
                if (cell >= 0 && cell < CHAMPION_MAX_PARTY &&
                    state->champions[cell].magicMapRefresh[cell] > 0) {
                    state->champions[cell].magicMapRefresh[cell]--;
                }
            }
            /* Reschedule the next refresh tick so the panel
             * keeps getting the latest scouted map. */
            if (outRescheduled) {
                outRescheduled->kind = TIMELINE_EVENT_STATUS_TIMEOUT;
                outRescheduled->aux0 = (uint8_t)statusKind;
                outRescheduled->aux1 = expired->aux1;
                outRescheduled->aux2 = (uint8_t)championIndex;
            }
            return 1;
        }
        return 0;
    }
}

/* ================================================================
 *  Group C — Move-timer (F0841-F0843)
 * ================================================================ */

uint16_t F0841_LIFECYCLE_ComputeMoveTicks_Compat(
    uint16_t load,
    uint16_t maxLoad,
    unsigned short wounds,
    int footwearIcon)
{
    int ticks;
    int woundTicks;

    /* Port of F0310, CHAMPION.C:1180-1215. BUG0_72: comparison is `>`
     * so load==maxLoad is treated as overloaded; preserved faithfully. */
    if ((int)maxLoad > (int)load) {
        ticks = 2;
        if (((int)load << 3) > ((int)maxLoad * 5)) {
            ticks = 3;
        }
        woundTicks = 1;
    } else {
        int overload = (int)load - (int)maxLoad;
        if (maxLoad == 0) {
            ticks = 4; /* defensive: avoid div-by-zero */
        } else {
            ticks = 4 + ((overload << 2) / (int)maxLoad);
        }
        woundTicks = 2;
    }

    if (wounds & LIFECYCLE_WOUND_FEET) ticks += woundTicks;

    if (footwearIcon == LIFECYCLE_ICON_BOOT_OF_SPEED) {
        ticks -= 1;
        if (ticks < 1) ticks = 1; /* defensive floor */
    }

    if (ticks < 0) ticks = 0;
    if (ticks > 65535) ticks = 65535;
    return (uint16_t)ticks;
}

int F0842_LIFECYCLE_UpdateMoveTimer_Compat(
    struct MoveTimerState_Compat* timer,
    uint32_t currentTick,
    uint16_t moveTicks)
{
    if (timer == 0) return 0;
    timer->lastMoveTick = currentTick;
    timer->cachedMoveTicks = moveTicks;
    timer->nextAllowedTick = currentTick + (uint32_t)moveTicks;
    return 1;
}

int F0843_LIFECYCLE_CanChampionMove_Compat(
    const struct MoveTimerState_Compat* timer,
    uint32_t currentTick)
{
    if (timer == 0) return 0;
    return (currentTick >= timer->nextAllowedTick) ? 1 : 0;
}

/* ================================================================
 *  Group D — Regen (F0844-F0847)
 * ================================================================ */

int F0844_LIFECYCLE_ApplyHealthRegen_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int16_t* currentHealth,
    int16_t currentStamina,
    uint32_t gameTime,
    int isResting,
    int neckSlotIcon)
{
    uint16_t timeCriteria;
    int vitality;
    int gain;
    int newHealth;

    if (champ == 0 || currentHealth == 0) return 0;

    if (*currentHealth >= champ->maxHealth) return 0;
    if ((int)currentStamina < ((int)champ->maxStamina >> 2)) return 0;

    timeCriteria = F0830_LIFECYCLE_ComputeTimeCriteria_Compat(gameTime);
    vitality = (int)champ->statistics[LIFECYCLE_STAT_VITALITY]
                                     [LIFECYCLE_STAT_CURRENT];
    if ((int)timeCriteria >= vitality + 12) return 0;

    gain = ((int)champ->maxHealth >> 7) + 1;
    if (isResting) gain <<= 1;
    if (neckSlotIcon == LIFECYCLE_ICON_EKKHARD_CROSS) {
        gain += (gain >> 1) + 1;
    }

    newHealth = (int)(*currentHealth) + gain;
    if (newHealth > (int)champ->maxHealth) newHealth = (int)champ->maxHealth;
    *currentHealth = (int16_t)newHealth;
    return 1;
}

int F0845_LIFECYCLE_ApplyManaRegen_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int16_t* currentMana,
    int16_t* currentStamina,
    int wizardLevel,
    int priestLevel,
    uint32_t gameTime,
    int isResting)
{
    uint16_t timeCriteria;
    int wisdom;
    int wizPriest;
    int gain;
    int staminaCost;
    int multiplier;
    int newMana;
    int newStamina;

    if (champ == 0 || currentMana == 0 || currentStamina == 0) return 0;

    if (*currentMana > champ->maxMana) {
        /* ReDMCSB CHAMPION.C F0331:2354-2357, outside edition
         * conditionals: excess CurrentMana decreases by exactly one.
         * Rest, maximum mana and time criteria do not scale this branch. */
        --*currentMana;
        return 2;
    }

    if (*currentMana >= champ->maxMana) return 0;

    wizPriest = wizardLevel + priestLevel;
    timeCriteria = F0830_LIFECYCLE_ComputeTimeCriteria_Compat(gameTime);
    wisdom = (int)champ->statistics[LIFECYCLE_STAT_WISDOM]
                                  [LIFECYCLE_STAT_CURRENT];
    if ((int)timeCriteria >= wisdom + wizPriest) return 0;

    gain = ((int)champ->maxMana) / 40;
    if (isResting) gain <<= 1;
    gain += 1;

    multiplier = 16 - wizPriest;
    if (multiplier < 7) multiplier = 7;
    staminaCost = gain * multiplier;

    newStamina = (int)(*currentStamina) - staminaCost;
    if (newStamina < 0) newStamina = 0;
    *currentStamina = (int16_t)newStamina;

    newMana = (int)(*currentMana) + gain;
    if (newMana > (int)champ->maxMana) newMana = (int)champ->maxMana;
    *currentMana = (int16_t)newMana;
    return 1;
}

int F0846_LIFECYCLE_ApplyStatDrift_Compat(
    struct ChampionLifecycleState_Compat* champ, uint32_t gameTime, int isResting)
{
    return F0846_LIFECYCLE_ApplyStatDriftForSource_Compat(champ, gameTime, isResting, 0);
}

int F0846_LIFECYCLE_ApplyStatDriftForSource_Compat(
    struct ChampionLifecycleState_Compat* champ,
    uint32_t gameTime, int isResting, int edition)
{
    /* 1: early Atari, one step at the slow pace; 2: Theron's Quest, one step
     * at the later editions' pace (file offset 0xDBEA). */
    int earlyAtari = edition == 1;
    int i;
    uint32_t period;
    if (champ == 0) return 0;
    /* CHAMPION.C:2450-2455: MEDIA002 keeps mask255 while resting;
     * MEDIA240 reduces the 256-tick period to64 during rest. */
    period = isResting && !earlyAtari ? (uint32_t)LIFECYCLE_STAT_DRIFT_PERIOD_REST
                       : (uint32_t)LIFECYCLE_STAT_DRIFT_PERIOD_NORMAL;
    if (period == 0) return 0;
    if ((gameTime % period) != 0) return 0;

    /* ReDMCSB CHAMPION.C:2458..2468 (F0331 statistic-recovery loop).
     *   for (StatisticIndex = C0_LUCK; StatisticIndex <= C6_ANTIFIRE; StatisticIndex++) {
     *       L1011_puc_Statistic = Champion->Statistics[StatisticIndex];
     *       if (current < maximum) current++;
     *       else if (current > maximum) current -= current / maximum;
     *   }
     * The curv -= curv / maxv clamp is the source-locked "drift
     * toward maximum" recovery is MEDIA240; MEDIA002 uses excess--.
     */
    for (i = 0; i < LIFECYCLE_STAT_COUNT; i++) {
        int maxv = (int)champ->statistics[i][LIFECYCLE_STAT_MAXIMUM];
        int curv = (int)champ->statistics[i][LIFECYCLE_STAT_CURRENT];
        if (curv < maxv) {
            curv += 1;
        } else if (curv > maxv) {
            int step;
            if (edition) {
                /* CHAMPION.C:2450-2476 MEDIA002, not the later ratio. */
                step = 1;
            } else if (maxv > 0) {
                step = curv / maxv;
                if (step < 1) step = 1;
            } else {
                step = 1;
            }
            curv -= step;
        }
        if (curv < 0) curv = 0;
        if (curv > 255) curv = 255;
        champ->statistics[i][LIFECYCLE_STAT_CURRENT] = (uint8_t)curv;
    }
    return 1;
}

int F0847_LIFECYCLE_ApplyTemporaryXPDecay_Compat(
    struct ChampionLifecycleState_Compat* champ)
{
    int i;
    if (champ == 0) return 0;
    for (i = 0; i < LIFECYCLE_SKILL_COUNT; i++) {
        if (champ->skills20[i].temporaryExperience > 0) {
            champ->skills20[i].temporaryExperience--;
        }
    }
    return 1;
}

/* ================================================================
 *  Group E — XP & level-up (F0848-F0853)
 * ================================================================ */

int F0848_LIFECYCLE_ComputeSkillLevelWithPolicy_Compat(
    const struct ChampionLifecycleState_Compat* champ,
    int skillIndex, int ignoreTemporary, enum DM1SkillAccumulatorPolicy policy)
{
    int hidden, base;
    if (!champ || skillIndex < 0 || skillIndex >= LIFECYCLE_SKILL_COUNT) return 1;
    hidden = skillIndex >= LIFECYCLE_HIDDEN_SKILL_FIRST;
    base = hidden ? (skillIndex - LIFECYCLE_HIDDEN_SKILL_FIRST) >> 2 : skillIndex;
    return dm1_skill_accumulator_level(
        (uint32_t)champ->skills20[skillIndex].experience,
        (uint16_t)champ->skills20[skillIndex].temporaryExperience,
        (uint32_t)champ->skills20[base].experience,
        (uint16_t)champ->skills20[base].temporaryExperience,
        hidden, ignoreTemporary, policy);
}

int F0848_LIFECYCLE_ComputeSkillLevel_Compat(
    const struct ChampionLifecycleState_Compat* champ,
    int skillIndex, int ignoreTemporary)
{
    return F0848_LIFECYCLE_ComputeSkillLevelWithPolicy_Compat(
        champ, skillIndex, ignoreTemporary, DM1_SKILL_ACCUMULATOR_SIGNED_EARLY);
}

int F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int skillIndex,
    int experience,
    int mapDifficulty,
    uint32_t gameTime,
    uint32_t lastCreatureAttackTime,
    int* outBaseLevelBefore,
    int* outBaseLevelAfter,
    enum DM1SkillAccumulatorPolicy policy)
{
    int baseIdx;
    int tempAdd;
    uint16_t award;
    int awardEligible;
    int levelBefore;
    int levelAfter;

    if (champ == 0) return 0;
    if (skillIndex < 0 || skillIndex >= LIFECYCLE_SKILL_COUNT) return 0;

    baseIdx = (skillIndex >= LIFECYCLE_HIDDEN_SKILL_FIRST)
        ? ((skillIndex - LIFECYCLE_HIDDEN_SKILL_FIRST) >> 2)
        : skillIndex;
    if (baseIdx < 0) baseIdx = 0;
    if (baseIdx >= LIFECYCLE_HIDDEN_SKILL_FIRST) baseIdx = 0;

    /* ReDMCSB CHAMPION.C F0304:866-885 halves stale combat XP
     * before map multiplication, and doubles ALL hidden skills only
     * strictly inside the recent-attack window. DEFS.H:5708,5794 declares
     * unsigned-long game time and signed-long last attack: the original
     * 32-bit comparisons therefore use unsigned conversion and subtraction,
     * including startup and the -200 sentinel (PROJEXPL.C:5). */
    /* F0304:834 takes a word, and :869 tests it before scaling. Each
     * assignment at :871/:885 wraps to 16 bits, even when it becomes zero.
     * Retain rejection of negative host-side inputs outside that contract. */
    award = experience < 0 ? 0 : (uint16_t)experience;
    if (skillIndex >= LIFECYCLE_SKILL_SWING &&
        skillIndex <= LIFECYCLE_SKILL_SHOOT &&
        lastCreatureAttackTime < (uint32_t)(gameTime - LIFECYCLE_STALE_COMBAT_WINDOW) +
            (policy == DM1_SKILL_ACCUMULATOR_THERON ? 1u : 0u)) { /* 0x4FCE: 150 is stale */
        award >>= 1;
    }
    awardEligible = award != 0;
    if (mapDifficulty > 0)
        award = (uint16_t)((uint32_t)award * (uint32_t)mapDifficulty);
    /* Theron's Quest (0x5018) leaves the first hidden skill out. */
    if (skillIndex >= LIFECYCLE_SKILL_SWING +
            (policy == DM1_SKILL_ACCUMULATOR_THERON ? 1 : 0) &&
        lastCreatureAttackTime > (uint32_t)(gameTime - LIFECYCLE_RECENT_COMBAT_WINDOW))
        award = (uint16_t)((uint32_t)award * 2u);

    /* F0304 CHAMPION.C:882,895 ignores temporary XP for level gains. */
    levelBefore = F0848_LIFECYCLE_ComputeSkillLevelWithPolicy_Compat(
        champ, baseIdx, /*ignoreTemporary=*/1, policy);

    /* Award experience to the hidden skill AND to the base skill.
     * F0304: both get the raw (post-difficulty / post-staleness) value. */
    {
        champ->skills20[skillIndex].experience = dm1_skill_add_permanent_bits(
            champ->skills20[skillIndex].experience, award);
        if (skillIndex != baseIdx) {
            champ->skills20[baseIdx].experience = dm1_skill_add_permanent_bits(
                champ->skills20[baseIdx].experience, award);
        }
    }

    /* ReDMCSB CHAMPION.C F0304:887-895: temporary XP is awarded only
     * to the selected skill. 32000 is an eligibility threshold, not a
     * post-addition cap; the base skill receives permanent XP only. */
    tempAdd = (int)award >> 3;
    if (tempAdd < 1) tempAdd = 1;
    if (tempAdd > 100) tempAdd = 100;
    /* Theron's Quest (0x502E-0x5058) tests the limit the wrong way round: only
     * a skill that already has 32000 gets more, so no hero ever gains any.
     * 0x5035-0x504D keep one byte of the eighth and add the carry of the
     * comparison with 100. */
    if (policy == DM1_SKILL_ACCUMULATOR_THERON) {
        tempAdd = ((int)award >> 3) & 0xff;
        tempAdd = tempAdd < 1 ? 1 : tempAdd >= 100 ? 101 : tempAdd;
        if (((uint16_t)champ->skills20[skillIndex].temporaryExperience >> 8) >= 0x7d)
            champ->skills20[skillIndex].temporaryExperience =
                (int16_t)(champ->skills20[skillIndex].temporaryExperience + tempAdd);
    } else
    if (awardEligible &&
        (policy != DM1_SKILL_ACCUMULATOR_SIGNED_EARLY
            ? (int)(uint16_t)champ->skills20[skillIndex].temporaryExperience
            : (int)champ->skills20[skillIndex].temporaryExperience) < LIFECYCLE_TEMP_XP_CAP) {
        int newTemp = (int)champ->skills20[skillIndex].temporaryExperience + tempAdd;
        champ->skills20[skillIndex].temporaryExperience = (int16_t)newTemp;
    }

    levelAfter = F0848_LIFECYCLE_ComputeSkillLevelWithPolicy_Compat(
        champ, baseIdx, /*ignoreTemporary=*/1, policy);

    if (outBaseLevelBefore) *outBaseLevelBefore = levelBefore;
    if (outBaseLevelAfter)  *outBaseLevelAfter = levelAfter;
    return (levelAfter > levelBefore) ? 1 : 0;
}

int F0849_LIFECYCLE_AddSkillExperience_Compat(
    struct ChampionLifecycleState_Compat* champ, int skillIndex, int experience,
    int mapDifficulty, uint32_t gameTime, uint32_t lastCreatureAttackTime,
    int* outBaseLevelBefore, int* outBaseLevelAfter)
{
    return F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(champ, skillIndex,
        experience, mapDifficulty, gameTime, lastCreatureAttackTime,
        outBaseLevelBefore, outBaseLevelAfter, DM1_SKILL_ACCUMULATOR_SIGNED_EARLY);
}

int F0850_LIFECYCLE_ApplyLevelUp_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int baseSkillIndex,
    int newLevel,
    struct RngState_Compat* rng,
    struct LevelUpMarker_Compat* outMarker)
{
    return F0850_LIFECYCLE_ApplyLevelUpWithAntimagic_Compat(
        champ, baseSkillIndex, newLevel, 4, rng, outMarker);
}

int F0850_LIFECYCLE_ApplyLevelUpWithAntimagic_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int baseSkillIndex, int newLevel, int antimagicModulus,
    struct RngState_Compat* rng,
    struct LevelUpMarker_Compat* outMarker)
{
    int level = newLevel;
    int minorIncrease, majorIncrease;
    int maxH, maxS, maxM;
    int strengthBump = 0;
    int dexterityBump = 0;
    int wisdomBump = 0;
    int vitalityBump = 0;
    int antifireBump = 0;
    int antimagicBump = 0;
    int healthBump = 0;
    int staminaBump = 0;
    int manaBump = 0;

    if (champ == 0) return 0;
    if (antimagicModulus != 3 && antimagicModulus != 4) return 0;
    if (baseSkillIndex < 0 || baseSkillIndex >= LIFECYCLE_HIDDEN_SKILL_FIRST)
        return 0;
    if (level < 2) return 0;

    maxH = (int)champ->maxHealth;
    maxS = (int)champ->maxStamina;
    maxM = (int)champ->maxMana;

    /* ReDMCSB CHAMPION.C F0304:896-975. All classes consume these
     * four draws first, even when parity masks discard a result. Changing
     * the order changes every subsequent draw in the live master stream. */
    minorIncrease = rng_next_mod(rng, 2);
    majorIncrease = 1 + rng_next_mod(rng, 2);
    vitalityBump = rng_next_mod(rng, 2);
    if (baseSkillIndex != LIFECYCLE_SKILL_PRIEST)
        vitalityBump &= level;
    antifireBump = rng_next_mod(rng, 2) & ~level;
    healthBump = level;

    /* Class-specific bonuses; PC/I34 uses M004_RANDOM(4) for
     * priest/wizard antimagic (:966-967), not the earlier/F31 modulo 3. */
    switch (baseSkillIndex) {
    case LIFECYCLE_SKILL_FIGHTER:
        strengthBump = majorIncrease;
        dexterityBump = minorIncrease;
        staminaBump = maxS >> 4;
        healthBump *= 3;
        break;
    case LIFECYCLE_SKILL_NINJA:
        strengthBump = minorIncrease;
        dexterityBump = majorIncrease;
        staminaBump = maxS / 21;
        healthBump <<= 1;
        break;
    case LIFECYCLE_SKILL_WIZARD:
        manaBump = level + (level >> 1);
        wisdomBump = majorIncrease;
        staminaBump = maxS >> 5;
        break;
    case LIFECYCLE_SKILL_PRIEST:
        manaBump = level;
        wisdomBump = minorIncrease;
        staminaBump = maxS / 25;
        healthBump += (level + 1) >> 1;
        break;
    default:
        return 0;
    }

    if (baseSkillIndex == LIFECYCLE_SKILL_PRIEST ||
        baseSkillIndex == LIFECYCLE_SKILL_WIZARD) {
        int manaRandom = rng_next_mod(rng, 4);
        manaBump += manaRandom < level - 1 ? manaRandom : level - 1;
        antimagicBump = rng_next_mod(rng, antimagicModulus);
    }
    healthBump += rng_next_mod(rng, (healthBump >> 1) + 1);
    staminaBump += rng_next_mod(rng, (staminaBump >> 1) + 1);

    /* Apply to stats (maxima). */
    {
        int s;
        s = (int)champ->statistics[LIFECYCLE_STAT_STRENGTH][LIFECYCLE_STAT_MAXIMUM]
             + strengthBump;
        champ->statistics[LIFECYCLE_STAT_STRENGTH][LIFECYCLE_STAT_MAXIMUM]
            = (uint8_t)clamp_int(s, 0, 255);
        s = (int)champ->statistics[LIFECYCLE_STAT_DEXTERITY][LIFECYCLE_STAT_MAXIMUM]
             + dexterityBump;
        champ->statistics[LIFECYCLE_STAT_DEXTERITY][LIFECYCLE_STAT_MAXIMUM]
            = (uint8_t)clamp_int(s, 0, 255);
        s = (int)champ->statistics[LIFECYCLE_STAT_WISDOM][LIFECYCLE_STAT_MAXIMUM]
             + wisdomBump;
        champ->statistics[LIFECYCLE_STAT_WISDOM][LIFECYCLE_STAT_MAXIMUM]
            = (uint8_t)clamp_int(s, 0, 255);
        s = (int)champ->statistics[LIFECYCLE_STAT_VITALITY][LIFECYCLE_STAT_MAXIMUM]
             + vitalityBump;
        champ->statistics[LIFECYCLE_STAT_VITALITY][LIFECYCLE_STAT_MAXIMUM]
            = (uint8_t)clamp_int(s, 0, 255);
        s = (int)champ->statistics[LIFECYCLE_STAT_ANTIFIRE][LIFECYCLE_STAT_MAXIMUM]
             + antifireBump;
        champ->statistics[LIFECYCLE_STAT_ANTIFIRE][LIFECYCLE_STAT_MAXIMUM]
            = (uint8_t)clamp_int(s, 0, 255);
        s = (int)champ->statistics[LIFECYCLE_STAT_ANTIMAGIC][LIFECYCLE_STAT_MAXIMUM]
             + antimagicBump;
        champ->statistics[LIFECYCLE_STAT_ANTIMAGIC][LIFECYCLE_STAT_MAXIMUM]
            = (uint8_t)clamp_int(s, 0, 255);
    }

    /* Apply HP / Stamina / Mana bumps with caps. */
    maxH += healthBump;
    if (maxH > LIFECYCLE_MAX_HEALTH_CAP) maxH = LIFECYCLE_MAX_HEALTH_CAP;
    if (maxH > 65535) maxH = 65535;
    champ->maxHealth = (uint16_t)maxH;

    maxS += staminaBump;
    if (maxS > LIFECYCLE_MAX_STAMINA_CAP) maxS = LIFECYCLE_MAX_STAMINA_CAP;
    if (maxS > 65535) maxS = 65535;
    champ->maxStamina = (uint16_t)maxS;

    maxM += manaBump;
    if (maxM > LIFECYCLE_MAX_MANA_CAP) maxM = LIFECYCLE_MAX_MANA_CAP;
    if (maxM > 65535) maxM = 65535;
    champ->maxMana = (uint16_t)maxM;

    if (outMarker) {
        outMarker->championIndex = -1; /* caller fills */
        outMarker->baseSkillIndex = baseSkillIndex;
        outMarker->previousLevel = level - 1;
        outMarker->newLevel = level;
    }
    return 1;
}

/* F0304 in Theron's Quest, file offsets 0x507D-0x51E8. A fighter's health does
 * not rise three times as fast, a priest's wisdom takes the larger step, and
 * the sixteenth of the stamina is kept in one byte. */
int F0850T_LIFECYCLE_ApplyTheronLevelUp_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int baseSkillIndex, int level, struct RngState_Compat* rng,
    struct LevelUpMarker_Compat* outMarker)
{
    static const int divisor[4] = {16, 21, 25, 32};
    static const int first[4] = {LIFECYCLE_STAT_STRENGTH, LIFECYCLE_STAT_DEXTERITY,
                                 LIFECYCLE_STAT_WISDOM, LIFECYCLE_STAT_WISDOM};
    int minor, major, health = level, stamina, mana = 0, value, i;
    int bump[LIFECYCLE_STAT_COUNT] = {0};
    if (!champ || !rng || baseSkillIndex < 0 || baseSkillIndex > 3 || level < 2)
        return 0;
    minor = rng_next_mod(rng, 2);
    major = 1 + rng_next_mod(rng, 2);
    value = rng_next_mod(rng, 2);
    bump[LIFECYCLE_STAT_VITALITY] =
        baseSkillIndex == LIFECYCLE_SKILL_PRIEST ? value : value & level;
    bump[LIFECYCLE_STAT_ANTIFIRE] = rng_next_mod(rng, 2) & ~level;
    bump[first[baseSkillIndex]] = major;
    stamina = ((int)champ->maxStamina / divisor[baseSkillIndex]) & 0xff;
    if (baseSkillIndex == LIFECYCLE_SKILL_FIGHTER) {
        bump[LIFECYCLE_STAT_DEXTERITY] = minor;
    } else if (baseSkillIndex == LIFECYCLE_SKILL_NINJA) {
        bump[LIFECYCLE_STAT_STRENGTH] = minor;
        health = level * 2;
    } else {
        if (baseSkillIndex == LIFECYCLE_SKILL_PRIEST) {
            mana = level;
            health = level + ((level + 1) >> 1);
        } else {
            mana = level + (level >> 1);
        }
        value = rng_next_mod(rng, 4);
        mana += value < level - 1 ? value : level - 1;
        bump[LIFECYCLE_STAT_ANTIMAGIC] = rng_next_mod(rng, 4);
    }
    health = (health + rng_next_mod(rng, (health >> 1) + 1)) & 0xff;
    stamina = (stamina + rng_next_mod(rng, (stamina >> 1) + 1)) & 0xff;
    for (i = 0; i < LIFECYCLE_STAT_COUNT; ++i) if (bump[i]) {
        uint8_t* maximum = &champ->statistics[i][LIFECYCLE_STAT_MAXIMUM];
        *maximum = (uint8_t)clamp_int(*maximum + bump[i], 0, 255);
    }
    champ->maxHealth = (uint16_t)clamp_int((int)champ->maxHealth + health, 0,
                                           LIFECYCLE_MAX_HEALTH_CAP);
    champ->maxStamina = (uint16_t)clamp_int((int)champ->maxStamina + stamina, 0,
                                            LIFECYCLE_MAX_STAMINA_CAP);
    champ->maxMana = (uint16_t)clamp_int((int)champ->maxMana + mana, 0,
                                         LIFECYCLE_MAX_MANA_CAP);
    if (outMarker) {
        outMarker->championIndex = -1; /* caller fills */
        outMarker->baseSkillIndex = baseSkillIndex;
        outMarker->previousLevel = level - 1;
        outMarker->newLevel = level;
    }
    return 1;
}

int F0851_LIFECYCLE_AwardCombatXP_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int championIndex,
    int physicalSkillIndex,
    int experience,
    int mapDifficulty,
    uint32_t gameTime,
    uint32_t lastCreatureAttackTime,
    struct RngState_Compat* rng,
    struct LevelUpMarker_Compat* outMarker)
{
    int levelBefore = 0;
    int levelAfter = 0;
    int rc;

    if (champ == 0) return 0;
    if (physicalSkillIndex < LIFECYCLE_SKILL_SWING
        || physicalSkillIndex > LIFECYCLE_SKILL_SHOOT) return 0;

    rc = F0849_LIFECYCLE_AddSkillExperience_Compat(
        champ, physicalSkillIndex, experience, mapDifficulty,
        gameTime, lastCreatureAttackTime, &levelBefore, &levelAfter);

    if (rc == 1 && levelAfter > levelBefore) {
        int baseIdx = (physicalSkillIndex - LIFECYCLE_HIDDEN_SKILL_FIRST) >> 2;
        F0850_LIFECYCLE_ApplyLevelUp_Compat(
            champ, baseIdx, levelAfter, rng, outMarker);
        if (outMarker) outMarker->championIndex = championIndex;
        return 1;
    }
    if (outMarker) {
        outMarker->championIndex = championIndex;
        outMarker->baseSkillIndex = (physicalSkillIndex - LIFECYCLE_HIDDEN_SKILL_FIRST) >> 2;
        outMarker->previousLevel = levelBefore;
        outMarker->newLevel = levelAfter;
    }
    return 0;
}

int F0852_LIFECYCLE_AwardMagicXP_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int championIndex,
    int magicSkillIndex,
    int experience,
    int mapDifficulty,
    uint32_t gameTime,
    uint32_t lastCreatureAttackTime,
    struct RngState_Compat* rng,
    struct LevelUpMarker_Compat* outMarker)
{
    int levelBefore = 0;
    int levelAfter = 0;
    int rc;

    if (champ == 0) return 0;
    if (magicSkillIndex < LIFECYCLE_SKILL_IDENTIFY
        || magicSkillIndex > LIFECYCLE_SKILL_WATER) return 0;

    rc = F0849_LIFECYCLE_AddSkillExperience_Compat(
        champ, magicSkillIndex, experience, mapDifficulty,
        gameTime, lastCreatureAttackTime, &levelBefore, &levelAfter);

    if (rc == 1 && levelAfter > levelBefore) {
        int baseIdx = (magicSkillIndex - LIFECYCLE_HIDDEN_SKILL_FIRST) >> 2;
        F0850_LIFECYCLE_ApplyLevelUp_Compat(
            champ, baseIdx, levelAfter, rng, outMarker);
        if (outMarker) outMarker->championIndex = championIndex;
        return 1;
    }
    if (outMarker) {
        outMarker->championIndex = championIndex;
        outMarker->baseSkillIndex = (magicSkillIndex - LIFECYCLE_HIDDEN_SKILL_FIRST) >> 2;
        outMarker->previousLevel = levelBefore;
        outMarker->newLevel = levelAfter;
    }
    return 0;
}

int F0853_LIFECYCLE_AwardKillXP_Compat(
    struct ChampionLifecycleState_Compat* champ,
    int championIndex,
    int creatureType,
    int* outAwarded)
{
    /* ReDMCSB CHAMPION.C:823-895 (F0304_CHAMPION_AddSkillExperience):
     * Fontanel does NOT have a separate kill-XP function.  XP is
     * awarded per-hit via F0304 (mapped to F0849_AddSkillExperience
     * in Phase 16), with the skill level deltas
     * (F0303_GetSkillLevel before/after) producing the
     * "level-up" event.  v1 returns 0 (no-op) and reports 0
     * awarded to prevent double-counting with Phase 13's
     * unclaimed-kill markers; callers that need hit-XP must call
     * the per-attack F0849 path.  See CHAMPION.C:823-895 for the
     * original F0304 implementation. */
    (void)champ;
    (void)championIndex;
    (void)creatureType;
    if (outAwarded) *outAwarded = 0;
    return 0;
}

/* ================================================================
 *  Group F — Emission helpers (F0854-F0856)
 * ================================================================ */

int F0854_LIFECYCLE_EmitTimelineEvent_Compat(
    int kind,
    uint32_t fireAtTick,
    int championIndex,
    int aux0,
    int aux1,
    struct TimelineEvent_Compat* outEvent)
{
    if (outEvent == 0) return 0;
    memset(outEvent, 0, sizeof(*outEvent));
    outEvent->kind = kind;
    outEvent->fireAtTick = fireAtTick;
    outEvent->mapIndex = -1;
    outEvent->mapX = -1;
    outEvent->mapY = -1;
    outEvent->cell = -1;
    outEvent->aux0 = aux0;
    outEvent->aux1 = aux1;
    outEvent->aux2 = championIndex;
    outEvent->aux3 = 0;
    outEvent->aux4 = 0;
    return 1;
}

int F0855_LIFECYCLE_ScheduleNextHungerThirst_Compat(
    uint32_t currentTick,
    int championIndex,
    struct TimelineEvent_Compat* outEvent)
{
    return F0854_LIFECYCLE_EmitTimelineEvent_Compat(
        TIMELINE_EVENT_HUNGER_THIRST,
        currentTick + 1u,
        championIndex,
        /*aux0=*/championIndex,
        /*aux1=*/0,
        outEvent);
}

int F0856_LIFECYCLE_BuildLevelUpMarker_Compat(
    int championIndex,
    int baseSkillIndex,
    int previousLevel,
    int newLevel,
    struct LevelUpMarker_Compat* outMarker)
{
    if (outMarker == 0) return 0;
    outMarker->championIndex = championIndex;
    outMarker->baseSkillIndex = baseSkillIndex;
    outMarker->previousLevel = previousLevel;
    outMarker->newLevel = newLevel;
    return 1;
}

/* ================================================================
 *  Group G — Serialisation (F0857-F0859)
 * ================================================================ */

static void skill_state_ser(const struct SkillState_Compat* s, unsigned char* p) {
    write_i32_le(p + 0, s->experience);
    write_i16_le(p + 4, s->temporaryExperience);
    write_u8(p + 6, s->padding[0]);
    write_u8(p + 7, s->padding[1]);
}

static void skill_state_de(struct SkillState_Compat* s, const unsigned char* p) {
    s->experience = read_i32_le(p + 0);
    s->temporaryExperience = read_i16_le(p + 4);
    s->padding[0] = (uint8_t)read_u8(p + 6);
    s->padding[1] = (uint8_t)read_u8(p + 7);
}

static void move_timer_ser(const struct MoveTimerState_Compat* m, unsigned char* p) {
    write_u32_le(p + 0, m->lastMoveTick);
    write_u32_le(p + 4, m->nextAllowedTick);
    write_u16_le(p + 8, m->cachedMoveTicks);
    write_u8(p + 10, m->padding[0]);
    write_u8(p + 11, m->padding[1]);
}

static void move_timer_de(struct MoveTimerState_Compat* m, const unsigned char* p) {
    m->lastMoveTick = read_u32_le(p + 0);
    m->nextAllowedTick = read_u32_le(p + 4);
    m->cachedMoveTicks = read_u16_le(p + 8);
    m->padding[0] = (uint8_t)read_u8(p + 10);
    m->padding[1] = (uint8_t)read_u8(p + 11);
}

static void status_ser(const struct StatusEffectState_Compat* s, unsigned char* p) {
    write_i16_le(p + 0, s->partyShieldDefense);
    write_i16_le(p + 2, s->partySpellShieldDefense);
    write_i16_le(p + 4, s->partyFireShieldDefense);
    write_u16_le(p + 6, s->invisibilityCount);
    write_u16_le(p + 8, s->thievesEyeCount);
    write_u16_le(p + 10, s->footprintsCount);
    write_u16_le(p + 12, s->lightEventCount);
    write_u8(p + 14, s->padding[0]);
    write_u8(p + 15, s->padding[1]);
}

static void status_de(struct StatusEffectState_Compat* s, const unsigned char* p) {
    s->partyShieldDefense = read_i16_le(p + 0);
    s->partySpellShieldDefense = read_i16_le(p + 2);
    s->partyFireShieldDefense = read_i16_le(p + 4);
    s->invisibilityCount = read_u16_le(p + 6);
    s->thievesEyeCount = read_u16_le(p + 8);
    s->footprintsCount = read_u16_le(p + 10);
    s->lightEventCount = read_u16_le(p + 12);
    s->padding[0] = (uint8_t)read_u8(p + 14);
    s->padding[1] = (uint8_t)read_u8(p + 15);
}

static void rest_ser(const struct RestState_Compat* r, unsigned char* p) {
    write_u8(p + 0, r->isResting);
    write_u8(p + 1, r->interruptReason);
    write_u8(p + 2, r->padding[0]);
    write_u8(p + 3, r->padding[1]);
    write_u32_le(p + 4, r->restStartTick);
    write_u32_le(p + 8, r->lastMovementTime);
}

static void rest_de(struct RestState_Compat* r, const unsigned char* p) {
    r->isResting = (uint8_t)read_u8(p + 0);
    r->interruptReason = (uint8_t)read_u8(p + 1);
    r->padding[0] = (uint8_t)read_u8(p + 2);
    r->padding[1] = (uint8_t)read_u8(p + 3);
    r->restStartTick = read_u32_le(p + 4);
    r->lastMovementTime = read_u32_le(p + 8);
}

static void champ_life_ser(
    const struct ChampionLifecycleState_Compat* c,
    unsigned char* p)
{
    int i, j;
    int off = 0;
    for (i = 0; i < LIFECYCLE_SKILL_COUNT; i++) {
        skill_state_ser(&c->skills20[i], p + off);
        off += SKILL_STATE_SERIALIZED_SIZE;
    }
    move_timer_ser(&c->moveTimer, p + off);
    off += MOVE_TIMER_STATE_SERIALIZED_SIZE;
    /* off = 172 */
    write_i16_le(p + off, c->shieldDefense); off += 2;      /* 174 */
    write_u8(p + off, c->poisonEventCount);  off += 1;      /* 175 */
    write_u8(p + off, c->padding);           off += 1;      /* 176 */
    write_i16_le(p + off, c->food);          off += 2;      /* 178 */
    write_i16_le(p + off, c->water);         off += 2;      /* 180 */
    for (i = 0; i < LIFECYCLE_STAT_COUNT; i++) {
        for (j = 0; j < 3; j++) {
            write_u8(p + off, c->statistics[i][j]);
            off += 1;
        }
    }
    /* off = 201 */
    write_u8(p + off, c->statPadding);       off += 1;      /* 202 */
    write_u16_le(p + off, c->maxHealth);     off += 2;      /* 204 */
    write_u16_le(p + off, c->maxStamina);    off += 2;      /* 206 */
    write_u16_le(p + off, c->maxMana);       off += 2;      /* 208 */
}

static void champ_life_de(
    struct ChampionLifecycleState_Compat* c,
    const unsigned char* p)
{
    int i, j;
    int off = 0;
    for (i = 0; i < LIFECYCLE_SKILL_COUNT; i++) {
        skill_state_de(&c->skills20[i], p + off);
        off += SKILL_STATE_SERIALIZED_SIZE;
    }
    move_timer_de(&c->moveTimer, p + off);
    off += MOVE_TIMER_STATE_SERIALIZED_SIZE;
    c->shieldDefense = read_i16_le(p + off); off += 2;
    c->poisonEventCount = (uint8_t)read_u8(p + off); off += 1;
    c->padding = (uint8_t)read_u8(p + off); off += 1;
    c->food = read_i16_le(p + off); off += 2;
    c->water = read_i16_le(p + off); off += 2;
    for (i = 0; i < LIFECYCLE_STAT_COUNT; i++) {
        for (j = 0; j < 3; j++) {
            c->statistics[i][j] = (uint8_t)read_u8(p + off);
            off += 1;
        }
    }
    c->statPadding = (uint8_t)read_u8(p + off); off += 1;
    c->maxHealth = (int16_t)read_u16_le(p + off); off += 2;
    c->maxStamina = (int16_t)read_u16_le(p + off); off += 2;
    c->maxMana = (int16_t)read_u16_le(p + off); off += 2;
}

int F0857_LIFECYCLE_Serialize_Compat(
    const struct LifecycleState_Compat* state,
    unsigned char* outBuf,
    int outBufSize)
{
    int i, off;
    if (state == 0 || outBuf == 0) return 0;
    if (outBufSize < LIFECYCLE_STATE_SERIALIZED_SIZE) return 0;

    memset(outBuf, 0, LIFECYCLE_STATE_SERIALIZED_SIZE);

    off = 0;
    for (i = 0; i < CHAMPION_MAX_PARTY; i++) {
        champ_life_ser(&state->champions[i], outBuf + off);
        off += CHAMPION_LIFECYCLE_STATE_SERIALIZED_SIZE;
    }
    status_ser(&state->status, outBuf + off);
    off += STATUS_EFFECT_STATE_SERIALIZED_SIZE;
    rest_ser(&state->rest, outBuf + off);
    off += REST_STATE_SERIALIZED_SIZE;
    write_u32_le(outBuf + off, state->lastCreatureAttackTime); off += 4;
    write_u32_le(outBuf + off, state->gameTime);               off += 4;
    write_u8(outBuf + off, state->padding[0]); off += 1;
    write_u8(outBuf + off, state->padding[1]); off += 1;
    write_u8(outBuf + off, state->padding[2]); off += 1;
    write_u8(outBuf + off, state->padding[3]); off += 1;
    return 1;
}

int F0858_LIFECYCLE_Deserialize_Compat(
    struct LifecycleState_Compat* state,
    const unsigned char* buf,
    int bufSize)
{
    int i, off;
    if (state == 0 || buf == 0) return 0;
    if (bufSize < LIFECYCLE_STATE_SERIALIZED_SIZE) return 0;

    memset(state, 0, sizeof(*state));

    off = 0;
    for (i = 0; i < CHAMPION_MAX_PARTY; i++) {
        champ_life_de(&state->champions[i], buf + off);
        off += CHAMPION_LIFECYCLE_STATE_SERIALIZED_SIZE;
    }
    status_de(&state->status, buf + off);
    off += STATUS_EFFECT_STATE_SERIALIZED_SIZE;
    rest_de(&state->rest, buf + off);
    off += REST_STATE_SERIALIZED_SIZE;
    state->lastCreatureAttackTime = read_u32_le(buf + off); off += 4;
    state->gameTime = read_u32_le(buf + off);               off += 4;
    state->padding[0] = (uint8_t)read_u8(buf + off); off += 1;
    state->padding[1] = (uint8_t)read_u8(buf + off); off += 1;
    state->padding[2] = (uint8_t)read_u8(buf + off); off += 1;
    state->padding[3] = (uint8_t)read_u8(buf + off); off += 1;
    return 1;
}

int F0859_LIFECYCLE_Init_Compat(
    struct LifecycleState_Compat* state,
    const struct PartyState_Compat* party)
{
    int i, j;
    if (state == 0) return 0;

    memset(state, 0, sizeof(*state));

    /* ReDMCSB PROJEXPL.C:5 initializes G0361 to signed -200. Preserve
     * its 32-bit representation for F0304's unsigned time comparisons. */
    state->lastCreatureAttackTime = UINT32_MAX - 199u;

    if (party == 0) return 1; /* Default clocks are valid without a party. */

    for (i = 0; i < CHAMPION_MAX_PARTY; i++) {
        const struct ChampionState_Compat* src = &party->champions[i];
        struct ChampionLifecycleState_Compat* dst = &state->champions[i];

        /* Sign-extend Phase 10 uint8 food/water into Phase 18 int16.
         * Phase 10 range is [0..255] so direct widening preserves
         * semantics. When Phase 10 inherits a save from Fontanel, the
         * load-path responsible for sign-extension lives here. */
        dst->food  = (int16_t)src->food;
        dst->water = (int16_t)src->water;

        /* Seed 20-skill array from Phase 10's 4 base skills. */
        for (j = 0; j < CHAMPION_SKILL_COUNT; j++) {
            int32_t exp = (int32_t)src->skillExperience[j];
            if (exp < 0) exp = 0;
            dst->skills20[j].experience = exp;
        }

        /* Seed max H/S/M from Phase 10 triples. */
        dst->maxHealth = src->hp.maximum;
        dst->maxStamina = src->stamina.maximum;
        dst->maxMana = src->mana.maximum;

        /* Seed statistics rows from Phase 10 current/max attributes.
         * Order mapping: Phase 10 CHAMPION_ATTR_* uses STR=0,DEX=1,
         * WIS=2,VIT=3,ANTIMAGIC=4,ANTIFIRE=5. Phase 18 stat[1..6]
         * mirrors this; stat[0] (Luck) has no Phase 10 backing and
         * stays zero. */
        for (j = 0; j < LIFECYCLE_STAT_COUNT; j++) {
            dst->statistics[j][LIFECYCLE_STAT_CURRENT] = 0;
            dst->statistics[j][LIFECYCLE_STAT_MAXIMUM] = 0;
            dst->statistics[j][LIFECYCLE_STAT_MINIMUM] = 0;
        }
        for (j = 0; j < CHAMPION_ATTR_COUNT; j++) {
            unsigned short current = 0;
            unsigned short maximum = 0;
            if (F0677_CHAMPION_GetAttributeStatisticRow_Compat(src, j,
                    &current, &maximum)) {
                const int dstIndex = j + 1;
                dst->statistics[dstIndex][LIFECYCLE_STAT_CURRENT]
                    = (uint8_t)clamp_int((int)current, 0, 255);
                dst->statistics[dstIndex][LIFECYCLE_STAT_MAXIMUM]
                    = (uint8_t)clamp_int((int)maximum, 0, 255);
            }
        }
    }
    return 1;
}
