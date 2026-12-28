/* Isolate highlight extraction from geometry, temporal jitter and the
 * downstream blur. F31 G630 supplies a moving group of narrow sparks. */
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
static int check_scale(GLuint source, GLuint target, float scale,
                       const uint8_t *indices, const float spark[3])
{
    static float input[W*H*4], output[(W/4)*(H/4)*4];
    static double ref[(W/4)*(H/4)];
    int w = csb_v22_scaled_dimension(W, scale);
    int h = csb_v22_scaled_dimension(H, scale);
    int bw = (w+3)/4, bh = (h+3)/4;
    float luma = spark[0]*0.2126f + spark[1]*0.7152f + spark[2]*0.0722f;
    if (luma <= 1.0f) return 0;
    glBindTexture(GL_TEXTURE_2D, target);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bw, bh, 0, GL_RGBA, GL_FLOAT, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    glViewport(0, 0, bw, bh);
    glBindTexture(GL_TEXTURE_2D, source);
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
            add_spark(ref, left+x, bottom+SH-1-y, w, h, bw, bh, luma-1.0);
            ++count;
        }
        if (count != 401) return 0;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, input);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glReadPixels(0, 0, bw, bh, GL_RGBA, GL_FLOAT, output);
        if (glGetError() != GL_NO_ERROR) return 0;
        double total = 0, max_error = 0;
        for (int i = 0; i < bw*bh; ++i) {
            double actual = output[4*i]*0.2126 + output[4*i+1]*0.7152 + output[4*i+2]*0.0722;
            max_error = fmax(max_error, fabs(actual-ref[i]));
            total += actual;
        }
        double ratio = total * w*h / (bw*bh) / (count*(luma-1.0));
        printf("G630 bloom %dx%d offset %d sparks %d retained %.5f max error %.5f\n",
               w, h, move, count, ratio, max_error);
        /* Input and output are both rounded to half precision. */
        if (!isfinite(ratio) || fabs(ratio-1.0) > 0.005 || max_error > 0.003) ok = 0;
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
    GLuint program = 0, vs = 0, fs = 0, vao = 0, fbo = 0, tex[2] = {0};
    const char *v = vertex, *f = fragment;
    GLint linked = 0;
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
    fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs, 1, &v, NULL); glCompileShader(vs);
    glShaderSource(fs, 1, &f, NULL); glCompileShader(fs);
    program = glCreateProgram();
    glAttachShader(program, vs); glAttachShader(program, fs);
    glLinkProgram(program); glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024] = {0};
        glGetShaderInfoLog(fs, sizeof(log), NULL, log);
        fprintf(stderr, "Bloom extraction shader failed to link. %s\n", log);
        goto done;
    }
    glUseProgram(program);
    glGenTextures(2, tex);
    glBindTexture(GL_TEXTURE_2D, tex[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    result = 0;
    for (size_t i = 0; i < sizeof(scales)/sizeof(scales[0]); ++i)
        if (!check_scale(tex[0], tex[1], scales[i], indices, spark)) result = 1;
done:
    if (vao) glDeleteVertexArrays(1, &vao);
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (tex[0]) glDeleteTextures(2, tex);
    if (program) glDeleteProgram(program);
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(graphics); free(exe);
    return result;
}
