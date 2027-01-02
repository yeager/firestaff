/*
 * Theron's Quest on the Dungeon Master engine.
 *
 * Track 02 of the PC Engine Super CD-ROM holds seven 256 KB blocks, one per
 * dungeon.  The first 192 KB of a block are the console's work memory pages
 * $68-$7F: program, dungeon records, texts and graphics.  The last 64 KB are
 * loaded into the CD system's own memory.  Dungeon, thing and text records
 * have the layout of Dungeon Master PC 3.4 (ReDMCSB DEFS.H DUNGEON_HEADER,
 * MAP, SENSOR, GROUP...).  Weapon, armour, object and creature tables carry
 * the same values as ReDMCSB DUNGEON.C G0237-G0239 and G0243, and object and
 * creature types use the same numbers.  The engine that already runs Dungeon
 * Master can therefore run these dungeons.
 *
 * The tables of a dungeon move from block to block, but the program that
 * reads them does not.  The converter reads each table address from the
 * operand of the original instruction that uses it, so it needs one list of
 * instruction positions per edition instead of one table list per dungeon.
 */
#include "theron_dm1_campaign.h"

#include <stdlib.h>
#include <string.h>

#include "theron_dm1_campaign_tables.inc"

enum {
    kBlockStride = 0x40000,
    kBlockSize = 0x40000,
    kUsBlockBase = 0x11800,
    kJpBlockBase = 0x11800,
    kPage = 0x2000,
    kMaxMaps = 8,
    kTransparentTq = 15
};

static const uint8_t kMapCounts[THERON_DM1_DUNGEON_COUNT] = { 4, 8, 5, 6, 3, 4, 4 };

/* Block offsets of the map descriptors, squares and square-first things. */
static const uint32_t kUsLayout[THERON_DM1_DUNGEON_COUNT][3] = {
    { 0x188f1, 0x18ad7, 0x19031 }, { 0x18b33, 0x18de9, 0x193a5 },
    { 0x191bc, 0x1937d, 0x19835 }, { 0x18b1b, 0x18ca8, 0x1915c },
    { 0x1933c, 0x194b5, 0x19a2f }, { 0x18834, 0x18a20, 0x190ec },
    { 0x19031, 0x191ec, 0x19845 }
};
static const uint32_t kJpLayout[THERON_DM1_DUNGEON_COUNT][3] = {
    { 0x1891d, 0x18b03, 0x1905d }, { 0x18d50, 0x19006, 0x195c2 },
    { 0x19261, 0x19422, 0x198da }, { 0x18b47, 0x18cd4, 0x19188 },
    { 0x193cb, 0x19544, 0x19abe }, { 0x18860, 0x18a4c, 0x19118 },
    { 0x19043, 0x191fe, 0x19857 }
};

/* Positions of the instruction operands that name each table. */
typedef struct {
    uint32_t thingSize, thingLow, thingHigh, thingBank;
    uint32_t seed;
    uint32_t objectInfoBank, objectInfoIndex, objectInfoLow, objectInfoHigh;
    uint32_t iconBank, iconLow, iconHigh, iconPage;
    uint32_t doorLow, doorHigh, doorPage;
    uint32_t doorSetTable;
    uint32_t buttonBank, buttonLow, buttonHigh, buttonPage;
    uint32_t floorLists, floorBank, floorLow, floorHigh, floorPage;
    uint32_t wallLists, wallBank, wallLow, wallHigh, wallPage;
    uint32_t portraitBank, portraitIndex, portraitLow, portraitHigh, portraitPage;
    uint32_t creatureBank, creatureLow, creatureHigh, creaturePage;
    uint32_t objectBank, objectLow, objectHigh, objectPage;
    uint32_t projectileBank, projectileLow, projectileHigh, projectilePage;
    uint32_t nearBank, nearLow, nearHigh, nearPage;
    uint32_t explosionBank, explosionLow, explosionHigh, explosionPage;
    uint32_t dictionaryLow, dictionaryHigh, dictionaryBank, pointerPage;
} OperandMap;

static const OperandMap kUsOperands = {
    0x1152, 0x1167, 0x116f, 0x1176, 0x174d,
    0x1438, 0x143d, 0x1454, 0x145b,
    0x09c8, 0x09cd, 0x09d3, 0x09d9,
    0x10cd4, 0x10cda, 0x10ce0, 0x10cbe,
    0x10d80, 0x10d8b, 0x10d91, 0x10d97,
    0x10c42, 0x10c58, 0x10c66, 0x10c6c, 0x10c72,
    0x10ec8, 0x10edc, 0x10eee, 0x10ef4, 0x10efa,
    0x10f76, 0x10f7c, 0x10f80, 0x10f86, 0x10f8c,
    0x10454, 0x10459, 0x1045f, 0x10465,
    0x10a3b, 0x10a40, 0x10a46, 0x10a4c,
    0x10a22, 0x10a27, 0x10a2d, 0x10a33,
    0x107cf, 0x107d6, 0x107db, 0x107e0,
    0x10870, 0x10877, 0x1087d, 0x10883,
    0x2638, 0x263d, 0x2641, 0x25f2
};
static const OperandMap kJpOperands = {
    0x114d, 0x1162, 0x116a, 0x1171, 0x174b,
    0x1436, 0x143b, 0x1452, 0x1459,
    0x09c2, 0x09c7, 0x09cd, 0x09d3,
    0x10cc6, 0x10ccc, 0x10cd2, 0x10cb0,
    0x10d72, 0x10d7d, 0x10d83, 0x10d89,
    0x10c34, 0x10c4a, 0x10c58, 0x10c5e, 0x10c64,
    0x10e45, 0x10e59, 0x10e6b, 0x10e71, 0x10e77,
    0x10ef3, 0x10ef9, 0x10efd, 0x10f03, 0x10f09,
    0x10446, 0x1044b, 0x10451, 0x10457,
    0x10a2d, 0x10a32, 0x10a38, 0x10a3e,
    0x10a14, 0x10a19, 0x10a1f, 0x10a25,
    0x107c1, 0x107c8, 0x107cd, 0x107d2,
    0x10862, 0x10869, 0x1086f, 0x10875,
    0x2638, 0x263d, 0x2641, 0x25f2
};

/* Colour numbers of the original's background palette and of its icon palette,
 * expressed in Dungeon Master PC 3.4 colour numbers.  Pixels compared equal
 * between both games after this renumbering. */
static const uint8_t kColour[16] = {
    0, 12, 1, 2, 13, 3, 15, 5, 4, 6, 7, 9, 8, 14, 11, 10
};
static const uint8_t kIconColour[16] = {
    12, 0, 1, 2, 13, 3, 15, 5, 4, 6, 7, 9, 8, 14, 11, 10
};

typedef struct {
    const uint8_t* bytes;       /* kBlockSize bytes */
    OperandMap at;
    TheronDm1Edition edition;
    int dungeon;
    uint32_t dictionary;        /* address of the shared tile dictionary */
    uint8_t dictionaryBank;
    uint8_t pointerPage;
} Block;

typedef struct {
    int x, y, width, height;
    int span;                   /* width the original scales by */
    uint8_t* pixels;            /* original colour numbers */
    uint8_t* opaque;
} Picture;

typedef struct {
    int width, height;
    uint8_t* pixels;
    uint8_t* raw;
    size_t rawSize;
} Graphic;

/* ---- reading a block ---------------------------------------------------- */

