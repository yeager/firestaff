#define _POSIX_C_SOURCE 200809L
#include "dm1_modern_reviewed_assets.h"
#include "dm1_modern_scene_bridge.h"
#include "dm1_v22_finished_art_material_gate_pc34.h"
#include "dm1_v2_viewport_renderer_pc34.h"

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; } } while (0)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

DM1_V2_ViewSquare dm1_v2_vp_square_id(int depth,int lateral){
    (void)depth;(void)lateral;return DM1_V2_VIEW_SQUARE_D0C;
}

static const unsigned char png[70]={
 0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
 0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,
 0x89,0x00,0x00,0x00,0x0d,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0x38,0x21,0x27,0xf2,
 0x1f,0x00,0x04,0xa6,0x01,0xfa,0x08,0x7b,0xe6,0xac,0x00,0x00,0x00,0x00,0x49,0x45,
 0x4e,0x44,0xae,0x42,0x60,0x82
};

int main(void){
    char cwd[1024],base[1024];
    char path[1024],data[1024],manifest[1024],image[1024];
    Dm1ModernReviewedAssets assets;
    Dm1ModernScene scene;
    Dm1ModernTexture texture={0};
    DM1_V22_RealArtRuntimeGate_PC34 gate={0};
    FILE *file;
    int baseLength;
    CHECK(getcwd(cwd,sizeof(cwd))!=NULL);
    baseLength=snprintf(base,sizeof(base),"%s/.dm1-modern-reviewed-%ld",cwd,(long)getpid());
    CHECK(baseLength>0&&(size_t)baseLength<sizeof(base));
    CHECK(mkdir(base,0700)==0);
    snprintf(path,sizeof(path),"%s/data",base);CHECK(mkdir(path,0700)==0);
    snprintf(data,sizeof(data),"%s/data/dm1",base);CHECK(mkdir(data,0700)==0);
    snprintf(path,sizeof(path),"%s/assets",base);CHECK(mkdir(path,0700)==0);
    snprintf(path,sizeof(path),"%s/assets/dm1",base);CHECK(mkdir(path,0700)==0);
    snprintf(path,sizeof(path),"%s/assets/dm1/modern",base);CHECK(mkdir(path,0700)==0);
    snprintf(path,sizeof(path),"%s/assets/dm1/modern/wall_shapes",base);CHECK(mkdir(path,0700)==0);
    snprintf(manifest,sizeof(manifest),"%s/assets/dm1/modern/modern_asset_manifest.json",base);
    snprintf(image,sizeof(image),"%s/assets/dm1/modern/wall_shapes/wall.png",base);
    file=fopen(image,"wb");CHECK(file&&fwrite(png,1,sizeof(png),file)==sizeof(png));fclose(file);
    file=fopen(manifest,"wb");CHECK(file);
    CHECK(fputs("{\"assets\":{\"wall_shapes\":{\"wall_d3_carved_hero_01\":{"
                 "\"id\":\"wall_d3_carved_hero_01\","
                 "\"generator\":\"original_graphics_dat_10x_palette_expansion\","
                 "\"source_file\":\"wall.png\",\"width\":1,\"height\":1}}}}",file)>=0);
    fclose(file);
    dm1_v22_famg_set_manifest_path(data);
    CHECK(strcmp(dm1_v22_famg_get_manifest_path(),manifest)==0);
    CHECK(dm1_v22_famg_classify_slot(DM1_V22_FAMG_WALL_D3_CARVED)==DM1_V22_FAMG_CLASS_REAL);
    snprintf(gate.manifest_path,sizeof(gate.manifest_path),"%s",manifest);
    CHECK(dm1_modern_reviewed_assets_load(&assets,&gate)==0);
    gate.admitted=1;
    CHECK(dm1_modern_reviewed_assets_load(&assets,&gate)==1);
    CHECK(dm1_modern_reviewed_texture(&assets,97,&texture));
    CHECK(texture.width==64&&texture.height==64&&texture.rgba8[0]==200&&
           texture.rgba8[1]==30&&texture.rgba8[2]==20);
    CHECK(!dm1_modern_reviewed_texture(&assets,78,&texture));
    dm1_modern_scene_init(&scene);
    CHECK(dm1_modern_scene_bind_v22_materials(&scene,
           dm1_modern_reviewed_texture,&assets));
    CHECK(scene.materials[0].albedo.width==64);
    CHECK(scene.materials[1].albedo.width==DM1_MODERN_PROCEDURAL_TILE_SIZE);
    CHECK(scene.materials[2].albedo.width==DM1_MODERN_PROCEDURAL_TILE_SIZE);
    snprintf(gate.manifest_path,sizeof(gate.manifest_path),"%s",image);
    CHECK(dm1_modern_reviewed_assets_load(&assets,&gate)==0);
    CHECK(!dm1_modern_reviewed_texture(&assets,97,&texture));
    snprintf(gate.manifest_path,sizeof(gate.manifest_path),"%s",manifest);
    file=fopen(manifest,"wb");CHECK(file);
    CHECK(fputs("{\"assets\":{\"wall_shapes\":{\"wall_d3_carved_hero_01\":{"
                 "\"id\":\"wall_d3_carved_hero_01\","
                 "\"generator\":\"placeholder\","
                 "\"source_file\":\"wall.png\",\"width\":1,\"height\":1}}}}",file)>=0);
    fclose(file);
    CHECK(dm1_modern_reviewed_assets_load(&assets,&gate)==0);
    CHECK(!dm1_modern_reviewed_texture(&assets,97,&texture));
    unlink(image);unlink(manifest);
    snprintf(path,sizeof(path),"%s/assets/dm1/modern/wall_shapes",base);rmdir(path);
    snprintf(path,sizeof(path),"%s/assets/dm1/modern",base);rmdir(path);
    snprintf(path,sizeof(path),"%s/assets/dm1",base);rmdir(path);
    snprintf(path,sizeof(path),"%s/assets",base);rmdir(path);
    rmdir(data);snprintf(path,sizeof(path),"%s/data",base);rmdir(path);rmdir(base);
    return 0;
}
