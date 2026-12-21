#include "dm1_v1_fountain_interaction_pc34_compat.h"
#include "dm1_v1_inventory_consumables_pc34_compat.h"

#include <stdio.h>
#include <string.h>

/* ReDMCSB source lock for the round-trip fill→drink regression cases
 * appended to this file:
 *  - CLIKVIEW.C:419-422   empty-handed leader drink: champion Water = 2048,
 *                         plays C08_SOUND_SWALLOW (8) on the front-wall click.
 *  - CLIKVIEW.C:480-496   non-empty hand: junk water/waterskin charges = 3,
 *                         empty flask C195 → C15_POTION_WATER_FLASK
 *                         (icon 163, type 15), F0296_CHAMPION_DrawChangedObjectIcons,
 *                         Load += (new weight - old weight), then routes to
 *                         F0372 front-wall sensor touch.
 *  - PANEL.C:1832-1836    F0349_INVENTORY_ProcessCommand70_ClickOnMouth:
 *                         waterskin in hand with ChargeCount > 0 adds 800 to
 *                         Water (capped at 2048), decrements ChargeCount, keeps
 *                         the junk in the leader hand (RemoveObject = FALSE).
 *  - PANEL.C:1860-1945    F0349 potion branch: Water Flask (C15) adds 1600 to
 *                         Water (capped at 2048) and converts the potion to
 *                         C20_POTION_EMPTY_FLASK while preserving Power; plays
 *                         C08_SOUND_SWALLOW but does NOT remove the leader hand
 *                         object.
 *  - DEFS.H:68,1479,1481,1891-1892,1945,1950
 *                         sound 8 swallow, water flask type 15, empty flask
 *                         type 20, junk icons 8/9, potion icons 163/195.
 */

static int expect_int(const char* label, int actual, int expected) {
    if (actual != expected) {
        fprintf(stderr, "FAIL: %s got %d expected %d\n", label, actual, expected);
        return 0;
    }
    return 1;
}

static int expect_evidence(const char* evidence) {
    return evidence &&
           strstr(evidence, "CLIKVIEW.C:419-422") &&
           strstr(evidence, "CLIKVIEW.C:480-496") &&
           strstr(evidence, "DUNGEON.C:1350-1363");
}

