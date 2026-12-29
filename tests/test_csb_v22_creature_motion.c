#include "csb_v22_bob_creature.h"
#include "csb_v22_creature_motion.h"
#include "csb_v22_shared_creature.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static float separation(const float *a, const float *b)
{
    float x=a[0]-b[0], y=a[1]-b[1], z=a[2]-b[2];
    return sqrtf(x*x+y*y+z*z);
}

static void check_planted_lean(const float origin[3], int type)
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int dir=0;dir<4;++dir) for (int state=0;state<3;++state) {
        if (state==2 && dir!=2) continue;
        int n;
        assert(csb_v22_shared_creature_build(type,dir,state==2,bind,capacity,&n));
        for (int i=0;i<n;++i) {
            if (dir==1) {
                bind[8*i]*=-1;
                bind[8*i+5]*=-1;
            }
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        const int axis=(dir&1) ? 0 : 2;
        const int peak=state==1 ? 4 : 8;
        const float rows=type==4 ? 64 : ((dir&1) || state==2 ? 74 : 80);
        const float height=rows*.9f/82;
        const float base=type==4 ? 20 : .15f*rows;
        const float span=type==4 ? 14 : .19f*rows;
        for (int step=-2;step<=2;++step) {
            if (state!=1 && step>-2 && step<2) continue;
            float travel=fabsf((float)step)*.5f;
            int tick=step<0 ? 3*peak : peak;
            float reach=state==2 ? (step<0 ? 0 : .07f) :
                        (state==1 ? .05f*travel : .01f)*(step<0 ? -1 : 1);
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,type,dir,state,travel,tick)==1);
            if (!reach) assert(!memcmp(bind,moved,n*8*sizeof(float)));
            int fixed=0, upper=0, bent=0;
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                float row=(a[1]-origin[1])*82/.9f;
                if (row<base-.001f) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    ++fixed;
                } else if (row>base+span+.001f) {
                    assert(fabsf(b[axis]-a[axis]-(dir<2 ? -1 : 1)*height*reach)<1e-5f);
                    assert(!memcmp(a+5,b+5,3*sizeof(float)));
                    ++upper;
                } else if (fabsf(a[6]-b[6])>.001f) {
                    /* A transformed normal stays perpendicular to the bent
                     * tangent (ny, -n_axis) in the motion plane. */
                    float t=(row-base)/span;
                    float slope=(dir<2 ? -1 : 1)*reach*rows/span*6*t*(1-t);
                    assert(fabsf(b[5+axis]*(a[6]-slope*a[5+axis])-b[6]*a[5+axis])<1e-5f);
                    ++bent;
                }
                assert(a[2-axis]==b[2-axis] && a[1]==b[1]);
                assert(a[3]==b[3] && a[4]==b[4]);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
            }
            assert(fixed && upper && (!reach || bent));
        }
    }
}

static void check_rive(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int attack=0;attack<2;++attack) for (int dir=0;dir<4;++dir) {
        int n;
        assert(csb_v22_shared_creature_build(8,dir,attack,bind,capacity,&n));
        for (int i=0;i<n;++i)
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,8,dir,1,0,4)==1);
        assert(!memcmp(bind,moved,n*8*sizeof(float)));
        const float travel=dir&1 ? .5f : 1;
        for (int state=0;state<3;++state) {
            const unsigned peak=state==1 ? 4 : 8;
            const float amount=state==1 ? .045f*travel : state==2 ? .04f : .025f;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,8,dir,state,travel,2*peak)==1);
            assert(!memcmp(bind,moved,n*8*sizeof(float)));
            for (unsigned tick=peak;tick<=3*peak;tick+=2*peak) {
                assert(csb_v22_creature_motion_copy(moved,bind,n,origin,8,dir,state,travel,tick)==1);
                int left=0, right=0;
                for (int i=0;i<n;++i) {
                    const float *a=bind+8*i, *b=moved+8*i;
                    const float x=a[0]-origin[0], y=a[1]-origin[1];
                    assert(!memcmp(a+1,b+1,4*sizeof(float)));
                    assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
                    assert(fabsf(b[0]-origin[0])<=fabsf(x));
                    const float t=attack ? y/.99f : (y*82/.9f-1)/12;
                    assert(fabsf(a[0]-b[0]-x*amount*4*t*(1-t))<.00001f);
                    if (b[0]-a[0]>.001f) ++left;
                    if (a[0]-b[0]>.001f) ++right;
                }
                assert(left && right);
            }
        }
    }
}

