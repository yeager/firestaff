/* Exercise the actual CPU rasterizer for every PC34 creature volume. */
#include "dm1_modern_creature_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_modern_longitude.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef DM1_CREATURE_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[448 * 272];
static float gpuHdr[448 * 272 * 3], gpuDepth[448 * 272];
static float gpuVelocity[448 * 272 * 2];
static float gpuNormals[448 * 272 * 3];
static int checkEmission;
#endif

enum { W = 448, H = 272, N = W * H };
static Dm1ModernScene scene;
static float hdr[N * 3], depth[N], normal[N * 3], velocity[N * 2];
static float referenceSamples[N * 3];
static float scaleNormals[N * 3];
static uint16_t material[N];
static uint8_t mask[224 * 136 * 4];
static int motionMode, transparentSource, rearReceipt;
static float flamePhase = 0.7f;
static uint8_t transparentSprite[224 * 136 * 4];

static const int surfaces[] = {0, 5, 12, 14, 15, 16, 17, 18, 20, 21, 22, 25, 26};

static int checks_surface_normals(int type)
{
    if (type == 6) return 1;
    for (unsigned i = 0; i < sizeof(surfaces)/sizeof(*surfaces); ++i)
        if (type == surfaces[i]) return 1;
    return 0;
}

static int ownBody; /* GL draws a jointed body, the CPU the shared mesh. */

static unsigned render(int type, unsigned facing, float attack)
{
    Dm1ModernCamera camera = {0};
    Dm1ModernPrimitive p = {0};
    Dm1ModernFrame frame = {W, H, hdr, depth, normal, velocity, material};
    unsigned count = 0;
    float nearest = 1000, farthest = 0;
    camera.x = camera.previousX = 5.5f;
    camera.z = camera.previousZ = 6.5f;
    camera.fieldOfViewRadians = 1.10f;
    p.kind = DM1_MODERN_CREATURE;
    p.materialId = 6;
    p.sourceCreatureType = (uint8_t)type;
    p.sourceCreatureMesh = 1;
    p.sourceCreatureFacing = (uint8_t)facing;
    p.creaturePhase = 0.7f;
    p.creatureAttack = attack;
    p.x = p.previousX = 7.0f;
    p.z = p.previousZ = 6.5f;
    p.width = 0.85f;
    p.height = type == 7 ? p.width * (attack ? 1.0f : 43.0f/64.0f) : 1.1f;
    if (type == 6) {
        p.width = 0.72f;
        p.height = p.width * 60.0f / 64.0f;
        p.y = -0.018f;
    }
    if (type == 19) {
        /* G647–650 share the 64 by 84 frame. Keep the high core
         * inside the test camera at the same angular size as D1. */
        p.width = 0.525f;
        p.height = p.width * 84.0f / 64.0f;
        if (rearReceipt) dm1_modern_fit_materializer(&p,1,0,649,0,64,84);
    }
    if (type == 20) {
        p.width = 1.16f;
        p.height = p.width * (attack ? 80.0f : 27.0f) / 112.0f;
        p.y = -0.035f;
        dm1_modern_fit_water_elemental(&p, p.x - camera.x);
    }
    if (type == 16) {
        p.sourceTrolinForm = !(facing&1u) ? DM1_TROLIN_PROFILE :
                             facing==1 ? DM1_TROLIN_REAR : DM1_TROLIN_FRONT;
        p.sourceOituProfileMirror = facing==0;
        p.width = 0.63f;
        p.height = p.width * ((facing & 1u) && !attack ? 83.0f : 74.0f) / 64.0f;
        p.y = -0.018f;
    }
    if (type == 21) {
        p.width = 1.09f;
        p.height = p.width * ((facing & 1u) ? 77.0f : 81.0f) / 112.0f;
        p.y = -0.035f;
    }
    if (type == 22) {
        p.width = 0.66f;
        p.height = p.width * ((facing & 1u) && !attack ? 87.0f : 89.0f) / 64.0f;
        p.y = 0.04f;
    }
    if (type == 0) {
        p.width = 1.04f;
        p.height = p.width * 84.0f / 112.0f;
        p.y = -0.018f;
    }
    if (type == 1) {
        p.width = 0.69f;
        p.height = p.width * (attack ? 69.0f : 66.0f) / 64.0f;
    }
    if (type == 4) {
        p.width = (facing & 1u) ? 0.55f : 0.55f * 112.0f/64.0f;
        p.height = 0.55f;
    }
    if (type == 5) {
        p.sourceOituProfileMirror = facing==0 || facing==1;
        p.width = (facing & 1u) ? 0.628f : 1.046f;
        p.height = 0.641f;
    }
    if (type == 8) {
        p.width = 0.676f;
        p.height = p.width * (attack ? 93.0f : 83.0f) / 64.0f;
    }
    if (type == 9) {
        p.sourceGolemForm = !(facing&1u) ? DM1_GOLEM_PROFILE :
                            facing==1 ? DM1_GOLEM_REAR : DM1_GOLEM_FRONT;
        p.sourceOituProfileMirror = facing==0;
        p.width = 0.568f;
        p.height = 0.896f;
    }
    if (type == 11) {
        p.creaturePhase = flamePhase;
        p.width = 0.584f;
        p.height = p.width * (attack ? 99.0f : 80.0f) / 64.0f;
    }
    if (type == 12) {
        p.sourceSkeletonForm = !(facing&1u) ? DM1_SKELETON_PROFILE :
                               facing==1 ? DM1_SKELETON_REAR : DM1_SKELETON_FRONT;
        p.sourceOituProfileMirror = facing==0;
        p.width = 0.66f;
        p.height = p.width * (attack ? 76.0f : 80.0f) / 64.0f;
    }
    if (type == 13) {
        p.sourceCouatlForm = !(facing&1u) ? DM1_COUATL_PROFILE :
                             facing==1 ? DM1_COUATL_REAR : DM1_COUATL_FRONT;
        p.width = 0.55f * ((facing & 1u) ? 64.0f : 112.0f) / 64.0f;
        p.height = 0.55f * ((facing & 1u) ? (attack ? 90.0f : 96.0f) : 93.0f) / 64.0f;
    }
    if (type == 14) {
        p.width = (facing & 1u) ? 0.8f : 0.4f;
        p.height = 0.8f * (attack ? 56.0f : 49.0f) / 64.0f;
        p.y = -0.018f;
    }
    if (type == 15) {
        p.width = 0.525f * ((facing & 1u) ? 64.0f : 112.0f) / 64.0f;
        p.height = 0.525f * ((facing & 1u) ? (attack ? 67.0f : 59.0f) : 43.0f) / 64.0f;
        p.y = -0.15f;
    }
    if (type == 17) {
        p.width = 0.49f;
        p.height = p.width * ((facing & 1u) && !attack ? 49.0f : 53.0f) / 48.0f;
        p.y = 0.075f;
    }
    if (type == 18) {
        p.sourceArmourForm = !(facing&1u) ? DM1_ARMOUR_PROFILE :
                             facing==1 ? DM1_ARMOUR_REAR : DM1_ARMOUR_FRONT;
        p.sourceOituProfileMirror = facing==0;
        p.width = 0.66f;
        p.height = p.width * 89.0f / 64.0f;
        p.y = 0.04f;
    }
    if (type == 25 || type == 26) {
        p.width = 0.54f;
        p.height = p.width * 93.0f/64.0f;
    }
    if (type == 24) {
        p.width = 1.05f * ((facing & 1u) ? 128.0f : 144.0f) / 128.0f;
        p.height = 1.05f * 94.0f / 128.0f;
        p.y = -0.022f;
    }
    p.sourceMaskX = 0;
    p.sourceMaskY = 33;
    p.sprite = (Dm1ModernTexture){transparentSource ? transparentSprite : mask,
                                 224, 136, 224 * 4};
    p.sourceVisibility = (Dm1ModernTexture){mask, 224, 136, 224 * 4};
    if (motionMode) {
        p.hasPreviousCreaturePose = 1;
        p.previousCreatureFacing = (uint8_t)facing;
        p.previousCreaturePhase = p.creaturePhase;
        p.previousCreatureAttack = p.creatureAttack;
        p.previousCreatureWidth = p.width;
        p.previousCreatureHeight = p.height;
        if (motionMode == 2) p.previousCreaturePhase = 0.0f;
        if (motionMode == 3) p.previousCreatureAttack = 0.0f;
        if (motionMode == 4) p.previousCreatureFacing = (uint8_t)((facing + 1u) & 3u);
        if (motionMode == 5) p.previousZ -= 0.05f;
        if (motionMode == 6) p.previousCreatureWidth *= 0.8f;
    }
    scene.primitiveCount = 0;
    if (!dm1_modern_scene_add_primitive(&scene, &p) ||
        !dm1_modern_scene_render(&scene, &camera, &frame)) return 0;
    for (int i = 0; i < N; ++i) {
        if (material[i] != 6) continue;
        float length = normal[i*3]*normal[i*3] +
            normal[i*3+1]*normal[i*3+1] + normal[i*3+2]*normal[i*3+2];
        if (!isfinite(depth[i]) || !isfinite(length) ||
            fabsf(length - 1.0f) > 0.01f) return 0;
        for (int c = 0; c < 3; ++c) if (!isfinite(hdr[i*3+c])) {
            fprintf(stderr, "Creature %d facing %u CPU HDR (%d,%d) channel %d = %g\n",
                    type, facing, i%W, i/W, c, hdr[i*3+c]);
            return 0;
        }
        nearest = fminf(nearest, depth[i]);
        farthest = fmaxf(farthest, depth[i]);
        ++count;
    }
#ifdef DM1_CREATURE_RENDER_GL
    {
        Dm1ModernFrame gpu = {W, H, (checkEmission || motionMode) ? gpuHdr : NULL,
            (checkEmission || motionMode) ? gpuDepth : NULL,
            (checks_surface_normals(type) || type == 7) && motionMode ? gpuNormals : NULL,
            motionMode ? gpuVelocity : NULL, gpuMaterial};
        unsigned difference = 0;
        if (!dm1_modern_gl_render(&gl, &scene, &camera, &gpu)) return 0;
        for (int i = 0; i < N; ++i) {
            difference += (material[i] == 6) != (gpuMaterial[i] == 6);
            if (!gpu.hdrRgb || gpuMaterial[i] != 6) continue;
            for (int c = 0; c < 3; ++c) if (!isfinite(gpuHdr[i*3+c])) {
                fprintf(stderr, "Creature %d facing %u GL HDR (%d,%d) channel %d = %g\n",
                        type, facing, i%W, i/W, c, gpuHdr[i*3+c]);
                return 0;
            }
        }
        if (!ownBody && difference > count / 10 + 16) {
            fprintf(stderr, "CPU/GPU coverage differs for %d by %u pixels\n",
                    type, difference);
            return 0;
        }
        if (checkEmission) {
            float brightest = 0;
            for (int i = 0; i < N; ++i)
                if (gpuMaterial[i] == 6) brightest = fmaxf(brightest, gpuHdr[i*3]);
            if (brightest < 0.001f) return 0;
        }
    }
#endif
    return farthest - nearest > 0.01f ? count : 0;
}

/* G647–650. Both colors survive without incident lighting and the
 * blue centroid lies below the cyan one. G647 and G650 face us. */
static int materializer_core(const float *pixels, const uint16_t *ids, int front)
{
    unsigned blue=0,cyan=0,white=0,blueY=0,cyanY=0;
    for (int i=0;i<N;i++) {
        const float *c=pixels+3*i;
        if (ids[i]!=6 || c[2]<0.40f) continue;
        if (c[0]>0.25f) white++;
        else if (c[1]<0.15f) {blue++;blueY+=i/W;}
        else if (c[1]>0.35f) {cyan++;cyanY+=i/W;}
    }
    if (cyan>40 && blue>20 && blueY*cyan>cyanY*blue && (white>=3)==front) return 1;
    fprintf(stderr,"Materializer front=%d cyan=%u blue=%u white=%u\n",front,cyan,blue,white);
    return 0;
}

