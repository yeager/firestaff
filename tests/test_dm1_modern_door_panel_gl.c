#include "dm1_modern_door_bitmap.h"
#include "dm1_modern_gl.h"
#include "dm1_modern_hdri.h"
#include "firestaff_zip_extract.h"
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { W = 448, H = 272 };

static void save_previews(const char *dir, int depth,
                          const Dm1ModernIndexedBitmap *panel,
                          const uint8_t *rgba, const Dm1ModernFrame *frame)
{
    char path[1024];
    FILE *file;
    size_t i;
    if (!dir || !dir[0]) return;
    snprintf(path, sizeof(path), "%s/source-d%d.ppm", dir, depth + 1);
    file = fopen(path, "wb");
    if (file) {
        fprintf(file, "P6\n%d %d\n255\n", panel->width, panel->height);
        for (i = 0; i < (size_t)panel->width * panel->height; ++i)
            fwrite(rgba + i * 4u, 1, 3, file);
        fclose(file);
    }
    snprintf(path, sizeof(path), "%s/gpu-d%d.ppm", dir, depth + 1);
    file = fopen(path, "wb");
    if (file) {
        fprintf(file, "P6\n%d %d\n255\n", W, H);
        for (i = 0; i < (size_t)W * H; ++i) {
            uint8_t rgb[3];
            for (int c = 0; c < 3; ++c) {
                float v = frame->hdrRgb[i * 3u + (size_t)c];
                v = fmaxf(0.0f, v);
                v = (v * (2.51f * v + 0.03f)) /
                    (v * (2.43f * v + 0.59f) + 0.14f);
                rgb[c] = (uint8_t)(255.0f * powf(fminf(v, 1.0f),
                                                 1.0f / 2.2f) + 0.5f);
            }
            fwrite(rgb, 1, 3, file);
        }
        fclose(file);
    }
    /* Keep raw HDR capture bounded to the authenticated D1 state-3 probe. */
    if (depth == 33) {
        snprintf(path, sizeof(path), "%s/gpu-d%d.pfm", dir, depth + 1);
        file = fopen(path, "wb");
    } else file = NULL;
    if (file) {
        fprintf(file, "PF\n%d %d\n-1.0\n", W, H);
        for (int y = H - 1; y >= 0; --y)
            fwrite(frame->hdrRgb + (size_t)y * W * 3u, sizeof(float),
                   (size_t)W * 3u, file);
        fclose(file);
    }
    if (depth == 43) {
        snprintf(path, sizeof(path), "%s/gpu-d44-mask.pgm", dir);
        file = fopen(path, "wb");
        if (file) {
            fprintf(file, "P5\n%d %d\n255\n", W, H);
            for (i = 0; i < (size_t)W * H; ++i) {
                uint8_t value = frame->materialId[i] == 15u ? 255u : 0u;
                fwrite(&value, 1, 1, file);
            }
            fclose(file);
        }
    }
}

static int display_channel(float value)
{
    float v=fmaxf(value,0.0f);
    v=(v*(2.51f*v+0.03f))/(v*(2.43f*v+0.59f)+0.14f);
    return (int)(255.0f*powf(fminf(v,1.0f),1.0f/2.2f)+0.5f);
}

static int panel_samples(const Dm1ModernFrame *frame)
{
    int count = 0;
    for (size_t i = 0; i < (size_t)W * H; ++i)
        count += frame->materialId[i] == 15u;
    return count;
}

/* Fixture-only filtered upload for an indexed source panel. The backend's
 * shared material array remains 64x64 and its default upload is unchanged. */
static int upload_panel_materials(Dm1ModernGl *gl, Dm1ModernScene *scene)
{
    const char *optIn = getenv("FIRESTAFF_DM1_DOOR_PANEL_BOX_PREVIEW");
    Dm1ModernTexture *texture = &scene->materials[15].albedo;
    Dm1ModernTexture saved = *texture;
    uint8_t filtered[64u * 64u * 4u];
    int ok;
    if (!optIn || strcmp(optIn, "1") || !saved.rgba8 ||
        saved.width <= 0 || saved.height <= 0 ||
        saved.strideBytes < saved.width * 4)
        return dm1_modern_gl_upload_materials(gl, scene);
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        double x0 = (double)x * saved.width / 64.0;
        double x1 = (double)(x + 1) * saved.width / 64.0;
        double y0 = (double)y * saved.height / 64.0;
        double y1 = (double)(y + 1) * saved.height / 64.0;
        double alpha = 0.0, rgb[3] = {0, 0, 0};
        uint8_t *dst = filtered + (y * 64 + x) * 4;
        for (int sy = (int)y0; sy < (int)ceil(y1); ++sy)
            for (int sx = (int)x0; sx < (int)ceil(x1); ++sx) {
                double weight = (fmin(x1, sx + 1.0) - fmax(x0, sx)) *
                                (fmin(y1, sy + 1.0) - fmax(y0, sy));
                const uint8_t *src = saved.rgba8 +
                    (size_t)sy * saved.strideBytes + (size_t)sx * 4u;
                if (weight <= 0.0) continue;
                alpha += weight * src[3];
                for (int c = 0; c < 3; ++c)
                    rgb[c] += weight * src[3] * src[c];
            }
        /* Preserve the source's nearest alpha mask and door silhouette. */
        dst[3] = saved.rgba8[(size_t)(y * saved.height / 64) *
                             saved.strideBytes +
                             (size_t)(x * saved.width / 64) * 4u + 3u];
        for (int c = 0; c < 3; ++c)
            dst[c] = alpha > 0.0 ? (uint8_t)(rgb[c] / alpha + 0.5) : 0;
    }
    *texture = (Dm1ModernTexture){filtered, 64, 64, 64 * 4};
    ok = dm1_modern_gl_upload_materials(gl, scene);
    *texture = saved;
    return ok;
}

