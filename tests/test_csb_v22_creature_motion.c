#include "csb_v22_creature_motion.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static void check_skeleton_dispatch(const float origin[3])
{
    enum { count = 22428 };
    static float bind[count*8], moved[count*8];
    /* Use different UV and normal values and put the same point on the
     * hilt and the sword hand. A shared elbow must move them together. */
    for (int i=0; i<count; ++i) {
        float *v=bind+i*8;
        v[0]=origin[0]+(i%31-15)*.01f;
        v[1]=origin[1]+(i%79)*.01f;
        v[2]=origin[2]+(i%41-20)*.01f;
        v[3]=0.37f;
        v[4]=0.81f;
        v[6]=1;
    }
    memcpy(bind+18264*8, bind+15726*8, 8*sizeof(float));
    assert(!csb_v22_creature_motion_copy(moved,bind,count-3,origin,12,2,0,1,7));
    assert(!memcmp(moved,bind,(count-3)*8*sizeof(float)));
    for (int dir=0; dir<4; ++dir) {
        assert(csb_v22_creature_motion_copy(moved,bind,count,origin,12,dir,1,0,7)==1);
        assert(!memcmp(moved,bind,sizeof bind));
        for (int state=0; state<3; ++state) {
            assert(csb_v22_creature_motion_copy(moved,bind,count,origin,12,dir,state,1,4)==1);
            assert(memcmp(moved+15726*8,bind+15726*8,3*sizeof(float)));
            assert(!memcmp(moved+18264*8,moved+15726*8,8*sizeof(float)));
            /* The resting pelvis remains pinned through the strike. */
            assert(!memcmp(moved+8664*8,bind+8664*8,702*8*sizeof(float)));
            for (int i=0; i<count; ++i) {
                const float *v=moved+8*i;
                assert(v[3]==bind[8*i+3] && v[4]==bind[8*i+4]);
                assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1)<.0001f);
            }
        }
    }
}

static void check_grey_lord_dispatch(const float origin[3])
{
    enum { count = 23274 };
    static float bind[count*8], idle[count*8], moved[count*8];
    for (int i=0; i<count; ++i) {
        float *v=bind+8*i;
        v[0]=origin[0]+0.3f;
        v[1]=origin[1]+0.8f;
        v[2]=origin[2]+0.1f;
        v[6]=1;
    }
    assert(csb_v22_creature_motion_copy(idle,bind,count,origin,26,2,0,1,16)==1);
    assert(memcmp(bind,idle,sizeof bind));
    for (int dir=0; dir<4; ++dir) {
        /* G670 only. Neither turning nor a strike bit changes the gesture. */
        assert(csb_v22_creature_motion_copy(moved,bind,count,origin,26,dir,2,1,16)==1);
        assert(!memcmp(moved,idle,sizeof idle));
    }
    assert(csb_v22_creature_motion_copy(moved,bind,count,origin,26,2,1,0,16)==1);
    assert(!memcmp(moved,bind,sizeof bind));
}

int main(void)
{
    const float origin[3]={10,2,-4};
    const float bind[24]={10,2,-4,0,0,0,1,0,
                          10,2.9f,-4,1,0,0,0,1,
                          10.4f,2.7f,-4,1,1,1,0,0};
    float a[24],b[24];
    check_skeleton_dispatch(origin);
    check_grey_lord_dispatch(origin);
    for (int type=0;type<27;++type) {
        int supported=csb_v22_creature_motion_supported(type);
        assert(supported==1);
        for (int dir=0;dir<4;++dir) for(int state=0;state<3;++state) {
            int result=(type==12 || type==22 || type==24 || type==26) ? 0 : supported;
            assert(csb_v22_creature_motion_copy(a,bind,3,origin,type,dir,state,1,7)==result);
            assert(csb_v22_creature_motion_copy(b,bind,3,origin,type,dir,state,1,7)==result);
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
    /* The authored dragon rig only accepts its exact expanded packet. */
    {
        static float dragon[22764*8], copy[22764*8];
        for (int i=0;i<22764;++i) {
            dragon[8*i+0]=origin[0]+(i%31)*.01f;
            dragon[8*i+1]=origin[1]+(i%97)*.01f;
            dragon[8*i+2]=origin[2]+(i%53)*.01f;
            dragon[8*i+6]=1;
        }
        for(int dir=0;dir<4;++dir) for(int state=0;state<3;++state) {
            assert(csb_v22_creature_motion_copy(copy,dragon,22764,origin,24,dir,state,1,7)==1);
            for(int i=0;i<22764;++i) {
                assert(copy[8*i+3]==dragon[8*i+3] && copy[8*i+4]==dragon[8*i+4]);
                assert(isfinite(copy[8*i+5]) && isfinite(copy[8*i+6]) && isfinite(copy[8*i+7]));
            }
        }
    }
    /* Zero locomotion is the bind pose for every procedural skeleton.
     * Rotated normals remain unit length and UVs remain unchanged above. */
    for(int type=0;type<27;++type) if(type!=12 && type!=22 && type!=24 && type!=26)
        for(int dir=0;dir<4;++dir) {
            assert(csb_v22_creature_motion_copy(a,bind,3,origin,type,dir,1,0,9)==1);
            for(int j=0;j<24;++j) assert(fabsf(a[j]-bind[j])<0.00002f);
        }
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
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,24,0,0,1.0f,0)==0);
    assert(!memcmp(a,bind,sizeof a));
    assert(csb_v22_creature_motion_copy(a,bind,3,origin,10,5,0,1.0f,0)==-1);
    memcpy(a,bind,sizeof a);
    for(int type=6;type<=7;++type) for(int dir=0;dir<4;++dir)
        for(int state=0;state<3;++state) {
            assert(csb_v22_creature_motion_copy(a,bind,3,origin,type,dir,state,1,7)==1);
            assert(!memcmp(a,bind,3*sizeof(float))); /* Ground anchor. */
            assert(memcmp(a+8,bind+8,3*sizeof(float))); /* Crown moves. */
        }
    memcpy(a,bind,sizeof a);
    assert(csb_v22_creature_motion(a,3,origin,10,4,0,1.0f,0)==-1);
    assert(!memcmp(a,bind,sizeof a));
    return 0;
}
