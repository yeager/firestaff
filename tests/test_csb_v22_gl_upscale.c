/* Standalone GL pass checks. The 2x2 source makes interpolation and GL row
 * orientation observable without depending on a particular game scene. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_upscale.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr,"upscale line %d: %s (%s)\n",__LINE__,#expr,SDL_GetError()); \
    goto done; } } while (0)

int main(void)
{
    static const unsigned char pixels[16]={
        0,0,0,255, 255,0,0,255, 0,255,0,255, 255,255,0,255
    };
    unsigned char result[4*4*4]={0};
    CSB_V22_GLUpscale pass={0};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint source=0, other=0, vao=0, fbo=0, buffer=0, sampler=0, same=0, scaled=0;
    GLint value=0, viewport[4], polygon[2];
    GLboolean mask[4];
    int status=1;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB upscale test",32,32,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { status=77; goto done; }
    glGenTextures(1,&source); glBindTexture(GL_TEXTURE_2D,source);
    /* Deliberately leave default mipmap filtering on the source. */
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    glGenTextures(1,&other);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,other);
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo); /* distinct read/draw bindings */
    glGenBuffers(1,&buffer); glBindBuffer(GL_PIXEL_UNPACK_BUFFER,buffer);
    glBufferData(GL_PIXEL_UNPACK_BUFFER,16,NULL,GL_STATIC_DRAW);
    glGenSamplers(1,&sampler); glBindSampler(0,sampler);
    glViewport(2,3,7,9); glEnable(GL_SCISSOR_TEST); glScissor(0,0,1,1);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glEnablei(GL_BLEND,0);
    glEnable(GL_SAMPLE_COVERAGE); glSampleCoverage(0.0f,GL_FALSE);
    glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE); glEnable(GL_SAMPLE_MASK); glSampleMaski(0,0);
    glColorMaski(0,GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    CHECK(glGetError()==GL_NO_ERROR && csb_v22_gl_upscale_open(&pass));
    same=csb_v22_gl_upscale_draw(&pass,source,2,2,2,2);
    CHECK(same && same!=source);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&value); CHECK(value==(GLint)fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&value); CHECK(value==0);
    glGetIntegerv(GL_VIEWPORT,viewport);
    CHECK(viewport[0]==2 && viewport[1]==3 && viewport[2]==7 && viewport[3]==9);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&value); CHECK(value==GL_TEXTURE3);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&value); CHECK(value==(GLint)other);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&value); CHECK(value==(GLint)source);
    glGetIntegerv(GL_SAMPLER_BINDING,&value); CHECK(value==(GLint)sampler);
    glActiveTexture(GL_TEXTURE3);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&value); CHECK(value==(GLint)vao);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&value); CHECK(value==(GLint)buffer);
    glGetIntegerv(GL_POLYGON_MODE,polygon); CHECK(polygon[0]==GL_LINE);
    glGetBooleani_v(GL_COLOR_WRITEMASK,0,mask);
    CHECK(!mask[0] && mask[1] && !mask[2] && mask[3]);
    CHECK(glIsEnabled(GL_SCISSOR_TEST) && glIsEnabled(GL_DEPTH_TEST) &&
          glIsEnabled(GL_CULL_FACE) && glIsEnabledi(GL_BLEND,0) &&
          glIsEnabled(GL_SAMPLE_COVERAGE) && glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE) &&
          glIsEnabled(GL_SAMPLE_MASK));
    glBindTexture(GL_TEXTURE_2D,same);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,result);
    glBindTexture(GL_TEXTURE_2D,other);
    CHECK(glGetError()==GL_NO_ERROR && !memcmp(result,pixels,sizeof(pixels)));
    CHECK(!csb_v22_gl_upscale_draw(&pass,source,3,2,4,4) &&
          !csb_v22_gl_upscale_draw(&pass,same,2,2,4,4) &&
          !csb_v22_gl_upscale_draw(&pass,source,2,2,1,4) &&
          glIsTexture(same));
    scaled=csb_v22_gl_upscale_draw(&pass,source,2,2,4,4);
    CHECK(scaled && scaled!=same && !glIsTexture(same));
    glBindTexture(GL_TEXTURE_2D,scaled);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,result);
    CHECK(glGetError()==GL_NO_ERROR);
    CHECK(!memcmp(result,pixels,4) && !memcmp(result+3*4,pixels+4,4) &&
          !memcmp(result+12*4,pixels+8,4) && !memcmp(result+15*4,pixels+12,4));
    /* Interior texels blend, with eased weights across the strong edge. */
    CHECK(result[(1*4+1)*4]>=39 && result[(1*4+1)*4]<=41 &&
          result[(1*4+1)*4+1]>=39 && result[(1*4+1)*4+1]<=41 &&
          result[(2*4+2)*4]>=214 && result[(2*4+2)*4]<=216 &&
          result[(2*4+2)*4+3]==255);
    glBindTexture(GL_TEXTURE_2D,other); /* release result before close */
    csb_v22_gl_upscale_close(&pass);
    CHECK(!pass.state && !glIsTexture(scaled) && glIsTexture(source));
    status=0;
    puts("CSB GL upscale: exact 1:1, bounded edge interpolation and host state OK");
done:
    csb_v22_gl_upscale_close(&pass);
    if (context) {
        if (sampler) glDeleteSamplers(1,&sampler);
        if (buffer) glDeleteBuffers(1,&buffer);
        if (fbo) glDeleteFramebuffers(1,&fbo);
        if (vao) glDeleteVertexArrays(1,&vao);
        if (other) glDeleteTextures(1,&other);
        if (source) glDeleteTextures(1,&source);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
