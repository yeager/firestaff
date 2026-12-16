#ifndef FIRESTAFF_CSB_V1_CHARACTER_PC34_COMPAT_H
#define FIRESTAFF_CSB_V1_CHARACTER_PC34_COMPAT_H

#include <stddef.h>
#include <stdint.h>

/* CSB V1 Character System
 *
 * CSB uses imported DM1 champions. Champions are imported from DM1 save
 * files via the CSB Utility Disk flow. Key differences from DM1:
 * - Champions are not created in CSB; they are imported from DM1 saves
 * - The champion creation hall is replaced by the utility disk import UI
 * - Reincarnation (not available in DM1) applies stat halving + skill reset
 * - Resurrection restores a dead champion without stat penalty
 *
 * Source: CSBWin/Character.cpp (5528 lines)
 * Source: CSBWin/SaveGame.cpp (2953 lines) — DM1 import + save/load
 * Source: CSBWin/CedtData.cpp — champion editor / utility disk data
 * Base:   ReDMCSB CHAMPION.C (F0284-F0330), REVIVE.C, CEDT*.C
 */

#define CSB_V1_MAX_CHAMPIONS     4
#define CSB_V1_SLOT_COUNT       30
#define CSB_V1_MAX_NAME_LEN     15
/* ReDMCSB DEFS.H CHAMPION: Name[8], Title[20].  The F31 C06 editor
 * intentionally exposes all nineteen title characters. */
#define CSB_V1_MAX_TITLE_LEN    19
#define CSB_V1_SKILL_COUNT      16
#define CSB_V1_FULL_SKILL_COUNT 20
#define CSB_V1_STAT_COUNT        7  /* STR, DEX, WIS, VIT, ANTIMAGIC, ANTIFIRE, LUCK */
#define CSB_V1_STAT_STR          0
#define CSB_V1_STAT_DEX          1
#define CSB_V1_STAT_WIS          2
#define CSB_V1_STAT_VIT          3
#define CSB_V1_STAT_ANTIMAGIC    4
#define CSB_V1_STAT_ANTIFIRE     5
#define CSB_V1_STAT_LUCK         6

/* Skill rank levels — CSB adds NEOPHYTE below DM1's NOVICE */
#define CSB_V1_RANK_NEOPHYTE   0   /* CSB-only: new lowest rank */
#define CSB_V1_RANK_NOVICE     1   /* DM1's lowest rank */
#define CSB_V1_RANK_APPRENTICE 2
#define CSB_V1_RANK_JOURNEYMAN 3
#define CSB_V1_RANK_CRAFTSMAN  4
#define CSB_V1_RANK_ARTISAN    5
#define CSB_V1_RANK_ADEPT      6
#define CSB_V1_RANK_EXPERT     7
#define CSB_V1_RANK_MASTER     8
#define CSB_V1_RANK_GRAND_MASTER 9
#define CSB_V1_RANK_COUNT      10

/* Champion attribute bit flags */
#define CSB_V1_CHAMPION_ATTRIBUTE_NONE         0x0000
#define CSB_V1_CHAMPION_ATTRIBUTE_STATISTICS    0x0100
#define CSB_V1_CHAMPION_ATTRIBUTE_WOUNDS        0x2000
#define CSB_V1_CHAMPION_ATTRIBUTE_LOAD          0x0200
#define CSB_V1_CHAMPION_ATTRIBUTE_ICON         0x0400  /* champion has icon on minimap */
#define CSB_V1_CHAMPION_ATTRIBUTE_DEAD          0x0800  /* champion is dead */
#define CSB_V1_CHAMPION_ATTRIBUTE_NEEDS_RENAME 0x1000  /* reincarnate requires rename */
#define CSB_V1_CHAMPION_ATTRIBUTE_NEOPHYTE_MODE 0x2000  /* neophyte skill display mode */
/* ReDMCSB C15_CHAMPION_INFO_ATTRIBUTES preserves only this bit while
 * F7090_MakeNewAdventure normalizes an imported party. */
