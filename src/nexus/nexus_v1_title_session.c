#include "nexus_v1_title_session.h"
#include "nexus_v1_title_texture_restore.h"

#include <stdlib.h>
#include <string.h>

struct Nexus_V1_TitleSession {
    Nexus_V1_TitleHostBinding host;
    Nexus_V1_TitleSceneBinding scene;
    Nexus_V1_TitleSceneMenuInput menu;
    Nexus_V1_SceneBankCandidateState candidates;
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster;
    Nexus_V1_SceneVdp1PacketState packet;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_SceneVdp1WordSurface display_surface;
    Nexus_V1_SceneTextureResources *textures;
    uint8_t display_vram[0x80000], display_cram[0x1000], registers[0x120];
    Nexus_V1_GameplayWorkspace *workspace;
    uint8_t *ram;
    int32_t camera_parent[12], scene_parent[12];
};

static void title_session_destroy(struct Nexus_V1_TitleSession *session)
{
    if (!session) return;
    nexus_v1_gameplay_workspace_destroy(session->workspace);
    nexus_v1_scene_texture_resources_destroy(session->textures);
    free(session->ram);
    free(session);
}

void nexus_v1_title_session_clear(Nexus_TitleScreen *title)
{
    struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session)) return;
    if (title->scene_binding == &session->host) title->scene_binding = NULL;
    title->owned_scene_session = NULL;
    title_session_destroy(session);
}

/* Restore source-owned textures and copy the remaining hardware inputs. */
static int title_session_copy_scene(struct Nexus_V1_TitleSession *s,
    const Nexus_V1_TitleSceneRenderInput *source, Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, const uint8_t *dm, size_t dm_size)
{
    const Nexus_V1_GridTextureFlags *flags;
    const Nexus_V1_LoaderBases *bases;
    size_t i;
    if (!source->bank || !source->raster || !source->packet || !source->display ||
        !source->candidates || !source->grid_flags || !source->bank->vram_bus ||
        source->bank->vram_size != 0x80000u || !source->raster->vram_le ||
        source->raster->vram_size != 0x80000) return 0;
    for (i = 0; i < 0x80000u; i += 2)
        if (source->raster->vram_le[i] != source->bank->vram_bus[i + 1] ||
            source->raster->vram_le[i + 1] != source->bank->vram_bus[i]) return 0;
    s->textures = nexus_v1_title_texture_restore(source->dgn, (size_t)source->dgn_size,
        dm, dm_size, ram, ram_size, 1, source->bank->vram_bus, source->bank->vram_size);
    if (!s->textures) return 0;
    s->candidates = *source->candidates;
    s->raster = *source->raster;
    if (!nexus_v1_scene_texture_resources_bind(s->textures, &s->candidates,
            &s->bank, &s->raster, &flags, &bases) ||
        s->bank.first != source->bank->first || s->bank.count != source->bank->count ||
        s->bank.palette_vram_base != source->bank->palette_vram_base ||
        memcmp(flags->flags, source->grid_flags, sizeof(flags->flags))) return 0;
    s->packet = *source->packet;
    s->display = *source->display;
    if (s->display.display) {
        memcpy(&s->display_surface, s->display.display, sizeof(s->display_surface));
        s->display.display = &s->display_surface;
    }
    if (s->display.vram) {
        if (s->display.vram_size != sizeof(s->display_vram)) return 0;
        memcpy(s->display_vram, s->display.vram, sizeof(s->display_vram));
        s->display.vram = s->display_vram;
    }
    if (s->display.cram) {
        if (s->display.cram_size != sizeof(s->display_cram)) return 0;
        memcpy(s->display_cram, s->display.cram, sizeof(s->display_cram));
        s->display.cram = s->display_cram;
    }
    if (s->display.registers) {
        if (s->display.registers_size < sizeof(s->registers)) return 0;
        memcpy(s->registers, s->display.registers, sizeof(s->registers));
        s->display.registers = s->registers;
        s->display.registers_size = sizeof(s->registers);
    }
    *scene = *source;
    scene->candidates = &s->candidates;
    scene->bank = &s->bank;
    scene->raster = &s->raster;
    scene->packet = &s->packet;
    scene->display = &s->display;
    scene->grid_flags = flags->flags;
    return 1;
}

int nexus_v1_title_session_install(Nexus_TitleScreen *title,
    const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_TitleSceneMenuInput *menu,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_TitleScreen staged;
    Nexus_V1_TitleSceneRenderInput owned_scene;
    Nexus_V1_TitleHostBinding initial_host;
    uint8_t *frame = NULL;
    int ok = 0;
    if (!title || !scene || !ram || ram_size != 0x100000u || !verified ||
        !dm || !camera_parent || !scene_parent || !menu ||
        !menu->source_display_only || !state ||
        (title->scene_binding && (!title->owned_scene_session ||
            title->scene_binding != &title->owned_scene_session->host))) return 0;
    session = calloc(1, sizeof(*session));
    if (!session) return 0;
    session->ram = malloc(ram_size);
    session->workspace = nexus_v1_gameplay_workspace_create(capacity);
    frame = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 4u);
    if (!session->ram || !session->workspace || !frame) goto done;
    memcpy(session->ram, ram, ram_size);
    memcpy(session->camera_parent, camera_parent, sizeof(session->camera_parent));
    memcpy(session->scene_parent, scene_parent, sizeof(session->scene_parent));
    session->menu = *menu;
    session->menu.publication = NULL;
    if (!title_session_copy_scene(session, scene, &owned_scene,
            session->ram, ram_size, dm, dm_size)) goto done;
    session->host.scene = &owned_scene;
    session->host.workspace = nexus_v1_gameplay_workspace_render(session->workspace);
    session->host.workspace->clear_projection_per_node = 0;
    session->host.workspace->clear_projection_per_frame = 1;
    session->host.dm = dm;
    session->host.dm_size = dm_size;
    session->host.camera_parent = session->camera_parent;
    session->host.scene_parent = session->scene_parent;
    session->host.transforms = nexus_v1_gameplay_workspace_nodes(session->workspace,
        &session->host.transform_capacity);
    session->host.menu = &session->menu;
    staged = *title;
    if (!nexus_v1_title_host_bind_from_work_ram(&staged, &session->host,
            &session->scene, session->ram, ram_size, verified) ||
        !nexus_v1_title_host_pose_from_work_ram(&session->host)) goto done;
    initial_host = session->host;
    if (!nexus_v1_title_host_render_menu(&staged, state, frame,
            (size_t)NEXUS_FB_W * NEXUS_FB_H * 4u)) goto done;
    /* Validation must not consume the first source pose or publication. */
    session->host = initial_host;
    nexus_v1_title_session_clear(title);
    title->owned_scene_session = session;
    title->scene_binding = &session->host;
    ok = 1;
done:
    free(frame);
    if (!ok) title_session_destroy(session);
    return ok;
}
