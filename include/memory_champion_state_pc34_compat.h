#ifndef REDMCSB_MEMORY_CHAMPION_STATE_PC34_COMPAT_H
#define REDMCSB_MEMORY_CHAMPION_STATE_PC34_COMPAT_H

/*
 * Champion + Party state data layer for ReDMCSB PC 3.4.
 *
 * Pure data structs and init functions — NO UI, NO render, NO strings,
 * NO cheats, NO config, NO platform-specific code.
 *
 * Source: CHAMPION.C, DEFS.H from the original Dungeon Master / CSB source.
 *
 * v2-design: All data accessed by INDEX/ID.  Party/champion state is a
 * serializable pure-data struct for save/load.  Language-dependent strings
 * are NOT stored here.
 */

#include "memory_dungeon_dat_pc34_compat.h"
#include <stdint.h>

/* ---- Direction constants (shared with movement) ---- */
#define DIR_NORTH 0
#define DIR_EAST  1
#define DIR_SOUTH 2
#define DIR_WEST  3
#define DIR_COUNT 4

/* ---- Champion slot limits ---- */
#define CHAMPION_MAX_PARTY   4
#define CHAMPION_NAME_LENGTH 8  /* Packed name, 8 chars max (no NUL in original) */
#define CHAMPION_TITLE_LENGTH 20 /* Packed title, 20 chars max (no NUL in original) */
#define CHAMPION_MIRROR_FIELD_LENGTH 16 /* Packed source mirror stat/skill text field */
#define CHAMPION_MIRROR_INVENTORY_TEXT_LENGTH 32 /* Packed source mirror inventory text */
#define CHAMPION_PORTRAIT_BITMAP_WIDTH 32
#define CHAMPION_PORTRAIT_BITMAP_HEIGHT 29
#define CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT 464

/* ---- Attribute indices (CHAMPION.C ordering) ---- */
#define CHAMPION_ATTR_STRENGTH   0
#define CHAMPION_ATTR_DEXTERITY  1
#define CHAMPION_ATTR_WISDOM     2
#define CHAMPION_ATTR_VITALITY   3
#define CHAMPION_ATTR_ANTIMAGIC  4
#define CHAMPION_ATTR_ANTIFIRE   5
#define CHAMPION_ATTR_COUNT      6

/* ---- Skill indices (CHAMPION.C ordering) ---- */
#define CHAMPION_SKILL_FIGHTER   0
#define CHAMPION_SKILL_NINJA     1
#define CHAMPION_SKILL_PRIEST    2
#define CHAMPION_SKILL_WIZARD    3
#define CHAMPION_SKILL_COUNT     4

/* ---- Inventory slot indices (CHAMPION.C / DEFS.H) ---- */
#define CHAMPION_SLOT_HEAD        0
#define CHAMPION_SLOT_NECK        1
#define CHAMPION_SLOT_TORSO       2
#define CHAMPION_SLOT_LEGS        3
#define CHAMPION_SLOT_FEET        4
#define CHAMPION_SLOT_POUCH_1     5
#define CHAMPION_SLOT_POUCH_2     6
#define CHAMPION_SLOT_QUIVER_1    7
#define CHAMPION_SLOT_QUIVER_2    8
#define CHAMPION_SLOT_QUIVER_3    9
#define CHAMPION_SLOT_QUIVER_4   10
#define CHAMPION_SLOT_BACKPACK_1 11
#define CHAMPION_SLOT_BACKPACK_2 12
#define CHAMPION_SLOT_BACKPACK_3 13
#define CHAMPION_SLOT_BACKPACK_4 14
#define CHAMPION_SLOT_BACKPACK_5 15
#define CHAMPION_SLOT_BACKPACK_6 16
#define CHAMPION_SLOT_BACKPACK_7 17
#define CHAMPION_SLOT_BACKPACK_8 18
#define CHAMPION_SLOT_HAND_LEFT  19
#define CHAMPION_SLOT_HAND_RIGHT 20
#define CHAMPION_SLOT_BACKPACK_9 21
#define CHAMPION_SLOT_BACKPACK_10 22
#define CHAMPION_SLOT_BACKPACK_11 23
#define CHAMPION_SLOT_BACKPACK_12 24
#define CHAMPION_SLOT_BACKPACK_13 25
#define CHAMPION_SLOT_BACKPACK_14 26
#define CHAMPION_SLOT_BACKPACK_15 27
#define CHAMPION_SLOT_BACKPACK_16 28
#define CHAMPION_SLOT_BACKPACK_17 29
#define CHAMPION_SLOT_ACTION_HAND CHAMPION_SLOT_HAND_RIGHT
#define CHAMPION_SLOT_COUNT      30   /* total slots including unused */

