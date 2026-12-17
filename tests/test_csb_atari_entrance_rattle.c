#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"

int main(void)
{
    /* Synthetic uncompressed item 535. No original media is required. */
    const char *path = "csb_atari_entrance_rattle_fixture.dat";
    unsigned char fixture[2 + 536 * 4 + 4] = {0};
    M11_GameViewState *s = calloc(1, sizeof(*s));
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    int failures = 0, cues = 0;
    FILE *f;
    if (!s || !p) return 2;
    fixture[0] = 2; fixture[1] = 24; /* 536 items */
    fixture[2 + 535 * 2 + 1] = 4;
    fixture[2 + 536 * 2 + 535 * 2 + 1] = 4;
    fixture[sizeof(fixture)-4] = 0;
    fixture[sizeof(fixture)-3] = 4;
    fixture[sizeof(fixture)-2] = 0x12;
    fixture[sizeof(fixture)-1] = 0x34;
    f = fopen(path, "wb");
    if (!f || fwrite(fixture, 1, sizeof(fixture), f) != sizeof(fixture)) return 3;
    fclose(f);
    for (int edition = 0; edition < 2; ++edition) {
        memset(s, 0, sizeof(*s));
        p->variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        strcpy(p->graphics_path, path);
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->csbStartupExpectedPackageIdentity = 1;
        s->csbState.startup_entrance_active = 1;
        s->csbState.startup_entrance_opening_active = 1;
        s->csbState.startup_entrance_opening_delay_ticks = 20;
        s->audioState.initialized = 1;
        for (int tick = 1; tick <= 51; ++tick) {
            int expected = tick >= 20 && tick <= 50 && (tick - 20) % 3 == 0;
            s->audioState.csbAtariStSoundAccepted = 0;
            (void)M11_GameView_AdvanceIdleTick(s);
            if (!!s->audioState.csbAtariStSoundAccepted != expected) ++failures;
            if (s->audioState.csbAtariStSoundAccepted) {
                ++cues;
                if (s->audioState.csbAtariStSoundPeriod != 145 ||
                    s->audioState.csbAtariStSoundSourceVolume != 1) ++failures;
            }
        }
        M11_Audio_Shutdown(&s->audioState);
    }
    remove(path);
    fprintf(stderr, "Atari entrance rattle cues %d, failures %d\n", cues, failures);
    free(p); free(s);
    return failures != 0 || cues != 22;
}
