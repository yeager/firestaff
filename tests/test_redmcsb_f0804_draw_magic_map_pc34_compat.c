#include <stdio.h>
#include <string.h>

#include "redmcsb_f0804_draw_magic_map_pc34_compat.h"

typedef struct TestState {
    RedmcsbF0804Square_Compat square;
    int icons[32];
    int iconCount;
    int fillCount;
    int fillColor;
    int random;
    int16_t next[16];
    int16_t types[16];
    int16_t slots[16];
    int16_t aspects[16];
    int16_t explosion[16];
} TestState;

static int get_square(void *ctx, int16_t x, int16_t y, int16_t direction,
                      RedmcsbF0804Square_Compat *out) {
    TestState *state = ctx;
    (void)x;
    (void)y;
    (void)direction;
    *out = state->square;
    return 1;
}
static void fill(void *ctx, int16_t x, int16_t y, int16_t width, int16_t height, int16_t color) {
    TestState *state = ctx;
    (void)x; (void)y; (void)width; (void)height;
    ++state->fillCount;
    state->fillColor = color;
}
static void icon(void *ctx, int16_t value, int16_t x, int16_t y) {
    TestState *state = ctx;
    (void)x; (void)y;
    state->icons[state->iconCount++] = value;
}
/* PANEL.C F0804 indexes the map's floor ornament table by ordinal - 1. */
static int16_t floor_ornament_index(void *ctx, int16_t index) {
    (void)ctx;
    return index == 0 ? 5 : index == 1 ? 12 : 99;
}
static int16_t random_four(void *ctx) { return (int16_t)((TestState *)ctx)->random; }
static int16_t next_thing(void *ctx, int16_t thing) { return ((TestState *)ctx)->next[(uint16_t)thing & 15u]; }
static int16_t type(void *ctx, int16_t thing) { return ((TestState *)ctx)->types[(uint16_t)thing & 15u]; }
static int16_t slot(void *ctx, int16_t thing) { return ((TestState *)ctx)->slots[(uint16_t)thing & 15u]; }
static int16_t aspect(void *ctx, int16_t value) { return ((TestState *)ctx)->aspects[value]; }
static int16_t explosion(void *ctx, int16_t thing) { return ((TestState *)ctx)->explosion[(uint16_t)thing & 15u]; }

