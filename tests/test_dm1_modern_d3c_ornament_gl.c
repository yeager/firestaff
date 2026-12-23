#include "dm1_modern_door_bitmap.h"
#include "dm1_modern_gl.h"
#include "firestaff_zip_extract.h"
#include "vga_palette_pc34_compat.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 448, H = 272, N = W * H };

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    /* ReDMCSB DUNVIEW.C F0107:3817-3923: G0198 D3 palette and C10 alpha.
     * The map and G332 identity are pinned by the authenticated F0118
     * wall-ornament receipt at original map0 party (6,9,W). */
    static const char paletteMap[] = "00c3430639ab0102";
    static const char digits[] = "0123456789abcdef";
    uint8_t *graphics = NULL, *sprite = NULL, *panelRgba = NULL;
    uint8_t *panelMask = NULL;
    size_t graphicsSize = 0;
    M11_AssetLoader *loader = NULL;
    const M11_AssetSlot *ornament;
    Dm1ModernDoorBitmap snapshot = {0};
    Dm1ModernSourceDoor door = {0};
    Dm1ModernPrimitive ornamentPrimitive = {0};
    Dm1ModernScene scene;
    Dm1ModernCamera camera = {0};
    Dm1ModernFrame frame = {0};
    Dm1ModernGl gl = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    int result = 1, visible = 0, panelCount = 0, panelChanged = 0;
    int falsePositive = 0, falseNegative = 0, expectedCount = 0;
    float depth, tanHalf;
    uint64_t start, warmNs;
    if (!archive || !archive[0]) { puts("SKIP: PC34 archive unset"); return 0; }
    loader = (M11_AssetLoader *)calloc(1, sizeof(*loader));
    if (!loader || firestaff_zip_extract_by_suffix(archive,
            "DATA/GRAPHICS.DAT", &graphics, &graphicsSize) != 0 ||
        graphicsSize > 0x7fffffffu ||
        !M11_AssetLoader_InitFromBuffer(loader, graphics, (long)graphicsSize))
        goto done;
    free(graphics); graphics = NULL;
    ornament = M11_AssetLoader_Load(loader, 332);
    if (!ornament || ornament->width != 92 || ornament->height != 52)
        goto done;
    {
        uint32_t hash = UINT32_C(2166136261);
        for (int i = 0; i < ornament->width * ornament->height; ++i)
            hash = (hash ^ ornament->pixels[i]) * UINT32_C(16777619);
        if (hash != UINT32_C(0xcfe4327b)) goto done;
    }
    sprite = (uint8_t *)malloc((size_t)ornament->width * ornament->height * 4);
    panelRgba = (uint8_t *)malloc(96u * 88u * 4u);
    if (!sprite || !panelRgba) goto done;
    for (int i = 0; i < ornament->width * ornament->height; ++i) {
        unsigned index = ornament->pixels[i] & 15u;
        const char *digit = strchr(digits, paletteMap[index]);
        unsigned mapped;
        if (!digit) goto done;
        mapped = (unsigned)(digit - digits);
        for (int c = 0; c < 3; ++c)
            sprite[i * 4 + c] = G9010_auc_VgaPaletteAll_Compat[0][mapped][c];
        sprite[i * 4 + 3] = index == 10u ? 0u : 255u;
    }
    door.present = door.thingPresent = door.vertical = 1;
    door.rawSquare = 0x93;
    door.frontGraphic[0] = 248;
    door.frontGraphic[1] = 247;
    door.frontGraphic[2] = 246;
    if (!dm1_modern_door_bitmap_capture(&snapshot, loader, &door,
            NULL, 0, 0)) goto done;
    M11_AssetLoader_Shutdown(loader); free(loader); loader = NULL;
    dm1_modern_scene_init(&scene);
    dm1_modern_scene_set_cell(&scene, 3, 9, 1, 0);
    dm1_modern_scene_set_cell(&scene, 5, 9, 1, 3);
    scene.sourceClass[9][5] = 4;
    if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door) ||
        !dm1_modern_door_bitmap_bind_panel_preview(&scene, 5, 9, 0,
            &snapshot, panelRgba, 96u * 88u * 4u) ||
        !dm1_modern_door_bitmap_set_pc34_zone_preview_state(&scene,
            5, 9, 3)) goto done;
    camera.x = camera.previousX = 6.5f;
    camera.z = camera.previousZ = 9.5f;
    camera.yawRadians = camera.previousYawRadians = 3.141592654f;
    camera.fieldOfViewRadians = 1.1f;
    tanHalf = tanf(camera.fieldOfViewRadians * 0.5f);
    depth = camera.x - 4.001f; /* D3C wall front x=4, epsilon toward party. */
    {
        Dm1ModernPrimitive *p = &ornamentPrimitive;
        /* F0107 G332 destination (92,72,40,22) in 320x200. At 2x,
         * the viewport-relative rectangle is (184,78,80,44). Invert the
         * shared GL projection at the source D3C wall plane. */
        p->kind = DM1_MODERN_ITEM;
        p->x = p->previousX = 4.001f;
        p->z = p->previousZ = 9.5f;
        p->y = p->previousY = (136.0f - 100.0f) *
            2.0f * tanHalf * depth / W;
        p->width = 80.0f * 2.0f * tanHalf * depth / W;
        p->height = 44.0f * 2.0f * tanHalf * depth / W;
        p->materialId = 14;
        p->sprite = (Dm1ModernTexture){sprite, 92, 52, 92 * 4};
        scene.materials[14].baseColor[0] = 1.0f;
        scene.materials[14].baseColor[1] = 1.0f;
        scene.materials[14].baseColor[2] = 1.0f;
        scene.materials[14].roughness = 1.0f;
    }
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                             SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
    window = SDL_CreateWindow("D3C source ornament fixture", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, W, H)) goto done;
    frame.width = W; frame.height = H;
    frame.hdrRgb = (float *)calloc((size_t)N * 3, sizeof(float));
    frame.depth = (float *)calloc(N, sizeof(float));
    frame.normalXyz = (float *)calloc((size_t)N * 3, sizeof(float));
    frame.velocityXy = (float *)calloc((size_t)N * 2, sizeof(float));
    frame.materialId = (uint16_t *)calloc(N, sizeof(uint16_t));
    panelMask = (uint8_t *)calloc(N, 1);
    if (!frame.hdrRgb || !frame.depth || !frame.normalXyz ||
        !frame.velocityXy || !frame.materialId || !panelMask) goto done;
    if (!dm1_modern_gl_upload_materials(&gl, &scene) ||
        !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
    for (int i = 0; i < N; ++i) {
        panelMask[i] = frame.materialId[i] == 15u;
        panelCount += panelMask[i];
    }
    if (panelCount != 13356 ||
        !dm1_modern_scene_add_primitive(&scene, &ornamentPrimitive) ||
        !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
    {
        size_t index = (size_t)y * W + x;
        int actual = frame.materialId[index] == 14u;
        int expected = 0;
        panelChanged += panelMask[index] != (frame.materialId[index] == 15u);
        visible += actual;
        if (x >= 184 && x < 264 && y >= 78 && y < 122 && !panelMask[index]) {
            int sx = (x - 184) * 92 / 80;
            int sy = (y - 78) * 52 / 44;
            expected = sprite[((size_t)sy * 92 + sx) * 4 + 3] != 0;
        }
        expectedCount += expected;
        falsePositive += actual && !expected;
        falseNegative += expected && !actual;
    }
    if (visible < 800 || visible > 920 || panelChanged ||
        falsePositive > 64 || falseNegative > 64) goto done;
    start = SDL_GetTicksNS();
    for (int i = 0; i < 16; ++i)
        if (!dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
    warmNs = SDL_GetTicksNS() - start;
    {
        const char *path = getenv("FIRESTAFF_DM1_D3C_ORNAMENT_MASK_PATH");
        if (path && path[0]) {
            FILE *file = fopen(path, "wb");
            if (!file) goto done;
            fprintf(file, "P5\n%d %d\n255\n", W, H);
            for (int i = 0; i < N; ++i) {
                uint8_t value = frame.materialId[i] == 14u ? 255u : 0u;
                if (fwrite(&value, 1, 1, file) != 1) {
                    fclose(file); goto done;
                }
            }
            if (fclose(file) != 0) goto done;
        }
    }
    result = 0;
done:
    printf("D3C ornament visible=%d expected=%d fp=%d fn=%d panel=%d changed=%d warm-ms=%.3f\n",
           visible, expectedCount, falsePositive, falseNegative,
           panelCount, panelChanged,
           result == 0 ? warmNs / 16000000.0 : -1.0);
    dm1_modern_gl_destroy(&gl);
    free(frame.hdrRgb); free(frame.depth); free(frame.normalXyz);
    free(frame.velocityXy); free(frame.materialId);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    dm1_modern_door_bitmap_clear(&snapshot);
    if (loader) { M11_AssetLoader_Shutdown(loader); free(loader); }
    free(graphics); free(sprite); free(panelRgba); free(panelMask);
    return result;
}
