/* Natural F31 front door, with controlled in-memory selector changes. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_door_source.h"
#include "csb_v22_wide_door_decor.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_live_material_f31.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=704, H=216 };
static uint8_t plain[W*H*4], decorated[sizeof(plain)], shared[sizeof(plain)];
static uint8_t layout[65536];

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb");
    long n;
    uint8_t *p;
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>32*1024*1024 ||
        fseek(f,0,SEEK_SET) || !(p=malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}

#define FAIL() do { fprintf(stderr,"Door button viewport failed at line %d: %s\n", \
    __LINE__,SDL_GetError()); goto done; } while (0)

/* Compare the production contour filter with bilinear interpolation of
 * every decoded G248 texel. The original source has index 10 in its holes. */
static int check_door_materials(const uint8_t *indices,
                                const CSB_V1_BootProfile *profile,
                                const uint8_t palette[16][3])
{
    enum { SW=96, SH=88, TW=384, TH=176,
           AW=CSB_V22_F31_ATLAS_WIDTH, AH=CSB_V22_F31_ATLAS_HEIGHT };
    static uint8_t rgba[SW*SH*4];
    static const char *vertex =
        "#version 330 core\n"
        "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
        "gl_Position=vec4(p*2.0-1.0,0,1);}";
    static const char *fragment =
        "#version 330 core\n"
        "uniform sampler2D atlas,details;uniform float crop;uniform vec4 panel;"
        "out vec4 color;"
#include "../src/csb_gpu/csb_v22_grate_mask_glsl.inc"
#include "../src/csb_gpu/csb_v22_shadow_projection_glsl.inc"
#include "../src/csb_gpu/csb_v22_post_glsl.inc"
#include "../src/csb_gpu/csb_v22_blur_glsl.inc"
        "void main(){vec4 r=vec4(0.5/96.0,0.5/88.0,95.5/96.0,87.5/88.0);"
        "vec4 m=r;vec2 uv=gl_FragCoord.xy/vec2(384,176);"
        "if(crop< -6.5){vec3 f=flame_wall_footprint(vec2(1,-2),vec2(2,0),1.0,0.04,0.5);"
        "color=vec4(f.x*20.0,f.y*4.0,0.5+0.5*f.z,1);return;}"
        "if(crop< -5.5){vec2 s=vec2(0.0625)/vec2(95,87),radius=vec2(0.04);"
        "color=vec4(door_shadow_fraction(atlas,uv,radius,r,vec4(0)),"
        "door_shadow_fraction(atlas,uv+s,radius,r,vec4(0)),0,1);return;}"
        "if(crop< -4.5){vec2 s=vec2(0.0625/95.0,0),radius=vec2(0.04,0.000001);"
        "color=vec4(door_shadow_fraction(atlas,uv,radius,r,r),"
        "door_shadow_fraction(atlas,uv+s,radius,r,r),0,1);return;}"
        "if(crop< -3.5){vec2 s=vec2(0.0625)/vec2(95,87),radius=vec2(0.04);"
        "color=vec4(door_shadow_fraction(atlas,uv,radius,r,r),"
        "door_shadow_fraction(atlas,uv+vec2(s.x,0),radius,r,r),"
        "door_shadow_fraction(atlas,uv+vec2(0,s.y),radius,r,r),"
        "door_shadow_fraction(atlas,uv,vec2(0),r,r));return;}"
        "if(crop< -2.5){vec2 size=vec2(144,132),p=gl_FragCoord.xy/size;"
        "vec3 c=texture(atlas,p).rgb,low=c,high=c;"
        "for(int i=0;i<4;i++){"
        "vec2 delta=i<2?vec2(1.0/96.0,0):vec2(0,1.0/88.0);"
        "vec3 v=texture(atlas,p+(i%2==0?delta:-delta)).rgb;"
        "low=min(low,v);high=max(high,v);}"
        "vec3 v=post_spatial_resolve(atlas,p,size,vec2(0));"
        "color=vec4(any(greaterThan(v-high,vec3(0.0001))),"
        "any(greaterThan(low-v,vec3(0.0001))),"
        "length(cross(v,c))>0.0001,length(v-c)>0.001);return;}"
        "if(crop< -1.5){ivec2 ds=textureSize(atlas,0),dc=ivec2(uv*vec2(ds));"
        "vec4 center=texelFetch(atlas,dc,0);"
        "vec2 slope=post_depth_plane(atlas,dc,ds,center.r);"
        "vec4 m=post_blur_tap(atlas,atlas,uv,ds,dc,center.r,slope,false,center.a);"
        "vec4 a=post_blur_tap(atlas,atlas,uv,ds,dc,center.r,slope,true,0.0);"
        "color=vec4(m.b/max(m.a,0.001),a.b/max(a.a,0.001),center.b,min(m.a,a.a));return;}"
        "if(crop<0.0){"
        /* Include a central ray exactly on the leaf join. */
        "if(gl_FragCoord.x==192.5)uv.x=0.5;"
        "vec2 radius=vec2(0.04);float mid=(r.x+r.z)*0.5;"
        "float whole=door_shadow_fraction(atlas,uv,radius,r,r);"
        "uv.x*=2.0;radius.x*=2.0;m.z=mid;"
        "float left=door_shadow_fraction(atlas,uv,radius,m,r);"
        "uv.x-=1.0;m=r;m.x=mid;"
        "float right=door_shadow_fraction(atlas,uv,radius,m,r);"
        "color=vec4(whole,left,right,1);return;}"
        "if(panel.z>0.0){"
        "uv=mix(panel.xy,panel.zw,uv);float weight=texture(atlas,uv).a;"
        "vec4 d=grate_source_detail(texture(details,uv),weight);"
        "ivec2 texel=ivec2(uv*vec2(textureSize(atlas,0)));"
        "float visible=crop>0.0?weight:texelFetch(atlas,texel,0).a;"
        "color=vec4(d.b,d.a,weight,visible);return;}"
        "if(crop>0.0){m.w=mix(r.y,r.w,crop);uv=mix(m.xy,m.zw,uv);}"
        "float a=grate_coverage(atlas,uv,r);"
        "float shadow=door_shadow_coverage(atlas,uv,m,r);"
        "float other=door_shadow_coverage(atlas,uv,m,vec4(0));"
        "color=vec4(a,shadow,other,1);}";
    static const char *metal_fragment =
        "#version 330 core\n"
        "uniform sampler2D albedo_atlas;out vec4 color;"
        "vec4 grate_tint(sampler2D a,vec2 p,vec4 r){return texture(a,p);}"
        "vec4 horizontal_ceiling_tint(sampler2D a,vec2 p,vec4 r){return texture(a,p);}"
#include "../src/csb_gpu/csb_v22_timber_glsl.inc"
#include "../src/csb_gpu/csb_v22_riveted_glsl.inc"
        "void main(){vec3 c;vec4 d;vec2 p=gl_FragCoord.xy/vec2(384,176);"
        "vec4 r=vec4(0.5/96.0,0.5/88.0,95.5/96.0,87.5/88.0);"
        "riveted_material(p,r,vec2(1.0/384.0,0),vec2(0,1.0/176.0),c,d);"
        "color=d;}";
    GLuint vs=0,fs=0,program=0,vao=0,texture=0,target=0,fbo=0;
    GLuint details=0;
    CSB_V22_LiveMaterialF31 *material=NULL;
    GLint ok=0;
    int success=0, fractional=0, contour_changes=0, max_error=0;
    GLboolean dither=glIsEnabled(GL_DITHER);
    for (int y=0;y<SH;++y) for (int x=0;x<SW;++x) {
        size_t p=(size_t)(y*SW+x)*4;
        rgba[p]=rgba[p+1]=rgba[p+2]=0;
        rgba[p+3]=indices[(SH-1-y)*SW+x]==10 ? 0 : 255;
    }
    vs=glCreateShader(GL_VERTEX_SHADER); fs=glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs,1,&vertex,NULL); glCompileShader(vs);
    glGetShaderiv(vs,GL_COMPILE_STATUS,&ok); if (!ok) goto done;
    glShaderSource(fs,1,&fragment,NULL); glCompileShader(fs);
    glGetShaderiv(fs,GL_COMPILE_STATUS,&ok); if (!ok) goto done;
    program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) goto done;
    glGenTextures(1,&texture); glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,SW,SH,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    glGenTextures(1,&target); glBindTexture(GL_TEXTURE_2D,target);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,TW,TH,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glUseProgram(program); glBindTexture(GL_TEXTURE_2D,texture);
    glViewport(0,0,TW,TH); glDisable(GL_DITHER);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR) goto done;
    for (int y=0;y<TH;++y) for (int x=0;x<TW;++x) {
        float u=fminf(SW-1,fmaxf(0,(x+0.5f)*SW/TW-0.5f));
        float v=fminf(SH-1,fmaxf(0,(y+0.5f)*SH/TH-0.5f));
        int x0=(int)u,y0=(int)v,x1=x0+1<SW?x0+1:x0,y1=y0+1<SH?y0+1:y0;
        float fx=u-x0,fy=v-y0;
        float a=rgba[(y0*SW+x0)*4+3]*(1-fx)+rgba[(y0*SW+x1)*4+3]*fx;
        float b=rgba[(y1*SW+x0)*4+3]*(1-fx)+rgba[(y1*SW+x1)*4+3]*fx;
        int expected=(int)lroundf(a*(1-fy)+b*fy);
        int actual=plain[(y*TW+x)*4];
        /* Matching G248 shadow uses the scene contour. Other masks
         * retain nearest coverage at the same sample coordinates. */
        int shadow=plain[(y*TW+x)*4+1], other=plain[(y*TW+x)*4+2];
        int nearest=rgba[((y*SH/TH)*SW+x*SW/TW)*4+3];
        if (abs(shadow-expected)>2 || other!=nearest) goto done;
        int error=abs(actual-expected);
        if (error>max_error) max_error=error;
        if (error>2) goto done;
        fractional+=actual>0 && actual<255;
        contour_changes+=(actual>=128)!=(nearest>=128);
    }
    if (fractional<=100 || !contour_changes) goto done;
    printf("G248 contour: fractional=%d, threshold changes=%d, max error=%d\n",
           fractional,contour_changes,max_error);
    /* F0111 bottom anchors in G696 zones 3791..3, 3761..3 and 3731..3.
     * Each cropped shadow must still test the same contour as the panel. */
    static const int rows[3][3]={{23,45,67},{17,32,47},{11,21,31}};
    static const int heights[3]={88,61,38};
    GLint crop_location=glGetUniformLocation(program,"crop");
    if (crop_location<0) goto done;
    int mismatches=0;
    for (int d=0;d<3;++d) for (int s=0;s<3;++s) {
        float crop=(rows[d][s]-1)/(float)(heights[d]-1);
        glUniform1f(crop_location,crop);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
        if (glGetError()!=GL_NO_ERROR) goto done;
        int distinct=0;
        for (int k=0;k<TW*TH*4;k+=4) {
            int visible=plain[k]>=128;
            if (plain[k+2]!=0 && plain[k+2]!=255) goto done;
            mismatches+=visible!=(plain[k+1]>=128);
            distinct+=visible!=(plain[k+2]>=128);
        }
        if (!distinct) goto done;
    }
    printf("G248 moving shadow: %d mismatches across %d samples\n",
           mismatches,9*TW*TH);
    if (mismatches) goto done;
    /* Two adjoining zones with complementary UVs should block exactly
     * the same portion of a finite flame as one continuous source panel.
     * Check both contributions before their sum is clamped. */
    glUniform1f(crop_location,-1.0f);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR) goto done;
    int across=0, seams=0;
    for (int k=0;k<TW*TH*4;k+=4) {
        across+=plain[k+1]>0 && plain[k+2]>0;
        seams+=abs((int)plain[k]-plain[k+1]-plain[k+2])>1;
    }
    printf("G248 split shadow: %d shared samples, %d seams\n",across,seams);
    if (across<100 || seams) goto done;
    /* Shift a finite flame's projection by 1/16 source texel in each
     * direction. Inside the panel the coverage change cannot exceed
     * the displacement times the full alpha range, plus rounding. */
    glUniform1f(crop_location,-4.0f);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR) goto done;
    int peak=0,moving=0,opaque=0,holes=0;
    for (int y=TH/16;y<TH-TH/16;++y) for (int x=TW/16;x<TW-TW/16;++x) {
        int k=(y*TW+x)*4;
        for (int i=1;i<=2;++i) {
            int change=abs((int)plain[k]-plain[k+i]);
            if (change>peak) peak=change;
            moving+=change>0;
        }
        opaque+=plain[k+3]==255;
        holes+=plain[k+3]==0;
    }
    printf("G248 finite shadow motion: %d changed, peak %d/255\n",moving,peak);
    if (moving<100 || peak>18 || !opaque || !holes ||
        opaque+holes!=(TW-TW/8)*(TH-TH/8)) goto done;
    /* A grazing flame can span several texels horizontally while its
     * vertical footprint is nearly zero. Horizontal motion must remain
     * continuous in this anisotropic projection too. */
    glUniform1f(crop_location,-5.0f);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR) goto done;
    int grazing_peak=0,grazing_moving=0;
    for (int y=TH/16;y<TH-TH/16;++y) for (int x=TW/16;x<TW-TW/16;++x) {
        int k=(y*TW+x)*4;
        int change=abs((int)plain[k]-plain[k+1]);
        if (change>grazing_peak) grazing_peak=change;
        grazing_moving+=change>0;
    }
    printf("G248 grazing shadow motion: %d changed, peak %d/255\n",
           grazing_moving,grazing_peak);
    if (grazing_moving<100 || grazing_peak>18) goto done;
    /* Force the binary-mask path with the original G248 alpha as a
     * controlled texture. A finite flame should move continuously between
     * source texels even for masks outside the grate rectangle. */
    glUniform1f(crop_location,-6.0f);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR) goto done;
    int binary_peak=0,binary_moving=0;
    for (int y=TH/16;y<TH-TH/16;++y) for (int x=TW/16;x<TW-TW/16;++x) {
        int k=(y*TW+x)*4;
        int change=abs((int)plain[k]-plain[k+1]);
        if (change>binary_peak) binary_peak=change;
        binary_moving+=change>0;
    }
    printf("Binary mask shadow motion: %d changed, peak %d/255\n",
           binary_moving,binary_peak);
    if (binary_moving<100 || binary_peak>18) goto done;
    /* Project a spherical flame onto a wall with a slanted ray.
     * The vertical footprint widens and correlates with the horizontal
     * coordinate. Compare against the analytic Jacobian. */
    glUniform1f(crop_location,-7.0f);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR ||
        abs((int)plain[0]-(int)(0.02*sqrt(5.0)/4.0*20.0*255.0+0.5))>1 ||
        abs((int)plain[1]-(int)(0.02*sqrt(5.0)/2.0*4.0*255.0+0.5))>1 ||
        abs((int)plain[2]-(int)(0.6*255.0+0.5))>1) goto done;
    printf("Flame wall projection: %u %u %u/255\n",plain[0],plain[1],plain[2]);
    /* Use the real G248 openings with controlled foreground and
     * background depths in red and contrasting colors in blue. An
     * interpolated tap must not admit light through an opaque bar. */
    for (int i=0;i<SW*SH*4;i+=4) {
        rgba[i]=rgba[i+3]?64:192;
        rgba[i+2]=rgba[i+3];
    }
    glUniform1f(crop_location,-2.0f);
    /* A second framing cuts through openings on all four screen edges.
     * Each outer texel needs a depth estimate without an outside sample. */
    for (int inset=0;inset<=1;++inset) {
        int x0=inset?5:0, y0=inset?2:0;
        int width=inset?86:SW, height=inset?81:SH;
        for (int y=0;y<height;++y)
            memcpy(decorated+4*y*width,rgba+4*((y+y0)*SW+x0),4*width);
        /* Both surfaces are static. Give them the same owner so only
         * depth can stop a motion tap crossing an opening. */
        for (int k=3;k<width*height*4;k+=4) decorated[k]=255;
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,decorated);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
        if (glGetError()!=GL_NO_ERROR) goto done;
        int motion=0, aperture=0, partial=0, edges=0;
        for (int y=0;y<TH;++y) for (int x=0;x<TW;++x) {
            int k=4*(y*TW+x);
            motion+=plain[k]!=plain[k+2];
            aperture+=plain[k+1]!=plain[k+2];
            if (!plain[k+3]) goto done;
            if (plain[k+3]==255) continue;
            ++partial;
            int sx=(2*x+1)*width/(2*TW), sy=(2*y+1)*height/(2*TH);
            if (sx==0) edges|=1;
            if (sx==width-1) edges|=2;
            if (sy==0) edges|=4;
            if (sy==height-1) edges|=8;
        }
        printf("G248 blur leaks: %dx%d motion=%d aperture=%d partial=%d edges=%x\n",
               width,height,motion,aperture,partial,edges);
        if (motion || aperture || (inset ? edges!=15 : partial!=fractional)) goto done;
    }
    /* Scale the original G248 colors over a controlled cyan background.
     * F0111 in DUNVIEW.C:4301-4336 blits through index 10. */
    enum { RW=SW*3/2, RH=SH*3/2 };
    for (int y=0;y<SH;++y) for (int x=0;x<SW;++x) {
        int index=indices[(SH-1-y)*SW+x];
        if (index==10) index=4;
        for (int c=0;c<3;++c)
            decorated[4*(y*SW+x)+c]=(palette[index][c]*255+31)/63;
        decorated[4*(y*SW+x)+3]=255;
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,SW,SH,0,GL_RGBA,GL_UNSIGNED_BYTE,decorated);
    glUniform1f(crop_location,-3.0f);
    glViewport(0,0,RW,RH);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,RW,RH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    glViewport(0,0,TW,TH);
    if (glGetError()!=GL_NO_ERROR) goto done;
    int brighter=0,darker=0,hue=0,sharpened=0;
    for (int i=0;i<RW*RH*4;i+=4) {
        brighter+=plain[i]!=0;
        darker+=plain[i+1]!=0;
        hue+=plain[i+2]!=0;
        sharpened+=plain[i+3]!=0;
    }
    printf("G248 upscale: above=%d below=%d hue=%d sharpened=%d\n",
           brighter,darker,hue,sharpened);
    if (brighter || darker || hue || sharpened<100) goto done;
    for (int i=0;i<SW*SH*4;i+=4) rgba[i]=rgba[i+2]=0;
    /* Transparent texels have zero detail. Filtering must not invert
     * the visible iron's normal or introduce a polished rim. */
    if (!csb_v22_live_material_build_f31(profile,palette,&material)) goto done;
    glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,AW,AH,0,GL_RGBA,
                 GL_UNSIGNED_BYTE,material->albedo_rgba);
    glActiveTexture(GL_TEXTURE1);
    glGenTextures(1,&details); glBindTexture(GL_TEXTURE_2D,details);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,AW,AH,0,GL_RGBA,
                 GL_UNSIGNED_BYTE,material->detail_rgba);
    glUniform1i(glGetUniformLocation(program,"details"),1);
    glActiveTexture(GL_TEXTURE0);
    for (int damaged=0;damaged<=1;++damaged) {
        const CSB_V22_AtlasRect *rect=&material->rects[damaged ?
            CSB_V22_F31_DOOR_DESTROYED_D1C_SET0 : CSB_V22_F31_DOOR_D1C_SET0];
        glUniform4f(glGetUniformLocation(program,"panel"),rect->u0,rect->v0,rect->u1,rect->v1);
        glUniform1f(crop_location,damaged ? 0.0f : 1.0f);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
        if (glGetError()!=GL_NO_ERROR) goto done;
        int edges=0, inverted=0, glossy=0;
        for (int k=0;k<TW*TH*4;k+=4) {
            if (plain[k+3]<128 || plain[k+2]==255) continue;
            ++edges;
            /* The atlas builder emits a forward normal and roughness
             * of at least 0.5. Allow two bytes for GL filtering. */
            inverted+=plain[k]<128;
            glossy+=plain[k+1]<126;
        }
        printf("G248 damaged=%d visible edges=%d inverted=%d glossy=%d\n",
               damaged,edges,inverted,glossy);
        if (edges<1000 || inverted || glossy) goto done;
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,SW,SH,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    glDeleteProgram(program); program=0;
    glShaderSource(fs,1,&metal_fragment,NULL); glCompileShader(fs);
    glGetShaderiv(fs,GL_COMPILE_STATUS,&ok); if (!ok) goto done;
    program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) goto done;
    glUseProgram(program); glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,plain);
    if (glGetError()!=GL_NO_ERROR) goto done;
    {
        int nx_low=255,nx_high=0,rough_low=255,rough_high=0;
        for (int i=0;i<TW*TH;++i) {
            int nx=plain[4*i],rough=plain[4*i+3];
            if (nx<nx_low) nx_low=nx;
            if (nx>nx_high) nx_high=nx;
            if (rough<rough_low) rough_low=rough;
            if (rough>rough_high) rough_high=rough;
        }
        printf("G254 forged metal: normal %d..%d, roughness %d..%d\n",
               nx_low,nx_high,rough_low,rough_high);
        success=nx_high-nx_low>=4 && nx_high-nx_low<80 &&
                rough_high-rough_low>=8 && rough_high-rough_low<80;
    }
