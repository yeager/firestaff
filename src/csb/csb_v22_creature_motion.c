#include "csb_v22_creature_motion.h"
#include <math.h>
#include <string.h>
#include <stdint.h>

/* V2.2 procedural joint profiles for the upright C10 and C18 models.
 * Heights and lateral widths are fractions of the packet bounds.
 * Pelvis, chest and paired shoulder rotations share smooth weights.
 * The feet remain pinned. Other creatures retain their authored poses. */
typedef struct MotionProfile {
    float pelvis, chest, shoulder, width, swing;
} MotionProfile;

static float smooth_weight(float a, float b, float x)
{
    float t=fmaxf(0,fminf(1,(x-a)/(b-a)));
    return t*t*(3-2*t);
}

int csb_v22_creature_motion(float *v, size_t n, const float origin[3],
    int type, int dir, int state, float locomotion, uint32_t tick)
{
    static const MotionProfile mummy={0.29f,0.56f,0.68f,0.29f,0.10f};
    static const MotionProfile armour={0.31f,0.58f,0.70f,0.32f,0.075f};
    static const float wave[8]={0,0.70710678f,1,0.70710678f,0,-0.70710678f,-1,-0.70710678f};
    static const float cs[4]={-1,0,1,0}, sn[4]={0,1,0,-1};
    const MotionProfile *p=type==10 ? &mummy : type==18 ? &armour : NULL;
    if (!isfinite(locomotion) || locomotion<0 || locomotion>1 ||
        !v || !origin || !n || dir<0 || dir>3 || state<0 || state>2) return -1;
    if (!p) return 0;
    float height=0, width=0;
    for (size_t i=0;i<n;++i) {
        const float *q=v+8*i;
        float x=q[0]-origin[0], z=q[2]-origin[2];
        height=fmaxf(height,q[1]-origin[1]);
        width=fmaxf(width,sqrtf(x*x+z*z));
    }
    if (height<1e-5f || width<1e-5f) return 0;
    float phase=wave[(tick/(state==1 ? 2u : 4u))&7u];
    float amplitude=state==2 ? p->swing*(0.6f+0.4f*phase) :
                    state==1 ? p->swing*phase*locomotion : 0.015f*phase;
    for (size_t i=0;i<n;++i) {
        float *q=v+8*i;
        float x=q[0]-origin[0], z=q[2]-origin[2], y=q[1]-origin[1];
        float lateral=cs[dir]*x-sn[dir]*z;
        float forward=sn[dir]*x+cs[dir]*z;
        float h=y/height;
        float hip=smooth_weight(p->pelvis-0.18f,p->pelvis+0.12f,h);
        float chest=smooth_weight(p->chest-0.15f,p->chest+0.15f,h);
        float arm=smooth_weight(p->shoulder-0.12f,p->shoulder+0.12f,h)*
            smooth_weight(p->width*width,p->width*width+0.45f*width,fabsf(lateral));
        float angle=amplitude*(0.3f*hip+0.7f*chest);
        float bend=amplitude*arm*(lateral<0 ? -1 : 1);
        /* Rotate forward/height about chest, with independently weighted arms. */
        float a=angle+bend, c=cosf(a), s=sinf(a);
        float dy=y-height*p->chest;
        float ny=c*dy-s*forward, nf=s*dy+c*forward;
        q[0]=origin[0]+cs[dir]*lateral+sn[dir]*nf;
        q[1]=origin[1]+height*p->chest+ny;
        q[2]=origin[2]-sn[dir]*lateral+cs[dir]*nf;
        float nl=cs[dir]*q[3]-sn[dir]*q[5];
        float nz=sn[dir]*q[3]+cs[dir]*q[5];
        float nny=c*q[4]-s*nz, nnf=s*q[4]+c*nz;
        q[3]=cs[dir]*nl+sn[dir]*nnf;
        q[4]=nny;
        q[5]=-sn[dir]*nl+cs[dir]*nnf;
    }
    return 1;
}

int csb_v22_creature_motion_copy(float *output, const float *input, size_t n,
    const float origin[3], int type, int dir, int state, float locomotion, uint32_t tick)
{
    if (!output || !input || !origin || !n || n>SIZE_MAX/(8*sizeof(float)) ||
        !isfinite(locomotion) || locomotion<0 || locomotion>1 ||
        dir<0 || dir>3 || state<0 || state>2) return -1;
    memmove(output,input,n*8*sizeof(float));
    return csb_v22_creature_motion(output,n,origin,type,dir,state,locomotion,tick);
}
