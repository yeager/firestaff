/* Hidden window, GL context and renderer for one Modern item test.
 *
 * Alone, a test owns all three. In the batch program (DM1_GL_TEST_BATCH) the
 * tests take turns with one renderer: Apple's software OpenGL needs over ten
 * minutes before the scene shader has drawn its first item mesh, and a new
 * process pays that again. */
#ifndef DM1_MODERN_GL_TEST_HOST_H
#define DM1_MODERN_GL_TEST_HOST_H
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>

#ifdef DM1_GL_TEST_BATCH
int dm1_modern_gl_test_open(Dm1ModernGl *gl,const char *title,int width,int height);
void dm1_modern_gl_test_close(Dm1ModernGl *gl);
#else
static SDL_Window *testHostWindow;
static SDL_GLContext testHostContext;

static int dm1_modern_gl_test_open(Dm1ModernGl *gl,const char *title,int width,int height)
{
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 0;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 0;
 testHostWindow=SDL_CreateWindow(title,width,height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 return testHostWindow&&(testHostContext=SDL_GL_CreateContext(testHostWindow))&&
        dm1_modern_gl_create(gl,width,height);
}

static void dm1_modern_gl_test_close(Dm1ModernGl *gl)
{
 dm1_modern_gl_destroy(gl);SDL_GL_DestroyContext(testHostContext);
 SDL_DestroyWindow(testHostWindow);SDL_Quit();
}
#endif
#endif
