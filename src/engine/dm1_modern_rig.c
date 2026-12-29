#include "dm1_modern_rig_manifest.h"
#include <stdint.h>
#include <string.h>

#include "dm1_modern_rig_bindings.inc"
#include "dm1_modern_rig_poses.inc"

const DM1RigManifest *dm1_modern_rig_manifest(int type)
{
    if (type < 0 || type >= DM1_MODERN_CREATURE_TYPES) return NULL;
    return &dm1_rig_manifests[type];
}

int dm1_modern_rig_joint(const DM1RigManifest *rig,const char *name)
{
    if (!rig || !name) return -1;
    for (unsigned i=0; i<rig->jointCount; ++i)
        if (!strcmp(rig->joints[i].name,name)) return (int)i;
    return -1;
}

/* Blend the quaternion vector and translation from rest to a keyed pose.
 * Stored quaternions have positive scalar components. */
unsigned dm1_modern_rig_pose(int type,float phase,float attack,
    DM1SkinJoint *joints,unsigned capacity)
{
    const DM1RigManifest *rig=dm1_modern_rig_manifest(type);
    if (!rig || !joints || capacity<rig->jointCount ||
        !isfinite(phase) || !isfinite(attack) ||
        (unsigned)(dm1_rig_pose_offsets[type+1]-dm1_rig_pose_offsets[type])!=rig->jointCount) return 0;
    float gait=sinf(phase);
    float amount=fabsf(gait);
    attack=fminf(1.0f,fmaxf(0.0f,attack));
    for (unsigned i=0; i<rig->jointCount; ++i) {
        const DM1RigPoseKey *keys=dm1_rig_pose_keys[dm1_rig_pose_offsets[type]+i];
        const DM1RigPoseKey *g=keys+(gait<0 ? 0 : 1), *a=keys+2;
        float q[3]={
            (g->qx*amount*(1-attack)+a->qx*attack)/32767.0f,
            (g->qy*amount*(1-attack)+a->qy*attack)/32767.0f,
            (g->qz*amount*(1-attack)+a->qz*attack)/32767.0f
        };
        float sq=q[0]*q[0]+q[1]*q[1]+q[2]*q[2];
        if (sq>1.0f) {
            float scale=1.0f/sqrtf(sq);
            for (unsigned k=0;k<3;++k) q[k]*=scale;
            sq=1.0f;
        }
        float x=q[0],y=q[1],z=q[2],w=sqrtf(fmaxf(0.0f,1.0f-sq));
        float r[3][3]={
            {1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)},
            {2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)},
            {2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)}
        };
        float d[3]={
            (g->dx*amount*(1-attack)+a->dx*attack)/8192.0f,
            (g->dy*amount*(1-attack)+a->dy*attack)/8192.0f,
            (g->dz*amount*(1-attack)+a->dz*attack)/8192.0f
        };
        joints[i]=dm1_skin_joint_at_pivot(r,rig->joints[i].head,d);
    }
    return rig->jointCount;
}

int dm1_modern_rig_apply(int type,const DM1SkinJoint *joints,unsigned count,
    DM1ModernCreatureMesh *mesh)
{
    const DM1RigManifest *rig=dm1_modern_rig_manifest(type);
    if (!rig || !joints || !mesh || count!=rig->jointCount ||
        mesh->vertexCount!=rig->vertexCount) return 0;
    for (unsigned i=0; i<mesh->vertexCount; ++i) {
        const DM1SkinWeights *weights=dm1_rig_weights_at(rig,i);
        DM1ModernCreatureVertex *v=mesh->vertices+i;
        float p[3]={v->x,v->y,v->z},n[3]={v->nx,v->ny,v->nz};
        if (!dm1_skin_vertex(joints,count,weights,p,n,p,n)) return 0;
        v->x=p[0];v->y=p[1];v->z=p[2];
        v->nx=n[0];v->ny=n[1];v->nz=n[2];
    }
    return 1;
}

/* Invert the blended skin matrix. A corrective position is recovered in
 * bind space, then transformed with the replacement skin. */
static int inverse3(const float a[3][3],float b[3][3])
{
    float det=a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])
             -a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])
             +a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]);
    if (!isfinite(det) || fabsf(det)<0.00001f) return 0;
    float d=1.0f/det;
    b[0][0]=(a[1][1]*a[2][2]-a[1][2]*a[2][1])*d;
    b[0][1]=(a[0][2]*a[2][1]-a[0][1]*a[2][2])*d;
    b[0][2]=(a[0][1]*a[1][2]-a[0][2]*a[1][1])*d;
    b[1][0]=(a[1][2]*a[2][0]-a[1][0]*a[2][2])*d;
    b[1][1]=(a[0][0]*a[2][2]-a[0][2]*a[2][0])*d;
    b[1][2]=(a[0][2]*a[1][0]-a[0][0]*a[1][2])*d;
    b[2][0]=(a[1][0]*a[2][1]-a[1][1]*a[2][0])*d;
    b[2][1]=(a[0][1]*a[2][0]-a[0][0]*a[2][1])*d;
    b[2][2]=(a[0][0]*a[1][1]-a[0][1]*a[1][0])*d;
    return 1;
}

