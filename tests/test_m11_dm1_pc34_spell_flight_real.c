/* Every DM1 PC 3.4 spell in flight must be drawn, in every lane the party can
 * see. ReDMCSB DUNVIEW.C F0115:5635-5900 shows any C14 whose square owns a
 * G2028 row; F0142 maps the seven explosion Things to their bitmaps.
 * The squares ahead are opened in memory. No original media is written. */
#include "m11_game_view.h"
#include "m11_dm1_modern_progressive.h"
#include "dm1_modern_backend_registry.h"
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

/* The wide side views draw what flies beside the original view, and the
 * fitting of a wall there, without a change to the frame or its records. */
static int check_side(const char *archive)
{
    static M11_Dm1ModernEffects effects;
    static uint8_t page[224 * 136], before[224 * 136], after[224 * 136];
    float open[224], shut[224];
    for (int i = 0; i < 224; i++) { open[i] = 1.0e6f; shut[i] = 1.0f; }
    /* The right band starts beyond the control panel. */
    for (int side = -2; side <= 3; side += 5) {
        const M11_Dm1ModernSideView band = {1.3125f, 290.0f, 308.0f, 37.1f, side < 0 ? 0.0f : 488.0f};
        struct ProjectileCreateInput_Compat in = {0};
        int slot = -1, left = 224, right = -1;
        if (start(archive)) return 1;
        in.category = PROJECTILE_CATEGORY_MAGICAL;
        in.subtype = 0x80; in.ownerKind = PROJECTILE_OWNER_CHAMPION;
        in.mapIndex = 1; in.mapX = X - side; in.mapY = Y + 2;
        in.cell = 2; in.direction = 2; in.kineticEnergy = 200; in.attack = 100; in.stepEnergy = 5;
        in.associatedThing = 0xFF80;
        view.world.dungeon->tiles[1].squareData[
            in.mapX * view.world.dungeon->maps[1].height + in.mapY] = 0x20;
        REQUIRE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world, &in, &slot), "side launch");
        REQUIRE(M11_GameView_CopyDm1ModernSideEffects(&view, &band, open, NULL, NULL, &effects) == 1 &&
                effects.kinds[1] == DM1_EFFECT_FIRE, "side %d fireball", side);
        for (int i = 0; i < 224 * 136; i++) if (effects.owners[i]) {
            if (i % 224 < left) left = i % 224;
            if (i % 224 > right) right = i % 224;
        }
        /* The far left cell of that lane, from the camera behind the party. */
        const float at = 308.0f + (side - 0.25f) * 290.0f / 3.5625f - band.left;
        REQUIRE(abs((left + right) / 2 - (int)at) <= 3, "side %d at %d..%d for %d", side, left, right, (int)at);
        REQUIRE(!M11_GameView_CopyDm1ModernSideEffects(&view, &band, shut, NULL, NULL, &effects),
                "a wall hides side %d", side);
        /* The fireball stands 3.5625 squares away. */
        static float near[224 * 136], far[224 * 136];
        for (int i = 0; i < 224 * 136; i++) { near[i] = 2.0f; far[i] = 3.5f; }
        REQUIRE(!M11_GameView_CopyDm1ModernSideEffects(&view, &band, open, near, NULL, &effects),
                "a nearer creature hides side %d", side);
        REQUIRE(M11_GameView_CopyDm1ModernSideEffects(&view, &band, open, far, NULL, &effects) == 1,
                "side %d is in front of its own cell", side);
        M11_GameView_Shutdown(&view);
    }
    /* A thrown thing beside the view keeps what F0115 knows about it, and is
     * left out of the flat pictures once it has a model. */
    {
        const M11_Dm1ModernSideView band = {1.3125f, 290.0f, 308.0f, 37.1f, 0.0f};
        uint8_t modelled[PROJECTILE_LIST_CAPACITY] = {0};
        struct ProjectileCreateInput_Compat in = {0};
        M11_Dm1ModernThrown shot;
        int slot = -1, thing = -1;
        if (start(archive)) return 1;
        for (int i = 0; thing < 0 && i < view.world.things->weaponCount; i++)
            if (view.world.things->weapons[i].type == 27) thing = THING_TYPE_WEAPON << 10 | i;
        REQUIRE(thing >= 0, "no arrow in the dungeon");
        in.category = PROJECTILE_CATEGORY_KINETIC; in.ownerKind = PROJECTILE_OWNER_CHAMPION;
        in.mapIndex = 1; in.mapX = X + 2; in.mapY = Y + 2;
        in.cell = 2; in.direction = 1; in.kineticEnergy = 200; in.attack = 100; in.stepEnergy = 5;
        in.associatedThing = thing;
        view.world.dungeon->tiles[1].squareData[
            in.mapX * view.world.dungeon->maps[1].height + in.mapY] = 0x20;
        REQUIRE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world, &in, &slot), "arrow");
        REQUIRE(M11_GameView_CopyDm1ModernThrown(&view, slot, &shot) && shot.thing == thing &&
                shot.mapX == X + 2 && shot.mapY == Y + 2 && shot.cell == 2 && shot.course == 3 &&
                shot.graphic == 456 && !shot.object && shot.width > shot.height &&
                shot.scaleUnits > 0, "arrow with graphic %d on course %d", shot.graphic, shot.course);
        REQUIRE(!M11_GameView_CopyDm1ModernThrown(&view, slot + 1, &shot) &&
                !M11_GameView_CopyDm1ModernThrown(&view, -1, &shot), "an empty slot");
        REQUIRE(M11_GameView_CopyDm1ModernSideEffects(&view, &band, open, NULL, modelled, &effects) == 1 &&
                effects.kinds[1] == DM1_EFFECT_THING, "flat arrow");
        modelled[slot] = 1;
        REQUIRE(!M11_GameView_CopyDm1ModernSideEffects(&view, &band, open, NULL, modelled, &effects),
                "the arrow with a model is drawn twice");
        M11_GameView_Shutdown(&view);
    }
    if (start(archive)) return 1;
    view.world.party.mapX = 20; view.world.party.mapY = 25;
    view.world.party.mapIndex = view.world.partyMapIndex = 10; view.world.party.direction = 1;
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    M11_GameView_Draw(&view, still, 320, 200);
    REQUIRE(M11_GameView_CopyDm1ModernProgressiveOwnership(&view, before, sizeof(before)), "records");
    const unsigned fitting = M11_GameView_DrawDm1ModernWallFace(&view, 1, -1, 0, page);
    int pixels = 0, letters = 0;
    for (int i = 0; i < 224 * 136; i++) pixels += page[i] != 255u && !(page[i] & 0x80u);
    REQUIRE(fitting && fitting < 0x10000u && pixels > 100, "fitting %x with %d pixels", fitting, pixels);
    REQUIRE(M11_GameView_DrawDm1ModernWallFace(&view, 1, -1, 0, NULL) == fitting, "same number");
    const unsigned text = M11_GameView_DrawDm1ModernWallFace(&view, 1, 0, 0, page);
    for (int i = 0; i < 224 * 136; i++) letters += page[i] != 255u && page[i] & 0x80u;
    REQUIRE(text >= 0x10000u && letters > 100, "text %x with %d pixels", text, letters);
    REQUIRE(M11_GameView_CopyDm1ModernProgressiveOwnership(&view, after, sizeof(after)) &&
            !memcmp(before, after, sizeof(before)), "records after a wall face");
    M11_GameView_Shutdown(&view);
    return 0;
}

