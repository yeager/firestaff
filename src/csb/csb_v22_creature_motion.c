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
    int anatomy;
} MotionProfile;

enum { UPRIGHT, FOUR_LEG, SERPENT, AIRBORNE, SOFT_BODY, ROOTED, ROCK, RIGID };
/* F31 G000..G026 silhouettes. Joint fractions are V2.2 approximations
 * of the authored local volumes, not a reconstruction of native animation.
 * Stationary screamers and rockpiles keep their rigid source poses. */
static const MotionProfile profiles[27] = {
    {.30f,.55f,.70f,.30f,.10f,FOUR_LEG}, /* scorpion */
    {0,0,0,0,.045f,SOFT_BODY},          /* slime */
    {.29f,.56f,.68f,.29f,.10f,UPRIGHT}, /* giggler */
    {.30f,.56f,.70f,.28f,.07f,AIRBORNE},
    {.30f,.55f,.70f,.30f,.12f,FOUR_LEG},
    {.30f,.55f,.70f,.30f,.09f,FOUR_LEG},
    {0,0,0,0,.045f,ROOTED}, {0,0,0,0,.055f,ROCK},
    {.30f,.56f,.70f,.28f,.06f,AIRBORNE},
    {.31f,.58f,.70f,.32f,.06f,UPRIGHT},
    {.29f,.56f,.68f,.29f,.10f,UPRIGHT},
    {0,0,0,0,.04f,SOFT_BODY},
    {0,0,0,0,0,RIGID}, /* C12 handled by separate authored rig */
    {.30f,.55f,.70f,.30f,.10f,SERPENT},
    {.30f,.56f,.70f,.30f,.08f,UPRIGHT},
    {.30f,.55f,.70f,.30f,.10f,SERPENT},
    {.30f,.56f,.68f,.29f,.10f,UPRIGHT},
    {.30f,.56f,.70f,.28f,.12f,AIRBORNE},
    {.31f,.58f,.70f,.32f,.075f,UPRIGHT},
    {.30f,.56f,.70f,.28f,.06f,AIRBORNE},
    {0,0,0,0,.045f,SOFT_BODY},
    {.30f,.55f,.70f,.30f,.10f,FOUR_LEG},
    {.30f,.56f,.70f,.30f,.09f,UPRIGHT},
    {.30f,.56f,.70f,.30f,.08f,UPRIGHT},
    {0,0,0,0,0,RIGID}, /* C24 handled by separate authored rig */
    {.30f,.56f,.70f,.30f,.08f,UPRIGHT},
    {.30f,.56f,.70f,.30f,.06f,UPRIGHT}
};

#include "csb_v22_dragon_rig.inc"
#include "csb_v22_skeleton_rig.inc"

int csb_v22_creature_motion_supported(int type)
{
    return type==12 || type==24 || (type>=0 && type<27 && profiles[type].anatomy!=RIGID);
}

static float smooth_weight(float a, float b, float x)
{
    float t=(x-a)/(b-a);
    if (t<0) t=0;
    if (t>1) t=1;
    return t*t*(3-2*t);
}

#include "csb_v22_motion_skeleton.inc"

