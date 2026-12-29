#include "csb_v22_creature_motion.h"
#include "csb_v22_bob_creature.h"
#include "csb_v22_tripo_golem.h"
#include <math.h>
#include <string.h>
#include <stdint.h>

/* Modern joint profiles are approximations of the F31 silhouettes.
 * Authored pose-specific rigs are used for C10, C12, C14, C18, C24, C25 and C26. */
typedef struct MotionProfile {
    float pelvis, chest, shoulder, width, swing;
    int anatomy;
} MotionProfile;

enum { UPRIGHT, FOUR_LEG, SERPENT, AIRBORNE, SOFT_BODY, ROOTED, ROCK, RIGID };
/* C00..C26 correspond to the F31 creature table in DUNVIEW.C G0219.
 * Joint fractions are Modern choices, not native animation data. */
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
    {0,0,0,0,0,RIGID}, /* C14 Vexirk */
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
    {0,0,0,0,0,RIGID}  /* C26 handled by separate authored rig */
};

#include "csb_v22_dragon_rig.inc"
#include "csb_v22_skeleton_rig.inc"
#include "csb_v22_grey_rig.inc"
#include "csb_v22_viper_rig.inc"

int csb_v22_creature_motion_supported(int type)
{
    return type==12 || type==14 || type==24 || type==26 || (type>=0 && type<27 && profiles[type].anatomy!=RIGID);
}

static float smooth_weight(float a, float b, float x)
{
    float t=(x-a)/(b-a);
    if (t<0) t=0;
    if (t>1) t=1;
    return t*t*(3-2*t);
}

#include "csb_v22_motion_skeleton.inc"
#include "csb_v22_vexirk_rig.inc"

/* Translate the upper body rigidly above a smooth hip or coil bend. */
static void bend_above(float *v, size_t n, float floor_y, float height,
                       float base, float span, int axis, float shift)
{
    if (shift==0) return;
    for (size_t i=0;i<n;++i) {
        float *q=v+8*i;
        const float t=((q[1]-floor_y)/height-base)/span;
        if (t<=0) continue;
        if (t>=1) {
            q[axis]+=height*shift;
            continue;
        }
        q[axis]+=height*shift*t*t*(3-2*t);
        /* Inverse transpose of the smoothstep shear. */
        q[6]-=q[5+axis]*shift*6*t*(1-t)/span;
        float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
        if (length>0) for (int k=5;k<8;++k) q[k]/=length;
    }
}

