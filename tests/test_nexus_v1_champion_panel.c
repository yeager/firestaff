
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nexus_v1_champion_panel.h"
#include "nexus_v1_engine.h"

int main(void) {
    int fail = 0;
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    Nexus_V1_Engine source_engine;
    int size = 0;
    uint8_t *data;
    Nexus_PanelRect stat_bars[NEXUS_STAT_BAR_RECT_COUNT];
    Nexus_PanelRect inv_slots[NEXUS_INV_SLOT_RECT_COUNT];
    Nexus_PanelRect equip_slots[NEXUS_EQUIP_SLOT_RECT_COUNT];
    Nexus_HudElement hud_layout[NEXUS_HUD_LAYOUT_ENTRY_COUNT];
    Nexus_HitRect hud_hit_rects[NEXUS_HIT_RECT_COUNT];
    size_t hud_layout_count = 0U;
    size_t hud_hit_rect_count = 0U;
    const Nexus_PanelRect* r;

    if (!root || !root[0]) root = ".firestaff/data/nexus";
    memset(&source_engine, 0, sizeof(source_engine));
    if (nexus_v1_init(&source_engine, root) != 0) {
        puts("SKIP: retail Nexus source is unavailable");
        return 77;
    }
    data = nexus_v1_read_file(&source_engine, "DM.BIN", &size);
    if (!data || size <= 0) {
        free(data);
        nexus_v1_shutdown(&source_engine);
        puts("SKIP: retail Nexus source has no readable DM.BIN member");
        return 77;
    }
    if (!source_engine.champion_panel_source.canonical_hash_verified) {
        free(data);
        nexus_v1_shutdown(&source_engine);
        fprintf(stderr, "FAIL: DM.BIN is not an authenticated retail source\n");
        return 1;
    }
    nexus_v1_shutdown(&source_engine);
    if (nexus_v1_champion_panel_parse_dm_bin(
            data, (size_t)size, stat_bars, inv_slots, equip_slots) != 0) {
        free(data);
        fprintf(stderr, "FAIL: retail DM.BIN panel tables did not parse\n");
        return 1;
    }
    {
        uint8_t *mutated = (uint8_t *)malloc((size_t)size);
        if (!mutated) {
            free(data);
            return 77;
        }
        memcpy(mutated, data, (size_t)size);
        mutated[NEXUS_PANEL_STAT_OFFSET + 8U] = 0;
        mutated[NEXUS_PANEL_STAT_OFFSET + 9U] = 0x29;
        if (nexus_v1_champion_panel_parse_dm_bin(
                mutated, (size_t)size, stat_bars, inv_slots,
                equip_slots) == 0) {
            free(mutated);
            free(data);
            fprintf(stderr, "FAIL: HUD panel parser accepted wrong action family\n");
            return 1;
        }
        free(mutated);
        if (nexus_v1_champion_panel_parse_dm_bin(
                data, (size_t)size, stat_bars, inv_slots,
                equip_slots) != 0) {
            free(data);
            fprintf(stderr, "FAIL: retail HUD panel tables did not reparse\n");
            return 1;
        }
    }
    if (nexus_v1_hud_layout_parse_dm_bin(
            data, (size_t)size, hud_layout, NEXUS_HUD_LAYOUT_ENTRY_COUNT,
            &hud_layout_count) != 0 ||
        nexus_v1_hud_hit_rects_parse_dm_bin(
            data, (size_t)size, hud_hit_rects, NEXUS_HIT_RECT_COUNT,
            &hud_hit_rect_count) != 0 ||
        hud_layout_count != NEXUS_HUD_LAYOUT_ENTRY_COUNT ||
        hud_hit_rect_count != NEXUS_HIT_RECT_COUNT) {
        free(data);
        fprintf(stderr, "FAIL: retail DM.BIN HUD layout/hit tables did not parse\n");
        return 1;
    }

    {
        Nexus_V1_Engine engine;
        Nexus_PanelRect engine_stats[NEXUS_STAT_BAR_RECT_COUNT];
        Nexus_PanelRect engine_inv[NEXUS_INV_SLOT_RECT_COUNT];
        Nexus_PanelRect engine_equip[NEXUS_EQUIP_SLOT_RECT_COUNT];
        Nexus_HudElement engine_hud_layout[NEXUS_HUD_LAYOUT_ENTRY_COUNT];
        Nexus_HitRect engine_hud_hit_rects[NEXUS_HIT_RECT_COUNT];
        size_t engine_hud_layout_count = 0U;
        size_t engine_hud_hit_rect_count = 0U;
        memset(&engine, 0, sizeof(engine));
        if (nexus_v1_champion_panel_geometry_ready(&engine) ||
            nexus_v1_champion_panel_geometry(
                &engine, engine_stats, engine_inv, engine_equip) == 0) {
            free(data);
            fprintf(stderr, "FAIL: uninitialized engine exposed HUD geometry\n");
            return 1;
        }
        if (nexus_v1_hud_geometry_ready(&engine) ||
            nexus_v1_hud_geometry(&engine, engine_hud_layout,
                                  engine_hud_hit_rects,
                                  &engine_hud_layout_count,
                                  &engine_hud_hit_rect_count) != 0) {
            free(data);
            fprintf(stderr, "FAIL: uninitialized engine exposed HUD tables\n");
            return 1;
        }
        if (nexus_v1_init(&engine, root) != 0 ||
            !nexus_v1_champion_panel_geometry_ready(&engine) ||
            nexus_v1_champion_panel_geometry(
                &engine, engine_stats, engine_inv, engine_equip) != 0 ||
            memcmp(engine_stats, stat_bars, sizeof(stat_bars)) != 0 ||
            memcmp(engine_inv, inv_slots, sizeof(inv_slots)) != 0 ||
            memcmp(engine_equip, equip_slots, sizeof(equip_slots)) != 0 ||
            !nexus_v1_hud_geometry_ready(&engine) ||
            !engine.shops.catalog_source_bound ||
            engine.shops.catalog_count != NEXUS_SHOP_ITEM_COUNT ||
            engine.shops.catalog[0].item_id != 0x009cU ||
            engine.shops.catalog[0].price != 500 ||
            nexus_v1_hud_geometry(&engine, engine_hud_layout,
                                  engine_hud_hit_rects,
                                  &engine_hud_layout_count,
                                  &engine_hud_hit_rect_count) != 1 ||
            engine_hud_layout_count != hud_layout_count ||
            engine_hud_hit_rect_count != hud_hit_rect_count ||
            memcmp(engine_hud_layout, hud_layout, sizeof(hud_layout)) != 0 ||
            memcmp(engine_hud_hit_rects, hud_hit_rects,
                   sizeof(hud_hit_rects)) != 0) {
            nexus_v1_shutdown(&engine);
            free(data);
            fprintf(stderr, "FAIL: initialized engine did not expose retail HUD/shop geometry (shop_bound=%d count=%d id0=%u price0=%u)\n",
                    engine.shops.catalog_source_bound, engine.shops.catalog_count,
                    engine.shops.catalog[0].item_id, engine.shops.catalog[0].price);
            return 1;
        }
        {
            size_t region = 0U;
            Nexus_HitRect rect;
            Nexus_V1_SaturnMouseHit mouse_hit;
            Nexus_V1_SaturnCursor cursor = {160 * 65536, 112 * 65536};
            Nexus_V1_SaturnCursorBounds bounds = {0, 0, 313 * 65536, 219 * 65536};
            int clipped = -1;
            if (!nexus_v1_hud_raw_hit_test(&engine, 150, 80, &region, &rect) ||
                region != NEXUS_HIT_VIEWPORT || rect.x1 != 144 ||
                rect.y1 != 72 || rect.x2 != 240 || rect.y2 != 200 ||
                !nexus_v1_hud_raw_hit_test(&engine, 40, 150, &region, &rect) ||
                region != NEXUS_HIT_MOVEMENT_PAD || rect.x1 != 27 ||
                rect.y1 != 142 || rect.x2 != 129 || rect.y2 != 207 ||
                nexus_v1_hud_raw_hit_test(&engine, 0, 0, &region, &rect) ||
                nexus_v1_hud_inventory_mouse_hit_test(&engine, 273, 120, &mouse_hit) != 1 ||
                mouse_hit.index != 0 || mouse_hit.event != 44 || mouse_hit.argument != 0 ||
                nexus_v1_hud_inventory_mouse_hit_test(&engine, 0, 0, &mouse_hit) != 0 ||
                !nexus_v1_hud_cursor_step(&engine, 8, 2 * 65536, &bounds,
                                          &cursor, &clipped) ||
                cursor.x != 162 * 65536 || cursor.y != 112 * 65536 ||
                clipped != 0) {
                nexus_v1_shutdown(&engine);
                free(data);
                fprintf(stderr, "FAIL: runtime HUD raw hit-test did not preserve DM.BIN order\n");
                return 1;
            }
        }
        /* Verify the complete screen against the retail rectangle order,
         * including overlaps and the exclusive right/bottom edges. */
        {
            int x, y;
            for (y = 0; y < 224; ++y) {
                for (x = 0; x < 320; ++x) {
                    size_t expected = 0U, actual = 0U;
                    Nexus_HitRect rect;
                    int hit;
                    while (expected < hud_hit_rect_count) {
                        const Nexus_HitRect *r = &hud_hit_rects[expected];
                        if (x >= r->x1 && x < r->x2 &&
                            y >= r->y1 && y < r->y2) break;
                        ++expected;
                    }
                    hit = nexus_v1_hud_raw_hit_test(&engine, x, y, &actual, &rect);
                    if (hit != (expected < hud_hit_rect_count) ||
                        (hit && (actual != expected ||
                         memcmp(&rect, &hud_hit_rects[expected], sizeof(rect)) != 0))) {
                        nexus_v1_shutdown(&engine);
                        free(data);
                        fprintf(stderr, "FAIL: HUD hit test at %d,%d\n", x, y);
                        return 1;
                    }
                }
            }
        }
        nexus_v1_shutdown(&engine);
    }

    /* Stat bar table — 12 entries from DM.BIN 0x038428 */
    r = stat_bars;
    if (r[0].x1 != 32 || r[0].y1 != 25 || r[0].x2 != 48 || r[0].y2 != 41 ||
        r[0].action != 0x2D || r[0].param != 0) {
        fprintf(stderr, "FAIL: stat bar [0]\n"); fail++;
    }
    if (r[2].param != -1 || r[5].param != -2 ||
        r[8].param != -3 || r[11].param != -4) {
        fprintf(stderr, "FAIL: stat bar group selectors\n"); fail++;
    }
    if (r[10].x1 != 240 || r[10].x2 != 256 || r[10].param != 7) {
        fprintf(stderr, "FAIL: stat bar [10] champion 7\n"); fail++;
    }

    /* Inventory grid — 4 entries, 2x2 at (192,152)-(224,184) */
    r = inv_slots;
    if (r[0].x1 != 192 || r[0].y1 != 152 || r[0].action != 0x29) {
        fprintf(stderr, "FAIL: inv slot [0]\n"); fail++;
    }
    if (r[3].x1 != 208 || r[3].y1 != 168 || r[3].param != 3) {
        fprintf(stderr, "FAIL: inv slot [3]\n"); fail++;
    }

    /* Equipment slots — 8 entries around champion portrait */
    r = equip_slots;
    if (r[0].x1 != 257 || r[0].action != 0x2C || r[0].param != 0) {
        fprintf(stderr, "FAIL: equip slot [0]\n"); fail++;
    }
    if (r[7].x1 != 252 || r[7].y1 != 136 || r[7].param != 7) {
        fprintf(stderr, "FAIL: equip slot [7]\n"); fail++;
    }

    /* Hit test — click inside stat bar 0 */
    {
        const Nexus_PanelRect* hit = nexus_v1_panel_hit_test(
            stat_bars, NEXUS_STAT_BAR_RECT_COUNT, 40, 30);
        if (!hit || hit->param != 0) {
            fprintf(stderr, "FAIL: hit test stat bar 0\n"); fail++;
        }
    }

    /* Hit test — click inside equip slot 5 */
    {
        const Nexus_PanelRect* hit = nexus_v1_panel_hit_test(
            equip_slots, NEXUS_EQUIP_SLOT_RECT_COUNT, 280, 140);
        if (!hit || hit->param != 5) {
            fprintf(stderr, "FAIL: hit test equip slot 5\n"); fail++;
        }
    }

    /* Hit test — miss */
    {
        const Nexus_PanelRect* hit = nexus_v1_panel_hit_test(
            inv_slots, NEXUS_INV_SLOT_RECT_COUNT, 0, 0);
        if (hit) {
            fprintf(stderr, "FAIL: hit test should miss\n"); fail++;
        }
    }

    free(data);

    /* NULL safety */
    {
        const Nexus_PanelRect* hit = nexus_v1_panel_hit_test(NULL, 0, 10, 10);
        if (hit) {
            fprintf(stderr, "FAIL: NULL safety\n"); fail++;
        }
    }

    if (fail) {
        fprintf(stderr, "%d failures\n", fail);
        return 1;
    }
    printf("ok: Nexus champion panel rects verified (3 groups + hit tests)\n");
    return 0;
}