#define CSB_V1_CHAMPION_ATTRIBUTE_MALE          0x0010

/* Champion action indices (F0xx) */
#define CSB_V1_ACTION_NONE          0xFF
#define CSB_V1_ACTION_REST          0x00
#define CSB_V1_ACTION_ATTACK        0x01
#define CSB_V1_ACTION_DEFEND        0x02
#define CSB_V1_ACTION_CAST          0x03
#define CSB_V1_ACTION_USE           0x04
#define CSB_V1_ACTION_GET           0x05
#define CSB_V1_ACTION_DROP          0x06
#define CSB_V1_ACTION_MOVE          0x07

/* ReDMCSB DEFS.H C00_SLOT_READY_HAND through C29_SLOT_BACKPACK_LINE1_9.
 * These are the raw M516.Champion.Slots[] offsets, deliberately not visual
 * panel order.  C30..C35 are container slots and do not belong to this
 * 30-word champion record. */
#define CSB_V1_SLOT_READY_HAND          0
#define CSB_V1_SLOT_ACTION_HAND         1
#define CSB_V1_SLOT_HEAD                2
#define CSB_V1_SLOT_TORSO               3
#define CSB_V1_SLOT_LEGS                4
#define CSB_V1_SLOT_FEET                5
#define CSB_V1_SLOT_POUCH_2             6
#define CSB_V1_SLOT_QUIVER_LINE2_1      7
#define CSB_V1_SLOT_QUIVER_LINE1_2      8
#define CSB_V1_SLOT_QUIVER_LINE2_2      9
#define CSB_V1_SLOT_NECK               10
#define CSB_V1_SLOT_POUCH_1            11
#define CSB_V1_SLOT_QUIVER_LINE1_1     12
#define CSB_V1_SLOT_BACKPACK_LINE1_1   13
#define CSB_V1_SLOT_BACKPACK_LINE2_2   14
#define CSB_V1_SLOT_BACKPACK_LINE2_3   15
#define CSB_V1_SLOT_BACKPACK_LINE2_4   16
#define CSB_V1_SLOT_BACKPACK_LINE2_5   17
#define CSB_V1_SLOT_BACKPACK_LINE2_6   18
#define CSB_V1_SLOT_BACKPACK_LINE2_7   19
#define CSB_V1_SLOT_BACKPACK_LINE2_8   20
#define CSB_V1_SLOT_BACKPACK_LINE2_9   21
#define CSB_V1_SLOT_BACKPACK_LINE1_2   22
#define CSB_V1_SLOT_BACKPACK_LINE1_3   23
#define CSB_V1_SLOT_BACKPACK_LINE1_4   24
#define CSB_V1_SLOT_BACKPACK_LINE1_5   25
#define CSB_V1_SLOT_BACKPACK_LINE1_6   26
#define CSB_V1_SLOT_BACKPACK_LINE1_7   27
#define CSB_V1_SLOT_BACKPACK_LINE1_8   28
#define CSB_V1_SLOT_BACKPACK_LINE1_9   29

/* Cell (view position) values — normalized 0-3 */
#define CSB_V1_CELL_FRONT_LEFT      0
#define CSB_V1_CELL_FRONT           1
#define CSB_V1_CELL_RIGHT           2
#define CSB_V1_CELL_BACK            3

/* Direction values */
#define CSB_V1_DIR_NORTH            0
#define CSB_V1_DIR_EAST             1
#define CSB_V1_DIR_SOUTH            2
#define CSB_V1_DIR_WEST             3

/* Champion portrait index range */
#define CSB_V1_PORTRAIT_MIN         0
#define CSB_V1_PORTRAIT_MAX        15

/* Statistic index: MINIMUM / CURRENT / MAXIMUM triples */
#define CSB_V1_STAT_MIN             0
#define CSB_V1_STAT_CUR             1
#define CSB_V1_STAT_MAX             2