/* ---- Champion stat (current/max/shifted triple, per CHAMPION.C) ---- */
struct ChampionStat_Compat {
    int16_t current;
    int16_t maximum;
    unsigned short shifted;  /* max << 1 for internal precision */
};

/*
 * Champion state — pure data struct.
 * All fields accessible by index.  No pointers to UI/render/strings.
 *
 * Source fields mapped from CHAMPION.C Champion struct.
 * Fields marked [DUNGEON.DAT] come from the initial dungeon data.
 * Fields marked [RUNTIME] are zero-initialised and set during gameplay.
 */
struct ChampionState_Compat {
    /* Identity (portrait index is the canonical champion ID) */
    int            portraitIndex;           /* [DUNGEON.DAT] sensor data for mirror */
    unsigned char  name[CHAMPION_NAME_LENGTH]; /* [DUNGEON.DAT] packed 8-char name */
    unsigned char  title[CHAMPION_TITLE_LENGTH]; /* [DUNGEON.DAT] packed title */
    unsigned char  sex;                     /* [DUNGEON.DAT] champion sex byte ('M'/'F') */
    unsigned char  mirrorStatsText[CHAMPION_MIRROR_FIELD_LENGTH];  /* [DUNGEON.DAT] encoded stat text */
    unsigned char  mirrorSkillsText[CHAMPION_MIRROR_FIELD_LENGTH]; /* [DUNGEON.DAT] encoded skill text */
    unsigned char  mirrorInventoryText[CHAMPION_MIRROR_INVENTORY_TEXT_LENGTH]; /* [DUNGEON.DAT] encoded inventory text */
    int            present;                 /* 1 if this slot is occupied */

    /* ReDMCSB DEFS.H Statistics[1..6][C1_CURRENT] runtime row. */
    unsigned short attributes[CHAMPION_ATTR_COUNT];
    /* ReDMCSB DEFS.H Statistics[1..6][C0_MAXIMUM] maximum row.
     * Zero means legacy/unknown and callers fall back to current. */
    unsigned short attributeMaximums[CHAMPION_ATTR_COUNT];

    /* Skill levels [DUNGEON.DAT initial, RUNTIME modified] */
    unsigned short skillLevels[CHAMPION_SKILL_COUNT];
    unsigned long  skillExperience[CHAMPION_SKILL_COUNT]; /* [RUNTIME] */

    /* HP / Stamina / Mana */
    struct ChampionStat_Compat hp;
    struct ChampionStat_Compat stamina;
    struct ChampionStat_Compat mana;

    /* Inventory: each slot holds a THING value (THING_NONE if empty) */
    unsigned short inventory[CHAMPION_SLOT_COUNT];

    /* Load / encumbrance [RUNTIME] */
    unsigned short load;
    unsigned short maxLoad;

    /* Cell and direction within the party square [RUNTIME].
     * ReDMCSB CHAMPION.C F0284 rotates both by the party-direction delta. */
    unsigned char  cell;
    unsigned char  direction;
    /* DEFS.H CHAMPION: GROUP F0207 -> MENU F0390, both source bytes. */
    uint8_t directionMaximumDamageReceived;
    uint8_t maximumDamageReceived;

    /* Status flags [RUNTIME] */
    unsigned short wounds;      /* bitfield: which body parts wounded */
    unsigned short poisonDose;  /* accumulated poison */
    int16_t        food;        /* food level: -1024..2048 (ReDMCSB CHAMPION.C) */
    int16_t        water;       /* water level: -1024..2048 (ReDMCSB CHAMPION.C) */
    int            actionDefense; /* ReDMCSB Champion.ActionDefense [RUNTIME] */
    unsigned char  actionIndex;   /* Last action index, 0xFF = ACTION_NONE */
    unsigned char  portraitBitmap[CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT];
    int            portraitBitmapValid;
};

/*
 * Party state — the core runtime state of the player's party.
 *
 * Pure data, serializable.  No pointers to UI/render/config.
 */

