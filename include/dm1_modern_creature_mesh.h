#ifndef DM1_MODERN_CREATURE_MESH_H
#define DM1_MODERN_CREATURE_MESH_H
#include <stdint.h>

#define DM1_MODERN_CREATURE_TYPES 27
#define DM1_MODERN_CREATURE_MAX_VERTICES 4096u
#define DM1_MODERN_CREATURE_MAX_INDICES 16384u
#define DM1_MODERN_CREATURE_MATERIALS 4
/* The Ruster, Stone Golem, Skeleton, Couatl, Vexirk, Trolin, Animated
 * Armour, Red Dragon and both final Lords need extra triangles for
 * plates, feathers, faces and seams. Keep ordinary Bob models and item
 * imports within their original limits. All fit the CSB actor packet. */
#define DM1_MODERN_DETAILED_MAX_INDICES 24000u
static inline unsigned dm1_modern_creature_index_limit(int type){
    return type==5 || type==9 || type==12 || type==13 || type==14 || type==16 || type==18 || type==24 || type==25 || type==26 ? DM1_MODERN_DETAILED_MAX_INDICES : DM1_MODERN_CREATURE_MAX_INDICES;
}

/* G627 and G630 ambient visibility through the second cuff welt. */
extern const uint8_t dm1_modern_vexirk_visibility[2][3863];
/* Irradiance from the white G630 eyes on the 1,092 face vertices. */
extern const uint8_t dm1_modern_vexirk_eye_light[1092];
/* Separate G630 outer and inner ribbon contributions on the wool. */
extern const uint8_t dm1_modern_vexirk_arc_light[2][3863];

/* G631–634. The first Bob tube has 18 annuli, four rings each plus
 * the end ring. The lip shares the material but has its own surface. */
#define DM1_MODERN_WORM_RING 16u
#define DM1_MODERN_WORM_HIDE_VERTICES (73u * DM1_MODERN_WORM_RING)

/* G584–587. The first three Bob parts are the shield, plates and
 * brow. The second shell group runs from the legs to the venom bulb.
 * Keep the eyes, mouth and sting smooth. */
static inline int dm1_modern_scorpion_shell(int type,unsigned index){
    return type==0 && (index<611u || (index>=947u && index<2813u));
}

/* G600–602. Body, legs, eye sockets, tail and plates in
 * details/05-ruster.pipe. Leave the eyes, fork and mouthparts smooth. */
static inline int dm1_modern_ruster_chitin(int type,unsigned i){
    return type==5 && (i<2388u || (i>=2604u && i<2688u) ||
           (i>=3042u && i<3154u) || (i>=3202u && i<3490u) || i>=3514u);
}

/* G643–646. Only the cuirass, fauld and armet use the study's
 * eight-flute steel finish. The crest and equipment follow them. */
#define DM1_MODERN_ARMET_START (436u + 141u)
static inline int dm1_modern_fluted_plate(int type,unsigned index){
    return type==18 && index<DM1_MODERN_ARMET_START+278u;
}

/* The two leg assemblies follow both swords in the Bob scene. */
static inline int dm1_modern_armour_leg(int type,unsigned index){
    return type==18 && index>=3028u && index<3935u;
}

/* All three Bob leg pairs between the thorax and pale feet. */
static inline int dm1_modern_wasp_leg(int type,unsigned index){
    return type==17 && index>=1464u && index<2176u;
}

/* G639–642. The two compound eyes follow the Bob head. */
static inline int dm1_modern_wasp_eye(int type,unsigned index){
    return type==17 && index>=1061u && index<1061u+168u;
}

/* Paired Bob eye parts. Pupil overlays and spell arcs are excluded.
 * The baker checks these ranges against the named source parts. */
static inline int dm1_modern_has_creature_eyes(int type){
    return type==14||type==16||type==17||type==22||type==23||type==25||type==26;
}
static inline int dm1_modern_creature_eye(int type,unsigned index){
    switch(type){
    case 14:return index<84u;
    case 16:return index>=544u && index<628u;
    case 17:return dm1_modern_wasp_eye(type,index);
    case 22:return index>=1104u && index<1188u;
    case 23:return index>=2698u && index<2782u;
    case 25:return index>=1435u && index<1519u;
    case 26:return index>=1778u && index<1862u;
    default:return 0;
    }
}

typedef struct DM1ModernCreatureVertex {
    float x,y,z,nx,ny,nz,u,v,roughness;
    uint8_t material;
} DM1ModernCreatureVertex;
typedef struct DM1ModernCreatureMesh {
    unsigned vertexCount,indexCount;
    DM1ModernCreatureVertex vertices[DM1_MODERN_CREATURE_MAX_VERTICES];
    uint16_t indices[DM1_MODERN_DETAILED_MAX_INDICES];
    float shearX,shearZ; /* Imported corner normals follow the fitted pose. */
} DM1ModernCreatureMesh;
typedef struct DM1ModernCreatureMaterial {
    float baseColor[3],roughness,metallic,emissive[3];
} DM1ModernCreatureMaterial;

/* Static imported surfaces have independent corner indices. A UV seam
 * can reuse a position without mixing normals or atlas coordinates. */
typedef struct DM1ModernCreatureSurface {
    float u,v,roughness,metallic,baseColor[3],normal[3];
} DM1ModernCreatureSurface;
typedef struct DM1ModernCreatureImport {
    const DM1ModernCreatureMesh *rest;
    const DM1ModernCreatureMaterial *materials;
    const DM1ModernCreatureSurface *surfaces;
    const uint16_t *corners;
    unsigned materialCount,surfaceCount;
} DM1ModernCreatureImport;
const DM1ModernCreatureImport *dm1_modern_creature_import(int type);

