#include "nexus_v1_title_scene_project.h"
#include "nexus_v1_game_scene.h"
#include "nexus_v1_gameplay_workspace.h"
#include "nexus_v1_gameplay_session.h"
#include "nexus_v1_gameplay_capture_source.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_viewport.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_mechanics.h"
#include "nexus_v1_title_scene_render.h"
#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_title_session.h"
#include "nexus_v1_title_capture_source.h"
#include "nexus_v1_title_texture_restore.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_vdp1_raster_state.h"
#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_flat_scene_placement.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_live_grid_center.h"
#include "nexus_v1_live_scene_pose.h"
#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_project_bound_node.h"
#include "nexus_v1_fixed_projection.h"
#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_scene_texture_bank.h"
#include "nexus_v1_scene_texture_resources.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_texture_bank.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_scene_projection.h"
#include "nexus_v1_scene_vram_pool.h"
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include <stdio.h>
#include <stdlib.h>
#include "asset_find_by_hash.h"
#include <string.h>

enum { CAP = 8192 };
static int procedural_capture_tested;

static int verify_title_session_bootstrap(const Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const uint8_t *captured, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t parent[12], const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    const Nexus_V1_TitleGridMeshLayout layout = {0x0606a514, 0x0606a53c,
        0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
    /* Bounds from the retained title traversal. The bootstrap pose differs
     * from this capture, so this checks composition, not pixel parity. */
    const Nexus_V1_TitleDepthBounds depth = {-450677, -6553};
    const Nexus_V1_TitleDepthBounds invalid_depth = {-6553, -450677};
    Nexus_TitleScreen staged = *title;
    Nexus_V1_RetailTitleMenuState initial = *state;
    uint8_t *ram = calloc(1, 0x100000u), *vram = calloc(1, 0x80000u);
    static uint8_t pixels[NEXUS_FB_W * NEXUS_FB_H * 4U];
    static uint8_t previous_pixels[sizeof(pixels)];
    struct Nexus_V1_TitleSession *previous;
    uint32_t head, allocation, end;
    size_t offset;
    int ok = 0;
    staged.owned_scene_session = NULL;
    staged.scene_binding = NULL;
    initial.menu_active = 0;
    initial.configuration_active = 0;
    if (!ram || !vram || !nexus_v1_scene_pool_initialize_from_work_ram(
            captured, 0x100000u, 1, vram, 0x80000u, &head)) goto done;
    offset = 0x4be44u + (size_t)(((unsigned)captured[0x49b0a] << 8) | captured[0x49b0b]) * 10u;
    if (offset > 0x100000u - 10u) goto done;
    end = (uint32_t)(((unsigned)captured[offset] << 8) | captured[offset + 1]) * 8u +
        (uint32_t)(((unsigned)captured[offset + 8] << 8) | captured[offset + 9]) * 32u;
    if (end > 0x80000u || (end & 31u) ||
        !nexus_v1_scene_vram_allocate(vram, 0x80000u, &head,
            (uint16_t)((0x80000u - end) / 32u), &allocation) || allocation != end) goto done;
    memcpy(ram + 0x49b06, captured + 0x49b06, 2);
    memcpy(ram + 0x49b0a, captured + 0x49b0a, 2);
    memcpy(ram + 0x4be44, captured + 0x4be44, offset - 0x4be44u);
    memcpy(ram + 0x64588, captured + 0x64588, 64);
    memcpy(ram + 0x95274, captured + 0x95274, 0x04);
    memcpy(ram + 0x95278, captured + 0x95278, 0x04);
    memcpy(ram + 0x95286, captured + 0x95286, 0xd2);
    memcpy(ram + 0x96164, captured + 0x96164, 0x1e);
    memcpy(ram + 0x96182, captured + 0x96182, 0x20);
    memcpy(ram + 0x9740c, captured + 0x9740c, 0x04);
    memcpy(ram + 0x97418, captured + 0x97418, 0x04);
    ram[0x95248] = (uint8_t)(head >> 24); ram[0x95249] = (uint8_t)(head >> 16);
    ram[0x9524a] = (uint8_t)(head >> 8); ram[0x9524b] = (uint8_t)head;
    if (nexus_v1_title_session_install_bootstrap_loaded(&staged, dgn, dgn_size,
            dm, dm_size, 2, ram, 0x100000u, vram, 0x80000u, 0x060c8000,
            0x060ff200, 0x06067634, 0x060d0564, &layout, &depth, hardware, parent, parent,
            &initial, capacity) || staged.owned_scene_session ||
        !nexus_v1_title_session_install_bootstrap_loaded(&staged, dgn, dgn_size,
            dm, dm_size, 0, ram, 0x100000u, vram, 0x80000u, 0x060c8000,
            0x060ff200, 0x06067634, 0x060d0564, &layout, &depth, hardware, parent, parent,
            &initial, capacity) ||
        !nexus_v1_title_session_render_scene(&staged, pixels, sizeof(pixels))) goto done;
    previous = staged.owned_scene_session;
    memcpy(previous_pixels, pixels, sizeof(pixels));
    if (nexus_v1_title_session_install_bootstrap_loaded(&staged, dgn, dgn_size,
            dm, dm_size, 0, ram, 0x100000u, vram, 0x80000u, 0x060c8000,
            0x060ff200, 0x06067634, 0x060d0564, &layout, &invalid_depth,
            hardware, parent, parent, &initial, capacity) ||
        staged.owned_scene_session != previous ||
        !nexus_v1_title_session_render_scene(&staged, pixels, sizeof(pixels)) ||
        memcmp(pixels, previous_pixels, sizeof(pixels))) goto done;
    ok = 1;
done:
    nexus_v1_title_session_clear(&staged);
    free(vram);
    free(ram);
    return ok;
}
typedef struct {
    Nexus_V1_GameplayCaptureProfile profile;
    Nexus_V1_GameplaySessionSeed seed;
    const uint8_t *ram;
    size_t size;
    int calls, reject;
} LauncherCaptureProvider;

static int provide_launcher_capture(Nexus_V1_Engine *engine, void *context,
    Nexus_V1_GameplayCaptureProfile *profile, Nexus_V1_GameplaySessionSeed *seed,
    const uint8_t **ram, size_t *size)
{
    LauncherCaptureProvider *provider = context;
    if (!engine || !engine->level_loaded || !engine->game.saturn_live_pose_bound ||
        !provider) return 0;
    provider->calls++;
    if (provider->reject) return 0;
    *profile = provider->profile;
    *seed = provider->seed;
    *ram = provider->ram;
    *size = provider->size;
    return 1;
}

static int capture_hud_preserves_other_pixels(const Nexus_Viewport *viewport)
{
    static Nexus_V1_Vdp2SceneFrame direct;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    const Nexus_V1_ViewportSceneBinding *binding = viewport->source_scene;
    size_t i;
    if (!binding || !binding->scene || !binding->workspace) return 0;
    display = *binding->scene->display;
    display.display = binding->workspace->surface;
    if (!nexus_v1_vdp2_scene_compose_gameplay(&direct, &display, &receipt)) return 0;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        size_t x = i % NEXUS_FB_W, y = i / NEXUS_FB_W;
        if ((y >= 48 || x < 8 || x >= 264) && direct.rgba[i] != binding->frame->rgba[i])
            return 0;
    }
    return 1;
}

static int capture_leader_cycle_redraw(Nexus_V1_Engine *engine)
{
    Nexus_V1_Vdp2SceneFrame *before;
    int leader, ok = 0;
    if (!engine || !nexus_viewport_source_scene_ready(engine->viewport)) return 0;
    before = malloc(sizeof(*before));
    if (!before) return 0;
    leader = engine->champions.leader_index;
    *before = *engine->viewport->source_scene->frame;
    if (nexus_v1_champion_cycle_leader(&engine->champions) < 0 ||
        !nexus_viewport_hud_changed(engine->viewport, engine)) goto done;
    nexus_v1_tick(engine);
    if (!nexus_viewport_source_scene_ready(engine->viewport) ||
        nexus_viewport_hud_changed(engine->viewport, engine) ||
        !memcmp(before, engine->viewport->source_scene->frame, sizeof(*before)) ||
        !capture_hud_preserves_other_pixels(engine->viewport)) goto done;
    if (nexus_v1_champion_cycle_leader_previous(&engine->champions) != leader ||
        !nexus_viewport_hud_changed(engine->viewport, engine)) goto done;
    nexus_v1_tick(engine);
    ok = nexus_viewport_source_scene_ready(engine->viewport) &&
        !nexus_viewport_hud_changed(engine->viewport, engine);
done:
    free(before);
    return ok;
}

typedef struct {
    Nexus_V1_DgnStructure3Vector vertices[CAP], normals[CAP], camera[CAP];
    Nexus_V1_DgnStructure3Face faces[CAP];
    uint16_t screen[CAP][2];
    unsigned masks[CAP];
    uint32_t flags[CAP];
} Workspace;

static void bind_workspace(Workspace *w, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    b->vertices = w->vertices; b->normals = w->normals; b->faces = w->faces;
    b->camera = w->camera; b->screen = w->screen; b->masks = w->masks; b->flags = w->flags;
    b->vertex_capacity = b->normal_capacity = b->face_capacity = CAP;
    b->projected_vertex_capacity = b->projected_face_capacity = CAP;
}

static uint8_t *load(const char *path, int *size)
{
    FILE *f = fopen(path, "rb");
    long length;
    uint8_t *data;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 2147483647L || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, f) != (size_t)length) {
        free(data); fclose(f); return NULL;
    }
    fclose(f); *size = (int)length;
    return data;
}

static uint32_t longword(const uint8_t *p);

static unsigned test_word(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static void test_store_word(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

/* Relocate the captured kind-three slot into the captured bound window.
 * The linked row lists are updated along with the coordinates. */
static uint8_t *relocate_test_mesh(const uint8_t *source)
{
    uint8_t *ram = malloc(0x100000u), *slots, *rows, *slot, *link;
    uint32_t context, slot_address, rows_address;
    unsigned prev, next, cursor, steps = 0;
    if (!ram) return NULL;
    memcpy(ram, source, 0x100000u);
    context = longword(ram + 0x6457c);
    if (context < 0x06000000u || context > 0x060fffd4u) goto fail;
    slot_address = longword(ram + (context - 0x06000000u) + 0x28u);
    rows_address = longword(ram + (context - 0x06000000u) + 0x24u);
    if (slot_address < 0x06000000u || slot_address > 0x060ff000u ||
        rows_address < 0x06000000u || rows_address > 0x060fff80u) goto fail;
    slots = ram + (slot_address - 0x06000000u);
    rows = ram + (rows_address - 0x06000000u);
    slot = slots + 36u * 20u;
    if (slot[0] != 0x12u || slot[2] != 29u || slot[3] != 16u ||
        (slot[9] & 0x60u) != 0x60u) goto fail;
    next = test_word(slot + 16); prev = test_word(slot + 18);
    if ((next != 0xffffu && next >= 100u) || (prev != 0xffffu && prev >= 100u)) goto fail;
    if (prev == 0xffffu) {
        if (test_word(rows + 16u * 2u) != 36u) goto fail;
        test_store_word(rows + 16u * 2u, next);
    } else {
        if (test_word(slots + prev * 20u + 16u) != 36u) goto fail;
        test_store_word(slots + prev * 20u + 16u, next);
    }
    if (next != 0xffffu) test_store_word(slots + next * 20u + 18u, prev);
    link = rows + 40u * 2u;
    cursor = test_word(link);
    while (cursor != 0xffffu) {
        uint8_t *entry;
        if (cursor >= 100u || ++steps > 100u) goto fail;
        entry = slots + cursor * 20u;
        if (entry[3] != 40u) goto fail;
        if (entry[2] > 25u) break;
        link = entry + 16;
        prev = cursor;
        cursor = test_word(link);
    }
    if (link == rows + 40u * 2u) prev = 0xffffu;
    test_store_word(link, 36u);
    if (cursor != 0xffffu) test_store_word(slots + cursor * 20u + 18u, 36u);
    slot[2] = 25; slot[3] = 40;
    test_store_word(slot + 16, cursor); test_store_word(slot + 18, prev);
    return ram;
fail:
    free(ram);
    return NULL;
}

/* Exercise allocator retirement across the retail level corpus. The seed
 * comes from the title capture and is a pipeline fixture for this test. */
static int verify_texture_level_cycle(const char *level01_path, const uint8_t *loaded_vram,
    uint32_t loaded_head, const uint8_t *descriptors, size_t descriptor_bytes,
    uint16_t descriptor_count, uint32_t palette, const uint8_t header[10])
{
    static uint8_t seed[0x80000], first_descriptors[0x800 * 10];
    Nexus_V1_SceneTextureResources *resources = NULL;
    Nexus_V1_SceneBankCandidateState candidates = {0};
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster = {0};
    const Nexus_V1_GridTextureFlags *flags;
    const Nexus_V1_LoaderBases *bases;
    const char *slash = strrchr(level01_path, '/');
    uint32_t head = loaded_head;
    size_t prefix, first_size = 0;
    int step, ok = 0;
    if (!slash) return 0;
    prefix = (size_t)(slash - level01_path + 1);
    if (prefix > 4000) return 0;
    memcpy(seed, loaded_vram, sizeof(seed));
    if (!nexus_v1_scene_texture_bank_release(seed, sizeof(seed), &head,
            descriptors, descriptor_bytes, descriptor_count)) return 0;
    resources = nexus_v1_scene_texture_resources_create(seed, sizeof(seed), head, palette);
    if (!resources) return 0;
    for (step = 1; step <= 16; ++step) {
        int level = step == 16 ? 1 : step, size = 0, matched, loaded, bound;
        char name[16], path[4096];
        uint8_t *dgn;
        const char *md5;
        snprintf(name, sizeof(name), "LEV%02d.DGN", level);
        memcpy(path, level01_path, prefix);
        snprintf(path + prefix, sizeof(path) - prefix, "%s", name);
        dgn = load(path, &size);
        md5 = nexus_v1_known_file_md5(name);
        matched = dgn && md5 && nexus_v1_dgn_bytes_match_canonical_md5(dgn, size, md5);
        loaded = matched && nexus_v1_scene_texture_resources_load(resources, dgn, (size_t)size, 1, header, 10);
        bound = loaded && nexus_v1_scene_texture_resources_bind(resources, &candidates, &bank,
                &raster, &flags, &bases);
        if (!bound ||
            !bank.count || bank.count > 0x800 || flags->descriptor_count != bank.count ||
            bases->descriptor_count != bank.count) {
            Nexus_V1_SceneTextureResources *fresh =
                nexus_v1_scene_texture_resources_create(seed, sizeof(seed), head, palette);
            int fresh_loaded = fresh && dgn &&
                nexus_v1_scene_texture_resources_load(fresh, dgn, (size_t)size, 1, header, 10);
            fprintf(stderr, "Texture cycle failed at %s (step %d, hash %d, load %d, bind %d)\n",
                name, step, matched, loaded, bound);
            fprintf(stderr, "Fresh title-seeded load: %d\n", fresh_loaded);
            nexus_v1_scene_texture_resources_destroy(fresh);
            free(dgn);
            goto done;
        }
        if (level == 5) {
            size_t section = (size_t)(((unsigned)dgn[0x14] << 8) | dgn[0x15]) * 2048u;
            size_t source = section + 92u * 20u;
            const uint8_t *descriptor;
            size_t image, relative, clut, clut_relative;
            if (bank.count <= 92 || source + 20u > (size_t)size) {
                free(dgn);
                goto done;
            }
            descriptor = bank.descriptors + 92u * 10u;
            image = (size_t)(((unsigned)descriptor[0] << 8) | descriptor[1]) * 8u;
            relative = longword(dgn + source + 12);
            clut = (size_t)palette + (size_t)(((unsigned)descriptor[6] << 8) | descriptor[7]) * 32u;
            clut_relative = longword(dgn + source + 16);
            if (dgn[source + 6] != 0 || dgn[source + 7] != 6 ||
                dgn[source + 8] != 0 || dgn[source + 9] != 18 ||
                descriptor[2] != 0 || descriptor[3] != 0xd2 ||
                descriptor[8] != 0 || descriptor[9] != 2 ||
                image > bank.vram_size || 54u > bank.vram_size - image ||
                relative > (size_t)size - section ||
                54u > (size_t)size - section - relative ||
                clut > bank.vram_size || 32u > bank.vram_size - clut ||
                clut_relative > (size_t)size - section ||
                32u > (size_t)size - section - clut_relative ||
                memcmp(bank.vram_bus + image, dgn + section + relative, 54u) ||
                memcmp(bank.vram_bus + clut, dgn + section + clut_relative, 32u)) {
                fprintf(stderr, "LEV05 descriptor 92 differs from SH-2 upload layout\n");
                free(dgn);
                goto done;
            }
        }
        free(dgn);
        if (step == 1) {
            first_size = (size_t)bank.count * 10u;
            memcpy(first_descriptors, bank.descriptors, first_size);
        } else if (step == 16 &&
            (first_size != (size_t)bank.count * 10u ||
             memcmp(first_descriptors, bank.descriptors, first_size))) {
            fprintf(stderr, "LEV01 texture descriptors changed after level cycle\n");
            goto done;
        }
    }
    puts("PASS retail texture resource cycle through LEV01–LEV15 and back to LEV01");
    ok = 1;
done:
    nexus_v1_scene_texture_resources_destroy(resources);
    return ok;
}

static uint32_t longword(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static int captured_light_direction(const uint8_t *ram, const uint8_t *dm, size_t dm_size)
{
    static const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    Nexus_V1_SceneLight light;
    Nexus_V1_SceneLight gameplay_light;
    Nexus_V1_SceneCamera camera;
    int32_t direction[3];
    size_t i;
    if (!nexus_v1_scene_camera_decode(ram + 0x9707c, 36, &camera)) return 0;
    for (i = 0; i < 3; ++i) {
        light.angles[i] = (uint16_t)(((unsigned)ram[0x9705c + 2*i] << 8) |
                                     ram[0x9705d + 2*i]);
        light.vector[i] = (int32_t)longword(ram + 0x97440 + 4*i);
    }
    nexus_v1_scene_light_gameplay(camera.angles[1], &gameplay_light);
    for (i = 0; i < 3; ++i)
        if (light.angles[i] != gameplay_light.angles[i] ||
            light.vector[i] != gameplay_light.vector[i]) return 0;
    if (!nexus_v1_scene_light_direction(&light, &camera, dm, dm_size, parent, direction))
        return 0;
    for (i = 0; i < 3; ++i)
        if ((uint32_t)direction[i] != longword(ram + 0x97070 + 4*i)) return 0;
    direction[0] = 123;
    if (nexus_v1_scene_light_direction(&light, &camera, dm, 0, parent, direction) ||
        direction[0] != 123) return 0;
    return 1;
}

static int retail_actor_height_cases(const uint8_t *level, size_t size)
{
    /* LEV01 cells and offsets from the three retained Ymir travel runs.
     * Expected values come from executing the retail 0601ac76 instructions
     * with the source grid and fixed multiply/divide helpers. */
    static const struct { unsigned x, z; int32_t expected[3]; } cells[] = {
        {17, 11, {10246, 16348, 18982}},
        {38, 12, {-41095, -25600, -27025}},
        {20, 23, {22522, 16420, 13786}}
    };
    static const int32_t offsets[3][2] = {
        {8640, 982080}, {-983040, 5760}, {-891840, -415680}
    };
    size_t i, j;
    for (i = 0; i < sizeof(cells) / sizeof(cells[0]); ++i) {
        for (j = 0; j < 3; ++j) {
            uint8_t placement[16] = {0};
            int32_t height = 0;
            unsigned axis, byte;
            placement[1] = (uint8_t)cells[i].x;
            placement[3] = (uint8_t)cells[i].z;
            for (axis = 0; axis < 2; ++axis) {
                uint32_t value = (uint32_t)offsets[j][axis];
                for (byte = 0; byte < 4; ++byte)
                    placement[8 + 4 * axis + byte] = (uint8_t)(value >> (24 - 8 * byte));
            }
            if (!nexus_v1_grid_placement_height(level, size, placement, 16, &height) ||
                height != cells[i].expected[j]) return 0;
        }
    }
    return 1;
}

static int retail_extended_meshes(const char *directory)
{
    static Nexus_V1_Level level;
    static Workspace workspace;
    unsigned number, checked = 0, slope_x = 0, slope_z = 0;
    const int32_t matrix[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,-0x100000};
    const int32_t direction[3] = {0,0,0};
    Nexus_V1_SceneNodeProjectionBuffers buffers;
    bind_workspace(&workspace, &buffers);
    for (number = 0; number < 16; ++number) {
        char path[4096];
        uint8_t *data;
        size_t start, models;
        uint32_t count, i;
        int size;
        if (snprintf(path, sizeof(path), "%s/LEV%02u.DGN", directory, number) < 0 ||
            strlen(path) >= sizeof(path) - 1) return 0;
        data = load(path, &size);
        if (!data || size < 20 || nexus_v1_level_load(&level, data, size, 1)) {
            free(data);
            return 0;
        }
        if (number == 1 && !retail_actor_height_cases(data, (size_t)size)) {
            free(data);
            return 0;
        }
        start = (size_t)(((unsigned)data[12] << 8) | data[13]) * 2048u;
        if (start > (size_t)size || (size_t)size - start < 0x38u) {
            free(data);
            return 0;
        }
        {
            size_t grid_offset = longword(data + start + 20);
            unsigned x, z;
            if (grid_offset > (size_t)size - start ||
                64u * 64u * 8u > (size_t)size - start - grid_offset) {
                free(data);
                return 0;
            }
            {
                int32_t unchanged[3] = {1, 2, 3};
                if (nexus_v1_grid_center_position(data, (size_t)size, 64, 0, 0, unchanged) ||
                    unchanged[0] != 1 || unchanged[1] != 2 || unchanged[2] != 3 ||
                    nexus_v1_grid_center_position(data, (size_t)size, 0, 0, 0, NULL)) {
                    free(data);
                    return 0;
                }
            }
            for (z = 0; z < 64; ++z) {
                for (x = 0; x < 64; ++x) {
                    const uint8_t *cell = data + start + grid_offset + 8u * (z * 64u + x);
                    int height = (((unsigned)cell[2] << 8) | cell[3]) & 0x3ffu;
                    int adjacent;
                    int32_t position[3], xz[2];
                    int32_t terrain_height;
                    uint8_t placement[16] = {0};
                    int16_t center[2];
                    if (height & 0x200) height -= 0x400;
                    adjacent = height;
                    if ((cell[1] & 0x20u) && ((cell[1] & 0x10u) ? z + 1u < 64u : x + 1u < 64u)) {
                        const uint8_t *next = cell + ((cell[1] & 0x10u) ? 512u : 8u);
                        adjacent = (int)((((unsigned)next[2] << 8) | next[3]) & 0x3ffu);
                        if (adjacent & 0x200) adjacent -= 0x400;
                        if (adjacent != height) {
                            if (cell[1] & 0x10u) ++slope_z;
                            else ++slope_x;
                        }
                    }
                    placement[1] = (uint8_t)x;
                    placement[3] = (uint8_t)z;
                    if (!nexus_v1_grid_placement_height(data, (size_t)size,
                            placement, sizeof(placement), &terrain_height) ||
                        terrain_height != (height + adjacent) * 1024 ||
                        !nexus_v1_grid_center_position(data, (size_t)size, x, z, -1234, position) ||
                        position[0] != (int32_t)(x * 0x14000u + 0xa000u) ||
                        position[1] != (height + adjacent) * 1024 - 1234 ||
                        position[2] != (int32_t)(z * 0x14000u + 0xa000u) ||
                        ((xz[0] = position[0]), (xz[1] = position[2]),
                         !nexus_v1_live_grid_center(xz, 64, 64, center)) ||
                        center[0] != (int)x || center[1] != (int)z) {
                        fprintf(stderr, "LEV%02u cell %u,%u position failed\n", number, x, z);
                        free(data);
                        return 0;
                    }
                }
            }
        }
        /* Check the generated ceiling list against every retail source cell.
         * This checks decoding and bounds for all levels. Frame parity is
         * established separately by the captured New Game comparison. */
        {
            Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
            size_t grid = start + longword(data + start + 20);
            unsigned row;
            if (!nexus_v1_scene_grid_texture_flags(data, (size_t)size, &flags) ||
                grid > (size_t)size || 32768u > (size_t)size - grid) {
                free(data); return 0;
            }
            for (row = 0; row < 64; ++row) {
                Nexus_V1_FlatGridProjection ceiling;
                size_t face = 0;
                unsigned x;
                if (!nexus_v1_grid_ceiling_project(data, (size_t)size, 0, row, 64, 1,
                        0, flags.flags, matrix, direction, -0x140000, -0x1999,
                        -0x3e800, -0x3e800, 256, 256, &buffers, &ceiling) ||
                    ceiling.vertex_count != 256) { free(data); return 0; }
                for (x = 0; x < 64; ++x) {
                    const uint8_t *cell = data + grid + 8u * (row * 64u + x);
                    unsigned texture = data[start + 8u + ((cell[1] >> 1) & 3u)], j;
                    if (!texture || texture == 0xffu) continue;
                    if (face >= ceiling.face_count ||
                        workspace.faces[face].fill_selector != texture ||
                        (((unsigned)workspace.faces[face].flags << 8) |
                         workspace.faces[face].raw_byte_9) != flags.flags[texture]) {
                        free(data); return 0;
                    }
                    for (j = 0; j < 4; ++j)
                        if (workspace.faces[face].vertex_indexes[j] !=
                            4u * x + ((4u - j) & 3u)) { free(data); return 0; }
                    ++face;
                }
                if (face != ceiling.face_count) { free(data); return 0; }
            }
        }
        models = longword(data + start + 16);
        count = longword(data + start + 12);
        if (models > (size_t)size - start ||
            count > ((size_t)size - start - models) / 24u) {
            free(data);
            return 0;
        }
        for (i = 0; i < count; ++i) {
            const uint8_t *record = data + start + models + (size_t)i * 24u;
            Nexus_V1_DgnStructure3MeshEntryReceipt mesh;
            if (!record[0]) continue;
            if (nexus_v1_level_extract_structure3_mesh_entry(&level, data, size,
                    record[1], workspace.vertices, CAP, workspace.faces, CAP,
                    workspace.normals, CAP, &mesh) != 0 || !mesh.source_identity_valid ||
                !mesh.vertex_count || !mesh.face_count) {
                fprintf(stderr, "LEV%02u source %u key %02x%02x failed\n",
                        number, i, record[0], record[1]);
                free(data);
                return 0;
            }
            /* The full source key selects the cache entry while its low byte
             * selects the mesh. Exercise the same projection used by the
             * scene path for every extended retail record. */
            if (!nexus_v1_scene_project_entry(record[1], matrix, &level, data, size,
                    direction, -0x140000, -0x1999, -0x3e800, -0x3e800,
                    256, 256, &buffers, &mesh) ||
                mesh.entry_index != record[1] || !mesh.face_count) {
                fprintf(stderr, "LEV%02u source %u key %02x%02x projection failed\n",
                        number, i, record[0], record[1]);
                free(data);
                return 0;
            }
            ++checked;
        }
        free(data);
    }
    if (!slope_x || !slope_z) return 0;
    printf("Retail centered height transitions: %u X, %u Z\n", slope_x, slope_z);
    printf("Retail extended resource records: %u meshes extracted and projected\n", checked);
    return checked != 0;
}

/* Export the native word surface for local capture comparison. The file is
 * explicitly requested by the test caller and is never part of the repository. */
/* Replay authenticated capture packets in their original order. This isolates
 * the stepper from source scene selection and grants no renderer admission. */
static int replay_new_game_packets(const char *packet_path, const uint8_t *vram,
    const uint8_t *vram_le, const uint8_t *fbs)
{
    static Nexus_V1_SceneVdp1WordSurface surface;
    uint8_t palette[32];
    uint8_t *packets;
    int bytes, k;
    size_t i;
    if (!packet_path || !(packets = load(packet_path, &bytes))) return 0;
    if (bytes != 138 * 32) { free(packets); return 0; }
    memset(&surface, 0, sizeof(surface));
    memset(surface.command_owner, 0xff, sizeof(surface.command_owner));
    for (k = 0; k < 138; ++k) {
        const uint8_t *p = packets + k * 32;
        unsigned colour = p[6] | (unsigned)p[7] << 8;
        unsigned source = p[8] | (unsigned)p[9] << 8;
        unsigned size = p[10] | (unsigned)p[11] << 8;
        unsigned mode = (p[4] >> 3) & 7u;
        size_t image = (size_t)source * 8u, clut = (size_t)colour * 8u;
        size_t length = ((size >> 8) & 63u) * 8u * (size & 255u);
        Nexus_V1_Vdp1YmirCaptureInput input = {0};
        Nexus_V1_Vdp1YmirCaptureReceipt receipt;
        if (mode == 1) length /= 2u;
        else if (mode == 5) length *= 2u;
        else { free(packets); return 0; }
        if (image > 0x80000u || length > 0x80000u - image ||
            (mode == 1 && (clut > 0x80000u || 32u > 0x80000u - clut))) {
            free(packets); return 0;
        }
        if (mode == 1) memcpy(palette, vram_le + clut, sizeof(palette));
        input.command = p; input.command_size = 32;
        input.texture_bytes = vram + image; input.texture_size = (int)length;
        input.palette_bytes = mode == 1 ? palette : NULL;
        input.palette_size = mode == 1 ? 32 : 0;
        input.vdp1_vram = vram_le; input.vdp1_vram_size = 0x80000;
        input.command_capture_verified = input.texture_capture_verified = 1;
        input.vdp1_vram_hash_verified = input.local_origin_verified = 1;
        input.system_clip_verified = input.user_clip_verified = 1;
        input.even_odd_coord_select_verified = input.single_density_verified = 1;
        input.local_origin_x = 160; input.local_origin_y = 112;
        input.sys_clip_h = input.user_clip_x1 = 319;
        input.sys_clip_v = input.user_clip_y1 = 223;
        input.command_index = (uint16_t)k;
        if (k == 0) {
            input.texture_capture_verified = 0;
            if (nexus_v1_vdp1_ymir_capture_rasterize_words_distorted(
                    &surface, &input, &receipt, mode)) { free(packets); return 0; }
            input.texture_capture_verified = 1;
            input.command_capture_verified = 0;
            if (nexus_v1_vdp1_ymir_capture_rasterize_words_distorted(
                    &surface, &input, &receipt, mode)) { free(packets); return 0; }
            input.command_capture_verified = 1;
        }
        if (!nexus_v1_vdp1_ymir_capture_rasterize_words_distorted(
                &surface, &input, &receipt, mode) || !receipt.capture_only ||
            receipt.source_image_join_verified || receipt.palette_join_verified ||
            !receipt.texture_capture_verified || receipt.renderer_permitted) {
            free(packets); return 0;
        }
    }
    free(packets);
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        size_t off = ((i / NEXUS_FB_W) * 512u + i % NEXUS_FB_W) * 2u;
        uint16_t actual = (uint16_t)((uint16_t)fbs[off] << 8 | fbs[off + 1]);
        if (surface.words[i] != actual) return 0;
    }
    puts("New Game captured VDP1 packet replay: 71680 exact words");
    return 1;
}

static int dump_word_surface(const char *path, const Nexus_V1_SceneVdp1WordSurface *surface,
                             int owners)
{
    FILE *file;
    size_t i;
    if (!path || !*path) return 1;
    file = fopen(path, "wb");
    if (!file) return 0;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        uint16_t word = owners ? surface->command_owner[i] : surface->words[i];
        if (fputc(word >> 8, file) == EOF || fputc(word & 255, file) == EOF) {
            fclose(file);
            return 0;
        }
    }
    return fclose(file) == 0;
}

static int dump_frame(const char *path, const Nexus_V1_Vdp2SceneFrame *frame)
{
    FILE *f;
    size_t pixel;
    if (!path || !*path) return 1;
    f = fopen(path, "wb");
    if (!f) return 0;
    if (fprintf(f, "P6\n%d %d\n255\n", NEXUS_FB_W, NEXUS_FB_H) < 0) {
        fclose(f); return 0;
    }
    for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
        uint32_t color = frame->rgba[pixel];
        uint8_t rgb[3] = {(uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color};
        if (fwrite(rgb, 1, 3, f) != 3) { fclose(f); return 0; }
    }
    return fclose(f) == 0;
}

static int dump_queue(const char *path, const Nexus_V1_SceneDrawQueue *queue,
                      const Nexus_V1_SceneShadeState *shading)
{
    FILE *f;
    size_t bucket, corner, order = 0;
    if (!path || !*path) return 1;
    f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f, "order,bucket,node,face,source,size,pmod,colour,control,x0,y0,x1,y1,x2,y2,x3,y3,visibility,z0,z1,z2,z3,gouraud,floor_texture\n");
    for (bucket = 0; bucket < queue->bucket_count; ++bucket) {
        int n = queue->heads[bucket];
        while (n >= 0) {
            const Nexus_V1_SceneQueuedFace *entry;
            if ((size_t)n >= queue->count || order >= queue->count) { fclose(f); return 0; }
            entry = &queue->faces[n];
            fprintf(f, "%zu,%zu,%u,%u,%u,%u,%u,%u,%u", order++, bucket,
                    entry->node_index, entry->face_index, entry->texture.words.source,
                    entry->texture.words.size, entry->texture.words.pmod,
                    entry->texture.words.colour, entry->texture.words.control);
            for (corner = 0; corner < 4; ++corner)
                fprintf(f, ",%u,%u", entry->texture.corners[corner] >> 16,
                        entry->texture.corners[corner] & 0xffffu);
            {
                uint16_t table = 0;
                if (shading && !nexus_v1_scene_shade_table(entry->visibility,
                        entry->camera_depths, shading, &table)) { fclose(f); return 0; }
                fprintf(f, ",%u,%d,%d,%d,%d,%u,%u\n", entry->visibility, entry->camera_depths[0],
                        entry->camera_depths[1], entry->camera_depths[2], entry->camera_depths[3],
                        table, entry->floor_texture);
            }
            n = queue->links[n];
        }
    }
    return fclose(f) == 0;
}

typedef struct {
    const Nexus_V1_HudSceneInput *hud;
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
} HudInsertProbe;

static int insert_real_hud(Nexus_V1_SceneVdp1WordSurface *surface, void *context)
{
    HudInsertProbe *probe = context;
    return nexus_v1_hud_scene_draw_marker(surface, probe->hud, &probe->receipt);
}

typedef struct {
    uint16_t ordinal;
    int calls, fail, prefix_valid;
} InsertProbe;

static int insert_probe(Nexus_V1_SceneVdp1WordSurface *surface, void *context)
{
    InsertProbe *probe = context;
    size_t i;
    ++probe->calls;
    probe->prefix_valid = 1;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        uint16_t owner = surface->command_owner[i];
        if (owner != NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER && owner >= probe->ordinal)
            probe->prefix_valid = 0;
        surface->words[i] = 0x8001U;
        surface->command_owner[i] = probe->ordinal;
    }
    return !probe->fail;
}

