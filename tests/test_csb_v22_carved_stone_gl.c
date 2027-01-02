/* The carved stone of DM1 Modern on synthetic CSB geometry, with smooth
 * ornaments. Uses no original media. */
#include "csb_v22_gl_renderer.h"
#include "csb_v22_source_projection.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 672, H = 408 };
static uint8_t albedo[CSB_V22_F31_ATLAS_RGBA_BYTES], detail[CSB_V22_F31_ATLAS_RGBA_BYTES];
static float environment[CSB_V22_ENV_FLOATS], projection[16];
static uint8_t plain[W * H * 4], stone[W * H * 4], other[W * H * 4];
static CSB_V22_WideDrawPacket packet;

/* One quad at one place of the atlas, which selects its material. */
static void quad(const float p[4][3], int u, int v, float ny, float nz)
{
    static const int order[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; ++i) {
        float *out = packet.vertices + packet.vertex_count++ * CSB_V22_DRAW_VERTEX_FLOATS;
        memcpy(out, p[order[i]], 3 * sizeof(float));
        out[3] = (u + 0.5f) / CSB_V22_F31_ATLAS_WIDTH;
        out[4] = (v + 0.5f) / CSB_V22_F31_ATLAS_HEIGHT;
        out[5] = 0; out[6] = ny; out[7] = nz;
    }
}

static void room(int hidden_pit, int steps)
{
    const float wall[4][3] = {{-3, 0, -2.5f}, {3, 0, -2.5f}, {3, 1, -2.5f}, {-3, 1, -2.5f}};
    memset(&packet, 0, sizeof(packet));
    if (!steps) quad(wall, 80, 150, 0, 1);
    for (int i = 0; steps && i < 5; ++i) {
        const float z = -2.5f - 0.1f * i, y = 0.2f * i;
        const float riser[4][3] = {{-3, y, z}, {3, y, z}, {3, y + 0.2f, z}, {-3, y + 0.2f, z}};
        quad(riser, 80, 150, 0, 1);
    }
    for (int row = 0; row < 3; ++row) {
        const float z = 0.5f - row, far = z - 1;
        const float floor[4][3] = {{-3, 0, z}, {3, 0, z}, {3, 0, far}, {-3, 0, far}};
        const int pit = hidden_pit && row == 1;
        quad(floor, pit ? 300 : CSB_V22_F31_FLOOR_X + 100, pit ? 150 : 40, 1, 0);
    }
}

static int draw(CSB_V22_GLRenderer *r, const CSB_V22_GLWallDecal *d, uint8_t *out)
{
    return csb_v22_gl_renderer_draw_wide_with_decals(r, &packet, NULL, 0, NULL, 0,
        d, d != NULL, projection, out, sizeof(plain), W * 4);
}

static double level(const uint8_t *image, int y0, int y1, int c)
{
    double sum = 0;
    for (int y = y0; y < y1; ++y) for (int x = 0; x < W; ++x) sum += image[(y * W + x) * 4 + c];
    return sum / ((double)W * (y1 - y0));
}

/* The screen row of a point straight ahead. */
static int row_of(float y, float z)
{
    const float w = projection[11] * z + projection[15];
    return (int)((1 - (projection[5] * y + projection[9] * z + projection[13]) / w) * H / 2);
}