int main(void) {
    int ok = 1;
    DM1_V1_ItemPc34 item;
    DM1_V1_FoodWaterStatePc34 foodWater;
    DM1V1FountainClickInputPc34Compat input;
    DM1V1FountainResultPc34Compat result;

    printf("probe=dm1_v1_fountain_interaction_pc34_compat\n");
    printf("sourceEvidence=%s\n", DM1V1_Fountain_GetSourceEvidencePc34Compat());

    /* Registered DM1 graphics identities from data_validator_m12.c.
     * F0377:419-423 MEDIA720 is independent of the Pc34 evaluator. */
    {
        static const struct {
            const char* md5;
            const char* label;
            int allowsDrink;
        } editions[] = {
            {"0679e39da9dcc2e855cb33c6c64ddcb5", "DM Amiga 2.0 and 2.2 German GRAPHICS.DAT", 0},
            {"6a2f135b53c2220f0251fa103e2a6e7e", "DM Amiga 2.0 English GRAPHICS.DAT", 0},
            {"dd373954b3fb127db7387946131ea322", "DM Amiga 2.0 French GRAPHICS.DAT", 0},
            {"b35931b55db649a1bd2d415b61b29801", "DM Amiga 2.1 and 2.2 English GRAPHICS.DAT", 0},
            {"7f9458e4a3972d06e649a6fa85a7f34b", "DM Amiga 3.6 Multilanguage GRAPHICS.DAT", 1},
            {"491ca939f9abb33ceeb26619b841fe91", "DM Amiga Demo English GRAPHICS.DAT", 0},
            {"1045a36952e64eb2bc7b4c7b2965b112", "DM Apple IIGS English GRAPHICS.GAME", 0},
            {"b3cfd84e44cdf07ce2eeba47e87f772b", "DM Atari ST 1.0 (1987-12-08) English GRAPHICS.DAT", 0},
            {"7eee396993745e8af212f44d75ff6c1a", "DM Atari ST 1.0 (1987-12-11) English GRAPHICS.DAT", 0},
            {"5095a13692702235d2e74f6b2b1367a9", "DM Atari ST 1.1 English GRAPHICS.DAT", 0},
            {"9ce2eaf7a9e78620e3f17594437caffa", "DM Atari ST 1.2 English GRAPHICS.DAT", 0},
            {"2bdc5f431f84c0ece738f54dbd787c3b", "DM Atari ST 1.2 German GRAPHICS.DAT", 0},
            {"0d7af44dd14f383464288abdcec76afc", "DM Atari ST 1.3 French GRAPHICS.DAT", 0},
            {"c10c512f63461ebe79b5ac365115b61b", "DM FM-Towns English GRAPHICS.DAT", 0},
            {"edf47d7da5de8184604d6d80477ef01f", "DM FM-Towns Japanese GRAPHICS.DAT", 0},
            {"fa6b1aa29e191418713bf2cda93d962e", "DM PC 3.4 English GRAPHICS.DAT", 1},
            {"f934d97e43e1ba6e5159839acbcd0611", "DM PC 3.4 Multilanguage GRAPHICS.DAT", 1},
            {"eaec2131541573658da99c13865c2e67", "DM PC-98 2.0a Japanese GRAPHICS.DAT", 0},
            {"3e3b9b1800c67b4ce850e087813c325d", "DM PC-98 2.0b Japanese GRAPHICS.DAT", 0},
            {"fe08a97c64766614b71164fa06eda545", "DM X68000 Japanese GRAPHICS.DAT", 0},
            {NULL, "null graphics identity", 0},
            {"", "empty graphics identity", 0},
            {"00000000000000000000000000000000", "unknown graphics identity", 0},
            {"FA6B1AA29E191418713BF2CDA93D962E", "noncanonical graphics identity", 0}
        };
        for (size_t i = 0; i < sizeof(editions) / sizeof(editions[0]); ++i)
            ok &= expect_int(editions[i].label,
                DM1V1_Fountain_AllowsBareHandDrinkForGraphicsMd5(editions[i].md5),
                editions[i].allowsDrink);
    }

    /* I34E C696 record 1033 and native graphic 330, as documented in
     * the production helper. Include points formerly missed by C05's
     * fixed rectangle and all four inclusive edges. */
    {
        static const struct { int x, y, hit; } points[] = {
            {64,36,1}, {159,91,1}, {64,91,1}, {159,36,1},
            {80,75,1}, {145,80,1}, {112,64,1},
            {63,64,0}, {160,64,0}, {112,35,0}, {112,92,0},
            {0,0,0}
        };
        for (size_t i = 0; i < sizeof(points)/sizeof(points[0]); ++i)
            ok &= expect_int("PC34 fountain C05 hit",
                DM1V1_Fountain_PointInFrontWallZonePc34Compat(points[i].x,
                    points[i].y), points[i].hit);
    }

    memset(&input, 0, sizeof(input));
    input.facingFountain = 1;
    input.leaderIndex = 0;
    input.leaderEmptyHanded = 1;
    ok &= DM1V1_Fountain_EvaluateFrontWallClickPc34Compat(input, &result);
    ok &= expect_int("empty hand drink action", result.action, DM1_V1_FOUNTAIN_ACTION_DRINK);
    ok &= expect_int("empty hand water max", result.championWaterAfter, DM1_V1_FOUNTAIN_WATER_MAX);
    ok &= expect_int("empty hand swallow sound", result.playSoundOrdinal, DM1_V1_FOUNTAIN_SWALLOW_SOUND);
    ok &= expect_int("empty hand still routes wall sensor", result.touchFrontWallSensor, 1);
    ok &= expect_evidence(result.sourceEvidence);

    input.leaderIndex = DM1_V1_FOUNTAIN_NO_LEADER;
    ok &= DM1V1_Fountain_EvaluateFrontWallClickPc34Compat(input, &result);
    ok &= expect_int("no leader no drink", result.action, DM1_V1_FOUNTAIN_ACTION_NONE);
    ok &= expect_int("no leader still routes wall sensor", result.touchFrontWallSensor, 1);

    memset(&item, 0, sizeof(item));
    item.itemType = DM1_V1_ICON_JUNK_WATERSKIN;
    item.charges = 0;
    item.weight = 2;
    ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&item, 1, 5, &result);
    ok &= expect_int("waterskin fill action", result.action, DM1_V1_FOUNTAIN_ACTION_FILL_JUNK_WATER);
    ok &= expect_int("waterskin icon unchanged", item.itemType, DM1_V1_ICON_JUNK_WATERSKIN);
    ok &= expect_int("waterskin charge full", item.charges, DM1_V1_FOUNTAIN_FULL_CHARGES);
    ok &= expect_int("waterskin weight after", item.weight, 5);
    ok &= expect_int("waterskin load delta", result.leaderLoadDelta, 3);
    ok &= expect_int("waterskin redraw", result.redrawObjectIcons, 1);

    memset(&item, 0, sizeof(item));
    item.itemType = DM1_V1_ICON_POTION_EMPTY_FLASK;
    item.charges = 7;
    item.weight = 1;
    ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&item, 1, 3, &result);
    ok &= expect_int("empty flask fill action", result.action, DM1_V1_FOUNTAIN_ACTION_FILL_EMPTY_FLASK);
    ok &= expect_int("empty flask becomes water flask", item.itemType, DM1_V1_ICON_POTION_WATER_FLASK);
    ok &= expect_int("empty flask keeps charge field", item.charges, 7);
    ok &= expect_int("empty flask weight after", item.weight, 3);
    ok &= expect_int("empty flask load delta", result.leaderLoadDelta, 2);

    memset(&item, 0, sizeof(item));
    item.itemType = 42;
    item.charges = 1;
    item.weight = 4;
    ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&item, 1, 9, &result);
    ok &= expect_int("non-fillable item no action", result.action, DM1_V1_FOUNTAIN_ACTION_NONE);
    ok &= expect_int("non-fillable item unchanged", item.itemType, 42);
    ok &= expect_int("non-fillable weight unchanged", item.weight, 4);
    ok &= expect_int("non-fillable still routes wall sensor", result.touchFrontWallSensor, 1);

    memset(&item, 0, sizeof(item));
    item.itemType = DM1_V1_ICON_POTION_EMPTY_FLASK;
    item.charges = 0;
    item.weight = 1;
    ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&item, 0, 3, &result);
    ok &= expect_int("not facing fountain no action", result.action, DM1_V1_FOUNTAIN_ACTION_NONE);
    ok &= expect_int("not facing fountain item unchanged", item.itemType, DM1_V1_ICON_POTION_EMPTY_FLASK);

    DM1_V1_FoodWater_InitPc34Compat(&foodWater, 1);
    foodWater.champions[0].food = 777;
    foodWater.champions[0].water = 11;
    foodWater.champions[0].thirsty = 1;
    ok &= DM1V1_Fountain_ApplyDrinkPc34Compat(&foodWater, 0, 1, &result);
    ok &= expect_int("drink apply water", foodWater.champions[0].water, DM1_V1_FOUNTAIN_WATER_MAX);
    ok &= expect_int("drink preserves food", foodWater.champions[0].food, 777);
    ok &= expect_int("drink apply clears thirsty", foodWater.champions[0].thirsty, 0);
    ok &= expect_int("drink apply action", result.action, DM1_V1_FOUNTAIN_ACTION_DRINK);
    ok &= expect_int("drink apply sound", result.playSoundOrdinal, DM1_V1_FOUNTAIN_SWALLOW_SOUND);

    foodWater.champions[0].food = 333;
    foodWater.champions[0].water = 2300;
    foodWater.champions[0].thirsty = 1;
    ok &= DM1V1_Fountain_ApplyDrinkPc34Compat(&foodWater, 0, 1, &result);
    ok &= expect_int("drink forces overfull water to source max",
                     foodWater.champions[0].water,
                     DM1_V1_FOUNTAIN_WATER_MAX);
    ok &= expect_int("drink overfull preserves food", foodWater.champions[0].food, 333);
    ok &= expect_int("drink overfull clears thirsty", foodWater.champions[0].thirsty, 0);

    foodWater.champions[0].food = 444;
    foodWater.champions[0].water = 123;
    foodWater.champions[0].thirsty = 1;
    ok &= DM1V1_Fountain_ApplyDrinkPc34Compat(&foodWater, 0, 0, &result);
    ok &= expect_int("non-fountain drink no water mutation", foodWater.champions[0].water, 123);
    ok &= expect_int("non-fountain drink preserves food", foodWater.champions[0].food, 444);
    ok &= expect_int("non-fountain drink keeps thirsty", foodWater.champions[0].thirsty, 1);
    ok &= expect_int("non-fountain drink no action", result.action, DM1_V1_FOUNTAIN_ACTION_NONE);

    /* ── Round-trip: fountain fill → waterskin drink (CLIKVIEW.C:480-496 →
     * PANEL.C:1832-1836). The fountain writes 3 charges into the waterskin
     * junk; F0349 then spends one charge at a time, adding 800 to champion
     * Water and capping at the 2048 ceiling. */
    {
        DM1_V1_ItemPc34 waterskin;
        DM1ConsumableResultPc34 drinkResult;
        DM1ConsumableChampionPc34 champ;
        memset(&champ, 0, sizeof(champ));
        champ.water = 200;
        memset(&waterskin, 0, sizeof(waterskin));
        waterskin.itemType = DM1_V1_ICON_JUNK_WATERSKIN;
        waterskin.charges = 0;
        waterskin.weight = 2;
        /* Source: waterskin weight = base + (charges << 1). After fill
         * (charges = 3) the source weight becomes 2 + (3 << 1) = 8. The
         * fountain helper writes the leader-hand item and returns the
         * weight delta for caller commit. */
        ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&waterskin, 1, 8, &result);
        ok &= expect_int("round-trip waterskin fill action",
                         result.action, DM1_V1_FOUNTAIN_ACTION_FILL_JUNK_WATER);
        ok &= expect_int("round-trip waterskin fill charges",
                         waterskin.charges, DM1_V1_FOUNTAIN_FULL_CHARGES);
        ok &= expect_int("round-trip waterskin fill load delta",
                         result.leaderLoadDelta, 6);

        ok &= dm1_inventory_consume_water_junk_pc34(&champ, waterskin.itemType,
                                                    waterskin.charges,
                                                    &drinkResult);
        ok &= expect_int("round-trip waterskin first drink adds 800",
                         champ.water, 1000);
        ok &= expect_int("round-trip waterskin first drink charges 2",
                         drinkResult.chargeCountAfter, 2);
        ok &= expect_int("round-trip waterskin first drink swallow flag",
                         drinkResult.playSwallowSound, 1);
        ok &= expect_int("round-trip waterskin first drink stays in hand",
                         drinkResult.removeLeaderHandObject, 0);

        /* Second and third drinks keep the source's 800/cap-2048 arithmetic. */
        ok &= dm1_inventory_consume_water_junk_pc34(&champ, waterskin.itemType, 2, &drinkResult);
        ok &= expect_int("round-trip waterskin second drink",
                         champ.water, 1800);
        ok &= expect_int("round-trip waterskin second drink charges",
                         drinkResult.chargeCountAfter, 1);
        ok &= dm1_inventory_consume_water_junk_pc34(&champ, waterskin.itemType, 1, &drinkResult);
        ok &= expect_int("round-trip waterskin third drink",
                         champ.water, DM1_V1_FOUNTAIN_WATER_MAX);
        ok &= expect_int("round-trip waterskin third drink charges",
                         drinkResult.chargeCountAfter, 0);
        /* A fourth attempt with zero charges must be a no-op per source. */
        {
            int drinkRc = dm1_inventory_consume_water_junk_pc34(&champ, waterskin.itemType,
                                                                0, &drinkResult);
            ok &= expect_int("round-trip waterskin dry no-op", drinkRc, 0);
            ok &= expect_int("round-trip waterskin dry keeps water",
                             champ.water, DM1_V1_FOUNTAIN_WATER_MAX);
        }
    }

    /* ── Round-trip: fountain fill empty flask → drink as water flask
     * (CLIKVIEW.C:480-496 mutates Type → C15_POTION_WATER_FLASK; PANEL.C:1860
     * then adds 1600 and re-converts to C20_POTION_EMPTY_FLASK with Power
     * preserved). */
    {
        DM1_V1_ItemPc34 flask;
        DM1ConsumableResultPc34 drinkResult;
        DM1ConsumableChampionPc34 champ;
        memset(&champ, 0, sizeof(champ));
        champ.water = 100;
        memset(&flask, 0, sizeof(flask));
        flask.itemType = DM1_V1_ICON_POTION_EMPTY_FLASK;
        flask.charges = 0; /* surrogate for Power in the compact DM1_V1_ItemPc34 */
        flask.weight = 1;
        /* Source: empty flask weight = 1, water flask weight = 3 → +2. */
        ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&flask, 1, 3, &result);
        ok &= expect_int("round-trip flask fill action",
                         result.action, DM1_V1_FOUNTAIN_ACTION_FILL_EMPTY_FLASK);
        ok &= expect_int("round-trip flask becomes water flask icon",
                         flask.itemType, DM1_V1_ICON_POTION_WATER_FLASK);
        ok &= expect_int("round-trip flask fill load delta",
                         result.leaderLoadDelta, 2);

        ok &= dm1_inventory_consume_potion_pc34(&champ, /*potionType=*/15,
                                                /*potionPower=*/42, NULL, 0,
                                                &drinkResult);
        ok &= expect_int("round-trip flask drink adds 1600",
                         champ.water, 1700);
        ok &= expect_int("round-trip flask drink result kind",
                         drinkResult.kind, DM1_CONSUMABLE_RESULT_POTION);
        ok &= expect_int("round-trip flask drink converts to empty flask",
                         drinkResult.potionTypeAfter,
                         DM1_CONSUMABLE_POTION_EMPTY_FLASK_PC34);
        ok &= expect_int("round-trip flask drink preserves power",
                         drinkResult.potionPowerAfter, 42);
        ok &= expect_int("round-trip flask drink stays in hand",
                         drinkResult.removeLeaderHandObject, 0);
        ok &= expect_int("round-trip flask drink swallow flag",
                         drinkResult.playSwallowSound, 1);
    }

    /* ── Round-trip: empty-flask fill path is type-changed in place. Re-filling
     * the same leader-hand item must operate on the *post-fill* state, not the
     * pre-fill icon. This locks the contract that the fountain never observes
     * a stale empty-flask icon after a successful fill. */
    {
        DM1_V1_ItemPc34 flask;
        memset(&flask, 0, sizeof(flask));
        flask.itemType = DM1_V1_ICON_POTION_EMPTY_FLASK;
        flask.weight = 1;
        ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&flask, 1, 3, &result);
        ok &= expect_int("refill flask first fill",
                         result.action, DM1_V1_FOUNTAIN_ACTION_FILL_EMPTY_FLASK);
        ok &= expect_int("refill flask first fill icon",
                         flask.itemType, DM1_V1_ICON_POTION_WATER_FLASK);
        /* Now re-evaluate with the *new* icon: water flask (163) is not in
         * the 8..9 junk range and is not C195 empty flask, so the fountain
         * must NOT change it. It must still route to the front-wall sensor. */
        ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&flask, 1, 3, &result);
        ok &= expect_int("refill flask second click no-op action",
                         result.action, DM1_V1_FOUNTAIN_ACTION_NONE);
        ok &= expect_int("refill flask second click icon preserved",
                         flask.itemType, DM1_V1_ICON_POTION_WATER_FLASK);
        ok &= expect_int("refill flask second click still routes wall sensor",
                         result.touchFrontWallSensor, 1);
    }

    /* ── Round-trip: an already-full waterskin (charges = 3) refilled at the
     * fountain remains at 3 charges, no spurious second load delta, and still
     * routes to the front-wall sensor. The source unconditionally writes 3,
     * which our evaluator matches. */
    {
        DM1_V1_ItemPc34 waterskin;
        memset(&waterskin, 0, sizeof(waterskin));
        waterskin.itemType = DM1_V1_ICON_JUNK_WATERSKIN;
        waterskin.charges = DM1_V1_FOUNTAIN_FULL_CHARGES;
        waterskin.weight = 8;
        ok &= DM1V1_Fountain_ApplyLeaderHandItemPc34Compat(&waterskin, 1, 8, &result);
        ok &= expect_int("full waterskin refill action",
                         result.action, DM1_V1_FOUNTAIN_ACTION_FILL_JUNK_WATER);
        ok &= expect_int("full waterskin refill charges stay 3",
                         waterskin.charges, DM1_V1_FOUNTAIN_FULL_CHARGES);
        ok &= expect_int("full waterskin refill zero load delta",
                         result.leaderLoadDelta, 0);
        ok &= expect_int("full waterskin refill routes wall sensor",
                         result.touchFrontWallSensor, 1);
    }

    /* ── Multi-champion isolation: the drink path mutates only the leader
     * champion. F0349_INVENTORY_ProcessCommand70_ClickOnMouth operates on
     * G0423_i_InventoryChampionOrdinal (the inventory panel champion), not
     * the whole party; same source-locked invariant must hold here. */
    {
        DM1_V1_FoodWaterStatePc34 party;
        DM1_V1_FoodWater_InitPc34Compat(&party, 4);
        party.champions[0].water = 500;
        party.champions[0].thirsty = 1;
        party.champions[1].water = 1500;
        party.champions[1].thirsty = 1;
        party.champions[2].water = 1500;
        party.champions[2].thirsty = 1;
        party.champions[3].water = 1500;
        party.champions[3].thirsty = 1;
        ok &= DM1V1_Fountain_ApplyDrinkPc34Compat(&party, 0, 1, &result);
        ok &= expect_int("party drink leader only water",
                         party.champions[0].water, DM1_V1_FOUNTAIN_WATER_MAX);
        ok &= expect_int("party drink champ1 untouched",
                         party.champions[1].water, 1500);
        ok &= expect_int("party drink champ2 untouched",
                         party.champions[2].water, 1500);
        ok &= expect_int("party drink champ3 untouched",
                         party.champions[3].water, 1500);
        ok &= expect_int("party drink champ1 still thirsty",
                         party.champions[1].thirsty, 1);
        ok &= expect_int("party drink champ2 still thirsty",
                         party.champions[2].thirsty, 1);
        ok &= expect_int("party drink champ3 still thirsty",
                         party.champions[3].thirsty, 1);
        ok &= expect_int("party drink leader no longer thirsty",
                         party.champions[0].thirsty, 0);
    }

    /* ── Re-entrant evaluation: the front-wall click must be idempotent in
     * its routing side-effect. A second call against the same input must
     * produce the same action and the same wall-sensor touch. */
    {
        memset(&input, 0, sizeof(input));
        input.facingFountain = 1;
        input.leaderIndex = 0;
        input.leaderEmptyHanded = 1;
        ok &= DM1V1_Fountain_EvaluateFrontWallClickPc34Compat(input, &result);
        ok &= expect_int("reentrant first call action",
                         result.action, DM1_V1_FOUNTAIN_ACTION_DRINK);
        ok &= DM1V1_Fountain_EvaluateFrontWallClickPc34Compat(input, &result);
        ok &= expect_int("reentrant second call action",
                         result.action, DM1_V1_FOUNTAIN_ACTION_DRINK);
        ok &= expect_int("reentrant second call still routes wall sensor",
                         result.touchFrontWallSensor, 1);
        ok &= expect_int("reentrant second call still plays swallow",
                         result.playSoundOrdinal, DM1_V1_FOUNTAIN_SWALLOW_SOUND);
    }

    printf("fountainInteractionInvariantOk=%d\n", ok ? 1 : 0);
    return ok ? 0 : 1;
}
