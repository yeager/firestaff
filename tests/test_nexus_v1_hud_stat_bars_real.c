#include "nexus_v1_hud_scene.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_asset(const char *dir, const char *name, uint8_t *data, size_t size)
{
    char path[4096];
    FILE *f;
    int n = snprintf(path, sizeof(path), "%s/%s", dir, name), ok;
    if (n < 0 || (size_t)n >= sizeof(path) || !(f = fopen(path, "rb"))) return 0;
    ok = fread(data, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static int read_capture(const char *dir, const char *name, uint8_t *data,
    size_t size, uint64_t expected)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!read_asset(dir, name, data, size)) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == expected;
}

static int verify_partial_capture(const char *dir, const Nexus_UI_Manager *ui,
    const Nexus_PanelRect *bars, Nexus_V1_ChampionPool *pool)
{
    uint8_t *ram = malloc(0x100000), *vram = malloc(0x80000);
    uint8_t cram[4096], regs[512], *indices = calloc(320U * 224U, 1);
    uint8_t *rgba = calloc(320U * 224U, 4);
    Nexus_V1_Vdp2SceneInput display = {0};
    Nexus_V1_ChampionPool captured = *pool;
    int ok = 0;
    if (!ram || !vram || !indices || !rgba ||
        !read_capture(dir, "wram-hi.bin", ram, 0x100000, UINT64_C(0xe2bd61cccba26c1f)) ||
        !read_capture(dir, "vdp2-vram.bin", vram, 0x80000, UINT64_C(0x9237287ea692614d)) ||
        !read_capture(dir, "vdp2-cram.bin", cram, sizeof(cram), UINT64_C(0x53eda4cea7f47d1d)) ||
        !read_capture(dir, "vdp2-registers.bin", regs, sizeof(regs), UINT64_C(0x3d5c7a364f5378f9)))
        goto done;
    display.registers = regs; display.registers_size = sizeof(regs);
    display.cram = cram; display.cram_size = sizeof(cram);
    display.display_state_verified = 1;
    for (int slot = 0; slot < 4; ++slot) {
        Nexus_V1_Champion *c = &captured.champions[captured.party[slot]];
        int *values[] = {&c->health, &c->max_health, &c->stamina,
                         &c->max_stamina, &c->mana, &c->max_mana};
        for (int field = 0; field < 6; ++field) {
            size_t p = 0x7fba0U + (size_t)slot * 0x13cU + (size_t)field * 4U;
            *values[field] = (int)(((uint32_t)ram[p] << 24) |
                ((uint32_t)ram[p + 1] << 16) | ((uint32_t)ram[p + 2] << 8) | ram[p + 3]);
        }
    }
    if (nexus_v1_hud_build_stat_indices(ui, bars, &captured, &display, indices, 320U * 224U) != 4)
        goto done;
    if (nexus_v1_hud_composite_stat_bars(ui, bars, &captured, rgba, 320U * 224U * 4U) != 4)
        goto done;
    for (unsigned slot = 0; slot < 4; ++slot)
        for (unsigned y = 0; y < 24; ++y) for (unsigned x = 0; x < 14; ++x) {
            size_t screen = (18U + y) * 320U + 17U + slot * 64U + x;
            size_t capture = (18U + y) * 512U + 17U + slot * 64U + x;
            if (indices[screen] != vram[capture]) goto done;
            if (indices[screen]) {
                uint16_t color = ui->surfaces[NEXUS_SURFACE_STABG].source_palette_bgr555[indices[screen]];
                if (rgba[screen * 4] != ((color & 31U) << 3U) ||
                    rgba[screen * 4 + 1] != (((color >> 5U) & 31U) << 3U) ||
                    rgba[screen * 4 + 2] != (((color >> 10U) & 31U) << 3U) ||
                    rgba[screen * 4 + 3] != 255U) goto done;
            } else if (rgba[screen * 4 + 3]) goto done;
        }
    ok = 1;
done:
    free(rgba); free(indices); free(vram); free(ram);
    return ok;
}

