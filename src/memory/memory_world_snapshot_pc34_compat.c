#include "memory_world_snapshot_pc34_compat.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_savegame_pc34_compat.h"

/* Header: magic, version, payload size, payload CRC32. */
#define SNAPSHOT_HEADER_SIZE 20u
#define SNAPSHOT_MAX_SIZE (64u * 1024u * 1024u)
#define SNAPSHOT_NAME_MAX 63u

static const unsigned char s_magic[8] = {'F', 'S', 'M', '1', '1', 'Q', 'S', '2'};

typedef struct {
    unsigned char* bytes;
    size_t size;
    size_t capacity;
    int failed;
} Writer;

typedef struct {
    const unsigned char* data;
    uint32_t elementSize;
    uint32_t count;
} Chunk;

/* Every field of the world that belongs to the game in progress. Left out on
 * purpose: owner pointers, edition settings bound at startup (they come from
 * the base world), the F0209 program-session identity that the host carries
 * over itself, and the diagnostic event ring. */
#define WORLD_FIELD(member) \
    {"world." #member, offsetof(struct GameWorld_Compat, member), \
     sizeof(((struct GameWorld_Compat*)0)->member)}
static const struct {
    const char* name;
    size_t offset;
    size_t size;
} s_worldFields[] = {
    WORLD_FIELD(gameTick),
    WORLD_FIELD(pc34CurrentProjectileEvent),
    WORLD_FIELD(pc34QueuedProjectileImpacts),
    WORLD_FIELD(pc34ChampionDamageEvents),
    WORLD_FIELD(pc34MovedFluxcages),
    WORLD_FIELD(pc34ConsumedFluxcages),
    WORLD_FIELD(pc34C71Visibility),
    WORLD_FIELD(partyDead),
    WORLD_FIELD(gameWon),
    WORLD_FIELD(partyMapIndex),
    WORLD_FIELD(newPartyMapIndex),
    WORLD_FIELD(partyIsResting),
    WORLD_FIELD(freezeLifeTicks),
    WORLD_FIELD(disabledMovementTicks),
    WORLD_FIELD(projectileDisabledMovementTicks),
    WORLD_FIELD(lastProjectileDisabledMovementDirection),
    WORLD_FIELD(pendingCombatTargetReceipt),
    WORLD_FIELD(dungeonFingerprint),
    WORLD_FIELD(party),
    WORLD_FIELD(pendingSensorEffects),
    WORLD_FIELD(timeline),
    WORLD_FIELD(dm1NativeEdition),
    WORLD_FIELD(masterRng),
    WORLD_FIELD(skillRecentlyUpgraded),
    WORLD_FIELD(skillUpgradeFlagEnabled),
    WORLD_FIELD(pendingCombat),
    WORLD_FIELD(pendingChampionCombat),
    WORLD_FIELD(pendingChampionCombatTargetReceipt),
    WORLD_FIELD(magic),
    WORLD_FIELD(saveHeader),
    WORLD_FIELD(dungeonMutations),
    WORLD_FIELD(creatureAI),
    WORLD_FIELD(creatureAICount),
    WORLD_FIELD(projectiles),
    WORLD_FIELD(explosions),
    WORLD_FIELD(pc34M10ProjectileDispatchMask),
    WORLD_FIELD(pc34M10ProjectileDispatchTick),
    WORLD_FIELD(lifecycle),
    WORLD_FIELD(pc34ActiveGroupHistory),
    WORLD_FIELD(pc34ActiveGroupDirections),
    WORLD_FIELD(pc34ActiveGroupHomeMapX),
    WORLD_FIELD(pc34ActiveGroupHomeMapY),
    WORLD_FIELD(pc34ActiveGroupSourceSlot),
    WORLD_FIELD(pc34ActiveGroupSourceSlotValid),
    WORLD_FIELD(pc34F0205LastHalfPairOwnerValid),
    WORLD_FIELD(pc34F0205LastHalfPairOwnerSlot),
    WORLD_FIELD(pc34F0205LastHalfPairOwnerTick),
    WORLD_FIELD(pc34ActiveGroupSourceCount),
    WORLD_FIELD(pc34PartyScentReceipt),
    WORLD_FIELD(pc34PartyScentReceiptFingerprint),
    WORLD_FIELD(pc34PartyScentReceiptValid),
    WORLD_FIELD(pc34OriginalC3C4ReceiptValid),
    WORLD_FIELD(pc34OriginalC3RawEventByteCount),
    WORLD_FIELD(pc34OriginalC4RawHeapByteCount),
    WORLD_FIELD(pc34OriginalC3RawEventFingerprint),
    WORLD_FIELD(pc34OriginalC4RawHeapFingerprint),
    WORLD_FIELD(pc34OriginalC3C4RuntimeEventCount),
    WORLD_FIELD(pc34OriginalTimelineFingerprint),
    WORLD_FIELD(pc34OriginalFirstUnusedEventIndex),
    WORLD_FIELD(pc34OriginalC3RawEventBytes),
    WORLD_FIELD(pc34OriginalC4RawHeapBytes),
    WORLD_FIELD(candidateAttackInvulnerableEnabled),
    WORLD_FIELD(candidateAttackInvulnerableGroupIndex),
    WORLD_FIELD(candidateAttackInvulnerableCreatureIndex),
    WORLD_FIELD(pc34F0165DiscardState),
    WORLD_FIELD(pc34F0202FluxCages),
    WORLD_FIELD(pc34F0202FluxCageCount)
};
#undef WORLD_FIELD
#define WORLD_FIELD_COUNT ((int)(sizeof(s_worldFields) / sizeof(s_worldFields[0])))

