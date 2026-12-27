#include "dm1_modern_gl.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int make_frame(Dm1ModernFrame *frame, int width, int height)
{
    size_t count = (size_t)width * height;
    memset(frame, 0, sizeof(*frame));
    frame->width = width;
    frame->height = height;
    frame->hdrRgb = calloc(count * 3u, sizeof(float));
    frame->depth = calloc(count, sizeof(float));
    frame->normalXyz = calloc(count * 3u, sizeof(float));
    frame->velocityXy = calloc(count * 2u, sizeof(float));
    frame->materialId = calloc(count, sizeof(uint16_t));
    return frame->hdrRgb && frame->depth && frame->normalXyz &&
        frame->velocityXy && frame->materialId;
}

static void release_frame(Dm1ModernFrame *frame)
{
    free(frame->hdrRgb);
    free(frame->depth);
    free(frame->normalXyz);
    free(frame->velocityXy);
    free(frame->materialId);
}

/* ReDMCSB DUNGEON.C F0151:1445-1475 and F0172:2698-2703.
 * A side door leaves a clear sight line to the outer wall. Rotating
 * the orientation bit restores the nearer, closed door slab. */
static int check_edge_doors(Dm1ModernGl *gl, Dm1ModernFrame *cpu,
                            Dm1ModernFrame *gpu, const uint8_t *owner)
{
    static const int dx[4]={0,1,0,-1}, dz[4]={-1,0,1,0};
    Dm1ModernScene scene;
    Dm1ModernCamera camera={0};
    size_t sample=(size_t)(cpu->height/2)*cpu->width+cpu->width/2;
    camera.fieldOfViewRadians=1.1f;
    for(int dir=0;dir<4;dir++){
        int x=dx[dir]<0?0:dx[dir]>0?DM1_MODERN_GRID_SIZE-1:12;
        int z=dz[dir]<0?0:dz[dir]>0?DM1_MODERN_GRID_SIZE-1:12;
        dm1_modern_scene_init(&scene);
        scene.sourceClass[z][x]=4;
        if(!dm1_modern_scene_set_cell(&scene,x,z,1,3))return 0;
        camera.x=camera.previousX=x+0.5f-dx[dir];
        camera.z=camera.previousZ=z+0.5f-dz[dir];
        camera.yawRadians=camera.previousYawRadians=(dir-1)*1.570796327f;
        for(int front=0;front<2;front++){
            Dm1ModernSourceDoor door={0};
            door.present=1;
            door.rawSquare=(uint8_t)(0x94|(((dir&1)^front)<<3));
            if(!dm1_modern_scene_set_source_door(&scene,x,z,&door))return 0;
            for(int lateral=0;lateral<2;lateral++){
                scene.sourceSurfaceOwner=lateral?NULL:owner;
                scene.sourceSurfaceOwnerStride=lateral?0:224;
                scene.worldBoundaryWalls=lateral;
                if(!dm1_modern_scene_render(&scene,&camera,cpu)||
                   !dm1_modern_gl_render(gl,&scene,&camera,gpu))return 0;
                float expected=front?1.0f:1.5f;
                unsigned id=front?2:0;
                if(cpu->materialId[sample]!=id||gpu->materialId[sample]!=id||
                   fabsf(cpu->depth[sample]-expected)>0.02f||
                   fabsf(gpu->depth[sample]-expected)>0.02f||
                   fabsf(cpu->normalXyz[sample*3]+dx[dir])>0.1f||
                   fabsf(gpu->normalXyz[sample*3]+dx[dir])>0.1f||
                   fabsf(cpu->normalXyz[sample*3+2]+dz[dir])>0.1f||
                   fabsf(gpu->normalXyz[sample*3+2]+dz[dir])>0.1f){
                    fprintf(stderr,"edge dir=%d front=%d lateral=%d CPU %u %.3f GL %u %.3f\n",
                        dir,front,lateral,cpu->materialId[sample],cpu->depth[sample],
                        gpu->materialId[sample],gpu->depth[sample]);
                    return 0;
                }
            }
        }
    }
    puts("All four outer walls and door slabs verified on CPU and GL");
    return 1;
}