static void check_flying_eye(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int attack=0;attack<2;++attack) for (int dir=0;dir<4;++dir) {
        int n;
        assert(csb_v22_shared_creature_build(3,dir,attack,bind,capacity,&n));
        for (int i=0;i<n;++i)
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,3,dir,1,0,4)==1);
        assert(!memcmp(bind,moved,n*8*sizeof(float)));
        const float travel=dir&1 ? .5f : 1;
        for (int state=0;state<3;++state) for (int sign=-1;sign<=1;sign+=2) {
            const unsigned tick=(state==1 ? 4 : 8)*(sign>0 ? 1 : 3);
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,3,dir,state,travel,tick)==1);
            int left=0, right=0;
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                float x=a[0]-origin[0], y=a[1]-origin[1];
                if (y<=.415f || fabsf(x)<=.235f) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    continue;
                }
                assert(a[0]==b[0] && a[2]==b[2] && a[3]==b[3] && a[4]==b[4]);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
                float rise=sign*(b[1]-a[1]);
                float peak=state==1 ? .022f*travel : state==2 ? .012f : .009f;
                assert(rise>=0 && rise<=peak+.00001f);
                if (fabsf(x)>.31f && y>.565f) assert(fabsf(rise-peak)<.00001f);
                if (rise>.001f) {
                    if (x<0) ++left;
                    else ++right;
                }
            }
            assert(left && right);
        }
    }
}

static void check_giggler(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int dir=0;dir<4;++dir) {
        int n;
        assert(csb_v22_shared_creature_build(2,dir,0,bind,capacity,&n));
        float height=0;
        for (int i=0;i<n;++i) {
            height=fmaxf(height,bind[8*i+1]);
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        const int axis=(dir&1) ? 0 : 2;
        for (int state=0;state<=1;++state) {
            int peak=state ? 4 : 8;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,2,dir,state,1,0)==1);
            assert(!memcmp(bind,moved,n*8*sizeof(float)));
            for (int j=-2;j<=2;++j) {
                if (!state && j>-2 && j<2) continue;
                float weight=fabsf((float)j)*.5f;
                assert(csb_v22_creature_motion_copy(moved,bind,n,origin,2,dir,state,
                                                    weight,j<0 ? 3*peak : peak)==1);
                if (!j) assert(!memcmp(bind,moved,n*8*sizeof(float)));
                float shift=(state ? .045f : .012f)*weight*height;
                if ((dir<2)!=(j<0)) shift=-shift;
                int planted=0, rigid=0, bent=0;
                for (int i=0;i<n;++i) {
                    const float *a=bind+8*i, *b=moved+8*i;
                    float h=(a[1]-origin[1])/height;
                    if (h<.333f) {
                        assert(!memcmp(a,b,8*sizeof(float)));
                        ++planted;
                    } else if (h>.584f) {
                        assert(fabsf(b[axis]-a[axis]-shift)<1e-5f);
                        assert(!memcmp(a+5,b+5,3*sizeof(float)));
                        ++rigid;
                    } else if (fabsf(a[6]-b[6])>.001f) ++bent;
                    assert(a[2-axis]==b[2-axis] && a[1]==b[1]);
                    assert(a[3]==b[3] && a[4]==b[4]);
                    assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
                }
                assert(planted && rigid && (!j || bent));
            }
        }
    }
}

