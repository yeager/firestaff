#include "csb_v1_magic_map_presentation_pc34_compat.h"
#include "redmcsb_f0804_draw_magic_map_pc34_compat.h"

#include <stdio.h>
#include <string.h>

typedef struct Fixture {
    CSB_MagicMapRaster *raster;
    CSB_MagicMapRandom *random;
    int squares;
    int fail_at;
    int icons[2];
    int icon_count;
} Fixture;

static int square(void *context, int16_t x, int16_t y, int16_t direction,
                  RedmcsbF0804Square_Compat *out)
{
    Fixture *f = context;
    int i = f->squares++;
    (void)x; (void)y; (void)direction;
    if (i == f->fail_at) return 0;
    memset(out, 0, sizeof(*out));
    out->element = i < 2 ? REDMCSB_F0804_ELEMENT_TELEPORTER :
                           REDMCSB_F0804_ELEMENT_WALL;
    out->firstThing = REDMCSB_F0804_THING_END_OF_LIST;
    return 1;
}

static int16_t random_four(void *context)
{
    return csb_v1_magic_map_random_four_pc34_compat(((Fixture *)context)->random);
}

static void icon(void *context, int16_t value, int16_t x, int16_t y)
{
    Fixture *f = context;
    int index;
    if (f->icon_count < 2) f->icons[f->icon_count++] = value;
    if (x < 0 || y < 0 || x >= CSB_MAGIC_MAP_PANEL_WIDTH ||
        y >= CSB_MAGIC_MAP_PANEL_HEIGHT) return;
    index = y * CSB_MAGIC_MAP_PANEL_WIDTH + x;
    f->raster->pixels[index] = (uint8_t)value;
    f->raster->coverage[index] = 1;
}

static int panel(void *context)
{
    Fixture *f = context;
    f->raster->pixels[0] = 8;
    f->raster->coverage[0] = 1;
    return 1;
}

static void symbol(void *context, int16_t zone, int16_t glyph,
                   int16_t foreground, int16_t background)
{
    (void)context; (void)zone; (void)glyph; (void)foreground; (void)background;
}

/* Exercise the real F0341/F0804 traversal, with controlled square and
 * raster providers. F0029 is called only by F0804's random branches. */
static int compose(void *context, CSB_MagicMapRaster *raster,
                   CSB_MagicMapRandom *random)
{
    Fixture *f = context;
    RedmcsbMagicMapPanelRequest_Compat request;
    RedmcsbMagicMapPanelHooks_Compat hooks;
    RedmcsbF0804Callbacks_Compat tiles;
    f->raster = raster; f->random = random; f->squares = 0; f->icon_count = 0;
    memset(&request, 0, sizeof(request));
    request.tile.iconWidth = request.tile.iconHeight = 7;
    request.tile.zoneMarginX = request.tile.zoneMarginY = 1;
    request.tile.partyX = request.tile.partyY = 10;
    request.panelGridX = request.panelGridY = 1;
    memset(&hooks, 0, sizeof(hooks));
    hooks.context = f; hooks.drawPanel = panel; hooks.drawSymbol = symbol;
    memset(&tiles, 0, sizeof(tiles));
    tiles.context = f; tiles.getSquare = square; tiles.drawIcon = icon;
    tiles.randomFour = random_four; tiles.currentViAltarWallOrnamentIndex = -1;
    return redmcsb_f0341_draw_magic_map_panel_pc34_compat(&request, &hooks, &tiles);
}

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int check_f0292_routes(void)
{
    CSB_F0292PanelInput i = {0};
    CHECK(csb_v1_f0292_panel_route_pc34_compat(NULL) == CSB_PANEL_NO_DRAW);
    i.champion_attributes = 0x0800;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_NO_DRAW);
    i.is_inventory_champion = 1;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_F0347_ACTION_HAND);
    i.pressing_eye = 1;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_NO_DRAW);
    i.panel_content = 9;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_F0342_LEADER_OBJECT);
    i.panel_content = 10;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_F0342_LEADER_OBJECT);
    i.leader_empty_handed = 1;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_F0351_STATISTICS);
    i.pressing_mouth = 1;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_F0345_FOOD);
    i.champion_attributes = 0x0400;
    CHECK(csb_v1_f0292_panel_route_pc34_compat(&i) == CSB_PANEL_NO_DRAW);
    return 0;
}

int main(void)
{
    CHECK(check_f0292_routes() == 0);
    CSB_MagicMapPresentation p, previous;
    Fixture f;
    uint32_t seed = 31459u;
    uint8_t frame[160 * 90], copy[160 * 90];
    memset(&p, 0, sizeof(p));
    memset(&f, 0, sizeof(f));
    f.fail_at = -1;
    CHECK(!csb_v1_magic_map_repaint_pc34_compat(&p, frame, 160, 90, 0, 0));
    CHECK(csb_v1_magic_map_present_event_pc34_compat(&p,
        CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE, &seed, compose, &f));
    CHECK(seed == UINT32_C(0xb10d0595) && p.generation == 1 && p.valid);
    CHECK(f.icon_count == 2 && f.icons[0] == 9 && f.icons[1] == 7);
    memset(frame, 0x55, sizeof(frame));
    CHECK(csb_v1_magic_map_repaint_pc34_compat(&p, frame, 160, 90, 2, 3));
    CHECK(frame[3 * 160 + 2] == 8 && frame[0] == 0x55);
    memcpy(copy, frame, sizeof(frame));
    CHECK(csb_v1_magic_map_repaint_pc34_compat(&p, frame, 160, 90, 2, 3));
    CHECK(!memcmp(copy, frame, sizeof(frame)) && seed == UINT32_C(0xb10d0595));
    previous = p;
    f.fail_at = 4;
    CHECK(!csb_v1_magic_map_present_event_pc34_compat(&p,
        CSB_MAGIC_MAP_F0292_REFRESH, &seed, compose, &f));
    CHECK(seed == UINT32_C(0xb10d0595) && !memcmp(&p, &previous, sizeof(p)));
    f.fail_at = -1;
    CHECK(csb_v1_magic_map_present_event_pc34_compat(&p,
        CSB_MAGIC_MAP_F0292_REFRESH, &seed, compose, &f));
    CHECK(seed == UINT32_C(0x231b1797) && p.generation == 2);
    CHECK(f.icons[0] == 7 && f.icons[1] == 9);
    CHECK(csb_v1_magic_map_repaint_pc34_compat(&p, frame, 160, 90, -100, -50));
    csb_v1_magic_map_invalidate_pc34_compat(&p);
    CHECK(!csb_v1_magic_map_repaint_pc34_compat(&p, frame, 160, 90, 0, 0));
    CHECK(seed == UINT32_C(0x231b1797));
    return 0;
}
