#ifndef DM1_MODERN_DYNAMIC_SCALE_H
#define DM1_MODERN_DYNAMIC_SCALE_H

/* Only the large progressive GPU scene changes size. The canvas, source
 * masks, door overlay and input transform remain at the requested scale. */
typedef struct Dm1ModernDynamicScale {
    int requested,scene,warmup,samples,slow,fast,headroom,trial,hold;
} Dm1ModernDynamicScale;

static inline int dm1_modern_dynamic_scale_begin(Dm1ModernDynamicScale *state,int requested)
{
    if(state->requested!=requested){
        *state=(Dm1ModernDynamicScale){0};
        state->requested=state->scene=requested;
        state->warmup=2;
    }
    return state->scene;
}

static inline void dm1_modern_dynamic_scale_record(Dm1ModernDynamicScale *state,
                                                     double elapsedMs)
{
    /* Exclude context / target creation, failures and non-scene frames.
     * Six is the floor because the 4x adapter can enable a second SSAA
     * pass on large displays, making that step more expensive than 6x. */
    if(state->requested<=6 || !(elapsedMs>0.0))return;
    if(state->warmup){state->warmup--;return;}
    int current=state->scene,next=current+2;
    state->slow+=elapsedMs>18.0;
    /* Require room for the next pixel count before attempting recovery. */
    state->fast+=elapsedMs*next*next<15.0*current*current;
    if(++state->samples<12)return;
    if(state->hold)state->hold--;
    else state->headroom=state->fast>=10 && current<state->requested?state->headroom+1:0;
    if(state->slow>=8 && current>6){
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

#endif
