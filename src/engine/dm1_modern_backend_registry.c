#include "dm1_modern_backend_registry.h"

static Dm1ModernBackendRender registeredRender;
static void *registeredUser;
static Dm1ModernBackendPresent registeredPresent;
static void *registeredPresentUser;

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