static int check_motion_states(Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, Dm1ModernGl *gl, Dm1ModernFrame *frame,
    const Dm1ModernDoorBitmap *snapshot, uint8_t *rgba,
    int depthIndex, int vertical)
{
    int previous = 0;
    Dm1ModernCamera depthCamera = *camera;
    depthCamera.x = depthCamera.previousX =
        5.5f - cosf(camera->yawRadians) * (depthIndex + 1);
    depthCamera.z = depthCamera.previousZ =
        9.5f - sinf(camera->yawRadians) * (depthIndex + 1);
    if (!dm1_modern_door_bitmap_bind_panel_preview(scene, 5, 9,
            depthIndex, snapshot, rgba, 262144u * 4u) ||
        !upload_panel_materials(gl, scene) ||
        !dm1_modern_door_bitmap_set_pc34_zone_preview_state(scene, 5, 9, 0) ||
        !dm1_modern_gl_render(gl, scene, &depthCamera, frame) ||
        panel_samples(frame) != 0) return 0;
    for (int state = 1; state <= 4; ++state) {
        Dm1ModernDoorZoneBlit sourceBlits[2];
        int samples;
        int expected = (vertical || state == 4) ? 1 : 2;
        int sourceCount = dm1_modern_door_pc34_zone_blits(
                depthIndex, state, vertical,
                snapshot->panel[depthIndex].width,
                snapshot->panel[depthIndex].height, sourceBlits);
        printf("D%d %s state=%d sourceSlices=%d\n", depthIndex + 1,
               vertical ? "vertical" : "split", state, sourceCount);
        if (sourceCount != expected ||
            !dm1_modern_door_bitmap_set_pc34_zone_preview_state(scene, 5, 9,
                                                              state)) return 0;
        for (int j = 0; j < sourceCount; ++j)
            if (sourceBlits[j].srcX < 0 || sourceBlits[j].srcY < 0 ||
                sourceBlits[j].srcX + sourceBlits[j].width >
                    snapshot->panel[depthIndex].width ||
                sourceBlits[j].srcY + sourceBlits[j].height >
                    snapshot->panel[depthIndex].height) return 0;
        if (!dm1_modern_gl_render(gl, scene, &depthCamera, frame)) return 0;
        samples = panel_samples(frame);
        if (depthIndex == 0 && vertical && state == 3)
            save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"),
                          30 + state, &snapshot->panel[0], rgba, frame);
        printf("D%d %s state=%d samples=%d\n", depthIndex + 1,
               vertical ? "vertical" : "split", state, samples);
        /* The far D3 state-1 slice can contain only transparent source art. */
        if (state > 1 && samples <= previous) return 0;
        previous = samples;
    }
    printf("D%d %s states 0..4 source slices/GPU coverage agree\n",
           depthIndex + 1, vertical ? "vertical" : "split");
    return 1;
}