static void check_worm(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int dir=0;dir<4;++dir) for (int state=0;state<3;++state) {
        if (state==2 && dir!=2) continue;
        int n;
        assert(csb_v22_shared_creature_build(15,dir,state==2,bind,capacity,&n));
        float height=0;
        for (int i=0;i<n;++i) {
            height=fmaxf(height,bind[8*i+1]);
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        int peak=state==1 ? 4 : 8;
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,15,dir,state,1,0)==1);
        assert(!memcmp(bind,moved,n*8*sizeof(float)));
        if (state==1) {
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,15,dir,state,0,peak)==1);
            assert(!memcmp(bind,moved,n*8*sizeof(float)));
        }
        for (int sign=-1;sign<=1;sign+=2) {
            int fixed=0, tip=0, bend=0, teeth=0;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,15,dir,state,1,
                                                sign>0 ? peak : 3*peak)==1);
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                float h=(a[1]-origin[1])/height;
                int tooth=a[3]>=.75f;
                teeth+=tooth;
                if ((tooth && dir!=0) || h<(dir==0 ? .11f : .54f)) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    ++fixed;
                }
                if ((tooth && dir==0) || h>(dir==0 ? .43f : .91f)) {
                    float lateral=(dir&1) ? a[2]-b[2] : b[0]-a[0];
                    if (dir==0 || dir==3) lateral=-lateral;
                    float amount=state==1 ? .055f : state==2 ? .03f : .018f;
                    assert(fabsf(sign*lateral-amount*height)<.00001f);
                    assert(a[(dir&1) ? 0 : 2]==b[(dir&1) ? 0 : 2]);
                    assert(!memcmp(a+5,b+5,3*sizeof(float)));
                    ++tip;
                }
                if (fabsf(a[6]-b[6])>.001f) ++bend;
                assert(a[1]==b[1] && a[3]==b[3] && a[4]==b[4]);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
            }
            assert(fixed && tip && bend && teeth);
        }
    }
}

static void check_water(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int state=0;state<3;++state) for (int dir=0;dir<4;++dir) {
        int n;
        assert(csb_v22_shared_creature_build(20,dir,state==2,bind,capacity,&n));
        float height=0;
        for (int i=0;i<n;++i) {
            height=fmaxf(height,bind[8*i+1]);
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        int peak=state==1 ? 4 : 8;
        if (state==1) {
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,20,dir,state,0,peak)==1);
            assert(!memcmp(bind,moved,n*8*sizeof(float)));
        }
        for (int sign=-1;sign<=1;sign+=2) {
            int fixed=0, rising=0;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,20,dir,state,1,
                                                sign>0 ? peak : 3*peak)==1);
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                if (a[1]-origin[1]<.099f*height) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    ++fixed;
                }
                if (a[1]-origin[1]>.8f*height) {
                    assert(sign*(b[1]-a[1])>.01f*height);
                    float r=hypotf(a[0]-origin[0],a[2]-origin[2]);
                    if (r>.01f) assert(sign*(r-hypotf(b[0]-origin[0],b[2]-origin[2]))>0);
                    ++rising;
                }
                assert(a[3]==b[3] && a[4]==b[4]);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
            }
            assert(fixed && rising);
        }
    }
}

static void check_scorpion_walk(const float origin[3])
{
    enum { count=16332 };
    static float bind[count*8], moved[count*8];
    const int edge[]={0,5358,6396,7440,8478,9522,count};
    const int group[]={0,-1,1,1,-1,0};
    for (int dir=0;dir<4;++dir) {
        int n;
        assert(csb_v22_shared_creature_build(0,dir,0,bind,count*8,&n));
        assert(n==count);
        float height=0;
        for (int i=0;i<n;++i) {
            height=fmaxf(height,bind[8*i+1]);
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,0,dir,1,0,4)==1);
        assert(!memcmp(bind,moved,sizeof bind));
        for (int sign=-1;sign<=1;sign+=2) {
            float speed=sign>0 ? 1.f : .5f;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,0,dir,1,
                                                speed,sign>0 ? 4 : 12)==1);
            for (int g=0;g<6;++g) for (int i=edge[g];i<edge[g+1];++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                if (group[g]!=sign) assert(!memcmp(a,b,8*sizeof(float)));
                else {
                    assert(fabsf(b[1]-a[1]-.02f*height*speed)<1e-6f);
                    assert(a[0]==b[0] && !memcmp(a+2,b+2,6*sizeof(float)));
                }
            }
        }
    }
}