#define CHAMPION_MIRROR_CATALOG_MAX 32
#define CHAMPION_NAME_TEXT_CAPACITY 9
#define CHAMPION_TITLE_TEXT_CAPACITY 21

struct ChampionMirrorRecord_Compat {
    int textStringIndex;
    int mirrorOrdinal;
    struct ChampionState_Compat champion;
    char nameText[CHAMPION_NAME_TEXT_CAPACITY];
    char titleText[CHAMPION_TITLE_TEXT_CAPACITY];
};

struct ChampionMirrorCatalog_Compat {
    struct ChampionMirrorRecord_Compat records[CHAMPION_MIRROR_CATALOG_MAX];
    int count;
};

struct PartyState_Compat {
    /* Champions (up to 4, some may be .present=0) */
    struct ChampionState_Compat champions[CHAMPION_MAX_PARTY];
    int                         championCount; /* 0-4, how many present */

    /* Party position (matches dungeon coordinate system) */
    int mapIndex;       /* current map level */
    int mapX;           /* current X position (0..width-1) */
    int mapY;           /* current Y position (0..height-1) */
    int direction;      /* DIR_NORTH..DIR_WEST */

    /* Active leader index (0..3 or -1 if none) */
    int activeChampionIndex;

    /* Event/status flags [RUNTIME] */
    unsigned short eventFlags;
    unsigned short magicShieldTime;  /* countdown ticks remaining */
    unsigned short fireShieldTime;   /* countdown ticks remaining */

    /* Opaque PC34 save corpus bytes imported from original saves. */
    unsigned char pc34InactiveChampionRecordValid[CHAMPION_MAX_PARTY];
    unsigned char pc34InactiveChampionRecords[CHAMPION_MAX_PARTY][319];
    int pc34PartyInfoBytesValid;
    unsigned char pc34PartyInfoBytes[128];

    /* F0435 publishes these only after the authenticated C3/C4 snapshot
     * reaches the runtime world. PoisonEventCount is a byte in C2, so F0802
     * may preserve it only while its event/timeline owner is unchanged. */
    int pc34PoisonEventCountReceiptValid;
    unsigned char pc34OriginalPoisonEventCounts[CHAMPION_MAX_PARTY];
    uint32_t pc34PoisonEventCountRuntimeEventCount;
    uint32_t pc34PoisonEventCountTimelineFingerprint;

    /* Steps wait and tire as in Theron's Quest. Set by the game view before
     * each step, never saved. */
    int theronStepRules;
};

/*
 * Initialise a zero-state champion (all fields zeroed, present=0).
 */
void F0600_CHAMPION_InitEmpty_Compat(struct ChampionState_Compat* champ);

/*
 * Initialise party state from DUNGEON.DAT header.
 * Sets initial position (mapX, mapY, direction) from initialPartyLocation.
 * All champion slots are empty (must be recruited via mirrors).
 *
 * Returns 1 on success, 0 on failure.
 */
int F0601_CHAMPION_InitPartyFromDungeon_Compat(
    const struct DungeonDatState_Compat* dungeon,
    struct PartyState_Compat* party);

/*
 * Serialise champion state to a flat byte buffer.
 * Returns number of bytes written, or -1 if buffer too small.
 * Buffer must be at least CHAMPION_SERIALIZED_SIZE bytes.
 */
#define CHAMPION_SERIALIZED_V1_SIZE 256
#define CHAMPION_SERIALIZED_V2_PORTRAIT_SIZE \
    (CHAMPION_SERIALIZED_V1_SIZE + CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT + 4)
#define CHAMPION_SERIALIZED_SIZE CHAMPION_SERIALIZED_V2_PORTRAIT_SIZE

/* GROUP.C:1793-1797: record the actual F0230 return +1, including misses.
 * These helpers never spend RNG, resolve combat, or recompute statistics. */
int DM1_CHAMPION_RecordDamageFacing_Compat(
    struct ChampionState_Compat *champion, int f0230Damage, int directionToParty);
/* MENU.C:768-773: awake/non-candidate refresh, then clear every maximum. */
int DM1_CHAMPION_RefreshDamageFacing_Compat(
    struct PartyState_Compat *party, unsigned int actingOrdinal,
    int isResting, int candidateOrdinal);
/* CHAMPION.C:2477-2480: called only inside the live F0331 due pass. */
int DM1_CHAMPION_ResetQuietDirection_Compat(
    struct ChampionState_Compat *champion, int partyDirection, int isResting,
    uint32_t gameTime, uint32_t lastCreatureAttackTime);

