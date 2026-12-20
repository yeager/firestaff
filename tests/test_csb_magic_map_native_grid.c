/* Exercise the public presentation path without distributing game media.
 * ReDMCSB PANEL.C:937 and COORD.C F0636 resolve C614 to (135,60)
 * in the viewport for A33 and F31. The 1x1 requested zone adds no inset. */
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "m11_csb_magic_map_presentation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put_word(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
}

static void put_record(unsigned char *layout, unsigned index, unsigned type,
                       unsigned parent, unsigned x, unsigned y)
{
    unsigned char *p = layout + 8 + (index - 1) * 8;
    put_word(p, type);
    put_word(p + 2, parent);
    put_word(p + 4, x);
    put_word(p + 6, y);
}

static int check_grid(CSB_V1_VariantId variant, int viewport_y)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *boot = calloc(1, sizeof(*boot));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    unsigned char *layout = calloc(1, 8 + 618 * 8);
    unsigned char raw[256] = {0}, icons[112 * 49], panel[144 * 73];
    unsigned char frame[320 * 200];
    CSB_MagicMapPresentation presentation = {0};
    int amiga = variant == CSB_V1_VARIANT_AMIGA35_EN;
    int ok = 0;
    unsigned i;

    if (!view || !boot || !dungeon || !layout) goto done;
    put_word(layout, 0xfc0d);
    put_word(layout + 2, 1);
    put_word(layout + 4, 1);
    put_word(layout + 6, 618);
    put_record(layout, 1, 9, 0, 320, 200);
    put_record(layout, 2, 1, 1, 0, 0);
    put_record(layout, 3, 9, 0, 224, 136);
    put_record(layout, 4, 1, 3, 0, 0);
    put_record(layout, 100, 9, 4, 144, 73);
    put_record(layout, 101, 0, 100, 152, 89);
    put_record(layout, 614, 1, 101, 55, 8);
    put_record(layout, 615, 1, 101, 45, 59);
    put_record(layout, 616, 1, 101, 115, 8);
    put_record(layout, 617, 1, 101, 45, 8);
    put_record(layout, 618, 1, 101, 115, 59);
    if (amiga) {
        for (i = 0; i < 8 + 618 * 8; i += 2) {
            unsigned char byte = layout[i];
            layout[i] = layout[i + 1];
            layout[i + 1] = byte;
        }
    }

    /* Minimal in-memory scroll and dungeon for the public F0347 route. */
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    dungeon->thing_data_bases[THING_TYPE_SCROLL] = 32;
    dungeon->thing_type_counts[THING_TYPE_SCROLL] = 1;
    dungeon->thing_data_bases[THING_TYPE_TEXTSTRING] = 40;
    dungeon->thing_type_counts[THING_TYPE_TEXTSTRING] = 1;
    dungeon->text_data_base = 64;
    dungeon->text_word_count = 3;
    put_word(raw + 64, (12 << 10) | 6);
    put_word(raw + 66, (8 << 10) | (2 << 5) | 12);
    put_word(raw + 68, (15 << 5) | 31);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = dungeon->level_heights[0] = 7;
    dungeon->level_offsets[0] = 100;
    dungeon->square_bytes = 1;
    csb_v1_runtime_init(&boot->runtime, NULL);
    boot->variant_id = boot->runtime.variant_id = variant;
    boot->graphics_verified = 1;
    strcpy(boot->graphics_path, "synthetic");
    if (amiga) {
        view->csbAmigaLayout696 = layout;
        view->csbAmigaLayout696Size = 8 + 618 * 8;
    } else {
        boot->fmtowns_layout696_bytes = layout;
        boot->fmtowns_layout696_size = 8 + 618 * 8;
    }
    boot->runtime.dungeon_handle = dungeon;
    boot->runtime.party_state_valid = boot->runtime.csbwin_random_seed_valid = 1;
    boot->runtime.party_state.ChampionCount = boot->runtime.champion_count = 1;
    boot->runtime.party_x = boot->runtime.party_y = 3;
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i)
        boot->runtime.party_state.Champions[0].Slots[i] = THING_NONE;
    boot->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
        THING_TYPE_SCROLL << 10;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = boot;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->originalFontAvailable = view->originalFont.loaded = 1;
    view->assetsAvailable = 1;
    view->csbStartupExpectedPackageIdentity = 1;
    view->csbRuntimeSourceGraphicsPackageIdentity = 1;
    view->csbRuntimeSourceGraphicsBound[0] = (1ull << 12) | (1ull << 24);
    memset(icons, 1, sizeof(icons));
    memset(panel, 8, sizeof(panel)); /* transparent panel */
    view->assetLoader.initialized = 1;
    view->assetLoader.csbAmiga = amiga;
    view->assetLoader.csbFmtowns = !amiga;
    view->assetLoader.cacheUsed = 2;
    view->assetLoader.cache[0] = (M11_AssetSlot){1, 12, 112, 49, icons};
    view->assetLoader.cache[1] = (M11_AssetSlot){1, 24, 144, 73, panel};

    /* Both native formats store C01 at raw slot 1. Host slot 20 is
     * unrelated backpack storage and must not open the map. */
    if (!amiga) {
        CSB_V1_Champion *champion = &boot->runtime.party_state.Champions[0];
        champion->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
        champion->Slots[CHAMPION_SLOT_ACTION_HAND] = THING_TYPE_SCROLL << 10;
        if (M11_GameView_CsbPresentMagicMapEvent(view, &presentation,
                                                CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE))
            goto done;
        champion->Slots[CHAMPION_SLOT_ACTION_HAND] = THING_NONE;
        champion->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_SCROLL << 10;
    }
    memset(frame, 0x5a, sizeof(frame));
    ok = M11_GameView_CsbPresentMagicMapEvent(view, &presentation,
                                              CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE) &&
         M11_GameView_CsbRepaintMagicMap(view, &presentation, frame, 320, 200);
    /* Center cell is (159,84), with its red border beginning at (158,83). */
    ok = ok && frame[(viewport_y + 83) * 320 + 158] == 8 &&
         frame[(viewport_y + 84) * 320 + 159] == 1;
done:
    free(layout);
    free(dungeon);
    free(boot);
    free(view);
    return ok;
}

int main(void)
{
    static const struct { CSB_V1_VariantId variant; int y; } cases[] = {
        {CSB_V1_VARIANT_AMIGA35_EN, 33},
        {CSB_V1_VARIANT_FMTOWNS_EN, 33},
        {CSB_V1_VARIANT_FMTOWNS_JA, 31}
    };
    unsigned i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        if (!check_grid(cases[i].variant, cases[i].y)) {
            fprintf(stderr, "Native magic map grid failed for variant %d\n",
                    (int)cases[i].variant);
            return 1;
        }
    }
    return 0;
}
