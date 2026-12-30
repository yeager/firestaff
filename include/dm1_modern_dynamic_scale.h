#ifndef DM1_MODERN_DYNAMIC_SCALE_H
#define DM1_MODERN_DYNAMIC_SCALE_H

#include <stdint.h>

/* Only the large progressive GPU scene changes size. The canvas, source
 * masks, door overlay and input transform remain at the requested scale. */
typedef struct Dm1ModernDynamicScale {
    int requested,scene,warmup,samples,slow,fast,headroom,trial,hold,floor;
} Dm1ModernDynamicScale;

/* A reduced scene can map adjacent canvas rows to the same scene sample,
 * source ownership row and EPX row. The caller must also exclude door overlays. */
static inline int dm1_modern_dynamic_scale_reuses_row(int y,int canvas,int scene)
{
    if(y<=0 || canvas<4 || canvas%2 || scene<=0 || scene>=canvas)return 0;
    return y/canvas==(y-1)/canvas && y/(canvas/2)==(y-1)/(canvas/2) &&
        ((2*y+1)*scene)/(2*canvas)==((2*y-1)*scene)/(2*canvas);
}

/* The scene may shrink to floor. Six is the floor for nearest expansion,
 * because the 4x adapter can enable a second SSAA pass on large displays,
 * making that step more expensive than 6x. FSR 1 replaces that pass and
 * hides the larger steps between samples, so it can go down to four. */
static inline int dm1_modern_dynamic_scale_begin_at(Dm1ModernDynamicScale *state,
                                                    int requested,int floor)
{
    if(state->requested!=requested || state->floor!=floor){
        *state=(Dm1ModernDynamicScale){0};
        state->requested=state->scene=requested;
        state->floor=floor;
        state->warmup=2;
    }
    return state->scene;
}

static inline int dm1_modern_dynamic_scale_begin(Dm1ModernDynamicScale *state,int requested)
{
    return dm1_modern_dynamic_scale_begin_at(state,requested,6);
}

static inline void dm1_modern_dynamic_scale_record(Dm1ModernDynamicScale *state,
                                                     double elapsedMs)
{
    /* Exclude context / target creation, failures and non-scene frames. */
    if(state->requested<=state->floor || !(elapsedMs>0.0))return;
    if(state->warmup){state->warmup--;return;}
    int current=state->scene,next=current+2;
    state->slow+=elapsedMs>18.0;
    /* Require room for the next pixel count before attempting recovery. */
    state->fast+=elapsedMs*next*next<15.0*current*current;
    if(++state->samples<12)return;
    if(state->hold)state->hold--;
    else state->headroom=state->fast>=10 && current<state->requested?state->headroom+1:0;
    if(state->slow>=8 && current>state->floor){
        state->scene-=2;
        /* If a promotion immediately overruns the budget, wait another
         * 600 measured frames before accumulating recovery samples. */
        if(state->trial)state->hold=50;
        state->trial=0;
    }else if(state->headroom>=8){
        state->scene+=2;
        state->trial=4;
    }else if(state->trial)state->trial--;
    if(state->scene!=current){
        state->warmup=2;
        state->headroom=0;
    }
    state->samples=state->slow=state->fast=0;
}

/* The independent side adapter has no supersampling pass at 4x.
 * Measure actual GPU redraws, never the cheap stationary cache hits. */
typedef struct Dm1ModernLateralScale {
    uint64_t key,changedMs;
    int limit,moving,displayed,warmed,slow,fast,still;
    double cost; /* latest redraw at the moving scale, in milliseconds */
} Dm1ModernLateralScale;

static inline int dm1_modern_lateral_lower(int scale)
{
    return scale>8?8:scale>6?6:4;
}

/* The sharpest image that one redraw at rest can afford. A larger one would
 * freeze the game each time the party stops. */
static inline int dm1_modern_lateral_rest(const Dm1ModernLateralScale *s)
{
    int scale=s->limit;
    while(scale>s->moving && s->cost*scale*scale>60.0*s->moving*s->moving)
        scale=dm1_modern_lateral_lower(scale);
    return scale>s->moving?scale:s->moving;
}

static inline int dm1_modern_lateral_begin(Dm1ModernLateralScale *s,int limit,
    uint64_t key,uint64_t nowMs)
{
    if(s->limit!=limit){
        *s=(Dm1ModernLateralScale){0};
        s->limit=s->moving=s->displayed=limit;
        s->key=key;s->changedMs=nowMs;
    }else if(key!=s->key){
        s->displayed=s->moving;
        s->key=key;s->changedMs=nowMs;s->still=0;
    }else if(s->displayed<limit){
        /* Refine once at rest. A brief pause between steps must not
         * alternate full and reduced render targets. */
        if(s->still<6)s->still++;
        if(s->still>=6 && nowMs-s->changedMs>=650)s->displayed=dm1_modern_lateral_rest(s);
    }
    return s->displayed;
}

static inline void dm1_modern_lateral_record(Dm1ModernLateralScale *s,double ms)
{
    if(s->limit<=4 || s->displayed!=s->moving || !(ms>0.0))return;
    s->cost=ms;
    if(!s->warmed){s->warmed=1;return;}
    int current=s->moving;
    int next=current<6?6:current<8?8:s->limit;
    if(next>s->limit)next=s->limit;
    /* Require two consecutive overruns before reducing. Use the pixel
     * ratio to skip intermediate sizes that would also be over budget.
     * Promotion needs sustained headroom for the larger image. */
    s->slow=ms>18.0 && current>4?s->slow+1:0;
    s->fast=next>current && ms*next*next<12.0*current*current?s->fast+1:0;
    if(s->slow>=2){
        next=dm1_modern_lateral_lower(current);
        while(next>4 && ms*next*next>16.0*current*current)
            next=dm1_modern_lateral_lower(next);
    }else if(s->fast<32)return;
    s->cost=ms*next*next/((double)current*current);
    s->moving=next;
    s->warmed=s->slow=s->fast=0;
}

#endif
