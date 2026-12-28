/* Verify the optional 2K and default 1K shared texture uploads. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_renderer.h"
#include "csb_v22_source_environment.h"

#include <stdio.h>
#include <string.h>

static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES];
static float environment[CSB_V22_ENV_FLOATS];

int main(int argc, char **argv)
{
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    CSB_V22_GLRenderer renderer = {0};
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    GLint maximum = 0;
    int result = 1;
    if (argc != 2) return 1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window = SDL_CreateWindow("CSB PBR upload", 32, 32,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN)) ||
        !(context = SDL_GL_CreateContext(window))) {
        result = 77;
        goto done;
    }
    for (int i = 0; i < CSB_V22_F31_SURFACE_COUNT; ++i) {
        rects[i].u0 = rects[i].v0 = 0.1f;
        rects[i].u1 = rects[i].v1 = 0.9f;
    }
    for (int i = 0; i < CSB_V22_ENV_FLOATS; ++i) environment[i] = 0.5f;
    if (!csb_v22_gl_renderer_create(&renderer, 32, 32, atlas, sizeof(atlas),
            atlas, sizeof(atlas), environment, CSB_V22_ENV_FLOATS)) goto done;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximum);
    if (SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_RESOLUTION", "1024", 1) != 0 ||
        !csb_v22_gl_renderer_load_shared_dungeon(&renderer, argv[1], rects) ||
        csb_v22_gl_renderer_shared_resolution(&renderer) != 1024 ||
        glGetError() != GL_NO_ERROR) goto done;
    if (SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_RESOLUTION", "2048", 1) != 0 ||
        !csb_v22_gl_renderer_load_shared_dungeon(&renderer, argv[1], rects) ||
        csb_v22_gl_renderer_shared_resolution(&renderer) != (maximum >= 2048 ? 2048 : 1024) ||
        glGetError() != GL_NO_ERROR) goto done;
    if (csb_v22_gl_renderer_load_shared_dungeon(&renderer, "", rects) ||
        !csb_v22_gl_renderer_shared_resolution(&renderer)) goto done;
    csb_v22_gl_renderer_unload_shared_dungeon(&renderer);
    if (csb_v22_gl_renderer_shared_resolution(&renderer) != 0) goto done;
    printf("CSB PBR uploads: 1024 and %d, unload verified\n",
           maximum >= 2048 ? 2048 : 1024);
    result = 0;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
