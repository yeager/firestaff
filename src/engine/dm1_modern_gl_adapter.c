#include "dm1_modern_gl_adapter.h"
#include "dm1_modern_gl.h"
#include "dm1_modern_stage.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <math.h>

typedef struct AdapterState {
    SDL_Window *window;
    SDL_GLContext context;
    Dm1ModernGl backend;
    const Dm1ModernScene *uploadedScene;
    uint64_t uploadedRevision;
    int width,height,requestedSamples,carvedStone;
} AdapterState;

typedef struct PreviousContext {
    SDL_Window *window;
    SDL_GLContext context;
} PreviousContext;

static PreviousContext previous_context(void){
    PreviousContext previous={SDL_GL_GetCurrentWindow(),SDL_GL_GetCurrentContext()};
    return previous;
}

static void restore_context(PreviousContext previous){
    SDL_GL_MakeCurrent(previous.window,previous.context);
}

static AdapterState *create_state(int width,int height){
    AdapterState *state;
    PreviousContext previous=previous_context();
    int oldMajor=0,oldMinor=0,oldProfile=0;
    if(!SDL_WasInit(SDL_INIT_VIDEO))return NULL;
    state=(AdapterState *)calloc(1,sizeof(*state));
    if(!state)return NULL;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,&oldMajor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,&oldMinor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,&oldProfile);
    if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))goto fail;
    state->window=SDL_CreateWindow("Modern DM1 offscreen",width,height,
                                   SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!state->window)goto fail;
    state->context=SDL_GL_CreateContext(state->window);
    if(!state->context||!SDL_GL_MakeCurrent(state->window,state->context))goto fail;
    if(!dm1_modern_gl_create(&state->backend,width,height))goto fail;
    dm1_modern_gl_set_mesh_shadows(&state->backend,
        SDL_GetHintBoolean("FIRESTAFF_DM1_MODERN_MESH_SHADOWS",true));
    dm1_modern_gl_set_keep_still(&state->backend,
        SDL_GetHintBoolean("FIRESTAFF_DM1_MODERN_KEEP_STILL",true));
    state->width=width;state->height=height;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,oldMajor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,oldMinor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,oldProfile);
    restore_context(previous);
    return state;
fail:
    dm1_modern_gl_destroy(&state->backend);
    restore_context(previous);
    if(state->context)SDL_GL_DestroyContext(state->context);
    if(state->window)SDL_DestroyWindow(state->window);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,oldMajor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,oldMinor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,oldProfile);
    free(state);
    return NULL;
}

void dm1_modern_gl_adapter_destroy(Dm1ModernGlAdapter *adapter){
    AdapterState *state;
    PreviousContext previous;
    if(!adapter)return;
    state=(AdapterState *)adapter->state;
    adapter->state=NULL;adapter->unavailable=0;
    if(!state)return;
    previous=previous_context();
    if(state->context&&SDL_GL_MakeCurrent(state->window,state->context))
        dm1_modern_gl_destroy(&state->backend);
    else dm1_modern_gl_destroy(&state->backend);
    if(previous.context==state->context){
        previous.context=NULL;previous.window=NULL;
    }
    restore_context(previous);
    if(state->context)SDL_GL_DestroyContext(state->context);
    if(state->window)SDL_DestroyWindow(state->window);
    free(state);
}

uint64_t dm1_modern_gl_adapter_still_frames(const Dm1ModernGlAdapter *adapter){
    return adapter&&adapter->state?
        dm1_modern_gl_still_frames(&((const AdapterState *)adapter->state)->backend):0;
}

