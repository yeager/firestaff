/*
 * DM1 V1 Projectile & Explosion Viewport Rendering — pc34 compat layer.
 *
 * Source-locked to ReDMCSB DUNVIEW.C F0115, PROJEXPL.C, DUNGEON.C F0142,
 * and DEFS.H projectile/explosion type constants.
 *
 * ── ReDMCSB Source Audit ──────────────────────────────────────────────
 *
 * DUNVIEW.C F0115_DUNGEONVIEW_DrawObjectsCreaturesProjectilesExplosions_CPSEF
 *   The monolithic per-cell draw function. Draw order per cell:
 *     1. Walk thing list, defer groups/projectiles/explosions
 *     2. Draw each floor object found
 *     3. Draw one creature at the cell being processed
 *     4. Restart thing list, draw only projectiles  (line 5645)
 *     5. Restart thing list, draw only explosions   (line 5916)
 *     6. Draw Fluxcage if present (as a field)
 *
 * Projectile Sprite Selection (DUNVIEW.C:5691-5897):
 *   - F0142_DUNGEON_GetProjectileAspect(projectile->Slot):
 *       Negative return = ordinal of a PROJECTIL_ASPECT (spell projectile).
 *       Positive return = index of an OBJECT_ASPECT (thrown weapon/item).
 *   - PROJECTIL_ASPECT: FirstNativeBitmapRelativeIndex + M613_GRAPHIC_FIRST_PROJECTILE
 *     gives the base bitmap index (454 + relative).
 *   - Bitmap delta by direction:
 *       aspectType 3 (NO_BACK_NO_ROTATION): delta=0
 *       aspectType 2 (NO_BACK_AND_ROTATION): delta=1 if perpendicular
 *       aspectType 0/1 (HAS_BACK variants): delta=2 if perpendicular,
 *                                            delta=0/1 if parallel
 *   - GraphicInfo MASK0x0100_SCALE_WITH_KINETIC_ENERGY: scale based
 *     on kinetic energy for variable-power spells.
 *   - G0215_auc_Graphic558_ProjectileScales[scaleIndex]: depth scaling.
 *
 * Explosion Sprite Selection (DUNVIEW.C:5916-6220):
 *   - Type to aspect index:
 *       FIREBALL / LIGHTNING_BOLT / REBIRTH_STEP2 -> C0_FIRE
 *       POISON_BOLT / POISON_CLOUD               -> C2_POISON
 *       SMOKE                                     -> C3_SMOKE (uses POISON bitmap + palette)
 *       FLUXCAGE                                  -> skip (drawn as field)
 *       REBIRTH_STEP1                             -> special path
 *       everything else                           -> C1_SPELL
 *   - 3 graphics per explosion pattern (small/medium/large):
 *       AL0127_i_ExplosionAspectIndex *= 3;
 *       if (attack >> 5 > 0) ++index;      // medium
 *       if (attack >> 5 > 3) ++index;      // large
 *   - Bitmap index = M636_GRAPHIC_FIRST_EXPLOSION_PATTERN (489) + aspectIndex
 *   - D0C explosions: fullscreen pattern blit (F0133)
 *   - Other depths: scaled bitmap blit from F0114_GetExplosionBitmap
 *   - Smoke: reuse poison bitmap with G0212 palette changes (6->12, 7->1)
 *
 * Projectile Aspect Table (DEFS.H, 14 entries):
 *   C0  = Arrow/Dart/Shuriken      (type 0, has back+rotation)
 *   C1  = Sword/Axe/Club thrown    (type 0, has back+rotation)
 *   C2  = Dagger thrown            (type 0, has back+no rotation -> SIDE)
 *   C3  = Lightning Bolt           (type 2, no back+rotation, SCALE_KE)
 *   C4-C9 = various weapon types
 *   C10 = Fireball                 (type 3, no back+no rotation, SCALE_KE)
 *   C11 = Default spell            (type 3, no back+no rotation, SCALE_KE)
 *   C12 = Slime                    (type 3, no back+no rotation, SCALE_KE)
 *   C13 = Poison Bolt/Cloud        (type 3, no back+no rotation, SCALE_KE)
 *
 * Explosion Aspect Table (DEFS.H, 4 entries):
 *   C0_FIRE, C1_SPELL, C2_POISON, C3_SMOKE
 *
 * GRAPHICS.DAT indices:
 *   M613_GRAPHIC_FIRST_PROJECTILE        = 454  (I34E)
 *   M614_GRAPHIC_FIRST_EXPLOSION         = 486  (I34E)
 *   M636_GRAPHIC_FIRST_EXPLOSION_PATTERN = 489  (I34E)
 */