static int check_pc34_panel_masks(Dm1ModernScene *scene,
    Dm1ModernCamera *camera, Dm1ModernGl *gl, Dm1ModernFrame *frame,
    const Dm1ModernDoorBitmap *verticalSnapshot,
    const Dm1ModernDoorBitmap *splitSnapshot, uint8_t *rgba)
{
    uint8_t *expected = (uint8_t *)calloc((size_t)W * H, 1);
    Dm1ModernSourceDoor door = {0};
    Dm1ModernFrame cpu = {0};
    int ok = 0;
    if (!expected) return 0;
    cpu.width = W; cpu.height = H;
    cpu.hdrRgb = (float *)calloc((size_t)W * H * 3u, sizeof(float));
    cpu.depth = (float *)calloc((size_t)W * H, sizeof(float));
    cpu.normalXyz = (float *)calloc((size_t)W * H * 3u, sizeof(float));
    cpu.velocityXy = (float *)calloc((size_t)W * H * 2u, sizeof(float));
    cpu.materialId = (uint16_t *)calloc((size_t)W * H, sizeof(uint16_t));
    if (!cpu.hdrRgb || !cpu.depth || !cpu.normalXyz || !cpu.velocityXy ||
        !cpu.materialId) goto done;
    door.present = door.thingPresent = 1;
    door.frontGraphic[0] = 248;
    door.frontGraphic[1] = 247;
    door.frontGraphic[2] = 246;
    for (int depth = 0; depth < 3; ++depth) {
        for (int vertical = 0; vertical <= 1; ++vertical) {
            const Dm1ModernDoorBitmap *snapshot = vertical ?
                verticalSnapshot : splitSnapshot;
            const Dm1ModernIndexedBitmap *panel = &snapshot->panel[depth];
            door.rawSquare = snapshot->rawSquare;
            door.vertical = vertical;
            camera->x = camera->previousX = vertical ?
                6.5f + depth : 5.5f;
            camera->z = camera->previousZ = vertical ?
                9.5f : 10.5f + depth;
            camera->yawRadians = camera->previousYawRadians = vertical ?
                3.141592654f : -1.570796327f;
            if (!dm1_modern_scene_set_source_door(scene, 5, 9, &door) ||
                !dm1_modern_door_bitmap_bind_panel_preview(scene, 5, 9,
                    depth, snapshot, rgba, 262144u * 4u) ||
                !upload_panel_materials(gl, scene)) goto done;
            for (int state = 1; state <= 4; ++state) {
                Dm1ModernDoorZoneBlit blits[2];
                Dm1ModernPanelSlice slices[2];
                int count = dm1_modern_door_pc34_zone_blits(depth, state,
                    vertical, panel->width, panel->height, blits);
                int matched = 0;
                if (count != (vertical || state == 4 ? 1 : 2) ||
                    !dm1_modern_door_bitmap_set_pc34_zone_preview_state(scene,
                        5, 9, state) ||
                    !dm1_modern_gl_render(gl, scene, camera, frame)) goto done;
                for (int part = 0; part < count; ++part)
                    slices[part] = (Dm1ModernPanelSlice){
                        blits[part].dstX, blits[part].dstY,
                        blits[part].width, blits[part].height,
                        blits[part].srcX, blits[part].srcY};
                if (!dm1_modern_scene_render(scene, camera, &cpu) ||
                    !dm1_modern_scene_overlay_panel_preview(scene, camera,
                        slices, count, &cpu)) goto done;
                memset(expected, 0, (size_t)W * H);
                for (int part = 0; part < count; ++part) {
                    const Dm1ModernDoorZoneBlit *b = &blits[part];
                    for (int y = 0; y < b->height; ++y)
                        for (int x = 0; x < b->width; ++x) {
                            int srcX = b->srcX + x, srcY = b->srcY + y;
                            int dstX = (b->dstX + x) * 2;
                            int dstY = (b->dstY + y) * 2;
                            if (rgba[((size_t)srcY * panel->width + srcX) *
                                     4u + 3u] < 128u) continue;
                            for (int dy = 0; dy < 2; ++dy)
                                for (int dx = 0; dx < 2; ++dx)
                                    expected[(size_t)(dstY + dy) * W +
                                             dstX + dx] = 1;
                        }
                }
                int falsePositive = 0, falseNegative = 0;
                int cpuMismatch = 0, panelPixels = 0;
                double hdrError = 0.0;
                for (size_t pixel = 0; pixel < (size_t)W * H; ++pixel) {
                    int source = expected[pixel] != 0;
                    int actual = frame->materialId[pixel] == 15u;
                    falsePositive += actual && !source;
                    falseNegative += source && !actual;
                    cpuMismatch += actual != (cpu.materialId[pixel] == 15u);
                    if (actual) {
                        for (int channel = 0; channel < 3; ++channel)
                            hdrError += fabsf(frame->hdrRgb[pixel * 3u + channel] -
                                              cpu.hdrRgb[pixel * 3u + channel]);
                        ++panelPixels;
                    }
                    if (depth == 2 && source && pixel / W < 75u &&
                        (frame->depth[pixel] < 2.8f ||
                         frame->depth[pixel] > 3.2f)) goto done;
                    matched += source;
                }
                printf("D%d %s state=%d source mask %d pixels fp=%d fn=%d\n",
                       depth + 1, vertical ? "vertical" : "split",
                       state, matched, falsePositive, falseNegative);
                printf("D%d %s state=%d CPU/GPU panel mask mismatches=%d HDR MAE=%.5f\n",
                       depth + 1, vertical ? "vertical" : "split", state,
                       cpuMismatch, panelPixels ? hdrError / (panelPixels * 3) : 0.0);
                if (falsePositive || falseNegative || cpuMismatch ||
                    !panelPixels || hdrError / (panelPixels * 3) > 0.01)
                    goto done;
                if(getenv("FIRESTAFF_DM1_DOOR_LUMINANCE_PROBE")){
                    static uint8_t reference[W*H*3];
                    unsigned long long error[2][2]={{0}};
                    unsigned channels=0;
                    for(int part=0;part<count;part++){
                        const Dm1ModernDoorZoneBlit *b=&blits[part];
                        for(int y=0;y<b->height*2;y++)for(int x=0;x<b->width*2;x++){
                            size_t at=(size_t)(b->dstY*2+y)*W+b->dstX*2+x;
                            size_t src=((size_t)(b->srcY+y/2)*panel->width+
                                         b->srcX+x/2)*4u;
                            memcpy(reference+at*3u,rgba+src,3u);
                        }
                    }
                    for(int pass=0;pass<2;pass++){
                        scene->sourceDoorLuminance=pass;
                        if(pass&&(!dm1_modern_gl_render(gl,scene,camera,frame)||
                           !dm1_modern_scene_render(scene,camera,&cpu)||
                           !dm1_modern_scene_overlay_panel_preview(scene,camera,
                              slices,count,&cpu)))goto done;
                        for(size_t at=0;at<(size_t)W*H;at++){
                            if((frame->materialId[at]==15u)!=(expected[at]!=0)||
                               (cpu.materialId[at]==15u)!=(expected[at]!=0))goto done;
                            if(!expected[at])continue;
                            for(int c=0;c<3;c++){
                                error[pass][0]+=(unsigned)abs(display_channel(
                                    cpu.hdrRgb[at*3u+c])-reference[at*3u+c]);
                                error[pass][1]+=(unsigned)abs(display_channel(
                                    frame->hdrRgb[at*3u+c])-reference[at*3u+c]);
                                if(!pass)++channels;
                            }
                        }
                    }
                    scene->sourceDoorLuminance=0;
                    if(!channels||error[1][0]>=error[0][0]||
                       error[1][1]>=error[0][1])goto done;
                    printf("DOOR_LUMINANCE D%d %s state=%d channels=%u "
                        "cpu=%.3f->%.3f gl=%.3f->%.3f\n",depth+1,
                        vertical?"vertical":"split",state,channels,
                        channels?(double)error[0][0]/channels:0,
                        channels?(double)error[1][0]/channels:0,
                        channels?(double)error[0][1]/channels:0,
                        channels?(double)error[1][1]/channels:0);
                }
            }
        }
    }
    {
        Dm1ModernDoorZoneBlit b[2];
        Dm1ModernPanelSlice slice;
        uint64_t start;
        if (dm1_modern_door_pc34_zone_blits(2, 4, 1,
                verticalSnapshot->panel[2].width,
                verticalSnapshot->panel[2].height, b) != 1)
            goto done;
        slice = (Dm1ModernPanelSlice){b[0].dstX, b[0].dstY,
            b[0].width, b[0].height, b[0].srcX, b[0].srcY};
        {
            Dm1ModernCamera unreviewedPose = *camera;
            unreviewedPose.x += 0.1f;
            if (dm1_modern_scene_overlay_panel_preview(scene,
                    &unreviewedPose, &slice, 1, &cpu)) goto done;
        }
        start = SDL_GetTicksNS();
        for (int i = 0; i < 16; ++i)
            if (!dm1_modern_scene_overlay_panel_preview(scene, camera,
                    &slice, 1, &cpu)) goto done;
        printf("warm D3 CPU panel overlay: %.3f ms/frame\n",
               (SDL_GetTicksNS() - start) / 16e6);
    }
    ok = 1;
done:
    free(expected);
    free(cpu.hdrRgb); free(cpu.depth); free(cpu.normalXyz);
    free(cpu.velocityXy); free(cpu.materialId);
    return ok;
}