static int materializer_rear(const uint16_t *ids)
{
    int left=W,right=0,top=H,bottom=0;
    for (int i=0;i<N;i++) if (ids[i]==6) {
        if (i%W<left) left=i%W;
        if (i%W>right) right=i%W;
        if (i/W<top) top=i/W;
        if (i/W>bottom) bottom=i/W;
    }
    /* The fixture projects each source pixel onto two samples. */
    if (right-left>=28 && right-left<=31 && bottom-top>=24 &&
        bottom-top<=27 && bottom<H/2) return 1;
    fprintf(stderr,"G649 extent x=%d..%d y=%d..%d\n",left,right,top,bottom);
    return 0;
}

static int materializer_receipts(void)
{
    Dm1ModernPrimitive p={0};
    p.kind=DM1_MODERN_CREATURE;
    p.sourceCreatureMesh=1;
    p.sourceCreatureType=19;
    p.sourceCreatureFacing=1;
    p.width=64;
    p.height=84;
    for (int g=647;g<=650;g++)
        if (g!=649) dm1_modern_fit_materializer(&p,1,0,g,0,64,84);
    dm1_modern_fit_materializer(&p,3,0,649,0,64,84);
    dm1_modern_fit_materializer(&p,1,1,649,0,64,84);
    dm1_modern_fit_materializer(&p,1,0,649,1,64,84);
    dm1_modern_fit_materializer(&p,1,0,649,0,63,84);
    dm1_modern_fit_materializer(&p,1,0,649,0,64,83);
    p.sourceCreatureType=20;
    dm1_modern_fit_materializer(&p,1,0,649,0,64,84);
    if (p.sourceMaterializerForm || p.width!=64 || p.height!=84) return 0;
    p.sourceCreatureType=19;
    for (int mirror=0;mirror<2;mirror++) {
        p.sourceCreatureFacing=mirror?0:2;
        dm1_modern_fit_materializer(&p,1,0,648,!mirror,64,84);
        dm1_modern_fit_materializer(&p,1,1,648,mirror,64,84);
        dm1_modern_fit_materializer(&p,1,0,648,mirror,64,83);
        if (p.sourceMaterializerForm) return 0;
        dm1_modern_fit_materializer(&p,1,0,648,mirror,64,84);
        const DM1ModernCreatureMesh *sparks=dm1_creature_draw_mesh(&p,0,1);
        if (p.sourceMaterializerForm!=DM1_MATERIALIZER_SPARKS || !sparks ||
            sparks->vertexCount!=1506 || sparks->indexCount!=7680 ||
            p.width!=64 || p.height!=84) return 0;
        unsigned coreCount=0;
        for (unsigned i=0;i<sparks->vertexCount;i++) {
            if (sparks->vertices[i].material==3) coreCount++;
            else if (sparks->vertices[i].material!=1) return 0;
        }
        if (coreCount!=DM1_MATERIALIZER_CORE_VERTICES) return 0;
        p.sourceMaterializerForm=0;
    }
    p.sourceCreatureFacing=1;
    dm1_modern_fit_materializer(&p,1,0,649,0,64,84);
    const DM1ModernCreatureMesh *core=dm1_creature_draw_mesh(&p,0,0);
    const DM1ModernCreatureMesh *full=dm1_creature_cached_mesh(19,0,0);
    if (!core || !full || core->vertexCount!=162 || core->indexCount!=960 ||
        full->vertexCount!=2972 || p.width!=15 || p.height!=13 ||
        p.y!=32.5f || p.z!=-0.5f) return 0;
    for (unsigned i=0;i<core->vertexCount;i++)
        if (core->vertices[i].material!=3) return 0;
    return 1;
}

/* G661 and G664 have two red eyes with warm centers. The back
 * of the hood occludes both lights in G663. G662 exposes one. */
static int chaos_eyes(const float *pixels, const uint16_t *ids, int expected)
{
    int red=0,warm=0,runs=0,previous=0;
    for (int x=0;x<W;x++) {
        int lit=0;
        for (int y=0;y<H;y++) {
            int i=y*W+x;
            const float *c=pixels+3*i;
            if (ids[i]!=6 || c[0]<0.15f) continue;
            if (c[1]<0.04f && c[2]<0.01f) red++;
            if (c[1]>0.08f && c[1]<0.30f*c[0] && c[2]<0.01f) warm++;
            lit=1;
        }
        if (lit && !previous) runs++;
        previous=lit;
    }
    if (runs==expected && (expected<2 || (red>=4 && warm>=2))) return 1;
    fprintf(stderr,"Lord Chaos expected=%d runs=%d red=%d warm=%d\n",expected,runs,red,warm);
    return 0;
}

/* The center of occlusion on the front of the torso follows the
 * clasp from G609 to G612. The club, crest and eyes retain their finish. */
static int golem_clasp(void)
{
    Dm1ModernPrimitive p={0};
    DM1ModernCreatureMaterial slots[DM1_MODERN_CREATURE_MATERIALS];
    float center[2]={0};
    p.kind=DM1_MODERN_CREATURE;
    p.sourceCreatureType=9;
    for (int i=0;i<DM1_MODERN_CREATURE_MATERIALS;i++)
        if (!dm1_creature_pose_material(&p,i,&slots[i])) return 0;
    for (int strike=0;strike<2;strike++) {
        p.creatureAttack=(float)strike;
        const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(9,0,p.creatureAttack);
        if (!m || m->vertexCount!=3583) return 0;
        const DM1ModernCreatureFinish *finish=dm1_modern_creature_finish(9,m->vertexCount);
        if (!finish) return 0;
        /* The G610 recesses travel with the club. Divide out the
         * baked grain to isolate the occlusion on adjacent spokes. */
        for (int j=0;j<2;j++) {
            unsigned k=2827+12*16+(j?4:2);
            DM1ModernCreatureMaterial basalt=dm1_creature_vertex_material(&p,slots,m->vertices+k,finish,k);
            float gain=basalt.baseColor[0]*128.0f/(slots[1].baseColor[0]*finish[k].value);
            if (!isfinite(gain) || fabsf(gain-(j?0.21f:0.84f))>0.001f ||
                basalt.roughness<0.55f || basalt.metallic>0.28f) return 0;
        }
        float weight=0;
        for (unsigned i=0;i<m->vertexCount;i++) {
            const DM1ModernCreatureVertex *v=m->vertices+i;
            DM1ModernCreatureMaterial mat=dm1_creature_vertex_material(&p,slots,v,NULL,i);
            if (v->material!=0) {
                if (memcmp(mat.baseColor,slots[v->material].baseColor,sizeof(mat.baseColor))) return 0;
                continue;
            }
            if (i>=773 || v->z<=0.10f || fabsf(v->x)>0.42f) continue;
            float shade=1.0f-mat.baseColor[0]/slots[0].baseColor[0];
            if (shade<0.0f || shade>=1.0f) return 0;
            center[strike]+=shade*v->y;
            weight+=shade;
        }
        if (weight<1.0f) return 0;
        center[strike]/=weight;
    }
    if (center[0]>center[1]+0.10f) return 1;
    fprintf(stderr,"Golem shade center rest=%g attack=%g\n",center[0],center[1]);
    return 0;
}

/* G601. The map-8 D1 image reserves cyan for the upper fork.
 * The lower legs are rust with gold claws. */
static int ruster_legs(const float *pixels, const uint16_t *ids)
{
    unsigned fork=0,cyan=0,rust=0,gold=0;
    for (int i=0;i<N;i++) {
        const float *c=pixels+3*i;
        if (ids[i]!=6) continue;
        int turquoise=c[1]>2.0f*c[0] && c[2]>2.0f*c[0] && c[2]>0.01f;
        if (i<W*H/2 && turquoise && c[1]>0.7f*c[2]) fork++;
        if (i<(H/2+60)*W) continue;
        cyan+=turquoise;
        if (c[0]>2.0f*c[1] && c[0]>2.0f*c[2] && c[0]>0.01f) rust++;
        if (c[0]>0.1f && c[1]>0.4f*c[0] && c[2]<0.2f*c[1]) gold++;
    }
    if (fork>=10 && cyan<=2 && rust>=100 && gold>=20) return 1;
    fprintf(stderr,"G601 fork=%u legs cyan=%u rust=%u gold=%u\n",fork,cyan,rust,gold);
    return 0;
}

/* G590–592 retain both blue and cyan on the arms as they turn. */
static int giggler_arms(const float *pixels, const uint16_t *ids)
{
    unsigned blue=0,cyan=0;
    for (int i=0;i<N;i++) {
        const float *c=pixels+3*i;
        if (ids[i]!=6 || c[2]<0.025f || c[2]<3.0f*c[0]) continue;
        if (c[2]>5.0f*c[1]) blue++;
        if (c[1]>0.75f*c[2] && c[1]<1.5f*c[2]) cyan++;
    }
    if (blue>=40 && cyan>=40) return 1;
    fprintf(stderr,"Giggler arms blue=%u cyan=%u\n",blue,cyan);
    return 0;
}

/* G598. The outer arc of the tail lies clear of the hind leg.
 * Look for full-width dark bands between brighter sections. */
static int rat_tail_rings(const float *pixels, const uint16_t *ids)
{
    float crest[60]={0};
    for (int y=0;y<60;y++) for (int x=W/2-90;x<W/2-62;x++) {
        int i=(H/2+12+y)*W+x;
        if (ids[i]==6) crest[y]=fmaxf(crest[y],pixels[3*i+1]);
    }
    int rings=0,previous=0;
    for (int y=5;y<55;y++) {
        int dark=crest[y]>0 && crest[y]<0.58f*fminf(crest[y-5],crest[y+5]);
        if (dark && !previous) rings++;
        previous=dark;
    }
    if (rings>=3) return 1;
    fprintf(stderr,"G598 visible tail rings %d\n",rings);
    return 0;
}

/* G588/G589. The cyan siphons darken to blue and the lower mantle
 * shows blue grooves between the green folds. */
static int slime_folds(const float *pixels, const uint16_t *ids)
{
    unsigned upper=0,lower=0,green=0,cyan=0;
    for (int i=0;i<N;i++) {
        const float *c=pixels+3*i;
        if (ids[i]!=6) continue;
        if (c[1]>0.025f && c[1]>3.0f*c[0] && c[1]>2.0f*c[2]) green++;
        if (c[2]>0.025f && c[1]>0.6f*c[2] && c[1]<1.4f*c[2] && c[1]>3.0f*c[0]) cyan++;
        if (c[2]<0.025f || c[2]<3.0f*c[0] || c[2]<3.0f*c[1]) continue;
        if (i/W<H/2-21) upper++;
        if (i/W>=H/2) lower++;
    }
    if (upper>=60 && lower>=500 && green>=500 && cyan>=120) return 1;
    fprintf(stderr,"Slime blue upper=%u lower=%u green=%u cyan=%u\n",upper,lower,green,cyan);
    return 0;
}

/* G594/G595 show gold along the stalks and below the central eye. */
static int wizard_gold(const float *pixels, const uint16_t *ids)
{
    unsigned crown=0,lower=0,cyan=0;
    for (int i=0;i<N;i++) {
        const float *c=pixels+3*i;
        if (ids[i]!=6) continue;
        if (c[1]>2.0f*c[0] && c[2]>2.0f*c[0] && c[2]>0.025f) cyan++;
        if (c[0]<0.025f || c[0]<2.0f*c[2] || c[1]<2.0f*c[2] ||
            c[1]<0.55f*c[0] || c[1]>1.6f*c[0]) continue;
        if (i/W<H/2-56) crown++;
        if (i/W>=H/2+34) lower++;
    }
    if (crown>=140 && lower>=200 && cyan>=300) return 1;
    fprintf(stderr,"Wizard Eye gold crown=%u lower=%u cyan=%u\n",crown,lower,cyan);
    return 0;
}