int F0602_CHAMPION_Serialize_Compat(
    const struct ChampionState_Compat* champ,
    unsigned char* buf,
    int bufSize);

/*
 * Deserialise champion state from a flat byte buffer.
 * Returns number of bytes consumed, or -1 on error.
 */
int F0603_CHAMPION_Deserialize_Compat(
    struct ChampionState_Compat* champ,
    const unsigned char* buf,
    int bufSize);

/*
 * Serialise entire party state.
 * Returns bytes written, or -1 if buffer too small.
 */
#define PARTY_SERIALIZED_V1_SIZE \
    (32 + CHAMPION_MAX_PARTY * CHAMPION_SERIALIZED_V1_SIZE)
#define PARTY_SERIALIZED_V2_PORTRAIT_SIZE \
    (32 + CHAMPION_MAX_PARTY * CHAMPION_SERIALIZED_V2_PORTRAIT_SIZE)
#define PARTY_SERIALIZED_SIZE (32 + CHAMPION_MAX_PARTY * CHAMPION_SERIALIZED_SIZE)

int F0604_PARTY_Serialize_Compat(
    const struct PartyState_Compat* party,
    unsigned char* buf,
    int bufSize);

/*
 * Deserialise entire party state.
 * Returns bytes consumed, or -1 on error.
 */
int F0605_PARTY_Deserialize_Compat(
    struct PartyState_Compat* party,
    const unsigned char* buf,
    int bufSize);

/*
 * Parse a DUNGEON.DAT champion mirror text string into identity fields.
 * Source text format is NAME|TITLE||SEX|... (decoded separator = '|').
 * Only the raw packed Name[8], Title[20], sex byte, and encoded mirror
 * stat/skill/inventory fields are written here; gameplay stats remain owned by the
 * lifecycle/recruitment path.
 */
int F0606_CHAMPION_ParseMirrorTextIdentity_Compat(
    const char* mirrorText,
    struct ChampionState_Compat* champ);

/* Decode a DUNGEON.DAT TextString thing by index and parse it as a champion
 * mirror record. Returns 1 only when the text string exists, decodes, and
 * matches the source champion mirror shape. */
int F0607_CHAMPION_ParseMirrorTextString_Compat(
    const struct DungeonThings_Compat* things,
    int textStringIndex,
    struct ChampionState_Compat* champ);

int F0608_CHAMPION_CountMirrorTextStrings_Compat(
    const struct DungeonThings_Compat* things);

int F0609_CHAMPION_FindMirrorTextStringByName_Compat(
    const struct DungeonThings_Compat* things,
    const unsigned char packedName[CHAMPION_NAME_LENGTH]);

int F0610_PARTY_AddChampionFromMirrorTextString_Compat(
    const struct DungeonThings_Compat* things,
    int textStringIndex,
    struct PartyState_Compat* party);

int F0611_PARTY_AddChampionFromMirrorName_Compat(
    const struct DungeonThings_Compat* things,
    const unsigned char packedName[CHAMPION_NAME_LENGTH],
    struct PartyState_Compat* party);

int F0612_CHAMPION_CollectMirrorTextStrings_Compat(
    const struct DungeonThings_Compat* things,
    struct ChampionState_Compat* outChampions,
    int* outTextStringIndices,
    int capacity);

int F0613_CHAMPION_GetMirrorTextStringIndexByOrdinal_Compat(
    const struct DungeonThings_Compat* things,
    int mirrorOrdinal);

int F0614_PARTY_AddChampionFromMirrorOrdinal_Compat(
    const struct DungeonThings_Compat* things,
    int mirrorOrdinal,
    struct PartyState_Compat* party);

int F0615_CHAMPION_FindMirrorTextStringByTitle_Compat(
    const struct DungeonThings_Compat* things,
    const unsigned char packedTitle[CHAMPION_TITLE_LENGTH]);

int F0616_CHAMPION_CountMirrorTextStringsBySex_Compat(
    const struct DungeonThings_Compat* things,
    unsigned char sex);

int F0617_CHAMPION_HasMirrorTextStringByName_Compat(
    const struct DungeonThings_Compat* things,
    const unsigned char packedName[CHAMPION_NAME_LENGTH]);