static void check_rockpile_motion(const float origin[3])
{
    enum { count=15600 };
    static float bind[count*8], moved[count*8];
    for (int dir=0; dir<4; ++dir) for (int state=0; state<3; ++state) {
        int n;
        assert(csb_v22_shared_creature_build(7,dir,state==2,bind,count*8,&n));
        assert(n==count);
        for (int i=0; i<n; ++i)
            for (int k=0; k<3; ++k) bind[8*i+k]+=origin[k];
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,7,dir,1,0,4)==1);
        assert(!memcmp(bind,moved,sizeof bind));
        for (int phase=0; phase<2; ++phase) {
            int tick=(phase ? 3 : 1)*(state==1 ? 4 : 8);
            int axis=dir%2 ? 0 : 2;
            float sign=(dir==1 || dir==2) ? 1 : -1;
            if (phase && state!=2) sign=-sign;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,7,dir,state,1,tick)==1);
            float advance=moved[8*12828+axis]-bind[8*12828+axis];
            assert(sign*advance>.0001f);
            for (int i=0; i<n; ++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                if (i>=12588) {
                    for (int k=0; k<8; ++k)
                        assert(fabsf(b[k]-a[k]-(k==axis ? advance : 0))<.000001f);
                } else if ((i>=8052 && i<9876) || (i>=10212 && i<10548) ||
                           (i>=11520 && i<11724)) {
                    assert(a[3]==b[3] && a[4]==b[4]);
                    assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
                    assert(fabsf(separation(a,bind+8*9300)-
                                 separation(b,moved+8*9300))<.00001f);
                    if (i==9300) assert(sign*(b[axis]-a[axis])>.0001f);
                } else assert(!memcmp(a,b,8*sizeof(float)));
            }
        }
    }
}

static void check_screamer_motion(const float origin[3])
{
    enum { capacity=32768 };
    static float bind[capacity*8], moved[capacity*8];
    for (int dir=0; dir<4; ++dir) for (int state=0; state<3; ++state) {
        int n;
        float height=0;
        assert(csb_v22_shared_creature_build(6,dir,state==2,bind,capacity*8,&n));
        for (int i=0; i<n; ++i) {
            height=fmaxf(height,bind[8*i+1]);
            for (int k=0; k<3; ++k) bind[8*i+k]+=origin[k];
        }
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,6,dir,1,0,4)==1);
        assert(!memcmp(bind,moved,n*8*sizeof(float)));
        for (int phase=0; phase<2; ++phase) {
            int tick=(phase ? 3 : 1)*(state==1 ? 4 : 8);
            int roots=0, trunk=0, crown=-1, pairs=0;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,6,dir,state,1,tick)==1);
            for (int i=0; i<n; ++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                float h=(a[1]-origin[1])/height;
                assert(a[3]==b[3] && a[4]==b[4]);
                if (h<=.32f) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    if (h>.1f) ++roots;
                    continue;
                }
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
                if (h>.40f && h<.50f && separation(a,b)>.00001f) ++trunk;
                if (h<.60f) continue;
                int axis=dir%2 ? 0 : 2;
                float sign=(dir==1 || dir==2) ? 1 : -1;
                if (phase && state!=2) sign=-sign;
                assert(sign*(b[axis]-a[axis])>.001f*height);
                if (crown<0) crown=i;
                else if (separation(a,bind+8*crown)>.25f*height) {
                    assert(fabsf(separation(a,bind+8*crown)-
                                 separation(b,moved+8*crown))<.00001f);
                    ++pairs;
                }
            }
            assert(roots && trunk && pairs);
        }
    }
}