static int blended(const DM1SkinJoint *joints,unsigned count,
    const DM1SkinWeights *weights,float r[3][3],float t[3])
{
    if (!weights || !weights->count || weights->count>4) return 0;
    memset(r,0,9*sizeof(float)); memset(t,0,3*sizeof(float));
    for (unsigned i=0;i<weights->count;++i) {
        unsigned j=weights->joint[i]; float w=weights->weight[i];
        if (j>=count || !isfinite(w) || w<0) return 0;
        for (unsigned x=0;x<3;++x) {
            t[x]+=w*joints[j].translation[x];
            for (unsigned y=0;y<3;++y) r[x][y]+=w*joints[j].rotation[x][y];
        }
    }
    return 1;
}

static int correct_vertex(const DM1SkinWeights *weights,
    const DM1SkinJoint *baseline,const DM1SkinJoint *replacement,unsigned count,
    DM1ModernCreatureVertex *v,int write)
{
    float a[3][3],b[3][3],inv[3][3],ta[3],tb[3];
    if (!blended(baseline,count,weights,a,ta) ||
        !blended(replacement,count,weights,b,tb) || !inverse3(a,inv)) return 0;
    float p[3]={v->x-ta[0],v->y-ta[1],v->z-ta[2]};
    float n[3]={v->nx,v->ny,v->nz}, bp[3]={0},bn[3]={0};
    for (unsigned x=0;x<3;++x) for (unsigned y=0;y<3;++y) {
        bp[x]+=inv[x][y]*p[y]; bn[x]+=inv[x][y]*n[y];
    }
    float op[3]={tb[0],tb[1],tb[2]},on[3]={0};
    for (unsigned x=0;x<3;++x) for (unsigned y=0;y<3;++y) {
        op[x]+=b[x][y]*bp[y]; on[x]+=b[x][y]*bn[y];
    }
    float len=sqrtf(on[0]*on[0]+on[1]*on[1]+on[2]*on[2]);
    if (!isfinite(op[0]) || !isfinite(op[1]) || !isfinite(op[2]) ||
        !isfinite(len) || len<0.000001f) return 0;
    if (write) {
        v->x=op[0];v->y=op[1];v->z=op[2];
        v->nx=on[0]/len;v->ny=on[1]/len;v->nz=on[2]/len;
    }
    return 1;
}

int dm1_modern_rig_correct(int type,const DM1SkinJoint *baseline,
    const DM1SkinJoint *replacement,unsigned count,DM1ModernCreatureMesh *mesh)
{
    const DM1RigManifest *rig=dm1_modern_rig_manifest(type);
    if (!rig || !baseline || !replacement || !mesh ||
        count!=rig->jointCount || mesh->vertexCount!=rig->vertexCount) return 0;
    /* Validate first so a singular transform cannot leave a partial mesh. */
    for (unsigned i=0;i<mesh->vertexCount;++i)
        if (!correct_vertex(dm1_rig_weights_at(rig,i),baseline,replacement,count,
                            mesh->vertices+i,0)) return 0;
    for (unsigned i=0;i<mesh->vertexCount;++i)
        if (!correct_vertex(dm1_rig_weights_at(rig,i),baseline,replacement,count,
                            mesh->vertices+i,1)) return 0;
    return 1;
}

int dm1_modern_rig_build_pose(int type,float phase,float attack,
    const DM1RigOverride *overrides,unsigned overrideCount,DM1ModernCreatureMesh *out)
{
    const DM1RigManifest *rig=dm1_modern_rig_manifest(type);
    DM1SkinJoint baseline[255],replacement[255];
    if (!rig || !out || (overrideCount && !overrides)) return 0;
    for (unsigned i=0;i<overrideCount;++i)
        if (overrides[i].joint>=rig->jointCount) return 0;
    if (!dm1_modern_creature_mesh_build_pose(type,phase,attack,out)) return 0;
    if (!overrideCount) return 1;
    if (!dm1_modern_rig_pose(type,phase,attack,baseline,255)) return 0;
    memcpy(replacement,baseline,rig->jointCount*sizeof(*baseline));
    for (unsigned i=0;i<overrideCount;++i)
        replacement[overrides[i].joint]=overrides[i].transform;
    return dm1_modern_rig_correct(type,baseline,replacement,rig->jointCount,out);
}