/* The decoded thing tables: pointer, count and record size per type. */
#define THING_TABLE(member, countMember) \
    {"things." #member, offsetof(struct DungeonThings_Compat, member), \
     offsetof(struct DungeonThings_Compat, countMember), \
     sizeof(*((struct DungeonThings_Compat*)0)->member)}
static const struct {
    const char* name;
    size_t pointerOffset;
    size_t countOffset;
    size_t elementSize;
} s_thingTables[] = {
    THING_TABLE(squareFirstThings, squareFirstThingCount),
    THING_TABLE(doors, doorCount),
    THING_TABLE(textStrings, textStringCount),
    THING_TABLE(teleporters, teleporterCount),
    THING_TABLE(sensors, sensorCount),
    THING_TABLE(groups, groupCount),
    THING_TABLE(weapons, weaponCount),
    THING_TABLE(armours, armourCount),
    THING_TABLE(scrolls, scrollCount),
    THING_TABLE(potions, potionCount),
    THING_TABLE(containers, containerCount),
    THING_TABLE(junks, junkCount),
    THING_TABLE(projectiles, projectileCount),
    THING_TABLE(explosions, explosionCount),
    THING_TABLE(textData, textDataWordCount)
};
#undef THING_TABLE
#define THING_TABLE_COUNT ((int)(sizeof(s_thingTables) / sizeof(s_thingTables[0])))

/* All supported targets are little-endian with the same integer alignment,
 * which is what makes the raw struct bytes portable between them. */
static int host_is_little_endian(void)
{
    const uint16_t probe = 1u;
    unsigned char first;
    memcpy(&first, &probe, 1u);
    return first == 1u;
}

static void put_u32(unsigned char* out, uint32_t value)
{
    out[0] = (unsigned char)value;
    out[1] = (unsigned char)(value >> 8);
    out[2] = (unsigned char)(value >> 16);
    out[3] = (unsigned char)(value >> 24);
}

static uint32_t get_u32(const unsigned char* in)
{
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8) |
           ((uint32_t)in[2] << 16) | ((uint32_t)in[3] << 24);
}

static void write_bytes(Writer* writer, const void* data, size_t size)
{
    if (writer->failed || size == 0u) return;
    if (size > SNAPSHOT_MAX_SIZE || writer->size > SNAPSHOT_MAX_SIZE - size) {
        writer->failed = 1;
        return;
    }
    if (writer->size + size > writer->capacity) {
        size_t capacity = writer->capacity ? writer->capacity : 65536u;
        unsigned char* grown;
        while (capacity < writer->size + size) capacity *= 2u;
        grown = (unsigned char*)realloc(writer->bytes, capacity);
        if (!grown) {
            writer->failed = 1;
            return;
        }
        writer->bytes = grown;
        writer->capacity = capacity;
    }
    memcpy(writer->bytes + writer->size, data, size);
    writer->size += size;
}

