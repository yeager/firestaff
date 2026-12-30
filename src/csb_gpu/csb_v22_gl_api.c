#include "csb_v22_gl_api.h"

#include <SDL3/SDL.h>

CSB_V22_GLApi csb_v22_gl;

/* WGL may return different addresses for contexts with different pixel
 * formats, so the table follows the current context instead of being filled
 * once for the whole process. */
static SDL_GLContext s_context;

int csb_v22_gl_api_load(void)
{
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    CSB_V22_GLApi next;
    if (!context) return 0;
    if (context == s_context && csb_v22_gl.GetError) return 1;
#define LOAD(result, name, parameters) \
    next.name = (result (APIENTRY *)parameters)SDL_GL_GetProcAddress("gl" #name); \
    if (!next.name) return 0;
    CSB_V22_GL_FUNCTIONS(LOAD)
#undef LOAD
    csb_v22_gl = next;
    s_context = context;
    return 1;
}
