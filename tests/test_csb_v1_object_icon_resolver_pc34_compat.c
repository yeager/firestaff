/*
 * CSB V1 object-icon resolver contract.
 *
 * Pins the first CSB-owned object icon binding used by M11 leader-hand
 * rendering.  The resolver must read CSB dungeon thing records and follow
 * ReDMCSB DUNGEON.C F0141 + OBJECT.C F0033 instead of falling back to the
 * DM1 M11 world thing arrays.
 */

#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_boot.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int g_failures = 0;

static void check_int(const char *label, int got, int expected)
{
    if (got != expected) {
        fprintf(stderr, "FAIL: %s got=%d expected=%d\n",
                label, got, expected);
        ++g_failures;
    }
}

static void check_str(const char *label, const char *got, const char *expected)
{
    if (!got || strcmp(got, expected) != 0) {
        fprintf(stderr, "FAIL: %s got=%s expected=%s\n",
                label, got ? got : "(null)", expected);
        ++g_failures;
    }
}

static void write_u16(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)(value & 0xffu);
    p[1] = (unsigned char)((value >> 8) & 0xffu);
}

static size_t append_m564_name(unsigned char *dst,
                               size_t offset,
                               size_t cap,
                               const char *name)
{
    size_t i;

    if (!dst || !name || cap == 0U) return offset;
    for (i = 0U; name[i] != '\0'; ++i) {
        if (offset >= cap) return offset;
        dst[offset++] = (unsigned char)name[i];
    }
    if (offset > 0U) {
        dst[offset - 1U] = (unsigned char)(dst[offset - 1U] | 0x80U);
    } else if (offset < cap) {
        dst[offset++] = 0x80U;
    }
    return offset;
}

static size_t make_m564_names(unsigned char *dst,
                              size_t cap,
                              const char *icon7_name,
                              const char *icon32_name)
{
    size_t offset = 0U;
    int i;

    for (i = 0; i < CSB_V1_OBJECT_NAME_COUNT; ++i) {
        const char *name = "X";
        if (i == 7) {
            name = icon7_name;
        } else if (i == 32) {
            name = icon32_name;
        }
        offset = append_m564_name(dst, offset, cap, name);
    }
    return offset;
}

static void init_dungeon(CSB_V1_DungeonData *dungeon,
                         unsigned char *raw,
                         size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->thing_type_counts[THING_TYPE_WEAPON] = 2;
    dungeon->thing_type_counts[THING_TYPE_SCROLL] = 2;
    dungeon->thing_type_counts[THING_TYPE_JUNK] = 1;
    dungeon->thing_type_counts[THING_TYPE_ARMOUR] = 1;
    dungeon->thing_data_bases[THING_TYPE_WEAPON] = 0;
    dungeon->thing_data_bases[THING_TYPE_SCROLL] = 16;
    dungeon->thing_data_bases[THING_TYPE_JUNK] = 32;
    dungeon->thing_data_bases[THING_TYPE_ARMOUR] = 40;
}

static void test_f0337_partial_torch_order(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[64];
    /* Source order is action then ready for each champion. After F0338
     * these become 2,5,5,5,3,4,0,3. F0337's four passes leave 2 in
     * position five: 40 + 20 + 10 + 4 + 0 = 74, palette 2. */
    static const unsigned char before[8] = {3, 6, 6, 6, 4, 5, 0, 4};
    csb_v1_runtime_init(&profile, NULL);
    init_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 8;
    dungeon.level_count = 1;
    dungeon.map_difficulty[0] = 1;
    profile.current_level = 0;
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 4;
    profile.champion_count = 4;
    for (int i = 0; i < 8; ++i) {
        uint16_t thing = (uint16_t)((THING_TYPE_WEAPON << 10) | i);
        int slot = (i & 1) ? CSB_V1_SLOT_READY_HAND : CSB_V1_SLOT_ACTION_HAND;
        write_u16(raw + 4 * i + 2, (uint16_t)(2u | ((unsigned)before[i] << 10)));
        profile.party_state.Champions[i / 2].Slots[slot] = thing;
    }
    profile.game_time = 511u;
    check_int("F0337 partial-sort boundary", csb_v1_runtime_tick_v1(&profile), 1);
    check_int("F0337 uses first remaining fifth torch", profile.dungeon_view_palette_index, 2);
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
}

