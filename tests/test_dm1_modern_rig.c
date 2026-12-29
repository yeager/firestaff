#include "dm1_modern_rig_manifest.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #x); return 1; \
} } while (0)

static DM1ModernCreatureMesh base, changed;
static DM1SkinJoint joints[255];

int main(void)
{
    CHECK(!dm1_modern_rig_manifest(-1));
    CHECK(!dm1_modern_rig_manifest(27));
    for (int type=0; type<DM1_MODERN_CREATURE_TYPES; ++type) {
        const DM1RigManifest *rig=dm1_modern_rig_manifest(type);
        CHECK(rig && rig->jointCount>1 && rig->jointCount<=255);
        CHECK(dm1_modern_rig_joint(rig,"Root")==0);
        CHECK(dm1_modern_rig_joint(rig,"missing")==-1);
        CHECK(dm1_modern_rig_pose(type,0.6f,0.3f,joints,255)==rig->jointCount);
        CHECK(dm1_modern_creature_mesh_build_pose(type,0.6f,0.3f,&base));
        CHECK(base.vertexCount==rig->vertexCount);
        /* Force the complete inverse/corrective/skin path, even when the
         * controls are unchanged. Compare it with the source fast path. */
        const float phases[]={0,0.6f,1.5707963f,-1.5707963f};
        const float attacks[]={0,0.3f,1};
        for (unsigned p=0;p<4;++p) for (unsigned a=0;a<3;++a) {
            CHECK(dm1_modern_creature_mesh_build_pose(type,phases[p],attacks[a],&base));
            CHECK(dm1_modern_rig_pose(type,phases[p],attacks[a],joints,255)==rig->jointCount);
            changed=base;
            CHECK(dm1_modern_rig_correct(type,joints,joints,rig->jointCount,&changed));
            for (unsigned i=0;i<base.vertexCount;++i) {
                const DM1ModernCreatureVertex *x=base.vertices+i,*y=changed.vertices+i;
                CHECK(fabsf(x->x-y->x)<0.00002f && fabsf(x->y-y->y)<0.00002f &&
                       fabsf(x->z-y->z)<0.00002f);
                CHECK(fabsf(x->nx-y->nx)<0.00002f && fabsf(x->ny-y->ny)<0.00002f &&
                       fabsf(x->nz-y->nz)<0.00002f);
            }
        }
        CHECK(dm1_modern_rig_pose(type,0.6f,0.3f,joints,255)==rig->jointCount);
        CHECK(dm1_modern_creature_mesh_build_pose(type,0.6f,0.3f,&base));
        /* Select a non-root joint with some, but not all, of the mesh. */
        int selected=-1;
        for (unsigned j=1;j<rig->jointCount && selected<0;++j) {
            unsigned influenced=0;
            for (unsigned i=0;i<rig->vertexCount;++i) {
                const DM1SkinWeights *w=dm1_rig_weights_at(rig,i);
                CHECK(w && w->count && w->count<=4);
                for (unsigned k=0;k<w->count;++k)
                    if (w->joint[k]==j && w->weight[k]>0) {++influenced;break;}
            }
            if (influenced && influenced<rig->vertexCount) selected=(int)j;
        }
        CHECK(selected>=0);
        int named=dm1_modern_rig_joint(rig,rig->joints[selected].name);
        CHECK(named==selected);
        DM1RigOverride control={(unsigned)named,joints[named]};
        control.transform.translation[0]+=0.125f;
        CHECK(dm1_modern_rig_build_pose(type,0.6f,0.3f,&control,1,&changed));
        unsigned moved=0,still=0;
        for (unsigned i=0;i<base.vertexCount;++i) {
            const DM1SkinWeights *w=dm1_rig_weights_at(rig,i);
            float influence=0;
            for (unsigned k=0;k<w->count;++k)
                if (w->joint[k]==(unsigned)named) influence+=w->weight[k];
            const DM1ModernCreatureVertex *a=base.vertices+i,*b=changed.vertices+i;
            CHECK(fabsf((b->x-a->x)-0.125f*influence)<0.00002f);
            CHECK(fabsf(b->y-a->y)<0.00002f && fabsf(b->z-a->z)<0.00002f);
            if(influence>0) ++moved; else ++still;
        }
        CHECK(moved && still);
        CHECK(dm1_modern_rig_build_pose(type,0.6f,0.3f,NULL,0,&changed));
        CHECK(!memcmp(&base,&changed,sizeof(base)));
        CHECK(!dm1_modern_rig_pose(type,0,0,joints,0));
    }
    puts("27 shared DM1 rig controls verified");
    return 0;
}
