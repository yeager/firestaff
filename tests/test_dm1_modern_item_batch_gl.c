/* Run the CPU/GL item comparisons in one process, on one renderer.
 *
 * Every item test below is the same source as its own dm1_modern_*_render_gl
 * test, with the same frames and checks. Only the window, the context and the
 * compiled scene shader are shared, as they are while the game runs. Name one
 * or more tests on the command line to run only those. */
#define DM1_GL_TEST_BATCH 1
#include "dm1_modern_gl_test_host.h"
#include <stdio.h>
#include <string.h>

#define DM1_GL_BATCH_TEST(name) int dm1_gl_batch_##name(void);
#include "dm1_modern_item_batch_tests.h"
#undef DM1_GL_BATCH_TEST

static const struct { const char *name; int (*run)(void); } tests[]={
#define DM1_GL_BATCH_TEST(name) {#name,dm1_gl_batch_##name},
#include "dm1_modern_item_batch_tests.h"
#undef DM1_GL_BATCH_TEST
};
enum { COUNT=sizeof(tests)/sizeof(tests[0]) };
static Dm1ModernGl shared;
static int opened;

int dm1_modern_gl_test_open(Dm1ModernGl *gl,const char *title,int width,int height)
{
 (void)title;
 /* An earlier test may have failed halfway, so restore what tests change. */
 if(!shared.state||!dm1_modern_gl_resize(&shared,width,height)||
    !dm1_modern_gl_set_supersampling(&shared,1))return 0;
 dm1_modern_gl_temporal_reset(&shared);
 *gl=shared;opened=1;
 return 1;
}

void dm1_modern_gl_test_close(Dm1ModernGl *gl){gl->state=NULL;}

static int selected(const char *name,int argc,char **argv)
{
 if(argc<2)return 1;
 for(int i=1;i<argc;i++)if(!strcmp(argv[i],name))return 1;
 return 0;
}

int main(int argc,char **argv)
{
 unsigned ran=0,failed=0;
 SDL_Window *window;SDL_GLContext context;
 setvbuf(stdout,NULL,_IOLBF,0);
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 Uint64 start=SDL_GetTicks();
 window=SDL_CreateWindow("Item mesh tests",448,272,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&shared,448,272))return 77;
 printf("GL timing batch set-up: %llu ms\n",(unsigned long long)(SDL_GetTicks()-start));
 for(unsigned i=0;i<COUNT;i++){
  if(!selected(tests[i].name,argc,argv))continue;
  start=SDL_GetTicks();opened=0;
  int result=tests[i].run();
  /* A test that never drew has compared nothing. */
  int ok=result==0&&opened;
  printf("GL timing batch %s: %llu ms\n",tests[i].name,(unsigned long long)(SDL_GetTicks()-start));
  if(ok)printf("PASS %s\n",tests[i].name);
  else{printf("FAIL %s: code %d%s\n",tests[i].name,result,opened?"":", no renderer");++failed;}
  ++ran;
 }
 dm1_modern_gl_destroy(&shared);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
 printf("%u of %u item tests passed\n",ran-failed,ran);
 return !ran||failed;
}