static uint16_t le16(const uint8_t* p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static void put16(uint8_t* p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static uint8_t block_byte(const Block* b, uint32_t offset)
{
    return offset < (uint32_t)kBlockSize ? b->bytes[offset] : 0u;
}

/* A bank number and an address in the $6000 window name one byte. */
static uint32_t bank_offset(unsigned bank, uint32_t address)
{
    return bank * (uint32_t)kPage + (address - 0x6000u);
}

static uint8_t bank_byte(const Block* b, unsigned bank, uint32_t address)
{
    return address >= 0x6000u ? block_byte(b, bank_offset(bank, address)) : 0u;
}

static uint32_t operand16(const Block* b, uint32_t offset)
{
    return (uint32_t)block_byte(b, offset) |
           ((uint32_t)block_byte(b, offset + 1u) << 8);
}

/* From 0x440 on, the low part of the program sits three bytes later in the
 * last dungeon of the Japanese disc. */
static uint32_t low_site(const Block* b, uint32_t offset)
{
    return b->edition == THERON_DM1_EDITION_JP && b->dungeon == 6 &&
           offset >= 0x440u && offset < 0x1ee0u ? offset + 3u : offset;
}

static void shift_low_operands(OperandMap* at, uint32_t delta)
{
    at->thingSize += delta;
    at->thingLow += delta;
    at->thingHigh += delta;
    at->thingBank += delta;
    at->seed += delta;
    at->objectInfoBank += delta;
    at->objectInfoIndex += delta;
    at->objectInfoLow += delta;
    at->objectInfoHigh += delta;
    at->iconBank += delta;
    at->iconLow += delta;
    at->iconHigh += delta;
    at->iconPage += delta;
}

static int block_open(const TheronDm1Disc* disc, int dungeon, Block* b)
{
    size_t start;
    if (!disc || !disc->userData || dungeon < 0 ||
        dungeon >= THERON_DM1_DUNGEON_COUNT) return 0;
    memset(b, 0, sizeof(*b));
    b->edition = disc->edition;
    if (disc->edition == THERON_DM1_EDITION_US) {
        start = kUsBlockBase;
        b->at = kUsOperands;
    } else if (disc->edition == THERON_DM1_EDITION_JP) {
        start = kJpBlockBase;
        b->at = kJpOperands;
        if (dungeon == 6) shift_low_operands(&b->at, 3u);
    } else {
        return 0;
    }
    start += (size_t)dungeon * kBlockStride;
    if (disc->userDataSize < start ||
        disc->userDataSize - start < (size_t)kBlockSize) return 0;
    b->bytes = disc->userData + start;
    b->dungeon = dungeon;
    b->dictionary = (uint32_t)block_byte(b, b->at.dictionaryLow) |
                    ((uint32_t)block_byte(b, b->at.dictionaryHigh) << 8);
    b->dictionaryBank = block_byte(b, b->at.dictionaryBank);
    b->pointerPage = block_byte(b, b->at.pointerPage);
    return 1;
}

int theron_dm1_disc_open(const uint8_t* userData, size_t userDataSize,
                         TheronDm1Disc* disc)
{
    static const struct {
        TheronDm1Edition edition;
        size_t base;
        const uint32_t (*layout)[3];
    } editions[2] = {
        { THERON_DM1_EDITION_US, kUsBlockBase, kUsLayout },
        { THERON_DM1_EDITION_JP, kJpBlockBase, kJpLayout }
    };
    int e;
    if (!userData || !disc) return 0;
    memset(disc, 0, sizeof(*disc));
    for (e = 0; e < 2; ++e) {
        int d;
        int matches = 0;
        if (userDataSize < editions[e].base +
                (size_t)THERON_DM1_DUNGEON_COUNT * kBlockStride) continue;
        for (d = 0; d < THERON_DM1_DUNGEON_COUNT; ++d) {
            const uint8_t* block = userData + editions[e].base +
                                   (size_t)d * kBlockStride;
            const uint8_t* maps = block + editions[e].layout[d][0];
            /* Every dungeon opens with the same 5 by 7 Soul Room. */
            if (block[0x263c] == 0x69u && maps[0] == 5u &&
                maps[kMapCounts[d]] == 7u) ++matches;
        }
        if (matches == THERON_DM1_DUNGEON_COUNT) {
            disc->userData = userData;
            disc->userDataSize = userDataSize;
            disc->edition = editions[e].edition;
            return 1;
        }
    }
    return 0;
}

int theron_dm1_user_data_alloc(const uint8_t* image, size_t imageSize,
                               uint8_t** outUserData, size_t* outSize)
{
    static const uint8_t sync[12] = {
        0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00
    };
    TheronDm1Disc probe;
    size_t sector, sectors, skip;
    uint8_t* user;
    if (!image || !outUserData || !outSize) return 0;
    *outUserData = NULL;
    *outSize = 0u;
    /* Raw tracks may contain up to three seconds of pregap before MODE1
     * sectors. Require consecutive sync headers before choosing raw layout. */
    size_t firstRaw = 0u;
    size_t rawCount = imageSize / 2352u;
    for (; firstRaw < rawCount && firstRaw <= 300u; ++firstRaw) {
        size_t at = firstRaw * 2352u;
        if (rawCount - firstRaw >= 2u &&
            !memcmp(image + at, sync, sizeof(sync)) && image[at + 15u] == 1u &&
            !memcmp(image + at + 2352u, sync, sizeof(sync)) &&
            image[at + 2352u + 15u] == 1u) break;
    }
    if (firstRaw < rawCount && firstRaw <= 300u && rawCount - firstRaw >= 2u) {
        sectors = rawCount - firstRaw;
        user = (uint8_t*)malloc(sectors * 2048u);
        if (!user) return 0;
        for (sector = 0u; sector < sectors; ++sector) {
            memcpy(user + sector * 2048u,
                   image + (firstRaw + sector) * 2352u + 16u, 2048u);
        }
        imageSize = sectors * 2048u;
    } else {
        user = (uint8_t*)malloc(imageSize ? imageSize : 1u);
        if (!user) return 0;
        memcpy(user, image, imageSize);
    }
    /* A track file may start with its 2 or 3 second pregap. */
    for (skip = 0u; skip <= 300u && skip * 2048u < imageSize; ++skip) {
        if (theron_dm1_disc_open(user + skip * 2048u,
                                 imageSize - skip * 2048u, &probe)) {
            memmove(user, user + skip * 2048u, imageSize - skip * 2048u);
            *outUserData = user;
            *outSize = imageSize - skip * 2048u;
            return 1;
        }
    }
    free(user);
    return 0;
}

/* ---- dungeon ------------------------------------------------------------ */

typedef struct {
    int mapCount;
    const uint8_t* width;
    const uint8_t* height;
    const uint8_t* offsetX;
    const uint8_t* offsetY;
    const uint8_t* level;
    const uint8_t* difficulty;
    const uint8_t* counts;          /* 16 little-endian words */
    const uint8_t* doorSets;        /* two bytes per map */
    const uint8_t* columns;         /* cumulative first-thing counts */
    const uint8_t* squares;
    const uint8_t* firstThings;
    int columnCount;
    int squareBytes;
    int firstThingUsed;
    int firstThingTotal;
    uint8_t recordSize[16];
    const uint8_t* records[16];
    int recordCount[16];
    const uint8_t* text;
    int textWords;
} DungeonView;

static int dungeon_open(const Block* b, DungeonView* v)
{
    const uint32_t* layout = b->edition == THERON_DM1_EDITION_US
        ? kUsLayout[b->dungeon] : kJpLayout[b->dungeon];
    const uint8_t* p = b->bytes + layout[0];
    uint32_t end = 0u;
    int n = kMapCounts[b->dungeon];
    int i;
    memset(v, 0, sizeof(*v));
    v->mapCount = n;
    v->width = p;
    v->height = p + n;
    v->offsetX = p + 2 * n;
    v->offsetY = p + 3 * n;
    v->level = p + 4 * n;
    v->difficulty = p + 8 * n;
    v->counts = p + 9 * n;
    v->doorSets = v->counts + 32;
    v->columns = v->doorSets + 6 * n;
    v->squares = b->bytes + layout[1];
    v->firstThings = b->bytes + layout[2];
    for (i = 0; i < n; ++i) {
        if (v->width[i] < 1u || v->width[i] > 32u ||
            v->height[i] < 1u || v->height[i] > 32u) return 0;
        v->columnCount += v->width[i];
        v->squareBytes += v->width[i] * v->height[i];
    }
    if (layout[1] + (uint32_t)v->squareBytes > layout[2]) return 0;
    for (i = 0; i < v->squareBytes; ++i) {
        if (v->squares[i] & 0x10u) ++v->firstThingUsed;
    }
    for (i = 0; i < 16; ++i) {
        uint32_t address =
            (uint32_t)bank_byte(b, 0x0c, operand16(b, b->at.thingLow) + (uint32_t)i) |
            ((uint32_t)bank_byte(b, 0x0c, operand16(b, b->at.thingHigh) + (uint32_t)i) << 8);
        unsigned bank = bank_byte(b, 0x0c, operand16(b, b->at.thingBank) + (uint32_t)i);
        uint32_t offset = bank_offset(bank, address);
        v->recordSize[i] =
            bank_byte(b, 0x0c, operand16(b, b->at.thingSize) + (uint32_t)i);
        v->recordCount[i] = le16(v->counts + 2 * i);
        if (v->recordCount[i] > 1023) return 0;
        if (v->recordCount[i] == 0) continue;
        if (address < 0x6000u || v->recordSize[i] == 0u ||
            offset + (uint32_t)v->recordCount[i] * v->recordSize[i] >
                (uint32_t)kBlockSize) return 0;
        v->records[i] = b->bytes + offset;
        end = offset + (uint32_t)v->recordCount[i] * v->recordSize[i];
    }
    /* The text words follow the last thing records.  Their count is not
     * stored; the furthest text string bounds it. */
    v->text = b->bytes + end;
    for (i = 0; i < v->recordCount[2]; ++i) {
        const uint8_t* record = v->records[2] + 4 * i;
        int word = le16(record + 2) >> 3;
        if (le16(record) == 0xffffu) continue;
        while (end + 2u * (uint32_t)word + 2u <= (uint32_t)kBlockSize &&
               !(v->text[2 * word + 1] & 0x80u) && word < 4096) ++word;
        if (word + 1 > v->textWords) v->textWords = word + 1;
    }
    /* The disc keeps the pools as they are at run time, with the free records
     * at the end that ReDMCSB LOADSAVE.C F0435 adds after loading.  Leave
     * those out, because the engine adds its own. */
    for (i = 4; i <= 10; ++i) {
        while (v->recordCount[i] > 0 &&
               le16(v->records[i] + (v->recordCount[i] - 1) * v->recordSize[i]) ==
                   0xffffu) --v->recordCount[i];
    }
    v->recordCount[14] = 0;
    v->recordCount[15] = 0;
    return 1;
}

typedef struct {
    uint8_t wall[16];
    uint8_t floor[16];
    uint8_t creature[16];
    int wallCount, floorCount, creatureCount;
} MapLists;

static void add_creature(MapLists* lists, unsigned type)
{
    int i;
    if (type > 26u) return;
    for (i = 0; i < lists->creatureCount; ++i) {
        if (lists->creature[i] == type) return;
    }
    if (lists->creatureCount < 15) {
        lists->creature[lists->creatureCount++] = (uint8_t)type;
    }
}

/* Walk every thing on a map to learn how many entries of its ornament lists
 * are used and which creatures it holds. */
static int map_lists(const Block* b, const DungeonView* v, int map,
                     int* firstThing, const uint8_t* squares, MapLists* lists)
{
    int squareCount = v->width[map] * v->height[map];
    int walls = 0, floors = 0;
    int s, i;
    uint32_t list;
    memset(lists, 0, sizeof(*lists));
    for (s = 0; s < squareCount; ++s) {
        unsigned thing;
        int guard = 0;
        int isWall = (squares[s] >> 5) == 0;
        if (!(squares[s] & 0x10u)) continue;
        thing = le16(v->firstThings + 2 * (*firstThing)++);
        while (thing != 0xfffeu && thing != 0xffffu && guard++ < 256) {
            int type = (int)((thing >> 10) & 15u);
            int index = (int)(thing & 0x3ffu);
            const uint8_t* record;
            if (!v->records[type] || index >= v->recordCount[type]) return 0;
            record = v->records[type] + index * v->recordSize[type];
            if (type == 3) {
                int ornament = le16(record + 4) >> 12;
                unsigned sensor = le16(record + 2);
                if (isWall) {
                    if (ornament > walls) walls = ornament;
                } else {
                    if (ornament > floors) floors = ornament;
                    if ((sensor & 0x7fu) == 6u) add_creature(lists, sensor >> 7);
                }
            } else if (type == 4) {
                add_creature(lists, record[4]);
            }
            thing = le16(record);
        }
    }
    if (walls > 14) return 0;
    list = operand16(b, b->at.wallLists) + 2u * (uint32_t)map;
    list = bank_byte(b, 0x0c, list) | ((uint32_t)bank_byte(b, 0x0c, list + 1u) << 8);
    for (i = 0; i < walls; ++i) {
        unsigned id = bank_byte(b, 0x0c, list + 2u * (uint32_t)i + 1u) & 0x3fu;
        unsigned pair = id - 1u;    /* the first real ornament has number 1 */
        unsigned graphic = 0u;
        if (pair < sizeof(kWallOrnamentGraphics[0]) / sizeof(kWallOrnamentGraphics[0][0])) {
            graphic = kWallOrnamentGraphics[b->dungeon][pair];
        }
        if (graphic < 259u) return 0;
        lists->wall[i] = (uint8_t)((graphic - 259u) / 2u);
    }
    /* Wall texts use native ornament 0.  The original draws them on its own
     * path and keeps no list entry for them. */
    lists->wall[walls] = 0u;
    lists->wallCount = walls + 1;
    list = operand16(b, b->at.floorLists) + 2u * (uint32_t)map;
    list = bank_byte(b, 0x0c, list) | ((uint32_t)bank_byte(b, 0x0c, list + 1u) << 8);
    for (i = 0; i < floors; ++i) {
        /* Local floor ornament 0 is native 1, local 1 native 5. */
        lists->floor[i] = bank_byte(b, 0x0c, list + (uint32_t)i) == 0u ? 1u : 5u;
    }
    lists->floorCount = floors;
    return 1;
}

/* A key hole, alcove or pressure plate that asks for one kind of object names
 * it by the object's icon number.  Theron's Quest numbers the icons of each
 * dungeon on its own, so change them to Dungeon Master's (ReDMCSB OBJECT.C
 * F0032 compares G0237_as_Graphic559_ObjectInfo[].Type). */
static int object_info_row(const uint8_t* const* records, const int* counts,
                           const uint8_t* sizes, unsigned thing)
{
    int type = (int)((thing >> 10) & 15u), index = (int)(thing & 0x3ffu);
    const uint8_t* r;
    if (type < 5 || type > 10 || !records[type] || index >= counts[type]) return -1;
    r = records[type] + index * sizes[type];
    switch (type) {
        case 5: return 23 + (r[2] & 0x7f);
        case 6: return 69 + (r[2] & 0x7f);
        case 7: return 0;
        case 8: return 2 + (r[3] & 0x7f);
        case 9: return 1 + ((r[4] >> 1) & 3);
        default: return 127 + (r[2] & 0x7f);
    }
}

static int fix_object_sensors(const Block* b, const DungeonView* v, uint8_t* sensors)
{
    unsigned infoBank = block_byte(b, b->at.objectInfoBank);
    uint32_t infoIndex = operand16(b, b->at.objectInfoIndex);
    uint32_t info = (uint32_t)block_byte(b, b->at.objectInfoLow) |
                    ((uint32_t)block_byte(b, b->at.objectInfoHigh) << 8);
    const uint8_t* squares = v->squares;
    uint8_t iconOf[256];
    int present[180] = { 0 };
    int i, m, type, next = 0;
    memset(iconOf, 0xff, sizeof(iconOf));
    for (type = 5; type <= 10; ++type) {
        for (i = 0; i < v->recordCount[type]; ++i) {
            int row = object_info_row(v->records, v->recordCount, v->recordSize,
                                      (unsigned)(type << 10 | i));
            if (row >= 0 && row < 180) present[row] = 1;
        }
    }
    /* Several objects can share an icon number; those in this dungeon win. */
    for (m = 1; m >= 0; --m) {
        for (i = 0; i < 180; ++i) {
            unsigned record = bank_byte(b, infoBank, infoIndex + (uint32_t)i);
            unsigned local = bank_byte(b, infoBank, info + 5u * record);
            if (present[i] == m && iconOf[local] == 0xffu) iconOf[local] = kObjectIcons[i];
        }
    }
    for (m = 0; m < v->mapCount; ++m) {
        int count = v->width[m] * v->height[m];
        for (i = 0; i < count; ++i) {
            unsigned thing;
            int wall = (squares[i] >> 5) == 0, guard = 0;
            if (!(squares[i] & 0x10u)) continue;
            if (next >= v->firstThingUsed) return 0;
            thing = le16(v->firstThings + 2 * next++);
            while (thing != 0xfffeu && thing != 0xffffu && guard++ < 256) {
                int index = (int)(thing & 0x3ffu);
                type = (int)((thing >> 10) & 15u);
                if (!v->records[type] || index >= v->recordCount[type]) return 0;
                if (type == 3) {
                    uint8_t* r = sensors + 8 * index;
                    unsigned word = le16(r + 2), kind = word & 0x7fu;
                    if (wall ? kind == 2u || kind == 3u || kind == 4u || kind == 11u ||
                                   kind == 13u || kind == 16u || kind == 17u
                             : kind == 4u || kind == 8u) {
                        put16(r + 2, kind | (unsigned)iconOf[(word >> 7) & 0xffu] << 7);
                    }
                }
                thing = le16(v->records[type] + index * v->recordSize[type]);
            }
        }
        squares += count;
    }
    return 1;
}


/* The JP executable stores TextString offsets in bytes into NUL-terminated
 * native text. PC 3.4 expects offsets in words into a 5-bit character stream.
 * Append only losslessly representable champion mirror records. Other native
 * strings remain in the copied source block pending a Japanese text renderer.
 */
static int jp_mirror_text(const Block* b, const DungeonView* v, int index,
                          const uint8_t** text, size_t* length)
{
    const uint8_t *r, *t;
    size_t off, available, n = 0, lines = 0, start = 0;
    if (b->edition != THERON_DM1_EDITION_JP || index >= v->recordCount[2] ||
        v->recordSize[2] != 4u) return 0;
    r = v->records[2] + 4 * index;
    if (le16(r) == 0xffffu) return 0;
    off = (size_t)(le16(r + 2) >> 3);
    available = (size_t)(b->bytes + kBlockSize - v->text);
    if (off >= available) return 0;
    t = v->text + off;
    while (n < available - off && n < 256u && t[n]) {
        unsigned c = t[n];
        if (c != 10 && c != 32 && c != 46 && !(c >= 65 && c <= 90))
            return 0;
        if (c == 10) {
            size_t len = n - start;
            if (lines == 0 && (len == 0 || len > 8)) return 0;
            if (lines == 3 && (len != 1 || (t[start] != 77 && t[start] != 70)))
                return 0;
            if (lines >= 4) {
                size_t k;
                if (!len) return 0;
                for (k = start; k < n; ++k)
                    if (t[k] < 65 || t[k] > 80) return 0;
            }
            ++lines;
            start = n + 1;
        }
        ++n;
    }
    if (n >= available - off || n >= 256u || lines != 7 || start != n) return 0;
    *text = t;
    *length = n;
    return 1;
}

static int jp_append_mirrors(const Block* b, const DungeonView* v,
                             uint8_t* packed, size_t capacity,
                             uint16_t* offsets, size_t* used)
{
    int i;
    size_t words = (size_t)v->textWords;
    if (b->edition != THERON_DM1_EDITION_JP) { *used = words; return 1; }
    /* A nonmirror JP string cannot be decoded as PC 5-bit text. Point its
     * runtime record at an empty string; the native text pool retains the
     * original bytes for Japanese display. This also prevents accidental
     * mirror candidates from random Shift-JIS bytes. */
    if (words >= capacity || words >= 8192u) return 0;
    uint16_t empty = (uint16_t)words;
    put16(packed + 2u * words++, 0xfc00u);
    for (i = 0; i < v->recordCount[2]; ++i) {
        const uint8_t* text;
        size_t length, j, begin;
        unsigned word = 0, digits = 0;
        offsets[i] = le16(v->records[2] + 4 * i) == 0xffffu ? 0xffffu : empty;
        if (!jp_mirror_text(b, v, i, &text, &length)) continue;
        begin = words;
        for (j = 0; j <= length; ++j) {
            unsigned c = j == length ? 0u : text[j];
            unsigned code = c == 0 ? 31u : c == 10 ? 28u : c == 32 ? 26u : c == 46 ? 27u : c - 65u;
            word |= code << (10u - 5u * digits);
            if (++digits == 3u || c == 0) {
                if (words >= capacity || words >= 8192u) return 0;
                if (c == 0) word |= 0x8000u;
                put16(packed + 2u * words++, word);
                word = digits = 0;
            }
        }
        if (begin >= 8192u) return 0;
        offsets[i] = (uint16_t)begin;
    }
    *used = words;
    return 1;
}

/* The original's own list of the creatures that may be on each map, read by
 * F0139 (0xFAE5-0xFAF9 of the American disc: LDA counts,X ... LDA lists,Y).
 * A monster that is teleported to a map without its kind vanishes there. */
static void map_creature_lists(const Block* b, MapLists* lists, int mapCount)
{
    static const int16_t code[] = { 0xbd, -1, -1, 0xf0, -1, 0x22, 0x0a, 0xa8,
                                    0xb9, -1, -1, 0x85, 0x14, 0xb9 };
    const uint32_t length = (uint32_t)(sizeof(code) / sizeof(code[0]));
    uint32_t at;
    int m;
    for (at = 0u; at + length <= 0x18000u; ++at) {
        uint32_t k = 0u;
        while (k < length && (code[k] < 0 || b->bytes[at + k] == (uint8_t)code[k])) ++k;
        if (k == length) break;
    }
    if (at + length > 0x18000u) return;
    for (m = 0; m < mapCount; ++m) {
        unsigned count = bank_byte(b, 0x0c, operand16(b, at + 1u) + (uint32_t)m);
        uint32_t entry = operand16(b, at + 9u) + 2u * (uint32_t)m;
        uint32_t list = (uint32_t)bank_byte(b, 0x0c, entry) |
                        ((uint32_t)bank_byte(b, 0x0c, entry + 1u) << 8);
        unsigned i;
        if (count > 15u) continue;
        lists[m].creatureCount = 0;
        for (i = 0u; i < count; ++i) add_creature(&lists[m], bank_byte(b, 0x0c, list + i));
    }
}

/* The address of an active group, 16 bytes each, as the program reckons it
 * (file offset 0x14D0), and the page it puts at $8000. Page 8 is at $A000. */
static void active_group_cells(const Block* b, uint8_t cells[256])
{
    static const int16_t code[] = {
        0x64, 0x15, 0x0a, 0x26, 0x15, 0x0a, 0x26, 0x15, 0x0a, 0x26, 0x15, 0x0a, 0x26, 0x15,
        0x18, 0x69, -1, 0x85, 0x14, 0xa5, 0x15, 0x69, -1, 0x85, 0x15, 0xa9, -1, 0x20 };
    const uint32_t length = (uint32_t)(sizeof(code) / sizeof(code[0]));
    uint32_t at;
    for (at = 0u; at + length <= (uint32_t)kPage; ++at) {
        uint32_t k = 0u;
        while (k < length && (code[k] < 0 || b->bytes[at + k] == (uint8_t)code[k])) ++k;
        if (k == length) break;
    }
    if (at + length > (uint32_t)kPage) return;
    for (uint32_t i = 0u; i < 256u; ++i) {
        const uint32_t address = ((uint32_t)block_byte(b, at + 16u) |
            (uint32_t)block_byte(b, at + 22u) << 8) + 16u * i + 3u;
        const unsigned page = address < 0xa000u ? block_byte(b, at + 26u) : 8u;
        cells[i] = address < 0x8000u || address >= 0xc000u ? 0u
            : block_byte(b, page * (uint32_t)kPage + (address & 0x1fffu));
    }
}

int theron_dm1_build_dungeon(const TheronDm1Disc* disc, int dungeon,
                             uint8_t** outBytes, size_t* outSize)
{
    Block b;
    DungeonView v;
    MapLists lists[kMaxMaps];
    uint8_t* out;
    uint8_t* p;
    uint8_t* jpText = NULL;
    uint16_t jpOffsets[1024];
    size_t textWords;
    uint32_t doorSetTable;
    size_t size, rawSize = 0u;
    size_t rawOffset = 0u;
    const uint8_t* squares;
    unsigned sum = 0u;
    int firstThing = 0;
    int i, m;
    if (!outBytes || !outSize) return 0;
    *outBytes = NULL;
    *outSize = 0u;
    if (!block_open(disc, dungeon, &b) || !dungeon_open(&b, &v)) return 0;
    textWords = (size_t)v.textWords;
    if (b.edition == THERON_DM1_EDITION_JP) {
        if (textWords > 8192u || v.recordCount[2] > 1024) return 0;
        jpText = (uint8_t*)calloc(8192u, 2u);
        if (!jpText) return 0;
        memcpy(jpText, v.text, 2u * textWords);
        if (!jp_append_mirrors(&b, &v, jpText, 8192u, jpOffsets, &textWords)) {
            free(jpText);
            return 0;
        }
    }
    squares = v.squares;
    for (m = 0; m < v.mapCount; ++m) {
        if (!map_lists(&b, &v, m, &firstThing, squares, &lists[m])) { free(jpText); return 0; }
        squares += v.width[m] * v.height[m];
    }
    map_creature_lists(&b, lists, v.mapCount);
    for (m = 0; m < v.mapCount; ++m) {
        rawSize += (size_t)(v.width[m] * v.height[m] + lists[m].creatureCount +
                            lists[m].wallCount + lists[m].floorCount);
    }
    /* Dungeon Master keeps 300 spare entries so that things can be dropped on
     * squares that held none (ReDMCSB LOADSAVE.C F0435). */
    v.firstThingTotal = v.firstThingUsed + 300;
    size = 44u + 16u * (size_t)v.mapCount + 2u * (size_t)v.columnCount +
           2u * (size_t)v.firstThingTotal + 2u * textWords +
           rawSize + 2u;
    for (i = 0; i < 16; ++i) {
        size += (size_t)v.recordCount[i] * v.recordSize[i];
    }
    if (rawSize > 0xffffu) { free(jpText); return 0; }
    out = (uint8_t*)calloc(1u, size);
    if (!out) { free(jpText); return 0; }
    put16(out, block_byte(&b, b.at.seed));
    put16(out + 2, (unsigned)rawSize);
    out[4] = (uint8_t)v.mapCount;
    put16(out + 6, (unsigned)textWords);
    /* The Soul Room is entered at (2,3) facing east. */
    put16(out + 8, (1u << 10) | (3u << 5) | 2u);
    put16(out + 10, (unsigned)v.firstThingTotal);
    for (i = 0; i < 16; ++i) put16(out + 12 + 2 * i, (unsigned)v.recordCount[i]);
    doorSetTable = operand16(&b, b.at.doorSetTable);
    p = out + 44;
    for (m = 0; m < v.mapCount; ++m, p += 16) {
        unsigned set0, set1;
        put16(p, (unsigned)rawOffset);
        p[6] = v.offsetX[m];
        p[7] = v.offsetY[m];
        put16(p + 8, (unsigned)((v.level[m] & 0x3fu) |
                                ((v.width[m] - 1u) << 6) |
                                ((v.height[m] - 1u) << 11)));
        put16(p + 10, (unsigned)(lists[m].wallCount |
                                 (lists[m].floorCount << 8)));
        put16(p + 12, (unsigned)((lists[m].creatureCount << 4) |
                                 ((v.difficulty[m] & 15u) << 12)));
        set0 = bank_byte(&b, 0x0c, doorSetTable + 2u * (uint32_t)m);
        set1 = bank_byte(&b, 0x0c, doorSetTable + 2u * (uint32_t)m + 1u);
        put16(p + 14, (unsigned)((kDoorSets[dungeon][set0 % 3u] << 8) |
                                 (kDoorSets[dungeon][set1 % 3u] << 12)));
        rawOffset += (size_t)(v.width[m] * v.height[m] + lists[m].creatureCount +
                              lists[m].wallCount + lists[m].floorCount);
    }
    memcpy(p, v.columns, 2u * (size_t)v.columnCount);
    p += 2 * v.columnCount;
    memcpy(p, v.firstThings, 2u * (size_t)v.firstThingUsed);
    memset(p + 2 * v.firstThingUsed, 0xff, 600u);
    p += 2 * v.firstThingTotal;
    memcpy(p, jpText ? jpText : v.text, 2u * textWords);
    free(jpText);
    p += 2u * textWords;
    for (i = 0; i < 16; ++i) {
        size_t bytes = (size_t)v.recordCount[i] * v.recordSize[i];
        if (bytes) memcpy(p, v.records[i], bytes);
        if (i == 2 && b.edition == THERON_DM1_EDITION_JP) {
            int t;
            for (t = 0; t < v.recordCount[2]; ++t) {
                if (jpOffsets[t] != 0xffffu) {
                    unsigned flags = le16(p + 4 * t + 2) & 7u;
                    put16(p + 4 * t + 2, ((unsigned)jpOffsets[t] << 3) | flags);
                }
            }
        }
        if (i == 3 && bytes && !fix_object_sensors(&b, &v, p)) {
            free(out);
            return 0;
        }
        p += bytes;
    }
    squares = v.squares;
    for (m = 0; m < v.mapCount; ++m) {
        size_t bytes = (size_t)(v.width[m] * v.height[m]);
        memcpy(p, squares, bytes);
        squares += bytes;
        p += bytes;
        memcpy(p, lists[m].creature, (size_t)lists[m].creatureCount);
        p += lists[m].creatureCount;
        memcpy(p, lists[m].wall, (size_t)lists[m].wallCount);
        p += lists[m].wallCount;
        memcpy(p, lists[m].floor, (size_t)lists[m].floorCount);
        p += lists[m].floorCount;
    }
    for (i = 0; i < (int)(size - 2u); ++i) sum += out[i];
    put16(p, sum & 0xffffu);
    *outBytes = out;
    *outSize = size;
    return 1;
}

/* ---- original pictures --------------------------------------------------- */

static void picture_free(Picture* pic)
{
    free(pic->pixels);
    free(pic->opaque);
    memset(pic, 0, sizeof(*pic));
}

static int picture_alloc(Picture* pic, int width, int height)
{
    size_t count = (size_t)width * (size_t)height;
    pic->width = width;
    pic->height = height;
    pic->pixels = (uint8_t*)calloc(count, 1u);
    pic->opaque = (uint8_t*)calloc(count, 1u);
    if (pic->pixels && pic->opaque) return 1;
    picture_free(pic);
    return 0;
}

/* Two pixels per byte with a five byte header; colour 15 is transparent. */
static int load_sprite(const Block* b, unsigned bank, uint32_t address, Picture* pic)
{
    int bytesPerRow = bank_byte(b, bank, address);
    int y1 = bank_byte(b, bank, address + 3u);
    int y2 = bank_byte(b, bank, address + 4u);
    int x, y;
    memset(pic, 0, sizeof(*pic));
    if (bytesPerRow < 1 || bytesPerRow > 80 || y2 < y1 || y2 - y1 > 140) return 0;
    if (!picture_alloc(pic, bytesPerRow * 2, y2 - y1 + 1)) return 0;
    pic->x = bank_byte(b, bank, address + 1u);
    pic->y = y1;
    for (y = 0; y < pic->height; ++y) {
        for (x = 0; x < pic->width; ++x) {
            uint8_t pair = bank_byte(b, bank, address + 5u +
                (uint32_t)(y * bytesPerRow + (x >> 1)));
            uint8_t colour = (x & 1) ? (uint8_t)(pair & 15u) : (uint8_t)(pair >> 4);
            pic->pixels[y * pic->width + x] = colour;
            pic->opaque[y * pic->width + x] = colour != kTransparentTq;
        }
    }
    pic->span = (int)bank_byte(b, bank, address + 2u) - pic->x + 1;
    if (pic->span < 1 || pic->span > pic->width) pic->span = pic->width;
    return 1;
}

typedef struct {
    const Block* b;
    unsigned bank;
    uint32_t address;
    unsigned flags;
} TileReader;

static uint8_t tile_next(TileReader* r)
{
    return bank_byte(r->b, r->bank, r->address++);
}

/* Eight rows of one bit plane, stored in place or as a pointer to rows shared
 * with other tiles. */
static void tile_rows(TileReader* r, uint8_t rows[8])
{
    int i;
    int inPlace = (int)(r->flags & 1u);
    r->flags >>= 1;
    if (inPlace) {
        for (i = 0; i < 8; ++i) rows[i] = tile_next(r);
    } else {
        unsigned high = tile_next(r);
        unsigned low = tile_next(r);
        uint32_t base = ((uint32_t)r->b->pointerPage + (low & 3u)) * (uint32_t)kPage +
                        ((high << 8) | (low & 0xfcu));
        for (i = 0; i < 8; ++i) rows[i] = block_byte(r->b, base + (uint32_t)i);
    }
}

static void tile_draw(TileReader* r, unsigned planeMask, Picture* pic, int px, int py)
{
    uint8_t mask[8] = { 0 };
    uint8_t planes[4][8];
    int plane, x, y;
    int opaque;
    r->flags = tile_next(r);
    opaque = (r->flags & 0x40u) != 0u;
    memset(planes, 0, sizeof(planes));
    if ((planeMask & 0x10u) && !opaque) tile_rows(r, mask);
    for (plane = 0; plane < 4; ++plane) {
        if (planeMask & (1u << plane)) tile_rows(r, planes[plane]);
    }
    for (y = 0; y < 8; ++y) {
        for (x = 0; x < 8; ++x) {
            size_t at = (size_t)((py + y) * pic->width + px + x);
            unsigned bit = 0x80u >> x;
            unsigned colour = 0u;
            for (plane = 0; plane < 4; ++plane) {
                if (planes[plane][y] & bit) colour |= 1u << plane;
            }
            pic->pixels[at] = (uint8_t)colour;
            pic->opaque[at] = (mask[y] & bit) ? 0u : 1u;
        }
    }
}

/* A picture made of 8 by 8 tiles with a six byte header, which starts with the
 * number of columns. */
static int load_tiles(const Block* b, unsigned bank, uint32_t address, int columns, Picture* pic)
{
    int y1 = bank_byte(b, bank, address + 3u);
    int y2 = bank_byte(b, bank, address + 4u);
    unsigned planeMask = bank_byte(b, bank, address + 5u);
    int rows, row, column;
    TileReader stream;
    memset(pic, 0, sizeof(*pic));
    if (address < 0x6000u || columns < 1 || columns > 40 || y2 < y1) return 0;
    rows = (y2 - y1) / 8 + 1;
    if (rows > 30 || !picture_alloc(pic, columns * 8, rows * 8)) return 0;
    pic->x = bank_byte(b, bank, address + 1u);
    pic->y = y1;
    stream.b = b;
    stream.bank = bank;
    stream.address = address + 6u;
    stream.flags = 0u;
    for (row = 0; row < rows; ++row) {
        for (column = 0; column < columns; ++column) {
            unsigned first = bank_byte(b, bank, stream.address);
            if (first == 0u) {
                ++stream.address;
            } else if (first & 0x20u) {
                TileReader shared;
                shared.b = b;
                shared.bank = b->dictionaryBank;
                shared.address = b->dictionary + ((first & 0x1fu) << 8) +
                                 bank_byte(b, bank, stream.address + 1u);
                shared.flags = 0u;
                stream.address += 2u;
                tile_draw(&shared, planeMask, pic, column * 8, row * 8);
            } else {
                tile_draw(&stream, planeMask, pic, column * 8, row * 8);
            }
        }
    }
    return 1;
}

typedef struct {
    unsigned bank;
    uint32_t low, high, page;
} PictureTable;

static PictureTable picture_table(const Block* b, unsigned bank,
                                  uint32_t lowAt, uint32_t highAt, uint32_t pageAt)
{
    PictureTable table;
    table.bank = bank;
    table.low = operand16(b, lowAt);
    table.high = operand16(b, highAt);
    table.page = operand16(b, pageAt);
    return table;
}

static int table_length(const PictureTable* table)
{
    return table->high > table->low ? (int)(table->high - table->low) : 0;
}

static int load_from_table(const Block* b, const PictureTable* table, int index,
                           int tiles, Picture* pic)
{
    uint32_t address = (uint32_t)bank_byte(b, table->bank, table->low + (uint32_t)index) |
        ((uint32_t)bank_byte(b, table->bank, table->high + (uint32_t)index) << 8);
    unsigned bank = bank_byte(b, table->bank, table->page + (uint32_t)index);
    memset(pic, 0, sizeof(*pic));
    if (address < 0x6000u || bank >= 0x20u) return 0;
    /* Pictures for tiling (tiles == 2) are four columns wide whatever they say. */
    return tiles ? load_tiles(b, bank, address, tiles == 2 ? 4 : bank_byte(b, bank, address), pic)
                 : load_sprite(b, bank, address, pic);
}

/* ---- PC 3.4 graphics ------------------------------------------------------ */

static uint8_t* graphic_new(Graphic* set, int index, int width, int height, uint8_t fill)
{
    Graphic* g = &set[index];
    free(g->pixels);
    g->width = width;
    g->height = height;
    g->pixels = (uint8_t*)malloc((size_t)width * (size_t)height);
    if (g->pixels) memset(g->pixels, fill, (size_t)width * (size_t)height);
    return g->pixels;
}

static void graphic_put(Graphic* g, int x, int y, uint8_t colour)
{
    if (g->pixels && x >= 0 && y >= 0 && x < g->width && y < g->height) {
        g->pixels[y * g->width + x] = colour;
    }
}

static void graphic_box(Graphic* g, int x, int y, int width, int height, uint8_t colour)
{
    int i;
    for (i = 0; i < width; ++i) {
        graphic_put(g, x + i, y, colour);
        graphic_put(g, x + i, y + height - 1, colour);
    }
    for (i = 0; i < height; ++i) {
        graphic_put(g, x, y + i, colour);
        graphic_put(g, x + width - 1, y + i, colour);
    }
}

static void graphic_fill(Graphic* g, int x, int y, int width, int height, uint8_t colour)
{
    int i, j;
    for (j = 0; j < height; ++j) {
        for (i = 0; i < width; ++i) graphic_put(g, x + i, y + j, colour);
    }
}

/* Copy the opaque pixels of a picture; (x, y) is where its top left goes. */
static void graphic_draw(Graphic* g, const Picture* pic, int x, int y,
                         const uint8_t colours[16])
{
    int i, j;
    for (j = 0; j < pic->height; ++j) {
        for (i = 0; i < pic->width; ++i) {
            size_t at = (size_t)(j * pic->width + i);
            if (pic->opaque[at]) {
                graphic_put(g, x + i, y + j, colours[pic->pixels[at] & 15u]);
            }
        }
    }
}

static const TheronDm1Placement* placement_of(int graphic)
{
    size_t i;
    for (i = 0u; i < sizeof(kPlacements) / sizeof(kPlacements[0]); ++i) {
        if (kPlacements[i].graphic == graphic) return &kPlacements[i];
    }
    return NULL;
}

/* Put a picture on a canvas of the size the engine expects, with its visible
 * part where the PC graphic has it. */
static void place_picture(Graphic* set, int graphic, const Picture* pic,
                          const TheronDm1Placement* spot)
{
    int left = pic->width, top = pic->height;
    int x, y;
    if (!spot) return;
    for (y = 0; y < pic->height; ++y) {
        for (x = 0; x < pic->width; ++x) {
            if (!pic->opaque[y * pic->width + x]) continue;
            if (x < left) left = x;
            if (y < top) top = y;
        }
    }
    if (left == pic->width) return;
    if (!graphic_new(set, graphic, spot->width, spot->height, spot->transparent)) return;
    graphic_draw(&set[graphic], pic, (int)spot->opaqueX - left,
                 (int)spot->opaqueY - top, kColour);
}

static void place_from_table_like(const Block* b, Graphic* set, const PictureTable* table,
                             int index, int tiles, int graphic, int like)
{
    Picture pic;
    if (graphic <= 0 || graphic >= THERON_DM1_GRAPHIC_COUNT) return;
    if (!load_from_table(b, table, index, tiles, &pic)) return;
    place_picture(set, graphic, &pic, placement_of(like));
    picture_free(&pic);
}

static void place_from_table(const Block* b, Graphic* set, const PictureTable* table,
                             int index, int tiles, int graphic)
{
    place_from_table_like(b, set, table, index, tiles, graphic, graphic);
}

/* Pictures of the dungeon view.  The original stores them with their place in
 * the 224 by 136 view, so each one is cut out where the PC view expects its
 * own graphic.  `mirror` marks a left half whose right half is its mirror
 * image. */
typedef struct {
    uint32_t at;                /* picture address in the US program */
    uint16_t graphic;
    uint16_t width, height;
    int16_t x, y;               /* view position of the graphic */
    uint8_t mirror;
} ViewPiece;

static const ViewPiece kViewPieces[] = {
    { 0x1110e, 104, 44, 49, 0, 25, 0 },
    { 0x11136, 106, 85, 51, 0, 25, 0 },
    { 0x1113a, 105, 85, 51, 139, 25, 0 },
    { 0x11283, 107, 76, 51, 74, 25, 0 },
    { 0x11337, 101, 75, 71, 0, 20, 0 },
    { 0x1133b, 100, 75, 71, 149, 20, 0 },
    { 0x114bd, 102, 104, 71, 60, 20, 0 },
    { 0x11599, 96, 60, 111, 0, 9, 0 },
    { 0x1159d, 95, 60, 111, 164, 9, 0 },
    { 0x1172c, 97, 160, 111, 32, 9, 0 },
    { 0x1182f, 94, 32, 136, 0, 0, 0 },
    { 0x11833, 93, 32, 136, 192, 0, 0 },
    { 0x11190, 90, 16, 43, 11, 28, 0 },
    { 0x112cd, 89, 13, 44, 77, 27, 0 },
    { 0x11521, 88, 21, 65, 61, 22, 0 },
    { 0x11790, 87, 25, 94, 43, 14, 0 },
    { 0x118e3, 86, 32, 123, 96, 0, 0 },
    { 0x115f0, 91, 102, 4, 61, 14, 0 },
    { 0x113ae, 92, 70, 3, 77, 22, 0 },
    { 0x111b4, 108, 77, 46, 0, 25, 0 },
    { 0x11304, 109, 76, 46, 74, 25, 1 },
    { 0x113cc, 110, 60, 62, 0, 22, 0 },
    { 0x11569, 111, 100, 63, 62, 22, 1 },
    { 0x11644, 112, 32, 100, 0, 9, 0 },
    { 0x117bd, 113, 160, 100, 32, 9, 1 },
    { 0x118f1, 114, 30, 44, 0, 58, 0 },
    { 0x111bc, 115, 75, 41, 0, 28, 0 },
    { 0x11313, 116, 76, 49, 74, 28, 1 },
    { 0x113d4, 117, 61, 62, 0, 24, 0 },
    { 0x11578, 118, 98, 62, 63, 24, 1 },
    { 0x1164c, 119, 32, 91, 0, 18, 0 },
    { 0x117cc, 120, 152, 92, 36, 17, 1 },
    { 0x11900, 121, 30, 60, 0, 76, 0 },
    { 0x11397, 122, 8, 5, 60, 57, 0 },
    { 0x11625, 123, 20, 43, 32, 57, 0 },
    { 0x1162d, 124, 20, 39, 32, 60, 0 },
    { 0x1183a, 125, 16, 13, 0, 73, 0 },
    { 0x111a6, 50, 79, 8, 1, 66, 0 },
    { 0x112ef, 51, 64, 8, 80, 66, 1 },
    { 0x113e6, 52, 72, 13, 0, 77, 0 },
    { 0x11554, 53, 92, 12, 66, 77, 1 },
    { 0x11617, 54, 57, 24, 0, 93, 0 },
    { 0x117ec, 55, 140, 24, 42, 93, 1 },
    { 0x1184c, 56, 24, 12, 0, 124, 0 },
    { 0x11920, 57, 172, 12, 26, 124, 1 },
    /* The faint outlines of hidden pits; only dungeons 4 and 7 have them. */
    { 0x113de, 58, 72, 13, 0, 77, 0 },
    { 0x11545, 59, 92, 12, 66, 77, 1 },
    { 0x1160f, 60, 57, 24, 0, 93, 0 },
    { 0x117dd, 61, 140, 24, 42, 93, 1 },
    { 0x11844, 62, 24, 12, 0, 124, 0 },
    { 0x11911, 63, 172, 12, 26, 124, 1 },
    { 0x11362, 64, 70, 5, 0, 19, 0 },
    { 0x114de, 65, 90, 5, 67, 19, 1 },
    { 0x115b5, 66, 52, 9, 0, 8, 0 },
    { 0x1174d, 67, 140, 9, 42, 8, 1 },
    { 0x11800, 68, 16, 4, 0, 0, 0 },
    { 0x118b2, 69, 170, 4, 27, 0, 1 }
};

/* The Japanese view code is the same code 0x83 bytes earlier. */
static uint32_t view_site(const Block* b, uint32_t usOffset)
{
    return b->edition == THERON_DM1_EDITION_JP ? usOffset - 0x83u : usOffset;
}

static int load_at(const Block* b, uint32_t site, Picture* pic)
{
    return load_tiles(b, block_byte(b, site + 2u), operand16(b, site),
                      bank_byte(b, block_byte(b, site + 2u), operand16(b, site)), pic);
}

static int view_pixel(const Picture* pic, int vx, int vy, int mirror, uint8_t* colour)
{
    size_t at;
    if (mirror && vx >= 112) vx = 223 - vx;
    vx -= pic->x;
    vy -= pic->y;
    if (vx < 0 || vy < 0 || vx >= pic->width || vy >= pic->height) return 0;
    at = (size_t)(vy * pic->width + vx);
    if (!pic->opaque[at]) return 0;
    *colour = kColour[pic->pixels[at] & 15u];
    return 1;
}

int theron_dm1_wall_rect(int graphic, int* x, int* y, int* width, int* height)
{
    size_t i;
    if (graphic == 103) {
        *x = 180; *y = 25; *width = 44; *height = 49;
        return 1;
    }
    if (graphic < 93 || graphic > 107) return 0;
    for (i = 0u; i < sizeof(kViewPieces) / sizeof(kViewPieces[0]); ++i) {
        const ViewPiece* piece = &kViewPieces[i];
        if (piece->graphic != graphic) continue;
        *x = piece->x; *y = piece->y;
        *width = piece->width; *height = piece->height;
        return 1;
    }
    return 0;
}

/* The plain stone panel that the original draws behind every text on a wall.
 * It is no picture but a shaded rectangle; the measures were read from the
 * original program's output.  `view` is the engine's view wall number: 0-1, 5-6
 * and 10-11 are side walls three, two and one squares ahead, 2-4, 7-9 and 12
 * front walls. */
int theron_dm1_text_panel(int view, uint8_t* pixels, int stride)
{
    enum { kBlack = 0, kStone1 = 1, kStone2 = 2, kGrey = 12, kLight = 13 };
    static const struct { int16_t view, x, y, width, height; } front[7] = {
        { 2, -5, 38, 56, 26 }, { 3, 83, 38, 56, 26 }, { 4, 163, 38, 56, 26 },
        { 7, -40, 37, 82, 37 }, { 8, 70, 37, 82, 37 }, { 9, 178, 37, 46, 37 },
        { 12, 45, 36, 136, 56 }
    };
    /* Side walls on the left: the lower edge runs up to the right.  Each row of
     * `edge` holds the first and last column of that line. */
    static const struct { uint8_t x, y, width, straight, rows, edge[9][2]; } side[3] = {
        { 77, 37, 7, 20, 3, { { 5, 6 }, { 3, 4 }, { 0, 3 } } },
        { 65, 37, 8, 27, 5, { { 6, 7 }, { 5, 6 }, { 3, 5 }, { 2, 3 }, { 0, 1 } } },
        { 42, 36, 13, 39, 9, { { 12, 12 }, { 10, 11 }, { 9, 10 }, { 7, 9 }, { 5, 6 },
                               { 4, 4 }, { 2, 3 }, { 0, 1 }, { 0, 0 } } }
    };
    int i, x, y;
    if (!pixels || stride < 224) return 0;
    for (i = 0; i < 7; ++i) {
        const int w = front[i].width, h = front[i].height;
        const int depth = view < 5 ? 3 : view < 10 ? 2 : 1;
        const uint8_t fill = (uint8_t)(depth == 3 ? kGrey : depth == 2 ? kStone1 : kStone2);
        const uint8_t rim = (uint8_t)(depth == 1 ? kGrey : kBlack);
        if (front[i].view != view) continue;
        for (y = 0; y < h; ++y) {
            for (x = 0; x < w; ++x) {
                uint8_t c = fill;
                if (front[i].x + x < 0 || front[i].x + x > 223) continue;
                if (depth < 3 && (x == 1 || (y == 1 && front[i].x + x))) c = kGrey;
                if (!x || !y || x == w - 1 || y == h - 1) c = rim;
                pixels[(front[i].y + y) * stride + front[i].x + x] = c;
            }
        }
        return 1;
    }
    i = view / 5;
    if (view < 0 || view > 11 || view % 5 > 1) return 0;
    for (y = 0; y < side[i].straight + side[i].rows; ++y) {
        const int line = y - side[i].straight;
        /* Two squares away the upper edge drops one row near its end. */
        const int step = i == 1 && y < 2 ? 5 : side[i].width;
        const int last = line >= 0 ? side[i].edge[line][1] : (y ? side[i].width : step) - 1;
        for (x = 0; x <= last; ++x) {
            const int column = view % 5 ? 223 - side[i].x - x : side[i].x + x;
            uint8_t c = (uint8_t)(i == 0 ? kGrey : i == 1 ? kStone1 : kStone2);
            if (!x || !y || x >= step || (line >= 0 && x >= side[i].edge[line][0])) {
                c = i ? kGrey : kBlack;
            } else if (line < 0 && x == side[i].width - 1) {
                c = (uint8_t)(i == 0 ? kBlack : i == 1 ? kStone2 : kLight);
            }
            pixels[(side[i].y + y) * stride + column] = c;
        }
    }
    return 1;
}

int theron_dm1_piece_rect(int graphic, int* x, int* y, int* width, int* height, int* flip)
{
    size_t i;
    if (graphic >= 93 && graphic <= 107) return 0;
    if (graphic == 91 || graphic == 92) {
        /* The beam over a door is the same picture for all three doors. */
        const int middle = *x + *width / 2;
        const int step = graphic == 91 ? 144 : 96;
        *x = (graphic == 91 ? 61 : 77) + (middle < 75 ? -step : middle > 149 ? step : 0);
        *y = graphic == 91 ? 14 : 22;
        *width = graphic == 91 ? 102 : 70;
        *height = graphic == 91 ? 4 : 3;
        *flip = 0;
        return 1;
    }
    for (i = 0u; i < sizeof(kViewPieces) / sizeof(kViewPieces[0]); ++i) {
        const ViewPiece* piece = &kViewPieces[i];
        int side;
        if (piece->graphic != graphic) continue;
        /* The picture on the left, or its mirror image on the right. */
        for (side = 0; side < 2 - piece->mirror; ++side) {
            /* The far hole in the ceiling to the right lies a little nearer. */
            int left = side ? (graphic == 64 ? 216 : 224) - piece->x - piece->width : piece->x;
            int nearer = *x + *width / 2 - (left + piece->width / 2);
            if (nearer < -18 || nearer > 14 || *y < piece->y - 5 || *y > piece->y + 5) continue;
            *x = left;
            *y = piece->y;
            *width = piece->width;
            *height = piece->height;
            *flip = side;
            return 1;
        }
    }
    return 0;
}

int theron_dm1_piece_shift(int graphic, int x, int y, int width, int height,
                           int* dx, int* dy)
{
    size_t i;
    int side;
    *dx = *dy = 0;
    for (i = 0u; i < sizeof(kViewPieces) / sizeof(kViewPieces[0]); ++i) {
        const ViewPiece* piece = &kViewPieces[i];
        if (piece->graphic != graphic || piece->width != width ||
            piece->height != height) continue;
        for (side = 0; side < 2; ++side) {
            int moveX = (side ? 224 - piece->x - width : piece->x) - x;
            int moveY = piece->y - y;
            if (moveX < -6 || moveX > 6 || moveY < -3 || moveY > 3) continue;
            *dx = moveX;
            *dy = moveY;
            return moveX != 0 || moveY != 0;
        }
    }
    return 0;
}

int theron_dm1_picture_origin(const TheronDm1Screen* screen, int graphic, int* x, int* y)
{
    int i = graphic >= 391 && graphic < 397 ? graphic - 391
          : graphic >= 415 && graphic < 421 ? graphic - 409 : graphic == 453 ? 12 : -1;
    if (!screen || i < 0 || !screen->origins[i].known) return 0;
    *x = screen->origins[i].x;
    *y = screen->origins[i].y;
    return 1;
}

void theron_dm1_door_rect(int graphic, int side, int pictureWidth, int pictureHeight,
                          int* srcX, int srcY, int* x, int* y, int* width, int* height)
{
    /* First the engine's rectangle of a closed door, then the original's, for
     * the left, middle and right door at the three distances. */
    static const struct { uint8_t x, y, width, height, fromX, toX, toY, toWidth; }
    doors[3][3] = {
        { { 30, 29, 43, 38, 1, 24, 28, 48 }, { 90, 30, 44, 38, 0, 88, 28, 48 },
          { 151, 29, 43, 38, 0, 152, 28, 48 } },
        { { 0, 24, 60, 59, 4, 0, 24, 64 }, { 80, 24, 64, 59, 0, 80, 24, 64 },
          { 164, 23, 60, 59, 0, 160, 24, 64 } },
        { { 0, 18, 32, 86, 64, 0, 17, 32 }, { 64, 16, 96, 88, 0, 64, 17, 96 },
          { 192, 18, 32, 86, 0, 192, 17, 32 } }
    };
    int depth = (graphic - 246) % 3, i = side + 1;
    if (graphic < 246 || side < -1 || side > 1) return;
    if (*x == doors[depth][i].x && *width == doors[depth][i].width &&
        doors[depth][i].toWidth <= pictureWidth) {
        if (*srcX == doors[depth][i].fromX && doors[depth][i].toWidth > *width) {
            *srcX = 0;
        }
        *x = doors[depth][i].toX;
        *width = doors[depth][i].toWidth;
        if (*srcX + *width > pictureWidth) *width = pictureWidth - *srcX;
    } else {
        *x += doors[depth][i].toX - doors[depth][i].x + (depth == 0 && i == 0);
    }
    *y += doors[depth][i].toY - doors[depth][i].y;
    if (srcY + *height + 2 >= doors[depth][i].height) *height = pictureHeight - srcY;
}

static void build_view(const Block* b, Graphic* set)
{
    size_t i;
    for (i = 0u; i < sizeof(kViewPieces) / sizeof(kViewPieces[0]); ++i) {
        const ViewPiece* piece = &kViewPieces[i];
        Graphic* g = &set[piece->graphic];
        Picture pic;
        int x, y;
        if (!load_at(b, view_site(b, piece->at), &pic)) continue;
        if (graphic_new(set, piece->graphic, piece->width, piece->height, 10u)) {
            for (y = 0; y < piece->height; ++y) {
                for (x = 0; x < piece->width; ++x) {
                    uint8_t colour;
                    int found = view_pixel(&pic, piece->x + x, piece->y + y,
                                           piece->mirror, &colour);
                    if (found) graphic_put(g, x, y, colour);
                }
            }
        }
        picture_free(&pic);
    }
    /* The far side wall on the right is the mirror image of the left one. */
    if (set[104].pixels && graphic_new(set, 103, set[104].width, set[104].height, 10u)) {
        int x, y;
        for (y = 0; y < set[104].height; ++y) {
            for (x = 0; x < set[104].width; ++x) {
                graphic_put(&set[103], set[104].width - 1 - x, y,
                            set[104].pixels[y * set[104].width + x]);
            }
        }
    }
    {
        /* The Japanese program draws the ceiling with one call where the
         * American one uses three: left, left mirrored and middle. */
        int jp = b->edition == THERON_DM1_EDITION_JP;
        uint32_t base = jp ? 0x101c6u : 0x101d4u;
        Picture ceiling[2], floorPic;
        int left = !jp && load_at(b, base, &ceiling[0]);
        int middle = load_at(b, base + 14u, &ceiling[1]);
        int ground = load_at(b, base + 21u, &floorPic);
        /* The original leaves the far distance black.  Its plain floor and
         * ceiling are the ones the PC version shows mirrored. */
        if (graphic_new(set, 79, 224, 39, 0u) && (left || jp) && middle) {
            int x, y;
            for (y = 0; y < 39; ++y) {
                for (x = 0; x < 224; ++x) {
                    uint8_t colour;
                    if ((left && view_pixel(&ceiling[0], x, y, 1, &colour)) ||
                        view_pixel(&ceiling[1], x, y, 0, &colour)) {
                        graphic_put(&set[79], 223 - x, y, colour);
                    }
                }
            }
        }
        if (graphic_new(set, 78, 224, 97, 0u) && ground) {
            int x, y;
            for (y = 0; y < 97; ++y) {
                for (x = 0; x < 224; ++x) {
                    uint8_t colour;
                    if (view_pixel(&floorPic, x, y + 39, 0, &colour)) {
                        graphic_put(&set[78], 223 - x, y, colour);
                    }
                }
            }
        }
        if (left) picture_free(&ceiling[0]);
        if (middle) picture_free(&ceiling[1]);
        if (ground) picture_free(&floorPic);
    }
    /* Teleporter shimmer.  The shapes follow the walls of this dungeon; the
     * pattern is a sparse field of blue and cyan points. */
    {
        static const struct { int mask, wall, width, height, x, y; } fields[] = {
            /* The PC engine draws the fields at (x, y) of the wall picture. */
            { 70, 104, 36, 49, 0, 0 }, { 71, 106, 83, 49, 7, 0 }, { 73, 101, 78, 74, 0, -1 },
            { 74, 96, 60, 111, 0, 0 }, { 75, 94, 33, 136, 0, 0 }
        };
        size_t f;
        unsigned noise = 0x1234u;
        int x, y;
        for (f = 0u; f < sizeof(fields) / sizeof(fields[0]); ++f) {
            const Graphic* wall = &set[fields[f].wall];
            if (!graphic_new(set, fields[f].mask, fields[f].width, fields[f].height, 15u) ||
                !wall->pixels) continue;
            for (y = 0; y < fields[f].height; ++y) {
                for (x = 0; x < fields[f].width; ++x) {
                    int wx = x + fields[f].x, wy = y + fields[f].y;
                    if (wx >= wall->width || wy < 0 || wy >= wall->height ||
                        wall->pixels[wy * wall->width + wx] == 10u) {
                        graphic_put(&set[fields[f].mask], x, y, 0u);
                    }
                }
            }
        }
        (void)graphic_new(set, 72, 8, 52, 15u);
        (void)graphic_new(set, 98, 8, 52, 10u);
        (void)graphic_new(set, 99, 8, 52, 10u);
        (void)graphic_new(set, 49, 22, 10, 10u);
        for (f = 0u; f < 6u; ++f) {
            static const uint8_t sizes[6][2] = {
                { 72, 12 }, { 92, 12 }, { 52, 24 }, { 144, 24 }, { 18, 12 }, { 18, 4 }
            };
            if (!set[58 + f].pixels) (void)graphic_new(set, 58 + (int)f, sizes[f][0], sizes[f][1], 10u);
        }
        if (graphic_new(set, 76, 32, 32, 10u)) {
            for (f = 0u; f < 94u; ++f) {
                noise = noise * 25173u + 13849u;
                graphic_put(&set[76], (int)((noise >> 8) & 31u), (int)((noise >> 3) & 31u),
                            (uint8_t)(f % 3u ? 14u : 4u));
            }
        }
        if (graphic_new(set, 77, 32, 32, 10u)) {
            for (y = 0; y < 32; ++y) {
                int sway = (y >> 2) & 1;
                graphic_put(&set[77], 4 + sway, y, 11u);
                graphic_put(&set[77], 5 + sway, y, 11u);
                graphic_put(&set[77], 14 - sway, y, 11u);
                graphic_put(&set[77], 24 + sway, y, 11u);
                graphic_put(&set[77], 25 + sway, y, 7u);
            }
        }
    }
}

/* Interface pictures.  The original draws the plain frames with code, so they
 * are drawn here as well; the figures come from the disc. */
static void draw_site(const Block* b, Graphic* g, uint32_t us, uint32_t jp, int x, int y)
{
    Picture pic;
    if (!load_at(b, low_site(b, b->edition == THERON_DM1_EDITION_JP ? jp : us), &pic)) return;
    graphic_draw(g, &pic, x, y, kColour);
    picture_free(&pic);
}

static void panel_base(Graphic* set, int index, uint8_t key)
{
    if (!graphic_new(set, index, 144, 73, 12u)) return;
    graphic_fill(&set[index], 0, 20, 16, 53, key);
}

static void build_interface(const Block* b, Graphic* set, const PictureTable* icons,
                            int specialIcons)
{
    static const uint8_t bodySlots[14][2] = {
        { 6, 53 }, { 62, 53 }, { 34, 26 }, { 34, 46 }, { 34, 66 }, { 34, 86 },
        { 6, 90 }, { 79, 73 }, { 62, 90 }, { 79, 90 }, { 6, 33 }, { 6, 73 },
        { 62, 73 }, { 66, 33 }
    };
    static const uint8_t chestSlots[8][2] = {
        { 37, 7 }, { 26, 24 }, { 31, 41 }, { 48, 46 }, { 65, 49 }, { 82, 51 },
        { 99, 52 }, { 116, 53 }
    };
    Picture pic;
    int i, x, y;

    if (graphic_new(set, 7, 67, 29, 12u)) graphic_fill(&set[7], 0, 0, 43, 7, 1u);
    if (graphic_new(set, 8, 67, 29, 12u)) {
        graphic_fill(&set[8], 0, 0, 43, 7, 1u);
        draw_site(b, &set[8], 0xe9d, 0xe98, 35, 0);
    }
    if (graphic_new(set, 9, 87, 25, 0u)) {
        Graphic* g = &set[9];
        graphic_box(g, 0, 0, 87, 25, 4u);
        graphic_fill(g, 0, 12, 87, 1, 4u);
        for (i = 0; i < 6; ++i) graphic_box(g, 1 + 14 * i, 0, 15, 13, 4u);
        graphic_fill(g, 71, 12, 1, 13, 4u);
        draw_site(b, g, 0x959, 0x953, 71, 12);
    }
    if (graphic_new(set, 10, 87, 45, 0u)) {
        graphic_fill(&set[10], 0, 0, 56, 8, 4u);
        for (i = 8; i < 45; i += 12) graphic_fill(&set[10], 0, i, 87, 1, 4u);
        graphic_fill(&set[10], 0, 8, 1, 37, 4u);
        graphic_fill(&set[10], 86, 8, 1, 37, 4u);
        for (i = 0; set[695].raw && i < 4; ++i) {
            for (y = 0; y < 6; ++y) {
                const uint8_t row = set[695].raw[128 * y + (uint8_t)"PASS"[i]];
                for (x = 0; x < 5; ++x) {
                    if (row >> (4 - x) & 1) graphic_put(&set[10], 61 + 6 * i + x, 2 + y, 4u);
                }
            }
        }
    }
    (void)graphic_new(set, 11, 14, 39, 4u);
    if (graphic_new(set, 13, 87, 45, 0u)) {
        Graphic* g = &set[13];
        draw_site(b, g, 0x16a, 0x16a, 7, 3);
        graphic_box(g, 0, 0, 87, 45, 4u);
        graphic_fill(g, 0, 22, 87, 1, 4u);
        graphic_fill(g, 29, 0, 1, 45, 4u);
        graphic_fill(g, 57, 0, 1, 45, 4u);
    }
    if (graphic_new(set, 14, 88, 45, 10u)) draw_site(b, &set[14], 0xd0b, 0xd05, 4, 0);
    /* The strip over a hero's name starts one point to the right. */
    if (graphic_new(set, 15, 45, 7, 8u)) draw_site(b, &set[15], 0x217b, 0x217b, 1, 0);
    if (graphic_new(set, 16, 32, 29, 10u)) draw_site(b, &set[16], 0x2170, 0x2170, 0, 0);
    if (graphic_new(set, 17, 224, 136, 12u)) {
        Graphic* g = &set[17];
        draw_site(b, g, 0xa3a, 0xa34, 8, 8);
        draw_site(b, g, 0xa46, 0xa40, 152, 0);
        for (i = 0; i < 14; ++i) {
            graphic_box(g, bodySlots[i][0] - 1, bodySlots[i][1] - 1, 18, 18, 1u);
        }
        for (i = 0; i < 16; ++i) {
            graphic_box(g, 82 + 17 * (i & 7), i < 8 ? 15 : 32, 18, 18, 1u);
        }
        /* The eye and the mouth are icons 202 and 204. */
        if (load_from_table(b, icons, specialIcons + 1, 1, &pic)) {
            graphic_draw(g, &pic, 12, 13, kIconColour);
            picture_free(&pic);
        }
        if (load_from_table(b, icons, specialIcons + 4, 1, &pic)) {
            graphic_draw(g, &pic, 56, 13, kIconColour);
            picture_free(&pic);
        }
    }
    if (graphic_new(set, 18, 16, 9, 8u)) draw_site(b, &set[18], 0xde7, 0xde8, 0, -1);
    if (graphic_new(set, 19, 16, 9, 8u)) draw_site(b, &set[19], 0xdef, 0xdf0, 5, -1);
    panel_base(set, 20, 8u);
    graphic_box(&set[20], 24, 0, 115, 72, 1u);
    panel_base(set, 23, 8u);
    if (set[23].pixels) draw_site(b, &set[23], 0xacd, 0xac7, 16, 0);
    panel_base(set, 25, 8u);
    if (set[25].pixels) {
        for (i = 0; i < 8; ++i) {
            graphic_box(&set[25], chestSlots[i][0] - 1, chestSlots[i][1] - 1, 18, 18, 1u);
        }
        draw_site(b, &set[25], 0xae7, 0xae1, 48, 0);
    }
    panel_base(set, 27, 4u);
    panel_base(set, 40, 6u);
    if (set[40].pixels) draw_site(b, &set[40], 0xabd, 0xab7, 16, 0);
    if (graphic_new(set, 28, 76, 14, 0u) &&
        load_at(b, low_site(b, b->edition == THERON_DM1_EDITION_JP ? 0x90bu : 0x911u), &pic)) {
        /* One figure seen from above, turned for the four directions.  It
         * faces right on the disc; colour 12 takes the champion's colour. */
        for (i = 0; i < 4; ++i) {
            graphic_fill(&set[28], 19 * i + 1, 0, 16, 14, 12u);
            for (y = 0; y < 14; ++y) {
                for (x = 0; x < 16; ++x) {
                    int sx = x, sy = y + 1;
                    int turn;
                    for (turn = 0; turn < ((i + 3) & 3); ++turn) {
                        int swap = sx;
                        sx = sy;
                        sy = 15 - swap;
                    }
                    if (sx < 0 || sy < 0 || sx >= pic.width || sy >= pic.height ||
                        !pic.opaque[sy * pic.width + sx]) continue;
                    graphic_put(&set[28], 19 * i + 1 + x, y,
                                kColour[pic.pixels[sy * pic.width + sx] & 15u]);
                }
            }
        }
        picture_free(&pic);
    }
    if (graphic_new(set, 29, 26, 26, 12u)) draw_site(b, &set[29], 0xadd, 0xad7, -2, 0);
    {
        /* The Japanese words are taller. */
        const int tall = b->edition == THERON_DM1_EDITION_JP;
        if (graphic_new(set, 30, tall ? 48 : 34, tall ? 16 : 9, 12u))
            draw_site(b, &set[30], 0xb36, 0xb30, 0, 0);
        if (graphic_new(set, 31, tall ? 48 : 46, tall ? 16 : 9, 12u))
            draw_site(b, &set[31], 0xb3f, 0xb39, 0, 0);
    }
    if (graphic_new(set, 32, 96, 15, 12u)) draw_site(b, &set[32], 0xb54, 0xb4e, 0, 0);
    for (i = 0; i < 4; ++i) {
        static const uint8_t frame[4] = { 1, 8, 4, 15 };
        if (graphic_new(set, 33 + i, 18, 18, 12u)) {
            graphic_box(&set[33 + i], 0, 0, 18, 18, frame[i]);
        }
    }
    /* No frames for the shields: three lamps in the status box show them. */
    for (i = 0; i < 3; ++i) (void)graphic_new(set, 37 + i, 67, 29, 10u);
    /* Champion portraits: 24 cells of 32 by 29, eight to a row. */
    if (graphic_new(set, 26, 256, 87, 1u)) {
        unsigned bank = block_byte(b, b->at.portraitBank);
        uint32_t index = operand16(b, b->at.portraitIndex);
        PictureTable portraits = picture_table(b, bank, b->at.portraitLow,
                                               b->at.portraitHigh, b->at.portraitPage);
        for (i = 0; i < 24; ++i) {
            int local = bank_byte(b, bank, index + (uint32_t)i);
            if (local >= table_length(&portraits) ||
                !load_from_table(b, &portraits, local, 1, &pic)) continue;
            graphic_draw(&set[26], &pic, 32 * (i & 7), 29 * (i >> 3), kColour);
            picture_free(&pic);
        }
    }
}

/* Position of the first object name; the name offsets precede it as a table
 * of low bytes and a table of high bytes. */
static int find_names(const Block* b, uint32_t* tableOffset, int* count)
{
    static const uint8_t usFirst[] = { 'C', 'O', 'M', 'P', 'A', 'S', 'S', 0 };
    static const uint8_t jpFirst[] = { 0x83,0x52,0x83,0x93,0x83,0x70,0x83,0x58,0 };
    const uint8_t* first = b->edition == THERON_DM1_EDITION_JP ? jpFirst : usFirst;
    size_t firstSize = b->edition == THERON_DM1_EDITION_JP ? sizeof(jpFirst) : sizeof(usFirst);
    uint32_t at;
    for (at = 0x16000u; at + firstSize < 0x20000u; ++at) {
        int n;
        if (memcmp(b->bytes + at, first, firstSize) != 0) continue;
        for (n = 60; n < 120; ++n) {
            const uint8_t* low = b->bytes + at - 2 * n;
            const uint8_t* high = b->bytes + at - n;
            if (low[0] == (at & 0xffu) && low[1] == low[0] && low[2] == low[0] &&
                low[3] == low[0] && (high[0] & 0x1fu) == ((at >> 8) & 0x1fu)) {
                *tableOffset = at - 2u * (uint32_t)n;
                *count = n;
                return 1;
            }
        }
    }
    return 0;
}

static void local_name(const Block* b, uint32_t table, int count, int index,
                       char out[64])
{
    uint32_t names = table + 2u * (uint32_t)count;
    uint32_t at = (names & ~(uint32_t)0x1fffu) |
                  block_byte(b, table + (uint32_t)index) |
                  ((uint32_t)(block_byte(b, table + (uint32_t)(count + index)) & 0x1fu) << 8);
    int i;
    if (at < names) at += (uint32_t)kPage;
    for (i = 0; i < 63; ++i) {
        out[i] = (char)block_byte(b, at + (uint32_t)i);
        if (!out[i]) break;
    }
    out[i] = '\0';
}

static int build_objects(const Block* b, Graphic* set, PictureTable* icons, int* specials)
{
    uint8_t localOf[224];
    int uses[128] = { 0 };
    uint8_t objectLocal[180];
    char name[64];
    uint32_t nameTable = 0u;
    int nameCount = 0;
    unsigned infoBank = block_byte(b, b->at.objectInfoBank);
    uint32_t infoIndex = operand16(b, b->at.objectInfoIndex);
    uint32_t info = (uint32_t)block_byte(b, b->at.objectInfoLow) |
                    ((uint32_t)block_byte(b, b->at.objectInfoHigh) << 8);
    int i, j, filler = 0;
    size_t used = 0u;
    uint8_t* names;
    if (!find_names(b, &nameTable, &nameCount)) return 0;
    *icons = picture_table(b, block_byte(b, b->at.iconBank), b->at.iconLow,
                           b->at.iconHigh, b->at.iconPage);
    *specials = nameCount;
    memset(localOf, 0xff, sizeof(localOf));
    for (i = 0; i < 180; ++i) {
        unsigned record = bank_byte(b, infoBank, infoIndex + (uint32_t)i);
        objectLocal[i] = bank_byte(b, infoBank, info + 5u * record);
        if (objectLocal[i] < nameCount && ++uses[objectLocal[i]] > uses[filler]) {
            filler = objectLocal[i];
        }
    }
    /* Objects that a dungeon does not contain share one local icon.  Real
     * entries win over that filler. */
    for (j = 0; j < 2; ++j) {
        for (i = 0; i < 180; ++i) {
            int local = objectLocal[i];
            int step;
            if (local >= nameCount || (local == filler) != (j == 1)) continue;
            for (step = 0; local + step < nameCount && kObjectIcons[i] + step < 199; ++step) {
                /* Compass, torch and similar objects own several icons. */
                if (step && uses[local + step]) break;
                if (step > 3) break;
                if (localOf[kObjectIcons[i] + step] == 0xffu) {
                    localOf[kObjectIcons[i] + step] = (uint8_t)(local + step);
                }
            }
        }
    }
    if (filler < nameCount) {
        /* The scroll keeps its own icon pair even when it is the filler. */
        localOf[30] = (uint8_t)filler;
        if (filler + 1 < nameCount) localOf[31] = (uint8_t)(filler + 1);
    }
    for (i = 201; i < 224; ++i) {
        if (nameCount + i - 201 < table_length(icons)) {
            localOf[i] = (uint8_t)(nameCount + i - 201);
        }
    }
    /* An empty action hand shows the hand of the right-hand slot. */
    localOf[201] = localOf[214];
    for (i = 0; i < 7; ++i) (void)graphic_new(set, 42 + i, 256, 32, 12u);
    names = (uint8_t*)calloc(199u, sizeof(name));
    if (!names) return 0;
    for (i = 0; i < 224; ++i) {
        name[0] = '\0';
        if (localOf[i] != 0xffu) {
            Picture pic;
            if (load_from_table(b, icons, localOf[i], 1, &pic)) {
                graphic_draw(&set[42 + (i >> 5)], &pic, (i & 15) * 16,
                             ((i >> 4) & 1) * 16, kIconColour);
                picture_free(&pic);
            }
            if (i < 199 && localOf[i] < nameCount) {
                local_name(b, nameTable, nameCount, localOf[i], name);
            }
        }
        if (i < 199) {
            size_t length = strlen(name);
            if (length == 0u) name[length++] = ' ';
            memcpy(names + used, name, length);
            if (b->edition == THERON_DM1_EDITION_JP) {
                /* Shift-JIS uses bit 7 in character bytes. Preserve the
                 * original bytes and NUL separators used by the JP program. */
                names[used + length] = 0;
                used += length + 1u;
            } else {
                /* PC 3.4 marks the last letter of a name with bit 7. */
                names[used + length - 1u] |= 0x80u;
                used += length;
            }
        }
    }
    set[694].raw = names;
    set[694].rawSize = used;
    return 1;
}

static int build_font(const Block* b, Graphic* set)
{
    static const uint8_t letterA[6] = { 0x70, 0x88, 0xf8, 0x88, 0x88, 0x00 };
    static const uint8_t inscriptionA[8] = {
        0xf1, 0xe1, 0xc1, 0x81, 0x01, 0x01, 0x01, 0x79
    };
    uint32_t at;
    int c, row;
    uint8_t* font;
    for (at = 0x18000u + 65u * 6u; at < 0x1a000u; ++at) {
        if (memcmp(b->bytes + at, letterA, sizeof(letterA)) == 0) break;
    }
    if (at >= 0x1a000u) return 0;
    at -= 65u * 6u;
    font = (uint8_t*)malloc(768u);
    if (!font) return 0;
    for (row = 0; row < 6; ++row) {
        for (c = 0; c < 128; ++c) {
            font[128 * row + c] =
                (uint8_t)(block_byte(b, at + (uint32_t)(6 * c + row)) >> 3);
        }
    }
    set[695].raw = font;
    set[695].rawSize = 768u;
    if (!graphic_new(set, 258, 288, 8, 10u)) return 0;
    /* The carved letters are one strip of 28 tiles; its shape mask starts
     * with the letter A.  The Japanese disc has no such strip. */
    for (at = 0x20000u; at + 8u < (uint32_t)kBlockSize; ++at) {
        if (memcmp(b->bytes + at, inscriptionA, sizeof(inscriptionA)) == 0) {
            Picture pic;
            uint32_t start = at - 7u;
            if (load_tiles(b, start / (uint32_t)kPage,
                           0x6000u + (start & 0x1fffu), block_byte(b, start), &pic)) {
                graphic_draw(&set[258], &pic, 0, 0, kColour);
                picture_free(&pic);
                /* The strip has a full stop after Z, but the original leaves
                 * its place empty ("THROW IT", "FIRE WHIRL"). */
                for (row = 0; row < 8; ++row)
                    memset(set[258].pixels + row * 288 + 26 * 8, 10, 8);
            }
            break;
        }
    }
    return 1;
}

static void put_zone(uint8_t* layout, int zone, int type, int parent, int x, int y)
{
    uint8_t* p = layout + 8 + 8 * (zone - 1);
    put16(p, (unsigned)type);
    put16(p + 2, (unsigned)parent);
    put16(p + 4, (unsigned)x);
    put16(p + 6, (unsigned)y);
}

/* Entry 696 lists screen zones as (type, parent zone, x, y).  Only the zones
 * that the engine looks up in the file are filled in: the wall ornaments and
 * the damage numbers over the champion boxes. */
static int build_layout(Graphic* set)
{
    /* How a wall ornament hangs on its position: by its centre (0), by its
     * top (5) or by its bottom edge (7). */
    static const uint8_t anchor[9] = { 0, 0, 7, 0, 0, 0, 7, 5, 0 };
    enum { kZones = 1144, kLayoutSize = 8 + 8 * kZones };
    uint8_t* layout = (uint8_t*)calloc(1u, kLayoutSize);
    int i;
    if (!layout) return 0;
    put16(layout, 0xfc0du);
    put16(layout + 2, 1u);
    put16(layout + 4, 1u);
    put16(layout + 6, kZones);
    put_zone(layout, 3, 9, 0, 224, 136);
    put_zone(layout, 4, 1, 3, 0, 0);
    put_zone(layout, 150, 9, 0, 67, 29);
    for (i = 0; i < 4; ++i) {
        put_zone(layout, 151 + i, 1, 150, 69 * i, 0);
        put_zone(layout, 155 + i, 9, 151 + i, 43, 7);
        put_zone(layout, 159 + i, 1, 155 + i, 0, 0);
        put_zone(layout, 167 + i, 10, 159 + i, 0, 0);
        put_zone(layout, 171 + i, 9, 151 + i, 32, 29);
        put_zone(layout, 175 + i, 1, 171 + i, 7, 0);
        put_zone(layout, 179 + i, 10, 175 + i, 0, 0);
    }
    for (i = 0; i < 9 * 15; ++i) {
        put_zone(layout, 1004 + i, anchor[i / 15], 4,
                 kWallOrnamentZones[i][0], kWallOrnamentZones[i][1]);
    }
    set[696].raw = layout;
    set[696].rawSize = kLayoutSize;
    return 1;
}

/* The champion mirror keeps Dungeon Master's canvas, which the engine's hall
 * needs; everything else on walls is as large as the original has it. */
enum { kMirrorGraphic = 345 };

/* The whole picture, as large as the original has it. */
static void place_whole(const Block* b, Graphic* set, const PictureTable* table,
                        int index, int tiles, int graphic)
{
    Picture pic;
    if (graphic <= 0 || graphic >= THERON_DM1_GRAPHIC_COUNT) return;
    if (!load_from_table(b, table, index, tiles, &pic)) return;
    if (graphic_new(set, graphic, pic.width, pic.height, 10u)) {
        graphic_draw(&set[graphic], &pic, 0, 0, kColour);
    }
    picture_free(&pic);
}

static void build_things(const Block* b, Graphic* set)
{
    PictureTable t;
    int i, d = b->dungeon;
    int common, graphic;
    int walls = (int)(sizeof(kWallOrnamentGraphics[0]) / sizeof(kWallOrnamentGraphics[0][0]));
    t.bank = 0x0cu;
    t.low = operand16(b, b->at.doorLow);
    t.high = operand16(b, b->at.doorHigh);
    t.page = operand16(b, b->at.doorPage);
    for (i = 0; i < table_length(&t) && i < 9; ++i) {
        place_whole(b, set, &t, i, 1, 246 + 3 * kDoorSets[d][i / 3] + i % 3);
    }
    t = picture_table(b, block_byte(b, b->at.buttonBank), b->at.buttonLow,
                      b->at.buttonHigh, b->at.buttonPage);
    place_from_table(b, set, &t, 2, 1, 453);
    t = picture_table(b, block_byte(b, b->at.floorBank), b->at.floorLow,
                      b->at.floorHigh, b->at.floorPage);
    for (i = 0; i < table_length(&t) && i < 12; ++i) {
        place_from_table(b, set, &t, i, 1, i < 6 ? 391 + i : 415 + i - 6);
    }
    t = picture_table(b, block_byte(b, b->at.wallBank), b->at.wallLow,
                      b->at.wallHigh, b->at.wallPage);
    for (i = 0; i < walls && 2 * i + 7 < table_length(&t); ++i) {
        graphic = kWallOrnamentGraphics[d][i];
        if (!graphic) break;
        if (graphic == kMirrorGraphic) {
            place_from_table(b, set, &t, 2 * i + 6, 0, graphic);
            place_from_table(b, set, &t, 2 * i + 7, 0, graphic + 1);
        } else {
            place_whole(b, set, &t, 2 * i + 6, 0, graphic);
            place_whole(b, set, &t, 2 * i + 7, 0, graphic + 1);
        }
    }
    t = picture_table(b, block_byte(b, b->at.creatureBank), b->at.creatureLow,
                      b->at.creatureHigh, b->at.creaturePage);
    for (i = 0; i < (int)(sizeof(kCreatureGraphics[0]) / sizeof(kCreatureGraphics[0][0])) &&
                3 * i < table_length(&t); ++i) {
        place_from_table(b, set, &t, 3 * i, 1, kCreatureGraphics[d][i]);
    }
    t = picture_table(b, block_byte(b, b->at.objectBank), b->at.objectLow,
                      b->at.objectHigh, b->at.objectPage);
    for (i = 0; i < (int)(sizeof(kObjectGraphics[0]) / sizeof(kObjectGraphics[0][0])) &&
                i < table_length(&t); ++i) {
        place_whole(b, set, &t, i, 0, kObjectGraphics[d][i]);
    }
    /* A dungeon stores only the object pictures it uses.  The object records
     * of every other type are blank and name one common picture, the one of
     * the first record.  Without it a few objects that do lie in a dungeon
     * would be invisible, and so impossible to pick up. */
    common = 0;
    for (i = 0; i < 50 && kObjectGraphics[d][i] != 0; ++i) {
        if (kObjectGraphics[d][i] == 500) common = i;
    }
    for (graphic = 498; graphic <= 583; ++graphic) {
        for (i = 0; i < 50 && kObjectGraphics[d][i] != graphic; ++i) {}
        if (i == 50) {
            place_whole(b, set, &t, common, 0, graphic);
        }
    }
    t = picture_table(b, block_byte(b, b->at.projectileBank), b->at.projectileLow,
                      b->at.projectileHigh, b->at.projectilePage);
    for (i = 0; i < 40; ++i) {
        /* A few have no counterpart whose canvas could be used. */
        if (placement_of(kProjectileGraphics[i])) {
            place_from_table(b, set, &t, i, 0, kProjectileGraphics[i]);
        } else {
            place_whole(b, set, &t, i, 0, kProjectileGraphics[i]);
        }
    }
    t = picture_table(b, block_byte(b, b->at.explosionBank), b->at.explosionLow,
                      b->at.explosionHigh, b->at.explosionPage);
    for (i = 0; i < 3; ++i) place_from_table(b, set, &t, i, 0, 486 + i);
    t = picture_table(b, block_byte(b, b->at.nearBank), b->at.nearLow,
                      b->at.nearHigh, b->at.nearPage);
    for (i = 0; i < 9; ++i) place_from_table(b, set, &t, i, 2, 489 + i);
}

/* ---- PC 3.4 container ----------------------------------------------------- */

typedef struct {
    uint8_t* bytes;
    size_t nibbles;
    size_t capacity;
} NibbleWriter;

static void put_nibble(NibbleWriter* w, unsigned value)
{
    if (w->nibbles / 2u >= w->capacity) return;
    if (w->nibbles & 1u) w->bytes[w->nibbles / 2u] |= (uint8_t)(value & 15u);
    else w->bytes[w->nibbles / 2u] = (uint8_t)((value & 15u) << 4);
    ++w->nibbles;
}

/* Plain run coding in the IMG3 command set (ReDMCSB IMAGE3.C F0688): colours
 * 0-5 come from the local palette, command 7 names any colour. */
static size_t encode_image(const Graphic* g, uint8_t* out, size_t capacity)
{
    size_t count = (size_t)g->width * (size_t)g->height;
    size_t histogram[16] = { 0u };
    uint8_t palette[6];
    size_t i, at;
    int k;
    NibbleWriter w;
    for (i = 0u; i < count; ++i) ++histogram[g->pixels[i] & 15u];
    for (k = 0; k < 6; ++k) {
        int c, best = 0;
        for (c = 1; c < 16; ++c) if (histogram[c] > histogram[best]) best = c;
        palette[k] = (uint8_t)best;
        histogram[best] = 0u;
    }
    put16(out, (unsigned)g->width);
    put16(out + 2, (unsigned)g->height);
    w.bytes = out + 4;
    w.nibbles = 0u;
    w.capacity = capacity - 4u;
    for (k = 0; k < 6; ++k) put_nibble(&w, palette[k]);
    for (at = 0u; at < count;) {
        uint8_t colour = g->pixels[at] & 15u;
        size_t run = 1u;
        unsigned command = 7u;
        while (at + run < count && run < 65535u &&
               (g->pixels[at + run] & 15u) == colour) ++run;
        for (k = 0; k < 6; ++k) if (palette[k] == colour) { command = (unsigned)k; break; }
        put_nibble(&w, command | (run > 1u ? 8u : 0u));
        if (command == 7u) put_nibble(&w, colour);
        if (run > 1u) {
            if (run - 2u < 15u) {
                put_nibble(&w, (unsigned)(run - 2u));
            } else if (run - 17u < 255u) {
                put_nibble(&w, 15u);
                put_nibble(&w, (unsigned)((run - 17u) >> 4));
                put_nibble(&w, (unsigned)(run - 17u));
            } else {
                put_nibble(&w, 15u);
                put_nibble(&w, 15u);
                put_nibble(&w, 15u);
                put_nibble(&w, (unsigned)(run >> 12));
                put_nibble(&w, (unsigned)(run >> 8));
                put_nibble(&w, (unsigned)(run >> 4));
                put_nibble(&w, (unsigned)run);
            }
        }
        at += run;
    }
    return 4u + (w.nibbles + 1u) / 2u;
}

/* Sounds.  The program's table has seven bytes per sound: ADPCM RAM address,
 * length in bytes, the divider D of the playback rate 32000 / (16 - D) Hz,
 * priority and distance.  The priorities are those of ReDMCSB DATA.C
 * G0060_as_Graphic562_Sounds, which tells which recording each row is.  The
 * 64 KB that the console loads into its ADPCM RAM lie in the 32 sectors before
 * the first dungeon. */
#define SOUND_COUNT THERON_DM1_SOUNDS
#define SOUND_RAM_SIZE 0x10000u
#define SOUND_RATE 6000u
static const uint16_t s_sound_graphic[SOUND_COUNT] = {
    671, 672, 673, 688, 674, 675, 677, 689, 678, 679, 680, 681,
    682, 683, 690, 691, 684, 685, 687, 692, 0,   693, 701, 702,
    703, 704, 705, 706, 707, 708, 709, 710, 711, 712};
static const uint8_t s_sound_priority[8] = {11, 15, 72, 60, 10, 99, 110, 55};

/* OKI/MSM5205 4-bit ADPCM, high nibble first, to unsigned 8-bit samples at
 * the rate of the PC sound items.  The item holds a big-endian count first. */
static uint8_t* decode_sound(const uint8_t* ram, unsigned at, unsigned length,
                             unsigned rate, size_t* outSize)
{
    static const int8_t move[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    static const uint16_t step[49] = {
        16,  17,  19,  21,  23,  25,  28,  31,  34,  37,  41,  45,  50,
        55,  60,  66,  73,  80,  88,  97,  107, 118, 130, 143, 157, 173,
        190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598,
        658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552};
    unsigned count = 2u * length, i, out = 0u, phase = 0u;
    size_t samples = (size_t)count * SOUND_RATE / rate;
    uint8_t* item;
    int value = 0, index = 0, previous = 0;
    if (!samples || samples > 0xfff0u) return NULL;
    item = (uint8_t*)malloc(samples + 2u);
    if (!item) return NULL;
    item[0] = (uint8_t)(samples >> 8);
    item[1] = (uint8_t)samples;
    for (i = 0; i < count && out < samples; ++i) {
        unsigned byte = ram[(at + i / 2u) & (SOUND_RAM_SIZE - 1u)];
        unsigned nibble = i & 1u ? byte & 15u : byte >> 4;
        int s = step[index];
        int delta = s >> 3;
        if (nibble & 1u) delta += s >> 2;
        if (nibble & 2u) delta += s >> 1;
        if (nibble & 4u) delta += s;
        value += nibble & 8u ? -delta : delta;
        if (value > 2047) value = 2047;
        if (value < -2048) value = -2048;
        index += move[nibble & 7u];
        if (index < 0) index = 0;
        if (index > 48) index = 48;
        /* Straight line between neighbours; `phase` counts source time. */
        while (phase < SOUND_RATE && out < samples) {
            int v = previous + (value - previous) * (int)phase / (int)SOUND_RATE;
            item[2u + out++] = (uint8_t)((v + 2048) >> 4);
            phase += rate;
        }
        phase -= SOUND_RATE;
        previous = value;
    }
    while (out < samples) item[2u + out++] = 128u;
    *outSize = samples + 2u;
    return item;
}

static const uint8_t* sound_table(const Block* b)
{
    size_t table, i;
    for (table = 0; table + 7u * SOUND_COUNT <= (size_t)kBlockSize; ++table) {
        for (i = 0; i < sizeof(s_sound_priority) &&
                    b->bytes[table + 7u * i + 5u] == s_sound_priority[i]; ++i) {}
        if (i == sizeof(s_sound_priority)) return b->bytes + table;
    }
    return NULL;
}

int theron_dm1_sound_reach(const TheronDm1Screen* screen, int graphic, int weak)
{
    int i;
    if (!screen) return 0;
    if (weak) return screen->soundReach[20];
    for (i = 0; i < SOUND_COUNT; ++i)
        if (graphic > 0 && s_sound_graphic[i] == graphic) return screen->soundReach[i];
    return 0;
}

static void build_sounds(const TheronDm1Disc* disc, const Block* b, Graphic* set)
{
    const size_t at = disc->edition == THERON_DM1_EDITION_JP ? 0x1000u : 0x1800u;
    const uint8_t* table = sound_table(b);
    size_t i;
    if (!table || disc->userDataSize < at + SOUND_RAM_SIZE) return;
    for (i = 0; i < SOUND_COUNT; ++i) {
        const uint8_t* row = table + 7u * i;
        Graphic* g = &set[s_sound_graphic[i]];
        if (!s_sound_graphic[i] || row[4] > 15u) continue;
        free(g->raw);
        g->raw = decode_sound(disc->userData + at, le16(row), le16(row + 2),
                              32000u / (16u - row[4]), &g->rawSize);
        if (!g->raw) g->rawSize = 0u;
    }
}

/* The first column and row with a visible pixel; 0 for an empty picture. */
static int picture_corner(const Picture* pic, int* left, int* top)
{
    int x, y;
    *left = pic->width;
    *top = pic->height;
    for (y = 0; y < pic->height; ++y) {
        for (x = 0; x < pic->width; ++x) {
            if (!pic->opaque[y * pic->width + x]) continue;
            if (x < *left) *left = x;
            if (y < *top) *top = y;
        }
    }
    return *left < pic->width;
}

static void screen_origin(const Block* b, const PictureTable* t, int index, int tiles,
                          int graphic,
                          TheronDm1Screen* screen, int slot)
{
    const TheronDm1Placement* spot = placement_of(graphic);
    Picture pic;
    int left, top;
    if (!spot || index >= table_length(t) || !load_from_table(b, t, index, tiles, &pic)) return;
    if (picture_corner(&pic, &left, &top)) {
        screen->origins[slot].known = 1;
        screen->origins[slot].x = (int16_t)(pic.x + left - spot->opaqueX);
        screen->origins[slot].y = (int16_t)(pic.y + top - spot->opaqueY);
    }
    picture_free(&pic);
}

static void screen_origins(const Block* b, TheronDm1Screen* screen)
{
    PictureTable t = picture_table(b, block_byte(b, b->at.floorBank), b->at.floorLow,
                                   b->at.floorHigh, b->at.floorPage);
    int i;
    for (i = 0; i < 12; ++i) {
        screen_origin(b, &t, i, 1, i < 6 ? 391 + i : 415 + i - 6, screen, i);
    }
    t = picture_table(b, block_byte(b, b->at.buttonBank), b->at.buttonLow,
                      b->at.buttonHigh, b->at.buttonPage);
    screen_origin(b, &t, 2, 1, 453, screen, 12);
    for (i = 0; i < 2; ++i) {
        Picture pic;
        int at;
        if (!load_from_table(b, &t, i, 1, &pic)) continue;
        memset(screen->farButtons[i].pixels, 0xff, sizeof(screen->farButtons[i].pixels));
        if (pic.width <= 16 && pic.height <= 8) {
            screen->farButtons[i].known = 1;
            screen->farButtons[i].x = (int16_t)pic.x;
            screen->farButtons[i].y = (int16_t)pic.y;
            for (at = 0; at < pic.width * pic.height; ++at) {
                if (pic.opaque[at]) {
                    screen->farButtons[i].pixels[at / pic.width * 16 + at % pic.width] =
                        kColour[pic.pixels[at] & 15u];
                }
            }
        }
        picture_free(&pic);
    }
}

static uint32_t find_code(const Block* b, uint32_t from, uint32_t to, const char* code,
                          size_t length)
{
    for (; from + length <= to; ++from) {
        if (!memcmp(b->bytes + from, code, length)) return from;
    }
    return 0u;
}

static void screen_fittings(const Block* b, TheronDm1Screen* screen)
{
    PictureTable t = picture_table(b, block_byte(b, b->at.wallBank), b->at.wallLow,
                                   b->at.wallHigh, b->at.wallPage);
    /* CLC, ADC offset, TAX, LDA moveX,x, STA, LDA moveY,x. */
    uint32_t site = find_code(b, 0x10c00u, 0x11000u, "\x8a\x18\x6d\xac\x27\xaa\xbd", 7u);
    uint32_t moveX, moveY;
    int pair, view, map, i;
    if (!site || b->bytes[site + 12u] != 0xbdu) return;
    moveX = operand16(b, site + 7u);
    moveY = operand16(b, site + 13u);
    for (pair = 0; pair < (int)(sizeof(kWallOrnamentGraphics[0]) /
                                sizeof(kWallOrnamentGraphics[0][0])); ++pair) {
        int graphic = kWallOrnamentGraphics[b->dungeon][pair], offset = -1;
        int slot = graphic - THERON_DM1_FIRST_WALL;
        if (!graphic) break;
        if (slot < 0 || slot + 1 >= 112) continue;
        /* Each level lists its fittings as an offset into the two tables and
         * a picture number. */
        for (map = 0; map < 8 && offset < 0; ++map) {
            uint32_t list = operand16(b, b->at.wallLists) + 2u * (uint32_t)map;
            list = bank_byte(b, 0x0cu, list) | ((uint32_t)bank_byte(b, 0x0cu, list + 1u) << 8);
            for (i = 0; i < 14; ++i) {
                int at = bank_byte(b, 0x0cu, list + 2u * (uint32_t)i);
                if ((bank_byte(b, 0x0cu, list + 2u * (uint32_t)i + 1u) & 0x3f) != pair + 1) continue;
                if (at % 13 == 0 && at < 14 * 13) offset = at;
                break;
            }
        }
        if (offset < 0) continue;
        for (i = 0; i < 2; ++i) {
            Picture pic;
            if (!load_from_table(b, &t, 2 * pair + 6 + i, 0, &pic)) continue;
            screen->fittings[slot + i].known = 1;
            screen->fittings[slot + i].x = (uint8_t)pic.x;
            screen->fittings[slot + i].y = (uint8_t)pic.y;
            screen->fittings[slot + i].width = (uint8_t)pic.span;
            screen->fittings[slot + i].height = (uint8_t)pic.height;
            if (graphic == kMirrorGraphic) {
                int left, top;
                const TheronDm1Placement* spot = placement_of(graphic + i);
                if (spot && picture_corner(&pic, &left, &top)) {
                    screen->fittings[slot + i].canvasX = (int8_t)(spot->opaqueX - left);
                    screen->fittings[slot + i].canvasY = (int8_t)(spot->opaqueY - top);
                }
            }
            for (view = 0; view < 13; ++view) {
                screen->fittings[slot + i].moveX[view] = (int8_t)bank_byte(b, 0x0cu,
                    moveX + (uint32_t)(offset + view));
                screen->fittings[slot + i].moveY[view] = (int8_t)bank_byte(b, 0x0cu,
                    moveY + (uint32_t)(offset + view));
            }
            picture_free(&pic);
        }
    }
}

static void screen_objects(const Block* b, TheronDm1Screen* screen)
{
    PictureTable t = picture_table(b, block_byte(b, b->at.objectBank), b->at.objectLow,
                                   b->at.objectHigh, b->at.objectPage);
    /* The routine that places an object: LDA #bank, 14 bytes on LDX place,y
     * and then LDA bottom,y. */
    uint32_t site = find_code(b, 0x10800u, 0x10e00u, "\x18\x65\x52\x65\x53\xa8\xbe", 7u);
    /* The routine that finds the picture record of an object, which is three
     * bytes, the picture number first and the height last: LDA #low, LDA
     * #high and LDA #bank. */
    uint32_t lookSite = find_code(b, 0x1400u, 0x1600u,
        "\x0a\x26\x15\x18\x65\x14\x85\x14\x62\x65\x15\x85\x15\x18\xa9", 15u);
    int i, d = b->dungeon;
    unsigned placeBank, lookBank;
    uint32_t look;
    if (!site || !lookSite) return;
    site += 6u;
    lookSite += 14u;
    placeBank = b->bytes[site - 14u];
    lookBank = b->bytes[lookSite + 13u];
    look = (uint32_t)b->bytes[lookSite + 1u] | ((uint32_t)b->bytes[lookSite + 7u] << 8);
    if (b->bytes[site - 15u] != 0xa9u || b->bytes[site + 7u] != 0xb9u ||
        b->bytes[lookSite + 6u] != 0xa9u || b->bytes[lookSite + 12u] != 0xa9u ||
        placeBank >= 0x18u || lookBank >= 0x18u) return;
    for (i = 0; i < 150; ++i) {
        if (i < 50) {
            screen->objectX[i] = (int8_t)bank_byte(b, placeBank,
                operand16(b, site + 1u) + (uint32_t)i);
        }
        screen->objectBottom[i] = bank_byte(b, placeBank, operand16(b, site + 8u) + (uint32_t)i);
    }
    for (i = 0; i < 50 && kObjectGraphics[d][i] != 0 && i < table_length(&t); ++i) {
        int slot = kObjectGraphics[d][i] - THERON_DM1_FIRST_OBJECT, object;
        Picture pic;
        if (slot < 0 || slot >= (int)(sizeof(screen->objects) / sizeof(screen->objects[0])) ||
            !load_from_table(b, &t, i, 0, &pic)) continue;
        screen->objects[slot].x = (uint8_t)pic.x;
        screen->objects[slot].width = (uint8_t)pic.span;
        screen->objects[slot].height = (uint8_t)pic.height;
        picture_free(&pic);
        for (object = 0; object < 64; ++object) {
            if (bank_byte(b, lookBank, look + 3u * (uint32_t)object) != i) continue;
            screen->objects[slot].heights = bank_byte(b, lookBank, look + 3u * (uint32_t)object + 2u);
            screen->objects[slot].known = screen->objects[slot].heights <= 100u;
            break;
        }
    }
}

/* The original's record of a monster type, 25 bytes as in Dungeon Master, or
 * NULL when the dungeon has none.  *set is its coordinate set. */
static const uint8_t* creature_record(const Block* b, int type, uint8_t* set)
{
    /* TAX, LDA #bank, JSR, LDA offset,x, CLC, ADC #low, STA <$14, CLA,
     * ADC #high, STA <$15, RTS; and a little later the table of pictures and
     * sets: ASL A, ROL <$15, CLC, ADC #low, STA <$14, LDA <$15, ADC #high,
     * STA <$15, LDA #bank. */
    uint32_t at, info = 0u, look = 0u;
    uint32_t offsets, records, looks;
    const uint8_t* p = b->bytes;
    const uint8_t* record;
    for (at = 0x1400u; at < 0x1600u; ++at) {
        if (!info && p[at] == 0xaau && p[at + 1] == 0xa9u && p[at + 3] == 0x20u &&
            p[at + 6] == 0xbdu && p[at + 9] == 0x18u && p[at + 10] == 0x69u &&
            p[at + 12] == 0x85u && p[at + 14] == 0x62u && p[at + 15] == 0x69u &&
            p[at + 19] == 0x60u) info = at;
        if (!look && p[at] == 0x64u && p[at + 1] == 0x15u && p[at + 2] == 0x0au &&
            p[at + 3] == 0x26u && p[at + 5] == 0x18u && p[at + 6] == 0x69u &&
            p[at + 12] == 0x69u && p[at + 16] == 0xa9u) look = at;
    }
    if (!info || !look || p[info + 2] >= 0x18u || p[look + 17] >= 0x18u) return NULL;
    offsets = operand16(b, info + 7u);
    records = (uint32_t)p[info + 11u] | ((uint32_t)p[info + 16u] << 8);
    looks = (uint32_t)p[look + 7u] | ((uint32_t)p[look + 13u] << 8);
    if (type < 0 || type > 26 || offsets + (uint32_t)type >= records) return NULL;
    offsets = block_byte(b, 0x2000u * p[info + 2] + ((offsets + (uint32_t)type) & 0x1fffu));
    /* An absent type names the first record too; it has no pictures, so
     * nothing ever asks for it. */
    record = p + 0x2000u * p[info + 2] + ((records + offsets) & 0x1fffu);
    *set = (uint8_t)(block_byte(b, 0x2000u * p[look + 17] +
        ((looks + 2u * record[0] + 1u) & 0x1fffu)) >> 4);
    return *set < 3u ? record : NULL;
}

static void screen_effects(const Block* b, TheronDm1Screen* screen)
{
    PictureTable flying = picture_table(b, block_byte(b, b->at.projectileBank),
        b->at.projectileLow, b->at.projectileHigh, b->at.projectilePage);
    PictureTable burst = picture_table(b, block_byte(b, b->at.explosionBank),
        b->at.explosionLow, b->at.explosionHigh, b->at.explosionPage);
    PictureTable own = picture_table(b, block_byte(b, b->at.nearBank), b->at.nearLow,
        b->at.nearHigh, b->at.nearPage);
    /* CMP #100, BNE over the flash picture. */
    uint32_t rebirth = find_code(b, b->at.explosionPage - 0x200u, b->at.explosionPage,
                                 "\xc9\x64\xd0\x23", 4u) + 4u;
    /* The place of a flying picture is read like that of an object: LDX x,y,
     * four instructions and then LDA y,y. */
    uint32_t place = find_code(b, 0x10800u, 0x10e00u, "\x18\x65\x52\x65\x53\xa8\xbe", 7u);
    /* An explosion takes its four tables one after the other: the middle X
     * with BMI in front, Y last. */
    uint32_t site = b->at.explosionPage;
    unsigned bank = block_byte(b, b->at.explosionBank);
    uint32_t used = 0u;
    int i, k;
    if (!place || bank >= 0x18u) return;
    place += 6u;
    site = find_code(b, site - 0x80u, site, "\x29\x80\xf0\x05\xb9", 5u);
    if (!site) return;
    for (i = 0; i < 50; ++i) {
        screen->effectX[i] = (int8_t)bank_byte(b, bank, operand16(b, place + 1u) + (uint32_t)i);
        screen->effectShown[i] = bank_byte(b, bank, operand16(b, place + 8u) + (uint32_t)i) != 0u;
    }
    for (i = 0; i < 15; ++i) {
        uint32_t middle = operand16(b, site + 5u);
        screen->burstY[0][i] = bank_byte(b, bank, middle + (uint32_t)i);
        screen->burstY[1][i] = bank_byte(b, bank, middle + 15u + (uint32_t)i);
        screen->burstY[2][i] = bank_byte(b, bank, middle + 30u + (uint32_t)i);
        screen->burstY[3][i] = bank_byte(b, bank, middle + 45u + (uint32_t)i);
    }
    for (i = 0; i < 59; ++i) {
        const PictureTable* t = i < 42 ? &flying : i < 46 ? &burst : &own;
        int index = i < 42 ? i : i < 46 ? i - 42 : i - 46;
        Picture pic;
        uint32_t size;
        if (i == 58) {
            /* The flash over the altar: LDA #low, STA, LDA #high, STA, LDA #bank. */
            if (block_byte(b, rebirth) != 0xa9u || block_byte(b, rebirth + 5u) != 0xa9u ||
                block_byte(b, rebirth + 10u) != 0xa9u ||
                !load_sprite(b, block_byte(b, rebirth + 11u),
                             (uint32_t)block_byte(b, rebirth + 1u) |
                             ((uint32_t)block_byte(b, rebirth + 6u) << 8), &pic)) continue;
        } else if (index >= table_length(t) || !load_from_table(b, t, index, i < 46 ? 0 : 2, &pic)) {
            continue;
        }
        size = (uint32_t)pic.width * (uint32_t)pic.height;
        if (pic.width < 256 && pic.height < 256 && size <= THERON_DM1_EFFECT_BYTES - used) {
            screen->effects[i].x = (uint8_t)pic.x;
            screen->effects[i].y = (uint8_t)pic.y;
            screen->effects[i].width = (uint8_t)pic.width;
            screen->effects[i].height = (uint8_t)pic.height;
            screen->effects[i].span = (uint8_t)pic.span;
            screen->effects[i].known = 1u;
            screen->effects[i].at = used;
            for (k = 0; k < (int)size; ++k) {
                screen->effectPixels[used + (uint32_t)k] =
                    pic.opaque[k] ? kColour[pic.pixels[k] & 15u] : 0xffu;
            }
            used += size;
        }
        picture_free(&pic);
    }
}

/* The original has fourteen sizes, in 32nds, and rounds every other one. */
static int effect_size(int size)
{
    static const uint8_t nearest[33] = {
        4, 4, 4, 4, 4, 4, 6, 6, 8, 8, 8, 8, 12, 13, 13, 13, 16,
        16, 16, 19, 20, 21, 22, 22, 24, 25, 25, 25, 28, 28, 28, 28, 32
    };
    return nearest[size < 0 ? 0 : size > 32 ? 32 : size];
}

static void effect_source(const TheronDm1Screen* screen, int i, int size, TheronDm1Effect* out)
{
    int span = screen->effects[i].span, height = screen->effects[i].height;
    memset(out, 0, sizeof(*out));
    out->sourceWidth = screen->effects[i].width;
    out->sourceHeight = height;
    out->pixels = screen->effectPixels + screen->effects[i].at;
    out->size32 = size;
    out->width = span * size / 32;
    out->height = height * size / 32;
}

int theron_dm1_flight_place(const TheronDm1Screen* screen, int aspect, int turn,
                            int square, int cell, int energy, TheronDm1Effect* out)
{
    static const uint8_t sizes[9] = { 13, 16, 19, 22, 25, 28, 32, 32, 32 };
    int at = 5 * square + cell, i = 3 * aspect, size, mirrored = 1, left;
    if (!screen || !out || aspect < 0 || aspect > 13 || square < 0 || square > 9 ||
        cell < 0 || cell > 3) return 0;
    if (turn & 1) {
        i += 2;
        mirrored = (turn & 3) == 1;
    } else if ((turn & 3) == 0) {
        int side = square % 3;
        i += 1;
        mirrored = side ? side != 2 : cell != 1 && cell != 2;
    }
    if (!screen->effects[i].known) return 0;
    if (!screen->effectShown[at]) return -1;
    size = sizes[2 * (square / 3) + (cell >> 1)];
    if (i >= 30 && energy < 255) {
        int force = energy + 1;
        size = effect_size(size * (force < 96 ? 96 : force) >> 8);
    }
    effect_source(screen, i, size, out);
    /* The picture is scaled around its middle, then mirrored around the
     * view's, and then moved to the square. */
    left = screen->effects[i].x + screen->effects[i].span / 2 - out->width / 2;
    if (mirrored) left = 224 - left - out->width;
    out->mirrored = mirrored;
    out->darkness = square < 3 || (square < 6 && cell < 2) ? 2
                  : square < 6 || (square < 9 && cell < 2) ? 1 : 0;
    out->x = left + screen->effectX[at];
    out->y = 47 - out->height + 1;
    return 1;
}

int theron_dm1_burst_place(const TheronDm1Screen* screen, int type, int attack,
                           int square, int cell, int mirrored, TheronDm1Effect* out)
{
    static const uint8_t bases[3] = { 16, 23, 32 };
    int kind = type == 0 || type == 2 || type == 101 ? 0 : type == 6 || type == 7 ? 2
             : type == 40 ? 3 : 1;
    int i = 42 + kind, at = square + 3, size, x, y;
    if (!screen || !out || type == 50 || square < 0 || square > 11 ||
        square == 9) return 0;
    if (type == 101) {
        /* Someone comes back to life: always the same place and size. */
        if (square > 6) return -1;
        size = square < 3 ? 12 : square < 6 ? 16 : 24;
        x = 0;
        y = square < 3 ? -4 : square < 6 ? 4 : 16;
    } else if (type == 100) {
        if (square > 6) return -1;
        i = 58;
        size = square < 3 ? 16 : square < 6 ? 20 : 32;
        x = 0;
        y = square < 3 ? 10 : square < 6 ? 14 : 28;
    } else {
        int base = square < 9 ? bases[square / 3] : 32;
        int force = (attack & 255) + 1;
        if (attack == 255) force = 0;
        size = (force < 48 ? 48 : force) * base >> 8;
        size = (size < 4 ? 4 : size) & ~1;
        size = effect_size(size > 32 ? 32 : size);
        x = 8 * (int8_t)screen->burstY[cell < 0 ? 0 : cell == 0 || cell == 3 ? 2 : 3][at];
        y = (int8_t)screen->burstY[1][at];
    }
    if (!screen->effects[i].known) return 0;
    effect_source(screen, i, size, out);
    out->darkness = kind == 3 ? 6 : 0;
    out->mirrored = mirrored;
    out->x = screen->effects[i].x + screen->effects[i].span / 2 - out->width / 2;
    if (mirrored) out->x = 224 - out->x - out->width;
    out->x += x;
    out->y = screen->effects[i].y + screen->effects[i].height / 2 - out->height / 2 + y;
    return 1;
}

/* The original tiles the view with a picture of 32 by 32 pixels and moves it
 * by whole tiles from one time to the next. */
const uint8_t* theron_dm1_burst_near(const TheronDm1Screen* screen, int type, int attack,
                                     unsigned tick, int* shiftY, int* darkness)
{
    static const uint8_t shifts[3] = { 16, 24, 0 };
    int kind = type == 0 || type == 2 ? 0 : type == 6 || type == 7 ? 2 : type == 40 ? 3 : 1;
    int force = (attack & 255) >> 5, i = 46 + 3 * kind + (force >= 4 ? 2 : force > 0);
    if (!screen || !shiftY || !darkness || type == 50 || type >= 100 || !screen->effects[i].known ||
        screen->effects[i].width != 32 || screen->effects[i].height != 32) return NULL;
    *shiftY = shifts[tick % 3u];
    *darkness = kind == 3 ? 6 : 0;
    return screen->effectPixels + screen->effects[i].at;
}

static void screen_creatures(const Block* b, TheronDm1Screen* screen)
{
    PictureTable t = picture_table(b, block_byte(b, b->at.creatureBank), b->at.creatureLow,
                                   b->at.creatureHigh, b->at.creaturePage);
    /* The place tables are read just after the picture: LDA dx,x at 25 bytes
     * after the page of the picture and LDA dy,x at 31. */
    uint32_t site = b->at.creaturePage + 25u;
    unsigned bank = block_byte(b, b->at.creatureBank);
    uint32_t used = 0u;
    int i, k, set;
    if (b->bytes[site] != 0xbdu || b->bytes[site + 6u] != 0xbdu || bank >= 0x18u) return;
    for (set = 0; set < 3; ++set) {
        for (i = 0; i < 60; ++i) {
            uint32_t n = (uint32_t)(60 * set + i);
            screen->creatureX[set][i] = (int8_t)bank_byte(b, bank, operand16(b, site + 1u) + n);
            screen->creatureY[set][i] = (int8_t)bank_byte(b, bank, operand16(b, site + 7u) + n);
        }
    }
    for (i = 0; i < 27; ++i) {
        uint8_t place = 0u;
        const uint8_t* record = creature_record(b, i, &place);
        screen->creatureSet[i] = record ? place : 0xffu;
        if (!record) continue;
        screen->creatureRanges[i] = le16(record + 14);
        screen->creatureProperties[i] = le16(record + 16);
    }
    for (i = 0; i < 36 && i < table_length(&t) && kCreatureGraphics[b->dungeon][i / 3]; ++i) {
        Picture pic;
        uint32_t size;
        if (!load_from_table(b, &t, i, 1, &pic)) continue;
        size = (uint32_t)pic.width * (uint32_t)pic.height;
        if (pic.x >= 0 && pic.x < 224 && pic.y >= 0 && pic.y < 136 && pic.width < 256 &&
            pic.height < 256 && size <= THERON_DM1_CREATURE_BYTES - used) {
            screen->creatures[i].graphic = kCreatureGraphics[b->dungeon][i / 3];
            screen->creatures[i].x = (uint8_t)pic.x;
            screen->creatures[i].y = (uint8_t)pic.y;
            screen->creatures[i].width = (uint8_t)pic.width;
            screen->creatures[i].height = (uint8_t)pic.height;
            screen->creatures[i].at = used;
            for (k = 0; k < (int)size; ++k) {
                screen->creaturePixels[used + (uint32_t)k] =
                    pic.opaque[k] ? kColour[pic.pixels[k] & 15u] : 0xffu;
            }
            used += size;
        }
        picture_free(&pic);
    }
}

int theron_dm1_build_screen(const TheronDm1Disc* disc, int dungeon,
                            TheronDm1Screen* screen)
{
    /* The brightest row of the palette table, nine bits per colour. */
    static const uint16_t first[6] = { 0x000, 0x092, 0x0db, 0x124, 0x16d, 0x058 };
    Block b;
    Picture pic;
    uint32_t at;
    int level, i, x, y;
    if (!screen || !block_open(disc, dungeon, &b)) return 0;
    memset(screen, 0, sizeof(*screen));
    for (at = 0u; at + 32u * THERON_DM1_LIGHT_LEVELS <= (uint32_t)kBlockSize; ++at) {
        for (i = 0; i < 6 && le16(b.bytes + at + 2 * i) == first[i]; ++i) {}
        if (i == 6) break;
    }
    if (at + 32u * THERON_DM1_LIGHT_LEVELS > (uint32_t)kBlockSize) return 0;
    for (level = 0; level <= THERON_DM1_LIGHT_LEVELS; ++level) {
        /* A switched-off panel uses light level 3 with a darker cyan. */
        uint32_t row = at + 32u * (level == THERON_DM1_DIM_LEVEL ? 3u : (uint32_t)level);
        for (i = 0; i < 16; ++i) {
            unsigned word = le16(b.bytes + row + 2 * i);
            uint8_t* rgb = screen->rgb[level][kColour[i]];
            if (level == THERON_DM1_DIM_LEVEL && kColour[i] == 4) word = 0x082u;
            rgb[0] = (uint8_t)((((word >> 3) & 7u) * 255u + 3u) / 7u);
            rgb[1] = (uint8_t)((((word >> 6) & 7u) * 255u + 3u) / 7u);
            rgb[2] = (uint8_t)(((word & 7u) * 255u + 3u) / 7u);
        }
    }
    {
        const uint8_t* sounds = sound_table(&b);
        for (i = 0; sounds && i < SOUND_COUNT; ++i) screen->soundReach[i] = sounds[7 * i + 6];
    }
    /* Page 0 is mapped at 0x4000 and page 12, the dungeon's, at 0x6000. */
    memcpy(screen->squareMemory, b.bytes, kPage);
    memcpy(screen->squareMemory + kPage, b.bytes + 12u * kPage,
           sizeof(screen->squareMemory) - kPage);
    active_group_cells(&b, screen->activeCells);
    for (i = 0; i < 3; ++i) {
        static const uint16_t kStars[2][3] = { { 0xd21, 0xd18, 0xd0b }, { 0xd1b, 0xd12, 0xd05 } };
        if (!load_at(&b, low_site(&b, kStars[b.edition == THERON_DM1_EDITION_JP][i]), &pic)) continue;
        if (pic.width <= 88 && pic.height <= 48) {
            screen->stars[i].width = (uint8_t)pic.width;
            screen->stars[i].height = (uint8_t)pic.height;
            for (y = 0; y < pic.height; ++y) {
                for (x = 0; x < pic.width; ++x) {
                    screen->stars[i].pixels[y * 88 + x] = pic.opaque[y * pic.width + x]
                        ? kColour[pic.pixels[y * pic.width + x] & 15u] : 0xffu;
                }
            }
        }
        picture_free(&pic);
    }
    at = low_site(&b, b.edition == THERON_DM1_EDITION_JP ? 0x90bu : 0x911u);
    if (!load_at(&b, at, &pic)) return 0;
    memset(screen->figure, 0xff, sizeof(screen->figure));
    for (y = 0; y < 16; ++y) {
        for (x = 0; x < 16; ++x) {
            /* The picture faces right. */
            int sx = 15 - y, sy = x;
            if (sx < pic.width && sy < pic.height && pic.opaque[sy * pic.width + sx]) {
                screen->figure[y * 16 + x] = kColour[pic.pixels[sy * pic.width + sx] & 15u];
            }
        }
    }
    picture_free(&pic);
    screen_objects(&b, screen);
    screen_origins(&b, screen);
    screen_fittings(&b, screen);
    screen_creatures(&b, screen);
    screen_effects(&b, screen);
    return 1;
}

int theron_dm1_object_place(const TheronDm1Screen* screen, int graphic, int square,
                            int cell, int shiftX, int shiftY, int* x, int* y,
                            int* width, int* height, int* size32, int* darkness)
{
    /* Sizes in 32nds for each half square, and the pile shifts of the three
     * distances.  A column is two pixels wide, so columns shift in twos. */
    static const uint8_t sizes[9] = { 13, 16, 19, 22, 25, 28, 32, 32, 32 };
    static const int8_t shiftsX[3][8] = {
        { 0, 2, 4, 6, 0, -6, -4, -2 }, { 0, 2, 2, 4, 0, -4, -2, -2 },
        { 0, 2, 2, 2, 0, -2, -2, -2 }
    };
    static const int8_t shiftsY[3][8] = {
        { 0, 1, 2, 3, 0, -3, -2, -1 }, { 0, 1, 1, 2, 0, -2, -1, -1 },
        { 0, 1, 1, 1, 0, -1, -1, -1 }
    };
    int i = graphic - THERON_DM1_FIRST_OBJECT;
    int at, size, group, left, w, h, bottom;
    if (!screen || i < 0 || i >= (int)(sizeof(screen->objects) / sizeof(screen->objects[0])) ||
        !screen->objects[i].known || square < 0 || square > 9 || cell < 0 || cell > 4) return 0;
    at = 5 * square + cell;
    bottom = screen->objectBottom[at + screen->objects[i].heights];
    if (bottom == 0) return -1;
    group = square < 3 || (square < 6 && cell < 2) ? 2
          : square < 6 || (square < 9 && cell < 2) ? 1 : 0;
    /* An alcove counts as half a square nearer still. */
    size = sizes[2 * (square / 3) + (cell >> 1)];
    w = screen->objects[i].width;
    h = screen->objects[i].height;
    left = screen->objects[i].x + w / 2;
    w = w * size / 32;
    h = h * size / 32;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    left += screen->objectX[at] - w / 2 + shiftsX[group][shiftX & 7];
    *x = left;
    *y = bottom + shiftsY[group][shiftY & 7] - h + 1;
    *width = w;
    *height = h;
    *size32 = size;
    *darkness = group;
    return 1;
}

int theron_dm1_creature_place(const TheronDm1Screen* screen, int graphic, int type,
                              int square, int cell, int mirrored, int* x, int* y,
                              int* width, int* height, const uint8_t** pixels)
{
    int i, set, at = 5 * square + cell;
    if (!screen || graphic <= 0 || type < 0 || type > 26 || screen->creatureSet[type] > 2u ||
        square < 0 || square > 11 || cell < 0 || cell > 4) return 0;
    set = screen->creatureSet[type];
    for (i = square < 3 ? 2 : square < 6 ? 1 : 0; i < 36; i += 3) {
        if (screen->creatures[i].graphic == graphic) break;
    }
    if (i >= 36) return 0;
    /* 127 rows down marks a cell out of sight. */
    if (screen->creatureY[set][at] == 127) return -1;
    /* A mirrored picture is mirrored around the middle of the view first. */
    *x = (mirrored ? 224 - screen->creatures[i].x - screen->creatures[i].width
                   : screen->creatures[i].x) + 8 * screen->creatureX[set][at];
    *y = screen->creatures[i].y + screen->creatureY[set][at];
    *width = screen->creatures[i].width;
    *height = screen->creatures[i].height;
    *pixels = screen->creaturePixels + screen->creatures[i].at;
    return 1;
}

int theron_dm1_fitting_place(const TheronDm1Screen* screen, int graphic, int view,
                             int* x, int* y, int* width, int* height, int* size32,
                             int* darkness)
{
    int i = graphic - THERON_DM1_FIRST_WALL, left, w, h, size;
    if (!screen || i < 0 || i >= 112 || view < 0 || view > 12 ||
        !screen->fittings[i].known) return 0;
    size = view < 5 ? 16 : view < 10 ? 21 : 32;
    w = screen->fittings[i].width * size / 32;
    h = screen->fittings[i].height * size / 32;
    if (w < 1 || h < 1) return 0;
    left = screen->fittings[i].x + screen->fittings[i].width / 2 - w / 2;
    /* The faces on the right are the mirror images of those on the left. */
    if (view == 1 || view == 6 || view == 11) left = 224 - left - w;
    *x = left + screen->fittings[i].moveX[view];
    *y = screen->fittings[i].y + screen->fittings[i].height / 2 - h / 2 +
         screen->fittings[i].moveY[view];
    *width = w;
    *height = h;
    *size32 = size;
    *darkness = view < 5 ? 4 : view < 10 ? 3 : 0;
    return 1;
}

uint8_t theron_dm1_object_colour(int darkness, uint8_t colour)
{
    /* The darker rows, in the original's colour numbers. */
    static const uint8_t rows[6][16] = {
        { 0, 1, 2, 3, 4, 5, 6, 5, 8, 9, 10, 11, 7, 13, 14, 15 },
        { 0, 0, 1, 2, 3, 5, 4, 5, 8, 0, 9, 11, 5, 13, 14, 15 },
        { 0, 0, 1, 2, 3, 5, 4, 5, 8, 9, 10, 11, 7, 13, 14, 15 },
        { 0, 0, 0, 1, 2, 5, 3, 5, 8, 0, 9, 11, 5, 0, 14, 15 },
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 7, 13, 14, 15 },
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 1, 2, 11, 12, 13, 14, 15 } /* smoke */
    };
    int i;
    if (darkness < 1 || darkness > 6) return colour;
    for (i = 0; i < 16; ++i) {
        if (kColour[i] == colour) return kColour[rows[darkness - 1][i]];
    }
    return colour;
}

int theron_dm1_build_graphics(const TheronDm1Disc* disc, int dungeon,
                              uint8_t** outBytes, size_t* outSize)
{
    const size_t header = 4u + 8u * (size_t)THERON_DM1_GRAPHIC_COUNT;
    Block b;
    Graphic* set;
    PictureTable icons;
    int specials = 0;
    uint8_t* out = NULL;
    size_t capacity = header + 16u;
    size_t used = header;
    int ok = 0;
    int i;
    if (!outBytes || !outSize) return 0;
    *outBytes = NULL;
    *outSize = 0u;
    if (!block_open(disc, dungeon, &b)) return 0;
    set = (Graphic*)calloc(THERON_DM1_GRAPHIC_COUNT, sizeof(*set));
    if (!set) return 0;
    if (!build_objects(&b, set, &icons, &specials) || !build_font(&b, set) ||
        !build_layout(set)) goto done;
    build_view(&b, set);
    build_interface(&b, set, &icons, specials);
    build_things(&b, set);
    build_sounds(disc, &b, set);
    for (i = 0; i < THERON_DM1_GRAPHIC_COUNT; ++i) {
        capacity += set[i].raw ? set[i].rawSize
                               : (size_t)set[i].width * (size_t)set[i].height + 16u;
    }
    out = (uint8_t*)calloc(1u, capacity);
    if (!out) goto done;
    put16(out, 0x8001u);
    put16(out + 2, THERON_DM1_GRAPHIC_COUNT);
    for (i = 0; i < THERON_DM1_GRAPHIC_COUNT; ++i) {
        size_t bytes = 0u;
        if (set[i].raw) {
            bytes = set[i].rawSize;
            memcpy(out + used, set[i].raw, bytes);
        } else if (set[i].pixels) {
            bytes = encode_image(&set[i], out + used, capacity - used);
        }
        if (bytes > 0xffffu) goto done;
        put16(out + 4 + 2 * i, (unsigned)bytes);
        put16(out + 4 + 2 * THERON_DM1_GRAPHIC_COUNT + 2 * i, (unsigned)bytes);
        if (bytes >= 4u) {
            memcpy(out + 4 + 4 * THERON_DM1_GRAPHIC_COUNT + 4 * i, out + used, 4u);
        }
        used += bytes;
    }
    *outBytes = out;
    *outSize = used;
    out = NULL;
    ok = 1;
done:
    for (i = 0; i < THERON_DM1_GRAPHIC_COUNT; ++i) {
        free(set[i].pixels);
        free(set[i].raw);
    }
    free(set);
    free(out);
    return ok;
}

const char* theron_dm1_source_evidence(void)
{
    return "Track 02 dungeon blocks US 0x11800/JP 0x11800 + n*0x40000; "
           "ReDMCSB DEFS.H DUNGEON_HEADER/MAP, DUNGEON.C G0237-G0239 and G0243, "
           "DUNVIEW.C G0209, IMAGE3.C F0688";
}

/* JP TextString offsets address the original byte stream. PC 3.4's
 * word-offset packed alphabet cannot decode this stream. Keep a borrowed
 * view of the authenticated disc rather than changing the runtime offsets. */
int theron_dm1_jp_text_pool(const TheronDm1Disc* disc, int dungeon,
                            TheronDm1JpTextPool* out)
{
    Block b;
    DungeonView v;
    if (!out || !disc || disc->edition != THERON_DM1_EDITION_JP ||
        !block_open(disc, dungeon, &b) || !dungeon_open(&b, &v) ||
        v.recordSize[2] != 4u || !v.records[2] ||
        v.text < b.bytes || v.text >= b.bytes + kBlockSize) return 0;
    *out = (TheronDm1JpTextPool){v.records[2], v.text,
        (size_t)(b.bytes + kBlockSize - v.text), (unsigned)v.recordCount[2]};
    return 1;
}

int theron_dm1_jp_text(const TheronDm1JpTextPool* pool, unsigned index,
                       const uint8_t** text, size_t* length)
{
    if (!pool || !pool->records || !pool->bytes || !text || !length ||
        index >= pool->record_count) return 0;
    const uint8_t* record = pool->records + 4u * index;
    if (le16(record) == 0xffffu) return 0;
    size_t offset = le16(record + 2u) >> 3u;
    if (offset >= pool->byte_count) return 0;
    size_t n = 0u;
    int high = 0;
    while (n < pool->byte_count - offset && n < 512u && pool->bytes[offset + n]) {
        if (pool->bytes[offset + n] & 0x80u) high = 1;
        ++n;
    }
    /* ASCII mirror metadata is converted separately to PC packed text. */
    if (!high || n >= 512u || n >= pool->byte_count - offset) return 0;
    *text = pool->bytes + offset;
    *length = n;
    return 1;
}

/* The word that follows `skip` others. */
static int jp_words(const Block* b, size_t at, int skip, const uint8_t** text, size_t* length)
{
    for (; at < (size_t)kBlockSize; ++at) {
        size_t n = 0u;
        while (n < 40u && at + n < (size_t)kBlockSize && b->bytes[at + n]) ++n;
        if (n >= 40u || at + n >= (size_t)kBlockSize) return 0;
        if (!skip--) {
            *text = b->bytes + at;
            *length = n;
            return n != 0u;
        }
        at += n;
    }
    return 0;
}

/* Offsets in a dungeon's block, the same in all seven.  The program uses them
 * for spells ($D825), levels ($D1E2), the coin ($C2B7), a dead Theron ($DB90),
 * blows ($4CD5) and the object panel ($C380, tables at $7C03 and $C5E4). */
int theron_dm1_jp_word(const TheronDm1Disc* disc, int dungeon, TheronDm1JpWord word,
                       const uint8_t** text, size_t* length)
{
    static const uint16_t at[THERON_DM1_JP_WORDS] = {
        0x7a44, 0x7a49, 0x7a4e, 0x7a53, 0x7a5c, 0x7a75, 0x7a8a, 0x7aa9, 0x7aac, 0x7ab9,
        0x7abc, 0x7abf, 0x7ac8, 0x9bc2, 0x4e5e, 0x45f2, 0x45f7, 0x45fe, 0x4609, 0x7c1b,
        0x7c26, 0x7c33, 0x7c3c, 0x7c41, 0x7c4e, 0x7c51, 0x7c54, 0x7c57, 0x7c5a, 0x7c60,
        0x7c65
    };
    Block b;
    return disc && disc->edition == THERON_DM1_EDITION_JP && text && length &&
        (unsigned)word < THERON_DM1_JP_WORDS && block_open(disc, dungeon, &b) &&
        jp_words(&b, at[word], 0, text, length);
}

int theron_dm1_jp_action(const TheronDm1Disc* disc, int dungeon, int action,
                         const uint8_t** text, size_t* length)
{
    static const uint32_t at[7] = {
        0x1cea4, 0x1d1e6, 0x1cea4, 0x1d54c, 0x1d510, 0x1cea4, 0x1cea4
    };
    Block b;
    /* The list lacks Dungeon Master's 0 (none), 35 (FLUXCAGE), 39 (WINDOW)
     * and 43 (FUSE). */
    if (!disc || disc->edition != THERON_DM1_EDITION_JP || !text || !length || dungeon < 0 ||
        dungeon >= 7 || action < 1 || action == 35 || action == 39 || action > 42 ||
        !block_open(disc, dungeon, &b)) return 0;
    return jp_words(&b, at[dungeon], action - 1 - (action > 35) - (action > 39), text, length);
}

int theron_dm1_food_amount(int dungeon, int junkType)
{
    /* The original (program 0x499A) takes the amount at "picture number minus
     * the first food picture". Each dungeon numbers only the pictures it has,
     * without gaps, so a food whose picture moved up gives the amount of the
     * food before it: a drumstick in the first dungeon fills as little as a
     * worm round. The numbers below are positions in DM1's list G0242. */
    static const int16_t amounts[8] = {500, 600, 650, 820, 550, 350, 990, 1400};
    static const int8_t position[7][8] = {
        {0, 1, 2, 3, 4, -1, 5, -1},
        {-1, -1, -1, -1, -1, -1, 1, 2},
        {0, 1, 2, 3, -1, -1, 4, -1},
        {-1, -1, -1, -1, -1, -1, 1, -1},
        {-1, -1, -1, -1, -1, 1, -1, 2},
        {-1, -1, -1, -1, -1, -1, -1, -1},
        {-1, 1, -1, -1, -1, -1, 2, -1}
    };
    if (dungeon < 0 || dungeon > 6 || junkType < 29 || junkType > 36 ||
        position[dungeon][junkType - 29] < 0) return 0;
    return amounts[position[dungeon][junkType - 29]];
}
