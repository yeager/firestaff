#include "csb_v22_creature_motion.h"
#include <assert.h>
#include <math.h>
#include <string.h>

int main(void)
{
    const float origin[3]={10,2,-4};
    const float bind[24]={10,2,-4,0,1,0,0,0,
                          10,2.9f,-4,0,0,1,1,0,
                          10.4f,2.7f,-4,1,0,0,1,1};
    float a[24],b[24];
    for (int type=10;type<=18;type+=8) for (int dir=0;dir<4;++dir) {
        memcpy(a,bind,sizeof a); memcpy(b,bind,sizeof b);
        assert(csb_v22_creature_motion(a,3,origin,type,dir,1,1.0f,4)==1);
        assert(csb_v22_creature_motion(b,3,origin,type,dir,1,1.0f,4)==1);
        assert(!memcmp(a,b,sizeof a));
        assert(!memcmp(a,bind,3*sizeof(float)));
        assert(memcmp(a+8,bind+8,3*sizeof(float)));
        for(int i=0;i<3;++i) {
            float *q=a+8*i;
            assert(q[6]==bind[8*i+6] && q[7]==bind[8*i+7]);
            assert(fabsf(q[3]*q[3]+q[4]*q[4]+q[5]*q[5]-1)<0.0001f);
        }
        memcpy(b,bind,sizeof b);
        assert(csb_v22_creature_motion(b,3,origin,type,dir,1,1.0f,36)==1);
        assert(!memcmp(a,b,sizeof a));
    }
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,10,2,2,1.0f,8)==1);
    assert(!memcmp(bind,(float[]){10,2,-4},3*sizeof(float)));
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,5,0,0,1.0f,0)==0);
    assert(!memcmp(a,bind,sizeof a));
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,10,5,0,1.0f,0)==-1);
    memcpy(a,bind,sizeof a);
    assert(csb_v22_creature_motion(a,3,origin,5,0,0,1.0f,0)==0);
    assert(!memcmp(a,bind,sizeof a));
    assert(csb_v22_creature_motion(a,3,origin,10,4,0,1.0f,0)==-1);
    assert(!memcmp(a,bind,sizeof a));
    return 0;
}
