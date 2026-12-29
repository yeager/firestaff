/* Isolate highlight extraction and glow from geometry and temporal
 * jitter. F31 G630 supplies a moving group of narrow sparks. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL3/SDL.h>
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_render_extent.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char vertex[] =
    "#version 330 core\n"
    "out vec2 uv;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "uv=p;gl_Position=vec4(p*2.0-1.0,0,1);}";
static const char fragment[] =
#include "../src/csb_gpu/csb_v22_bloom_glsl.inc"
    ;

static const char resolve_fragment[] =
#include "../src/csb_gpu/csb_v22_bloom_resolve_glsl.inc"
    ;

static GLuint link_program(GLuint vs, const char *shader)
{
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER), program = glCreateProgram();
    GLint linked = 0;
    glShaderSource(fs, 1, &shader, NULL);
    glCompileShader(fs);
    glAttachShader(program, vs); glAttachShader(program, fs);
    glLinkProgram(program); glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024] = {0};
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        fprintf(stderr, "Bloom shader failed to link. %s\n", log);
        glGetShaderInfoLog(fs, sizeof(log), NULL, log);
        fprintf(stderr, "%s\n", log);
        glDeleteProgram(program);
    }
    glDeleteShader(fs);
    return linked ? program : 0;
}

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *p;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 ||
        n > 16 * 1024 * 1024 || fseek(f, 0, SEEK_SET) ||
        !(p = malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p, 1, (size_t)n, f) != (size_t)n) {
        free(p); fclose(f); return NULL;
    }
    fclose(f); *size = (size_t)n; return p;
}

/* Scatter each bright source pixel into its overlapping bloom cells.
 * This independent reference uses normalized area in the output grid. */
static void add_spark(double *ref, int x, int y, int w, int h, int bw, int bh,
                      double radiance)
{
    double x0 = (double)x*bw/w, x1 = (double)(x+1)*bw/w;
    double y0 = (double)y*bh/h, y1 = (double)(y+1)*bh/h;
    for (int j = (int)y0; j < y1; ++j)
        for (int i = (int)x0; i < x1; ++i)
            ref[j*bw+i] += radiance * (fmin(i+1, x1) - fmax(i, x0))
                                   * (fmin(j+1, y1) - fmax(j, y0));
}

enum { W = 448, H = 272, SW = 64, SH = 56 };
/* A centered, normalized blur preserves the energy and centroid of an
 * interior source. Its variance adds to the input's on each axis. */
static int check_glow(GLuint program, GLuint input, GLuint output,
                      int w, int h, const float *before)
{
    static float after[(W/4)*(H/4)*4];
    double energy[2] = {0}, x[2] = {0}, y[2] = {0}, xx[2] = {0}, yy[2] = {0};
    glBindTexture(GL_TEXTURE_2D, output);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, w, h, 0, GL_RGBA, GL_FLOAT, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, output, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    glBindTexture(GL_TEXTURE_2D, input);
    glUseProgram(program);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_FLOAT, after);
    if (glGetError() != GL_NO_ERROR) return 0;
    for (int j = 0; j < 2; ++j) {
        const float *map = j ? after : before;
        for (int i = 0; i < w*h; ++i) {
            double l = map[i*4]*0.2126 + map[i*4+1]*0.7152 + map[i*4+2]*0.0722;
            int u = i%w, v = i/w;
            energy[j] += l;
            x[j] += l*u; y[j] += l*v;
            xx[j] += l*u*u; yy[j] += l*v*v;
        }
        if (!(energy[j] > 0)) return 0;
        x[j] /= energy[j]; y[j] /= energy[j];
        xx[j] = xx[j]/energy[j] - x[j]*x[j];
        yy[j] = yy[j]/energy[j] - y[j]*y[j];
    }
    double ratio = energy[1]/energy[0], drift = hypot(x[1]-x[0], y[1]-y[0]);
    double vx = xx[1]-xx[0], vy = yy[1]-yy[0];
    printf("G630 glow %dx%d energy %.5f drift %.5f variance %.5f/%.5f\n",
           w, h, ratio, drift, vx, vy);
    return fabs(ratio-1) < 0.003 && drift < 0.01 &&
           fabs(vx-2) < 0.03 && fabs(vy-2) < 0.03;
}