/* G595 has a dark round pupil, a warm inner ring and a red iris. */
static int wizard_iris(const float *pixels, const uint16_t *ids)
{
    unsigned black=0,brown=0,red=0;
    for (int y=155; y<=223; ++y)
        for (int x=W/2-34; x<=W/2+34; ++x) {
            unsigned i=y*W+x;
            const float *c=pixels+3*i;
            int dx=x-W/2, dy=y-189, r2=dx*dx+dy*dy;
            if (ids[i]!=6) continue;
            if (r2<13*13 && c[0]+c[1]+c[2]<0.04f) ++black;
            if (r2>=18*18 && r2<26*26 && c[1]>0.98f*c[2] &&
                c[0]>1.45f*c[1] && c[0]<2.4f*c[1]) ++brown;
            if (r2>=28*28 && r2<34*34 && c[0]>3.0f*c[1]) ++red;
        }
    if (black>=400 && brown>=70 && red>=700) return 1;
    fprintf(stderr,"Wizard Eye pupil=%u brown=%u red=%u\n",black,brown,red);
    return 0;
}

/* G605. Count breaks between nearby planes within the stones.
 * The depth cutoff excludes silhouettes and most overlapping layers. */
static int rockpile_planes(const float *normals, const float *z, const uint16_t *ids)
{
    unsigned planes=0;
    for (int i=1;i<N;i++) {
        if (i%W==0 || ids[i]!=6 || ids[i-1]!=6 || fabsf(z[i]-z[i-1])>=0.003f) continue;
        float dot=0;
        for (int k=0;k<3;k++) dot+=normals[3*i+k]*normals[3*(i-1)+k];
        if (dot<0.98f) planes++;
    }
    if (planes>=1300) return 1;
    fprintf(stderr,"G605 facet transitions %u\n",planes);
    return 0;
}

static unsigned red_pixels(const float *pixels, const uint16_t *ids)
{
    unsigned count = 0;
    for (int i = 0; i < N; ++i) {
        const float *c = pixels + 3*i;
        if (ids[i] == 6 && c[0] > 0.02f && c[0] > c[1]*4 && c[0] > c[2]*4)
            ++count;
    }
    return count;
}

/* Each G627 iris sits in the shade of its upper lid. G630 retains a
 * bright white centre and a cooler, darker rim on the curved eye. */
static int vexirk_eye_materials(void)
{
    Dm1ModernPrimitive p={0};
    DM1ModernCreatureMaterial slots[4];
    p.kind=DM1_MODERN_CREATURE;
    p.sourceCreatureType=14;
    p.sourceCreatureMesh=1;
    for (int cast=0;cast<2;cast++) {
        p.creatureAttack=(float)cast;
        const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(14,0,p.creatureAttack);
        if (!m || m->vertexCount!=4055) return 0;
        for (int i=0;i<4;i++) if (!dm1_creature_pose_material(&p,i,slots+i)) return 0;
        for (unsigned side=0;side<2;side++) {
            unsigned base=cast ? 42*side : 3545+26*side;
            unsigned hi=base+(cast ? 21 : 15),lo=base+(cast ? 5 : 11);
            DM1ModernCreatureMaterial a=dm1_creature_vertex_material(&p,slots,m->vertices+hi,NULL,hi);
            DM1ModernCreatureMaterial b=dm1_creature_vertex_material(&p,slots,m->vertices+lo,NULL,lo);
            if (a.emissive[2]<2*b.emissive[2]) return 0;
            if (cast && (a.emissive[0]<1 || b.emissive[0]>=b.emissive[2])) return 0;
            if (!cast && (a.emissive[0]>0.05f || a.emissive[2]<0.2f)) return 0;
        }
        /* The G630 flash reaches skin above and below each eye.
         * Coordinates are the face UVs in the resting Bob pose. */
        unsigned lit[2][2]={{0}};
        for (unsigned i=84;i<1176;i++) {
            const DM1ModernCreatureVertex *v=m->vertices+i;
            DM1ModernCreatureMaterial skin=dm1_creature_vertex_material(&p,slots,v,NULL,i);
            const float *e=skin.emissive;
            if (e[0]==0 && e[1]==0 && e[2]==0) continue;
            if (!cast || fabsf(v->u-0.5f)>0.34f || fabsf(v->v-0.68f)>0.18f ||
                !(e[0]>=e[1] && e[1]>e[2] && e[2]>0 && e[0]<0.5f)) return 0;
            if (e[0]>0.01f) lit[v->u>0.5f][v->v>0.68f]++;
        }
        if (cast && (!lit[0][0] || !lit[0][1] || !lit[1][0] || !lit[1][1])) return 0;
    }
    return 1;
}

/* Material landmarks must follow both mirrored hands as the fingers open.
 * Keep smoother nail beds on the back of each fingertip and shade the
 * flexion creases without losing the golden G630 light. */
static int vexirk_hand_materials(void)
{
    static const unsigned nails[]={120,168,60,185,108};
    Dm1ModernPrimitive p={0};
    p.kind=DM1_MODERN_CREATURE;
    p.sourceCreatureType=14;
    p.sourceCreatureMesh=1;
    for (int cast=0;cast<2;cast++) {
        p.creatureAttack=(float)cast;
        const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(14,0,p.creatureAttack);
        DM1ModernCreatureMaterial slots[4];
        if (!m || m->vertexCount!=4055 || !dm1_creature_pose_material(&p,1,slots+1)) return 0;
        for (unsigned side=0;side<2;side++) {
            unsigned base=2779+343*side;
            unsigned tips=0,knuckles=0,creases=0;
            for (unsigned j=0;j<343;j++) {
                const DM1ModernCreatureVertex *v=m->vertices+base+j;
                if (v->material!=1) return 0;
                DM1ModernCreatureMaterial mat=dm1_creature_vertex_material(&p,slots,v,NULL,base+j);
                if (mat.roughness<0.4f) {
                    for (int i=0;i<5;i++) if (j==nails[i]) tips++;
                } else if (mat.roughness<0.52f) knuckles++;
                else if (mat.baseColor[1]<0.39f*mat.baseColor[0]) {
                    if (cast && mat.emissive[1]>0.54f*mat.emissive[0]) return 0;
                    creases++;
                }
                if (!cast && mat.emissive[0]!=0.0f) return 0;
            }
            if (tips!=5 || knuckles!=10 || creases!=17) return 0;
        }
    }
    return 1;
}

/* LIGHT0 G630 on map 8. The projected palette is brown even when
 * the base art has a red robe. A partial cutout must not opt in. */
static int vexirk_projected_palette(void)
{
    uint8_t rgba[64*56*4]={0};
    Dm1ModernPrimitive p={0};
    DM1ModernCreatureMaterial slots[4];
    p.kind=DM1_MODERN_CREATURE;
    p.sourceCreatureType=14;
    p.sourceCreatureMesh=1;
    p.creatureAttack=1;
    p.sprite=(Dm1ModernTexture){rgba,64,56,256};
    for (int x=28;x<36;x++) {
        int dark=x==28 || x==32 || x==33;
        uint8_t *c=rgba+(39*64+x)*4;
        c[0]=dark?109:146;
        c[1]=dark?36:73;
        c[3]=255;
    }
    for (int slot=0;slot<4;slot++)
        if (!dm1_creature_pose_material(&p,slot,slots+slot)) return 0;
    DM1ModernCreatureVertex arc={0};
    arc.material=3;
    /* The fourth point of a G630 section is the luminous ridge. */
    DM1ModernCreatureMaterial inner=dm1_creature_vertex_material(&p,slots,&arc,NULL,3962);
    DM1ModernCreatureMaterial rim=dm1_creature_vertex_material(&p,slots,&arc,NULL,3961);
    if (inner.emissive[2] < 4.0f*rim.emissive[2] || inner.emissive[2]<3.0f) return 0;
    if (slots[0].baseColor[0]>0.4f) return 0;
    /* Both lifted cuffs catch the ribbons. With LIGHT0 the two arcs
     * are blue. A red inner trail warms each cuff in the other palette. */
    const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(14,0,1);
    if (!m || m->vertexCount!=4055) return 0;
    for (unsigned side=0;side<2;side++) {
        unsigned lit=0,first=2575+60*side;
        for (unsigned i=first;i<first+60;i++) {
            const DM1ModernCreatureVertex *v=m->vertices+i;
            DM1ModernCreatureMaterial cool=dm1_creature_vertex_material(&p,slots,v,NULL,i);
            rgba[(39*64+32)*4+3]=0;
            DM1ModernCreatureMaterial warm=dm1_creature_vertex_material(&p,slots,v,NULL,i);
            rgba[(39*64+32)*4+3]=255;
            p.creatureAttack=0;
            DM1ModernCreatureMaterial rest=dm1_creature_vertex_material(&p,slots,v,NULL,i);
            p.creatureAttack=1;
            if (rest.emissive[0] || rest.emissive[1] || rest.emissive[2]) return 0;
            lit+=cool.emissive[2]>0.01f && cool.emissive[2]>cool.emissive[0] &&
                 warm.emissive[0]>2.0f*warm.emissive[2];
        }
        if (lit<6) return 0;
    }
    rgba[(39*64+32)*4+3]=0;
    inner=dm1_creature_vertex_material(&p,slots,&arc,NULL,3962);
    return inner.emissive[0]>3.0f && inner.emissive[2]<0.1f &&
           dm1_creature_pose_material(&p,0,slots) && slots[0].baseColor[0]>0.8f;
}

/* G627 has blue eyes in the center of the face. The two blue
 * arcs with red streaks and the white eyes appear only on G630.
 * The smile stays grey below the nose in both views. */
static int vexirk_cast(const float *pixels, const uint16_t *ids, int strike)
{
    unsigned eyes[2]={0},arcs[2]={0},red=0;
    unsigned trails[2]={0},smile=0,fold=0;
    int mouthY = strike ? 119 : 106;
    for (int i=0;i<N;i++) {
        if (ids[i]!=6) continue;
        int x=i%W-W/2;
        const float *c=pixels+3*i;
        if (c[0]>0.04f && c[0]>c[1]*9 && c[0]>c[2]*9) red++;
        if ((x < -45 || x > 45) && i/W < 100 &&
            c[0]>0.7f && c[1]<0.2f && c[2]<0.2f) trails[x>0]++;
        /* G627 has a dark central fold. It turns ochre in G630. */
        if (x>=-6 && x<6 && i/W>=150 && i/W<208 &&
            (strike ? c[0]>1.3f*c[1] && c[0]<3*c[1] && c[1]>1.1f*c[2] :
                      c[0]<0.016f)) fold++;
        if (x>=-8 && x<8 && i/W>=mouthY && i/W<mouthY+5 &&
            c[2]>0.021f && c[0]>0.012f && c[0]<0.055f && c[2]>0.82f*c[0]) smile++;
        /* Resolve both irises separately. G627 is blue around a dark
         * pupil. G630 flashes white across the entire eye opening. */
        if (x>=-16 && x<16 && i/W>=mouthY-19 && i/W<mouthY-10 &&
            (strike ? c[0]>0.6f && c[2]>0.7f :
                      c[2]>0.10f && c[2]>1.5f*c[0] && c[2]>1.3f*c[1]))
            eyes[x>=0]++;
        if (i>=N/2 || c[2]<0.7f) continue;
        if ((x< -32 || x>32) && c[0]<0.2f) arcs[x>0]++;
    }
    int ok = strike ? arcs[0]>50 && arcs[1]>50 && red>1000 :
                      arcs[0]==0 && arcs[1]==0 && red<50;
    if (eyes[0]>=3 && eyes[1]>=3 && ok && smile>=12 && fold>=120 &&
        (strike ? trails[0]>35 && trails[1]>35 : !trails[0] && !trails[1])) return 1;
    fprintf(stderr, "Vexirk central fold %u\n",fold);
    fprintf(stderr, "Vexirk red trails %u/%u grey smile %u\n",trails[0],trails[1],smile);
    fprintf(stderr, "Vexirk strike=%d eyes=%u/%u arcs=%u,%u red=%u\n",
            strike, eyes[0], eyes[1], arcs[0], arcs[1], red);
    return 0;
}

/* G639 has a 45-column wingspan and 44 columns between the
 * outermost white toes. Check both sides in the frontal view. */
