#include "csb_v22_creature_motion.h"
#include <assert.h>
#include <math.h>
#include <string.h>

int main(void)
{
    const float origin[3]={10,2,-4};
    const float bind[24]={10,2,-4,0,0,0,1,0,
                          10,2.9f,-4,1,0,0,0,1,
                          10.4f,2.7f,-4,1,1,1,0,0};
    float a[24],b[24];
    for (int type=0;type<27;++type) {
        int supported=csb_v22_creature_motion_supported(type);
        assert(supported==(type!=6 && type!=7 && type!=24));
        for (int dir=0;dir<4;++dir) for(int state=0;state<3;++state) {
            assert(csb_v22_creature_motion_copy(a,bind,3,origin,type,dir,state,1,7)==supported);
            assert(csb_v22_creature_motion_copy(b,bind,3,origin,type,dir,state,1,7)==supported);
            assert(!memcmp(a,b,sizeof a));
            for(int i=0;i<3;++i) {
                assert(a[8*i+3]==bind[8*i+3] && a[8*i+4]==bind[8*i+4]);
                float *q=a+8*i;
                assert(fabsf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]-1)<.0001f);
            }
        }
    }
    memcpy(a,bind,sizeof a); memcpy(b,bind,sizeof b);
    assert(csb_v22_creature_motion(a,3,origin,10,2,1,1,0)==1);
    assert(csb_v22_creature_motion(b,3,origin,10,2,1,1,1)==1);
    assert(memcmp(a,b,sizeof a)); /* Intermediate tick interpolates. */
    assert(!csb_v22_creature_motion_supported(-1));
    assert(!csb_v22_creature_motion_supported(27));

    for (int type=10;type<=18;type+=8) for (int dir=0;dir<4;++dir) {
        memcpy(a,bind,sizeof a); memcpy(b,bind,sizeof b);
        assert(csb_v22_creature_motion(a,3,origin,type,dir,1,1.0f,4)==1);
        assert(csb_v22_creature_motion(b,3,origin,type,dir,1,1.0f,4)==1);
        assert(!memcmp(a,b,sizeof a));
        assert(!memcmp(a,bind,3*sizeof(float)));
        assert(memcmp(a+8,bind+8,3*sizeof(float)));
        for(int i=0;i<3;++i) {
            float *q=a+8*i;
            assert(q[3]==bind[8*i+3] && q[4]==bind[8*i+4]);
            assert(fabsf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]-1)<0.0001f);
        }
        memcpy(b,bind,sizeof b);
        assert(csb_v22_creature_motion(b,3,origin,type,dir,1,1.0f,36)==1);
        assert(!memcmp(a,b,sizeof a));
    }
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,10,2,2,1.0f,8)==1);
    assert(!memcmp(bind,(float[]){10,2,-4},3*sizeof(float)));
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,6,0,0,1.0f,0)==0);
    assert(!memcmp(a,bind,sizeof a));
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,10,5,0,1.0f,0)==-1);
    memcpy(a,bind,sizeof a);
    assert(csb_v22_creature_motion(a,3,origin,6,0,0,1.0f,0)==0);
    assert(!memcmp(a,bind,sizeof a));
    assert(csb_v22_creature_motion(a,3,origin,10,4,0,1.0f,0)==-1);
    assert(!memcmp(a,bind,sizeof a));
    return 0;
}
