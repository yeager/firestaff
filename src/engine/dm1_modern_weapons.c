/* DM1 floor weapons. ReDMCSB DUNGEON.C G0237:104-149 and DUNVIEW.C
 * G0209:1423-1508 select G510-G581 through F0115. The CSB V2.2 models
 * follow the same source graphics, so reuse their geometry and pigments
 * and fit each one to the opaque pixels of the PC34 image. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "csb_v22_sword.h"
#include "vga_palette_pc34_compat.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_CORNERS=6300, FINE_CORNERS=12600, STRIPS=8, TEXTURE_W=128, TEXTURE_H=64 };

/* Full metal turns black where the scene has nothing to reflect. */
#define SCAN_METAL 0.55f

/* The yellow collar of the Firestaff ends here, in CSB model units. */
#define FLAME_X 4.5f

typedef int (*WeaponBuild)(float *,size_t,int *);
typedef int (*WeaponTexture)(const uint8_t [16][3],uint8_t *,uint8_t *,size_t);

typedef struct {
    unsigned graphic,width,height;
    WeaponBuild build;
    WeaponTexture texture;
    /* Four quarter bands of the CSB texture, as in metallic_bands. */
    unsigned metal;
    /* Screen fit at the 55 degree floor pitch, in native pixels:
     * column = sx*x + shear*z + left, row = sin*depth*z - cos*y + top. */
    float sx,depth,left,top,shear;
    /* Palette index for each texture strip. -1 keeps the CSB pigment. */
    signed char ink[STRIPS];
} WeaponFit;

#define KEEP {-1,-1,-1,-1,-1,-1,-1,-1}
static const WeaponFit weapon_fits[]={
    {510,64,4,csb_v22_staff_build,csb_v22_staff_textures,6,
        1.005f,1.037f,32.072f,3.147f,0.025f,KEEP},
    {511,72,8,csb_v22_sword_build,csb_v22_sword_textures,7,
        1.007f,1.375f,35.864f,4.906f,-0.294f,KEEP},
    {512,64,17,csb_v22_axe_build,csb_v22_axe_textures,7,
        1.000f,1.312f,32.250f,9.954f,0.050f,KEEP},
    {513,80,17,csb_v22_bow_build,csb_v22_bow_textures,0,
        1.015f,1.188f,40.500f,9.624f,0.100f,{5,3,12,15,0,12,15,15}},
    {515,46,5,csb_v22_arrow_build,csb_v22_arrow_textures,2,
        1.003f,1.387f,23.000f,3.175f,0.000f,KEEP},
    {516,26,9,csb_v22_dagger_build,csb_v22_dagger_textures,7,
        1.043f,1.200f,13.513f,4.941f,0.125f,KEEP},
    {520,64,14,csb_v22_mace_build,csb_v22_mace_textures,6,
        1.012f,0.950f,31.739f,9.483f,0.088f,KEEP},
    {529,73,9,csb_v22_sceptre_build,csb_v22_sceptre_textures,3,
        0.994f,1.150f,37.218f,5.631f,0.119f,KEEP},
    {530,22,3,csb_v22_wand_build,csb_v22_wand_textures,0,
        1.032f,0.412f,11.140f,1.953f,0.000f,KEEP},
    {531,49,4,csb_v22_dragon_spit_build,csb_v22_dragon_spit_textures,3,
        1.012f,1.500f,24.761f,3.372f,0.275f,KEEP},
    {536,24,8,csb_v22_flamitt_build,csb_v22_flamitt_textures,0,
        1.007f,1.175f,11.984f,5.091f,-0.013f,KEEP},
    {537,6,3,csb_v22_ring_build,csb_v22_ring_textures,3,
        0.969f,1.137f,3.074f,1.848f,-0.075f,KEEP},
    {538,71,9,csb_v22_complete_staff_build,csb_v22_complete_staff_textures,2,
        1.010f,0.950f,36.289f,4.367f,0.025f,KEEP},
    {541,80,15,csb_v22_vorpal_blade_build,csb_v22_vorpal_blade_textures,14,
        1.001f,1.288f,39.740f,8.691f,-0.062f,KEEP},
    {542,64,10,csb_v22_wood_club_build,csb_v22_wood_club_textures,0,
        1.014f,0.975f,31.903f,7.046f,0.100f,KEEP},
    {543,63,19,csb_v22_stone_club_build,csb_v22_stone_club_textures,0,
        1.017f,1.050f,31.940f,12.244f,0.050f,KEEP},
    {544,73,25,csb_v22_crossbow_build,csb_v22_crossbow_textures,6,
        0.969f,1.088f,36.465f,14.739f,0.050f,KEEP},
    {545,47,7,csb_v22_slayer_build,csb_v22_slayer_textures,2,
        0.993f,1.050f,23.295f,3.988f,0.025f,KEEP},
    {546,13,7,csb_v22_rock_build,csb_v22_stone_club_textures,0,
        0.998f,1.200f,6.477f,4.373f,0.000f,KEEP},
    {547,32,5,csb_v22_dart_build,csb_v22_dart_textures,10,
        0.992f,1.200f,15.469f,2.950f,0.000f,{-1,-1,15,-1,-1,-1,-1,-1}},
    {548,15,9,csb_v22_throwing_star_build,csb_v22_throwing_star_textures,15,
        0.992f,0.850f,7.500f,4.807f,-0.150f,KEEP},
    {549,60,11,csb_v22_stick_build,csb_v22_wood_club_textures,0,
        1.006f,1.100f,29.886f,6.643f,0.075f,KEEP},
    {564,32,14,csb_v22_horn_build,csb_v22_horn_textures,0,
        1.014f,1.400f,16.070f,9.044f,0.050f,KEEP},
    {581,73,13,csb_v22_complete_staff_build,csb_v22_complete_staff_textures,2,
        1.010f,0.950f,36.289f,8.367f,0.025f,KEEP},
};
#undef KEEP
enum { FITTED=sizeof(weapon_fits)/sizeof(weapon_fits[0]) };