static void write_chunk(Writer* writer, const char* name, const void* data,
                        size_t elementSize, size_t count)
{
    unsigned char numbers[8];
    const size_t nameLength = strlen(name);
    const unsigned char length = (unsigned char)nameLength;

    if (nameLength == 0u || nameLength > SNAPSHOT_NAME_MAX ||
        elementSize == 0u || (count && !data)) {
        writer->failed = 1;
        return;
    }
    put_u32(numbers, (uint32_t)elementSize);
    put_u32(numbers + 4, (uint32_t)count);
    write_bytes(writer, &length, 1u);
    write_bytes(writer, name, nameLength);
    write_bytes(writer, numbers, sizeof(numbers));
    write_bytes(writer, data, elementSize * count);
}

/* Returns 1 if found, 0 if absent, -1 if the list itself is damaged. */
static int find_chunk(const unsigned char* payload, size_t size,
                      const char* name, Chunk* out)
{
    size_t offset = 0u;
    const size_t wanted = strlen(name);

    while (offset < size) {
        const size_t nameLength = payload[offset++];
        uint32_t elementSize;
        uint32_t count;
        uint64_t dataSize;

        if (nameLength == 0u || nameLength > SNAPSHOT_NAME_MAX ||
            size - offset < nameLength + 8u) return -1;
        elementSize = get_u32(payload + offset + nameLength);
        count = get_u32(payload + offset + nameLength + 4u);
        dataSize = (uint64_t)elementSize * count;
        if (elementSize == 0u ||
            dataSize > (uint64_t)(size - offset - nameLength - 8u)) return -1;
        if (nameLength == wanted &&
            memcmp(payload + offset, name, wanted) == 0) {
            out->data = payload + offset + nameLength + 8u;
            out->elementSize = elementSize;
            out->count = count;
            return 1;
        }
        offset += nameLength + 8u + (size_t)dataSize;
    }
    return 0;
}

/* Copies one fixed field. A shorter saved field came from an older build:
 * the new tail is zero. A longer one came from a newer build. */
static int read_fixed(const unsigned char* payload, size_t size,
                      const char* name, void* target, size_t targetSize)
{
    Chunk chunk;
    const int found = find_chunk(payload, size, name, &chunk);
    if (found < 0) return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (!found) return WORLD_SNAPSHOT_OK;
    if (chunk.count != 1u) return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (chunk.elementSize > targetSize) return WORLD_SNAPSHOT_ERROR_NEWER;
    memset(target, 0, targetSize);
    memcpy(target, chunk.data, chunk.elementSize);
    return WORLD_SNAPSHOT_OK;
}

/* Allocates a table of the saved length. Every table is required. */
static int read_table(const unsigned char* payload, size_t size,
                      const char* name, size_t elementSize,
                      void** outTable, int* outCount)
{
    Chunk chunk;
    unsigned char* table;
    uint32_t i;
    const int found = find_chunk(payload, size, name, &chunk);

    if (found <= 0 || chunk.count > (uint32_t)INT_MAX)
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (chunk.elementSize > elementSize) return WORLD_SNAPSHOT_ERROR_NEWER;
    if ((uint64_t)chunk.count * elementSize > SNAPSHOT_MAX_SIZE)
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    table = (unsigned char*)calloc(chunk.count ? chunk.count : 1u, elementSize);
    if (!table) return WORLD_SNAPSHOT_ERROR_MEMORY;
    for (i = 0; i < chunk.count; ++i)
        memcpy(table + (size_t)i * elementSize,
               chunk.data + (size_t)i * chunk.elementSize, chunk.elementSize);
    *outTable = table;
    *outCount = (int)chunk.count;
    return WORLD_SNAPSHOT_OK;
}

static void numbered_name(char* out, const char* prefix, int number)
{
    const size_t length = strlen(prefix);
    memcpy(out, prefix, length);
    out[length] = (char)('0' + number / 10);
    out[length + 1u] = (char)('0' + number % 10);
    out[length + 2u] = '\0';
}

