#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include "csb_v22_gl_upscale.h"

#include <stdlib.h>

typedef struct UpscaleState {
    GLuint program, vao, sampler, texture, framebuffer;
    GLint source_uniform, output_uniform;
    int width, height, max_texture, max_viewport[2];
} UpscaleState;

typedef struct HostState {
    GLint draw_fbo, read_fbo, viewport[4], program, vao, active, texture, sampler;
    GLint unpack_buffer, polygon[2], clip_count;
    GLboolean color_mask[4], blend, depth, stencil, scissor, cull, discard;
    GLboolean srgb, dither, logic, coverage, alpha_coverage, sample_mask, clips[32];
} HostState;

static const char vertex_source[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0.0,1.0);}";
static const char fragment_source[] =
    "#version 330 core\n"
    "uniform sampler2D source_image; uniform vec2 output_size;"
    "out vec4 result;"
    "vec4 at(ivec2 p,ivec2 n){return texelFetch(source_image,clamp(p,ivec2(0),n-1),0);}"
    "void main(){ivec2 n=textureSize(source_image,0);"
    "if(all(equal(n,ivec2(output_size)))){result=at(ivec2(gl_FragCoord.xy),n);return;}"
    "vec2 p=gl_FragCoord.xy*vec2(n)/output_size-0.5;"
    "ivec2 base=ivec2(floor(p));vec2 f=fract(p);"
    "vec4 a=at(base,n),b=at(base+ivec2(1,0),n),"
    "c=at(base+ivec2(0,1),n),d=at(base+ivec2(1,1),n);"
    /* Ease interpolation across strong color boundaries to reduce bleeding.
     * Flat regions retain ordinary bilinear interpolation. */
    "float cx=max(length(a.rgb-b.rgb),length(c.rgb-d.rgb));"
    "float cy=max(length(a.rgb-c.rgb),length(b.rgb-d.rgb));"
    "f.x=mix(f.x,smoothstep(0.0,1.0,f.x),smoothstep(0.18,0.65,cx));"
    "f.y=mix(f.y,smoothstep(0.0,1.0,f.y),smoothstep(0.18,0.65,cy));"
    "result=mix(mix(a,b,f.x),mix(c,d,f.x),f.y);}";

static GLuint compile_shader(GLenum type, const char *source)
{
    GLuint shader=glCreateShader(type);
    GLint ok=0;
    if (!shader) return 0;
    glShaderSource(shader,1,&source,NULL);
    glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) { glDeleteShader(shader); return 0; }
    return shader;
}

static void enable(GLenum cap, GLboolean value)
{
    if (value) glEnable(cap); else glDisable(cap);
}

static int capture_host(HostState *h)
{
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&h->draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&h->read_fbo);
    glGetIntegerv(GL_VIEWPORT,h->viewport);
    glGetIntegerv(GL_CURRENT_PROGRAM,&h->program);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&h->vao);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&h->active);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&h->texture);
    glGetIntegerv(GL_SAMPLER_BINDING,&h->sampler);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&h->unpack_buffer);
    glGetIntegerv(GL_POLYGON_MODE,h->polygon);
    glGetBooleani_v(GL_COLOR_WRITEMASK,0,h->color_mask);
    h->blend=glIsEnabledi(GL_BLEND,0);
    h->depth=glIsEnabled(GL_DEPTH_TEST); h->stencil=glIsEnabled(GL_STENCIL_TEST);
    h->scissor=glIsEnabled(GL_SCISSOR_TEST); h->cull=glIsEnabled(GL_CULL_FACE);
    h->discard=glIsEnabled(GL_RASTERIZER_DISCARD);
    h->srgb=glIsEnabled(GL_FRAMEBUFFER_SRGB); h->dither=glIsEnabled(GL_DITHER);
    h->logic=glIsEnabled(GL_COLOR_LOGIC_OP);
    h->coverage=glIsEnabled(GL_SAMPLE_COVERAGE);
    h->alpha_coverage=glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE);
    h->sample_mask=glIsEnabled(GL_SAMPLE_MASK);
    glGetIntegerv(GL_MAX_CLIP_DISTANCES,&h->clip_count);
    if (h->clip_count>32) { glActiveTexture((GLenum)h->active); return 0; }
    for (int i=0;i<h->clip_count;++i) h->clips[i]=glIsEnabled(GL_CLIP_DISTANCE0+i);
    return 1;
}

static void restore_host(const HostState *h)
{
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,(GLuint)h->draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,(GLuint)h->read_fbo);
    glViewport(h->viewport[0],h->viewport[1],h->viewport[2],h->viewport[3]);
    glUseProgram((GLuint)h->program);
    glBindVertexArray((GLuint)h->vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,(GLuint)h->texture);
    glBindSampler(0,(GLuint)h->sampler);
    glActiveTexture((GLenum)h->active);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,(GLuint)h->unpack_buffer);
    glPolygonMode(GL_FRONT_AND_BACK,(GLenum)h->polygon[0]);
    glColorMaski(0,h->color_mask[0],h->color_mask[1],h->color_mask[2],h->color_mask[3]);
    if (h->blend) glEnablei(GL_BLEND,0); else glDisablei(GL_BLEND,0);
    enable(GL_DEPTH_TEST,h->depth); enable(GL_STENCIL_TEST,h->stencil);
    enable(GL_SCISSOR_TEST,h->scissor); enable(GL_CULL_FACE,h->cull);
    enable(GL_RASTERIZER_DISCARD,h->discard); enable(GL_FRAMEBUFFER_SRGB,h->srgb);
    enable(GL_DITHER,h->dither); enable(GL_COLOR_LOGIC_OP,h->logic);
    enable(GL_SAMPLE_COVERAGE,h->coverage);
    enable(GL_SAMPLE_ALPHA_TO_COVERAGE,h->alpha_coverage);
    enable(GL_SAMPLE_MASK,h->sample_mask);
    for (int i=0;i<h->clip_count;++i) enable(GL_CLIP_DISTANCE0+i,h->clips[i]);
}