int dm1_modern_gl_adapter_render(Dm1ModernGlAdapter *adapter,
                                 const Dm1ModernScene *scene,
                                 const Dm1ModernCamera *camera,
                                 uint64_t materialRevision,
                                 Dm1ModernFrame *frame){
    AdapterState *state;
    PreviousContext previous;
    int ok=0;
    if(!adapter||!scene||!camera||!frame||frame->width<1||frame->height<1||
       adapter->unavailable)return 0;
    state=(AdapterState *)adapter->state;
    if(state&&(state->width!=frame->width||state->height!=frame->height)){
        /* Dynamic resolution changes only the offscreen targets. Retaining
         * the context avoids recompiling shaders and re-uploading the HDRI
         * and material arrays on every scale transition. */
        previous=previous_context();
        int resized=SDL_GL_MakeCurrent(state->window,state->context) &&
                    dm1_modern_gl_resize(&state->backend,frame->width,frame->height);
        restore_context(previous);
        if(resized){
            state->width=frame->width;state->height=frame->height;
            state->requestedSamples=0;
        }else{
            /* The old targets remain valid if allocation failed. Recreate
             * as a fallback for contexts that cannot resize in place. */
            dm1_modern_gl_adapter_destroy(adapter);
            state=NULL;
        }
    }
    if(!state){
        state=create_state(frame->width,frame->height);
        if(!state){adapter->unavailable=1;return 0;}
        adapter->state=state;
    }
    previous=previous_context();
    if(!SDL_GL_MakeCurrent(state->window,state->context))goto finish;
    /* Request the extra pass at 1.5x the 1280x800 canvas on both axes.
     * Wide side margins alone should not trigger a more expensive draw.
     * Keep ownership, temporal buffers and readback at viewport resolution. */
    if((state->width==448&&state->height==272)||
       (state->width==896&&state->height==544)){
        int large=!adapter->upscaled&&adapter->drawableWidth>=1920&&adapter->drawableHeight>=1200;
        int samples=SDL_GetHintBoolean("FIRESTAFF_DM1_MODERN_SSAA",
                                      state->width==448||large)?2:1;
        if(samples!=state->requestedSamples){
            /* Retry a failed optional allocation only on a policy change. */
            (void)dm1_modern_gl_set_supersampling(&state->backend,samples);
            state->requestedSamples=samples;
        }
    }
    int carved=scene->carvedStone!=0;
    if(carved!=state->carvedStone){
        /* A tile covers 1.5 cells. Large displays resolve a finer one.
         * A failed attempt keeps the base maps and is not repeated. */
        int fine=adapter->drawableHeight>=1200 || frame->height>=1200;
        if(!dm1_modern_gl_set_stone_maps(&state->backend,
               carved?(fine?2048:1024):0) && carved && fine)
            (void)dm1_modern_gl_set_stone_maps(&state->backend,1024);
        dm1_modern_gl_temporal_reset(&state->backend);
        state->carvedStone=carved;
    }
    if(state->uploadedScene!=scene||state->uploadedRevision!=materialRevision){
        dm1_modern_gl_temporal_reset(&state->backend);
        if(!dm1_modern_gl_upload_materials(&state->backend,scene))goto finish;
        state->uploadedScene=scene;state->uploadedRevision=materialRevision;
    }
    /* World-only callers may request presentation without a redundant
     * material-ID readback. Source-owned views still require a frame. */
    ok=dm1_modern_gl_render(&state->backend,scene,camera,
                           frame->materialId||scene->sourceSurfaceOwner?frame:NULL);
finish:
    restore_context(previous);
    if(!ok)adapter->unavailable=1;
    return ok;
}