static int world_is_between_events(const struct GameWorld_Compat* world)
{
    const unsigned char* allocation =
        (const unsigned char*)&world->pc34C04Allocation;
    size_t i;
    if (world->pc34NativeTimelineFault || world->pc34NativeDispatchActive)
        return 0;
    for (i = 0; i < sizeof(world->pc34C04Allocation); ++i)
        if (allocation[i]) return 0;
    return 1;
}

/* What a save must satisfy. The writer asks the same question, so that it
 * never replaces a good save with one that cannot be loaded. */
static int world_is_loadable(const struct GameWorld_Compat* world)
{
    return world->partyMapIndex >= 0 &&
        world->party.championCount >= 0 &&
        world->party.championCount <= CHAMPION_MAX_PARTY &&
        world->creatureAICount >= 0 &&
        world->creatureAICount <= GAMEWORLD_CREATURE_AI_CAPACITY &&
        (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) ||
         F0729a_TIMELINE_ValidateNativePC34_Compat(&world->timeline));
}

static void write_dungeon(Writer* writer,
                          const struct DungeonDatState_Compat* dungeon,
                          const struct DungeonThings_Compat* things)
{
    char name[32];
    int i;
    const int32_t offsets[2] = {
        (int32_t)dungeon->fileSize, (int32_t)dungeon->rawMapDataFileOffset
    };
    const int32_t flags[3] = {
        things->freshPc34PoolsReserved, dungeon->originalSaveTailPristine,
        dungeon->originalSaveTailByteCount
    };

    write_chunk(writer, "dungeon.header", &dungeon->header,
                sizeof(dungeon->header), 1u);
    write_chunk(writer, "dungeon.offsets", offsets, sizeof(offsets), 1u);
    write_chunk(writer, "dungeon.flags", flags, sizeof(flags), 1u);
    write_chunk(writer, "dungeon.maps", dungeon->maps, sizeof(*dungeon->maps),
                dungeon->header.mapCount);
    write_chunk(writer, "dungeon.columns",
                dungeon->columnsCumulativeSquareFirstThingCount,
                sizeof(*dungeon->columnsCumulativeSquareFirstThingCount),
                (size_t)dungeon->dungeonColumnCount);
    if (dungeon->originalSaveTailBytes && dungeon->originalSaveTailByteCount > 0)
        write_chunk(writer, "dungeon.saveTail", dungeon->originalSaveTailBytes,
                    1u, (size_t)dungeon->originalSaveTailByteCount);
    if (dungeon->rawMapData && dungeon->rawMapDataByteCount > 0)
        write_chunk(writer, "dungeon.rawMap", dungeon->rawMapData, 1u,
                    (size_t)dungeon->rawMapDataByteCount);
    for (i = 0; i < (int)dungeon->header.mapCount && i < 100; ++i) {
        numbered_name(name, "squares.", i);
        write_chunk(writer, name, dungeon->tiles[i].squareData, 1u,
                    (size_t)dungeon->tiles[i].squareCount);
    }
    for (i = 0; i < THING_TABLE_COUNT; ++i) {
        const unsigned char* base = (const unsigned char*)things;
        void* table;
        int count;
        memcpy(&table, base + s_thingTables[i].pointerOffset, sizeof(table));
        memcpy(&count, base + s_thingTables[i].countOffset, sizeof(count));
        if (count < 0) {
            writer->failed = 1;
            return;
        }
        write_chunk(writer, s_thingTables[i].name, table,
                    s_thingTables[i].elementSize, table ? (size_t)count : 0u);
    }
    for (i = 0; i < DUNGEON_THING_TYPE_COUNT; ++i) {
        numbered_name(name, "things.raw.", i);
        if (things->thingCounts[i] < 0) {
            writer->failed = 1;
            return;
        }
        write_chunk(writer, name, things->rawThingData[i],
                    s_thingDataByteCount[i] ? s_thingDataByteCount[i] : 1u,
                    things->rawThingData[i] ? (size_t)things->thingCounts[i] : 0u);
    }
    write_chunk(writer, "things.counts", things->thingCounts,
                sizeof(things->thingCounts), 1u);
}