/* Tripo models reduced and shaded by tools/import_dm1_weapon_glb.py.
 * Positions are 1/256 native pixels, already fitted to the graphic. Colour
 * holds the square root of the linear value. */
typedef struct {
    int16_t position[3];
    int8_t normal[3];
    uint8_t color[3],roughness,metallic;
} WeaponVertex;
#include "dm1_modern_weapon_g532.inc"
#include "dm1_modern_weapon_g534.inc"
#include "dm1_modern_weapon_g550.inc"
typedef struct {
    unsigned graphic,width,height;
    const WeaponVertex *vertices;
    const uint16_t *indices;
    unsigned vertexCount,indexCount;
} WeaponScan;
#define SCAN(g,w,h) {g,w,h,G##g##_vertices,G##g##_indices, \
    sizeof(G##g##_vertices)/sizeof(G##g##_vertices[0]),sizeof(G##g##_indices)/sizeof(G##g##_indices[0])}
static const WeaponScan weapon_scans[]={
    SCAN(532,77,16),SCAN(534,61,7),SCAN(550,64,14)
};
#undef SCAN
enum { SCANNED=sizeof(weapon_scans)/sizeof(weapon_scans[0]),WEAPONS=FITTED+SCANNED };

typedef struct {
    DM1ModernCreatureMesh *mesh;
    DM1ModernItemImport asset;
    float diameter,rise;
    unsigned char tried;
} WeaponModel;

/* Models follow the fitted CSB cuts, then the scans. The Morning Star (22),
 * Torch (2) and Conduit (40) look different in the two games. */
static int weapon_index(unsigned subtype)
{
    unsigned graphic=dm1_modern_weapon_graphic(subtype);
    for(unsigned i=0;graphic&&i<WEAPONS;i++)
        if((i<FITTED?weapon_fits[i].graphic:weapon_scans[i-FITTED].graphic)==graphic)return (int)i;
    return -1;
}

unsigned dm1_modern_weapon_graphic(unsigned subtype)
{
    /* G0237 rows 23-68 through G0209 column one. */
    static const unsigned short graphics[46]={
        537,537,534,536,510,511,511,538,516,511,511,511,
        511,511,511,511,541,511,512,512,520,520,532,542,
        543,513,544,515,545,510,546,547,548,549,510,530,
        530,510,510,510,550,531,529,564,544,581
    };
    return subtype<46u?graphics[subtype]:0u;
}

static float linear(unsigned value)
{
    float v=(float)value/255.0f;
    /* Unlit black and paper white leave no room for shading. */
    return fminf(0.90f,fmaxf(0.010f,powf(v,2.2f)));
}

/* G538 shows the Firestaff without the Power Gem. The complete staff
 * has the same rod, collar and prongs. Leave out its gem and flames. */
static int bare_staff_face(const float *corner)
{
    unsigned strip=(unsigned)(corner[3]*STRIPS);
    if(strip>=6u||strip==4u)return 0;
    if(strip!=5u)return 1;
    const float pixel=82.0f/0.9f;
    for(int j=0;j<3;j++)if(corner[8*j]*pixel>=FLAME_X)return 0;
    return 1;
}

/* Split long edges in half until the surface carries enough vertices for
 * grain and wear. The test depends on the edge alone, so the two faces
 * that share it always agree and no cracks open. */
static int split_edges(const float *in,int count,float *out,int capacity,
    const WeaponFit *fit,float limit)
{
    int made=0;
    const float pixel=82.0f/0.9f;
    for(int i=0;i<count;i+=3){
        const float *v=in+8*i;
        float mid[3][8];
        unsigned cut=0;
        for(int k=0;k<3;k++){
            const float *a=v+8*k,*b=v+8*((k+1)%3);
            float dx=(a[0]-b[0])*pixel*fit->sx,dy=(a[1]-b[1])*pixel;
            float dz=(a[2]-b[2])*pixel*fit->depth;
            if(dx*dx+dy*dy+dz*dz>limit*limit)cut|=1u<<k;
            for(int c=0;c<8;c++)mid[k][c]=0.5f*(a[c]+b[c]);
        }
        const float *c0=v,*c1=v+8,*c2=v+16,*m0=mid[0],*m1=mid[1],*m2=mid[2];
        const float *t[12];
        int n=0;
#define TRI(a,b,c) (t[n++]=(a),t[n++]=(b),t[n++]=(c))
        switch(cut){
        case 0:TRI(c0,c1,c2);break;
        case 1:TRI(c0,m0,c2);TRI(m0,c1,c2);break;
        case 2:TRI(c1,m1,c0);TRI(m1,c2,c0);break;
        case 4:TRI(c2,m2,c1);TRI(m2,c0,c1);break;
        case 3:TRI(m0,c1,m1);TRI(c0,m0,m1);TRI(c0,m1,c2);break;
        case 6:TRI(m1,c2,m2);TRI(c1,m1,m2);TRI(c1,m2,c0);break;
        case 5:TRI(m2,c0,m0);TRI(c2,m2,m0);TRI(c2,m0,c1);break;
        default:TRI(c0,m0,m2);TRI(m0,c1,m1);TRI(m2,m1,c2);TRI(m0,m1,m2);break;
        }
#undef TRI
        if(made+n>capacity)return 0;
        for(int k=0;k<n;k++)memcpy(out+8*made++,t[k],8*sizeof(*out));
    }
    return made;
}

static float lattice(int x,int y,int z)
{
    uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u+(uint32_t)z*2246822519u;
    h=(h^(h>>13))*1274126177u;
    return (float)((h^(h>>16))&65535u)/32767.5f-1.0f;
}

static float noise(float x,float y,float z)
{
    float fx=floorf(x),fy=floorf(y),fz=floorf(z),sum=0;
    x-=fx;y-=fy;z-=fz;
    float u=x*x*(3-2*x),v=y*y*(3-2*y),w=z*z*(3-2*z);
    for(int i=0;i<8;i++)
        sum+=(i&1?u:1-u)*(i&2?v:1-v)*(i&4?w:1-w)*
             lattice((int)fx+(i&1),(int)fy+(i>>1&1),(int)fz+(i>>2));
    return sum;
}

enum { PLAIN, WOOD, STONE, STEEL, GOLD, DARK };
static int finish_of(const uint8_t *paint,int metal)
{
    int warm=paint[0]>paint[1]+50&&!paint[2]&&paint[1]<120&&paint[0]<200;
    int grey=paint[0]==paint[1]&&paint[1]==paint[2];
    if(warm)return WOOD;
    if(paint[0]==255&&paint[1]>100&&!paint[2])return GOLD;
    if(!grey)return PLAIN;
    if(!paint[0])return DARK;
    return metal?STEEL:STONE;
}

/* Grain, chips and wear in model space. Mirrored copies match, and the
 * finish does not depend on the source pixels. */
static void weather(DM1ModernCreatureSurface *s,int finish,const float *p,float height)
{
    float x=p[0],y=p[1],z=p[2],gain=1;
    float coarse=noise(0.35f*x,0.7f*y+7,0.7f*z),fine=noise(1.7f*x,1.9f*y,1.9f*z+3);
    if(finish==WOOD){
        static const float timber[3]={0.078f,0.040f,0.019f};
        float grain=noise(0.16f*x,2.3f*y,2.3f*z),knot=noise(0.27f*x+9,0.8f*y,0.8f*z);
        for(int c=0;c<3;c++)s->baseColor[c]=0.20f*s->baseColor[c]+0.80f*timber[c];
        gain=1.0f+0.62f*grain+0.24f*fine-0.45f*fmaxf(0,knot-0.25f);
        s->roughness=0.72f-0.10f*grain+0.06f*fine;
    }else if(finish==STONE){
        gain=0.74f+0.34f*coarse+0.30f*fine;
        s->baseColor[0]*=1.03f;s->baseColor[2]*=0.95f;
        s->roughness=fminf(1.0f,s->roughness+0.08f*fine);
    }else if(finish==STEEL){
        float scratch=noise(0.4f*x,5.0f*y,5.0f*z);
        gain=0.62f+0.12f*coarse+0.08f*scratch;
        s->roughness=fmaxf(0.20f,s->roughness+0.12f*coarse+0.06f*scratch);
    }else if(finish==GOLD){
        gain=0.92f+0.18f*coarse+0.08f*fine;
        s->baseColor[0]*=0.72f;s->baseColor[1]*=0.50f;s->baseColor[2]=0.065f;
        s->roughness=fmaxf(0.20f,s->roughness+0.10f*coarse);
    }else if(finish==DARK){
        s->baseColor[0]=0.021f;s->baseColor[1]=0.020f;s->baseColor[2]=0.021f;
        gain=1.0f+0.30f*coarse+0.25f*fine;
        s->roughness=fminf(1.0f,fmaxf(0.25f,s->roughness+0.10f*coarse));
    }else{
        /* Enamel, fletching and stones. Ease the pure palette primaries. */
        float grey=(s->baseColor[0]+s->baseColor[1]+s->baseColor[2])/3.0f;
        for(int c=0;c<3;c++)s->baseColor[c]=0.76f*s->baseColor[c]+0.10f*grey;
        gain=1.0f+0.18f*coarse+0.12f*fine;
    }
    /* Tilt the normal along the relief so that pits and grain catch light. */
    if(finish!=PLAIN&&finish!=GOLD){
        float along=finish==WOOD?0.35f:1.5f,depth=finish==STONE?0.55f:finish==WOOD?0.42f:0.20f;
        float n[3]={s->normal[0]+depth*noise(along*x+31,1.7f*y,1.7f*z),
                    s->normal[1]+depth*noise(along*x,1.7f*y+17,1.7f*z),
                    s->normal[2]+depth*noise(along*x,1.7f*y,1.7f*z+53)};
        float length=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if(length>0.2f)for(int c=0;c<3;c++)s->normal[c]=n[c]/length;
    }
    /* Dirt gathers on the side that rests on the floor. */
    gain*=0.78f+0.22f*fminf(1.0f,height*2.0f);
    for(int c=0;c<3;c++)s->baseColor[c]=fminf(1.0f,fmaxf(0,s->baseColor[c]*gain));
}

typedef struct { float p[3]; unsigned index; } WeldPoint;
static int weld_order(const void *a,const void *b)
{
    const WeldPoint *u=a,*v=b;
    for(int k=0;k<3;k++)if(u->p[k]!=v->p[k])return u->p[k]<v->p[k]?-1:1;
    return u->index<v->index?-1:u->index>v->index;
}

/* The CSB texture assigns one pigment to each face. Blend the shades of
 * timber and stone across their faces, and keep the edges between
 * different materials. */
static void blend_pigment(const DM1ModernCreatureMesh *mesh,
    DM1ModernCreatureSurface *surfaces,const uint8_t *finish)
{
    static float sum[DM1_MODERN_CREATURE_MAX_VERTICES][4];
    for(int pass=0;pass<4;pass++)for(int kind=WOOD;kind<=STONE;kind++){
        memset(sum,0,sizeof(sum));
        for(unsigned i=0;i<mesh->indexCount;i+=3)for(int k=0;k<3;k++)for(int j=0;j<3;j++){
            unsigned at=i+j;
            if(finish[at]!=kind)continue;
            float *to=sum[mesh->indices[i+k]];
            for(int c=0;c<3;c++)to[c]+=surfaces[at].baseColor[c];
            to[3]+=1;
        }
        for(unsigned i=0;i<mesh->indexCount;i++){
            const float *from=sum[mesh->indices[i]];
            if(finish[i]!=kind||from[3]<1)continue;
            for(int c=0;c<3;c++)surfaces[i].baseColor[c]=from[c]/from[3];
        }
    }
}

static int build_weapon(const WeaponFit *fit,WeaponModel *out)
{
    /* The second material lights the flames around the complete Firestaff. */
    static const DM1ModernCreatureMaterial finishes[2]={
        {{1,1,1},0.6f,0,{0}},{{1,1,1},0.6f,0,{0.42f,0.085f,0.006f}}
    };
    const float pixel=82.0f/0.9f,cosine=0.5735764f,sine=0.8191520f;
    int count=0,ok=0;
    uint8_t palette[16][3];
    const uint8_t (*ink)[3]=(const uint8_t (*)[3])palette;
    float *raw=malloc(FINE_CORNERS*8*sizeof(*raw));
    float *next=malloc(FINE_CORNERS*8*sizeof(*next));
    uint8_t *finish=malloc(FINE_CORNERS);
    float (*face)[3]=malloc(FINE_CORNERS/3*sizeof(*face));
    uint8_t *color=malloc(CSB_V22_CHEST_TEXTURE_BYTES);
    uint8_t *detail=malloc(CSB_V22_CHEST_TEXTURE_BYTES);
    WeldPoint *weld=malloc(FINE_CORNERS*sizeof(*weld));
    DM1ModernCreatureMesh *mesh=calloc(1,sizeof(*mesh));
    DM1ModernCreatureSurface *surfaces=NULL;
    uint16_t *corners=NULL;
    for(int i=0;i<16;i++)for(int c=0;c<3;c++)
        palette[i][c]=(uint8_t)(G9010_auc_VgaPaletteAll_Compat[0][i][c]>>2);
    if(!raw||!next||!finish||!face||!color||!detail||!weld||!mesh||
       !fit->build(raw,MAX_CORNERS*8,&count)||count<3||count%3||count>MAX_CORNERS||
       !fit->texture(ink,color,detail,CSB_V22_CHEST_TEXTURE_BYTES))goto done;
    if(fit->graphic==538u){
        int kept=0;
        for(int i=0;i<count;i+=3){
            if(!bare_staff_face(raw+8*i))continue;
            memmove(raw+8*kept,raw+8*i,24*sizeof(*raw));
            kept+=3;
        }
        count=kept;
        if(!count)goto done;
    }
    for(float limit=8.0f;limit>1.2f;limit*=0.8f)
        for(int pass=0;pass<4;pass++){
            int finer=split_edges(raw,count,next,FINE_CORNERS,fit,limit);
            if(!finer){limit=0;break;}
            if(finer==count)break;
            float *swap=raw;raw=next;next=swap;
            count=finer;
        }
    surfaces=malloc((size_t)count*sizeof(*surfaces));
    corners=malloc((size_t)count*sizeof(*corners));
    if(!surfaces||!corners)goto done;

    float low=INFINITY,high=-INFINITY,radius=0;
    for(int i=0;i<count;i++){
        low=fminf(low,raw[8*i+1]*pixel);
        high=fmaxf(high,raw[8*i+1]*pixel);
    }
    float rise=high-low;
    if(!(rise>0.1f))goto done;
    /* The floor transform pitches the item about the centre of the source
     * rectangle. Solve the row equation for the depth of each point. */
    float shift=(fit->top-0.5f*fit->height-cosine*(low+0.5f*rise))/sine;
    for(int i=0;i<count;i++){
        float *v=raw+8*i,x=v[0]*pixel,y=v[1]*pixel,z=v[2]*pixel;
        weld[i]=(WeldPoint){{x,y,z},(unsigned)i};
        v[0]=fit->sx*x+fit->shear*z+fit->left-0.5f*fit->width;
        v[1]=y-low;
        v[2]=fit->depth*z+shift;
        radius=fmaxf(radius,hypotf(v[0],v[2]));
    }
    for(int i=0;i<count;i+=3){
        const float *a=raw+8*i,*b=a+8,*c=a+16;
        float u[3],w[3];
        for(int k=0;k<3;k++){u[k]=b[k]-a[k];w[k]=c[k]-a[k];}
        float *n=face[i/3];
        n[0]=u[1]*w[2]-u[2]*w[1];
        n[1]=u[2]*w[0]-u[0]*w[2];
        n[2]=u[0]*w[1]-u[1]*w[0];
    }
    qsort(weld,(size_t)count,sizeof(*weld),weld_order);
    for(int first=0;first<count;){
        int last=first+1;
        while(last<count&&!memcmp(weld[first].p,weld[last].p,sizeof(weld[first].p)))last++;
        if(mesh->vertexCount>=DM1_MODERN_CREATURE_MAX_VERTICES)goto done;
        unsigned vertex=mesh->vertexCount++;
        const float *at=raw+8*weld[first].index;
        float common[3]={0};
        unsigned strip0=(unsigned)(at[3]*STRIPS);
        uint8_t flame=fit->graphic==581u&&(strip0==4u||strip0==5u)&&
            weld[first].p[0]>=FLAME_X;
        for(int j=first;j<last;j++){
            unsigned i=weld[j].index;
            const float *own=face[i/3];
            float n[3]={0},size=sqrtf(own[0]*own[0]+own[1]*own[1]+own[2]*own[2]);
            /* Smooth rounded parts and keep edges above 40 degrees. */
            for(int k=first;k<last;k++){
                const float *f=face[weld[k].index/3];
                float other=sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);
                if(own[0]*f[0]+own[1]*f[1]+own[2]*f[2]<0.766f*size*other)continue;
                for(int c=0;c<3;c++)n[c]+=f[c];
            }
            /* Heights are stored in units of 1.8 for the full rise. */
            n[1]*=rise/1.8f;
            float length=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
            if(!(length>0)||!isfinite(length)){n[0]=n[2]=0;n[1]=length=1;}
            const float *v=raw+8*i;
            unsigned tx=(unsigned)(v[3]*TEXTURE_W),ty=(unsigned)(v[4]*TEXTURE_H);
            if(tx>=TEXTURE_W||ty>=TEXTURE_H)goto done;
            const uint8_t *paint=color+4*(ty*TEXTURE_W+tx);
            unsigned strip=tx/(TEXTURE_W/STRIPS);
            if(fit->ink[strip]>=0)paint=G9010_auc_VgaPaletteAll_Compat[0][fit->ink[strip]];
            DM1ModernCreatureSurface *s=surfaces+i;
            *s=(DM1ModernCreatureSurface){v[3],v[4],
                detail[4*(ty*TEXTURE_W+tx)+3]/255.0f,
                fit->metal>>(strip/2)&1u?0.42f:0.0f,
                {linear(paint[0]),linear(paint[1]),linear(paint[2])},
                {n[0]/length,n[1]/length,n[2]/length}};
            finish[i]=(uint8_t)finish_of(paint,s->metallic>0);
            for(int c=0;c<3;c++)common[c]+=s->normal[c];
            mesh->indices[i]=(uint16_t)vertex;
            corners[i]=(uint16_t)i;
        }
        float length=sqrtf(common[0]*common[0]+common[1]*common[1]+common[2]*common[2]);
        if(!(length>0.0001f)){common[0]=common[2]=0;common[1]=length=1;}
        mesh->vertices[vertex]=(DM1ModernCreatureVertex){
            at[0],at[1]*1.8f/rise,at[2],
            common[0]/length,common[1]/length,common[2]/length,
            0,0,surfaces[weld[first].index].roughness,flame};
        first=last;
    }
    mesh->indexCount=(unsigned)count;
    blend_pigment(mesh,surfaces,finish);
    for(int i=0;i<count;i++){
        const float *v=raw+8*i;
        /* Undo the fit so that the grain follows the haft. */
        float at[3]={(v[0]+0.5f*fit->width-fit->left)/fit->sx,v[1],(v[2]-shift)/fit->depth};
        weather(surfaces+i,finish[i],at,v[1]/rise);
    }
    for(int i=0;i<count;i++)mesh->vertices[mesh->indices[i]].roughness=surfaces[i].roughness;
    DM1ModernItemImport asset={mesh,finishes,surfaces,corners,2,(unsigned)count};
    if(!dm1_modern_item_import_valid(&asset))goto done;
    out->mesh=mesh;
    out->asset=asset;
    out->diameter=2.0f*radius;
    out->rise=rise;
    ok=1;
done:
    free(raw);free(next);free(finish);free(face);free(color);free(detail);free(weld);
    if(!ok){free(mesh);free(surfaces);free(corners);}
    return ok;
}