int main(void)
{
    enum { W = 448, H = 272 };
    static uint8_t owner[224u * 136u];
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    Dm1ModernGl gl = {0};
    Dm1ModernScene scene;
    Dm1ModernCamera camera = {0};
    Dm1ModernFrame cpu = {0}, gpu = {0};
    unsigned mismatches = 0;
    int noOwnerFloor = 0;
    int ok = 0;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_CORE)) return 77;
    window = SDL_CreateWindow("DM1 virtual boundary", W, H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) {
        ok = 77;
        goto done;
    }
    dm1_modern_scene_init(&scene);
    /* HoC's bounded north edge: the party is on the stair at (3,1), walls
     * flank it, and the north edge contains source corridor cells. */
    for (int x = 0; x < 8; ++x) {
        if (!dm1_modern_scene_set_cell(&scene, x, 0, 0, 0)) goto done;
        scene.sourceClass[0][x] = 1u;
    }
    if (!dm1_modern_scene_set_cell(&scene, 3, 1, 0, 0)) goto done;
    scene.sourceClass[1][3] = 3u;
    scene.ceilingMaterialId = 7u;
    scene.sourceSurfaceOwner = owner;
    scene.sourceSurfaceOwnerStride = 224u;
    camera.x = camera.previousX = 3.5f;
    camera.z = camera.previousZ = 1.5f;
    camera.yawRadians = camera.previousYawRadians = -1.570796327f;
    camera.fieldOfViewRadians = 1.1f;
    if (!make_frame(&cpu, W, H) || !make_frame(&gpu, W, H) ||
        !dm1_modern_scene_render(&scene, &camera, &cpu) ||
        !dm1_modern_gl_create(&gl, W, H) ||
        !dm1_modern_gl_upload_materials(&gl, &scene) ||
        !dm1_modern_gl_render(&gl, &scene, &camera, &gpu)) goto done;
    for (int y = 136; y <= 203; ++y)
        for (int x = 0; x < W; ++x) {
            size_t at = (size_t)y * W + x;
            mismatches += cpu.materialId[at] != gpu.materialId[at];
        }
    /* At the outer ray, z=0 is reached at t=1.5. The floor plane lies
     * farther away at this row, so both renderers must stop at that wall. */
    size_t sample = (size_t)170 * W;
    printf("virtual boundary cpu=%u depth=%.3f normalZ=%.3f "
           "gpu=%u depth=%.3f normalZ=%.3f band_mismatch=%u\n",
           cpu.materialId[sample], cpu.depth[sample],
           cpu.normalXyz[sample * 3u + 2u], gpu.materialId[sample],
           gpu.depth[sample], gpu.normalXyz[sample * 3u + 2u], mismatches);
    ok = cpu.materialId[sample] == 0u && gpu.materialId[sample] == 0u &&
        fabsf(cpu.depth[sample] - 1.5f) < 0.02f &&
        fabsf(gpu.depth[sample] - 1.5f) < 0.02f &&
        cpu.normalXyz[sample * 3u + 2u] > 0.9f &&
        fabsf(cpu.normalXyz[sample * 3u + 2u] -
              gpu.normalXyz[sample * 3u + 2u]) < 0.02f && !mismatches;
    scene.sourceSurfaceOwner = NULL;
    scene.sourceSurfaceOwnerStride = 0u;
    if (!dm1_modern_scene_render(&scene, &camera, &cpu)) goto done;
    noOwnerFloor = cpu.materialId[sample] == scene.floorMaterialId;
    printf("virtual boundary without source owner floor=%d\n", noOwnerFloor);
    ok = ok && noOwnerFloor && check_edge_doors(&gl, &cpu, &gpu, owner);
done:
    release_frame(&cpu);
    release_frame(&gpu);
    dm1_modern_gl_destroy(&gl);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? 0 : 1;
}