int WorldSnapshot_IsSnapshot(const unsigned char* bytes, size_t size)
{
    return bytes && size >= sizeof(s_magic) &&
           memcmp(bytes, s_magic, sizeof(s_magic)) == 0;
}

int WorldSnapshot_Write(const struct GameWorld_Compat* world,
                        const WorldSnapshotField* extra, int extraCount,
                        unsigned char** outBytes, size_t* outSize)
{
    Writer writer;
    unsigned char header[SNAPSHOT_HEADER_SIZE];
    int i;

    if (!world || !outBytes || !outSize || extraCount < 0 ||
        (extraCount && !extra) || !host_is_little_endian())
        return WORLD_SNAPSHOT_ERROR_ARGUMENT;
    if (!world->dungeon || !world->dungeon->loaded ||
        !world->dungeon->tilesLoaded || !world->dungeon->maps ||
        !world->dungeon->tiles || !world->things || !world->things->loaded)
        return WORLD_SNAPSHOT_ERROR_ARGUMENT;
    if (!world_is_between_events(world) || !world_is_loadable(world))
        return WORLD_SNAPSHOT_ERROR_BUSY;

    memset(&writer, 0, sizeof(writer));
    memset(header, 0, sizeof(header));
    write_bytes(&writer, header, sizeof(header));
    for (i = 0; i < WORLD_FIELD_COUNT; ++i)
        write_chunk(&writer, s_worldFields[i].name,
                    (const unsigned char*)world + s_worldFields[i].offset,
                    s_worldFields[i].size, 1u);
    write_dungeon(&writer, world->dungeon, world->things);
    for (i = 0; i < extraCount; ++i)
        write_chunk(&writer, extra[i].name, extra[i].data, extra[i].size, 1u);
    if (writer.failed) {
        free(writer.bytes);
        return WORLD_SNAPSHOT_ERROR_MEMORY;
    }
    memcpy(header, s_magic, sizeof(s_magic));
    put_u32(header + 8, WORLD_SNAPSHOT_FORMAT_VERSION);
    put_u32(header + 12, (uint32_t)(writer.size - sizeof(header)));
    put_u32(header + 16, F0770_SAVEGAME_CRC32_Compat(
        writer.bytes + sizeof(header), writer.size - sizeof(header)));
    memcpy(writer.bytes, header, sizeof(header));
    *outBytes = writer.bytes;
    *outSize = writer.size;
    return WORLD_SNAPSHOT_OK;
}

static void free_dungeon(struct DungeonDatState_Compat* dungeon,
                         struct DungeonThings_Compat* things)
{
    if (things) {
        F0504_DUNGEON_FreeThingData_Compat(things);
        free(things);
    }
    if (dungeon) {
        F0502_DUNGEON_FreeTileData_Compat(dungeon);
        F0500_DUNGEON_FreeDatHeader_Compat(dungeon);
        free(dungeon);
    }
}

#define TRY(expression) \
    do { if ((result = (expression)) != WORLD_SNAPSHOT_OK) return result; } while (0)

static int read_dungeon_parts(const unsigned char* payload, size_t size,
                              const struct DungeonDatState_Compat* base,
                              struct DungeonDatState_Compat* dungeon,
                              struct DungeonThings_Compat* things)
{
    char name[32];
    int32_t offsets[2] = {(int32_t)dungeon->fileSize,
                          (int32_t)dungeon->rawMapDataFileOffset};
    int32_t flags[3] = {0, 0, 0};
    void* table = NULL;
    int count = 0;
    int result;
    int columns = 0;
    int i;
    Chunk chunk;

    TRY(read_fixed(payload, size, "dungeon.header", &dungeon->header,
                   sizeof(dungeon->header)));
    TRY(read_fixed(payload, size, "dungeon.offsets", offsets, sizeof(offsets)));
    TRY(read_fixed(payload, size, "dungeon.flags", flags, sizeof(flags)));
    if (dungeon->header.mapCount > 99u) return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (base && dungeon->header.mapCount != base->header.mapCount)
        return WORLD_SNAPSHOT_ERROR_DUNGEON;
    dungeon->fileSize = offsets[0];
    dungeon->rawMapDataFileOffset = offsets[1];