int csb_v22_creature_motion(float *v, size_t n, const float origin[3],
    int type, int dir, int state, float locomotion, uint32_t tick)
{
    static const float wave[8]={0,0.70710678f,1,0.70710678f,0,-0.70710678f,-1,-0.70710678f};
    static const float cs[4]={-1,0,1,0}, sn[4]={0,1,0,-1};
    const MotionProfile *p=csb_v22_creature_motion_supported(type) ? &profiles[type] : NULL;
    if (!isfinite(locomotion) || locomotion<0 || locomotion>1 ||
        !v || !origin || !n || dir<0 || dir>3 || state<0 || state>2) return -1;
    if (type==12) return skeleton_motion(v,n,origin,dir,state,locomotion,tick);
    if (type==24) return dragon_motion(v,n,origin,dir,state,locomotion,tick);
    if (!p) return 0;
    float height=0, width=0;
    for (size_t i=0;i<n;++i) {
        const float *q=v+8*i;
        float x=q[0]-origin[0], z=q[2]-origin[2];
        if (q[1]-origin[1]>height) height=q[1]-origin[1];
        float radius2=x*x+z*z;
        if (radius2>width) width=radius2;
    }
    width=sqrtf(width);
    if (height<1e-5f || width<1e-5f) return 0;
    unsigned step=state==1 ? 2u : 4u;
    unsigned frame=(tick/step)&7u;
    float fraction=(float)(tick%step)/(float)step;
    float phase=wave[frame]+fraction*(wave[(frame+1)&7u]-wave[frame]);
    float amplitude=state==2 ? p->swing*(0.6f+0.4f*phase) :
                    state==1 ? p->swing*phase*locomotion : 0.015f*phase;
    if (type!=10 && type!=18) {
        motion_skeleton(v,n,origin,dir,p,amplitude,height,width);
        return 1;
    }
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
        if (p->anatomy==ROOTED || p->anatomy==ROCK) {
            /* The screamer's stalk bends progressively. Rockpile
             * keeps its lower stones planted and tilts the crown.
             * These are source-silhouette approximations. */
            float weight=p->anatomy==ROOTED ? h*h :
                smooth_weight(0.18f,0.82f,h);
            float a=amplitude*weight, c=cosf(a), s=sinf(a);
            float ny=c*y-s*forward, nf=s*y+c*forward;
            q[0]=origin[0]+cs[dir]*lateral+sn[dir]*nf;
            q[1]=origin[1]+ny;
            q[2]=origin[2]-sn[dir]*lateral+cs[dir]*nf;
            float nl=cs[dir]*q[5]-sn[dir]*q[7];
            float nz=sn[dir]*q[5]+cs[dir]*q[7];
            float nny=c*q[6]-s*nz, nnf=s*q[6]+c*nz;
            q[5]=cs[dir]*nl+sn[dir]*nnf; q[6]=nny;
            q[7]=-sn[dir]*nl+cs[dir]*nnf;
            continue;
        }
        if (p->anatomy==SOFT_BODY) {
            /* Compress the amorphous body vertically around its floor
             * contact, with reciprocal horizontal expansion. */
            float sy=1+amplitude, sx=1/sqrtf(sy);
            q[0]=origin[0]+x*sx; q[1]=origin[1]+y*sy;
            q[2]=origin[2]+z*sx;
            float nx=q[5]/sx, ny=q[6]/sy, nz=q[7]/sx;
            float len=sqrtf(nx*nx+ny*ny+nz*nz);
            if (len>1e-8f) { q[5]=nx/len; q[6]=ny/len; q[7]=nz/len; }
            continue;
        }
        if (p->anatomy==SERPENT) {
            /* A traveling lateral bend, strongest away from the head.
             * The derivative supplies the corresponding normal rotation. */
            float t=forward/width;
            float sine,cosine;
            float theta=3.14159265f*t;
            sine=sinf(theta); cosine=cosf(theta);
            float bend=amplitude*width*sine;
            float slope=amplitude*3.14159265f*cosine;
            q[0]+=cs[dir]*bend; q[2]-=sn[dir]*bend;
            float nl=cs[dir]*q[5]-sn[dir]*q[7];
            float nf=sn[dir]*q[5]+cs[dir]*q[7]-slope*nl;
            q[5]=cs[dir]*nl+sn[dir]*nf;
            q[7]=-sn[dir]*nl+cs[dir]*nf;
            float len=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (len>1e-8f) { q[5]/=len; q[6]/=len; q[7]/=len; }
            continue;
        }
        float angle=amplitude*(0.3f*hip+0.7f*chest);
        float bend=amplitude*arm*(lateral<0 ? -1 : 1);
        /* Rotate forward/height about chest, with independently weighted arms. */
        if (p->anatomy==FOUR_LEG) {
            float foot=1-smooth_weight(0.10f,0.40f,h);
            bend=amplitude*foot*(lateral*forward<0 ? -1 : 1);
            angle=amplitude*0.25f*chest;
        } else if (p->anatomy==AIRBORNE) {
            bend=amplitude*smooth_weight(0.25f*width,width,fabsf(lateral));
            angle=amplitude*0.25f*chest;
        }
        float a=angle+bend, c,s;
        s=sinf(a); c=cosf(a);
        float dy=y-height*p->chest;
        float ny=c*dy-s*forward, nf=s*dy+c*forward;
        q[0]=origin[0]+cs[dir]*lateral+sn[dir]*nf;
        q[1]=origin[1]+height*p->chest+ny;
        q[2]=origin[2]-sn[dir]*lateral+cs[dir]*nf;
        float nl=cs[dir]*q[5]-sn[dir]*q[7];
        float nz=sn[dir]*q[5]+cs[dir]*q[7];
        float nny=c*q[6]-s*nz, nnf=s*q[6]+c*nz;
        q[5]=cs[dir]*nl+sn[dir]*nnf;
        q[6]=nny;
        q[7]=-sn[dir]*nl+cs[dir]*nnf;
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
