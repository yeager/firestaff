/* Exercise the production horizontal tint projection on decoded F31 media.
 * This verifies source sampling, not final lit scene or emulator parity. */
#include "csb_v22_fmtowns_atlas.h"
#include "csb_v22_horizontal_source_mean.h"
#include "csb_v22_source_horizontal.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char fragment[] =
    "#version 330 core\n"
    "uniform sampler2D atlas;uniform vec2 extent;"
    "uniform int flipped,filtered,relief_test;uniform vec4 floor_rect,ceiling_rect;"
    "uniform vec3 map_pose;uniform float ceiling_mean_test;out vec4 color;\n"
#include "../src/csb_gpu/csb_v22_horizontal_tint_glsl.inc"
#include "../src/csb_gpu/csb_v22_horizontal_relief_glsl.inc"
#include "../src/csb_gpu/csb_v22_horizontal_map_glsl.inc"
#include "../src/csb_gpu/csb_v22_stone_grain_glsl.inc"
    "void main(){if(filtered==15||filtered==16){"
    "vec2 p=mix(floor_rect.xy,floor_rect.zw,gl_FragCoord.xy/extent);"
    "color=filtered==15?source_spline_tint(atlas,p,floor_rect,true):"
    "wall_source_tint(atlas,p,floor_rect,dFdx(p),dFdy(p));return;}"
    "if(filtered==13||filtered==14){"
    "vec2 p=mix(ceiling_rect.xy,ceiling_rect.zw,gl_FragCoord.xy/extent);"
    "vec3 v=filtered==13?horizontal_ceiling_source_tint(atlas,p,ceiling_rect,"
    "vec3(ceiling_mean_test),1.0):source_spline_tint(atlas,p,ceiling_rect,true).rgb;"
    "color=vec4(v,1);return;}if(filtered==9){float w=horizontal_source_weight("
    "gl_FragCoord.xy/16.0*extent,extent);color=vec4(vec3(w),1);return;}"
    "if(filtered==12){vec2 p=mix(floor_rect.xy,floor_rect.zw,gl_FragCoord.xy/extent);"
    "color=source_spline_tint(atlas,p,floor_rect,true);return;}"
    "if(filtered==8){vec2 p=mix(floor_rect.xy,floor_rect.zw,gl_FragCoord.xy/extent);"
    "color=source_cubic_tint(atlas,p,floor_rect);return;}"
    "if(filtered==11){vec2 q=gl_FragCoord.xy/16.0;"
    "vec2 gx=vec2(0.6,0.8)*q.x,gy=vec2(-0.8,0.6)*q.y;"
    "floor_grain_filter(gx,gy);color=vec4(gx,gy);return;}"
    "if(filtered==10){vec2 q=gl_FragCoord.xy/8.0-1.0;"
    "vec2 slope=wall_grain_slope(wall_grain*q*inversesqrt(5.0));"
    "color=vec4(fract(wall_grain*q),slope*0.5+0.5);return;}"
    "if(filtered==7){vec3 p=vec3(gl_FragCoord.x*0.25-2.0,0,"
    "gl_FragCoord.y*0.25-2.0);vec2 m=horizontal_map_uv(p,map_pose);"
    "color=vec4(fract(floor_grain*m),fract(ceiling_grain*m));return;}"
    "if(filtered>=5){vec2 p=mix(floor_rect.xy,floor_rect.zw,gl_FragCoord.xy/extent);"
    "float v=(filtered==5?horizontal_filtered_tint(atlas,p,floor_rect,1.0):"
    "horizontal_floor_tint(atlas,p,floor_rect)).r;color=vec4(vec3(v),1);return;}"
    "if(relief_test!=0){"
    "vec3 p=vec3(gl_FragCoord.x*0.01*(flipped!=0?-1.0:1.0),0,gl_FragCoord.y*0.01);"
    "vec3 n=vec3(0,relief_test==2?-1.0:1.0,0);"
    "float h=relief_test==3?40.0*p.x+30.0*p.z:2.0*p.x+3.0*p.z;"
    "vec3 r=horizontal_relief_normal(n,dFdx(p),dFdy(p),dFdx(h),dFdy(h));"
    "color=vec4(r*0.5+0.5,1);return;}"
    "int c=gl_FragCoord.y*136.0>=extent.y*97.0?1:0;"
    "vec2 p=horizontal_tint_uv(gl_FragCoord.xy,extent,c!=0?ceiling_rect:floor_rect,c,flipped);"
    "vec4 r=c!=0?ceiling_rect:floor_rect;"
    "float v=(filtered==4?(c!=0?horizontal_ceiling_tint(atlas,p,r):"
    "horizontal_floor_tint(atlas,p,r)).r:filtered==3?(c!=0?horizontal_ceiling_tint(atlas,p,r):"
    "horizontal_filtered_tint(atlas,p,r,1.0)).r:"
    "filtered==2?source_linear_tint(atlas,p,r).r:"
    "filtered==1?horizontal_filtered_tint(atlas,p,r,c!=0?2.0:1.0).r:"
    "texture(atlas,p).r);color=vec4(vec3(v),1);}";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}";