    TRY(read_table(payload, size, "dungeon.maps", sizeof(*dungeon->maps),
                   &table, &count));
    dungeon->maps = (struct DungeonMapDesc_Compat*)table;
    if (count != (int)dungeon->header.mapCount) return WORLD_SNAPSHOT_ERROR_FORMAT;
    for (i = 0; i < count; ++i) {
        if (base && (dungeon->maps[i].width != base->maps[i].width ||
                     dungeon->maps[i].height != base->maps[i].height))
            return WORLD_SNAPSHOT_ERROR_DUNGEON;
        columns += dungeon->maps[i].width;
    }
    TRY(read_table(payload, size, "dungeon.columns",
                   sizeof(*dungeon->columnsCumulativeSquareFirstThingCount),
                   &table, &count));
    dungeon->columnsCumulativeSquareFirstThingCount = (unsigned short*)table;
    dungeon->dungeonColumnCount = count;
    if (count != columns) return WORLD_SNAPSHOT_ERROR_FORMAT;

    dungeon->tiles = (struct DungeonMapTiles_Compat*)calloc(
        dungeon->header.mapCount ? dungeon->header.mapCount : 1u,
        sizeof(*dungeon->tiles));
    if (!dungeon->tiles) return WORLD_SNAPSHOT_ERROR_MEMORY;
    for (i = 0; i < (int)dungeon->header.mapCount; ++i) {
        numbered_name(name, "squares.", i);
        TRY(read_table(payload, size, name, 1u, &table, &count));
        dungeon->tiles[i].squareData = (unsigned char*)table;
        dungeon->tiles[i].squareCount = count;
        if (count != (int)dungeon->maps[i].width * (int)dungeon->maps[i].height)
            return WORLD_SNAPSHOT_ERROR_FORMAT;
    }
    result = find_chunk(payload, size, "dungeon.saveTail", &chunk);
    if (result < 0) return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (result) {
        TRY(read_table(payload, size, "dungeon.saveTail", 1u, &table, &count));
        dungeon->originalSaveTailBytes = (unsigned char*)table;
        dungeon->originalSaveTailByteCount = count;
        dungeon->originalSaveTailPristine = flags[1];
    }
    /* Saves made before this section existed take it from the running game. */
    result = find_chunk(payload, size, "dungeon.rawMap", &chunk);
    if (result < 0) return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (result) {
        TRY(read_table(payload, size, "dungeon.rawMap", 1u, &table, &count));
        dungeon->rawMapData = (unsigned char*)table;
        dungeon->rawMapDataByteCount = count;
    } else if (base && base->rawMapData && base->rawMapDataByteCount > 0) {
        dungeon->rawMapData =
            (unsigned char*)malloc((size_t)base->rawMapDataByteCount);
        if (!dungeon->rawMapData) return WORLD_SNAPSHOT_ERROR_MEMORY;
        memcpy(dungeon->rawMapData, base->rawMapData,
               (size_t)base->rawMapDataByteCount);
        dungeon->rawMapDataByteCount = base->rawMapDataByteCount;
    }

    for (i = 0; i < THING_TABLE_COUNT; ++i) {
        unsigned char* target = (unsigned char*)things;
        TRY(read_table(payload, size, s_thingTables[i].name,
                       s_thingTables[i].elementSize, &table, &count));
        memcpy(target + s_thingTables[i].pointerOffset, &table, sizeof(table));
        memcpy(target + s_thingTables[i].countOffset, &count, sizeof(count));
    }
    TRY(read_fixed(payload, size, "things.counts", things->thingCounts,
                   sizeof(things->thingCounts)));
    for (i = 0; i < DUNGEON_THING_TYPE_COUNT; ++i) {
        numbered_name(name, "things.raw.", i);
        TRY(read_table(payload, size, name,
                       s_thingDataByteCount[i] ? s_thingDataByteCount[i] : 1u,
                       &table, &count));
        things->rawThingData[i] = (unsigned char*)table;
        if (count && count != things->thingCounts[i])
            return WORLD_SNAPSHOT_ERROR_FORMAT;
    }
    /* The decoded and raw tables index the same records. */
    if (things->groupCount != things->thingCounts[THING_TYPE_GROUP] ||
        things->projectileCount != things->thingCounts[THING_TYPE_PROJECTILE] ||
        things->explosionCount != things->thingCounts[THING_TYPE_EXPLOSION])
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    things->freshPc34PoolsReserved = flags[0];
    things->loaded = 1;
    dungeon->loaded = 1;
    dungeon->tilesLoaded = 1;
    return WORLD_SNAPSHOT_OK;
}

