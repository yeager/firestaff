"""Exercise the production host-route callers with a controlled receipt API.

The extracted functions are compiled verbatim. The stub supplies the three
documented API results so the caller's handling is checked independently of
retail asset loading. Real-media viewport tests cover receipt construction.
"""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def function_body(path, name):
    text = (ROOT / path).read_text()
    # Locate the declaration explicitly, avoiding earlier calls.
    import re
    match = re.search(r"^static [^\n]*\b" + name + r"\s*\(", text, re.M)
    if not match:
        raise ValueError(f"missing production function {name}")
    start = match.start()
    opening = text.index("{", match.end())
    depth = 1
    pos = opening + 1
    while depth:
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
        pos += 1
    return text[start:pos]


PRELUDE = r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define NEXUS_FB_W 4
#define NEXUS_FB_H 3
#define NEXUS_MAX_LEVELS 16
#define NEXUS_MAX_PARTY 4
#define NEXUS_MAX_CHAMPIONS 24
#define M11_COLOR_BLACK 0
#define NEXUS_V1_DGN_HOST_ROUTE_MISSING 0
#define NEXUS_V1_DGN_HOST_ROUTE_READY_RENDERED_MESH 1
#define NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_RASTER 2
typedef struct {
    int status, package_consumed, host_route_consumed, blocks_runtime_dgn;
    int written_pixels, rasterized_command_count, material_surface_count;
    int can_present_runtime_dgn;
} Nexus_V1_DgnViewportHostRouteReceipt;
typedef struct { unsigned char color_buffer[12]; uint32_t palette[256]; } TestFb;
typedef struct { TestFb fb; } Nexus_Viewport;
typedef struct { int alive, health, max_health, stamina, max_stamina, mana, max_mana; } Nexus_V1_Champion;
typedef struct {
    int party_count, party[4], champion_count, leader_index;
    Nexus_V1_Champion champions[4];
} Nexus_V1_ChampionPool;
typedef struct { int gold_pieces; } TestMechanics;
typedef struct { int unused; } TestUi;
typedef struct {
    int level_loaded;
    struct { int party_dir, current_level; } game;
    TestMechanics *mechanics;
    TestUi ui;
    Nexus_V1_ChampionPool champions;
} Nexus_V1_Engine;
typedef struct {
    int startup_dgn_viewport_host_route_ready, startup_dgn_viewport_host_route_status;
    int startup_dgn_viewport_host_package_consumed, startup_dgn_viewport_host_route_consumed;
    int startup_dgn_viewport_host_blocks_runtime, startup_dgn_viewport_host_written_pixels;
    int startup_dgn_viewport_host_rasterized_commands, startup_dgn_viewport_host_material_surfaces;
    int startup_host_execute_dgn_draws, startup_copied_dgn_material_plan_complete;
    int startup_dgn_render_ready;
} TestNexusState;
typedef struct { Nexus_V1_Engine *nexusEngine; TestNexusState nexusState; } M11_GameViewState;
typedef struct { int unused; } NEXUS_V2_PhaseGateConfig;
static int api_result, palette_calls, panel_calls;
static int nexus_ui_stabg_party_panel_maps(size_t count, int leader, int *maps, size_t capacity) {
    size_t i;
    if (!count || count > capacity || leader < 0 || (size_t)leader >= count) return 0;
    for (i = 0; i < count; ++i) maps[i] = (int)i + ((int)i == leader ? 1 : 5);
    return 1;
}
static int nexus_ui_stabg_composite_slots_indexed(const TestUi *ui, const int *maps,
    size_t count, unsigned char *frame, size_t capacity, size_t width, size_t height,
    uint8_t palette[256][3]) {
    (void)ui; (void)frame; (void)capacity; (void)width; (void)height; (void)palette;
    assert(count == 2 && maps[0] == 5 && maps[1] == 2);
    ++panel_calls;
    return 1;
}
static void nexus_viewport_init(Nexus_Viewport *v) { memset(v, 0, sizeof(*v)); }
static void nexus_viewport_render(Nexus_Viewport *v, const Nexus_V1_Engine *e) {
    (void)e; memset(v->fb.color_buffer, 7, sizeof(v->fb.color_buffer));
    v->fb.palette[7] = UINT32_C(0xff123457);
}
static int nexus_viewport_dgn_host_route_receipt(const Nexus_Viewport *v,
    const Nexus_V1_Engine *e, Nexus_V1_DgnViewportHostRouteReceipt *r) {
    (void)v; (void)e; memset(r, 0, sizeof(*r));
    if (api_result < 0) return -1;
    r->package_consumed = 1;
    r->status = api_result ? NEXUS_V1_DGN_HOST_ROUTE_READY_RENDERED_MESH :
                            NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_RASTER;
    r->blocks_runtime_dgn = !api_result;
    r->can_present_runtime_dgn = r->host_route_consumed = !!api_result;
    r->written_pixels = api_result ? 12 : 0;
    r->rasterized_command_count = r->material_surface_count = !!api_result;
    return api_result;
}
static void m11_fill_rect(unsigned char *f, int w, int h, int x, int y, int a, int b, int c) {
    (void)x; (void)y; (void)a; (void)b; memset(f, c, (size_t)w*h);
}
static void nexus_viewport_palette_rgb8(const Nexus_Viewport *v, uint8_t p[256][3]) {
    unsigned i;
    for (i = 0; i < 256; ++i) {
        p[i][0] = (uint8_t)(v->fb.palette[i] >> 16);
        p[i][1] = (uint8_t)(v->fb.palette[i] >> 8);
        p[i][2] = (uint8_t)v->fb.palette[i];
    }
}
static void M11_Render_SetIndexedPaletteRgb8(uint8_t p[256][3]) {
    assert(p[7][0] == 0x12 && p[7][1] == 0x34 && p[7][2] == 0x57);
    ++palette_calls;
}
static void nexus_v2_hud_runtime_set_direction(int x) { (void)x; }
static void nexus_v2_hud_runtime_set_level(int x, int y) { (void)x; (void)y; }
static void nexus_v2_hud_runtime_set_party_gold(int x) { (void)x; }
static void nexus_v2_hud_runtime_set_champion(int a,int b,int c,int d,bool e,bool f) {
    (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;
}
static void nexus_v2_hud_runtime_set_gate_config(const NEXUS_V2_PhaseGateConfig *c) { (void)c; }
static void nexus_v2_hud_runtime_render(unsigned char *f,int w,int h) { (void)f;(void)w;(void)h; }
"""

CHECKS = r"""
int main(void) {
    Nexus_V1_Engine engine = {0};
    M11_GameViewState state = {0};
    Nexus_V1_DgnViewportHostRouteReceipt r;
    unsigned char frame[12];
    int i;
    engine.level_loaded = 1;
    engine.champions.party_count = engine.champions.champion_count = 2;
    engine.champions.party[0] = 0;
    engine.champions.party[1] = 1;
    engine.champions.leader_index = 1;
    engine.champions.champions[0].alive = 1;
    engine.champions.champions[1].alive = 1;
    state.nexusEngine = &engine;
    state.nexusState.startup_host_execute_dgn_draws = 1;
    state.nexusState.startup_copied_dgn_material_plan_complete = 1;
    state.nexusState.startup_dgn_render_ready = 1;
    for (api_result = -1; api_result <= 1; ++api_result) {
        memset(&r, 0x55, sizeof(r));
        assert(nexus_v1_launcher_dgn_viewport_host_route_receipt(&engine, &r) == (api_result == 1));
        if (api_result < 0) assert(r.status == 0 && !r.package_consumed);
        if (api_result == 0) assert(r.status == NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_RASTER && r.blocks_runtime_dgn);
        if (api_result == 1) assert(r.status == NEXUS_V1_DGN_HOST_ROUTE_READY_RENDERED_MESH && r.can_present_runtime_dgn);
        m11_nexus_update_viewport_host_route(&state);
        assert(state.nexusState.startup_dgn_viewport_host_route_ready == (api_result == 1));
        assert(state.nexusState.startup_dgn_viewport_host_blocks_runtime == (api_result != 1));
        assert(state.nexusState.startup_dgn_viewport_host_route_status ==
            (api_result < 0 ? NEXUS_V1_DGN_HOST_ROUTE_MISSING :
             api_result == 0 ? NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_RASTER :
                               NEXUS_V1_DGN_HOST_ROUTE_READY_RENDERED_MESH));
        memset(frame, 0x55, sizeof(frame));
        palette_calls = panel_calls = 0;
        assert(m11_draw_nexus_dgn_host_plan(&state, frame, 4, 3) == (api_result == 1));
        for (i = 0; i < 12; ++i) assert(frame[i] == (api_result == 1 ? 7 : 0x55));
        assert(palette_calls == (api_result == 1));
        assert(panel_calls == (api_result == 1));
    }
    return 0;
}
"""


class HostRouteCallerTest(unittest.TestCase):
    def test_return_contract(self):
        source = PRELUDE + "\n".join((
            function_body("src/engine/m11_game_view.c", "m11_nexus_update_viewport_host_route"),
            function_body("src/engine/m11_game_view.c", "m11_draw_nexus_dgn_host_plan"),
            function_body("src/nexus/nexus_v1_launcher.c", "nexus_v1_launcher_dgn_viewport_host_route_receipt"),
        )) + CHECKS
        build = Path(os.environ.get("FIRESTAFF_TEST_BUILD_DIR", ROOT / "build" / "host-route-test"))
        build.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=build) as temp:
            path = Path(temp)
            executable = path / "host-route-test"
            subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-x", "c",
                            "-", "-o", str(executable)], input=source, text=True, check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    unittest.main()
