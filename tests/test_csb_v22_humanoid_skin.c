/* Exercise the consumer against actual Bob builder packets, including
 * independently mirrored and quarter-fitted source poses. */
#include "csb_v22_bob_creature.h"
#include "csb_v22_creature_motion.h"
#include "csb_v22_actor_packet.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fit_quarter(float *v, int n)
{
    float x0=v[0],x1=v[0],z0=v[2],z1=v[2];
    for (int i=1;i<n;++i) {
        float *p=v+8*i;
        x0=fminf(x0,p[0]); x1=fmaxf(x1,p[0]);
        z0=fminf(z0,p[2]); z1=fmaxf(z1,p[2]);
    }
    float mx=(x0+x1)*0.5f,mz=(z0+z1)*0.5f;
    float sx=fminf(1,0.48f/(x1-x0)),sz=fminf(1,0.48f/(z1-z0));
    for (int i=0;i<n;++i) {
        float *p=v+8*i;
        float nx=p[5]/sx,ny=p[6],nz=p[7]/sz;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        p[0]=(p[0]-mx)*sx; p[2]=(p[2]-mz)*sz;
        p[5]=nx/len; p[6]=ny/len; p[7]=nz/len;
    }
}

int main(void)
{
    CSB_V22_MummyMesh *mesh=malloc(sizeof(*mesh));
    CSB_V22_ActorPacket *packet=malloc(sizeof(*packet));
    float *saved=malloc(sizeof(packet->vertices)), *second=malloc(sizeof(packet->vertices));
    unsigned char *texture=malloc(CSB_V22_BOB_TEXTURE_BYTES);
    uint8_t palette[16][3]={{0}};
    const float origin[3]={1.25f,0.125f,-3.75f};
    assert(mesh && packet && saved && second && texture);
    int cases=0, moved=0, triangles=0;
    const int types[]={10,18,25};
    for (size_t t=0;t<sizeof(types)/sizeof(types[0]);++t)
    for (int dir=0;dir<4;++dir)
    for (int attack=0;attack<2;++attack)
    for (int mirror=0;mirror<2;++mirror)
    for (int fit=0;fit<=(types[t]==18);++fit) {
        int type=types[t];
        assert(csb_v22_bob_creature_build(type,dir,attack,palette,texture,
            CSB_V22_BOB_TEXTURE_BYTES,NULL,0,0,mirror,mesh));
        assert(csb_v22_actor_packet_from_mummy(mesh,0,0,packet));
        /* Bob can use distinct source indices for coincident corners.
         * The packet omits that second triangle by position, even when
         * the face is not an explicit repeated-index triangle. */
        int emitted=0;
        for (int q=0;q<mesh->quad_count;++q) {
            const CSB_V22_MummyMeshVertex *a=&mesh->quads[q].vertices[2];
            const CSB_V22_MummyMeshVertex *b=&mesh->quads[q].vertices[3];
            int triangle=a->x==b->x && a->y==b->y && a->z==b->z;
            emitted+=triangle ? 3 : 6;
            triangles+=triangle;
        }
        assert(packet->vertex_count==emitted);
        if (fit) fit_quarter(packet->vertices,packet->vertex_count);
        for (int i=0;i<packet->vertex_count;++i)
            for (int c=0;c<3;++c) packet->vertices[8*i+c]+=origin[c];
        size_t bytes=(size_t)packet->vertex_count*8*sizeof(float);
        memcpy(saved,packet->vertices,bytes);
        for (int state=0;state<3;++state) {
            /* Every curve advances on the tick between its first two
             * samples, including the slow idle and attack curves. */
            memcpy(packet->vertices,saved,bytes); memcpy(second,saved,bytes);
            assert(csb_v22_humanoid_skin(packet->vertices,packet->vertex_count,
                origin,type,dir,state,1,0)==1);
            assert(csb_v22_humanoid_skin(second,packet->vertex_count,
                origin,type,dir,state,1,1)==1);
            assert(memcmp(second,packet->vertices,bytes)!=0);
            uint32_t tick=state==0 ? 8u : state==1 ? 4u : 12u;
            memcpy(packet->vertices,saved,bytes); memcpy(second,saved,bytes);
            int result=csb_v22_humanoid_skin(packet->vertices,
                packet->vertex_count,origin,type,dir,state,1,tick);
            if (result!=1) {
                fprintf(stderr,"unmatched type=%d dir=%d attack=%d mirror=%d fit=%d state=%d count=%d result=%d\n",
                        type,dir,attack,mirror,fit,state,packet->vertex_count,result);
                return 1;
            }
            assert(csb_v22_humanoid_skin(second,packet->vertex_count,
                origin,type,dir,state,1,tick)==1);
            assert(!memcmp(second,packet->vertices,bytes));
            /* The public dispatcher must use the authored rig for the
             * actual Bob packet, including its mirror and quarter fit. */
            memcpy(second,saved,bytes);
            assert(csb_v22_creature_motion(second,packet->vertex_count,origin,
                type,dir,state,1,tick)==1);
            assert(!memcmp(second,packet->vertices,bytes));
            int before=moved;
            for (int i=0;i<packet->vertex_count;++i) {
                float *p=packet->vertices+8*i,*q=saved+8*i;
                assert(p[3]==q[3] && p[4]==q[4]);
                float norm=p[5]*p[5]+p[6]*p[6]+p[7]*p[7];
                assert(isfinite(norm) && fabsf(norm-1)<0.002f);
                if (fabsf(p[0]-q[0])+fabsf(p[1]-q[1])+fabsf(p[2]-q[2])>1e-5f) ++moved;
            }
            assert(moved>before);
            ++cases;
        }
        memcpy(packet->vertices,saved,bytes);
        assert(csb_v22_humanoid_skin(packet->vertices,packet->vertex_count-3,
            origin,type,dir,1,1,4)==0 && !memcmp(saved,packet->vertices,bytes));
        assert(csb_v22_humanoid_skin(packet->vertices,packet->vertex_count,
            origin,type,(dir+1)%4,1,1,4)==0 && !memcmp(saved,packet->vertices,bytes));
        packet->vertices[8*(packet->vertex_count-1)]+=0.01f;
        memcpy(second,packet->vertices,bytes);
        assert(csb_v22_humanoid_skin(packet->vertices,packet->vertex_count,
            origin,type,dir,1,1,4)==0 && !memcmp(second,packet->vertices,bytes));
        memcpy(packet->vertices,saved,bytes);
        packet->vertices[8*(packet->vertex_count-1)+5]=NAN;
        memcpy(second,packet->vertices,bytes);
        assert(csb_v22_humanoid_skin(packet->vertices,packet->vertex_count,
            origin,type,dir,1,1,4)==0 && !memcmp(second,packet->vertices,bytes));
        assert(csb_v22_humanoid_skin(packet->vertices,packet->vertex_count,
            origin,type,dir,1,NAN,4)==-1 && !memcmp(second,packet->vertices,bytes));
    }
    assert(moved>1000 && triangles>0);
    printf("CSB humanoid skin: %d source packet/state cases, %d moved corners\n",cases,moved);
    free(texture); free(second); free(saved); free(packet); free(mesh);
    return 0;
}
