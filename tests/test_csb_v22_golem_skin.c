#include "csb_v22_tripo_golem.h"
#include "csb_v22_creature_motion.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const int n=csb_v22_tripo_golem_vertex_count();
    const size_t bytes=(size_t)n*8*sizeof(float);
    const float origin[3]={2.25f,0.125f,-3.5f};
    float *bind=malloc(bytes), *a=malloc(bytes), *b=malloc(bytes);
    uint16_t *indices=malloc((size_t)n*sizeof(*indices));
    uint16_t *reps=malloc((size_t)n*sizeof(*reps));
    assert(n==23997 && bind && a && b && indices && reps);
    assert(csb_v22_tripo_golem_index_map(indices,reps,n)>0);
    int cases=0, moved=0;
    for (int dir=0;dir<4;++dir) for (int attack=0;attack<2;++attack) {
        assert(csb_v22_tripo_golem_build(dir,attack,bind,(size_t)n*8));
        for (int i=0;i<n;++i) for (int c=0;c<3;++c) bind[8*i+c]+=origin[c];
        for (int state=0;state<3;++state) {
            uint32_t tick=state==0 ? 8u : state==1 ? 4u : 16u;
            memcpy(a,bind,bytes); memcpy(b,bind,bytes);
            assert(csb_v22_tripo_golem_skin(a,n,origin,dir,state,1,tick)==1);
            assert(csb_v22_tripo_golem_skin(b,n,origin,dir,state,1,tick)==1);
            assert(!memcmp(a,b,bytes));
            memcpy(b,bind,bytes);
            assert(csb_v22_creature_motion(b,n,origin,9,dir,state,1,tick)==1);
            assert(!memcmp(a,b,bytes));
            for (int i=0;i<n;++i) {
                const float *p=a+8*i, *q=bind+8*i;
                assert(p[3]==q[3] && p[4]==q[4]);
                float norm=p[5]*p[5]+p[6]*p[6]+p[7]*p[7];
                assert(isfinite(norm) && fabsf(norm-1)<0.002f);
                moved+=fabsf(p[0]-q[0])+fabsf(p[1]-q[1])+fabsf(p[2]-q[2])>1e-5f;
                /* The same source vertex at a UV seam remains coincident. */
                int j=reps[indices[i]];
                assert(!memcmp(p,a+8*j,3*sizeof(float)));
                assert(!memcmp(p+5,a+8*j+5,3*sizeof(float)));
            }
            ++cases;
        }
        memcpy(a,bind,bytes);
        assert(csb_v22_tripo_golem_skin(a,n,origin,dir,1,0,4)==1);
        assert(!memcmp(a,bind,bytes)); /* stationary gait is exactly neutral */
        assert(csb_v22_tripo_golem_skin(a,n,origin,dir,2,1,0)==1);
        assert(!memcmp(a,bind,bytes)); /* start of attack cycle */
        /* At ticks 16 and 48 the stride is neutral and idle is at
         * opposite extrema. Measure the fade in world space, allowing
         * for joint rotation arcs rather than a linear vertex blend. */
        for (unsigned t=16;t<=48;t+=32) {
            memcpy(b,bind,bytes);
            assert(csb_v22_tripo_golem_skin(b,n,origin,dir,0,0,t)==1);
            for (int age=1;age<6;++age) {
                memcpy(a,bind,bytes);
                float walk=(6-age)/6.0f;
                assert(csb_v22_creature_motion(a,n,origin,9,dir,1,walk,t)==1);
                double idle=0, error=0;
                for (int i=0;i<n;++i) for (int c=0;c<3;++c) {
                    int j=8*i+c;
                    double delta=b[j]-bind[j];
                    double residual=a[j]-bind[j]-(1-walk)*delta;
                    idle+=delta*delta;
                    error+=residual*residual;
                }
                assert(idle>0 && error<0.001*idle);
            }
        }
        /* At tick 12 both profiles contribute. Bound the bend away
         * from the chord between the two endpoint poses. */
        memcpy(a,bind,bytes);
        memcpy(b,bind,bytes);
        assert(csb_v22_tripo_golem_skin(a,n,origin,dir,1,1,12)==1);
        assert(csb_v22_tripo_golem_skin(b,n,origin,dir,0,0,12)==1);
        float *mid=malloc(bytes);
        assert(mid);
        memcpy(mid,bind,bytes);
        assert(csb_v22_tripo_golem_skin(mid,n,origin,dir,1,.5f,12)==1);
        double span=0, deviation=0;
        for (int i=0;i<n;++i) for (int c=0;c<3;++c) {
            int j=8*i+c;
            double delta=a[j]-b[j], offset=mid[j]-.5*(a[j]+b[j]);
            span+=delta*delta;
            deviation+=offset*offset;
        }
        assert(span>0 && deviation<.01*span);
        free(mid);
        memcpy(a,bind,bytes);
        a[8*(n-1)]+=0.01f; memcpy(b,a,bytes);
        assert(csb_v22_tripo_golem_skin(a,n,origin,dir,1,1,4)==0);
        assert(!memcmp(a,b,bytes));
        memcpy(a,bind,bytes); a[8*(n-1)+5]=NAN; memcpy(b,a,bytes);
        assert(csb_v22_tripo_golem_skin(a,n,origin,dir,1,1,4)==0);
        assert(!memcmp(a,b,bytes));
        assert(csb_v22_tripo_golem_skin(a,n-1,origin,dir,1,1,4)==0);
        assert(csb_v22_tripo_golem_skin(a,n,origin,dir,1,NAN,4)==-1);
        assert(!memcmp(a,b,bytes));
    }
    assert(moved>10000);
    {
        /* In the front view the two feet must swing in opposite directions.
         * The raised club must also move relative to the head on a strike. */
        const float zero[3]={0,0,0};
        assert(csb_v22_tripo_golem_build(2,0,bind,(size_t)n*8));
        memcpy(a,bind,bytes); memcpy(b,bind,bytes);
        assert(csb_v22_tripo_golem_skin(a,n,zero,2,1,1,4)==1);
        assert(csb_v22_tripo_golem_skin(b,n,zero,2,1,1,12)==1);
        float left=0,right=0; int nl=0,nr=0;
        for (int i=0;i<n;++i) {
            const float *p=bind+8*i;
            float dz=a[8*i+2]-b[8*i+2];
            if (p[1]<0.15f && p[0]>0.07f) { left+=dz; ++nl; }
            if (p[1]<0.15f && p[0]<-0.07f) { right+=dz; ++nr; }
        }
        assert(nl && nr && left/nl < -0.08f && right/nr > 0.08f);
        memcpy(a,bind,bytes);
        assert(csb_v22_tripo_golem_skin(a,n,zero,2,2,1,16)==1);
        float club=0,head=0; int nc=0,nh=0;
        for (int i=0;i<n;++i) {
            const float *p=bind+8*i;
            float dz=a[8*i+2]-p[2];
            if (p[0]<-0.18f && p[1]>0.8f && p[2]>-0.06f) { club+=dz; ++nc; }
            if (fabsf(p[0])<0.06f && p[1]>0.76f) { head+=dz; ++nh; }
        }
        assert(nc && nh && club/nc < -0.035f && head/nh > 0.015f);
    }
    printf("C09 skin: %d pose/state cases, %d moved corners\n",cases,moved);
    free(reps); free(indices); free(b); free(a); free(bind);
    return 0;
}