static void test_f0338_held_torch_decay(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[64];
    const uint16_t torch0 = (uint16_t)(THING_TYPE_WEAPON << 10);
    const uint16_t torch1 = (uint16_t)(torch0 | 1u);
    const uint16_t torch2 = (uint16_t)(torch0 | 2u);
    csb_v1_runtime_init(&profile, NULL);
    init_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 3;
    write_u16(raw + 2, 2u | 0x0080u | 0x8000u | (1u << 10));
    write_u16(raw + 6, 2u | 0x0080u | 0x8000u | (8u << 10));
    write_u16(raw + 10, 2u | 0x0080u | 0x8000u | (2u << 10));
    dungeon.level_count = 1;
    dungeon.map_difficulty[0] = 1;
    profile.current_level = 0;
    profile.dungeon_view_palette_index = 5;
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 2;
    profile.champion_count = 2;
    profile.party_state.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] = torch1;
    profile.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] = torch0;
    profile.party_state.Champions[1].Slots[CSB_V1_SLOT_READY_HAND] = torch2;
    check_int("F0338 candidate ordinal", csb_v1_runtime_set_candidate_champion_ordinal(&profile, 2), 0);
    profile.game_time = 510u;
    check_int("F0338 tick before boundary", csb_v1_runtime_tick_v1(&profile), 1);
    check_int("F0338 waits for 512", (raw[3] >> 2) & 15, 1);
    check_int("F0338 boundary tick", csb_v1_runtime_tick_v1(&profile), 1);
    /* F0337 includes the candidate's unchanged charge 2. Charges 7,2,0
     * contribute 51 + 6 = 57, selecting palette row 2. */
    check_int("F0338 refreshes F0337 palette immediately",
              profile.dungeon_view_palette_index, 2);
    check_int("F0338 depleted charge", (raw[3] >> 2) & 15, 0);
    check_int("F0338 clears discard protection", raw[2] & 0x80, 0);
    check_int("F0338 keeps lit flag", raw[3] & 0x80, 0x80);
    check_int("F0338 drains other hand", (raw[7] >> 2) & 15, 7);
    check_int("F0338 skips candidate", (raw[11] >> 2) & 15, 2);
    dungeon.map_difficulty[0] = 0;
    profile.dungeon_view_palette_index = 5;
    profile.game_time = 1023u;
    check_int("F0338 next boundary", csb_v1_runtime_tick_v1(&profile), 1);
    check_int("F0337 difficulty zero selects brightest palette",
              profile.dungeon_view_palette_index, 0);
    /* With no charged party-hand torches, F0338 does not call F0337. */
    raw[7] &= (unsigned char)~0x3cu;
    profile.dungeon_view_palette_index = 4;
    profile.game_time = 1535u;
    check_int("F0338 empty boundary", csb_v1_runtime_tick_v1(&profile), 1);
    check_int("F0338 unchanged charges do not refresh palette",
              profile.dungeon_view_palette_index, 4);
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
}