int F0618_CHAMPION_PackName_Compat(
    const char* name,
    unsigned char outName[CHAMPION_NAME_LENGTH]);

int F0619_CHAMPION_PackTitle_Compat(
    const char* title,
    unsigned char outTitle[CHAMPION_TITLE_LENGTH]);

int F0620_CHAMPION_FindMirrorTextStringByNameString_Compat(
    const struct DungeonThings_Compat* things,
    const char* name);

int F0621_PARTY_AddChampionFromMirrorNameString_Compat(
    const struct DungeonThings_Compat* things,
    const char* name,
    struct PartyState_Compat* party);

int F0622_CHAMPION_GetMirrorOrdinalByName_Compat(
    const struct DungeonThings_Compat* things,
    const unsigned char packedName[CHAMPION_NAME_LENGTH]);

int F0623_CHAMPION_GetMirrorOrdinalByTitle_Compat(
    const struct DungeonThings_Compat* things,
    const unsigned char packedTitle[CHAMPION_TITLE_LENGTH]);

int F0624_PARTY_GetNextFreeChampionSlot_Compat(
    const struct PartyState_Compat* party);

int F0625_PARTY_IsFull_Compat(
    const struct PartyState_Compat* party);

int F0626_PARTY_ContainsChampionName_Compat(
    const struct PartyState_Compat* party,
    const unsigned char packedName[CHAMPION_NAME_LENGTH]);

int F0627_CHAMPION_PackedTrimLength_Compat(
    const unsigned char* packed,
    int packedLen);

int F0628_CHAMPION_UnpackName_Compat(
    const struct ChampionState_Compat* champ,
    char* outName,
    int outSize);

int F0629_CHAMPION_UnpackTitle_Compat(
    const struct ChampionState_Compat* champ,
    char* outTitle,
    int outSize);

int F0630_CHAMPION_MirrorStatsTextLength_Compat(
    const struct ChampionState_Compat* champ);

int F0631_CHAMPION_MirrorSkillsTextLength_Compat(
    const struct ChampionState_Compat* champ);

int F0632_CHAMPION_MirrorInventoryTextLength_Compat(
    const struct ChampionState_Compat* champ);

int F0633_CHAMPION_IsEncodedMirrorField_Compat(
    const unsigned char* packed,
    int packedLen);

int F0634_CHAMPION_HasValidEncodedMirrorFields_Compat(
    const struct ChampionState_Compat* champ);

int F0677_CHAMPION_GetAttributeStatisticRow_Compat(
    const struct ChampionState_Compat* champ,
    int attributeIndex,
    unsigned short* outCurrent,
    unsigned short* outMaximum);

int F0635_CHAMPION_GetMirrorNameByOrdinal_Compat(
    const struct DungeonThings_Compat* things,
    int mirrorOrdinal,
    char* outName,
    int outSize);

int F0636_CHAMPION_GetMirrorTitleByOrdinal_Compat(
    const struct DungeonThings_Compat* things,
    int mirrorOrdinal,
    char* outTitle,
    int outSize);

int F0637_CHAMPION_FindMirrorTextStringByTitleString_Compat(
    const struct DungeonThings_Compat* things,
    const char* title);

int F0638_PARTY_CountOccupiedChampionSlots_Compat(
    const struct PartyState_Compat* party);

int F0639_PARTY_IsChampionSlotOccupied_Compat(
    const struct PartyState_Compat* party,
    int slot);

int F0640_PARTY_RecountChampionSlots_Compat(
    const struct PartyState_Compat* party);

int F0641_PARTY_HasActiveChampion_Compat(
    const struct PartyState_Compat* party);

int F0642_PARTY_SetActiveChampionIfPresent_Compat(
    struct PartyState_Compat* party,
    int slot);

int F0643_PARTY_ClearChampionSlot_Compat(
    struct PartyState_Compat* party,
    int slot);

int F0644_PARTY_GetChampionSlotByName_Compat(
    const struct PartyState_Compat* party,
    const unsigned char packedName[CHAMPION_NAME_LENGTH]);

int F0645_PARTY_GetChampionSlotByNameString_Compat(
    const struct PartyState_Compat* party,
    const char* name);

int F0646_PARTY_AddChampionFromMirrorOrdinalIfAbsent_Compat(
    const struct DungeonThings_Compat* things,
    int mirrorOrdinal,
    struct PartyState_Compat* party);

