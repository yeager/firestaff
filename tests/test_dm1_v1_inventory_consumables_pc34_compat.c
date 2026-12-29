#include "dm1_v1_inventory_consumables_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int expect_int(const char* label, int got, int want)
{
    if (got != want) {
        printf("FAIL %s got=%d want=%d\n", label, got, want);
        return 0;
    }
    printf("ok %s=%d\n", label, got);
    return 1;
}

static int expect_contains(const char* label, const char* text, const char* needle)
{
    if (!text || !needle || !strstr(text, needle)) {
        printf("FAIL %s missing '%s'\n", label, needle ? needle : "(null)");
        return 0;
    }
    printf("ok %s contains '%s'\n", label, needle);
    return 1;
}

static DM1ConsumableChampionPc34 base_champion(void)
{
    DM1ConsumableChampionPc34 c;
    memset(&c, 0, sizeof(c));
    c.statistic[DM1_CONSUMABLE_STAT_STRENGTH] = 30;
    c.statistic[DM1_CONSUMABLE_STAT_DEXTERITY] = 31;
    c.statistic[DM1_CONSUMABLE_STAT_WISDOM] = 32;
    c.statistic[DM1_CONSUMABLE_STAT_VITALITY] = 33;
    c.currentHealth = 40;
    c.maximumHealth = 100;
    c.currentStamina = 50;
    c.maximumStamina = 120;
    c.currentMana = 80;
    c.maximumMana = 100;
    c.food = 1000;
    c.water = 1000;
    c.wounds = 0x00F0u;
    c.poisonDose = 12;
    return c;
}

