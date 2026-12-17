#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_graphics_dat.h"

int main(void)
{
    const size_t header = 4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 8u;
    const unsigned int samples = 2000u, record = samples + 2u, index = 673u;
    size_t size = header + record;
    if (size < CSB_FMTOWNS_GRAPHICS_MIN_SIZE) size = CSB_FMTOWNS_GRAPHICS_MIN_SIZE;
    uint8_t *graphics = calloc(size, 1);
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    int failures = 0;
    if (!graphics || !s || !p) return 2;
    graphics[0] = 1u; graphics[1] = 0x80u;
    graphics[2] = (uint8_t)CSB_FMTOWNS_GRAPHICS_ITEM_COUNT;
    graphics[3] = (uint8_t)(CSB_FMTOWNS_GRAPHICS_ITEM_COUNT >> 8);
    graphics[4u + index * 2u] = (uint8_t)record;
    graphics[5u + index * 2u] = (uint8_t)(record >> 8);
    graphics[4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u + index * 2u] = (uint8_t)record;
    graphics[5u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u + index * 2u] = (uint8_t)(record >> 8);
    graphics[header] = (uint8_t)(samples >> 8);
    graphics[header + 1u] = (uint8_t)samples;
    memset(graphics + header + 2u, 42, samples);
    p->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    strcpy(p->graphics_path, "synthetic");
    p->fmtowns_graphics_bytes = graphics;
    p->fmtowns_graphics_size = size;
    s->active = 1;
    s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    s->csbBootProfile = p;
    s->csbStartupExpectedPackageIdentity = 1;
    s->csbState.startup_entrance_active = 1;
    s->csbState.startup_entrance_opening_active = 1;
    s->csbState.startup_entrance_opening_delay_ticks = 20;
    s->audioState.initialized = 1;
    s->audioState.sfxVolume = 100;
    unsigned int count = 0, finished = 0;
    for (unsigned int host = 1; host <= 140; ++host) {
        s->audioState.csbFmtownsRuntimeSoundHash = 0;
        (void)M11_GameView_AdvanceIdleTick(s);
        if (s->audioState.csbFmtownsRuntimeSoundHash) {
            unsigned int source_tick = count == 0 ? 20u : count == 1 ? 62u : 104u;
            unsigned int expected_host = (source_tick * 16632u + 15999u) / 16000u;
            if (count >= 3 || host != expected_host ||
                s->audioState.csbFmtownsRuntimeSoundByteCount != (int)samples ||
                s->audioState.csbFmtownsRuntimeSoundSourceVolume != 127) ++failures;
            ++count;
        }
        if (!s->csbState.startup_entrance_opening_active) {
            finished = host;
            break;
        }
    }
    if (count != 3 || finished != 132u) ++failures;
    fprintf(stderr, "F31 rattle count %u, handoff host %u, failures %d\n",
            count, finished, failures);
    M11_Audio_Shutdown(&s->audioState);
    free(p); free(s); free(graphics);
    return failures ? 1 : 0;
}
