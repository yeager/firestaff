#include "m11_game_view.h"
#include "asset_find_by_hash.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", (message)); \
        ++failures; \
    } \
} while (0)

static const char* graphics_dat_path(void)
{
    const char* root = getenv("FIRESTAFF_DM1_DATA_DIR");
    static char path[1024];

    if (!root || root[0] == '\0') return NULL;
    snprintf(path, sizeof(path), "%s/GRAPHICS.DAT", root);
    return path;
}

static void seed_damage_state(M11_GameViewState* state)
{
    M11_GameView_Init(state);
    state->active = 1;
    state->world.party.championCount = 1;
    state->world.party.activeChampionIndex = 0;
    state->world.party.champions[0].present = 1;
    state->world.party.champions[0].hp.current = 100;
    state->world.party.champions[0].hp.maximum = 100;
}

/* The complete status row requires C026 and valid stats before F0623.
 * Pack the first original portrait in the same format as REVIVE.C F0280. */
static int bind_champion(M11_GameViewState *state, const char *path)
{
    struct ChampionState_Compat *hero = &state->world.party.champions[0];
    const M11_AssetSlot *atlas = M11_AssetLoader_Load(
        &state->assetLoader, dm1_v1_graphic_champion_portraits_pc34());
    if (!asset_file_md5_hex(path, state->bootAssetMd5) ||
        strcmp(state->bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e") ||
        !atlas || !atlas->loaded || !atlas->pixels ||
        atlas->width < 32 || atlas->height < 29) return 0;
    strcpy(state->sourceId, "dm1");
    hero->stamina.current = hero->stamina.maximum = 650;
    hero->mana.current = hero->mana.maximum = 11;
    hero->portraitIndex = 0;
    for (int y = 0; y < 29; ++y) {
        const unsigned char *src = atlas->pixels + y * atlas->width;
        for (int x = 0; x < 32; x += 2)
            hero->portraitBitmap[y * 16 + x / 2] = (src[x] << 4) | src[x + 1];
    }
    hero->portraitBitmapValid = 1;
    return 1;
}

static int matches_c167(const unsigned char *framebuffer,
                        const M11_AssetSlot *asset)
{
    if (!asset || !asset->pixels || asset->width != 45 || asset->height != 7)
        return 0;
    for (int y = 0; y < 7; ++y) {
        for (int x = 0; x < 43; ++x) {
            /* F0650 prints "42" in two 6x6 cells starting at (16,1). */
            if (y >= 1 && x >= 16 && x < 28) continue;
            if (framebuffer[y * 320 + x] != asset->pixels[y * 45 + x + 1])
                return 0;
        }
    }
    return 1;
}

int main(void)
{
    M11_GameViewState state;
    unsigned char baseline[320 * 200];
    unsigned char damaged[320 * 200];
    const char* graphicsPath;

    seed_damage_state(&state);
    memset(baseline, 0, sizeof(baseline));
    M11_GameView_Draw(&state, baseline, 320, 200);
    state.championDamageTimer[0] = 3;
    state.championDamageAmount[0] = 42;
    memset(damaged, 0, sizeof(damaged));
    M11_GameView_Draw(&state, damaged, 320, 200);
    CHECK(memcmp(baseline, damaged, sizeof(baseline)) == 0,
          "missing C015/M653 leaves DM1 damage feedback unavailable");
    M11_GameView_Shutdown(&state);

    /* Inventory C016 must obey the same source gate.  The old M11 path
     * painted a red rectangle and a host number when the real 32x29 bitmap
     * was absent, which presented as a false damage square in HoC. */
    seed_damage_state(&state);
    state.inventoryPanelActive = 1;
    memset(baseline, 0, sizeof(baseline));
    M11_GameView_Draw(&state, baseline, 320, 200);
    state.championDamageTimer[0] = 3;
    state.championDamageAmount[0] = 42;
    memset(damaged, 0, sizeof(damaged));
    M11_GameView_Draw(&state, damaged, 320, 200);
    CHECK(memcmp(baseline, damaged, sizeof(baseline)) == 0,
          "missing C016 leaves DM1 inventory damage feedback unavailable");
    M11_GameView_Shutdown(&state);

    graphicsPath = graphics_dat_path();
    if (graphicsPath) {
        const M11_AssetSlot* damage;
        unsigned char foreignFont[M11_FONT_BITMAP_BYTES];

        seed_damage_state(&state);
        if (!M11_AssetLoader_Init(&state.assetLoader, graphicsPath)) {
            fprintf(stderr, "configured PC34 GRAPHICS.DAT failed to load\n");
            M11_GameView_Shutdown(&state);
            return 1;
        }
        state.assetsAvailable = 1;
        CHECK(bind_champion(&state, graphicsPath), "C026 binds a PC34 champion");
        M11_Font_Init(&state.originalFont);
        CHECK(M11_Font_LoadFromGraphicsDat(&state.originalFont,
                                           state.assetLoader.fileState,
                                           state.assetLoader.runtimeState),
              "PC34 M653 source font loads");
        state.originalFontAvailable = 1;
        memset(baseline, 0, sizeof(baseline));
        M11_GameView_Draw(&state, baseline, 320, 200);
        state.championDamageTimer[0] = 3;
        state.championDamageAmount[0] = 42;
        memset(damaged, 0, sizeof(damaged));
        M11_GameView_Draw(&state, damaged, 320, 200);
        damage = M11_AssetLoader_Load(
            &state.assetLoader,
            (unsigned int)dm1_v1_graphic_champion_damage_small_pc34());
        CHECK(damage && damage->loaded && damage->pixels &&
                  damage->width == 45 && damage->height == 7,
              "C015 is an exact PC34 damage surface");
        CHECK(memcmp(baseline, damaged, sizeof(baseline)) != 0,
              "C015 and M653 make pending damage visible");
        CHECK(dm1_v1_champion_damage_indicator_zone_id_pc34(0) == 167,
              "C167 owns the first small damage indicator");
        CHECK(matches_c167(damaged, damage),
              "F0623 presents C015 source pixels at C167");

        state.inventoryPanelActive = 1;
        state.dm1InventoryChampionOrdinal = 1;
        state.championDamageTimer[0] = 0;
        M11_GameView_Draw(&state, baseline, 320, 200);
        state.championDamageTimer[0] = 3;
        M11_GameView_Draw(&state, damaged, 320, 200);
        damage = M11_AssetLoader_Load(&state.assetLoader,
            dm1_v1_graphic_champion_damage_big_pc34());
        CHECK(damage && damage->pixels && damage->width == 32 && damage->height == 29,
              "C016 is an exact PC34 damage surface");
        if (damage && damage->pixels && damage->width == 32 && damage->height == 29) {
            int wrong = 0;
            for (int y = 0; y < 29; ++y) {
                for (int x = 0; x < 32; ++x) {
                    if (y >= 12 && y < 18 && x >= 10 && x < 22) continue;
                    int at = y * 320 + 7 + x;
                    int pixel = damage->pixels[y * 32 + x];
                    if (damaged[at] != (pixel == 10 ? baseline[at] : pixel)) ++wrong;
                }
            }
            CHECK(!wrong, "F0623 draws C016 at C179 with C10 transparency");
        }
        state.inventoryPanelActive = 0;
        state.dm1InventoryChampionOrdinal = 0;

        /* C015 and F0053 form one source-owned F0623 operation.  A record
         * with the right byte length but a foreign graphic identity is not
         * M653 and must not leave a genuine red backing surface mixed with
         * substitute glyph pixels. */
        memcpy(foreignFont, state.originalFont.bitmap, sizeof(foreignFont));
        CHECK(M11_Font_LoadFromRawBitmap(&state.originalFont, 694,
                                         foreignFont, sizeof(foreignFont)),
              "foreign 768-byte font fixture loads");
        state.originalFontAvailable = 1;
        state.championDamageTimer[0] = 0;
        memset(baseline, 0, sizeof(baseline));
        M11_GameView_Draw(&state, baseline, 320, 200);
        state.championDamageTimer[0] = 3;
        memset(damaged, 0, sizeof(damaged));
        M11_GameView_Draw(&state, damaged, 320, 200);
        CHECK(memcmp(baseline, damaged, sizeof(baseline)) == 0,
              "foreign 768-byte font cannot admit C015 damage surface");
        M11_GameView_Shutdown(&state);
    }

    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("PASS: DM1 F0623 source damage indicator gate\n");
    return 0;
}