/* DM1 champion save record size (bytes) — header + 4×116 bytes */
#define CSB_V1_DM1_SAVE_MIN_SIZE    (24 + 4 * 116)

/* Portrait bitmap dimensions (from ReDMCSB) */
#define CSB_V1_PORTRAIT_WIDTH       32
#define CSB_V1_PORTRAIT_HEIGHT       29
#define CSB_V1_PORTRAIT_BYTE_WIDTH   128  /* 4 bytes/pixel × 32 wide, planar */
#define CSB_V1_PORTRAIT_BYTE_COUNT  3712 /* 128 × 29 */

/* Reincarnate vs Resurrect command indices */
#define CSB_V1_COMMAND_RESURRECT    0xA0  /* C160_COMMAND_CLICK_IN_PANEL_RESURRECT */
#define CSB_V1_COMMAND_REINCARNATE  0xA1  /* C161_COMMAND_CLICK_IN_PANEL_REINCARNATE */

/* ── CSB V1 Champion structure ────────────────────────────────────── */
/* Aligned to ReDMCSB CHAMPION structure (including portrait).
 * Size on 68k: 800 bytes (320 bytes champion + 480 bytes portrait).
 * On x86/ARM (32-bit int): approximately 832 bytes. */
typedef struct {
    /* ── Core identity ── */
    char     Name[CSB_V1_MAX_NAME_LEN + 1];          /*  0  offset 0 */
    char     Title[CSB_V1_MAX_TITLE_LEN + 1];         /* F31 source: 20 bytes */

    /* ── Portrait bitmap (planar, 32×29, 128×29 bytes) ── */
    uint8_t  Portrait[CSB_V1_PORTRAIT_BYTE_COUNT];   /* 32  offset 32 */

    /* ── Vitals (16-bit, current + max) ── */
    int16_t  CurrentHealth;                            /* 3744 */
    int16_t  MaximumHealth;                            /* 3746 */
    int16_t  CurrentStamina;                          /* 3748 */
    int16_t  MaximumStamina;                          /* 3750 */
    int16_t  CurrentMana;                             /* 3752 */
    int16_t  MaximumMana;                             /* 3754 */

    /* ── 7 statistics × 3 (min/current/max) ── */
    /* Index: 0=STR, 1=DEX, 2=WIS, 3=VIT, 4=ANTIMAGIC, 5=ANTIFIRE, 6=LUCK */
    uint16_t Statistics[CSB_V1_STAT_COUNT][3];        /* 3756 — 7×3×2 = 42 bytes */

    /* ── 16 skills (0–255 each) ── */
    uint8_t  Skills[CSB_V1_SKILL_COUNT];              /* 3798 */
    uint8_t  SkillExperienceValid;                    /* CSBWin full 20-skill XP state imported */
    uint8_t  PaddingSkills[3];                        /* alignment padding */
    uint32_t SkillExperience[CSB_V1_FULL_SKILL_COUNT];
    int16_t  SkillTemporaryExperience[CSB_V1_FULL_SKILL_COUNT];

    /* ── 30 equipment slots (THING values) ── */
    uint16_t Slots[CSB_V1_SLOT_COUNT];                 /* 3814 — 30×2 = 60 bytes */

    /* ── Position and orientation ── */
    uint8_t  Cell;                                     /* 3874  view cell (0-3, normalized to party dir) */
    uint8_t  Direction;                                /* 3875  champion facing direction (0-3) */
    uint16_t DirectionMaximumDamageReceived;           /* 3876 */
    int16_t  CsbWinWord24;
    uint8_t  CsbWinByte30;
    uint8_t  CsbWinByte31;
    int8_t   Incantation[4];
    int8_t   CsbWinByte33;
    uint8_t  CsbWinFacing3;
    uint8_t  CsbWinUByte43;
    uint8_t  PaddingCsbWinBody;

    /* ── Status ── */
    uint8_t  ActionIndex;                             /* 3878  F0xx action code */
    uint8_t  SymbolStep;                              /* F7090 resets to zero */
    uint16_t MaximumDamageReceived;                   /* F7090 resets to zero */
    int16_t  EnableActionEventIndex;                  /* 3879 */
    int16_t  HideDamageReceivedEventIndex;            /* 3881 */
    uint16_t Attributes;                               /* 3883  bit flags (icon, dead, ...) */
    uint16_t Wounds;                                   /* ReDMCSB CHAMPION.Wounds bits */
    uint16_t PoisonDose;                               /* bounded F0322 accumulated poison payload */
    uint8_t  PoisonEventCount;                         /* ReDMCSB CHAMPION.PoisonEventCount */
    uint8_t  PaddingPoison;                            /* alignment padding */
    int16_t  Food;
    int16_t  Water;
    uint16_t Load;
    uint16_t ShieldStrength;
    uint16_t ActionDefense;
    uint32_t Talents;
    uint16_t Fingerprint;
    uint16_t CauseOfDamage;
    uint16_t MonsterCausingDamage;
    int16_t  CsbWinWord64;

    /* ── Additional state (from ReDMCSB) ── */
    int16_t  EventIndex;
    /* ── Reincarnation scaling (CHANGE7_24 globals — per-champion) ── */
    uint8_t  reincarnateAttributePenalty;  /* default 2, max 16 — attribute tier loss */
    uint8_t  reincarnateStatPenalty;      /* default 8, max 16 — stat point loss denominator */
    uint8_t  randomPoints;                /* default 12 — random +1 boosts on reincarnate */
    /* ReDMCSB DEFS.H CHAMPION magic-map fields. Location is the native
     * source bitfield word, retained verbatim for F0433/F0435. */
    uint8_t  MagicMapWizardSpellCount;
    uint8_t  MagicMapNinjaSpellCount;
    uint8_t  MagicMapFighterSpellCount;
    uint8_t  MagicMapPriestSpellDirectionOrdinal;
    uint16_t MagicMapPriestLocationWord;
} CSB_V1_Champion;