static int read_dungeon(const unsigned char* payload, size_t size,
                        const struct DungeonDatState_Compat* base,
                        struct DungeonDatState_Compat** outDungeon,
                        struct DungeonThings_Compat** outThings)
{
    struct DungeonDatState_Compat* dungeon =
        (struct DungeonDatState_Compat*)calloc(1u, sizeof(*dungeon));
    struct DungeonThings_Compat* things =
        (struct DungeonThings_Compat*)calloc(1u, sizeof(*things));
    int result = WORLD_SNAPSHOT_ERROR_MEMORY;

    if (dungeon && things) {
        /* Start from the base for the edition settings, then own every table. */
        if (base) *dungeon = *base;
        dungeon->maps = NULL;
        dungeon->columnsCumulativeSquareFirstThingCount = NULL;
        dungeon->tiles = NULL;
        dungeon->originalSaveTailBytes = NULL;
        dungeon->rawMapData = NULL;
        dungeon->rawMapDataByteCount = 0;
        dungeon->originalSaveTailByteCount = 0;
        dungeon->originalSaveTailPristine = 0;
        result = read_dungeon_parts(payload, size, base, dungeon, things);
    }
    if (result != WORLD_SNAPSHOT_OK) {
        free_dungeon(dungeon, things);
        return result;
    }
    *outDungeon = dungeon;
    *outThings = things;
    return WORLD_SNAPSHOT_OK;
}

static int read_checked(const unsigned char* payload, size_t size,
                        const struct GameWorld_Compat* base,
                        struct GameWorld_Compat* world)
{
    int result;
    int i;

    if (base) *world = *base;
    else memset(world, 0, sizeof(*world));
    world->dungeon = NULL;
    world->things = NULL;
    world->ownsDungeon = 0;
    memset(&world->pc34C04Allocation, 0, sizeof(world->pc34C04Allocation));
    world->pc34NativeTimelineFault = 0;
    world->pc34NativeDispatchActive = 0;
    world->dm1RuntimeEventSequence = 0u;
    world->dm1RuntimeEventDropped = 0u;
    world->dm1RuntimeEventCount = 0u;
    memset(world->dm1RuntimeEvents, 0, sizeof(world->dm1RuntimeEvents));
    for (i = 0; i < WORLD_FIELD_COUNT; ++i)
        TRY(read_fixed(payload, size, s_worldFields[i].name,
                       (unsigned char*)world + s_worldFields[i].offset,
                       s_worldFields[i].size));
    /* A save from before the older editions had their own event list. */
    if (!F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))
        world->dm1NativeEdition = DM1_NATIVE_EDITION_PC34;
    if (base && world->dungeonFingerprint != base->dungeonFingerprint)
        return WORLD_SNAPSHOT_ERROR_DUNGEON;
    if (!world_is_loadable(world))
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    TRY(read_dungeon(payload, size, base ? base->dungeon : NULL,
                     &world->dungeon, &world->things));
    world->ownsDungeon = 1;
    if (world->partyMapIndex >= (int)world->dungeon->header.mapCount)
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    return WORLD_SNAPSHOT_OK;
}
#undef TRY

/* Checks the header and the checksum of the whole file. */
static int open_payload(const unsigned char* bytes, size_t size,
                        const unsigned char** outPayload, size_t* outSize)
{
    if (!host_is_little_endian()) return WORLD_SNAPSHOT_ERROR_ARGUMENT;
    if (size < SNAPSHOT_HEADER_SIZE || size > SNAPSHOT_MAX_SIZE ||
        !WorldSnapshot_IsSnapshot(bytes, size))
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    if (get_u32(bytes + 8) != WORLD_SNAPSHOT_FORMAT_VERSION)
        return WORLD_SNAPSHOT_ERROR_NEWER;
    if (get_u32(bytes + 12) != size - SNAPSHOT_HEADER_SIZE ||
        get_u32(bytes + 16) !=
            F0770_SAVEGAME_CRC32_Compat(bytes + SNAPSHOT_HEADER_SIZE,
                                        size - SNAPSHOT_HEADER_SIZE))
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    *outPayload = bytes + SNAPSHOT_HEADER_SIZE;
    *outSize = size - SNAPSHOT_HEADER_SIZE;
    return WORLD_SNAPSHOT_OK;
}

