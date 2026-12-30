#include "dm1_modern_backend_registry.h"

static Dm1ModernBackendRender registeredRender;
static void *registeredUser;
static Dm1ModernBackendPresent registeredPresent;
static void *registeredPresentUser;
static Dm1ModernBackendRender registeredMaterials;
static void *registeredMaterialsUser;

void dm1_modern_backend_register_materials(Dm1ModernBackendRender callback,void *user){
    registeredMaterials=callback;
    registeredMaterialsUser=callback?user:0;
}

int dm1_modern_backend_can_render_materials(void){return registeredMaterials!=0;}
int dm1_modern_backend_can_present(void){return registeredPresent!=0;}

int dm1_modern_backend_render_materials(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,Dm1ModernFrame *frame){
    Dm1ModernFrame partial;
    if(!registeredMaterials||!scene||!camera||!frame||!frame->materialId)return 0;
    partial=*frame;
    partial.hdrRgb=0;partial.depth=0;partial.normalXyz=0;partial.velocityXy=0;
    return registeredMaterials(registeredMaterialsUser,scene,camera,revision,&partial);
}

void dm1_modern_backend_register(Dm1ModernBackendRender callback,void *user){
    registeredRender=callback;
    registeredUser=callback?user:0;
}

int dm1_modern_backend_render(const Dm1ModernScene *scene,
                              const Dm1ModernCamera *camera,
                              uint64_t materialRevision,
                              Dm1ModernFrame *frame){
    return registeredRender&&scene&&camera&&frame?
        registeredRender(registeredUser,scene,camera,materialRevision,frame):0;
}

void dm1_modern_backend_register_present(Dm1ModernBackendPresent callback,void *user){
    registeredPresent=callback;
    registeredPresentUser=callback?user:0;
}

int dm1_modern_backend_present(const Dm1ModernScene *scene,
                                const Dm1ModernCamera *camera,
                                uint8_t *rgba8,int strideBytes,
                                float exposure,const Dm1ModernPostFx *post,
                                float historyWeight,int cameraCut){
    return registeredPresent&&scene&&camera&&rgba8&&post?
        registeredPresent(registeredPresentUser,scene,camera,rgba8,strideBytes,
                          exposure,post,historyWeight,cameraCut):0;
}

static Dm1ModernBackendLateral registeredLateral;
static void *registeredLateralUser;

void dm1_modern_backend_register_lateral(Dm1ModernBackendLateral callback,void *user){
    registeredLateral=callback;
    registeredLateralUser=callback?user:0;
}

int dm1_modern_backend_can_render_lateral(void){return registeredLateral!=0;}

int dm1_modern_backend_lateral(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure,Dm1ModernHdrPlane *hdrOutput){
    if(hdrOutput)hdrOutput->valid=0;
    return registeredLateral&&scene&&camera&&rgba&&width>0&&height>0?
        registeredLateral(registeredLateralUser,scene,camera,revision,width,height,
                          rgba,exposure,hdrOutput):0;
}

static Dm1ModernBackendRender registeredPresentOnly;
static void *registeredPresentOnlyUser;

void dm1_modern_backend_register_present_only(Dm1ModernBackendRender callback,void *user){
    registeredPresentOnly=callback;
    registeredPresentOnlyUser=callback?user:0;
}

int dm1_modern_backend_can_render_present_only(void){return registeredPresentOnly!=0;}

int dm1_modern_backend_render_present_only(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height){
    Dm1ModernFrame frame={width,height,0,0,0,0,0};
    return registeredPresentOnly&&scene&&camera&&width>0&&height>0?
        registeredPresentOnly(registeredPresentOnlyUser,scene,camera,revision,&frame):0;
}

static Dm1ModernBackendUpscale registeredUpscale;
static void *registeredUpscaleUser;

void dm1_modern_backend_register_upscale(Dm1ModernBackendUpscale callback,void *user){
    registeredUpscale=callback;
    registeredUpscaleUser=callback?user:0;
}

int dm1_modern_backend_can_upscale(void){return registeredUpscale!=0;}

int dm1_modern_backend_upscale(const uint8_t *rgba,int width,int height,
    const uint8_t *mask,int maskWidth,int maskHeight,
    uint8_t *output,int outputWidth,int outputHeight){
    return registeredUpscale&&rgba&&mask&&output?
        registeredUpscale(registeredUpscaleUser,rgba,width,height,mask,maskWidth,maskHeight,
                          output,outputWidth,outputHeight):0;
}