static int expect(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

typedef struct PanelTest {
    int calls, panel, symbols, selected, failAt;
    int16_t x[49], y[49], direction[49], maps[2];
    int16_t zones[4], glyphs[4], colors[4], backgrounds[4];
} PanelTest;

static int panel_square(void *ctx, int16_t x, int16_t y, int16_t direction,
                        RedmcsbF0804Square_Compat *out) {
    PanelTest *state = ctx;
    int i = state->calls++;
    if (i >= 49 || i == state->failAt) return 0;
    state->x[i] = x; state->y[i] = y; state->direction[i] = direction;
    memset(out, 0, sizeof(*out));
    out->element = REDMCSB_F0804_ELEMENT_WALL;
    out->firstThing = REDMCSB_F0804_THING_END_OF_LIST;
    return 1;
}
static int panel_background(void *ctx) { ++((PanelTest *)ctx)->panel; return 1; }
static void panel_symbol(void *ctx, int16_t zone, int16_t glyph,
                         int16_t foreground, int16_t background) {
    PanelTest *s = ctx;
    int i = s->symbols++;
    if (i >= 4) return;
    s->zones[i] = zone; s->glyphs[i] = glyph;
    s->colors[i] = foreground; s->backgrounds[i] = background;
}
static int panel_select(void *ctx, int16_t map) {
    PanelTest *s = ctx;
    if (s->selected >= 2) return 0;
    s->maps[s->selected++] = map;
    return 1;
}

static int test_panel_layout(void) {
    static const int first_x[4] = {7, 13, 13, 7};
    static const int first_y[4] = {7, 7, 13, 13};
    RedmcsbMagicMapPanelRequest_Compat r;
    RedmcsbMagicMapPanelHooks_Compat panel;
    RedmcsbF0804Callbacks_Compat tiles;
    PanelTest s;
    int d;
    memset(&r, 0, sizeof(r)); memset(&panel, 0, sizeof(panel));
    memset(&tiles, 0, sizeof(tiles));
    r.tile.partyX = 10; r.tile.partyY = 10;
    r.tile.iconWidth = r.tile.iconHeight = 7;
    r.tile.zoneMarginX = r.tile.zoneMarginY = 1;
    r.tile.champion.fighterSpellCount = 1;
    r.tile.champion.wizardSpellCount = 2;
    r.partyMapIndex = r.mapIndex = 4;
    r.panelGridX = 50; r.panelGridY = 60;
    panel.context = &s; panel.drawPanel = panel_background;
    panel.drawSymbol = panel_symbol; panel.selectMap = panel_select;
    tiles.context = &s; tiles.getSquare = panel_square;
    for (d = 0; d < 4; ++d) {
        memset(&s, 0, sizeof(s)); s.failAt = -1; r.partyDirection = d;
        if (!expect(redmcsb_f0341_draw_magic_map_panel_pc34_compat(&r, &panel, &tiles),
                    "panel composition succeeds") ||
            !expect(s.calls == 49 && s.panel == 1 && s.symbols == 4 &&
                    s.selected == 0, "panel draws all 49 squares and four symbols") ||
            !expect(s.x[0] == first_x[d] && s.y[0] == first_y[d] &&
                    s.x[48] == 10 && s.y[48] == 10 &&
                    s.direction[0] == d, "source rotation and party-last ordering") ||
            !expect(s.zones[0] == 615 && s.zones[3] == 618 &&
                    s.glyphs[0] == 114 && s.glyphs[3] == 117 &&
                    s.colors[0] == 8 && s.colors[1] == 0 &&
                    s.colors[2] == 8 && s.colors[3] == 0 &&
                    s.backgrounds[3] == 15, "source corner symbols")) return 0;
    }
    memset(&s, 0, sizeof(s)); s.failAt = -1;
    r.priestDirectionOrdinal = 2; r.priestMapIndex = 9;
    r.priestX = 10; r.priestY = 10;
    if (!expect(redmcsb_f0341_draw_magic_map_panel_pc34_compat(&r, &panel, &tiles) &&
                s.calls == 49 && s.selected == 2 && s.maps[0] == 9 &&
                s.maps[1] == 4 && s.x[0] == 13 && s.y[0] == 7 &&
                s.x[48] == 7 && s.y[48] == 13 && s.colors[3] == 8,
                "priest map uses saved pose and restores party map")) return 0;
    memset(&s, 0, sizeof(s)); s.failAt = 3;
    if (!expect(!redmcsb_f0341_draw_magic_map_panel_pc34_compat(&r, &panel, &tiles) &&
                s.selected == 2 && s.maps[1] == 4,
                "failed priest tile restores party map")) return 0;
    return 1;
}

int main(void) {
    TestState state;
    RedmcsbF0804Request_Compat request;
    RedmcsbF0804Callbacks_Compat callbacks;
    memset(&state, 0, sizeof(state));
    memset(&request, 0, sizeof(request));
    memset(&callbacks, 0, sizeof(callbacks));
    state.square.element = REDMCSB_F0804_ELEMENT_WALL;
    state.square.square = (6 << 5) | 1;
    state.square.firstThing = REDMCSB_F0804_THING_END_OF_LIST;
    state.random = 3;
    request.x = 3; request.y = 4; request.partyX = 3; request.partyY = 4;
    request.iconX = 20; request.iconY = 30; request.iconWidth = 7; request.iconHeight = 7;
    request.zoneMarginX = 1; request.zoneMarginY = 2; request.gameTime = 2;
    request.champion.ninjaSpellCount = 1;
    callbacks.context = &state; callbacks.getSquare = get_square; callbacks.fillZone = fill;
    callbacks.drawIcon = icon; callbacks.randomFour = random_four; callbacks.getNextThing = next_thing;
    callbacks.getThingType = type; callbacks.getProjectileSlot = slot;
    callbacks.getProjectileAspect = aspect; callbacks.getExplosionType = explosion;
    if (!expect(F0804_DrawMagicMap_Compat(&request, &callbacks) == 1, "dispatch succeeds") ||
        !expect(state.fillCount == 1 && state.fillColor == 8, "party marker is source red") ||
        !expect(state.iconCount == 1 && state.icons[0] == 1, "imaginary wall blink uses icon one")) return 1;

    memset(&state, 0, sizeof(state));
    state.square.element = REDMCSB_F0804_ELEMENT_TELEPORTER;
    state.square.firstThing = 0x4001;
    state.types[1] = REDMCSB_F0804_THING_PROJECTILE;
    state.next[1] = 2;
    state.types[2] = REDMCSB_F0804_THING_EXPLOSION;
    state.next[2] = REDMCSB_F0804_THING_END_OF_LIST;
    state.slots[1] = 1;
    state.aspects[1] = -11;
    state.explosion[2] = 6;
    state.random = 3;
    request.partyX = -1; request.partyY = -1; request.gameTime = 0;
    request.champion.ninjaSpellCount = 0; request.champion.wizardSpellCount = 1;
    callbacks.context = &state;
    if (!expect(F0804_DrawMagicMap_Compat(&request, &callbacks) == 1, "spell overlay dispatch succeeds") ||
        !expect(state.iconCount == 3, "teleporter plus projectile plus explosion") ||
        !expect(state.icons[0] == 9, "teleporter uses M004_RANDOM(4)+6") ||
        !expect(state.icons[1] == 51, "fireball source icon includes thing cell") ||
        !expect(state.icons[2] == 71, "poison explosion source icon uses random range")) return 1;

    memset(&state, 0, sizeof(state));
    state.square.element = REDMCSB_F0804_ELEMENT_CORRIDOR;
    state.square.firstThing = REDMCSB_F0804_THING_END_OF_LIST;
    state.square.floorOrnamentOrdinalWithFootprints = (int16_t)0x8001;
    request.champion.wizardSpellCount = 1;
    callbacks.floorOrnamentIndex = floor_ornament_index;
    if (!expect(F0804_DrawMagicMap_Compat(&request, &callbacks) == 1,
                "floor ornament dispatch succeeds") ||
        !expect(state.iconCount == 2 && state.icons[0] == 2 && state.icons[1] == 83,
                "first floor ornament uses zero-based source table index with footprints")) return 1;
    state.iconCount = 0;
    state.square.floorOrnamentOrdinalWithFootprints = 2;
    if (!expect(F0804_DrawMagicMap_Compat(&request, &callbacks) == 1 &&
                state.iconCount == 2 && state.icons[1] == 90,
                "second floor ornament uses second source table entry")) return 1;
    state.iconCount = 0;
    state.square.floorOrnamentOrdinalWithFootprints = (int16_t)0x8000;
    if (!expect(F0804_DrawMagicMap_Compat(&request, &callbacks) == 1 &&
                state.iconCount == 1 && state.icons[0] == 2,
                "footprint without floor ornament does not index table")) return 1;

    if (!test_panel_layout()) return 1;
    puts("PASS redmcsb F0804/F0341 magic map source lock");
    return 0;
}
