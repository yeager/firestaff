#include "nexus_v1_hud_leader_marker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_MENU_BPK_FILE");
    Nexus_V1_HudLeaderMarker marker, unchanged;
    uint8_t menu[89060], frame[320 * 224 * 4], before[sizeof(frame)];
    FILE *f;
    size_t i, n, drawn, expected_drawn;
    int slot;
    if (!path || !(f = fopen(path, "rb"))) return 77;
    n = fread(menu, 1, sizeof(menu), f);
    CHECK((n == 89060 || n == 87684 || n == 87820) && fgetc(f) == EOF);
    expected_drawn = n == 87820 ? 302 : 431;
    fclose(f);
    memset(&marker, 0x55, sizeof(marker));
    unchanged = marker;
    CHECK(!nexus_v1_hud_leader_marker_load(menu, n, 0, &marker));
    CHECK(!memcmp(&marker, &unchanged, sizeof(marker)));
    menu[100] ^= 1;
    CHECK(!nexus_v1_hud_leader_marker_load(menu, n, 1, &marker));
    CHECK(!memcmp(&marker, &unchanged, sizeof(marker)));
    menu[100] ^= 1;
    CHECK(nexus_v1_hud_leader_marker_load(menu, n, 1, &marker));
    CHECK(marker.valid);
    memset(frame, 0x55, sizeof(frame));
    memcpy(before, frame, sizeof(frame));
    CHECK(!nexus_v1_hud_leader_marker_composite(&marker, 4, frame, sizeof(frame), 320, 224));
    CHECK(!nexus_v1_hud_leader_marker_composite(&marker, 0, frame, sizeof(frame)-1, 320, 224));
    CHECK(!memcmp(frame, before, sizeof(frame)));
    for (slot = 0; slot < 4; ++slot) {
        memset(frame, 0x55, sizeof(frame));
        CHECK(nexus_v1_hud_leader_marker_composite(&marker, slot, frame, sizeof(frame), 320, 224));
        drawn = 0;
        for (i = 0; i < sizeof(frame) / 4; ++i) {
            size_t x = i % 320, y = i / 320, left = 64 + 64 * (size_t)slot;
            uint8_t index = 0;
            if (x >= left && x < left + 16 && y >= 4 && y < 45)
                index = marker.pixels[(y - 4) * 16 + x - left];
            if (index) {
                uint16_t w = marker.palette[index];
                CHECK(frame[i*4] == ((w & 31) << 3));
                CHECK(frame[i*4+1] == (((w >> 5) & 31) << 3));
                CHECK(frame[i*4+2] == (((w >> 10) & 31) << 3));
                CHECK(frame[i*4+3] == 255);
                ++drawn;
            } else CHECK(!memcmp(frame + i*4, before + i*4, 4));
        }
        CHECK(drawn == expected_drawn);
    }
    puts("PASS retail Nexus leader marker, four slots");
    return 0;
}