int F0647_PARTY_AddChampionFromMirrorNameStringIfAbsent_Compat(
    const struct DungeonThings_Compat* things,
    const char* name,
    struct PartyState_Compat* party);

int F0648_CHAMPION_GetMirrorOrdinalByNameString_Compat(
    const struct DungeonThings_Compat* things,
    const char* name);

int F0649_CHAMPION_GetMirrorOrdinalByTitleString_Compat(
    const struct DungeonThings_Compat* things,
    const char* title);

int F0650_CHAMPION_GetMirrorTextStringIndexByNameString_Compat(
    const struct DungeonThings_Compat* things,
    const char* name);

int F0651_CHAMPION_GetMirrorTextStringIndexByTitleString_Compat(
    const struct DungeonThings_Compat* things,
    const char* title);

int F0652_CHAMPION_BuildMirrorCatalog_Compat(
    const struct DungeonThings_Compat* things,
    struct ChampionMirrorCatalog_Compat* catalog);

int F0653_CHAMPION_MirrorCatalogFindByOrdinal_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal);

int F0654_CHAMPION_MirrorCatalogFindByName_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    const char* name);

int F0655_CHAMPION_MirrorCatalogFindByTitle_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    const char* title);

int F0656_CHAMPION_MirrorCatalogCountBySex_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    unsigned char sex);

int F0657_CHAMPION_MirrorCatalogCountTitled_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog);

int F0658_CHAMPION_MirrorCatalogCountUntitled_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog);

int F0659_CHAMPION_MirrorCatalogNamesUnique_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog);

int F0660_CHAMPION_MirrorCatalogGetName_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal,
    char* outName,
    int outSize);

int F0661_CHAMPION_MirrorCatalogGetTitle_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal,
    char* outTitle,
    int outSize);

int F0662_CHAMPION_MirrorCatalogGetTextStringIndex_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal);

int F0663_CHAMPION_MirrorCatalogHasName_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    const char* name);

int F0664_CHAMPION_MirrorCatalogHasTitle_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    const char* title);

int F0665_CHAMPION_MirrorCatalogFirstOrdinalBySex_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    unsigned char sex);

int F0666_CHAMPION_MirrorCatalogLastOrdinalBySex_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    unsigned char sex);

int F0667_CHAMPION_MirrorCatalogOrdinalAfter_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal);

int F0668_CHAMPION_MirrorCatalogOrdinalBefore_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal);

int F0669_CHAMPION_MirrorCatalogRecordValid_Compat(
    const struct ChampionMirrorRecord_Compat* record);

int F0670_CHAMPION_MirrorCatalogAllRecordsValid_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog);

int F0671_CHAMPION_MirrorCatalogRecruitOrdinal_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal,
    struct PartyState_Compat* party);

int F0672_CHAMPION_MirrorCatalogRecruitName_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    const char* name,
    struct PartyState_Compat* party);

int F0673_CHAMPION_MirrorCatalogRecruitOrdinalIfAbsent_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal,
    struct PartyState_Compat* party);

int F0674_CHAMPION_MirrorCatalogRecruitNameIfAbsent_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    const char* name,
    struct PartyState_Compat* party);

int F0675_CHAMPION_MirrorCatalogCopyRecord_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int mirrorOrdinal,
    struct ChampionState_Compat* outChampion);

int F0676_CHAMPION_MirrorCatalogGetOrdinalForTextStringIndex_Compat(
    const struct ChampionMirrorCatalog_Compat* catalog,
    int textStringIndex);

/* F0309: current vitals and native equipped feet icon determine capacity. */
unsigned short F0309_CHAMPION_GetMaximumLoad_Compat(
    const struct ChampionState_Compat* champion, int feetIconIndex);
unsigned short F0309_CHAMPION_GetMaximumLoadForSource_Compat(
    const struct ChampionState_Compat* champion, int feetIconIndex,
    int firstOperandFirst);

/* CLIKMENU.C F0366:247 takes load*3/maximum+1 from each living hero. In
 * Theron's Quest (program 0xDCDB) F0309 works in the same two bytes as the
 * product, so only the product's high byte is left, or nothing of it when the
 * hero has less than half the stamina; the low byte is F0309's rounding rest.
 * theronOrder is DM1_F0306_ORDER_THERON. */
int F0366_CHAMPION_GetTheronStepStaminaCost_Compat(
    const struct ChampionState_Compat* champion, int theronOrder);

#endif
