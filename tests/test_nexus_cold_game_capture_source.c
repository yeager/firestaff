#include "nexus_v1_gameplay_capture_source.h"
#include "nexus_v1_engine.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *directory = getenv("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR");
    Nexus_V1_GameplayCaptureSource *source;
    Nexus_V1_GameplayCaptureProfile profile;
    Nexus_V1_GameplaySessionSeed seed;
    Nexus_V1_Engine *engine;
    const uint8_t *ram = NULL;
    size_t size = 0;
    int ok = 0;
    if (!directory || !*directory) return 77;
    source = nexus_v1_gameplay_capture_source_open(directory);
    if (!source) {
        fputs("Cold-boot capture source rejected verified inputs\n", stderr);
        return 1;
    }
    engine = calloc(1, sizeof(*engine));
    if (!engine) goto done;
    if (nexus_v1_gameplay_capture_source_provide(engine, source, &profile, &seed, &ram, &size))
        goto done;
    engine->level_loaded = 1;
    engine->game.current_level = NEXUS_V1_FIRST_PLAYABLE_LEVEL;
    engine->game.saturn_live_pose_bound = 1;
    if (!nexus_v1_gameplay_capture_source_provide(engine, source, &profile, &seed, &ram, &size) ||
        !ram || size != 0x100000U || !profile.hud || profile.hud->display_panels_present ||
        !profile.reallocate_texture_bank || !profile.display || !profile.display->display_state_verified ||
        !seed.scene_state_verified || seed.vram_size != 0x80000U ||
        !seed.level_header || seed.level_header_size != 10U) goto done;
    engine->game.current_level = NEXUS_V1_FIRST_PLAYABLE_LEVEL + 1;
    if (nexus_v1_gameplay_capture_source_provide(engine, source, &profile, &seed, &ram, &size))
        goto done;
    puts("PASS: verified cold-boot gameplay source with empty party panels");
    ok = 1;
done:
    free(engine);
    nexus_v1_gameplay_capture_source_close(source);
    return ok ? 0 : 1;
}