static int wasp_wings(const uint16_t *ids)
{
    int wings[2]={0}, legs[2]={0};
    for (int i=0; i<N; ++i) {
        if (ids[i]!=6) continue;
        int x=i%W-W/2, d=abs(x), side=x>=0;
        if (i/W<95 && d>wings[side]) wings[side]=d;
        if (i/W>=123 && d>legs[side]) legs[side]=d;
    }
    for (int side=0; side<2; ++side)
        if (!legs[side] || wings[side]<legs[side] || wings[side]>1.2f*legs[side]) {
            fprintf(stderr,"Wasp side=%d wing=%d leg=%d\n",side,wings[side],legs[side]);
            return 0;
        }
    return 1;
}

/* Sample outside the gold abdomen and face in G639 and G642. */
static int wasp_legs(const float *pixels, const uint16_t *ids)
{
    unsigned gold[2] = {0, 0};
    for (int i = 0; i < W*H; ++i) {
        const float *c = pixels + 3*i;
        int x = i%W;
        if (x >= W/2-29 && x < W/2+29) continue;
        if (ids[i] == 6 && c[0] > c[1] && c[1] > 0.69f*c[0] &&
            c[1] > 3*c[2] && c[1] > 0.012f) ++gold[x >= W/2];
    }
    if (gold[0] >= 80 && gold[1] >= 80) return 1;
    fprintf(stderr, "Wasp gold leg pixels left %u right %u\n", gold[0], gold[1]);
    return 0;
}

/* Blue at both hinges in G584, with more cyan exposed in G587. */
static int scorpion_claws(const float *pixels, const uint16_t *ids, int strike)
{
    unsigned blue[2] = {0, 0}, cyan[2] = {0, 0};
    for (int i = W*H/2; i < W*H; ++i) {
        const float *c = pixels + 3*i;
        int right = i%W >= W/2;
        if (ids[i] == 6 && c[2] > 0.02f && c[2] > 2*c[0] && c[2] > c[1]) {
            ++blue[right];
            if (c[1] > 0.028f && c[1] > 0.6f*c[2]) ++cyan[right];
        }
    }
    if (blue[0] >= 50 && blue[1] >= 50 &&
        (!strike || (cyan[0] >= 18 && cyan[1] >= 18))) return 1;
    fprintf(stderr, "Scorpion strike=%d blue %u/%u cyan %u/%u\n",
            strike, blue[0], blue[1], cyan[0], cyan[1]);
    return 0;
}

/* G635 and G638 carry green up both shins, above the toes. */
static int trolin_shins(const float *pixels, const uint16_t *ids)
{
    unsigned green[2] = {0, 0};
    for (int i = W*175; i < W*211; ++i) {
        const float *c = pixels + 3*i;
        if (ids[i] == 6 && c[1] > 0.014f && c[1] > 2*c[0] && c[1] > 2*c[2])
            ++green[i%W >= W/2];
    }
    if (green[0] >= 16 && green[1] >= 16) return 1;
    fprintf(stderr, "Trolin green shin pixels left %u right %u\n", green[0], green[1]);
    return 0;
}

/* The G636 wooden club projects in front of the forehead. */
static int trolin_club(const float *pixels, const uint16_t *ids, int right)
{
    unsigned side[2] = {0, 0};
    for (int i = 0; i < W * (H/2 - 35); ++i) {
        const float *c = pixels + 3*i;
        if (ids[i] == 6 && c[0] > 2.0f*c[1] && c[0] > 2.0f*c[2])
            ++side[i%W >= W/2];
    }
    if (side[right] > 50 && !side[!right]) return 1;
    fprintf(stderr, "G636 club pixels left %u right %u, expected right=%d\n",
            side[0], side[1], right);
    return 0;
}

/* G645 shows dark backing above both knees. The G643 front
 * is bright steel in the same part of the frame. */
static int armour_legs(const float *pixels, const uint16_t *ids, int rear)
{
    unsigned dark[2] = {0, 0};
    for (int y=144; y<169; ++y)
        for (int x=W/2-28; x<W/2+28; ++x) {
            unsigned i=y*W+x;
            const float *c=pixels+3*i;
            if (ids[i]==6 && c[0]+c[1]+c[2]<0.095f) ++dark[x>=W/2];
        }
    if (rear ? dark[0]>250 && dark[1]>250 : dark[0]+dark[1]<80) return 1;
    fprintf(stderr, "Armour rear=%d dark thigh pixels %u/%u\n",rear,dark[0],dark[1]);
    return 0;
}

/* The upper tail and the coil behind the lip both have warm
 * ridges in G631 and G634. Stay above the brown sickle jaws. */
static int worm_ridges(const float *pixels, const uint16_t *ids)
{
    unsigned tail=0, coil=0;
    for (int i=W*105; i<W*195; ++i) {
        const float *c=pixels+3*i;
        if (ids[i]!=6 || c[0]<0.045f || c[0]<1.8f*c[1] ||
            c[1]<0.21f*c[0] || c[1]<c[2]) continue;
        if (i<W*155) ++tail;
        else ++coil;
    }
    if (tail>=35 && coil>=150) return 1;
    fprintf(stderr, "Worm warm ridges tail %u coil %u\n",tail,coil);
    return 0;
}

/* G652 has white highlights at the tops of the jets and on the
 * isolated droplets to either side. G651 keeps them near the pool. */
static int water_spray(const float *pixels, const uint16_t *ids, int strike)
{
    unsigned crest=0, drops[2]={0};
    for (int i=0; i<W*130; ++i) {
        const float *c=pixels+3*i;
        const int x=i%W;
        if (ids[i]!=6 || c[0]<0.045f || c[1]<0.045f || c[2]<0.045f ||
            c[0]<0.5f*c[2] || c[1]<0.5f*c[2]) continue;
        if (x<140 || x>=303) ++drops[x>=303];
        else if (i<W*100) ++crest;
    }
    if (strike ? crest>=300 && drops[0]>=20 && drops[1]>=10 :
                 !crest && !drops[0] && !drops[1]) return 1;
    fprintf(stderr, "Water strike=%d crest %u drops %u/%u\n",
            strike,crest,drops[0],drops[1]);
    return 0;
}

/* G656 adds yellow points high above the dark claws, and a
 * grey needle below them. The pale claw tips persist from G653. */
static int oitu_points(const float *pixels, const uint16_t *ids, int strike)
{
    unsigned claws[2]={0},barbs[2]={0},needle=0;
    for (int i=0; i<N; ++i) {
        if (ids[i]!=6) continue;
        const float *c=pixels+3*i;
        int x=i%W-W/2, y=i/W;
        if (y<110 && c[1]>0.6f*c[0] && c[1]>3*c[2] && c[1]>0.012f)
            ++barbs[x>=0];
        if (c[0]>0.042f && c[1]>0.045f && c[2]>0.045f &&
            c[0]<1.6f*c[2] && c[2]<2*c[0]) {
            if (y>=130 && y<200 && (x<-20 || x>20)) ++claws[x>=0];
            if (y>=193 && y<236 && x>=-5 && x<=5) ++needle;
        }
    }
    if (claws[0]>=12 && claws[1]>=12 &&
        (strike ? barbs[0]>=5 && barbs[1]>=5 && needle>=8 :
                  !barbs[0] && !barbs[1] && !needle)) return 1;
    fprintf(stderr, "Oitu strike=%d claws %u/%u barbs %u/%u needle %u\n",
            strike,claws[0],claws[1],barbs[0],barbs[1],needle);
    return 0;
}

/* G657 and G660 show pale claw tips on both feet. Only G660
 * has a pair of white fangs against the dark mouth. */
static int demon_ivory(const float *pixels, const uint16_t *ids, int strike)
{
    unsigned toes[2] = {0, 0}, fangs[2] = {0, 0};
    for (int i = 0; i < N; ++i) {
        const float *c = pixels + 3*i;
        int x = i%W-W/2, y = i/W;
        if (ids[i]!=6 || c[0]<0.042f || c[1]<0.045f || c[2]<0.045f ||
            c[0]>1.6f*c[2] || c[2]>2*c[0]) continue;
        if (y>=210) ++toes[x>=0];
        if (x>=-14 && x<14 && y>=(strike ? 20 : 40) && y<(strike ? 37 : 58)) ++fangs[x>=0];
    }
    if (toes[0]>=100 && toes[1]>=100 &&
        (strike ? fangs[0]>=12 && fangs[1]>=12 : fangs[0]+fangs[1]<8)) return 1;
    fprintf(stderr, "Demon strike=%d toes %u/%u fangs %u/%u\n",
            strike,toes[0],toes[1],fangs[0],fangs[1]);
    return 0;
}

/* G659 shows a narrow red line down the spine between brown shoulders. */
static int demon_spine(const float *pixels, const uint16_t *ids)
{
    unsigned lines=0, sides=0;
    for (int y=45; y<105; ++y) {
        int crest=0;
        for (int dx=-18; dx<=18; ++dx) {
            unsigned i=y*W+W/2+dx;
            const float *c=pixels+3*i;
            if (ids[i]!=6 || c[0]<0.025f || c[0]<4*c[1] || c[0]<4*c[2]) continue;
            if (abs(dx)<=5) crest=1;
            if (abs(dx)>=11) ++sides;
        }
        lines+=crest;
    }
    if (lines>=42 && sides<=15) return 1;
    fprintf(stderr,"Demon spine rows=%u lateral red pixels=%u\n",lines,sides);
    return 0;
}

/* Only the Demon eyes emit gold light above the shoulders. */
static unsigned demon_eyes(const float *pixels, const uint16_t *ids, int right)
{
    unsigned count = 0;
    for (int i = 0; i < N/2; ++i) {
        const float *c = pixels + 3*i;
        if ((i%W >= W/2) == right && ids[i] == 6 &&
            c[0] > 0.45f && c[1] > 0.27f && c[2] < 0.12f) ++count;
    }
    return count;
}

static int dragon_tail_band(void)
{
    Dm1ModernPrimitive p={0};
    DM1ModernCreatureMaterial slots[4];
    p.kind=DM1_MODERN_CREATURE;
    p.sourceCreatureType=24;
    p.sourceCreatureMesh=1;
    for (int strike=0;strike<2;strike++) {
        p.creatureAttack=(float)strike;
        const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(24,0,p.creatureAttack);
        if (!m || m->vertexCount!=4038) return 0;
        for (int i=0;i<4;i++) if (!dm1_creature_pose_material(&p,i,slots+i)) return 0;
        for (unsigned ring=10;ring<=20;ring++) {
            unsigned base=3762+12*ring;
            const DM1ModernCreatureVertex *v=m->vertices+base;
            DM1ModernCreatureMaterial front=dm1_creature_vertex_material(&p,slots,v,NULL,base);
            DM1ModernCreatureMaterial back=dm1_creature_vertex_material(&p,slots,v+6,NULL,base+6);
            if (v[6].material || v[0].material || v[6].z>=v[0].z ||
                back.baseColor[0]<front.baseColor[0]+0.3f ||
                back.baseColor[1]>=front.baseColor[1] || back.roughness>=front.roughness ||
                back.emissive[0]!=0.0f) return 0;
        }
    }
    return 1;
}

/* Compare the G668 tongue ridges to the groove between them.
 * Stay inside the lower fangs and below the dark throat. */
static int dragon_tongue(const float *pixels, const uint16_t *ids)
{
    float light[3] = {0};
    for (int y=172; y<181; ++y)
        for (int x=W/2; x<W/2+4; ++x)
            for (int k=0; k<3; ++k) {
                int i=y*W+x+12*(k-1);
                if (ids[i]!=6) return 0;
                light[k] += pixels[3*i]+pixels[3*i+1]+pixels[3*i+2];
            }
    if (light[1]>0 && light[0]>1.15f*light[1] && light[2]>1.15f*light[1]) return 1;
    fprintf(stderr,"G668 tongue bands %g %g %g\n",light[0],light[1],light[2]);
    return 0;
}

