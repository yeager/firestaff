/* Measure the Modern builders without requiring a GPU or game media.
 * Output one JSON object per C00..C26. These checks do not rate appearance. */
#include "csb_v22_actor_packet.h"
#include "csb_v22_bob_creature.h"
#include "csb_v22_creature_motion.h"
#include "csb_v22_shared_creature.h"
#include "csb_v22_tripo_golem.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Metrics {
    unsigned long long poses, triangles, solid_triangles, vertices, valid_uv;
    unsigned long long unit_normals, aligned_normals, uv_triangles, motion_samples;
    unsigned long long valid_motion, moved_motion;
} Metrics;

static int build(int type, int direction, int attack, float *out, int *count)
{
    size_t capacity = (size_t)CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8;
    if (type == 9) {
        *count = csb_v22_tripo_golem_vertex_count();
        return csb_v22_tripo_golem_build(direction, attack, out, capacity);
    }
    if (type == 12)
        return csb_v22_shared_skeleton_build(direction, attack, out, capacity, count);
    if (type == 5 || type == 10 || type == 18 || type == 19 || type == 25) {
        static CSB_V22_MummyMesh mesh;
        static CSB_V22_ActorPacket packet;
        static uint8_t rgba[CSB_V22_BOB_TEXTURE_BYTES];
        uint8_t palette[16][3];
        for (int i=0;i<16;++i)
            for (int c=0;c<3;++c) palette[i][c]=(uint8_t)(i*4);
        /* Geometry-only build. No claim about the active F31 palette. */
        if (!csb_v22_bob_creature_build(type,direction,attack,
                (const uint8_t (*)[3])palette,rgba,sizeof(rgba),
                NULL,0,0,0,&mesh) ||
            !csb_v22_actor_packet_from_mummy(&mesh,0,0,&packet)) return 0;
        *count=packet.vertex_count;
        for (int i=0;i<*count*8;++i) out[i]=packet.vertices[i];
        return 1;
    }
    return csb_v22_shared_creature_build(type,direction,attack,out,capacity,count);
}

static int finite_vertex(const float *v)
{
    for (int c=0;c<8;++c) if (!isfinite(v[c])) return 0;
    return 1;
}

static int normal_ok(const float *v)
{
    float length=sqrtf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]);
    return isfinite(length) && length>=0.85f && length<=1.15f;
}

static void measure_pose(Metrics *m, const float *v, int n)
{
    float lo[3]={v[0],v[1],v[2]}, hi[3]={v[0],v[1],v[2]};
    for (int i=0;i<n;++i) {
        const float *p=v+8*i;
        ++m->vertices;
        if (finite_vertex(p) && p[3]>=-0.00001f && p[3]<=1.00001f &&
            p[4]>=-0.00001f && p[4]<=1.00001f) ++m->valid_uv;
        if (normal_ok(p)) ++m->unit_normals;
        for(int c=0;c<3;++c) {
            lo[c]=fminf(lo[c],p[c]); hi[c]=fmaxf(hi[c],p[c]);
        }
    }
    int volume=1;
    for(int c=0;c<3;++c) volume &= hi[c]-lo[c]>0.0001f;
    ++m->poses;
    for (int i=0;i<n;i+=3) {
        const float *a=v+8*i,*b=a+8,*c=b+8;
        float u[3],w[3],cross[3];
        for(int k=0;k<3;++k) {u[k]=b[k]-a[k]; w[k]=c[k]-a[k];}
        cross[0]=u[1]*w[2]-u[2]*w[1];
        cross[1]=u[2]*w[0]-u[0]*w[2];
        cross[2]=u[0]*w[1]-u[1]*w[0];
        float area=sqrtf(cross[0]*cross[0]+cross[1]*cross[1]+cross[2]*cross[2]);
        ++m->triangles;
        if(volume && isfinite(area) && area>1e-10f) ++m->solid_triangles;
        float uv=(b[3]-a[3])*(c[4]-a[4])-(b[4]-a[4])*(c[3]-a[3]);
        if(isfinite(uv) && fabsf(uv)>1e-10f) ++m->uv_triangles;
        if(area>1e-10f && isfinite(area)) {
            float dot=0;
            for(int k=0;k<3;++k) dot+=cross[k]*(a[5+k]+b[5+k]+c[5+k])/3;
            /* Signed alignment also detects inverted winding. */
            if(dot/area>0.1f) ++m->aligned_normals;
        }
    }
}

