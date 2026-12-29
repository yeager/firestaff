#include "../src/csb_gpu/csb_v22_shadow_cull.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t seed=1234567;
static float random_unit(void)
{
    seed=1664525u*seed+1013904223u;
    return (float)(seed>>8)*(1.0f/16777216.0f);
}

int main(void)
{
    int rejected=0, possible=0;
    /* A rejected receiver must contain no sample passing the shader's
     * per-point XZ test, including its penumbra margin. */
    for (int i=0;i<100000;++i) {
        float proxy[4]={8*random_unit()-4,8*random_unit()-4,
                        0.025f+0.275f*random_unit(),0};
        float light[3]={8*random_unit()-4,0.5f,8*random_unit()-4};
        float x=8*random_unit()-4,z=8*random_unit()-4;
        float rx=0.5f*random_unit(),rz=0.5f*random_unit();
        CSB_V22_ShadowReceiverBounds b={x-rx,x+rx,z-rz,z+rz};
        int may=csb_v22_shadow_may_reach_receiver(proxy,light,&b);
        rejected+=!may;
        for (int k=0;k<4;++k) {
            float px=k&1 ? b.min_x : b.max_x;
            float pz=k&2 ? b.min_z : b.max_z;
            float m=proxy[2]*1.65f;
            int hit=!(proxy[0]+m<fminf(light[0],px) ||
                      proxy[0]-m>fmaxf(light[0],px) ||
                      proxy[1]+m<fminf(light[2],pz) ||
                      proxy[1]-m>fmaxf(light[2],pz));
            possible+=hit;
            assert(!hit || may);
        }
    }
    /* A deterministic 8 by 4 formation with 16 alternating lights. */
    int total=0,retained=0;
    for (int a=0;a<32;++a) for (int j=0;j<32;++j) if (a!=j) {
        float x=(a%8-3.5f)*0.45f,z=-(a/8+1)*0.45f;
        float proxy[4]={(j%8-3.5f)*0.45f,-(j/8+1)*0.45f,0.16f,0};
        CSB_V22_ShadowReceiverBounds b={x-0.2f,x+0.2f,z-0.2f,z+0.2f};
        for (int l=0;l<16;++l) {
            float light[3]={(l%8-3.5f)*0.45f,0.5f,-(l/8)*0.9f};
            /* The renderer first applies the 1.5-unit light radius. */
            float dx=light[0]-proxy[0],dz=light[2]-proxy[1];
            float reach=1.501f+1.65f*proxy[2];
            if (dx*dx+dz*dz>reach*reach) continue;
            ++total;
            retained+=csb_v22_shadow_may_reach_receiver(proxy,light,&b);
        }
    }
    printf("Shadow cull: %d random rejects, %d point hits; "
           "formation %d/%d light-proxy candidates retained\n",
           rejected,possible,retained,total);
    assert(rejected>0 && possible>0 && retained<total);
    return 0;
}