/* Linear surface contrast for the reviewed Tripo models, 128 = unity. */
#define DM1_MODERN_CREATURE_ATLAS_SIZE 256
extern const uint8_t dm1_vexirk_face[128*128];
extern const uint8_t dm1_vexirk_palm[128*128];
extern const uint8_t dm1_modern_mummy_cloth[DM1_MODERN_CREATURE_ATLAS_SIZE *
                                             DM1_MODERN_CREATURE_ATLAS_SIZE];
extern const uint8_t dm1_modern_giggler_detail[DM1_MODERN_CREATURE_ATLAS_SIZE *
                                               DM1_MODERN_CREATURE_ATLAS_SIZE];
extern const uint8_t dm1_modern_wizard_iris[DM1_MODERN_CREATURE_ATLAS_SIZE *
                                            DM1_MODERN_CREATURE_ATLAS_SIZE];
extern const uint8_t dm1_modern_pain_rat_detail[DM1_MODERN_CREATURE_ATLAS_SIZE *
                                                DM1_MODERN_CREATURE_ATLAS_SIZE];

/* The Dragon's repeating hide detail uses the same neutral midpoint. */
#define DM1_MODERN_DRAGON_SCALE_SIZE 64
extern const uint8_t dm1_modern_dragon_scales[DM1_MODERN_DRAGON_SCALE_SIZE *
                                               DM1_MODERN_DRAGON_SCALE_SIZE];

/* Transfer the reviewed G603 vertex sample over the corresponding Bob slot. */
int dm1_modern_screamer_material(unsigned index,DM1ModernCreatureMaterial *out);

/* Optional Tripo samples for articulated Bob geometry. A zero value
 * keeps the original slot, 128 retains the original brightness. */
typedef struct DM1ModernCreatureFinish {
    uint8_t value, roughness, metallic;
} DM1ModernCreatureFinish;
const DM1ModernCreatureFinish *dm1_modern_creature_finish(int type, unsigned vertexCount);

/* PC34 creature IDs 0..26. Local coordinates are Y-up, +Z forward,
 * ground at Y=0, nominal height 1.8. Phase is in radians. All materials
 * contain linear RGB. A failed build leaves an empty mesh. */
int dm1_modern_creature_mesh_build(int type,float phase,DM1ModernCreatureMesh *out);
/* Attack is a source-driven normalized strike amount, clamped to 0..1.
 * Zero produces exactly the ordinary gait mesh. */
int dm1_modern_creature_mesh_build_pose(int type,float phase,float attack,
    DM1ModernCreatureMesh *out);
/* The coil spans 65 sections of 16 corners. Resolve the seam
 * before reducing the six-cell texture from 72 scales around each
 * section to 12, preserving detail at the size of the PC34 frame. */
#define DM1_MODERN_COUATL_COIL (65u*16u)
#define DM1_MODERN_COUATL_UV_GAIN (1.0f/6.0f)
/* G623 banks, G624 sweeps the wings back and G625 lifts them.
 * G626 is the separate attack pose on the same topology. */
typedef enum DM1CouatlForm {
    DM1_COUATL_FRONT, DM1_COUATL_PROFILE, DM1_COUATL_REAR
} DM1CouatlForm;
int dm1_modern_couatl_mesh(int form,float phase,DM1ModernCreatureMesh *out);
enum { DM1_GOLEM_FRONT, DM1_GOLEM_PROFILE, DM1_GOLEM_REAR };
int dm1_modern_golem_mesh(int form,float phase,DM1ModernCreatureMesh *out);
enum { DM1_SKELETON_FRONT, DM1_SKELETON_PROFILE, DM1_SKELETON_REAR };
int dm1_modern_skeleton_mesh(int form,float phase,DM1ModernCreatureMesh *out);
enum { DM1_TROLIN_FRONT, DM1_TROLIN_PROFILE, DM1_TROLIN_REAR };
int dm1_modern_trolin_mesh(int form,float phase,DM1ModernCreatureMesh *out);
enum { DM1_ARMOUR_FRONT, DM1_ARMOUR_PROFILE, DM1_ARMOUR_REAR };
int dm1_modern_armour_mesh(int form,float phase,DM1ModernCreatureMesh *out);
/* G648 keeps the sparks and G649 retains only the core. */
#define DM1_MATERIALIZER_CORE_VERTICES 162u
typedef enum DM1MaterializerForm {
    DM1_MATERIALIZER_FULL, DM1_MATERIALIZER_CORE, DM1_MATERIALIZER_SPARKS
} DM1MaterializerForm;
int dm1_modern_materializer_mesh(int form,float phase,DM1ModernCreatureMesh *out);
/* ReDMCSB DUNVIEW.C G0219:1646 and STARTUP2.C F0460:907-926.
 * Only G650 and its D3/D2 derivatives expose the charged coils. */
static inline int dm1_modern_materializer_cast(int graphic){
    return graphic==650 || graphic==892 || graphic==893;
}
int dm1_modern_creature_material(int type,int material,DM1ModernCreatureMaterial *out);
/* G594 or G595 and their PC34 derivatives. Return 0 for the
 * ordinary eye, 1 for the attack or -1 for an unrelated draw. */
int dm1_modern_wizard_eye_pose(int depthIndex,int graphicsId);
/* Presentation only. Return a mesh heading, or -1 on a conflicting
 * source profile. The F0147 group direction is never rewritten. */
int dm1_modern_creature_draw_facing(int type,int facing,int partyFacing,
    int depthIndex,int graphicsId,int mirrored);
const char *dm1_modern_creature_name(int type);
#endif
