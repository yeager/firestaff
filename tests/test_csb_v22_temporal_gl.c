/* Exercise the production temporal resolve with controlled depth boundaries. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>

static const char vertex[] =
    "#version 330 core\n"
    "uniform vec2 offset;out vec2 uv;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "uv=p+offset;gl_Position=vec4(p*2.0-1.0,0,1);}";
static const char fragment[] =
#include "../src/csb_gpu/csb_v22_temporal_glsl.inc"
    ;

static GLuint compile(GLenum type,const char *source)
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
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,tex[5]={0};
    GLint linked=0;
    int result=1;
    float current[36],motion[36],history[36],depth[9],pixel[4];
    static const struct {
        float predicted,old,valid,expected;
    } cases[]={
        {0.5f,0.501f,1,0.65f}, {0.99f,0.991f,1,0.25f},
        {0.99f,0.99003f,1,0.65f}, {0.5f,0.5f,0,0.25f},
        {0.9997f,0.9997f,1,0.65f}, {0.9997f,0.9994f,1,0.25f}
    };
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB temporal resolve",16,16,
                                  SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;
        goto cleanup;
    }
    vs=compile(GL_VERTEX_SHADER,vertex);
    fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs || !(program=glCreateProgram())) goto cleanup;
    glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto cleanup;
    glGenTextures(5,tex);
    for (int i=0;i<5;++i) {
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        /* Only the history color uses linear reconstruction. */
        GLint filter=i==2?GL_LINEAR:GL_NEAREST;
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filter);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    for (int i=0;i<9;++i) {
        for (int c=0;c<4;++c) {
            current[i*4+c]=c==3?1.0f:i==4?0.25f:1.0f;
            history[i*4+c]=c==3?1.0f:0.75f;
        }
    }
    glBindTexture(GL_TEXTURE_2D,tex[0]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,3,3,0,GL_RGBA,GL_FLOAT,current);
    glBindTexture(GL_TEXTURE_2D,tex[2]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,3,3,0,GL_RGBA,GL_FLOAT,history);
    glBindTexture(GL_TEXTURE_2D,tex[4]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[4],0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glViewport(0,0,1,1); glUseProgram(program);
    glUniform1i(glGetUniformLocation(program,"current_hdr"),0);
    glUniform1i(glGetUniformLocation(program,"motion_map"),1);
    glUniform1i(glGetUniformLocation(program,"history_hdr"),2);
    glUniform1i(glGetUniformLocation(program,"history_depth"),3);
    glUniform1f(glGetUniformLocation(program,"history_weight"),0.8f);
    for (unsigned k=0;k<sizeof(cases)/sizeof(cases[0]);++k) {
        for (int i=0;i<9;++i) {
            motion[i*4]=motion[i*4+1]=0;
            /* Match the production motion target's half-float encoding. */
            motion[i*4+2]=1.0f-cases[k].predicted;
            motion[i*4+3]=cases[k].valid;
            depth[i]=cases[k].old;
        }
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,tex[1]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,3,3,0,GL_RGBA,GL_FLOAT,motion);
        glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,tex[3]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,3,3,0,GL_RED,GL_FLOAT,depth);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,tex[0]);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,tex[2]);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
            fabsf(pixel[0]-cases[k].expected)>0.0001f) {
            fprintf(stderr,"Temporal case %u: got %f expected %f\n",
                    k,pixel[0],cases[k].expected);
            goto cleanup;
        }
    }
    /* Reproject 0.3 texels to the right of a silhouette. The right
     * history column belongs to a different surface and must not bleed
     * into the compatible center column. */
    for (int i=0;i<9;++i) {
        motion[i*4]=0.1f; motion[i*4+1]=0.0f;
        motion[i*4+2]=0.5f; motion[i*4+3]=1.0f;
        depth[i]=i%3==2?0.8f:0.5f;
        for (int c=0;c<3;++c) history[i*4+c]=i%3==2?1.0f:0.75f;
    }
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,tex[1]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,3,3,0,GL_RGBA,GL_FLOAT,motion);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,tex[2]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,3,3,0,GL_RGBA,GL_FLOAT,history);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,tex[3]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,3,3,0,GL_RED,GL_FLOAT,depth);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
    if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
        fabsf(pixel[0]-0.53f)>0.0001f) {
        fprintf(stderr,"Temporal silhouette: got %f expected 0.53\n",pixel[0]);
        goto cleanup;
    }
    /* Scaled first frames leave motion untouched. Even with the valid
     * velocity and depth from the silhouette case, only current color
     * may reach the new history. */
    glUniform1f(glGetUniformLocation(program,"history_weight"),0.0f);
    /* Exaggerate a subtexel rounding error to 1/128 of a texel. The
     * scaled scene is linearly filtered, but its temporal copy must
     * still contain the exact center of this cell. */
    glActiveTexture(GL_TEXTURE0);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glUniform2f(glGetUniformLocation(program,"offset"),1.0f/384.0f,0.0f);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
    if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
        fabsf(pixel[0]-0.25f)>0.0001f) {
        fprintf(stderr,"Temporal reset: got %f expected 0.25\n",pixel[0]);
        goto cleanup;
    }
    glUniform2f(glGetUniformLocation(program,"offset"),0.0f,0.0f);
    glUniform1f(glGetUniformLocation(program,"history_weight"),0.8f);
    /* The history depth on a projected plane varies across the four
     * reconstruction taps. Reproject by 3/8 of a texel on each axis.
     * A depth step with the same interpolated depth must stay rejected.
     * With offset t in x and -t in y, the previous color is 0.5+t/8.
     * Blending 80 percent of it with the current 0.25 gives 0.45+t/10. */
    static const struct {
        float predicted,sx,sy,bias,offset;
        int step;
        float expected;
    } planes[]={
        {0.5f,0.02f,-0.01f,0,0.375f,0,0.4875f},
        {0.99f,-0.0015f,0.0004f,0,-0.375f,0,0.4125f},
        {0.5f,0.02f,-0.01f,0.05f,0.375f,0,0.25f},
        {0.5f,0.02f,0,0,0.375f,1,0.25f},
        {0.5f,0,-0.02f,0,0.375f,1,0.25f}
    };
    for (unsigned k=0;k<sizeof(planes)/sizeof(planes[0]);++k) {
        float offset=planes[k].offset;
        for (int i=0;i<9;++i) {
            int x=i%3-1, y=i/3-1;
            motion[i*4]=offset/3; motion[i*4+1]=-offset/3;
            motion[i*4+2]=1.0f-planes[k].predicted; motion[i*4+3]=1.0f;
            for (int c=0;c<3;++c) history[i*4+c]=0.5f+0.25f*x+0.125f*y;
            if (planes[k].step) {
                if (x<0) x=0;
                if (y>0) y=0;
            }
            depth[i]=planes[k].predicted+planes[k].bias+
                     planes[k].sx*(x-offset)+planes[k].sy*(y+offset);
        }
        glActiveTexture(GL_TEXTURE1);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,motion);
        glActiveTexture(GL_TEXTURE2);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,history);
        glActiveTexture(GL_TEXTURE3);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RED,GL_FLOAT,depth);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
            fabsf(pixel[0]-planes[k].expected)>0.0001f) {
            fprintf(stderr,"Temporal plane %u: got %f expected %f\n",
                    k,pixel[0],planes[k].expected);
            goto cleanup;
        }
    }
    /* Near-coincident actors can pass every depth check. At 3/8 of
     * a texel the ranks -1 and -9 even interpolate to the valid -4.
     * Keep each matching tap's weight and the current pixel's owner. */
    static const struct {
        float owner, left, right, weight, expected;
    } owners[]={
        {  1,  1, -2,0.8f,0.50f}, {-1,-1, 1,0.8f,0.50f},
        { -4, -1, -9,0.8f,0.25f}, {-2,-2,-2,0.0f,0.25f},
        {-32,-32,-32,0.8f,0.65f}, { 0, 0, 0,0.8f,0.25f},
        {  1,  0,  1,0.8f,0.40f}
    };
    for (unsigned k=0;k<sizeof(owners)/sizeof(owners[0]);++k) {
        for (int i=0;i<9;++i) {
            motion[i*4]=0.125f; motion[i*4+1]=0.0f;
            motion[i*4+2]=0.5f; motion[i*4+3]=1.0f;
            depth[i]=0.5f;
            current[i*4+3]=owners[k].owner;
            history[i*4+3]=i%3==2?owners[k].right:owners[k].left;
            for (int c=0;c<3;++c) history[i*4+c]=0.75f;
        }
        glUniform1f(glGetUniformLocation(program,"history_weight"),owners[k].weight);
        glActiveTexture(GL_TEXTURE0);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,current);
        glActiveTexture(GL_TEXTURE1);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,motion);
        glActiveTexture(GL_TEXTURE2);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,history);
        glActiveTexture(GL_TEXTURE3);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RED,GL_FLOAT,depth);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
            fabsf(pixel[0]-owners[k].expected)>0.0001f || pixel[3]!=owners[k].owner) {
            fprintf(stderr,"Temporal ownership %u: got %f alpha %f\n",k,pixel[0],pixel[3]);
            goto cleanup;
        }
    }
    /* The history belongs to this pixel. A bright neighbor with a
     * different owner must not let a stale highlight persist. Exercise
     * the lower bound with a stale shadow on the green channel too.
     * Same-owner neighbors still allow both changes. */
    static const struct {float owner,neighbor;} bounds[]={
        {-2,-1},{-1,1},{1,-2},{1,0},{-2,0},{1,1},{-32,-32}
    };
    glUniform1f(glGetUniformLocation(program,"history_weight"),0.8f);
    for (unsigned k=0;k<sizeof(bounds)/sizeof(bounds[0]);++k) {
        for (int i=0;i<9;++i) {
            current[i*4]=i==5?1.0f:0.25f;
            current[i*4+1]=i==3?0.0f:0.75f;
            current[i*4+3]=i==5||i==3?bounds[k].neighbor:bounds[k].owner;
            history[i*4]=0.75f; history[i*4+1]=0.25f;
            history[i*4+3]=bounds[k].owner;
        }
        glActiveTexture(GL_TEXTURE0);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,current);
        glActiveTexture(GL_TEXTURE2);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,history);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        float red=bounds[k].owner==bounds[k].neighbor?0.65f:0.25f;
        if (glGetError()!=GL_NO_ERROR ||
            !(fabsf(pixel[0]-red)<0.0001f && fabsf(pixel[1]-(1-red))<0.0001f &&
              pixel[3]==bounds[k].owner)) {
            fprintf(stderr,"Temporal clamp %u: got %.5f, %.5f, owner %.1f\n",
                    k,pixel[0],pixel[1],pixel[3]);
            goto cleanup;
        }
    }
    /* A reprojected footprint can straddle the previous viewport even
     * when its center is inside. Missing taps must reduce history weight. */
    {
        static const float points[][2]={{0.05f,0.5f},{0.95f,0.5f},
            {0.5f,0.05f},{0.5f,0.95f},{0.05f,0.05f},{0.95f,0.95f}};
        for (int i=0;i<9;++i) {
            motion[4*i]=motion[4*i+1]=0;
            motion[4*i+2]=0.5f;motion[4*i+3]=1;
            depth[i]=0.5f;
            for (int c=0;c<3;++c) history[4*i+c]=0.75f;
            history[4*i+3]=1;
        }
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,tex[1]);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,motion);
        glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,tex[2]);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,history);
        glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,tex[3]);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RED,GL_FLOAT,depth);
        for (unsigned k=0;k<sizeof(points)/sizeof(points[0]);++k) {
            float x=points[k][0],y=points[k][1];
            int cell=(int)(y*3)*3+(int)(x*3);
            for (int i=0;i<9;++i) {
                for (int c=0;c<3;++c) current[4*i+c]=i==cell?0.25f:1.0f;
                current[4*i+3]=1;
            }
            glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex[0]);
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,current);
            glUniform2f(glGetUniformLocation(program,"offset"),x-0.5f,y-0.5f);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
            float cx=fminf(1.0f,fminf(x,1.0f-x)*3+0.5f);
            float cy=fminf(1.0f,fminf(y,1.0f-y)*3+0.5f);
            float expected=0.25f+0.4f*cx*cy;
            if (glGetError()!=GL_NO_ERROR || fabsf(pixel[0]-expected)>0.0001f) {
                fprintf(stderr,"Temporal border %u: got %.5f expected %.5f\n",
                        k,pixel[0],expected);
                goto cleanup;
            }
        }
        glUniform2f(glGetUniformLocation(program,"offset"),0,0);
    }
    /* A still scene moves through the history by the jitter in every frame.
     * A quarter of a texel beside a bright column, a linear filter keeps 75
     * percent of it and the sharp filter 86.71875, also on an actor. Another
     * owner in the outer texels brings the linear filter back. */
    for (int k=0;k<3;++k) {
        const int actor=k==1;
        const float owner=k==2?-3.0f:1.0f;
        float now[36*4],way[36*4],old[36*4],flat[36];
        for (int i=0;i<36;++i) {
            for (int c=0;c<3;++c) {
                now[4*i+c]=i%6==3?0.25f:i%6==4?1.0f:0.0f;
                old[4*i+c]=i%6==3?1.0f:0.0f;
            }
            now[4*i+3]=owner; old[4*i+3]=actor && i%6==2?-2.0f:owner;
            way[4*i]=0.125f; way[4*i+1]=0.5f/6; way[4*i+2]=0.5f; way[4*i+3]=1;
            flat[i]=0.5f;
        }
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex[0]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,6,6,0,GL_RGBA,GL_FLOAT,now);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,tex[1]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,6,6,0,GL_RGBA,GL_FLOAT,way);
        glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,tex[2]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,6,6,0,GL_RGBA,GL_FLOAT,old);
        glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,tex[3]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,6,6,0,GL_RED,GL_FLOAT,flat);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        const float expected=0.05f+0.8f*(actor?0.75f:0.8671875f);
        /* Hardware keeps eight bits of a linear filter's place. */
        if (glGetError()!=GL_NO_ERROR || !(fabsf(pixel[0]-expected)<0.004f)) {
            fprintf(stderr,"Temporal sharpness %d: got %.5f expected %.5f\n",
                    k,pixel[0],expected);
            goto cleanup;
        }
    }
    puts("CSB temporal resolve: depth, ownership and invalid history passed");
    result=0;
cleanup:
    if (context) {
        glDeleteVertexArrays(1,&vao); glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(5,tex); glDeleteProgram(program);
        glDeleteShader(vs); glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