/* ── CSB V1 Party State ───────────────────────────────────────────── */
typedef struct {
    CSB_V1_Champion Champions[CSB_V1_MAX_CHAMPIONS];
    int             ChampionCount;
    int             ImportedFromDM1;         /* 1 = imported from DM1 save */
    int             ImportSource;            /* 0=none, 1=utility_disk, 2=dm1_save */
    char            ImportDM1Path[256];      /* path to source DM1 save */
    uint32_t       UtilityDiskSerial;        /* serial of utility disk used */
    int             PartyDirection;           /* 0=N,1=E,2=S,3=W */
    int             LeaderIndex;             /* 0-3 or -1 if none */
    int             MagicCasterIndex;        /* champion currently casting */
    int             PartyMapX;               /* current dungeon X */
    int             PartyMapY;               /* current dungeon Y */
    uint16_t        LeaderHandThing;          /* CSBWin GAMEBLOCK2 object_in_hand / G4055 hand thing */
    /* ReDMCSB DEFS.H PARTY_INFO: first signed word in F31's verified
     * third save part.  It participates directly in PANEL.C F0337's
     * C00..C05 dungeon-view palette selection. */
    int16_t         MagicalLightAmount;
    /* ReDMCSB PARTY_INFO.ShieldDefense, signed word at byte 4. */
    int16_t         ShieldDefense;
    int16_t         FireShieldDefense; /* Native PARTY_INFO signed word at byte 6. */
    int16_t         SpellShieldDefense; /* Native PARTY_INFO signed word at byte 8. */
    /* Native PARTY_INFO byte 2 and byte 86 respectively. */
    /* Native PARTY_INFO scent state, packed as x:5, y:5, map:6.
     * Valid distinguishes a decoded source from a newly initialized party. */
    uint8_t         ScentStateValid;
    uint8_t         Event79CountFootprints;
    uint8_t         ScentCount;
    uint8_t         FreezeLifeTicks;
    uint8_t         FirstScentIndex;
    uint8_t         LastScentIndex;
    uint16_t        ScentWords[24];
    uint8_t         ScentStrengths[24];
    uint8_t         Event73CountThievesEye;
    uint8_t         Event71CountInvisibility;
    uint8_t         Reserved[52];             /* future expansion */
} CSB_V1_PartyState;