static void check_vexirk_dispatch(const float origin[3])
{
    static float bind[24258*8], moved[24258*8];
    for (int pose=0; pose<6; ++pose) for (int state=0; state<3; ++state) {
        int n, cast=pose>=4, dir=cast ? 2 : pose;
        assert(csb_v22_shared_creature_build(14,dir,cast,bind,24258*8,&n));
        assert(n==(cast ? 24258 : 23994));
        if (pose==5) csb_v22_vexirk_fit_cast(bind,n);
        for (int i=0; i<n; ++i)
            for (int k=0; k<3; ++k) bind[i*8+k]+=origin[k];
        assert(!csb_v22_creature_motion_copy(moved,bind,n-3,origin,14,dir,state,1,4));
        assert(!memcmp(moved,bind,(n-3)*8*sizeof(float)));
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,14,dir,state,0,
                                            state==1 ? 4 : 0)==1);
        assert(!memcmp(moved,bind,n*8*sizeof(float)));
        for (int tick=4; tick<=28; tick+=8) {
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,14,dir,state,1,tick)==1);
            assert(memcmp(moved,bind,3*sizeof(float)));
            int pinned=0;
            for (int i=0; i<n; ++i) {
                const float *a=bind+i*8, *b=moved+i*8;
                assert(a[3]==b[3] && a[4]==b[4]);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
                assert(separation(a,b)<.05f);
                if (a[1]<origin[1]+.04f) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    ++pinned;
                }
                /* Both hands and all replacement sparks move rigidly. */
                if (cast && (i>=22938 || (i>=16518 && i<20610)))
                    assert(fabsf(separation(a,bind+16518*8)-
                                 separation(b,moved+16518*8))<.00001f);
            }
            assert(pinned);
        }
    }
}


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

static void check_oitu(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    for (int dir=0;dir<4;++dir) for (int state=0;state<3;++state) {
        int n;
        assert(csb_v22_shared_creature_build(21,dir,state==2,bind,capacity,&n));
        for (int i=0;i<n;++i) {
            if (dir==1) {
                bind[8*i]*=-1;
                bind[8*i+5]*=-1;
            }
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        const int axis=(dir&1) ? 0 : 2, side=2-axis;
        const int strike=state==2 && dir==2;
        for (int step=-2;step<=2;++step) {
            const float weight=fabsf((float)step)*.5f;
            const int tick=(step<0 ? 3 : 1)*(state==1 ? 4 : 8);
            const float rows=strike ? (step<0 ? 0 : 4) :
                (state==1 ? 2*weight : .5f)*(step<0 ? -1 : 1);
            const float shift=(dir<2 ? -1 : 1)*rows*.9f/82;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,21,dir,state,weight,tick)==1);
            if (!shift) assert(!memcmp(bind,moved,n*8*sizeof(float)));
            int feet=0, needle=0, bent=0;
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                const float x=a[side]-origin[side];
                assert(a[side]==b[side] && a[1]==b[1] && a[3]==b[3] && a[4]==b[4]);
                assert(fabsf(b[axis]-origin[axis])<.49f);
                if ((int)(4*a[3])==1) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    ++feet;
                }
                if (fabsf(x)<.27f) {
                    assert(fabsf(b[axis]-a[axis]-shift)<1e-6f);
                    assert(!memcmp(a+5,b+5,3*sizeof(float)));
                    needle+=fabsf(x)<.02f && a[1]-origin[1]<.18f && a[2]-origin[2]>.30f;
                } else if (fabsf(b[side+5]-a[side+5])>.001f) {
                    float t=(fabsf(x)-.27f)/.075f;
                    float slope=-copysignf(1,x)*shift*6*t*(1-t)/.075f;
                    assert(fabsf(b[5+axis]*(a[5+side]-slope*a[5+axis])-b[5+side]*a[5+axis])<1e-5f);
                    ++bent;
                }
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<.0001f);
            }
            assert(feet && (!strike || needle) && (!shift || bent));
        }
    }
}

static void check_muncher(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    const float row=.9f/82;
    for (int dir=0;dir<4;++dir) for (int state=0;state<3;++state) {
        int n;
        assert(csb_v22_shared_creature_build(17,dir,state==2,bind,capacity,&n));
        for (int i=0;i<n;++i) {
            if (dir==1) {
                bind[8*i]*=-1;
                bind[8*i+5]*=-1;
            }
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        }
        /* Tick one is halfway to the first travel sample, or a quarter
         * of the way there for idle and attack. */
        const int bite=state==2 && dir==2;
        const float phase=.70710678f/(state==1 ? 2 : 4);
        const float delta=bite ? 1.5f*row*(1+phase) :
                               row*phase*(state==1 ? 1 : .5f);
        const int axis=bite ? 2 : 1;
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,17,dir,state,1,1)==1);
        assert(fabsf(moved[axis]-bind[axis]-delta)<1e-6f);
        for (int step=-2;step<=2;++step) {
            const float weight=fabsf((float)step)*.5f;
            const int tick=(step<0 ? 3 : 1)*(state==1 ? 4 : 8);
            const float lift=bite ? 0 : (step<0 ? -row : row)*(state==1 ? weight : .5f);
            const float reach=bite && step>=0 ? 3*row : 0;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,17,dir,state,weight,tick)==1);
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                assert(a[0]==b[0] && b[1]>=origin[1]-1e-6f);
                assert(fabsf(b[1]-a[1]-lift)<1e-6f);
                assert(fabsf(b[2]-a[2]-reach)<1e-6f);
                assert(!memcmp(a+3,b+3,5*sizeof(float)));
            }
        }
    }
}