int csb_v22_creature_motion(float *v, size_t n, const float origin[3],
    int type, int dir, int state, float locomotion, uint32_t tick)
{
    static const float wave[8]={0,0.70710678f,1,0.70710678f,0,-0.70710678f,-1,-0.70710678f};
    const MotionProfile *p=csb_v22_creature_motion_supported(type) ? &profiles[type] : NULL;
    if (!isfinite(locomotion) || locomotion<0 || locomotion>1 ||
        !v || !origin || !n || dir<0 || dir>3 || state<0 || state>2) return -1;
    if (type==9) {
        int result=csb_v22_tripo_golem_skin(v,n,origin,dir,state,locomotion,tick);
        if (result != 0) return result;
        /* Unrecognized packets retain the procedural fallback. */
    }
    if (type==12) return skeleton_motion(v,n,origin,dir,state,locomotion,tick);
    if (type==22) return viper_motion(v,n,origin,dir,state,locomotion,tick);
    if (type==14) return vexirk_motion(v,n,origin,dir,state,locomotion,tick);
    if (type==24) return dragon_motion(v,n,origin,dir,state,locomotion,tick);
    if (type==26) return grey_lord_motion(v,n,origin,state,locomotion,tick);
    if (type==10 || type==18 || type==25) {
        int result=csb_v22_humanoid_skin(v,n,origin,type,dir,state,locomotion,tick);
        if (result != 0) return result;
        /* Unrecognized packets retain the procedural fallback. */
    }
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
    /* ReDMCSB DUNVIEW.C G0219:1646, F0115:5321-5334,5465-5468:
     * G648 takes precedence over attack, G649 is hidden in F31.
     * Modern inference: float the entire shroud, letting the loose
     * ends trail the glide. The Bob cowl starts at row 25, so finish
     * the shear below it and carry the eye assembly rigidly. */
    if (type==19) {
        const float row=.9f/82;
        const int strike=state==2 && dir==2;
        const float glide=state==1 ? locomotion : 0;
        const float lift=strike ? 1+phase : (state==1 ? .75f*glide : .5f)*(1+phase);
        const float reach=strike ? 2*(1+phase) : glide*phase*2;
        const float trail=strike ? -reach*.75f : -(state==1 ? 3*glide : 1)*phase;
        if (lift==0 && reach==0 && trail==0) return 1;
        for (size_t i=0;i<n;++i) {
            float *q=v+8*i;
            float t=fminf(1,fmaxf(0,(q[1]-origin[1])/(24*row)));
            q[1]+=row*lift;
            q[2]+=row*(reach+trail*(1-t)*(1-t)*(1+2*t));
            if (t==1 || t==0) continue;
            /* Inverse transpose of the height-dependent depth shear. */
            q[6]+=q[7]*trail*6*t*(1-t)/24;
            float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (length>0) for (int k=5;k<8;++k) q[k]/=length;
        }
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1628, F0115:5321-5346 and DUNGEON.C
     * G0243:675 (0xA625): G588/G589 face the viewer at every delta.
     * Modern inference: pin the flared skirt through fitted row 10,
     * flex the trunk and carry the mask and crown together above row 26.
     * Use bind height across all Bob parts, including seams and folds. */
    if (type==1) {
        const float row=.9f/82;
        const float surge=state==2 ? 2*(1+phase) :
                          phase*(state==1 ? 2*locomotion : .5f);
        const float lift=state==2 ? -.375f*surge :
                         state==1 ? -phase*surge*.5f : phase*.75f;
        if (surge==0) return 1;
        for (size_t i=0;i<n;++i) {
            float *q=v+8*i;
            float t=((q[1]-origin[1])/row-10)/16;
            if (t<=0) continue;
            if (t>1) t=1;
            float weight=row*t*t*(3-2*t);
            q[1]+=lift*weight;
            q[2]+=surge*weight;
            if (t==1) continue;
            /* Inverse transpose for simultaneous stretch and shear. */
            float slope=6*t*(1-t)/16;
            q[6]=(q[6]-surge*slope*q[7])/(1+lift*slope);
            float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (length>0) for (int k=5;k<8;++k) q[k]/=length;
        }
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1648, F0115:5321-5346,5529 and
     * DUNGEON.C G0243:721. Only frontal G656 strikes. The viewport
     * already reflects G654. In the fitted Bob poses the feet start
     * beyond .346 squares laterally, but the strike needle dips below
     * the raised foot. Flex across the stance instead of by height.
     * Travel in fitted rows and the bend limits are Modern estimates. */
    if (type==21) {
        const int axis=(dir&1) ? 0 : 2, side=2-axis;
        const float rows=state==2 && dir==2 ? 2*(1+phase) :
                         phase*(state==1 ? 2*locomotion : .5f);
        const float shift=(dir<2 ? -1 : 1)*rows*.9f/82;
        if (shift==0) return 1;
        for (size_t i=0;i<n;++i) {
            float *q=v+8*i;
            const float x=q[side]-origin[side];
            const float t=(fabsf(x)-.27f)/.075f;
            if (t>=1) continue;
            if (t<=0) {
                q[axis]+=shift;
                continue;
            }
            q[axis]+=shift*(1-t*t*(3-2*t));
            /* Inverse transpose of the lateral shear. */
            q[5+side]+=q[5+axis]*copysignf(1,x)*shift*6*t*(1-t)/.075f;
            float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (length>0) for (int k=5;k<8;++k) q[k]/=length;
        }
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1644, F0115:5321-5346 and DUNGEON.C
     * G0243:711 select G639-642. The Bob mouths are not wing joints.
     * Infer rigid Modern hover within the 6/3/8 clear rows below the
     * front/profile/rear tails. G642 has no clear row, so advance
     * the frontal bite in depth only. */
    if (type==17) {
        const float row=.9f/82;
        const int bite=state==2 && dir==2;
        const float shift=bite ? 1.5f*row*(1+phase) :
                               row*phase*(state==1 ? locomotion : .5f);
        if (shift!=0)
            for (size_t i=0;i<n;++i) v[8*i+(bite ? 2 : 1)]+=shift;
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1631, F0115:5321-5346 and DUNGEON.C
     * G0243:683 select G596-599, without a gait cycle. In hellhound.pipe
     * the G599 jet reaches the floor. Anchor its tip with the low paws,
     * bending up to the jaw (lowest attack fang above 35 of 64 units).
     * The viewport has already reflected G597 at delta 1. */
    /* C16: ReDMCSB DUNGEON.C G0243:710 and DUNVIEW.C G0219:1643,
     * F0115:5321-5346,5465-5468 select G635-638 with the same side
     * reflection. The lowest club point in ant_man.pipe is at 34.98%
     * of G638 height. Finish the Modern bend below it so the club and
     * grip travel together while G636 retains its lifted trailing foot. */
    if (type==4 || type==16) {
        const float reach=state==2 ? .035f*(1+phase) :
                          phase*(state==1 ? .05f*locomotion : .01f);
        bend_above(v,n,origin[1],height,type==16 ? .15f : 20.f/64,
                   type==16 ? .19f : 14.f/64,(dir&1) ? 0 : 2,
                   dir<2 ? -reach : reach);
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1635, F0115:5321-5346 and DUNGEON.C
     * G0243:691 select G607 lights or G608 burst without side views.
     * Infer a symmetric Modern pulse inside each Bob pose's bounds.
     * Preserve the low lights' clear row and the burst's ceiling gap. */
    if (type==8) {
        const float pulse=phase*phase*(state==1 ? .045f*locomotion : state==2 ? .04f : .025f);
        if (pulse==0) return 1;
        float bottom=height;
        for (size_t i=0;i<n;++i) bottom=fminf(bottom,v[8*i+1]-origin[1]);
        const float span=height-bottom;
        if (span<1e-5f) return 1;
        for (size_t i=0;i<n;++i) {
            float *q=v+8*i;
            const float t=(q[1]-origin[1]-bottom)/span;
            const float x=q[0]-origin[0], contraction=4*pulse*t*(1-t);
            q[0]-=x*contraction;
            /* Inverse transpose of the height-dependent lateral scale. */
            q[5]/=1-contraction;
            q[6]+=q[5]*x*4*pulse*(1-2*t)/span;
            float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (length>0) for (int k=5;k<8;++k) q[k]/=length;
        }
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1630 and F0115:5315-5336 select
     * G594/G595, not a wing cycle. In both fixed-facing Bob exports
     * the resting shell ends below .415 and the raised attack tail
     * stays inside |x|=.235 above that line. Use the same Modern
     * stroke on both sides, independent of facing and reflection. */
    if (type==3) {
        const float lift=phase*(state==1 ? .022f*locomotion : state==2 ? .012f : .009f);
        if (lift==0) return 1;
        for (size_t i=0;i<n;++i) {
            float *q=v+8*i;
            const float x=q[0]-origin[0], y=q[1]-origin[1];
            if (fabsf(x)<=.235f || y<=.415f) continue;
            const float u=fminf(1,(fabsf(x)-.235f)/.075f);
            const float t=fminf(1,(y-.415f)/.15f);
            const float side=u*u*(3-2*u), upper=t*t*(3-2*t);
            q[1]+=lift*side*upper;
            /* Inverse transpose for y + lift * side(x) * upper(y). */
            q[6]/=1+lift*side*6*t*(1-t)/.15f;
            q[5]-=q[6]*lift*upper*6*u*(1-u)*copysignf(1,x)/.075f;
            float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (length>0) for (int k=5;k<8;++k) q[k]/=length;
        }
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1629, F0115:5321-5332,5356-5359
     * and DUNGEON.C G0243:680 select G590-592 without an attack pose.
     * Keep the Bob stride planted. Blend the Modern forward lean over
     * giggler_fit rows 32 to 20 of 48, below the head and high elbow. */
    if (type==2) {
        const float lean=phase*(state==1 ? .045f*locomotion : .012f);
        bend_above(v,n,origin[1],height,16.f/48,12.f/48,(dir&1) ? 0 : 2,
                   dir>=2 ? lean : -lean);
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1642, F0115:5321-5346,5356-5359
     * and DUNGEON.C G0243:709 select G631-634. In worm_front.pipe
     * and worm_strike.pipe the fork rises above the jaw. G633 reverses
     * this layout (worm_rear.pipe), so finish bending below the jaw.
     * Use the same lateral basis as motion_skeleton for G632 profiles. */
    if (type==15) {
        const float sway=phase*(state==1 ? .055f*locomotion : state==2 ? .03f : .018f);
        /* Tooth atlas vertices span up to .661 in profile and .554
         * in the strike, and start above .548 from behind. */
        const float base=dir==0 ? .12f : (dir&1) ? .67f : .56f;
        const float span=(dir&1) ? .23f : .30f;
        const int axis=(dir&1) ? 2 : 0;
        const float shift=(dir==0 || dir==1) ? -sway : sway;
        bend_above(v,n,origin[1],height,base,span,axis,shift);
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0219:1647 and F0115:5315-5334 select
     * G651/G652. Infer a pulse from 20-water-elemental.pipe's narrowing
     * rim and rising jets. Keep the lowest tenth fixed in either pose. */
    if (type==20) {
        const float pulse=phase*(state==1 ? .07f*locomotion : state==2 ? .022f : .03f);
        if (pulse==0) return 1;
        for (size_t i=0;i<n;++i) {
            float *q=v+8*i;
            const float t=(q[1]-origin[1])/height-.1f;
            if (t<=0) continue;
            const float x=q[0]-origin[0], z=q[2]-origin[2];
            const float rise=pulse*t*t, scale=1-rise;
            q[0]-=rise*x;
            q[1]+=rise*height;
            q[2]-=rise*z;
            /* Inverse transpose of the height-dependent radial scale
             * and vertical displacement, including their shear. */
            q[5]/=scale;
            q[7]/=scale;
            q[6]=(q[6]+2*pulse*t*(x*q[5]+z*q[7])/height)/(1+2*pulse*t);
            float length=sqrtf(q[5]*q[5]+q[6]*q[6]+q[7]*q[7]);
            if (length>0) for (int k=5;k<8;++k) q[k]/=length;
        }
        return 1;
    }
    /* DUNVIEW.C G0219:1627 and F0115:5315-5334 select G584-587,
     * without gait frames. Infer lift from stride in 00-giant-scorpion.pipe
     * (46-51). Bob parts 9-12 expand in left odd/even, right odd/even
     * order before any viewport reflection. Translate each pair rigidly. */
    if (type==0 && state==1 && n==16332) {
        const float lift=.02f*height*phase*locomotion;
        if (lift==0) return 1;
        for (size_t i=5358;i<9522;++i) {
            if ((i>=6396 && i<8478)==(lift>0))
                v[8*i+1]+=fabsf(lift);
        }
        return 1;
    }
    float amplitude=state==2 ? p->swing*(0.6f+0.4f*phase) :
                    state==1 ? p->swing*phase*locomotion : 0.015f*phase;
    motion_skeleton(v,n,origin,dir,p,amplitude,height,width);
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