/* The small yellow cores in G607 and G608 stay visible in the dark. */
static int ghost_glints(const float *pixels, const uint16_t *ids)
{
    unsigned eyes[2] = {0, 0};
    for (int y = 0; y < H/4; ++y)
        for (int x = W/2-32; x < W/2+32; ++x) {
            unsigned i = (unsigned)(y*W+x);
            if (ids[i] == 6 && pixels[3*i] > 0.8f &&
                pixels[3*i+1] > 0.7f && pixels[3*i+2] < 0.1f)
                ++eyes[x >= W/2];
        }
    return eyes[0] >= 10 && eyes[1] >= 10;
}

/* G608 opens a bright green mouth between the strands below its red eyes. */
static unsigned ghost_mouth(const float *pixels, const uint16_t *ids)
{
    unsigned count = 0;
    for (int y = H/4; y < H/2; ++y)
        for (int x = W/2-24; x < W/2+24; ++x) {
            unsigned i = (unsigned)(y*W+x);
            if (ids[i] == 6 && pixels[3*i+1] > 0.45f && pixels[3*i] < 0.10f)
                ++count;
        }
    return count;
}

/* The grey streaks of G617 recede between the red forks in G618.
 * Sample the unlit scene so only the material's own light remains. */
static int flame_ash(const float *pixels, const uint16_t *ids, int strike)
{
    unsigned grey = 0, bright = 0;
    for (int i = 0; i < N; ++i) {
        const float *c = pixels + 3*i;
        if (ids[i] != 6 || c[1] < 0.02f ||
            fabsf(c[0]-c[1]) > 0.002f || fabsf(c[2]-c[1]) > 0.002f) continue;
        ++grey;
        if (c[1] > 0.04f) ++bright;
    }
    if (grey > 70 && (strike ? !bright : bright > 100)) return 1;
    fprintf(stderr,"Black Flame ash strike=%d grey=%u bright=%u\n",strike,grey,bright);
    return 0;
}

/* Count only the bright red forks above the coals. The faint amber
 * streaks in G617 stay well below the G618 emission level. */
static unsigned flame_forks(const float *pixels, const uint16_t *ids)
{
    unsigned count = 0;
    for (int i = 0; i < N/2; ++i)
        if (ids[i] == 6 && pixels[3*i] > 0.4f && pixels[3*i] > pixels[3*i+1]*5)
            ++count;
    return count;
}

/* G603 curves left of centre. G604 reaches across the former gap. */
static int screamer_root(const uint16_t *ids, int strike)
{
    unsigned hook=0,sweep=0;
    for (int y=227; y<240; ++y) {
        for (int x=212; x<218; ++x) hook+=ids[y*W+x]==6;
        for (int x=221; x<234; ++x) sweep+=ids[y*W+x]==6;
    }
    if (strike ? sweep>=85 : hook>=20 && sweep<8) return 1;
    fprintf(stderr,"Screamer strike=%d hook=%u sweep=%u\n",strike,hook,sweep);
    return 0;
}

/* G603 and G604 both have short grey streaks in the brown bark.
 * Sample below the yellow collar and above the thin root tips. */
static int screamer_bark(const float *pixels, const uint16_t *ids)
{
    unsigned grey=0;
    for (int y=138; y<212; ++y)
        for (int x=W/2-43; x<W/2+43; ++x) {
            unsigned i=y*W+x;
            const float *c=pixels+3*i;
            if (ids[i]==6 && c[0]>0.018f && c[1]>0.013f && c[2]>0.012f &&
                c[0]<1.6f*c[2] && c[0]<2*c[1]) ++grey;
        }
    if (grey>=12) return 1;
    fprintf(stderr, "Screamer grey bark pixels %u\n",grey);
    return 0;
}

/* The upper 24 rows in G603/G604 contain 22 and 83 black pixels.
 * Compare only the crown above the yellow stalks in the D1 fixture. */
static unsigned screamer_spots(const float *pixels, const uint16_t *ids)
{
    unsigned count=0;
    for (int i=0; i<W*113; ++i)
        if (ids[i]==6 && pixels[3*i+1]<0.012f) ++count;
    return count;
}

/* Sample each orbit separately. The G622 strike lowers the skull
 * and tips the right socket down relative to the left one. */
static int skeleton_bones(const float *pixels, const uint16_t *ids, int strike)
{
    static const int centers[2][2][2] = {
        {{231,46},{246,46}}, {{229,47},{244,51}}
    };
    for (int eye=0; eye<2; ++eye) {
        const int *center=centers[strike][eye];
        unsigned dark=0;
        for (int y=center[1]-4; y<=center[1]+4; ++y)
            for (int x=center[0]-5; x<=center[0]+5; ++x) {
                unsigned i=y*W+x;
                const float *c=pixels+3*i;
                if (ids[i]==6 && c[0]+c[1]+c[2]<0.022f) ++dark;
            }
        if (dark<15) {
            fprintf(stderr,"Skeleton strike=%d socket=%d dark=%u\n",strike,eye,dark);
            return 0;
        }
    }
    /* The seam moves with each knee. Its white cap remains visible. */
    static const int knees[2][2][2] = {
        {{220,182},{258,178}}, {{202,179},{243,177}}
    };
    for (int leg=0; leg<2; ++leg) {
        const int *center=knees[strike][leg];
        unsigned seam=0, cap=0;
        for (int y=center[1]-5; y<=center[1]+5; ++y)
            for (int x=center[0]-5; x<=center[0]+5; ++x) {
                unsigned i=y*W+x;
                const float *c=pixels+3*i;
                if (ids[i]!=6) continue;
                float light=c[0]+c[1]+c[2];
                if (light<0.10f) ++seam;
                if (light>0.65f) ++cap;
            }
        if (seam<10 || cap<3) {
            fprintf(stderr,"Skeleton strike=%d leg=%d seam=%u cap=%u\n",
                    strike,leg,seam,cap);
            return 0;
        }
    }
    return 1;
}

/* Both wings sweep down in cyan in G626. The blue edges
 * remain visible above the tail fin. */
static int couatl_strike(const float *pixels, const uint16_t *ids)
{
    unsigned cyan[2] = {0, 0}, blue[2] = {0, 0}, palate = 0;
    /* The recessed palate lies behind the fangs, below the green
     * upper lip. Exclude both the dark throat and red tongue. */
    for (int y=34; y<54; ++y)
        for (int x=W/2-14; x<W/2+14; ++x) {
            unsigned i=y*W+x;
            const float *c=pixels+3*i;
            if (ids[i]==6 && c[0]>0.012f && c[0]>1.3f*c[1] && c[0]>1.1f*c[2])
                ++palate;
        }
    if (palate<200) {
        fprintf(stderr,"G626 palate=%u\n",palate);
        return 0;
    }
    for (int i=0; i<W*160; ++i) {
        const float *c = pixels+3*i;
        if (ids[i]!=6 || c[2]<0.02f || c[2]<1.5f*c[0]) continue;
        int wing = i%W >= W/2;
        if (c[1]>0.02f && c[1]>1.5f*c[0] && c[1]>0.55f*c[2]) ++cyan[wing];
        if (c[2]>2.0f*c[1]) ++blue[wing];
    }
    for (int k=0; k<2; ++k)
        if (cyan[k]<400 || blue[k]<15 || cyan[k]<3*blue[k]) {
            fprintf(stderr,"G626 wing=%d cyan=%u blue=%u\n",k,cyan[k],blue[k]);
            return 0;
        }
    return 1;
}

/* Compare the G613/G616 mouth to the wraps on either side.
 * The lunge moves the same band eight pixels up in this camera. */
static int mummy_mouth(const float *pixels, const uint16_t *ids, int strike)
{
    int row = strike ? 14 : 22;
    float light[3] = {0};
    for (int y=row-5; y<row+5; ++y)
        for (int x=W/2+1; x<W/2+8; ++x)
            for (int k=0; k<3; ++k) {
                int i=y*W+x+7*(k-1);
                if (ids[i]!=6) return 0;
                light[k] += pixels[3*i]+pixels[3*i+1]+pixels[3*i+2];
            }
    if (2*light[1] < (strike ? 0.60f : 0.69f)*(light[0]+light[2])) return 1;
    fprintf(stderr,"Mummy mouth strike=%d bands=%g,%g,%g\n",strike,light[0],light[1],light[2]);
    return 0;
}

/* G669 has gold stripes over blue shoulders and a dark red lining
 * in the shadow of the cuffs. G670 has blue eyes above
 * a gold border on each sleeve and along the hem. */
static int lord_colors(const float *pixels, const uint16_t *ids, int type)
{
    unsigned stripes[2] = {0}, lining = 0;
    unsigned blue = 0, face = 0, cuffs[2] = {0, 0}, hem = 0;
    for (int i=0; i<N; ++i) {
        if (ids[i]!=6) continue;
        const float *c = pixels+3*i;
        int y=i/W;
        if (c[2]>0.025f && c[2]>1.8f*c[0] && c[2]>1.8f*c[1] &&
            (type==25 ? y>=85 && y<115 : y<80)) ++blue;
        if (type==25 && y>153 && y<193 && abs(i%W-W/2)<6 &&
            c[0]>0.008f && c[0]>1.6f*c[1] && c[0]>1.2f*c[2]) ++lining;
        if (y<85 && c[0]>0.019f && c[0]>1.6f*c[1] && c[1]>1.25f*c[2]) ++face;
        if (c[1]>0.025f && c[1]>2*c[2] && c[0]>2*c[2] && c[0]<1.6f*c[1]) {
            if (type==25 && y>=85 && y<115) ++stripes[i%W>=W/2];
            if (y>=200) ++hem;
            else if (y>=110) ++cuffs[i%W>=W/2];
        }
    }
    if (face>40 && blue>(type==25 ? 60u : 8u) &&
        (type==25 ? (stripes[0]>25 && stripes[1]>25 && lining>65) :
                    (cuffs[0]>10 && cuffs[1]>10 && hem>10))) return 1;
    fprintf(stderr,"Lord %d face=%u blue=%u cuffs=%u,%u hem=%u stripes=%u,%u red=%u\n",
            type,face,blue,cuffs[0],cuffs[1],hem,stripes[0],stripes[1],lining);
    return 0;
}

static unsigned creature_span(const uint16_t *ids)
{
    int left = W, right = -1;
    for (int i = 0; i < N; ++i) {
        if (ids[i] != 6) continue;
        if (i%W < left) left = i%W;
        if (i%W > right) right = i%W;
    }
    return right < left ? 0u : (unsigned)(right-left+1);
}

int main(void)
{
#ifdef DM1_CREATURE_RENDER_GL
    SDL_Window *window;
    SDL_GLContext context;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Quit();
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    }
    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE)) return 77;
    window = SDL_CreateWindow("Creature volume test", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, W, H)) return 77;