static void measure_motion(Metrics *m, const float *bind, float *posed, int n,
                           int type, int dir)
{
    const float origin[3]={0,0,0};
    for(int state=0;state<3;++state) {
        ++m->motion_samples;
        int result=csb_v22_creature_motion_copy(posed,bind,(size_t)n,origin,
            type,dir,state,1.0f,3u);
        int valid=result==1, moved=0;
        if(valid) for(int i=0;i<n;++i) {
            const float *a=bind+8*i,*b=posed+8*i;
            if(!finite_vertex(b) || !normal_ok(b) || a[3]!=b[3] || a[4]!=b[4])
                valid=0;
            float dx=a[0]-b[0],dy=a[1]-b[1],dz=a[2]-b[2];
            if(dx*dx+dy*dy+dz*dz>1e-10f) moved=1;
        }
        if(valid) ++m->valid_motion;
        if(valid && moved) ++m->moved_motion;
    }
}

static int dump_pose(const char *directory, int type, int dir, int attack,
                     const float *vertices, int count)
{
    char path[4096];
    int length=snprintf(path,sizeof(path),"%s/C%02d-d%d-a%d.f32",
                        directory,type,dir,attack);
    if(length<0 || (size_t)length>=sizeof(path)) return 0;
    FILE *file=fopen(path,"wb");
    if(!file) return 0;
    size_t n=(size_t)count*8;
    int ok=fwrite(vertices,sizeof(float),n,file)==n;
    if(fclose(file)) ok=0;
    return ok;
}

int main(int argc, char **argv)
{
    const char *dump_directory=NULL;
    if(argc==3 && !strcmp(argv[1],"--dump-dir")) dump_directory=argv[2];
    else if(argc!=1) {
        fprintf(stderr,"usage: %s [--dump-dir existing-directory]\n",argv[0]);
        return 2;
    }
    const size_t floats=(size_t)CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8;
    float *vertices=malloc(floats*sizeof(float)), *posed=malloc(floats*sizeof(float));
    if(!vertices || !posed) {free(vertices); free(posed); return 1;}
    for(int type=0;type<27;++type) {
        Metrics m={0};
        for(int dir=0;dir<4;++dir) for(int attack=0;attack<2;++attack) {
            /* F0115 selects the Skeleton strike only in the front view. */
            if (type==12 && attack && dir!=2) continue;
            int n=0;
            if(!build(type,dir,attack,vertices,&n) || n<3 || n%3 ||
               n>CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES) {
                fprintf(stderr,"Cannot build C%02d direction %d attack %d\n",
                        type,dir,attack);
                free(vertices); free(posed); return 1;
            }
            if(dump_directory && !dump_pose(dump_directory,type,dir,attack,vertices,n)) {
                fprintf(stderr,"Cannot write C%02d direction %d attack %d\n",
                        type,dir,attack);
                free(vertices); free(posed); return 1;
            }
            measure_pose(&m,vertices,n);
            measure_motion(&m,vertices,posed,n,type,dir);
        }
        printf("{\"type\":%d,\"poses\":%llu,\"triangles\":%llu,"
            "\"solid_triangles\":%llu,\"vertices\":%llu,\"valid_uv\":%llu,"
            "\"unit_normals\":%llu,\"aligned_normals\":%llu,"
            "\"uv_triangles\":%llu,\"motion_samples\":%llu,"
            "\"valid_motion\":%llu,\"moved_motion\":%llu}\n",
            type,m.poses,m.triangles,m.solid_triangles,m.vertices,m.valid_uv,
            m.unit_normals,m.aligned_normals,m.uv_triangles,m.motion_samples,
            m.valid_motion,m.moved_motion);
    }
    free(vertices); free(posed);
    return 0;
}
