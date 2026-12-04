#include "dm1_v1_dungeon_data_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void write_be16(unsigned char *bytes, unsigned short value)
{
    bytes[0] = (unsigned char)(value >> 8u);
    bytes[1] = (unsigned char)value;
}

static void test_multirecord_amiga_be_thing_byte_fields(void)
{
    enum { GROUPS = 3, PROJECTILES = 3 };
    const int groupBytes = GROUPS * 16;
    const int projectileBytes = PROJECTILES * 8;
    const int thingOffset = 44 + 16 + 2;
    const int projectileOffset = thingOffset + groupBytes;
    const int rawMapOffset = projectileOffset + projectileBytes;
    const int tailBytes = rawMapOffset + 3;
    unsigned char tail[44 + 16 + 2 + GROUPS * 16 + PROJECTILES * 8 + 3];
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    unsigned int index;

    memset(tail, 0, sizeof(tail));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&things, 0, sizeof(things));
    write_be16(tail + 2u, 1u); /* one raw map byte */
    tail[4u] = 1u;             /* one map */
    write_be16(tail + 20u, GROUPS);      /* C04_GROUP count */
    write_be16(tail + 40u, PROJECTILES);/* C14_PROJECTILE count */
    /* One 1x1 map. MEDIA016 bitfield A is big-endian for this source. */
    write_be16(tail + 44u + 8u, 0u);
    write_be16(tail + 60u, 0u); /* cumulative column count */
    for (index = 0u; index < GROUPS; ++index) {
        unsigned char *record = tail + thingOffset + index * 16u;
        write_be16(record, 0xfffeu);
        write_be16(record + 2u, 0xfffeu);
        record[4u] = (unsigned char)(2u + index * 5u);
        record[5u] = (unsigned char)(0x31u + index * 7u);
        write_be16(record + 6u, (unsigned short)(0x1230u + index));
        write_be16(record + 8u, (unsigned short)(0x2340u + index));
        write_be16(record + 10u, (unsigned short)(0x3450u + index));
        write_be16(record + 12u, (unsigned short)(0x4560u + index));
        write_be16(record + 14u, (unsigned short)(0x0060u + index));
    }
    for (index = 0u; index < PROJECTILES; ++index) {
        unsigned char *record = tail + projectileOffset + index * 8u;
        write_be16(record, 0xfffeu);
        write_be16(record + 2u, 0xfffeu);
        record[4u] = (unsigned char)(0x21u + index);
        record[5u] = (unsigned char)(0x41u + index);
        write_be16(record + 6u, (unsigned short)(0x5670u + index));
    }
    tail[rawMapOffset] = 0u;
    {
        unsigned short checksum = 0u;
        int byte;
        for (byte = 0; byte <= rawMapOffset; ++byte) {
            checksum = (unsigned short)(checksum + tail[byte]);
        }
        write_be16(tail + rawMapOffset + 1, checksum);
    }

    assert(F0505_DUNGEON_LoadTailBufferAmigaBE_Compat(
        tail, tailBytes, &dungeon, &things) == 1);
    assert(things.groupCount == GROUPS);
    assert(things.projectileCount == PROJECTILES);
    for (index = 0u; index < GROUPS; ++index) {
        assert(things.groups[index].creatureType == 2u + index * 5u);
        assert(things.groups[index].cells == 0x31u + index * 7u);
        assert(things.groups[index].health[0] == 0x1230u + index);
    }
    for (index = 0u; index < PROJECTILES; ++index) {
        assert(things.projectiles[index].kineticEnergy == 0x21u + index);
        assert(things.projectiles[index].attack == 0x41u + index);
        assert(things.projectiles[index].eventIndex == 0x5670u + index);
    }
    F0504_DUNGEON_FreeThingData_Compat(&things);
    F0500_DUNGEON_FreeDatHeader_Compat(&dungeon);
}

static void test_init(void)
{
    DM1_V1_DungeonDataPc34 dd;
    DM1_V1_DungeonData_InitPc34Compat(&dd);
    assert(dd.loaded == false);
    assert(dd.partyDead == false);
    assert(dd.newGame == false);
    assert(dd.gameWon == false);
}

static void test_set_party_pos(void)
{
    DM1_V1_DungeonDataPc34 dd;
    const DM1_V1_DungeonDataPartyPosPc34 *pos;
    DM1_V1_DungeonData_InitPc34Compat(&dd);
    DM1_V1_DungeonData_SetPartyPosPc34Compat(&dd, 1, 5, 7, 2);
    pos = DM1_V1_DungeonData_GetPartyPosPc34Compat(&dd);
    assert(pos->mapIndex == 1);
    assert(pos->posX == 5);
    assert(pos->posY == 7);
    assert(pos->facing == 2);
    (void)pos;
}

static void test_set_champion_count(void)
{
    DM1_V1_DungeonDataPc34 dd;
    DM1_V1_DungeonData_InitPc34Compat(&dd);
    DM1_V1_DungeonData_SetChampionCountPc34Compat(&dd, 3);
    assert(dd.championCount == 3);
}

static void test_advance_tick(void)
{
    DM1_V1_DungeonDataPc34 dd;
    uint32_t t;
    DM1_V1_DungeonData_InitPc34Compat(&dd);
    t = DM1_V1_DungeonData_GetGameTimePc34Compat(&dd);
    assert(t == 0);
    DM1_V1_DungeonData_AdvanceTickPc34Compat(&dd);
    t = DM1_V1_DungeonData_GetGameTimePc34Compat(&dd);
    assert(t == 1);
    (void)t;
}

static void test_shutdown(void)
{
    DM1_V1_DungeonDataPc34 dd;
    DM1_V1_DungeonData_InitPc34Compat(&dd);
    DM1_V1_DungeonData_ShutdownPc34Compat(&dd);
    assert(dd.loaded == false);
}

static void test_source_evidence(void)
{
    const char *ev = DM1_V1_DungeonData_SourceEvidencePc34Compat();
    assert(ev != NULL);
    assert(ev[0] != '\0');
    (void)ev;
}

int main(void)
{
    test_multirecord_amiga_be_thing_byte_fields();
    test_init();
    test_set_party_pos();
    test_set_champion_count();
    test_advance_tick();
    test_shutdown();
    test_source_evidence();
    puts("ok: DM1 dungeon data (Q-DM1-08) 7 tests passed");
    return 0;
}