int main(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[64];
    uint16_t dagger = (uint16_t)((THING_TYPE_WEAPON << 10) | 0u);
    uint16_t lit_torch = (uint16_t)((THING_TYPE_WEAPON << 10) | 1u);
    uint16_t scroll_open = (uint16_t)((THING_TYPE_SCROLL << 10) | 0u);
    uint16_t scroll_closed = (uint16_t)((THING_TYPE_SCROLL << 10) | 1u);
    uint16_t compass = (uint16_t)((THING_TYPE_JUNK << 10) | 0u);
    uint16_t boot_of_speed = (uint16_t)((THING_TYPE_ARMOUR << 10) | 0u);

    memset(&profile, 0, sizeof(profile));
    init_dungeon(&dungeon, raw, sizeof(raw));
    profile.dungeon_handle = &dungeon;
    profile.party_dir = 2;

    write_u16(raw + 0, THING_ENDOFLIST);
    write_u16(raw + 2, 8u);                         /* C08 dagger */
    write_u16(raw + 4, THING_ENDOFLIST);
    write_u16(raw + 6, 2u | (8u << 10) | 0x8000u);  /* lit torch, charge 8 */
    write_u16(raw + 16, THING_ENDOFLIST);
    write_u16(raw + 18, 0u);                        /* open scroll */
    write_u16(raw + 20, THING_ENDOFLIST);
    write_u16(raw + 22, 1u << 10);                  /* closed scroll */
    write_u16(raw + 32, THING_ENDOFLIST);
    write_u16(raw + 34, 0u);                        /* compass */
    write_u16(raw + 40, THING_ENDOFLIST);
    write_u16(raw + 42, 56u);                       /* object info 125 -> icon 194 */

    check_int("dagger icon", csb_v1_runtime_object_icon_index(&profile, dagger), 32);
    check_int("lit torch charge icon", csb_v1_runtime_object_icon_index(&profile, lit_torch), 7);
    check_int("open scroll icon", csb_v1_runtime_object_icon_index(&profile, scroll_open), 30);
    check_int("closed scroll icon", csb_v1_runtime_object_icon_index(&profile, scroll_closed), 31);
    check_int("compass follows party direction", csb_v1_runtime_object_icon_index(&profile, compass), 2);
    check_int("Boot of Speed icon", csb_v1_runtime_object_icon_index(&profile, boot_of_speed), 194);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].CurrentStamina = 100;
    profile.party_state.Champions[0].MaximumStamina = 100;
    profile.party_state.Champions[0].Slots[CSB_V1_SLOT_FEET] = boot_of_speed;
    check_int("Boot of Speed reduces runtime F0310",
              (int)csb_v1_runtime_champion_movement_ticks_pc34_compat(&profile, 0), 1);
    check_int("empty thing has no icon", csb_v1_runtime_object_icon_index(&profile, THING_NONE), -1);
    check_int("out-of-range thing has no icon",
              csb_v1_runtime_object_icon_index(
                  &profile,
                  (uint16_t)((THING_TYPE_WEAPON << 10) | 31u)),
              -1);
    check_int("dagger action set",
              csb_v1_runtime_object_action_set_index(&profile, dagger),
              12);
    check_int("lit torch action set",
              csb_v1_runtime_object_action_set_index(&profile, lit_torch),
              5);
    check_int("scroll has no action set",
              csb_v1_runtime_object_action_set_index(&profile, scroll_open),
              0);
    check_int("compass has no action set",
              csb_v1_runtime_object_action_set_index(&profile, compass),
              0);
    check_int("empty thing has no action set",
              csb_v1_runtime_object_action_set_index(&profile, THING_NONE),
              0);
    check_int("dagger allowed slots",
              csb_v1_runtime_object_allowed_slots(&profile, dagger),
              0x05c0);
    check_int("empty thing has no allowed slots",
              csb_v1_runtime_object_allowed_slots(&profile, THING_NONE),
              0);

    {
        CSB_V1_BootProfile boot;
        char name[32];

        memset(&boot, 0, sizeof(boot));
        boot.runtime = profile;
        check_int("boot-profile dagger icon",
                  csb_v1_runtime_object_icon_index_from_boot_profile_pc34(
                      &boot, dagger),
                  32);
        check_int("boot-profile dagger action set",
                  csb_v1_runtime_object_action_set_index_from_boot_profile_pc34(
                      &boot, dagger),
                  12);
        check_int("boot-profile dagger allowed slots",
                  csb_v1_runtime_object_allowed_slots_from_boot_profile_pc34(
                      &boot, dagger),
                  0x05c0);
        memset(name, 0, sizeof(name));
        check_int("boot-profile dagger has CSB-owned name",
                  csb_v1_runtime_object_name_from_boot_profile_pc34(
                      &boot, dagger, name, sizeof(name)),
                  1);
        check_str("boot-profile dagger name", name, "DAGGER");
        boot.runtime.party_state_valid = 1;
        boot.runtime.party_state.ChampionCount = 1;
        boot.runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
            lit_torch;
        boot.runtime.party_state.Champions[0].CurrentHealth = 10;
        boot.runtime.party_state.Champions[0].CurrentStamina = 20;
        boot.runtime.party_state.Champions[0].CurrentMana = 30;
        boot.runtime.party_state.LeaderHandThing = THING_NONE;
        check_int("boot-profile inventory slot write",
                  csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                      &boot,
                      0,
                      CSB_V1_SLOT_ACTION_HAND,
                      dagger),
                  1);
        check_int("boot-profile inventory slot stored",
                  boot.runtime.party_state.Champions[0]
                      .Slots[CSB_V1_SLOT_ACTION_HAND],
                  dagger);
        check_int("boot-profile leader hand write",
                  csb_v1_runtime_write_leader_hand_from_boot_profile_pc34(
                      &boot,
                      lit_torch),
                  1);
        check_int("boot-profile leader hand stored",
                  boot.runtime.party_state.LeaderHandThing,
                  lit_torch);
        check_int("boot-profile vitals write",
                  csb_v1_runtime_write_champion_vitals_from_boot_profile_pc34(
                      &boot,
                      0,
                      77,
                      66,
                      55),
                  1);
        check_int("boot-profile health stored",
                  boot.runtime.party_state.Champions[0].CurrentHealth,
                  77);
        check_int("boot-profile stamina stored",
                  boot.runtime.party_state.Champions[0].CurrentStamina,
                  66);
        check_int("boot-profile mana stored",
                  boot.runtime.party_state.Champions[0].CurrentMana,
                  55);

        memset(name, 0, sizeof(name));
        check_int("dagger has CSB-owned name",
                  csb_v1_runtime_object_name(&profile, dagger, name, sizeof(name)),
                  1);
        check_str("dagger name", name, "DAGGER");
        memset(name, 0, sizeof(name));
        check_int("lit torch has CSB-owned name",
                  csb_v1_runtime_object_name(&profile, lit_torch, name, sizeof(name)),
                  1);
        check_str("lit torch name", name, "TORCH");
        memset(name, 0, sizeof(name));
        check_int("closed scroll has CSB-owned name",
                  csb_v1_runtime_object_name(&profile, scroll_closed, name, sizeof(name)),
                  1);
        check_str("closed scroll name", name, "SCROLL");
        memset(name, 0, sizeof(name));
        check_int("invalid thing has no CSB name",
                  csb_v1_runtime_object_name(&profile, THING_NONE, name, sizeof(name)),
                  0);
        check_str("invalid thing leaves name blank", name, "");
    }

    {
        unsigned char object_names[4096];
        size_t object_names_size;
        char name[32];

        memset(object_names, 0, sizeof(object_names));
        object_names_size = make_m564_names(object_names,
                                            sizeof(object_names),
                                            "SOURCE TORCH",
                                            "SOURCE DAGGER");
        check_int("M564 object names load",
                  csb_v1_runtime_load_object_names_m564(
                      &profile,
                      object_names,
                      object_names_size),
                  1);

        memset(name, 0, sizeof(name));
        check_int("M564 dagger has icon-indexed name",
                  csb_v1_runtime_object_name(&profile, dagger, name, sizeof(name)),
                  1);
        check_str("M564 dagger name", name, "SOURCE DAGGER");

        /* Removing the torch from the action hand extinguishes it under
         * F0300. Restore the independent lit-name fixture for this check. */
        write_u16(raw + 6, 2u | (8u << 10) | 0x8000u);
        memset(name, 0, sizeof(name));
        check_int("M564 lit torch uses resolved icon name",
                  csb_v1_runtime_object_name(&profile, lit_torch, name, sizeof(name)),
                  1);
        check_str("M564 lit torch name", name, "SOURCE TORCH");

        check_int("truncated M564 object names reject",
                  csb_v1_runtime_load_object_names_m564(
                      &profile,
                      object_names,
                      object_names_size - 1U),
                  0);
        memset(name, 0, sizeof(name));
        check_int("fallback survives rejected M564 table",
                  csb_v1_runtime_object_name(&profile, dagger, name, sizeof(name)),
                  1);
        check_str("fallback after rejected M564 table", name, "DAGGER");
    }

    {
        uint8_t names[CSB_V1_OBJECT_NAME_COUNT * 4];
        size_t used = 0u;
        for (int i = 0; i < CSB_V1_OBJECT_NAME_COUNT; ++i) {
            names[used++] = 'N';
            names[used++] = 1u;
            names[used++] = (uint8_t)('A' + i % 4);
            names[used++] = 0u;
        }
        check_int("F31J M564 secondary names load",
            csb_v1_runtime_load_object_names_m564_f31j(&profile, names, used), 1);
        check_int("F31J G2230 requires every separator",
            profile.f31j_object_names_have_suffix, 1);
        check_int("F31J compass suffixes complete",
            profile.f31j_object_suffix_complete, 1);
        for (int i = 0; i < 4; ++i) {
            char expected[2] = {(char)('A' + i), 0};
            check_str("F31J compass secondary name",
                      profile.f31j_object_suffix[i], expected);
            check_str("F31J primary name remains separate", profile.object_names[i], "N");
        }
        check_str("F31J equipment suffix retained beyond compasses",
                  profile.f31j_object_suffix[CSB_V1_OBJECT_NAME_COUNT - 1],
                  ((CSB_V1_OBJECT_NAME_COUNT - 1) % 4 == 0) ? "A" :
                  ((CSB_V1_OBJECT_NAME_COUNT - 1) % 4 == 1) ? "B" :
                  ((CSB_V1_OBJECT_NAME_COUNT - 1) % 4 == 2) ? "C" : "D");
        names[used - 3u] = 0u;
        check_int("F31J missing final separator still loads",
            csb_v1_runtime_load_object_names_m564_f31j(&profile, names, used - 2u), 1);
        check_int("F31J missing separator clears G2230",
            profile.f31j_object_names_have_suffix, 0);
        check_int("F31J truncated table rejects",
            csb_v1_runtime_load_object_names_m564_f31j(&profile, names, used - 3u), 0);
        check_int("F31J rejected table clears G2230",
            profile.f31j_object_names_have_suffix, 0);
    }

    test_f0337_partial_torch_order();
    test_f0338_held_torch_decay();
    if (g_failures != 0) return 1;
    printf("PASS: csb_v1_object_icon_resolver_pc34_compat\n");
    return 0;
}