/* ── Function declarations ─────────────────────────────────────────── */

/* Champion import from DM1 save (utility disk flow) */
int  csb_v1_character_import_dm1_save(CSB_V1_PartyState *party,
                                       const char *dm1_save_path);
int  csb_v1_character_import_dm1_buffer(CSB_V1_PartyState *party,
                                         const uint8_t *dm1_buf,
                                         int buf_size);

/* Champion initialization */
void csb_v1_character_init_default(CSB_V1_PartyState *party);
void csb_v1_champion_init(CSB_V1_Champion *c);

/* DM1 save format offsets — for DM1→CSB champion import (CEDTINC7.C).
 * These describe the on-disk layout of a DM1 save champion record.
 * Header:  [0] champ_count (1 byte, 0–4), [1..9] unused, [10..13] game tick.
 * Champion record: 116 bytes each, starting at offset 24. */
#define CSB_V1_DM1_CHAMP_OFF_NAME       0  /* 8 bytes, null-padded */
#define CSB_V1_DM1_CHAMP_OFF_HEALTH      8  /* 2 bytes LE: current health */
#define CSB_V1_DM1_CHAMP_OFF_MAX_HEALTH 10  /* 2 bytes LE: max health */
#define CSB_V1_DM1_CHAMP_OFF_STAMINA    12  /* 2 bytes LE: current stamina */
#define CSB_V1_DM1_CHAMP_OFF_MAX_STAMINA 14 /* 2 bytes LE: max stamina */
#define CSB_V1_DM1_CHAMP_OFF_MANA       16  /* 2 bytes LE: current mana */
#define CSB_V1_DM1_CHAMP_OFF_MAX_MANA   18  /* 2 bytes LE: max mana */
#define CSB_V1_DM1_CHAMP_OFF_STR        20  /* uint8_t */
#define CSB_V1_DM1_CHAMP_OFF_DEX        21  /* uint8_t */
#define CSB_V1_DM1_CHAMP_OFF_WIS        22  /* uint8_t */
#define CSB_V1_DM1_CHAMP_OFF_VIT        23  /* uint8_t */
#define CSB_V1_DM1_CHAMP_OFF_SKILLS     24  /* 16 bytes: skill values */
#define CSB_V1_DM1_CHAMP_OFF_EQUIP      40  /* 30×2 bytes: slot THING values */
#define CSB_V1_DM1_CHAMP_SIZE           116 /* bytes per champion record */
#define CSB_V1_DM1_HDR_CHAMP_COUNT       0  /* uint8_t: number of champions */
#define CSB_V1_DM1_HDR_CHAMPION_START   24 /* first champion record offset */

/* Reincarnation and resurrection
 * Resurrect: restores dead champion to life, stats unchanged
 * Reincarnate: restores dead champion, halves HP/Mana/Stamina,
 *               reduces other stats by 1/8th, clears all skills,
 *               applies 12× random stat boost, prompts rename */
int  csb_v1_champion_resurrect(CSB_V1_Champion *c);
int  csb_v1_champion_reincarnate(CSB_V1_Champion *c);
int  csb_v1_champion_is_dead(const CSB_V1_Champion *c);
int  csb_v1_champion_kill(CSB_V1_Champion *c);