int main(void)
{
    const char *dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    /* FNV-1a of each 14x24 RGBA rectangle from the independently
     * captured Ymir NBG0/CRAM and screenshot. Transparent gaps are zero. */
    static const uint64_t expected[4] = {
        UINT64_C(0xd91100013d14a905), UINT64_C(0xc18ea08475faa725),
        UINT64_C(0xb0eae4d89e4eaa25), UINT64_C(0x4d24512dd8a8d1a5)
    };
    uint8_t *dm = NULL, *stabg = NULL, *rlowfix = NULL, *rgba = NULL, *indices = NULL;
    Nexus_PanelRect bars[12], inv[4], equip[8];
    Nexus_V1_ChampionPool pool = {0};
    Nexus_UI_Manager ui;
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t i;
    int slot, x, y, initialized = 0, result = 1, row;
    if (!dir || !*dir) { puts("SKIP: retail Nexus data directory required"); return 77; }
    dm = malloc(555144); stabg = malloc(53744); rlowfix = malloc(74980);
    rgba = calloc(320U * 224U, 4);
    if (!dm || !stabg || !rlowfix || !rgba || !read_asset(dir, "DM.BIN", dm, 555144) ||
        !read_asset(dir, "STABG.BIN", stabg, 53744) ||
        !read_asset(dir, "RLOWFIX.BIN", rlowfix, 74980)) goto done;
    for (i = 0; i < 555144; ++i) { hash ^= dm[i]; hash *= UINT64_C(1099511628211); }
    if (hash != UINT64_C(0x8d82bb551f4c5b67) ||
        nexus_v1_champion_panel_parse_dm_bin(dm, 555144, bars, inv, equip)) goto done;
    nexus_ui_manager_init(&ui); initialized = 1;
    if (nexus_ui_load_stabg(&ui, stabg, 53744, NULL) <= 0) goto done;
    if (!nexus_v1_champions_init_from_rlowfix(&pool, rlowfix, 74980)) goto done;
    /* Select real PLRD rows with three nonzero maxima. PLRD does not encode
     * runtime liveness, so retain the loader's source-row availability. */
    for (slot = 0, row = 0; row < pool.champion_count && slot < 4; ++row) {
        Nexus_V1_Champion *c = &pool.champions[row];
        if (c->max_health <= 0 || c->max_stamina <= 0 || c->max_mana <= 0) continue;
        pool.party[slot++] = row;
    }
    if (slot != 4) goto done;
    pool.party_count = slot;
    if (nexus_v1_hud_composite_full_stat_bars(&ui, bars, &pool, rgba,
            320U * 224U * 4U) != 4) goto done;
    for (slot = 0; slot < 4; ++slot) {
        hash = UINT64_C(14695981039346656037);
        for (y = 18; y < 42; ++y) for (x = 17 + 64 * slot; x < 31 + 64 * slot; ++x) {
            size_t pos = ((size_t)y * 320U + (size_t)x) * 4U;
            for (i = 0; i < 4; ++i) { hash ^= rgba[pos + i]; hash *= UINT64_C(1099511628211); }
        }
        if (hash != expected[slot]) goto done;
    }
    {
        /* Diagnostic display state with the authentic STABG palette. */
        uint8_t registers[0x120] = {0}, cram[4096] = {0};
        Nexus_V1_Vdp2SceneInput display = {0};
        indices = calloc(320U * 224U, 1);
        if (!indices) goto done;
        registers[0x21] = 1; registers[0x29] = 0x13;
        display.registers = registers; display.registers_size = sizeof(registers);
        display.cram = cram; display.cram_size = sizeof(cram);
        display.display_state_verified = 1;
        for (i = 0; i < 256; ++i) {
            uint16_t color = ui.surfaces[NEXUS_SURFACE_STABG].source_palette_bgr555[i];
            cram[i * 2] = (uint8_t)(color >> 8);
            cram[i * 2 + 1] = (uint8_t)color;
        }
        if (nexus_v1_hud_build_full_stat_indices(&ui, bars, &pool, &display,
                indices, 320U * 224U) != 4) goto done;
        for (i = 0; i < 320U * 224U; ++i) if (indices[i]) {
            uint16_t color = ui.surfaces[NEXUS_SURFACE_STABG].source_palette_bgr555[indices[i]];
            if (rgba[i * 4] != ((color & 31U) << 3U) ||
                rgba[i * 4 + 1] != (((color >> 5U) & 31U) << 3U) ||
                rgba[i * 4 + 2] != (((color >> 10U) & 31U) << 3U) ||
                rgba[i * 4 + 3] != 255U) goto done;
        }
        /* A malformed final party slot must not publish earlier bars. */
        {
            Nexus_V1_Champion *last = &pool.champions[pool.party[3]];
            Nexus_V1_Champion saved = *last;
            last->mana = 1;
            last->max_mana = 0;
            memset(indices, 0x55, 320U * 224U);
            memset(rgba, 0x55, 320U * 224U * 4U);
            if (nexus_v1_hud_build_stat_indices(&ui, bars, &pool, &display,
                    indices, 320U * 224U) ||
                nexus_v1_hud_composite_stat_bars(&ui, bars, &pool,
                    rgba, 320U * 224U * 4U)) goto done;
            for (i = 0; i < 320U * 224U; ++i)
                if (indices[i] != 0x55 || rgba[i * 4] != 0x55 ||
                    rgba[i * 4 + 1] != 0x55 || rgba[i * 4 + 2] != 0x55 ||
                    rgba[i * 4 + 3] != 0x55) goto done;
            *last = saved;
        }
        /* Other bitmap sizes and VRAM banks cannot use this source layout. */
        memset(indices, 0x55, 320U * 224U);
        registers[0x29] ^= 4U;
        if (nexus_v1_hud_build_full_stat_indices(&ui, bars, &pool, &display,
                indices, 320U * 224U) || indices[18U * 320U + 17U] != 0x55) goto done;
        registers[0x29] ^= 4U;
        registers[0x3d] = 1U;
        if (nexus_v1_hud_build_full_stat_indices(&ui, bars, &pool, &display,
                indices, 320U * 224U) || indices[18U * 320U + 17U] != 0x55) goto done;
        registers[0x3d] = 0U;
        cram[0x22] ^= 1U;
        if (nexus_v1_hud_build_full_stat_indices(&ui, bars, &pool, &display,
                indices, 320U * 224U) || indices[0] != 0x55 ||
            indices[18U * 320U + 17U] != 0x55) goto done;
    }
    {
        const char *capture = getenv("FIRESTAFF_NEXUS_HUD_PARTIAL_CAPTURE_DIR");
        if (capture && *capture && !verify_partial_capture(capture, &ui, bars, &pool))
            goto done;
    }
    memset(rgba, 0, 320U * 224U * 4U);
    pool.champions[pool.party[1]].health = 0;
    if (nexus_v1_hud_composite_full_stat_bars(&ui, bars, &pool, rgba,
            320U * 224U * 4U) != 3 || rgba[(18U * 320U + 81U) * 4U + 3U]) goto done;
    pool.party[1] = pool.party[0];
    if (nexus_v1_hud_composite_full_stat_bars(&ui, bars, &pool, rgba,
            320U * 224U * 4U) != 0) goto done;
    puts("PASS: four retail full-stat raster hashes and partial-group guard");
    result = 0;
done:
    if (initialized) nexus_ui_manager_free(&ui);
    free(indices); free(rgba); free(rlowfix); free(stabg); free(dm);
    return result;
}
