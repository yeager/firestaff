/* Check production depth reconstruction and thin-lens radius on the GPU. */
#include "csb_v22_source_projection.h"
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char fragment[] =
    "#version 330 core\n"
    "uniform vec4 projection_z;uniform float depth,focus,scale,strength;out vec4 color;\n"
    "uniform int post_test,sample_index;uniform vec2 extent,velocity,jitter;"
    "uniform sampler2D depth_map,spatial_scene;\n"
#include "../src/csb_gpu/csb_v22_dof_glsl.inc"
#include "../src/csb_gpu/csb_v22_post_glsl.inc"
#include "../src/csb_gpu/csb_v22_blur_glsl.inc"
    "void main(){if(post_test==11){"
    "color=vec4(post_dof_sample_radius(scale,true),"
    "post_dof_sample_radius(scale,false),post_bokeh_fade(scale),1);return;}"
    "if(post_test==10){"
    "vec3 kernel=post_motion_kernel(scale);"
    "float mass=1.0,first=0.0,stripe=1.0;"
    "for(int i=1;i<=8;i++){if(i>int(kernel.x))break;"
    "vec2 tap=post_motion_tap(kernel,i);"
    "mass+=tap.y;first+=tap.x*tap.y;"
    "stripe+=tap.y*abs(2.0*fract(scale*tap.x/4.0)-1.0);}"
    "float gain=post_motion_gain(scale);"
    "color=vec4(first/mass,mix(1.0,stripe/mass,gain),kernel.x,gain);return;}"
    "if(post_test>=8){"
    "ivec2 ds=textureSize(spatial_scene,0),dc=ivec2(1);"
    "float d=texelFetch(spatial_scene,dc,0).r;"
    "vec2 slope=post_depth_plane(spatial_scene,dc,ds,d);"
    "color=post_blur_tap(spatial_scene,spatial_scene,vec2(0.5)+velocity/vec2(ds),"
    "ds,dc,d,slope,post_test==9,texelFetch(spatial_scene,dc,0).a);return;}"
    "if(post_test==7){color=vec4(post_spatial_resolve(spatial_scene,velocity,extent,jitter),1);return;}"
    "if(post_test==6){ivec2 p=ivec2(extent),ds=textureSize(depth_map,0);"
    "ivec2 q=clamp(p+ivec2(velocity),ivec2(0),ds-1);"
    "float c=texelFetch(depth_map,p,0).r,sd=texelFetch(depth_map,q,0).r;"
    "vec2 slope=post_depth_plane(depth_map,p,ds,c);"
    "color=vec4(post_depth_weight(sd,c,slope,vec2(q-p)),"
    "post_depth_weight(sd,c,vec2(0),vec2(0)),0,1);return;}"
    "if(post_test==5){ivec2 p=ivec2(extent),ds=textureSize(depth_map,0);"
    "float c=texelFetch(depth_map,p,0).r;vec2 s=post_depth_plane(depth_map,p,ds,c);"
    "color=vec4(s,post_depth_matches(strength,c,s,velocity)?1:0,1);return;}"
    "if(post_test==4){float s=post_depth_slope(depth,focus,scale);"
    "color=vec4(s,post_depth_matches(strength,focus,vec2(s,0),extent)?1:0,0,1);return;}"
    "if(post_test==3){color=vec4(post_history_depth_tolerance(extent.x),0,0,1);return;}"
    "if(post_test==2){color=vec4(post_bokeh_offset(sample_index),"
    "post_bokeh_weight(sample_index,post_bokeh_fade(scale)),1);return;}"
    "if(post_test!=0){vec2 v=post_blur_velocity(velocity,extent);"
    "color=vec4(v,post_dof_limit(extent.y),1.0);return;}"
    "float d=dof_distance(depth,projection_z);"
    "float f=dof_distance(focus,projection_z);"
    "color=vec4(d,f,dof_radius(d,f,scale,strength),1.0); }\n";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}\n";

static GLuint compile(GLenum type, const char *source)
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


/* Independently project the aperture onto the sensor at the focused
 * image distance. The default 0.65 strength gives a 0.0078125-tile pupil
 * diameter for a lens with a 0.025-tile focal length (f/3.2). */
static double lens_radius(double d, double focus, double strength, double scale)
{
    const double focal = 0.025;
    double image = focal*d/(d-focal);
    double sensor = focal*focus/(focus-focal);
    double diameter = 0.0078125*(strength/0.65);
    return 0.5*diameter*fabs(1.0-sensor/image)*scale/focal;
}

