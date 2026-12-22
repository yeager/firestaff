#include "dm1_modern_backend_registry.h"
#include <assert.h>

static int render(void *user,const Dm1ModernScene *scene,
                  const Dm1ModernCamera *camera,uint64_t revision,
                  Dm1ModernFrame *frame){
    assert(user==frame);
    assert(scene&&camera&&revision==7);
    return 1;
}

int main(void){
    Dm1ModernScene scene={0};
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={0};
    assert(!dm1_modern_backend_render(&scene,&camera,7,&frame));
    dm1_modern_backend_register(render,&frame);
    assert(dm1_modern_backend_render(&scene,&camera,7,&frame));
    dm1_modern_backend_register(0,0);
    assert(!dm1_modern_backend_render(&scene,&camera,7,&frame));
    return 0;
}
