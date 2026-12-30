#ifndef DM1_MODERN_CREATURE_TRANSFORM_H
#define DM1_MODERN_CREATURE_TRANSFORM_H

#include "dm1_modern_vexirk_palette.h"
#include "dm1_modern_creature_mesh.h"
#include "dm1_modern_rig_manifest.h"
#include "dm1_modern_scene.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Render-thread cache. Quantized phases bound rebuild work and ensure the
 * CPU and GPU use identical poses. Pointers remain valid until cache eviction. */
static inline const DM1ModernCreatureMesh *dm1_creature_cached_pose(
    int type, float phase, float attack, int form)
{
    enum { SLOTS=64, PHASES=16 };
    typedef struct Entry {
        int type, phase, attack, form;
        unsigned age;
        DM1ModernCreatureMesh *mesh;
    } Entry;
    static Entry entries[SLOTS];
    static unsigned clock;
    int slot=0, q, strike;
    if(type<0||type>=DM1_MODERN_CREATURE_TYPES||!isfinite(phase)||
       !isfinite(attack))return NULL;
    q=(int)floorf(fmodf(fabsf(phase),6.28318530718f)*
                  (PHASES/6.28318530718f))%PHASES;
    strike=attack>=0.5f;
    /* The Bob gait translates the orb. That motion cancels when
     * independently fitting it to the fixed rear rectangle. */
    if (type==19 && form==DM1_MATERIALIZER_CORE) q=strike=0;
    if (type==19 && form==DM1_MATERIALIZER_SPARKS) strike=0;
    ++clock;
    for(int i=0;i<SLOTS;i++){
        if(entries[i].mesh&&entries[i].type==type&&entries[i].phase==q&&
           entries[i].attack==strike&&entries[i].form==form){
            entries[i].age=clock;
            return entries[i].mesh;
        }
        if(!entries[i].mesh||entries[i].age<entries[slot].age)slot=i;
    }
    if(!entries[slot].mesh)entries[slot].mesh=malloc(sizeof(*entries[slot].mesh));
    if(!entries[slot].mesh)return NULL;
    float angle=q*(6.28318530718f/PHASES);
    int built=type==13 && form ? dm1_modern_couatl_mesh(form,angle,entries[slot].mesh) :
        type==9 && form ? dm1_modern_golem_mesh(form,angle,entries[slot].mesh) :
        type==12 && form ? dm1_modern_skeleton_mesh(form,angle,entries[slot].mesh) :
        type==16 && form ? dm1_modern_trolin_mesh(form,angle,entries[slot].mesh) :
        type==18 && form ? dm1_modern_armour_mesh(form,angle,entries[slot].mesh) :
        form ? dm1_modern_materializer_mesh(form,angle,entries[slot].mesh) :
        dm1_modern_rig_build_pose(type,angle,(float)strike,NULL,0,entries[slot].mesh);
    if(!built){
        free(entries[slot].mesh);entries[slot].mesh=NULL;
        return NULL;
    }
    entries[slot].form=form;
    entries[slot].type=type;entries[slot].phase=q;entries[slot].attack=strike;entries[slot].age=clock;
    return entries[slot].mesh;
}

static inline const DM1ModernCreatureMesh *dm1_creature_cached_mesh(
    int type, float phase, float attack)
{
    return dm1_creature_cached_pose(type, phase, attack, 0);
}

static inline const DM1ModernCreatureMesh *dm1_creature_draw_mesh(
    const Dm1ModernPrimitive *p, float phase, float attack)
{
    return dm1_creature_cached_pose(p->sourceCreatureType, phase, attack,
        p->sourceCreatureType == 19 ? p->sourceMaterializerForm :
        p->sourceCreatureType == 13 ? p->sourceCouatlForm :
        p->sourceCreatureType == 9 ? p->sourceGolemForm :
        p->sourceCreatureType == 12 ? p->sourceSkeletonForm :
        p->sourceCreatureType == 16 ? p->sourceTrolinForm :
        p->sourceCreatureType == 18 ? p->sourceArmourForm : 0);
}

/* Fit a directional mesh to the source draw's projected bounds. */
static inline float dm1_creature_horizontal_scale(
    const DM1ModernCreatureMesh *mesh, float width)
{
    float radiusSquared = 0.0f;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        const DM1ModernCreatureVertex *v = &mesh->vertices[i];
        radiusSquared = fmaxf(radiusSquared, v->x*v->x + v->z*v->z);
    }
    float radius = sqrtf(radiusSquared);
    return radius > 0.0001f ? width / (2.0f * radius) : 0.0f;
}

/* Stabilize the scale across directional and attack sprite changes. */
static inline float dm1_creature_pose_horizontal_scale(
    const DM1ModernCreatureMesh *mesh, float width, float height, int type)
{
    /* The 2.47-unit resting profile occupies 105 of G585's
     * 112 columns. Keep this scale when the G587 sting reaches out. */
    if (type == 0) return width * (105.0f / 112.0f) / 2.47f;
    /* G607 spans 60 of 64 columns. G608 opens the hands to the full
     * width, retaining the scale of the 1.312-unit shroud. */
    if (type == 8) return width / 1.312f;
    /* The Slime's siphons, Rockpile's arcs and Mummy's
     * hands extend beyond the rest volume. Keep their scale on attack. */
    if (type == 1 || type == 7 || type == 10) {
        const DM1ModernCreatureImport *asset = dm1_modern_creature_import(type);
        if (asset) return dm1_creature_horizontal_scale(asset->rest, width);
    }
    /* G617 and G618 share a 53-pixel coal bed in a 64-pixel frame.
     * Fit it once against the rest shape so the flaring tips cannot
     * shrink the entire fire as they move. */
    if (type == 11) {
        const DM1ModernCreatureImport *fire = dm1_modern_creature_import(type);
        if (fire) return dm1_creature_horizontal_scale(fire->rest, width * (53.0f/64.0f));
    }
    /* The luminous orb fits the same 15 columns through G647–650.
     * Only the independently fitted G649 scales by its own diameter. */
    if (type == 19 && mesh->vertexCount > DM1_MATERIALIZER_CORE_VERTICES) return width / (1.8f * 64.0f/84.0f);
    /* G653-G656 use 112 columns. Keep the leg span constant as
     * the knees open outward and the claws unfold. */
    if (type == 21) return width * (103.0f / 112.0f) / 2.45f;
    /* G657-G660 are 64 wide and 87-89 high. Keep the span as the Demon
     * uncurls both arms and leans forward in the attack pose. */
    if (type == 22) return width / (1.8f * 64.0f/89.0f);
    /* G661-G664 are 64 columns wide. Fit the front and back to the
     * same 96-row frame as the cuffs rise and both edges billow. */
    if (type == 23) return width / (1.8f * 64.0f/96.0f);
    /* G669 leaves six empty columns either side of the flared hem.
     * Scale the folded sleeves and boots against the 93-row figure. */
    if (type == 25) return height / 1.8f;
    /* G619-G622 are all 64 pixels wide. Use the 80-pixel standing
     * height to keep the skeleton proportional while its arms pivot. */
    if (type == 12) return width / (1.8f * 64.0f/80.0f);
    /* G623/G625 are 64x96, G624 is 112x93 and G626 is 64x90.
     * Keep the same body scale as the wings beat and jaws open. */
    if (type == 13) return height / 1.8f;
    /* ReDMCSB DUNVIEW.C G0219:1641. The Vexirk occupies 30 columns
     * in G627/G629, 29 in the 32-wide G628, and 60 including the sparks
     * in G630. Preserve the robe scale across all four frames. */
    if (type == 14) return height / 1.8f;
    /* G635-G638 all span 64 columns. Keep the 83-row standing
     * scale as the Trolin lowers the club into the 74-row strike. */
    if (type == 16) return width / (1.8f * 64.0f/83.0f);
    /* G643–646 share a 64 by 89 frame. Preserve shoulder width
     * as the two blades rotate into and out of the picture plane. */
    if (type == 18) return width / 1.94f;
    /* G632 shows the full length of the worm in a 112x43 profile.
     * G631, G633 and G634 keep a narrower 64-pixel frontal width. */
    if (type == 15) {
        float tail = 0.0f, jaw = 0.0f;
        for (unsigned i = 0; i < mesh->vertexCount; ++i) {
            tail = fminf(tail, mesh->vertices[i].z);
            jaw = fmaxf(jaw, mesh->vertices[i].z);
        }
        float length = width > height * 2.0f ? width : width * 112.0f/64.0f;
        return jaw - tail > 0.0001f ? length / (jaw - tail) : 0.0f;
    }
    /* G596/G598/G599 are 64 square. G597 is 112 wide because the
     * long body turns sideways. Preserve its scale across all four. */
    if (type == 4 && dm1_modern_creature_import(type))
        return fminf(width, height) / 1.8f;
    /* Ruster front/rear frames are 48x49, while the profile is 80x49.
     * The common height preserves its longer body and tail in both. */
    if (type == 5 && dm1_modern_creature_import(type))
        return fminf(width / (1.8f * 48.0f/49.0f), height / 1.8f);
    /* G590–G592 share a 48x48 frame. The raised hand reaches 1.00
     * forward while either heel reaches 0.99 behind. Fit that stride
     * with a small margin instead of using the narrower arm span. */
    if (type == 2 && dm1_modern_creature_import(type)) return width / 2.03f;
    /* Keep the shoulders at the same scale as the G612 grip moves
     * forward. The G639-G642 Wasp likewise fills the frame
     * with its wings, even when the tips sweep back in depth. */
    if (type == 2 || type == 9 || type == 17) {
        float halfWidth = 0.0f;
        for (unsigned i = 0; i < mesh->vertexCount; ++i)
            halfWidth = fmaxf(halfWidth, fabsf(mesh->vertices[i].x));
        return halfWidth > 0.0001f ? width / (2.0f * halfWidth) : 0.0f;
    }
    return dm1_creature_horizontal_scale(mesh, width);
}