done:
    csb_v22_live_material_free_f31(material);
    if (details) glDeleteTextures(1,&details);
    if (dither) glEnable(GL_DITHER);
    glBindFramebuffer(GL_FRAMEBUFFER,0); glUseProgram(0);
    glBindVertexArray(0); glBindTexture(GL_TEXTURE_2D,0);
    if (vao) glDeleteVertexArrays(1,&vao);
    if (fbo) glDeleteFramebuffers(1,&fbo);
    if (texture) glDeleteTextures(1,&texture);
    if (target) glDeleteTextures(1,&target);
    if (program) glDeleteProgram(program);
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    return success;
}

static int draw_frame(CSB_V22_GLViewport *viewport, CSB_V1_BootProfile *profile,
                      CSB_V1_RuntimeProfile *runtime, uint8_t palette[256][3],
                      float projection[16], uint8_t *output, int *quads,
                      GLuint *primitives)
{
    GLuint query;
    glGenQueries(1, &query);
    glBeginQuery(GL_PRIMITIVES_GENERATED, query);
    int ok = csb_v22_gl_viewport_draw_wide_contents(viewport,profile,runtime,palette,
        projection,output,sizeof(decorated),W*4,quads);
    glEndQuery(GL_PRIMITIVES_GENERATED);
    glGetQueryObjectuiv(query, GL_QUERY_RESULT, primitives);
    glDeleteQueries(1, &query);
    return ok && glGetError() == GL_NO_ERROR;
}

