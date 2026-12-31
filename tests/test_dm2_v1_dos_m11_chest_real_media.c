#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_inventory_panel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 320
#define H 200

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameLaunchSpec spec;
    static M11_GameViewState view;
    static uint8_t frame[W * H];
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_BootProfile *profile;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_RuntimeInventoryIconSource icon;
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_InterfaceRect rect;
    DM2_V1_GdatRaw4BlitPlacement eye;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *pixels = NULL;
    uint16_t items[8];
    uint16_t chest = 0, child = 0, moneybox = 0;
    char save[1024];
    int width = 0, height = 0, matches = 0, checked = 0, started = 0;
    int16_t sx = 0, sy = 0;
    /* The DOS sheet is a 224x136 page over the dungeon (screen row 40). */
    const int page_y = 40;
    if (!archive || !*archive) return 77;
    { FILE *file = fopen(archive, "rb"); if (!file) return 77; fclose(file); }
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(save)) return 1;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2"; spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II"; spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = W; spec.presentationHeight = H;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto done;
    started = 1;
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    loader = dm2_v1_boot_asset_loader(profile);
    if (!loader) goto done;
    memset(&launch, 0, sizeof(launch));
    launch.profile = profile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, save) ||
        !dm2_v1_boot_commit_sksave_resume_session(profile) ||
        !profile->sksave_game_load_source) goto done;
    /* The chest is in champion 0's slot 12 and a moneybox in champion 1's
     * slot 22.  Loading numbers the records, so the handles are read there. */
    {
        const DM2_V1_SksaveGameLoadOwner *source =
            profile->sksave_game_load_source;
        const uint8_t *record;
        chest = (uint16_t)dm2_v1_runtime_get_champion_inventory_object(0, 12);
        moneybox =
            (uint16_t)dm2_v1_runtime_get_champion_inventory_object(1, 22);
        if ((chest & 0x3c00u) != 0x2400u || (moneybox & 0x3c00u) != 0x2400u ||
            !(record = dm2_v1_record_pool_address(&source->record_pools,
                                                  (int16_t)chest))) goto done;
        child = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
    }
    if ((child & 0x3c00u) != 0x1400u ||
        dm2_v1_runtime_set_leader_hand_object(chest) != 0 ||
        !dm2_v1_runtime_get_eye_held_chest(NULL, items) ||
        items[0] != child ||
        !dm2_v1_runtime_get_eye_held_chest_icon_source(0, &icon)) goto done;
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    view.inventoryPanelActive = 1;
    memset(&eye, 0, sizeof(eye));
    if (!dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
            loader, 0x222u, 1, 1, &eye) ||
        M11_GameView_HandlePointerButton(&view, eye.destination.x + 1,
            page_y + eye.destination.y + 1,
            DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW || !view.dm2State.inventoryEyeHeld) goto done;
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(&view, frame, W, H);
    /* SKWINSPX skguidrw.cpp:4692 draws the opaque mouth glyph at
     * RAW4 0x221 before the eye and the inventory contents. */
    memset(&summary, 0, sizeof(summary));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader,
            DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x25, &summary) ||
        !summary.accepted || summary.colors != 16u) goto done;
    pixels = dm2_v1_asset_load_image_field(loader,
        DM2_GDAT_CATEGORY_INTERFACE_CHARSHEET, 0, 0x25,
        &width, &height, &format);
    if (!pixels || !dm2_v1_boot_query_blit_rect_details(profile, 0x221u,
            width, height, &rect, &sx, &sy) || sx < 0 || sy < 0 ||
        rect.x < 0 || rect.y < 0 || rect.w <= 0 || rect.h <= 0 ||
        sx + rect.w > width || sy + rect.h > height ||
        rect.x + rect.w > W || page_y + rect.y + rect.h > H) goto done;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x) {
            uint8_t index = pixels[(size_t)(sy + y) * (size_t)width +
                                   (size_t)(sx + x)];
            if ((summary.metadata.bits_per_pixel != 8u && index >= 16u) ||
                frame[(size_t)(page_y + rect.y + y) * W +
                      (size_t)(rect.x + x)] !=
                    (summary.metadata.bits_per_pixel == 8u
                        ? index : summary.palette16[index])) goto done;
        }
    dm2_v1_asset_free_pixels(pixels);
    pixels = NULL;
    memset(&summary, 0, sizeof(summary));
    memset(&rect, 0, sizeof(rect));
    if (!dm2_v1_query_gdat_summary_image_receipt(loader, icon.category,
            icon.item_type, icon.image_field, &summary) ||
        !summary.accepted || summary.colors != 16u) goto done;
    pixels = dm2_v1_asset_load_image_field(loader, icon.category,
        icon.item_type, icon.image_field, &width, &height, &format);
    if (!pixels || !dm2_v1_boot_query_blit_rect_details(profile, 0x219u,
            width, height, &rect, &sx, &sy) || sx < 0 || sy < 0 ||
        rect.x < 0 || rect.y < 0 || rect.w <= 0 || rect.h <= 0 ||
        sx + rect.w > width || sy + rect.h > height ||
        rect.x + rect.w > W || page_y + rect.y + rect.h > H) goto done;
    matches = 1;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x) {
            uint8_t index = pixels[(size_t)(sy + y) * (size_t)width +
                                   (size_t)(sx + x)];
            if (index >= 16u) { matches = 0; break; }
            if (index == 0x0cu) continue;
            ++checked;
            if (frame[(size_t)(page_y + rect.y + y) * W +
                      (size_t)(rect.x + x)] !=
                summary.palette16[index]) matches = 0;
        }
    if (!checked) matches = 0;
    /* A moneybox must not be admitted to the chest overlay. */
    if (dm2_v1_runtime_set_leader_hand_object(moneybox) != 0 ||
        dm2_v1_runtime_get_eye_held_chest(NULL, items)) matches = 0;
    if (M11_GameView_HandlePointerButtonRelease(&view,
            eye.destination.x + 1, page_y + eye.destination.y + 1,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        view.dm2State.inventoryEyeHeld)
        matches = 0;
done:
    dm2_v1_asset_free_pixels(pixels);
    if (started) M11_GameView_Shutdown(&view);
    if (!matches) { fputs("FAIL: DOS chest icon pixels or moneybox gate\n", stderr); return 1; }
    puts("PASS: original DOS chest child icon pixels and moneybox gate");
    return 0;
}
