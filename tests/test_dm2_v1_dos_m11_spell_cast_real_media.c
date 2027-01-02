/* Real PC-DOS archive::SKSave resume -> M11 source-admitted spell regression. */

#include "m11_game_view.h"
#include "dm2_v1_spell.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int select_authentic_cast(uint8_t out_runes[4], int *out_count,
                                 int *out_hero, int *out_spell)
{
    DM2_V1_RuntimeSpellTable table;
    int hero;

    if (!out_runes || !out_count || !out_hero || !out_spell) return 0;
    memset(&table, 0, sizeof(table));
    dm2_v1_spell_cast_player_build_table(NULL, &table);
    for (hero = 0; hero < DM2_MAX_HEROES; ++hero) {
        DM2_V1_RuntimeSourceHeroStateReceipt state;
        memset(&state, 0, sizeof(state));
        if (!dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &state) ||
            state.cur_hp <= 0) continue;
        for (int i = 0; i < table.count; ++i) {
            DM2_V1_SpellCastPlayerReceipt cast;
            DM2_V1_DropRng rng = {0};
            int count = 1;
            uint32_t key = table.records[i].key;
            memset(out_runes, 0, 4u);
            out_runes[0] = DM2_RUNE_YA;
            for (int shift = 16; shift >= 0; shift -= 8) {
                uint8_t rune = (uint8_t)(key >> shift);
                if (rune != 0u && count < 4) out_runes[count++] = rune;
            }
            memset(&cast, 0, sizeof(cast));
            cast = dm2_v1_spell_cast_player(
                &table, out_runes, state.wizardry_skill,
                state.wizardry_skill, &rng, 0);
            if (cast.valid && cast.cast_success) {
                *out_count = count;
                *out_hero = hero;
                *out_spell = cast.spell_index;
                return 1;
            }
        }
    }
    return 0;
}

static int verify_champion_turn_controls(M11_GameViewState *view, int hero)
{
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    int party_direction = dm2_v1_runtime_get_party_dir();
    if (!dm2_v1_runtime_enter_spell_mode(hero, 0) ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &before) ||
        dm2_v1_runtime_turn_active_champion(0)) return 0;
    /* PC SKWIN rects 0x60 and 0x61, events 93 and 94. */
    if (M11_GameView_HandlePointer(view, 251, 116, 1) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after) ||
        after.absolute_direction != ((before.absolute_direction + 3) & 3) ||
        view->world.party.champions[hero].direction != after.absolute_direction ||
        dm2_v1_runtime_get_party_dir() != party_direction ||
        after.party_position != before.party_position) return 0;
    if (M11_GameView_HandlePointer(view, 296, 116, 1) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after) ||
        after.absolute_direction != before.absolute_direction ||
        view->world.party.champions[hero].direction != before.absolute_direction ||
        dm2_v1_runtime_get_party_dir() != party_direction) return 0;
    return 1;
}

/* The rune panel stays on the screen while a sheet is opened and closed.
 * Its runes and the cast button must go on answering, for the champion the
 * runtime shows, whatever this view remembered. */
static int verify_runes_after_sheet(M11_GameViewState *view, int hero)
{
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    uint8_t runes[4] = {0, 0, 0, 0};
    int count = -1;
    view->dm1SpellCasting.magicCasterIndex = hero;
    if (!M11_GameView_OpenSpellPanel(view) ||
        !dm2_v1_runtime_clear_spell_runes(hero) ||
        dm2_v1_runtime_spelling_champion() != hero) return 0;
    M11_GameView_HandleInput(view, M12_MENU_INPUT_INVENTORY_TOGGLE);
    M11_GameView_HandleInput(view, M12_MENU_INPUT_INVENTORY_TOGGLE);
    if (view->inventoryPanelActive ||
        dm2_v1_runtime_spelling_champion() != hero) return 0;
    view->spellPanelOpen = 0;
    view->dm1SpellCasting.magicCasterIndex = (hero + 1) % DM2_MAX_HEROES;
    if (!dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &before) ||
        before.cur_mp < 1) return 0;
    /* The first power rune costs one point of mana. */
    if (M11_GameView_HandlePointer(view, 238, 84, 1) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_get_spell_runes(hero, runes, 4, &count) ||
        count != 1 || runes[0] != 0x60 || !view->spellPanelOpen ||
        view->dm1SpellCasting.magicCasterIndex != hero ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &after) ||
        after.cur_mp != before.cur_mp - 1) return 0;
    return 1;
}

/* SKULLWIN/c_hero.cpp:464-652: a click on the name bar of the sheet lets the
 * player type both names; a click elsewhere gives the old ones back. */