/* The native-aperture presenter must retain the same F0110 button and
 * frame as the panoramic path, including shared-texture output. */
static int check_native_button(CSB_V1_BootProfile *profile, CSB_V1_RuntimeProfile *runtime,
                               uint8_t palette[256][3], size_t off)
{
    enum { NW=448, NH=272, BYTES=NW*NH*4 };
    static uint8_t native[BYTES], wide[BYTES], plain_native[BYTES];
    CSB_V22_GLViewport viewport={0};
    float projection[16];
    int q=0, ok=0, changed=0, stage=0;
    CSB_V1_DungeonData *d=runtime->dungeon_handle;
    uint8_t saved=d->raw_data[off], unused=0;
    if (!csb_v22_source_projection(NW,NH,projection)) goto done;
    stage=1;
    if (!csb_v22_gl_viewport_open(&viewport,NW,NH,profile,palette)) goto done;
    stage=2;
    if (!csb_v22_gl_viewport_draw(&viewport,profile,runtime,palette,projection,
                                  native,sizeof(native),NW*4,&q)) goto done;
    stage=3;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,profile,runtime,palette,
                                  projection,wide,sizeof(wide),NW*4,&q)) goto done;
    stage=4;
    if (memcmp(native,wide,sizeof(native))) goto done;
    stage=5;
    if (!csb_v22_gl_viewport_shared_output(&viewport,1) ||
        !csb_v22_gl_viewport_draw(&viewport,profile,runtime,palette,projection,
                                  &unused,0,NW*4,&q)) goto done;
    unsigned texture=csb_v22_gl_viewport_shared_output(&viewport,0);
    if (!texture) goto done;
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,wide);
    if (glGetError()!=GL_NO_ERROR || memcmp(native,wide,sizeof(native))) goto done;
    d->raw_data[off]&=(uint8_t)~0x40;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,profile,runtime,palette,
            projection,plain_native,sizeof(plain_native),NW*4,&q)) goto done;
    for (int y=84;y<108;++y) for (int x=332;x<356;++x) {
        size_t p=((size_t)y*NW+x)*4;
        for (int c=0;c<3;++c) if (abs((int)native[p+c]-(int)plain_native[p+c])>=20) {
            ++changed; break;
        }
    }
    printf("Native-aperture F0110 button: %d changed pixels\n",changed);
    ok=changed>=60;
done:
    if (!ok) fprintf(stderr,"Native button check stopped at stage %d\n",stage);
    d->raw_data[off]=saved;
    csb_v22_gl_viewport_close(&viewport);
    return ok;
}

/* With the carved stone every door beside the view has a red button (G453),
 * and the right jamb it hangs on. The door is at (18,6), east of the party. */