int WorldSnapshot_ReadParty(const unsigned char* bytes, size_t size,
                            struct PartyState_Compat* outParty)
{
    const unsigned char* payload;
    size_t payloadSize;
    Chunk chunk;
    int result;

    if (!bytes || !outParty) return WORLD_SNAPSHOT_ERROR_ARGUMENT;
    result = open_payload(bytes, size, &payload, &payloadSize);
    if (result != WORLD_SNAPSHOT_OK) return result;
    if (find_chunk(payload, payloadSize, "world.party", &chunk) != 1)
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    result = read_fixed(payload, payloadSize, "world.party", outParty,
                        sizeof(*outParty));
    if (result == WORLD_SNAPSHOT_OK &&
        (outParty->championCount < 0 ||
         outParty->championCount > CHAMPION_MAX_PARTY))
        return WORLD_SNAPSHOT_ERROR_FORMAT;
    return result;
}

int WorldSnapshot_Read(const unsigned char* bytes, size_t size,
                       const struct GameWorld_Compat* base,
                       struct GameWorld_Compat* outWorld,
                       const WorldSnapshotField* extra, int extraCount)
{
    const unsigned char* payload;
    struct GameWorld_Compat* world;
    size_t payloadSize;
    int result;
    int i;

    if (!bytes || !outWorld || base == outWorld || extraCount < 0 ||
        (extraCount && !extra) ||
        (base && (!base->dungeon || !base->dungeon->loaded ||
                  !base->dungeon->maps)))
        return WORLD_SNAPSHOT_ERROR_ARGUMENT;
    result = open_payload(bytes, size, &payload, &payloadSize);
    if (result != WORLD_SNAPSHOT_OK) return result;

    world = (struct GameWorld_Compat*)malloc(sizeof(*world));
    if (!world) return WORLD_SNAPSHOT_ERROR_MEMORY;
    result = read_checked(payload, payloadSize, base, world);
    /* Check all host fields before the first one is changed. */
    for (i = 0; result == WORLD_SNAPSHOT_OK && i < extraCount; ++i) {
        Chunk chunk;
        const int found = find_chunk(payload, payloadSize, extra[i].name, &chunk);
        if (found < 0 || (found && chunk.count != 1u))
            result = WORLD_SNAPSHOT_ERROR_FORMAT;
        else if (found && chunk.elementSize > extra[i].size)
            result = WORLD_SNAPSHOT_ERROR_NEWER;
    }
    if (result != WORLD_SNAPSHOT_OK) {
        free_dungeon(world->dungeon, world->things);
        free(world);
        return result;
    }
    for (i = 0; i < extraCount; ++i)
        (void)read_fixed(payload, payloadSize, extra[i].name, extra[i].data,
                         extra[i].size);
    *outWorld = *world;
    free(world);
    return WORLD_SNAPSHOT_OK;
}

const char* WorldSnapshot_ErrorString(int result)
{
    switch (result) {
    case WORLD_SNAPSHOT_OK: return "OK";
    case WORLD_SNAPSHOT_ERROR_ARGUMENT: return "NO GAME TO SAVE";
    case WORLD_SNAPSHOT_ERROR_MEMORY: return "OUT OF MEMORY";
    case WORLD_SNAPSHOT_ERROR_BUSY: return "GAME IS BUSY";
    case WORLD_SNAPSHOT_ERROR_FORMAT: return "SAVE DATA INVALID";
    case WORLD_SNAPSHOT_ERROR_NEWER: return "SAVE IS FROM A NEWER VERSION";
    case WORLD_SNAPSHOT_ERROR_DUNGEON: return "SAVE IS FOR ANOTHER DUNGEON";
    default: return "SAVE ERROR";
    }
}
