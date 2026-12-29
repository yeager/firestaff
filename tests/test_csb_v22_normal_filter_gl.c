/* Exercise the production normal-filter GLSL on a one-pixel framebuffer. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char fragment[] =
    "#version 330 core\n"
    "uniform float r,l,footprint; uniform int use_mip,mode,layer,masked;"
    "uniform vec3 stone,source,footprint_dx,footprint_dy; uniform sampler2D details; out vec4 color;\n"
#include "../src/csb_gpu/csb_v22_normal_filter_glsl.inc"
#include "../src/csb_gpu/csb_v22_material_tint_glsl.inc"
    "void main(){if(mode==13){color=vec4(vec3(source_ceiling_depth_bounce(l,r)*0.5),1);return;}if(mode==12){color=vec4(vec3(source_floor_far_bounce(l,r)),1);return;}if(mode==11){color=vec4(vec3(source_floor_near_bounce(l,r)),1);return;}if(mode==10){color=vec4(vec3(source_masonry_side_bounce(l,r)),1);return;}if(mode==9){color=vec4(vec3(source_masonry_front_bounce(l,r)*0.5),1);return;}if(mode==7){color=vec4(vec3(source_ceiling_bounce_spread(l)*0.5),1);return;}if(mode==6){color=vec4(vec3(source_masonry_ceiling_bounce(l,r)),1);return;}if(mode==5){color=vec4(vec3(source_masonry_grazing_bounce(l,r)),1);return;}if(mode==4){color=vec4(source_masonry_indirect(source,stone),1);return;}"
    "if(mode==8){color=vec4(vec3(100.0*ceiling_grain_footprint("
    "footprint_dx,footprint_dy,footprint,layer)),1);return;}"
    "if(mode==3){color=vec4(vec3(100.0*ceiling_pixel_footprint("
    "footprint_dx,footprint_dy,footprint)),1);return;}"
    "if(mode==2){color=vec4(shared_material_tint(stone,source,layer,masked),1);return;}"
    "if(mode!=0){vec3 n=ceiling_filtered_normal(normalize(vec3(0.6,0.0,0.8)),footprint);"
    "color=vec4(n*0.5+0.5,1);return;}float n=use_mip!=0?filtered_normal_length(textureLod(details,vec2(0.5),1.0).rgb):l;"
    "color=vec4(filtered_roughness(r,n),n,0,1);}\n";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}\n";

static GLuint compile_shader(GLenum type, const char *source)
{
    GLuint shader=glCreateShader(type);
    GLint ok=0;
    glShaderSource(shader,1,&source,NULL);
    glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader,sizeof(log),NULL,log);
        fprintf(stderr,"%s\n",log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

int main(void)
{
    static const float cases[][2]={{0.08f,1},{0.5f,1},{0.4f,1.02f},
        {0.15f,0.95f},{0.4f,0.8f},{0.7f,0.5f},{1.0f,0.1f},{0.1f,0}};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,texture=0,detail=0;
    GLint linked=0;
    int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB normal filter",16,16,
                                  SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;
        goto cleanup;
    }
    vs=compile_shader(GL_VERTEX_SHADER,vertex);
    fs=compile_shader(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto cleanup;
    program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto cleanup;
    glGenTextures(1,&texture); glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glViewport(0,0,1,1); glUseProgram(program);
    glDisable(GL_DITHER); glDisable(GL_FRAMEBUFFER_SRGB);
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
        float r=cases[i][0], l=cases[i][1];
        float variance=fminf(fmaxf((1-l)/fmaxf(l,0.5f),0),0.25f);
        float alpha=r*r;
        int expected=(int)lroundf(255*sqrtf(sqrtf(fminf(alpha*alpha+variance,1))));
        unsigned char pixel[4]={0};
        glUniform1f(glGetUniformLocation(program,"r"),r);
        glUniform1f(glGetUniformLocation(program,"l"),l);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        if (glGetError()!=GL_NO_ERROR || abs((int)pixel[0]-expected)>1) {
            fprintf(stderr,"normal filter case %u: got %u expected %d\n",i,pixel[0],expected);
            goto cleanup;
        }
    }
    /* Opposing tangent normals shorten in the generated mip. */
    {
        const unsigned char normals[16]={204,128,230,128,51,128,230,128,
                                         51,128,230,128,204,128,230,128};
        unsigned char pixel[4]={0};
        /* Include half a decoded RGBA8 step in the length bound. */
        float nx=2.0f/255.0f, ny=2.0f/255.0f, nz=206.0f/255.0f;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        float variance=fminf((1-len)/fmaxf(len,0.5f),0.25f);
        int expected=(int)lroundf(255*sqrtf(sqrtf(0.04f*0.04f+variance)));
        glGenTextures(1,&detail); glBindTexture(GL_TEXTURE_2D,detail);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,normals);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glUniform1i(glGetUniformLocation(program,"use_mip"),1);
        glUniform1f(glGetUniformLocation(program,"r"),0.2f);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        if (glGetError()!=GL_NO_ERROR || abs((int)pixel[0]-expected)>3 ||
            abs((int)pixel[1]-(int)lroundf(255*len))>2) {
            fprintf(stderr,"normal mip: got %u,%u expected %d,%.1f\n",
                    pixel[0],pixel[1],expected,255*len);
            goto cleanup;
        }
    }
    /* Mip generation over four equal normals cannot introduce variance.
     * The first two directions encode normalized (1,1,1) and (3,-2,10).
     * The third uses a sampled shared iron-door normal and roughness. */
    {
        static const unsigned char uniform_normals[][4]={
            {201,201,201,26}, {163,104,247,51}, {31,82,196,136}
        };
        for (unsigned i=0;i<sizeof(uniform_normals)/sizeof(uniform_normals[0]);++i) {
            unsigned char normals[16],pixel[4]={0};
            for (int k=0;k<16;++k) normals[k]=uniform_normals[i][k%4];
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,2,2,GL_RGBA,GL_UNSIGNED_BYTE,normals);
            glGenerateMipmap(GL_TEXTURE_2D);
            glUniform1f(glGetUniformLocation(program,"r"),uniform_normals[i][3]/255.0f);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            if (glGetError()!=GL_NO_ERROR || pixel[0]!=uniform_normals[i][3] || pixel[1]!=255) {
                fprintf(stderr,"Uniform normal mip %u: roughness %u expected %u, length %u\n",
                        i,pixel[0],uniform_normals[i][3],pixel[1]);
                goto cleanup;
            }
        }
    }
    /* Near detail survives and distant ceiling slopes converge toward
     * the geometric normal. Check the transition as well as both limits. */
    {
        static const float footprints[]={0.0f,0.001f,0.0045f,0.008f,0.1f};
        for (unsigned i=0;i<sizeof(footprints)/sizeof(footprints[0]);++i) {
            float t=fminf(1.0f,fmaxf(0.0f,(footprints[i]-0.001f)/0.007f));
            float scale=1.0f-0.88f*t*t*(3.0f-2.0f*t);
            float x=0.6f*scale,z=0.8f,inv=1.0f/sqrtf(x*x+z*z);
            unsigned char pixel[4]={0};
            glUniform1i(glGetUniformLocation(program,"mode"),1);
            glUniform1f(glGetUniformLocation(program,"footprint"),footprints[i]);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            if (glGetError()!=GL_NO_ERROR ||
                abs((int)pixel[0]-(int)lroundf(255*(x*inv*0.5f+0.5f)))>1 ||
                abs((int)pixel[2]-(int)lroundf(255*(z*inv*0.5f+0.5f)))>1)
                goto cleanup;
        }
    }
    /* A two-to-one grazing sample spans 0.004 units at 1K. At 2K,
     * the finer diagonal grain reaches the same filter weight earlier. */
    for (int size=1024;size<=2048;size*=2) {
        unsigned char pixel[4]={0};
        float relative=size==2048?0.70f+0.30f*sqrtf(8.0f):1.0f;
        int expected=(int)lroundf(255*0.4f*relative);
        glUniform1i(glGetUniformLocation(program,"mode"),8);
        glUniform1i(glGetUniformLocation(program,"layer"),size);
        glUniform1f(glGetUniformLocation(program,"footprint"),2.0f);
        glUniform3f(glGetUniformLocation(program,"footprint_dx"),0.004f,0,0);
        glUniform3f(glGetUniformLocation(program,"footprint_dy"),0,0,0.008f);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        if (glGetError()!=GL_NO_ERROR || abs((int)pixel[0]-expected)>1)
            goto cleanup;
    }
    /* A long grazing footprint should retain detail across its short axis,
     * bounded by the actual anisotropic sampler capability. */
    {
        static const struct {
            float dx[3],dy[3],anisotropy,expected;
        } footprints[]={
            {{0.001f,0,0},{0,0,0.008f},8,0.001f},
            {{0.001f,0,0},{0,0,0.032f},8,0.004f},
            {{0.001f,0,0},{0,0,0.008f},1,0.008f},
            {{0.003f,0,0},{0.003f,0,0.004f},2,0.002695f},
            {{0,0,0},{0,0,0},8,0}
        };
        glUniform1i(glGetUniformLocation(program,"mode"),3);
        for (unsigned i=0;i<sizeof(footprints)/sizeof(footprints[0]);++i) {
            unsigned char pixel[4]={0};
            glUniform3fv(glGetUniformLocation(program,"footprint_dx"),1,footprints[i].dx);
            glUniform3fv(glGetUniformLocation(program,"footprint_dy"),1,footprints[i].dy);
            glUniform1f(glGetUniformLocation(program,"footprint"),footprints[i].anisotropy);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            int expected=(int)lroundf(25500.0f*footprints[i].expected);
            if (glGetError()!=GL_NO_ERROR || abs((int)pixel[0]-expected)>1) {
                fprintf(stderr,"ceiling footprint %u: %u != %d\n",i,pixel[0],expected);
                goto cleanup;
            }
        }
    }
    /* A neutral source iron palette should suppress the warm shared-map
     * hue, while an unmasked material keeps its authored color. */
    {
        const float stone[3]={0.55f,0.28f,0.12f}, source[3]={0.2f,0.2f,0.2f};
        unsigned char pixels[2][4]={{0}};
        glUniform1i(glGetUniformLocation(program,"mode"),2);
        glUniform1i(glGetUniformLocation(program,"layer"),3);
        glUniform3fv(glGetUniformLocation(program,"stone"),1,stone);
        glUniform3fv(glGetUniformLocation(program,"source"),1,source);
        for (int masked=0;masked<2;++masked) {
            glUniform1i(glGetUniformLocation(program,"masked"),masked);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixels[masked]);
        }
        if (glGetError()!=GL_NO_ERROR ||
            pixels[1][0]-pixels[1][2]>=pixels[0][0]-pixels[0][2] ||
            pixels[1][0]-pixels[1][2]>12) goto cleanup;
    }
    /* Floor and ceiling highlights retain source luminance above the
     * reference. Unmasked materials keep the original gain. */
    {
        static const float levels[]={0.1f,0.344f,0.516f,0.688f,0.9f};
        const float stone[3]={0.2f,0.2f,0.2f};
        glUniform1i(glGetUniformLocation(program,"mode"),2);
        glUniform3fv(glGetUniformLocation(program,"stone"),1,stone);
        for (int layer=0;layer<=1;++layer) for (int masked=0;masked<=1;++masked)
            for (unsigned i=0;i<sizeof(levels)/sizeof(levels[0]);++i) {
                float l=levels[i],source[3]={l,l,l};
                float gain=masked ? fminf(2.2f,fmaxf(0.25f,powf(l/0.344f,1.35f))) :
                                              fminf(1.0f,l/0.344f);
                int expected=(int)lroundf(255*0.2f*gain);
                unsigned char pixel[4]={0};
                glUniform1i(glGetUniformLocation(program,"layer"),layer);
                glUniform1i(glGetUniformLocation(program,"masked"),masked);
                glUniform3fv(glGetUniformLocation(program,"source"),1,source);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
                if (glGetError()!=GL_NO_ERROR || abs((int)pixel[0]-expected)>1) {
                    fprintf(stderr,"horizontal luminance layer %d mask %d level %.3f: %u != %d\n",
                            layer,masked,l,pixel[0],expected);
                    goto cleanup;
                }
            }
    }
    /* Neutral source walls retain indirect luminance while colored walls
     * retain the environment color. Direct torch lighting is separate. */
    {
        const float light[3]={0.8f,0.3f,0.1f};
        const float sources[2][3]={{0.2f,0.2f,0.2f},{0.8f,0.2f,0.1f}};
        float luma=light[0]*0.2126f+light[1]*0.7152f+light[2]*0.0722f;
        glUniform1i(glGetUniformLocation(program,"mode"),4);
        glUniform3fv(glGetUniformLocation(program,"stone"),1,light);
        for (int i=0;i<2;++i) {
            unsigned char pixel[4]={0};
            glUniform3fv(glGetUniformLocation(program,"source"),1,sources[i]);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            for (int c=0;c<3;++c) {
                float expected=i ? light[c] : light[c]*0.18f+luma*0.82f;
                if (glGetError()!=GL_NO_ERROR ||
                    abs((int)pixel[c]-(int)lroundf(255*expected))>1) goto cleanup;
            }
        }
    }
    /* The F31 front-wall fill rises only at intermediate depth. Its
     * source-light scaling keeps the dark palette row dark. */
    {
        static const float depths[]={0.0f,0.5f,1.5f,2.5f,3.5f};
        for (int light=0;light<=1;++light) {
            glUniform1f(glGetUniformLocation(program,"r"),(float)light);
            for (unsigned i=0;i<sizeof(depths)/sizeof(depths[0]);++i) {
                unsigned char pixel[4]={0};
                float expected=(i==2?1.15f:0.60f)*light*0.5f;
                glUniform1i(glGetUniformLocation(program,"mode"),9);
                glUniform1f(glGetUniformLocation(program,"l"),depths[i]);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    abs((int)pixel[0]-(int)lroundf(255*expected))>1) goto cleanup;
            }
        }
    }
    /* The side-wall lobe leaves the near and far source faces alone. */
    {
        static const float depths[]={0.0f,0.5f,1.5f,2.5f,3.5f};
        for (int light=0;light<=1;++light) {
            glUniform1f(glGetUniformLocation(program,"r"),(float)light);
            for (unsigned i=0;i<sizeof(depths)/sizeof(depths[0]);++i) {
                unsigned char pixel[4]={0};
                float expected=i==2?0.30f*light:0.0f;
                glUniform1i(glGetUniformLocation(program,"mode"),10);
                glUniform1f(glGetUniformLocation(program,"l"),depths[i]);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    abs((int)pixel[0]-(int)lroundf(255*expected))>1) goto cleanup;
            }
        }
    }
    /* Near floor fill follows the source light row and ends before
     * the middle-distance floor. */
    {
        static const float depths[]={0.0f,0.5f,1.0f,1.5f,2.5f};
        for (int light=0;light<=1;++light) {
            glUniform1f(glGetUniformLocation(program,"r"),(float)light);
            for (unsigned i=0;i<sizeof(depths)/sizeof(depths[0]);++i) {
                unsigned char pixel[4]={0};
                float expected=(i<2?0.35f:i==2?0.175f:0.0f)*light;
                glUniform1i(glGetUniformLocation(program,"mode"),11);
                glUniform1f(glGetUniformLocation(program,"l"),depths[i]);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    abs((int)pixel[0]-(int)lroundf(255*expected))>1) goto cleanup;
            }
        }
    }
    /* Far fill ends before the horizon and follows the source light. */
    {
        static const float depths[]={1.5f,2.0f,2.4f,2.8f,3.1f,3.4f,4.0f};
        static const float gains[]={0.0f,0.0f,0.9f,0.9f,0.45f,0.0f,0.0f};
        for (int light=0;light<=1;++light) {
            glUniform1f(glGetUniformLocation(program,"r"),(float)light);
            for (unsigned i=0;i<sizeof(depths)/sizeof(depths[0]);++i) {
                unsigned char pixel[4]={0};
                glUniform1i(glGetUniformLocation(program,"mode"),12);
                glUniform1f(glGetUniformLocation(program,"l"),depths[i]);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    abs((int)pixel[0]-(int)lroundf(255*gains[i]*light))>1) goto cleanup;
            }
        }
    }
    /* The source ceiling's extra fill is restricted to intermediate
     * depth. Dark source rows and the near/far artwork stay unchanged. */
    {
        static const float depths[]={0.0f,0.5f,1.0f,1.5f,2.4f,3.5f};
        static const float gains[]={0.0f,0.0f,0.30f,0.60f,0.0f,0.0f};
        for (int light=0;light<=1;++light) {
            glUniform1f(glGetUniformLocation(program,"r"),(float)light);
            for (unsigned i=0;i<sizeof(depths)/sizeof(depths[0]);++i) {
                unsigned char pixel[4]={0};
                glUniform1i(glGetUniformLocation(program,"mode"),13);
                glUniform1f(glGetUniformLocation(program,"l"),depths[i]);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    abs((int)pixel[0]-(int)lroundf(255*gains[i]*light))>1) goto cleanup;
            }
        }
    }
    /* The ceiling's indirect lobe peaks at intermediate light distance. */
    {
        static const float cases[][2]={{0,1},{0.7f,1},{1.1f,1.4f},
            {1.5f,1.8f},{1.95f,1.4f},{2.4f,1},{10,1}};
        glUniform1i(glGetUniformLocation(program,"mode"),7);
        for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            unsigned char pixel[4]={0};
            glUniform1f(glGetUniformLocation(program,"l"),cases[i][0]);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            if (glGetError()!=GL_NO_ERROR ||
                abs((int)pixel[0]-(int)lroundf(127.5f*cases[i][1]))>1) goto cleanup;
        }
    }
    /* Grazing walls gain bounce while key-lit faces and a dark source
     * row do not. Check the midpoint of the smooth transition as well. */
    {
        static const float cases[][3]={{0,1,0.8f},{0.15f,1,0.8f},
            {0.4f,1,0.4f},{0.65f,1,0},{1,1,0},{0,0,0},{0,0.5f,0.4f}};
        glUniform1i(glGetUniformLocation(program,"mode"),5);
        for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            unsigned char pixel[4]={0};
            glUniform1f(glGetUniformLocation(program,"l"),cases[i][0]);
            glUniform1f(glGetUniformLocation(program,"r"),cases[i][1]);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            if (glGetError()!=GL_NO_ERROR ||
                abs((int)pixel[0]-(int)lroundf(255*cases[i][2]))>1) goto cleanup;
        }
    }
    {
        static const float cases[][3]={{0,1,0.8f},{0.4f,1,0.625f},
            {1,1,0.45f},{0,0,0},{1,0.5f,0.225f}};
        glUniform1i(glGetUniformLocation(program,"mode"),6);
        for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            unsigned char pixel[4]={0};
            glUniform1f(glGetUniformLocation(program,"l"),cases[i][0]);
            glUniform1f(glGetUniformLocation(program,"r"),cases[i][1]);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            if (glGetError()!=GL_NO_ERROR ||
                abs((int)pixel[0]-(int)lroundf(255*cases[i][2]))>1) goto cleanup;
        }
    }
    puts("CSB normal filter and source material tint GLSL passed");
    result=0;
cleanup:
    if (context) {
        glDeleteVertexArrays(1,&vao); glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(1,&texture); glDeleteTextures(1,&detail); glDeleteProgram(program);
        glDeleteShader(vs); glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