static void check_couatl_blend(void)
{
    const float origin[3]={0};
    /* Unit radius and height. Sample both smoothstep midpoints and
     * the body between them, with parallel normals at different scales. */
    const float bind[]={
        0,1,1,0,0,0,1,0,
        .25f,.5f,-.5f,0,0,0,1e-30f,0,
        .25f,.5f,-.16f,0,0,0,1,0,
        .25f,.5f,.25f,0,0,0,1e30f,0
    };
    float moved[4*8];
    assert(csb_v22_creature_motion_copy(moved,bind,4,origin,13,2,1,1,4)==1);
    /* Equal blends of two pitch rotations point halfway between them. */
    const float pitch[]={.09f,(-.06f+.035f)*.5f,.035f,(.035f+.09f)*.5f};
    for(int i=0;i<4;++i) {
        const float expected[]={0,cosf(pitch[i]),sinf(pitch[i])};
        /* Pitch preserves lateral position when weights sum to one. */
        assert(fabsf(moved[8*i]-bind[8*i])<1e-7f);
        assert(separation(moved+8*i+5,expected)<1e-6f);
    }
}

static void check_zytaz(const float origin[3])
{
    static CSB_V22_MummyMesh mesh;
    static uint8_t atlas[CSB_V22_BOB_TEXTURE_BYTES], source[64*83*4];
    static const uint8_t palette[16][3]={{0}};
    static float bind[CSB_V22_MUMMY_MESH_MAX_QUADS*4*8], moved[sizeof bind/sizeof(float)];
    const float row=.9f/82;
    for (int dir=1;dir<=3;++dir) for (int state=0;state<3;++state) {
        int strike=state==2 && dir==2;
        assert(csb_v22_bob_creature_build(19,dir,strike,palette,atlas,sizeof atlas,
                                          source,dir==2 ? 64 : 61,83,dir==1,&mesh));
        int n=0;
        for (int f=0;f<mesh.quad_count;++f) for (int k=0;k<4;++k) {
            const CSB_V22_MummyMeshQuad *face=&mesh.quads[f];
            const CSB_V22_MummyMeshVertex *v=&face->vertices[k];
            float *a=bind+8*n++;
            a[0]=origin[0]+v->x;
            a[1]=origin[1]+v->y;
            a[2]=origin[2]+v->z;
            a[3]=v->u;
            a[4]=v->v;
            memcpy(a+5,face->corner_normals[k],3*sizeof(float));
        }
        int peak=state==1 ? 4 : 8;
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,19,dir,state,
                                            .5f,peak)==1);
        int rigid=0, folds=0;
        for (int i=0;i<n;++i) {
            const float *a=bind+8*i, *b=moved+8*i;
            float lift=strike ? 2 : state==1 ? .75f : 1;
            float reach=strike ? 4 : state==1 ? 1 : 0;
            float lag=strike ? 3 : state==1 ? 1.5f : 1;
            float t=(a[1]-origin[1])/(24*row);
            assert(a[0]==b[0] && a[3]==b[3] && a[4]==b[4]);
            assert(fabsf(b[1]-a[1]-row*lift)<1e-6f);
            if (t>=1) {
                assert(!memcmp(a+5,b+5,3*sizeof(float)));
                ++rigid;
            } else {
                reach-=lag*(1-t*t*(3-2*t));
                float ny=b[6]+lag*t*(1-t)*b[7]/4;
                assert(fabsf(ny*a[7]-a[6]*b[7])<1e-5f);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<1e-5f);
                ++folds;
            }
            assert(fabsf(b[2]-a[2]-row*reach)<1e-6f);
        }
        assert(rigid && folds);
        if (strike) {
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,19,dir,state,
                                                1,24)==1);
            assert(!memcmp(bind,moved,n*8*sizeof(float)));
        }
    }
}