static int unpack_scan(const WeaponScan *scan,WeaponModel *out)
{
    static const DM1ModernCreatureMaterial finish={{1,1,1},0.6f,0,{0}};
    DM1ModernCreatureMesh *mesh=calloc(1,sizeof(*mesh));
    DM1ModernCreatureSurface *surfaces=calloc(scan->vertexCount,sizeof(*surfaces));
    float radius=0,rise=0;
    if(!mesh||!surfaces||scan->vertexCount>DM1_MODERN_CREATURE_MAX_VERTICES||
       scan->indexCount>DM1_MODERN_CREATURE_MAX_INDICES)goto fail;
    for(unsigned i=0;i<scan->vertexCount;i++)
        rise=fmaxf(rise,scan->vertices[i].position[1]/256.0f);
    if(!(rise>0.1f))goto fail;
    for(unsigned i=0;i<scan->vertexCount;i++){
        const WeaponVertex *v=scan->vertices+i;
        float x=v->position[0]/256.0f,y=v->position[1]/256.0f,z=v->position[2]/256.0f;
        /* Heights are stored in units of 1.8 for the full rise. */
        float n[3]={v->normal[0],v->normal[1]*rise/1.8f,v->normal[2]};
        float length=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if(!(length>0)){n[1]=length=1;}
        radius=fmaxf(radius,hypotf(x,z));
        DM1ModernCreatureSurface *s=surfaces+i;
        s->roughness=fmaxf(0.20f,v->roughness/255.0f);
        s->metallic=SCAN_METAL*v->metallic/255.0f;
        for(int c=0;c<3;c++){
            float shade=v->color[c]/255.0f;
            s->baseColor[c]=fminf(0.90f,fmaxf(0.010f,shade*shade));
            s->normal[c]=n[c]/length;
        }
        mesh->vertices[i]=(DM1ModernCreatureVertex){x,y*1.8f/rise,z,
            s->normal[0],s->normal[1],s->normal[2],0,0,s->roughness,0};
    }
    memcpy(mesh->indices,scan->indices,scan->indexCount*sizeof(*scan->indices));
    mesh->vertexCount=scan->vertexCount;
    mesh->indexCount=scan->indexCount;
    /* A separate corner table selects the baked surface normals. */
    out->asset=(DM1ModernItemImport){mesh,&finish,surfaces,scan->indices,1,scan->vertexCount};
    if(!dm1_modern_item_import_valid(&out->asset))goto fail;
    out->mesh=mesh;
    out->diameter=2.0f*radius;
    out->rise=rise;
    return 1;
fail:
    free(mesh);free(surfaces);
    return 0;
}

