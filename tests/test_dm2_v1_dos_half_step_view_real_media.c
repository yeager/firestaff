/* DOS SKSAVE0: while a step waits, the view is the middle 182 by 110 points
 * of the scene drawn over the whole 224 by 136 (SKULLWIN/c_gfx_main.cpp:
 * 254-281, c_move.cpp:264-301). Thirteen points become sixteen, so columns
 * 3, 9 and 14 of each sixteen repeat the column before them. */

#include "dm2_modern_tap.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WIDTH = 320, HEIGHT = 200, VIEW_W = 224, VIEW_H = 136, VIEW_Y = 40 };

static int draw(uint8_t *page)
{
    memset(page, 0, WIDTH * HEIGHT);
    return dm2_v1_runtime_render_frame(dm2_v1_runtime_get_party_dir(),
        dm2_v1_runtime_get_party_x(), dm2_v1_runtime_get_party_y(), page,
        WIDTH, WIDTH, HEIGHT) == 0;
}

static int is_stretched(const uint8_t *page)
{
    static const int again[3] = { 3, 9, 14 };
    for (int y = VIEW_Y; y < VIEW_Y + VIEW_H; ++y)
        for (int x = 0; x < VIEW_W; x += 16)
            for (int i = 0; i < 3; ++i)
                if (page[y * WIDTH + x + again[i]] !=
                    page[y * WIDTH + x + again[i] - 1]) return 0;
    return 1;
}

int main(void)
{
    static uint8_t before[WIDTH * HEIGHT], ahead[WIDTH * HEIGHT],
        back[WIDTH * HEIGHT], page[WIDTH * HEIGHT];
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE0_BAK");
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    DM2_V1_BootStartupLaunch launch;
    int ok = 0;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)

    if (!file || !save) {
        if (file) fclose(file);
        puts("SKIP: local original DOS archive and SKSAVE0 are required");
        return 77;
    }
    fclose(file);
    memset(&launch, 0, sizeof(launch));
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile, "DOS launch");
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "SKSAVE0 resume");

    for (int side = 0; side < 4; side += 2) {
        uint8_t *half = side ? back : ahead;
        int ticks = 0;
        dm2_v1_runtime_set_position(11, 9, 9, 1);
        for (int i = 0; i < 32 && !dm2_v1_runtime_can_move(); ++i)
            dm2_v1_runtime_tick();
        dm2_v1_runtime_set_position(11, 9, 9, 1);
        REQUIRE(draw(before) && !is_stretched(before), "whole view");
        REQUIRE(dm2_v1_runtime_step((1 + side) & 3) == 0, "start a step");
        REQUIRE(dm2_v1_runtime_get_party_x() == 9, "the step waits");
        REQUIRE(draw(half) && is_stretched(half), "stretched view");
        dm2_modern_tap_arm(1);
        REQUIRE(draw(page) && !is_stretched(page),
                "Modern mode keeps the whole view");
        dm2_modern_tap_arm(0);
        while (dm2_v1_runtime_get_party_x() == 9 && ticks++ < 16)
            dm2_v1_runtime_tick();
        REQUIRE(dm2_v1_runtime_get_party_x() == (side ? 8 : 10),
                "the step is taken");
        /* The tick that takes the step still shows the half step
         * (SKULLWIN startend.cpp:812-838). */
        REQUIRE(draw(page) && is_stretched(page), "the last stretched view");
        dm2_v1_runtime_tick();
        REQUIRE(draw(page) && !is_stretched(page), "whole view again");
    }
    REQUIRE(memcmp(ahead, back, sizeof(ahead)) != 0,
            "a step back is seen from the square behind");
    puts("PASS: the view of a waiting step is stretched, in Modern it is not");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
}
