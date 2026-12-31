/* ReDMCSB ACTIDRAW.C F0385: placement of the action result. Boxes come from
 * graphic 560 (Atari ST) and C011/C075 in graphic 696 (Amiga, FM Towns). */
#include "csb_v1_f0385_action_damage.h"

#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(c, what) do { if (!(c)) { ++failed; printf("FAIL: %s\n", what); } } while (0)

static int box(CSB_V1_F0385Edition edition, int damage, int sw, int sh,
               int x, int y, int w, int h, int tx, int ty)
{
    CSB_V1_F0385Plan p;
    return csb_v1_f0385_action_damage_plan(edition, damage, sw, sh, 11, &p) &&
           p.x == x && p.y == y && p.width == w && p.height == h &&
           p.text_x == tx && p.text_y == ty;
}

int main(void)
{
    static uint8_t source[96 * 72], screen[320 * 200];
    CSB_V1_F0385Plan p;
    int i, x, y, outside = 0, wrong = 0;

    CHECK(box(CSB_V1_F0385_ATARI_ST, 41, 96, 45, 224, 77, 96, 45, 268, 96), "ST large");
    CHECK(box(CSB_V1_F0385_ATARI_ST, 40, 96, 45, 242, 81, 64, 37, 268, 96), "ST medium");
    CHECK(box(CSB_V1_F0385_ATARI_ST, 16, 96, 45, 242, 81, 64, 37, 268, 96), "ST medium from 16");
    CHECK(box(CSB_V1_F0385_ATARI_ST, 15, 96, 45, 251, 81, 42, 37, 268, 96), "ST small");
    CHECK(box(CSB_V1_F0385_MEDIA720, 7, 88, 45, 256, 81, 42, 37, 274, 97), "MEDIA720 small");
    CHECK(box(CSB_V1_F0385_MEDIA720, 123, 88, 45, 233, 77, 88, 45, 268, 97), "MEDIA720 large");
    CHECK(box(CSB_V1_F0385_F31J, 7, 96, 72, 256, 95, 42, 52, 277, 113), "F31J small");
    CHECK(box(CSB_V1_F0385_F31J, 20, 96, 72, 245, 86, 64, 69, 277, 113), "F31J medium");
    CHECK(csb_v1_f0385_action_damage_plan(CSB_V1_F0385_ATARI_ST,
              CSB_V1_ACTION_DAMAGE_CANT_REACH, 0, 0, 11, &p) &&
              p.text_x == 242 && p.text_y == 96 && !p.width, "ST CAN'T REACH");
    CHECK(csb_v1_f0385_action_damage_plan(CSB_V1_F0385_ATARI_ST,
              CSB_V1_ACTION_DAMAGE_NO_AMMUNITION, 0, 0, 9, &p) &&
              p.text_x == 248, "ST NEED AMMO");
    CHECK(!csb_v1_f0385_action_damage_plan(CSB_V1_F0385_ATARI_ST, 0, 96, 45, 0, &p),
          "zero shows nothing");

    for (i = 0; i < 96 * 72; ++i) source[i] = (uint8_t)(1 + (i % 96) / 8);
    memset(screen, 0x55, sizeof(screen));
    CHECK(csb_v1_f0385_action_damage_plan(CSB_V1_F0385_F31J, 99, 96, 72, 0, &p) &&
              csb_v1_f0385_action_damage_paint(CSB_V1_F0385_F31J, &p, source,
                  96, 72, screen, 320, 200), "F31J paints");
    for (y = 0; y < 200; ++y)
        for (x = 0; x < 320; ++x) {
            int inside = x >= 233 && y >= 85 && y < 157;
            uint8_t c = screen[y * 320 + x];
            if (!inside) outside += c != 0x55;
            else wrong += c != (uint8_t)(1 + (x - p.x) / 8);
        }
    CHECK(!outside && !wrong, "a wide graphic is clipped to the action area");
    memset(screen, 0x55, sizeof(screen));
    CHECK(csb_v1_f0385_action_damage_plan(CSB_V1_F0385_ATARI_ST, 9, 96, 45, 0, &p) &&
              csb_v1_f0385_action_damage_paint(CSB_V1_F0385_ATARI_ST, &p, source,
                  96, 45, screen, 320, 200) &&
              screen[90 * 320 + 250] == 0 && screen[90 * 320 + 251] == 1 &&
              screen[90 * 320 + 292] == 12 && screen[90 * 320 + 293] == 0,
          "the small ST graphic is shrunk across its box");
    printf("%s\n", failed ? "failed" : "ok: CSB F0385 action result");
    return failed != 0;
}
