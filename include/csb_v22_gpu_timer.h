#ifndef FIRESTAFF_CSB_V22_GPU_TIMER_H
#define FIRESTAFF_CSB_V22_GPU_TIMER_H

/* Desktop GL 3.3 timer queries belong to the current context. Never wait
 * for a result. The caller must destroy the ring in its owning context. */
#ifndef FIRESTAFF_CSB_V22_GL_API_H
/* Callers without the entry point table link the system library. */
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#endif
#include <stdio.h>
#include <string.h>

enum { CSB_V22_GPU_TIMER_SLOTS = 8 };
typedef struct CSB_V22_GpuTimer {
    GLuint query[CSB_V22_GPU_TIMER_SLOTS];
    unsigned char pending[CSB_V22_GPU_TIMER_SLOTS];
    int initialized, active, cursor, query_buffer_supported;
} CSB_V22_GpuTimer;

/* Some drivers return an absolute timestamp or zero for elapsed queries.
 * Such values cannot guide a per-frame resolution controller. */
static inline int csb_v22_gpu_timer_sample_usable(double ms)
{
    return ms > 0.0 && ms < 1000.0;
}

static inline int csb_v22_gpu_timer_init(CSB_V22_GpuTimer *timer)
{
    int major=0,minor=0;
    const char *version=(const char *)glGetString(GL_VERSION);
    if (!timer || !version || sscanf(version,"%d.%d",&major,&minor)!=2 ||
        major<3 || (major==3 && minor<3)) return 0;
    memset(timer,0,sizeof(*timer));
    timer->active=-1;
    timer->query_buffer_supported=major>4 || (major==4 && minor>=4);
    if (!timer->query_buffer_supported) {
        GLint count=0;
        glGetIntegerv(GL_NUM_EXTENSIONS,&count);
        for (GLint i=0;i<count;++i) {
            const char *extension=(const char *)glGetStringi(GL_EXTENSIONS,(GLuint)i);
            if (extension && !strcmp(extension,"GL_ARB_query_buffer_object")) {
                timer->query_buffer_supported=1;
                break;
            }
        }
    }
    glGenQueries(CSB_V22_GPU_TIMER_SLOTS,timer->query);
    for (int i=0;i<CSB_V22_GPU_TIMER_SLOTS;++i) {
        if (!timer->query[i]) {
            glDeleteQueries(CSB_V22_GPU_TIMER_SLOTS,timer->query);
            memset(timer,0,sizeof(*timer));
            return 0;
        }
    }
    timer->initialized=1;
    return 1;
}

/* Return at most one completed sample, oldest first. Query-buffer bindings
 * reinterpret result pointers as offsets, so temporarily unbind and restore. */
static inline int csb_v22_gpu_timer_poll(CSB_V22_GpuTimer *timer,double *ms)
{
    GLint buffer=0,available=0;
    GLuint64 ns=0;
    if (!timer || !timer->initialized || !ms) return 0;
    int slot=timer->cursor;
    for (int n=0;n<CSB_V22_GPU_TIMER_SLOTS;++n) {
        int i=(slot+n)%CSB_V22_GPU_TIMER_SLOTS;
        if (!timer->pending[i]) continue;
        if (timer->query_buffer_supported) {
            glGetIntegerv(GL_QUERY_BUFFER_BINDING,&buffer);
            glBindBuffer(GL_QUERY_BUFFER,0);
        }
        glGetQueryObjectiv(timer->query[i],GL_QUERY_RESULT_AVAILABLE,&available);
        if (available) glGetQueryObjectui64v(timer->query[i],GL_QUERY_RESULT,&ns);
        if (timer->query_buffer_supported) glBindBuffer(GL_QUERY_BUFFER,(GLuint)buffer);
        if (!available) return 0;
        timer->pending[i]=0;
        *ms=(double)ns/1000000.0;
        return 1;
    }
    return 0;
}

static inline int csb_v22_gpu_timer_begin(CSB_V22_GpuTimer *timer)
{
    GLint current=0;
    if (!timer || !timer->initialized || timer->active>=0) return 0;
    int i=timer->cursor;
    if (timer->pending[i]) return 0;
    /* SDL or another renderer may already own the elapsed-query target. */
    glGetQueryiv(GL_TIME_ELAPSED,GL_CURRENT_QUERY,&current);
    if (current) return 0;
    glBeginQuery(GL_TIME_ELAPSED,timer->query[i]);
    glGetQueryiv(GL_TIME_ELAPSED,GL_CURRENT_QUERY,&current);
    if ((GLuint)current!=timer->query[i]) return 0;
    timer->active=i;
    return 1;
}

static inline void csb_v22_gpu_timer_end(CSB_V22_GpuTimer *timer)
{
    if (!timer || !timer->initialized || timer->active<0) return;
    glEndQuery(GL_TIME_ELAPSED);
    timer->pending[timer->active]=1;
    timer->cursor=(timer->active+1)%CSB_V22_GPU_TIMER_SLOTS;
    timer->active=-1;
}

static inline void csb_v22_gpu_timer_destroy(CSB_V22_GpuTimer *timer)
{
    if (!timer) return;
    if (timer->initialized) {
        csb_v22_gpu_timer_end(timer);
        glDeleteQueries(CSB_V22_GPU_TIMER_SLOTS,timer->query);
    }
    memset(timer,0,sizeof(*timer));
}
#endif
