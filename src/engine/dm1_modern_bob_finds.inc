/* The shared Bob sources tools/csb_models/{ashes,bones,choker,lock_picks}.pipe
 * were exported by export_morningstar.py in source pixel units. Read the
 * existing arrays directly so DM1 cannot drift to a second copy of the art. */
typedef struct { float x,y,z; } SwordPoint;
#include "../csb_gpu/csb_v22_ashes_mesh.inc"
#include "../csb_gpu/csb_v22_bones_mesh.inc"
#include "../csb_gpu/csb_v22_choker_mesh.inc"
#include "../csb_gpu/csb_v22_lock_picks_mesh.inc"

typedef struct { unsigned char color,roughness; } FindBand;
/* csb_v22_gl_sword.c palette strips, resolved through the corresponding
 * PC34 LIGHT0 colors (VIDEODRV.C G9010). Only floor poses are shared. */
static const FindBand ashes_bands[]={{13,229},{2,242},{1,235},{12,248}};
static const FindBand bones_bands[]={{15,159},{13,169},{2,186},{1,202},{0,229}};
static const FindBand choker_bands[]={{0,161},{0,134},{14,48},{4,33},{15,81}};
static const FindBand lock_picks_bands[]={{5,163},{3,180},{5,146},{3,129},{15,55}};

static const DM1ModernItemImport *floor_find(
    DM1ModernCreatureMesh *m,const SwordPoint *points,unsigned count,
    DM1ModernCreatureSurface *surfaces,uint16_t *corners,unsigned faces,
    const FindBand *bands,unsigned bandCount,DM1ModernItemImport *out)
{
    static const DM1ModernCreatureMaterial base={{1,1,1},1,0,{0}};
    static const unsigned char rgb[16][3]={
        {0,0,0},{109,109,109},{146,146,146},{109,36,0},{0,219,219},{146,73,0},
        [12]={73,73,73},[13]={182,182,182},[14]={0,0,255},[15]={255,255,255}};
    float height=0;
    for(unsigned i=0;i<count;i++)height=fmaxf(height,points[i].y);
    if(!(height>0))return NULL;
    for(unsigned i=0;i<count;i++){
        SwordPoint p=points[i];
        m->vertices[i]=(DM1ModernCreatureVertex){p.x,p.y*1.8f/height,p.z,0,0,0,0,0,1,0};
    }
    /* Preserve all five face colors even though the actor material
     * table has only four slots. Both renderers read corner finishes. */
    for(unsigned i=0;i<faces;i++){
        unsigned band=corners[3*i];
        if(band>=bandCount)return NULL;
        DM1ModernCreatureVertex *v[3];
        for(unsigned j=0;j<3;j++){
            unsigned index=m->indices[3*i+j];
            if(index>=count)return NULL;
            v[j]=m->vertices+index;
            corners[3*i+j]=(uint16_t)i;
        }
        float x=v[1]->x-v[0]->x,y=v[1]->y-v[0]->y,z=v[1]->z-v[0]->z;
        float a=v[2]->x-v[0]->x,b=v[2]->y-v[0]->y,c=v[2]->z-v[0]->z;
        float nx=y*c-z*b,ny=z*a-x*c,nz=x*b-y*a;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(!(len>0))return NULL;
        nx/=len;ny/=len;nz/=len;
        for(unsigned j=0;j<3;j++){
            v[j]->nx+=nx;v[j]->ny+=ny;v[j]->nz+=nz;
        }
        FindBand f=bands[band];
        surfaces[i]=(DM1ModernCreatureSurface){0,0,f.roughness/255.0f,0,{0},{nx,ny,nz}};
        for(unsigned k=0;k<3;k++)
            surfaces[i].baseColor[k]=powf(rgb[f.color][k]/255.0f,2.2f);
    }
    for(unsigned i=0;i<count;i++){
        DM1ModernCreatureVertex *v=m->vertices+i;
        float len=sqrtf(v->nx*v->nx+v->ny*v->ny+v->nz*v->nz);
        if(!(len>0))return NULL;
        v->nx/=len;v->ny/=len;v->nz/=len;
    }
    m->vertexCount=count;m->indexCount=3*faces;
    DM1ModernItemImport asset={m,&base,surfaces,corners,1,faces};
    if(!dm1_modern_item_import_valid(&asset))return NULL;
    *out=asset;
    return out;
}

/* Each generated face array has its own anonymous C type. */
#define FLOOR_FIND(name) do { \
    static DM1ModernCreatureMesh mesh; \
    static DM1ModernItemImport asset; \
    static DM1ModernCreatureSurface surfaces[COUNT(name##_faces)]; \
    static uint16_t corners[3*COUNT(name##_faces)]; \
    _Static_assert(COUNT(name##_points)<=DM1_MODERN_CREATURE_MAX_VERTICES && \
        COUNT(corners)<=DM1_MODERN_CREATURE_MAX_INDICES,"Bob floor mesh capacity"); \
    if(asset.rest)return &asset; \
    for(unsigned i=0;i<COUNT(name##_faces);i++){ \
        mesh.indices[3*i]=name##_faces[i].a; \
        mesh.indices[3*i+1]=name##_faces[i].b; \
        mesh.indices[3*i+2]=name##_faces[i].c; \
        corners[3*i]=name##_faces[i].material; \
    } \
    return floor_find(&mesh,name##_points,COUNT(name##_points),surfaces,corners, \
        COUNT(name##_faces),name##_bands,COUNT(name##_bands),&asset); \
} while(0)

const DM1ModernItemImport *dm1_modern_bob_find(unsigned subtype)
{
    switch(subtype){
    case 4: FLOOR_FIND(ashes);
    case 5: case 52: FLOOR_FIND(bones);
    case 48: FLOOR_FIND(choker);
    case 49: FLOOR_FIND(lock_picks);
    default: return NULL;
    }
}
#undef FLOOR_FIND