/* Modern lifts thrown things only for a graphics card. This one declines,
 * so the software renderer draws the frame with the model in it. */
static int no_card(void *user, const Dm1ModernScene *scene, const Dm1ModernCamera *camera,
                   uint8_t *rgba, int stride, float exposure, const Dm1ModernPostFx *post,
                   float history, int cut)
{
    (void)user; (void)scene; (void)camera; (void)rgba; (void)stride;
    (void)exposure; (void)post; (void)history; (void)cut;
    return 0;
}

/* A torch thrown to the left reaches over the edge of the view. Its model
 * must not make the renderer refuse the whole Modern frame. */
static int check_cut_torch(const char *archive)
{
    static unsigned char rgba[1280 * 800 * 4];
    dm1_modern_backend_register_present(no_card, NULL);
    for (int side = -1; side <= 1; side += 2) {
        struct ProjectileCreateInput_Compat in = {0};
        M11_Dm1ProjectileHostPresentationReceipt draw;
        int slot = -1, thing = -1;
        if (start(archive)) return 1;
        for (int i = 0; thing < 0 && i < view.world.things->weaponCount; i++)
            if (view.world.things->weapons[i].type == 2) thing = THING_TYPE_WEAPON << 10 | i;
        REQUIRE(thing >= 0, "no torch in the dungeon");
        in.category = PROJECTILE_CATEGORY_KINETIC;
        in.ownerKind = PROJECTILE_OWNER_CHAMPION;
        in.mapIndex = 1; in.mapX = X - side; in.mapY = Y + 2;
        in.cell = side < 0 ? 2 : 3; in.direction = 2;
        in.kineticEnergy = 200; in.attack = 100; in.stepEnergy = 5;
        in.associatedThing = thing;
        REQUIRE(F0212_ORCH_CreateSourceProjectile_Compat(&view.world, &in, &slot), "throw");
        view.presentationMode = M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(&view, frame, 320, 200);
        REQUIRE(M11_GameView_GetDm1ProjectileDrawCount() == 1, "torch on side %d", side);
        M11_GameView_GetDm1ProjectileHostPresentationReceipt(&draw);
        REQUIRE(side > 0 || draw.destinationX == 0, "the torch starts at %d", draw.destinationX);
        REQUIRE(M11_Dm1ModernProgressiveComposeForDisplay(&view, frame, rgba, sizeof(rgba), 4, 4),
                "the Modern frame with a torch on side %d", side);
        M11_GameView_Shutdown(&view);
    }
    dm1_modern_backend_register_present(NULL, NULL);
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
    if (check_cut_torch(archive)) return 1;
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
    if (check_side(archive)) return 1;
    printf("PASS %d spell positions drawn, %d outside the view\n", drawn, clipped);
    return 0;
}
