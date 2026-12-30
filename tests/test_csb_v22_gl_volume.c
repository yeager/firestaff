/* Fire, dust and rifts of the FM Towns Modern scene, without original media. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_volume.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { SIZE = 160 };
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "line %d kind %d: %s\n", \
    __LINE__, kind, #c); return 1; } } while (0)

static float color[SIZE * SIZE * 4], other[SIZE * SIZE * 4], motion[SIZE * SIZE * 4];

static void draw(const unsigned int programs[3], const CSB_V22_GLVolume *volumes,
                 int count, float *out)
{
    /* Looks along -z from two squares away, x and y in [-0.6, 0.6] at z 0. */
    static const float projection[16] = {
        3.333f, 0, 0, 0,  0, 3.333f, 0, 0,  0, 0, -1.02f, -1,  0, -1.5f, 1.84f, 2};
    static const float still[2] = {0, 0}, back[4] = {0.4f, 0.4f, 0.4f, 1.0f},
        moved[4] = {0.25f, 0.5f, 0, 1.0f};
    glDepthMask(GL_TRUE);
    glClearBufferfv(GL_COLOR, 0, back);
    glClearBufferfv(GL_COLOR, 1, moved);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDepthMask(GL_FALSE);
    csb_v22_gl_volume_draw(programs, volumes, count, projection, still);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, 0, SIZE, SIZE, GL_RGBA, GL_FLOAT, out);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glReadPixels(0, 0, SIZE, SIZE, GL_RGBA, GL_FLOAT, motion);
}

int main(void)
{
    static const GLenum targets[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    unsigned int programs[3];
    GLuint fbo, vao, texture[2], depth;
    SDL_Window *window;
    SDL_GLContext context;
    int kind = -1;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("volume", 16, 16, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    context = window ? SDL_GL_CreateContext(window) : NULL;
    if (!context) return 77;
    CHECK(csb_v22_gl_volume_kind(8) == CSB_V22_VOLUME_RIFT);
    CHECK(csb_v22_gl_volume_kind(11) == CSB_V22_VOLUME_FLAME);
    CHECK(csb_v22_gl_volume_kind(19) == CSB_V22_VOLUME_SHROUD);
    CHECK(csb_v22_gl_volume_kind(10) == -1);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenTextures(2, texture);
    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, texture[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SIZE, SIZE, 0, GL_RGBA, GL_FLOAT, NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER, targets[i], GL_TEXTURE_2D, texture[i], 0);
    }
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, SIZE, SIZE);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    glDrawBuffers(2, targets);
    glViewport(0, 0, SIZE, SIZE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ZERO);
    CHECK(csb_v22_gl_volume_programs(programs));
    for (kind = 0; kind < 4; ++kind) {
        CSB_V22_GLVolume volume = {{0, 0, 0}, 0.9f, kind, 2.0f, 0.0f, 1.0f,
                                   0.55f, {0.02f, -0.40f}};
        int touched[2] = {0, 0}, dark = 0, bright = 0, differs = 0, moved = 0;
        for (int blow = 0; blow < 2; ++blow) {
            float *out = blow ? other : color;
            volume.attack = (float)blow;
            draw(programs, &volume, 1, out);
            for (int i = 0; i < SIZE * SIZE; ++i) {
                const float *p = out + 4 * i, *m = motion + 4 * i;
                int hit = p[3] == 0.0f;
                CHECK(isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]));
                /* A touched texel loses its history and keeps its motion. */
                CHECK((m[3] == 0.0f) == hit);
                CHECK(fabsf(m[0] - 0.25f) < 0.001f && fabsf(m[1] - 0.5f) < 0.001f);
                if (!hit) CHECK(fabsf(p[0] - 0.4f) < 0.001f);
                touched[blow] += hit;
                if (blow) { dark += p[2] < 0.15f; bright += p[0] > 0.8f; }
            }
        }
        printf("kind %d: %d and %d texels, %d dark, %d bright\n", kind,
               touched[0], touched[1], dark, bright);
        /* Without a blow there is no fire in the jaws. */
        if (kind == CSB_V22_VOLUME_BREATH) CHECK(touched[0] == 0);
        else CHECK(touched[0] > SIZE * SIZE / 60);
        CHECK( touched[1] > SIZE * SIZE / 12);
        CHECK(touched[1] < SIZE * SIZE * 3 / 4);
        CHECK((dark > SIZE * SIZE / 40 || kind == CSB_V22_VOLUME_BREATH) && bright > 30);
        for (int i = 0; i < SIZE * SIZE * 4; ++i) differs += color[i] != other[i];
        CHECK(differs > 1000);
        volume.seconds += 0.5f;
        draw(programs, &volume, 1, color);
        for (int i = 0; i < SIZE * SIZE * 4; ++i) moved += color[i] != other[i];
        CHECK(moved > 1000);
    }
    /* Spells in flight and explosions, in a pale blue of their own. */
    for (kind = CSB_V22_VOLUME_FIRE; kind <= CSB_V22_VOLUME_SMOKE; ++kind)
        for (int burst = 0; burst < 2; ++burst) {
            CSB_V22_GLVolume volume = {{0, 0, 0}, 1.0f, kind, 2.0f, (float)burst,
                1.0f, 0, {0, 0}, {0.2f, 0.4f, 1.0f}, 1.0f};
            int touched = 0, red = 0, blue = 0, corner = 0, differs = 0;
            draw(programs, &volume, 1, color);
            for (int i = 0; i < SIZE * SIZE; ++i) {
                const float *p = color + 4 * i;
                const float dx = (float)(i % SIZE) - 80.0f, dy = (float)(i / SIZE) - 80.0f;
                CHECK(isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]));
                touched += p[3] == 0.0f;
                red += p[0] > p[2] + 0.1f;
                blue += p[2] > p[0] + 0.1f;
                /* The square that carries it never shows. */
                corner += dx * dx + dy * dy > 78.0f * 78.0f &&
                          (fabsf(p[0] - 0.4f) > 0.002f || fabsf(p[2] - 0.4f) > 0.002f);
            }
            printf("kind %d burst %d: %d texels, %d red, %d blue\n",
                   kind, burst, touched, red, blue);
            CHECK(touched > SIZE * SIZE / 8 && corner == 0);
            if (kind == CSB_V22_VOLUME_FIRE) CHECK(red > 800 && blue == 0);
            else if (kind < CSB_V22_VOLUME_SLIME) CHECK(blue > 400 && red == 0);
            /* The lamp shines warm on its wet skin. */
            else if (kind == CSB_V22_VOLUME_SLIME) CHECK(blue > 400 && red < blue / 8);
            volume.seconds += 0.5f;
            draw(programs, &volume, 1, other);
            for (int i = 0; i < SIZE * SIZE * 4; ++i) differs += color[i] != other[i];
            CHECK(differs > 1000);
        }
    /* The nearer one covers the farther one in either order. */
    {
        CSB_V22_GLVolume pair[2] = {
            {{0, 0, 0}, 0.9f, CSB_V22_VOLUME_SHROUD, 2.0f, 1.0f, 1.0f, 0, {0, 0}},
            {{0.1f, 0, -0.5f}, 0.9f, CSB_V22_VOLUME_FLAME, 3.0f, 1.0f, 1.0f, 0, {0, 0}}}, swap;
        draw(programs, pair, 2, color);
        swap = pair[0]; pair[0] = pair[1]; pair[1] = swap;
        draw(programs, pair, 2, other);
        CHECK(!memcmp(color, other, sizeof(color)));
    }
    CHECK(glGetError() == GL_NO_ERROR);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    puts("PASS");
    return 0;
}