#endif
    /* Signed zero must not shift a vertical normal to the panorama seam.
     * Keep the two nonvertical Z directions distinct. */
    if (dm1_modern_longitude(-0.0f, 0.0f) != 0.5f ||
        dm1_modern_longitude(-0.0f, -0.0f) != 0.5f ||
        fabsf(dm1_modern_longitude(0, 1) - 0.75f) > 1e-6f ||
        fabsf(dm1_modern_longitude(0, -1) - 0.25f) > 1e-6f) return 1;
    if (!dragon_tail_band()) return 1;
    if (!vexirk_projected_palette()) return 1;
    if (!vexirk_eye_materials()) {
        fprintf(stderr,"Vexirk eye materials failed\n");
        return 1;
    }
    if (!vexirk_hand_materials()) {
        fprintf(stderr,"Vexirk hand material landmarks failed\n");
        return 1;
    }
    memset(mask, 255, sizeof(mask));
    dm1_modern_scene_init(&scene);
    /* Isolate authored material colors from the scene's blue atmospheric haze. */
    scene.atmosphere.density = 0.0f;
    for (int type = 0; type < DM1_MODERN_CREATURE_TYPES; ++type) {
        unsigned count = render(type, (unsigned)type & 3u, 0);
        if (count < 20) {
            fprintf(stderr, "Creature %d has invalid volume coverage (%u)\n",
                    type, count);
            return 1;
        }
    }
    /* G600 and G602 show the full width of the leg pairs. G601
     * admits the Ruster's longer body without stretching its depth. */
    if (!render(5, 3, 0)) return 1;
    unsigned frontSpan = creature_span(material);
    if (frontSpan < 120 || !render(5, 1, 0) || creature_span(material) < 120 ||
        !render(5, 2, 0) || creature_span(material) < frontSpan+40 ||
        !render(5, 0, 0) || !render(5, 3, 1)) return 1;
    /* G618 spreads past the G617 coal bed in every cached phase. */
    for (int phase = 0; phase < 16; ++phase) {
        flamePhase = (phase + 0.5f) * (6.28318530718f / 16);
        if (!render(11, 3, 0)) return 1;
        unsigned rest = creature_span(material);
#ifdef DM1_CREATURE_RENDER_GL
        unsigned gpuRest = creature_span(gpuMaterial);
#endif
        if (!render(11, 3, 1) || creature_span(material) <= rest) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (creature_span(gpuMaterial) <= gpuRest) return 1;
#endif
    }
    flamePhase = 0.7f;
    /* The Golem's grip moves forward in G612. The shoulders should
     * retain their span instead of shrinking to fit the club's reach. */
    if (!golem_clasp() || !render(9, 3, 0)) return 1;
    unsigned shoulders = creature_span(material);
    if (shoulders < 110 || !render(9, 3, 1) || creature_span(material) < shoulders*9/10 ||
        !render(9, 2, 0) || !render(9, 1, 0)) return 1;
    /* The coverage checks above use the default atmosphere. Measure
     * material colours and emission in clear air. Blue in-scattering
     * masks the G669 red lining and the Wizard Eye's dark pupil. */
    scene.atmosphere.density = 0.0f;
    /* Compare G584-G587 pincers, G588-G599 atlas channels, G600-G602 shell, G603-G604 foliage,
     * G605-G612 rubble, shroud and stone, G619-G622 bone and oak, G623-G626 wings, G627-G630 robes, G631-G634 hide, G635-G638 club,
     * G639-G642 wing veins, G643-G646 steel, G651-G652 spray, G653-G656 claws, G657-G660 coils and G665-G668 scales at front,
     * profile, back and attack. */
    motionMode = 1;
    for (int type=25; type<=26; ++type) {
        if (!render(type,3,0) || !lord_colors(hdr,material,type)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (!lord_colors(gpuHdr,gpuMaterial,type)) return 1;
#endif
    }
    Dm1ModernSpecularEnvironment specular = {0};
    unsigned idleSpots=0;
#ifdef DM1_CREATURE_RENDER_GL
    unsigned idleGpuSpots=0;
#endif
    const int detailed[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24};
    for (unsigned model = 0; model < sizeof(detailed)/sizeof(*detailed); ++model)
    for (unsigned view = 0; view < 4; ++view) {
        int type = detailed[model];
        /* GL always integrates the split-sum BRDF. Exercise the Ruster,
         * steel and Water Elemental with the same CPU cache used by
         * the game. Keep the uniform environment in this fixture. */
        if ((type == 5 || type == 18 || type == 20) && view == 0) {
            scene.environment = (Dm1ModernEnvironment){scene.environmentColor, 1, 1, 3};
            if (!dm1_modern_specular_environment_build(&specular, &scene.environment,
                                                         scene.environmentColor)) return 1;
            scene.specularEnvironment = &specular;
        }
        scene.creatureMeshDetailStrength =
            (checks_surface_normals(type) || type == 7 || type == 9 || type == 24) ? 0.8f : 0.0f;
        const unsigned facing[4] = {3, 2, 1, 3};
        if (type == 12 && view == 1) {
            /* The smooth G620 skull no longer presents a horizontal
             * facet. Test the exact pole in each transform, then check
             * the nearly vertical surface in both renderers. */
            for (int dir=0; dir<4; ++dir) {
                Dm1ModernPrimitive pose = {0};
                pose.sourceCreatureMesh = 1;
                pose.sourceCreatureType = 12;
                pose.sourceCreatureFacing = dir;
                pose.sourceOituProfileMirror = dir==0;
                pose.height = 0.825f;
                DM1ModernCreatureVertex top = {.ny=1.0f};
                float point[3], n[3];
                dm1_creature_transform(&pose,&top,0.46f,point,n);
                if (n[1]<=0 || n[0]!=0 || n[2]!=0 ||
                    dm1_modern_longitude(n[0],n[2])!=0.5f) return 1;
            }
            scene.creatureMeshDetailStrength = 0.0f;
            if (!render(type, facing[view], 0)) return 1;
            unsigned poles = 0;
            for (int i = 0; i < N; ++i) {
                if (material[i] != 6 || normal[i*3+1] < 0.995f) continue;
#ifdef DM1_CREATURE_RENDER_GL
                if (gpuMaterial[i] != 6 || gpuNormals[i*3+1] < 0.995f) continue;
#endif
                ++poles;
            }
            if (!poles) {
                fprintf(stderr, "Skeleton profile missed the vertical normal probe\n");
                return 1;
            }
            scene.creatureMeshDetailStrength = 0.8f;
        }
        if (!render(type, facing[view], view == 3)) return 1;
        if (type == 2) {
            if (!giggler_arms(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!giggler_arms(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 1 && (view == 0 || view == 3)) {
            if (!slime_folds(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!slime_folds(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 3 && (view == 0 || view == 3)) {
            if (!wizard_gold(hdr,material)) return 1;
            if (view == 3 && !wizard_iris(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!wizard_gold(gpuHdr,gpuMaterial)) return 1;
            if (view == 3 && !wizard_iris(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 4 && view == 2) {
            if (!rat_tail_rings(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!rat_tail_rings(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 7 && view == 0) {
            if (!rockpile_planes(normal,depth,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!rockpile_planes(gpuNormals,gpuDepth,gpuMaterial)) return 1;
#endif
        }
        if (type == 5 && view == 1) {
            if (!ruster_legs(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!ruster_legs(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 22 && view == 2) {
            if (!demon_spine(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!demon_spine(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 22 && (view == 0 || view == 3)) {
            if (!demon_ivory(hdr,material,view == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!demon_ivory(gpuHdr,gpuMaterial,view == 3)) return 1;
#endif
        }
        if (type == 24 && view == 3) {
            if (!dragon_tongue(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!dragon_tongue(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 18 && (view == 0 || view == 2)) {
            if (!armour_legs(hdr,material,view == 2)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!armour_legs(gpuHdr,gpuMaterial,view == 2)) return 1;
#endif
        }
        if ((type == 5 || type == 18 || type == 20) && view == 3) {
            scene.specularEnvironment = NULL;
            scene.environment = (Dm1ModernEnvironment){0};
            dm1_modern_specular_environment_destroy(&specular);
        }
        if (type == 0 && (view == 0 || view == 3)) {
            if (!scorpion_claws(hdr,material,view == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!scorpion_claws(gpuHdr,gpuMaterial,view == 3)) return 1;
#endif
            unsigned span = creature_span(material);
            if (span < 230 || span > 340) return 1;
        }
        if (type == 6 && (view == 0 || view == 3)) {
            if (!screamer_root(material,view == 3) || !screamer_bark(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!screamer_root(gpuMaterial,view == 3) || !screamer_bark(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 6 && view == 0) {
            idleSpots=screamer_spots(hdr,material);
#ifdef DM1_CREATURE_RENDER_GL
            idleGpuSpots=screamer_spots(gpuHdr,gpuMaterial);
#endif
        }
        if (type == 6 && view == 3) {
            if (!idleSpots || screamer_spots(hdr,material)<2*idleSpots) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!idleGpuSpots || screamer_spots(gpuHdr,gpuMaterial)<2*idleGpuSpots) return 1;
#endif
        }
        if (type == 16 && (view == 0 || view == 3)) {
            if (!trolin_shins(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!trolin_shins(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 12 && (view == 0 || view == 3)) {
            if (!skeleton_bones(hdr,material,view == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!skeleton_bones(gpuHdr,gpuMaterial,view == 3)) return 1;
#endif
        }
        /* G626 opens the jaw and exposes the broad red tongue. */
        if (type == 13 && (view == 0 || view == 3)) {
            unsigned red = red_pixels(hdr, material);
            if (view == 3 && !couatl_strike(hdr, material)) return 1;
            if (view == 0 ? red > 140 : red < 180) {
                fprintf(stderr, "Couatl view %u red pixels %u\n", view, red);
                return 1;
            }
#ifdef DM1_CREATURE_RENDER_GL
            red = red_pixels(gpuHdr, gpuMaterial);
            if (view == 3 && !couatl_strike(gpuHdr, gpuMaterial)) return 1;
            if (view == 0 ? red > 140 : red < 180) return 1;
#endif
        }
        if (type == 15 && (view == 0 || view == 3)) {
            if (!worm_ridges(hdr,material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!worm_ridges(gpuHdr,gpuMaterial)) return 1;
#endif
        }
        if (type == 20 && (view == 0 || view == 3)) {
            if (!water_spray(hdr,material,view == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!water_spray(gpuHdr,gpuMaterial,view == 3)) return 1;
#endif
        }
        if (type == 21 && (view == 0 || view == 3)) {
            if (!oitu_points(hdr,material,view == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!oitu_points(gpuHdr,gpuMaterial,view == 3)) return 1;
#endif
            /* The extended needle is the only low central silhouette.
             * The claws and all six legs stay outside this strip. */
            unsigned needle = 0;
            for (int y = H/2+57; y < H/2+100; ++y)
            for (int x = W/2-5; x <= W/2+5; ++x) {
                int i = y*W+x;
                if (material[i] != 6) continue;
#ifdef DM1_CREATURE_RENDER_GL
                if (gpuMaterial[i] != 6) continue;
#endif
                needle++;
            }
            if (view == 0 ? needle != 0 : needle < 20) {
                fprintf(stderr, "Oitu view %u needle pixels %u\n", view, needle);
                return 1;
            }
        }
        if (type == 14 && (view == 0 || view == 3)) {
            if (!vexirk_cast(hdr, material, view == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!vexirk_cast(gpuHdr, gpuMaterial, view == 3)) return 1;
#endif
        }
        if (type == 17) {
            if (view == 0 || view == 3) {
                if (!wasp_legs(hdr,material)) return 1;
                if (!view && !wasp_wings(material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
                if (!wasp_legs(gpuHdr,gpuMaterial)) return 1;
                if (!view && !wasp_wings(gpuMaterial)) return 1;
#endif
            }
            /* The red sting is visible from behind. Facing the player,
             * the two mandibles add a larger red patch below the eyes. */
            unsigned minimum = view == 0 || view == 3 ? 45 : 6;
            if (red_pixels(hdr, material) < minimum || creature_span(material) < 100) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (red_pixels(gpuHdr, gpuMaterial) < minimum ||
                creature_span(gpuMaterial) < 100) return 1;
#endif
        }
        if (type == 4 && view == 1) {
            unsigned span = creature_span(material);
            if (span < 230 || span > 330) return 1;
        }
#ifdef DM1_CREATURE_RENDER_GL
        float error = 0.0f, light = 0.0f;
        for (int i = 0; i < N; ++i) {
            if (material[i] != 6 || gpuMaterial[i] != 6) continue;
            for (int c = 0; c < 3; ++c) {
                error += fabsf(hdr[i*3+c] - gpuHdr[i*3+c]);
                light += hdr[i*3+c];
            }
        }
        if (!(light > 0) || !(error < light * 0.12f)) {
            fprintf(stderr, "Creature %d CPU/GL contrast error %g/%g, view %u\n",
                    type, error, light, view);
            return 1;
        }
#endif
    }
    /* G603 has a dense green cap over an ochre trunk. Both surfaces
     * gain detail at close range. Test the actual color readbacks. */
    scene.creatureMeshDetailStrength = 0.0f;
    if (!render(6, 3, 0)) return 1;
    memcpy(scaleNormals, normal, sizeof(normal));
    static float screamerDepth[N];
    memcpy(screamerDepth, depth, sizeof(depth));
    for (int i = 0; i < N; ++i) {
        int c = 3*i + (i < N/2);
        referenceSamples[i] = hdr[c];
#ifdef DM1_CREATURE_RENDER_GL
        referenceSamples[N+i] = gpuHdr[c];
#endif
    }
    scene.creatureMeshDetailStrength = 0.8f;
    if (!render(6, 3, 0)) return 1;
    unsigned leaves = 0, bark = 0, flecks = 0, relief[2] = {0};
    if (memcmp(screamerDepth, depth, sizeof(depth))) return 1;
    for (int i = 0; i < N; ++i) {
        if (material[i] != 6) continue;
        float slope = 0;
        for (int j = 0; j < 3; j++)
            slope += fabsf(normal[3*i+j] - scaleNormals[3*i+j]);
#ifdef DM1_CREATURE_RENDER_GL
        if (gpuMaterial[i] != 6) continue;
        float error = 0;
        for (int j = 0; j < 3; j++)
            error += fabsf(gpuNormals[3*i+j] - normal[3*i+j]);
        if (!(error < 0.06f)) continue;
#endif
        if (slope > 0.10f) relief[i >= N/2]++;
        if (i < N/2 && hdr[3*i+2] > 0.60f*hdr[3*i+1] &&
            hdr[3*i+1] > 3.0f*hdr[3*i]) flecks++;
        int c = 3*i + (i < N/2);
        if (fabsf(hdr[c]-referenceSamples[i]) <= 0.07f*hdr[c]) continue;
#ifdef DM1_CREATURE_RENDER_GL
        if (gpuMaterial[i] != 6 || fabsf(gpuHdr[c]-referenceSamples[N+i]) <= 0.07f*gpuHdr[c]) continue;
#endif
        if (i < N/2 && hdr[3*i+1] > 2.0f*hdr[3*i]) leaves++;
        if (i > N/2 && hdr[3*i] > 2.0f*hdr[3*i+1]) bark++;
    }
    if (leaves < 1200 || bark < 1000) {
        fprintf(stderr, "Screamer detail affected only %u leaf and %u bark samples\n", leaves, bark);
        return 1;
    }
    if (relief[0] < 900 || relief[1] < 800 || flecks < 50) {
        fprintf(stderr, "Screamer relief leaves=%u bark=%u cyan=%u\n",
                relief[0], relief[1], flecks);
        return 1;
    }
    /* Surface details follow the rest and attack poses while
     * the detail setting leaves silhouette and depth intact. */
    for (unsigned model = 0; model < sizeof(surfaces)/sizeof(*surfaces); ++model)
    for (int strike = 0; strike < 2; strike++) {
        int type = surfaces[model];
        unsigned relief = 0, hem = 0, strong = 0, lighter = 0, darker = 0;
        scene.creatureMeshDetailStrength = 0.0f;
        if (!render(type, 3, strike)) return 1;
        memcpy(scaleNormals, normal, sizeof(normal));
        memcpy(referenceSamples, depth, sizeof(depth));
        if (type==14) for (int i=0; i<N; i++) {
            referenceSamples[N+i] = hdr[3*i];
#ifdef DM1_CREATURE_RENDER_GL
            referenceSamples[2*N+i] = gpuHdr[3*i];
#endif
        }
        scene.creatureMeshDetailStrength = 0.8f;
        if (!render(type, 3, strike) || memcmp(referenceSamples, depth, sizeof(depth))) return 1;
        for (int i = 0; i < N; i++) {
            if (material[i] != 6) continue;
            /* The forehead and cheeks straddle the blue or white eyes.
             * Require matching light and dark skin variation in both paths.
             * Pore slopes alone affect only about ten pixels per sign. */
            int dy = i/W - (strike ? 105 : 92);
            if (type==14 && abs(i%W-W/2)<12 && dy>=-9 && dy<=11 && abs(dy)>=2) {
                float before = referenceSamples[N+i];
                int light = hdr[3*i] > 1.09f*before;
                int dark = hdr[3*i] < 0.91f*before;
#ifdef DM1_CREATURE_RENDER_GL
                float gpuBefore = referenceSamples[2*N+i];
                light &= gpuMaterial[i]==6 && gpuHdr[3*i] > 1.09f*gpuBefore;
                dark &= gpuMaterial[i]==6 && gpuHdr[3*i] < 0.91f*gpuBefore;
#endif
                lighter += light;
                darker += dark;
            }
            float change = 0;
            for (int j = 0; j < 3; j++)
                change += fabsf(normal[3*i+j] - scaleNormals[3*i+j]);
            /* The wool on the Vexirk and both Lords has a shallower slope than the old
             * repeating weave. Check both weak and strong relief, including
             * the lower robe where facial pores cannot satisfy the test. */
            if (change < (type==14 || type==25 || type==26 ? 0.04f : 0.07f)) continue;
#ifdef DM1_CREATURE_RENDER_GL
            if (gpuMaterial[i] != 6) continue;
            float error = 0;
            for (int j = 0; j < 3; j++)
                error += fabsf(normal[3*i+j] - gpuNormals[3*i+j]);
            if (!(error < 0.06f)) continue;
#endif
            const float *c = hdr + 3*i;
            if (type == 20 ? (c[2] > 2*c[1] && c[2] > c[0]) :
                (type == 12 || type == 18 || type == 25 || type == 26) ? (c[0] > 0.05f && c[2] > 0.5f*c[0]) :
                type == 17 ? (c[0] < 0.08f && c[1] < 0.08f && c[2] < 0.08f) :
                type == 15 ? (c[0] > 2*c[1] && c[2] > 2*c[1]) :
                type == 16 ? (c[2] > 2*c[1] && c[2] > c[0]) :
                             (c[0] > c[1] && c[1] >= c[2])) {
                relief++;
                if (i/W>170) hem++;
                if (i/W>170 && change>=0.07f) strong++;
            }
        }
        if (type==14 && (lighter<70 || darker<50)) {
            fprintf(stderr, "Vexirk skin strike=%d light=%u dark=%u\n",strike,lighter,darker);
            return 1;
        }
        /* Only the upper plates carry flutes, and only the Wasp eyes have lenses. */
        unsigned minimum = type == 17 ? 250u : 1000u;
        if (type == 18) minimum = strike ? 250u : 500u;
        /* G669–670 have smaller projected robes with smooth cuffs
         * and separate trims. Require both strengths on the wool. */
        if (type == 25) minimum = 750u;
        if (type == 26) minimum = 350u;
        if (relief < minimum || (type==14 && (hem<400 || strong<80)) ||
            (type==25 && (hem<255 || strong<45)) ||
            (type==26 && (hem<140 || strong<28))) {
            fprintf(stderr, "Creature %d strike=%d relief=%u hem=%u strong=%u\n",
                    type, strike, relief, hem, strong);
            return 1;
        }
    }
    /* Couatl scales follow continuous skin UVs and leave other materials alone. */
    scene.creatureMeshDetailStrength = 0.0f;
    if (!render(13, 3, 0)) return 1;
    memcpy(scaleNormals, normal, sizeof(normal));
    for (int i = 0; i < N; ++i) {
        referenceSamples[i] = hdr[3*i+1];
#ifdef DM1_CREATURE_RENDER_GL
        referenceSamples[N+i] = gpuHdr[3*i+1];
#endif
    }
    scene.creatureMeshDetailStrength = 0.8f;
    if (!render(13, 3, 0)) return 1;
    {
        unsigned changed = 0, tilted = 0;
        for (int i = 0; i < N; ++i) {
            if (material[i] == 6 &&
                fabsf(normal[3*i]-scaleNormals[3*i]) +
                fabsf(normal[3*i+1]-scaleNormals[3*i+1]) +
                fabsf(normal[3*i+2]-scaleNormals[3*i+2]) > 0.002f) ++tilted;
            if (material[i] != 6 || fabsf(hdr[3*i+1]-referenceSamples[i]) < 0.01f*hdr[3*i+1]) continue;
#ifdef DM1_CREATURE_RENDER_GL
            if (gpuMaterial[i] != 6 || fabsf(gpuHdr[3*i+1]-referenceSamples[N+i]) < 0.01f*gpuHdr[3*i+1]) continue;
#endif
            ++changed;
        }
        if (changed < 40 || tilted < 40) {
            fprintf(stderr, "Couatl scale detail changed %u colors and %u normals\n", changed, tilted);
            return 1;
        }
    }
    scene.creatureMeshDetailStrength = 0.0f;
    /* Check G624, G636, G654 and G658 profile orientations under the east-facing camera. */
    for (int mirror = 0; mirror <= 1; mirror++) {
        int dir = dm1_modern_creature_draw_facing(13, mirror ? 0 : 2, 1, 0, 624, mirror);
        if (dir != (mirror ? 0 : 2) || !render(13, (unsigned)dir, 0)) return 1;
        dir = dm1_modern_creature_draw_facing(16, mirror ? 0 : 2, 1, 0, 636, mirror);
        if (dir < 0 || !render(16, (unsigned)dir, 0) ||
            !trolin_club(hdr, material, !mirror)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (!trolin_club(gpuHdr, gpuMaterial, !mirror)) return 1;
#endif
        dir = dm1_modern_creature_draw_facing(21, mirror ? 0 : 2, 1, 0, 654, mirror);
        if (dir != (mirror ? 0 : 2) || !render(21, (unsigned)dir, 0)) return 1;
        dir = dm1_modern_creature_draw_facing(22, mirror ? 0 : 2, 1, 0, 658, mirror);
        if (dir < 0 || !render(22, (unsigned)dir, 0) ||
            !demon_eyes(hdr, material, !mirror) || demon_eyes(hdr, material, mirror)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (!demon_eyes(gpuHdr, gpuMaterial, !mirror) || demon_eyes(gpuHdr, gpuMaterial, mirror))
            return 1;
#endif
    }
    motionMode = 0;
    scene.creatureMeshDetailStrength = 0.0f;
    if (!render(10, 3, 0)) return 1;
    memcpy(referenceSamples, normal, sizeof(normal));
    scene.creatureMeshDetailStrength = 0.8f;
    if (!render(10, 3, 0)) return 1;
    {
        unsigned changed = 0;
        for (int i = 0; i < N; ++i)
            if (material[i] == 6 &&
                fabsf(referenceSamples[i*3] - normal[i*3]) > 0.0001f) ++changed;
        if (!changed) {
            fputs("Creature normal map was not applied\n", stderr);
            return 1;
        }
    }
    /* The same source member must be stationary at an unchanged pose.
     * Gait, strike and facing changes must contribute motion independently. */
    for (motionMode = 1; motionMode <= 6; ++motionMode) {
        float motion = 0.0f;
#ifdef DM1_CREATURE_RENDER_GL
        float gpuMotion = 0.0f, error = 0.0f, clothError = 0.0f, clothLight = 0.0f;
        unsigned common = 0;
#endif
        if (!render(10, 3, motionMode == 3 ? 1.0f : 0.0f)) return 1;
        if (motionMode == 1 || motionMode == 3) {
            if (!mummy_mouth(hdr,material,motionMode == 3)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (!mummy_mouth(gpuHdr,gpuMaterial,motionMode == 3)) return 1;
#endif
        }
        for (int i = 0; i < N; ++i) {
            if (material[i] != 6) continue;
            float m = hypotf(velocity[i*2], velocity[i*2+1]);
            if (!isfinite(m)) return 1;
            motion += m;
#ifdef DM1_CREATURE_RENDER_GL
            if (gpuMaterial[i] == 6) {
                float gm = hypotf(gpuVelocity[i*2], gpuVelocity[i*2+1]);
                if (!isfinite(gm)) return 1;
                gpuMotion += gm;
                error += hypotf(velocity[i*2] - gpuVelocity[i*2],
                                velocity[i*2+1] - gpuVelocity[i*2+1]);
                for (int c = 0; c < 3; ++c) {
                    clothError += fabsf(hdr[i*3+c] - gpuHdr[i*3+c]);
                    clothLight += hdr[i*3+c];
                }
                ++common;
            }
#endif
        }
        if ((motionMode == 1 && motion > 5.0f) ||
            (motionMode != 1 && motion < 1.0f)) {
            fprintf(stderr, "Invalid articulated motion mode %d: %f\n", motionMode, motion);
            return 1;
        }
#ifdef DM1_CREATURE_RENDER_GL
        /* The G613 and G616 linen samples must follow the same UV seam
         * on both renderers. Allow GL's mip filter to soften fine folds. */
        if (!(clothLight > 0) || !(clothError < clothLight * 0.15f)) {
            fprintf(stderr, "Mummy CPU/GPU cloth error %g/%g, mode %d\n",
                    clothError, clothLight, motionMode);
            return 1;
        }
        if (!common || (motionMode == 1 && gpuMotion > common * 0.02f) ||
            (motionMode != 1 && gpuMotion < 1.0f) || error > common * 0.15f) {
            fprintf(stderr, "CPU/GPU motion mode %d: CPU %f GPU %f error %f/%u\n",
                    motionMode, motion, gpuMotion, error, common);
            return 1;
        }
#endif
    }
    motionMode = 0;
    {
        static DM1ModernCreatureMesh mismatched;
        for (int type = 0; type < DM1_MODERN_CREATURE_TYPES; ++type) {
            Dm1ModernPrimitive p = {0}, previous;
            const DM1ModernCreatureMesh *prior = NULL;
            const DM1ModernCreatureMesh *current =
                dm1_creature_cached_mesh(type, 0.7f, 1.0f);
            float scale;
            if (!current) return 1;
            p.sourceCreatureType = (uint8_t)type;
            if (type == 15 || type == 18 || type == 21) {
                p.sourceCreatureMesh = 1;
                p.sourceOituProfileMirror = 1;
            }
            p.hasPreviousCreaturePose = 1;
            p.previousCreatureFacing = 2;
            p.previousCreaturePhase = 0;
            p.previousCreatureWidth = type == 4 ? 0.55f * 112.0f/64.0f : 0.7f;
            p.previousCreatureHeight = type == 4 ? 0.55f : 1.1f;
            if (!dm1_creature_previous_pose(&p, current, &previous, &prior, &scale) ||
                !prior || scale <= 0 || previous.sourceCreatureFacing != 2) return 1;
            if (type == 15 || type == 18 || type == 21) {
                /* For G632, G644 and G654 facing south the local lateral axis
                 * is world X. Motion and shadow geometry share this transform. */
                if (!previous.sourceOituProfileMirror) return 1;
                Dm1ModernPrimitive plain = previous;
                plain.sourceOituProfileMirror = 0;
                for (unsigned i = 0; i < prior->vertexCount; i++) {
                    float a[3], b[3], na[3], nb[3];
                    dm1_creature_transform(&plain, &prior->vertices[i], scale, a, na);
                    dm1_creature_transform(&previous, &prior->vertices[i], scale, b, nb);
                    if (a[0] != -b[0] || na[0] != -nb[0] ||
                        a[1] != b[1] || na[1] != nb[1] ||
                        a[2] != b[2] || na[2] != nb[2]) return 1;
                }
            }
            if (type == 1 || type == 7 || type == 8) {
                /* G589 siphons, G606 lightning and G608 claws extend
                 * past the rest volume without shrinking the body. */
                float ratio = type == 1 ? 69.0f/66.0f : type == 7 ? 64.0f/43.0f : 93.0f/83.0f;
                float strike = dm1_creature_pose_horizontal_scale(current, previous.width,
                    previous.height * ratio, type);
                if (fabsf(scale - strike) > 0.0001f) return 1;
            }
            if (type == 4) {
                /* G597's wider profile and G599's turned muzzle must
                 * leave the torso at the G596 frontal scale. */
                float front = dm1_creature_pose_horizontal_scale(current, 0.55f, 0.55f, type);
                if (fabsf(scale - front) > 0.0001f ||
                    fabsf(scale * 1.8f - previous.height) > 0.0001f) return 1;
                if (scale <= dm1_creature_horizontal_scale(prior, 0.55f)) return 1;
            }
            if (type == 12) {
                /* The four-pixel crouch must not widen the skull. */
                float strike = dm1_creature_pose_horizontal_scale(current, previous.width,
                    previous.width * 76.0f/64.0f, type);
                if (fabsf(scale - strike) > 0.0001f) return 1;
            }
            if (type == 15) {
                /* G632 admits the full coil. G634 opens the actual
                 * jaw without changing the displayed body length. */
                float profile = dm1_creature_pose_horizontal_scale(prior,
                    previous.width * 112.0f/64.0f, previous.width * 43.0f/64.0f, type);
                float strike = dm1_creature_pose_horizontal_scale(current, previous.width,
                    previous.width * 67.0f/64.0f, type);
                if (fabsf(scale - profile) > 0.0001f) return 1;
                float restWidth = 0.0f, openWidth = 0.0f;
                for (unsigned j = 0; j < current->vertexCount; ++j) {
                    if (current->vertices[j].material != 3) continue;
                    restWidth = fmaxf(restWidth, fabsf(prior->vertices[j].x) * scale);
                    openWidth = fmaxf(openWidth, fabsf(current->vertices[j].x) * strike);
                }
                if (!restWidth || openWidth < restWidth * 1.05f) return 1;
            }
            if (type == 18) {
                /* G643 covers 57 columns and G646 covers 55. Blades,
                 * plate and contacts use the same scale in both poses. */
                float strike = dm1_creature_pose_horizontal_scale(current, previous.width,
                    previous.height, type);
                Dm1ModernPrimitive pose = previous;
                DM1ModernCreatureVertex v = {.x=1.0f, .z=1.0f, .nx=1.0f, .nz=1.0f};
                float pos[3], n[3];
                pose.sourceCreatureMesh = 1;
                pose.creatureAttack = 1.0f;
                pose.sourceOituProfileMirror = 0;
                dm1_creature_transform(&pose, &v, strike, pos, n);
                float span = pos[0] - pose.x, reach = pos[2] - pose.z;
                if (span != scale || scale != strike || fabsf(reach-strike) > 1e-5f ||
                    fabsf(n[0]*span - n[2]*reach) > 1e-5f) return 1;
                pose.sourceCreatureMesh = 0;
                pose.sourceItemMesh = 1;
                dm1_creature_transform(&pose, &v, strike, pos, n);
                if (fabsf(pos[0] - pose.x - strike) > 1e-5f) return 1;
            }
            mismatched = *current;
            mismatched.indices[0] ^= 1u;
            if (dm1_creature_previous_pose(&p, &mismatched, &previous, &prior, &scale))
                return 1;
            p.previousCreatureWidth = NAN;
            if (dm1_creature_previous_pose(&p, current, &previous, &prior, &scale))
                return 1;
        }
    }
    /* G594/G595 change the iris color in addition to the pupil motion. */
    if (!render(3, 0, 0) || !render(3, 1, 0)) return 1;
    motionMode = 3;
    if (!render(3, 3, 0)) return 1;
    unsigned idleRed = red_pixels(hdr, material);
#ifdef DM1_CREATURE_RENDER_GL
    unsigned idleGpuRed = red_pixels(gpuHdr, gpuMaterial);
#endif
    if (!render(3, 3, 1) || red_pixels(hdr, material) < idleRed + 100) return 1;
#ifdef DM1_CREATURE_RENDER_GL
    if (red_pixels(gpuHdr, gpuMaterial) < idleGpuRed + 100) return 1;
#endif
    motionMode = 0;
    /* Emissive creature details remain visible without incident lighting. */
    scene.lightIntensity = 0;
    memset(scene.environmentColor, 0, sizeof(scene.environmentColor));
#ifdef DM1_CREATURE_RENDER_GL
    dm1_modern_gl_upload_materials(&gl, &scene);
#endif
    /* G605 conceals the red arcs from every side. G606 exposes them
     * even in darkness. Request the GL color readback in both poses. */
    motionMode = 3;
    for (unsigned facing = 0; facing < 4; ++facing) {
        if (!render(7, facing, 0) || red_pixels(hdr, material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (red_pixels(gpuHdr, gpuMaterial)) return 1;
#endif
    }
    if (!render(7, 3, 1) || red_pixels(hdr, material) < 60) return 1;
#ifdef DM1_CREATURE_RENDER_GL
    if (red_pixels(gpuHdr, gpuMaterial) < 60) return 1;
#endif
    for (int strike = 0; strike < 2; ++strike) {
        if (!render(8, 3, (float)strike) || red_pixels(hdr, material) < 40 ||
            !ghost_glints(hdr, material) || (ghost_mouth(hdr, material) > 60) != strike) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (red_pixels(gpuHdr, gpuMaterial) < 40 ||
            !ghost_glints(gpuHdr, gpuMaterial) || (ghost_mouth(gpuHdr, gpuMaterial) > 60) != strike) return 1;
#endif
    }
    for (int view=0;view<5;view++) {
        const unsigned facing[5]={3,1,3,0,2};
        int eyes=view==1 ? 0 : view>=3 ? 1 : 2;
        if (!render(23,facing[view],view==2) || !chaos_eyes(hdr,material,eyes)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (!chaos_eyes(gpuHdr,gpuMaterial,eyes)) return 1;
#endif
    }
    for (unsigned view=0;view<4;view++) {
        const unsigned facing[4]={3,2,1,3};
        int front=view==0 || view==3;
        if (!render(19,facing[view],view==3) ||
            !materializer_core(hdr,material,front)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
        if (!materializer_core(gpuHdr,gpuMaterial,front)) return 1;
#endif
    }
    rearReceipt=1;
    if (!materializer_receipts() || !render(19,1,0) ||
        !materializer_core(hdr,material,0) || !materializer_rear(material)) return 1;
#ifdef DM1_CREATURE_RENDER_GL
    if (!materializer_core(gpuHdr,gpuMaterial,0) || !materializer_rear(gpuMaterial)) return 1;
#endif
    rearReceipt=0;
    /* The coal bed remains lit throughout the cycle. Red branches
     * only rise above it during G618, even at the dimmest phase. */
    for (int phase = 0; phase < 16; ++phase) {
        flamePhase = (phase + 0.5f) * (6.28318530718f / 16);
        for (int strike = 0; strike < 2; ++strike) {
            if (!render(11, 3, (float)strike) || red_pixels(hdr, material) < 70 ||
                !flame_ash(hdr, material, strike) ||
                (flame_forks(hdr, material) > 80) != strike) return 1;
#ifdef DM1_CREATURE_RENDER_GL
            if (red_pixels(gpuHdr, gpuMaterial) < 70 ||
                !flame_ash(gpuHdr, gpuMaterial, strike) ||
                (flame_forks(gpuHdr, gpuMaterial) > 80) != strike) return 1;
#endif
        }
    }
    flamePhase = 0.7f;
    motionMode = 0;
#ifdef DM1_CREATURE_RENDER_GL
    checkEmission = 1;
#endif
    if (!render(3, 3, 0)) return 1;
    {
        float brightest = 0;
        for (int i = 0; i < N; ++i)
            if (material[i] == 6) brightest = fmaxf(brightest, hdr[i*3]);
        if (brightest < 0.001f) {
            fputs("Creature emission was lost\n", stderr);
            return 1;
        }
    }
#ifdef DM1_CREATURE_RENDER_GL
    checkEmission = 0;
#endif
    scene.lightIntensity = 3.0f;
    unsigned full = render(10, 0, 0);
    /* A completely transparent original cutout must leave authored
     * geometry unchanged. Only the separate writer mask can clip it. */
    transparentSource = 1;
    unsigned smooth = render(10, 0, 0);
    transparentSource = 0;
    if (smooth != full) {
        fprintf(stderr, "Original alpha clipped mesh (%u -> %u)\n", full, smooth);
        return 1;
    }
    for (int y = 0; y < 136; ++y)
        for (int x = 0; x < 112; ++x) mask[(y * 224 + x) * 4 + 3] = 0;
    unsigned half = render(10, 0, 0);
    if (!half || half >= full) {
        fprintf(stderr, "Source occlusion failed (%u -> %u)\n", full, half);
        return 1;
    }
    puts("PASS all 27 creature volumes rasterize with depth, normals and occlusion");
#ifdef DM1_CREATURE_RENDER_GL
    dm1_modern_gl_destroy(&gl);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
#endif
    return 0;
}
