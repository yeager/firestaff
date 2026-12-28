#include "csb_v22_gpu_timer.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    CSB_V22_GpuTimer timer={0};
    GLuint host=0,buffer=0;
    GLint current=0,binding=0;
    double ms=0;
    int result=1,count=0,usable=0;
    if (csb_v22_gpu_timer_sample_usable(0.0) ||
        csb_v22_gpu_timer_sample_usable(-1.0) ||
        csb_v22_gpu_timer_sample_usable(1000.0) ||
        csb_v22_gpu_timer_sample_usable(INFINITY) ||
        csb_v22_gpu_timer_sample_usable(NAN) ||
        !csb_v22_gpu_timer_sample_usable(16.0)) return 1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB timer",32,32,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77; goto done; }
    if (!csb_v22_gpu_timer_init(&timer)) goto done;
    /* Never nest or end a query owned by the host. */
    glGenQueries(1,&host);
    glBeginQuery(GL_TIME_ELAPSED,host);
    if (csb_v22_gpu_timer_begin(&timer)) goto done;
    glGetQueryiv(GL_TIME_ELAPSED,GL_CURRENT_QUERY,&current);
    if ((GLuint)current!=host) goto done;
    glEndQuery(GL_TIME_ELAPSED);
    /* Fill the ring without polling. A full ring skips timing. */
    for (int i=0;i<CSB_V22_GPU_TIMER_SLOTS;++i) {
        if (!csb_v22_gpu_timer_begin(&timer)) goto done;
        glClearColor((float)i/8,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        csb_v22_gpu_timer_end(&timer);
    }
    if (csb_v22_gpu_timer_begin(&timer)) goto done;
    glFinish(); /* Test only. Production polls availability without waiting. */
    if (timer.query_buffer_supported) {
        glGenBuffers(1,&buffer);
        glBindBuffer(GL_QUERY_BUFFER,buffer);
        glBufferData(GL_QUERY_BUFFER,64,NULL,GL_STATIC_READ);
    }
    while (csb_v22_gpu_timer_poll(&timer,&ms)) {
        if (ms<0) goto done;
        /* Some Mesa drivers report an absolute timestamp for the first
         * elapsed query. The scale policy discards samples >= 1000 ms. */
        if (csb_v22_gpu_timer_sample_usable(ms)) ++usable;
        ++count;
    }
    if (timer.query_buffer_supported) {
        glGetIntegerv(GL_QUERY_BUFFER_BINDING,&binding);
        if ((GLuint)binding!=buffer) goto done;
        glBindBuffer(GL_QUERY_BUFFER,0);
    }
    if (count!=CSB_V22_GPU_TIMER_SLOTS || !usable || glGetError()!=GL_NO_ERROR) goto done;
    printf("CSB GPU timer: %d asynchronous samples (%d usable), host query and buffer preserved\n",
           count,usable);
    result=0;
done:
    if (context) {
        csb_v22_gpu_timer_destroy(&timer);
        if (host) glDeleteQueries(1,&host);
        if (buffer) glDeleteBuffers(1,&buffer);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
