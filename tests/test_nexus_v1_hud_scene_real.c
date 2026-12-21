#include "nexus_v1_hud_scene.h"
#include "nexus_v1_stabg_nbg2.h"
#include "asset_find_by_hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file(const char *path, uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(data, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static int read_dump(const char *root, const char *name, uint8_t *data, size_t size)
{
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s/capture-301/dumps/%s", root, name);
    return n > 0 && (size_t)n < sizeof(path) && read_file(path, data, size);
}

static uint64_t fingerprint(const uint8_t *bytes, size_t size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < size; ++i) {
        hash ^= bytes[i]; hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int verify_face_staging(const char *directory, const Nexus_V1_ChampionPool *pool)
{
    Nexus_V1_HudSceneWorkspace *workspace = nexus_v1_hud_scene_workspace_create();
    Nexus_V1_HudSceneInput hud = {0};
    Nexus_V1_ChampionPool changed = *pool;
    uint8_t *face = malloc(45104U), *actual = malloc(0x80000U), *expected = malloc(0x80000U);
    uint8_t cram[4096], reference[4096];
    char path[4096];
    int ok = 0, n;
    if (!directory || !workspace || !face || !actual || !expected) goto done;
    changed.leader_index = 0;
    n = snprintf(path, sizeof(path), "%s/FACE.BIN", directory);
    if (n < 0 || (size_t)n >= sizeof(path) || !read_file(path, face, 45104U) ||
        !asset_memory_matches_md5(face, 45104U, "bd9ca16ea68043984e2804067b6cd66f")) goto done;
    hud.face_source = face; hud.face_source_size = 45104;
    hud.stat_pool = &changed; hud.party_count = (size_t)changed.party_count;
    memset(actual, 0x5a, 0x80000U); memset(expected, 0x5a, 0x80000U);
    memset(cram, 0x5a, sizeof(cram)); memset(reference, 0x5a, sizeof(reference));
    if (!nexus_v1_hud_scene_upload_party_faces(&changed, face, 45104,
            expected, 0x80000U, reference, sizeof(reference))) goto done;
    for (int pass = 0; pass < 2; ++pass) {
        if (!nexus_v1_hud_scene_stage_faces(&hud, workspace, actual, 0x80000U,
                cram, sizeof(cram)) || memcmp(actual, expected, 0x80000U) ||
            memcmp(cram, reference, sizeof(cram))) goto done;
    }
    changed.champions[changed.party[changed.party_count - 1]].portrait_index = 20;
    if (nexus_v1_hud_scene_stage_faces(&hud, workspace, actual, 0x80000U,
            cram, sizeof(cram)) || memcmp(actual, expected, 0x80000U) ||
        memcmp(cram, reference, sizeof(cram))) goto done;
    ok = 1;
done:
    nexus_v1_hud_scene_workspace_destroy(workspace);
    free(face); free(actual); free(expected);
    return ok;
}

static int verify_partial_composition(const char *dir, const Nexus_V1_Vdp2SceneInput *base,
    const Nexus_UI_Manager *ui, const Nexus_V1_HudLeaderMarker *marker,
    const Nexus_PanelRect *bars, const Nexus_V1_ChampionPool *party)
{
    uint8_t *ram = malloc(0x100000), *vram = malloc(0x80000), cram[4096], regs[512];
    Nexus_V1_Vdp2SceneFrame *reference = malloc(sizeof(*reference));
    Nexus_V1_Vdp2SceneFrame *actual = malloc(sizeof(*actual));
    Nexus_V1_Vdp2SceneInput scene = *base;
    Nexus_V1_ChampionPool pool = *party;
    Nexus_V1_HudSceneInput hud = {0};
    Nexus_V1_HudSceneReceipt receipt;
    Nexus_V1_Vdp2SceneGameplayReceipt composition;
    char path[4096];
    int ok = 0;
    const char *names[] = {"wram-hi.bin", "vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
    uint8_t *buffers[] = {ram, vram, cram, regs};
    const size_t sizes[] = {0x100000, 0x80000, sizeof(cram), sizeof(regs)};
    const uint64_t hashes[] = {UINT64_C(0xe2bd61cccba26c1f), UINT64_C(0x9237287ea692614d),
        UINT64_C(0x53eda4cea7f47d1d), UINT64_C(0x3d5c7a364f5378f9)};
    if (!ram || !vram || !reference || !actual || pool.party_count != 4) goto done;
    pool.leader_index = 0;
    for (unsigned i = 0; i < 4; ++i) {
        int n = snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        if (n < 0 || (size_t)n >= sizeof(path) || !read_file(path, buffers[i], sizes[i]) ||
            fingerprint(buffers[i], sizes[i]) != hashes[i]) goto done;
    }
    for (unsigned slot = 0; slot < 4; ++slot) {
        Nexus_V1_Champion *c = &pool.champions[pool.party[slot]];
        int *fields[] = {&c->health, &c->max_health, &c->stamina,
            &c->max_stamina, &c->mana, &c->max_mana};
        for (unsigned field = 0; field < 6; ++field) {
            size_t p = 0x7fba0U + slot * 0x13cU + field * 4U;
            *fields[field] = (int)(((uint32_t)ram[p] << 24) | ((uint32_t)ram[p+1] << 16) |
                ((uint32_t)ram[p+2] << 8) | ram[p+3]);
        }
    }
    scene.vram = vram; scene.cram = cram; scene.registers = regs;
    /* The original VDP1 surface is shared by the reference and the HUD pass. */
    if (!nexus_v1_vdp2_scene_compose_gameplay(reference, &scene, &composition)) goto done;
    for (unsigned slot = 0; slot < 4; ++slot)
        for (unsigned y = 0; y < 24; ++y)
            memset(vram + (18U+y)*512U + 17U + slot*64U, 0, 14);
    hud.scene = &scene; hud.ui = ui; hud.marker = marker;
    hud.character_base = 0x20000U; hud.name_page_base = 0x60000U;
    hud.display_panels_present = 1; hud.party_count = 4; hud.leader_slot = pool.leader_index;
    hud.marker_state.display_state_verified = 1;
    hud.marker_state.sys_clip_h = 319; hud.marker_state.sys_clip_v = 223;
    hud.marker_command_index = 80; hud.stat_rects = bars;
    if (!nexus_v1_hud_scene_bind_party(&hud, &pool) ||
        !nexus_v1_hud_scene_compose(actual, &hud, &receipt)) goto done;
    for (unsigned slot = 0; slot < 4; ++slot)
        for (unsigned y = 0; y < 24; ++y)
            for (unsigned x = 0; x < 14; ++x) {
                size_t p = (18U+y)*NEXUS_FB_W + 17U + slot*64U + x;
                if (actual->rgba[p] != reference->rgba[p]) goto done;
            }
    {
        Nexus_V1_HudSceneReceipt previous;
        pool.champions[pool.party[0]].max_health = 0;
        memset(actual, 0x55, sizeof(*actual));
        memset(&receipt, 0x55, sizeof(receipt));
        previous = receipt;
        if (nexus_v1_hud_scene_compose(actual, &hud, &receipt) ||
            memcmp(&receipt, &previous, sizeof(receipt))) goto done;
        for (size_t i = 0; i < sizeof(*actual); ++i)
            if (((const uint8_t *)actual)[i] != 0x55) goto done;
    }
    ok = 1;
done:
    free(actual); free(reference); free(vram); free(ram);
    return ok;
}

static int test_party_binding(void)
{
    Nexus_V1_ChampionPool pool = {0};
    Nexus_V1_HudSceneInput hud = {0}, saved;
    pool.champion_count = 3;
    pool.party_count = 2;
    pool.party[0] = 2;
    pool.party[1] = 0;
    pool.champions[2].alive = 1;
    pool.champions[0].alive = 1;
    pool.leader_index = 1;
    hud.character_base = 0x20000;
    if (!nexus_v1_hud_scene_bind_party(&hud, &pool) || hud.party_count != 2 ||
        hud.leader_slot != 1 || hud.character_base != 0x20000) return 0;
    pool.leader_index = 0;
    if (!nexus_v1_hud_scene_bind_party(&hud, &pool) || hud.leader_slot != 0) return 0;
    saved = hud;
    pool.party[1] = 2;
    if (nexus_v1_hud_scene_bind_party(&hud, &pool) ||
        memcmp(&hud, &saved, sizeof(hud))) return 0;
    pool.party[1] = 3;
    if (nexus_v1_hud_scene_bind_party(&hud, &pool) ||
        memcmp(&hud, &saved, sizeof(hud))) return 0;
    return !nexus_v1_hud_scene_bind_party(NULL, &pool) &&
        !nexus_v1_hud_scene_bind_party(&hud, NULL);
}

int main(void)
{
    const char *menu_path = getenv("FIRESTAFF_NEXUS_JAPANESE_MENU_BPK_FILE");
    const char *stabg_path = getenv("FIRESTAFF_NEXUS_STABG_FILE");
    const char *capture = getenv("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR");
    uint8_t *menu = NULL, *stabg = NULL, *fb = NULL, *vram = NULL, *cram = NULL;
    uint8_t registers[512];
    Nexus_V1_SceneVdp1WordSurface *display = NULL;
    Nexus_V1_Vdp2SceneFrame *baseline = NULL, *frame = NULL;
    Nexus_V1_HudLeaderMarker marker;
    Nexus_UI_Manager ui;
    Nexus_V1_Vdp2SceneInput scene = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt composition;
    Nexus_V1_HudSceneInput hud = {0};
    Nexus_V1_HudSceneReceipt receipt;
    Nexus_V1_HudSceneWorkspace *workspace = NULL;
    size_t i;
    int result = 1, initialized = 0;
    if (!test_party_binding()) return 1;
    if (!menu_path || !stabg_path || !capture) {
        puts("SKIP: retail HUD media and frame 300 required"); return 77;
    }
    menu = malloc(89060); stabg = malloc(53744); fb = malloc(0x80000U);
    vram = malloc(0x80000U); cram = malloc(4096);
    display = malloc(sizeof(*display)); baseline = malloc(sizeof(*baseline)); frame = malloc(sizeof(*frame));
    if (!menu || !stabg || !fb || !vram || !cram || !display || !baseline || !frame ||
        !read_file(menu_path, menu, 89060) || !read_file(stabg_path, stabg, 53744) ||
        !read_dump(capture, "vdp1-fbs.bin", fb, 0x80000U) ||
        !read_dump(capture, "vdp2-vram.bin", vram, 0x80000U) ||
        !read_dump(capture, "vdp2-cram.bin", cram, 4096) ||
        !read_dump(capture, "vdp2-registers.bin", registers, sizeof(registers)) ||
        fingerprint(fb, 0x80000U) != UINT64_C(0xb0e5e19559e652b5) ||
        fingerprint(vram, 0x80000U) != UINT64_C(0x1bca631b6500a9c6) ||
        fingerprint(cram, 4096) != UINT64_C(0x54057c8d63f03f81) ||
        fingerprint(registers, sizeof(registers)) != UINT64_C(0x4b23df9fb461fcfa) ||
        !nexus_v1_hud_leader_marker_load(menu, 89060, 1, &marker)) goto done;
    nexus_ui_manager_init(&ui); initialized = 1;
    if (nexus_ui_load_stabg(&ui, stabg, 53744, NULL) <= 0) goto done;
    memset(display, 0, sizeof(*display));
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        size_t off = 262144U + ((i / NEXUS_FB_W) * 512U + i % NEXUS_FB_W) * 2U;
        display->words[i] = (uint16_t)(((uint16_t)fb[off] << 8U) | fb[off + 1U]);
    }
    scene.display = display; scene.vram = vram; scene.vram_size = 0x80000U;
    scene.cram = cram; scene.cram_size = 4096;
    scene.registers = registers; scene.registers_size = sizeof(registers);
    scene.display_state_verified = 1;
    if (!nexus_v1_vdp2_scene_compose_gameplay(baseline, &scene, &composition)) goto done;
    {
        const char *dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
        char path[4096];
        uint8_t *dm = malloc(555144), *roster = malloc(72332);
        uint8_t *indices = calloc(NEXUS_FB_W * NEXUS_FB_H, 1);
        Nexus_PanelRect bars[12], inv[4], equip[8];
        Nexus_V1_ChampionPool pool = {0};
        int n, count = 0, ok = dir && dm && roster && indices;
        if (ok) {
            n = snprintf(path, sizeof(path), "%s/DM.BIN", dir);
            ok = n > 0 && (size_t)n < sizeof(path) && read_file(path, dm, 555144);
        }
        if (ok) {
            n = snprintf(path, sizeof(path), "%s/RLOWFIX.BIN", dir);
            ok = n > 0 && (size_t)n < sizeof(path) && read_file(path, roster, 72332) &&
                fingerprint(roster, 72332) == UINT64_C(0x502ca7bf4563457b) &&
                !nexus_v1_champion_panel_parse_dm_bin(dm, 555144, bars, inv, equip) &&
                nexus_v1_champions_init_from_rlowfix(&pool, roster, 72332);
        }
        if (ok) for (int row = 0; row < pool.champion_count && count < 4; ++row) {
            const Nexus_V1_Champion *c = &pool.champions[row];
            if (c->max_health > 0 && c->max_stamina > 0 && c->max_mana > 0)
                pool.party[count++] = row;
        }
        pool.party_count = count;
        if (ok) ok = count == 4 && verify_face_staging(getenv("FIRESTAFF_NEXUS_DATA_DIR"), &pool);
        if (ok) ok = count == 4 && nexus_v1_hud_build_full_stat_indices(&ui, bars,
            &pool, &scene, indices, NEXUS_FB_W * NEXUS_FB_H) == 4 &&
            indices[18U * NEXUS_FB_W + 17U] == 0x13U;
        {
            const char *partial = getenv("FIRESTAFF_NEXUS_HUD_PARTIAL_CAPTURE_DIR");
            if (ok && partial && *partial)
                ok = verify_partial_composition(partial, &scene, &ui, &marker, bars, &pool);
        }
        /* The frame has two populated panels. Verify the common interior
         * and gaps; the top three rows differ from the full-bar capture. */
        if (ok) for (unsigned slot = 0; slot < 2; ++slot)
            for (unsigned y = 21; y < 42; ++y)
                for (unsigned x = 17 + 64 * slot; x < 31 + 64 * slot; ++x)
                    if (indices[y * NEXUS_FB_W + x] != vram[y * 512U + x]) ok = 0;
        if (ok) {
            Nexus_V1_HudSceneInput live = {0};
            Nexus_V1_HudSceneReceipt hud_receipt;
            Nexus_V1_Vdp2SceneFrame *plain = malloc(sizeof(*plain));
            uint8_t saved[2][24][14];
            pool.party_count = 2; pool.leader_index = 0;
            live.scene = &scene; live.ui = &ui; live.marker = &marker;
            live.character_base = 0x20000U; live.name_page_base = 0x60000U;
            live.display_panels_present = 1;
            live.marker_state.display_state_verified = 1;
            live.marker_state.sys_clip_h = 319; live.marker_state.sys_clip_v = 223;
            live.marker_command_index = 80;
            ok = plain && nexus_v1_hud_scene_bind_party(&live, &pool);
            for (unsigned slot = 0; slot < 2; ++slot)
                for (unsigned y = 0; y < 24; ++y) {
                    uint8_t *p = vram + (18U + y) * 512U + 17U + 64U * slot;
                    memcpy(saved[slot][y], p, 14); memset(p, 0, 14);
                }
            if (ok) {
                live.stat_rects = NULL;
                ok = nexus_v1_hud_scene_compose(plain, &live, &hud_receipt);
                live.stat_rects = bars;
                ok = ok && nexus_v1_hud_scene_compose(frame, &live, &hud_receipt) &&
                    memcmp(frame, plain, sizeof(*frame)) != 0;
            }
            for (unsigned slot = 0; slot < 2; ++slot)
                for (unsigned y = 0; y < 24; ++y)
                    memcpy(vram + (18U + y) * 512U + 17U + 64U * slot,
                           saved[slot][y], 14);
            free(plain);
        }
        free(indices); free(roster); free(dm);
        if (!ok) { fprintf(stderr, "FAIL: captured NBG0 stat palette binding\n"); goto done; }
    }
    {
        /* Reproject real bitmap pixels through shifted static and scanline
         * accumulators. Compare against the same VRAM with the pixels intact. */
        const size_t size = NEXUS_FB_W * NEXUS_FB_H;
        uint8_t *overlay = calloc(size, 1);
        Nexus_V1_Vdp2SceneFrame *reference = malloc(sizeof(*reference));
        uint8_t saved_regs[8];
        Nexus_V1_Vdp2GameplayWorkspace *vdp2 = nexus_v1_vdp2_gameplay_workspace_create();
        Nexus_V1_Vdp2YmirNbg0RowState row = {0};
        int ok = overlay && reference && vdp2;
        if (ok) {
            for (unsigned y = 18; y < 42; ++y)
                for (unsigned x = 17; x < 31; ++x)
                    overlay[y * NEXUS_FB_W + x] = vram[y * 512U + x];
            memcpy(saved_regs, registers + 0x70, sizeof(saved_regs));
            registers[0x70] = 0; registers[0x71] = 7; registers[0x72] = 0;
            registers[0x74] = 0; registers[0x75] = 3; registers[0x76] = 0;
            row.row_count = NEXUS_FB_H;
            row.scroll_h_11_8 = 7U << 8U; row.scroll_v_11_8 = 3U << 8U;
            row.increment_h_8_8 = row.increment_v_8_8 = 256;
            ok = nexus_v1_vdp2_scene_compose_gameplay_workspace(reference, &scene,
                NULL, 0, NULL, 0, NULL, 0, 0, vdp2, &composition);
            for (unsigned y = 18; y < 42; ++y)
                for (unsigned x = 17; x < 31; ++x)
                    if (overlay[y * NEXUS_FB_W + x]) vram[y * 512U + x] = 0;
            ok = ok && nexus_v1_vdp2_scene_compose_gameplay_workspace(frame, &scene,
                NULL, 0, NULL, 0, NULL, 0, 0, vdp2, &composition) &&
                memcmp(frame, reference, sizeof(*frame)) != 0;
            ok = ok && nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(frame, &scene,
                NULL, 0, NULL, 0, NULL, 0, 0, vdp2, overlay, size, &composition) &&
                !memcmp(frame, reference, sizeof(*frame));
            ok = ok && nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(frame, &scene,
                &row, 1, NULL, 0, NULL, 0, 1, vdp2, overlay, size, &composition) &&
                !memcmp(frame, reference, sizeof(*frame));
            for (unsigned y = 18; y < 42; ++y)
                for (unsigned x = 17; x < 31; ++x)
                    if (overlay[y * NEXUS_FB_W + x]) vram[y * 512U + x] = overlay[y * NEXUS_FB_W + x];
            /* Two different fractional accumulators exercise line boundaries,
             * repeated source pixels and bitmap wrapping. */
            if (ok) {
                Nexus_V1_Vdp2YmirNbg0RowState split[2] = {0};
                split[0].row_count = 20;
                split[0].scroll_h_11_8 = 510U << 8U;
                split[0].scroll_v_11_8 = 250U << 8U;
                split[0].increment_h_8_8 = 0x180;
                split[0].increment_v_8_8 = 0x180;
                split[0].fractional_scroll_x_11_8 = 0x80;
                split[1].first_output_row = 20;
                split[1].row_count = NEXUS_FB_H - 20;
                split[1].scroll_h_11_8 = 9U << 8U;
                split[1].scroll_v_11_8 = 19U << 8U;
                split[1].increment_h_8_8 = 0xc0;
                split[1].increment_v_8_8 = 0x100;
                split[1].fractional_scroll_y_11_8 = 0x80;
                ok = nexus_v1_vdp2_scene_compose_gameplay_workspace(reference,
                    &scene, split, 2, NULL, 0, NULL, 0, 1, vdp2, &composition);
                for (unsigned y = 18; y < 42; ++y)
                    for (unsigned x = 17; x < 31; ++x)
                        if (overlay[y * NEXUS_FB_W + x]) vram[y * 512U + x] = 0;
                ok = ok && nexus_v1_vdp2_scene_compose_gameplay_workspace(frame,
                    &scene, split, 2, NULL, 0, NULL, 0, 1, vdp2, &composition) &&
                    memcmp(frame, reference, sizeof(*frame)) != 0;
                ok = ok && nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(frame,
                    &scene, split, 2, NULL, 0, NULL, 0, 1, vdp2, overlay, size,
                    &composition) && !memcmp(frame, reference, sizeof(*frame));
                for (unsigned y = 18; y < 42; ++y)
                    for (unsigned x = 17; x < 31; ++x)
                        if (overlay[y * NEXUS_FB_W + x])
                            vram[y * 512U + x] = overlay[y * NEXUS_FB_W + x];
            }
            memcpy(registers + 0x70, saved_regs, sizeof(saved_regs));
        }
        free(reference); free(overlay); nexus_v1_vdp2_gameplay_workspace_destroy(vdp2);
        if (!ok) { fprintf(stderr, "FAIL: scrolled NBG0 bitmap overlay\n"); goto done; }
    }
    {
        /* Diagnostic NBG0 indices over the authentic priority stack. A
         * winning VDP1 pixel must remain unchanged, while visible NBG0
         * pixels can change. */
        uint8_t *overlay = malloc(NEXUS_FB_W * NEXUS_FB_H);
        Nexus_V1_Vdp2GameplayWorkspace *vdp2 = nexus_v1_vdp2_gameplay_workspace_create();
        unsigned winning_sprites = 0, changed_pixels = 0;
        int ok = overlay && vdp2;
        if (ok) {
            memset(overlay, 0x11, NEXUS_FB_W * NEXUS_FB_H);
            ok = nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(frame, &scene,
                NULL, 0, NULL, 0, NULL, 0, 0, vdp2, overlay,
                NEXUS_FB_W * NEXUS_FB_H, &composition);
        }
        if (ok) for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
            uint16_t sprite = display->words[i];
            unsigned index = sprite & 0x8000U ? 0U : (sprite >> 12U) & 7U;
            unsigned off = 0xf0U + 2U * (index / 2U);
            unsigned priority = registers[off + (index % 2U ? 0U : 1U)] & 7U;
            unsigned nbg_priority = 4U | ((registers[0x2d] >> 5U) & 1U);
            if (sprite && sprite != 0x8000U &&
                ((sprite & 0x8000U) || (sprite & 0x03ffU) != 0x03feU) &&
                priority >= nbg_priority) {
                ++winning_sprites;
                if (frame->rgba[i] != baseline->rgba[i]) { ok = 0; break; }
            }
            if (frame->rgba[i] != baseline->rgba[i]) ++changed_pixels;
        }
        nexus_v1_vdp2_gameplay_workspace_destroy(vdp2);
        free(overlay);
        if (!ok || !winning_sprites || !changed_pixels) goto done;
    }
    for (i = 0; i < sizeof(marker.pixels); ++i) if (marker.pixels[i]) {
        size_t x = 64U + i % 16U, y = 4U + i / 16U;
        display->words[y * NEXUS_FB_W + x] = 0;
    }
    hud.scene = &scene; hud.ui = &ui; hud.marker = &marker;
    hud.party_count = 2; hud.leader_slot = 0;
    hud.character_base = 0x20000U; hud.name_page_base = 0x60000U;
    hud.marker_state.display_state_verified = 1;
    hud.marker_state.sys_clip_h = 319; hud.marker_state.sys_clip_v = 223;
    hud.marker_command_index = 80;
    {
        Nexus_V1_HudSceneInput detected = hud, saved;
        if (!nexus_v1_hud_scene_bind_capture(&detected, &scene) ||
            detected.party_count != 2 || detected.leader_slot != 0 ||
            !detected.display_panels_present) goto done;
        saved = detected;
        cram[2U * 20U] ^= 1U;
        if (nexus_v1_hud_scene_bind_capture(&detected, &scene) ||
            memcmp(&detected, &saved, sizeof(saved))) goto done;
        cram[2U * 20U] ^= 1U;
    }
    memset(frame, 0x55, sizeof(*frame));
    hud.name_page_base = 0x40000U;
    if (nexus_v1_hud_scene_compose(frame, &hud, &receipt) || frame->rgba[0] != UINT32_C(0x55555555))
        goto done;
    hud.name_page_base = 0x60000U;
    if (!nexus_v1_hud_scene_compose(frame, &hud, &receipt) ||
        !receipt.marker.valid || !receipt.composition.valid) {
        fprintf(stderr, "HUD composition rejected\n"); goto done;
    }
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) if (frame->rgba[i] != baseline->rgba[i]) {
        fprintf(stderr, "HUD composition mismatch at %zu,%zu\n", i % NEXUS_FB_W, i / NEXUS_FB_W);
        goto done;
    }
    {
        Nexus_V1_Vdp2SceneInput restored_scene = scene;
        Nexus_V1_HudSceneInput restored = hud;
        uint8_t *names = malloc(0x80000U);
        int ok;
        if (!names) goto done;
        memcpy(names, vram, 0x80000U);
        for (size_t y = 0; y < 6U; ++y) for (size_t x = 1; x < 17U; ++x)
            memcpy(names + 0x60000U + (y * 64U + x) * 4U, names + 0x60000U, 4U);
        restored_scene.vram = names;
        restored.scene = &restored_scene;
        restored.display_panels_present = 1;
        restored.initialize_stabg_tiles = 1;
        ok = nexus_v1_hud_scene_compose(frame, &restored, &receipt) &&
            !memcmp(frame, baseline, sizeof(*frame));
        free(names);
        if (!ok) goto done;
    }
    workspace = nexus_v1_hud_scene_workspace_create();
    if (!workspace) goto done;
    hud.workspace = workspace;
    for (i = 0; i < 3; ++i) {
        memset(frame, 0x55, sizeof(*frame));
        if (!nexus_v1_hud_scene_compose(frame, &hud, &receipt) ||
            memcmp(frame, baseline, sizeof(*frame)) ||
            !receipt.marker.valid || !receipt.composition.valid) goto done;
        hud.name_page_base = 0x40000U;
        memset(frame, 0x55, sizeof(*frame));
        if (nexus_v1_hud_scene_compose(frame, &hud, &receipt) ||
            frame->rgba[0] != UINT32_C(0x55555555)) goto done;
        hud.name_page_base = 0x60000U;
    }
    {
        Nexus_V1_ChampionPool pool = {0};
        Nexus_V1_HudSceneInput changed = hud, reference = hud;
        Nexus_V1_Vdp2SceneInput clean_scene = scene;
        uint8_t *clean = malloc(0x80000U);
        size_t row, col;
        if (!clean) goto done;
        memcpy(clean, vram, 0x80000U);
        clean_scene.vram = clean;
        /* The empty retail slots have zero NBG0 pixels. Remove the
         * second group's bitmap along with its NBG2 panel. */
        for (row = 18; row < 42; ++row)
            memset(clean + row * 512U + 81U, 0, 14U);
        for (row = 0; row < 6; ++row) for (col = 9; col < 17; ++col)
            memcpy(clean + 0x60000U + (row * 64U + col) * 4U, vram + 0x60000U, 4);
        reference.scene = &clean_scene;
        reference.party_count = 1;
        pool.champion_count = pool.party_count = 1;
        pool.champions[0].alive = 1;
        changed.display_panels_present = 1;
        if (!nexus_v1_hud_scene_bind_party(&changed, &pool) ||
            changed.display_panels_present || changed.replaced_panel_count != 2 ||
            !nexus_v1_hud_scene_compose(frame, &changed, &receipt) ||
            !nexus_v1_hud_scene_compose(baseline, &reference, &receipt) ||
            memcmp(frame, baseline, sizeof(*frame))) {
            free(clean); goto done;
        }
        {
            const char *dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
            char path[4096];
            uint8_t *dm = malloc(555144U);
            int n = dir ? snprintf(path, sizeof(path), "%s/DM.BIN", dir) : -1;
            int ok = dm && n > 0 && (size_t)n < sizeof(path) &&
                read_file(path, dm, 555144U);
            if (ok) {
                uint8_t *names = malloc(0x80000U);
                if (!names) ok = 0;
                else {
                    memcpy(names, clean, 0x80000U);
                    ok = nexus_v1_stabg_nbg2_rebuild_names(dm, 555144U, 1, 1,
                        names, 0x80000U) &&
                        !memcmp(names + 0x60004U, names + 0x60000U, 4U);
                    free(names);
                }
                changed.name_source_dm = dm;
                changed.name_source_dm_size = 555144U;
                changed.name_source_verified = 1;
                ok = ok && nexus_v1_hud_scene_compose(frame, &changed, &receipt) &&
                    !memcmp(frame, baseline, sizeof(*frame));
                changed.name_source_dm = NULL;
                changed.name_source_dm_size = 0;
                changed.name_source_verified = 0;
            }
            free(dm);
            if (!ok) { free(clean); goto done; }
        }
        /* An unknown bitmap pixel must not be erased as a captured bar. */
        clean[20U * 512U + 81U] = 0x7fU;
        {
            Nexus_V1_Vdp2SceneInput invalid_scene = scene;
            invalid_scene.vram = clean;
            changed.scene = &invalid_scene;
            memset(frame, 0x55, sizeof(*frame));
            if (nexus_v1_hud_scene_compose(frame, &changed, &receipt) ||
                frame->rgba[0] != UINT32_C(0x55555555)) {
                free(clean); goto done;
            }
        }
        memcpy(clean, vram, 0x80000U);
        /* Reject a nontransparent margin rather than erasing other graphics. */
        clean_scene.vram = vram;
        clean[0x64000U] = 1;
        {
            Nexus_V1_Vdp2SceneInput invalid_scene = scene;
            invalid_scene.vram = clean;
            changed.scene = &invalid_scene;
            memset(frame, 0x55, sizeof(*frame));
            if (nexus_v1_hud_scene_compose(frame, &changed, &receipt) ||
                frame->rgba[0] != UINT32_C(0x55555555)) {
                free(clean); goto done;
            }
        }
        free(clean);
        if (!nexus_v1_hud_scene_compose(baseline, &hud, &receipt)) goto done;
    }
    {
        /* Removing the last party member clears both captured bitmap groups
         * and both NBG2 panels. Compare with an independently cleared copy. */
        Nexus_V1_ChampionPool pool = {0};
        Nexus_V1_HudSceneInput changed = hud, reference = hud;
        Nexus_V1_Vdp2SceneInput clean_scene = scene;
        uint8_t *clean = malloc(0x80000U);
        if (!clean) goto done;
        memcpy(clean, vram, 0x80000U);
        clean_scene.vram = clean;
        for (unsigned y = 18; y < 42; ++y)
            for (unsigned slot = 0; slot < 2; ++slot)
                memset(clean + y * 512U + 17U + slot * 64U, 0, 14U);
        for (unsigned row = 0; row < 6; ++row)
            for (unsigned col = 1; col < 17; ++col)
                memcpy(clean + 0x60000U + (row * 64U + col) * 4U,
                    vram + 0x60000U, 4);
        reference.scene = &clean_scene;
        reference.party_count = 0;
        reference.leader_slot = -1;
        pool.champion_count = 1;
        pool.leader_index = -1;
        changed.display_panels_present = 1;
        if (!nexus_v1_hud_scene_bind_party(&changed, &pool) ||
            !nexus_v1_hud_scene_compose(frame, &changed, &receipt) ||
            !nexus_v1_hud_scene_compose(baseline, &reference, &receipt) ||
            memcmp(frame, baseline, sizeof(*frame))) {
            free(clean); goto done;
        }
        free(clean);
        if (!nexus_v1_hud_scene_compose(baseline, &hud, &receipt)) goto done;
    }
    {
        Nexus_V1_ChampionPool pool = {0};
        size_t count, leader;
        pool.champion_count = 4;
        for (i = 0; i < 4; ++i) {
            pool.party[i] = (int)i;
            pool.champions[i].alive = 1;
        }
        for (count = 1; count <= 4; ++count) {
            pool.party_count = (int)count;
            for (leader = 0; leader < count; ++leader) {
                pool.leader_index = (int)leader;
                if (!nexus_v1_hud_scene_bind_party(&hud, &pool) ||
                    !nexus_v1_hud_scene_compose(frame, &hud, &receipt) ||
                    !receipt.marker.valid || receipt.marker.pixels_written <= 0 ||
                    !receipt.composition.valid || hud.leader_slot != (int)leader ||
                    hud.party_count != count) goto done;
            }
        }
    }
    {
        Nexus_V1_Vdp2YmirNbg0RowState row = {0};
        Nexus_V1_Vdp2YmirNbg0RowState *nbg1;
        Nexus_V1_Vdp2Nbg2LineState *nbg2;
        uint8_t *snapshots;
        int scanline_ok = 0;
        row.row_count = NEXUS_FB_H;
        row.scroll_h_11_8 = (uint32_t)((registers[0x70] << 8U) | registers[0x71]) << 8U |
                            registers[0x72];
        row.scroll_v_11_8 = (uint32_t)((registers[0x74] << 8U) | registers[0x75]) << 8U |
                            registers[0x76];
        row.increment_h_8_8 = (uint16_t)(((registers[0x78] << 8U | registers[0x79]) & 7U) << 8U |
                                         registers[0x7a]);
        row.increment_v_8_8 = (uint16_t)(((registers[0x7c] << 8U | registers[0x7d]) & 7U) << 8U |
                                         registers[0x7e]);
        hud.party_count = 2; hud.leader_slot = 0;
        hud.nbg0_rows = &row; hud.nbg0_row_count = 1; hud.nbg0_rows_verified = 1;
        if (!nexus_v1_hud_scene_compose(frame, &hud, &receipt) ||
            memcmp(frame, baseline, sizeof(*frame))) goto done;
        memset(frame, 0x55, sizeof(*frame));
        hud.nbg0_rows_verified = 0;
        if (nexus_v1_hud_scene_compose(frame, &hud, &receipt) ||
            frame->rgba[0] != UINT32_C(0x55555555)) goto done;
        nbg1 = malloc(NEXUS_FB_H * sizeof(*nbg1));
        nbg2 = malloc(NEXUS_FB_H * sizeof(*nbg2));
        snapshots = malloc(NEXUS_FB_H * sizeof(registers));
        if (!nbg1 || !nbg2 || !snapshots) {
            free(snapshots); free(nbg2); free(nbg1); goto done;
        }
        for (i = 0; i < NEXUS_FB_H; ++i)
            memcpy(snapshots + i * sizeof(registers), registers, sizeof(registers));
        hud.nbg0_rows = NULL; hud.nbg0_row_count = 0; hud.nbg0_rows_verified = 0;
        hud.line_registers = snapshots; hud.line_register_stride = sizeof(registers);
        hud.line_register_count = NEXUS_FB_H; hud.line_registers_verified = 1;
        scanline_ok = nexus_v1_hud_scene_compose(frame, &hud, &receipt) &&
            !memcmp(frame, baseline, sizeof(*frame));
        memset(frame, 0x55, sizeof(*frame));
        snapshots[(NEXUS_FB_H - 1U) * sizeof(registers) + 0xe5U] ^= 1U;
        scanline_ok = scanline_ok && !nexus_v1_hud_scene_compose(frame, &hud, &receipt) &&
            frame->rgba[0] == UINT32_C(0x55555555);
        snapshots[(NEXUS_FB_H - 1U) * sizeof(registers) + 0xe5U] ^= 1U;
        hud.line_registers = NULL; hud.line_register_stride = 0;
        hud.line_register_count = 0; hud.line_registers_verified = 0;
        hud.nbg0_rows = &row; hud.nbg0_row_count = 1; hud.nbg0_rows_verified = 1;
        if (nexus_v1_vdp2_scene_build_normal_rows(nbg1, NEXUS_FB_H, snapshots,
                sizeof(registers), NEXUS_FB_H, 1U) &&
            nexus_v1_vdp2_scene_build_nbg2_lines(nbg2, NEXUS_FB_H, snapshots,
                sizeof(registers), NEXUS_FB_H)) {
            hud.nbg0_rows_verified = 1;
            hud.nbg1_rows = nbg1; hud.nbg1_row_count = NEXUS_FB_H;
            hud.nbg2_lines = nbg2; hud.nbg2_line_count = NEXUS_FB_H;
            scanline_ok = scanline_ok && nexus_v1_hud_scene_compose(frame, &hud, &receipt) &&
                !memcmp(frame, baseline, sizeof(*frame));
            memset(frame, 0x55, sizeof(*frame));
            hud.nbg2_line_count--;
            scanline_ok = scanline_ok && !nexus_v1_hud_scene_compose(frame, &hud, &receipt) &&
                frame->rgba[0] == UINT32_C(0x55555555);
        }
        free(snapshots); free(nbg2); free(nbg1);
        if (!scanline_ok) goto done;
        hud.nbg0_rows = NULL; hud.nbg0_row_count = 0;
        hud.nbg1_rows = NULL; hud.nbg1_row_count = 0;
        hud.nbg2_lines = NULL; hud.nbg2_line_count = 0; hud.nbg0_rows_verified = 0;
    }
    puts("PASS: native party selection composes every supported HUD slot");
    puts("PASS: source STABG and leader marker reconstruct the retail HUD in the composed frame");
    result = 0;
done:
    nexus_v1_hud_scene_workspace_destroy(workspace);
    if (initialized) nexus_ui_manager_free(&ui);
    free(frame); free(baseline); free(display); free(cram); free(vram); free(fb); free(stabg); free(menu);
    return result;
}