static GLuint compile(GLenum type,const char *src)
{
    GLuint shader=glCreateShader(type);
    GLint ok=0;
    glShaderSource(shader,1,&src,NULL);glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048];glGetShaderInfoLog(shader,sizeof(log),NULL,log);
        fprintf(stderr,"%s\n",log);glDeleteShader(shader);return 0;
    }
    return shader;
}

static float sample_linear(const uint8_t *base,int stride,int height,float x,float y)
{
    x=fminf(223.0f,fmaxf(0.0f,x));
    y=fminf((float)(height-1),fmaxf(0.0f,y));
    int x0=(int)floorf(x),y0=(int)floorf(y);
    int x1=x0<223?x0+1:x0,y1=y0+1<height?y0+1:y0;
    float tx=x-x0,ty=y-y0;
    float a=base[y0*stride+x0]*(1-tx)+base[y0*stride+x1]*tx;
    float b=base[y1*stride+x0]*(1-tx)+base[y1*stride+x1]*tx;
    return a*(1-ty)+b*ty;
}

static void spline_weights(float f,float w[4])
{
    float f2=f*f,f3=f2*f,g=1.0f-f;
    w[0]=g*g*g/6.0f;
    w[1]=(3.0f*f3-6.0f*f2+4.0f)/6.0f;
    w[2]=(-3.0f*f3+3.0f*f2+3.0f*f+1.0f)/6.0f;
    w[3]=f3/6.0f;
}

/* Independent bilinear reference in source texel coordinates. */
static float ceiling_box_sample(const uint8_t *atlas,float x,float y)
{
    x=fminf(223.0f,fmaxf(0.0f,x));
    y=fminf(38.0f,fmaxf(0.0f,y));
    int x0=(int)floorf(x), y0=(int)floorf(y);
    int x1=x0<223?x0+1:x0, y1=y0<38?y0+1:y0;
    float fx=x-x0, fy=y-y0;
    int base=CSB_V22_F31_HORIZONTAL_Y*CSB_V22_F31_ATLAS_WIDTH+CSB_V22_F31_CEILING_X;
    float a=atlas[base+y0*CSB_V22_F31_ATLAS_WIDTH+x0]*(1-fx)+
            atlas[base+y0*CSB_V22_F31_ATLAS_WIDTH+x1]*fx;
    float b=atlas[base+y1*CSB_V22_F31_ATLAS_WIDTH+x0]*(1-fx)+
            atlas[base+y1*CSB_V22_F31_ATLAS_WIDTH+x1]*fx;
    return a*(1-fy)+b*fy;
}