/* The wall faces the camera. Only the light crosses the side grate.
 * Aim its centre ray at D1 column 15, row 3 in the closed rectangle.
 * G248 has a bar here and holes at the three raised source rows.
 * For fog, aim at column 26, row 27. The vertical bar blocks the
 * narrow shaft until state 1 exposes the space below the panel. */
static int check_grate_light(Dm1ModernGl *gl, Dm1ModernFrame *frame,
                             const Dm1ModernDoorBitmap *snapshot, uint8_t *rgba,
                             int fog)
{
    Dm1ModernScene *s = malloc(sizeof(*s));
    Dm1ModernCamera camera = {0};
    Dm1ModernSourceDoor door = {1,0x94,1,0,0,1,0,0,{248,247,246}};
    const int u = fog ? 26 : 15, v = fog ? 27 : 3;
    const float rise = 0.2845f - 0.4705f * (v + 0.5f) / 86.0f;
    const float across = 0.2375f + 0.525f * (u + 0.5f) / 96.0f;
    const int center = (H/2)*W+W/2;
    float closed[2] = {0};
    int ok = 0;
    if (!s) return 0;
    dm1_modern_scene_init(s);
    camera.x = 6.5f - rise * (fog ? 4.0f : 2.2f);
    camera.z = 5.5f;
    camera.yawRadians = 1.570796327f;
    camera.fieldOfViewRadians = 1.1f;
    s->materials[0].normal = (Dm1ModernTexture){0};
    s->lightDirection[0] = 2.2f;
    s->lightDirection[1] = 1.0f;
    s->lightDirection[2] = -across / rise;
    s->lightIntensity = 8.0f;
    s->skyAperture.minX = 6.5f;
    s->skyAperture.maxX = 7.5f;
    s->skyAperture.minZ = 9.0f;
    s->skyAperture.maxZ = 9.8f;
    if (fog) {
        s->lightDirection[0] = 4;
        s->lightDirection[2] = 0;
        s->atmosphere.density = 0.3f;
        s->skyAperture.minX = 7.8f;
        s->skyAperture.maxX = 8.1f;
        s->skyAperture.minZ = 10.0f - across - 0.009f;
        s->skyAperture.maxZ = 10.0f - across + 0.009f;
    }
    memset(s->skyAperture.transmission, 255, sizeof(s->skyAperture.transmission));
    s->sourceClass[9][6] = 4;
    if (!dm1_modern_scene_set_cell(s, 5, 10, 1, 0) ||
        !dm1_modern_scene_set_cell(s, 6, 9, 1, 0) ||
        !dm1_modern_scene_set_source_door(s, 6, 9, &door) ||
        !dm1_modern_door_bitmap_bind_panel_preview(s, 6, 9, 0, snapshot,
            rgba, 262144u * 4u) || !dm1_modern_gl_upload_materials(gl, s)) goto done;
    for (int state = 4; state >= 1; --state) {
        float gain[2];
        Dm1ModernDoorZoneBlit slice[2];
        if (!dm1_modern_door_bitmap_set_pc34_zone_preview_state(s, 6, 9, state) ||
            dm1_modern_door_pc34_zone_blits(0, state, 1, 96, 88, slice) != 1) goto done;
        s->sourceDoor[9][6].rawSquare = 0x90 | state;
        int row = slice->srcY + 16 + v - slice->dstY;
        int open = row >= 88 || snapshot->panel[0].pixels[row * 96 + u] == 10;
        if (open != (fog ? state == 1 : state != 4)) goto done;
        for (int gpu = 0; gpu <= 1; ++gpu) {
            if (!(gpu ? dm1_modern_gl_render(gl, s, &camera, frame) :
                        dm1_modern_scene_render(s, &camera, frame)) ||
                frame->materialId[center] != 0 ||
                fabsf(frame->depth[center] - 4.5f) > 0.001f) goto done;
            if (state == 4) closed[gpu] = frame->hdrRgb[3*center];
            gain[gpu] = frame->hdrRgb[3*center] - closed[gpu];
        }
        printf("G248 state %d row %d %s gain CPU %.6f GL %.6f\n",
               state, row, fog ? "fog" : "wall", gain[0], gain[1]);
        if (fabsf(gain[0] - gain[1]) > (fog ? 0.0002f : 0.004f)) goto done;
        for (int gpu = 0; gpu <= 1; ++gpu)
            if (open ? gain[gpu] < (fog ? 0.0003f : 0.01f) : gain[gpu] != 0) goto done;
    }
    ok = 1;
done:
    free(s);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    uint8_t *graphics = NULL, *rgba = NULL;
    size_t graphicsSize = 0;
    M11_AssetLoader *loader = NULL;
    Dm1ModernDoorBitmap snapshot = {0};
    Dm1ModernDoorBitmap ornamented = {0};
    Dm1ModernDoorBitmap vertical = {0};
    Dm1ModernSourceDoor door = {0};
    Dm1ModernScene scene;
    Dm1ModernCamera camera = {0};
    Dm1ModernGl gl = {0};
    Dm1ModernHdri hdri = {0};
    Dm1ModernFrame frame = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint64_t renderNs = 0;
    double mean[3] = {0};
    int depth, result = 1;

    if (!archive || !archive[0]) { puts("SKIP: PC34 archive unset"); return 0; }
    loader = (M11_AssetLoader *)calloc(1, sizeof(*loader));
    if (!loader) goto done;
    if (firestaff_zip_extract_by_suffix(archive, "DATA/GRAPHICS.DAT",
                                        &graphics, &graphicsSize) != 0 ||
        graphicsSize > 0x7fffffffu ||
        !M11_AssetLoader_InitFromBuffer(loader, graphics, (long)graphicsSize))
        goto done;
    free(graphics); graphics = NULL;
    door.present = door.thingPresent = 1;
    door.rawSquare = 0x94; /* Original map0 (5,9), without an ornament. */
    door.vertical = 1;
    door.frontGraphic[0] = 248;
    door.frontGraphic[1] = 247;
    door.frontGraphic[2] = 246;
    if (!dm1_modern_door_bitmap_capture(&snapshot, loader, &door,
                                        NULL, 0, 0)) goto done;
    {
        /* Independently derived from authenticated PC34 C696 item 696;
         * see scripts/probes/dm1_pc34_door_zone_receipt.py. */
        static const int expected[3][2][6] = {
            {{90,29,7,38,15,0},{132,29,2,38,22,0}},
            {{90,29,13,38,9,0},{126,29,8,38,22,0}},
            {{90,29,19,38,3,0},{120,29,14,38,22,0}}
        };
        Dm1ModernDoorZoneBlit clipped[2];
        for (int state = 1; state <= 3; ++state) {
            if (dm1_modern_door_pc34_zone_blits(2, state, 0,
                    snapshot.panel[2].width, snapshot.panel[2].height,
                    clipped) != 2) goto done;
            for (int half = 0; half < 2; ++half) {
                const int *e = expected[state-1][half];
                const Dm1ModernDoorZoneBlit *b = &clipped[half];
                if (b->dstX != e[0] || b->dstY != e[1] ||
                    b->width != e[2] || b->height != e[3] ||
                    b->srcX != e[4] || b->srcY != e[5]) goto done;
            }
        }
        if (dm1_modern_door_pc34_zone_blits(2, 1, 0, 44, 37, clipped) != 2 ||
            dm1_modern_door_pc34_zone_blits(2, 1, 0, 45, 38, clipped) != -1)
            goto done;
    }
    M11_AssetLoader_Shutdown(loader); free(loader); loader = NULL;
    dm1_modern_scene_init(&scene);
    {
        const char *path = getenv("FIRESTAFF_DM1_SYNTHETIC_HDRI");
        if (path && path[0]) {
            const Dm1ModernHdriAdmission admission = {
                path, UINT64_C(0xf5bbd5f224080b50), 128, 64, 1,
                DM1_MODERN_HDRI_PROVENANCE_AUTHORED_SYNTHETIC
            };
            if (!dm1_modern_hdri_load(&hdri, &admission) ||
                !dm1_modern_hdri_bind(&scene, &hdri)) goto done;
        }
    }
    dm1_modern_scene_set_cell(&scene, 5, 9, 1, 3);
    scene.sourceClass[9][5] = 4;
    if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door)) goto done;
    camera.x = camera.previousX = 4.5f;
    camera.z = camera.previousZ = 9.5f;
    camera.yawRadians = camera.previousYawRadians = 0.0f;
    camera.fieldOfViewRadians = 1.1f;
    rgba = (uint8_t *)malloc(262144u * 4u);
    frame.width = W; frame.height = H;
    frame.hdrRgb = (float *)calloc((size_t)W * H * 3u, sizeof(float));
    frame.depth = (float *)calloc((size_t)W * H, sizeof(float));
    frame.normalXyz = (float *)calloc((size_t)W * H * 3u, sizeof(float));
    frame.velocityXy = (float *)calloc((size_t)W * H * 2u, sizeof(float));
    frame.materialId = (uint16_t *)calloc((size_t)W * H, sizeof(uint16_t));
    if (!rgba || !frame.hdrRgb || !frame.depth || !frame.normalXyz ||
        !frame.velocityXy || !frame.materialId) goto done;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                             SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
    window = SDL_CreateWindow("Source door panel fixture", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, W, H)) goto done;
    for (depth = 0; depth < 3; ++depth) {
        const Dm1ModernIndexedBitmap *panel = &snapshot.panel[depth];
        size_t count = (size_t)panel->width * panel->height;
        uint64_t start;
        int samples = 0;
        double sum = 0;
        if (!dm1_modern_door_bitmap_bind_panel_preview(&scene, 5, 9, depth,
                &snapshot, rgba, 262144u * 4u) ||
            memcmp(rgba, snapshot.paletteRgb[panel->pixels[0]], 3) != 0 ||
            memcmp(rgba + (count - 1u) * 4u,
                   snapshot.paletteRgb[panel->pixels[count - 1u]], 3) != 0)
            goto done;
        {
            const Dm1ModernMaterial *m = &scene.materials[15];
            if (!m->normal.rgba8 || m->normal.width != 1 ||
                m->normal.height != 1 || m->normal.rgba8[0] != 128 ||
                m->normal.rgba8[1] != 128 || m->normal.rgba8[2] != 255 ||
                !m->roughnessMap.rgba8 || m->roughnessMap.width != 1 ||
                m->roughnessMap.height != 1 ||
                m->roughnessMap.rgba8[0] != 217 || m->roughness != 0.85f ||
                m->metallic != 0.0f) goto done;
        }
        start = SDL_GetTicksNS();
        if (!upload_panel_materials(&gl, &scene) ||
            !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
        renderNs += SDL_GetTicksNS() - start;
        for (size_t i = 0; i < (size_t)W * H; ++i)
            if (frame.materialId[i] == 15u) {
                sum += frame.hdrRgb[i * 3u] + frame.hdrRgb[i * 3u + 1u] +
                       frame.hdrRgb[i * 3u + 2u];
                ++samples;
            }
        if (samples < 100) goto done;
        mean[depth] = sum / (samples * 3.0);
        if (depth == 0) {
            static const uint8_t smooth[4] = {13, 13, 13, 255};
            Dm1ModernTexture saved = scene.materials[15].roughnessMap;
            float *baseline = (float *)malloc((size_t)W * H * sizeof(float));
            uint16_t *mask = (uint16_t *)malloc((size_t)W * H * sizeof(uint16_t));
            double response = 0.0;
            if (!baseline || !mask) { free(baseline); free(mask); goto done; }
            for (size_t i = 0; i < (size_t)W * H; ++i)
                baseline[i] = frame.hdrRgb[i * 3u];
            memcpy(mask, frame.materialId, (size_t)W * H * sizeof(uint16_t));
            scene.materials[15].roughnessMap =
                (Dm1ModernTexture){smooth, 1, 1, 4};
            if (!upload_panel_materials(&gl, &scene) ||
                !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) {
                free(baseline); free(mask); goto done;
            }
            for (size_t i = 0; i < (size_t)W * H; ++i) {
                if (frame.materialId[i] != mask[i]) {
                    free(baseline); free(mask); goto done;
                }
                if (mask[i] == 15u)
                    response += fabsf(frame.hdrRgb[i * 3u] - baseline[i]);
            }
            free(baseline); free(mask);
            scene.materials[15].roughnessMap = saved;
            if (response <= 0.001 || !upload_panel_materials(&gl, &scene))
                goto done;
            printf("D1 neutral-to-smooth PBR HDR response %.5f\n", response);
        }
        save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"), depth,
                      panel, rgba, &frame);
        printf("D%d graphic=%d pixels=%dx%d GPU panel samples=%d meanHDR=%.5f\n",
               depth + 1, panel->graphicIndex, panel->width, panel->height,
               samples, mean[depth]);
    }
    if (!check_motion_states(&scene, &camera, &gl, &frame, &snapshot,
                             rgba, 0, 1)) goto done;
    {
        int table[16] = {7};
        size_t count;
        uint8_t *base = NULL, *flipped = NULL, *masked = NULL;
        int changed = 0, maskedChanged = 0;
        /* Original map0 (1,2): ordinal 1 -> global ornament 7 / G448.
         * Reopen only this original decoder; the first snapshot remains valid
         * after its loader was shut down. */
        loader = (M11_AssetLoader *)calloc(1, sizeof(*loader));
        if (!loader ||
            firestaff_zip_extract_by_suffix(archive, "DATA/GRAPHICS.DAT",
                                            &graphics, &graphicsSize) != 0 ||
            !M11_AssetLoader_InitFromBuffer(loader, graphics,
                                            (long)graphicsSize)) goto done;
        free(graphics); graphics = NULL;
        door.rawSquare = 0x9c;
        door.ornamentOrdinal = 1;
        if (!dm1_modern_door_bitmap_capture(&ornamented, loader, &door,
                                            table, 1, 0) ||
            !dm1_modern_door_bitmap_capture_special_masks(&ornamented,
                                                           loader)) goto done;
        M11_AssetLoader_Shutdown(loader); free(loader); loader = NULL;
        if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door)) goto done;
        /* raw 0x9c faces north/south; rotate the fixture from the E/W
         * Type0 panel pose to the original map0 (1,3,N) orientation. */
        camera.x = camera.previousX = 5.5f;
        camera.z = camera.previousZ = 10.5f;
        camera.yawRadians = camera.previousYawRadians = -1.570796327f;
        count = (size_t)ornamented.panel[0].width * ornamented.panel[0].height;
        base = (uint8_t *)malloc(count);
        flipped = (uint8_t *)malloc(count);
        masked = (uint8_t *)malloc(count);
        if (!base || !flipped || !masked) goto done;
        if (!dm1_modern_door_bitmap_compose_indexed(&ornamented, 0, 0, 0, 0,
                                                    base, count) ||
            !dm1_modern_door_bitmap_compose_indexed(&ornamented, 0, 3, 0, 0,
                                                    flipped, count) ||
            !dm1_modern_door_bitmap_compose_indexed(&ornamented, 0, 3, 1, 1,
                                                    masked, count)) goto done;
        for (size_t i = 0; i < count; ++i) {
            if (base[i] != ornamented.panel[0].pixels[i]) ++changed;
            if (masked[i] != flipped[i]) ++maskedChanged;
            if (flipped[i] != base[count - 1u - i]) goto done;
        }
        if (changed < 20 || maskedChanged < 20 ||
            !dm1_modern_door_bitmap_bind_panel_preview_composed(&scene, 5, 9,
                0, 0, 0, 0, &ornamented, rgba, 262144u * 4u) ||
            !upload_panel_materials(&gl, &scene) ||
            !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
        if (panel_samples(&frame) < 100) goto done;
        save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"), 3,
                      &ornamented.panel[0], rgba, &frame);
        printf("ornament/flip/mask changed %d/%d original indexed pixels\n",
               changed, maskedChanged);
        free(base); free(flipped); free(masked);
    }
    {
        /* Original map0 (1,14) selects DoorSet1 and vertical travel.
         * State 4 is fully closed, so its front slab shows the complete
         * source Type1 image; partial travel remains outside this fixture. */
        door.vertical = 1;
        door.ornamentOrdinal = 0;
        door.artType = 1;
        door.mapDoorSet = 1;
        door.frontGraphic[0] = 251;
        door.frontGraphic[1] = 250;
        door.frontGraphic[2] = 249;
        loader = (M11_AssetLoader *)calloc(1, sizeof(*loader));
        if (!loader ||
            firestaff_zip_extract_by_suffix(archive, "DATA/GRAPHICS.DAT",
                                            &graphics, &graphicsSize) != 0 ||
            !M11_AssetLoader_InitFromBuffer(loader, graphics,
                                            (long)graphicsSize) ||
            !dm1_modern_door_bitmap_capture(&vertical, loader, &door,
                                            NULL, 0, 0)) goto done;
        free(graphics); graphics = NULL;
        M11_AssetLoader_Shutdown(loader); free(loader); loader = NULL;
        if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door) ||
            !dm1_modern_door_bitmap_bind_panel_preview(&scene, 5, 9, 0,
                &vertical, rgba, 262144u * 4u) ||
            !upload_panel_materials(&gl, &scene) ||
            !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
        if (panel_samples(&frame) < 100) goto done;
        save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"), 4,
                      &vertical.panel[0], rgba, &frame);
        printf("vertical Type1 closed panel graphic=%d rendered\n",
               vertical.panel[0].graphicIndex);
        {
            int previous = 0;
            if (!dm1_modern_door_bitmap_set_pc34_zone_preview_state(&scene, 5, 9,
                                                                  0) ||
                !dm1_modern_gl_render(&gl, &scene, &camera, &frame) ||
                panel_samples(&frame) != 0) goto done;
            for (int state = 1; state <= 4; ++state) {
                Dm1ModernDoorZoneBlit sourceBlits[2];
                int samples;
                if (dm1_modern_door_pc34_zone_blits(0, state, 1,
                        vertical.panel[0].width, vertical.panel[0].height,
                        sourceBlits) != 1) goto done;
                if (!dm1_modern_door_bitmap_set_pc34_zone_preview_state(
                        &scene, 5, 9, state) ||
                    !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
                samples = panel_samples(&frame);
                save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"),
                              10 + state, &vertical.panel[0], rgba, &frame);
                printf("vertical state=%d panelSamples=%d\n", state, samples);
                if (samples <= previous) goto done;
                previous = samples;
            }
        }
        if (!check_motion_states(&scene, &camera, &gl, &frame, &vertical,
                                 rgba, 1, 1) ||
            !check_motion_states(&scene, &camera, &gl, &frame, &vertical,
                                 rgba, 2, 1)) goto done;
    }
    /* Original map0 (1,2) Type0 split movement has the black double-door
     * ornament; inspect PC34 C696/F0635 slices without changing live media. */
    door.rawSquare = 0x9c;
    door.vertical = door.artType = door.mapDoorSet = 0;
    door.ornamentOrdinal = 1;
    door.frontGraphic[0] = 248;
    door.frontGraphic[1] = 247;
    door.frontGraphic[2] = 246;
    if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door)) goto done;
    camera.x = camera.previousX = 5.5f;
    camera.z = camera.previousZ = 10.5f;
    camera.yawRadians = camera.previousYawRadians = -1.570796327f;
    if (!dm1_modern_door_bitmap_bind_panel_preview(&scene, 5, 9, 0,
            &ornamented, rgba, 262144u * 4u) ||
        !upload_panel_materials(&gl, &scene)) goto done;
    {
        int previous = 0;
        if (!dm1_modern_door_bitmap_set_pc34_zone_preview_state(&scene, 5, 9,
                                                              0) ||
            !dm1_modern_gl_render(&gl, &scene, &camera, &frame) ||
            panel_samples(&frame) != 0) goto done;
        for (int state = 1; state <= 4; ++state) {
            Dm1ModernDoorZoneBlit sourceBlits[2];
            int samples;
            if (dm1_modern_door_pc34_zone_blits(0, state, 0,
                    ornamented.panel[0].width, ornamented.panel[0].height,
                    sourceBlits) != (state == 4 ? 1 : 2)) goto done;
            if (!dm1_modern_door_bitmap_set_pc34_zone_preview_state(&scene, 5, 9,
                                                                 state) ||
                !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
            samples = panel_samples(&frame);
            save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"),
                          20 + state, &ornamented.panel[0], rgba, &frame);
            printf("split state=%d panelSamples=%d\n", state, samples);
            if (samples <= previous) goto done;
            previous = samples;
        }
    }
    if (!check_motion_states(&scene, &camera, &gl, &frame, &ornamented,
                             rgba, 1, 0) ||
        !check_motion_states(&scene, &camera, &gl, &frame, &ornamented,
                             rgba, 2, 0)) goto done;
    if (mean[0] == mean[1] && mean[1] == mean[2]) goto done;
    printf("three panel upload+render: %.3f ms total\n", renderNs / 1e6);
    {
        uint64_t start = SDL_GetTicksNS();
        for (int i = 0; i < 16; ++i)
            if (!dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
        printf("warm D3 render: %.3f ms/frame\n",
               (SDL_GetTicksNS() - start) / 16e6);
    }
    if (getenv("FIRESTAFF_DM1_DOOR_EMULATOR_POSE")) {
        int minX = W, minY = H, maxX = -1, maxY = -1;
        door.rawSquare = 0x94;
        door.vertical = 1;
        door.ornamentOrdinal = 0;
        camera.x = camera.previousX = 6.5f;
        camera.z = camera.previousZ = 9.5f;
        camera.yawRadians = camera.previousYawRadians = 3.141592654f;
        if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door) ||
            !dm1_modern_door_bitmap_bind_panel_preview(&scene, 5, 9, 0,
                &snapshot, rgba, 262144u * 4u) ||
            !upload_panel_materials(&gl, &scene) ||
            !dm1_modern_door_bitmap_set_pc34_zone_preview_state(&scene, 5, 9,
                                                               3) ||
            !dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
            if (frame.materialId[(size_t)y * W + x] == 15u) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        save_previews(getenv("FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR"), 43,
                      &snapshot.panel[0], rgba, &frame);
        printf("emulator-side D1 state3 panel bbox=%d,%d..%d,%d samples=%d\n",
               minX, minY, maxX, maxY, panel_samples(&frame));
        if (minX != 128 || minY != 30 || maxX != 319 || maxY != 163)
            goto done;
        if (!getenv("FIRESTAFF_DM1_DOOR_PANEL_BOX_PREVIEW")) {
            int matched = 0;
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
                int expected = 0;
                if (x >= 128 && x < 320 && y >= 30 && y < 164) {
                    int sourceX = (x - 128) / 2;
                    int sourceY = 21 + (y - 30) / 2;
                    expected = rgba[((size_t)sourceY * 96u +
                                     (size_t)sourceX) * 4u + 3u] >= 128u;
                }
                if ((frame.materialId[(size_t)y * W + x] == 15u) != expected)
                    goto done;
                matched += expected;
            }
            if (matched != 13356) goto done;
        }
        {
            uint64_t start = SDL_GetTicksNS();
            for (int i = 0; i < 16; ++i)
                if (!dm1_modern_gl_render(&gl, &scene, &camera, &frame))
                    goto done;
            printf("warm D1 source panel render/readback: %.3f ms/frame\n",
                   (SDL_GetTicksNS() - start) / 16e6);
        }
    }
    if (!getenv("FIRESTAFF_DM1_DOOR_PANEL_BOX_PREVIEW") &&
        !check_pc34_panel_masks(&scene, &camera, &gl, &frame,
                                &snapshot, &ornamented, rgba)) goto done;
    /* A live source palette is frame-owned. A second render must refresh the
     * native panel texture even when material/environment revision is stable. */
    door.rawSquare = 0x94;
    door.vertical = 1;
    door.ornamentOrdinal = 0;
    camera.x = camera.previousX = 6.5f;
    camera.z = camera.previousZ = 9.5f;
    camera.yawRadians = camera.previousYawRadians = 3.141592654f;
    if (!dm1_modern_scene_set_source_door(&scene, 5, 9, &door) ||
        !dm1_modern_door_bitmap_bind_panel_preview(&scene, 5, 9, 0,
            &snapshot, rgba, 262144u * 4u) ||
        !dm1_modern_door_bitmap_set_pc34_zone_preview_state(&scene, 5, 9, 3))
        goto done;
    for (size_t i = 0; i < 96u * 88u; ++i) {
        rgba[i * 4u] = 255; rgba[i * 4u + 1u] = 0;
        rgba[i * 4u + 2u] = 0; rgba[i * 4u + 3u] = 255;
    }
    if (!dm1_modern_gl_render(&gl, &scene, &camera, &frame)) goto done;
    {
        size_t center = (size_t)80 * W + 224u;
        float red = frame.hdrRgb[center * 3u];
        for (size_t i = 0; i < 96u * 88u; ++i) {
            rgba[i * 4u] = 0; rgba[i * 4u + 1u] = 255;
        }
        if (frame.materialId[center] != 15u ||
            !dm1_modern_gl_render(&gl, &scene, &camera, &frame) ||
            frame.materialId[center] != 15u ||
            !(red > frame.hdrRgb[center * 3u] + 0.1f)) goto done;
    }
    if (!check_grate_light(&gl, &frame, &snapshot, rgba, 0) ||
        !check_grate_light(&gl, &frame, &snapshot, rgba, 1)) goto done;
    result = 0;
done:
    dm1_modern_gl_destroy(&gl);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    dm1_modern_hdri_destroy(&hdri);
    free(frame.hdrRgb); free(frame.depth); free(frame.normalXyz);
    free(frame.velocityXy); free(frame.materialId); free(rgba); free(graphics);
    dm1_modern_door_bitmap_clear(&snapshot);
    dm1_modern_door_bitmap_clear(&ornamented);
    dm1_modern_door_bitmap_clear(&vertical);
    if (loader) { M11_AssetLoader_Shutdown(loader); free(loader); }
    return result;
}
