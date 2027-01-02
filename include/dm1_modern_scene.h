#ifndef DM1_MODERN_SCENE_H
#define DM1_MODERN_SCENE_H

#include "dm1_modern_floor_set.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DM1_MODERN_GRID_SIZE 32
#define DM1_MODERN_MATERIAL_CAPACITY 16
#define DM1_MODERN_PRIMITIVE_CAPACITY 128
#define DM1_MODERN_PROCEDURAL_TILE_SIZE 16
#define DM1_MODERN_SURFACE_TILE_SIZE 256
#define DM1_MODERN_POINT_SHADOW_BINS 512
#define DM1_MODERN_SPECULAR_LEVELS 7

typedef enum Dm1ModernPrimitiveKind {
    DM1_MODERN_CREATURE = 1,
    DM1_MODERN_ITEM = 2,
    DM1_MODERN_PROJECTILE = 3
} Dm1ModernPrimitiveKind;

typedef struct Dm1ModernTexture {
    const uint8_t *rgba8;
    int width;
    int height;
    int strideBytes;
} Dm1ModernTexture;

typedef struct Dm1ModernPanelSlice {
    int dstX, dstY, width, height, srcX, srcY;
} Dm1ModernPanelSlice;

typedef struct Dm1ModernEnvironment {
    const float *linearRgb; /* Optional equirectangular HDR image. */
    int width;
    int height;
    int strideFloats;
} Dm1ModernEnvironment;

/* Optional caller-owned filtered environment lighting. Zero-initialize before
 * first build, rebuild when the HDR source changes, and bind explicitly;
 * a null binding preserves legacy CPU reflection bytes. The source image
 * must outlive the binding. */
typedef struct Dm1ModernSpecularEnvironment {
    float *rgb;
    float *brdf;
    float *diffuse; /* GPU-matched 16x8 irradiance map. */
    int levelOffset[DM1_MODERN_SPECULAR_LEVELS];
    const float *sourceRgb;
    int sourceWidth,sourceHeight,sourceStrideFloats;
} Dm1ModernSpecularEnvironment;

typedef struct Dm1ModernMaterial {
    /* ID matches the builtin m11_v22_material_get() material index. */
    float baseColor[3];
    float roughness;
    float metallic;
    Dm1ModernTexture albedo;
    Dm1ModernTexture normal;
    Dm1ModernTexture roughnessMap;
    /* Optional linear map, red channel in [0,255]. When absent the
     * metallic scalar is used. The map uses the same UVs as the other maps. */
    Dm1ModernTexture metallicMap;
} Dm1ModernMaterial;

/* Optional sky light at y=0.5. Valid world-cell bounds gate direct
 * and scattered light. Empty bounds preserve global lighting.
 * Rows follow +Z, columns +X. Texels range from opaque (0) to open (255). */
typedef struct Dm1ModernSkyAperture {
    float minX,minZ,maxX,maxZ;
    uint8_t transmission[8][8];
} Dm1ModernSkyAperture;

typedef struct Dm1ModernAtmosphere {
    float density;       /* Extra Beer-Lambert extinction per world unit; 0 disables. */
    float heightFalloff; /* Extinction falls with height above the floor. */
    float color[3];      /* Linear HDR in-scattering color. */
    float maxOpacity;    /* Clamped to 0..0.35; clue materials cap at 0.15. */
} Dm1ModernAtmosphere;

/* Optional authored horizontal canopy plane. Each byte is the fraction of
 * sunlight transmitted at a cell center. Outside the grid is opaque. The
 * scene owns the grid and the caller explicitly enables it. */