/* Independent quadratic transition from zero at 0.8 to luma-1 at 1.2. */
static double bloom_excess(double luma)
{
    if (luma <= 0.8) return 0.0;
    if (luma >= 1.2) return luma-1.0;
    return (luma-0.8)*(luma-0.8)/0.8;
}

static int check_scale(GLuint extract, GLuint resolve, const GLuint tex[3], float scale,
                       const uint8_t *indices, const float spark[3])
{
    static float input[W*H*4], output[(W/4)*(H/4)*4];
    static double ref[(W/4)*(H/4)];
    int w = csb_v22_scaled_dimension(W, scale);
    int h = csb_v22_scaled_dimension(H, scale);
    int bw = (w+3)/4, bh = (h+3)/4;
    float luma = spark[0]*0.2126f + spark[1]*0.7152f + spark[2]*0.0722f;
    if (luma <= 0.8f) return 0;
    GLuint source = tex[0], target = tex[1];
    glBindTexture(GL_TEXTURE_2D, target);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bw, bh, 0, GL_RGBA, GL_FLOAT, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    glViewport(0, 0, bw, bh);
    int ok = 1;
    for (int move = 0; move < 3; ++move) {
        int left = move == 2 ? w-SW : (w-SW)/2 + move;
        int bottom = move == 2 ? h-SH : (h-SH)/2 + move;
        int count = 0;
        memset(input, 0, sizeof(input));
        memset(ref, 0, sizeof(ref));
        for (int y = 0; y < SH/2; ++y) for (int x = 0; x < SW; ++x) {
            if (indices[y*SW+x] != 11) continue;
            int k = ((bottom+SH-1-y)*w+left+x)*4;
            memcpy(input+k, spark, 3*sizeof(float));
            add_spark(ref, left+x, bottom+SH-1-y, w, h, bw, bh, bloom_excess(luma));
            ++count;
        }
        if (count != 401) return 0;
        glUseProgram(extract);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target, 0);
        glBindTexture(GL_TEXTURE_2D, source);
        /* Preserve the half-float scene test for bright sparks. Near the
         * threshold, use full precision to isolate the knee from input
         * quantization. The renderer still stores its scene in half float. */
        glTexImage2D(GL_TEXTURE_2D, 0, luma < 1.2f ? GL_RGBA32F : GL_RGBA16F,
                     w, h, 0, GL_RGBA, GL_FLOAT, input);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glReadPixels(0, 0, bw, bh, GL_RGBA, GL_FLOAT, output);
        if (glGetError() != GL_NO_ERROR) return 0;
        double total = 0, max_error = 0;
        for (int i = 0; i < bw*bh; ++i) {
            double actual = output[4*i]*0.2126 + output[4*i+1]*0.7152 + output[4*i+2]*0.0722;
            max_error = fmax(max_error, fabs(actual-ref[i]));
            total += actual;
        }
        double ratio = total * w*h / (bw*bh) / (count*bloom_excess(luma));
        printf("G630 bloom %dx%d offset %d sparks %d retained %.5f max error %.5f\n",
               w, h, move, count, ratio, max_error);
        /* Output and bright scene samples use half precision. */
        if (!isfinite(ratio) || fabs(ratio-1.0) > 0.005 || max_error > 0.003) ok = 0;
        /* The last placement touches the edge, so its halo clips. */
        if (move != 2 && !check_glow(resolve, target, tex[2], bw, bh, output)) ok = 0;
    }
    return ok;
}

/* Compare the resolved halo with a bilinear, zero-extended kernel.
 * The impulse uses the original G630 highlight color. */
