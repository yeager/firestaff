#include "dm1_modern_backend_registry.h"

static int render(void *user,const Dm1ModernScene *scene,
                  const Dm1ModernCamera *camera,uint64_t revision,
                  Dm1ModernFrame *frame){
    return user==frame&&scene&&camera&&revision==7;
}
static int present(void *user,const Dm1ModernScene *scene,
                   const Dm1ModernCamera *camera,uint8_t *rgba8,
                   int strideBytes,float exposure,const Dm1ModernPostFx *post,
                   float historyWeight,int cameraCut){
    return user==rgba8&&scene&&camera&&post&&strideBytes==16&&
        exposure==1.25f&&historyWeight==0.0f&&cameraCut;
}
static int lateral(void *user,const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
                   uint64_t revision,int width,int height,uint8_t *rgba,float exposure,
                   Dm1ModernHdrPlane *output){
    if(user!=rgba||!scene||!camera||revision!=7||width!=2||height!=2||exposure!=1.25f)return 0;
    if(output){
        if(output->valid)return 0;
        output->valid=1;
    }
    return 1;
}
int main(void){
    Dm1ModernScene scene={0};Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={0};Dm1ModernPostFx post={0};uint8_t rgba[16]={0};
    if(dm1_modern_backend_render(&scene,&camera,7,&frame)||
       dm1_modern_backend_present(&scene,&camera,rgba,16,1.25f,&post,0.0f,1))return 1;
    dm1_modern_backend_register(render,&frame);
    dm1_modern_backend_register_present(present,rgba);
    if(!dm1_modern_backend_render(&scene,&camera,7,&frame)||
       !dm1_modern_backend_present(&scene,&camera,rgba,16,1.25f,&post,0.0f,1))return 2;
    dm1_modern_backend_register_present(0,0);
    dm1_modern_backend_register(0,0);
    if(dm1_modern_backend_render(&scene,&camera,7,&frame)||
       dm1_modern_backend_present(&scene,&camera,rgba,16,1.25f,&post,0.0f,1))return 3;
    Dm1ModernHdrPlane plane={0};
    plane.valid=1;
    dm1_modern_backend_register_lateral(lateral,rgba);
    if(!dm1_modern_backend_lateral(&scene,&camera,7,2,2,rgba,1.25f,&plane)||!plane.valid||
       !dm1_modern_backend_lateral(&scene,&camera,7,2,2,rgba,1.25f,NULL))return 4;
    dm1_modern_backend_register_lateral(NULL,NULL);
    if(dm1_modern_backend_lateral(&scene,&camera,7,2,2,rgba,1.25f,&plane)||plane.valid)return 5;
    return 0;
}