static int verify_rename(M11_GameViewState *view)
{
    const int left = 1; /* the primary button */
    DM2_V1_RuntimeSourceHeroStateReceipt old, now;
    int champion, tick;
    if (!view->inventoryPanelActive)
        M11_GameView_HandlePointer(view, 20, 5, left); /* the portrait */
    champion = dm2_v1_runtime_get_inventory_eye_champion_index();
    if (champion < 0 || !view->inventoryPanelActive ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)champion, &old))
        return 0;
    for (int keep = 0; keep < 2; ++keep) {
        M11_GameView_HandlePointer(view, 40, 50, left);
        if (!M11_GameView_Dm2NameEditActive(view)) return 0;
        tick = dm2_v1_runtime_get_tick_count();
        for (int i = 0; i < 8; ++i)
            M11_GameView_Dm2NameEditKey(view, M11_DM2_NAME_KEY_BACKSPACE);
        M11_GameView_Dm2NameEditText(view, "Swen12 wests");
        M11_GameView_Dm2NameEditKey(view, M11_DM2_NAME_KEY_TAB);
        for (int i = 0; i < 16; ++i)
            M11_GameView_Dm2NameEditKey(view, M11_DM2_NAME_KEY_BACKSPACE);
        M11_GameView_Dm2NameEditText(view, "of the south wind");
        M11_GameView_AdvanceIdleTick(view);
        if (dm2_v1_runtime_get_tick_count() != tick) return 0;
        if (keep)
            M11_GameView_Dm2NameEditKey(view, M11_DM2_NAME_KEY_ENTER);
        else
            M11_GameView_HandlePointer(view, 100, 130, left);
        if (M11_GameView_Dm2NameEditActive(view) ||
            !dm2_v1_runtime_get_source_hero_state((uint8_t)champion, &now))
            return 0;
        /* Seven and fifteen letters, no digits. */
        if (strncmp(now.name1, keep ? "SWEN WE" : old.name1, 7) != 0 ||
            strncmp(now.name2, keep ? "OF THE SOUTH WI" : old.name2, 15) != 0) {
            fprintf(stderr, "names %.7s/%.15s\n", now.name1, now.name2);
            return 0;
        }
    }
    M11_GameView_AdvanceIdleTick(view);
    return dm2_v1_runtime_get_tick_count() != tick;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char save_path[1024];
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    uint8_t runes[4];
    int rune_count;
    int hero;
    int spell;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set");
        return 77;
    }
    if (snprintf(save_path, sizeof(save_path), "%s::data/sksave1.dat", archive) >=
            (int)sizeof(save_path)) {
        fputs("FAIL: DOS save path is too long\n", stderr);
        return 1;
    }
    memset(&view, 0, sizeof(view));
    memset(&spec, 0, sizeof(spec));
    spec.title = "Dungeon Master II PC-DOS SKSave";
    spec.gameId = "dm2";
    spec.dataDir = archive;
    spec.savePath = save_path;
    spec.sourceId = "dos-sksave-real";
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.launcherOptionsBound = 1;

    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) ||
        !view.dm2BootProfile || !view.dm2State.level_loaded) {
        fprintf(stderr, "FAIL: DOS SKSave did not publish an M11 DM2 session\n");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!M11_GameView_OpenSpellPanel(&view)) {
        fputs("FAIL: DOS M11 did not open the DM2 spell panel\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    hero = dm2_v1_runtime_get_active_champion_index();
    if (hero < 0 || hero >= DM2_MAX_HEROES) hero = 0;
    /* SKSAVE1's real active hero cannot admit Fireball.  The native owner
     * must still consume that rejected input and apply the original rune-tail
     * rule; prior M11 code falsely reported it as an unavailable owner. */
    view.spellBuffer.runes[0] = DM2_RUNE_YA;
    view.spellBuffer.runes[1] = DM2_RUNE_FUL;
    view.spellBuffer.runes[2] = DM2_RUNE_IR;
    view.spellBuffer.runeCount = 3;
    if (!dm2_v1_runtime_select_spell_champion(hero) ||
        (!dm2_v1_runtime_activate_action_hand(hero, 0) &&
         !dm2_v1_runtime_activate_action_hand(hero, 1))) {
        fputs("FAIL: DOS M11 could not select an action hand for the rejected spell\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    view.dm1SpellCasting.magicCasterIndex = hero;
    if (!M11_GameView_CastSpell(&view) || view.spellPanelOpen ||
        strcmp(view.inspectTitle, "DM2 SPELL REJECTED") != 0 ||
        dm2_v1_runtime_get_active_hand() != -1) {
        fputs("FAIL: DOS M11 did not consume the authentic Fireball rejection\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!M11_GameView_OpenSpellPanel(&view)) {
        fprintf(stderr, "FAIL: DOS M11 did not reopen spell panel after rejection (caster=%d active=%d hand=%d title=%s detail=%s)\n",
                view.dm1SpellCasting.magicCasterIndex,
                dm2_v1_runtime_get_active_champion_index(),
                dm2_v1_runtime_get_active_hand(), view.inspectTitle,
                view.inspectDetail);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (dm2_v1_runtime_get_active_hand() != -1) {
        fputs("FAIL: reopening DOS spell mode invented a physical hand selection\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    int selected = select_authentic_cast(runes, &rune_count, &hero, &spell);
    int activated = selected &&
        (dm2_v1_runtime_activate_action_hand(hero, 0) ||
         dm2_v1_runtime_activate_action_hand(hero, 1));
    if (!selected || !activated) {
        fprintf(stderr, "spell selection=%d hand activation=%d hero=%d\n",
                selected, activated, selected ? hero : -1);
        fputs("FAIL: DOS SKSave has no source-admitted spell cast\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    view.dm1SpellCasting.magicCasterIndex = hero;
    memcpy(view.spellBuffer.runes, runes, sizeof(runes));
    view.spellBuffer.runeCount = rune_count;
    if (!M11_GameView_CastSpell(&view) || view.spellPanelOpen) {
        fputs("FAIL: DOS M11 DM2 spell did not commit through the source owner\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!verify_champion_turn_controls(&view, hero)) {
        fputs("FAIL: DOS champion facing controls did not preserve party facing\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!verify_runes_after_sheet(&view, hero)) {
        fputs("FAIL: DOS runes stopped answering while their panel was shown\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!verify_rename(&view)) {
        fputs("FAIL: DOS champion could not be renamed on the sheet\n",
              stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    printf("PASS: authentic DOS SKSave resume commits M11 spell %d for hero %d\n",
           spell, hero);
    M11_GameView_Shutdown(&view);
    return 0;
}