/* Champion stat utilities */
int   csb_v1_champion_get_stat(const CSB_V1_Champion *c, int stat_idx, int which);
void  csb_v1_champion_set_stat(CSB_V1_Champion *c, int stat_idx, int which, int val);
int   csb_v1_champion_get_skill(const CSB_V1_Champion *c, int skill_idx);
void  csb_v1_champion_set_skill(CSB_V1_Champion *c, int skill_idx, int val);
/* Read the cached CHAMPION.Load field.  Rebuilding it from equipped Things
 * requires live F0156 dungeon data and is provided by the CSB runtime API. */
int   csb_v1_champion_get_load(CSB_V1_Champion *c);
void  csb_v1_champion_recompute_load(CSB_V1_Champion *c);

/* Compute the maximum load a champion can carry (F0309_CHAMPION_GetMaximumLoad).
 * ReDMCSB CHAMPION.C F0309 lines 1157-1178:
 *   base  = (STR_CURRENT << 3) + 100
 *   base  = F0306_CHAMPION_GetStaminaAdjustedValue(champion, base)
 *   base += 9; base -= base % 10   (round up to next multiple of 10)
 * Wounds reduce carrying capacity. This standalone snapshot helper has no
 * dungeon-object resolver, so only the live runtime variant
 * `csb_v1_runtime_champion_maximum_load_pc34_compat` applies the source
 * C119 Elven Boots lookup from the real C05 slot. Returns 0 when champion is
 * NULL.
 * Source: ReDMCSB CHAMPION.C F0309_CHAMPION_GetMaximumLoad lines 1157-1178
 *         and F0306_CHAMPION_GetStaminaAdjustedValue lines 1078-1106. */
unsigned int csb_v1_champion_get_maximum_load(const CSB_V1_Champion *c);

/* Compute the per-tick movement cost for a champion (F0310_CHAMPION_GetMovementTicks).
 * ReDMCSB CHAMPION.C F0310 lines 1180-1214: the result is the wall-clock
 * ticks-per-step the dungeon tick scheduler must consume for that champion.
 *   if (MaxLoad > Load)          ticks = 2  (BUG0_72: >, not >=)
 *     if (Load*8 > MaxLoad*5)    ticks = 3
 *   else                         ticks = 4 + ((Load - MaxLoad) << 2) / MaxLoad
 *   [+1 or +2 if feet wounded]
 *   [-1 if wearing Boot of Speed in C05 feet slot]
 * Wounds are modeled. The live runtime variant
 * `csb_v1_runtime_champion_movement_ticks_pc34_compat` resolves the real C05
 * slot and applies C194 Boot of Speed; this snapshot helper deliberately has
 * no object-icon resolver. Returns 2 when champion is NULL (the light-load
 * default).
 * Source: ReDMCSB CHAMPION.C F0310_CHAMPION_GetMovementTicks lines 1180-1214. */
unsigned int csb_v1_champion_get_movement_ticks(const CSB_V1_Champion *c);

/* Test whether a champion's current Load exceeds the F0309 maximum
 * (post-stamina-adjustment).  This is the champion panel red-load
 * condition from CHAMDRAW.C; the equal-load BUG0_72 movement slowdown
 * is handled by csb_v1_champion_get_movement_ticks().
 * Source: ReDMCSB CHAMDRAW.C line 959 and CHAMPION.C F0310 line 1198. */
int csb_v1_champion_is_overloaded(const CSB_V1_Champion *c);

/* Utility disk verification (ReDMCSB UTIO.C F1991 Atari-sector / Amiga-volume
 * identity checks for a selected disk image or bounded original-media bytes). */
int  csb_v1_util_check_disk_bytes(const uint8_t *bytes, size_t byte_count);
int  csb_v1_util_check_disk(const char *drive_path);
int  csb_v1_util_require_disk(const char *drive_path,
                               char *err_msg, int err_msg_size);

/* Source evidence string */
const char *csb_v1_character_source_evidence(void);

#endif /* FIRESTAFF_CSB_V1_CHARACTER_PC34_COMPAT_H */
