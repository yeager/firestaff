/* Every DM1 PC 3.4 spell in flight must be drawn, in every lane the party can
 * see. ReDMCSB DUNVIEW.C F0115:5635-5900 shows any C14 whose square owns a
 * G2028 row; F0142 maps the seven explosion Things to their bitmaps.
 * The squares ahead are opened in memory. No original media is written. */
#include "m11_game_view.h"
#include "asset_status_m12.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "memory_projectile_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define REQUIRE(ok, ...) do { if (!(ok)) { \
    fprintf(stderr, "FAIL: " __VA_ARGS__); fputc('\n', stderr); return 1; } } while (0)

enum { X = 12, Y = 28 }; /* Map 1, facing south. */
static M11_GameViewState view;
static unsigned char frame[320 * 200], still[320 * 200], clean[320 * 200];

/* Modern lifts the effects out of the frame. The view without them must
 * return, and the records of the view must survive the exchange. */
static int check_lift(int kind)
{
    static M11_Dm1ModernEffects effects;
    static uint8_t before[224 * 136], after[224 * 136];
    int covered = 0;
    REQUIRE(M11_GameView_CopyDm1ModernProgressiveOwnership(&view, before, sizeof(before)), "records");
    REQUIRE(M11_GameView_LiftDm1ModernEffects(&view, frame, clean, 0, &effects) == 1 &&
            effects.kinds[1] == kind, "effect of kind %d", kind);
    REQUIRE(!memcmp(clean + 33 * 320, still + 33 * 320, 136 * 320), "scene behind kind %d", kind);
    REQUIRE(M11_GameView_CopyDm1ModernProgressiveOwnership(&view, after, sizeof(after)), "lifted records");
    for (int i = 0; i < 224 * 136; i++) if (effects.owners[i]) covered += !before[i] && after[i];
    REQUIRE(covered, "the wall behind kind %d stays hidden", kind);
    M11_GameView_ReturnDm1ModernEffects(&effects);
    REQUIRE(M11_GameView_CopyDm1ModernProgressiveOwnership(&view, after, sizeof(after)) &&
            !memcmp(before, after, sizeof(before)), "returned records");
    return 0;
}

/* A fresh game with the squares ahead of the party opened. */
static int start(const char *archive)
{
    M11_GameView_Init(&view);
    REQUIRE(M11_GameView_StartDm1(&view, archive), "start");
    const struct DungeonMapDesc_Compat *map = &view.world.dungeon->maps[1];
    for (int f = 0; f <= 3; f++) for (int side = -1; side <= 1; side++)
        view.world.dungeon->tiles[1].squareData[(X - side) * map->height + Y + f] = 0x20;
    view.world.party.mapIndex = view.world.partyMapIndex = 1;
    view.world.party.mapX = X; view.world.party.mapY = Y;
    view.world.party.direction = 2;
    return 0;
}

int main(void)
{
    /* Open door shares the default spell bitmap; poison bolt and cloud share
     * theirs (F0142, G0210 aspects 10, 12, 3, 11, 11, 13, 13). */
    static const struct { int thing, graphic, kind; } spells[] = {
        {0xFF80, 482, DM1_EFFECT_FIRE}, {0xFF81, 484, DM1_EFFECT_SLIME},
        {0xFF82, 463, DM1_EFFECT_BOLT}, {0xFF83, 483, DM1_EFFECT_MAGIC},
        {0xFF84, 483, DM1_EFFECT_MAGIC}, {0xFF86, 485, DM1_EFFECT_POISON},
        {0xFF87, 485, DM1_EFFECT_POISON}};
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    int drawn = 0, clipped = 0;
    if (!archive || stat(archive, &st)) { puts("SKIP original PC34 archive missing"); return 77; }
    for (int s = 0; s < 7; s++) for (int f = 0; f <= 3; f++)
    for (int side = -1; side <= 1; side++) for (int cell = 0; cell < 4; cell++) {
        /* Fireball and lightning visit every position, the rest one square. */
        if (s != 0 && s != 2 && (f != 1 || side)) continue;
        if (start(archive)) return 1;
        struct ProjectileCreateInput_Compat in = {0};
        M11_Dm1ProjectileHostPresentationReceipt draw;
        int slot = -1, zx = 0, zy = 0;
        int row = dm1_viewport_3d_f0115_c2500_c2900_row(f, side);
        const int lift = f == 1 && !side && cell == 1;
        if (lift) {
            view.presentationMode = M12_PRESENTATION_V22_MODERN;
            M11_GameView_Draw(&view, still, 320, 200);
        }
        in.category = PROJECTILE_CATEGORY_MAGICAL;
        in.subtype = spells[s].thing & 255;
        in.ownerKind = PROJECTILE_OWNER_CHAMPION;
        in.mapIndex = 1; in.mapX = X - side; in.mapY = Y + f;
        in.cell = (2 + cell) & 3; in.direction = 2;
        in.kineticEnergy = 200; in.attack = 100; in.stepEnergy = 5;
        in.associatedThing = spells[s].thing;
        REQUIRE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world, &in, &slot) && slot >= 0,
                "launch %x", spells[s].thing);
        M11_GameView_Draw(&view, frame, 320, 200);
        REQUIRE(!M11_GameView_GetDm1ProjectileDrawOverflow(), "%x f%d s%d c%d: a draw failed",
                spells[s].thing, f, side, cell);
        unsigned count = M11_GameView_GetDm1ProjectileDrawCount();
        int hidden = row < 0 || (!f && cell >= 2) || (f == 3 && cell < 2);
        /* DUNVIEW.C draws only the party's half of the squares beside it. */
        if (f == 1 && side) hidden |= side < 0 ? cell == 0 || cell == 3 : cell == 1 || cell == 2;
        if (hidden) {
            REQUIRE(!count, "%x f%d s%d c%d is not in view", spells[s].thing, f, side, cell);
        } else {
            REQUIRE(dm1_viewport_3d_c2900_projectile_raw_zone_point(row, cell, &zx, &zy), "zone");
            /* No spell bitmap is wider than 80 pixels at these distances. */
            if (count) {
                M11_GameView_GetDm1ProjectileHostPresentationReceipt(&draw);
                REQUIRE(count == 1 && draw.graphicsId == spells[s].graphic,
                        "%x drew %d", spells[s].thing, draw.graphicsId);
                REQUIRE(draw.destinationX >= 0 && draw.destinationX + draw.destinationW <= 224 &&
                        draw.destinationX <= zx + 1 && draw.destinationX + draw.destinationW + 40 >= zx,
                        "%x f%d s%d c%d at %d+%d for %d", spells[s].thing, f, side, cell,
                        draw.destinationX, draw.destinationW, zx);
                drawn++;
            } else {
                REQUIRE(zx < 0 || zx > 223, "%x f%d s%d c%d is missing", spells[s].thing, f, side, cell);
                clipped++;
            }
        }
        if (lift && check_lift(spells[s].kind)) return 1;
        M11_GameView_Shutdown(&view);
    }
    printf("PASS %d spell positions drawn, %d outside the view\n", drawn, clipped);
    return 0;
}