int main(int argc,char **argv)
{
    static const int sizes[][2]={{224,136},{448,272},{768,216}};
    static uint8_t atlas[CSB_V22_F31_ATLAS_WIDTH*CSB_V22_F31_ATLAS_HEIGHT];
    static uint8_t indexed[224*97], result_pixels[768*272*4], reference_pixels[768*272*4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL;
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,source=0,target=0;
    GLint linked=0;
    int result=1;
    FILE *f;
    if (argc!=2 || !(f=fopen(argv[1],"rb"))) return 77;
    if (fseek(f,0,SEEK_END)) { fclose(f);return 1; }
    long length=ftell(f);
    if (length<=0 || length>32*1024*1024 || fseek(f,0,SEEK_SET) ||
        !(graphics=malloc((size_t)length))) { fclose(f);return 1; }
    if (fread(graphics,1,(size_t)length,f)!=(size_t)length) { fclose(f);goto done; }
    fclose(f);
    for (int c=0;c<2;++c) {
        int ax=c?CSB_V22_F31_CEILING_X:CSB_V22_F31_FLOOR_X;
        int h=c?CSB_V22_F31_CEILING_HEIGHT:CSB_V22_F31_FLOOR_HEIGHT;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)length,
                (uint16_t)(78+c),indexed,sizeof(indexed),&receipt) ||
            receipt.width!=224 || receipt.height!=h) goto done;
        for (int y=0;y<h;++y) for (int x=0;x<224;++x)
            atlas[(CSB_V22_F31_HORIZONTAL_Y+y)*CSB_V22_F31_ATLAS_WIDTH+ax+x]=
                (uint8_t)(indexed[(h-1-y)*224+x]*17);
    }
    /* Check both production linear-space means against the original G78/G79
     * histograms. Other atlas regions must not affect the result. */
    for (int c=0;c<2;++c) {
        static uint8_t rgba[CSB_V22_F31_ATLAS_RGBA_BYTES];
        unsigned histogram[256]={0};
        float mean[3],expected=0;
        int height=c ? CSB_V22_F31_CEILING_HEIGHT : CSB_V22_F31_FLOOR_HEIGHT;
        int source_x=c ? CSB_V22_F31_CEILING_X : CSB_V22_F31_FLOOR_X;
        memset(rgba,0,sizeof(rgba));
        for (int y=0;y<height;++y)
            for (int x=0;x<CSB_V22_F31_HORIZONTAL_WIDTH;++x) {
                size_t p=(size_t)(CSB_V22_F31_HORIZONTAL_Y+y)*CSB_V22_F31_ATLAS_WIDTH+
                         source_x+x;
                unsigned value=atlas[p];
                ++histogram[value];
                rgba[p*4]=rgba[p*4+1]=rgba[p*4+2]=(uint8_t)value;
                rgba[p*4+3]=255;
            }
        for (int i=0;i<256;++i) {
            float s=i/255.0f;
            float linear=s<=0.04045f?s/12.92f:powf((s+0.055f)/1.055f,2.4f);
            expected+=histogram[i]*linear/(224.0f*height);
        }
        if (c) csb_v22_ceiling_source_mean(rgba,mean);
        else csb_v22_floor_source_mean(rgba,mean);
        for (int c=0;c<3;++c) if (fabsf(mean[c]-expected)>0.00001f) goto done;
        memset(rgba,255,4);
        if (c) csb_v22_ceiling_source_mean(rgba,mean);
        else csb_v22_floor_source_mean(rgba,mean);
        for (int c=0;c<3;++c) if (fabsf(mean[c]-expected)>0.00001f) goto done;
    }
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB horizontal tint",16,16,
                                  SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&source);glBindTexture(GL_TEXTURE_2D,source);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,CSB_V22_F31_ATLAS_WIDTH,
                 CSB_V22_F31_ATLAS_HEIGHT,0,GL_RED,GL_UNSIGNED_BYTE,atlas);
    glGenTextures(1,&target);glBindTexture(GL_TEXTURE_2D,target);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    const float aw=CSB_V22_F31_ATLAS_WIDTH,ah=CSB_V22_F31_ATLAS_HEIGHT;
    glUniform4f(glGetUniformLocation(program,"floor_rect"),
        (CSB_V22_F31_FLOOR_X+.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+.5f)/ah,
        (CSB_V22_F31_FLOOR_X+223.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+96.5f)/ah);
    glUniform4f(glGetUniformLocation(program,"ceiling_rect"),
        (CSB_V22_F31_CEILING_X+.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+.5f)/ah,
        (CSB_V22_F31_CEILING_X+223.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+38.5f)/ah);
    /* The original G079 gradient survives the 4x4 box filter without
     * retaining its alternating stipple. Compare with bilinear samples
     * calculated from the decoded source texels on the CPU. */
    float ceiling_mean=0.0f;
    for (int y=0;y<39;++y) for (int x=0;x<224;++x)
        ceiling_mean+=atlas[(CSB_V22_F31_HORIZONTAL_Y+y)*CSB_V22_F31_ATLAS_WIDTH+
                            CSB_V22_F31_CEILING_X+x]/255.0f/(224.0f*39.0f);
    glBindTexture(GL_TEXTURE_2D,source);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D,target);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glBindTexture(GL_TEXTURE_2D,source);
    glUniform1f(glGetUniformLocation(program,"ceiling_mean_test"),ceiling_mean);
    glUniform2f(glGetUniformLocation(program,"extent"),16,16);
    glViewport(0,0,16,16);
    glUniform1i(glGetUniformLocation(program,"filtered"),13);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
    int low=255,high=0;
    for (int y=0;y<16;++y) for (int x=0;x<16;++x) {
        float sx=(x+0.5f)*223.0f/16.0f, sy=(y+0.5f)*38.0f/16.0f;
        float sum=0;
        for (int dy=-1;dy<=1;dy+=2) for (int dx=-1;dx<=1;dx+=2)
            sum+=ceiling_box_sample(atlas,sx+dx*1.5f,sy+dy*1.5f);
        int want=(int)lroundf(0.25f*ceiling_mean*255.0f+0.75f*sum/4.0f);
        int actual=result_pixels[(y*16+x)*4];
        if (abs(actual-want)>2) goto done;
        if (actual<low) low=actual;
        if (actual>high) high=actual;
    }
    printf("F31 G079 filtered ceiling tint range: %d..%d/255\n",low,high);
    if (high-low<2) goto done;
    for (int x=0;x<4;++x) for (int y=0;y<4;++y)
        for (int dir=0;dir<4;++dir)
            if (csb_v22_source_horizontal_flip(x,y,dir) != ((x+y+dir)&1))
                goto done;
    /* Check the production map transform on both sides of tile boundaries
     * for every cardinal view and two translated party positions. */
    glUniform1i(glGetUniformLocation(program,"filtered"),7);
    glBindTexture(GL_TEXTURE_2D,target);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glViewport(0,0,16,16);
    for (int pose=0;pose<2;++pose) for (int dir=0;dir<4;++dir) {
        int mx=10+pose*3,my=13+pose*2;
        glUniform3f(glGetUniformLocation(program,"map_pose"),mx,my,dir);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        for (int y=0;y<16;++y) for (int x=0;x<16;++x) {
            float qx=(x+0.5f)*0.25f-2.0f,qz=(y+0.5f)*0.25f-2.0f;
            float dx=dir==0?qx:dir==1?-qz:dir==2?-qx:qz;
            float dy=dir==0?qz:dir==1?qx:dir==2?-qz:-qx;
            float u=(mx+dx)*0.25f,v=(my+dy)*0.25f;
            float fu=2*u-v,fv=u+2*v;
            int a=(int)floorf((fu-floorf(fu))*255.0f+0.5f);
            int b=(int)floorf((fv-floorf(fv))*255.0f+0.5f);
            float cu=3*u-v,cv=u+3*v;
            int c=(int)floorf((cu-floorf(cu))*255.0f+0.5f);
            int d=(int)floorf((cv-floorf(cv))*255.0f+0.5f);
            size_t i=(size_t)(y*16+x)*4u;
            if (abs((int)result_pixels[i]-a)>1 ||
                abs((int)result_pixels[i+1]-b)>1 ||
                abs((int)result_pixels[i+2]-c)>1 ||
                abs((int)result_pixels[i+3]-d)>1) goto done;
        }
    }
    /* Sample two adjacent wall tiles. A slope transformed into the grain
     * frame must keep its original length and direction on the wall. */
    glUniform1i(glGetUniformLocation(program,"filtered"),10);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
    if (glGetError()!=GL_NO_ERROR) goto done;
    for (int y=0;y<16;++y) for (int x=0;x<16;++x) {
        float u=(x+0.5f)/8.0f-1,v=(y+0.5f)/8.0f-1;
        float a=u+2*v,b=v-2*u;
        float expected[4]={a-floorf(a),b-floorf(b),u*0.5f+0.5f,v*0.5f+0.5f};
        for (int k=0;k<4;++k)
            if (fabsf(result_pixels[(y*16+x)*4+k]-255*expected[k])>1.0f)
                goto done;
    }
    /* The wider footprint may come from either rotated derivative.
     * Sampling both axes at that width must remove the off-axis terms. */
    glUniform1i(glGetUniformLocation(program,"filtered"),11);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
    if (glGetError()!=GL_NO_ERROR) goto done;
    for (int y=0;y<16;++y) for (int x=0;x<16;++x) {
        size_t i=(size_t)(y*16+x)*4u;
        float width=((x>y?x:y)+0.5f)/16.0f;
        if (fabsf(result_pixels[i]-width*255.0f)>1.0f ||
            fabsf(result_pixels[i+3]-width*255.0f)>1.0f ||
            result_pixels[i+1] || result_pixels[i+2]) goto done;
    }
    puts("F31 stone grain: floor and ceiling poses, floor filter and wall slopes passed");
    glUniform1i(glGetUniformLocation(program,"filtered"),0);
    /* The original aperture stays unchanged at every aspect ratio.
     * Outside it, the projected tint fades continuously to map material. */
    glUniform1i(glGetUniformLocation(program,"filtered"),9);
    for (int wide=0;wide<2;++wide) {
        float w=wide?7680.0f:3840.0f,h=2160.0f;
        glUniform2f(glGetUniformLocation(program,"extent"),w,h);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        for (int x=0;x<16;++x) {
            float d=fabsf(((x+0.5f)/16.0f-0.5f)*w/(h*(224.0f/136.0f)));
            float t=fminf(1.0f,fmaxf(0.0f,(d-0.5f)/0.25f));
            int expected=(int)lroundf(255.0f*(1.0f-t*t*(3.0f-2.0f*t)));
            if (abs((int)result_pixels[x*4]-expected)>1) goto done;
        }
    }
    glUniform1i(glGetUniformLocation(program,"filtered"),0);
    /* A known world-space height field must produce the same normal under
     * mirrored screen coordinates, on both horizontal faces. Steep slopes
     * are bounded before normalization. */
    for (int mode=1;mode<=3;++mode) for (int flip=0;flip<2;++flip) {
        float gx=mode==3 ? 0.28f : 0.05f;
        float gz=mode==3 ? 0.21f : 0.075f;
        float inv=1.0f/sqrtf(1.0f+gx*gx+gz*gz);
        float expected[3]={-gx*inv,(mode==2?-1.0f:1.0f)*inv,-gz*inv};
        glUniform1i(glGetUniformLocation(program,"relief_test"),mode);
        glUniform1i(glGetUniformLocation(program,"flipped"),flip);
        glBindTexture(GL_TEXTURE_2D,target);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glViewport(0,0,16,16);glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,16,16,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        for (int p=0;p<16*16;++p) for (int c=0;c<3;++c) {
            int want=(int)floorf((expected[c]*0.5f+0.5f)*255.0f+0.5f);
            if (abs((int)result_pixels[p*4+c]-want)>1) {
                fprintf(stderr,"relief mode %d flip %d channel %d: %u != %d\\n",
                        mode,flip,c,result_pixels[p*4+c],want);
                goto done;
            }
        }
    }
    glUniform1i(glGetUniformLocation(program,"relief_test"),0);
    for (int filtered=0;filtered<5;++filtered)
    for (int flipped=0;flipped<2;++flipped)
    for (unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i) {
        glUniform1i(glGetUniformLocation(program,"flipped"),flipped);
        glUniform1i(glGetUniformLocation(program,"filtered"),filtered);
        int w=sizes[i][0],h=sizes[i][1];
        glBindTexture(GL_TEXTURE_2D,target);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
        glBindTexture(GL_TEXTURE_2D,source);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,
                        filtered>=3?GL_LINEAR:GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,
                        filtered>=3?GL_LINEAR:GL_NEAREST);
        glUniform2f(glGetUniformLocation(program,"extent"),(float)w,(float)h);
        glViewport(0,0,w,h);glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
            float u=((x+.5f)/w-.5f)*w/(h*(224.0f/136.0f))+.5f;
            u=1.0f-fabsf(fmodf(fmodf(u,2.0f)+2.0f,2.0f)-1.0f);
            int c=(y+.5f)*136.0f>=h*97.0f;
            float v=c?(((y+.5f)/h*136.0f-97.0f)/39.0f):((y+.5f)/h*136.0f/97.0f);
            v=fminf(1.0f,fmaxf(0.0f,v));
            if (flipped) u=1.0f-u;
            int sx=(int)floorf(u*223.0f+.5f);
            int sy=(int)floorf(v*(c?38:96)+.5f);
            int ax=c?CSB_V22_F31_CEILING_X:CSB_V22_F31_FLOOR_X;
            int want=atlas[(CSB_V22_F31_HORIZONTAL_Y+sy)*CSB_V22_F31_ATLAS_WIDTH+ax+sx];
            if (filtered==1) {
                int sum=0;
                for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) {
                    int radius=c?2:1;
                    int tx=sx+dx*radius, ty=sy+dy*radius;
                    if (tx<0) tx=0;
                    if (tx>223) tx=223;
                    if (ty<0) ty=0;
                    if (ty>(c?38:96)) ty=c?38:96;
                    sum+=atlas[(CSB_V22_F31_HORIZONTAL_Y+ty)*CSB_V22_F31_ATLAS_WIDTH+ax+tx] *
                         (dx==0?2:1)*(dy==0?2:1);
                }
                want=(sum+8)/16;
            }
            if (filtered==2) {
                float fx=u*223.0f, fy=v*(c?38:96);
                int x0=(int)floorf(fx), y0=(int)floorf(fy);
                int x1=x0<223 ? x0+1 : x0, y1=y0<(c?38:96) ? y0+1 : y0;
                float tx=fx-x0, ty=fy-y0;
                const uint8_t *base=atlas+CSB_V22_F31_HORIZONTAL_Y*CSB_V22_F31_ATLAS_WIDTH+ax;
                int stride=CSB_V22_F31_ATLAS_WIDTH;
                float a=base[y0*stride+x0]*(1-tx)+base[y0*stride+x1]*tx;
                float b=base[y1*stride+x0]*(1-tx)+base[y1*stride+x1]*tx;
                want=(int)floorf(a*(1-ty)+b*ty+0.5f);
            }
            if (filtered>=3) {
                const uint8_t *base=atlas+CSB_V22_F31_HORIZONTAL_Y*CSB_V22_F31_ATLAS_WIDTH+ax;
                float radius=c?1.2f:1.0f, sum=0.0f;
                for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) {
                    float wx=dx==0?(c?6.0f:2.0f):(c?5.0f:1.0f);
                    float wy=dy==0?(c?6.0f:2.0f):(c?5.0f:1.0f);
                    sum+=wx*wy*sample_linear(base,CSB_V22_F31_ATLAS_WIDTH,
                        c?39:97,u*223.0f+dx*radius,v*(c?38:96)+dy*radius);
                }
                want=(int)floorf(sum/(c?256.0f:16.0f)+0.5f);
            }
            int got=result_pixels[((size_t)y*w+x)*4];
            if (abs(want-got)>1) {
                fprintf(stderr,"projection %dx%d at %d,%d: %d != %d\n",w,h,x,y,got,want);
                goto done;
            }
        }
    }
    /* Compare the production four-fetch filter directly with the original
     * nine-fetch filter at fractional coordinates and atlas boundaries.
     * Linear filtering precision may differ by one 8-bit output step. */
    glBindTexture(GL_TEXTURE_2D,target);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,768,216,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glBindTexture(GL_TEXTURE_2D,source);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glUniform2f(glGetUniformLocation(program,"extent"),768,216);
    glViewport(0,0,768,216);
    for (int flip=0;flip<2;++flip) {
        glUniform1i(glGetUniformLocation(program,"flipped"),flip);
        glUniform1i(glGetUniformLocation(program,"filtered"),3);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,768,216,GL_RGBA,GL_UNSIGNED_BYTE,reference_pixels);
        glUniform1i(glGetUniformLocation(program,"filtered"),4);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,768,216,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        int max_delta=0;
        for (int i=0;i<768*216*4;++i) {
            int delta=abs((int)reference_pixels[i]-result_pixels[i]);
            if (delta>max_delta) max_delta=delta;
        }
        if (max_delta>1) {
            fprintf(stderr,"Four-fetch floor filter error: %d\n",max_delta);
            goto done;
        }
    }
    /* Compare the production four-fetch stipple filter to a direct
     * average of adjacent source pairs, interpolated with quadratic
     * B-spline weights. Include fractional phases and all four edges. */
    for (int wall=0;wall<=1;++wall) {
        int item=wall?97:78;
        int w=wall?160:CSB_V22_F31_HORIZONTAL_WIDTH;
        int h=wall?111:CSB_V22_F31_FLOOR_HEIGHT;
        int left=wall?1:CSB_V22_F31_FLOOR_X;
        int bottom=wall?100:CSB_V22_F31_HORIZONTAL_Y;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)length,
                (uint16_t)item,indexed,sizeof(indexed),&receipt) ||
            receipt.width!=w || receipt.height!=h) goto done;
        for (int y=0;y<h;++y) for (int x=0;x<w;++x)
            atlas[(bottom+y)*CSB_V22_F31_ATLAS_WIDTH+left+x]=
                (uint8_t)(indexed[(h-1-y)*w+x]*17);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,CSB_V22_F31_ATLAS_WIDTH,
                        CSB_V22_F31_ATLAS_HEIGHT,GL_RED,GL_UNSIGNED_BYTE,atlas);
        glUniform4f(glGetUniformLocation(program,"floor_rect"),
            (left+.5f)/aw,(bottom+.5f)/ah,(left+w-.5f)/aw,(bottom+h-.5f)/ah);
        glUniform1i(glGetUniformLocation(program,"filtered"),12);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,768,216,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        int peak=0;
        for (int y=0;y<216;++y) for (int x=0;x<768;++x) {
            float tx=(x+.5f)*(w-1)/768.0f,ty=(y+.5f)*(h-1)/216.0f;
            int bx=(int)tx,by=(int)ty;
            float u=tx-bx,v=ty-by,sum=0;
            float wx[3]={0.5f*(1-u)*(1-u),0.5f+u*(1-u),0.5f*u*u};
            float wy[3]={0.5f*(1-v)*(1-v),0.5f+v*(1-v),0.5f*v*v};
            for (int j=0;j<3;++j) for (int i=0;i<3;++i)
                for (int b=0;b<2;++b) for (int a=0;a<2;++a) {
                    int sx=bx+i+a-1,sy=by+j+b-1;
                    if (sx<0) sx=0;
                    if (sx>=w) sx=w-1;
                    if (sy<0) sy=0;
                    if (sy>=h) sy=h-1;
                    sum+=indexed[(h-1-sy)*w+sx]*17*wx[i]*wy[j]*0.25f;
                }
            int error=abs((int)result_pixels[(y*768+x)*4]-(int)lroundf(sum));
            if (error>peak) peak=error;
        }
        printf("G%03d stipple filter max error %d/255\n",item,peak);
        if (peak>2) goto done;
        if (wall) {
            /* Compare a minified G097 wall against a 4x supersampled
             * source spline. The unfiltered low-resolution image is the
             * baseline, and both use the same source rectangle. */
            enum { LW=64,LH=48,S=4 };
            static uint8_t baseline[LW*LH*4], filtered_wall[LW*LH*4];
            glUniform1i(glGetUniformLocation(program,"filtered"),15);
            glUniform2f(glGetUniformLocation(program,"extent"),LW*S,LH*S);
            glViewport(0,0,LW*S,LH*S); glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,LW*S,LH*S,GL_RGBA,GL_UNSIGNED_BYTE,reference_pixels);
            glUniform2f(glGetUniformLocation(program,"extent"),LW,LH);
            glViewport(0,0,LW,LH); glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,LW,LH,GL_RGBA,GL_UNSIGNED_BYTE,baseline);
            glUniform1i(glGetUniformLocation(program,"filtered"),16);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,LW,LH,GL_RGBA,GL_UNSIGNED_BYTE,filtered_wall);
            if (glGetError()!=GL_NO_ERROR) goto done;
            double error[2]={0};
            for (int y=0;y<LH;++y) for (int x=0;x<LW;++x) {
                double expected=0;
                for (int j=0;j<S;++j) for (int i=0;i<S;++i)
                    expected+=reference_pixels[((y*S+j)*LW*S+x*S+i)*4];
                expected/=S*S;
                error[0]+=fabs(baseline[(y*LW+x)*4]-expected);
                error[1]+=fabs(filtered_wall[(y*LW+x)*4]-expected);
            }
            printf("G097 minified wall MAE %.3f -> %.3f\n",
                   error[0]/(LW*LH),error[1]/(LW*LH));
            if (error[1]>=0.9*error[0]) goto done;
            glViewport(0,0,768,216);
        }
    }
    /* A high-contrast inset rectangle exposes edge errors that the
     * relatively smooth source raster can conceal. */
    {
        unsigned char pattern[100];
        for (int y=0;y<10;++y) for (int x=0;x<10;++x)
            pattern[y*10+x]=(unsigned char)(((x*13+y*7+x*y*3)&4)?255:0);
        glBindTexture(GL_TEXTURE_2D,source);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,10,10,0,GL_RED,GL_UNSIGNED_BYTE,pattern);
        glPixelStorei(GL_UNPACK_ALIGNMENT,4);
        glUniform4f(glGetUniformLocation(program,"floor_rect"),0.15f,0.15f,0.85f,0.85f);
        for (int mode=5;mode<=6;++mode) {
            glUniform1i(glGetUniformLocation(program,"filtered"),mode);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,768,216,GL_RGBA,GL_UNSIGNED_BYTE,
                         mode==5 ? reference_pixels : result_pixels);
        }
        int delta=0;
        for (int i=0;i<768*216*4;++i) {
            int d=abs((int)reference_pixels[i]-result_pixels[i]);
            if (d>delta) delta=d;
        }
        if (glGetError()!=GL_NO_ERROR || delta>2) {
            fprintf(stderr,"Inset floor filter error: %d\\n",delta);
            goto done;
        }
        /* Compare paired bilinear spline taps against a direct 16-tap
         * convolution, including the inset atlas edges. */
        glUniform1i(glGetUniformLocation(program,"filtered"),8);
        glUniform2f(glGetUniformLocation(program,"extent"),128,64);
        glViewport(0,0,128,64);glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,128,64,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        for (int y=0;y<64;++y) for (int x=0;x<128;++x) {
            float tx=1.0f+7.0f*(x+0.5f)/128.0f;
            float ty=1.0f+7.0f*(y+0.5f)/64.0f;
            int bx=(int)floorf(tx),by=(int)floorf(ty);
            float wx[4],wy[4],sum=0;
            spline_weights(tx-bx,wx);spline_weights(ty-by,wy);
            for (int j=0;j<4;++j) for (int k=0;k<4;++k) {
                int sx=bx+k-1,sy=by+j-1;
                if (sx<1) sx=1;
                if (sx>8) sx=8;
                if (sy<1) sy=1;
                if (sy>8) sy=8;
                sum+=pattern[sy*10+sx]*wx[k]*wy[j];
            }
            int want=(int)floorf(sum+0.5f);
            if (abs((int)result_pixels[(y*128+x)*4]-want)>2) {
                fprintf(stderr,"Floor spline error at %d,%d\n",x,y);
                goto done;
            }
        }
    }
    puts("F31 horizontal tint: source and inset filter comparisons passed");
    result=0;
done:
    if (context) {
        glDeleteVertexArrays(1,&vao);glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(1,&source);glDeleteTextures(1,&target);
        glDeleteProgram(program);glDeleteShader(vs);glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();free(graphics);return result;
}