/* Rotate the G555 assembly about the shared floor normal, toward the
 * source rectangle center in the PC34 224-pixel, 1.10-radian frustum. */
static inline void dm1_greaves_floor_yaw(const Dm1ModernPrimitive *p,
                                         float *x,float *z)
{
    float t=(p->sourceMaskX+0.5f*p->sprite.width-112.0f)*(tanf(0.55f)/112.0f);
    float c=1.0f/sqrtf(1.0f+t*t);
    float side=p->sourceItemMirror?-*x:*x;
    *x=(side-t*(*z))*c;
    *z=(*z+t*side)*c;
}

/* ReDMCSB DUNVIEW.C F0115:5321-5327,5529-5533 (I34E/I34M) flips
 * the complete side image for direction delta 1. The reflected front
 * and attack poses also need matching mesh, normal and floor transforms. */
static inline int dm1_creature_mirrors_stance(const Dm1ModernPrimitive *p)
{
    return p->sourceCreatureMesh && p->sourceOituProfileMirror &&
           (p->sourceCreatureType == 2 || p->sourceCreatureType == 3 ||
            p->sourceCreatureType == 4 || p->sourceCreatureType == 5 ||
            p->sourceCreatureType == 7 || p->sourceCreatureType == 8 ||
            p->sourceCreatureType == 9 || p->sourceCreatureType == 10 ||
            p->sourceCreatureType == 11 ||
            p->sourceCreatureType == 12 || p->sourceCreatureType == 13 ||
            p->sourceCreatureType == 15 ||
            p->sourceCreatureType == 16 || p->sourceCreatureType == 18 ||
            p->sourceCreatureType == 20 || p->sourceCreatureType == 21 ||
            p->sourceCreatureType == 23 ||
            p->sourceCreatureType == 24 ||
            (p->sourceCreatureType == 14 && p->creatureAttack > 0.0f));
}

static inline void dm1_creature_transform(
    const Dm1ModernPrimitive *p, const DM1ModernCreatureVertex *v,
    float horizontalScale, float position[3], float normal[3])
{
    static const float fx[4] = {0, 1, 0, -1};
    static const float fz[4] = {-1, 0, 1, 0};
    unsigned facing = p->sourceCreatureFacing & 3u;
    float forwardX = fx[facing], forwardZ = fz[facing];
    float rightX = forwardZ, rightZ = -forwardX;
    float lateral = p->sourceItemMesh && p->sourceItemMirror ? -1.0f : 1.0f;
    if (dm1_creature_mirrors_stance(p)) {
        rightX = -rightX;
        rightZ = -rightZ;
    }
    float vx = v->x, vz = v->z, nx = v->nx, nz = v->nz;
    if (p->sourceItemMesh && p->sourceItemGreavesFloor) {
        dm1_greaves_floor_yaw(p,&vx,&vz);
        dm1_greaves_floor_yaw(p,&nx,&nz);
        lateral=1.0f;
    }
    if (p->sourceItemMesh && p->sourceItemDisplayTilt &&
        p->sourceItemType == THING_TYPE_JUNK && p->sourceItemSubtype == 0 &&
        v->material == 2) {
        /* F0033 rotates the inventory compass with the party. Rotate
         * only its needle around the pivot in the local horizontal plane. */
        unsigned direction = p->sourceItemCompassDirection & 3u;
        float c = direction == 1 ? 1.0f : direction == 3 ? -1.0f : 0.0f;
        float s = direction == 0 ? -1.0f : direction == 2 ? 1.0f : 0.0f;
        float x = vx, n = nx;
        vx = c*x - s*vz; vz = s*x + c*vz;
        nx = c*n - s*nz; nz = s*n + c*nz;
    }
    /* G046 icon 132 shows the left wall. Turn G578 from +20 to
     * -35 degrees before pitching so the dark seam meets at the corner. */
    int blueBox = p->sourceItemMesh && p->sourceItemDisplayTilt &&
                  p->sourceItemType == THING_TYPE_JUNK && p->sourceItemSubtype == 42;
    if (blueBox) {
        const float c = 0.5735764f, s = -0.8191520f;
        float x = vx, n = nx;
        vx = c*x - s*vz; vz = s*x + c*vz;
        nx = c*n - s*nz; nz = s*n + c*nz;
    }
    float localY = (v->y / 1.8f - 0.5f) * p->height;
    float localZ = horizontalScale * vz;
    float normalY = v->ny * (1.8f / p->height);
    float normalZ = nz / horizontalScale;
    if (p->sourceItemMesh && p->sourceItemDisplayTilt) {
        /* G554 shows the footbeds at an inferred 18 degree pitch.
         * Icon 132 exposes the handle at 30 degrees. Others use 55. */
        int sandals = p->sourceItemDisplayTilt == DM1_MODERN_SANDAL_FLOOR_TILT;
        float c = sandals ? 0.9510565f : blueBox ? 0.8660254f : 0.5735764f;
        float s = sandals ? 0.3090170f : blueBox ? 0.5f : 0.8191520f;
        float y = localY, ny = normalY;
        localY = c*y - s*localZ;
        localZ = s*y + c*localZ;
        normalY = c*ny - s*normalZ;
        normalZ = s*ny + c*normalZ;
    }
    position[0] = p->x + horizontalScale * rightX * vx * lateral + forwardX * localZ;
    position[1] = p->y + localY;
    position[2] = p->z + horizontalScale * rightZ * vx * lateral + forwardZ * localZ;
    /* Normals use the inverse transpose of the nonuniform position scale. */
    normal[0] = rightX * nx * lateral / horizontalScale + forwardX * normalZ;
    normal[1] = normalY;
    normal[2] = rightZ * nx * lateral / horizontalScale + forwardZ * normalZ;
    {
        float length = sqrtf(normal[0]*normal[0] + normal[1]*normal[1] +
                             normal[2]*normal[2]);
        if (length > 0.00001f)
            for (int i = 0; i < 3; ++i) normal[i] /= length;
    }
}
/* G630's raw red (8) can become ochre (5) after PC34 projection.
 * At LIGHT0 both mirrored views have five light and three dark brown
 * pixels across the centre of row 39. Check the actual projected
 * cutout, so a different palette or an untextured preview keeps red. */
static inline int dm1_vexirk_ochre_cast(const Dm1ModernPrimitive *p)
{
    const Dm1ModernTexture *sprite = &p->sprite;
    if (!p->sourceCreatureMesh || p->sourceCreatureType != 14 ||
        p->creatureAttack < 0.5f || !sprite->rgba8 ||
        sprite->width != 64 || sprite->height != 56 || sprite->strideBytes != 256)
        return 0;
    unsigned dark = 0;
    for (unsigned x=28;x<36;x++) {
        const uint8_t *rgb = sprite->rgba8+39*256+x*4;
        if (rgb[3]!=255 || rgb[2]) return 0;
        if (rgb[0]>=108 && rgb[0]<=110 && rgb[1]==36) dark++;
        else if (rgb[0]<145 || rgb[0]>146 || rgb[1]<72 || rgb[1]>73) return 0;
    }
    return dark == 3;
}

/* Shared CPU and GL palette changes for the active pose. */
static inline int dm1_creature_pose_material(const Dm1ModernPrimitive *p,
                                             int slot, DM1ModernCreatureMaterial *out)
{
    if (!dm1_modern_creature_material(p->sourceCreatureType, slot, out)) return 0;
    if (p->sourceCreatureType == 14 && p->creatureAttack >= 0.5f) {
        /* PC34 G630 switches robe indices 3/5 to 5/8 and hands to 11. */
        if (slot == 0 && !dm1_vexirk_ochre_cast(p)) {
            out->baseColor[0] = 0.84f;
            out->baseColor[1] = 0.032f;
            out->baseColor[2] = 0.012f;
        } else if (slot == 1) {
            out->baseColor[0] = 1.0f;
            out->baseColor[1] = 0.76f;
            out->baseColor[2] = 0.03f;
        }
    }
    /* Red coals persist in G617 and G618. Only the upper amber
     * forks flare red on attack. */
    if (p->sourceCreatureType == 11 && slot == 2) {
        float attack = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
        float flicker = 1.0f + 0.26f*sinf(p->creaturePhase)*cosf(p->creaturePhase);
        out->emissive[0] = (out->emissive[0] + 1.26f*attack)*flicker;
        out->emissive[1] = (out->emissive[1] - 0.023f*attack)*flicker;
    }
    return 1;
}