#ifndef FIRESTAFF_DM1_V1_PROJECTILE_EXPLOSION_RENDER_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_PROJECTILE_EXPLOSION_RENDER_PC34_COMPAT_H

#include <stdint.h>

struct ExplosionList_Compat;
struct GameWorld_Compat;
struct ProjectileList_Compat;

#ifdef __cplusplus
extern "C" {
#endif

/* ── GRAPHICS.DAT index constants ────────────────────────────────── */

#define DM1_GFX_FIRST_PROJECTILE            454  /* M613 I34E */
#define DM1_GFX_FIRST_EXPLOSION             486  /* M614 I34E */
#define DM1_GFX_FIRST_EXPLOSION_PATTERN     489  /* M636 I34E */
#define DM1_PROJECTILE_ASPECT_COUNT          14  /* C014 */
#define DM1_EXPLOSION_ASPECT_COUNT            4  /* C004 */

/* ── Projectile aspect types (DEFS.H) ───────────────────────────── */

#define DM1_PROJ_ASPECT_HAS_BACK_AND_ROTATION     0  /* C0 */
#define DM1_PROJ_ASPECT_HAS_BACK_NO_ROTATION      1  /* C1 */
#define DM1_PROJ_ASPECT_NO_BACK_AND_ROTATION      2  /* C2 */
#define DM1_PROJ_ASPECT_NO_BACK_NO_ROTATION       3  /* C3 */

/* ── Explosion types (DEFS.H C000..C101) ────────────────────────── */

#define DM1_EXPLOSION_FIREBALL                0  /* C000 */
#define DM1_EXPLOSION_SLIME                   1  /* C001 */
#define DM1_EXPLOSION_LIGHTNING_BOLT          2  /* C002 */
#define DM1_EXPLOSION_HARM_NON_MATERIAL       3  /* C003 */
#define DM1_EXPLOSION_OPEN_DOOR               4  /* C004 */
#define DM1_EXPLOSION_POISON_BOLT             6  /* C006 */
#define DM1_EXPLOSION_POISON_CLOUD            7  /* C007 */
#define DM1_EXPLOSION_SMOKE                  40  /* C040 */
#define DM1_EXPLOSION_FLUXCAGE               50  /* C050 */
#ifndef DM1_EXPLOSION_TYPE_REBIRTH_STEP1
#define DM1_EXPLOSION_TYPE_REBIRTH_STEP1    100  /* C100 */
#endif
#ifndef DM1_EXPLOSION_TYPE_REBIRTH_STEP2
#define DM1_EXPLOSION_TYPE_REBIRTH_STEP2    101  /* C101 */
#endif

/* ── Explosion visual aspects (DEFS.H) ──────────────────────────── */

#define DM1_EXPLOSION_ASPECT_FIRE             0  /* C0 */
#define DM1_EXPLOSION_ASPECT_SPELL            1  /* C1 */
#define DM1_EXPLOSION_ASPECT_POISON           2  /* C2 */
#define DM1_EXPLOSION_ASPECT_SMOKE            3  /* C3 */

/* ── Projectile aspect constants (DEFS.H C03..C13) ──────────────── */

#define DM1_PROJ_ASPECT_LIGHTNING_BOLT        3  /* C03 */
#define DM1_PROJ_ASPECT_FIREBALL             10  /* C10 */
#define DM1_PROJ_ASPECT_DEFAULT              11  /* C11 */
#define DM1_PROJ_ASPECT_SLIME                12  /* C12 */
#define DM1_PROJ_ASPECT_POISON               13  /* C13 */

#define DM1_F0142_INVALID_PROJECTILE_ASPECT_PC34 (-32768)

/* ── Smoke palette remapping (G0212) ─────────────────────────────── */

#define DM1_SMOKE_RECOLOR_SRC_A               6
#define DM1_SMOKE_RECOLOR_DST_A              12  /* DARK_GRAY */
#define DM1_SMOKE_RECOLOR_SRC_B               7
#define DM1_SMOKE_RECOLOR_DST_B               1  /* NAVY */

/* ── Projectile depth scale table (G0215, 7 entries) ─────────────── */
extern const unsigned char DM1_ProjectileScales[7];

/* ── ProjectileAspect data (G0210, 14 entries) ───────────────────── */
typedef struct {
    unsigned char firstNativeBitmapRelativeIndex;
    unsigned char firstDerivedBitmapRelativeIndex;
    unsigned short graphicInfo;
} DM1_ProjectileAspect;

extern const DM1_ProjectileAspect DM1_ProjectileAspects[DM1_PROJECTILE_ASPECT_COUNT];

/* ── Explosion base scale table (G0216, 4 entries) ───────────────── */
extern const unsigned char DM1_ExplosionBaseScales[4];

/* ── Projectile rendering queries ────────────────────────────────── */

int dm1_v1_projectile_aspect_type(int aspectIndex);
int dm1_v1_projectile_aspect_first_native(int aspectIndex);
unsigned int dm1_v1_projectile_aspect_graphic_info(int aspectIndex);
/* Complete MEDIA720 F0115 orientation. Cells/directions are camera-relative;
 * viewLane is -2..2. Invalid arguments leave both outputs untouched. */
int dm1_v1_projectile_orientation_pc34(int aspectIndex, int relativeDir,
    int relativeCell, int viewLane, int mapX, int mapY,
    int *outGraphicIndex, int *outFlipFlags);
/* Direction-only queries describe the even-map-parity bitmap; live drawing
 * must use the complete orientation query above. */
int dm1_v1_projectile_graphic_index(int aspectIndex, int relativeDir);
int dm1_v1_projectile_subtype_graphic_index(int subtype);
int dm1_v1_projectile_bitmap_delta(int aspectIndex, int relativeDir);
/* ReDMCSB DUNGEON.C F0142 returns a signed selector: negative
 * PROJECTIL_ASPECT ordinal for spells/weapon projectile art, or zero/positive
 * OBJECT_ASPECT index for ordinary thrown objects. */
int dm1_v1_f0142_get_projectile_aspect_pc34(
    int projectileSubtype,
    int associatedThingType,
    int associatedThingSubtype,
    int weaponProjectileAspectOrdinal);
/* C100 rebirth step 1 is the only explosion branch that uses the lightning
 * projectile's following native bitmap.  It deliberately does not reuse the
 * M636 explosion-pattern bank or a host replacement sprite.
 * Source: ReDMCSB DUNVIEW.C F0115:5965-5969,5977-5979; DEFS.H M613/C03. */
int dm1_v1_c100_rebirth_lightning_graphic_index_pc34(void);
typedef struct DM1_ProjectileMaterialResolutionPc34 {
    int valid;
    int uses_object_aspect;
    int graphic_index;
    int aspect_index;
    int transparent_color;
} DM1_ProjectileMaterialResolutionPc34;
int dm1_v1_projectile_material_resolve_pc34(
    int projectileSubtype,
    int associatedThingType,
    int associatedThingSubtype,
    int weaponProjectileAspectOrdinal,
    DM1_ProjectileMaterialResolutionPc34 *outResolution);
typedef struct DM1_ThrownObjectProjectileBlitPlanPc34 {
    int graphic_index;
    int transparent_color;
    int source_scale_index;
    int scale_units;
    int draw_x;
    int draw_y;
    int draw_w;
    int draw_h;
    int use_mirror;
    int uses_source_row;
} DM1_ThrownObjectProjectileBlitPlanPc34;
int dm1_v1_thrown_object_projectile_blit_plan_pc34(
    DM1_ThrownObjectProjectileBlitPlanPc34 *outPlan,
    int graphicIndex,
    int objectAspectIndex,
    int depthIndex,
    int relativeCell,
    int viewLane,
    int sourceZoneRow,
    int viewportX,
    int viewportY,
    int viewportW,
    int viewportH,
    int spriteW,
    int spriteH);
/* Compatibility query for the center lane; live side lanes use orientation. */
int dm1_v1_projectile_flip_flags(int aspectIndex, int relativeDir,
                                 int relativeCell, int mapX, int mapY);
int dm1_v1_projectile_scale_units(int depthIndex, int relativeCell);
/* ReDMCSB DUNVIEW.C F0115 G0215 depth scale with G0210's optional
 * SCALE_WITH_KINETIC_ENERGY factor (MEDIA720 PC34). */
int dm1_v1_projectile_scale_units_for_energy(int depthIndex, int relativeCell,
                                             int aspectIndex,
                                             int kineticEnergy);
int F0142_DUNGEON_GetProjectileAspect(int subtype);
int dm1_v1_projectile_subtype_to_aspect(int subtype);
int dm1_v1_projectile_renderable_pc34(int projectileCount,
                                      int graphicIndex);
int dm1_v1_projectile_effect_particle_pc34(int subtype,
                                           uint32_t *outColor,
                                           float *outSize);
int dm1_v1_projectile_d4_far_box(int relSide,
                                 int *outX,
                                 int *outY,
                                 int *outW,
                                 int *outH);

typedef struct DM1_ProjectileSpriteBlitPlan {
    int graphic_index;
    int transparent_color;
    int flip_flags;
    int scale_units;
    int source_scale_index;
    int draw_x;
    int draw_y;
    int draw_w;
    int draw_h;
    int uses_source_row;
} DM1_ProjectileSpriteBlitPlan;

int dm1_v1_projectile_sprite_blit_plan(DM1_ProjectileSpriteBlitPlan *out_plan,
                                       int graphicIndex,
                                       int depthIndex,
                                       int relativeCell,
                                       int flipFlags,
                                       int sourceZoneRow,
                                       int viewportX,
                                       int viewportY,
                                       int viewportW,
                                       int viewportH,
                                       int paneX,
                                       int paneY,
                                       int paneW,
                                       int paneH,
                                       int spriteW,
                                       int spriteH);
int dm1_v1_projectile_sprite_blit_plan_for_energy(
                                       DM1_ProjectileSpriteBlitPlan *out_plan,
                                       int graphicIndex, int depthIndex,
                                       int relativeCell, int flipFlags,
                                       int sourceZoneRow, int viewportX,
                                       int viewportY, int viewportW,
                                       int viewportH, int paneX, int paneY,
                                       int paneW, int paneH, int spriteW,
                                       int spriteH, int aspectIndex,
                                       int kineticEnergy);

/* ── Explosion rendering queries ─────────────────────────────────── */

int dm1_v1_explosion_type_to_aspect(int explosionType);
int dm1_v1_explosion_aspect_to_graphic(int aspect);
int dm1_v1_explosion_size_class(int attack);
int dm1_v1_explosion_pattern_graphic_index(int explosionType, int attack);
int dm1_v1_explosion_base_scale(int viewDepth);
int dm1_v1_explosion_is_smoke(int explosionType);

typedef struct DM1_ExplosionSpriteBlitPlan {
    int aspect_index;
    int graphic_index;
    int is_smoke;
    int transparent_color;
    int replace_src_a;
    int replace_dst_a;
    int replace_src_b;
    int replace_dst_b;
    int base_scale_percent;
    int scale_percent;
    int draw_x;
    int draw_y;
    int draw_w;
    int draw_h;
} DM1_ExplosionSpriteBlitPlan;

/* Give a plan the PC 3.4 size, center and transparent color.
 * viewDepth 1..4 counts squares ahead, and 0 is the party's own row. */
int dm1_v1_explosion_source_size_pc34(DM1_ExplosionSpriteBlitPlan *plan,
                                      int attack, int viewDepth,
                                      int centerX, int centerY,
                                      int spriteW, int spriteH);

int dm1_v1_explosion_sprite_blit_plan(DM1_ExplosionSpriteBlitPlan *out_plan,
                                      int aspect,
                                      int graphicIndex,
                                      int isSmoke,
                                      int frame,
                                      int maxFrames,
                                      int attack,
                                      int depthIndex,
                                      int paneX,
                                      int paneY,
                                      int paneW,
                                      int paneH,
                                      int spriteW,
                                      int spriteH);

/* ── Draw order verification ─────────────────────────────────────── */
#define DM1_F0115_LAYER_FLOOR_ORNAMENTS  0
#define DM1_F0115_LAYER_FLOOR_ITEMS      1
#define DM1_F0115_LAYER_CREATURES        2
#define DM1_F0115_LAYER_PROJECTILES      3
#define DM1_F0115_LAYER_EXPLOSIONS       4
#define DM1_F0115_LAYER_FLUXCAGE_FIELD   5
#define DM1_F0115_LAYER_COUNT            6
#define DM1_F0115_MAX_RECEIPT_ITEMS      64

typedef struct DM1_F0115ThingRouteInputPc34 {
    unsigned short thing;
    int sensorType; /* -1 for non-sensors or an unavailable sensor record */
    int mirrorTextStringOrdinal;
} DM1_F0115ThingRouteInputPc34;

typedef struct DM1_F0115ThingLayerReceiptPc34 {
    int valid;
    int total;
    int drawableTotal;
    int doors;
    int teleporters;
    int textStrings;
    int sensors;
    int groups;
    int items;
    int projectiles;
    int explosions;
    int ignoredControls;
    int ignoredStaticEffects;
    int ignoredHallPayloadItems;
    int overflow;
    unsigned short firstItemThing;
    int visibleFloorItemCount;
    unsigned short visibleFloorItemThings[DM1_F0115_MAX_RECEIPT_ITEMS];
    unsigned short firstProjectileThing;
    unsigned short firstExplosionThing;
} DM1_F0115ThingLayerReceiptPc34;

/* ReDMCSB: DUNVIEW.C F0115 lines 4547-4581 classifies the static square
 * chain before its live projectile and explosion passes at 5668-5683 and
 * 5916-5933. M11 supplies the already-filtered live instance counts; DM1
 * owns the resulting visible-layer summary. */
typedef struct DM1_F0115RuntimeSummaryPc34 {
    int valid;
    int total;
    int groups;
    int items;
    int sensors;
    int textStrings;
    int teleporters;
    int projectiles;
    int explosions;
    int doors;
} DM1_F0115RuntimeSummaryPc34;

typedef struct DM1_F0115RuntimeInstanceInputPc34 {
    const unsigned short* thingRefs;
    int thingCount;
    const struct ProjectileList_Compat* projectiles;
    const struct ExplosionList_Compat* explosions;
    int mapIndex;
    int mapX;
    int mapY;
} DM1_F0115RuntimeInstanceInputPc34;

#define DM1_F0115_MAX_WORLD_GROUPS 8

typedef int (*DM1_F0115MirrorOrdinalLookupPc34)(void* user,
                                                int textStringIndex);

typedef struct DM1_F0115WorldGroupCandidatePc34 {
    unsigned short thing;
    int creatureType;
    int creatureCount;
    int direction;
} DM1_F0115WorldGroupCandidatePc34;

typedef struct DM1_F0115WorldItemCandidatePc34 {
    unsigned short thing;
    int thingType;
    int subtype;
    int cell;
} DM1_F0115WorldItemCandidatePc34;

typedef struct DM1_F0115WorldCandidatesPc34 {
    int valid;
    int chainCount;
    int overflow;
    DM1_F0115ThingLayerReceiptPc34 staticReceipt;
    int groupCount;
    DM1_F0115WorldGroupCandidatePc34 groups[DM1_F0115_MAX_WORLD_GROUPS];
    int itemCount;
    DM1_F0115WorldItemCandidatePc34 items[DM1_F0115_MAX_RECEIPT_ITEMS];
} DM1_F0115WorldCandidatesPc34;

int dm1_v1_verify_f0115_draw_order(const int* order, int count);
int dm1_v1_f0115_thing_layer_receipt_pc34(
    const unsigned short* thingRefs,
    int thingCount,
    int viewCell,
    int allowStaticEffectThings,
    DM1_F0115ThingLayerReceiptPc34* outReceipt);
int dm1_v1_f0115_thing_route_receipt_pc34(
    const DM1_F0115ThingRouteInputPc34* things,
    int thingCount,
    int viewCell,
    int allowStaticEffectThings,
    int mapIndex,
    int suppressHallFloorItems,
    DM1_F0115ThingLayerReceiptPc34* outReceipt);
int dm1_v1_f0115_runtime_summary_pc34(
    const unsigned short* thingRefs,
    int thingCount,
    int liveProjectileCount,
    int liveExplosionCount,
    DM1_F0115RuntimeSummaryPc34* outSummary);
int dm1_v1_f0115_runtime_instance_summary_pc34(
    const DM1_F0115RuntimeInstanceInputPc34* input,
    DM1_F0115RuntimeSummaryPc34* outSummary);
int dm1_v1_f0115_runtime_summary_from_world_pc34(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    DM1_F0115RuntimeSummaryPc34* outSummary);
int dm1_v1_f0115_world_candidates_pc34(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY,
    DM1_F0115MirrorOrdinalLookupPc34 mirrorOrdinalLookup,
    void* mirrorUser,
    DM1_F0115WorldCandidatesPc34* outCandidates);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM1_V1_PROJECTILE_EXPLOSION_RENDER_PC34_COMPAT_H */