int main(void)
{
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    CSB_V22_GLRenderer renderer = {0};
    int result = 1;
    /* Gray everywhere, but the bitmap of the hidden pit is bright red. */
    for (int i = 0; i < CSB_V22_F31_ATLAS_WIDTH * CSB_V22_F31_ATLAS_HEIGHT; ++i) {
        const int pit = i % CSB_V22_F31_ATLAS_WIDTH > 200 && i / CSB_V22_F31_ATLAS_WIDTH > 140;
        albedo[i * 4] = pit ? 255 : 110;
        albedo[i * 4 + 1] = albedo[i * 4 + 2] = pit ? 0 : 110;
        albedo[i * 4 + 3] = 255;
        detail[i * 4] = detail[i * 4 + 1] = 128;
        detail[i * 4 + 2] = 255;
        detail[i * 4 + 3] = 210;
    }
    for (size_t i = 0; i < CSB_V22_ENV_FLOATS; ++i) environment[i] = 0.3f;
#define NEED(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); goto done; } } while (0)
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Quit();
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("Carved stone", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) { result = 77; goto done; }
    NEED(csb_v22_source_projection(W, H, projection));
    NEED(csb_v22_gl_renderer_create(&renderer, W, H, albedo, sizeof(albedo),
        detail, sizeof(detail), environment, CSB_V22_ENV_FLOATS));
    NEED(csb_v22_gl_renderer_set_bloom(&renderer, 0));
    room(0, 0);
    NEED(draw(&renderer, NULL, plain));
    NEED(!csb_v22_gl_renderer_set_carved_stone(&renderer, 300));
    NEED(csb_v22_gl_renderer_set_carved_stone(&renderer, 256));
    NEED(draw(&renderer, NULL, stone));

    /* The torch is warm, and the four courses of a wall have dark joints. */
    const int top = row_of(1, -2.5f), bottom = row_of(0, -2.5f);
    NEED(top > 0 && bottom < H && bottom - top > 80);
    const double red = level(stone, top, bottom, 0), blue = level(stone, top, bottom, 2);
    printf("wall rows %d to %d, red %.1f, blue %.1f, plain red %.1f\n", top, bottom,
           red, blue, level(plain, top, bottom, 0));
    NEED(red > 20 && red > 1.3 * blue);
    for (int k = 1; k < 4; ++k) {
        const int at = top + (bottom - top) * k / 4;
        double joint = 1e9;
        for (int d = -5; d <= 5; ++d) joint = fmin(joint, level(stone, at + d, at + d + 1, 0));
        NEED(joint < 0.8 * red);
    }

    /* Alcoves and stairs lie behind the face of one square of the wall. */
    for (int kind = 1; kind <= 5; ++kind) {
        const float place[1][4] = {{0, -3, 2, (float)kind}}, wrong[1][4] = {{0, -3, 0, (float)kind}};
        const float w = projection[11] * -2.5f + projection[15];
        const int half = (int)(projection[0] * 0.5f / w * W / 2);
        double open = 0, before = 0, moved = 0;
        int stray = 0, same = 0;
        NEED(csb_v22_gl_renderer_set_stone_rooms(&renderer, place, 1));
        NEED(draw(&renderer, NULL, other));
        for (int y = top + 2; y < bottom - 2; ++y) for (int x = 0; x < W; ++x) {
            const int at = (y * W + x) * 4, off = abs(x - W / 2);
            if (off > half + 2) stray += abs(other[at] - stone[at]) > 2;
            if (off < half / 3 && y > top + (bottom - top) * 45 / 100 &&
                y < top + (bottom - top) * 65 / 100) {
                open += other[at]; before += stone[at];
                moved += abs(other[at] - stone[at]);
            }
        }
        NEED(csb_v22_gl_renderer_set_stone_rooms(&renderer, wrong, 1));
        NEED(draw(&renderer, NULL, other));
        for (int i = 0; i < W * H * 4; ++i) same += abs(other[i] - stone[i]) > 2;
        printf("room %d: %.2f of the light of the wall, %.2f changed, %d stray, %d on the wrong side\n",
               kind, open / before, moved / before, stray, same);
        /* The wall at the back of an altar has firelight of its own. */
        NEED(open < 1.05 * before && moved > 0.15 * before && !stray && !same);
    }
    NEED(!csb_v22_gl_renderer_set_stone_rooms(&renderer, NULL, 1));
    NEED(csb_v22_gl_renderer_set_stone_rooms(&renderer, NULL, 0));

    /* A door panel is open between the bars of its window, and an arched
     * window has round corners. */
    {
        const float panel[4][3] = {{-0.5f, 0, -1}, {0.5f, 0, -1}, {0.5f, 1, -1}, {-0.5f, 1, -1}};
        float box[1][8] = {{-0.3f, 0.3f, -1.1f, 0, 0.3f, 0.7f, -0.9f, 0}};
        const float w = projection[11] * -1.0f + projection[15];
        const int middle = row_of(0.5f, -1), high = row_of(0.68f, -1);
        const int corner = W / 2 + (int)(projection[0] * 0.27f / w * W / 2);
        const int beside = W / 2 + (int)(projection[0] * 0.4f / w * W / 2);
#define RED(y, x) (other[((y) * W + (x)) * 4] > 30 && other[((y) * W + (x)) * 4 + 1] * 2 < other[((y) * W + (x)) * 4])
        quad(panel, 300, 150, 0, 1);
        NEED(draw(&renderer, NULL, other));
        NEED(RED(middle, W / 2) && RED(high, corner) && RED(middle, beside));
        for (int arched = 0; arched < 2; ++arched) {
            box[0][3] = (float)arched;
            NEED(csb_v22_gl_renderer_set_door_windows(&renderer, (const float (*)[8])box, 1));
            NEED(draw(&renderer, NULL, other));
            NEED(!RED(middle, W / 2) && RED(middle, beside) && RED(high, corner) == arched);
        }
        box[0][5] = NAN;
        NEED(!csb_v22_gl_renderer_set_door_windows(&renderer, (const float (*)[8])box, 1));
        NEED(!csb_v22_gl_renderer_set_door_windows(&renderer, NULL, 1));
        NEED(!csb_v22_gl_renderer_set_door_windows(&renderer, (const float (*)[8])box,
                                                   CSB_V22_GL_MAX_DOOR_WINDOWS + 1));
        NEED(csb_v22_gl_renderer_set_door_windows(&renderer, NULL, 0));
    }

    /* A hidden pit is stone with a broken line, and not its own bitmap. */
    room(1, 0);
    NEED(draw(&renderer, NULL, other));
    const int near = row_of(0, -0.55f), far = row_of(0, -1.45f);
    int changed = 0, painted = 0;
    for (int y = far; y < near && y < H; ++y) for (int x = 0; x < W; ++x) {
        const uint8_t *a = stone + (y * W + x) * 4, *b = other + (y * W + x) * 4;
        changed += abs(a[0] - b[0]) > 12;
        painted += b[0] > 60 && b[1] * 4 < b[0];
    }
    printf("hidden pit: %d changed, %d red pixels\n", changed, painted);
    NEED(changed > 50 && changed < W * (near - far) / 8 && !painted);

    /* Every step has a dark foot. */
    room(0, 1);
    NEED(draw(&renderer, NULL, other));
    for (int i = 1; i < 4; ++i) {
        const float z = -2.5f - 0.1f * i, y = 0.2f * i;
        const int foot = row_of(y, z), nose = row_of(y + 0.2f, z), size = (foot - nose) / 4;
        printf("step %d: foot %.1f, nose %.1f\n", i, level(other, foot - size, foot, 0),
               level(other, nose + 1, nose + 1 + size, 0));
        NEED(level(other, foot - size, foot, 0) < 0.75 * level(other, nose + 1, nose + 1 + size, 0));
    }

    /* A diagonal ornament of 16 x 16 pixels must not show square steps. */
    {
        static uint8_t image[16 * 16 * 4];
        CSB_V22_WallOrnamentWorld world = {0};
        const float xy[4][2] = {{-0.4f, 0.9f}, {0.4f, 0.9f}, {0.4f, 0.1f}, {-0.4f, 0.1f}};
        int least = W, most = -W;
        world.normal[2] = 1;
        for (int i = 0; i < 4; ++i) {
            world.position[i][0] = xy[i][0];
            world.position[i][1] = xy[i][1];
            world.position[i][2] = -2.49f;
            world.uv[i][0] = i == 1 || i == 2;
            world.uv[i][1] = i >= 2;
            world.q[i] = 1;
        }
        for (int i = 0; i < 256; ++i) {
            image[i * 4 + 2] = 255;
            image[i * 4 + 3] = i % 16 <= i / 16 ? 255 : 0;
        }
        CSB_V22_GLWallDecal decal = {&world, image, sizeof(image), 16, 16};
        room(0, 0);
        NEED(draw(&renderer, &decal, other));
        const int y0 = row_of(0.9f, -2.49f), y1 = row_of(0.1f, -2.49f), size = y1 - y0;
        /* The view is not equally scaled in both directions. */
        const float slope = projection[0] * W / (projection[5] * H);
        for (int y = y0 + size / 4; y < y1 - size / 4; ++y) {
            int x = W / 2 + size;
            while (x > 0 && other[(y * W + x) * 4 + 2] <= other[(y * W + x) * 4]) --x;
            const int stray = x - (int)(y * slope);
            if (stray < least) least = stray;
            if (stray > most) most = stray;
        }
        printf("ornament edge strays %d pixels, one source pixel is %d\n", most - least, size / 16);
        NEED(size / 16 >= 4 && most - least < size / 16);
    }
    puts("CSB carved stone: ok");
    result = 0;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
