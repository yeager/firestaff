#include "dm1_modern_gl.h"
#include "firestaff_zip_extract.h"
#include "asset_loader_m11.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { W = 448, H = 272, N = W * H };

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    M11_AssetLoader loader = {0};
    const M11_AssetSlot *button;
    uint8_t *graphics = NULL, *rgba = NULL;
    size_t graphicsSize = 0;
    Dm1ModernScene scene;
    Dm1ModernCamera camera = {0};
    Dm1ModernPrimitive primitive = {0};
    Dm1ModernGl gl = {0};
    Dm1ModernFrame frame = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    int result = 1, sourceOpaque = 0, visible = 0, fp = 0, fn = 0;
    float depth, factor, centerOffset;
    if (!archive || !archive[0]) { puts("SKIP: PC34 archive unset"); return 0; }
    if (firestaff_zip_extract_by_suffix(archive, "DATA/GRAPHICS.DAT",
            &graphics, &graphicsSize) != 0 || graphicsSize > 0x7fffffffu ||
        !M11_AssetLoader_InitFromBuffer(&loader, graphics,
            (long)graphicsSize)) goto done;
    free(graphics); graphics = NULL;
    /* ReDMCSB DUNVIEW.C F0110:4163,4204-4207 selects C315 and C10 alpha.
     * Public original PC34 T447 has map1 (6,1) open DoorThing 0x0014;
     * its final indexed button mask contributes 46 pixels at x163..170,
     * y77..89 after the source 16x19 D1C zone at (163,71). */
    button = M11_AssetLoader_Load(&loader, 315);
    if (!button || button->width != 16 || button->height != 19) goto done;
    rgba = (uint8_t *)malloc(16u * 19u * 4u);
    if (!rgba) goto done;
    for (int i = 0; i < 16 * 19; ++i) {
        unsigned char index = button->pixels[i] & 15u;
        rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 220;
        rgba[i * 4 + 3] = index == 10u ? 0u : 255u;
        sourceOpaque += index != 10u;
    }
    dm1_modern_scene_init(&scene);
    camera.x = camera.previousX = 6.5f;
    camera.z = camera.previousZ = 0.5f;
    camera.yawRadians = camera.previousYawRadians = 1.570796327f;
    camera.fieldOfViewRadians = 1.1f;
    depth = 1.001f - camera.z;
    factor = 2.0f * tanf(camera.fieldOfViewRadians * 0.5f) * depth / W;
    /* Invert the shared projection of the native F0110 screen rectangle.
     * Screen x163..178, y71..89 becomes viewport x326..357, y76..113. */
    centerOffset = (342.0f - W * 0.5f) * factor;
    primitive.kind = DM1_MODERN_ITEM;
    primitive.x = primitive.previousX = camera.x - centerOffset;
    primitive.z = primitive.previousZ = 1.001f;
    primitive.y = primitive.previousY = (H * 0.5f - 95.0f) * factor;
    primitive.width = 32.0f * factor;
    primitive.height = 38.0f * factor;
    primitive.materialId = 14;
    primitive.sprite = (Dm1ModernTexture){rgba, 16, 19, 16 * 4};
    scene.materials[14].baseColor[0] = 1.0f;
    scene.materials[14].baseColor[1] = 1.0f;
    scene.materials[14].baseColor[2] = 1.0f;
    scene.materials[14].roughness = 1.0f;
    if (!dm1_modern_scene_add_primitive(&scene, &primitive) ||
        !SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
    window = SDL_CreateWindow("T447 source button fixture", W, H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, W, H)) goto done;
    frame.width = W; frame.height = H;
    frame.hdrRgb = (float *)calloc((size_t)N * 3, sizeof(float));
    frame.depth = (float *)calloc(N, sizeof(float));
    frame.normalXyz = (float *)calloc((size_t)N * 3, sizeof(float));
    frame.velocityXy = (float *)calloc((size_t)N * 2, sizeof(float));
    frame.materialId = (uint16_t *)calloc(N, sizeof(uint16_t));
    if (!frame.hdrRgb || !frame.depth || !frame.normalXyz ||
        !frame.velocityXy || !frame.materialId ||
        !dm1_modern_gl_upload_materials(&gl, &scene) ||
        !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        int actual = frame.materialId[y * W + x] == 14u;
        int expected = 0;
        if (x >= 326 && x < 358 && y >= 76 && y < 114)
            expected = rgba[(((y - 76) / 2) * 16 + (x - 326) / 2) * 4 + 3] != 0;
        visible += actual;
        fp += actual && !expected;
        fn += expected && !actual;
    }
    printf("T447 button source opaque=%d GL visible=%d fp=%d fn=%d\n",
        sourceOpaque, visible, fp, fn);
    /* F0110's source bitmap has 60 opaque texels. In the public T447 paired
     * toggle, 46 differ from the background and 14 match it exactly while
     * retaining the source index. This validates source upload and alpha;
     * the fixture does not yet validate the final PBR color. */
    if (sourceOpaque != 60 || visible != 240 || fp || fn) goto done;
    result = 0;
done:
    dm1_modern_gl_destroy(&gl);
    free(frame.hdrRgb); free(frame.depth); free(frame.normalXyz);
    free(frame.velocityXy); free(frame.materialId);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    M11_AssetLoader_Shutdown(&loader);
    free(graphics); free(rgba);
    return result;
}