/* The render thread owns the catalog. Each model is built once and kept. */
static const WeaponModel *weapon_model(unsigned subtype)
{
    static WeaponModel models[WEAPONS];
    int i=weapon_index(subtype);
    if(i<0)return NULL;
    WeaponModel *model=models+i;
    if(!model->tried){
        model->tried=1;
        (void)(i<FITTED?build_weapon(weapon_fits+i,model):unpack_scan(weapon_scans+i-FITTED,model));
    }
    return model->mesh?model:NULL;
}

const DM1ModernItemImport *dm1_modern_floor_weapon_import(unsigned subtype)
{
    const WeaponModel *model=weapon_model(subtype);
    return model?&model->asset:NULL;
}

/* F0115:4922-4933 draws the front graphic at C2500 for all four cells.
 * The mesh is centred on the source rectangle, so scale it by the
 * projected pixel and mirror it about the same axis. */
int dm1_modern_fit_floor_weapon(Dm1ModernPrimitive *p,unsigned graphic,
    int zone,int width,int height,int mirrored)
{
    const WeaponModel *model=weapon_model(p->sourceItemSubtype);
    int i=weapon_index(p->sourceItemSubtype);
    if(!model||zone!=2500||!(p->width>0))return 0;
    int scan=i-FITTED;
    if(graphic!=(scan<0?weapon_fits[i].graphic:weapon_scans[scan].graphic)||
       width!=(int)(scan<0?weapon_fits[i].width:weapon_scans[scan].width)||
       height!=(int)(scan<0?weapon_fits[i].height:weapon_scans[scan].height))return 0;
    float pixel=p->width/(float)width;
    p->width=model->diameter*pixel;
    p->height=model->rise*pixel;
    p->sourceItemDisplayTilt=1;
    p->sourceItemMirror=(uint8_t)!!mirrored;
    return 1;
}