static void check_slime_devil(const float origin[3])
{
    enum { capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8 };
    static float bind[capacity], moved[capacity];
    const float row=.9f/82;
    for (int dir=0;dir<4;++dir) for (int state=0;state<3;++state) {
        int n;
        assert(csb_v22_shared_creature_build(1,dir,state==2,bind,capacity,&n));
        for (int i=0;i<n;++i)
            for (int k=0;k<3;++k) bind[8*i+k]+=origin[k];
        int peak=state==1 ? 4 : 8;
        assert(csb_v22_creature_motion_copy(moved,bind,n,origin,1,dir,state,
                                            0,3*peak)==1);
        if (state) assert(!memcmp(bind,moved,n*8*sizeof(float)));
        for (int sign=-1;sign<=1;sign+=2) {
            if (state==2 && sign<0) continue;
            int tick=sign<0 ? 3*peak : peak;
            float dz=state==2 ? 4 : state==1 ? sign : .5f*sign;
            float dy=state==2 ? -1.5f : state==1 ? -.5f : .75f*sign;
            assert(csb_v22_creature_motion_copy(moved,bind,n,origin,1,dir,state,
                                                .5f,tick)==1);
            int planted=0, flexed=0, crown=0;
            for (int i=0;i<n;++i) {
                const float *a=bind+8*i, *b=moved+8*i;
                float y=(a[1]-origin[1])/row;
                assert(a[0]==b[0] && a[3]==b[3] && a[4]==b[4]);
                if (y<=10) {
                    assert(!memcmp(a,b,8*sizeof(float)));
                    ++planted;
                    continue;
                }
                float t=fminf(1,(y-10)/16);
                float w=t*t*(3-2*t);
                assert(fabsf(b[1]-a[1]-dy*row*w)<1e-6f);
                assert(fabsf(b[2]-a[2]-dz*row*w)<1e-6f);
                if (y>=26) {
                    assert(!memcmp(a+5,b+5,3*sizeof(float)));
                    ++crown;
                } else {
                    float slope=6*t*(1-t)/16;
                    float ny=b[6]*(1+dy*slope)+b[7]*dz*slope;
                    assert(fabsf(ny*a[7]-b[7]*a[6])<1e-5f);
                    assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<1e-5f);
                    ++flexed;
                }
            }
            assert(planted && flexed && crown);
        }
    }
}

int main(void)
{
    check_couatl_blend();
    const float origin[3]={10,2,-4};
    const float bind[24]={10,2,-4,0,0,0,1,0,
                          10,2.9f,-4,1,0,0,0,1,
                          10.4f,2.7f,-4,1,1,1,0,0};
    float a[24],b[24];
    check_skeleton_dispatch(origin);
    check_zytaz(origin);
    check_slime_devil(origin);
    check_screamer_motion(origin);
    check_flying_eye(origin);
    check_muncher(origin);
    check_oitu(origin);
    check_planted_lean(origin,4);
    check_planted_lean(origin,16);
    check_rive(origin);
    check_giggler(origin);
    check_worm(origin);
    check_water(origin);
    check_scorpion_walk(origin);
    check_rockpile_motion(origin);
    check_vexirk_dispatch(origin);
    check_grey_lord_dispatch(origin);
    for (int type=0;type<27;++type) {
        int supported=csb_v22_creature_motion_supported(type);
        assert(supported==1);
        for (int dir=0;dir<4;++dir) for(int state=0;state<3;++state) {
            int result=(type==12 || type==14 || type==22 || type==24 || type==26) ? 0 : supported;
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
    for(int type=0;type<27;++type) if(type!=12 && type!=14 && type!=22 && type!=24 && type!=26)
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
