/* The OpenGL entry points of the CSB Modern renderer. Every platform must
 * find all of them, and none before a context exists. */
#include "csb_v22_gl_api.h"

#include <SDL3/SDL.h>
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s (%s)\n", __LINE__, #x, \
    SDL_GetError()); return 1; } } while (0)

int main(void)
{
    CHECK(!csb_v22_gl_api_load());
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window *window = SDL_CreateWindow("CSB OpenGL entry points", 16, 16,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    SDL_GLContext context = window ? SDL_GL_CreateContext(window) : NULL;
    if (!context) {
        printf("No OpenGL 3.3 here: %s\n", SDL_GetError());
        SDL_Quit();
        return 77;
    }
    CHECK(csb_v22_gl_api_load());
#define FOUND(result, name, parameters) CHECK(csb_v22_gl.name);
    CSB_V22_GL_FUNCTIONS(FOUND)
#undef FOUND
    /* One call through the table reaches the driver. */
    const GLubyte *version = csb_v22_gl.GetString(GL_VERSION);
    CHECK(version && csb_v22_gl.GetError() == GL_NO_ERROR);
    printf("OpenGL %s\n", (const char *)version);
    SDL_GL_DestroyContext(context);
    CHECK(!csb_v22_gl_api_load());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