static int check_resolve_border(GLuint program, const GLuint tex[3], float value)
{
    enum { N=16 };
    static const int positions[][2]={{0,0},{1,8},{8,8},{15,15}};
    static const double offset[]={-17.0/7,-28.0/47,28.0/47,17.0/7};
    static const double weight[]={14,23.5,23.5,14};
    float input[N*N*4], output[N*N*4];
    int ok=1;
    glBindTexture(GL_TEXTURE_2D,tex[1]);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,tex[2]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,N,N,0,GL_RGBA,GL_FLOAT,NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[2],0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) return 0;
    glViewport(0,0,N,N);
    glUseProgram(program);
    for (unsigned n=0;n<sizeof(positions)/sizeof(positions[0]);++n) {
        int sx=positions[n][0],sy=positions[n][1];
        memset(input,0,sizeof(input));
        input[(sy*N+sx)*4]=value;
        glBindTexture(GL_TEXTURE_2D,tex[1]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,N,N,0,GL_RGBA,GL_FLOAT,input);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,N,N,GL_RGBA,GL_FLOAT,output);
        if (glGetError()!=GL_NO_ERROR) return 0;
        double max_error=0,energy=0;
        for (int y=0;y<N;++y) for (int x=0;x<N;++x) {
            double kx=0,ky=0;
            for (int k=0;k<4;++k) {
                kx+=weight[k]*fmax(0,1-fabs(x+offset[k]-sx));
                ky+=weight[k]*fmax(0,1-fabs(y+offset[k]-sy));
            }
            double expected=value*(0.75*kx*ky/(75*75)+0.25*(x==sx&&y==sy));
            double actual=output[(y*N+x)*4];
            max_error=fmax(max_error,fabs(actual-expected));
            energy+=actual/value;
        }
        printf("G630 border impulse %d,%d energy %.6f error %.7f\n",
               sx,sy,energy,max_error);
        /* Hardware linear interpolation may use limited fractional precision. */
        if (max_error>value*0.0007) ok=0;
    }
    return ok;
}

int main(int argc, char **argv)
{
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t indices[SW*SH], palette[256][3];
    size_t graphics_size = 0, exe_size = 0;
    uint8_t *graphics, *exe;
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    GLuint program = 0, resolve = 0, vs = 0, vao = 0, fbo = 0, tex[3] = {0};
    const char *v = vertex;
    float spark[3];
    /* Adaptive presets plus 65 percent for the height-only remainder. */
    static const float scales[] = {1.0f, 0.85f, 0.70f, 0.55f, 0.65f};
    int result = 1;
    if (argc != 3) return 1;
    graphics = read_file(argv[1], &graphics_size);
    exe = read_file(argv[2], &exe_size);
    if (!graphics || !exe) { result = 77; goto done; }
    /* ReDMCSB DUNVIEW.C G0219:1641 and F0115:5330-5345 select the
     * Vexirk attack. Use the same linear LIGHT0 yellow and Modern
     * emission gain as the cast, with the bright core disabled. */
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size, 630,
            indices, sizeof(indices), &receipt) || receipt.width != SW ||
        receipt.height != SH || receipt.pixel_fnv1a != 0x198c503du ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, exe_size, 0, palette)) goto done;
    for (int c = 0; c < 3; ++c) {
        float s = palette[11][c] / 63.0f;
        spark[c] = 2.4f * (s <= 0.04045f ? s/12.92f : powf((s+0.055f)/1.055f, 2.4f));
    }
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window = SDL_CreateWindow("CSB G630 bloom", W, H, SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context = SDL_GL_CreateContext(window))) { result = 77; goto done; }
    vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &v, NULL); glCompileShader(vs);
    program = link_program(vs, fragment);
    resolve = link_program(vs, resolve_fragment);
    if (!program || !resolve) goto done;
    glGenTextures(3, tex);
    glBindTexture(GL_TEXTURE_2D, tex[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    result = 0;
    for (size_t i = 0; i < sizeof(scales)/sizeof(scales[0]); ++i)
        if (!check_scale(program, resolve, tex, scales[i], indices, spark)) result = 1;
    if (!check_resolve_border(resolve,tex,spark[0])) result=1;
    /* Use the original G630 mask and palette at controlled near-threshold
     * gains. The soft knee should retain a continuous halo. */
    float luma=spark[0]*0.2126f+spark[1]*0.7152f+spark[2]*0.0722f;
    const float levels[3]={0.9f,1.0f,1.1f};
    for (int i=0;i<3;++i) {
        float near[3];
        for (int c=0;c<3;++c) near[c]=spark[c]*levels[i]/luma;
        if (!check_scale(program,resolve,tex,1.0f,indices,near)) result=1;
    }
done:
    if (vao) glDeleteVertexArrays(1, &vao);
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (tex[0]) glDeleteTextures(3, tex);
    if (program) glDeleteProgram(program);
    if (vs) glDeleteShader(vs);
    if (resolve) glDeleteProgram(resolve);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(graphics); free(exe);
    return result;
}