static int check_stone_doors(CSB_V1_BootProfile *profile, CSB_V1_RuntimeProfile *runtime,
    CSB_V1_DungeonData *dungeon, const uint8_t palette[256][3], size_t off)
{
    static const int poses[][2]={{17,6},{17,5},{17,7},{16,5},{16,4}};
    CSB_V22_GLViewport viewport={0};
    float projection[16];
    int quads=-1,ok=0;
    for (int x=14;x<=17;++x) for (int y=3;y<=8;++y) {
        uint8_t *square=dungeon->raw_data+dungeon->level_offsets[0]+
            x*dungeon->level_heights[0]+y;
        if (!(*square&0x10)) *square=0x20;
    }
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,profile,palette)) goto done;
    for (size_t i=0;i<sizeof(poses)/sizeof(poses[0]);++i) {
        int changed=0,red=0,lateral=6-poses[i][1];
        runtime->party_x=poses[i][0]; runtime->party_y=poses[i][1];
        dungeon->raw_data[off]|=0x40;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads)) goto done;
        dungeon->raw_data[off]&=(uint8_t)~0x40;
        const int drawn=csb_v22_gl_viewport_draw_wide_contents(&viewport,profile,runtime,
            palette,projection,plain,sizeof(plain),W*4,&quads);
        dungeon->raw_data[off]|=0x40;
        if (!drawn) goto done;
        for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
            const uint8_t *a=plain+4*(y*W+x),*b=decorated+4*(y*W+x);
            if (abs(a[0]-b[0])+abs(a[1]-b[1])+abs(a[2]-b[2])<24) continue;
            ++changed;
            red+=b[0]>10 && b[0]>2*b[1] && b[0]>3*b[2];
        }
        printf("stone D%d lane %+d: button %d pixels, %d red\n",
               18-poses[i][0],lateral,changed,red);
        /* To the left the wall of the nearer square hides the right jamb. */
        if (lateral>=0 ? changed<40 || changed>900 || red<5 : changed>900) goto done;
    }
    ok=1;
done:
    csb_v22_gl_viewport_close(&viewport);
    return ok;
}

