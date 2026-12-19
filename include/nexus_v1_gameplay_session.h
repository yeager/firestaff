#ifndef NEXUS_V1_GAMEPLAY_SESSION_H
#define NEXUS_V1_GAMEPLAY_SESSION_H

#include "nexus_v1_gameplay_workspace.h"
#include "nexus_v1_viewport.h"

typedef struct Nexus_V1_GameplaySession Nexus_V1_GameplaySession;

/* Bind the engine's authenticated STABG panels and MENU.BPK leader marker.
 * The caller supplies the remaining display and placement state. The asset
 * pointers remain owned by the engine. Failure leaves the input unchanged. */
int nexus_v1_engine_hud_bind_resources(Nexus_V1_Engine *engine,
    Nexus_V1_HudSceneInput *hud);

/* The caller binds the display, packet, HUD and allocator state to the same
 * live scene. Referenced display resources must outlive the session. The
 * allocator seed and header are copied during installation. */
typedef struct {
    const uint8_t *vram, *level_header;
    size_t vram_size, level_header_size;
    uint32_t allocator_head, palette_base;
    int scene_state_verified;
    Nexus_V1_GameplayWorkspaceCapacity capacity;
} Nexus_V1_GameplaySessionSeed;

/* Install a source-bound scene on the engine viewport. The scene template
 * must reference the engine's authenticated current level. Failure preserves
 * the previous session and viewport binding. The first frame is rendered before
 * publication. Workspace and texture resources
 * are owned by the engine until clear, level replacement or shutdown. */
int nexus_v1_gameplay_session_install(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source,
    const Nexus_V1_GameplaySessionSeed *seed);
void nexus_v1_gameplay_session_clear(Nexus_V1_Engine *engine);

#endif