int dm1_modern_gl_adapter_present(Dm1ModernGlAdapter *adapter,
                                  const Dm1ModernScene *scene,
                                  const Dm1ModernCamera *camera,
                                  uint8_t *rgba8,int strideBytes,float exposure,
                                  const Dm1ModernPostFx *post,
                                  float historyWeight,int cameraCut){
 AdapterState *state;
 PreviousContext previous;
 int contacts,taa,ok=0;
 if(post&&post->materialRegion)post->materialRegion->valid=0;
 if(post&&post->hdrOutput)post->hdrOutput->valid=0;
 if(!adapter||!adapter->state||adapter->unavailable||!scene||!camera||
    !rgba8||!post||strideBytes<1||!isfinite(exposure)||exposure<=0.0f||
    !isfinite(historyWeight)||!isfinite(post->bloomStrength)||
    !isfinite(post->bloomThreshold)||!isfinite(post->motionBlurStrength)||
    !isfinite(post->contactAoStrength)||!isfinite(post->dofFocusDistance)||
    !isfinite(post->dofAperture))return 0;
 state=(AdapterState *)adapter->state;
 if(strideBytes<state->width*4)return 0;
 contacts=scene->primitiveContactShadowStrength>0.0f&&scene->primitiveCount>0;
 taa=historyWeight>0.0f;
 previous=previous_context();
 if(!SDL_GL_MakeCurrent(state->window,state->context)){
  adapter->unavailable=1;
  restore_context(previous);
  return 0;
 }
 dm1_modern_gl_set_motion_blur_quality(&state->backend,post->motionBlurQuality);
 if(contacts&&!dm1_modern_gl_apply_contacts_hdr(&state->backend,scene,camera))
  goto finish;
 dm1_modern_gl_stage(&state->backend,"contact shadows");
 /* Optional screen-space floor reflections retain environment lighting if
  * depth or targets are unavailable. The UI is composited after this pass. */
 if(SDL_GetHintBoolean("FIRESTAFF_DM1_MODERN_SSR",true))
  (void)dm1_modern_gl_apply_reflections_hdr(&state->backend,scene,camera,0.65f);
 dm1_modern_gl_stage(&state->backend,"reflections");
 if(!taa)dm1_modern_gl_temporal_reset(&state->backend);
 else if(!dm1_modern_gl_temporal_resolve(&state->backend,historyWeight,cameraCut))
  goto finish;
 dm1_modern_gl_stage(&state->backend,"temporal filter");
 ok=dm1_modern_gl_present_dof_dual(&state->backend,rgba8,strideBytes,
                       exposure,post->bloomStrength,post->bloomThreshold,
                       post->motionBlurStrength,post->contactAoStrength,
                       post->gaussianBloom,post->dofFocusDistance,post->dofAperture,post->hdrOutput);
 /* Presentation already synchronized the draw. Keep the optional
  * overlay readback separate from the full material attachment. */
 if(ok&&post->materialRegion)
  (void)dm1_modern_gl_read_material_region(&state->backend,post->materialRegion);
finish:
 restore_context(previous);
 return ok;
}

int dm1_modern_gl_adapter_upscale(void *user,const uint8_t *rgba,int width,int height,
    const uint8_t *mask,int maskWidth,int maskHeight,
    uint8_t *output,int outputWidth,int outputHeight){
 Dm1ModernGlAdapter *adapter=(Dm1ModernGlAdapter *)user;
 AdapterState *state;
 int ok;
 if(!adapter||!adapter->state||adapter->unavailable)return 0;
 state=(AdapterState *)adapter->state;
 PreviousContext previous=previous_context();
 ok=SDL_GL_MakeCurrent(state->window,state->context)&&
    dm1_modern_gl_fsr(&state->backend,rgba,width,height,mask,maskWidth,maskHeight,
                      output,outputWidth,outputHeight);
 restore_context(previous);
 return ok;
}

int dm1_modern_gl_adapter_lateral_hdr(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure,Dm1ModernHdrPlane *hdrOutput){
 Dm1ModernGlAdapter *adapter=(Dm1ModernGlAdapter *)user;
 Dm1ModernPostFx post={0};
 Dm1ModernFrame frame={0};
 int ok;
 if(hdrOutput)hdrOutput->valid=0;
 post.hdrOutput=hdrOutput;
 if(!adapter||adapter->unavailable||!scene||!camera||!rgba||
    width<1||width>712*DM1_LATERAL_GPU_MAX_SCALE||
    height<1||height>200*DM1_LATERAL_GPU_MAX_SCALE)return 0;
 if((height>200*DM1_LATERAL_CPU_MAX_SCALE||width>712*DM1_LATERAL_CPU_MAX_SCALE) &&
    (height%200||width!=712*(height/200)))return 0;
 frame.width=width;frame.height=height;
 ok=dm1_modern_gl_adapter_render(adapter,scene,camera,revision,&frame)&&
    dm1_modern_gl_adapter_present(adapter,scene,camera,rgba,width*4,
                                   exposure,&post,0.0f,1);
 /* Release an oversized target before retrying the smaller renderer. */
 if(!ok && height>200*DM1_LATERAL_CPU_MAX_SCALE)
    dm1_modern_gl_adapter_destroy(adapter);
 return ok;
}

int dm1_modern_gl_adapter_lateral(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure){
 return dm1_modern_gl_adapter_lateral_hdr(user,scene,camera,revision,width,height,
                                          rgba,exposure,NULL);
}