int main(void)
{
    int ok = 1;
    DM1ConsumableChampionPc34 c;
    DM1ConsumableResultPc34 r;
    const uint16_t viMasks[] = { 0xFF0Fu };
    DM1_SoundSystem soundSystem;
    DM1ConsumableMouthAnimationFramePc34 mouthFrames[DM1_CONSUMABLE_MOUTH_ANIMATION_FRAME_COUNT_PC34];

    printf("probe=dm1_v1_inventory_consumables_pc34_compat\n");
    printf("sourceEvidence=%s\n", dm1_inventory_consumables_source_evidence_pc34());
    ok &= expect_contains("source evidence F0349 mouth gate",
                          dm1_inventory_consumables_source_evidence_pc34(),
                          "PANEL.C:1824-1844");
    ok &= expect_contains("source evidence water flask conversion",
                          dm1_inventory_consumables_source_evidence_pc34(),
                          "PANEL.C:1850-1917");
    ok &= expect_contains("source evidence food table",
                          dm1_inventory_consumables_source_evidence_pc34(),
                          "DUNGEON.C:428-436");
    ok &= expect_contains("source evidence Atari F0348 variants",
                          dm1_inventory_consumables_source_evidence_pc34(),
                          "S1.1 uses strict 120/180 thresholds and cap 250");
    ok &= expect_int("Atari ST 1.0a graphics profile",
                     dm1_inventory_statistic_rules_for_graphics_md5_pc34(
                         "b3cfd84e44cdf07ce2eeba47e87f772b"),
                     DM1_CONSUMABLE_STAT_RULES_ATARI_ST_10);
    ok &= expect_int("Atari ST 1.0b graphics profile",
                     dm1_inventory_statistic_rules_for_graphics_md5_pc34(
                         "7eee396993745e8af212f44d75ff6c1a"),
                     DM1_CONSUMABLE_STAT_RULES_ATARI_ST_10);
    ok &= expect_int("Atari ST 1.1 graphics profile",
                     dm1_inventory_statistic_rules_for_graphics_md5_pc34(
                         "5095a13692702235d2e74f6b2b1367a9"),
                     DM1_CONSUMABLE_STAT_RULES_ATARI_ST_11);
    ok &= expect_int("Atari ST 1.2 graphics profile",
                     dm1_inventory_statistic_rules_for_graphics_md5_pc34(
                         "9ce2eaf7a9e78620e3f17594437caffa"),
                     DM1_CONSUMABLE_STAT_RULES_PC34_PLUS);
    {
        /* ReDMCSB PANEL.C:1703-1738 selects MEDIA240 for these supported
         * FM Towns, PC, Atari, Amiga, Apple IIGS, PC-98 and X68000 media
         * identities. Check each identity independently so a newly
         * supported platform cannot silently use an Atari-era rule. */
        static const char *const media240_graphics_md5[] = {
            "c10c512f63461ebe79b5ac365115b61b", /* FM Towns English */
            "edf47d7da5de8184604d6d80477ef01f", /* FM Towns Japanese */
            "fa6b1aa29e191418713bf2cda93d962e", /* PC 3.4 English */
            "f934d97e43e1ba6e5159839acbcd0611", /* PC 3.4 Multilanguage */
            "9ce2eaf7a9e78620e3f17594437caffa", /* Atari ST 1.2 English */
            "2bdc5f431f84c0ece738f54dbd787c3b", /* Atari ST 1.2 German */
            "0d7af44dd14f383464288abdcec76afc", /* Atari ST 1.3 French */
            "6a2f135b53c2220f0251fa103e2a6e7e", /* Amiga 2.0 English */
            "dd373954b3fb127db7387946131ea322", /* Amiga 2.0 French */
            "0679e39da9dcc2e855cb33c6c64ddcb5", /* Amiga 2.0/2.2 German */
            "b35931b55db649a1bd2d415b61b29801", /* Amiga 2.1/2.2 English */
            "7f9458e4a3972d06e649a6fa85a7f34b", /* Amiga 3.6 Multi */
            "491ca939f9abb33ceeb26619b841fe91", /* Amiga demo / G14ED */
            "1045a36952e64eb2bc7b4c7b2965b112", /* Apple IIGS */
            "eaec2131541573658da99c13865c2e67", /* PC-98 2.0a */
            "3e3b9b1800c67b4ce850e087813c325d", /* PC-98 2.0b */
            "fe08a97c64766614b71164fa06eda545"  /* X68000 */
        };
        for (size_t i = 0; i < sizeof(media240_graphics_md5) /
                                sizeof(media240_graphics_md5[0]); ++i) {
            ok &= expect_int("MEDIA240 edition uses 120/150 and cap 170",
                             dm1_inventory_statistic_rules_for_graphics_md5_pc34(
                                 media240_graphics_md5[i]),
                             DM1_CONSUMABLE_STAT_RULES_PC34_PLUS);
        }
    }

    ok &= expect_int("apple amount", dm1_inventory_food_amount_from_icon_pc34(168), 500);
    ok &= expect_int("dragon steak amount", dm1_inventory_food_amount_from_icon_pc34(175), 1400);
    ok &= expect_int("junk type 29 icon", dm1_inventory_junk_food_icon_from_type_pc34(29), 168);
    ok &= expect_int("junk type 36 icon", dm1_inventory_junk_food_icon_from_type_pc34(36), 175);

    /* F0349:1922-1927 clamps both vitals after any successful mouth use,
     * including food and charged waterskins. Failed uses leave them alone. */
    c = base_champion();
    c.currentHealth = 105;
    c.currentStamina = 125;
    ok &= expect_int("empty waterskin rejected",
                     dm1_inventory_consume_water_junk_pc34(&c, 9, 0, &r), 0);
    ok &= expect_int("rejected use preserves health", c.currentHealth, 105);
    ok &= expect_int("rejected use preserves stamina", c.currentStamina, 125);
    ok &= expect_int("charged waterskin accepted",
                     dm1_inventory_consume_water_junk_pc34(&c, 9, 1, &r), 1);
    ok &= expect_int("water clamps health", c.currentHealth, 100);
    ok &= expect_int("water clamps stamina", c.currentStamina, 120);
    c.currentHealth = 105;
    c.currentStamina = 125;
    ok &= expect_int("food accepted",
                     dm1_inventory_consume_food_junk_pc34(&c, 168, &r), 1);
    ok &= expect_int("food clamps health", c.currentHealth, 100);
    ok &= expect_int("food clamps stamina", c.currentStamina, 120);

    c = base_champion();
    ok &= expect_int("eat cheese", dm1_inventory_consume_food_junk_pc34(&c, 171, &r), 1);
    ok &= expect_int("cheese food cap", c.food, 1820);
    ok &= expect_int("food removes leader hand", r.removeLeaderHandObject, 1);
    ok &= expect_int("food mouth animation count",
                     dm1_inventory_consumables_mouth_animation_pc34(&r, mouthFrames,
                                                                    DM1_CONSUMABLE_MOUTH_ANIMATION_FRAME_COUNT_PC34),
                     4);
    ok &= expect_int("food mouth frame 0 icon", mouthFrames[0].iconIndex, 206);
    ok &= expect_int("food mouth frame 1 icon", mouthFrames[1].iconIndex, 205);
    ok &= expect_int("food mouth frame 2 icon", mouthFrames[2].iconIndex, 206);
    ok &= expect_int("food mouth frame 3 icon", mouthFrames[3].iconIndex, 205);
    ok &= expect_int("food mouth frame delay", mouthFrames[0].delayTicks, 8);

    c = base_champion();
    c.food = 1800;
    DM1_Sound_Init(&soundSystem);
    DM1_Sound_SetPartyPosition(&soundSystem, 4, 6, 0, 0);
    ok &= expect_int("eat dragon steak for sound route",
                     dm1_inventory_consume_food_junk_pc34(&c, 175, &r), 1);
    ok &= expect_int("food swallow sound flag", r.playSwallowSound, 1);
    ok &= expect_int("food swallow sound routed",
                     dm1_inventory_consumables_route_swallow_sound_pc34(&r, &soundSystem, 4, 6), 1);
    ok &= expect_int("food swallow sound index", soundSystem.lastPlayedSoundIndex, DM1_SND_SWALLOW);
    ok &= expect_int("food swallow sound request count", soundSystem.totalSoundRequests, 1);
    ok &= expect_int("food swallow sound played count", soundSystem.totalSoundsPlayed, 1);

    ok &= expect_int("eat dragon steak", dm1_inventory_consume_food_junk_pc34(&c, 175, &r), 1);
    ok &= expect_int("dragon steak caps at 2048", c.food, 2048);

    c = base_champion();
    ok &= expect_int("drink waterskin", dm1_inventory_consume_water_junk_pc34(&c, 9, 3, &r), 1);
    ok &= expect_int("waterskin water amount", c.water, 1800);
    ok &= expect_int("waterskin charge decremented", r.chargeCountAfter, 2);
    ok &= expect_int("waterskin swallow sound flag", r.playSwallowSound, 1);
    ok &= expect_int("waterskin stays in hand", r.removeLeaderHandObject, 0);
    ok &= expect_int("waterskin no mouth animation",
                     dm1_inventory_consumables_mouth_animation_pc34(&r, mouthFrames,
                                                                    DM1_CONSUMABLE_MOUTH_ANIMATION_FRAME_COUNT_PC34),
                     0);

    c = base_champion();
    c.water = 1801;
    ok &= expect_int("waterskin capped drink",
                     dm1_inventory_consume_water_junk_pc34(&c, 9, 1, &r), 1);
    ok &= expect_int("waterskin drink caps at 2048", c.water, 2048);
    ok &= expect_int("waterskin last charge spent", r.chargeCountAfter, 0);
    ok &= expect_int("waterskin result kind", r.kind, DM1_CONSUMABLE_RESULT_WATER_JUNK);
    ok &= expect_contains("waterskin result source evidence", r.evidence,
                          "PANEL.C:1824-1844");

    c = base_champion();
    ok &= expect_int("empty waterskin no consume", dm1_inventory_consume_water_junk_pc34(&c, 9, 0, &r), 0);
    ok &= expect_int("empty waterskin water unchanged", c.water, 1000);
    DM1_Sound_Init(&soundSystem);
    ok &= expect_int("empty waterskin no swallow route",
                     dm1_inventory_consumables_route_swallow_sound_pc34(&r, &soundSystem, 0, 0), 0);

    c = base_champion();
    {
        const int starts[] = {120,121,150,151,169,170};
        const int expected[] = {132,128,157,155,170,170};
        const int expectedKu[] = {127,125,154,153,170,170};
        const int stats[] = {DM1_CONSUMABLE_STAT_DEXTERITY, DM1_CONSUMABLE_STAT_STRENGTH,
                             DM1_CONSUMABLE_STAT_WISDOM, DM1_CONSUMABLE_STAT_VITALITY};
        for (int potion = 6; potion <= 9; ++potion) {
            for (int v = 0; v < 6; ++v) {
                DM1ConsumableChampionPc34 high = base_champion();
                high.statistic[stats[potion - 6]] = (int16_t)starts[v];
                ok &= expect_int("stat potion accepted", dm1_inventory_consume_potion_pc34(&high, potion, 100, 0, 0, &r), 1);
                ok &= expect_int("F0348 diminishing gain/cap", high.statistic[stats[potion - 6]],
                                 potion == 7 ? expectedKu[v] : expected[v]);
            }
        }
    }
    {
        DM1ConsumableChampionPc34 early = base_champion();
        early.statisticRules = DM1_CONSUMABLE_STAT_RULES_ATARI_ST_10;
        early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY] = 249;
        ok &= expect_int("S1.0 ROS potion accepted",
                         dm1_inventory_consume_potion_pc34(&early, 6, 100, 0, 0, &r), 1);
        ok &= expect_int("S1.0 F0348 caps the full positive delta at 255",
                         early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY], 255);

        early = base_champion();
        early.statisticRules = DM1_CONSUMABLE_STAT_RULES_ATARI_ST_11;
        early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY] = 180;
        ok &= expect_int("S1.1 ROS potion accepted",
                         dm1_inventory_consume_potion_pc34(&early, 6, 100, 0, 0, &r), 1);
        ok &= expect_int("S1.1 F0348 second threshold is greater than 180",
                         early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY], 187);
        early.statisticRules = DM1_CONSUMABLE_STAT_RULES_ATARI_ST_11;
        early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY] = 181;
        ok &= expect_int("S1.1 ROS potion above threshold accepted",
                         dm1_inventory_consume_potion_pc34(&early, 6, 100, 0, 0, &r), 1);
        ok &= expect_int("S1.1 F0348 applies 120/180 thresholds and cap 250",
                         early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY], 185);
        early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY] = 249;
        ok &= expect_int("S1.1 ROS potion at cap accepted",
                         dm1_inventory_consume_potion_pc34(&early, 6, 100, 0, 0, &r), 1);
        ok &= expect_int("S1.1 F0348 caps at 250",
                         early.statistic[DM1_CONSUMABLE_STAT_DEXTERITY], 250);
    }
    ok &= expect_int("ROS potion", dm1_inventory_consume_potion_pc34(&c, 6, 80, 0, 0, &r), 1);
    ok &= expect_int("ROS dexterity delta", c.statistic[DM1_CONSUMABLE_STAT_DEXTERITY], 42);
    ok &= expect_int("potion type becomes empty flask", r.potionTypeAfter, 20);
    ok &= expect_int("potion power preserved", r.potionPowerAfter, 80);

    c = base_champion();
    ok &= expect_int("KU potion", dm1_inventory_consume_potion_pc34(&c, 7, 105, 0, 0, &r), 1);
    ok &= expect_int("KU strength delta", c.statistic[DM1_CONSUMABLE_STAT_STRENGTH], 38);

    c = base_champion();
    ok &= expect_int("DANE potion", dm1_inventory_consume_potion_pc34(&c, 8, 50, 0, 0, &r), 1);
    ok &= expect_int("DANE wisdom delta", c.statistic[DM1_CONSUMABLE_STAT_WISDOM], 42);

    c = base_champion();
    ok &= expect_int("NETA potion", dm1_inventory_consume_potion_pc34(&c, 9, 50, 0, 0, &r), 1);
    ok &= expect_int("NETA vitality delta", c.statistic[DM1_CONSUMABLE_STAT_VITALITY], 43);

    c = base_champion();
    ok &= expect_int("antivenin", dm1_inventory_consume_potion_pc34(&c, 10, 80, 0, 0, &r), 1);
    ok &= expect_int("antivenin clears poison", c.poisonDose, 0);

    c = base_champion();
    ok &= expect_int("MON potion", dm1_inventory_consume_potion_pc34(&c, 11, 80, 0, 0, &r), 1);
    ok &= expect_int("MON stamina restored", c.currentStamina, 74);

    c = base_champion();
    ok &= expect_int("YA potion", dm1_inventory_consume_potion_pc34(&c, 12, 50, 0, 0, &r), 1);
    ok &= expect_int("YA shield", c.shieldDefense, 15);
    ok &= expect_int("YA event type", r.eventType, 72);
    ok &= expect_int("YA event delay", r.eventDelay, 225);

    c = base_champion();
    ok &= expect_int("EE potion", dm1_inventory_consume_potion_pc34(&c, 13, 100, 0, 0, &r), 1);
    ok &= expect_int("EE mana restored", c.currentMana, 96);

    c = base_champion();
    ok &= expect_int("VI potion", dm1_inventory_consume_potion_pc34(&c, 14, 84, viMasks, 1, &r), 1);
    ok &= expect_int("VI health restored", c.currentHealth, 60);
    ok &= expect_int("VI wound mask applied", c.wounds, 0);

    c = base_champion();
    c.wounds = 0x003Fu;
    {
        const uint16_t retryMasks[] = { 0xFFFFu, 0xFFFFu, 0xFFDFu };
        ok &= expect_int("VI first try uses power/42 masks",
                         dm1_inventory_consume_potion_pc34(&c, 14, 84, retryMasks, 3, &r), 1);
        ok &= expect_int("VI retry resets to one random mask", c.wounds, 0x001Fu);
    }

    c = base_champion();
    c.wounds = 0x003Fu;
    {
        const uint16_t noHealMasks[] = {
            0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu,
            0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu,
            0xFFFFu
        };
        ok &= expect_int("VI stops after ten wound-mask tries",
                         dm1_inventory_consume_potion_pc34(&c, 14, 42, noHealMasks, 11, &r), 1);
        ok &= expect_int("VI unchanged after ten failed masks", c.wounds, 0x003F);
    }

    c = base_champion();
    ok &= expect_int("unknown potion still consumed", dm1_inventory_consume_potion_pc34(&c, 99, 80, 0, 0, &r), 1);
    ok &= expect_int("unknown potion leaves strength", c.statistic[DM1_CONSUMABLE_STAT_STRENGTH], 30);
    ok &= expect_int("unknown potion becomes empty flask", r.potionTypeAfter, 20);
    ok &= expect_int("unknown potion power preserved", r.potionPowerAfter, 80);

    c = base_champion();
    c.water = 400;
    ok &= expect_int("water flask potion", dm1_inventory_consume_potion_pc34(&c, 15, 123, 0, 0, &r), 1);
    ok &= expect_int("water flask adds 1600", c.water, 2000);
    ok &= expect_int("water flask result kind", r.kind, DM1_CONSUMABLE_RESULT_POTION);
    ok &= expect_int("water flask becomes empty flask", r.potionTypeAfter, 20);
    ok &= expect_int("water flask power preserved", r.potionPowerAfter, 123);
    ok &= expect_contains("water flask result source evidence", r.evidence,
                          "PANEL.C:1850-1917");
    DM1_Sound_Init(&soundSystem);
    DM1_Sound_SetPartyPosition(&soundSystem, 7, 8, 0, 0);
    ok &= expect_int("potion swallow sound routed",
                     dm1_inventory_consumables_route_swallow_sound_pc34(&r, &soundSystem, 7, 8), 1);
    ok &= expect_int("potion swallow sound flag", r.playSwallowSound, 1);
    ok &= expect_int("potion swallow sound index", soundSystem.lastPlayedSoundIndex, DM1_SND_SWALLOW);
    ok &= expect_int("potion swallow sound played count", soundSystem.totalSoundsPlayed, 1);
    ok &= expect_int("potion no mouth animation",
                     dm1_inventory_consumables_mouth_animation_pc34(&r, mouthFrames,
                                                                    DM1_CONSUMABLE_MOUTH_ANIMATION_FRAME_COUNT_PC34),
                     0);

    printf("inventoryConsumablesInvariantOk=%d\n", ok ? 1 : 0);
    return ok ? 0 : 1;
}
