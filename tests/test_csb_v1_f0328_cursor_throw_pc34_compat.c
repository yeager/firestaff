/* ReDMCSB CHAMPION.C F0328: a throw from the mouse hand. */
#include "csb_v1_runtime_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static void put_le16(unsigned char *bytes, int offset, unsigned short value)
{
    bytes[offset] = (unsigned char)(value & 0xffu);
    bytes[offset + 1] = (unsigned char)(value >> 8);
}

/* Throws an apple from the mouse hand, with one weapon in the action hand. */
static int thrown_step_energy(int weapon_type)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_Champion *champion;
    unsigned char raw[176];
    const unsigned short weapon = (unsigned short)(THING_TYPE_WEAPON << 10);
    const unsigned short apple = (unsigned short)(THING_TYPE_JUNK << 10);
    uint16_t restored = 0;
    int i, slot = -1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 9;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 120;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 140;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    for (i = 0; i < 9; ++i) raw[i] = 0x20u;
    put_le16(raw, 100, THING_NONE);
    put_le16(raw, 102, THING_NONE);
    put_le16(raw, 120, THING_ENDOFLIST);
    put_le16(raw, 122, (unsigned short)weapon_type);
    put_le16(raw, 140, THING_ENDOFLIST);
    put_le16(raw, 142, 29u);
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 3;
    profile.party_y = 0;
    profile.party_dir = 1;
    profile.game_time = 100u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1u;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.leader_index = 0;
    champion = &profile.party_state.Champions[0];
    champion->CurrentHealth = champion->MaximumHealth = 100;
    champion->CurrentStamina = champion->MaximumStamina = 1000;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i)
        champion->Statistics[i][0] = champion->Statistics[i][1] = 50;
    champion->SkillExperienceValid = 1;
    for (i = 0; i < CSB_V1_FULL_SKILL_COUNT; ++i)
        champion->SkillExperience[i] = 600;
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) champion->Slots[i] = THING_NONE;
    champion->Slots[CSB_V1_SLOT_ACTION_HAND] = weapon;
    profile.party_state.LeaderHandThing = apple;
    if (!csb_v1_runtime_throw_cursor_hand_pc34(
            &profile, 0, apple, 0, &restored, &slot) || slot < 0 ||
        champion->Slots[CSB_V1_SLOT_ACTION_HAND] != weapon) return -1;
    return profile.projectiles.entries[slot].stepEnergy;
}

int main(void)
{
    const int dagger = thrown_step_energy(8);      /* skill 2 */
    const int firestaff = thrown_step_energy(7);   /* 3: F0303 adds one */
    const int complete = thrown_step_energy(45);   /* 4: F0303 adds two */
    const int ok = dagger == 9 && firestaff == 8 && complete == 7;

    printf("csb F0328 cursor throw: %d %d %d %s\n",
           dagger, firestaff, complete, ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