typedef struct Dm1ModernCanopy {
    int enabled;
    float originX, originZ, cellSize, height;
    uint8_t transmission[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
} Dm1ModernCanopy;

typedef struct Dm1ModernCamera {
    float x;
    float z;
    float yawRadians;
    float previousX;
    float previousZ;
    float previousYawRadians;
    float fieldOfViewRadians;
    float jitterX,jitterY;                 /* Current pixel offset, right/down. */
    float previousJitterX,previousJitterY; /* Previous frame's pixel offset. */
} Dm1ModernCamera;

enum { DM1_MODERN_SANDAL_FLOOR_TILT = 2, DM1_MODERN_SCAN_FLOOR_TILT = 3 };

typedef struct Dm1ModernPrimitive {
    Dm1ModernPrimitiveKind kind;
    float x,y,z;
    float previousX,previousY,previousZ;
    float width,height;
    uint8_t materialId;
    uint8_t sourceCreatureType; /* ReDMCSB creature ID; used only when kind is creature. */
    uint8_t sourceMummyExtrusion; /* Opt-in GPU silhouette mesh; CPU keeps the cutout. */
    uint8_t sourceCreatureVolume; /* Modern GPU volume from the live source silhouette. */
    uint8_t sourceMummyFacing; /* Original active-group direction, 0=N, 1=E, 2=S, 3=W. */
    uint8_t sourceItemNeutralLoss; /* D3 G580 neutral albedo reduction, 0..255. */
    int16_t sourceMaskX,sourceMaskY; /* F0115 source rectangle origin in 320x200. */
    uint8_t sourceCouatlForm; /* G623/G626 front, G624 profile or G625 rear. */
    uint8_t sourceTrolinForm; /* G635/G638 front, G636 profile or G637 rear. */
    Dm1ModernTexture sprite; /* Optional source cutout or billboard art. */
    /* Optional full-viewport RGBA visibility mask for mesh ownership.
     * Alpha zero marks a later source writer. The source sprite silhouette
     * does not restrict authored mesh geometry. */
    Dm1ModernTexture sourceVisibility;
    uint8_t sourceSpriteLuminance; /* Guarded source floor/projectile receipt. */
    uint8_t sourceItemMesh, sourceItemType, sourceItemSubtype;
    uint8_t sourceItemFacing; /* Stable source cell orientation for static items. */
    uint8_t sourceItemMirror; /* Reflect asymmetric source item geometry laterally. */
    uint8_t sourceItemDisplayTilt; /* 1 for the inventory angle, 2 for the G554 floor pose,
                                   * 3 for scanned armour on the floor. */
    uint8_t sourceItemFlight; /* A weapon in the air: its pose from dm1_modern_fit_flight, or 0. */
    uint8_t sourceItemShelf; /* It lies in an alcove (C2548), not on the floor. */
    uint8_t sourceItemCompassDirection; /* Party direction for the inventory compass. */
    uint8_t sourceCreatureMesh; /* Source-bounded procedural geometry. */
    uint8_t sourceVexirkPaletteValid;
    uint8_t sourceVexirkRobeRgb6[2][3]; /* Active PC34 robe and sash colors. */
    uint8_t sourceCreatureFacing; /* PC34 direction, north = 0. */
    uint8_t sourceOituProfileMirror; /* Reflect asymmetric creature poses and floor contacts. */
    uint8_t sourceItemGreavesFloor; /* G555 supported pose, never an inventory icon. */
    uint8_t sourceArmourForm; /* G643/G646 front, G644 profile or G645 rear. */
    uint8_t sourceSkeletonForm; /* G619/G622 front, G620 profile or G621 rear. */
    uint8_t sourceGolemForm; /* G609/G612 front, G610 profile or G611 rear. */
    float creaturePhase;
    float creatureAttack;
    unsigned int creatureDrawSequence;
    /* Previous successfully presented pose of this same group member. */
    uint8_t hasPreviousCreaturePose;
    uint8_t previousCreatureFacing;
    uint8_t sourceMaterializerForm; /* DM1MaterializerForm selected from the PC34 receipt. */
    uint8_t sourceWallRing; /* G272 fixed to a wall, no floor or inventory Thing. */
    float previousCreaturePhase, previousCreatureAttack;
    float previousCreatureWidth, previousCreatureHeight;
    /* For a jointed body, before any fit of the shared mesh to a graphic:
     * world size of one D1 source pixel (0 when unknown), the height of the
     * graphic's lowest row and how far the live strike has come. */
    float bodyPixel,bodyFloor,bodyStrike,previousBodyStrike;
    uint8_t stonePlaced; /* Size and place already belong to the stone camera. */
} Dm1ModernPrimitive;

/* Source metadata only. Door renderers remain gated pending art validation. */
enum { DM1_MODERN_ROOMS=48, DM1_MODERN_FITTINGS=32, DM1_MODERN_FIRES=6 };
/* The texts that a view can show, and the size of the wall ahead (G0163 D1C). */
enum { DM1_MODERN_TEXTS=16, DM1_MODERN_TEXT_W=160, DM1_MODERN_TEXT_H=111,
       DM1_MODERN_TEXT_FLOOR=4 }; /* In place of a face: a mark in the floor. */

typedef struct Dm1ModernSourceDoor {
    uint8_t present;
    uint8_t rawSquare;       /* State bits 0..2; NS orientation bit 3. */
    uint8_t thingPresent;
    uint8_t artType;         /* Decoded source door set 0 or 1. */
    uint8_t ornamentOrdinal;
    uint8_t vertical;
    uint8_t button;
    uint8_t mapDoorSet;     /* DoorThing.Type selects Map.DoorSet0 or 1. */
    int16_t frontGraphic[3]; /* Source D1, D2, D3 panel graphic IDs. */
    uint8_t panelPreviewMaterialId; /* Fixture-only GPU panel; 0 disables. */
    uint8_t panelPreviewDepthIndex;  /* Fixture D1/D2/D3 panel. */
    uint8_t panelPreviewDoorState;   /* Fixture C696 study 0..5; 4 is closed. */
    uint8_t seeThrough;              /* Side band only: draw no solid leaf. */
} Dm1ModernSourceDoor;

enum { DM1_MUMMY_BEHIND_GRATE=1, DM1_MUMMY_BEYOND_THRESHOLD=2 };

/* PC34 D1C G438 fits a 32 by 32 crop of the 224 by 136 owner page. */
enum { DM1_PUDDLE_X=105, DM1_PUDDLE_Y=96 };

typedef struct Dm1ModernScene {
    uint8_t solid[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    uint8_t materialId[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    uint8_t sourceClass[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    /* Optional horizontal water surfaces at the ordinary floor height.
     * Normally indexed by world cell. With sourcePuddle set, indexed by
     * source pixel relative to DM1_PUDDLE_X/Y, never by world cell. */
    uint8_t planarWater[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    float waterTimeSeconds;
    /* Optional final 224x136 PC34 wall/floor/ceiling owner page. */
    const uint8_t *sourceSurfaceOwner;
    unsigned int sourceSurfaceOwnerStride;
    uint8_t sourceStoneLight; /* Current F0104/F0105 wall material luminance. */
    uint8_t sourceRoomWhite; /* Active PC34 white for built-in room light. */
    uint8_t sourceFramePaint; /* Undimmed door jambs occupy the ornament page. */
    uint8_t sourceMummyFloor; /* Verified G822/G819/G823 corridor floor. */
    /* Optional native 224x136 RGBA wall-ornament page. Alpha marks source
     * ornament pixels; later dynamic geometry still depth-tests normally. */
    const uint8_t *sourceWallOrnamentsRgba;
    /* Modern-only edge-aware reconstruction of source surface colors.
     * Ownership remains the original nearest source texel. */
    int sourceSmoothSurfaces;
    /* Stop rays at the grid edge when an open source boundary is reached. */
    int worldBoundaryWalls;
    /* Side-band target that also draws every modelled Thing in view, not
     * only the individually reviewed placements. Set by the 32:9 presenter. */
    uint8_t lateralWorld;
    /* Visible source columns of a 712-column side view: the renderer may
     * skip everything outside [lateralOuter,lateralInner) and its mirror
     * image. Zero draws every column. */
    uint16_t lateralOuter,lateralInner;
    /* The game's own Modern view asks the GPU for carved stone and a party
     * torch. The CPU reference and direct callers ignore it. */
    uint8_t carvedStone;
    /* Wall faces with a niche or a flight of stairs behind them. Face 0 looks
     * north, 1 east, 2 south and 3 west. Kinds are in dm1_modern_room_gl.inc. */
    int roomCount;
    /* The party stands on stairs up (1) or down (-1) and sees their rails. */
    int stairRail;
    /* Wall square right ahead whose face fills only the picture of G0163
     * D1C, so that models beside it stay in view. X is one-based, 0 is none. */
    int narrowWallX,narrowWallZ;
    /* Squares below an open pit (DUNGEON.C F0154), one bit per x. */
    uint32_t ceilingPit[DM1_MODERN_GRID_SIZE];
    /* What is set into the floor of a square (Dm1ModernFloorSet). */
    /* A closed door square more than three squares ahead has 1 + its door set. */
    uint8_t floorSet[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    /* Squares here are signed: the walls around a map lie at -1 when it begins
     * at column or row 0, and they carry ornaments too (DUNGEON.C F0172). */
    struct { int16_t x,z; uint8_t face,kind; } room[DM1_MODERN_ROOMS];
    /* Texts cut into wall faces, with faces as above. Each has a page of 224
     * x DM1_MODERN_TEXT_H RGBA pixels, one after the other: red is the depth
     * of the cut and green its lit edge. Hash tells the pages apart.
     * A code above 0 marks the colors of a wall fitting instead,
     * with the material code of its pixels. */
    int textCount;
    struct { int16_t x,z; uint8_t face,code; uint32_t hash; } text[DM1_MODERN_TEXTS];
    const uint8_t *textPages;
    /* Modelled wall fittings (dm1_modern_fittings.h), with faces as above and
     * the rectangle of the graphic in the picture of a wall one square ahead. */
    int fittingCount;
    struct { int16_t x,z; uint8_t face,kind; float left,top,width,height; } fitting[DM1_MODERN_FITTINGS];
    /* Burning creatures whose own picture is another view, so that the side
     * bands take their light: place on the stone with strength, and color. */
    int fireCount;
    float fireAt[DM1_MODERN_FIRES][4],fireColor[DM1_MODERN_FIRES][4];
    Dm1ModernSourceDoor sourceDoor[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    Dm1ModernMaterial materials[DM1_MODERN_MATERIAL_CAPACITY];
    float srgbToLinear[256];
    /* The three stone tiles are immutable and shared across scene instances. */
    const uint8_t *proceduralAlbedo[3];
    const uint8_t *proceduralNormal[3];
    const uint8_t *proceduralSurfaceRoughness[3];
    /* Neutral, class-specific placeholders for source primitives. */
    uint8_t proceduralObjectAlbedo[3][DM1_MODERN_PROCEDURAL_TILE_SIZE *
                                     DM1_MODERN_PROCEDURAL_TILE_SIZE * 4];
    uint8_t proceduralObjectNormal[3][DM1_MODERN_PROCEDURAL_TILE_SIZE *
                                     DM1_MODERN_PROCEDURAL_TILE_SIZE * 4];
    uint8_t proceduralObjectRoughness[3][DM1_MODERN_PROCEDURAL_TILE_SIZE *
                                        DM1_MODERN_PROCEDURAL_TILE_SIZE * 4];
    /* Flat PBR inputs for the exact source-owned item sprite (material 6). */
    uint8_t sourceItemNormal[4];
    uint8_t sourceItemRoughness[4];
    uint8_t proceduralRoughness[DM1_MODERN_MATERIAL_CAPACITY][16];
    uint8_t floorMaterialId;
    uint8_t sourcePuddle;
    /* Explicit authored water ownership. Disabled by default. Only fragments
     * with this material ID on the horizontal plane receive planar reflection. */
    int planarWaterEnabled;
    uint8_t planarWaterMaterialId;
    float planarWaterHeight;
    float planarWaterRippleStrength; /* 0 is flat, 1 is a subtle world-anchored ripple. */
    uint8_t ceilingMaterialId;
    uint8_t sourceFlaskStack; /* Restored F0115 floor stack ending in a clear flask. */
    uint8_t sourceCeilingLight; /* Filtered G79 bounce on the built-in ceiling. */
    float environmentColor[3];
    Dm1ModernAtmosphere atmosphere;
    Dm1ModernCanopy canopy;
    Dm1ModernEnvironment environment;
    const Dm1ModernSpecularEnvironment *specularEnvironment;
    float lightDirection[3];
    float lightColor[3];
    float lightIntensity;
    float sourceCeilingBounce; /* Optional source-lit indirect irradiance. */
    float pointLightPosition[3];
    float pointLightColor[3];
    float pointLightIntensity;
    float pointLightRadius;
    int pointLightPhysical; /* Inverse-square attenuation with a smooth radius cutoff. */
    float pointShadowSoftnessRadians; /* Optional 3-tap angular penumbra approximation. */
    float primitiveContactShadowStrength; /* Optional soft 2.5D floor shadow; 0 disables. */
    float creatureMeshDetailStrength; /* Optional procedural mesh normal/roughness detail, 0 disables. */
    Dm1ModernPrimitive primitives[DM1_MODERN_PRIMITIVE_CAPACITY];
    int primitiveCount;
    float sourceStaticHdrScale; /* Optional final wall/floor/ceiling HDR scale. */
    /* Optional 224x136 source luminance detail, sharing the owner page stride.
     * 128 is neutral. The caller retains the page until rendering completes. */
    const uint8_t *sourceSurfaceDetail;
    /* Optional source display luminance, with the owner page stride. */
    const uint8_t *sourceSurfaceLuminance;
    /* Calibrate the opt-in source Mummy's shaded luminance from its cutout. */
    int sourceMummyLuminance;
    int sourceWallLuminance; /* Calibrate source-owned wall ornament shading. */
    int sourceWallTemporal; /* Reject changed source ornament luminance in history. */
    int sourceDoorLuminance; /* Calibrate authenticated panel preview shading. */
    /* Optional 224x136 wall fitting relief. Both slopes are biased by 4.
     * Iron uses right + 16*up, stone 144 + right + 9*up. Codes 253..255
     * select the water surface, timber and ordinary wall respectively. */
    const uint8_t *sourceWallBevel;
    /* Optional packed 224x136 G78 tangent slopes and joint depth.
     * Three bytes per pixel, flat is (128,128,0). Valid only for the built-in source floor. */
    const uint8_t *sourceFloorRelief;
    /* Optional owner-stride G78/G79 and wall light when the full presenter
     * calibrates other materials separately. */
    const uint8_t *sourcePlaneLuminance;
    Dm1ModernSkyAperture skyAperture;
} Dm1ModernScene;

/* F0337 selects the active VGA dungeon bank. Its white is index 15
 * in that bank. Do not reapply the display palette to source art. */
static inline void dm1_modern_source_room_light(Dm1ModernScene *s,const uint8_t palette[256][3])
{
    const uint8_t *white=palette[16+15];
    if(s->sourceStoneLight && s->sourceCeilingLight && white[0] &&
       white[0]==white[1] && white[0]==white[2])s->sourceRoomWhite=white[0];
}

/* Use the calibrated F0337 room bank for the air as well as the
 * stone. The atmospheric volume adds no independent light source. */
static inline void dm1_modern_source_atmosphere(Dm1ModernScene *s)
{
    if(s->sourceStoneLight && s->sourceCeilingLight){
        s->atmosphere.density=0.045f;
        s->atmosphere.heightFalloff=1.2f;
        s->atmosphere.maxOpacity=0.115f;
    }
}

static inline int dm1_modern_source_floor_active(const Dm1ModernScene *s)
{
    const Dm1ModernMaterial *floor=&s->materials[1];
    return s->sourceFloorRelief && s->sourceSmoothSurfaces &&
        (s->sourceSurfaceLuminance || s->sourcePlaneLuminance) &&
        !s->sourceSurfaceDetail &&
        floor->albedo.rgba8 && floor->albedo.rgba8==s->proceduralAlbedo[1] &&
        floor->normal.rgba8 && floor->normal.rgba8==s->proceduralNormal[1] &&
        floor->roughnessMap.rgba8 &&
        floor->roughnessMap.rgba8==s->proceduralSurfaceRoughness[1];
}

static inline int dm1_modern_source_stone_active(const Dm1ModernScene *s)
{
    const Dm1ModernMaterial *m=&s->materials[0];
    return dm1_modern_source_floor_active(s) && m->albedo.rgba8 &&
        m->albedo.rgba8==s->proceduralAlbedo[0] &&
        m->normal.rgba8==s->proceduralNormal[0] &&
        m->roughnessMap.rgba8==s->proceduralSurfaceRoughness[0];
}

/* The built-in stone face is 0.88 sRGB, about 0.76 in linear light.
 * Use that diffuse response as the reference for a white light probe. */
static inline float dm1_modern_ceiling_reference(const Dm1ModernScene *s)
{
    const float *c=s->materials[7].baseColor;
    return s->sourceCeilingLight ? 0.76f*(0.2126f*c[0]+0.7152f*c[1]+0.0722f*c[2]) : 0.0f;
}

/* ReDMCSB DUNGEON.C F0172:2698-2703. The same orientation test
 * controls front slabs and the sight line through a side door. */
static inline int dm1_modern_source_door_side(const Dm1ModernScene *scene,
    int x, int z, int viewWestEast)
{
    return scene->sourceClass[z][x]==4 && scene->sourceDoor[z][x].present &&
        (((scene->sourceDoor[z][x].rawSquare&0x08)!=0)==viewWestEast);
}

/* ReDMCSB DUNVIEW.C F0128:8466-8482 has no stair or door panel
 * pass beyond D3. Continue the F0098 floor instead of lifting a
 * distant tread. Keep the recessed door depth without painting a
 * panel across the source-owned floor. */
static inline int dm1_modern_source_beyond_d3(const Dm1ModernScene *s,
    float cameraX,float cameraZ,int x,int z)
{
    float dx=x+0.5f-cameraX,dz=z+0.5f-cameraZ;
    return s->sourceSurfaceOwner && s->sourceSurfaceLuminance && s->sourceSmoothSurfaces &&
        (dx>=4.0f || dx<=-4.0f || dz>=4.0f || dz<=-4.0f);
}

/* F0151:1445-1475 supplies a wall beyond the grid. A side door can be
 * solid for movement while exposing that wall to the camera. */
static inline int dm1_modern_open_boundary_cell(const Dm1ModernScene *scene,
    int x, int z, int viewWestEast)
{
    return !scene->solid[z][x] || dm1_modern_source_door_side(scene,x,z,viewWestEast);
}

/* Build a bounded, per-owner luminance modulation page from the indexed
 * viewport. The palette contains 8-bit RGB. Unowned pixels remain neutral. */
int dm1_modern_source_detail_build(uint8_t *detail, unsigned detailStride,
    const uint8_t *owner, unsigned ownerStride, const uint8_t *indexed,
    unsigned indexedStride, const uint8_t palette[256][3]);
int dm1_modern_source_luminance_build(uint8_t *luminance, unsigned stride,
    const uint8_t *owner, unsigned ownerStride, const uint8_t *indexed,
    unsigned indexedStride, const uint8_t palette[256][3]);

/* Reconstruct the distant F0098 floor from a packed 224x136 working
 * luminance page. Leave other owners and optional F0108 marks intact. */
void dm1_modern_filter_distant_floor(uint8_t *luma,const uint8_t *owner,
    const uint8_t *marks,float fieldOfViewRadians);

/* Filter G79 dither in a packed 224x136 working luminance page.
 * Bind the result only to the source-owned built-in ceiling. */
void dm1_modern_source_ceiling_light(Dm1ModernScene *scene,uint8_t *luma);

/* G78 uses the restored indexed floor and undimmed VGA palette for relief.
 * Only filter the packed active luminance page inside the same floor owner. */
void dm1_modern_source_floor_relief(uint8_t *slopes,uint8_t *luma,
    const uint8_t *owner,const uint8_t *marks,const uint8_t *indexed,
    unsigned stride,const uint8_t rgb6[256][3],unsigned direction,float fov);

/* One RGBA8 entry per output column. R selects the wall plane at the
 * jittered center. G and B select its two horizontal supersamples. */
int dm1_modern_source_wall_columns(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, int width, int supersample,
    uint8_t *columns, size_t capacity);

#define DM1_MODERN_SOURCE_MAX_SCALE 12

/* Ownership, visibility and detail stay on the PC34 224x136 page.
 * Each texel maps to an even square of 2 to 12 native samples per side.
 * Return zero for unsupported dimensions, including mismatched axes. */
static inline int dm1_modern_source_pixel_scale(int width, int height)
{
    if (width < 2 * 224 || width > DM1_MODERN_SOURCE_MAX_SCALE * 224 || width % (2 * 224)) return 0;
    int scale = width / 224;
    return height == scale * 136 ? scale : 0;
}

/* The final G501/G579 is at most 16x18 PC34 pixels. Include one texel
 * around it for the projected mesh and subpixel camera jitter. */
typedef struct Dm1ModernFlaskRect { int x,y,w,h; } Dm1ModernFlaskRect;
static inline int dm1_modern_flask_rect(const Dm1ModernScene *s,
    const Dm1ModernPrimitive *p, int scale, Dm1ModernFlaskRect *out)
{
    if(!s->sourceFlaskStack || !s->sourceSurfaceLuminance || scale<=0 ||
       s->primitiveCount<2 || s->primitiveCount>DM1_MODERN_PRIMITIVE_CAPACITY ||
       p!=&s->primitives[s->primitiveCount-1] || !p->sourceItemMesh ||
       !p->sourceVisibility.rgba8 || p->materialId!=13 ||
       p->sprite.width<1 || p->sprite.width>16 ||
       p->sprite.height<1 || p->sprite.height>18)return 0;
    int x=p->sourceMaskX,y=p->sourceMaskY-33;
    int right=x+p->sprite.width,bottom=y+p->sprite.height;
    if(x<0 || y<0 || right>224 || bottom>136)return 0;
    if(x>0)x--;
    if(y>0)y--;
    if(right<224)right++;
    if(bottom<136)bottom++;
    out->x=x*scale;out->y=y*scale;
    out->w=(right-x)*scale;out->h=(bottom-y)*scale;
    return 1;
}

/* The central source pass has separate scale and ownership limits. */
enum { DM1_LATERAL_CPU_MAX_SCALE=4, DM1_LATERAL_GPU_MAX_SCALE=11 };

/* A reviewed side Thing has no central sprite or mask. Keep
 * the exception to the PC34 viewport rule on the lateral target. */
static inline int dm1_modern_lateral_mesh(const Dm1ModernScene *scene,
    const Dm1ModernPrimitive *p, int width, int height)
{
    if(!scene->worldBoundaryWalls || scene->sourceSurfaceOwner ||
       height<200 || height>200*DM1_LATERAL_GPU_MAX_SCALE ||
       height%200 || width!=712*(height/200))return 0;
    if(scene->lateralWorld){
        /* Each mesh is independent here. Screen-space masks belong to the
         * central viewport and must already have been removed. */
        if(p->sourceMummyExtrusion || p->sourceCreatureVolume ||
           p->sprite.rgba8 || p->sourceVisibility.rgba8)return 0;
        if(p->kind==DM1_MODERN_ITEM)
            return p->materialId==13 && p->sourceItemMesh &&
                !p->sourceCreatureMesh && p->sourceItemFacing<=3;
        return p->kind==DM1_MODERN_CREATURE && p->materialId==6 &&
            p->sourceCreatureMesh && !p->sourceItemMesh && p->sourceCreatureFacing<=3;
    }
    if(scene->primitiveCount<1 || scene->primitiveCount>2)return 0;
    if(scene->primitiveCount==2){
        /* The reviewed Vexirk and Screamer pairs occupy the NE and
         * NW quarters of one square. Require matching creature types. */
        const Dm1ModernPrimitive *a=scene->primitives,*b=a+1;
        if((p!=a && p!=b) || (a->sourceCreatureType!=14 && a->sourceCreatureType!=6) ||
           b->sourceCreatureType!=a->sourceCreatureType ||
           a->x!=b->x+0.5f || a->z!=b->z)return 0;
    }
    for(int i=0;i<scene->primitiveCount;i++){
        const Dm1ModernPrimitive *q=scene->primitiveCount==1?p:&scene->primitives[i];
        if(q->sourceMummyExtrusion || q->sourceCreatureVolume ||
           q->sprite.rgba8 || q->sourceVisibility.rgba8)return 0;
        if(q->kind==DM1_MODERN_ITEM)
            return scene->primitiveCount==1 && q->materialId==13 &&
                q->sourceItemMesh && !q->sourceCreatureMesh;
        if(q->kind!=DM1_MODERN_CREATURE || q->materialId!=6 ||
           !q->sourceCreatureMesh || q->sourceItemMesh ||
           ((q->sourceCreatureType<5 || q->sourceCreatureType>8) &&
            q->sourceCreatureType!=10 && q->sourceCreatureType!=14 && q->sourceCreatureType!=22) ||
           q->sourceCreatureFacing>3 || q->creatureAttack!=0.0f)return 0;
    }
    return 1;
}

static inline int dm1_modern_lateral_item(const Dm1ModernScene *scene,
    const Dm1ModernPrimitive *p, int width, int height)
{
    return p->kind==DM1_MODERN_ITEM && dm1_modern_lateral_mesh(scene,p,width,height);
}

/* Frame velocities and camera jitter are expressed in native output pixels. */
typedef struct Dm1ModernFrame {
    int width;
    int height;
    float *hdrRgb;        /* width * height * 3 linear floats */
    float *depth;         /* width * height, view-space distance */
    float *normalXyz;     /* width * height * 3 world-space normals */
    float *velocityXy;    /* width * height * 2 pixel displacement */
    uint16_t *materialId; /* width * height */
} Dm1ModernFrame;

/* Optional small, top-down material ID readback for overlays that lie
 * behind projected geometry. Coordinates are in scene pixels. */
typedef struct Dm1ModernMaterialRegion {
    int x,y,width,height;
    uint16_t *ids;
    size_t capacity; /* Number of uint16_t samples. */
    int valid;
    float *depth;    /* Optional distances, as many as ids. */
} Dm1ModernMaterialRegion;

/* Optional second presentation attachment. The renderer owns the pixels.
 * GL rows start at the bottom. Alpha zero requests the resolved SDR sample
 * at a source silhouette edge. Capacity counts complete RGBA16F pixels. */
typedef struct Dm1ModernHdrPlane {
    uint16_t *pixels;
    size_t capacity;
    int width,height;
    float headroom;
    int brightness,valid;
} Dm1ModernHdrPlane;

typedef struct Dm1ModernPostFx {
    float bloomStrength;      /* 0..1, local bright-pass diffusion */
    float bloomThreshold;     /* linear HDR threshold */
    float motionBlurStrength; /* 0..1, velocity sampling */
    float contactAoStrength;  /* 0..1, screen-space depth approximation */
    int gaussianBloom;        /* Optional 3x3 bright-pass kernel. */
    float motionJitterX, motionJitterY; /* Current minus previous camera jitter. */
    int motionBlurQuality; /* 1 enables depth-aware subpixel five-tap blur. */
    Dm1ModernMaterialRegion *materialRegion; /* Optional caller-owned output. */
    float dofFocusDistance; /* Forward camera distance in world units. */
    float dofAperture; /* Maximum background blur radius at 448 pixels wide. */
    Dm1ModernHdrPlane *hdrOutput;
} Dm1ModernPostFx;

typedef struct Dm1ModernExposure {
    float value;
    int valid;
} Dm1ModernExposure;

typedef struct Dm1ModernExposureSettings {
    float middleGray;      /* Linear scene luminance target, e.g. 0.18. */
    float minimum;         /* Minimum output exposure. */
    float maximum;         /* Maximum output exposure. */
    float adaptationRate;  /* Exponential approach rate per second. */
} Dm1ModernExposureSettings;

typedef struct Dm1ModernTemporalHistory {
    int width;
    int height;
    float *hdrRgb;    /* Caller-owned width * height * 3 floats. */
    float *depth;     /* Caller-owned width * height floats. */
    float *normalXyz; /* Caller-owned width * height * 3 floats. */
    int valid;
    uint16_t *materialId; /* Optional caller-owned width * height IDs. */
} Dm1ModernTemporalHistory;

void dm1_modern_scene_init(Dm1ModernScene *scene);
int dm1_modern_scene_set_cell(Dm1ModernScene *scene, int x, int z,
                              int solid, unsigned materialId);
int dm1_modern_scene_set_source_door(Dm1ModernScene *scene,int x,int z,
                                      const Dm1ModernSourceDoor *source);
int dm1_modern_scene_add_primitive(Dm1ModernScene *scene,
                                    const Dm1ModernPrimitive *primitive);
/* Invert the 224x136 PC34 viewport projection for a reviewed creature
 * bitmap. The caller must authenticate source owner, pose, and visibility. */
int dm1_modern_source_creature_from_pc34_rect(
    const Dm1ModernCamera *camera, float sourceDepth,
    int sourceX, int sourceY, int sourceW, int sourceH,
    uint8_t creatureType, const Dm1ModernTexture *sprite,
    Dm1ModernPrimitive *outPrimitive);
/* Apply only to the mesh after binding the source rectangle. */
void dm1_modern_fit_materializer(Dm1ModernPrimitive *p, int partyFacing,
    int depthIndex, int graphicsId, int mirrored, int width, int height);
void dm1_modern_fit_water_elemental(Dm1ModernPrimitive *p, float sourceDepth);
int dm1_modern_specular_environment_build(Dm1ModernSpecularEnvironment *owned,
                                    const Dm1ModernEnvironment *environment,
                                    const float fallbackRgb[3]);
void dm1_modern_specular_environment_destroy(Dm1ModernSpecularEnvironment *owned);
int dm1_modern_contact_shadows(const Dm1ModernScene *scene,
                                 const Dm1ModernCamera *camera,
                                 const Dm1ModernFrame *frame);
int dm1_modern_scene_render(const Dm1ModernScene *scene,
                            const Dm1ModernCamera *camera,
                            const Dm1ModernFrame *frame);
/* Render only the lateral world-surface bands around a centered source view.
 * centerWidth is that view's pixel width at the same height and focal length.
 * The frame's center is untouched. The caller supplies distinct reusable
 * scene storage and composites the central source view and HUD separately.
 * Screen-space source pages and primitives are excluded from the side pass.
 * This API does not provide side-object ownership or GPU rendering. */
int dm1_modern_scene_render_lateral(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const Dm1ModernFrame *frame,
    int centerWidth,Dm1ModernScene *workspace);
/* As above, with an off-center source viewport. The source camera is
 * projected at centerLeft + centerWidth/2 in the output frame. */
/* Prepare world-only geometry and a widened camera for either backend.
 * Central screen-space source pages and primitives are excluded. */
int dm1_modern_scene_prepare_lateral(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,int frameWidth,int centerLeft,int centerWidth,
    Dm1ModernScene *workspace,Dm1ModernCamera *wide);
int dm1_modern_scene_render_lateral_at(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const Dm1ModernFrame *frame,
    int centerLeft,int centerWidth,Dm1ModernScene *workspace);
/* Apply a same-frame 224x136 PC34 static ownership page to a 2x Modern
 * render. Geometric depth, colors, velocity and object material IDs remain
 * intact. Values are 0 source object, 1 wall, 2 floor, 3 ceiling. */
int dm1_modern_scene_apply_source_static_ownership(
    Dm1ModernFrame *frame, const uint8_t *ownership,
    unsigned int ownershipStride);
/* Explicit fixture-only CPU panel overlay. The caller supplies authenticated
 * C696 slices; the live scene renderer never calls this function. */
int dm1_modern_scene_overlay_panel_preview(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, const Dm1ModernPanelSlice *slices,
    int sliceCount, const Dm1ModernFrame *frame);
int dm1_modern_tonemap_rgba8(const Dm1ModernFrame *frame,
                             uint8_t *rgba8, int strideBytes, float exposure);
/* Optional shared HDR eye adaptation. Samples every other pixel in each axis,
 * trims the lowest/highest 5% of a 64-bin log-luminance histogram, and updates
 * caller-owned exposure. Reset on camera cuts or when changing scenes. */
void dm1_modern_exposure_reset(Dm1ModernExposure *state);
int dm1_modern_exposure_update(const Dm1ModernFrame *frame,
                                Dm1ModernExposure *state,
                                const Dm1ModernExposureSettings *settings,
                                float deltaSeconds);
int dm1_modern_postprocess(Dm1ModernFrame *frame, float *scratchHdrRgb,
                            const Dm1ModernPostFx *settings);
void dm1_modern_temporal_reset(Dm1ModernTemporalHistory *history);
/* Eight-sample Halton sequence centered on the pixel. Index starts at zero. */
void dm1_modern_halton_jitter(uint32_t frameIndex,float *x,float *y);
void dm1_modern_camera_advance_jitter(Dm1ModernCamera *camera,uint32_t frameIndex);
int dm1_modern_temporal_resolve(Dm1ModernFrame *frame,
                                 Dm1ModernTemporalHistory *history,
                                 float *scratchHdrRgb, float historyWeight);
/* Reject history taps whose source luminance detail changed. Both detail
 * pages are 224x136 bytes. The history page is updated after resolving. */
int dm1_modern_temporal_resolve_source_detail(Dm1ModernFrame *frame,
    Dm1ModernTemporalHistory *history, float *scratchHdrRgb, float historyWeight,
    const uint8_t *detail, uint8_t *historyDetail);

/* Merge opaque source ornament luminance into a 224x136 temporal detail page. */
int dm1_modern_wall_temporal_detail(uint8_t *out,const uint8_t *staticLuminance,
    const uint8_t *ornaments);
int dm1_modern_temporal_resolve_source_ornaments(Dm1ModernFrame *frame,
    Dm1ModernTemporalHistory *history,float *scratch,float historyWeight,
    const uint8_t *detail,uint8_t *historyDetail);

#ifdef __cplusplus
}
#endif

#endif
