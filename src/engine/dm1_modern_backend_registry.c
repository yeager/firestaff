#include "dm1_modern_backend_registry.h"

static Dm1ModernBackendRender registeredRender;
static void *registeredUser;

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