int main(int argc, char **argv)
{
    int scene_update_tested = 0, moved_scene_update_tested = 0, display_update_tested = 0;
    int launcher_capture_tested = 0;
    const char *retail_directory = getenv("FIRESTAFF_NEXUS_RETAIL_DIRECTORY");
    if (retail_directory && *retail_directory && !retail_extended_meshes(retail_directory))
        return 96;
    static Workspace a, b;
    static uint8_t vram[0x80000], vram_le[0x80000], descriptors[82 * 10];
    static Nexus_V1_SceneFaceCandidate bank_candidates[CAP], reference_candidates[CAP];
    uint8_t context[64] = {0}, header[10] = {0};
    Nexus_V1_GridTextureFlags grid_flags = {{0},0,0,0};
    Nexus_V1_LoaderBases bases;
    Nexus_V1_SceneCandidateState reference_state = {0};
    Nexus_V1_SceneBankCandidateState bank_state = {0};
    size_t candidate_total = 0, queued = 0;
    int16_t bucket_heads[512], bucket_tails[512], links[8192];
    static Nexus_V1_SceneQueuedFace queued_faces[8192];
    static int16_t queue_heads[512], queue_tails[512], queue_links[8192];
    Nexus_V1_SceneDrawQueue queue;
    static Nexus_V1_SceneVdp1WordSurface raster_a, raster_b, batch_scratch;
    static uint8_t decoded[504 * 255 * 2], packed[504 * 255 * 2];
    int raster_verified = 0, indexed_verified = 0, direct_verified = 0, batch_verified = 0;
    int loader_pose_verified = 0;
    static Nexus_V1_Level level;
    Nexus_V1_SceneNodeProjectionBuffers ba, bb;
    Nexus_V1_TitleSceneNode nodes[128];
    Nexus_V1_TitleSceneTransform transformed[128];
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneTransform captured[62];
    int32_t view[12], reference_view[12];
    Nexus_V1_DgnStructure3MeshEntryReceipt ra, rb;
    const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    int32_t direction[3] = {0,0,0};
    uint8_t *ram, *dgn, *dm;
    int ram_size, dgn_size, dm_size, vram_size;
    uint32_t head, palette;
    Nexus_V1_SceneTextureResources *texture_resources;
    size_t count, i, projected = 0;
    if (argc != 9) return 2;
    ram = load(argv[1], &ram_size); dgn = load(argv[2], &dgn_size);
    dm = load(argv[3], &dm_size);
    {
        uint8_t *captured_vram = load(argv[4], &vram_size);
        if (!captured_vram || vram_size != (int)sizeof(vram)) return 17;
        memcpy(vram, captured_vram, sizeof(vram));
        free(captured_vram);
    }
    if (!ram || ram_size != 1048576 || longword(ram + 0x968c0) != 0x06097070u)
        return 69;
    for (i = 0; i < 3; ++i) direction[i] = (int32_t)longword(ram + 0x97070 + i * 4);
    if (!ram || !dgn || !dm || ram_size != 1048576 ||
        nexus_v1_level_load(&level, dgn, dgn_size, 0) ||
        !nexus_v1_title_scene_graph(dgn, (size_t)dgn_size, 32, 31, 5,
                                    nodes, 128, &count) || count != 61) return 3;
    if (!captured_light_direction(ram, dm, (size_t)dm_size)) return 158;
    {
        Nexus_V1_SceneTextureResources *restored = nexus_v1_title_texture_restore(
            dgn, (size_t)dgn_size, dm, (size_t)dm_size, ram, (size_t)ram_size, 1,
            vram, sizeof(vram));
        Nexus_V1_SceneBankCandidateState candidates = {0};
        Nexus_V1_SceneVdp1Bank bank;
        Nexus_V1_SceneVdp1RasterState raster = {0};
        const Nexus_V1_GridTextureFlags *flags;
        const Nexus_V1_LoaderBases *bases;
        size_t offset = 0x4be44u + (size_t)(((unsigned)ram[0x49b0a] << 8) |
            ram[0x49b0b]) * 10u;
        if (!restored || !nexus_v1_scene_texture_resources_bind(restored, &candidates,
                &bank, &raster, &flags, &bases) ||
            memcmp(bank.descriptors, ram + offset, bank.count * 10u) ||
            memcmp(bank.vram_bus, vram, sizeof(vram))) return 218;
        nexus_v1_scene_texture_resources_destroy(restored);
        if (nexus_v1_title_texture_restore(dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                ram, (size_t)ram_size, 0, vram, sizeof(vram))) return 219;
        ram[offset] ^= 1u;
        restored = nexus_v1_title_texture_restore(dgn, (size_t)dgn_size, dm, (size_t)dm_size,
            ram, (size_t)ram_size, 1, vram, sizeof(vram));
        ram[offset] ^= 1u;
        if (restored) return 220;
        vram[0x1814u * 8u] ^= 1u;
        restored = nexus_v1_title_texture_restore(dgn, (size_t)dgn_size, dm, (size_t)dm_size,
            ram, (size_t)ram_size, 1, vram, sizeof(vram));
        vram[0x1814u * 8u] ^= 1u;
        if (restored) return 221;
        {
            size_t image = (size_t)(((unsigned)ram[offset] << 8) | ram[offset + 1]) * 8u;
            if (image >= sizeof(vram)) return 222;
            vram[image] ^= 1u;
            restored = nexus_v1_title_texture_restore(dgn, (size_t)dgn_size, dm,
                (size_t)dm_size, ram, (size_t)ram_size, 1, vram, sizeof(vram));
            vram[image] ^= 1u;
            if (restored) return 223;
        }
        puts("Retail title texture bank restored from captured memory");
    }
    {
        uint8_t captured_tables[32 * 8];
        const size_t table_offset = 0x1814u * 8u;
        if (dm_size < 0x3a1a0) return 70;
        memcpy(captured_tables, vram + table_offset, sizeof(captured_tables));
        memset(vram + table_offset, 0, sizeof(captured_tables));
        if (!nexus_v1_scene_shade_tables_load(dm + 0x3a180, 32, 1, 0x1814,
                vram, sizeof(vram)) ||
            memcmp(captured_tables, vram + table_offset, sizeof(captured_tables))) return 71;
        if (nexus_v1_scene_shade_tables_load(dm + 0x3a180, 32, 0, 0x1814,
                vram, sizeof(vram)) ||
            memcmp(captured_tables, vram + table_offset, sizeof(captured_tables))) return 72;
    }
    if (!nexus_v1_scene_camera_decode(ram + 0x9707c, (size_t)ram_size - 0x9707c, &camera) ||
        !nexus_v1_scene_camera_transform(&camera, dm, (size_t)dm_size, parent, view) ||
        !nexus_v1_title_scene_transforms(dgn, (size_t)dgn_size, 32, 31, 5,
            &camera, dm, (size_t)dm_size, parent, parent, transformed, 128, &count))
        return 10;
    {
        const char *path = getenv("FIRESTAFF_NEXUS_GRID_LEVEL11");
        if (path && *path) {
            Nexus_V1_FlatScenePlacement flat;
            Nexus_V1_TitleSceneNode edge_nodes[8];
            size_t edge_count = 0, node;
            int level_size, found = 0;
            uint8_t *level_data = load(path, &level_size);
            if (!level_data ||
                !nexus_v1_flat_scene_placement(level_data, (size_t)level_size, 3, 63, &flat) ||
                flat.structure1a_index != 219 ||
                !nexus_v1_title_scene_graph(level_data, (size_t)level_size, 3, 63, 0,
                    edge_nodes, 8, &edge_count)) return 82;
            for (node = 1; node + 1 < edge_count; ++node)
                if (edge_nodes[node].placement.family == NEXUS_V1_PLACEMENT_FLAT &&
                    edge_nodes[node].placement.source_index == 219 &&
                    edge_nodes[node].placement.grid_x == 3 &&
                    edge_nodes[node].placement.grid_z == 63) ++found;
            if (found != 1) return 83;
            {
                uint16_t key = 0;
                if (!nexus_v1_flat_scene_model_key(level_data, (size_t)level_size, 26, 26, &key) ||
                    key != 0x0238 ||
                    !nexus_v1_flat_scene_placement(level_data, (size_t)level_size, 26, 26, &flat) ||
                    flat.structure3_index != 0x38)
                    return 86;
                {
                    Nexus_V1_TitleSceneTransform nodes[16];
                    static Nexus_V1_Level resource_level;
                    static Workspace resource_workspace;
                    Nexus_V1_SceneNodeProjectionBuffers buffers;
                    Nexus_V1_DgnStructure3MeshEntryReceipt mesh;
                    size_t count = 0, j;
                    if (!nexus_v1_title_scene_transforms(level_data, (size_t)level_size,
                            26, 26, 0, &camera, dm, (size_t)dm_size,
                            parent, parent, nodes, 16, &count) ||
                        nexus_v1_level_load(&resource_level, level_data, level_size, 1))
                        return 94;
                    bind_workspace(&resource_workspace, &buffers);
                    for (j = 1; j + 1 < count; ++j)
                        if (nodes[j].node.placement.resource_key == key) break;
                    if (j + 1 >= count || nodes[j].node.mesh_index != 0x38 ||
                        !nexus_v1_title_scene_project_transformed(&nodes[j], &resource_level,
                            level_data, level_size, direction, -0x140000, -0x1999,
                            -0x3e800, -0x3e800, 256, 256, &buffers, &mesh) ||
                        mesh.entry_index != 0x38 || !mesh.face_count) return 95;
                }
                key = 0xbeef;
                if (nexus_v1_flat_scene_model_key(level_data, (size_t)level_size, 64, 0, &key) ||
                    key != 0xbeef) return 87;
            }
            {
                static Nexus_V1_TitleSceneTransform edge_transforms[128];
                static Workspace edge_workspace;
                Nexus_V1_SceneNodeProjectionBuffers projection;
                Nexus_V1_SceneCamera next;
                Nexus_V1_SceneWindow selected;
                Nexus_V1_GridTextureFlags flags = {{0},0,0,0};
                Nexus_V1_FlatGridProjection ground;
                uint16_t angles[3] = {0, 0x8000, 0};
                int32_t xz[2], position[3];
                size_t count = 0;
                if (!nexus_v1_saturn_position(3, 63, 0, 0, xz)) return 84;
                position[0] = xz[0]; position[1] = 0xe666; position[2] = xz[1];
                bind_workspace(&edge_workspace, &projection);
                if (!nexus_v1_scene_live_transforms(level_data, (size_t)level_size, 5,
                        &camera, position, angles, 0, 0, dm, (size_t)dm_size, parent,
                        parent, &next, &selected, edge_transforms, 128, &count) ||
                    selected.x != 0 || selected.z != 58 || selected.width != 9 ||
                    selected.height != 6 ||
                    !nexus_v1_scene_grid_texture_flags(level_data, (size_t)level_size, &flags) ||
                    !nexus_v1_title_scene_project_ground(&edge_transforms[0], level_data,
                        (size_t)level_size, &selected, 0, flags.flags, direction,
                        -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256,
                        &projection, &ground) || ground.face_count != 54 ||
                    ground.vertex_count != 216) return 85;
            }
            free(level_data);
        }
    }
    /* Select gameplay geometry around the retail New Game starting cell.
     * The Y value is supplied by the captured actor; it is not inferred
     * from the grid. */
    {
        const char *path = getenv("FIRESTAFF_NEXUS_GRID_LEVEL01");
        if (path && *path) {
            static Nexus_V1_TitleSceneTransform game_nodes[128], direct[128];
            Nexus_V1_SceneCamera next;
            Nexus_V1_SceneWindow selected;
            uint16_t angles[3] = {0, 0x8000, 0};
            int32_t xz[2], position[3];
            size_t game_count = 0, direct_count = 0;
            int level_size;
            uint8_t *level_data = load(path, &level_size);
            if (!level_data || !nexus_v1_saturn_position(29, 47, 0, 0, xz))
                return 73;
            position[0] = xz[0]; position[1] = 0xe666; position[2] = xz[1];
            {
                Nexus_V1_TitleSceneTransform from_grid[128], from_position[128];
                Nexus_V1_SceneCamera grid_camera, position_camera;
                Nexus_V1_SceneWindow grid_window, position_window;
                size_t grid_count = 0, position_count = 0;
                Nexus_V1_GameState game = {0};
                game.current_level = 1;
                game.party_x = 29;
                game.party_y = 47;
                game.party_dir = NEXUS_DIR_NORTH;
                if (!nexus_v1_game_scene_transforms(&game, 1, level_data, (size_t)level_size,
                        5, 0xe666, angles, &camera, 0, 0, dm, (size_t)dm_size,
                        parent, parent, &grid_camera, &grid_window, from_grid, 128, &grid_count) ||
                    !nexus_v1_scene_live_transforms(level_data, (size_t)level_size, 5,
                        &camera, position, angles, 0, 0, dm, (size_t)dm_size, parent, parent,
                        &position_camera, &position_window, from_position, 128, &position_count) ||
                    grid_count != position_count ||
                    memcmp(&grid_camera, &position_camera, sizeof(grid_camera)) ||
                    memcmp(&grid_window, &position_window, sizeof(grid_window)) ||
                    memcmp(from_grid, from_position, grid_count * sizeof(*from_grid))) return 97;
                game.dungeon_start.status = NEXUS_V1_DUNGEON_START_READY;
                game.dungeon_start.level = 1;
                game.dungeon_start.party_x = game.party_x;
                game.dungeon_start.party_y = game.party_y;
                game.dungeon_start.party_dir = game.party_dir;
                game.dungeon_start.saturn_initial_placement_bound =
                    nexus_v1_game_retail_new_game_placement(dm, (size_t)dm_size,
                        game.dungeon_start.saturn_initial_placement);
                if (!game.dungeon_start.saturn_initial_placement_bound ||
                    !nexus_v1_game_scene_transforms(&game, 1, level_data, (size_t)level_size,
                        5, 0, angles, &camera, 0, 0, dm, (size_t)dm_size,
                        parent, parent, &grid_camera, &grid_window, from_grid, 128, &grid_count) ||
                    grid_count != position_count ||
                    memcmp(&grid_camera, &position_camera, sizeof(grid_camera)) ||
                    memcmp(&grid_window, &position_window, sizeof(grid_window)) ||
                    memcmp(from_grid, from_position, grid_count * sizeof(*from_grid))) return 132;
                game.current_level = 2;
                if (nexus_v1_game_scene_transforms(&game, 1, level_data, (size_t)level_size,
                        5, 0xe666, angles, &camera, 0, 0, dm, (size_t)dm_size,
                        parent, parent, &grid_camera, &grid_window, from_grid, 128, &grid_count))
                    return 98;
                game.current_level = 1;
                game.party_dir = -1;
                if (nexus_v1_game_scene_transforms(&game, 1, level_data, (size_t)level_size,
                        5, 0xe666, angles, &camera, 0, 0, dm, (size_t)dm_size,
                        parent, parent, &grid_camera, &grid_window, from_grid, 128, &grid_count))
                    return 99;
                {
                    const char *root = getenv("FIRESTAFF_NEXUS_NEW_GAME_CAPTURE_DIR");
                    if (root && *root) {
                        char capture_path[4096];
                        Nexus_V1_SceneCamera captured, rebound;
                        int capture_size;
                        uint8_t *capture_ram;
                        int written = snprintf(capture_path, sizeof(capture_path),
                                               "%s/wram-hi.bin", root);
                        if (written < 0 || (size_t)written >= sizeof(capture_path) ||
                            !(capture_ram = load(capture_path, &capture_size)) ||
                            capture_size != 1048576 ||
                            !nexus_v1_scene_camera_decode(capture_ram + 0x9707c,
                                (size_t)capture_size - 0x9707c, &captured)) return 106;
                        game.current_level = (int)(capture_ram[0x64544] << 8 |
                                                   capture_ram[0x64545]);
                        game.party_x = (int)(capture_ram[0x64548] << 8 | capture_ram[0x64549]);
                        game.party_y = (int)(capture_ram[0x6454a] << 8 | capture_ram[0x6454b]);
                        if (!nexus_v1_saturn_heading_direction(
                                (uint16_t)(capture_ram[0x64546] << 8 | capture_ram[0x64547]),
                                &game.party_dir) ||
                            !nexus_v1_game_scene_transforms(&game, 1, level_data,
                                (size_t)level_size, 5, 0xe666, captured.angles, &captured,
                                0, 0, dm, (size_t)dm_size, parent, parent, &rebound,
                                &grid_window, from_grid, 128, &grid_count) ||
                            memcmp(rebound.first_translation, captured.first_translation,
                                   sizeof(captured.first_translation)) ||
                            memcmp(rebound.origin_translation, captured.origin_translation,
                                   sizeof(captured.origin_translation)) ||
                            memcmp(rebound.angles, captured.angles, sizeof(captured.angles)) ||
                            rebound.order != captured.order) return 107;
                        free(capture_ram);
                        puts("Retail New Game party pose matches captured camera");
                    }
                }
            }
            {
                uint16_t key = 0;
                Nexus_V1_FlatScenePlacement flat;
                Nexus_V1_TitleSceneNode nodes[16];
                size_t n = 0, found = 0, j;
                if (!nexus_v1_flat_scene_model_key(level_data, (size_t)level_size, 24, 36, &key) ||
                    key != 0x0122 ||
                    !nexus_v1_flat_scene_placement(level_data, (size_t)level_size, 24, 36,
                                                   &flat) ||
                    !nexus_v1_flat_scene_placement_keyed(level_data, (size_t)level_size,
                        24, 36, &flat, &key) || key != 0x0122 ||
                    flat.structure3_index != 0x22 ||
                    !nexus_v1_title_scene_graph(level_data, (size_t)level_size, 24, 36, 0,
                        nodes, 16, &n)) return 88;
                for (j = 1; j + 1 < n; ++j)
                    if (nodes[j].mesh_source == NEXUS_V1_SCENE_RETAIL_MESH &&
                        nodes[j].mesh_index == 0x22 && nodes[j].placement.resource_key == key) ++found;
                if (found != 1) return 89;
                {
                    Nexus_V1_TitleSceneTransform transforms[16];
                    static Nexus_V1_Level resource_level;
                    static Workspace resource_workspace;
                    Nexus_V1_SceneNodeProjectionBuffers resource_buffers;
                    Nexus_V1_DgnStructure3MeshEntryReceipt resource_mesh;
                    size_t transformed_count = 0;
                    if (!nexus_v1_title_scene_transforms(level_data, (size_t)level_size,
                            24, 36, 0, &camera, dm, (size_t)dm_size, parent, parent,
                            transforms, 16, &transformed_count) || transformed_count != n)
                        return 90;
                    for (j = 1; j + 1 < transformed_count; ++j)
                        if (transforms[j].node.mesh_source == NEXUS_V1_SCENE_RETAIL_MESH &&
                            transforms[j].node.mesh_index == 0x22 &&
                            transforms[j].node.placement.resource_key == key) break;
                    if (j + 1 >= transformed_count) return 91;
                    if (nexus_v1_level_load(&resource_level, level_data, level_size, 1))
                        return 92;
                    bind_workspace(&resource_workspace, &resource_buffers);
                    if (!nexus_v1_title_scene_project_transformed(&transforms[j],
                            &resource_level, level_data, level_size, direction,
                            -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256,
                            &resource_buffers, &resource_mesh) ||
                        resource_mesh.entry_index != 0x22 || !resource_mesh.face_count)
                        return 93;
                }
            }
            if (!nexus_v1_scene_live_transforms(level_data, (size_t)level_size, 5,
                    &camera, position, angles, 0, 0, dm, (size_t)dm_size, parent,
                    parent, &next, &selected, game_nodes, 128, &game_count) ||
                selected.x != 24 || selected.z != 42 || selected.width != 11 ||
                selected.height != 11 || game_count != 17 ||
                !nexus_v1_title_scene_transforms(level_data, (size_t)level_size,
                    29, 47, 5, &next, dm, (size_t)dm_size, parent, parent,
                    direct, 128, &direct_count) || direct_count != game_count ||
                memcmp(game_nodes, direct, game_count * sizeof(*direct))) return 74;
            {
                static Nexus_V1_Level game_level;
                static Workspace game_workspace;
                Nexus_V1_SceneNodeProjectionBuffers projection;
                size_t node, projected_faces = 0, projected_vertices = 0;
                if (nexus_v1_level_load(&game_level, level_data, level_size, 1))
                    return 75;
                bind_workspace(&game_workspace, &projection);
                {
                    Nexus_V1_GridTextureFlags flags = {{0},0,0,0};
                    Nexus_V1_FlatGridProjection ground;
                    size_t written = 0, special = 0;
                    size_t start = (size_t)(((unsigned)level_data[12] << 8) |
                                             level_data[13]) * 2048u;
                    size_t grid = start + longword(level_data + start + 0x14);
                    /* Material selectors are relative in this geometry check.
                     * Live texture allocation is bound separately. */
                    if (!nexus_v1_scene_grid_texture_flags(level_data,
                            (size_t)level_size, &flags) ||
                        !nexus_v1_title_scene_project_ground(&game_nodes[0], level_data,
                            (size_t)level_size, &selected, 0, flags.flags, direction,
                            -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256,
                            &projection, &ground) || ground.vertex_count != 484 ||
                        ground.face_count != 121 ||
                        nexus_v1_title_scene_empty_ceiling(&game_nodes[game_count - 1],
                            level_data, (size_t)level_size, &selected)) return 78;
                    for (node = 0; node < ground.face_count; ++node) {
                        const uint8_t *cell = level_data + grid + 8u *
                            ((selected.z + node / selected.width) * 64u +
                             selected.x + node % selected.width);
                        unsigned index = ((cell[0] & 15u) << 1) | (cell[1] >> 7);
                        unsigned selector = (cell[4] & 2u) ? (0x800u | index) : index;
                        if (cell[0] & 0x20u) selector |= 0x8000u;
                        if (cell[0] & 0x10u) selector |= 0x4000u;
                        if (cell[1] & 6u) ++special;
                        if (game_workspace.faces[node].fill_selector != selector ||
                            game_workspace.faces[node].flags != (flags.flags[index] >> 8) ||
                            game_workspace.faces[node].raw_byte_9 != (uint8_t)flags.flags[index])
                            return 80;
                    }
                    if (special != 6) return 81;
                    for (node = 0; node < ground.vertex_count; ++node)
                        if (game_workspace.masks[node] & 8u) ++written;
                    if (!written) return 79;
                    printf("Retail LEV01 ground: %zu faces, %zu projected X coordinates\n",
                           ground.face_count, written);
                }
                for (node = 1; node + 1 < game_count; ++node) {
                    Nexus_V1_DgnStructure3MeshEntryReceipt mesh;
                    if (!nexus_v1_title_scene_project_transformed(&game_nodes[node],
                            &game_level, level_data, level_size, direction,
                            -0x140000, -0x1999, -0x3e800, -0x3e800,
                            256, 256, &projection, &mesh)) {
                        fprintf(stderr, "Retail gameplay mesh failed at node %zu, entry %u, directory %d/%d/%d/%d/%d, count %u\n",
                            node, game_nodes[node].node.mesh_index,
                            game_level.structure3_payload.valid,
                            game_level.structure3_directory.valid,
                            game_level.structure3_entry_headers.valid,
                            game_level.structure3_faces.valid,
                            game_level.structure3_vectors.valid,
                            game_level.structure3_directory.entry_count);
                        {
                            Nexus_V1_DgnStructure3MeshEntryReceipt diagnostic;
                            int extracted = nexus_v1_level_extract_structure3_mesh_entry(
                                &game_level, level_data, level_size,
                                (int)game_nodes[node].node.mesh_index, game_workspace.vertices,
                                CAP, game_workspace.faces, CAP, game_workspace.normals, CAP,
                                &diagnostic);
                            fprintf(stderr, "extract=%d valid=%d identity=%d vertices=%d faces=%d normals=%d\n",
                                extracted, diagnostic.valid, diagnostic.source_identity_valid,
                                diagnostic.vertex_count, diagnostic.face_count, diagnostic.normal_count);
                        }
                        return 76;
                    }
                    projected_faces += (size_t)mesh.face_count;
                    projected_vertices += (size_t)mesh.vertex_count;
                }
                if (projected_faces != 310 || projected_vertices != 496) return 77;
                printf("Retail LEV01 start: %zu source meshes, %zu vertices, %zu faces projected\n",
                       game_count - 2, projected_vertices, projected_faces);
            }
            free(level_data);
        }
    }
    {
        static Nexus_V1_TitleSceneTransform live[128];
        Nexus_V1_SceneCamera next;
        Nexus_V1_SceneWindow window;
        size_t live_count = 0;
        /* Rebind the captured normalized origin as an entity pose. The
         * vertical adjustment is already included in this origin. */
        if (!nexus_v1_title_scene_live_transforms(dgn, (size_t)dgn_size, &camera,
                camera.origin_translation, camera.angles, 0, 0, dm, (size_t)dm_size,
                parent, parent, &next, &window, live, 128, &live_count) ||
            live_count != count || window.x != 27 || window.z != 26 ||
            window.width != 11 || window.height != 11 ||
            memcmp(live, transformed, count * sizeof(*live))) return 33;
        {
            int32_t invalid[3] = {-1, 0, 0};
            Nexus_V1_SceneCamera before = next;
            Nexus_V1_SceneWindow before_window = window;
            if (nexus_v1_title_scene_live_transforms(dgn, (size_t)dgn_size, &camera,
                    invalid, camera.angles, 0, 0, dm, (size_t)dm_size, parent, parent,
                    &next, &window, live, 128, &live_count) ||
                memcmp(&next, &before, sizeof(next)) ||
                memcmp(&window, &before_window, sizeof(window))) return 34;
        }
    }
    if (!nexus_v1_scene_node_transforms(ram, (size_t)ram_size, 0x06000000, 0x06049b10,
            dm, (size_t)dm_size, parent, captured, 62, &count) || count != 62) return 13;
    /* Reconstruct the pre-bank free list, then load the source textures.
     * The captured table remains an independent reference for the candidates. */
    head = longword(ram + 0x95248);
    palette = longword(ram + 0x95218) - 0x25c00000u;
    if (!nexus_v1_scene_texture_bank_release(vram, sizeof(vram), &head,
            ram + 0x4be44 + 0x14cu * 10u, 82u * 10u, 82)) return 18;
    /* Recover the overwritten header words from retained loader globals. */
    memcpy(header+4, ram+0x49b06, 2);
    memcpy(header+8, ram+0x49b0a, 2);
    {
        /* Resolve the original title caller's header and load the retail bank
         * using its initialized pool. The captured pool remains the reference. */
        const uint8_t *pool_header;
        size_t pool_header_size;
        Nexus_V1_SceneTextureResources *fresh;
        Nexus_V1_SceneBankCandidateState candidates = {0};
        Nexus_V1_SceneVdp1Bank bank;
        Nexus_V1_SceneVdp1RasterState raster = {0};
        const Nexus_V1_GridTextureFlags *flags;
        const Nexus_V1_LoaderBases *loaded_bases;
        if (!nexus_v1_dgn_bytes_match_canonical_md5(dm, dm_size,
                nexus_v1_known_file_md5("DM.BIN")) ||
            !nexus_v1_scene_title_pool_header(dm, (size_t)dm_size, 1,
                &pool_header, &pool_header_size)) return 190;
        fresh = nexus_v1_scene_texture_resources_create_from_pool(vram, sizeof(vram),
            pool_header, pool_header_size);
        if (!fresh || !nexus_v1_scene_texture_resources_load(fresh, dgn,
                (size_t)dgn_size, 1, header, sizeof(header)) ||
            !nexus_v1_scene_texture_resources_bind(fresh, &candidates, &bank,
                &raster, &flags, &loaded_bases) ||
            bank.palette_vram_base != palette ||
            loaded_bases->descriptor_count != 82u) {
            nexus_v1_scene_texture_resources_destroy(fresh);
            return 190;
        }
        nexus_v1_scene_texture_resources_destroy(fresh);
    }
    texture_resources = nexus_v1_scene_texture_resources_create(vram, sizeof(vram), head, palette);
    if (!texture_resources || !nexus_v1_scene_texture_resources_load(texture_resources,
            dgn, (size_t)dgn_size, 1, header, sizeof(header))) return 149;
    if (!nexus_v1_scene_load(dgn, (size_t)dgn_size, 1, header, sizeof(header), palette,
            vram, sizeof(vram), &head, descriptors, sizeof(descriptors), &grid_flags, &bases) ||
        bases.descriptor_count != 82 || bases.palette_count != 80 ||
        memcmp(descriptors, ram + 0x4be44 + (size_t)bases.material_base * 10u,
               sizeof(descriptors))) return 19;
    {
        const char *level01 = getenv("FIRESTAFF_NEXUS_TEXTURE_CYCLE_LEVEL01");
        if (level01 && *level01 && !verify_texture_level_cycle(level01, vram, head,
                descriptors, sizeof(descriptors), bases.descriptor_count, palette, header))
            return 189;
    }
    {
        Nexus_V1_SceneBankCandidateState candidates = {0};
        Nexus_V1_SceneVdp1Bank bank;
        Nexus_V1_SceneVdp1RasterState raster = {0};
        const Nexus_V1_GridTextureFlags *loaded_flags;
        const Nexus_V1_LoaderBases *loaded_bases;
        size_t n;
        if (!nexus_v1_scene_texture_resources_bind(texture_resources, &candidates,
                &bank, &raster, &loaded_flags, &loaded_bases) ||
            memcmp(bank.vram_bus, vram, sizeof(vram)) ||
            memcmp(bank.descriptors, descriptors, sizeof(descriptors)) ||
            memcmp(loaded_flags, &grid_flags, sizeof(grid_flags)) ||
            memcmp(loaded_bases, &bases, sizeof(bases)) ||
            candidates.material_base != bases.material_base) return 150;
        for (n = 0; n < sizeof(vram); n += 2)
            if (raster.vram_le[n] != vram[n+1] ||
                raster.vram_le[n+1] != vram[n]) return 151;
        if (nexus_v1_scene_texture_resources_load(texture_resources, dgn,
                (size_t)dgn_size, 0, header, sizeof(header)) ||
            memcmp(bank.vram_bus, vram, sizeof(vram))) return 152;
        {
            uint8_t invalid_header[sizeof(header)];
            const uint8_t *previous_vram = bank.vram_bus;
            memcpy(invalid_header, header, sizeof(header));
            invalid_header[4] = invalid_header[5] = 0xff;
            /* The palette index overflows during upload after the old
             * allocations have been released in the staged copy. */
            if (nexus_v1_scene_texture_resources_load(texture_resources, dgn,
                    (size_t)dgn_size, 1, invalid_header, sizeof(invalid_header)) ||
                !nexus_v1_scene_texture_resources_bind(texture_resources, &candidates,
                    &bank, &raster, &loaded_flags, &loaded_bases) ||
                bank.vram_bus != previous_vram ||
                memcmp(bank.vram_bus, vram, sizeof(vram))) return 154;
        }
    }
    for (i = 0; i < sizeof(vram); i += 2) {
        vram_le[i] = vram[i + 1]; vram_le[i + 1] = vram[i];
    }
    context[60] = (uint8_t)(palette >> 27);
    context[61] = (uint8_t)(palette >> 19);
    context[62] = (uint8_t)(palette >> 11);
    context[63] = (uint8_t)(palette >> 3);
    bank_state.bank.colour_base = palette / 8u;
    context[32] = 0x06; context[33] = 0x04; context[34] = 0xbe; context[35] = 0x44;
    /* The source renderer reads these signed screen bounds from 06097450. */
    if (longword(ram + 0x97450) != (uint32_t)-160 ||
        longword(ram + 0x97454) != 160 ||
        longword(ram + 0x97458) != (uint32_t)-112 ||
        longword(ram + 0x9745c) != 112) return 57;
    if (longword(ram + 0x96884) != 10 || longword(ram + 0x96888) != 512) return 64;
    reference_state.bounds = (Nexus_V1_SceneClipBounds){-160, 160, -112, 112};
    reference_state.material_base = bases.material_base;
    reference_state.remap_bytes = ram + 0x747a8;
    reference_state.remap_size = (size_t)ram_size - 0x747a8;
    reference_state.context_bytes = context;
    reference_state.context_size = sizeof(context);
    reference_state.table_bytes = ram + 0x4be44;
    reference_state.table_size = 0x19e * 10u;
    reference_state.table_address = 0x0604be44;
    bank_state.bounds = reference_state.bounds;
    bank_state.material_base = reference_state.material_base;
    bank_state.remap = reference_state.remap_bytes;
    bank_state.remap_size = reference_state.remap_size;
    bank_state.bank.descriptors = descriptors;
    bank_state.bank.first = bases.material_base;
    bank_state.bank.count = 82;
    bank_state.bank.context_mode = longword(ram + 0x968b0);
    count = 61;
    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails, 512,
            queue_links, queued_faces, 8192)) return 36;
    bind_workspace(&a, &ba); bind_workspace(&b, &bb);
    memset(bucket_heads, 0xff, sizeof(bucket_heads));
    memset(bucket_tails, 0xff, sizeof(bucket_tails));
    memset(links, 0xff, sizeof(links));
    {
        Nexus_V1_SceneWindow window;
        Nexus_V1_FlatGridProjection ga = {0}, gb = {0};
        uint16_t selector = (uint16_t)(((uint16_t)ram[0x49b0a] << 8) | ram[0x49b0b]);
        if (!nexus_v1_scene_window(32, 31, 5, 64, 64, &window) ||
            !nexus_v1_title_scene_project_ground(&transformed[0], dgn, (size_t)dgn_size,
                &window, selector, grid_flags.flags, direction, -0x140000, -0x1999,
                -0x3e800, -0x3e800, 256, 256, &ba, &ga) ||
            !nexus_v1_flat_grid_project(dgn, (size_t)dgn_size, window.x, window.z,
                window.width, window.height, selector, grid_flags.flags, transformed[0].view,
                direction, -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &bb, &gb) ||
            ga.vertex_count != 484 || ga.face_count != 121 ||
            ga.vertex_count != gb.vertex_count || ga.face_count != gb.face_count ||
            memcmp(a.camera, b.camera, ga.vertex_count * sizeof(*a.camera)) ||
            memcmp(a.screen, b.screen, ga.vertex_count * sizeof(*a.screen)) ||
            memcmp(a.masks, b.masks, ga.vertex_count * sizeof(*a.masks)) ||
            memcmp(a.flags, b.flags, ga.face_count * sizeof(*a.flags))) return 24;
        {
            Nexus_V1_SceneBankCandidateState ground_state = bank_state;
            size_t na = 0, nb = 0, j, textured = 0, skipped = 0;
            /* The captured ground faces contain the already relocated
             * selectors. Compare their candidate resolution with the
             * source-generated faces using the same projected coordinates. */
            for (j = 0; j < ga.face_count; ++j) {
                const uint8_t *f = ram + 0x6ee48 + 12 * j;
                unsigned k;
                for (k = 0; k < 4; ++k)
                    bb.faces[j].vertex_indexes[k] = (uint16_t)((f[2*k] << 8) | f[2*k+1]);
                bb.faces[j].flags = f[8];
                bb.faces[j].raw_byte_9 = f[9];
                bb.faces[j].fill_selector = (uint16_t)((f[10] << 8) | f[11]);
                bb.faces[j].triangle = 0;
            }
            if (memcmp(ba.faces, bb.faces, ga.face_count * sizeof(*ba.faces))) return 28;
            ground_state.material_base = 0;
            if (!nexus_v1_scene_ground_bank_candidates(&ga, &ba, &bank_state,
                    bank_candidates, CAP, &na) ||
                !nexus_v1_scene_ground_bank_candidates(&gb, &bb, &ground_state,
                    reference_candidates, CAP, &nb) || na != nb) return 26;
            for (j = 0; j < na; ++j) {
                const Nexus_V1_SceneFaceCandidate *x = &bank_candidates[j], *y = &reference_candidates[j];
                textured += x->path == NEXUS_V1_FACE_TEXTURED;
                skipped += x->path == NEXUS_V1_FACE_SKIPPED || x->path == NEXUS_V1_FACE_CULLED;
                if (x->path != y->path ||
                    x->material.material_control != y->material.material_control ||
                    x->material.write_back != y->material.write_back ||
                    x->material.replacement_flags != y->material.replacement_flags ||
                    x->material.replacement_material != y->material.replacement_material ||
                    (x->path == NEXUS_V1_FACE_TEXTURED &&
                     (x->texture.descriptor_index != y->texture.descriptor_index ||
                      memcmp(x->texture.corners, y->texture.corners, sizeof(x->texture.corners)) ||
                      x->texture.words.control != y->texture.words.control ||
                      x->texture.words.pmod != y->texture.words.pmod ||
                      x->texture.words.colour != y->texture.words.colour ||
                      x->texture.words.source != y->texture.words.source ||
                      x->texture.words.size != y->texture.words.size))) return 27;
            }
            if (!textured || !skipped) return 29;
            {
                Nexus_V1_SceneBankCandidateState unlit = ground_state;
                unlit.bank.context_mode &= ~0x300u;
                if (!nexus_v1_scene_ground_bank_candidates(&ga, &ba, &unlit,
                        reference_candidates, CAP, &nb) || nb != na) return 223;
                for (j = 0; j < na; ++j) {
                    const Nexus_V1_SceneFaceCandidate *x = &bank_candidates[j];
                    const Nexus_V1_SceneFaceCandidate *y = &reference_candidates[j];
                    if (x->path != y->path) return 224;
                    if (y->path == NEXUS_V1_FACE_TEXTURED) {
                        size_t off = (size_t)(y->texture.descriptor_index - unlit.bank.first) * 10u;
                        uint16_t descriptor_pmod = (uint16_t)((unlit.bank.descriptors[off+4] << 8) |
                            unlit.bank.descriptors[off+5]);
                        uint16_t expected = (uint16_t)((y->material.state_pmod & ~0x38u) |
                            descriptor_pmod | unlit.bank.context_pmod);
                        if (y->texture.words.pmod != expected) return 225;
                    }
                }
            }
            queue.capacity = 1;
            if (nexus_v1_scene_draw_queue_append(&queue, 0, ga.vertex_count, ga.face_count,
                    &ba, bank_candidates, 0, 0, (int32_t)longword(ram + 0x96880), 10) || queue.count) return 37;
            queue.capacity = 8192;
            if (!nexus_v1_scene_draw_queue_append(&queue, 0, ga.vertex_count, ga.face_count,
                    &ba, bank_candidates, 0, 0, (int32_t)longword(ram + 0x96880), 10) || !queue.count) return 38;
            {
                size_t rasterized = 0;
                Nexus_V1_SceneVdp1Bank bank = {descriptors, bases.descriptor_count,
                    bases.material_base, palette, vram, sizeof(vram)};
                Nexus_V1_SceneVdp1RasterWorkspace ws = {decoded, sizeof(decoded), packed, sizeof(packed)};
                Nexus_V1_SceneVdp1RasterState rs = {0};
                Nexus_V1_SceneVdp1PacketState ps = {0};
                rs.state_verified = rs.source_palette_active = rs.single_density = 1;
                rs.local_x = 160; rs.local_y = 112;
                rs.sys_clip_h = rs.user_clip_x1 = 319;
                rs.sys_clip_v = rs.user_clip_y1 = 223;
                rs.user_clip_verified = rs.even_odd_verified = rs.vram_verified = 1;
                rs.vram_le = vram_le; rs.vram_size = sizeof(vram_le);
                memset(&raster_a, 0, sizeof(raster_a));
                memset(raster_a.command_owner, 0xff, sizeof(raster_a.command_owner));
                for (j = 0; j < na && !rasterized; ++j) {
                    Nexus_V1_DgnStructure3Face source_face;
                    Nexus_V1_SceneVdp1RasterReceipt rr;
                    Nexus_V1_SceneNodeProjectionBuffers one = ba;
                    Nexus_V1_SceneDrawQueue q;
                    Nexus_V1_SceneQueuedFace entries[2];
                    int16_t heads[512], tails[512], links[2];
                    Nexus_V1_SceneVdp1BatchReceipt receipt = {0}, unchanged;
                    if (!nexus_v1_scene_ground_texture_face(&ba.faces[j],
                            &bank_candidates[j], selector, &source_face)) continue;
                    one.faces += j; one.flags += j;
                    if (!nexus_v1_scene_draw_queue_init(&q, heads, tails, 512, links, entries, 2) ||
                        !nexus_v1_scene_draw_queue_append(&q, 0, ga.vertex_count, 1, &one,
                            &bank_candidates[j], 0, 0, (int32_t)longword(ram + 0x96880), 10) || !q.count) continue;
                    if (!nexus_v1_scene_draw_queue_append(&q, 0, ga.vertex_count, 1, &one,
                            &bank_candidates[j], 0, 0, (int32_t)longword(ram + 0x96880), 10) || q.count != 2)
                        return 43;
                    memset(&raster_a, 0, sizeof(raster_a));
                    memset(raster_a.command_owner, 0xff, sizeof(raster_a.command_owner));
                    raster_b = raster_a;
                    rs.command_index = 0;
                    if (!nexus_v1_scene_vdp1_rasterize_bank_words(&raster_b, dgn, dgn_size, 1,
                            &source_face, &bank_candidates[j].texture, &bank, &ps, &rs, &ws, &rr))
                        return 44;
                    rs.command_index = 1;
                    if (!nexus_v1_scene_vdp1_rasterize_bank_words(&raster_b, dgn, dgn_size, 1,
                            &source_face, &bank_candidates[j].texture, &bank, &ps, &rs, &ws, &rr))
                        return 45;
                    rs.command_index = 0;
                    if (!nexus_v1_scene_vdp1_rasterize_queue(&raster_a, &batch_scratch,
                            dgn, dgn_size, 1, &bank, &q, 0, selector, 1, &ps, &rs, &ws, &receipt) ||
                        receipt.commands != 2 || memcmp(&raster_a, &raster_b, sizeof(raster_a)))
                        return 46;
                    unchanged = receipt;
                    links[0] = -2;
                    if (nexus_v1_scene_vdp1_rasterize_queue(&raster_a, &batch_scratch,
                            dgn, dgn_size, 1, &bank, &q, 0, selector, 1, &ps, &rs, &ws, &receipt) ||
                        memcmp(&raster_a, &raster_b, sizeof(raster_a)) ||
                        memcmp(&receipt, &unchanged, sizeof(receipt))) return 47;
                    ++rasterized;
                }
                if (!rasterized) return 35;
            }
            na = 123;
            if (nexus_v1_scene_ground_bank_candidates(&ga, &ba, &bank_state,
                    bank_candidates, ga.face_count - 1, &na) || na != 123) return 30;
        }
        {
            size_t start = (size_t)(((unsigned)dgn[12] << 8) | dgn[13]) * 2048u;
            size_t grid = start + longword(dgn + start + 0x14);
            size_t cell = grid + 8u * (window.z * 64u + window.x);
            uint8_t old = dgn[cell + 1];
            /* Captured second built-in header shares the ground vertices
             * and contains zero faces for this title window. */
            if (ram[0x6a53c + 4] != 1 || ram[0x6a53c + 5] != 0xe4 ||
                ram[0x6a53c + 6] || ram[0x6a53c + 7] ||
                longword(ram + 0x6a53c + 8) != longword(ram + 0x6a514 + 8) ||
                !nexus_v1_title_scene_empty_ceiling(&transformed[count - 1], dgn,
                    (size_t)dgn_size, &window) ||
                nexus_v1_title_scene_empty_ceiling(&transformed[0], dgn,
                    (size_t)dgn_size, &window)) return 31;
            {
                uint8_t old_texture = dgn[start + 9];
                dgn[start + 9] = 1;
                dgn[cell + 1] = (uint8_t)((old & ~6u) | 2u);
                if (nexus_v1_title_scene_empty_ceiling(&transformed[count - 1], dgn,
                        (size_t)dgn_size, &window)) return 32;
                dgn[cell + 1] = old;
                dgn[start + 9] = old_texture;
            }
        }
        ga.vertex_count = 123;
        if (nexus_v1_title_scene_project_ground(&transformed[count - 1], dgn,
                (size_t)dgn_size, &window, selector, grid_flags.flags, direction,
                -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &ba, &ga) ||
            ga.vertex_count != 123) return 25;
    }
    if (nexus_v1_title_scene_project_node(&nodes[0], parent, dm, (size_t)dm_size,
            &level, dgn, dgn_size, direction, -0x140000, -0x1999,
            -0x3e800, -0x3e800, 256, 256, &ba, &ra)) return 4;
    for (i = 1; i + 1 < count; ++i) {
        Nexus_V1_SceneTransform reference = {0};
        size_t nv, nf;
        reference.address = 0x06067634u + (uint32_t)i * 52u;
        if (reference.address - 0x06000000u > (uint32_t)ram_size - 36u) return 5;
        reference.mesh_address = longword(ram + reference.address - 0x06000000u + 24);
        if (!nexus_v1_scene_placement_transform(&nodes[i].placement, dm, (size_t)dm_size,
                                                  parent, reference.matrix)) return 6;
        memset(a.camera, 0, sizeof(a.camera)); memset(a.screen, 0, sizeof(a.screen));
        memset(b.camera, 0, sizeof(b.camera)); memset(b.screen, 0, sizeof(b.screen));
        if (!nexus_v1_title_scene_project_node(&nodes[i], parent, dm, (size_t)dm_size,
                &level, dgn, dgn_size, direction, -0x140000, -0x1999,
                -0x3e800, -0x3e800, 256, 256, &ba, &ra) ||
            !nexus_v1_scene_project_bound_node(&reference, ram, (size_t)ram_size,
                0x06000000, 0x060d0564, &level, dgn, dgn_size, direction,
                -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &bb, &rb) ||
            ra.entry_index != rb.entry_index || ra.vertex_count != rb.vertex_count ||
            ra.face_count != rb.face_count) return 7;
        nv = (size_t)ra.vertex_count; nf = (size_t)ra.face_count;
        if (nv > CAP || nf > CAP ||
            memcmp(a.camera, b.camera, nv * sizeof(*a.camera)) ||
            memcmp(a.screen, b.screen, nv * sizeof(*a.screen)) ||
            memcmp(a.masks, b.masks, nv * sizeof(*a.masks)) ||
            memcmp(a.flags, b.flags, nf * sizeof(*a.flags))) return 8;
        if (!nexus_v1_fixed_compose(view, captured[i + 1].matrix, reference_view)) return 11;
        memset(a.camera, 0, sizeof(a.camera)); memset(a.screen, 0, sizeof(a.screen));
        memset(b.camera, 0, sizeof(b.camera)); memset(b.screen, 0, sizeof(b.screen));
        if (!nexus_v1_title_scene_project_transformed(&transformed[i], &level, dgn, dgn_size,
                direction, -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &ba, &ra) ||
            !nexus_v1_scene_project_entry((int)nodes[i].mesh_index, reference_view, &level,
                dgn, dgn_size, direction, -0x140000, -0x1999, -0x3e800, -0x3e800,
                256, 256, &bb, &rb) || ra.vertex_count != rb.vertex_count ||
            ra.face_count != rb.face_count ||
            memcmp(a.camera, b.camera, nv * sizeof(*a.camera)) ||
            memcmp(a.screen, b.screen, nv * sizeof(*a.screen)) ||
            memcmp(a.masks, b.masks, nv * sizeof(*a.masks)) ||
            memcmp(a.flags, b.flags, nf * sizeof(*a.flags))) return 12;
        {
            size_t na = 0, nb = 0, j;
            Nexus_V1_SceneVdp1Draw draws[2];
            size_t draw_count = 0;
            if (!nexus_v1_scene_bank_candidates(&ra, &ba, &bank_state, bank_candidates, CAP, &na) ||
                !nexus_v1_scene_projected_candidates(&ra, &ba, &reference_state,
                    reference_candidates, CAP, &nb) || na != nb) return 14;
            if (!nexus_v1_scene_draw_queue_append(&queue, (uint32_t)i, (size_t)ra.vertex_count,
                    (size_t)ra.face_count, &ba, bank_candidates, 0, 0, (int32_t)longword(ram + 0x96880), 10))
                return 39;
            for (j = 0; j < na; ++j) {
                const Nexus_V1_SceneFaceCandidate *x = &bank_candidates[j], *y = &reference_candidates[j];
                if (x->path != y->path || x->material.material_control != y->material.material_control ||
                    x->material.write_back != y->material.write_back ||
                    x->material.replacement_flags != y->material.replacement_flags ||
                    x->material.replacement_material != y->material.replacement_material) return 15;
                if (x->path == NEXUS_V1_FACE_TEXTURED &&
                    (x->texture.descriptor_index != y->texture.descriptor_index ||
                     memcmp(x->texture.corners, y->texture.corners, sizeof(x->texture.corners)) ||
                     x->texture.words.control != y->texture.words.control ||
                     x->texture.words.pmod != y->texture.words.pmod ||
                     x->texture.words.colour != y->texture.words.colour ||
                     x->texture.words.source != y->texture.words.source ||
                     x->texture.words.size != y->texture.words.size)) return 16;
                if (x->path == NEXUS_V1_FACE_TEXTURED) {
                    uint32_t bucket;
                    /* Exercise the source projection and SH-2 bucket insertion
                     * with explicit test sort state. This is not a live frame. */
                    if (nexus_v1_scene_face_depth_bucket(&ba.faces[j], ba.camera,
                            (size_t)ra.vertex_count, ba.flags[j], 0, 0,
                            -0x140000, 10, 512, &bucket)) {
                        if (queued >= 8192 || !nexus_v1_scene_bucket_append(bucket_heads,
                                bucket_tails, 512, links, 8192, bucket, (uint32_t)queued))
                            return 23;
                        ++queued;
                    }
                }
                if (raster_verified < 8 && x->path == NEXUS_V1_FACE_TEXTURED &&
                    !(ba.faces[j].fill_selector & 0xff00u)) {
                    Nexus_V1_SceneVdp1RasterState rs = {0};
                    Nexus_V1_SceneVdp1RasterWorkspace ws = {decoded, sizeof(decoded), packed, sizeof(packed)};
                    Nexus_V1_SceneVdp1PacketState ps = {0};
                    Nexus_V1_SceneVdp1RasterReceipt rr;
                    Nexus_V1_SceneVdp1Bank bank = {descriptors, bases.descriptor_count, bases.material_base, palette, vram, sizeof(vram)};
                    rs.state_verified = rs.source_palette_active = rs.single_density = 1;
                    rs.local_x = 160; rs.local_y = 112;
                    rs.sys_clip_h = 319; rs.sys_clip_v = 223;
                    rs.command_index = 7;
                    rs.user_clip_verified = rs.even_odd_verified = rs.vram_verified = 1;
                    rs.user_clip_x1 = 319; rs.user_clip_y1 = 223;
                    rs.vram_le = vram_le; rs.vram_size = sizeof(vram_le);
                    memset(&raster_a, 0, sizeof(raster_a));
                    memset(raster_a.command_owner, 0xff, sizeof(raster_a.command_owner));
                    raster_b = raster_a;
                    if (nexus_v1_scene_vdp1_rasterize_words(&raster_a, dgn, dgn_size, 1,
                            &ba.faces[j], &x->texture, &ps, &rs, &ws, &rr) && rr.pixels_written > 0) {
                        if (!nexus_v1_scene_vdp1_rasterize_bank_words(&raster_b, dgn, dgn_size, 1,
                                &ba.faces[j], &x->texture, &bank, &ps, &rs, &ws, &rr) ||
                            memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 20;
                        {
                            uint8_t packet[32];
                            if (!nexus_v1_scene_vdp1_packet(&x->texture, &ps, packet, sizeof(packet)) ||
                                !nexus_v1_scene_vdp1_rasterize_bank_packet_words(&raster_b, dgn,
                                    dgn_size, 1, &ba.faces[j], packet, sizeof(packet), &bank,
                                    &rs, &ws, &rr) || memcmp(&raster_a, &raster_b, sizeof(raster_a)))
                                return 226;
                            packet[8] ^= 1u;
                            if (nexus_v1_scene_vdp1_rasterize_bank_packet_words(&raster_b, dgn,
                                    dgn_size, 1, &ba.faces[j], packet, sizeof(packet), &bank,
                                    &rs, &ws, &rr) || memcmp(&raster_a, &raster_b, sizeof(raster_a)))
                                return 227;
                        }
                        {
                            size_t image = (size_t)x->texture.words.source * 8u;
                            vram[image] ^= 1u;
                            if (nexus_v1_scene_vdp1_rasterize_bank_words(&raster_b, dgn, dgn_size, 1,
                                    &ba.faces[j], &x->texture, &bank, &ps, &rs, &ws, &rr) ||
                                memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 21;
                            vram[image] ^= 1u;
                            if (((x->texture.words.pmod >> 3) & 7u) == 1u) {
                                size_t clut = (size_t)x->texture.words.colour * 8u;
                                vram[clut] ^= 1u;
                                if (nexus_v1_scene_vdp1_rasterize_bank_words(&raster_b, dgn, dgn_size, 1,
                                        &ba.faces[j], &x->texture, &bank, &ps, &rs, &ws, &rr) ||
                                    memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 22;
                                vram[clut] ^= 1u;
                            }
                        }
                        ++raster_verified;
                        if (!batch_verified && draw_count < 2) {
                            draws[draw_count].face = &ba.faces[j];
                            draws[draw_count].command = &x->texture;
                            draws[draw_count].packet = ps;
                            draws[draw_count].state = rs;
                            draws[draw_count].state.command_index = (uint16_t)(7 + draw_count);
                            ++draw_count;
                        }
                        if (((x->texture.words.pmod >> 3) & 7u) == 1u) ++indexed_verified;
                        else ++direct_verified;
                    }
                }
            }
            if (!batch_verified && draw_count == 2) {
                Nexus_V1_SceneVdp1RasterWorkspace ws = {decoded, sizeof(decoded), packed, sizeof(packed)};
                Nexus_V1_SceneVdp1Bank bank = {descriptors, bases.descriptor_count, bases.material_base,
                                               palette, vram, sizeof(vram)};
                Nexus_V1_SceneVdp1BatchReceipt br = {0}, unchanged;
                Nexus_V1_SceneVdp1RasterReceipt rr;
                size_t k;
                memset(&raster_a, 0, sizeof(raster_a));
                memset(raster_a.command_owner, 0xff, sizeof(raster_a.command_owner));
                raster_b = raster_a;
                for (k = 0; k < 2; ++k)
                    if (!nexus_v1_scene_vdp1_rasterize_bank_words(&raster_a, dgn, dgn_size, 1,
                            draws[k].face, draws[k].command, &bank, &draws[k].packet,
                            &draws[k].state, &ws, &rr)) return 24;
                if (!nexus_v1_scene_vdp1_rasterize_bank_batch(&raster_b, &batch_scratch,
                        dgn, dgn_size, 1, &bank, draws, 2, &ws, &br) ||
                    br.commands != 2 || memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 25;
                unchanged = br;
                {
                    static Nexus_V1_Vdp2SceneFrame frame;
                    Nexus_V1_Vdp2SceneInput input = {0};
                    Nexus_V1_SceneFrameReceipt fr = {0}, before = fr;
                    input.display = &raster_a;
                    input.display_state_verified = 1;
                    memset(&frame, 0x55, sizeof(frame));
                    /* A valid source batch cannot publish without VDP2 state. */
                    if (nexus_v1_vdp2_scene_render_gameplay(&frame, &input, dgn,
                            dgn_size, 1, &bank, draws, 2, &ws, &fr) ||
                        frame.rgba[0] != UINT32_C(0x55555555) ||
                        memcmp(&fr, &before, sizeof(fr))) return 27;
                }
                draws[1].face = NULL;
                if (nexus_v1_scene_vdp1_rasterize_bank_batch(&raster_b, &batch_scratch,
                        dgn, dgn_size, 1, &bank, draws, 2, &ws, &br) ||
                    memcmp(&raster_a, &raster_b, sizeof(raster_a)) ||
                    memcmp(&unchanged, &br, sizeof(br))) return 26;
                batch_verified = 1;
            }
            candidate_total += na;
        }
        ++projected;
    }
    {
        size_t seen = 0, bucket;
        for (bucket = 0; bucket < queue.bucket_count; ++bucket) {
            int index = queue.heads[bucket], last = -1;
            unsigned pass = 0;
            uint32_t node = 0, face = 0;
            while (index != -1) {
                const Nexus_V1_SceneQueuedFace *entry;
                if (index < 0 || (size_t)index >= queue.count || ++seen > queue.count) return 40;
                entry = &queue.faces[index];
                if (entry->node_index >= count || entry->submission_pass < pass ||
                    (last >= 0 && entry->submission_pass == pass &&
                     (entry->node_index < node ||
                      (entry->node_index == node && entry->face_index <= face)))) return 40;
                pass = entry->submission_pass;
                node = entry->node_index;
                face = entry->face_index;
                last = index;
                index = queue.links[index];
            }
            if (last != queue.tails[bucket]) return 41;
        }
        if (seen != queue.count || !seen) return 42;
        printf("Source scene queue: %zu textured faces in %zu depth buckets\n",
               seen, queue.bucket_count);
        if (!dump_queue(getenv("FIRESTAFF_NEXUS_SCENE_QUEUE_CSV"), &queue, NULL)) return 56;
        {
            Nexus_V1_SceneVdp1Bank bank = {descriptors, bases.descriptor_count,
                bases.material_base, palette, vram, sizeof(vram)};
            Nexus_V1_SceneVdp1RasterWorkspace ws = {decoded, sizeof(decoded), packed, sizeof(packed)};
            Nexus_V1_SceneVdp1RasterState rs = {0};
            Nexus_V1_SceneVdp1PacketState ps = {0};
            Nexus_V1_SceneVdp1BatchReceipt receipt = {0};
            rs.state_verified = rs.source_palette_active = rs.single_density = 1;
            rs.local_x = 160; rs.local_y = 112;
            rs.sys_clip_h = rs.user_clip_x1 = 319;
            rs.sys_clip_v = rs.user_clip_y1 = 223;
            rs.user_clip_verified = rs.even_odd_verified = rs.vram_verified = 1;
            rs.vram_le = vram_le; rs.vram_size = sizeof(vram_le);
            {
                size_t positions[3] = {0, queue.count / 2, queue.count};
                size_t k, pixel;
                for (k = 0; k < 3; ++k) {
                    InsertProbe probe = {(uint16_t)(rs.command_index + positions[k]), 0, 0, 0};
                    memset(&raster_a, 0, sizeof(raster_a));
                    memset(raster_a.command_owner, 0xff, sizeof(raster_a.command_owner));
                    if (!nexus_v1_scene_vdp1_rasterize_queue_insert(&raster_a, &batch_scratch,
                            dgn, dgn_size, 1, &bank, &queue, 0, (uint16_t)bases.material_base,
                            0, &ps, NULL, &rs, &ws, positions[k], insert_probe, &probe, &receipt) ||
                        probe.calls != 1 || !probe.prefix_valid || receipt.commands != queue.count)
                        return 136;
                    for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel)
                        if (raster_a.command_owner[pixel] < probe.ordinal) return 137;
                    raster_b = raster_a;
                    probe.calls = 0; probe.fail = 1;
                    if (nexus_v1_scene_vdp1_rasterize_queue_insert(&raster_a, &batch_scratch,
                            dgn, dgn_size, 1, &bank, &queue, 0, (uint16_t)bases.material_base,
                            0, &ps, NULL, &rs, &ws, positions[k], insert_probe, &probe, &receipt) ||
                        probe.calls != 1 || memcmp(&raster_a, &raster_b, sizeof(raster_a)))
                        return 138;
                }
                {
                    Nexus_V1_SceneVdp1RasterState invalid = rs;
                    invalid.command_index = UINT16_MAX;
                    raster_b = raster_a;
                    if (nexus_v1_scene_vdp1_rasterize_queue(&raster_a, &batch_scratch,
                            dgn, dgn_size, 1, &bank, &queue, 0, (uint16_t)bases.material_base,
                            0, &ps, &invalid, &ws, &receipt) ||
                        memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 184;
                    invalid.command_index = (uint16_t)(UINT16_MAX - queue.count);
                    if (!nexus_v1_scene_vdp1_rasterize_queue(&raster_a, &batch_scratch,
                            dgn, dgn_size, 1, &bank, &queue, 0, (uint16_t)bases.material_base,
                            0, &ps, &invalid, &ws, &receipt) ||
                        receipt.commands != queue.count) return 185;
                }
            }
            memset(&raster_a, 0, sizeof(raster_a));
            memset(raster_a.command_owner, 0xff, sizeof(raster_a.command_owner));
            if (!nexus_v1_scene_vdp1_rasterize_queue(&raster_a, &batch_scratch,
                    dgn, dgn_size, 1, &bank, &queue, 0, (uint16_t)bases.material_base,
                    0, &ps, &rs, &ws, &receipt)) return 48;
            if (receipt.commands != queue.count || !receipt.pixels_written) return 49;
            printf("Queued source raster: %zu commands, %zu pixels\n",
                   receipt.commands, receipt.pixels_written);
            {
                static Nexus_V1_Vdp2SceneFrame frame;
                Nexus_V1_Vdp2SceneInput input = {0};
                Nexus_V1_Vdp2SceneReceipt composed;
                uint8_t *video, *colour, *registers;
                int vs, cs, rs_size;
                video = load(argv[5], &vs); colour = load(argv[6], &cs);
                registers = load(argv[7], &rs_size);
                if (!video || !colour || !registers) return 50;
                input.display = &raster_a; input.vram = video; input.vram_size = (size_t)vs;
                input.cram = colour; input.cram_size = (size_t)cs;
                input.registers = registers; input.registers_size = (size_t)rs_size;
                input.display_state_verified = 1;
                if (!nexus_v1_vdp2_scene_compose_title(&frame, &input, &composed)) {
                    free(registers); free(colour); free(video); return 51;
                }
                printf("VDP2 title composition: %u direct, %u palette, %u NBG0 pixels\n",
                       composed.direct_pixels, composed.palette_pixels, composed.nbg0_pixels);
                if (!composed.valid || !composed.nbg0_pixels ||
                    composed.direct_pixels + composed.palette_pixels != NEXUS_FB_W * NEXUS_FB_H)
                    return 52;
                {
                    static Nexus_V1_SceneVdp1WordSurface reference;
                    static Nexus_V1_Vdp2SceneFrame reference_frame;
                    Nexus_V1_Vdp2SceneInput ref_input = input;
                    uint8_t *fbs;
                    size_t pixel, matches = 0;
                    int fb_size;
                    fbs = load(argv[8], &fb_size);
                    if (!fbs || fb_size != 0x80000) return 54;
                    for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                        size_t off = 0x40000u + ((pixel / NEXUS_FB_W) * 512u +
                                                pixel % NEXUS_FB_W) * 2u;
                        reference.words[pixel] = (uint16_t)((fbs[off] << 8) | fbs[off+1]);
                    }
                    free(fbs);
                    ref_input.display = &reference;
                    if (!nexus_v1_vdp2_scene_compose_title(&reference_frame, &ref_input,
                            &composed)) return 55;
                    for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel)
                        matches += frame.rgba[pixel] == reference_frame.rgba[pixel];
                    printf("Captured display comparison: %zu / %u equal pixels\n",
                           matches, (unsigned)(NEXUS_FB_W * NEXUS_FB_H));
                    {
                        static Nexus_V1_Vdp2SceneFrame pipeline_frame;
                        static Nexus_V1_SceneVdp1WordSurface blank;
                        Nexus_V1_TitleSceneRenderInput scene = {0};
                        Nexus_V1_TitleSceneRenderWorkspace work = {0};
                        Nexus_V1_TitleSceneRenderReceipt rendered = {0}, before;
                        Nexus_V1_SceneWindow window;
                        Nexus_V1_Vdp2SceneInput base = input;
                        memset(&blank, 0, sizeof(blank));
                        memset(blank.command_owner, 0xff, sizeof(blank.command_owner));
                        base.display = &blank;
                        if (!nexus_v1_scene_window(32, 31, 5, 64, 64, &window) ||
                            !nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails,
                                512, queue_links, queued_faces, 8192)) return 58;
                        scene.nodes = transformed; scene.node_count = count; scene.window = &window;
                        scene.level = &level; scene.dgn = dgn; scene.dgn_size = dgn_size;
                        scene.source_hash_verified = 1;
                        scene.ground_selector_base = (uint16_t)((ram[0x49b0a] << 8) | ram[0x49b0b]);
                        scene.grid_flags = grid_flags.flags; scene.direction = direction;
                        scene.depth_min = -0x140000; scene.depth_max = -0x1999;
                        scene.scale_x = scene.scale_y = -0x3e800;
                        scene.dividend_x = scene.dividend_y = 256;
                        scene.candidates = &bank_state; scene.near_depth = (int32_t)longword(ram + 0x96880);
                        scene.depth_shift = 10; scene.bank = &bank; scene.packet = &ps;
                        scene.raster = &rs; scene.display = &base; scene.descending_buckets = 0;
                        work.projection = &ba; work.candidates = bank_candidates;
                        work.candidate_capacity = CAP; work.clear_projection_per_node = 1; work.queue = &queue;
                        work.surface = &raster_b; work.scratch = &batch_scratch; work.raster = &ws;
                        if (!nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered)) {
                            fprintf(stderr, "pipeline failed at queue count %zu of %zu\n", queue.count, receipt.commands);
                            return 59;
                        }
                        if (rendered.nodes != count || rendered.queued != receipt.commands ||
                            memcmp(&pipeline_frame, &frame, sizeof(frame))) {
                            fprintf(stderr, "pipeline nodes=%zu/%zu queue=%zu/%zu frame_equal=%d\n",
                                    rendered.nodes, count, rendered.queued, receipt.commands,
                                    !memcmp(&pipeline_frame, &frame, sizeof(frame)));
                            return 59;
                        }
                        {
                            static Nexus_V1_Vdp2SceneFrame live_reference;
                            scene.work_ram_high = ram;
                            scene.work_ram_size = (size_t)ram_size;
                            scene.work_ram_scene_verified = 1;
                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails,
                                    512, queue_links, queued_faces, 8192) ||
                                !nexus_v1_title_scene_render(&live_reference, &scene, &work, &rendered)) return 231;
                            scene.live_scene_root = 0x06049b10u;
                            scene.live_scene_directory = 0x060d0564u;
                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails,
                                    512, queue_links, queued_faces, 8192) ||
                                !nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered) ||
                                memcmp(&pipeline_frame, &live_reference, sizeof(live_reference))) return 232;
                            scene.live_scene_directory += 4;
                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails,
                                    512, queue_links, queued_faces, 8192) ||
                                nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered) || queue.count)
                                return 233;
                            scene.live_scene_root = scene.live_scene_directory = 0;
                            {
                                static Nexus_V1_TitleSceneTransform live_nodes[128];
                                Nexus_V1_SceneCamera live_camera;
                                Nexus_V1_SceneWindow live_window;
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails,
                                        512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_live_title_scene_render(&pipeline_frame, &scene, &work,
                                        &camera, camera.origin_translation, camera.angles, 0, 0,
                                        dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                        &live_camera, &live_window, &rendered) ||
                                    !rendered.live_nodes_bound ||
                                    memcmp(&pipeline_frame, &live_reference, sizeof(live_reference))) return 234;
                            }
                            scene.work_ram_high = NULL;
                            scene.work_ram_size = 0;
                            scene.work_ram_scene_verified = 0;
                            puts("Live scene placement binding matches the source title projection");
                        }
                        {
                            const char *prefix_path = getenv("FIRESTAFF_NEXUS_TITLE_RASTER_PREFIX");
                            if (prefix_path && *prefix_path) {
                                static uint16_t words[NEXUS_FB_W * NEXUS_FB_H];
                                Nexus_V1_Vdp1CommandClipState clip = {0};
                                Nexus_V1_SceneVdp1RasterState decoded_raster;
                                const Nexus_V1_SceneVdp1RasterState *original = scene.raster;
                                uint32_t offsets[168];
                                int size;
                                uint8_t *prefix = load(prefix_path, &size);
                                if (!prefix || size != 6624) return 227;
                                for (size_t j = 0; j < 168; ++j) {
                                    const uint8_t *p = prefix + 5376 + j * 4;
                                    offsets[j] = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                                        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
                                }
                                clip.system_verified = 1;
                                clip.system_x = (uint16_t)(prefix[6068] | (prefix[6069] << 8));
                                clip.system_y = (uint16_t)(prefix[6070] | (prefix[6071] << 8));
                                if (!nexus_v1_vdp1_raster_state_from_commands(prefix, offsets, 168,
                                        1, &clip, prefix + 6080, 32, prefix + 6112, 512,
                                        8, 160, &decoded_raster)) return 228;
                                memcpy(words, work.surface->words, sizeof(words));
                                decoded_raster.source_palette_active = decoded_raster.vram_verified = 1;
                                decoded_raster.vram_le = vram_le;
                                decoded_raster.vram_size = sizeof(vram_le);
                                scene.raster = &decoded_raster;
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered) ||
                                    memcmp(words, work.surface->words, sizeof(words)) ||
                                    memcmp(&pipeline_frame, &frame, sizeof(frame))) return 229;
                                scene.raster = original;
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered))
                                    return 230;
                                free(prefix);
                                puts("Command-derived raster geometry matches the source scene");
                            }
                        }
                        {
                            const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
                            if (path && *path) {
                                static Nexus_V1_SceneVdp1WordSurface expected_surface;
                                static Nexus_V1_Vdp2SceneFrame expected_frame, saved_frame;
                                Nexus_V1_TitleMenuLayoutSprite layout[5];
                                Nexus_V1_SceneVdp1RasterState menu_raster = {0};
                                Nexus_V1_TitleSceneMenuInput menu = {0};
                                Nexus_V1_TitleSceneMenuReceipt menu_result, saved_result;
                                Nexus_V1_SceneVdp1BatchReceipt expected_batch;
                                Nexus_V1_Vdp2SceneReceipt expected_composition;
                                Nexus_V1_Vdp2SceneInput expected_display = base;
                                uint8_t menu_descriptors[50], *title;
                                int title_size;
                                size_t j;
                                title = load(path, &title_size);
                                if (!title || !nexus_v1_title_menu_layout(dm, (size_t)dm_size,
                                        0, 8, layout, 5)) return 97;
                                for (j = 0; j < 5; ++j) {
                                    size_t off = 0x1560U + j * 32U + 6U;
                                    uint16_t colour = (uint16_t)(((unsigned)vram[off] << 8) | vram[off+1]);
                                    if (!nexus_v1_title_menu_describe_sprite(layout[j].sprite_id,
                                            (uint16_t)(0x1000U + j * 0x200U), colour,
                                            menu_descriptors + j * 10U, 10)) return 98;
                                }
                                menu_raster.state_verified = menu_raster.single_density = 1;
                                menu_raster.sys_clip_h = NEXUS_FB_W - 1;
                                menu_raster.sys_clip_v = NEXUS_FB_H - 1;
                                menu_raster.command_index = 50000;
                                menu.layout = layout; menu.count = 5;
                                menu.descriptors = menu_descriptors; menu.descriptor_size = 50;
                                menu.descriptors_verified = 1; menu.title_bin = title;
                                menu.title_size = (size_t)title_size; menu.raster = &menu_raster;
                                expected_surface = *work.surface;
                                expected_display.display = &expected_surface;
                                if (!nexus_v1_title_menu_vdp1_draw_words(&expected_surface, layout, 5,
                                        menu_descriptors, 50, 1, title, (size_t)title_size,
                                        base.cram, base.cram_size, &menu_raster, &expected_batch) ||
                                    !nexus_v1_vdp2_scene_compose_title(&expected_frame, &expected_display,
                                        &expected_composition)) return 99;
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                        &work, &menu, &menu_result) ||
                                    memcmp(&pipeline_frame, &expected_frame, sizeof(expected_frame)) ||
                                    memcmp(work.surface, &expected_surface, sizeof(expected_surface)) ||
                                    memcmp(&menu_result.menu, &expected_batch, sizeof(expected_batch))) return 100;
                                saved_frame = pipeline_frame; saved_result = menu_result;
                                menu_descriptors[48] ^= 1U;
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                        &work, &menu, &menu_result) ||
                                    memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                    memcmp(&menu_result, &saved_result, sizeof(saved_result))) return 101;
                                menu_descriptors[48] ^= 1U;
                                {
                                    static Nexus_V1_TitleSceneTransform live_nodes[128];
                                    Nexus_V1_SceneCamera live_camera, saved_camera;
                                    Nexus_V1_SceneWindow live_window, saved_window;
                                    Nexus_V1_TitleSceneRenderReceipt live_scene;
                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                        !nexus_v1_live_title_scene_render(&pipeline_frame, &scene,
                                            &work, &camera, camera.origin_translation, camera.angles,
                                            0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                            &live_camera, &live_window, &live_scene)) return 102;
                                    expected_surface = *work.surface;
                                    if (!nexus_v1_title_menu_vdp1_draw_words(&expected_surface, layout, 5,
                                            menu_descriptors, 50, 1, title, (size_t)title_size,
                                            base.cram, base.cram_size, &menu_raster, &expected_batch) ||
                                        !nexus_v1_vdp2_scene_compose_title(&expected_frame, &expected_display,
                                            &expected_composition)) return 103;
                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                        !nexus_v1_live_title_scene_render_menu(&pipeline_frame, &scene,
                                            &work, &camera, camera.origin_translation, camera.angles,
                                            0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                            &live_camera, &live_window, &menu, &menu_result) ||
                                        memcmp(&pipeline_frame, &expected_frame, sizeof(expected_frame)) ||
                                        memcmp(work.surface, &expected_surface, sizeof(expected_surface)) ||
                                        memcmp(&menu_result.menu, &expected_batch, sizeof(expected_batch))) return 104;
                                    saved_camera = live_camera; saved_window = live_window;
                                    saved_frame = pipeline_frame; saved_result = menu_result;
                                    menu_descriptors[48] ^= 1U;
                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                        nexus_v1_live_title_scene_render_menu(&pipeline_frame, &scene,
                                            &work, &camera, camera.origin_translation, camera.angles,
                                            0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                            &live_camera, &live_window, &menu, &menu_result) ||
                                        memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                        memcmp(&menu_result, &saved_result, sizeof(saved_result)) ||
                                        memcmp(&live_camera, &saved_camera, sizeof(saved_camera)) ||
                                        memcmp(&live_window, &saved_window, sizeof(saved_window))) return 105;
                                    menu_descriptors[48] ^= 1U;
                                }
                                free(title);
                                pipeline_frame = frame;
                                puts("PASS: source menu scene composition and atomic rejection");
                            }
                        }
                        /* The captured title profile must not be admitted as a
                         * gameplay frame. Rejection preserves both outputs. */
                        {
                            Nexus_V1_GameplaySceneRenderReceipt gameplay, old_gameplay;
                            static Nexus_V1_Vdp2SceneFrame old_frame;
                            old_frame = pipeline_frame;
                            memset(&gameplay, 0x55, sizeof(gameplay));
                            old_gameplay = gameplay;
                            memset(a.camera, 0, sizeof(a.camera));
                            memset(a.screen, 0, sizeof(a.screen));
                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                nexus_v1_gameplay_scene_render(&pipeline_frame, &scene,
                                    &work, &gameplay) ||
                                memcmp(&gameplay, &old_gameplay, sizeof(gameplay)) ||
                                memcmp(&pipeline_frame, &old_frame, sizeof(old_frame))) return 66;
                        }
                        /* Exercise gameplay composition with an independently
                         * authenticated display fixture. This is a pipeline
                         * test, not a same-frame scene comparison. */
                        {
                            const char *root = getenv("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR");
                            if (root && *root) {
                                char path[4096];
                                uint8_t *parts[3] = {NULL, NULL, NULL};
                                const char *names[3] = {"vdp2-vram.bin", "vdp2-cram.bin",
                                                        "vdp2-registers.bin"};
                                const int sizes[3] = {0x80000, 0x1000, 512};
                                Nexus_V1_Vdp2SceneInput game_display = base;
                                Nexus_V1_GameplaySceneRenderReceipt gameplay;
                                int k, length;
                                for (k = 0; k < 3; ++k) {
                                    int written = snprintf(path, sizeof(path),
                                        "%s/capture-301/dumps/%s", root, names[k]);
                                    if (written < 0 || (size_t)written >= sizeof(path) ||
                                        !(parts[k] = load(path, &length)) || length != sizes[k])
                                        return 68;
                                }
                                game_display.vram = parts[0];
                                game_display.vram_size = (size_t)sizes[0];
                                game_display.cram = parts[1];
                                game_display.cram_size = (size_t)sizes[1];
                                game_display.registers = parts[2];
                                game_display.registers_size = (size_t)sizes[2];
                                scene.display = &game_display;
                                memset(a.camera, 0, sizeof(a.camera));
                                memset(a.screen, 0, sizeof(a.screen));
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_gameplay_scene_render(&pipeline_frame, &scene,
                                        &work, &gameplay) || !gameplay.composition.valid ||
                                    gameplay.nodes != count || !gameplay.queued ||
                                    !gameplay.draws.commands) return 69;
                                {
                                    static Nexus_V1_Vdp2SceneFrame direct_frame;
                                    static Nexus_V1_TitleSceneTransform live_nodes[128];
                                    Nexus_V1_SceneCamera live_camera;
                                    Nexus_V1_SceneWindow live_window;
                                    direct_frame = pipeline_frame;
                                    {
                                        static uint8_t lines[NEXUS_FB_H][0x120];
                                        static Nexus_V1_GameplaySceneRenderReceipt saved;
                                        size_t line;
                                        for (line = 0; line < NEXUS_FB_H; ++line)
                                            memcpy(lines[line], game_display.registers, 0x120);
                                        scene.gameplay_line_registers = &lines[0][0];
                                        scene.gameplay_line_stride = sizeof(lines[0]);
                                        scene.gameplay_line_count = NEXUS_FB_H;
                                        scene.gameplay_lines_verified = 1;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            !nexus_v1_gameplay_scene_render(&pipeline_frame, &scene,
                                                &work, &gameplay) ||
                                            memcmp(&pipeline_frame, &direct_frame, sizeof(direct_frame)))
                                            return 106;
                                        saved = gameplay;
                                        lines[NEXUS_FB_H - 1][0x21] ^= 1U;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_gameplay_scene_render(&pipeline_frame, &scene,
                                                &work, &gameplay) ||
                                            memcmp(&pipeline_frame, &direct_frame, sizeof(direct_frame)) ||
                                            memcmp(&gameplay, &saved, sizeof(saved))) return 107;
                                        lines[NEXUS_FB_H - 1][0x21] ^= 1U;
                                        /* Diagnostic mid-frame scroll change using the
                                         * captured memory, not a live timing claim. */
                                        for (line = NEXUS_FB_H / 2; line < NEXUS_FB_H; ++line)
                                            lines[line][0x71] += 17U;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            !nexus_v1_gameplay_scene_render(&pipeline_frame, &scene,
                                                &work, &gameplay) ||
                                            memcmp(pipeline_frame.rgba, direct_frame.rgba,
                                                sizeof(pipeline_frame.rgba) / 2) ||
                                            !memcmp(pipeline_frame.rgba, direct_frame.rgba,
                                                sizeof(pipeline_frame.rgba))) return 108;
                                        pipeline_frame = direct_frame;
                                        scene.gameplay_line_registers = NULL;
                                        scene.gameplay_line_stride = scene.gameplay_line_count = 0;
                                        scene.gameplay_lines_verified = 0;
                                    }
                                    {
                                        const char *menu_path = getenv("FIRESTAFF_NEXUS_JAPANESE_MENU_BPK_FILE");
                                        const char *stabg_path = getenv("FIRESTAFF_NEXUS_STABG_FILE");
                                        if (menu_path && stabg_path) {
                                            uint8_t *menu, *stabg;
                                            int menu_size, stabg_size;
                                            Nexus_UI_Manager ui;
                                            Nexus_V1_HudLeaderMarker marker;
                                            Nexus_V1_HudSceneInput hud = {0};
                                            Nexus_V1_HudSceneReceipt hud_receipt, saved_hud;
                                            Nexus_V1_Vdp2SceneInput rendered_display = game_display;
                                            static Nexus_V1_Vdp2SceneFrame expected_hud;
                                            menu = load(menu_path, &menu_size);
                                            stabg = load(stabg_path, &stabg_size);
                                            if (!menu || !stabg || menu_size != 89060 ||
                                                stabg_size != 53744 ||
                                                !nexus_v1_hud_leader_marker_load(menu, (size_t)menu_size, 1, &marker))
                                                return 120;
                                            nexus_ui_manager_init(&ui);
                                            if (nexus_ui_load_stabg(&ui, stabg, stabg_size, NULL) <= 0)
                                                return 121;
                                            rendered_display.display = work.surface;
                                            hud.scene = &rendered_display; hud.ui = &ui; hud.marker = &marker;
                                            hud.party_count = 2; hud.leader_slot = 0;
                                            hud.character_base = 0x20000; hud.name_page_base = 0x60000;
                                            hud.marker_state.display_state_verified = 1;
                                            hud.marker_state.sys_clip_h = 319; hud.marker_state.sys_clip_v = 223;
                                            hud.marker_command_index = (uint16_t)(rs.command_index + queue.count);
                                            if (!nexus_v1_hud_scene_compose(&expected_hud, &hud, &hud_receipt))
                                                return 122;
                                            memset(a.camera, 0, sizeof(a.camera));
                                            memset(a.screen, 0, sizeof(a.screen));
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                    &work, &hud, &gameplay, &hud_receipt) ||
                                                !hud_receipt.marker.valid || !gameplay.composition.valid ||
                                                memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)))
                                                return 123;
                                            {
                                                static uint8_t lines[NEXUS_FB_H][0x120];
                                                Nexus_V1_HudSceneInput scanline_hud = hud;
                                                size_t line;
                                                for (line = 0; line < NEXUS_FB_H; ++line) {
                                                    memcpy(lines[line], game_display.registers, 0x120);
                                                    if (line >= NEXUS_FB_H / 2) lines[line][0x71] += 17U;
                                                }
                                                scanline_hud.line_registers = &lines[0][0];
                                                scanline_hud.line_register_stride = sizeof(lines[0]);
                                                scanline_hud.line_register_count = NEXUS_FB_H;
                                                scanline_hud.line_registers_verified = 1;
                                                if (!nexus_v1_hud_scene_compose(&expected_hud, &scanline_hud,
                                                        &hud_receipt)) return 142;
                                                scene.gameplay_line_registers = &lines[0][0];
                                                scene.gameplay_line_stride = sizeof(lines[0]);
                                                scene.gameplay_line_count = NEXUS_FB_H;
                                                scene.gameplay_lines_verified = 1;
                                                memset(a.camera, 0, sizeof(a.camera));
                                                memset(a.screen, 0, sizeof(a.screen));
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                        &work, &hud, &gameplay, &hud_receipt) ||
                                                    memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)))
                                                    return 143;
                                                if (nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                        &work, &scanline_hud, &gameplay, &hud_receipt)) return 144;
                                                scene.gameplay_line_registers = NULL;
                                                scene.gameplay_line_stride = scene.gameplay_line_count = 0;
                                                scene.gameplay_lines_verified = 0;
                                                if (!nexus_v1_hud_scene_compose(&expected_hud, &hud,
                                                        &hud_receipt)) return 145;
                                            }
                                            {
                                                static uint8_t snapshots[NEXUS_FB_H][512];
                                                static Nexus_V1_Vdp2YmirNbg0RowState rows0[NEXUS_FB_H], rows1[NEXUS_FB_H];
                                                static Nexus_V1_Vdp2Nbg2LineState lines2[NEXUS_FB_H];
                                                size_t line;
                                                for (line = 0; line < NEXUS_FB_H; ++line)
                                                    memcpy(snapshots[line], game_display.registers, 512U);
                                                if (!nexus_v1_vdp2_scene_build_normal_rows(rows0, NEXUS_FB_H,
                                                        &snapshots[0][0], 512U, NEXUS_FB_H, 0U) ||
                                                    !nexus_v1_vdp2_scene_build_normal_rows(rows1, NEXUS_FB_H,
                                                        &snapshots[0][0], 512U, NEXUS_FB_H, 1U) ||
                                                    !nexus_v1_vdp2_scene_build_nbg2_lines(lines2, NEXUS_FB_H,
                                                        &snapshots[0][0], 512U, NEXUS_FB_H)) return 124;
                                                hud.nbg0_rows = rows0; hud.nbg0_row_count = NEXUS_FB_H;
                                                hud.nbg1_rows = rows1; hud.nbg1_row_count = NEXUS_FB_H;
                                                hud.nbg2_lines = lines2; hud.nbg2_line_count = NEXUS_FB_H;
                                                hud.nbg0_rows_verified = 1;
                                                memset(a.camera, 0, sizeof(a.camera));
                                                memset(a.screen, 0, sizeof(a.screen));
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                        &work, &hud, &gameplay, &hud_receipt) ||
                                                    memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud))) return 125;
                                                hud.nbg0_rows = NULL; hud.nbg0_row_count = 0;
                                                hud.nbg1_rows = NULL; hud.nbg1_row_count = 0;
                                                hud.nbg2_lines = NULL; hud.nbg2_line_count = 0;
                                                hud.nbg0_rows_verified = 0;
                                            }
                                            {
                                                HudInsertProbe probe = {&hud, {0}};
                                                Nexus_V1_SceneVdp1BatchReceipt draws;
                                                /* The source queue is already populated. Insert the
                                                 * real marker in its middle and independently compose
                                                 * the resulting words. */
                                                hud.marker_command_index = (uint16_t)(rs.command_index + queue.count / 2);
                                                raster_a = *scene.display->display;
                                                hud.scene = &rendered_display;
                                                rendered_display.display = &raster_a;
                                                if (!nexus_v1_scene_vdp1_rasterize_queue_insert(&raster_a,
                                                        &batch_scratch, scene.dgn, scene.dgn_size,
                                                        scene.source_hash_verified, scene.bank, &queue, 0,
                                                        scene.ground_selector_base, scene.descending_buckets,
                                                        scene.packet, scene.shading, scene.raster, work.raster,
                                                        queue.count / 2, insert_real_hud, &probe, &draws) ||
                                                    !nexus_v1_hud_scene_compose_after_marker(&expected_hud,
                                                        &hud, &probe.receipt, &hud_receipt)) return 139;
                                                memset(a.camera, 0, sizeof(a.camera));
                                                memset(a.screen, 0, sizeof(a.screen));
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                        &work, &hud, &gameplay, &hud_receipt) ||
                                                    memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)))
                                                    return 140;
                                                {
                                                    const uint8_t *r = game_display.registers;
                                                    Nexus_V1_Vdp2YmirNbg0RowState row = {0};
                                                    row.row_count = NEXUS_FB_H;
                                                    row.scroll_h_11_8 = (((uint32_t)r[0x70] << 8 | r[0x71]) & 0x7ffU) << 8 | r[0x72];
                                                    row.scroll_v_11_8 = (((uint32_t)r[0x74] << 8 | r[0x75]) & 0x7ffU) << 8 | r[0x76];
                                                    row.increment_h_8_8 = (uint16_t)((((unsigned)r[0x78] << 8 | r[0x79]) & 7U) << 8 | r[0x7a]);
                                                    row.increment_v_8_8 = (uint16_t)((((unsigned)r[0x7c] << 8 | r[0x7d]) & 7U) << 8 | r[0x7e]);
                                                    hud.nbg0_rows = &row; hud.nbg0_row_count = 1;
                                                    hud.nbg0_rows_verified = 1;
                                                    memset(a.camera, 0, sizeof(a.camera));
                                                    memset(a.screen, 0, sizeof(a.screen));
                                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                        !nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                            &work, &hud, &gameplay, &hud_receipt) ||
                                                        memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)))
                                                        return 141;
                                                    hud.nbg0_rows = NULL; hud.nbg0_row_count = 0;
                                                    hud.nbg0_rows_verified = 0;
                                                }
                                                rendered_display.display = work.surface;
                                            }
                                            saved_hud = hud_receipt;
                                            hud.name_page_base = 0x40000;
                                            memset(a.camera, 0, sizeof(a.camera));
                                            memset(a.screen, 0, sizeof(a.screen));
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                nexus_v1_gameplay_scene_render_hud(&pipeline_frame, &scene,
                                                    &work, &hud, &gameplay, &hud_receipt) ||
                                                memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)) ||
                                                memcmp(&hud_receipt, &saved_hud, sizeof(saved_hud))) return 124;
                                            nexus_ui_manager_free(&ui);
                                            free(stabg); free(menu);
                                            puts("PASS source HUD integrated with the gameplay scene");
                                            pipeline_frame = direct_frame;
                                        }
                                    }
                                    memset(a.camera, 0, sizeof(a.camera));
                                    memset(a.screen, 0, sizeof(a.screen));
                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                        !nexus_v1_live_gameplay_scene_render(&pipeline_frame,
                                            &scene, &work, 5, &camera,
                                            camera.origin_translation, camera.angles, 0, 0,
                                            dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                            &live_camera, &live_window, &gameplay) ||
                                        gameplay.nodes != count || !gameplay.composition.valid ||
                                        memcmp(&pipeline_frame, &direct_frame, sizeof(direct_frame)) ||
                                        live_window.x != window.x || live_window.z != window.z)
                                        return 70;
                                    /* An invalid native level must leave the published
                                     * frame, camera, window and receipt untouched. */
                                    {
                                        Nexus_V1_GameState game = {0};
                                        Nexus_V1_SceneCamera saved_camera = live_camera;
                                        Nexus_V1_SceneWindow saved_window = live_window;
                                        Nexus_V1_GameplaySceneRenderReceipt saved = gameplay;
                                        game.current_level = 2;
                                        game.party_x = 32;
                                        game.party_y = 31;
                                        game.party_dir = NEXUS_DIR_NORTH;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_game_scene_render(&pipeline_frame, &scene,
                                                &work, &game, 1, 5, 0, camera.angles,
                                                &camera, 0, 0, dm, (size_t)dm_size, parent,
                                                parent, live_nodes, 128, &live_camera,
                                                &live_window, &gameplay) ||
                                            memcmp(&pipeline_frame, &direct_frame, sizeof(direct_frame)) ||
                                            memcmp(&live_camera, &saved_camera, sizeof(live_camera)) ||
                                            memcmp(&live_window, &saved_window, sizeof(live_window)) ||
                                            memcmp(&gameplay, &saved, sizeof(gameplay))) return 100;
                                    }
                                    {
                                        const char *level_path = getenv("FIRESTAFF_NEXUS_GRID_LEVEL01");
                                        if (level_path && *level_path) {
                                            static Nexus_V1_Level game_level;
                                            static Nexus_V1_TitleSceneTransform expected_nodes[128];
                                            static uint8_t level_vram[0x80000], level_vram_le[0x80000];
                                            static uint8_t level_descriptors[0x800 * 10];
                                            Nexus_V1_GridTextureFlags flags = {{0},0,0,0};
                                            Nexus_V1_LoaderBases level_bases;
                                            Nexus_V1_SceneBankCandidateState level_candidates = bank_state;
                                            Nexus_V1_SceneVdp1Bank level_bank;
                                            Nexus_V1_SceneVdp1RasterState level_raster = rs;
                                            const Nexus_V1_GridTextureFlags *managed_flags;
                                            const Nexus_V1_LoaderBases *managed_bases;
                                            Nexus_V1_TitleSceneRenderInput game_scene = scene;
                                            Nexus_V1_GameState game = {0};
                                            Nexus_V1_SceneCamera expected_camera;
                                            Nexus_V1_SceneWindow expected_window;
                                            int level_size;
                                            size_t expected_count;
                                            uint8_t *level_data = load(level_path, &level_size);
                                            uint32_t level_head = head;
                                            size_t byte;
                                            game.current_level = 1;
                                            game.party_x = 29;
                                            game.party_y = 47;
                                            game.party_dir = NEXUS_DIR_NORTH;
                                            /* Exercise the retail loader from the captured title
                                             * allocator state. This is a pipeline fixture, not a
                                             * captured LEV01 hardware state. */
                                            memcpy(level_vram, vram, sizeof(level_vram));
                                            if (!level_data ||
                                                !nexus_v1_scene_texture_bank_release(level_vram,
                                                    sizeof(level_vram), &level_head, descriptors,
                                                    sizeof(descriptors), bases.descriptor_count) ||
                                                !nexus_v1_scene_load(level_data, (size_t)level_size, 1,
                                                    header, sizeof(header), palette, level_vram,
                                                    sizeof(level_vram), &level_head, level_descriptors,
                                                    sizeof(level_descriptors), &flags, &level_bases) ||
                                                nexus_v1_level_load(&game_level, level_data, level_size, 0) ||
                                                !nexus_v1_scene_grid_texture_flags(level_data,
                                                    (size_t)level_size, &flags) ||
                                                !nexus_v1_game_scene_transforms(&game, 1, level_data,
                                                    (size_t)level_size, 5, 0xe666, camera.angles,
                                                    &camera, 0, 0, dm, (size_t)dm_size, parent, parent,
                                                    &expected_camera, &expected_window, expected_nodes,
                                                    128, &expected_count)) return 101;
                                            {
                                                if (!nexus_v1_scene_texture_resources_load(texture_resources,
                                                        level_data, (size_t)level_size, 1, header, sizeof(header)) ||
                                                    !nexus_v1_scene_texture_resources_bind(texture_resources,
                                                        &level_candidates, &level_bank, &level_raster,
                                                        &managed_flags, &managed_bases) ||
                                                    memcmp(level_bank.vram_bus, level_vram, sizeof(level_vram)) ||
                                                    memcmp(level_bank.descriptors, level_descriptors,
                                                        (size_t)level_bases.descriptor_count * 10u) ||
                                                    memcmp(managed_flags, &flags, sizeof(flags)) ||
                                                    memcmp(managed_bases, &level_bases, sizeof(level_bases)))
                                                    return 153;
                                            }
                                            game_scene.dgn = level_data;
                                            game_scene.dgn_size = level_size;
                                            game_scene.level = &game_level;
                                            game_scene.grid_flags = managed_flags->flags;
                                            game_scene.ground_selector_base = level_bases.material_base;
                                            game_scene.candidates = &level_candidates;
                                            game_scene.bank = &level_bank;
                                            game_scene.raster = &level_raster;
                                            game_scene.nodes = expected_nodes;
                                            game_scene.node_count = expected_count;
                                            game_scene.window = &expected_window;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192))
                                                return 102;
                                            if (!nexus_v1_gameplay_scene_render(&pipeline_frame,
                                                    &game_scene, &work, &gameplay) ||
                                                !gameplay.composition.valid || !gameplay.draws.commands)
                                                return 105;
                                            {
                                                static Nexus_V1_Vdp2SceneFrame expected_frame;
                                                expected_frame = pipeline_frame;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                        &work, &game, 1, 5, 0xe666, camera.angles,
                                                        &camera, 0, 0, dm, (size_t)dm_size, parent, parent,
                                                        live_nodes, 128, &live_camera, &live_window, &gameplay) ||
                                                    memcmp(&pipeline_frame, &expected_frame, sizeof(expected_frame)) ||
                                                    memcmp(&live_camera, &expected_camera, sizeof(live_camera)) ||
                                                    memcmp(&live_window, &expected_window, sizeof(live_window)))
                                                    return 103;
                                            }
                                            {
                                                const char *menu_path = getenv("FIRESTAFF_NEXUS_JAPANESE_MENU_BPK_FILE");
                                                const char *stabg_path = getenv("FIRESTAFF_NEXUS_STABG_FILE");
                                                if (menu_path && stabg_path) {
                                                    int menu_size, stabg_size, pose;
                                                    uint8_t *menu = load(menu_path, &menu_size);
                                                    uint8_t *stabg = load(stabg_path, &stabg_size);
                                                    Nexus_UI_Manager ui;
                                                    Nexus_V1_HudLeaderMarker marker;
                                                    Nexus_V1_HudSceneInput hud = {0};
                                                    Nexus_V1_HudSceneReceipt hud_receipt, saved_hud;
                                                    Nexus_V1_Vdp2SceneInput display = game_display;
                                                    static Nexus_V1_Vdp2SceneFrame expected_hud;
                                                    if (!menu || !stabg || menu_size != 89060 || stabg_size != 53744 ||
                                                        !nexus_v1_hud_leader_marker_load(menu, (size_t)menu_size, 1, &marker))
                                                        return 125;
                                                    nexus_ui_manager_init(&ui);
                                                    if (nexus_ui_load_stabg(&ui, stabg, stabg_size, NULL) <= 0) return 126;
                                                    display.display = work.surface;
                                                    hud.scene = &display; hud.ui = &ui; hud.marker = &marker;
                                                    hud.party_count = 2; hud.leader_slot = 0;
                                                    hud.character_base = 0x20000; hud.name_page_base = 0x60000;
                                                    hud.marker_state.display_state_verified = 1;
                                                    hud.marker_state.sys_clip_h = 319; hud.marker_state.sys_clip_v = 223;
                                                    hud.marker_command_index = 80;
                                                    {
                                                        Nexus_V1_Vdp1YmirCaptureReceipt marker_receipt;
                                                        raster_b = raster_a;
                                                        if (!nexus_v1_hud_scene_draw_marker(&raster_a,
                                                                &hud, &marker_receipt)) return 186;
                                                        batch_scratch = raster_a;
                                                        hud.marker_command_index = UINT16_MAX;
                                                        if (nexus_v1_hud_scene_draw_marker(&raster_a,
                                                                &hud, &marker_receipt) ||
                                                            memcmp(&raster_a, &batch_scratch, sizeof(raster_a)))
                                                            return 187;
                                                        hud.marker_command_index = 80;
                                                        raster_a = raster_b;
                                                    }
                                                    {
                                                        Nexus_V1_MagicRingOverlay ring = {
                                                            menu, (size_t)menu_size, 0, 0};
                                                        Nexus_V1_TitleSceneRenderInput with_ring = game_scene;
                                                        int saved_after = hud.marker_after_scene;
                                                        hud.marker_after_scene = 1;
                                                        with_ring.magic_ring = &ring;
                                                        if (nexus_v1_gameplay_scene_render_hud(&pipeline_frame,
                                                                &with_ring, &work, &hud, &gameplay, &hud_receipt))
                                                            return 188;
                                                        ring.after_scene_verified = 1;
                                                        memset(a.camera, 0, sizeof(a.camera));
                                                        memset(a.screen, 0, sizeof(a.screen));
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            !nexus_v1_gameplay_scene_render_hud(&pipeline_frame,
                                                                &with_ring, &work, &hud, &gameplay, &hud_receipt) ||
                                                            !gameplay.composition.valid) return 189;
                                                        expected_hud = pipeline_frame;
                                                        {
                                                            static uint8_t lines[NEXUS_FB_H][0x120];
                                                            for (size_t y = 0; y < NEXUS_FB_H; ++y)
                                                                memcpy(lines[y], with_ring.display->registers, sizeof(lines[y]));
                                                            with_ring.gameplay_line_registers = &lines[0][0];
                                                            with_ring.gameplay_line_stride = sizeof(lines[0]);
                                                            with_ring.gameplay_line_count = NEXUS_FB_H;
                                                            with_ring.gameplay_lines_verified = 1;
                                                            memset(a.camera, 0, sizeof(a.camera));
                                                            memset(a.screen, 0, sizeof(a.screen));
                                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                                !nexus_v1_gameplay_scene_render_hud(&pipeline_frame,
                                                                    &with_ring, &work, &hud, &gameplay, &hud_receipt) ||
                                                                memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud))) return 276;
                                                            lines[NEXUS_FB_H - 1][0xe6] ^= 1U;
                                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                                nexus_v1_gameplay_scene_render_hud(&pipeline_frame,
                                                                    &with_ring, &work, &hud, &gameplay, &hud_receipt)) return 277;
                                                            with_ring.gameplay_line_registers = NULL;
                                                            with_ring.gameplay_line_stride = with_ring.gameplay_line_count = 0;
                                                            with_ring.gameplay_lines_verified = 0;
                                                        }
                                                        ring.selection = 1;
                                                        memset(a.camera, 0, sizeof(a.camera));
                                                        memset(a.screen, 0, sizeof(a.screen));
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            !nexus_v1_gameplay_scene_render_hud(&pipeline_frame,
                                                                &with_ring, &work, &hud, &gameplay, &hud_receipt) ||
                                                            !memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)))
                                                            return 190;
                                                        hud.marker_after_scene = saved_after;
                                                    }
                                                    for (pose = 0; pose < 2; ++pose) {
                                                        memset(a.camera, 0, sizeof(a.camera));
                                                        memset(a.screen, 0, sizeof(a.screen));
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192))
                                                            return 127;
                                                        if (pose) {
                                                            if (!nexus_v1_live_gameplay_scene_render(&pipeline_frame,
                                                                    &game_scene, &work, 5, &camera,
                                                                    camera.origin_translation, camera.angles, 0, 0,
                                                                    dm, (size_t)dm_size, parent, parent, live_nodes,
                                                                    128, &live_camera, &live_window, &gameplay)) return 128;
                                                        } else if (!nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                                &work, &game, 1, 5, 0xe666, camera.angles, &camera,
                                                                0, 0, dm, (size_t)dm_size, parent, parent, live_nodes,
                                                                128, &live_camera, &live_window, &gameplay)) return 129;
                                                        hud.marker_command_index = (uint16_t)(rs.command_index + queue.count);
                                                        if (!nexus_v1_hud_scene_compose(&expected_hud, &hud, &hud_receipt))
                                                            return 130;
                                                        memset(a.camera, 0, sizeof(a.camera));
                                                        memset(a.screen, 0, sizeof(a.screen));
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192)) return 131;
                                                        if (pose) {
                                                            if (!nexus_v1_game_scene_render_pose_hud(&pipeline_frame,
                                                                    &game_scene, &work, &game, 1, 5, &camera,
                                                                    camera.origin_translation, camera.angles, 0, 0,
                                                                    dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                                    &live_camera, &live_window, &hud, &gameplay,
                                                                    &hud_receipt)) return 132;
                                                        } else if (!nexus_v1_game_scene_render_hud(&pipeline_frame,
                                                                &game_scene, &work, &game, 1, 5, 0xe666, camera.angles,
                                                                &camera, 0, 0, dm, (size_t)dm_size, parent, parent,
                                                                live_nodes, 128, &live_camera, &live_window, &hud,
                                                                &gameplay, &hud_receipt)) return 133;
                                                        if (!hud_receipt.marker.valid || !gameplay.composition.valid ||
                                                            memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud))) return 134;
                                                    }
                                                    saved_hud = hud_receipt;
                                                    {
                                                        Nexus_V1_SceneCamera saved_camera = live_camera;
                                                        Nexus_V1_SceneWindow saved_window = live_window;
                                                        Nexus_V1_GameplaySceneRenderReceipt saved_gameplay = gameplay;
                                                        hud.name_page_base = 0x40000;
                                                        memset(a.camera, 0, sizeof(a.camera));
                                                        memset(a.screen, 0, sizeof(a.screen));
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            nexus_v1_game_scene_render_hud(&pipeline_frame, &game_scene,
                                                                &work, &game, 1, 5, 0xe666, camera.angles, &camera,
                                                                0, 0, dm, (size_t)dm_size, parent, parent, live_nodes,
                                                                128, &live_camera, &live_window, &hud, &gameplay,
                                                                &hud_receipt) ||
                                                            memcmp(&pipeline_frame, &expected_hud, sizeof(expected_hud)) ||
                                                            memcmp(&live_camera, &saved_camera, sizeof(saved_camera)) ||
                                                            memcmp(&live_window, &saved_window, sizeof(saved_window)) ||
                                                            memcmp(&gameplay, &saved_gameplay, sizeof(gameplay)) ||
                                                            memcmp(&hud_receipt, &saved_hud, sizeof(saved_hud))) return 135;
                                                    }
                                                    {
                                                        static Nexus_Viewport viewport;
                                                        Nexus_V1_GameplayWorkspace *owned =
                                                            nexus_v1_gameplay_workspace_create(
                                                                (Nexus_V1_GameplayWorkspaceCapacity){
                                                                    CAP, CAP, 8192, 512, 128});
                                                        Nexus_V1_Vdp2SceneFrame *viewport_frame =
                                                            nexus_v1_gameplay_workspace_frame(owned);
                                                        static uint8_t rgba[NEXUS_FB_W * NEXUS_FB_H * 4U];
                                                        Nexus_V1_Engine *engine = calloc(1, sizeof(*engine));
                                                        Nexus_V1_ViewportSceneBinding binding = {0};
                                                        Nexus_V1_TitleSceneRenderInput bound_scene = game_scene;
                                                        Nexus_V1_SceneLight light;
                                                        Nexus_V1_SceneCamera light_camera = camera;
                                                        int32_t lit_direction[3];
                                                        uint16_t light_heading;
                                                        size_t pixel;
                                                        if (!engine || !owned || !viewport_frame ||
                                                            nexus_v1_gameplay_workspace_create(
                                                                (Nexus_V1_GameplayWorkspaceCapacity){0,1,1,1,1}))
                                                            return 139;
                                                        engine->level_loaded = 1;
                                                        engine->current_level = game_level;
                                                        engine->current_level_dgn_data = level_data;
                                                        engine->current_level_dgn_identity_data = level_data;
                                                        engine->current_level_dgn_size = level_size;
                                                        engine->current_level_structure2_source.canonical_hash_verified = 1;
                                                        engine->current_level_structure2_source.materialization_bound = 1;
                                                        engine->current_level_structure2_source.loaded_bytes_bound = 1;
                                                        engine->game = game;
                                                        engine->champions.champion_count = 2;
                                                        engine->champions.party_count = 2;
                                                        engine->champions.leader_index = 0;
                                                        engine->champions.party[0] = 0;
                                                        engine->champions.party[1] = 1;
                                                        engine->champions.champions[0].alive = 1;
                                                        engine->champions.champions[1].alive = 1;
                                                        bound_scene.level = &engine->current_level;
                                                        binding.scene = &bound_scene;
                                                        binding.workspace = nexus_v1_gameplay_workspace_render(owned);
                                                        binding.dm = dm; binding.dm_size = (size_t)dm_size;
                                                        binding.camera_parent = binding.scene_parent = parent;
                                                        binding.radius = 5; binding.vertical_offset = 0xe666;
                                                        memcpy(binding.tilt, camera.angles, sizeof(binding.tilt));
                                                        binding.camera = camera;
                                                        if (!nexus_v1_saturn_direction_heading(
                                                                engine->game.party_dir, &light_heading)) return 161;
                                                        light_camera.angles[0] = binding.tilt[0];
                                                        light_camera.angles[1] = light_heading;
                                                        light_camera.angles[2] = binding.tilt[2];
                                                        light_camera.order = 0;
                                                        for (pixel = 0; pixel < 3; ++pixel) {
                                                            light.angles[pixel] = (uint16_t)(
                                                                (ram[0x9705c + pixel*2] << 8) |
                                                                ram[0x9705d + pixel*2]);
                                                            light.vector[pixel] = (int32_t)longword(
                                                                ram + 0x97440 + pixel*4);
                                                        }
                                                        if (!nexus_v1_scene_light_direction(&light,
                                                                &light_camera, dm, (size_t)dm_size,
                                                                parent, lit_direction)) return 162;
                                                        binding.light = &light;
                                                        bound_scene.direction = lit_direction;
                                                        binding.transforms = nexus_v1_gameplay_workspace_nodes(
                                                            owned, &binding.transform_capacity);
                                                        hud.name_page_base = 0x60000;
                                                        binding.frame = viewport_frame; binding.hud = &hud;
                                                        nexus_viewport_init(&viewport);
                                                        {
                                                            Nexus_V1_ViewportSceneBinding invalid = binding;
                                                            invalid.dm_size = 1;
                                                            if (nexus_viewport_bind_gameplay_scene(&viewport, &invalid))
                                                                return 146;
                                                        }
                                                        /* Exercise the engine-owned canonical DM cache. */
                                                        engine->saturn_motion_dm = dm;
                                                        engine->saturn_motion_dm_size = dm_size;
                                                        engine->saturn_motion_dm_checked = 1;
                                                        binding.dm = NULL;
                                                        binding.dm_size = 0;
                                                        viewport.last_dgn_render_receipt.ready = 1;
                                                        if (nexus_viewport_bind_gameplay_scene(&viewport, &binding) == 0 ||
                                                            viewport.last_dgn_render_receipt.ready)
                                                            return 140;
                                                        memset(a.camera, 0, sizeof(a.camera));
                                                        memset(a.screen, 0, sizeof(a.screen));
                                                        nexus_viewport_render(&viewport, engine);
                                                        if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                            !nexus_viewport_compose_native_rgba(&viewport, &ui, 2, 0,
                                                                rgba, sizeof(rgba))) return 141;
                                                        {
                                                            Nexus_V1_SceneCamera reference_camera;
                                                            Nexus_V1_SceneWindow reference_window;
                                                            Nexus_V1_GameplaySceneRenderReceipt reference_scene;
                                                            Nexus_V1_HudSceneReceipt reference_hud;
                                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                                !nexus_v1_game_scene_render_hud(&pipeline_frame,
                                                                    &bound_scene, &work, &engine->game, 1, 5,
                                                                    0xe666, camera.angles, &camera, 0, 0,
                                                                    dm, (size_t)dm_size, parent, parent, live_nodes,
                                                                    128, &reference_camera, &reference_window, &hud,
                                                                    &reference_scene, &reference_hud) ||
                                                                memcmp(viewport_frame, &pipeline_frame, sizeof(*viewport_frame)) ||
                                                                memcmp(&binding.camera, &reference_camera, sizeof(reference_camera)) ||
                                                                memcmp(&binding.window, &reference_window, sizeof(reference_window)))
                                                                return 145;
                                                        }
                                                        /* Reuse the owned HUD scratch across successive frames. */
                                                        nexus_viewport_render(&viewport, engine);
                                                        if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                            memcmp(viewport_frame, &pipeline_frame,
                                                                sizeof(*viewport_frame))) return 164;
                                                        binding.light = NULL;
                                                        nexus_viewport_render(&viewport, engine);
                                                        if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                            memcmp(viewport_frame, &pipeline_frame,
                                                                sizeof(*viewport_frame))) return 163;
                                                        for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                                                            uint32_t color = viewport_frame->rgba[pixel];
                                                            if (rgba[4*pixel] != (uint8_t)(color >> 16) ||
                                                                rgba[4*pixel+1] != (uint8_t)(color >> 8) ||
                                                                rgba[4*pixel+2] != (uint8_t)color ||
                                                                rgba[4*pixel+3] != (uint8_t)(color >> 24)) return 142;
                                                        }
                                                        /* Even if a replacement allocation reuses the same
                                                         * address, a retired scene requires a fresh bind. */
                                                        nexus_viewport_invalidate_gameplay_scene(&viewport);
                                                        nexus_viewport_render(&viewport, engine);
                                                        if (nexus_viewport_source_scene_ready(&viewport)) return 155;
                                                        if (!nexus_viewport_bind_gameplay_scene(&viewport, &binding)) return 156;
                                                        nexus_viewport_render(&viewport, engine);
                                                        if (!nexus_viewport_source_scene_ready(&viewport)) return 157;
                                                        engine->current_level_structure2_source.loaded_bytes_bound = 0;
                                                        nexus_viewport_render(&viewport, engine);
                                                        if (nexus_viewport_source_scene_ready(&viewport) ||
                                                            viewport.source_scene_status != NEXUS_VIEWPORT_SCENE_LEVEL_UNVERIFIED)
                                                            return 143;
                                                        memset(rgba, 0x5a, sizeof(rgba));
                                                        if (nexus_viewport_compose_native_rgba(&viewport, &ui,
                                                                2, 0, rgba, sizeof(rgba)) || rgba[0] != 0x5a)
                                                            return 147;
                                                        {
                                                            static uint32_t pixels[NEXUS_FB_W * NEXUS_FB_H];
                                                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel)
                                                                pixels[pixel] = UINT32_MAX;
                                                            nexus_viewport_to_rgba(&viewport, pixels);
                                                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel)
                                                                if (pixels[pixel]) return 148;
                                                        }
                                                        if (!nexus_viewport_bind_gameplay_scene(&viewport, NULL)) return 144;
                                                        {
                                                            static uint8_t seed_vram[0x80000];
                                                            uint32_t seed_head = head;
                                                            Nexus_V1_GameplaySessionSeed seed = {
                                                                seed_vram, header, sizeof(seed_vram),
                                                                sizeof(header), 0, palette, 1,
                                                                {CAP, CAP, 8192, 512, 128}
                                                            };
                                                            engine->viewport = &viewport;
                                                            engine->current_level_structure2_source.loaded_bytes_bound = 1;
                                                            memcpy(seed_vram, vram, sizeof(seed_vram));
                                                            if (!nexus_v1_scene_texture_bank_release(seed_vram,
                                                                    sizeof(seed_vram), &seed_head, descriptors,
                                                                    sizeof(descriptors), bases.descriptor_count))
                                                                return 165;
                                                            seed.allocator_head = seed_head;
                                                            seed.scene_state_verified = 0;
                                                            if (nexus_v1_gameplay_session_install(engine, &binding, &seed) ||
                                                                viewport.source_scene || engine->gameplay_session)
                                                                return 166;
                                                            seed.scene_state_verified = 1;
                                                            if (!nexus_v1_gameplay_session_install(engine, &binding, &seed))
                                                                return 167;
                                                            {
                                                                Nexus_V1_HudSceneInput automatic = hud;
                                                                const char *separator = strrchr(stabg_path, '/');
                                                                size_t directory_size;
                                                                if (!separator || (directory_size = (size_t)(separator - stabg_path)) >=
                                                                    sizeof(engine->data_dir)) return 216;
                                                                memcpy(engine->data_dir, stabg_path, directory_size);
                                                                engine->data_dir[directory_size] = 0;
                                                                engine->source = NEXUS_SRC_EXTRACTED;
                                                                engine->initialized = 1;
                                                                engine->ui = ui; /* Borrow the authenticated fixture UI. */
                                                                engine->hud_leader_marker_attempted = 1;
                                                                engine->hud_leader_marker = marker;
                                                                automatic.ui = NULL;
                                                                automatic.marker = NULL;
                                                                binding.hud = &automatic;
                                                                if (!nexus_v1_gameplay_session_install(engine, &binding, &seed) ||
                                                                    !viewport.source_scene->hud->marker ||
                                                                    !viewport.source_scene->hud->marker->valid ||
                                                                    viewport.source_scene->hud->ui != &engine->ui)
                                                                    return 217;
                                                                binding.hud = &hud;
                                                                if (!nexus_v1_gameplay_session_install(engine, &binding, &seed))
                                                                    return 218;
                                                                memset(&engine->ui, 0, sizeof(engine->ui));
                                                                engine->source = NEXUS_SRC_NONE;
                                                                engine->initialized = 0;
                                                                engine->data_dir[0] = 0;
                                                            }
                                                            {
                                                                const char *root = getenv("FIRESTAFF_NEXUS_SCENE_STATE_CAPTURE_DIR");
                                                                if (root && *root) {
                                                                    char path[4096];
                                                                    int bytes, n;
                                                                    uint8_t *work_ram, *captured_vram;
                                                                    uint8_t *display_parts[3] = {NULL, NULL, NULL};
                                                                    const char *display_names[3] = {"vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
                                                                    const char *display_hashes[3] = {"2d0088d0860436ada968799ed15479a8",
                                                                        "2ba0b9ffa46c45b92241f0bf1c92fa81", "14baeb748fd1ba9f26abd32703d097f5"};
                                                                    const int display_sizes[3] = {0x80000, 4096, 512};
                                                                    const Nexus_V1_Vdp2SceneInput *previous_display = bound_scene.display;
                                                                    Nexus_V1_TitleSceneRenderInput saved_template;
                                                                    Nexus_V1_Vdp2SceneInput captured_display = *previous_display;
                                                                    int part, part_size;
                                                                    const uint8_t *previous_seed_vram = seed.vram;
                                                                    uint32_t previous_seed_head = seed.allocator_head, captured_head;
                                                                    int vram_bytes;
                                                                    uint8_t expected_registers[0x120];
                                                                    Nexus_V1_GameplaySceneState state, saved;
                                                                    Nexus_V1_ViewportSceneBinding *previous;
                                                                    n = snprintf(path, sizeof(path), "%s/wram-hi.bin", root);
                                                                    if (n < 0 || (size_t)n >= sizeof(path) ||
                                                                        !(work_ram = load(path, &bytes)) || bytes != 1048576 ||
                                                                        !asset_memory_matches_md5(work_ram, (size_t)bytes,
                                                                            "98e7ab5d34439e0a260f6e68cda8e3ae") ||
                                                                        !nexus_v1_gameplay_scene_state_decode(work_ram,
                                                                            (size_t)bytes, 1, &state)) return 193;
                                                                    {
                                                                        Nexus_V1_SceneProjectionAxes axes;
                                                                        Nexus_V1_GameplayProjectionInitial initial;
                                                                        int32_t mode = (int32_t)longword(work_ram + 0x970e0);
                                                                        if (mode != 2 || !nexus_v1_scene_projection_axes(dm,
                                                                                (size_t)dm_size, mode,
                                                                                (uint16_t)state.dividend_x,
                                                                                (uint16_t)state.dividend_y, NULL, &axes) ||
                                                                            axes.scale_x != state.scale_x || axes.scale_y != state.scale_y ||
                                                                            !nexus_v1_gameplay_projection_initial(dm, (size_t)dm_size,
                                                                                mode, NULL, &initial) ||
                                                                            initial.center_x != ((unsigned)work_ram[0x49af8] << 8 | work_ram[0x49af9]) ||
                                                                            initial.center_y != ((unsigned)work_ram[0x49afa] << 8 | work_ram[0x49afb]) ||
                                                                            initial.origin_x != ((unsigned)work_ram[0x49afc] << 8 | work_ram[0x49afd]) ||
                                                                            initial.origin_y != ((unsigned)work_ram[0x49afe] << 8 | work_ram[0x49aff]) ||
                                                                            initial.width != ((unsigned)work_ram[0x49b00] << 8 | work_ram[0x49b01]) ||
                                                                            initial.height != ((unsigned)work_ram[0x49b02] << 8 | work_ram[0x49b03]) ||
                                                                            initial.root != ((unsigned)work_ram[0x49b04] << 8 | work_ram[0x49b05]) ||
                                                                            initial.axes.scale_x != state.scale_x || initial.axes.scale_y != state.scale_y)
                                                                            return 290;
                                                                    }
                                                                    {
                                                                        Nexus_V1_ScenePoolLayout layout, saved_layout;
                                                                        if (!nexus_v1_scene_pool_layout_from_work_ram(
                                                                                work_ram, (size_t)bytes, 1, &layout) ||
                                                                            layout.words[0] != 0x604 ||
                                                                            layout.words[2] != 0x60 ||
                                                                            layout.words[4] != 0xc0 ||
                                                                            layout.words[6] != 0x3307 ||
                                                                            layout.pointers[3] != 0x25c18420u ||
                                                                            layout.free_head != 0x25c19f20u) return 261;
                                                                        saved_layout = layout;
                                                                        work_ram[0x95240] ^= 1u;
                                                                        work_ram[0x95218] ^= 1u;
                                                                        if (nexus_v1_scene_pool_layout_from_work_ram(
                                                                                work_ram, (size_t)bytes, 1, &layout) ||
                                                                            memcmp(&layout, &saved_layout, sizeof(layout))) return 266;
                                                                        work_ram[0x95218] ^= 1u;
                                                                        if (nexus_v1_scene_pool_layout_from_work_ram(
                                                                                work_ram, (size_t)bytes, 1, &layout) ||
                                                                            memcmp(&layout, &saved_layout, sizeof(layout))) return 262;
                                                                        work_ram[0x95240] ^= 1u;
                                                                        if (nexus_v1_scene_pool_layout_from_work_ram(
                                                                                work_ram, (size_t)bytes, 0, &layout) ||
                                                                            nexus_v1_scene_pool_layout_from_work_ram(
                                                                                work_ram, 0x95247u, 1, &layout) ||
                                                                            memcmp(&layout, &saved_layout, sizeof(layout))) return 263;
                                                                    }
                                                                    if (state.bucket_count != 512 || state.depth_shift != 10 ||
                                                                        state.shading.depth_bias != 0x80000 || state.shading.table_base != 0x1814 ||
                                                                        state.depth_min != -0x140000 || state.depth_max != -0x1999 ||
                                                                        state.projection_mode != 2 ||
                                                                        state.scale_x != -0x3e800 || state.scale_y != -0x3e800 ||
                                                                        state.dividend_x != 256 || state.dividend_y != 256 ||
                                                                        state.palette_base != palette ||
                                                                        state.material_base != level_bases.material_base ||
                                                                        state.descriptor_count != level_bases.descriptor_count ||
                                                                        state.bounds.left != -160 || state.bounds.right != 160 ||
                                                                        state.bounds.top != -112 || state.bounds.bottom != 112 ||
                                                                        state.remap != work_ram + 0x747a8) return 194;
                                                                    saved = state;
                                                                    if (nexus_v1_gameplay_scene_state_decode(work_ram,
                                                                            (size_t)bytes, 0, &state) ||
                                                                        nexus_v1_gameplay_scene_state_decode(work_ram,
                                                                            0x9745f, 1, &state) ||
                                                                        memcmp(&state, &saved, sizeof(state))) return 195;
                                                                    previous = viewport.source_scene;
                                                                    work_ram[0x970f7] ^= 1u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 291;
                                                                    work_ram[0x970f7] ^= 1u;
                                                                    work_ram[0x970ec] ^= 0x80u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 210;
                                                                    work_ram[0x970ec] ^= 0x80u;
                                                                    seed.palette_base ^= 8u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 196;
                                                                    seed.palette_base ^= 8u;
                                                                    n = snprintf(path, sizeof(path), "%s/vdp1-vram.bin", root);
                                                                    if (n < 0 || (size_t)n >= sizeof(path) ||
                                                                        !(captured_vram = load(path, &vram_bytes)) ||
                                                                        vram_bytes != 0x80000 ||
                                                                        !asset_memory_matches_md5(captured_vram, (size_t)vram_bytes,
                                                                            "b42cf0a224ca5046c023a84fe42c6aaa")) return 202;
                                                                    {
                                                                        uint8_t *reset = malloc((size_t)vram_bytes);
                                                                        uint32_t head = 0, offset = 0;
                                                                        const size_t node = 0x19f20u;
                                                                        if (!reset) return 264;
                                                                        memcpy(reset, captured_vram, (size_t)vram_bytes);
                                                                        if (nexus_v1_scene_pool_initialize_from_work_ram(
                                                                                work_ram, (size_t)bytes, 0, reset,
                                                                                (size_t)vram_bytes, &head) ||
                                                                            head || memcmp(reset, captured_vram, (size_t)vram_bytes) ||
                                                                            !nexus_v1_scene_pool_initialize_from_work_ram(
                                                                                work_ram, (size_t)bytes, 1, reset,
                                                                                (size_t)vram_bytes, &head) ||
                                                                            head != 0x25c19f20u || longword(reset + node) ||
                                                                            reset[node + 4] != 0x33 || reset[node + 5] != 0x07 ||
                                                                            memcmp(reset, captured_vram, node) ||
                                                                            memcmp(reset + node + 6, captured_vram + node + 6,
                                                                                (size_t)vram_bytes - node - 6) ||
                                                                            !nexus_v1_scene_vram_allocate(reset, (size_t)vram_bytes,
                                                                                &head, 1, &offset) ||
                                                                            offset != 0x7ffe0u ||
                                                                            !nexus_v1_scene_vram_release(reset, (size_t)vram_bytes,
                                                                                &head, offset, 1) ||
                                                                            head != 0x25c19f20u) return 265;
                                                                        free(reset);
                                                                    }
                                                                    {
                                                                        Nexus_V1_SceneTextureResources *resources =
                                                                            nexus_v1_scene_texture_resources_create_from_work_ram(
                                                                                captured_vram, (size_t)vram_bytes, work_ram, (size_t)bytes, 1);
                                                                        Nexus_V1_SceneBankCandidateState candidates = {0};
                                                                        Nexus_V1_SceneVdp1Bank bank;
                                                                        Nexus_V1_SceneVdp1RasterState raster = {0};
                                                                        const Nexus_V1_GridTextureFlags *flags;
                                                                        const Nexus_V1_LoaderBases *bases;
                                                                        if (!resources ||
                                                                            !nexus_v1_scene_texture_resources_load(resources,
                                                                                level_data, (size_t)level_size, 1,
                                                                                seed.level_header, seed.level_header_size) ||
                                                                            !nexus_v1_scene_texture_resources_bind(resources, &candidates,
                                                                                &bank, &raster, &flags, &bases) ||
                                                                            bank.palette_vram_base != state.palette_base ||
                                                                            bases->descriptor_count != state.descriptor_count) return 267;
                                                                        nexus_v1_scene_texture_resources_destroy(resources);
                                                                        if (nexus_v1_scene_texture_resources_create_from_work_ram(
                                                                                captured_vram, (size_t)vram_bytes, work_ram, (size_t)bytes, 0))
                                                                            return 268;
                                                                    }
                                                                    captured_head = longword(work_ram + 0x95248);
                                                                    seed.vram = captured_vram;
                                                                    seed.allocator_head = captured_head;
                                                                    for (part = 0; part < 3; ++part) {
                                                                        n = snprintf(path, sizeof(path), "%s/%s", root, display_names[part]);
                                                                        if (n < 0 || (size_t)n >= sizeof(path) ||
                                                                            !(display_parts[part] = load(path, &part_size)) ||
                                                                            part_size != display_sizes[part] ||
                                                                            !asset_memory_matches_md5(display_parts[part],
                                                                                (size_t)part_size, display_hashes[part])) return 208;
                                                                    }
                                                                    captured_display.vram = display_parts[0];
                                                                    captured_display.cram = display_parts[1];
                                                                    captured_display.registers = display_parts[2];
                                                                    captured_display.vram_size = 0x80000;
                                                                    captured_display.cram_size = 4096;
                                                                    captured_display.registers_size = 512;
                                                                    bound_scene.display = &captured_display;
                                                                    memcpy(expected_registers, binding.scene->display->registers,
                                                                        sizeof(expected_registers));
                                                                    if (!nexus_v1_vdp2_scene_registers_from_shadow(work_ram,
                                                                            (size_t)bytes, 1, expected_registers,
                                                                            sizeof(expected_registers))) return 200;
                                                                    work_ram[0x4be44 + (size_t)state.material_base * 10u] ^= 1u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 204;
                                                                    work_ram[0x4be44 + (size_t)state.material_base * 10u] ^= 1u;
                                                                    work_ram[0x9524b] ^= 1u;
                                                                    display_parts[2][0x20] ^= 1u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 209;
                                                                    display_parts[2][0x20] ^= 1u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 205;
                                                                    work_ram[0x9524b] ^= 1u;
                                                                    {
                                                                        size_t image = (size_t)(((unsigned)work_ram[0x4be44 +
                                                                            (size_t)state.material_base * 10u] << 8) |
                                                                            work_ram[0x4be45 + (size_t)state.material_base * 10u]) * 8u;
                                                                        if (image >= (size_t)vram_bytes) return 206;
                                                                        captured_vram[image] ^= 1u;
                                                                        if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                                engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                            viewport.source_scene != previous) return 207;
                                                                        captured_vram[image] ^= 1u;
                                                                    }
                                                                    captured_vram[(size_t)state.shading.table_base * 8u] ^= 1u;
                                                                    if (nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene != previous) return 212;
                                                                    captured_vram[(size_t)state.shading.table_base * 8u] ^= 1u;
                                                                    saved_template = bound_scene;
                                                                    bound_scene.depth_min = bound_scene.depth_max = 0;
                                                                    bound_scene.scale_x = bound_scene.scale_y = 0;
                                                                    bound_scene.dividend_x = bound_scene.dividend_y = 0;
                                                                    bound_scene.shading = NULL;
                                                                    binding.dm = NULL;
                                                                    binding.dm_size = 0;
                                                                    if (!nexus_v1_gameplay_session_install_from_work_ram(
                                                                            engine, &binding, &seed, work_ram, (size_t)bytes))
                                                                        return 197;
                                                                    {
                                                                        Nexus_V1_GameplayCaptureProfile profile = {0};
                                                                        Nexus_V1_ViewportSceneBinding *installed = viewport.source_scene;
                                                                        static Nexus_V1_Vdp2SceneFrame expected;
                                                                        expected = *installed->frame;
                                                                        {
                                                                            int update, install;
                                                                            work_ram[0x49b10u + 35u] ^= 4u;
                                                                            update = nexus_v1_gameplay_session_update_from_work_ram(
                                                                                engine, work_ram, (size_t)bytes, 1);
                                                                            install = nexus_v1_gameplay_session_install_from_work_ram(
                                                                                engine, &binding, &seed, work_ram, (size_t)bytes);
                                                                            work_ram[0x49b10u + 35u] ^= 4u;
                                                                            if (update || install || viewport.source_scene != installed ||
                                                                                memcmp(installed->frame, &expected, sizeof(expected))) return 280;
                                                                        }
                                                                        profile.display = bound_scene.display;
                                                                        profile.raster = bound_scene.raster;
                                                                        profile.packet = bound_scene.packet;
                                                                        profile.hud = binding.hud;
                                                                        profile.camera_parent = binding.camera_parent;
                                                                        profile.scene_parent = binding.scene_parent;
                                                                        profile.radius = binding.radius;
                                                                        profile.vertical_offset = binding.vertical_offset;
                                                                        profile.height_offset = binding.height_offset;
                                                                        profile.vertical_step = binding.vertical_step;
                                                                        profile.backfaces_enabled = bound_scene.backfaces_enabled;
                                                                        profile.depth_mode = bound_scene.depth_mode;
                                                                        profile.descending_buckets = bound_scene.descending_buckets;
                                                                        profile.packet = NULL;
                                                                        if (nexus_v1_gameplay_session_install_capture(engine, &profile, &seed,
                                                                                work_ram, (size_t)bytes) || viewport.source_scene != installed)
                                                                            return 250;
                                                                        profile.packet = bound_scene.packet;
                                                                        {
                                                                            Nexus_V1_HudSceneInput captured_hud = *profile.hud;
                                                                            captured_hud.display_panels_present = 1;
                                                                            profile.hud = &captured_hud;
                                                                            if (!nexus_v1_gameplay_session_install_capture(engine, &profile,
                                                                                    &seed, work_ram, (size_t)bytes) ||
                                                                                viewport.source_scene->hud->party_count != 0 ||
                                                                                viewport.source_scene->hud->leader_slot != -1) return 279;
                                                                            profile.hud = binding.hud;
                                                                        }
                                                                        if (!nexus_v1_gameplay_session_install_capture(engine, &profile, &seed,
                                                                                work_ram, (size_t)bytes) ||
                                                                            !viewport.source_scene->scene->candidates->flat_enabled ||
                                                                            memcmp(&expected, viewport.source_scene->frame, sizeof(expected)))
                                                                            return 251;
                                                                        if (!nexus_v1_gameplay_session_install_reallocated_capture(
                                                                                engine, &profile, &seed, work_ram, (size_t)bytes) ||
                                                                            !viewport.source_scene->scene->candidates->flat_enabled ||
                                                                            memcmp(&expected, viewport.source_scene->frame, sizeof(expected)))
                                                                            return 269;
                                                                        installed = viewport.source_scene;
                                                                        {
                                                                            Nexus_V1_SceneDepthHistory history;
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            history = viewport.depth_history;
                                                                            if (!history.valid || !nexus_v1_gameplay_session_update_from_work_ram(
                                                                                    engine, work_ram, (size_t)bytes, 1) ||
                                                                                nexus_viewport_source_scene_ready(&viewport) ||
                                                                                viewport.depth_history.valid != history.valid ||
                                                                                viewport.depth_history.level != history.level ||
                                                                                viewport.depth_history.current != history.current ||
                                                                                viewport.depth_history.next != history.next ||
                                                                                viewport.depth_history.current_shift != history.current_shift ||
                                                                                viewport.depth_history.next_shift != history.next_shift)
                                                                                return 285;
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport)) return 286;
                                                                            work_ram[0x970fb] ^= 1u;
                                                                            if (nexus_v1_gameplay_session_update_from_work_ram(
                                                                                    engine, work_ram, (size_t)bytes, 1) ||
                                                                                viewport.source_scene != installed ||
                                                                                !nexus_viewport_source_scene_ready(&viewport))
                                                                                return 292;
                                                                            work_ram[0x970fb] ^= 1u;
                                                                        }
                                                                        {
                                                                            static uint8_t lines[NEXUS_FB_H][0x120];
                                                                            static Nexus_V1_Vdp2SceneFrame baseline;
                                                                            Nexus_V1_Vdp2SceneInput display = *installed->scene->display;
                                                                            size_t y;
                                                                            baseline = *installed->frame;
                                                                            for (y = 0; y < NEXUS_FB_H; ++y)
                                                                                memcpy(lines[y], display.registers, sizeof(lines[y]));
                                                                            if (!nexus_v1_gameplay_session_update_from_capture_scanlines(
                                                                                    engine, work_ram, (size_t)bytes, 1, &display,
                                                                                    &lines[0][0], sizeof(lines[0]), NEXUS_FB_H, 1) ||
                                                                                !installed->scene->gameplay_line_registers ||
                                                                                installed->scene->gameplay_line_registers == &lines[0][0]) return 281;
                                                                            lines[0][0xe5] ^= 1U;
                                                                            if (installed->scene->gameplay_line_registers[0xe5] == lines[0][0xe5] ||
                                                                                nexus_v1_gameplay_session_update_from_capture_scanlines(
                                                                                    engine, work_ram, (size_t)bytes, 1, &display,
                                                                                    &lines[0][0], sizeof(lines[0]), NEXUS_FB_H, 1) ||
                                                                                nexus_v1_gameplay_session_update_from_work_ram(engine, work_ram, (size_t)bytes, 1) ||
                                                                                !installed->scene->gameplay_line_registers) return 282;
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                memcmp(&baseline, installed->frame, sizeof(baseline))) return 283;
                                                                            /* Diagnostic scroll change on the first half of the frame. */
                                                                            lines[0][0xe5] ^= 1U;
                                                                            for (y = 0; y < NEXUS_FB_H / 2; ++y)
                                                                                lines[y][0x71] += 17U;
                                                                            if (!nexus_v1_gameplay_session_update_from_capture_scanlines(
                                                                                    engine, work_ram, (size_t)bytes, 1, &display,
                                                                                    &lines[0][0], sizeof(lines[0]), NEXUS_FB_H, 1) ||
                                                                                !installed->scene->gameplay_line_registers ||
                                                                                installed->scene->gameplay_line_registers[0x71] != lines[0][0x71]) return 284;
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                !nexus_v1_gameplay_session_update_from_capture_scanlines(
                                                                                    engine, work_ram, (size_t)bytes, 1, &display,
                                                                                    NULL, 0, 0, 0) ||
                                                                                installed->scene->gameplay_line_registers) return 283;
                                                                        }
                                                                        {
                                                                            const char *path = getenv("FIRESTAFF_NEXUS_SCENE_PITCH_WORK_RAM");
                                                                            if (path && *path) {
                                                                                Nexus_V1_GameplaySceneState pitched;
                                                                                int size = 0;
                                                                                uint8_t *ram = load(path, &size);
                                                                                int16_t original_step = installed->vertical_step;
                                                                                int32_t original_y = installed->camera.origin_translation[1];
                                                                                int32_t old_pitch = state.camera.angles[0] < 0x8000u
                                                                                    ? state.camera.angles[0] : (int32_t)state.camera.angles[0] - 0x10000;
                                                                                int32_t new_pitch, step;
                                                                                if (state.camera.angles[0] != 0 ||
                                                                                    nexus_viewport_step_gameplay_view(&viewport, 1) != 1 ||
                                                                                    nexus_viewport_source_scene_ready(&viewport)) return 289;
                                                                                nexus_viewport_render(&viewport, engine);
                                                                                if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                    (int64_t)installed->camera.origin_translation[1] - original_y != 0x80 * 8 ||
                                                                                    nexus_viewport_step_gameplay_view(&viewport, 0) != 1 ||
                                                                                    nexus_viewport_source_scene_ready(&viewport)) return 289;
                                                                                nexus_viewport_render(&viewport, engine);
                                                                                if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                    installed->camera.origin_translation[1] != original_y ||
                                                                                    installed->vertical_step != original_step) return 289;
                                                                                if (!ram || size != 0x100000 ||
                                                                                    !nexus_v1_gameplay_scene_state_decode(ram, (size_t)size, 1, &pitched)) return 287;
                                                                                new_pitch = pitched.camera.angles[0] < 0x8000u
                                                                                    ? pitched.camera.angles[0] : (int32_t)pitched.camera.angles[0] - 0x10000;
                                                                                step = (int32_t)original_step + new_pitch - old_pitch;
                                                                                if (new_pitch == old_pitch ||
                                                                                    (int64_t)pitched.camera.origin_translation[1] - state.camera.origin_translation[1] !=
                                                                                        (int64_t)(new_pitch - old_pitch) * 8 ||
                                                                                    !nexus_v1_gameplay_session_update_from_work_ram(engine, ram, (size_t)size, 1) ||
                                                                                    installed->vertical_step != step) return 288;
                                                                                nexus_viewport_render(&viewport, engine);
                                                                                if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                    (int64_t)installed->camera.origin_translation[1] - original_y !=
                                                                                        (int64_t)(new_pitch - old_pitch) * 8 ||
                                                                                    !nexus_v1_gameplay_session_update_from_work_ram(engine, ram, (size_t)size, 1) ||
                                                                                    installed->vertical_step != step ||
                                                                                    !nexus_v1_gameplay_session_update_from_work_ram(engine, work_ram, (size_t)bytes, 1) ||
                                                                                    installed->vertical_step != original_step) return 288;
                                                                                free(ram);
                                                                            }
                                                                        }
                                                                        {
                                                                            size_t descriptor = 0x4be44u + (size_t)state.material_base * 10u;
                                                                            size_t descriptor_bytes = (size_t)state.descriptor_count * 10u;
                                                                            if (!memcmp(installed->scene->bank->descriptors,
                                                                                    work_ram + descriptor, descriptor_bytes) ||
                                                                                !nexus_v1_gameplay_session_update_from_work_ram(
                                                                                    engine, work_ram, (size_t)bytes, 1)) return 274;
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                memcmp(&expected, installed->frame, sizeof(expected))) return 275;
                                                                            work_ram[descriptor] ^= 1u;
                                                                            if (nexus_v1_gameplay_session_update_from_work_ram(
                                                                                    engine, work_ram, (size_t)bytes, 1) ||
                                                                                viewport.source_scene != installed) return 276;
                                                                            work_ram[descriptor] ^= 1u;
                                                                            {
                                                                                const char *path = getenv("FIRESTAFF_NEXUS_SCENE_NEXT_WORK_RAM");
                                                                                if (path && *path) {
                                                                                    int size = 0;
                                                                                    uint8_t *next = load(path, &size);
                                                                                    Nexus_V1_GameplaySceneState next_state;
                                                                                    if (!next || size != 0x100000 ||
                                                                                        !nexus_v1_gameplay_scene_state_decode(next, (size_t)size, 1, &next_state)) return 277;
                                                                                    {
                                                                                        int changed_depth = installed->scene->near_depth != next_state.near_depth;
                                                                                        if (!nexus_v1_gameplay_session_update_from_work_ram(
                                                                                                engine, next, (size_t)size, 1) ||
                                                                                            (changed_depth && viewport.depth_history.valid) ||
                                                                                            memcmp(installed->scene->candidates->remap,
                                                                                                next + 0x747a8u, 0x8000u)) return 277;
                                                                                    }
                                                                                    free(next);
                                                                                    nexus_viewport_render(&viewport, engine);
                                                                                    if (!nexus_viewport_source_scene_ready(&viewport)) return 278;
                                                                                }
                                                                            }
                                                                        }
                                                                        work_ram[0x95218] ^= 1u;
                                                                        if (nexus_v1_gameplay_session_install_reallocated_capture(
                                                                                engine, &profile, &seed, work_ram, (size_t)bytes) ||
                                                                            viewport.source_scene != installed) return 270;
                                                                        work_ram[0x95218] ^= 1u;
                                                                        if (!nexus_v1_gameplay_session_install_capture(
                                                                                engine, &profile, &seed, work_ram, (size_t)bytes))
                                                                            return 271;
                                                                        {
                                                                            char saved_dir[sizeof(engine->data_dir)];
                                                                            int saved_source = engine->source;
                                                                            const char *separator = strrchr(stabg_path, '/');
                                                                            size_t n;
                                                                            memcpy(saved_dir, engine->data_dir, sizeof(saved_dir));
                                                                            if (!separator || (n = (size_t)(separator - stabg_path)) >=
                                                                                sizeof(engine->data_dir)) return 191;
                                                                            memcpy(engine->data_dir, stabg_path, n);
                                                                            engine->data_dir[n] = 0;
                                                                            engine->source = NEXUS_SRC_EXTRACTED;
                                                                            if (nexus_v1_gameplay_session_set_magic_ring(engine, 0, 0) ||
                                                                                nexus_v1_gameplay_session_set_magic_ring(engine, 6, 1) ||
                                                                                !nexus_v1_gameplay_session_set_magic_ring(engine, 0, 1) ||
                                                                                viewport.source_scene_status != NEXUS_VIEWPORT_SCENE_WAITING)
                                                                                return 192;
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                !nexus_v1_gameplay_session_set_magic_ring(engine, 1, 1))
                                                                                return 193;
                                                                            {
                                                                                Nexus_V1_Vdp2SceneInput display;
                                                                                uint8_t changed_cram[4096];
                                                                                if (!nexus_v1_gameplay_session_update_from_work_ram(
                                                                                        engine, work_ram, (size_t)bytes, 1)) return 280;
                                                                                nexus_viewport_render(&viewport, engine);
                                                                                display = *viewport.source_scene->scene->display;
                                                                                memcpy(changed_cram, display.cram, sizeof(changed_cram));
                                                                                for (size_t i = 3; i < sizeof(changed_cram); i += 2)
                                                                                    changed_cram[i] ^= 1u;
                                                                                display.cram = changed_cram;
                                                                                if (nexus_v1_gameplay_session_update_from_capture(
                                                                                        engine, work_ram, (size_t)bytes, 1, &display) ||
                                                                                    !nexus_viewport_source_scene_ready(&viewport) ||
                                                                                    !nexus_v1_gameplay_session_set_magic_ring(engine, 0, 1) ||
                                                                                    !nexus_v1_gameplay_session_set_magic_ring(engine, 1, 1)) return 281;
                                                                            }
                                                                            {
                                                                                const Nexus_V1_Vdp2SceneInput *display =
                                                                                    viewport.source_scene->scene->display;
                                                                                Nexus_V1_MagicRingOverlay ring = {menu, (size_t)menu_size, 0, 1};
                                                                                Nexus_V1_MagicRingRenderCache *cache =
                                                                                    nexus_v1_magic_ring_render_cache_create();
                                                                                Nexus_V1_SceneVdp1WordSurface *surfaces =
                                                                                    calloc(4, sizeof(*surfaces));
                                                                                if (!cache || !surfaces) return 282;
                                                                                for (unsigned selection = 0; selection < 6; ++selection) {
                                                                                    ring.selection = selection;
                                                                                    memset(&surfaces[0], 0, sizeof(surfaces[0]));
                                                                                    memset(&surfaces[2], 0, sizeof(surfaces[2]));
                                                                                    if (!nexus_v1_magic_ring_render_cached(cache, &surfaces[0], &surfaces[1],
                                                                                            &ring, display->cram, display->cram_size,
                                                                                            display->registers, display->registers_size, 79) ||
                                                                                        !nexus_v1_magic_ring_compose_at(&surfaces[2], &surfaces[3],
                                                                                            menu, (size_t)menu_size, selection, 79) ||
                                                                                        memcmp(&surfaces[0], &surfaces[2], sizeof(surfaces[0]))) return 283;
                                                                                }
                                                                                {
                                                                                    uint8_t *changed_menu = malloc((size_t)menu_size);
                                                                                    uint8_t changed_cram[4096];
                                                                                    if (!changed_menu) return 284;
                                                                                    memcpy(changed_menu, menu, (size_t)menu_size);
                                                                                    changed_menu[0] ^= 1u;
                                                                                    ring.menu = changed_menu;
                                                                                    if (nexus_v1_magic_ring_render_cached(cache, &surfaces[0], &surfaces[1],
                                                                                            &ring, display->cram, display->cram_size,
                                                                                            display->registers, display->registers_size, 79) ||
                                                                                        memcmp(&surfaces[0], &surfaces[2], sizeof(surfaces[0]))) return 284;
                                                                                    ring.menu = menu;
                                                                                    memcpy(changed_cram, display->cram, sizeof(changed_cram));
                                                                                    for (size_t i = 3; i < sizeof(changed_cram); i += 2) changed_cram[i] ^= 1u;
                                                                                    if (nexus_v1_magic_ring_render_cached(cache, &surfaces[0], &surfaces[1],
                                                                                            &ring, changed_cram, sizeof(changed_cram),
                                                                                            display->registers, display->registers_size, 79) ||
                                                                                        memcmp(&surfaces[0], &surfaces[2], sizeof(surfaces[0])) ||
                                                                                        !nexus_v1_magic_ring_render_cached(cache, &surfaces[0], &surfaces[1],
                                                                                            &ring, display->cram, display->cram_size,
                                                                                            display->registers, display->registers_size, 79) ||
                                                                                        memcmp(&surfaces[0], &surfaces[2], sizeof(surfaces[0]))) return 284;
                                                                                    free(changed_menu);
                                                                                }
                                                                                nexus_v1_magic_ring_render_cache_destroy(cache);
                                                                                free(surfaces);
                                                                            }
                                                                            {
                                                                                const char *path = getenv("FIRESTAFF_NEXUS_MAGIC_INPUT_RAM");
                                                                                Nexus_V1_MagicRingInput input = {NEXUS_MAGIC_RING_POINTER, 0, 285, 79};
                                                                                int32_t cost = -1, expected_cost = -1;
                                                                                if (path && *path) {
                                                                                    int size = 0;
                                                                                    uint8_t *ram = load(path, &size), row[0x131], expected[0x131];
                                                                                    uint16_t mode;
                                                                                    if (!ram || size != 0x100000) return 272;
                                                                                    mode = (uint16_t)((ram[0x800f2] << 8) | ram[0x800f3]);
                                                                                    memcpy(row, ram + 0x7fba0, sizeof(row));
                                                                                    memcpy(expected, row, sizeof(row));
                                                                                    if (nexus_v1_gameplay_session_magic_input(engine, row, sizeof(row), 0,
                                                                                            &input, mode, 0, &cost) != NEXUS_MAGIC_COMPOSER_INVALID ||
                                                                                        cost != -1 || memcmp(row, expected, sizeof(row))) return 273;
                                                                                    input.x = 267;
                                                                                    input.y = 97;
                                                                                    if (nexus_v1_gameplay_session_magic_input(engine, row, sizeof(row), 1,
                                                                                            &input, mode, 0, &cost) != NEXUS_MAGIC_COMPOSER_INVALID ||
                                                                                        cost != -1 || memcmp(row, expected, sizeof(row))) return 275;
                                                                                    input.x = 285;
                                                                                    input.y = 79;
                                                                                    Nexus_V1_MagicComposerResult result = nexus_v1_magic_composer_row_select(
                                                                                        expected, sizeof(expected), 0, dm, (size_t)dm_size, mode, 0, &expected_cost);
                                                                                    if (nexus_v1_gameplay_session_magic_input(engine, row, sizeof(row), 1,
                                                                                            &input, mode, 0, &cost) != result || cost != expected_cost ||
                                                                                        memcmp(row, expected, sizeof(row))) return 274;
                                                                                    {
                                                                                        uint8_t *staged = malloc((size_t)bytes);
                                                                                        uint8_t *active;
                                                                                        const uint8_t *published;
                                                                                        int32_t owned_cost = -1;
                                                                                        unsigned selected = 99u;
                                                                                        if (!staged) return 285;
                                                                                        memcpy(staged, work_ram, (size_t)bytes);
                                                                                        memcpy(staged + 0x80090, ram + 0x80090, 2);
                                                                                        memcpy(staged + 0x8009c, ram + 0x8009c, 4);
                                                                                        memcpy(staged + 0x800f2, ram + 0x800f2, 2);
                                                                                        active = nexus_v1_magic_active_row(staged, (size_t)bytes, 1);
                                                                                        if (!active) return 286;
                                                                                        memcpy(active, ram + (active - staged), 0x131);
                                                                                        memcpy(expected, active, sizeof(expected));
                                                                                        result = nexus_v1_magic_composer_row_input(expected, sizeof(expected),
                                                                                            &input, &selected, dm, (size_t)dm_size, mode, 0, &expected_cost);
                                                                                        if (!nexus_v1_gameplay_session_update_from_work_ram(engine, staged, (size_t)bytes, 1) ||
                                                                                            nexus_v1_gameplay_session_magic_owned_input(engine, &input, 0, &owned_cost) != result ||
                                                                                            owned_cost != expected_cost) return 287;
                                                                                        published = viewport.source_scene->scene->work_ram_high;
                                                                                        if (!published || memcmp(published + (active - staged), expected, sizeof(expected)))
                                                                                            return 288;
                                                                                        {
                                                                                            Nexus_V1_SaturnEventQueue actual_queue = {0}, expected_queue = {0};
                                                                                            int submitted = nexus_v1_magic_composer_row_submit(expected,
                                                                                                sizeof(expected), &expected_queue, 0xffffu, 0xfdffu);
                                                                                            if (nexus_v1_gameplay_session_magic_owned_submit(engine, &actual_queue,
                                                                                                    0xffffu, 0xfdffu) != submitted ||
                                                                                                memcmp(&actual_queue, &expected_queue, sizeof(actual_queue)) ||
                                                                                                memcmp(published + (active - staged), expected, sizeof(expected)))
                                                                                                return 289;
                                                                                        }
                                                                                        if (!nexus_v1_gameplay_session_update_from_work_ram(engine, work_ram, (size_t)bytes, 1))
                                                                                            return 290;
                                                                                        free(staged);
                                                                                    }
                                                                                    free(ram);
                                                                                }
                                                                            }
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                !nexus_v1_gameplay_session_set_magic_ring(engine, -1, 0) ||
                                                                                viewport.source_scene_status != NEXUS_VIEWPORT_SCENE_WAITING)
                                                                                return 194;
                                                                            engine->source = saved_source;
                                                                            memcpy(engine->data_dir, saved_dir, sizeof(saved_dir));
                                                                        }
                                                                        {
                                                                            const char *directory = getenv("FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR");
                                                                            if (directory && *directory) {
                                                                                Nexus_V1_LauncherGameplayCaptureReceipt receipt;
                                                                                Nexus_V1_HudSceneInput native_hud = *profile.hud;
                                                                                Nexus_V1_Engine *native;
                                                                                Nexus_V1_ViewportSceneBinding *native_scene;
                                                                                Nexus_V1_SceneCamera native_camera;
                                                                                native_hud.ui = NULL;
                                                                                native_hud.marker = NULL;
                                                                                native_hud.marker_after_scene = 1;
                                                                                native_hud.marker_command_index = UINT16_MAX;
                                                                                profile.hud = &native_hud;
                                                                                if (nexus_v1_launcher_init(directory) != 0 ||
                                                                                    !(native = nexus_v1_launcher_get_engine()) ||
                                                                                    nexus_v1_champion_recruit(&native->champions, 0) < 0 ||
                                                                                    !nexus_v1_launcher_start_retail_new_game_from_capture(
                                                                                        &profile, &seed, work_ram, (size_t)bytes, &receipt) ||
                                                                                    !receipt.start_ready || !receipt.scene_installed ||
                                                                                    !receipt.viewport_ready || !native->game.saturn_live_pose_bound)
                                                                                    return 252;
                                                                                native_scene = native->viewport->source_scene;
                                                                                work_ram[0x4be44u + (size_t)state.material_base * 10u] ^= 1u;
                                                                                if (nexus_v1_launcher_start_retail_new_game_from_capture(
                                                                                        &profile, &seed, work_ram, (size_t)bytes, &receipt) ||
                                                                                    !receipt.start_ready || receipt.scene_installed ||
                                                                                    native->viewport->source_scene != native_scene ||
                                                                                    !nexus_viewport_source_scene_ready(native->viewport)) return 256;
                                                                                work_ram[0x4be44u + (size_t)state.material_base * 10u] ^= 1u;
                                                                                native_camera = native_scene->camera;
                                                                                if (nexus_mechanics_push_command(native->mechanics, NEXUS_CMD_FORWARD) != 0)
                                                                                    return 253;
                                                                                nexus_v1_tick(native);
                                                                                if (!nexus_viewport_source_scene_ready(native->viewport) ||
                                                                                    !memcmp(&native_camera, &native_scene->camera, sizeof(native_camera)))
                                                                                    return 254;
                                                                                if (!nexus_v1_gameplay_session_set_magic_ring(native, 0, 1) ||
                                                                                    native->viewport->source_scene_status != NEXUS_VIEWPORT_SCENE_WAITING)
                                                                                    return 284;
                                                                                nexus_v1_tick(native);
                                                                                if (!nexus_viewport_source_scene_ready(native->viewport) ||
                                                                                    !nexus_v1_gameplay_session_set_magic_ring(native, -1, 0))
                                                                                    return 285;
                                                                                nexus_v1_tick(native);
                                                                                if (!nexus_viewport_source_scene_ready(native->viewport)) return 286;
                                                                                nexus_v1_launcher_shutdown();
                                                                                {
                                                                                    LauncherCaptureProvider provider = {0};
                                                                                    Nexus_V1_DungeonStartReceipt start;
                                                                                    provider.profile = profile;
                                                                                    provider.seed = seed;
                                                                                    provider.ram = work_ram;
                                                                                    provider.size = (size_t)bytes;
                                                                                    provider.reject = 1;
                                                                                    if (nexus_v1_launcher_init(directory) != 0 ||
                                                                                        !(native = nexus_v1_launcher_get_engine()) ||
                                                                                        nexus_v1_champion_recruit(&native->champions, 0) < 0 ||
                                                                                        !nexus_v1_launcher_set_gameplay_provider(provide_launcher_capture, &provider) ||
                                                                                        nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                        start.status != NEXUS_V1_DUNGEON_START_BLOCKED_SCENE ||
                                                                                        !start.blocks_runtime || native->gameplay_session ||
                                                                                        provider.calls != 1) return 257;
                                                                                    provider.reject = 0;
                                                                                    work_ram[0x4be44u + (size_t)state.material_base * 10u] ^= 1u;
                                                                                    if (nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                        start.status != NEXUS_V1_DUNGEON_START_BLOCKED_SCENE ||
                                                                                        native->gameplay_session || provider.calls != 2) return 260;
                                                                                    work_ram[0x4be44u + (size_t)state.material_base * 10u] ^= 1u;
                                                                                    if (!nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                        start.status != NEXUS_V1_DUNGEON_START_READY ||
                                                                                        !nexus_viewport_source_scene_ready(native->viewport) ||
                                                                                        provider.calls != 3) return 258;
                                                                                    if (!nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                        provider.calls != 3) return 259;
                                                                                    expected = *native->viewport->source_scene->frame;
                                                                                    nexus_v1_gameplay_session_clear(native);
                                                                                    provider.profile.reallocate_texture_bank = 1;
                                                                                    work_ram[0x95218] ^= 1u;
                                                                                    if (nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                        start.status != NEXUS_V1_DUNGEON_START_BLOCKED_SCENE ||
                                                                                        native->gameplay_session || provider.calls != 4) return 272;
                                                                                    work_ram[0x95218] ^= 1u;
                                                                                    if (!nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                        provider.calls != 5 ||
                                                                                        !nexus_viewport_source_scene_ready(native->viewport) ||
                                                                                        memcmp(&expected, native->viewport->source_scene->frame,
                                                                                            sizeof(expected))) return 273;
                                                                                    nexus_v1_launcher_shutdown();
                                                                                }
                                                                                {
                                                                                    const char *capture_dir = getenv("FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR");
                                                                                    if (capture_dir && *capture_dir) {
                                                                                        Nexus_V1_DungeonStartReceipt start;
                                                                                        Nexus_V1_SceneCamera before;
                                                                                        if (nexus_v1_gameplay_capture_source_open(directory)) return 280;
                                                                                        if (nexus_v1_launcher_init_with_debug(directory, 1) != 0 ||
                                                                                            nexus_v1_launcher_init_with_debug(directory, 0) != 0 ||
                                                                                            nexus_v1_launcher_init_with_debug(directory, 1) != 0 ||
                                                                                            !(native = nexus_v1_launcher_get_engine()) ||
                                                                                            nexus_v1_champion_recruit(&native->champions, 0) < 0 ||
                                                                                            !nexus_v1_launcher_start_retail_new_game(&start) ||
                                                                                            !nexus_viewport_source_scene_ready(native->viewport)) return 281;
                                                                                        before = native->viewport->source_scene->camera;
                                                                                        if (nexus_mechanics_push_command(native->mechanics, NEXUS_CMD_FORWARD) != 0)
                                                                                            return 282;
                                                                                        nexus_v1_tick(native);
                                                                                        if (!nexus_viewport_source_scene_ready(native->viewport) ||
                                                                                            !memcmp(&before, &native->viewport->source_scene->camera, sizeof(before)))
                                                                                            return 283;
                                                                                        if (!capture_hud_preserves_other_pixels(native->viewport))
                                                                                            return 284;
                                                                                        for (int slot = 1; slot < 4; ++slot) {
                                                                                            if (nexus_v1_champion_recruit(&native->champions, slot) < 0)
                                                                                                return 285;
                                                                                            nexus_viewport_render(native->viewport, native);
                                                                                            if (!nexus_viewport_source_scene_ready(native->viewport) ||
                                                                                                !capture_hud_preserves_other_pixels(native->viewport)) return 286;
                                                                                        }
                                                                                        if (!capture_leader_cycle_redraw(native)) return 287;
                                                                                        nexus_v1_launcher_shutdown();
                                                                                    }
                                                                                }
                                                                                profile.hud = binding.hud;
                                                                                launcher_capture_tested = 1;
                                                                            }
                                                                        }
                                                                    }
                                                                    if (!viewport.source_scene || viewport.source_scene->light)
                                                                        return 199;
                                                                    if (viewport.source_scene->dm != dm ||
                                                                        viewport.source_scene->dm_size != (size_t)dm_size)
                                                                        return 215;
                                                                    binding.dm = dm;
                                                                    binding.dm_size = (size_t)dm_size;
                                                                    if (viewport.source_scene->scene->depth_min != state.depth_min ||
                                                                        viewport.source_scene->scene->depth_max != state.depth_max ||
                                                                        viewport.source_scene->scene->scale_x != state.scale_x ||
                                                                        viewport.source_scene->scene->scale_y != state.scale_y ||
                                                                        viewport.source_scene->scene->dividend_x != state.dividend_x ||
                                                                        viewport.source_scene->scene->dividend_y != state.dividend_y)
                                                                        return 211;
                                                                    if (!viewport.source_scene->scene->shading ||
                                                                        viewport.source_scene->scene->shading->table_base != state.shading.table_base ||
                                                                        viewport.source_scene->scene->shading->depth_bias != state.shading.depth_bias)
                                                                        return 213;
                                                                    if (!viewport.source_scene->scene->work_ram_high ||
                                                                        viewport.source_scene->scene->work_ram_high == work_ram ||
                                                                        memcmp(viewport.source_scene->scene->work_ram_high,
                                                                            work_ram, (size_t)bytes) ||
                                                                        viewport.source_scene->scene->display == binding.scene->display ||
                                                                        viewport.source_scene->scene->display->display == binding.scene->display->display ||
                                                                        viewport.source_scene->scene->display->vram == binding.scene->display->vram ||
                                                                        viewport.source_scene->scene->display->cram == binding.scene->display->cram ||
                                                                        memcmp(viewport.source_scene->scene->display->vram,
                                                                            binding.scene->display->vram, 0x80000) ||
                                                                        memcmp(viewport.source_scene->scene->display->cram,
                                                                            binding.scene->display->cram, 4096) ||
                                                                        memcmp(viewport.source_scene->scene->display->registers,
                                                                            expected_registers, sizeof(expected_registers)))
                                                                        return 201;
                                                                    {
                                                                        Nexus_V1_ViewportSceneBinding *installed = viewport.source_scene;
                                                                        const uint8_t *old_remap = installed->scene->candidates->remap;
                                                                        size_t descriptor = 0x4be44u + (size_t)state.material_base * 10u;
                                                                        nexus_viewport_render(&viewport, engine);
                                                                        if (!nexus_viewport_source_scene_ready(&viewport)) return 237;
                                                                        if (nexus_v1_gameplay_session_update_from_work_ram(
                                                                                engine, work_ram, (size_t)bytes, 0) ||
                                                                            !nexus_viewport_source_scene_ready(&viewport) ||
                                                                            viewport.source_scene != installed ||
                                                                            installed->scene->candidates->remap != old_remap)
                                                                            return 232;
                                                                        work_ram[descriptor] ^= 1u;
                                                                        if (nexus_v1_gameplay_session_update_from_work_ram(
                                                                                engine, work_ram, (size_t)bytes, 1) ||
                                                                            viewport.source_scene != installed ||
                                                                            installed->scene->candidates->remap != old_remap)
                                                                            return 233;
                                                                        work_ram[descriptor] ^= 1u;
                                                                        work_ram[0x95274] ^= 1u;
                                                                        if (nexus_v1_gameplay_session_update_from_work_ram(
                                                                                engine, work_ram, (size_t)bytes, 1) ||
                                                                            viewport.source_scene != installed ||
                                                                            installed->scene->candidates->remap != old_remap)
                                                                            return 257;
                                                                        work_ram[0x95274] ^= 1u;
                                                                        if (!nexus_v1_gameplay_session_update_from_work_ram(
                                                                                engine, work_ram, (size_t)bytes, 1) ||
                                                                            nexus_viewport_source_scene_ready(&viewport) ||
                                                                            installed->scene->candidates->remap == work_ram + 0x747a8u ||
                                                                            memcmp(installed->scene->candidates->remap,
                                                                                work_ram + 0x747a8u, 0x8000u) ||
                                                                            installed->tilt[0] != state.camera.angles[0] ||
                                                                            installed->tilt[2] != state.camera.angles[2])
                                                                            return 234;
                                                                        if (!nexus_v1_vdp2_scene_registers_match_shadow(work_ram,
                                                                                (size_t)bytes, 1, installed->scene->display->registers,
                                                                                installed->scene->display->registers_size)) return 258;
                                                                        scene_update_tested = 1;
                                                                        {
                                                                            const char *next_path = getenv("FIRESTAFF_NEXUS_SCENE_NEXT_WORK_RAM");
                                                                            if (next_path && *next_path) {
                                                                                int next_size = 0;
                                                                                uint8_t *next = load(next_path, &next_size);
                                                                                uint8_t *next_display_parts[3] = {NULL, NULL, NULL};
                                                                                const char *separator = strrchr(next_path, '/');
                                                                                Nexus_V1_Vdp2SceneInput next_display = captured_display;
                                                                                if (!separator) return 240;
                                                                                for (part = 0; part < 3; ++part) {
                                                                                    n = snprintf(path, sizeof(path), "%.*s/%s",
                                                                                        (int)(separator - next_path), next_path,
                                                                                        display_names[part]);
                                                                                    if (n < 0 || (size_t)n >= sizeof(path) ||
                                                                                        !(next_display_parts[part] = load(path, &part_size)) ||
                                                                                        part_size != display_sizes[part]) return 241;
                                                                                }
                                                                                next_display.vram = next_display_parts[0];
                                                                                next_display.cram = next_display_parts[1];
                                                                                next_display.registers = next_display_parts[2];
                                                                                next_display_parts[2][0x20] ^= 1u;
                                                                                if (nexus_v1_gameplay_session_update_from_capture(
                                                                                        engine, next, (size_t)next_size, 1, &next_display)) return 242;
                                                                                next_display_parts[2][0x20] ^= 1u;
                                                                                if (!next || next_size != 0x100000 ||
                                                                                    !memcmp(work_ram + 0x747a8u, next + 0x747a8u, 0x8000u) ||
                                                                                    !nexus_v1_gameplay_session_update_from_capture(
                                                                                        engine, next, (size_t)next_size, 1, &next_display) ||
                                                                                    memcmp(installed->scene->candidates->remap,
                                                                                        next + 0x747a8u, 0x8000u)) return 235;
                                                                                for (part = 0; part < 3; ++part) free(next_display_parts[part]);
                                                                                free(next);
                                                                                nexus_viewport_render(&viewport, engine);
                                                                                if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                    !nexus_v1_gameplay_session_update_from_work_ram(
                                                                                        engine, work_ram, (size_t)bytes, 1)) return 236;
                                                                                puts("Retail moved scene remap refreshed and rendered");
                                                                                moved_scene_update_tested = 1;
                                                                            }
                                                                        }
                                                                    }
                                                                    {
                                                                        const char *display_root = getenv("FIRESTAFF_NEXUS_SCENE_DISPLAY_CAPTURE_DIR");
                                                                        if (display_root && *display_root) {
                                                                            uint8_t *parts[4] = {NULL, NULL, NULL, NULL};
                                                                            const char *names[4] = {"wram-hi.bin", "vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
                                                                            const int sizes[4] = {0x100000, 0x80000, 4096, 512};
                                                                            Nexus_V1_Vdp2SceneInput updated = captured_display;
                                                                            for (part = 0; part < 4; ++part) {
                                                                                n = snprintf(path, sizeof(path), "%s/%s", display_root, names[part]);
                                                                                if (n < 0 || (size_t)n >= sizeof(path) ||
                                                                                    !(parts[part] = load(path, &part_size)) || part_size != sizes[part]) return 243;
                                                                            }
                                                                            updated.vram = parts[1]; updated.cram = parts[2]; updated.registers = parts[3];
                                                                            if (!memcmp(parts[1], display_parts[0], 0x80000) ||
                                                                                !memcmp(parts[2], display_parts[1], 4096) ||
                                                                                !nexus_v1_gameplay_session_update_from_capture(
                                                                                    engine, parts[0], 0x100000, 1, &updated)) return 244;
                                                                            {
                                                                                const Nexus_V1_Vdp2SceneInput *owned = viewport.source_scene->scene->display;
                                                                                Nexus_V1_HudSceneInput live_hud = *viewport.source_scene->hud;
                                                                                Nexus_V1_HudSceneInput captured_hud = live_hud;
                                                                                Nexus_V1_Vdp2SceneInput direct = *owned;
                                                                                Nexus_V1_Vdp2SceneGameplayReceipt direct_receipt;
                                                                                Nexus_V1_HudSceneReceipt hud_receipt;
                                                                                Nexus_V1_Vdp1YmirCaptureReceipt marker_receipt;
                                                                                static Nexus_V1_Vdp2SceneFrame direct_frame, captured_hud_frame;
                                                                                if (owned->vram == parts[1] || owned->cram == parts[2] ||
                                                                                    memcmp(owned->vram, parts[1], 0x80000) ||
                                                                                    memcmp(owned->cram, parts[2], 4096)) return 245;
                                                                                if (!live_hud.display_panels_present ||
                                                                                    live_hud.party_count != 4 || live_hud.leader_slot != 2 ||
                                                                                    !nexus_v1_hud_scene_bind_party(&live_hud, &engine->champions) ||
                                                                                    live_hud.display_panels_present ||
                                                                                    live_hud.replaced_panel_count != 4) return 248;
                                                                                raster_b = *owned->display;
                                                                                direct.display = &raster_b;
                                                                                if (!nexus_v1_hud_scene_draw_marker(&raster_b, &captured_hud, &marker_receipt) ||
                                                                                    !nexus_v1_vdp2_scene_compose_gameplay(&direct_frame, &direct, &direct_receipt) ||
                                                                                    !nexus_v1_hud_scene_compose(&captured_hud_frame, &captured_hud, &hud_receipt) ||
                                                                                    memcmp(&direct_frame, &captured_hud_frame, sizeof(direct_frame)) ||
                                                                                    !nexus_v1_hud_scene_compose(&captured_hud_frame, &live_hud, &hud_receipt) ||
                                                                                    !memcmp(&direct_frame, &captured_hud_frame, sizeof(direct_frame))) return 249;
                                                                            }
                                                                            for (part = 0; part < 4; ++part) free(parts[part]);
                                                                            nexus_viewport_render(&viewport, engine);
                                                                            if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                                !nexus_v1_gameplay_session_update_from_capture(
                                                                                    engine, work_ram, (size_t)bytes, 1, &captured_display)) return 246;
                                                                            display_update_tested = 1;
                                                                        }
                                                                    }
                                                                    free(captured_vram);
                                                                    bound_scene = saved_template;
                                                                    bound_scene.display = previous_display;
                                                                    for (part = 0; part < 3; ++part) free(display_parts[part]);
                                                                    seed.vram = previous_seed_vram;
                                                                    seed.allocator_head = previous_seed_head;
                                                                    memset(work_ram, 0, (size_t)bytes);
                                                                    free(work_ram);
                                                                    nexus_viewport_render(&viewport, engine);
                                                                    if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                        !nexus_v1_gameplay_session_install(engine, &binding, &seed))
                                                                        return 198;
                                                                }
                                                            }
                                                            {
                                                                Nexus_V1_ViewportSceneBinding *installed =
                                                                    viewport.source_scene;
                                                                Nexus_V1_ViewportSceneBinding invalid = binding;
                                                                const Nexus_V1_SceneBankCandidateState *owned_candidates =
                                                                    installed->scene->candidates;
                                                                const Nexus_V1_SceneBankCandidateState *original =
                                                                    binding.scene->candidates;
                                                                if (!original->remap || !original->remap_size ||
                                                                    owned_candidates->remap == original->remap ||
                                                                    owned_candidates->remap_size != original->remap_size ||
                                                                    memcmp(owned_candidates->remap, original->remap,
                                                                        original->remap_size)) return 188;
                                                                {
                                                                    Nexus_V1_SceneBankCandidateState missing = *original;
                                                                    Nexus_V1_TitleSceneRenderInput bad_scene = bound_scene;
                                                                    missing.remap = NULL;
                                                                    bad_scene.candidates = &missing;
                                                                    invalid.scene = &bad_scene;
                                                                    if (nexus_v1_gameplay_session_install(engine, &invalid, &seed) ||
                                                                        viewport.source_scene != installed) return 189;
                                                                    invalid = binding;
                                                                }
                                                                Nexus_V1_TitleSceneRenderInput invalid_scene = bound_scene;
                                                                invalid_scene.packet = NULL;
                                                                invalid.scene = &invalid_scene;
                                                                if (nexus_v1_gameplay_session_install(engine, &invalid, &seed) ||
                                                                    viewport.source_scene != installed)
                                                                    return 173;
                                                                {
                                                                    uint8_t invalid_registers[0x120] = {0};
                                                                    Nexus_V1_Vdp2SceneInput invalid_display = *bound_scene.display;
                                                                    invalid_display.registers = invalid_registers;
                                                                    invalid_display.registers_size = sizeof(invalid_registers);
                                                                    invalid_scene = bound_scene;
                                                                    invalid_scene.display = &invalid_display;
                                                                    invalid.scene = &invalid_scene;
                                                                    if (nexus_v1_gameplay_session_install(engine, &invalid, &seed) ||
                                                                        viewport.source_scene != installed) return 188;
                                                                }
                                                                {
                                                                    uint8_t *different = malloc((size_t)level_size);
                                                                    if (!different) return 179;
                                                                    memcpy(different, level_data, (size_t)level_size);
                                                                    different[level_size - 1] ^= 1U;
                                                                    engine->current_level_dgn_identity_data = different;
                                                                    if (nexus_v1_gameplay_session_install(engine, &binding, &seed) ||
                                                                        viewport.source_scene != installed) return 180;
                                                                    engine->current_level_dgn_identity_data = level_data;
                                                                    free(different);
                                                                }
                                                                seed.level_header_size = 0;
                                                                if (nexus_v1_gameplay_session_install(engine, &binding, &seed) ||
                                                                    viewport.source_scene != installed)
                                                                    return 168;
                                                                seed.level_header_size = sizeof(header);
                                                                if (!nexus_v1_gameplay_session_install(engine, installed, &seed) ||
                                                                    viewport.source_scene == installed)
                                                                    return 171;
                                                            }
                                                            {
                                                                int marker_valid = marker.valid;
                                                                uint16_t packet_link = ps.link;
                                                                const Nexus_V1_SceneVdp1WordSurface *display = game_display.display;
                                                                marker.valid = 0;
                                                                ps.link ^= 0xffffU;
                                                                game_display.display = NULL;
                                                                nexus_viewport_render(&viewport, engine);
                                                                marker.valid = marker_valid;
                                                                ps.link = packet_link;
                                                                game_display.display = display;
                                                                if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                    viewport.source_scene_status != NEXUS_VIEWPORT_SCENE_READY ||
                                                                    memcmp(viewport.source_scene->frame, &pipeline_frame,
                                                                        sizeof(pipeline_frame))) return 169;
                                                            }
                                                            {
                                                                Nexus_V1_RetailStartEntry start;
                                                                uint8_t placement[16];
                                                                const uint16_t retained[5] = {
                                                                    0xffff, 0xffff, 0xffff, 0xffff, 0xffff};
                                                                uint32_t response;
                                                                Nexus_V1_SceneCamera before;
                                                                Nexus_V1_GameState start_game, expected_move;
                                                                Nexus_MechanicsState mechanics;
                                                                uint16_t heading;
                                                                if (!nexus_v1_game_parse_retail_start_entry(dm,
                                                                        (size_t)dm_size, 1, &start) ||
                                                                    !nexus_v1_game_retail_new_game_placement(dm,
                                                                        (size_t)dm_size, placement))
                                                                    return 174;
                                                                nexus_v1_game_sync_pose(&engine->game, start.level,
                                                                    start.x, start.y, start.party_dir);
                                                                if (!nexus_v1_game_bind_saturn_pose_from_level(&engine->game,
                                                                        level_data, (size_t)level_size, placement, 16,
                                                                        NEXUS_V1_RETAIL_NEW_GAME_VERTICAL_OFFSET,
                                                                        start.retail_heading))
                                                                    return 175;
                                                                nexus_viewport_render(&viewport, engine);
                                                                if (!nexus_viewport_source_scene_ready(&viewport)) return 176;
                                                                before = viewport.source_scene->camera;
                                                                start_game = engine->game;
                                                                if (nexus_v1_game_advance_saturn_pose(&engine->game,
                                                                        &engine->current_level, level_data, (size_t)level_size,
                                                                        dm, (size_t)dm_size, engine->game.saturn_live_heading,
                                                                        0x400, 0x400, 1, 0x9000,
                                                                        NEXUS_V1_RETAIL_NEW_GAME_VERTICAL_OFFSET,
                                                                        retained, 0xffff, &response) != 1)
                                                                    return 177;
                                                                expected_move = engine->game;
                                                                engine->game = start_game;
                                                                engine->source = NEXUS_SRC_EXTRACTED;
                                                                nexus_mechanics_init(&mechanics, start.x, start.y,
                                                                    start.party_dir);
                                                                mechanics.map_index = start.level;
                                                                if (nexus_mechanics_push_command(&mechanics, NEXUS_CMD_FORWARD) != 0 ||
                                                                    !nexus_mechanics_tick(&mechanics, engine) ||
                                                                    !engine->game.saturn_live_pose_bound ||
                                                                    memcmp(engine->game.saturn_live_placement,
                                                                        expected_move.saturn_live_placement, 16) ||
                                                                    engine->game.saturn_live_heading != expected_move.saturn_live_heading)
                                                                    return 181;
                                                                nexus_v1_sync_dgn_runtime_pose(engine, mechanics.map_index,
                                                                    mechanics.party_x, mechanics.party_y, mechanics.party_dir);
                                                                nexus_viewport_render(&viewport, engine);
                                                                if (!nexus_viewport_source_scene_ready(&viewport) ||
                                                                    !memcmp(&before, &viewport.source_scene->camera, sizeof(before)))
                                                                    return 178;
                                                                heading = engine->game.saturn_live_heading;
                                                                if (nexus_mechanics_push_command(&mechanics, NEXUS_CMD_TURN_RIGHT) != 0 ||
                                                                    !nexus_mechanics_tick(&mechanics, engine) ||
                                                                    !engine->game.saturn_live_pose_bound ||
                                                                    engine->game.saturn_live_heading == heading)
                                                                    return 182;
                                                                nexus_v1_sync_dgn_runtime_pose(engine, mechanics.map_index,
                                                                    mechanics.party_x, mechanics.party_y, mechanics.party_dir);
                                                                nexus_viewport_render(&viewport, engine);
                                                                if (!nexus_viewport_source_scene_ready(&viewport)) return 183;
                                                                puts("PASS retail start and continuous movement through owned viewport");
                                                            }
                                                            {
                                                                const char *path = getenv("FIRESTAFF_NEXUS_GRID_LEVEL01");
                                                                const char *slash = path ? strrchr(path, '/') : NULL;
                                                                uint8_t *current = malloc((size_t)level_size);
                                                                uint8_t *identity = malloc((size_t)level_size);
                                                                Nexus_V1_GameplaySession *previous = engine->gameplay_session;
                                                                if (!slash || !current || !identity ||
                                                                    (size_t)(slash - path) >= sizeof(engine->data_dir))
                                                                    return 190;
                                                                memcpy(current, level_data, (size_t)level_size);
                                                                memcpy(identity, level_data, (size_t)level_size);
                                                                engine->current_level_dgn_data = current;
                                                                engine->current_level_dgn_identity_data = identity;
                                                                engine->source = NEXUS_SRC_EXTRACTED;
                                                                /* A file cannot serve as the source directory. */
                                                                snprintf(engine->data_dir, sizeof(engine->data_dir), "%s", path);
                                                                if (!previous || nexus_v1_load_level(engine, 2) == 0 ||
                                                                    engine->gameplay_session != previous ||
                                                                    viewport.source_scene == NULL) return 191;
                                                                memcpy(engine->data_dir, path, (size_t)(slash - path));
                                                                engine->data_dir[slash - path] = 0;
                                                                engine->game.game_started = 1;
                                                                {
                                                                int result = nexus_v1_load_level(engine, 2);
                                                                if (result != 0 ||
                                                                    engine->gameplay_session || viewport.source_scene ||
                                                                    viewport.source_scene_status != NEXUS_VIEWPORT_SCENE_RETIRED ||
                                                                    engine->game.current_level != 2) {
                                                                    fprintf(stderr, "Level reload: result=%d session=%p viewport=%p status=%d level=%d\n",
                                                                        result, (void *)engine->gameplay_session,
                                                                        (void *)viewport.source_scene, viewport.source_scene_status,
                                                                        engine->game.current_level);
                                                                    return 192;
                                                                }
                                                                }
                                                            }
                                                            nexus_v1_gameplay_session_clear(engine);
                                                            if (viewport.source_scene || engine->gameplay_session)
                                                                return 170;
                                                            nexus_viewport_render(&viewport, engine);
                                                            if (nexus_viewport_source_scene_ready(&viewport) ||
                                                                viewport.source_scene_status != NEXUS_VIEWPORT_SCENE_RETIRED ||
                                                                !viewport.last_dgn_render_receipt.blocked ||
                                                                nexus_viewport_compose_native_rgba(&viewport,
                                                                    &ui, 2, 0, rgba, sizeof(rgba)))
                                                                return 172;
                                                            puts("PASS owned gameplay session replacement and retirement");
                                                            engine->viewport = NULL;
                                                            /* The fixture borrows the outer test's DM.BIN. */
                                                            engine->saturn_motion_dm = NULL;
                                                            nexus_v1_shutdown(engine);
                                                        }
                                                        nexus_v1_gameplay_workspace_destroy(owned);
                                                        free(engine);
                                                    }
                                                    nexus_ui_manager_free(&ui);
                                                    free(stabg); free(menu);
                                                    puts("PASS source HUD with party-cell and continuous-pose scenes");
                                                }
                                            }
                                            {
                                                const char *root = getenv("FIRESTAFF_NEXUS_NEW_GAME_CAPTURE_DIR");
                                                if (root && *root) {
                                                    char path[4096];
                                                    uint8_t *captured_ram, *captured_vram;
                                                    uint8_t *display_parts[3];
                                                    const char *display_names[3] = {
                                                        "vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"
                                                    };
                                                    const int display_sizes[3] = {0x80000, 0x1000, 512};
                                                    Nexus_V1_Vdp2SceneInput saved_display = game_display;
                                                    const Nexus_V1_SceneShadeState shade = {0x80000, 0x1814};
                                                    int32_t captured_direction[3];
                                                    Nexus_V1_SceneCamera captured_camera;
                                                    int ram_bytes, vram_bytes, written, part;
                                                    size_t first;
                                                    written = snprintf(path, sizeof(path), "%s/wram-hi.bin", root);
                                                    if (written < 0 || (size_t)written >= sizeof(path) ||
                                                        !(captured_ram = load(path, &ram_bytes)) ||
                                                        ram_bytes != 1048576) return 108;
                                                    if (!captured_light_direction(captured_ram, dm, (size_t)dm_size))
                                                        return 159;
                                                    written = snprintf(path, sizeof(path), "%s/vdp1-vram.bin", root);
                                                    if (written < 0 || (size_t)written >= sizeof(path) ||
                                                        !(captured_vram = load(path, &vram_bytes)) ||
                                                        vram_bytes != 0x80000) return 109;
                                                    first = (size_t)(captured_ram[0x49b0a] << 8 |
                                                                     captured_ram[0x49b0b]);
                                                    if (first != level_bases.material_base ||
                                                        !nexus_v1_scene_camera_decode(captured_ram + 0x9707c,
                                                            (size_t)ram_bytes - 0x9707c, &captured_camera))
                                                        return 110;
                                                    memcpy(level_vram, captured_vram, sizeof(level_vram));
                                                    /* Subsequent comparisons use independently captured VRAM. */
                                                    level_bank.vram_bus = level_vram;
                                                    level_raster.vram_le = level_vram_le;
                                                    if (!nexus_v1_scene_shade_tables_load(dm + 0x3a180, 32, 1,
                                                            shade.table_base, level_vram, sizeof(level_vram)) ||
                                                        memcmp(level_vram + (size_t)shade.table_base * 8u,
                                                            captured_vram + (size_t)shade.table_base * 8u, 256))
                                                        return 116;
                                                    for (byte = 0; byte < sizeof(level_vram); byte += 2) {
                                                        level_vram_le[byte] = level_vram[byte + 1];
                                                        level_vram_le[byte + 1] = level_vram[byte];
                                                    }
                                                    level_bank.descriptors = captured_ram + 0x4be44 + first * 10u;
                                                    level_candidates.bank.descriptors = level_bank.descriptors;
                                                    level_candidates.remap = captured_ram + 0x747a8;
                                                    level_candidates.remap_size = (size_t)ram_bytes - 0x747a8;
                                                    for (part = 0; part < 3; ++part)
                                                        captured_direction[part] = (int32_t)longword(
                                                            captured_ram + 0x97070 + (size_t)part * 4u);
                                                    game_scene.direction = captured_direction;
                                                    game_scene.shading = &shade;
                                                    game_scene.near_depth = (int32_t)longword(captured_ram + 0x96880);
                                                    game_scene.depth_shift = (int32_t)longword(captured_ram + 0x96884);
                                                    for (part = 0; part < 3; ++part) {
                                                        written = snprintf(path, sizeof(path), "%s/%s", root,
                                                                           display_names[part]);
                                                        if (written < 0 || (size_t)written >= sizeof(path) ||
                                                            !(display_parts[part] = load(path, &vram_bytes)) ||
                                                            vram_bytes != display_sizes[part]) return 112;
                                                    }
                                                    game_display.vram = display_parts[0];
                                                    game_display.vram_size = (size_t)display_sizes[0];
                                                    game_display.cram = display_parts[1];
                                                    game_display.cram_size = (size_t)display_sizes[1];
                                                    game_display.registers = display_parts[2];
                                                    game_display.registers_size = (size_t)display_sizes[2];
                                                    /* Bind the captured LEV01 display state. The scene
                                                     * still omits dynamic objects and HUD. */
                                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                        !nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                            &work, &game, 1, 5, 0xe666, captured_camera.angles,
                                                            &captured_camera, 0, 0, dm, (size_t)dm_size,
                                                            parent, parent, live_nodes, 128, &live_camera,
                                                            &live_window, &gameplay) ||
                                                        !gameplay.composition.valid || !gameplay.draws.commands ||
                                                        memcmp(live_camera.origin_translation,
                                                               captured_camera.origin_translation,
                                                               sizeof(captured_camera.origin_translation)))
                                                        return 111;
                                                    {
                                                        static Nexus_V1_Vdp2SceneFrame expected;
                                                        Nexus_V1_GameplaySceneRenderReceipt saved;
                                                        expected = pipeline_frame;
                                                        game_scene.work_ram_high = captured_ram;
                                                        game_scene.work_ram_size = (size_t)ram_bytes;
                                                        game_scene.work_ram_scene_verified = 1;
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            !nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                                &work, &game, 1, 5, 0xe666, captured_camera.angles,
                                                                &captured_camera, 0, 0, dm, (size_t)dm_size,
                                                                parent, parent, live_nodes, 128, &live_camera,
                                                                &live_window, &gameplay) ||
                                                            memcmp(&pipeline_frame, &expected, sizeof(expected)))
                                                            return 136;
                                                        saved = gameplay;
                                                        game_scene.live_grid_required = 1;
                                                        game_scene.bind_live_floor_textures = 1;
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            !nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                                &work, &game, 1, 5, 0xe666, captured_camera.angles,
                                                                &captured_camera, 0, 0, dm, (size_t)dm_size,
                                                                parent, parent, live_nodes, 128, &live_camera,
                                                                &live_window, &gameplay) || !gameplay.composition.valid)
                                                            return 173;
                                                        game_scene.live_grid_required = 0;
                                                        game_scene.bind_live_floor_textures = 0;
                                                        pipeline_frame = expected;
                                                        gameplay = saved;
                                                        game_scene.work_ram_scene_verified = 0;
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                                &work, &game, 1, 5, 0xe666, captured_camera.angles,
                                                                &captured_camera, 0, 0, dm, (size_t)dm_size,
                                                                parent, parent, live_nodes, 128, &live_camera,
                                                                &live_window, &gameplay) ||
                                                            memcmp(&pipeline_frame, &expected, sizeof(expected)) ||
                                                            memcmp(&gameplay, &saved, sizeof(saved))) return 137;
                                                        game_scene.work_ram_high = NULL;
                                                        game_scene.work_ram_size = 0;
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            !nexus_v1_game_scene_render(&pipeline_frame, &game_scene,
                                                                &work, &game, 1, 5, 0xe666, captured_camera.angles,
                                                                &captured_camera, 0, 0, dm, (size_t)dm_size,
                                                                parent, parent, live_nodes, 128, &live_camera,
                                                                &live_window, &gameplay)) return 138;
                                                    }
                                                    if (!dump_frame(getenv("FIRESTAFF_NEXUS_NEW_GAME_FRAME_PPM"),
                                                                    &pipeline_frame)) return 118;
                                                    if (!dump_queue(getenv("FIRESTAFF_NEXUS_NEW_GAME_QUEUE_CSV"),
                                                                    &queue, &shade) ||
                                                        !dump_queue(getenv("FIRESTAFF_NEXUS_NEW_GAME_DEBUG_QUEUE"),
                                                                    &queue, &shade)) return 115;
                                                    if (!dump_word_surface(getenv("FIRESTAFF_NEXUS_NEW_GAME_WORDS"),
                                                                           &raster_b, 0) ||
                                                        !dump_word_surface(getenv("FIRESTAFF_NEXUS_NEW_GAME_OWNERS"),
                                                                           &raster_b, 1)) return 116;
                                                    {
                                                        uint8_t *fbs;
                                                        size_t bank_index, pixel;
                                                        written = snprintf(path, sizeof(path), "%s/vdp1-fbs.bin", root);
                                                        if (written < 0 || (size_t)written >= sizeof(path) ||
                                                            !(fbs = load(path, &vram_bytes)) ||
                                                            vram_bytes != 0x80000) return 113;
                                                        if (!replay_new_game_packets(
                                                                getenv("FIRESTAFF_NEXUS_NEW_GAME_PACKETS"),
                                                                captured_vram, level_vram_le, fbs)) return 117;
                                                        for (bank_index = 0; bank_index < 2; ++bank_index) {
                                                            size_t equal = 0, native_only = 0, captured_only = 0;
                                                            size_t different = 0;
                                                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                                                                size_t off = bank_index * 0x40000u +
                                                                    ((pixel / NEXUS_FB_W) * 512u +
                                                                     pixel % NEXUS_FB_W) * 2u;
                                                                uint16_t actual = (uint16_t)(fbs[off] << 8 | fbs[off + 1]);
                                                                uint16_t native = raster_b.words[pixel];
                                                                equal += native && native == actual;
                                                                native_only += native && !actual;
                                                                captured_only += actual && !native;
                                                                different += native && actual && native != actual;
                                                            }
                                                            printf("LEV01 VDP1 bank %zu: %zu equal nonzero, "
                                                                   "%zu native only, %zu captured only, "
                                                                   "%zu different nonzero\n",
                                                                   bank_index, equal, native_only, captured_only, different);
                                                            if (bank_index == 0 && (equal != NEXUS_FB_W * NEXUS_FB_H ||
                                                                    native_only || captured_only || different))
                                                                return 114;
                                                        }
                                                        {
                                                            static Nexus_V1_SceneVdp1WordSurface reference_surface;
                                                            static Nexus_V1_Vdp2SceneFrame reference_game_frame;
                                                            Nexus_V1_Vdp2SceneInput reference_display = game_display;
                                                            Nexus_V1_Vdp2SceneGameplayReceipt receipt;
                                                            size_t equal = 0;
                                                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                                                                size_t off = ((pixel / NEXUS_FB_W) * 512u +
                                                                              pixel % NEXUS_FB_W) * 2u;
                                                                reference_surface.words[pixel] =
                                                                    (uint16_t)((fbs[off] << 8) | fbs[off + 1]);
                                                            }
                                                            reference_display.display = &reference_surface;
                                                            if (!nexus_v1_vdp2_scene_compose_gameplay(
                                                                    &reference_game_frame, &reference_display, &receipt))
                                                                return 191;
                                                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel)
                                                                equal += pipeline_frame.rgba[pixel] == reference_game_frame.rgba[pixel];
                                                            printf("New Game composed RGB: %zu / %u equal pixels\n", equal,
                                                                   (unsigned)(NEXUS_FB_W * NEXUS_FB_H));
                                                            if (equal != NEXUS_FB_W * NEXUS_FB_H) return 192;
                                                        }
                                                        free(fbs);
                                                    }
                                                    {
                                                        const char *moved_root = getenv("FIRESTAFF_NEXUS_MOVED_CAPTURE_DIR");
                                                        if (moved_root && *moved_root) {
                                                            uint8_t *moved_ram, *moved_vram, *moved_display[3];
                                                            Nexus_V1_SceneCamera moved_camera;
                                                            uint16_t moved_angles[3];
                                                            int32_t moved_position[3];
                                                            uint8_t moved_placement[16];
                                                            size_t moved_first;
                                                            written = snprintf(path, sizeof(path), "%s/wram-hi.bin", moved_root);
                                                            if (written < 0 || (size_t)written >= sizeof(path) ||
                                                                !(moved_ram = load(path, &ram_bytes)) ||
                                                                ram_bytes != 1048576) return 119;
                                                            if (!captured_light_direction(moved_ram, dm, (size_t)dm_size))
                                                                return 160;
                                                            written = snprintf(path, sizeof(path), "%s/vdp1-vram.bin", moved_root);
                                                            if (written < 0 || (size_t)written >= sizeof(path) ||
                                                                !(moved_vram = load(path, &vram_bytes)) ||
                                                                vram_bytes != 0x80000) return 120;
                                                            moved_first = (size_t)(moved_ram[0x49b0a] << 8 |
                                                                                   moved_ram[0x49b0b]);
                                                            if (moved_first != first ||
                                                                !nexus_v1_scene_camera_decode(moved_ram + 0x9707c,
                                                                    (size_t)ram_bytes - 0x9707c, &moved_camera))
                                                                return 121;
                                                            memcpy(moved_angles, moved_camera.angles, sizeof(moved_angles));
                                                            if (getenv("FIRESTAFF_NEXUS_TURN_CAPTURE_DIR")) {
                                                                /* The paired input capture records eight left turns,
                                                                 * with this accumulator increment and one tick each. */
                                                                Nexus_V1_SaturnTurnMotion motion = {
                                                                    {captured_camera.angles[1], 0}, 0x0a0000
                                                                };
                                                                unsigned tick;
                                                                for (tick = 0; tick < 8; ++tick)
                                                                    if (nexus_v1_saturn_turn_input(&motion,
                                                                            0, 0x3000, 1, 1) != 1) return 130;
                                                                if (motion.turn.angle != moved_camera.angles[1] ||
                                                                    motion.turn.remaining) return 131;
                                                                moved_angles[1] = motion.turn.angle;
                                                            }
                                                            {
                                                                uint32_t address = longword(moved_ram + 0x64564);
                                                                uint32_t initial_address = longword(captured_ram + 0x64564);
                                                                uint8_t placement[16];
                                                                size_t offset;
                                                                size_t initial_offset;
                                                                if (address < 0x06000000u ||
                                                                    initial_address < 0x06000000u) return 128;
                                                                offset = (size_t)(address - 0x06000000u);
                                                                initial_offset = (size_t)(initial_address - 0x06000000u);
                                                                if (offset > (size_t)ram_bytes - 16u ||
                                                                    initial_offset > (size_t)ram_bytes - 16u) return 129;
                                                                memcpy(placement, captured_ram + initial_offset, 16);
                                                                if (!getenv("FIRESTAFF_NEXUS_TURN_CAPTURE_DIR")) {
                                                                    unsigned tick;
                                                                    /* The paired Up capture holds for 30 frames.
                                                                     * The observed travel rate is 0x400 per tick. */
                                                                    for (tick = 0; tick < 30; ++tick) {
                                                                        Nexus_V1_SaturnTravelStep travel;
                                                                        if (nexus_v1_saturn_travel_placement(
                                                                                placement, 16, 64, 64, dm,
                                                                                (size_t)dm_size, captured_camera.angles[1],
                                                                                0x400, 0x400, 1, placement, 16,
                                                                                &travel) < 0 ||
                                                                            travel.scale != 0x400 || !travel.complete)
                                                                            return 132;
                                                                    }
                                                                }
                                                                if (memcmp(placement, moved_ram + offset, 4) ||
                                                                    memcmp(placement + 8, moved_ram + offset + 8, 8) ||
                                                                    !nexus_v1_saturn_placement_position(placement, 16,
                                                                        moved_camera.origin_translation[1], moved_position) ||
                                                                    memcmp(moved_position, moved_camera.origin_translation,
                                                                        sizeof(moved_position)) ||
                                                                    nexus_v1_saturn_placement_position(placement, 15, 0,
                                                                        moved_position)) return 129;
                                                                memcpy(moved_placement, placement, sizeof(moved_placement));
                                                            }
                                                            memcpy(level_vram, moved_vram, sizeof(level_vram));
                                                            if (!nexus_v1_scene_shade_tables_load(dm + 0x3a180, 32, 1,
                                                                    shade.table_base, level_vram, sizeof(level_vram)) ||
                                                                memcmp(level_vram + (size_t)shade.table_base * 8u,
                                                                    moved_vram + (size_t)shade.table_base * 8u, 256))
                                                                return 122;
                                                            for (byte = 0; byte < sizeof(level_vram); byte += 2) {
                                                                level_vram_le[byte] = level_vram[byte + 1];
                                                                level_vram_le[byte + 1] = level_vram[byte];
                                                            }
                                                            level_bank.descriptors = moved_ram + 0x4be44 + first * 10u;
                                                            level_candidates.bank.descriptors = level_bank.descriptors;
                                                            level_candidates.remap = moved_ram + 0x747a8;
                                                            level_candidates.remap_size = (size_t)ram_bytes - 0x747a8;
                                                            for (part = 0; part < 3; ++part)
                                                                captured_direction[part] = (int32_t)longword(
                                                                    moved_ram + 0x97070 + (size_t)part * 4u);
                                                            game_scene.near_depth = (int32_t)longword(moved_ram + 0x96880);
                                                            game_scene.depth_shift = (int32_t)longword(moved_ram + 0x96884);
                                                            for (part = 0; part < 3; ++part) {
                                                                written = snprintf(path, sizeof(path), "%s/%s", moved_root,
                                                                                   display_names[part]);
                                                                if (written < 0 || (size_t)written >= sizeof(path) ||
                                                                    !(moved_display[part] = load(path, &vram_bytes)) ||
                                                                    vram_bytes != display_sizes[part]) return 123;
                                                            }
                                                            game_display.vram = moved_display[0];
                                                            game_display.cram = moved_display[1];
                                                            game_display.registers = moved_display[2];
                                                            if (nexus_v1_game_scene_render_pose(&pipeline_frame,
                                                                    &game_scene, &work, &game, 2, 5, &moved_camera,
                                                                    moved_position, moved_angles,
                                                                    0, 0, dm, (size_t)dm_size, parent, parent,
                                                                    live_nodes, 128, &live_camera, &live_window, &gameplay))
                                                                return 127;
                                                            {
                                                                uint8_t invalid[16];
                                                                Nexus_V1_SceneCamera saved_camera = live_camera;
                                                                Nexus_V1_SceneWindow saved_window = live_window;
                                                                Nexus_V1_GameplaySceneRenderReceipt saved = gameplay;
                                                                memcpy(invalid, moved_placement, sizeof(invalid));
                                                                invalid[0] ^= 1U;
                                                                direct_frame = pipeline_frame;
                                                                if (nexus_v1_game_scene_render_placement(&pipeline_frame,
                                                                        &game_scene, &work, &game, 1, 5, &moved_camera,
                                                                        invalid, sizeof(invalid), moved_position[1],
                                                                        moved_angles, 0, 0, dm, (size_t)dm_size,
                                                                        parent, parent, live_nodes, 128, &live_camera,
                                                                        &live_window, &gameplay) ||
                                                                    nexus_v1_game_scene_render_placement(&pipeline_frame,
                                                                        &game_scene, &work, &game, 1, 5, &moved_camera,
                                                                        moved_placement, 15, moved_position[1],
                                                                        moved_angles, 0, 0, dm, (size_t)dm_size,
                                                                        parent, parent, live_nodes, 128, &live_camera,
                                                                        &live_window, &gameplay) ||
                                                                    memcmp(&pipeline_frame, &direct_frame, sizeof(direct_frame)) ||
                                                                    memcmp(&live_camera, &saved_camera, sizeof(saved_camera)) ||
                                                                    memcmp(&live_window, &saved_window, sizeof(saved_window)) ||
                                                                    memcmp(&gameplay, &saved, sizeof(saved))) return 133;
                                                            }
                                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                                !nexus_v1_game_scene_render_placement(&pipeline_frame,
                                                                    &game_scene, &work, &game, 1, 5, &moved_camera,
                                                                    moved_placement, sizeof(moved_placement),
                                                                    moved_position[1], moved_angles,
                                                                    0, 0, dm, (size_t)dm_size, parent, parent,
                                                                    live_nodes, 128, &live_camera, &live_window, &gameplay) ||
                                                                !gameplay.composition.valid ||
                                                                !dump_frame(getenv("FIRESTAFF_NEXUS_MOVED_FRAME_PPM"),
                                                                    &pipeline_frame) ||
                                                                !dump_word_surface(getenv("FIRESTAFF_NEXUS_MOVED_WORDS"),
                                                                    &raster_b, 0)) return 124;
                                                            {
                                                                uint8_t *moved_fbs;
                                                                size_t bank_index, pixel;
                                                                written = snprintf(path, sizeof(path), "%s/vdp1-fbs.bin", moved_root);
                                                                if (written < 0 || (size_t)written >= sizeof(path) ||
                                                                    !(moved_fbs = load(path, &vram_bytes)) ||
                                                                    vram_bytes != 0x80000) return 125;
                                                                for (bank_index = 0; bank_index < 2; ++bank_index) {
                                                                    for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                                                                        size_t off = bank_index * 0x40000u +
                                                                            ((pixel / NEXUS_FB_W) * 512u +
                                                                             pixel % NEXUS_FB_W) * 2u;
                                                                        uint16_t actual = (uint16_t)(
                                                                            moved_fbs[off] << 8 | moved_fbs[off + 1]);
                                                                        if (raster_b.words[pixel] != actual) return 126;
                                                                    }
                                                                }
                                                                free(moved_fbs);
                                                            }
                                                            puts("Retail moved scene: both VDP1 banks match all 71680 words");
                                                            for (part = 0; part < 3; ++part) free(moved_display[part]);
                                                            free(moved_vram);
                                                            free(moved_ram);
                                                        }
                                                    }
                                                    {
                                                        const char *root12 = getenv("FIRESTAFF_NEXUS_PROCEDURAL_CAPTURE_DIR");
                                                        if (root12 && *root12) {
                                                            uint8_t *parts12[5] = {NULL};
                                                            const char *names12[5] = {"wram-hi.bin", "vdp1-vram.bin",
                                                                "vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
                                                            const int sizes12[5] = {0x100000, 0x80000, 0x80000, 0x1000, 512};
                                                            Nexus_V1_SceneCamera camera12;
                                                            Nexus_V1_Structure1F12Order order12[256];
                                                            int32_t position12[3];
                                                            size_t n12 = 0, count12 = 0;
                                                            uint32_t placement12;
                                                            for (part = 0; part < 5; ++part) {
                                                                written = snprintf(path, sizeof(path), "%s/%s", root12, names12[part]);
                                                                if (written < 0 || (size_t)written >= sizeof(path) ||
                                                                    !(parts12[part] = load(path, &vram_bytes)) ||
                                                                    vram_bytes != sizes12[part]) return 240;
                                                            }
                                                            placement12 = longword(parts12[0] + 0x64564);
                                                            if (placement12 < 0x06000000u || placement12 > 0x060ffff0u ||
                                                                !nexus_v1_scene_camera_decode(parts12[0] + 0x9707c,
                                                                    0x100000u - 0x9707cu, &camera12) ||
                                                                !nexus_v1_saturn_placement_position(parts12[0] +
                                                                    (placement12 - 0x06000000u), 16, camera12.origin_translation[1],
                                                                    position12) || !captured_light_direction(parts12[0], dm,
                                                                    (size_t)dm_size)) return 241;
                                                            memcpy(level_vram, parts12[1], sizeof(level_vram));
                                                            for (byte = 0; byte < sizeof(level_vram); byte += 2) {
                                                                level_vram_le[byte] = level_vram[byte + 1];
                                                                level_vram_le[byte + 1] = level_vram[byte];
                                                            }
                                                            first = (size_t)(parts12[0][0x49b0a] << 8 | parts12[0][0x49b0b]);
                                                            level_bank.descriptors = parts12[0] + 0x4be44 + first * 10u;
                                                            level_candidates.bank.descriptors = level_bank.descriptors;
                                                            level_candidates.remap = parts12[0] + 0x747a8;
                                                            level_candidates.remap_size = 0x100000u - 0x747a8u;
                                                            for (part = 0; part < 3; ++part)
                                                                captured_direction[part] = (int32_t)longword(
                                                                    parts12[0] + 0x97070 + (size_t)part * 4u);
                                                            game_display.vram = parts12[2];
                                                            game_display.cram = parts12[3];
                                                            game_display.registers = parts12[4];
                                                            game_scene.work_ram_high = parts12[0];
                                                            game_scene.work_ram_size = 0x100000u;
                                                            game_scene.work_ram_scene_verified = 1;
                                                            game_scene.live_grid_required = 1;
                                                            game_scene.bind_live_floor_textures = 1;
                                                            game_scene.near_depth = (int32_t)longword(parts12[0] + 0x96880);
                                                            game_scene.depth_shift = (int32_t)longword(parts12[0] + 0x96884);
                                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                                !nexus_v1_game_scene_render_pose(&pipeline_frame,
                                                                    &game_scene, &work, &game, 1, 5, &camera12,
                                                                    position12, camera12.angles, 0, 0, dm,
                                                                    (size_t)dm_size, parent, parent, live_nodes, 128,
                                                                    &live_camera, &live_window, &gameplay)) return 242;
                                                            while (n12 < 128 && !(n12 && live_nodes[n12].node.mesh_source ==
                                                                    NEXUS_V1_SCENE_BUILTIN_MESH &&
                                                                    live_nodes[n12].node.mesh_index == 2u)) ++n12;
                                                            if (n12 == 128 || !nexus_v1_structure1f12_schedule_from_work_ram(
                                                                    game_scene.dgn, (size_t)game_scene.dgn_size, parts12[0],
                                                                    0x100000u, 1, &live_window, live_nodes, n12 + 1u,
                                                                    order12, 256, &count12) || !count12) return 243;
                                                            if (order12[0].kind != 0u) return 245;
                                                            {
                                                                uint32_t first_slot, total_slots, slot, slots;
                                                                uint8_t temporary[24] = {0};
                                                                const int32_t matrix[12] = {65536,0,0,0,
                                                                    0,65536,0,0, 0,0,-65536,0x50000};
                                                                const int32_t direction12[3] = {0,0,65536};
                                                                Nexus_V1_SceneBankCandidateState clipped = level_candidates;
                                                                Nexus_V1_SceneDrawQueue single;
                                                                Nexus_V1_SceneQueuedFace face[1];
                                                                int16_t h[1], t[1], l[1];
                                                                uint32_t context12 = longword(parts12[0] + 0x6457c);
                                                                if (!nexus_v1_scene_slot_layout(game_scene.dgn,
                                                                        (size_t)game_scene.dgn_size, &first_slot, &total_slots) ||
                                                                    context12 < 0x06000000u || context12 > 0x060fffd4u) return 251;
                                                                slots = longword(parts12[0] + context12 - 0x06000000u + 0x28u);
                                                                if (slots < 0x06000000u || slots > 0x06100000u ||
                                                                    (uint64_t)total_slots * 20u > 0x06100000u - slots) return 251;
                                                                slot = first_slot;
                                                                while (slot < total_slots && parts12[0][slots - 0x06000000u + slot * 20u] == 0x11u)
                                                                    ++slot;
                                                                if (order12[0].record_index >= total_slots - slot ||
                                                                    !nexus_v1_structure1f12_from_work_ram(parts12[0], 0x100000u, 1,
                                                                        slots + (slot + order12[0].record_index) * 20u, temporary) ||
                                                                    !nexus_v1_structure1f12_project(temporary, matrix, direction12,
                                                                        1, 0x200000, 0, 0, 160, 112, &ba) ||
                                                                    !nexus_v1_scene_draw_queue_init(&single, h, t, 1, l, face, 1)) return 251;
                                                                clipped.retain_clipped = 1;
                                                                clipped.global_descriptors = parts12[0] + 0x4be44u;
                                                                clipped.global_descriptor_count = 0x800u;
                                                                for (unsigned j = 0; j < 4; ++j) {
                                                                    ba.screen[j][0] = (uint16_t)(j & 1u ? 200 : -200);
                                                                    ba.screen[j][1] = (uint16_t)(10u + j);
                                                                    ba.camera[j].z = -0x10000;
                                                                }
                                                                ba.flags[0] = 0;
                                                                if (!nexus_v1_structure1f12_queue_append(&single, 0, temporary,
                                                                        (uint16_t)(temporary[6] << 8 | temporary[7]), 0,
                                                                        &ba, &clipped, 1, 0, -0x60000, 16) ||
                                                                    single.count != 1 || !face[0].clipped_submission) return 251;
                                                            }
                                                            if (!dump_queue(getenv("FIRESTAFF_NEXUS_PROCEDURAL_QUEUE_CSV"),
                                                                    &queue, &shade)) return 250;
                                                            {
                                                                Nexus_V1_SceneQueuedFace clipped;
                                                                Nexus_V1_SceneDrawQueue single;
                                                                Nexus_V1_SceneVdp1RasterState clip_state = *game_scene.raster;
                                                                Nexus_V1_SceneVdp1BatchReceipt clip_receipt;
                                                                int16_t h[1], t[1], l[1];
                                                                size_t found = 0;
                                                                for (size_t j = 0; j < queue.count; ++j)
                                                                    if (queue.faces[j].clipped_submission) {
                                                                        clipped = queue.faces[j];
                                                                        ++found;
                                                                    }
                                                                if (found != 4 || !nexus_v1_scene_draw_queue_init(
                                                                        &single, h, t, 1, l, &clipped, 1)) return 251;
                                                                single.count = 1; h[0] = t[0] = 0; l[0] = -1;
                                                                raster_a = raster_b;
                                                                if (!nexus_v1_scene_vdp1_rasterize_queue_shaded(&raster_a,
                                                                        &batch_scratch, game_scene.dgn, game_scene.dgn_size,
                                                                        1, game_scene.bank, &single, 0, game_scene.ground_selector_base,
                                                                        0, game_scene.packet, game_scene.shading, &clip_state,
                                                                        &ws, &clip_receipt) || clip_receipt.commands != 1 ||
                                                                    clip_receipt.pixels_written ||
                                                                    memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 251;
                                                                clip_state.local_x = 1; clip_state.local_y = 128;
                                                                if (nexus_v1_scene_vdp1_rasterize_queue_shaded(&raster_a,
                                                                        &batch_scratch, game_scene.dgn, game_scene.dgn_size,
                                                                        1, game_scene.bank, &single, 0, game_scene.ground_selector_base,
                                                                        0, game_scene.packet, game_scene.shading, &clip_state,
                                                                        &ws, &clip_receipt) ||
                                                                    memcmp(&raster_a, &raster_b, sizeof(raster_a))) return 251;
                                                            }
                                                            printf("Live procedural scene: %zu kind-zero slots processed\n",
                                                                count12);
                                                            {
                                                                uint8_t *relocated = relocate_test_mesh(parts12[0]);
                                                                int found_mesh = 0;
                                                                if (!relocated) return 246;
                                                                game_scene.work_ram_high = relocated;
                                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                                    !nexus_v1_game_scene_render_pose(&pipeline_frame,
                                                                        &game_scene, &work, &game, 1, 5, &camera12,
                                                                        position12, camera12.angles, 0, 0, dm, (size_t)dm_size,
                                                                        parent, parent, live_nodes, 128, &live_camera,
                                                                        &live_window, &gameplay)) return 247;
                                                                n12 = 0;
                                                                while (n12 < 128 && !(n12 && live_nodes[n12].node.mesh_source ==
                                                                        NEXUS_V1_SCENE_BUILTIN_MESH &&
                                                                        live_nodes[n12].node.mesh_index == 2u)) ++n12;
                                                                if (n12 == 128 || !nexus_v1_structure1f12_schedule_from_work_ram(
                                                                        game_scene.dgn, (size_t)game_scene.dgn_size, relocated,
                                                                        0x100000u, 1, &live_window, live_nodes, n12 + 1u,
                                                                        order12, 256, &count12)) return 248;
                                                                for (size_t j = 0; j < count12; ++j)
                                                                    found_mesh |= order12[j].kind == 3u;
                                                                if (!found_mesh) return 249;
                                                                game_scene.work_ram_high = parts12[0];
                                                                free(relocated);
                                                                puts("Live procedural mesh processed after controlled slot relocation");
                                                            }
                                                            procedural_capture_tested = 1;
                                                            for (part = 0; part < 5; ++part) free(parts12[part]);
                                                        }
                                                    }
                                                    game_display = saved_display;
                                                    for (part = 0; part < 3; ++part) free(display_parts[part]);
                                                    free(captured_vram);
                                                    free(captured_ram);
                                                    puts("Retail LEV01 scene rendered with captured texture bank");
                                                }
                                            }
                                            free(level_data);
                                        }
                                    }
                                }
                                scene.display = &base;
                                for (k = 0; k < 3; ++k) free(parts[k]);
                            }
                        }
                        /* Retain partial projection writes across nodes,
                         * clearing the workspace once at the frame boundary. */
                        memset(a.camera, 0xa5, sizeof(a.camera));
                        memset(a.screen, 0xa5, sizeof(a.screen));
                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads, queue_tails,
                                512, queue_links, queued_faces, 8192)) return 61;
                        /* The title capture binds this Gouraud table bank.
                         * The depth bias is the SH-2 constant at 0608f450. */
                        {
                            static const Nexus_V1_SceneShadeState shade = {0x80000, 0x1814};
                            scene.shading = &shade;
                        }
                        rs.vram_verified = 1;
                        {
                            static Nexus_V1_Vdp2SceneFrame previous_frame;
                            Nexus_V1_TitleSceneRenderReceipt previous_receipt = rendered;
                            previous_frame = pipeline_frame;
                            work.clear_projection_per_node = 1;
                            work.clear_projection_per_frame = 1;
                            if (nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered) ||
                                queue.count || memcmp(&previous_frame, &pipeline_frame, sizeof(previous_frame)) ||
                                memcmp(&previous_receipt, &rendered, sizeof(rendered))) return 65;
                        }
                        work.clear_projection_per_node = 0;
                        work.clear_projection_per_frame = 1;
                        if (!nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered) ||
                            rendered.queued != 132 ||
                            !dump_queue(getenv("FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV"), &queue, scene.shading) ||
                            !dump_frame(getenv("FIRESTAFF_NEXUS_RETAINED_SCENE_DEBUG_PPM"),
                                        &pipeline_frame)) return 62;
                        work.clear_projection_per_frame = 0;
                        /* Queue-only evidence tests compare packets independently.
                         * The display regression below is bound to frame 8037. */
                        if (getenv("FIRESTAFF_NEXUS_RETAINED_QUEUE_ONLY")) {
                            if (!getenv("FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV")) return 62;
                            return 0;
                        }
                        {
                            size_t equal = 0;
                            static Nexus_V1_Vdp2SceneFrame saved;
                            size_t both = 0, same = 0, source_only = 0, captured_only = 0;
                            if (!dump_word_surface(getenv("FIRESTAFF_NEXUS_RETAINED_WORDS"), &raster_b, 0) ||
                                !dump_word_surface(getenv("FIRESTAFF_NEXUS_RETAINED_OWNERS"), &raster_b, 1) ||
                                !dump_word_surface(getenv("FIRESTAFF_NEXUS_REFERENCE_WORDS"), &reference, 0))
                                return 64;
                            saved = pipeline_frame;
                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                                uint16_t source_word = raster_b.words[pixel];
                                uint16_t captured_word = reference.words[pixel];
                                both += source_word != 0 && captured_word != 0;
                                same += source_word != 0 && source_word == captured_word;
                                source_only += source_word != 0 && captured_word == 0;
                                captured_only += source_word == 0 && captured_word != 0;
                            }
                            printf("VDP1 occupancy: %zu both, %zu equal nonzero, %zu source only, %zu captured only\n",
                                   both, same, source_only, captured_only);
                            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel)
                                equal += pipeline_frame.rgba[pixel] == reference_frame.rgba[pixel];
                            printf("Retained projection: %zu commands, %zu equal display pixels\n",
                                   rendered.queued, equal);
                            /* Authenticated frame 8037 provides a regression floor.
                             * The remaining differences are still measured. */
                            if (same < 69019 || source_only || captured_only > 710 ||
                                equal < 69725) return 63;
                            /* Flat faces cover the captured-only pixels in the
                             * textured-only projection. Keep the two passes
                             * separate so their evidence remains measurable. */
                            {
                                Nexus_V1_TitleSceneRenderReceipt textured_receipt = rendered;
                                size_t flat_equal = 0, flat_native_only = 0, flat_capture_only = 0;
                                size_t direct_differences = 0;
                                int previous_flat = bank_state.flat_enabled;
                                bank_state.flat_enabled = 1;
                                work.clear_projection_per_frame = 1;
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_title_scene_render(&pipeline_frame, &scene,
                                        &work, &rendered) || rendered.queued != 160) return 66;
                                for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                                    uint16_t native = raster_b.words[pixel];
                                    uint16_t captured = reference.words[pixel];
                                    flat_equal += native == captured;
                                    flat_native_only += native != 0 && captured == 0;
                                    flat_capture_only += native == 0 && captured != 0;
                                    direct_differences += native != captured && (captured & 0x8000U) != 0;
                                }
                                printf("VDP1 with flat faces: %zu equal, %zu native only, %zu captured only\n",
                                       flat_equal, flat_native_only, flat_capture_only);
                                if (flat_equal < 70229 || flat_native_only || flat_capture_only ||
                                    direct_differences) return 66;
                                bank_state.flat_enabled = previous_flat;
                                work.clear_projection_per_frame = 0;
                                pipeline_frame = saved;
                                rendered = textured_receipt;
                            }
                            /* The matching display snapshot supplies the menu palette
                             * allocation. Compare its source-owned words and the
                             * composed scene against the captured framebuffer. */
                            {
                                const char *path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_DISPLAY_VRAM");
                                const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
                                if (path && *path && title_path) {
                                    uint8_t *video, *title, *title_cg = NULL, desc[50];
                                    int video_size, title_size, title_cg_size = 0;
                                    Nexus_V1_TitleMenuLayoutSprite layout[5];
                                    Nexus_V1_SceneVdp1RasterState menu_raster = {0};
                                    Nexus_V1_TitleSceneMenuInput menu = {0};
                                    Nexus_V1_TitleSceneMenuReceipt menu_receipt;
                                    size_t j, matching = 0, owned = 0;
                                    video = load(path, &video_size); title = load(title_path, &title_size);
                                    if (!video || video_size != 0x80000 || !title || title_size != 112216 ||
                                        !nexus_v1_title_menu_layout(dm, (size_t)dm_size, 0, 5, layout, 5)) return 106;
                                    for (j = 0; j < 5; ++j) {
                                        const uint8_t *packet = video + 0x1560U + j * 32U;
                                        uint16_t address = (uint16_t)(((unsigned)packet[8] << 8) | packet[9]);
                                        uint16_t colour = (uint16_t)(((unsigned)packet[6] << 8) | packet[7]);
                                        if (!nexus_v1_title_menu_describe_sprite(layout[j].sprite_id,
                                                address, colour, desc + j * 10U, 10)) return 107;
                                    }
                                    {
                                        static uint8_t built_cram[0x1000];
                                        uint16_t colours[5];
                                        uint32_t head = longword(ram + 0x95248);
                                        for (j = 0; j < 5; ++j)
                                            colours[j] = (uint16_t)(((unsigned)desc[j * 10U + 6U] << 8U) |
                                                                   desc[j * 10U + 7U]);
                                        memcpy(built_cram, base.cram, sizeof(built_cram));
                                        if (!nexus_v1_title_menu_build_layout(layout, 5, colours,
                                                title, (size_t)title_size, video, (size_t)video_size,
                                                &head, built_cram, sizeof(built_cram), desc, sizeof(desc)) ||
                                            memcmp(built_cram, base.cram, sizeof(built_cram))) return 114;
                                        for (j = 0; j < 5; ++j) {
                                            size_t address = (size_t)(((unsigned)desc[j * 10U] << 8U) |
                                                                      desc[j * 10U + 1U]) * 8U;
                                            Nexus_V1_TitleMenuSource source;
                                            if (!nexus_v1_title_menu_sprite_source(layout[j].sprite_id, &source) ||
                                                address > (size_t)video_size ||
                                                (size_t)source.width * source.height / 2U > (size_t)video_size - address ||
                                                memcmp(video + address, title + source.image_offset,
                                                    (size_t)source.width * source.height / 2U)) return 115;
                                        }
                                    }
                                    menu_raster.state_verified = menu_raster.single_density = 1;
                                    menu_raster.sys_clip_h = NEXUS_FB_W - 1;
                                    menu_raster.sys_clip_v = NEXUS_FB_H - 1;
                                    menu_raster.command_index = 50000;
                                    menu.layout = layout; menu.count = 5; menu.descriptors = desc;
                                    menu.descriptor_size = 50; menu.descriptors_verified = 1;
                                    menu.title_bin = title; menu.title_size = (size_t)title_size;
                                    {
                                        static uint8_t shadow_registers[0x200];
                                        uint8_t saved_pointer;
                                        if (base.registers_size != sizeof(shadow_registers)) return 120;
                                        memcpy(shadow_registers, base.registers, sizeof(shadow_registers));
                                        if (!nexus_v1_vdp2_scene_registers_from_shadow(ram, 0x100000U,
                                                1, shadow_registers, sizeof(shadow_registers)) ||
                                            memcmp(shadow_registers, base.registers, sizeof(shadow_registers)))
                                            return 121;
                                        saved_pointer = ram[0x95274];
                                        ram[0x95274] ^= 1U;
                                        if (nexus_v1_vdp2_scene_registers_from_shadow(ram, 0x100000U,
                                                1, shadow_registers, sizeof(shadow_registers)) ||
                                            memcmp(shadow_registers, base.registers, sizeof(shadow_registers)))
                                            return 122;
                                        ram[0x95274] = saved_pointer;
                                        scene.work_ram_high = ram;
                                        scene.work_ram_size = 0x100000U;
                                        scene.work_ram_scene_verified = 1;
                                    }
                                    {
                                        const char *cg_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_CG");
                                        if (cg_path && *cg_path) {
                                            title_cg = load(cg_path, &title_cg_size);
                                            if (!title_cg || title_cg_size != 167968) return 160;
                                        }
                                    }
                                    menu.source_nbg0 = 1;
                                    menu.raster = &menu_raster;
                                    menu.vram_bus = video;
                                    menu.vram_size = (size_t)video_size;
                                    {
                                        static uint8_t table_vram[0x80000U];
                                        memcpy(table_vram, base.vram, sizeof(table_vram));
                                        memset(table_vram + 0x7f000U, 0xa5, 448U);
                                        dm[0] ^= 1U;
                                        if (nexus_v1_title_build_back_table(dm, (size_t)dm_size,
                                                table_vram, sizeof(table_vram)) ||
                                            table_vram[0x7f000U] != 0xa5U) return 139;
                                        dm[0] ^= 1U;
                                        if (!nexus_v1_title_build_back_table(dm, (size_t)dm_size,
                                                table_vram, sizeof(table_vram)) ||
                                            memcmp(table_vram, base.vram, sizeof(table_vram)))
                                            return 140;
                                        menu.back_table_dm = dm;
                                        menu.back_table_dm_size = (size_t)dm_size;
                                    }
                                    bank_state.flat_enabled = 1;
                                    memset(a.camera, 0, sizeof(a.camera)); memset(a.screen, 0, sizeof(a.screen));
                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                        !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                            &work, &menu, &menu_receipt)) return 108;
                                    {
                                        static Nexus_V1_Vdp2SceneFrame saved_frame;
                                        Nexus_V1_TitleSceneMenuReceipt saved_receipt = menu_receipt;
                                        size_t address = (size_t)(((unsigned)desc[0] << 8U) | desc[1]) * 8U;
                                        saved_frame = pipeline_frame;
                                        {
                                            static uint8_t dirty_vram[0x80000U], dirty_cram[0x1000U];
                                            uint8_t dirty_registers[0x200U];
                                            const Nexus_V1_Vdp2SceneInput *saved_display = scene.display;
                                            Nexus_V1_Vdp2SceneInput rebuilt = *saved_display;
                                            memset(dirty_vram, 0xa5, sizeof(dirty_vram));
                                            memset(dirty_cram, 0xa5, sizeof(dirty_cram));
                                            memset(dirty_registers, 0xa5, sizeof(dirty_registers));
                                            rebuilt.vram = dirty_vram;
                                            rebuilt.cram = dirty_cram;
                                            rebuilt.registers = dirty_registers;
                                            scene.display = &rebuilt;
                                            menu.source_menu_palettes = 1;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &menu, &menu_receipt) ||
                                                memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                return 147;
                                            rebuilt.vram = rebuilt.cram = rebuilt.registers = NULL;
                                            rebuilt.vram_size = rebuilt.cram_size = rebuilt.registers_size = 0;
                                            rebuilt.display = NULL;
                                            menu.source_display_only = 1;
                                            menu.title_cg = title_cg;
                                            menu.title_cg_size = (size_t)title_cg_size;

                                            {
                                                uint8_t gathered[50], saved = ram[0x951b4U];
                                                size_t k;
                                                if (!nexus_v1_title_menu_descriptors_from_work_ram(
                                                        layout, 5, ram, 0x100000U, 1, gathered,
                                                        sizeof(gathered))) return 151;
                                                for (k = 0; k < 5; ++k) {
                                                    const uint8_t *d = gathered + k * 10U;
                                                    const uint8_t *p = video + 0x1560U + k * 32U;
                                                    if (memcmp(d, p + 8U, 4U) ||
                                                        memcmp(d + 4U, p + 4U, 4U)) return 151;
                                                }
                                                memset(gathered, 0xa5, sizeof(gathered));
                                                ram[0x951b4U] ^= 1U;
                                                if (nexus_v1_title_menu_descriptors_from_work_ram(
                                                        layout, 5, ram, 0x100000U, 1, gathered,
                                                        sizeof(gathered)) || gathered[0] != 0xa5U)
                                                    return 152;
                                                ram[0x951b4U] = saved;
                                            }
                                            menu.descriptors = NULL;
                                            menu.descriptor_size = 0;
                                            menu.descriptors_verified = 0;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &menu, &menu_receipt) ||
                                                memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                return 148;
                                            {
                                                Nexus_V1_TitleMenuPublication publication;
                                                Nexus_V1_Vdp2SceneFrame published_frame;
                                                const uint8_t saved_clock = ram[0x82d11U];
                                                nexus_v1_title_menu_publication_init(&publication);
                                                menu.layout = NULL;
                                                menu.count = 0;
                                                menu.publication = &publication;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                        &work, &menu, &menu_receipt) ||
                                                    !nexus_v1_title_menu_publication_capture(&publication, dm,
                                                        (size_t)dm_size, ram, 0x100000U, 1) ||
                                                    !nexus_v1_title_menu_publication_publish(&publication) ||
                                                    !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                        &work, &menu, &menu_receipt)) return 162;
                                                published_frame = pipeline_frame;
                                                ram[0x82d11U] = (uint8_t)((saved_clock + 1U) % 15U);
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                        &work, &menu, &menu_receipt) ||
                                                    memcmp(&pipeline_frame, &published_frame, sizeof(published_frame)))
                                                    return 163;
                                                ram[0x82d11U] = saved_clock;
                                                menu.publication = NULL;
                                                menu.layout = layout;
                                                menu.count = 5;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                        &work, &menu, &menu_receipt) ||
                                                    memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                    return 164;
                                            }
                                            if (title_cg) {
                                                Nexus_V1_TitleSceneMenuReceipt saved_receipt = menu_receipt;
                                                title_cg[0] ^= 1U;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                        &work, &menu, &menu_receipt) ||
                                                    memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                                    memcmp(&menu_receipt, &saved_receipt, sizeof(saved_receipt)))
                                                    return 161;
                                                title_cg[0] ^= 1U;
                                            }
                                            scene.work_ram_scene_verified = 0;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &menu, &menu_receipt) ||
                                                memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                return 149;
                                            scene.work_ram_scene_verified = 1;
                                            menu.source_display_only = 0;
                                            menu.title_cg = NULL;
                                            menu.title_cg_size = 0;
                                            menu.descriptors = desc;
                                            menu.descriptor_size = sizeof(desc);
                                            menu.descriptors_verified = 1;
                                            scene.display = saved_display;
                                            menu.source_menu_palettes = 0;
                                        }
                                        {
                                            uint8_t poisoned_cram[0x1000U];
                                            const Nexus_V1_Vdp2SceneInput *saved_display = scene.display;
                                            Nexus_V1_Vdp2SceneInput poisoned = *saved_display;
                                            size_t palette = (size_t)((((unsigned)desc[6] << 8U) |
                                                                      desc[7]) & 0x03f0U) * 2U;
                                            memcpy(poisoned_cram, poisoned.cram, sizeof(poisoned_cram));
                                            poisoned_cram[palette] ^= 1U;
                                            poisoned.cram = poisoned_cram;
                                            scene.display = &poisoned;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &menu, &menu_receipt) ||
                                                memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                return 142;
                                            menu.source_menu_palettes = 1;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &menu, &menu_receipt) ||
                                                memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                return 143;
                                            scene.display = saved_display;
                                            {
                                                size_t first, second;
                                                int tested = 0;
                                                for (first = 0; first < 5 && !tested; ++first) {
                                                    Nexus_V1_TitleMenuSource a_source;
                                                    if (!nexus_v1_title_menu_sprite_source(
                                                            layout[first].sprite_id, &a_source)) return 144;
                                                    for (second = first + 1; second < 5; ++second) {
                                                        Nexus_V1_TitleMenuSource b_source;
                                                        uint8_t colour[2];
                                                        if (!nexus_v1_title_menu_sprite_source(
                                                                layout[second].sprite_id, &b_source)) return 144;
                                                        if (!memcmp(title + a_source.palette_offset,
                                                                title + b_source.palette_offset, 32U)) continue;
                                                        memcpy(colour, desc + second * 10U + 6U, 2U);
                                                        memcpy(desc + second * 10U + 6U,
                                                               desc + first * 10U + 6U, 2U);
                                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                            nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                                &work, &menu, &menu_receipt) ||
                                                            memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)))
                                                            return 145;
                                                        memcpy(desc + second * 10U + 6U, colour, 2U);
                                                        tested = 1;
                                                        break;
                                                    }
                                                }
                                                if (!tested) return 146;
                                            }
                                        }
                                        video[address] ^= 1U;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                &work, &menu, &menu_receipt) ||
                                            memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                            memcmp(&menu_receipt, &saved_receipt, sizeof(saved_receipt))) return 116;
                                        video[address] ^= 1U;
                                        title[0] ^= 1U;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                &work, &menu, &menu_receipt) ||
                                            memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                            memcmp(&menu_receipt, &saved_receipt, sizeof(saved_receipt))) return 119;
                                        title[0] ^= 1U;
                                        scene.work_ram_scene_verified = 0;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                &work, &menu, &menu_receipt) ||
                                            memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                            memcmp(&menu_receipt, &saved_receipt, sizeof(saved_receipt))) return 123;
                                        scene.work_ram_scene_verified = 1;
                                        menu.source_nbg0 = 2;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                &work, &menu, &menu_receipt) ||
                                            memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                            memcmp(&menu_receipt, &saved_receipt, sizeof(saved_receipt))) return 118;
                                        menu.source_nbg0 = 1;
                                        menu.back_table_dm_size--;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            nexus_v1_title_scene_render_menu(&pipeline_frame, &scene,
                                                &work, &menu, &menu_receipt) ||
                                            memcmp(&pipeline_frame, &saved_frame, sizeof(saved_frame)) ||
                                            memcmp(&menu_receipt, &saved_receipt, sizeof(saved_receipt))) return 141;
                                        menu.back_table_dm_size++;
                                    }
                                    {
                                        static Nexus_V1_Vdp2SceneFrame static_frame;
                                        static Nexus_V1_TitleSceneTransform live_nodes[128];
                                        Nexus_V1_SceneCamera live_camera;
                                        Nexus_V1_SceneWindow live_window;
                                        Nexus_V1_TitleSceneMenuReceipt live_receipt;
                                        static_frame = pipeline_frame;
                                        if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                queue_tails, 512, queue_links, queued_faces, 8192) ||
                                            !nexus_v1_live_title_scene_render_menu(&pipeline_frame, &scene,
                                                &work, &camera, camera.origin_translation, camera.angles,
                                                0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                &live_camera, &live_window, &menu, &live_receipt) ||
                                            memcmp(&pipeline_frame, &static_frame, sizeof(static_frame)) ||
                                            live_receipt.scene.queued != 160) return 112;
                                        {
                                            const Nexus_V1_Vdp2SceneInput *saved_display = scene.display;
                                            Nexus_V1_Vdp2SceneInput source_display = *saved_display;
                                            Nexus_V1_TitleMenuLayoutSprite current_layout[5], bound_layout[5];
                                            static Nexus_V1_Vdp2SceneFrame current_frame;
                                            const Nexus_V1_TitleMenuLayoutSprite *saved_layout = menu.layout;
                                            unsigned marker = ((unsigned)ram[0x82d10U] << 8U) |
                                                              ram[0x82d11U];
                                            if (!nexus_v1_title_menu_layout(dm, (size_t)dm_size, 0,
                                                    marker, current_layout, 5) ||
                                                !nexus_v1_title_menu_layout_from_work_ram(dm,
                                                    (size_t)dm_size, ram, 0x100000U, 1, bound_layout, 5) ||
                                                memcmp(bound_layout, current_layout, sizeof(current_layout)))
                                                return 153;
                                            {
                                                uint8_t selection = ram[0x82d0fU];
                                                uint8_t frame = ram[0x82d11U];
                                                ram[0x82d0fU] = 3;
                                                if (nexus_v1_title_menu_layout_from_work_ram(dm,
                                                        (size_t)dm_size, ram, 0x100000U, 1,
                                                        bound_layout, 5) ||
                                                    memcmp(bound_layout, current_layout, sizeof(current_layout)))
                                                    return 157;
                                                ram[0x82d0fU] = selection;
                                                ram[0x82d11U] = 15;
                                                if (nexus_v1_title_menu_layout_from_work_ram(dm,
                                                        (size_t)dm_size, ram, 0x100000U, 1,
                                                        bound_layout, 5) ||
                                                    memcmp(bound_layout, current_layout, sizeof(current_layout)))
                                                    return 158;
                                                ram[0x82d11U] = frame;
                                            }
                                            source_display.display = NULL;
                                            source_display.vram = source_display.cram = source_display.registers = NULL;
                                            source_display.vram_size = source_display.cram_size =
                                                source_display.registers_size = 0;
                                            scene.display = &source_display;
                                            menu.source_menu_palettes = 1;
                                            menu.source_display_only = 1;
                                            menu.title_cg = title_cg;
                                            menu.title_cg_size = (size_t)title_cg_size;
                                            if (title_cg) {
                                                static uint8_t expected_scene[NEXUS_FB_W * NEXUS_FB_H * 4U];
                                                static uint8_t source_scene[sizeof(expected_scene)];
                                                Nexus_TitleScreen title_screen = {0};
                                                Nexus_V1_SceneCamera result_camera;
                                                Nexus_V1_SceneWindow result_window;
                                                title_screen.retail_menu_source_bytes = title;
                                                title_screen.retail_menu_source_size = (size_t)title_size;
                                                title_screen.retail_title_cg = title_cg;
                                                title_screen.retail_title_cg_size = (size_t)title_cg_size;
                                                scene.display = saved_display;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_title_present_rgba(NEXUS_V1_TITLE_PRESENTATION_SCENE,
                                                        &title_screen, &scene, &work, &camera,
                                                        camera.origin_translation, camera.angles, 0, 0,
                                                        dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                        &result_camera, &result_window, NULL,
                                                        expected_scene, sizeof(expected_scene))) return 217;
                                                scene.display = &source_display;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_title_present_rgba(NEXUS_V1_TITLE_PRESENTATION_SCENE,
                                                        &title_screen, &scene, &work, &camera,
                                                        camera.origin_translation, camera.angles, 0, 0,
                                                        dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                        &result_camera, &result_window, NULL,
                                                        source_scene, sizeof(source_scene)) ||
                                                    memcmp(source_scene, expected_scene, sizeof(source_scene)))
                                                    return 217;
                                            }
                                            {
                                                Nexus_V1_TitleMenuPublication publication;
                                                Nexus_V1_TitleSceneMenuInput previous = menu;
                                                static uint8_t published_ram[0x100000];
                                                unsigned id = 0, matches = 0;
                                                const uint8_t *packet = video + 0x1560U;
                                                size_t k;
                                                for (k = 0; k < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++k) {
                                                    unsigned candidate = 0x336U + (unsigned)k;
                                                    const uint8_t *d = ram + 0x4be44U + candidate * 10U;
                                                    if (!memcmp(d, packet + 8U, 4U) &&
                                                        !memcmp(d + 4U, packet + 4U, 4U)) {
                                                        id = candidate;
                                                        ++matches;
                                                    }
                                                }
                                                if (matches != 1 || id == current_layout[0].sprite_id)
                                                    return 193;
                                                /* Reconstruct only the marker index from the uniquely
                                                 * matched displayed command. This is a test fixture. */
                                                memcpy(published_ram, ram, sizeof(published_ram));
                                                published_ram[0x82d10U] = 0;
                                                published_ram[0x82d11U] = (uint8_t)(id - 0x336U);
                                                nexus_v1_title_menu_publication_init(&publication);
                                                if (!nexus_v1_title_menu_publication_capture(&publication,
                                                        dm, (size_t)dm_size, published_ram,
                                                        sizeof(published_ram), 1) ||
                                                    !nexus_v1_title_menu_publication_publish(&publication) ||
                                                    !nexus_v1_title_menu_publication_capture(&publication,
                                                        dm, (size_t)dm_size, ram, 0x100000U, 1)) return 194;
                                                menu.layout = NULL;
                                                menu.count = 0;
                                                menu.descriptors = NULL;
                                                menu.descriptor_size = 0;
                                                menu.descriptors_verified = 0;
                                                menu.vram_bus = NULL;
                                                menu.vram_size = 0;
                                                menu.publication = &publication;
                                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                    !nexus_v1_live_title_scene_render_menu(&pipeline_frame,
                                                        &scene, &work, &camera, camera.origin_translation,
                                                        camera.angles, 0, 0, dm, (size_t)dm_size, parent,
                                                        parent, live_nodes, 128, &live_camera, &live_window,
                                                        &menu, &live_receipt) ||
                                                    memcmp(pipeline_frame.rgba, reference_frame.rgba,
                                                        sizeof(pipeline_frame.rgba)) ||
                                                    memcmp(work.surface->words, reference.words,
                                                        sizeof(reference.words))) return 195;
                                                {
                                                    static uint8_t actual[ NEXUS_FB_W * NEXUS_FB_H * 4U ];
                                                    static uint8_t expected[sizeof(actual)];
                                                    Nexus_TitleScreen host_title = {0};
                                                    Nexus_V1_TitleHostBinding host = {0};
                                                    Nexus_V1_RetailTitleMenuState state = {0};
                                                    host_title.retail_menu_source_region =
                                                        NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
                                                    host.scene = &scene; host.workspace = &work;
                                                    host.camera = camera;
                                                    memcpy(host.position, camera.origin_translation,
                                                        sizeof(host.position));
                                                    memcpy(host.angles, camera.angles, sizeof(host.angles));
                                                    host.dm = dm; host.dm_size = (size_t)dm_size;
                                                    host.camera_parent = host.scene_parent = parent;
                                                    host.transforms = live_nodes; host.transform_capacity = 128;
                                                    host.menu = &menu;
                                                    state.menu_active = 1;
                                                    if (!nexus_v1_title_host_bind(&host_title, &host) ||
                                                        !nexus_v1_vdp2_scene_rgba_bytes(&reference_frame,
                                                            expected, sizeof(expected)) ||
                                                        !nexus_v1_retail_title_menu_render_native_rgba(
                                                            &host_title, &state, 0, actual, sizeof(actual)) ||
                                                        memcmp(actual, expected, sizeof(actual)) ||
                                                        !nexus_v1_title_host_bind(&host_title, NULL) ||
                                                        host_title.scene_binding) return 197;
                                                    {
                                                        static Nexus_V1_TitleSceneBinding verified_scene;
                                                        host.camera = camera;
                                                        state.marker_clock.frame = (uint16_t)(id - 0x336U);
                                                        if (!nexus_v1_title_host_bind_from_work_ram(
                                                                &host_title, &host, &verified_scene,
                                                                ram, 0x100000U, 1) ||
                                                            !nexus_v1_title_host_pose_from_work_ram(&host) ||
                                                            !nexus_v1_title_host_initial_pose(&host,
                                                                ((uint32_t)ram[0x4be2c] << 24) |
                                                                ((uint32_t)ram[0x4be2d] << 16) |
                                                                ((uint32_t)ram[0x4be2e] << 8) | ram[0x4be2f]) ||
                                                            memcmp(host.position, camera.origin_translation,
                                                                sizeof(host.position)) ||
                                                            memcmp(host.angles, camera.angles,
                                                                sizeof(host.angles)) ||
                                                            !nexus_v1_retail_title_menu_render_native_rgba(
                                                                &host_title, &state, 0, actual,
                                                                sizeof(actual)) ||
                                                            memcmp(actual, expected, sizeof(actual)))
                                                            return 201;
                                                        {
                                                            static uint8_t changed[sizeof(actual)];
                                                            Nexus_V1_TitleHostBinding saved_host = host;
                                                            Nexus_V1_TitleSceneRenderInput explicit_scene = *host.scene;
                                                            Nexus_V1_SceneCamera pose, next;
                                                            Nexus_V1_SceneWindow next_window;
                                                            Nexus_V1_TitleSceneMenuReceipt receipt;
                                                            Nexus_V1_TitleMenuPublication publication = {0};
                                                            Nexus_V1_TitleSceneMenuInput explicit_menu = *host.menu;
                                                            int32_t direction[3];
                                                            /* Change the live SH-2 light offset while keeping the pose.
                                                             * Compare the host with an explicitly bound source render. */
                                                            ram[0x494e4] ^= 0x10u;
                                                            if (!nexus_v1_live_scene_pose(&host.camera,
                                                                    host.position, host.angles, host.height_offset,
                                                                    host.vertical_step, &pose) ||
                                                                !nexus_v1_scene_light_title_direction(
                                                                    &verified_scene.state.light, host.angles[1],
                                                                    ram, 0x100000U, &pose, dm, (size_t)dm_size,
                                                                    parent, direction)) return 216;
                                                            explicit_scene.direction = direction;
                                                            explicit_menu.layout = NULL;
                                                            explicit_menu.count = 0;
                                                            explicit_menu.descriptors = NULL;
                                                            explicit_menu.descriptor_size = 0;
                                                            explicit_menu.descriptors_verified = 0;
                                                            explicit_menu.vram_bus = NULL;
                                                            explicit_menu.vram_size = 0;
                                                            explicit_menu.publication = &publication;
                                                            if (!nexus_v1_title_menu_publication_capture_selection(
                                                                    &publication, dm, (size_t)dm_size, ram, 0x100000U,
                                                                    1, (unsigned)state.selection,
                                                                    state.marker_clock.frame) ||
                                                                !nexus_v1_title_menu_publication_publish(&publication))
                                                                return 216;
                                                            if (!nexus_v1_scene_draw_queue_init(&queue,
                                                                    queue_heads, queue_tails, 512,
                                                                    queue_links, queued_faces, 8192)) return 216;
                                                            if (!nexus_v1_live_title_scene_render_menu(&pipeline_frame,
                                                                    &explicit_scene, &work, &host.camera, host.position,
                                                                    host.angles, host.height_offset, host.vertical_step,
                                                                    dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                                    &next, &next_window, &explicit_menu, &receipt)) return 216;
                                                            if (!nexus_v1_vdp2_scene_rgba_bytes(&pipeline_frame,
                                                                    changed, sizeof(changed))) return 216;
                                                            if (!nexus_v1_title_host_render_menu(&host_title,
                                                                    &state, actual, sizeof(actual)) ||
                                                                memcmp(actual, changed, sizeof(actual)) ||
                                                                !memcmp(actual, expected, sizeof(actual))) return 216;
                                                            host = saved_host;
                                                            ram[0x494e4] ^= 0x10u;
                                                        }
                                                        if (!nexus_v1_title_host_bind(&host_title, NULL)) return 201;
                                                        {
                                                            static uint8_t bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
                                                            static uint8_t bus[0x80000];
                                                            uint16_t flags[32];
                                                            Nexus_V1_TitleSceneRenderInput template = scene;
                                                            Nexus_V1_SceneVdp1RasterState raster_copy = *scene.raster;
                                                            Nexus_V1_SceneVdp1Bank bank_copy = *scene.bank;
                                                            Nexus_TitleScreen owned = host_title;
                                                            Nexus_V1_GameplayWorkspaceCapacity limits =
                                                                {8192, 8192, 8192, 512, 128};
                                                            struct Nexus_V1_TitleSession *previous;
                                                            memcpy(bus, bank_copy.vram_bus, sizeof(bus));
                                                            memcpy(flags, scene.grid_flags, sizeof(flags));
                                                            bank_copy.vram_bus = bus;
                                                            template.bank = &bank_copy;
                                                            template.grid_flags = flags;
                                                            raster_copy.source_palette_active = 0;
                                                            raster_copy.vram_verified = 0;
                                                            template.raster = &raster_copy;
                                                            owned.retail_menu_source_bytes = title;
                                                            owned.retail_menu_source_size = (size_t)title_size;
                                                            owned.retail_menu_nbg0_bitmap = bitmap;
                                                            owned.retail_title_cg = title_cg;
                                                            owned.retail_title_cg_size = (size_t)title_cg_size;
                                                            if (!nexus_v1_title_nbg0_build_bitmap(title,
                                                                    (size_t)title_size, bitmap, sizeof(bitmap)) ||
                                                                !nexus_v1_title_session_install(&owned, &template,
                                                                    ram, 0x100000U, 1, dm, (size_t)dm_size,
                                                                    parent, parent, &menu, &state, limits))
                                                                return 214;
                                                            memset(bus, 0, sizeof(bus));
                                                            memset(flags, 0, sizeof(flags));
                                                            previous = owned.owned_scene_session;
                                                            if (!previous || !owned.scene_binding ||
                                                                owned.scene_binding->scene->work_ram_high == ram ||
                                                                owned.scene_binding->scene->bank->vram_bus == bus ||
                                                                owned.scene_binding->scene->grid_flags == flags ||
                                                                nexus_v1_title_session_install(&owned, &scene,
                                                                    ram, 0x100000U, 0, dm, (size_t)dm_size,
                                                                    parent, parent, &menu, &state, limits) ||
                                                                owned.owned_scene_session != previous ||
                                                                !nexus_v1_retail_title_menu_render_native_rgba(
                                                                    &owned, &state, 0, actual, sizeof(actual)) ||
                                                                memcmp(actual, expected, sizeof(actual)))
                                                                return 215;
                                                            if (!nexus_v1_title_session_install(&owned, &scene,
                                                                    ram, 0x100000U, 1, dm, (size_t)dm_size,
                                                                    parent, parent, &menu, &state, limits) ||
                                                                !owned.owned_scene_session ||
                                                                !nexus_v1_retail_title_menu_render_native_rgba(
                                                                    &owned, &state, 0, actual, sizeof(actual)) ||
                                                                memcmp(actual, expected, sizeof(actual)))
                                                                return 216;
                                                            nexus_v1_title_session_clear(&owned);
                                                            if (owned.owned_scene_session || owned.scene_binding)
                                                                return 217;
                                                            {
                                                                Nexus_V1_TitleSceneHardware hw = {0};
                                                                hw.vdp1_vram = scene.bank->vram_bus;
                                                                hw.vdp1_vram_size = scene.bank->vram_size;
                                                                hw.raster = *scene.raster;
                                                                hw.menu_raster = *menu.raster;
                                                                hw.packet = *scene.packet;
                                                                hw.display = *scene.display;
                                                                hw.context_pmod = scene.candidates->bank.context_pmod;
                                                                hw.context_mode = scene.candidates->bank.context_mode;
                                                                hw.node_override = scene.candidates->node_override;
                                                                hw.flat_enabled = scene.candidates->flat_enabled;
                                                                hw.depth_mode = scene.depth_mode;
                                                                hw.backfaces_enabled = scene.backfaces_enabled;
                                                                hw.descending_buckets = scene.descending_buckets;
                                                                if (!nexus_v1_title_session_install_from_source(&owned,
                                                                        dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                                                                        ram, 0x100000U, 1, &hw, parent, parent,
                                                                        &state, limits) ||
                                                                    owned.scene_binding->scene->dgn == dgn ||
                                                                    owned.scene_binding->dm == dm)
                                                                    return 224;
                                                                previous = owned.owned_scene_session;
                                                                if (nexus_v1_title_session_install_from_source(&owned,
                                                                        dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                                                                        ram, 0x100000U, 0, &hw, parent, parent,
                                                                        &state, limits) ||
                                                                    owned.owned_scene_session != previous)
                                                                    return 225;
                                                                {
                                                                    uint8_t *initial = malloc(0x100000U);
                                                                    if (!initial) return 250;
                                                                    memcpy(initial, ram, 0x100000U);
                                                                    memset(initial + 0x970e0, 0x5a, 4);
                                                                    memset(initial + 0x970ec, 0x5a, 24);
                                                                    memset(initial + 0x4be38, 0x5a, 12);
                                                                    memset(initial + 0x97088, 0x5a, 18);
                                                                    memset(initial + 0x9709c, 0x5a, 4);
                                                                    if (nexus_v1_title_session_install_initial_from_source(
                                                                            &owned, dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                                                                            2, initial, 0x100000U, 1, &hw, parent, parent,
                                                                            &state, limits) ||
                                                                        owned.owned_scene_session != previous ||
                                                                        !nexus_v1_title_session_install_initial_from_source(
                                                                            &owned, dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                                                                            1, initial, 0x100000U, 1, &hw, parent, parent,
                                                                            &state, limits) || initial[0x970e0] != 0x5a ||
                                                                        !nexus_v1_retail_title_menu_render_native_rgba(
                                                                            &owned, &state, 0, actual, sizeof(actual)) ||
                                                                        memcmp(actual, expected, sizeof(actual))) return 251;
                                                                    free(initial);
                                                                    previous = owned.owned_scene_session;
                                                                }
                                                                {
                                                                    Nexus_V1_SceneTextureResources *built =
                                                                        nexus_v1_title_texture_build(dgn, (size_t)dgn_size,
                                                                            dm, (size_t)dm_size, ram, 0x100000U, 1);
                                                                    Nexus_V1_SceneBankCandidateState candidates = {0};
                                                                    Nexus_V1_SceneVdp1Bank bank;
                                                                    Nexus_V1_SceneVdp1RasterState raster = {0};
                                                                    const Nexus_V1_GridTextureFlags *flags;
                                                                    const Nexus_V1_LoaderBases *bases;
                                                                    Nexus_V1_TitleSceneHardware generated = hw;
                                                                    const char *bundle = getenv("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE");
                                                                    char register_path[4096];
                                                                    uint8_t *registers, *registers2;
                                                                    int register_size, register_size2, path_size;
                                                                    Nexus_V1_SceneVdp1RasterState derived, saved_raster;
                                                                    if (!bundle || !*bundle) return 258;
                                                                    path_size = snprintf(register_path, sizeof(register_path),
                                                                        "%s/vdp1-registers.bin", bundle);
                                                                    if (path_size < 0 || (size_t)path_size >= sizeof(register_path) ||
                                                                        !(registers = load(register_path, &register_size)) ||
                                                                        register_size < 4) return 258;
                                                                    path_size = snprintf(register_path, sizeof(register_path),
                                                                        "%s/vdp2-registers.bin", bundle);
                                                                    if (path_size < 0 || (size_t)path_size >= sizeof(register_path) ||
                                                                        !(registers2 = load(register_path, &register_size2)) ||
                                                                        register_size2 < 2) return 258;
                                                                    memset(&derived, 0x5a, sizeof(derived));
                                                                    saved_raster = derived;
                                                                    if (nexus_v1_title_raster_from_viewport(dm, (size_t)dm_size,
                                                                            &scene.candidates->bounds, 0x0007, 0, 0x8000,
                                                                            hw.raster.command_index, &derived) ||
                                                                        memcmp(&derived, &saved_raster, sizeof(derived)) ||
                                                                        !nexus_v1_title_raster_from_viewport(dm, (size_t)dm_size,
                                                                            &scene.candidates->bounds,
                                                                            (uint16_t)((registers[0] << 8) | registers[1]),
                                                                            (uint16_t)((registers[2] << 8) | registers[3]),
                                                                            (uint16_t)((registers2[0] << 8) | registers2[1]),
                                                                            hw.raster.command_index, &derived) ||
                                                                        derived.local_x != hw.raster.local_x ||
                                                                        derived.local_y != hw.raster.local_y ||
                                                                        derived.sys_clip_h != hw.raster.sys_clip_h ||
                                                                        derived.sys_clip_v != hw.raster.sys_clip_v) return 259;
                                                                    free(registers);
                                                                    free(registers2);
                                                                    derived.user_clip_verified = hw.raster.user_clip_verified;
                                                                    derived.user_clip_x0 = hw.raster.user_clip_x0;
                                                                    derived.user_clip_y0 = hw.raster.user_clip_y0;
                                                                    derived.user_clip_x1 = hw.raster.user_clip_x1;
                                                                    derived.user_clip_y1 = hw.raster.user_clip_y1;
                                                                    generated.raster = derived;
                                                                    if (!built || !nexus_v1_scene_texture_resources_bind(built,
                                                                            &candidates, &bank, &raster, &flags, &bases)) return 252;
                                                                    /* The initial installer rebuilds the bank when no VRAM is supplied. */
                                                                    generated.vdp1_vram = NULL;
                                                                    generated.vdp1_vram_size = 0;
                                                                    if (!verify_title_session_bootstrap(&owned,
                                                                            dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                                                                            ram, &generated, parent, &state, limits)) return 262;
                                                                    if (bank.vram_size != 0x80000U) return 255;
                                                                    if (!nexus_v1_title_session_install_initial_from_source(&owned,
                                                                            dgn, (size_t)dgn_size, dm, (size_t)dm_size, 1,
                                                                            ram, 0x100000U, 1, &generated, parent, parent,
                                                                            &state, limits)) return 253;
                                                                    nexus_v1_scene_texture_resources_destroy(built);
                                                                    {
                                                                        size_t descriptor = 0x4be44U +
                                                                            (size_t)scene.bank->first * 10U;
                                                                        ram[descriptor] ^= 1u;
                                                                        built = nexus_v1_title_texture_build(dgn, (size_t)dgn_size,
                                                                            dm, (size_t)dm_size, ram, 0x100000U, 1);
                                                                        ram[descriptor] ^= 1u;
                                                                        if (built) { nexus_v1_scene_texture_resources_destroy(built); return 256; }
                                                                    }
                                                                    if (!nexus_v1_retail_title_menu_render_native_rgba(
                                                                            &owned, &state, 0, actual, sizeof(actual)) ||
                                                                        memcmp(actual, expected, sizeof(actual))) return 254;
                                                                    previous = owned.owned_scene_session;
                                                                    if (nexus_v1_title_session_install_start_from_source(&owned,
                                                                            dgn, (size_t)dgn_size, dm, (size_t)dm_size, 1,
                                                                            ram, 0x100000U, 1, 0x060ff201u, &generated,
                                                                            parent, parent, &state, limits) ||
                                                                        owned.owned_scene_session != previous ||
                                                                        !nexus_v1_title_session_install_start_from_source(&owned,
                                                                            dgn, (size_t)dgn_size, dm, (size_t)dm_size, 1,
                                                                            ram, 0x100000U, 1, 0x060ff200u, &generated,
                                                                            parent, parent, &state, limits) ||
                                                                        !nexus_v1_retail_title_menu_render_native_rgba(
                                                                            &owned, &state, 0, actual, sizeof(actual))) return 260;
                                                                    {
                                                                        size_t changed = 0, visible = 0;
                                                                        for (size_t p = 0; p < sizeof(actual); p += 4) {
                                                                            changed += memcmp(actual + p, expected + p, 4) != 0;
                                                                            visible += (actual[p] | actual[p+1] | actual[p+2]) != 0;
                                                                        }
                                                                        if (!changed || !visible) return 261;
                                                                        printf("Source startup title: %zu visible pixels, %zu differ from established title\n",
                                                                            visible, changed);
                                                                    }
                                                                    if (!nexus_v1_title_session_install_initial_from_source(&owned,
                                                                            dgn, (size_t)dgn_size, dm, (size_t)dm_size, 1,
                                                                            ram, 0x100000U, 1, &generated,
                                                                            parent, parent, &state, limits)) return 260;
                                                                    previous = owned.owned_scene_session;
                                                                }
                                                                dgn[0] ^= 1u;
                                                                dm[0] ^= 1u;
                                                                {
                                                                    int rendered_owned =
                                                                        nexus_v1_retail_title_menu_render_native_rgba(
                                                                            &owned, &state, 0, actual, sizeof(actual));
                                                                    dgn[0] ^= 1u;
                                                                    dm[0] ^= 1u;
                                                                    if (!rendered_owned ||
                                                                        memcmp(actual, expected, sizeof(actual)))
                                                                        return 226;
                                                                }
                                                                if (nexus_v1_title_session_update_from_work_ram(
                                                                        &owned, ram, 0x100000U, 0, &state) ||
                                                                    owned.owned_scene_session != previous ||
                                                                    !nexus_v1_title_session_update_from_work_ram(
                                                                        &owned, ram, 0x100000U, 1, &state) ||
                                                                    !nexus_v1_retail_title_menu_render_native_rgba(
                                                                        &owned, &state, 0, actual, sizeof(actual)) ||
                                                                    memcmp(actual, expected, sizeof(actual)))
                                                                    return 227;
                                                                {
                                                                    const char *path = getenv("FIRESTAFF_NEXUS_TITLE_NEXT_WORK_RAM");
                                                                    if (path && *path) {
                                                                        int next_size = 0;
                                                                        uint8_t *next = load(path, &next_size);
                                                                        Nexus_TitleScreen reference = owned;
                                                                        reference.scene_binding = NULL;
                                                                        reference.owned_scene_session = NULL;
                                                                        if (!next || next_size != 0x100000U) return 228;
                                                                        if (!nexus_v1_title_session_update_from_work_ram(
                                                                                &owned, next, next_size, 1, &state)) {
                                                                            fprintf(stderr, "Next title RAM update rejected\n");
                                                                            return 229;
                                                                        }
                                                                        {
                                                                            const uint8_t *bound_ram = owned.scene_binding->scene->work_ram_high;
                                                                            next[0x9521b] ^= 8u;
                                                                            if (bound_ram == next ||
                                                                                nexus_v1_title_session_update_from_work_ram(
                                                                                    &owned, next, next_size, 1, &state) ||
                                                                                owned.scene_binding->scene->work_ram_high != bound_ram) {
                                                                                fprintf(stderr, "Changed title palette was admitted\n");
                                                                                return 230;
                                                                            }
                                                                            next[0x9521b] ^= 8u;
                                                                        }
                                                                        if (!nexus_v1_title_session_install_from_source(
                                                                                &reference, dgn, (size_t)dgn_size, dm, (size_t)dm_size,
                                                                                next, next_size, 1, &hw, parent, parent, &state, limits)) {
                                                                            fprintf(stderr, "Fresh next title RAM installation rejected\n");
                                                                            return 230;
                                                                        }
                                                                        if (
                                                                            !nexus_v1_retail_title_menu_render_native_rgba(
                                                                                &owned, &state, 0, actual, sizeof(actual)) ||
                                                                            !nexus_v1_retail_title_menu_render_native_rgba(
                                                                                &reference, &state, 0, expected, sizeof(expected)) ||
                                                                            memcmp(actual, expected, sizeof(actual)))
                                                                            return 228;
                                                                        nexus_v1_title_session_clear(&reference);
                                                                        free(next);
                                                                    }
                                                                }
                                                                nexus_v1_title_session_clear(&owned);
                                                                {
                                                                    const char *retail_dir = getenv("FIRESTAFF_NEXUS_RETAIL_DIRECTORY");
                                                                    if (retail_dir && *retail_dir) {
                                                                        Nexus_V1_Engine *engine = calloc(1, sizeof(*engine));
                                                                        if (!engine || strlen(retail_dir) >= sizeof(engine->data_dir))
                                                                            return 231;
                                                                        engine->source = NEXUS_SRC_EXTRACTED;
                                                                        strcpy(engine->data_dir, retail_dir);
                                                                        if (!nexus_v1_title_session_install_from_engine(&owned,
                                                                                engine, ram, 0x100000U, 1, &hw, parent,
                                                                                parent, &state, limits) ||
                                                                            !nexus_v1_retail_title_menu_render_native_rgba(
                                                                                &owned, &state, 0, actual, sizeof(actual)) ||
                                                                            memcmp(actual, expected, sizeof(actual)))
                                                                            return 232;
                                                                        {
                                                                            Nexus_V1_TitleSceneHardware generated = hw;
                                                                            struct Nexus_V1_TitleSession *prior = owned.owned_scene_session;
                                                                            generated.vdp1_vram = NULL;
                                                                            generated.vdp1_vram_size = 0;
                                                                            if (nexus_v1_title_session_install_initial_from_engine(
                                                                                    &owned, engine, 2, ram, 0x100000U, 1,
                                                                                    &generated, parent, parent, &state, limits) ||
                                                                                owned.owned_scene_session != prior ||
                                                                                !nexus_v1_title_session_install_initial_from_engine(
                                                                                    &owned, engine, 1, ram, 0x100000U, 1,
                                                                                    &generated, parent, parent, &state, limits) ||
                                                                                !nexus_v1_retail_title_menu_render_native_rgba(
                                                                                    &owned, &state, 0, actual, sizeof(actual)) ||
                                                                                memcmp(actual, expected, sizeof(actual))) return 257;
                                                                        }
                                                                        {
                                                                            const char *capture_dir =
                                                                                getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR");
                                                                            if (capture_dir && *capture_dir &&
                                                                                (!nexus_v1_title_capture_install(
                                                                                    &owned, engine, capture_dir) ||
                                                                                 !nexus_v1_retail_title_menu_render_native_rgba(
                                                                                    &owned, &state, 0, actual,
                                                                                    sizeof(actual)) ||
                                                                                 memcmp(actual, expected, sizeof(actual))))
                                                                                return 233;
                                                                        }
                                                                        nexus_v1_title_session_clear(&owned);
                                                                        free(engine->saturn_motion_dm);
                                                                        free(engine);
                                                                        puts("Engine retail source installs the title session");
                                                                    }
                                                                }
                                                            }
                                                            puts("Owned title session matches the captured menu");
                                                        }
                                                        {
                                                            const char *path = getenv("FIRESTAFF_NEXUS_TITLE_LOW_RAM");
                                                            if (path && *path) {
                                                                uint8_t low[12];
                                                                FILE *file = fopen(path, "rb");
                                                                int ok = file && fread(low, 1, sizeof(low), file) == sizeof(low);
                                                                if (file) fclose(file);
                                                            static Nexus_V1_TitleSceneBinding initial_scene, saved_scene;
                                                            Nexus_V1_TitleHostBinding initial_host = host;
                                                            Nexus_V1_TitleHostBinding saved_host = initial_host;
                                                            Nexus_TitleScreen initial_title = host_title;
                                                            uint8_t invalid[12];
                                                            if (!ok) return 213;
                                                            memset(&initial_scene, 0xa5, sizeof(initial_scene));
                                                            memcpy(&saved_scene, &initial_scene, sizeof(saved_scene));
                                                            memcpy(invalid, low, sizeof(invalid));
                                                            invalid[4] ^= 1;
                                                            if (nexus_v1_title_host_bind_initial_from_loader(
                                                                    &initial_title, &initial_host, &initial_scene,
                                                                    ram, 0x100000U, 1, invalid, sizeof(invalid), NULL, 0) ||
                                                                memcmp(&initial_host, &saved_host, sizeof(saved_host)) ||
                                                                memcmp(&initial_scene, &saved_scene, sizeof(saved_scene)) ||
                                                                initial_title.scene_binding != host_title.scene_binding ||
                                                                !nexus_v1_title_host_bind_initial_from_loader(
                                                                    &initial_title, &initial_host, &initial_scene,
                                                                    ram, 0x100000U, 1, low, sizeof(low), NULL, 0) ||
                                                                initial_title.scene_binding != &initial_host ||
                                                                initial_host.scene != &initial_scene.scene ||
                                                                initial_host.verified_scene != &initial_scene ||
                                                                memcmp(initial_host.position, camera.origin_translation,
                                                                    sizeof(initial_host.position)) ||
                                                                memcmp(initial_host.angles, camera.angles,
                                                                    sizeof(initial_host.angles))) return 215;
                                                                if (!ok ||
                                                                    !nexus_v1_title_host_initial_pose_from_loader(&host,
                                                                        low, sizeof(low), NULL, 0) ||
                                                                    memcmp(host.position, camera.origin_translation,
                                                                        sizeof(host.position)) ||
                                                                    memcmp(host.angles, camera.angles, sizeof(host.angles)))
                                                                    return 213;
                                                                loader_pose_verified = 1;
                                                            }
                                                        }
                                                        {
                                                            uint8_t gate = ram[0x6460fU];
                                                            int32_t position[3];
                                                            const Nexus_V1_TitleSceneRenderInput *bound = host.scene;
                                                            memcpy(position, host.position, sizeof(position));
                                                            if (nexus_v1_title_host_initial_pose(&host, 2) ||
                                                                memcmp(position, host.position, sizeof(position)))
                                                                return 211;
                                                            ram[0x64546U] ^= 1;
                                                            if (nexus_v1_title_host_initial_pose(&host, 1) ||
                                                                memcmp(position, host.position, sizeof(position)))
                                                                return 212;
                                                            ram[0x64546U] ^= 1;
                                                            host.scene = &scene;
                                                            if (nexus_v1_title_host_pose_from_work_ram(&host) ||
                                                                memcmp(position, host.position, sizeof(position)))
                                                                return 210;
                                                            host.scene = bound;
                                                            ram[0x6460fU] = 1;
                                                            if (nexus_v1_title_host_pose_from_work_ram(&host) ||
                                                                memcmp(position, host.position, sizeof(position)))
                                                                return 209;
                                                            ram[0x6460fU] = gate;
                                                        }
                                                        host.camera = camera;
                                                        host.native_menu = 1;
                                                        for (unsigned row = 0; row < 3; ++row)
                                                            for (unsigned frame = 0; frame < 15; ++frame) {
                                                                Nexus_V1_TitleMenuPublication p = {0};
                                                                if (!nexus_v1_title_menu_publication_capture_selection(
                                                                        &p, dm, (size_t)dm_size, ram,
                                                                        0x100000U, 1, row, frame) ||
                                                                    !nexus_v1_title_menu_publication_publish(&p))
                                                                    return 206;
                                                            }
                                                        state.selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
                                                        state.marker_clock.frame = (uint16_t)(id - 0x336U);
                                                        if (!nexus_v1_title_host_bind(&host_title, &host) ||
                                                            !nexus_v1_retail_title_menu_render_native_rgba(
                                                                &host_title, &state, 0, actual,
                                                                sizeof(actual)) ||
                                                            memcmp(actual, expected, sizeof(actual))) return 202;
                                                        state.selection = NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
                                                        if (!nexus_v1_retail_title_menu_render_native_rgba(
                                                                &host_title, &state, 0, actual,
                                                                sizeof(actual)) ||
                                                            !memcmp(actual, expected, sizeof(actual)) ||
                                                            !host.native_publication.has_display) return 203;
                                                        memcpy(expected, actual, sizeof(actual));
                                                        state.marker_clock.frame = 15;
                                                        if (nexus_v1_retail_title_menu_render_native_rgba(
                                                                &host_title, &state, 0, actual,
                                                                sizeof(actual)) ||
                                                            memcmp(actual, expected, sizeof(actual)) ||
                                                            !nexus_v1_title_host_bind(&host_title, NULL)) return 204;
                                                        host.native_menu = 0;
                                                        host.scene = &scene;
                                                        host.verified_scene = NULL;
                                                        if (!nexus_v1_vdp2_scene_rgba_bytes(
                                                                &reference_frame, expected,
                                                                sizeof(expected))) return 205;
                                                    }
                                                    {
                                                        static uint8_t bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
                                                        host_title.retail_menu_source_bytes = title;
                                                        host_title.retail_menu_source_size = (size_t)title_size;
                                                        host_title.retail_menu_nbg0_bitmap = bitmap;
                                                        if (!nexus_v1_title_nbg0_build_bitmap(title,
                                                                (size_t)title_size, bitmap, sizeof(bitmap)) ||
                                                            !nexus_v1_title_host_bind(&host_title, &host))
                                                            return 198;
                                                        host_title.retail_menu_layout_valid = 1;
                                                        scene.display = saved_display;
                                                        host.camera = camera;
                                                        if (!nexus_v1_title_host_render(&host_title,
                                                                NEXUS_V1_TITLE_PRESENTATION_SCENE,
                                                                expected, sizeof(expected)) ||
                                                            !nexus_v1_retail_title_prompt_sprite_overlay_rgba(
                                                                &host_title, expected, sizeof(expected)))
                                                            return 199;
                                                        host.camera = camera;
                                                        if (!nexus_v1_title_host_render(&host_title,
                                                                NEXUS_V1_TITLE_PRESENTATION_PROMPT,
                                                                actual, sizeof(actual)) ||
                                                            memcmp(actual, expected, sizeof(actual)))
                                                            return 200;
                                                        host.native_menu = 1;
                                                        nexus_v1_retail_title_menu_init(&state);
                                                        state.menu_active = 1;
                                                        state.configuration_active = 1;
                                                        host.camera = camera;
                                                        if (!nexus_v1_title_host_render_configuration(
                                                                &host_title, &state, expected, sizeof(expected)))
                                                            return 207;
                                                        {
                                                            const uint8_t *saved_cg = menu.title_cg;
                                                            size_t saved_size = menu.title_cg_size;
                                                            host_title.retail_title_cg = title_cg;
                                                            host_title.retail_title_cg_size = (size_t)title_cg_size;
                                                            menu.title_cg = NULL;
                                                            menu.title_cg_size = 0;
                                                            host.camera = camera;
                                                            if (!nexus_v1_title_host_render_configuration(
                                                                    &host_title, &state, actual, sizeof(actual)) ||
                                                                memcmp(actual, expected, sizeof(actual))) return 213;
                                                            menu.title_cg = saved_cg;
                                                            menu.title_cg_size = saved_size;
                                                            host_title.retail_title_cg = NULL;
                                                            host_title.retail_title_cg_size = 0;
                                                        }
                                                        host.camera = camera;
                                                        if (!nexus_v1_retail_title_menu_render_native_rgba(
                                                                &host_title, &state, 0, actual, sizeof(actual)) ||
                                                            memcmp(actual, expected, sizeof(actual)) ||
                                                            !nexus_v1_title_host_bind(&host_title, NULL))
                                                            return 208;
                                                        scene.display = &source_display;
                                                    }
                                                }
                                                {
                                                    uint8_t row = ram[0x82d0fU],
                                                            clock = ram[0x82d11U];
                                                    ram[0x82d0fU] = (uint8_t)((row + 1U) % 3U);
                                                    ram[0x82d11U] = (uint8_t)((clock + 1U) % 15U);
                                                    if (!nexus_v1_title_menu_publication_capture(
                                                            &publication, dm, (size_t)dm_size,
                                                            ram, 0x100000U, 1) ||
                                                        !nexus_v1_scene_draw_queue_init(&queue,
                                                            queue_heads, queue_tails, 512,
                                                            queue_links, queued_faces, 8192) ||
                                                        !nexus_v1_live_title_scene_render_menu(
                                                            &pipeline_frame, &scene, &work, &camera,
                                                            camera.origin_translation, camera.angles,
                                                            0, 0, dm, (size_t)dm_size, parent, parent,
                                                            live_nodes, 128, &live_camera, &live_window,
                                                            &menu, &live_receipt) ||
                                                        memcmp(pipeline_frame.rgba, reference_frame.rgba,
                                                            sizeof(pipeline_frame.rgba)) ||
                                                        !nexus_v1_title_menu_publication_publish(
                                                            &publication) ||
                                                        !nexus_v1_scene_draw_queue_init(&queue,
                                                            queue_heads, queue_tails, 512,
                                                            queue_links, queued_faces, 8192) ||
                                                        !nexus_v1_live_title_scene_render_menu(
                                                            &pipeline_frame, &scene, &work, &camera,
                                                            camera.origin_translation, camera.angles,
                                                            0, 0, dm, (size_t)dm_size, parent, parent,
                                                            live_nodes, 128, &live_camera, &live_window,
                                                            &menu, &live_receipt) ||
                                                        !memcmp(pipeline_frame.rgba, reference_frame.rgba,
                                                            sizeof(pipeline_frame.rgba))) return 196;
                                                    ram[0x82d0fU] = row;
                                                    ram[0x82d11U] = clock;
                                                }
                                                printf("Published source title: 71680/71680 RGBA and VDP1 words match\n");
                                                menu = previous;
                                            }
                                            menu.layout = current_layout;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_live_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &camera, camera.origin_translation, camera.angles,
                                                    0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                    &live_camera, &live_window, &menu, &live_receipt))
                                                return 154;
                                            current_frame = pipeline_frame;
                                            menu.layout = NULL;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_live_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &camera, camera.origin_translation, camera.angles,
                                                    0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                    &live_camera, &live_window, &menu, &live_receipt) ||
                                                memcmp(&pipeline_frame, &current_frame, sizeof(current_frame)))
                                                return 155;
                                            menu.layout = saved_layout;
                                            scene.display = saved_display;
                                            menu.source_menu_palettes = 0;
                                            menu.source_display_only = 0;
                                            menu.title_cg = NULL;
                                            menu.title_cg_size = 0;
                                            if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                                    queue_tails, 512, queue_links, queued_faces, 8192) ||
                                                !nexus_v1_live_title_scene_render_menu(&pipeline_frame, &scene,
                                                    &work, &camera, camera.origin_translation, camera.angles,
                                                    0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                                    &live_camera, &live_window, &menu, &live_receipt) ||
                                                memcmp(&pipeline_frame, &static_frame, sizeof(static_frame)))
                                                return 156;
                                        }
                                    }
                                    bank_state.flat_enabled = 0;
                                    for (j = 0; j < NEXUS_FB_W * NEXUS_FB_H; ++j) {
                                        matching += pipeline_frame.rgba[j] == reference_frame.rgba[j];
                                        if (work.surface->command_owner[j] >= 50000 &&
                                            work.surface->command_owner[j] < 50005) {
                                            ++owned;
                                            if (work.surface->words[j] != reference.words[j]) return 109;
                                        }
                                    }
                                    {
                                        size_t word_matches = 0;
                                        for (j = 0; j < NEXUS_FB_W * NEXUS_FB_H; ++j)
                                            word_matches += work.surface->words[j] == reference.words[j];
                                        printf("Title VDP1: %zu / %u words match\n", word_matches,
                                               NEXUS_FB_W * NEXUS_FB_H);
                                        if (word_matches != NEXUS_FB_W * NEXUS_FB_H) return 113;
                                    }
                                    printf("Title scene with menu: %zu display matches, %zu menu words\n", matching, owned);
                                    {
                                        size_t flat_count = 0;
                                        for (j = 0; j < queue.count; ++j) flat_count += queue.faces[j].flat != 0;
                                        if (queue.count != 160 || flat_count != 28) return 111;
                                    }
                                    if (owned != 1451 || matching != NEXUS_FB_W * NEXUS_FB_H) return 110;
                                    free(title_cg); free(title); free(video);
                                    pipeline_frame = saved;
                                }
                            }
                            before = rendered;
                            /* A populated queue cannot be reused without initialization. */
                            if (nexus_v1_title_scene_render(&pipeline_frame, &scene, &work, &rendered) ||
                                memcmp(&rendered, &before, sizeof(before)) ||
                                memcmp(&pipeline_frame, &saved, sizeof(saved))) return 60;
                            {
                                static Nexus_V1_TitleSceneTransform live_nodes[128];
                                Nexus_V1_SceneCamera live_camera;
                                Nexus_V1_SceneWindow live_window;
                                memset(a.camera, 0, sizeof(a.camera));
                                memset(a.screen, 0, sizeof(a.screen));
                                if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                        queue_tails, 512, queue_links, queued_faces, 8192) ||
                                    !nexus_v1_live_title_scene_render(&pipeline_frame, &scene,
                                        &work, &camera, camera.origin_translation, camera.angles,
                                        0, 0, dm, (size_t)dm_size, parent, parent, live_nodes, 128,
                                        &live_camera, &live_window, &rendered) ||
                                    rendered.queued != 132 ||
                                    memcmp(&pipeline_frame, &saved, sizeof(saved)) ||
                                    memcmp(live_nodes, transformed, count * sizeof(*live_nodes)) ||
                                    live_window.x != window.x || live_window.z != window.z)
                                    return 64;
                                /* Exercise a different source window using the
                                 * same authenticated entity pose and DGN. */
                                {
                                    static Nexus_V1_TitleSceneTransform direct[128];
                                    size_t live_count = 0, direct_count = 0;
                                    if (!nexus_v1_scene_live_transforms(dgn,
                                            (size_t)dgn_size, 0, &camera,
                                            camera.origin_translation, camera.angles,
                                            0, 0, dm, (size_t)dm_size, parent, parent,
                                            &live_camera, &live_window, live_nodes, 128,
                                            &live_count) ||
                                        live_window.width != 1 || live_window.height != 1 ||
                                        !nexus_v1_title_scene_transforms(dgn, (size_t)dgn_size,
                                            (int32_t)live_window.x, (int32_t)live_window.z, 0,
                                            &live_camera, dm, (size_t)dm_size, parent, parent,
                                            direct, 128, &direct_count) ||
                                        live_count != direct_count ||
                                        memcmp(live_nodes, direct, live_count * sizeof(*direct)))
                                        return 67;
                                }
                                {
                                    int32_t invalid[3] = {-1, 0, 0};
                                    Nexus_V1_SceneCamera old_camera = live_camera;
                                    Nexus_V1_SceneWindow old_window = live_window;
                                    Nexus_V1_TitleSceneRenderReceipt old_receipt = rendered;
                                    if (!nexus_v1_scene_draw_queue_init(&queue, queue_heads,
                                            queue_tails, 512, queue_links, queued_faces, 8192) ||
                                        nexus_v1_live_title_scene_render(&pipeline_frame, &scene,
                                            &work, &camera, invalid, camera.angles, 0, 0, dm,
                                            (size_t)dm_size, parent, parent, live_nodes, 128,
                                            &live_camera, &live_window, &rendered) ||
                                        memcmp(&live_camera, &old_camera, sizeof(old_camera)) ||
                                        memcmp(&live_window, &old_window, sizeof(old_window)) ||
                                        memcmp(&rendered, &old_receipt, sizeof(old_receipt)) ||
                                        memcmp(&pipeline_frame, &saved, sizeof(saved))) return 65;
                                }
                            }
                        }
                    }
                    if (!dump_frame(getenv("FIRESTAFF_NEXUS_SCENE_DEBUG_PPM"), &frame) ||
                        !dump_frame(getenv("FIRESTAFF_NEXUS_REFERENCE_DEBUG_PPM"),
                                    &reference_frame)) return 53;
                }
                free(registers); free(colour); free(video);
            }
        }
    }
    if (getenv("FIRESTAFF_NEXUS_TITLE_LOW_RAM") &&
        *getenv("FIRESTAFF_NEXUS_TITLE_LOW_RAM") && !loader_pose_verified) return 214;
    if (getenv("FIRESTAFF_NEXUS_SCENE_STATE_CAPTURE_DIR") && !scene_update_tested) return 238;
    if (getenv("FIRESTAFF_NEXUS_PROCEDURAL_CAPTURE_DIR") && !procedural_capture_tested) return 244;
    if (getenv("FIRESTAFF_NEXUS_SCENE_NEXT_WORK_RAM") && !moved_scene_update_tested) return 239;
    if (getenv("FIRESTAFF_NEXUS_SCENE_DISPLAY_CAPTURE_DIR") && !display_update_tested) return 247;
    if (getenv("FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR") && !launcher_capture_tested) return 255;
    nexus_v1_scene_texture_resources_destroy(texture_resources);
    free(ram); free(dgn); free(dm);
    printf("PASS: %zu source graph nodes and %zu bank candidates match reference\n", projected, candidate_total);
    printf("Raster comparisons: %d indexed, %d direct; %zu depth-queued faces\n",
           indexed_verified, direct_verified, queued);
    return projected == 59 && raster_verified >= 8 && indexed_verified >= 4 &&
           queued > 0 && batch_verified ? 0 : 9;
}