int csb_v22_gl_upscale_open(CSB_V22_GLUpscale *pass)
{
    UpscaleState *s;
    GLuint vs=0,fs=0;
    GLint ok=0;
    if (!pass || pass->state || !(s=calloc(1,sizeof(*s)))) return 0;
    vs=compile_shader(GL_VERTEX_SHADER,vertex_source);
    fs=compile_shader(GL_FRAGMENT_SHADER,fragment_source);
    if (!vs || !fs || !(s->program=glCreateProgram())) goto fail;
    glAttachShader(s->program,vs); glAttachShader(s->program,fs);
    glLinkProgram(s->program);
    glGetProgramiv(s->program,GL_LINK_STATUS,&ok);
    if (!ok) goto fail;
    s->source_uniform=glGetUniformLocation(s->program,"source_image");
    s->output_uniform=glGetUniformLocation(s->program,"output_size");
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&s->max_texture);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS,s->max_viewport);
    glGenVertexArrays(1,&s->vao);
    glGenSamplers(1,&s->sampler);
    if (s->sampler) {
        glSamplerParameteri(s->sampler,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glSamplerParameteri(s->sampler,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    }
    if (!s->vao || !s->sampler || s->source_uniform<0 || s->output_uniform<0) goto fail;
    glDeleteShader(vs); glDeleteShader(fs);
    pass->state=s;
    return 1;
fail:
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    if (s->program) glDeleteProgram(s->program);
    if (s->vao) glDeleteVertexArrays(1,&s->vao);
    if (s->sampler) glDeleteSamplers(1,&s->sampler);
    free(s);
    return 0;
}

/* Called with texture unit zero active and unpack buffer detached. */
static int resize_target(UpscaleState *s, int width, int height)
{
    GLuint texture=0,fbo=0;
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if (!texture || !fbo || glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) {
        if (fbo) glDeleteFramebuffers(1,&fbo);
        if (texture) glDeleteTextures(1,&texture);
        return 0;
    }
    if (s->framebuffer) glDeleteFramebuffers(1,&s->framebuffer);
    if (s->texture) glDeleteTextures(1,&s->texture);
    s->framebuffer=fbo; s->texture=texture; s->width=width; s->height=height;
    return 1;
}

unsigned int csb_v22_gl_upscale_draw(CSB_V22_GLUpscale *pass,
    unsigned int source, int sw, int sh, int width, int height)
{
    UpscaleState *s=pass ? pass->state : NULL;
    HostState host={0};
    GLint actual_w=0,actual_h=0,format=0;
    unsigned result=0;
    if (!s || !source || source==s->texture || sw<=0 || sh<=0 ||
        width<sw || height<sh || width>s->max_texture || height>s->max_texture ||
        width>s->max_viewport[0] || height>s->max_viewport[1] ||
        !glIsTexture(source) || !capture_host(&host)) return 0;
    glBindTexture(GL_TEXTURE_2D,source);
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&actual_w);
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&actual_h);
    glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
    if (actual_w!=sw || actual_h!=sh || format!=GL_RGBA8) goto done;
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
    if ((s->width!=width || s->height!=height) && !resize_target(s,width,height)) goto done;
    glBindFramebuffer(GL_FRAMEBUFFER,s->framebuffer);
    glViewport(0,0,width,height);
    glDisablei(GL_BLEND,0);
    glDisable(GL_DEPTH_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE); glDisable(GL_RASTERIZER_DISCARD);
    glDisable(GL_FRAMEBUFFER_SRGB); glDisable(GL_DITHER); glDisable(GL_COLOR_LOGIC_OP);
    glDisable(GL_SAMPLE_COVERAGE); glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_SAMPLE_MASK);
    for (int i=0;i<host.clip_count;++i) glDisable(GL_CLIP_DISTANCE0+i);
    glColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glUseProgram(s->program); glBindVertexArray(s->vao);
    glBindTexture(GL_TEXTURE_2D,source); glBindSampler(0,s->sampler);
    glUniform1i(s->source_uniform,0);
    glUniform2f(s->output_uniform,(float)width,(float)height);
    glDrawArrays(GL_TRIANGLES,0,3);
    result=s->texture;
done:
    restore_host(&host);
    return result;
}

void csb_v22_gl_upscale_close(CSB_V22_GLUpscale *pass)
{
    UpscaleState *s=pass ? pass->state : NULL;
    if (!s) return;
    if (s->framebuffer) glDeleteFramebuffers(1,&s->framebuffer);
    if (s->texture) glDeleteTextures(1,&s->texture);
    if (s->vao) glDeleteVertexArrays(1,&s->vao);
    if (s->program) glDeleteProgram(s->program);
    if (s->sampler) glDeleteSamplers(1,&s->sampler);
    free(s); pass->state=NULL;
}