int main(int argc, char **argv)
{
    static CSB_V1_BootProfile profile;
    CSB_V1_DungeonData dungeon={0};
    CSB_V22_GLViewport viewport={0};
    CSB_V1_RuntimeProfile *runtime;
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL,*exe=NULL,palette[256][3];
    size_t graphics_size=0,exe_size=0;
    float projection[16];
    int result=1,quads=-1,shared_quads=-1;
    unsigned texture;
    const int stone=argc==6 && !strcmp(argv[5],"stone");
    if (argc!=5 && !stone) return 1;
    graphics=read_file(argv[2],&graphics_size);
    exe=read_file(argv[3],&exe_size);
    FILE *f=fopen(argv[1],"rb");
    if (!graphics || !exe || !f) { if (f) fclose(f); result=77; FAIL(); }
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon,argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,0,palette) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,graphics_size,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) FAIL();
    size_t layout_size=receipt.stream_byte_count;

    /* F31E/J share these C696 origins, native images and index-10 masks.
     * G91/G92 reuse the center tops. C721 starts one row above C720. */
    static const struct {
        int graphic, zone, x, y, width, height, transparent;
        uint32_t hash;
    } frames[] = {
        {86,728,96,0,32,123,144,0x019109b4u},
        {88,724,65,21,18,65,26,0xedfccc77u}, {88,725,141,21,18,65,26,0xedfccc77u},
        {92,730,77,21,70,3,7,0xe1a581b8u},
        {89,722,82,27,10,42,6,0xcc7f9aa0u}, {89,723,132,27,10,42,6,0xcc7f9aa0u},
        {91,732,0,14,102,4,12,0x23bd023cu}, {91,734,122,14,102,4,12,0x23bd023cu},
        {92,729,6,22,70,3,7,0xe1a581b8u}, {92,731,160,22,70,3,7,0xe1a581b8u},
        {90,718,16,27,16,43,186,0xe82b7df7u}, {90,719,73,27,16,43,186,0xe82b7df7u},
        {90,720,147,27,16,43,186,0xe82b7df7u}, {90,721,192,26,16,43,186,0xe82b7df7u}
    };
    static uint8_t decoded[65536];
    CSB_V1_FmtownsItemDecodeReceipt part;
    int sx,sy;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,453,
            decoded,sizeof(decoded),&part) || part.width!=8 || part.height!=9 ||
        part.pixel_fnv1a!=0x657ad4f8u) FAIL();
    for (size_t i=0;i<sizeof(frames)/sizeof(frames[0]);++i) {
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,frames[i].graphic,
                decoded,sizeof(decoded),&part) ||
            part.width!=frames[i].width || part.height!=frames[i].height ||
            part.pixel_fnv1a!=frames[i].hash ||
            !csb_v1_media720_f0635_object_origin(layout,layout_size,frames[i].zone,
                part.width,part.height,0,0,&sx,&sy) ||
            sx!=frames[i].x || sy!=frames[i].y) FAIL();
        int transparent=0;
        for (size_t j=0;j<part.pixel_count;++j) transparent+=decoded[j]==10;
        if (transparent!=frames[i].transparent) FAIL();
    }

    profile.variant_id=!strcmp(argv[4],"J") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile.fmtowns_graphics_bytes=graphics;
    profile.fmtowns_graphics_size=graphics_size;
    profile.fmtowns_executable_bytes=exe;
    profile.fmtowns_executable_size=exe_size;
    profile.fmtowns_layout696_bytes=layout;
    profile.fmtowns_layout696_size=receipt.stream_byte_count;
    runtime=&profile.runtime;
    csb_v1_runtime_init(runtime,NULL);
    runtime->variant_id=profile.variant_id;
    runtime->dungeon_handle=&dungeon;
    runtime->current_level=0; runtime->party_x=17; runtime->party_y=6;
    runtime->party_dir=1; runtime->dungeon_view_palette_index=0;
    int raw=csb_v1_dungeon_get_raw_square(&dungeon,0,18,6);
    int thing=csb_v1_dungeon_get_first_thing(&dungeon,0,18,6), type, bytes;
    const uint8_t *door=csb_v1_dungeon_get_thing_record(&dungeon,(uint16_t)thing,&type,NULL,&bytes);
    if (raw<0 || raw>>5!=4 || ((raw>>3)&1)==1 || !door || type!=0 || bytes<4 ||
        !(door[2]&0x40)) FAIL();
    /* F0096 / F0111 select G248 for this closed set-zero panel.
     * The principal colour of the 16 openings is transparent index 10. */
    if ((raw&7)!=4 || (door[2]&1) || dungeon.map_door_set0[0]!=0 ||
        !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,248,
            decoded,sizeof(decoded),&part) ||
        part.width!=96 || part.height!=88 || part.pixel_fnv1a!=0xdee3684au) FAIL();
    int holes=0;
    for (size_t j=0;j<part.pixel_count;++j) holes+=decoded[j]==10;
    if (holes!=3974) FAIL();
    size_t off=(size_t)(door-dungeon.raw_data)+2;
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; FAIL(); }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB wide door button",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (stone) {
        result=check_stone_doors(&profile,runtime,&dungeon,palette,off) ? 0 : 1;
        if (result) FAIL();
        goto done;
    }
    if (!check_native_button(&profile,runtime,palette,off)) FAIL();
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,248,
            decoded,sizeof(decoded),&part) || part.width!=96 || part.height!=88 ||
        part.pixel_fnv1a!=0xdee3684au || !check_door_materials(decoded,&profile,palette)) FAIL();
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette)) FAIL();
    /* G453 has five beveled bands of four quads and one front cap. */
    const GLuint button_triangles=2u*(5u*4u+1u);
    GLuint frame_primitives, flat_primitives;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    /* The middle G248 bar in the original (17,6,E) capture is
     * neutral grey. Sample the interior of its D1C projection, away
     * from the relief fasteners and the button. */
    {
        unsigned sum=0, count=0;
        for (int y=56;y<61;++y) for (int x=301;x<412;++x) {
            const uint8_t *pixel=decorated+4*(y*W+x);
            sum+=pixel[0]+pixel[1]+pixel[2];
            count+=3;
        }
        float mean=(float)sum/count;
        printf("F31%s D1C G248 bar mean: %.2f\n",argv[4],mean);
        if (mean<140.0f || mean>175.0f) FAIL();
    }
    dungeon.raw_data[off]&=(uint8_t)~0x40;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives) || frame_primitives!=flat_primitives+button_triangles) FAIL();
    size_t changed=0;
    int minx=W,miny=H,maxx=-1,maxy=-1;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        size_t i=((size_t)y*W+x)*4;
        int difference=0;
        for (int c=0;c<3;++c) {
            int delta=abs((int)plain[i+c]-(int)decorated[i+c]);
            if (delta>difference) difference=delta;
        }
        /* Ignore small changes from the temporal display pass. */
        if (difference<20) continue;
        ++changed;
        if (x<minx) minx=x;
        if (x>maxx) maxx=x;
        if (y<miny) miny=y;
        if (y>maxy) maxy=y;
    }
    printf("F31%s (17,6,E) D1C button: %zu pixels, bounds %d,%d..%d,%d\n",
           argv[4],changed,minx,miny,maxx,maxy);
    /* Native 8x9 anchor scaled by H/136. Reject nearly occluded buttons. */
    int expected_x=(int)(W*0.5+(167-112)*(double)H/136.0);
    int expected_y=(int)(43.0*H/136.0);
    if (changed<150 || maxx-minx<11 || maxy-miny<13 ||
        abs(minx-expected_x)>3 || abs(miny-expected_y)>3) FAIL();
    dungeon.raw_data[off]|=0x40;
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* The source wall-set selector changes the frame, including the
     * right jamb and top, independently of the button. */
    int saved_set=dungeon.map_wall_set[0];
    if (saved_set!=0) FAIL();
    dungeon.map_wall_set[0]=1;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    printf("F31%s D1C frame and flat primitives: %u/%u\n",
           argv[4],frame_primitives,flat_primitives);
    /* G87 contributes two 109-quad jambs and G91 a 19-quad lintel.
     * Each replaces a single flat quad. Verify actual submitted geometry
     * independently of palette, exposure and display postprocessing. */
    if (frame_primitives < flat_primitives + 2u*(2u*109u+19u-3u)) FAIL();
    int jamb=0, top=0;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        size_t i=((size_t)y*W+x)*4;
        int delta=0;
        for (int c=0;c<3;++c) {
            int v=abs((int)plain[i+c]-(int)decorated[i+c]);
            if (v>delta) delta=v;
        }
        if (delta<20) continue;
        if (x>=430 && x<455 && y>=85 && y<160) ++jamb;
        if (x>=275 && x<430 && y>=19 && y<23) ++top;
    }
    printf("F31%s D1C wall-set frame: %d jamb, %d top pixels differ\n",
           argv[4],jamb,top);
    if (jamb<400 || top<200) FAIL();
    dungeon.map_wall_set[0]=saved_set;
    /* Index 10 is invisible on G248. Change only that entry to another
     * source colour and compare the panel, including all cut edges. */
    CSB_V22_GLViewport masked={0};
    uint8_t alt[256][3];
    memcpy(alt,palette,sizeof(alt));
    memcpy(alt[10],palette[0],3);
    size_t gate=dungeon.level_offsets[0]+18*dungeon.level_heights[0]+6;
    if (dungeon.raw_data[gate]!=0x94 || !(door[2]&0x20)) FAIL();
    if (!csb_v22_gl_viewport_open(&masked,W,H,&profile,alt)) FAIL();
    for (int state=5;state>=4;--state) {
        dungeon.raw_data[gate]=(uint8_t)(0x90|state);
        int drawn=draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                             &quads,&frame_primitives) &&
                  draw_frame(&masked,&profile,runtime,alt,projection,plain,
                             &quads,&flat_primitives);
        int halo=0, changed_pixels=0;
        for (int y=30;y<158;++y) for (int x=285;x<419;++x) {
            size_t i=((size_t)y*W+x)*4;
            int pixel=0;
            for (int c=0;c<3;++c) {
                int delta=abs((int)plain[i+c]-(int)decorated[i+c]);
                if (delta>pixel) pixel=delta;
            }
            if (pixel>halo) halo=pixel;
            changed_pixels+=pixel>1;
        }
        printf("F31%s D1C G248 state %d transparent colour max delta: %d, pixels: %d\n",
               argv[4],state,halo,changed_pixels);
        if (!drawn || halo>1) {
            csb_v22_gl_viewport_close(&masked);
            FAIL();
        }
    }
    csb_v22_gl_viewport_close(&masked);
    /* G257 has 18 faceted flares, G248 has 60 five-quad pieces. */
    const GLuint ra_triangles=18u*13u*2u;
    dungeon.map_door_set0[0]=3;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    dungeon.map_door_set0[0]=0;
    printf("F31%s D1C G248 vs set three primitives: %u/%u\n",
           argv[4],frame_primitives,flat_primitives);
    if (frame_primitives+ra_triangles!=flat_primitives+60u*5u*2u) FAIL();
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives) || frame_primitives!=flat_primitives ||
        memcmp(decorated,plain,sizeof(plain))) FAIL();
    /* The prison gate rises vertically. Compare the projected lower
     * boundary of each C3791..3 crop with the same gate fully open. */
    dungeon.raw_data[gate]=0x90;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    for (int state=1;state<=3;++state) {
        dungeon.raw_data[gate]=(uint8_t)(0x90|state);
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                        &quads,&frame_primitives)) FAIL();
        const double w=projection[15]-0.98*projection[11];
        const double bottom=1.0-(22*state+1)/88.0;
        const double last=(1-(bottom*projection[5]-0.98*projection[9]+projection[13])/w)*H/2;
        int changed[2]={0};
        for (int i=0;i<2;++i) {
            int y=(int)round(last)-1+i;
            if (y<0 || y>=H) FAIL();
            for (int x=285;x<419;++x) {
                int k=4*(y*W+x);
                changed[i]+=abs((int)decorated[k]-plain[k])>12;
            }
        }
        printf("F31%s G248 state %d last row and below: %d/%d\n",
               argv[4],state,changed[0],changed[1]);
        if (changed[0]<4 || changed[1]>1) FAIL();
    }
    dungeon.raw_data[gate]=0x94;
    /* The same original door is two squares ahead from (16,6). F0121
     * selects the D2 frame graphics and C724/C725/C730 layout zones. */
    runtime->party_x=16;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    dungeon.map_wall_set[0]=1;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    printf("F31%s D2C frame and flat primitives: %u/%u\n",
           argv[4],frame_primitives,flat_primitives);
    if (frame_primitives != flat_primitives + 2u*(2u*109u+19u-3u)) FAIL();
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,88,
            decoded,sizeof(decoded),&part) ||
        !csb_v1_media720_f0635_object_origin(layout,layout_size,724,
            part.width,part.height,0,0,&sx,&sy)) FAIL();
    int d2left=(int)(W*0.5+(sx-112)*(double)H/136.0);
    int d2top=(int)(sy*(double)H/136.0);
    int right=(int)(W*0.5+(sx+part.width-112)*(double)H/136.0);
    int bottom=(int)((sy+part.height)*(double)H/136.0);
    int d2_changed=0;
    for (int y=d2top;y<bottom && y<H;++y)
        for (int x=d2left;x<right && x<W;++x) {
            if (x<0 || y<0) continue;
            size_t i=((size_t)y*W+x)*4;
            int delta=0;
            for (int c=0;c<3;++c) {
                int v=abs((int)plain[i+c]-(int)decorated[i+c]);
                if (v>delta) delta=v;
            }
            d2_changed+=delta>=20;
        }
    printf("F31%s D2C source jamb region: %d changed pixels\n",argv[4],d2_changed);
    if (d2_changed<80) FAIL();
    dungeon.map_wall_set[0]=saved_set;
    /* At D2 F0110 shrinks G453 with C21 and G0199, then
     * F0791 places the 5x6 result in C1952. */
    dungeon.raw_data[off]&=(uint8_t)~0x40;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives) || frame_primitives!=flat_primitives+button_triangles ||
        !csb_v1_media720_f0635_object_origin(layout,layout_size,1952,5,6,0,0,
                                             &sx,&sy)) FAIL();
    changed=0; minx=W; miny=H; maxx=maxy=-1;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        size_t i=((size_t)y*W+x)*4;
        int delta=0;
        for (int c=0;c<3;++c) {
            int v=abs((int)plain[i+c]-(int)decorated[i+c]);
            if (v>delta) delta=v;
        }
        if (delta<20) continue;
        ++changed;
        if (x<minx) minx=x;
        if (x>maxx) maxx=x;
        if (y<miny) miny=y;
        if (y>maxy) maxy=y;
    }
    printf("F31%s D2C button: %zu pixels, bounds %d,%d..%d,%d; zone %d,%d\n",
           argv[4],changed,minx,miny,maxx,maxy,sx,sy);
    expected_x=(int)(W*0.5+(sx-112)*(double)H/136.0);
    expected_y=(int)(sy*(double)H/136.0);
    if (changed<25 || abs(minx-expected_x)>3 || abs(miny-expected_y)>3 ||
        maxx-minx>9 || maxy-miny>11) FAIL();
    dungeon.raw_data[off]|=0x40;
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* F0118 selects D3C for the same original front door. D3
     * has two jambs and no top, with a 14/32 scaled button. */
    runtime->party_x=15;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    dungeon.raw_data[off]&=(uint8_t)~0x40;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives) || frame_primitives!=flat_primitives+button_triangles ||
        !csb_v1_media720_f0635_object_origin(layout,layout_size,1951,4,4,0,0,
                                             &sx,&sy)) FAIL();
    changed=0; minx=W; miny=H; maxx=-1; maxy=-1;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        size_t i=((size_t)y*W+x)*4;
        int delta=0;
        for (int c=0;c<3;++c) {
            int v=abs((int)plain[i+c]-(int)decorated[i+c]);
            if (v>delta) delta=v;
        }
        if (delta<20) continue;
        ++changed;
        if (x<minx) minx=x;
        if (x>maxx) maxx=x;
        if (y<miny) miny=y;
        if (y>maxy) maxy=y;
    }
    printf("F31%s D3C button: %zu pixels, bounds %d,%d..%d,%d; zone %d,%d\n",
           argv[4],changed,minx,miny,maxx,maxy,sx,sy);
    expected_x=(int)(W*0.5+(sx-112)*(double)H/136.0);
    expected_y=(int)(sy*(double)H/136.0);
    if (changed<8 || abs(minx-expected_x)>3 || abs(miny-expected_y)>3 ||
        maxx-minx>8 || maxy-miny>8) FAIL();
    dungeon.raw_data[off]|=0x40;
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* D3 has only the left and mirrored right frame graphics.
     * Compare against a controlled alternate wall-set selector. */
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,89,
            decoded,sizeof(decoded),&part) ||
        !csb_v1_media720_f0635_object_origin(layout,layout_size,723,
            part.width,part.height,0,0,&sx,&sy)) FAIL();
    dungeon.map_wall_set[0]=1;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    printf("F31%s D3C frame and flat primitives: %u/%u\n",
           argv[4],frame_primitives,flat_primitives);
    if (frame_primitives != flat_primitives + 2u*(2u*73u-2u)) FAIL();
    int d3_jamb=0;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        double source_x=112.0+(x-W*0.5)*136.0/H;
        double source_y=y*136.0/H;
        if (source_x<sx || source_x>=sx+part.width ||
            source_y<sy || source_y>=sy+part.height) continue;
        size_t j=((size_t)y*W+x)*4;
        int delta=0;
        for (int c=0;c<3;++c) {
            int v=abs((int)plain[j+c]-(int)decorated[j+c]);
            if (v>delta) delta=v;
        }
        d3_jamb+=delta>=20;
    }
    printf("F31%s D3C right jamb: %d changed pixels, zone %d,%d %dx%d\n",
           argv[4],d3_jamb,sx,sy,part.width,part.height);
    if (d3_jamb<25) FAIL();
    dungeon.map_wall_set[0]=saved_set;
    /* F0117 draws the only lateral button, in D3R at C1950.
     * The same door is at (18,6), east of (15,5). */
    /* The original surrounding squares are walls. Open the two
     * lateral approaches in memory to expose the same source door. */
    size_t approach[12];
    uint8_t saved_approach[12];
    int approach_count=0;
    for (int y=5;y<=7;y+=2) for (int x=15;x<=17;++x) {
        size_t pos=(size_t)dungeon.level_offsets[0]+x*dungeon.level_heights[0]+y;
        approach[approach_count]=pos;
        saved_approach[approach_count++]=dungeon.raw_data[pos];
        if (dungeon.raw_data[pos]&0x10) FAIL();
        dungeon.raw_data[pos]=0x20;
    }
    for (int y=4;y<=8;++y) if (y!=6) {
        size_t pos=(size_t)dungeon.level_offsets[0]+18*dungeon.level_heights[0]+y;
        if (dungeon.raw_data[pos]&0x10) FAIL();
        approach[approach_count]=pos;
        saved_approach[approach_count++]=dungeon.raw_data[pos];
        dungeon.raw_data[pos]=0x20;
    }
    {
        size_t pos=(size_t)dungeon.level_offsets[0]+15*dungeon.level_heights[0]+6;
        if (dungeon.raw_data[pos]&0x10) FAIL();
        approach[approach_count]=pos;
        saved_approach[approach_count++]=dungeon.raw_data[pos];
        dungeon.raw_data[pos]=0x20;
    }
    runtime->party_x=15; runtime->party_y=5;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    dungeon.raw_data[off]&=(uint8_t)~0x40;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives) || frame_primitives!=flat_primitives+button_triangles ||
        !csb_v1_media720_f0635_object_origin(layout,layout_size,1950,4,4,0,0,
                                             &sx,&sy)) FAIL();
    changed=0; minx=W; miny=H; maxx=-1; maxy=-1;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        size_t i=((size_t)y*W+x)*4;
        int delta=0;
        for (int c=0;c<3;++c) {
            int v=abs((int)plain[i+c]-(int)decorated[i+c]);
            if (v>delta) delta=v;
        }
        if (delta<20) continue;
        ++changed;
        if (x<minx) minx=x;
        if (x>maxx) maxx=x;
        if (y<miny) miny=y;
        if (y>maxy) maxy=y;
    }
    printf("F31%s D3R button: %zu pixels, bounds %d,%d..%d,%d; zone %d,%d\n",
           argv[4],changed,minx,miny,maxx,maxy,sx,sy);
    expected_x=(int)(W*0.5+(sx-112)*(double)H/136.0);
    expected_y=(int)(sy*(double)H/136.0);
    if (changed<8 || abs(minx-expected_x)>3 || abs(miny-expected_y)>3 ||
        maxx-minx>8 || maxy-miny>8) FAIL();
    dungeon.raw_data[off]|=0x40;
    /* D3L has jambs but no F0110 call. Compare wall-set selection
     * within its C718 left jamb, then verify the button bit is inert. */
    runtime->party_y=7;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    dungeon.raw_data[off]&=(uint8_t)~0x40;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,90,
            decoded,sizeof(decoded),&part) ||
        !csb_v1_media720_f0635_object_origin(layout,layout_size,718,
            part.width,part.height,0,0,&sx,&sy)) FAIL();
    int x0=(int)(W*0.5+(sx-112)*(double)H/136.0);
    int y0=(int)(sy*(double)H/136.0);
    int x1=(int)(W*0.5+(sx+part.width-112)*(double)H/136.0);
    int y1=(int)((sy+part.height)*(double)H/136.0);
    int max_delta=0;
    for (int y=y0;y<y1;++y) for (int x=x0;x<x1;++x) {
        if (x<0 || x>=W || y<0 || y>=H) continue;
        size_t j=((size_t)y*W+x)*4;
        for (int c=0;c<3;++c) {
            int v=abs((int)plain[j+c]-(int)decorated[j+c]);
            if (v>max_delta) max_delta=v;
        }
    }
    printf("F31%s D3L button bit: maximum jamb delta %d\n",argv[4],max_delta);
    if (max_delta>8) FAIL();
    dungeon.raw_data[off]|=0x40;
    /* Each lateral D1/D2 top replaces a flat quad with 19 quads.
     * Each D3 side has two G90 jambs with 109 visible quads each.
     * Check both the submitted geometry and its native C696 zones. */
    for (int depth=1;depth<=3;++depth) for (int lateral=-1;lateral<=1;lateral+=2) {
        runtime->party_x=18-depth; runtime->party_y=6-lateral;
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                        &quads,&frame_primitives)) FAIL();
        dungeon.map_wall_set[0]=1;
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                        &quads,&flat_primitives)) FAIL();
        dungeon.map_wall_set[0]=saved_set;
        printf("F31%s D%d%c frame and flat primitives: %u/%u\n",
               argv[4],depth,lateral<0 ? 'L' : 'R',frame_primitives,flat_primitives);
        if (frame_primitives != flat_primitives +
                (depth==3 ? 4u*(109u-1u) : 2u*(19u-1u))) FAIL();
        int zone=depth==3 ? (lateral<0 ? 718 : 720) : (depth==1 ? 733 : 730)+lateral;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,
                depth==3 ? 90 : depth==1 ? 91 : 92,decoded,sizeof(decoded),&part)) FAIL();
        for (int slice=0;slice<(depth==3 ? 2 : 1);++slice) {
            if (!csb_v1_media720_f0635_object_origin(layout,layout_size,zone+slice,
                    part.width,part.height,0,0,&sx,&sy)) FAIL();
            int n=0;
            for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
                double px=112.0+(x-W*0.5)*136.0/H, py=y*136.0/H;
                if (px<sx || px>=sx+part.width || py<sy || py>=sy+part.height) continue;
                size_t j=((size_t)y*W+x)*4;
                int delta=0;
                for (int c=0;c<3;++c) {
                    int v=abs((int)plain[j+c]-(int)decorated[j+c]);
                    if (v>delta) delta=v;
                }
                n+=delta>=20;
            }
            printf("F31%s D%d%c %s: %d changed pixels, C%d\n",
                   argv[4],depth,lateral<0 ? 'L' : 'R',depth==3 ? "jamb" : "top",
                   n,zone+slice);
            if (n<15) FAIL();
        }
        /* Only F0117:6593 calls F0110 for a lateral door (D3R). */
        if (depth<3) {
            dungeon.raw_data[off]&=(uint8_t)~0x40;
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                    projection,plain,sizeof(plain),W*4,&quads)) FAIL();
            dungeon.raw_data[off]|=0x40;
            for (size_t j=0;j<sizeof(plain);++j)
                if (abs((int)plain[j]-(int)decorated[j])>8) FAIL();
        }
    }
    for (int i=0;i<approach_count;++i)
        dungeon.raw_data[approach[i]]=saved_approach[i];
    /* Both F31 editions start with the set-one door open. Close it in
     * memory without changing its type, orientation or surroundings. */
    runtime->party_x=19; runtime->party_y=1; runtime->party_dir=2;
    size_t panel=(size_t)dungeon.level_offsets[0]+19*dungeon.level_heights[0]+2;
    if (dungeon.raw_data[panel]!=0x98 || dungeon.map_door_set1[0]!=1 ||
        csb_v22_door_set_from_dungeon(&dungeon,0,19,2)!=1 ||
        !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,251,
            decoded,sizeof(decoded),&part) || part.width!=96 || part.height!=88 ||
        part.pixel_fnv1a!=0xdddd11f2u) FAIL();
    /* Stand in the open doorway and face east. Rotate only the door
     * in memory for the C17 control, leaving the view unchanged. */
    runtime->party_y=2; runtime->party_dir=1;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    dungeon.raw_data[panel]^=8;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    dungeon.raw_data[panel]^=8;
    printf("F31%s D0C primitives: %u/%u\n",argv[4],frame_primitives,flat_primitives);
    if (frame_primitives!=flat_primitives+2u*87u) FAIL();
    int visible=0, channel_contrast=0;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        int p=4*(y*W+x);
        if (abs(decorated[p]-plain[p])<4) continue;
        if (x<326 || x>377 || y>195) FAIL();
        ++visible;
    }
    for (int y=40;y<160;++y) {
        int p=4*(y*W+W/2);
        channel_contrast+=decorated[p-64]+decorated[p+64]-2*decorated[p];
    }
    printf("F31%s C728 changed pixels: %d, mean channel contrast: %.1f\n",
           argv[4],visible,channel_contrast/240.0);
    if (visible<6500 || channel_contrast<20*240) FAIL();
    /* G86 uses only grayscale source colors. The near track should retain
     * that stone appearance under the warm dungeon lighting. */
    {
        int chroma=0, samples=0;
        for (int y=40;y<160;++y) for (int x=334;x<371;++x) {
            const uint8_t *p=decorated+4*(y*W+x);
            int low=p[0],high=p[0];
            for (int c=1;c<3;++c) {
                if (p[c]<low) low=p[c];
                if (p[c]>high) high=p[c];
            }
            chroma+=high-low; ++samples;
        }
        printf("F31%s G86 mean channel spread: %.2f\n",argv[4],(double)chroma/samples);
        if (chroma>15*samples) FAIL();
    }
    runtime->csbwin_character_tail_see_thru_walls=1;
    if (csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    runtime->csbwin_character_tail_see_thru_walls=0;
    runtime->party_y=1; runtime->party_dir=2;
    dungeon.raw_data[panel]|=4;
    {
        /* The original (19,2) door selects map ornament 1, G441.
         * F31 full-dungeon D1C shows its gray grille at C3790+(33,22).
         * Compare against the same panel with only the ornament removed. */
        int thing=csb_v1_dungeon_get_first_thing(&dungeon,0,19,2);
        int type,bytes,px,py;
        const uint8_t *door=csb_v1_dungeon_get_thing_record(
            &dungeon,(uint16_t)thing,&type,NULL,&bytes);
        uint8_t grille[30*19];
        if (!door || type!=0 || bytes<4 || ((door[2]>>1)&15)!=1 ||
            !csb_v22_wide_door_d1_panel_origin(layout,receipt.stream_byte_count,&px,&py) ||
            px!=64 || py!=16 ||
            !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,441,
                grille,sizeof(grille),&part) || part.width!=30 || part.height!=19 ||
            part.pixel_fnv1a!=0x6d22d3c5u || !(door[2]&0x20)) FAIL();
        size_t flag=(size_t)(door-dungeon.raw_data)+2;
        uint8_t original=dungeon.raw_data[flag];
        /* F0111 state 3 selects source rows 21..87. G441's native
         * rows 22..40 therefore move to destination rows 1..19. */
        const int poses[]={4,3};
        for (size_t pose=0;pose<sizeof(poses)/sizeof(*poses);++pose) {
            int state=poses[pose], shift=state==3 ? 21 : 0;
            dungeon.raw_data[panel]=(uint8_t)(0x98|state);
            dungeon.raw_data[flag]=original;
            if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                            &quads,&frame_primitives)) FAIL();
            dungeon.raw_data[flag]&=(uint8_t)~0x1e;
            if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                            &quads,&flat_primitives)) FAIL();
            int changed=0,neutral=0,outside=0;
            double left=W*0.5+(px+33-112)*H/136.0;
            double right=W*0.5+(px+63-112)*H/136.0;
            double top=(py+22-shift)*H/136.0, bottom=(py+41-shift)*H/136.0;
            for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
                int k=4*(y*W+x), delta=0, low=255,high=0;
                for (int c=0;c<3;++c) {
                    int diff=abs((int)decorated[k+c]-(int)plain[k+c]);
                    if (diff>delta) delta=diff;
                    if (decorated[k+c]<low) low=decorated[k+c];
                    if (decorated[k+c]>high) high=decorated[k+c];
                }
                if (delta<=6) continue;
                ++changed; neutral+=high-low<25;
                if (x<left-3 || x>right+3 || y<top-3 || y>bottom+3) ++outside;
            }
            printf("F31%s G441 D1C state %d grille: changed %d, neutral %d, outside %d\n",
                   argv[4],state,changed,neutral,outside);
            if (changed<700 || neutral*100<changed*90 || outside>12) FAIL();
        }
        /* A split leaf has a different horizontal blit. Do not apply
         * the vertical transform when the same door is set to split. */
        dungeon.raw_data[panel]=0x9b;
        dungeon.raw_data[flag]=original & (uint8_t)~0x20;
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                        &quads,&frame_primitives)) FAIL();
        dungeon.raw_data[flag]&=(uint8_t)~0x1e;
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                        &quads,&flat_primitives) || memcmp(decorated,plain,sizeof(plain)))
            FAIL();
        /* The grille is fully cropped in states 1/2 and omitted for
         * the destroyed state until damage-mask composition is supported. */
        const int states[]={0,1,2,5};
        for (size_t j=0;j<sizeof(states)/sizeof(*states);++j) {
            dungeon.raw_data[panel]=(uint8_t)(0x98|states[j]);
            dungeon.raw_data[flag]=original;
            if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                            &quads,&frame_primitives)) FAIL();
            dungeon.raw_data[flag]&=(uint8_t)~0x1e;
            if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                            &quads,&flat_primitives) || memcmp(decorated,plain,sizeof(plain)))
                FAIL();
        }
        dungeon.raw_data[panel]=0x9c;
        /* Remaining tests isolate the panel's wood relief and animation. */
    }
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* All five original dark joints must remain between the jambs.
     * Compare each joint against its two neighboring board faces. */
    static const int seams[] = {10,26,48,67,79};
    for (int j=0;j<5;++j) {
        int x=W/2+(int)((seams[j]/95.0-0.5)*86.0*H/136.0);
        int darkest=25500, flank=0;
        for (int dx=-4;dx<=4;++dx) {
            int sum=0;
            for (int y=40;y<140;++y) sum+=decorated[(y*W+x+dx)*4];
            if (abs(dx)<=1 && sum<darkest) darkest=sum;
            if (abs(dx)==4) flank+=sum;
        }
        if (flank-2*darkest<2000) FAIL();
    }
    /* The native zigzags create large vertical second differences on the
     * board faces. Keep the low-frequency tint without those hard steps. */
    unsigned curvature=0, samples=0;
    for (int x=289;x<415;++x) {
        int near_joint=0;
        for (int j=0;j<5;++j) {
            double joint=W*0.5+(seams[j]/95.0-0.5)*86.0*H/136.0;
            if (fabs(x-joint)<4.0) near_joint=1;
        }
        if (near_joint) continue;
        for (int y=40;y<140;++y) {
            int k=(y*W+x)*4;
            curvature+=abs(decorated[k-4*W]-2*decorated[k]+decorated[k+4*W]);
            ++samples;
        }
    }
    printf("F31%s G251 mean vertical second difference: %.2f\n",
           argv[4],(double)curvature/samples);
    if (curvature>5*samples) FAIL();
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,257,
            decoded,sizeof(decoded),&part) || part.width!=96 || part.height!=88 ||
        part.pixel_fnv1a!=0x50e161fcu) FAIL();
    dungeon.map_door_set1[0]=3;
    if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                    &quads,&flat_primitives)) FAIL();
    printf("F31%s D1C G251 vs set three primitives: %u/%u\n",
           argv[4],frame_primitives,flat_primitives);
    if (frame_primitives+ra_triangles!=flat_primitives+6u*9u*2u) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(plain,shared,sizeof(shared))) FAIL();
    /* Invert the D1C panel projection at pixel centers. G257 contains
     * only yellow (11) and holes (10). The top track and edge shadows
     * can obscure a few bright pixels, but holes must stay clear. */
    int rays=0,lit=0,spill=0;
    double ra_w=projection[15]-0.98*projection[11];
    for (int y=0;y<H;++y) {
        double height=((1.0-(2*y+1.0)/H)*ra_w+
                       0.98*projection[9]-projection[13])/projection[5];
        double row=(1.0-height)*87.0+0.5;
        /* Exact texel boundaries may round either way on the GPU. */
        if (fabs(row-round(row))<0.001) continue;
        int v=(int)floor(row);
        if (v<0 || v>=88) continue;
        for (int x=285;x<419;++x) {
            int u=(int)floor(((x+0.5-W*0.5)*136.0/H/86.0+0.5)*95.0+0.5);
            int k=4*(y*W+x);
            int yellow=plain[k]>plain[k+2]+55 && plain[k+1]>plain[k+2]+55;
            if (decoded[v*96+u]==11) { ++rays; lit+=yellow; }
            else spill+=yellow;
        }
    }
    printf("F31%s G257 visible rays: %d/%d, spill: %d\n",argv[4],lit,rays,spill);
    if (rays<1900 || lit*100<rays*95 || spill>0) FAIL();
    /* C3791..3 keep the lower 23, 45 and 67 rows of G257.
     * The final case applies the fixed C15 destruction mask. F0111
     * keeps panel pixels under index 9 and cuts holes under index 10. */
    uint8_t damage[96*88];
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,439,
            damage,sizeof(damage),&part) || part.width!=96 || part.height!=88) FAIL();
    int intact=0;
    for (size_t i=0;i<sizeof(damage);++i) {
        if (damage[i]!=9 && damage[i]!=10) FAIL();
        intact+=damage[i]==9;
    }
    if (intact!=3270) FAIL();
    for (int choice=0;choice<17;++choice) {
        const int state=1+choice/4, flip=choice%4;
        const int rows=state>=4 ? 88 : 22*state+1;
        profile.f31_doors=(CSB_V1_F31DoorFrame){
            0,19,1,2,{(uint8_t)flip},{(uint8_t)(state==5 ? 0 : state)}};
        uint32_t seed=runtime->csbwin_random_seed;
        const double bottom=1.0-rows/88.0;
        dungeon.raw_data[panel]=(uint8_t)(0x98|state);
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                        &quads,&frame_primitives)) FAIL();
        texture=csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,runtime,palette,projection,&shared_quads);
        if (!texture || shared_quads!=quads) FAIL();
        glBindTexture(GL_TEXTURE_2D,texture);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
        if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
        if (runtime->csbwin_random_seed!=seed ||
            (state==4 && frame_primitives!=flat_primitives)) FAIL();
        rays=lit=spill=0;
        for (int y=0;y<H;++y) {
            double height=((1.0-(2*y+1.0)/H)*ra_w+
                           0.98*projection[9]-projection[13])/projection[5];
            double row=88-rows+(1-height)/(1-bottom)*(rows-1)+0.5;
            if (height<bottom || height>1 || fabs(row-round(row))<0.001) continue;
            int v=(int)floor(row);
            if (flip&2) v=87-v;
            for (int x=285;x<419;++x) {
                int u=(int)floor(((x+0.5-W*0.5)*136.0/H/86.0+0.5)*95.0+0.5);
                if (flip&1) u=95-u;
                const uint8_t *p=decorated+4*(y*W+x);
                int yellow=p[0]>p[2]+55 && p[1]>p[2]+55;
                if (decoded[v*96+u]==11 && (state!=5 || damage[v*96+u]==9)) {
                    ++rays;
                    lit+=yellow;
                } else spill+=yellow;
            }
        }
        printf("F31%s G257 state %d flip %d visible rays: %d/%d, spill: %d\n",
               argv[4],state,flip,lit,rays,spill);
        if (state==5) {
            if (rays<750 || lit*100<rays*97 || spill ||
                frame_primitives+ra_triangles!=flat_primitives) FAIL();
        } else if (rays<400*state || lit*100<rays*85 || spill) FAIL();
    }
    memset(&profile.f31_doors,0,sizeof(profile.f31_doors));
    dungeon.raw_data[panel]=0x9c;
    /* Controlled map set substitution. F31E/J start with sets 0 and 1. */
    dungeon.map_door_set1[0]=2;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,254,
            decoded,sizeof(decoded),&part) || part.width!=96 || part.height!=88 ||
        part.pixel_fnv1a!=0x5f1feedbu ||
        !draw_frame(&viewport,&profile,runtime,palette,projection,decorated,
                    &quads,&frame_primitives)) FAIL();
    printf("F31%s D1C G254 vs set three primitives: %u/%u\n",
           argv[4],frame_primitives,flat_primitives);
    if (frame_primitives+ra_triangles!=flat_primitives+(20u+44u)*9u*2u) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* Palette 15 marks the upper left texel of each 2x2 fastener.
     * Check both outer stiles where the jambs would obscure an unfitted panel. */
    int rivets=0, visible_rivets=0;
    double clip_w=projection[15]-0.98*projection[11];
    for (int v=0;v<88;++v) for (int u=0;u<96;++u) {
        if (decoded[v*96+u]!=15) continue;
        ++rivets;
        int x=(int)(W*0.5+((u+0.5)/95.0-0.5)*86.0*H/136.0);
        double clip_y=projection[5]*(1.0-(v+0.5)/87.0)
                      -0.98*projection[9]+projection[13];
        int y=(int)(H*0.5*(1.0-clip_y/clip_w));
        if (x<2 || x>=W-2 || y<2 || y>=H-2) FAIL();
        int low=255,high=0;
        for (int j=y-2;j<=y+2;++j) for (int i=x-2;i<=x+2;++i) {
            int value=decorated[(j*W+i)*4];
            if (value<low) low=value;
            if (value>high) high=value;
        }
        visible_rivets+=high-low>=20;
    }
    printf("F31%s G254 rivet contrast: %d/%d\n",argv[4],visible_rivets,rivets);
    if (rivets!=44 || visible_rivets!=rivets) FAIL();
    /* The surviving left stile retains G251's smooth board face or
     * G254's dark inset edge. Neither can carry the full relief mesh. */
    dungeon.raw_data[panel]=0x9d;
    for (int set=1;set<=2;++set) {
        dungeon.map_door_set1[0]=set;
        if (!draw_frame(&viewport,&profile,runtime,palette,projection,plain,
                &quads,&frame_primitives) ||
            frame_primitives+ra_triangles!=flat_primitives) FAIL();
        int grain=0, edge=0;
        for (int y=44;y<136;++y) {
            for (int x=286;x<294;++x) {
                int k=(y*W+x)*4;
                grain+=abs(plain[k-4*W]+plain[k+4*W]-2*plain[k]);
            }
            edge+=plain[(y*W+290)*4]-plain[(y*W+294)*4];
        }
        printf("F31%s damaged set %d grain %.2f, edge %.2f\n",
               argv[4],set,grain/(92.0*8),edge/92.0);
        if ((set==1 && grain>5*92*8) || (set==2 && edge<15*92)) FAIL();
    }
    result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    csb_v1_dungeon_free(&dungeon);
    free(graphics); free(exe);
    return result;
}