/* G609 and G612 shade the stone beneath the clasped arms. The
 * Bob fists descend from y=1.27 to 0.99 in the normalized poses.
 * G611 also shows a deep recess between the legs. Approximate
 * local occlusion in model space so the lighting follows the turn. */
static inline float dm1_golem_stone_gain(const DM1ModernCreatureVertex *v,
                                         unsigned index, float clasp)
{
    enum { THIGHS=952, FEET=1417, HEAD=1625, ARMS=2375 };
    float gain = 1.0f;
    if (index < THIGHS || index >= 3383) { /* The eight torso plates follow the knuckles. */
        float dy = (v->y - clasp + 0.13f)*3.9f;
        float front = fminf(1.0f, fmaxf(0.0f, (v->z+0.03f)*6.0f));
        gain -= 0.86f*front*fmaxf(0.0f, 1.0f-dy*dy-1.6f*v->x*v->x);
    } else if (index < FEET) {
        float gap = fmaxf(0.0f, 1.0f-4.8f*fabsf(v->x));
        gain -= 0.88f*gap;
    }
    if (index < HEAD || index >= ARMS)
        gain *= 1.0f - 0.67f*fmaxf(0.0f, -v->ny);
    return gain;
}

static inline DM1ModernCreatureMaterial dm1_creature_vertex_material(
    const Dm1ModernPrimitive *p, const DM1ModernCreatureMaterial *materials,
    const DM1ModernCreatureVertex *point,
    const DM1ModernCreatureFinish *finish, unsigned index)
{
    DM1ModernCreatureMaterial mat = materials[point->material];
    mat.roughness = point->roughness;
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 0 &&
        !p->sourceItemMesh && index >= 2179 && index < 2329) {
        /* Cyan and blue mark the opposing finger joints in G584 and
         * G587. The right thumb starts 1.6 units lower in the mirrored
         * rest projection. Follow the hinges as both claws turn. */
        float root = point->u + (index >= 2254 ? 1.6f : 0.0f);
        /* G587 exposes a wider band when the thumb rotates forward. */
        float blue = fminf(1.0f, fmaxf(0.0f, root-3.5f+2.1f*p->creatureAttack));
        float cyan = fminf(1.0f, fmaxf(0.0f, 5.0f-root));
        mat.baseColor[0] *= 1.0f-blue;
        mat.baseColor[1] += blue*(0.78f*cyan-mat.baseColor[1]);
        mat.baseColor[2] += blue*(1.0f-mat.baseColor[2]);
    }
    /* Each red eye has one yellow pixel in both G607 and G608.
     * Slot 3 belongs to those glints on the 193 Tripo eye vertices
     * and to the green mouth on the appended Bob shroud. */
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 8 &&
        !p->sourceItemMesh && point->material == 3 && index < 193) {
        mat.emissive[0] = 1.51f;
        mat.emissive[1] = 1.51f;
        mat.emissive[2] = 0.001f;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 9 &&
        !p->sourceItemMesh && point->material == 0) {
        /* G610 holds the shaft slightly below the G612 strike. */
        float clasp=p->sourceGolemForm==DM1_GOLEM_PROFILE?0.94f:
            p->creatureAttack>=0.5f?0.99f:1.27f;
        float gain = dm1_golem_stone_gain(point,index,clasp);
        for (int c = 0; c < 3; c++) mat.baseColor[c] *= gain;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 9 &&
        !p->sourceItemMesh && finish && index>=2827 && index<3099) {
        /* G609 and G610 show dark pits in the club. The chipped
         * rings in Bob carry these cavities through the strike. */
        int ring=(index-2827)/16, spoke=(index-2827)%16;
        float gain=0.84f;
        if ((ring>=11 && ring<=13 && (spoke==4 || spoke==5)) ||
            (ring>=9 && ring<=11 && (spoke==0 || spoke==1)) ||
            (ring>=8 && ring<=10 && (spoke==9 || spoke==10)))
            gain=0.21f;
        for(int c=0;c<3;c++)mat.baseColor[c]*=gain;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 11 &&
        !p->sourceItemMesh && point->material == 0) {
        /* Grey ash (12) traces the black forks of G617. Follow one
         * edge of each six-sided Bob tube above the ember bed. G618
         * replaces much of the grey with amber and red. */
        enum { SHEETS = 1310, COALS = SHEETS + 9*(11+6+6)*6 };
        if (index >= SHEETS && index < COALS && (index-SHEETS)%6 == 0) {
            float rise = fminf(1.0f, fmaxf(0.0f, (point->y-0.31f)*3.0f));
            float strike = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
            float ash = 0.075f*rise*(1.0f-0.56f*strike);
            mat.emissive[0] = mat.emissive[1] = mat.emissive[2] = ash;
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 11 &&
        !p->sourceItemMesh && (point->material == 1 || point->material == 2)) {
        /* Let the heat climb each fork at a different phase. Coals
         * shimmer more slowly and keep a red core throughout. */
        int ember = point->material == 1;
        float phase = (ember ? 1.0f : 2.0f)*p->creaturePhase;
        float heat = 0.5f + 0.5f*sinf(13.0f*point->y + 9.0f*point->x +
                                       8.0f*point->z - phase);
        float gain = ember ? 0.29f + 0.71f*heat : 0.16f + 0.99f*heat*heat;
        for (int c = 0; c < 3; c++) mat.emissive[c] *= gain;
        if (!ember) {
            /* The amber edge survives between the red peaks of G618. */
            float strike = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
            mat.emissive[1] += 0.31f*strike*heat*(1.0f-heat);
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 12 &&
        !p->sourceItemMesh && point->material == 2 && index >= 145 && index < 277) {
        /* G619 and G622 have black eye and nose openings. */
        mat.baseColor[0] = mat.baseColor[1] = mat.baseColor[2] = 0.0f;
        mat.roughness = 1.0f;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 12 &&
        !p->sourceItemMesh && point->material == 0 &&
        index >= 1825 && index < 1997) {
        /* G619 and G621 show grey seams under the white kneecaps.
         * Shade the paired femoral condyles of each Bob thigh from
         * palette grey 2 to 12 underneath. Leave both patellae white. */
        float grey = 0.287f - 0.220f*fmaxf(0.0f,-point->ny);
        mat.baseColor[0] = mat.baseColor[1] = mat.baseColor[2] = grey;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 13 &&
        !p->sourceItemMesh) {
        /* G623-G626 show alternating dark scales over gold belly plates.
         * The first Bob tube has 65 rings. The fork, eyes and teeth
         * precede the head. G624's flight feathers are cobalt underneath. */
        enum { COIL = 65*16, FORK = COIL+42+45, TEETH = FORK+84+48+48+32 };
        if (index < COIL) {
            unsigned ring = index/16u;
            /* G626 turns the gold ventral plates toward the party.
             * The return loop still shows its green back. */
            int raised = p->creatureAttack > 0.5f && ring>=25 && ring<56;
            if (raised ? point->nz > 0.57f : point->ny < -0.28f) {
                mat = materials[3];
                if (ring&1u) mat.baseColor[1] *= 0.39f;
                mat.emissive[0] = 0.059f;
                mat.emissive[1] = (ring&1u) ? 0.019f : 0.043f;
            } else {
                float gain = (ring+((index&15u)>>1))%5u < 2u ? 0.17f : 1.0f;
                mat.baseColor[1] *= gain;
                mat.roughness += 0.19f*(1.0f-gain);
            }
        } else if (index < FORK) {
            mat.baseColor[0] = 0.95f;
        } else if (index < TEETH || (index>=2674 && index<2722)) {
            mat.baseColor[1] = 0.95f;
            mat.baseColor[2] = 0.86f;
            mat.roughness = 0.23f;
        } else if (index >= 2057 && index < 2183) {
            /* The three 42-point mouth parts follow the jaw. Shade
             * the G626 palate and floor brown (3), keeping the throat
             * dark between them and the socket material unchanged. */
            float strike = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
            float rim = index < 2099 ? 0.17f : 1.0f;
            mat.baseColor[0] += 0.148f*rim*strike;
            mat.baseColor[1] += 0.010f*rim*strike;
            mat.roughness += 0.28f*strike;
        } else if (point->material == 1) {
            float underside = fminf(1.0f, fmaxf(0.0f, 0.5f-point->ny));
            /* G626 shows both wings swept down in cyan, with a
             * narrow cobalt fringe. Keep the profile and tail fin
             * colors intact. Each Bob feather ends in an 8-point ring. */
            enum { VANES=2383, FIN=VANES+2*5*24 };
            if (index < FIN) {
                int fringe = index >= VANES && (index-VANES)%24 >= 16;
                float strike = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
                /* Five 12-point rings run out to each tip. G626
                 * retains a cobalt rim even when facing the party. */
                int tip=index>=2183 && index<2303 && (index-2183)%60>=48;
                if (strike>0.0f) {
                    float swept=(fringe||tip)?1.0f:0.1f*underside;
                    underside+=strike*(swept-underside);
                } else if (p->sourceCouatlForm==DM1_COUATL_REAR) underside*=0.35f;
                else if (p->sourceCouatlForm==DM1_COUATL_FRONT && !fringe)
                    underside=point->x>0.0f?0.86f:0.06f;
            }
            if (index>=2782) {
                /* Seven overlapping 34-point coverts per wing. The
                 * keel catches the light above each shaded vane. */
                unsigned local=(index-2782)%34;
                float keel=(local>0 && local<33 && (local-1)%8==0)?1.0f:0.0f;
                float shade=local<9 ? 0.57f : 0.87f;
                underside=point->x>0 && p->sourceCouatlForm==DM1_COUATL_FRONT &&
                          p->creatureAttack<0.5f ? 0.90f-0.64f*keel : 0.29f-0.23f*keel;
                mat.baseColor[1]*=shade+0.33f*keel;
                mat.baseColor[2]*=shade+0.22f*keel;
                mat.roughness=0.74f-0.22f*keel;
            }
            mat.baseColor[1] *= 1.0f - 0.95f*underside;
            mat.baseColor[2] += 0.14f*underside;
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 14 &&
        !p->sourceItemMesh) {
        int cast = p->creatureAttack >= 0.5f;
        if (index >= 84 && index < 1176) {
            /* The skin under the hood catches the overhead torch. */
            float light = fmaxf(0.0f, point->nz);
            mat.baseColor[0] = 0.058f+0.125f*light;
            mat.baseColor[1] = 0.022f+0.047f*light;
            mat.baseColor[2] = 0.014f+0.022f*light;
            float x = fabsf(point->u-0.5f);
            float lip = point->v-0.305f-0.20f*x;
            float brow = point->v-0.73f-0.28f*x;
            /* A narrow cool highlight follows the grey smile in G627
             * and G630 along the surface of the lower lip. */
            if (x<0.16f && fabsf(lip)<0.025f && point->nz>0) {
                float shine = 1.0f-22.0f*fabsf(lip);
                mat.baseColor[0] = 0.08f+0.07f*shine;
                mat.baseColor[1] = 0.04f+0.066f*shine;
                mat.baseColor[2] = 0.058f+0.09f*shine;
            }
            if (x>0.066f && x<0.30f && fabsf(brow)<0.026f)
                for (int c=0;c<3;c++) mat.baseColor[c] *= 0.34f;
            mat.roughness = 0.61f-0.13f*light;
            if (cast) {
                /* The G630 flash reaches the lids and nose before it
                 * falls off across the cheek. Keep the warm skin tone
                 * beneath a softer neutral reflection. */
                float spill = dm1_modern_vexirk_eye_light[index-84]/255.0f;
                for (int c=0;c<3;c++)
                    mat.emissive[c] = spill*(0.68f+4.8f*mat.baseColor[c]);
            }
        } else if (index >= 2295 && index < 2335) {
            /* The central sash turns from dark brown in G627 to ochre in G630. */
            int ochre = cast && !dm1_vexirk_ochre_cast(p);
            mat.baseColor[0] = ochre ? 0.287f : 0.153f;
            mat.baseColor[1] = ochre ? 0.067f : 0.018f;
            mat.baseColor[2] = 0.0f;
            dm1_modern_vexirk_robe_color(p, 1, mat.baseColor);
        } else if (index >= 1694 && index < 2294) {
            dm1_modern_vexirk_robe_color(p, 0, mat.baseColor);
            /* Shade recessed folds and the turned hem. The native mesh
             * normalizes the entire cast including the raised sparks. */
            static const float radius[] = {0.477f,0.488f,0.467f,0.437f,0.38f,0.34f,
                                           0.311f,0.291f,0.337f,0.378f,0.379f,0.325f};
            unsigned ring = (index-1694)/50;
            float z = point->z/0.92f;
            float relief = sqrtf(point->x*point->x+z*z)*(0.98f+0.15f*p->creatureAttack)-radius[ring];
            float shade = fmaxf(0.36f, fminf(1.13f,0.82f+8.0f*relief));
            if (!ring) shade *= 0.55f;
            for (int c=0;c<3;c++) mat.baseColor[c] *= shade;
        } else if (index >= 2779 && index < 3465) {
            /* Both Bob hands retain the same 343 vertices in curled and
             * open poses. Follow the dorsal nail beds, raised knuckles and
             * palmar flexion creases in the fitted MakeHuman surface. */
            float fold = 1.0f;
            mat.baseColor[0] = 0.25f;
            mat.baseColor[1] = 0.104f;
            mat.baseColor[2] = 0.049f;
            mat.roughness = 0.59f;
            switch ((index-2779)%343) {
            case 120: case 138: case 133:  /* thumb */
            case 27: case 168: case 32:   /* index */
            case 53: case 60: case 178:   /* middle */
            case 183: case 185: case 184: /* ring */
            case 108: case 116:           /* little */
                mat.baseColor[0] = 0.44f;
                mat.baseColor[1] = 0.23f;
                mat.baseColor[2] = 0.14f;
                mat.roughness = 0.31f;
                break;
            case 14: case 0: case 45: case 47: case 77: case 79:
            case 102: case 107: case 128: case 126:
                mat.baseColor[0] = 0.32f;
                mat.baseColor[1] = 0.116f;
                mat.roughness = 0.48f;
                break;
            case 123: case 125: case 21: case 169: case 170: case 25:
            case 12: case 43: case 56: case 51: case 57: case 70:
            case 91: case 80: case 89: case 110: case 113:
                fold = 0.72f;
                mat.baseColor[0] = 0.187f;
                mat.baseColor[1] = 0.071f;
                mat.baseColor[2] = 0.031f;
                break;
            }
            if (cast) {
                /* G630 lights the fingers gold from above and outside
                 * each palm. Leave the wrist and shaded folds warm. */
                float outward = point->x>0.0f ? point->nx : -point->nx;
                float light = fmaxf(0.0f,0.82f*point->ny+0.55f*outward+0.15f*point->nz);
                float reach = fminf(1.0f,fmaxf(0.0f,4.0f*(point->y-1.22f)));
                float glow = reach*(0.14f+0.86f*light)*fold;
                mat.emissive[0] = 0.55f*glow;
                mat.emissive[1] = 0.39f*glow*fold;
                mat.emissive[2] = 0.015f*glow;
            }
        } else if (index >= 3465 && index < 3545) {
            /* The undersleeve stays in shadow inside the outer cuff. */
            for (int c=0;c<3;c++) mat.baseColor[c] *= 0.48f;
        } else if (index >= 3545 && index < 3597) {
            /* The upper lid shades the iris. The light catches the
             * lower fibres and reflects on the upper left of each lens. */
            unsigned local = (index-3545)%26;
            float rim = 0.0f;
            if (local >= 9 && local <= 16) {
                static const float fibre[8] = {0.72f,0.5f,0.38f,0.48f,0.78f,1.0f,1.14f,0.94f};
                rim = fibre[local-9];
            }
            mat.baseColor[0] = 0.006f+0.026f*rim;
            mat.baseColor[1] = 0.009f+0.14f*rim;
            mat.baseColor[2] = 0.014f+0.46f*rim;
            mat.emissive[1] = 0.045f*rim;
            mat.emissive[2] = 0.39f*rim;
            if (local == (index<3571 ? 4u : 2u)) {
                for (int c=0;c<3;c++) mat.emissive[c]=0.79f;
            }
            mat.roughness = 0.14f;
        } else if (index < 84) {
            /* The 42-point almond starts and ends at the canthi.
             * Five eight-point rings curve over each eyeball. Retain
             * a cool shaded rim around the G630 white flash. */
            unsigned local = index%42;
            float core = 0.0f;
            if (local>0 && local<41) {
                static const float width[5] = {0.09f,0.53f,1.0f,0.57f,0.12f};
                static const float dome[8] = {0.0f,0.0f,0.04f,0.43f,1.0f,0.69f,0.11f,0.0f};
                core = width[(local-1)/8]*dome[(local-1)%8];
            }
            mat.baseColor[0] = 0.16f+0.24f*core;
            mat.baseColor[1] = 0.21f+0.24f*core;
            mat.baseColor[2] = 0.32f+0.26f*core;
            mat.roughness = 0.17f;
            mat.emissive[0] = cast ? 0.045f+1.58f*core : 0.005f;
            mat.emissive[1] = cast ? 0.058f+1.61f*core : 0.012f;
            mat.emissive[2] = cast ? 0.108f+1.67f*core : 0.035f+0.054f*core;
        } else if (index >= 3597 && index < 3863) {
            /* Slightly worn rolled edges, in the same wool as the hood. */
            for (int c=0;c<3;c++) mat.baseColor[c] *= 1.26f;
            mat.roughness = 0.76f;
        } else if (cast && index >= 3863 && index < 4007) {
            /* The fourth point in each diamond section faces the camera.
             * Concentrate radiance there. The renderer's bloom can then
             * spread that light without painting outside the mesh. */
            float core = (index-3863)%4 == 3 ? 1.0f : 0.0f;
            int red = index >= 3959 && (index-3959)%24 < 16 &&
                      !dm1_vexirk_ochre_cast(p);
            mat.baseColor[0] = red ? 0.28f : 0.002f;
            mat.baseColor[1] = 0.005f;
            mat.baseColor[2] = red ? 0.002f : 0.32f;
            mat.emissive[0] = red ? 0.72f+3.1f*core : 0.004f+0.125f*core;
            mat.emissive[1] = red ? 0.008f+0.12f*core : 0.012f+0.44f*core;
            mat.emissive[2] = red ? 0.004f+0.05f*core : 0.64f+5.8f*core;
        }
        if (index >= 84 && index < 3863) {
            /* The hood, folded sleeves and hands partly shelter the cloth
             * and skin. Blend their two baked contact fields with the pose. */
            float hit = fminf(1.0f,fmaxf(0.0f,p->creatureAttack));
            float rest = dm1_modern_vexirk_visibility[0][index];
            float raised = dm1_modern_vexirk_visibility[1][index];
            float shade = 0.28f+0.72f*(rest+(raised-rest)*hit)/255.0f;
            for (int c=0;c<3;c++) mat.baseColor[c] *= shade;
            /* The blue G630 arc catches the hood rim and the lifted
             * cuffs. The inner trail follows the projected palette.
             * Keep the warm wool diffuse with a cooler grazing reflection. */
            if (cast && point->material == 0) {
                float blue = dm1_modern_vexirk_arc_light[0][index]/255.0f;
                float red = dm1_modern_vexirk_arc_light[1][index]/255.0f;
                if (red > 0.0f && dm1_vexirk_ochre_cast(p)) {
                    blue += red;
                    red = 0.0f;
                }
                float gain = hit*shade;
                mat.emissive[0] += gain*(0.80f*red+0.065f*blue);
                mat.emissive[1] += gain*(0.037f*red+0.036f*blue);
                mat.emissive[2] += gain*(0.006f*red+0.080f*blue);
            }
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 15 &&
        !p->sourceItemMesh && point->material == 0 && index < DM1_MODERN_WORM_HIDE_VERTICES) {
        /* Carry the study's dark seam and raised edge
         * with each ring as the coil moves. The belly shades to russet. */
        static const float fold[] = {0.38f, 1.18f, 1.0f, 0.79f};
        unsigned ring = (index/DM1_MODERN_WORM_RING)%4u;
        float gain = fold[ring];
        float belly = fmaxf(0.0f, -point->ny);
        belly *= belly;
        mat.baseColor[0] *= gain;
        mat.baseColor[1] *= gain * (1.0f + 1.2f*belly);
        mat.baseColor[2] *= gain * (1.0f - 0.86f*belly);
        /* The warm lines (9) in G631–634 follow the raised edges
         * of the folds. Map 3 D1 draws them and the tail (8) in
         * brown (5). Keep the recessed ring and belly dark. */
        if (ring == 1) {
            float edge = fminf(1.0f, fmaxf(0.0f, 0.08f+1.14f*point->ny));
            mat.baseColor[0] += edge*(0.78f-mat.baseColor[0]);
            mat.baseColor[1] += edge*(0.26f-mat.baseColor[1]);
            mat.baseColor[2] += edge*(0.015f-mat.baseColor[2]);
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 15 &&
        !p->sourceItemMesh && index >= DM1_MODERN_WORM_HIDE_VERTICES &&
        index < DM1_MODERN_WORM_HIDE_VERTICES+32u) {
        mat.baseColor[0] = 0.86f;
        mat.baseColor[1] = 0.14f;
        mat.baseColor[2] = 0.01f;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 16 &&
        !p->sourceItemMesh) {
        /* ReDMCSB DUNVIEW.C G0219:1643, VIDEODRV.C G8175:819-832.
         * Map 2 replaces indices 9 and 10 with navy and violet.
         * G635 adds cobalt highlights, green feet and a small red mouth. */
        if (point->material == 0) {
            float wave = sinf(point->u + 32.0f*point->v);
            float violet = 0.5f + 0.5f*wave;
            float green = fminf(1.0f, fmaxf(0.0f, 1.16f - 1.84f*point->v));
            green *= 0.68f + 0.32f*cosf(point->u*1.63f - 19.0f*point->v);
            /* Two continuous 17-ring legs. The green streaks cross
             * the kneecaps, then narrow along the raised shin tendons.
             * Follow each ring so they stay fixed through a stride. */
            enum { LEGS=1490, LEG=2+17*18 };
            if (index >= LEGS && index < LEGS+2*LEG) {
                unsigned i=(index-LEGS)%LEG;
                if (i && i<LEG-1) {
                    unsigned ring=(i-1)/18;
                    float a=6.2831853f*((i-1)%18)/18.0f;
                    float x=sinf(a)*(index<LEGS+LEG?1.0f:-1.0f);
                    float tendon=fmaxf(0.0f,1.0f-2.7f*fabsf(x-0.34f));
                    float knee=fmaxf(0.0f,1.0f-1.42f*fabsf(x+0.07f));
                    float marking=ring<7?tendon:ring<=10?knee:0.72f*knee;
                    if(ring<15 && cosf(a)>0.0f)
                        green=fmaxf(green,marking*(0.89f+0.11f*wave));
                }
            }
            mat.baseColor[0] = (1.0f-green)*(0.012f+0.115f*violet);
            mat.baseColor[1] += green*0.52f;
            mat.baseColor[2] *= (1.0f-green)*(1.0f-0.39f*violet);
            mat.roughness += 0.065f*wave;
        } else if (index < 42) {
            mat.baseColor[0] = 0.82f;
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 17 &&
        !p->sourceItemMesh) {
        /* G640 and G641 alternate gold plates and dark bands. The
         * leading Bob tube has 29 rings of 16 points, followed by
         * the sting, two red mandibles and two green antennae. */
        enum { ABDOMEN = 29*16, JAWS = ABDOMEN+40+2*60, FEELERS = JAWS+2*47 };
        if (index < ABDOMEN) {
            unsigned ring = index/16u;
            if (ring < 4 || (ring >= 7 && (ring%6 == 1 || ring%6 == 2))) {
                mat = materials[2];
                mat.roughness = 0.39f;
            }
        } else if (index < JAWS) {
            mat.baseColor[0] = 0.72f;
            mat.baseColor[1] = 0.014f;
            mat.baseColor[2] = 0.006f;
            mat.roughness = 0.32f;
        } else if (index < FEELERS) {
            mat.baseColor[0] = 0.069f;
            mat.baseColor[1] = 0.36f;
            mat.baseColor[2] = 0.026f;
            mat.roughness = 0.51f;
        } else if (dm1_modern_wasp_leg(p->sourceCreatureType,index)) {
            /* Yellow (11) appears at the knees and above the pale
             * feet in G639–642. Leave a brown band between them. */
            float gold = fminf(1.0f, fmaxf(0.0f, 4.5f*fabsf(point->v-0.64f)-0.58f));
            mat.baseColor[0] += gold*(1.0f-mat.baseColor[0]);
            mat.baseColor[1] += gold*(0.84f-mat.baseColor[1]);
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && !p->sourceItemMesh &&
        p->sourceCreatureType == 18 && point->material == 2 && index >= 2908) {
        /* G643–646 use brown (3 and 5) below the yellow guards.
         * The other dark parts are the visor and its breathing slots. */
        mat.baseColor[0] = 0.155f;
        mat.baseColor[1] = 0.055f;
        mat.baseColor[2] = 0.016f;
        mat.roughness = 0.74f;
    }
    if (p->kind == DM1_MODERN_CREATURE && !p->sourceItemMesh &&
        dm1_modern_armour_leg(p->sourceCreatureType,index) &&
        point->u < -0.024f && point->v > 0.18f && point->v < 1.08f) {
        /* G645 shows grey backing (12) between brown fastenings
         * (3 and 5) behind each knee and above the ankle. */
        float h = point->v;
        int strap = (h > 0.74f && point->u > -0.082f) ||
                    (h > 0.51f && h < 0.58f) || h < 0.26f;
        if (strap || h > 0.61f) {
            mat.baseColor[0] = strap ? 0.155f : 0.067f;
            mat.baseColor[1] = strap ? 0.055f : 0.067f;
            mat.baseColor[2] = strap ? 0.016f : 0.067f;
            mat.metallic = 0.0f;
            mat.roughness = 0.81f;
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 19 &&
        !p->sourceItemMesh && point->material < 2) {
        /* G647 shows two amber tones threaded with yellow. The
         * G650 surge thickens into bronze with brown shaded sides. */
        float attack = p->sourceMaterializerForm ? 0.0f : p->creatureAttack;
        float pulse = 0.5f + 0.5f*sinf(19.0f*point->y + 6.0f*point->x -
                                        3.0f*p->creaturePhase);
        int spark = point->material == 1;
        float crest = fmaxf(0.0f,0.85f*point->nz+0.52f*point->ny);
        float glow = (spark ? 0.65f : 0.035f+0.45f*crest*crest)*
                     (0.32f+0.68f*pulse)*(1.0f-0.51f*attack);
        mat.emissive[0] = glow;
        mat.emissive[1] = glow*(spark ? 0.75f : 0.34f+0.16f*pulse);
        mat.baseColor[0] *= 1.0f - 0.45f*attack;
        mat.baseColor[1] *= 1.0f - 0.66f*attack;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 19 &&
        !p->sourceItemMesh && point->material == 3) {
        /* G647–650 put cyan (4) above deep blue (14), with a small
         * white glint (15) high on the front of G647 and G650. */
        float cyan = fminf(1.0f, fmaxf(0.0f, (point->ny+0.68f)*1.8f));
        float attack = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
        float light = 0.9f*point->nz + 0.43589f*point->ny;
        float spot = fmaxf(0.0f, 1.0f-(1.0f-light)*(17.0f-7.0f*attack));
        cyan *= cyan*(3.0f-2.0f*cyan);
        mat.baseColor[1] = 0.015f+0.65f*cyan;
        mat.emissive[0] = 0.76f*spot*spot;
        mat.emissive[1] = 0.018f+0.44f*cyan+0.33f*spot;
        mat.emissive[2] = 0.52f+0.28f*spot;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 20 &&
        !p->sourceItemMesh && point->material == 0) {
        /* G651 and G652 break up the blue surface with narrow navy
         * currents. Sweep the color and gloss together up the surge. */
        float wave = sinf(17.0f*point->y + 6.0f*point->x + 4.0f*point->z -
                          2.0f*p->creaturePhase);
        float blend = 0.5f + 0.46f*wave;
        for (int c = 0; c < 3; c++)
            mat.baseColor[c] += blend*(materials[2].baseColor[c] - mat.baseColor[c]);
        mat.roughness -= 0.07f*wave;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 20 &&
        !p->sourceItemMesh && index >= 649 && index < 2191) {
        /* White (15) breaks through the G651 ripples and the G652
         * jets and droplets. Bob exports twelve 8x9 crests, five
         * 6x10 jets and nine 42-point drops before the spray. */
        enum { JETS = 649+12*8*9, DROPS = JETS+5*6*10 };
        if (index >= DROPS) {
            /* Ease the glint as the drops stretch during the strike. */
            float glint = fminf(1.0f, fmaxf(0.0f, 4.0f*(point->ny-0.31f)));
            for (int c = 0; c < 3; c++)
                mat.baseColor[c] += glint*(materials[3].baseColor[c]-mat.baseColor[c]);
        } else if (index < JETS ? (index-649)%72 >= 63 : (index-JETS)%60 >= 50) {
            mat = materials[3];
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 21 &&
        !p->sourceItemMesh && point->material == 0) {
        /* ReDMCSB DUNVIEW.C G0219:1648 and VIDEODRV.C G8175:819-832.
         * Map 11 replaces indices 9 and 10 with orange and dark red.
         * Keep streaks on the shell anchored to the rest pose. */
        float grain = sinf(point->u + 17.0f*point->v);
        float amber = 0.53f + 0.47f*grain;
        mat.baseColor[0] *= 0.38f + 0.62f*amber;
        mat.baseColor[1] *= 0.06f + 0.94f*amber;
        mat.roughness += 0.08f*grain;
        if (index >= 998 && index < 1094 && (index-998)%24 >= 16) {
            /* Yellow (11) appears on the upper barbs only during G656. */
            float flash = p->creatureAttack*p->creatureAttack;
            mat.baseColor[0] += flash*(1.0f-mat.baseColor[0]);
            mat.baseColor[1] += flash*(0.91f-mat.baseColor[1]);
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 21 &&
        !p->sourceItemMesh && point->material == 2) {
        /* G653 and G656 put pale points on the paired claws. Bob
         * uses five rings per hook and four per inner fang. */
        int hook = index >= 1900 && index < 1980 && (index-1900)%40 >= 32;
        int fang = index >= 1980 && index < 2044 && (index-1980)%32 >= 24;
        if (hook || fang) {
            mat = materials[3];
        } else if (index >= 2158 && index < 2182) {
            /* The extended G656 needle ends in grey (12 and 1). */
            float grey = index >= 2174 ? 0.19f : 0.067f;
            for (int c = 0; c < 3; c++)
                mat.baseColor[c] += p->creatureAttack*(grey-mat.baseColor[c]);
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 22 &&
        !p->sourceItemMesh && point->material == 0 && index >= 284 && index < 316) {
        /* G659 traces the spine in red (8, mapped to 5 at D1).
         * Point zero of each eight-point mantle ring is the crest.
         * Darken the adjoining folds as in the G658 profile. */
        int crest = (index-284)%8 == 0;
        mat.baseColor[0] = crest ? 0.88f : 0.15f;
        mat.baseColor[1] = crest ? 0.062f : 0.018f;
        mat.baseColor[2] = crest ? 0.003f : 0.006f;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 22 &&
        !p->sourceItemMesh && point->material == 2) {
        /* G657 and G660 mark the four toe tips white (15). Bob
         * uses three eight-point rings per toe. Only the open
         * mouth in G660 shows the two white fangs. */
        float ivory = 0.0f;
        if (index >= 2115 && index < 2211) {
            unsigned ring = (index-2115)%24/8;
            if (ring == 2) ivory = 1.0f;
            else mat = materials[1];
        } else if (index >= 1072 && index < 1104) {
            ivory = fminf(1.0f, fmaxf(0.0f, 2.0f*p->creatureAttack-1.0f));
        }
        for (int c = 0; c < 3; c++)
            mat.baseColor[c] += ivory*(0.91f-mat.baseColor[c]);
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 23 &&
        !p->sourceItemMesh && point->material == 3) {
        /* Map 12 D1 G661 draws each eye as three dark red pixels (9)
         * around a warm center (source 8 becomes palette entry 5). */
        float center = fminf(1.0f, fmaxf(0.0f, (point->nz-0.69f)*3.3f));
        mat.emissive[0] += 0.41f*center;
        mat.emissive[1] = 0.18f*center;
        mat.baseColor[1] = 0.22f*center;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 23 &&
        !p->sourceItemMesh && point->material < 2) {
        /* G663 is entirely black. Only the raised faces of the woven
         * G661/G662 folds and the burnished mask catch the light. */
        float front = fminf(1.0f, fmaxf(0.0f, 0.29f + 0.85f*point->nz));
        float gain = 0.009f + front*front*(3.0f-2.0f*front);
        if (!point->material) gain *= 1.74f;
        for (int c = 0; c < 3; c++) mat.baseColor[c] *= gain;
        mat.roughness += (1.0f-mat.roughness)*(1.0f-front);
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 24 &&
        !p->sourceItemMesh && point->material == 3) {
        /* G665 and G668 retain a dark slit across the yellow eye.
         * Follow each convex Bob lens, with a warmer rim beneath the
         * swept brow and a small reflection on the upper surface. */
        float outward = point->x < 0.0f ? -point->nx : point->nx;
        float dome = fmaxf(0.0f,0.44f*outward+0.89f*point->nz-0.09f*point->ny);
        float glint = fmaxf(0.0f,-0.36f*point->nx+0.54f*point->ny+0.76f*point->nz);
        glint *= glint;
        glint *= glint;
        glint *= glint;
        glint *= glint;
        mat.emissive[0] = 0.10f+0.87f*dome+1.5f*glint;
        mat.emissive[1] = 0.028f+0.64f*dome*dome+1.15f*glint;
        mat.emissive[2] = 0.004f+0.022f*dome+0.48f*glint;
        mat.roughness = 0.18f;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 24 &&
        !p->sourceItemMesh && point->material == 0) {
        /* G665–G668 place copper highlights next to deep red scales.
         * The six throat plates are softer than the polished brow,
         * shoulder shields and forearm scales of the Bob study. */
        int plate = (index >= 1528 && index < 1901) || (index >= 3020 && index < 3414);
        if (index >= 342 && index < 477) {
            mat.baseColor[0] = 0.63f;
            mat.baseColor[1] = 0.16f;
            mat.baseColor[2] = 0.046f;
            mat.roughness = 0.66f;
        } else if (plate) {
            mat.baseColor[0] = 0.64f;
            mat.baseColor[1] = 0.092f;
            mat.baseColor[2] = 0.031f;
            mat.roughness = 0.39f;
        } else if (index >= 3762 && index < 4038) {
            /* G667 has a bright red stripe on the back of the tail
             * loop. The rear arc of each 12-point Bob section falls
             * across points 5 and 6. Keep the pigment on those scales
             * as G668 swings the tip forward. */
            unsigned ring = (index-3762)/12;
            unsigned arc = (index-3762)%12;
            if (ring >= 9 && ring <= 21 && arc >= 3 && arc <= 8) {
                float band = arc==5 || arc==6 ? 1.0f : arc==4 || arc==7 ? 0.56f : 0.16f;
                if (ring==9 || ring==21) band *= 0.35f;
                mat.baseColor[0] += band*(1.0f-mat.baseColor[0]);
                mat.baseColor[1] *= 1.0f-0.8f*band;
                mat.baseColor[2] *= 1.0f-0.8f*band;
                mat.roughness -= 0.12f*band;
            }
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 24 &&
        !p->sourceItemMesh && point->material == 2 && index < 90u) {
        /* The first Bob part is the tongue exposed in G668. Leave
         * the throat, sockets and nostrils in the dark slot. */
        /* G668 has two grey ridges tapering toward the tip. */
        float height = fminf(1.0f, fmaxf(0.0f, (point->v-0.29f)*3.0f));
        float distance = fabsf(point->u) - (0.029f+0.083f*height);
        float ridge = fmaxf(0.0f, 1.0f-190.0f*distance*distance);
        float grey = 0.139f + 0.76f*ridge*ridge;
        mat.baseColor[0] = mat.baseColor[1] = mat.baseColor[2] = grey;
        mat.roughness = 0.53f - 0.16f*ridge;
    }
    if (p->kind == DM1_MODERN_CREATURE && !p->sourceItemMesh &&
        p->sourceCreatureType == 25) {
        /* G669. Dark brows, red lining, black boots. Three gold
         * stripes cross each epaulette. Keep these out of the robe
         * weave and distinct from the scarlet collar clasps. */
        if (point->material == 2) {
            if (index < 1435) {
                mat.baseColor[0] = 0.287f;
                mat.baseColor[1] = 0.067f;
                mat.baseColor[2] = 0.003f;
            } else if (index >= 1567 && index < 1715) {
                mat.baseColor[0] = 0.154f;
                mat.baseColor[1] = mat.baseColor[2] = 0.002f;
                mat.roughness = index < 1609 ? 0.45f : 0.86f;
            } else {
                mat.baseColor[0] = mat.baseColor[1] = mat.baseColor[2] = 0.005f;
            }
        } else if (point->material == 1 && index < 2207) {
            int blue = index < 1931;
            int gold = !blue && index < 2123;
            mat.baseColor[0] = blue ? 0.0f : 1.0f;
            mat.baseColor[1] = gold ? 0.88f : 0.0f;
            mat.baseColor[2] = blue ? 1.0f : 0.0f;
            mat.roughness = blue ? 0.64f : 0.35f;
            mat.metallic = gold ? 0.35f : 0.0f;
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && !p->sourceItemMesh &&
        p->sourceCreatureType == 26) {
        /* G670. Brown skin (5), red lips (8) and the knotted
         * rope (3). The last four accent parts are the golden
         * edging (11) sewn over the white cuffs, hem and collar. */
        if (point->material == 2) {
            int skin = index < 1778;
            int lips = index >= 2323 && index < 2365;
            mat.baseColor[0] = skin ? 0.287f : lips ? 0.42f : 0.163f;
            mat.baseColor[1] = skin ? 0.067f : lips ? 0.004f : 0.023f;
            mat.baseColor[2] = skin ? 0.003f : 0.001f;
            mat.roughness = skin ? 0.63f : lips ? 0.45f : 0.86f;
        } else if (point->material == 1 && index >= 3205) {
            mat.baseColor[0] = 1.0f;
            mat.baseColor[1] = 0.88f;
            mat.baseColor[2] = 0.008f;
            mat.roughness = 0.39f;
            mat.metallic = 0.22f;
        }
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 6 && !p->sourceItemMesh)
        dm1_modern_screamer_material(index, &mat);
    if (finish && finish[index].value) {
        for (int c = 0; c < 3; ++c) mat.baseColor[c] *= finish[index].value / 128.0f;
        mat.roughness = finish[index].roughness / 255.0f;
        mat.metallic = finish[index].metallic / 255.0f;
    }
    return mat;
}

/* Only the Rockpile's stones and the Golem's basalt parts use mineral grain. */
static inline int dm1_creature_stone_surface(const Dm1ModernPrimitive *p, unsigned slot)
{
    return p->kind == DM1_MODERN_CREATURE && !p->sourceItemMesh &&
           ((p->sourceCreatureType == 7 && slot == 0) ||
            (p->sourceCreatureType == 9 && slot < 2));
}

/* The Giggler and Pain Rat reductions occasionally span unrelated
 * atlas islands on some faces. Keep the baked corner shading there. */
static inline int dm1_creature_uv_continuous(int type,float u0,float v0,float u1,float v1,
                                             float u2,float v2)
{
    float du=fmaxf(u0,fmaxf(u1,u2))-fminf(u0,fminf(u1,u2));
    float dv=fmaxf(v0,fmaxf(v1,v2))-fminf(v0,fminf(v1,v2));
    /* The projected G594 iris is continuous except at the rear pole. */
    /* The articulated Couatl tube has wider UV spans than the projected
     * creature atlases. Reject seams while keeping its skin continuous. */
    float limit=type==3?0.28f:type==13?0.20f:0.065f;
    return du<limit && dv<limit;
}

/* G597–598 show dark rings around the pale tail. Follow the curl in
 * the rest frame, starting at its root below the rump. The arc length
 * is approximated by the angle around the center of the fitted loop. */
static inline float dm1_rat_tail_turn(const DM1ModernCreatureVertex *v)
{
    if (v->z>=-1.09f || (v->y>0.4f && v->z>=-1.42f)) return 0.0f;
    float angle=atan2f(v->y-0.47f,v->x-0.39f);
    return fmaxf(0.0f, (angle+2.72f)*2.65f);
}

/* G613-G616 show narrow overlapping linen at the face and broader
 * diagonal turns around the torso. Parameterize on the imported rest
 * mesh so the wrap follows Bob's arm motion across UV islands. */
static inline float dm1_mummy_linen_turn(const DM1ModernCreatureVertex *v)
{
    float x=v->x,y=v->y,z=v->z;
    float arm=fminf(1.0f,fmaxf(0.0f,(fabsf(x)-0.19f)*12.0f));
    float tunic=fminf(1.0f,fmaxf(0.0f,(y-0.77f)*6.0f));
    float head=fminf(1.0f,fmaxf(0.0f,(y-1.49f)*14.0f));
    float leg=13.0f*y+2.5f*x+0.18f*sinf(17.0f*y-14.0f*x)+1.2f*z;
    float chest=13.7f*y-2.0f*x+0.25f*sinf(12.0f*y+13.0f*x)+0.6f*z;
    float sleeve=14.0f*y-4.0f*fabsf(x)-6.0f*z+1.3f;
    float face=(y-1.515f)*20.0f+21.0f+1.5f*x+0.20f*sinf(31.0f*y+12.0f*x);
    float turn=leg+tunic*(chest+arm*(sleeve-chest)-leg);
    return turn+head*(face-turn)+0.04f*sinf(43.0f*x+23.0f*z+18.0f*y);
}

/* PC34 G594 has a gray iris. G595 turns it red during the attack.
 * Use the rest position so that the color follows the moving eye. */
static inline void dm1_creature_surface_color(
    const Dm1ModernPrimitive *p, const DM1ModernCreatureVertex *rest,
    const DM1ModernCreatureSurface *surface, float color[3])
{
    memcpy(color, surface->baseColor, 3 * sizeof(float));
    if (p->kind == DM1_MODERN_ITEM && p->sourceItemMesh &&
        p->sourceItemNeutralLoss && p->sourceItemType == THING_TYPE_ARMOUR &&
        p->sourceItemSubtype == 56 && rest->material < 2) {
        float gain = 1.0f - p->sourceItemNeutralLoss / 255.0f;
        /* The scanned pair has one material. Its gold trim is saturated. */
        float high = fmaxf(color[0], fmaxf(color[1], color[2]));
        float low = fminf(color[0], fminf(color[1], color[2]));
        if (p->sourceItemDisplayTilt == DM1_MODERN_SCAN_FLOOR_TILT && low < 0.6f * high)
            gain = 1.0f;
        for (int k = 0; k < 3; k++) color[k] *= gain;
    }
    /* The black gap below the G613 sockets opens one row taller in
     * G616. Keep the shading on the original lower face as Bob lifts
     * the wrists past it, including vertices on the linen UV seams. */
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 10 &&
        !p->sourceItemMesh && rest->z > 0.145f && rest->y > 1.53f &&
        rest->y < 1.61f && fabsf(rest->x) < 0.047f) {
        float strike = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
        float dx = rest->x / 0.044f;
        float dy = ((rest->y-1.575f)-0.005f*strike)/(0.018f+0.015f*strike);
        float edge = fminf(1.0f, dx*dx+dy*dy);
        float gain = 0.01f+0.99f*edge;
        for (int k=0;k<3;k++) color[k] *= gain;
    }
    /* G588/G589 pair green mantle folds with deep blue (10 maps to
     * 14 on map 4). Follow the cool grooves already in the Tripo
     * texture and the undersides of Bob's five cyan siphons. */
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 1 &&
        !p->sourceItemMesh && rest->material < 2) {
        float blue=0.0f;
        if (rest->material == 1) {
            /* The roots are green. Keep the shading on the same side
             * of each tube as its tip curls upward during G589. */
            float tip=fminf(1.0f,fmaxf(0.0f,(1.46f-rest->y)/0.17f));
            blue=tip*fminf(1.0f,fmaxf(0.0f,0.29f-0.85f*rest->ny));
        } else if (rest->y>0.14f) {
            blue=fminf(1.0f,fmaxf(0.0f,7.0f*(color[2]-0.64f*color[1])));
        }
        blue*=blue*(3.0f-2.0f*blue);
        color[1]*=1.0f-0.88f*blue;
        color[2]+=(0.82f-color[2])*blue;
    }
    /* The stones go dark around the exposed G606 eye, with a bright rim. */
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 7 &&
        rest->material == 0) {
        float flash = fminf(1.0f, fmaxf(0.0f, p->creatureAttack));
        float rim = fmaxf(0.0f, rest->ny);
        for (int k = 0; k < 3; k++) color[k] *= 1.0f - flash * (0.85f - 0.62f*rim*rim);
    }
    /* G594/G595 show gold (11) amid the cyan (9) on both the crown
     * and the globe. Follow the brighter Tripo scales and the raised
     * sides of the Bob stalks in the rest pose. Keep the iris clear. */
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 3 &&
        !p->sourceItemMesh && (rest->material == 0 || rest->material == 3)) {
        float gold=0.0f;
        if (rest->material == 3) {
            gold=fmaxf(rest->ny*0.94f, color[0]*1.7f);
        } else if (rest->z>0.0f) {
            float x=rest->x/0.35f, y=(rest->y-0.61f)/0.264f;
            float radius2=x*x+y*y;
            if (radius2>1.18f)
                gold=fmaxf(color[0]*1.6f, (color[2]-0.28f-0.18f*rest->y)*11.0f);
        }
        gold=fminf(1.0f,fmaxf(0.0f,gold));
        gold*=gold*(3.0f-2.0f*gold);
        color[0]+=(1.0f-color[0])*gold;
        color[1]+=(0.80f-color[1])*gold;
        color[2]+=(0.022f-color[2])*gold;
    }
    if (p->kind == DM1_MODERN_CREATURE && p->sourceCreatureType == 3 &&
        !p->sourceItemMesh && p->creatureAttack >= 0.5f &&
        rest->material == 0 && rest->z > 0.3f) {
        float x = rest->x / 0.35f, y = (rest->y - 0.61f) / 0.264f;
        float radius2 = x*x + y*y;
        float mix = fminf(1.0f, fmaxf(0.0f, (0.85f - radius2) * 4.0f));
        /* G595 interleaves red (8) and brown (5) around the
         * round pupil. Keep the warm inner ring on the Tripo
         * cornea, behind Bob's pupil and white reflection. */
        float brown = fminf(1.0f, fmaxf(0.0f, (0.47f-radius2)*3.2f));
        color[0] += mix * (1.0f - 0.68f*brown - color[0]);
        color[1] += mix * (0.067f*brown - color[1]);
        color[2] *= 1.0f - mix;
    }
}

static inline float dm1_creature_view_cosine2(const Dm1ModernCamera *camera,
    float x, float y, float z, const float normal[3])
{
    x-=camera->x;
    z-=camera->z;
    float dot=x*normal[0]+y*normal[1]+z*normal[2];
    return dot*dot/fmaxf(0.0001f,x*x+y*y+z*z);
}

/* PC34 G590–592 paint cyan (4) along the arms with deep blue (14)
 * at the edges. Restrict the shading to blue atlas samples beyond
 * Bob's shoulder guides. Use the original texture for skin detail. */
static inline void dm1_giggler_arm(const DM1ModernCreatureVertex *rest,
    const Dm1ModernCamera *camera,float x,float y,float z,
    const float normal[3],float color[3])
{
    if (fabsf(rest->x)<0.32f || rest->y<0.7f ||
        color[2]<=1.45f*color[1] || color[2]<=1.7f*color[0]) return;
    float cosine2=dm1_creature_view_cosine2(camera,x,y,z,normal);
    float cyan=fminf(1.0f,fmaxf(0.0f,(cosine2-0.18f)*2.1f));
    cyan*=cyan*(3.0f-2.0f*cyan);
    color[0]*=0.32f;
    color[1]=fminf(1.0f,color[1]*(0.09f+2.55f*cyan));
    color[2]=fminf(1.0f,color[2]*(1.55f-0.38f*cyan));
}

/* G605/G606 show squared planes on the stones, even when they
 * part around the eye. Bob's 29 stones follow the reduced Tripo
 * core and precede the timber. Keep their beveled edges soft. */
static inline int dm1_rockpile_facet(const Dm1ModernPrimitive *p,
    const DM1ModernCreatureMesh *mesh, unsigned i, float scale, float face[3])
{
    enum { STONES=1114, TIMBER=2014 };
    if (p->kind!=DM1_MODERN_CREATURE || p->sourceCreatureType!=7 ||
        mesh->indices[i]<STONES || mesh->indices[i]>=TIMBER) return 0;
    const DM1ModernCreatureVertex *a=mesh->vertices+mesh->indices[i];
    const DM1ModernCreatureVertex *b=mesh->vertices+mesh->indices[i+1];
    const DM1ModernCreatureVertex *c=mesh->vertices+mesh->indices[i+2];
    float ux=b->x-a->x,uy=b->y-a->y,uz=b->z-a->z;
    float vx=c->x-a->x,vy=c->y-a->y,vz=c->z-a->z;
    DM1ModernCreatureVertex v={0};
    v.nx=uy*vz-uz*vy;
    v.ny=uz*vx-ux*vz;
    v.nz=ux*vy-uy*vx;
    float ignored[3];
    dm1_creature_transform(p,&v,scale,ignored,face);
    return 1;
}

static inline void dm1_rockpile_normal(const float face[3],float n[3])
{
    for (int c=0;c<3;c++) n[c]=0.57f*n[c]+0.43f*face[c];
    float length=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
    if (length>0.00001f) for (int c=0;c<3;c++) n[c]/=length;
}

static inline void dm1_creature_surface_normal(
    const Dm1ModernPrimitive *p, const DM1ModernCreatureMesh *mesh,
    const DM1ModernCreatureSurface *surface, float horizontalScale, float normal[3])
{
    DM1ModernCreatureVertex v = {0};
    float ignored[3];
    /* Posed normals follow the animated limbs, siphons and eye stalks.
     * Their independent corner UVs and colors still come from the atlas. */
    if (p->kind == DM1_MODERN_CREATURE &&
        ((p->sourceCreatureType >= 1 && p->sourceCreatureType <= 4) ||
         p->sourceCreatureType == 10)) return;
    /* Older imported surfaces (including the chest) carry UV and color
     * only. Retain the caller's transformed vertex normal in that case. */
    if (surface->normal[0] == 0.0f && surface->normal[1] == 0.0f &&
        surface->normal[2] == 0.0f) return;
    v.nx = surface->normal[0];
    v.nz = surface->normal[2];
    v.ny = surface->normal[1] - mesh->shearX*v.nx - mesh->shearZ*v.nz;
    dm1_creature_transform(p, &v, horizontalScale, ignored, normal);
}

/* Resolve the corresponding prior mesh before transforming vertices. A
 * changed topology must never be treated as articulated correspondence. */
static inline int dm1_creature_previous_pose(
    const Dm1ModernPrimitive *p, const DM1ModernCreatureMesh *current,
    Dm1ModernPrimitive *previous, const DM1ModernCreatureMesh **mesh,
    float *scale)
{
    const DM1ModernCreatureMesh *prior;
    if (!p || !current || !previous || !mesh || !scale ||
        !p->hasPreviousCreaturePose || p->previousCreatureFacing > 3u ||
        !isfinite(p->previousX) || !isfinite(p->previousY) ||
        !isfinite(p->previousZ) || !isfinite(p->previousCreatureWidth) ||
        !isfinite(p->previousCreatureHeight) ||
        p->previousCreatureWidth <= 0.0f || p->previousCreatureHeight <= 0.0f)
        return 0;
    prior = dm1_creature_draw_mesh(p,
        p->previousCreaturePhase, p->previousCreatureAttack);
    if (!prior || prior->vertexCount != current->vertexCount ||
        prior->indexCount != current->indexCount ||
        memcmp(prior->indices, current->indices,
               (size_t)current->indexCount * sizeof(current->indices[0])) != 0)
        return 0;
    *previous = *p;
    previous->x = p->previousX;
    previous->y = p->previousY;
    previous->z = p->previousZ;
    previous->width = p->previousCreatureWidth;
    previous->height = p->previousCreatureHeight;
    previous->sourceCreatureFacing = p->previousCreatureFacing;
    *scale = dm1_creature_pose_horizontal_scale(prior, previous->width, previous->height, p->sourceCreatureType);
    if (!isfinite(*scale) || *scale <= 0.0f) return 0;
    *mesh = prior;
    return 1;
}

#endif