int main(void)
{
    static const float cases[][3]={{0.1f,0.5f,0.65f},{0.5f,0.5f,1},
        {2,0.5f,0.65f},{10,2,1},{0.25f,4,0.3f},{4,4,0},{1,2,0},
        {2.5f,2.5f,0.65f},{2.45f,2.5f,0.65f},{1.25f,2.5f,0.65f}};
    /* OpenGL perspective with two different near/far ranges. */
    static const float planes[][2]={{0.05f,10.0f},{0.1f,100.0f}};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,texture=0,depth_texture=0;
    GLint linked=0;
    int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB depth of field",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;
        goto cleanup;
    }
    vs=compile(GL_VERTEX_SHADER,vertex);
    fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto cleanup;
    program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto cleanup;
    glGenTextures(1,&texture); glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glViewport(0,0,1,1); glUseProgram(program);
    {
        /* Equal vertical resolution gives equal pixel budgets on 16:9
         * and 32:9. Diagonal clipping preserves the motion direction. */
        static const float cases[][4] = {
            {1920,1080,0.01f,0.01f}, {3840,2160,0.01f,0.01f},
            {7680,2160,0.01f,0.01f}, {640,360,0.0001f,0.0002f}
        };
        glUniform1i(glGetUniformLocation(program,"post_test"),1);
        for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            float w=cases[i][0],h=cases[i][1],x=cases[i][2],y=cases[i][3];
            float length=hypotf(x*w,y*h),scale=fmaxf(1,h/1080);
            float factor=fminf(1,8*scale/length),pixel[4]={0};
            glUniform2f(glGetUniformLocation(program,"extent"),w,h);
            glUniform2f(glGetUniformLocation(program,"velocity"),x,y);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
            if (glGetError()!=GL_NO_ERROR || fabsf(pixel[0]-x*factor)>1e-6f ||
                fabsf(pixel[1]-y*factor)>1e-6f ||
                fabsf(pixel[2]-24*scale)>1e-5f) {
                fprintf(stderr,"Post scale case %u failed\n",i);
                goto cleanup;
            }
        }
        {
            /* Sweep a four-pixel triangular stripe across the shutter.
             * Even a fast pan must retain a centered kernel and avoid a
             * sudden jump when the next sample becomes active. */
            float previous=1;
            glUniform1i(glGetUniformLocation(program,"post_test"),10);
            for (int step=10;step<=260;++step) {
                float pixels=step/16.0f,pixel[4]={0};
                float count=fminf(8,fmaxf(4,ceilf(pixels*0.5f)));
                glUniform1f(glGetUniformLocation(program,"scale"),pixels);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    !(fabsf(pixel[0]-0.5f)<1e-5f &&
                      fabsf(pixel[1]-previous)<0.05f && pixel[2]==count &&
                      pixel[3]>=0 && pixel[3]<=1) ||
                    (pixels<=0.75f && pixel[3]!=0) ||
                    (pixels>=1.5f && pixel[3]!=1)) {
                    fprintf(stderr,"Motion kernel at %.4f px, stripe %.5f to %.5f\n",
                            pixels,previous,pixel[1]);
                    goto cleanup;
                }
                previous=pixel[1];
            }
        }
        {
            /* At the renderer's quantized radii, fading the two middle
             * quartets must preserve the centroid and second moment.
             * The filter includes the center with weight two. */
            float previous=0;
            glUniform1i(glGetUniformLocation(program,"post_test"),2);
            for (int step=-1;step<=17;++step) {
                float radius=4.0f+step/16.0f;
                float sx=0,sy=0,r2=0,xx=0,yy=0,total=0;
                glUniform1f(glGetUniformLocation(program,"scale"),radius);
                for (int i=0;i<16;++i) {
                    float pixel[4]={0};
                    glUniform1i(glGetUniformLocation(program,"sample_index"),i);
                    glDrawArrays(GL_TRIANGLES,0,3);
                    glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                    float r=pixel[0]*pixel[0]+pixel[1]*pixel[1],w=pixel[2];
                    if (glGetError()!=GL_NO_ERROR || !isfinite(r) || r>1.0f ||
                        !(w>=0 && w<=1) || (i<8 && w!=1))
                        goto cleanup;
                    sx+=w*pixel[0]; sy+=w*pixel[1]; r2+=w*r; total+=w;
                    xx+=w*pixel[0]*pixel[0]; yy+=w*pixel[1]*pixel[1];
                }
                float share=(total-8)/(total+2);
                if (fabsf(sx)>1e-5f || fabsf(sy)>1e-5f ||
                    fabsf(r2-total*0.5f)>1e-4f || fabsf(xx-yy)>1e-5f ||
                    (step<=0 && total!=8) || (step>=16 && total!=16) ||
                    share<previous || share-previous>0.05f) {
                    fprintf(stderr,"Unbalanced bokeh disk at radius %.4f\n",radius);
                    goto cleanup;
                }
                previous=share;
            }
        }
        {
            static const float depths[]={0.5f,0.9f,0.99f,0.999f,1.0f};
            float previous=1.0f;
            glUniform1i(glGetUniformLocation(program,"post_test"),3);
            for (unsigned i=0;i<sizeof(depths)/sizeof(depths[0]);++i) {
                float pixel[4]={0};
                glUniform2f(glGetUniformLocation(program,"extent"),depths[i],1);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                float expected=fminf(0.0025f,fmaxf(0.00003f,(1-depths[i])*0.01f));
                if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
                    fabsf(pixel[0]-expected)>1e-7f || pixel[0]>previous)
                    goto cleanup;
                previous=pixel[0];
            }
        }
        {
            /* A sloping surface follows its projected depth plane. A depth
             * step must not be interpreted as a slope across a silhouette. */
            static const struct {
                float before,center,after,sample,offset,slope,match;
            } cases[]={
                {0.496f,0.5f,0.504f,0.512f,3,0.004f,1},
                {0.504f,0.5f,0.496f,0.488f,3,-0.004f,1},
                {0.5f,0.5f,0.8f,0.8f,1,0,0},
                {0.2f,0.5f,0.5f,0.5f,1,0,1},
                {0.49f,0.5f,0.2f,0.51f,1,0,0}
            };
            glUniform1i(glGetUniformLocation(program,"post_test"),4);
            for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
                float pixel[4]={0};
                glUniform1f(glGetUniformLocation(program,"depth"),cases[i].before);
                glUniform1f(glGetUniformLocation(program,"focus"),cases[i].center);
                glUniform1f(glGetUniformLocation(program,"scale"),cases[i].after);
                glUniform1f(glGetUniformLocation(program,"strength"),cases[i].sample);
                glUniform2f(glGetUniformLocation(program,"extent"),cases[i].offset,0);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    fabsf(pixel[0]-cases[i].slope)>1e-6f ||
                    fabsf(pixel[1]-cases[i].match)>1e-6f) {
                    fprintf(stderr,"Depth plane case %u failed\n",i);
                    goto cleanup;
                }
            }
        }
        {
            float depths[25];
            static const struct {
                int size,x,y;
                float sx,sy,offset_x,offset_y,sample,match;
                int step_x,step_y;
                float step_depth;
            } cases[]={
                {5,2,2,0.004f,-0.002f,2,-1,0.510f,1, 0,0,0},
                {5,2,2,0.004f,-0.002f,2,-1,0.9f,0, 3,2,0.9f},
                /* Both signs of the inward gradient recover the same plane. */
                {5,0,0,0.004f,-0.002f,1,1,0.498f,1, 0,0,0},
                {5,4,4,0.004f,-0.002f,-1,-1,0.502f,1, 0,0,0},
                /* A foreground or background corner has no such gradient. */
                {5,0,4,0,0,1,0,0.492f,0, 0,4,0.9f},
                {5,4,0,0,0,0,1,0.510f,0, 4,0,0.1f},
                /* Tiny images have too few samples to establish a plane. */
                {2,0,0,0,0,1,0,0.500f,0, 0,0,0},
                {1,0,0,0,0,0,0,0.496f,1, 0,0,0}
            };
            glGenTextures(1,&depth_texture);
            glBindTexture(GL_TEXTURE_2D,depth_texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glUniform1i(glGetUniformLocation(program,"depth_map"),0);
            glUniform1i(glGetUniformLocation(program,"post_test"),5);
            for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
                float pixel[4]={0};
                int size=cases[i].size;
                for (int y=0;y<size;++y) for (int x=0;x<size;++x)
                    depths[y*size+x]=0.5f+(x-2)*0.004f-(y-2)*0.002f;
                if (cases[i].step_depth)
                    depths[cases[i].step_y*size+cases[i].step_x]=cases[i].step_depth;
                glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,size,size,0,GL_RED,GL_FLOAT,depths);
                glUniform2f(glGetUniformLocation(program,"extent"),cases[i].x,cases[i].y);
                glUniform2f(glGetUniformLocation(program,"velocity"),
                            cases[i].offset_x,cases[i].offset_y);
                glUniform1f(glGetUniformLocation(program,"strength"),cases[i].sample);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    fabsf(pixel[0]-cases[i].sx)>1e-6f ||
                    fabsf(pixel[1]-cases[i].sy)>1e-6f ||
                    fabsf(pixel[2]-cases[i].match)>1e-6f) {
                    fprintf(stderr,"Depth texture case %u failed\n",i);
                    goto cleanup;
                }
            }
            /* A distant aperture sample on a sloped plane remains fully
             * weighted. A discontinuity at the same sample is rejected. */
            glUniform1i(glGetUniformLocation(program,"post_test"),6);
            glUniform2f(glGetUniformLocation(program,"extent"),2,2);
            glUniform2f(glGetUniformLocation(program,"velocity"),2,-1);
            for (int step=0;step<2;++step) {
                float pixel[4]={0};
                for (int y=0;y<5;++y) for (int x=0;x<5;++x)
                    depths[y*5+x]=0.5f+(x-2)*0.004f-(y-2)*0.002f;
                if (step) depths[1*5+4]=0.9f;
                glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,5,5,0,GL_RED,GL_FLOAT,depths);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    fabsf(pixel[0]-(step?0.0f:1.0f))>1e-6f ||
                    fabsf(pixel[1])>1e-6f) {
                    fprintf(stderr,"Aperture plane case %d failed\n",step);
                    goto cleanup;
                }
            }
        }
        glUniform1i(glGetUniformLocation(program,"post_test"),0);
    }
    for (unsigned p=0;p<sizeof(planes)/sizeof(planes[0]);++p) {
        double n=planes[p][0], far=planes[p][1];
        float a=(float)((far+n)/(n-far)), b=(float)(2*far*n/(n-far));
        for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            double d=cases[i][0], f=cases[i][1], strength=cases[i][2];
            float depth=(float)(((-a*d+b)/d+1)*0.5);
            float focus=(float)(((-a*f+b)/f+1)*0.5);
            double radius=lens_radius(d,f,strength,540);
            float pixel[4]={0};
            glUniform4f(glGetUniformLocation(program,"projection_z"),a,b,-1,0);
            glUniform1f(glGetUniformLocation(program,"depth"),depth);
            glUniform1f(glGetUniformLocation(program,"focus"),focus);
            glUniform1f(glGetUniformLocation(program,"scale"),540);
            glUniform1f(glGetUniformLocation(program,"strength"),(float)strength);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
            if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
                !isfinite(pixel[1]) || !isfinite(pixel[2]) ||
                fabs(pixel[0]-d)>0.001 || fabs(pixel[1]-f)>0.001 ||
                fabs(pixel[2]-radius)>0.001) {
                fprintf(stderr,"DOF case %u/%u: got %.6f %.6f %.6f expected %.6f %.6f %.6f\n",
                        p,i,pixel[0],pixel[1],pixel[2],d,f,radius);
                goto cleanup;
            }
        }
    }
    {
        float p[16], eye[3];
        if (!csb_v22_source_projection(224,136,p) ||
            !csb_v22_projection_eye(p,eye)) goto cleanup;
        for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            double d=cases[i][0], f=cases[i][1], strength=cases[i][2];
            double zd=eye[2]-d,zf=eye[2]-f;
            float depth=(float)(0.5*((p[10]*zd+p[14])/(p[11]*zd+p[15])+1));
            float focus=(float)(0.5*((p[10]*zf+p[14])/(p[11]*zf+p[15])+1));
            float scale=1080*fabsf(p[5]/p[11]), pixel[4]={0};
            double radius=lens_radius(d,f,strength,scale);
            glUniform4f(glGetUniformLocation(program,"projection_z"),p[10],p[14],p[11],p[15]);
            glUniform1f(glGetUniformLocation(program,"depth"),depth);
            glUniform1f(glGetUniformLocation(program,"focus"),focus);
            glUniform1f(glGetUniformLocation(program,"scale"),scale);
            glUniform1f(glGetUniformLocation(program,"strength"),(float)strength);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
            if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[2]) ||
                fabs(pixel[0]-d)>0.001 || fabs(pixel[1]-f)>0.001 ||
                fabs(pixel[2]-radius)>0.03) {
                fprintf(stderr,"Calibrated DOF case %u: %.6f %.6f %.6f expected %.6f %.6f %.6f\n",
                    i,pixel[0],pixel[1],pixel[2],d,f,radius);
                goto cleanup;
            }
        }
    }
    {
        /* Native resolution is unchanged. Reduced scenes recover local
         * luminance contrast without changing chroma or exceeding the
         * neighborhood, including for extended-range highlights. */
        const float levels[9]={0.4f,0.4f,0.4f,0.2f,0.6f,0.8f,0.4f,0.4f,0.4f};
        float samples[9*4], pixel[4];
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,depth_texture);
        for (int i=0;i<9;++i) {
            samples[4*i]=levels[i]; samples[4*i+1]=levels[i]*0.5f;
            samples[4*i+2]=levels[i]*0.25f; samples[4*i+3]=1;
        }
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,3,3,0,GL_RGBA,GL_FLOAT,samples);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glUniform1i(glGetUniformLocation(program,"spatial_scene"),1);
        glUniform1i(glGetUniformLocation(program,"post_test"),7);
        glUniform2f(glGetUniformLocation(program,"velocity"),0.5f,0.5f);
        /* At a quarter-texel shift the resampling variance is 3/16.
         * Correct half of it along the shifted axis. The larger upscale
         * correction already covers both axes in the final case. */
        static const struct { float dx,dy,expected; int scaled; } offsets[]={
            {0,0,0.6f,0}, {0.25f,0,0.61875f,0}, {0,-0.25f,0.6375f,0},
            {0,0,0.6975f,1}, {-0.25f,0.25f,0.6975f,1}
        };
        for (unsigned k=0;k<sizeof(offsets)/sizeof(offsets[0]);++k) {
            float expected=offsets[k].expected;
            int scaled=offsets[k].scaled;
            glUniform2f(glGetUniformLocation(program,"jitter"),offsets[k].dx/3,offsets[k].dy/3);
            glUniform2f(glGetUniformLocation(program,"extent"),scaled?8:3,scaled?4:3);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
            if (glGetError()!=GL_NO_ERROR || fabsf(pixel[0]-expected)>0.0001f ||
                fabsf(pixel[1]-expected*0.5f)>0.0001f ||
                fabsf(pixel[2]-expected*0.25f)>0.0001f) {
                fprintf(stderr,"Spatial resolve %u: %.5f %.5f %.5f\n",k,pixel[0],pixel[1],pixel[2]);
                goto cleanup;
            }
        }
        for (int i=0;i<9;++i) samples[4*i]=samples[4*i+1]=samples[4*i+2]=i==4?4.0f:0.1f;
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,3,3,0,GL_RGBA,GL_FLOAT,samples);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || fabsf(pixel[0]-4.0f)>0.0001f) goto cleanup;
        /* A different hue may have higher luminance but less red.
         * Limit the common gain at the red bound, even for HDR colors.
         * A zero blue component should not prevent sharpening. */
        static const struct {
            float center[3],neighbor[3],others[3],gain;
        } colors[]={
            {{2,0.5f,0.25f},{0,1.5f,1},{0,0,0},1},
            {{0.1f,0.2f,0.3f},{0.11f,0,0},{0.9f,0.9f,0.9f},1},
            {{0.5f,0.25f,0},{0.55f,0.65f,0},{0,0,0},1.1f},
            {{0.5f,0.25f,0},{0.45f,0,0},{1,1,1},0.9f}
        };
        for (unsigned k=0;k<sizeof(colors)/sizeof(colors[0]);++k) {
            for (int i=0;i<9;++i) for (int c=0;c<3;++c)
                samples[4*i+c]=i==4?colors[k].center[c]:
                               i==5?colors[k].neighbor[c]:colors[k].others[c];
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,samples);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
            if (glGetError()!=GL_NO_ERROR) goto cleanup;
            for (int c=0;c<3;++c) {
                float expected=colors[k].center[c]*colors[k].gain;
                if (!isfinite(pixel[c]) || fabsf(pixel[c]-expected)>0.0001f) {
                    fprintf(stderr,"Spatial color %u/%d: got %f expected %f\n",
                            k,c,pixel[c],expected);
                    goto cleanup;
                }
            }
        }
        /* A subpixel sample on a sloped plane includes the diagonal
         * texel with weight 1/16. Check partial aperture support, a
         * rejected diagonal and a fully occluded sample. */
        static const struct { float jump, offset, motion, aperture; } taps[] = {
            {0, 0.25f, 1, 1}, {0.00375f, 0.25f, 0, 0.5f},
            {0.4f, 0.25f, 0, 0}, {0.4f, 1, 0, 0}
        };
        for (unsigned j=0;j<sizeof(taps)/sizeof(taps[0]);++j) {
            for (int i=0;i<9;++i) {
                samples[4*i]=0.5f+(i%3-1)*0.004f-(i/3-1)*0.002f;
                samples[4*i+1]=i==8?1.0f:0.0f;
            }
            samples[4*8]+=taps[j].jump;
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,3,3,0,GL_RGBA,GL_FLOAT,samples);
            glUniform2f(glGetUniformLocation(program,"velocity"),taps[j].offset,taps[j].offset);
            for (int aperture=0;aperture<2;++aperture) {
                float weight=aperture?taps[j].aperture:taps[j].motion;
                float diagonal=taps[j].offset*taps[j].offset;
                glUniform1i(glGetUniformLocation(program,"post_test"),8+aperture);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    !isfinite(pixel[1]) || !isfinite(pixel[3]) ||
                    fabsf(pixel[1]-weight*diagonal)>0.0001f ||
                    fabsf(pixel[3]-(1-diagonal+weight*diagonal))>0.0001f) {
                    fprintf(stderr,"Blur tap %u aperture %d: green %.5f weight %.5f\n",
                            j,aperture,pixel[1],pixel[3]);
                    goto cleanup;
                }
            }
        }
        /* All four depths agree. The two off-diagonal actors can
         * average to the center rank, which must not pass a motion tap.
         * The optical aperture still gathers all four colors. */
        static const struct { float center, right, up; int matches; } owners[] = {
            {1,1,1,2}, {1,-2,0,0}, {-2,-1,-3,0}, {-32,1,-32,1}
        };
        glUniform2f(glGetUniformLocation(program,"velocity"),0.5f,0.5f);
        for (unsigned j=0;j<sizeof(owners)/sizeof(owners[0]);++j) {
            for (int i=0;i<9;++i) {
                samples[4*i]=0.5f;
                samples[4*i+1]=(float)(i==5 || i==7);
                samples[4*i+3]=i==5?owners[j].right:i==7?owners[j].up:owners[j].center;
            }
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,3,3,GL_RGBA,GL_FLOAT,samples);
            for (int aperture=0;aperture<2;++aperture) {
                float green=aperture?0.5f:0.25f*owners[j].matches;
                glUniform1i(glGetUniformLocation(program,"post_test"),8+aperture);
                glDrawArrays(GL_TRIANGLES,0,3);
                glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
                if (glGetError()!=GL_NO_ERROR ||
                    !(fabsf(pixel[1]-green)<0.0001f &&
                      fabsf(pixel[3]-(0.5f+green))<0.0001f)) {
                    fprintf(stderr,"Blur owner %u aperture %d: green %.5f weight %.5f\n",
                            j,aperture,pixel[1],pixel[3]);
                    goto cleanup;
                }
            }
        }
        glActiveTexture(GL_TEXTURE0);
    }
    /* Filtered samples must move through the old 1/16-pixel plateaus.
     * Nearest-color samples retain their deterministic subpixel grid. */
    glUniform1i(glGetUniformLocation(program,"post_test"),11);
    for (int i=0;i<4;++i) {
        float radius=1.0f+0.01f*i, pixel[4]={0};
        glUniform1f(glGetUniformLocation(program,"scale"),radius);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || fabsf(pixel[0]-radius)>0.00001f ||
            fabsf(pixel[1]-1.0f)>0.00001f || pixel[3]!=1.0f) goto cleanup;
    }
    puts("CSB DOF and spatial resolve GLSL passed");
    result=0;
cleanup:
    if (context) {
        glDeleteVertexArrays(1,&vao); glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(1,&texture); glDeleteTextures(1,&depth_texture);
        glDeleteProgram(program);
        glDeleteShader(vs); glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
