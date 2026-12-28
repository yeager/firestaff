#define _POSIX_C_SOURCE 200809L
#include "dm1_modern_pbr_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CHECK(expr) do { if(!(expr)) { \
 fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#expr);return 1; \
} } while(0)

static const unsigned char png[70]={
 0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
 0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,
 0x89,0x00,0x00,0x00,0x0d,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0x38,0x21,0x27,0xf2,
 0x1f,0x00,0x04,0xa6,0x01,0xfa,0x08,0x7b,0xe6,0xac,0x00,0x00,0x00,0x00,0x49,0x45,
 0x4e,0x44,0xae,0x42,0x60,0x82
};

static uint64_t hash_bytes(const unsigned char *data,size_t size){
 uint64_t hash=UINT64_C(14695981039346656037);
 size_t i;
 for(i=0;i<size;i++){hash^=data[i];hash*=UINT64_C(1099511628211);}
 return hash;
}

int main(void){
 char cwd[1024],base[1100],path[1200];
 FILE *file;
 Dm1ModernPbrAdmission admission={0};
 Dm1ModernPbrAssets *assets=calloc(1,sizeof(*assets));
 Dm1ModernScene scene;
 int material,channel,baseLength;
 CHECK(assets&&getcwd(cwd,sizeof(cwd)));
 baseLength=snprintf(base,sizeof(base),"%s/.dm1-pbr-assets-%ld",cwd,(long)getpid());
 CHECK(baseLength>0&&(size_t)baseLength<sizeof(base));
 CHECK(mkdir(base,0700)==0);
 CHECK(snprintf(path,sizeof(path),"%s/tile.png",base)>0);
 file=fopen(path,"wb");CHECK(file);
 CHECK(fwrite(png,1,sizeof(png),file)==sizeof(png));CHECK(fclose(file)==0);
 admission.provenance=DM1_MODERN_PBR_PROVENANCE_AUTHORED_SYNTHETIC;
 for(material=0;material<3;material++)for(channel=0;channel<3;channel++){
  Dm1ModernPbrMapSpec *spec=&admission.maps[material][channel];
  spec->path=path;spec->expectedFnv1a64=hash_bytes(png,sizeof(png));
  spec->width=spec->height=1;
 }
 dm1_modern_scene_init(&scene);
 CHECK(scene.materials[0].albedo.width==DM1_MODERN_SURFACE_TILE_SIZE);
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 CHECK(!dm1_modern_pbr_assets_bind(&scene,assets));
 admission.explicitOptIn=1;
 admission.provenance=DM1_MODERN_PBR_PROVENANCE_UNSPECIFIED;
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 admission.provenance=(Dm1ModernPbrProvenance)2; /* Unsupported labels do not imply source art. */
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 admission.provenance=DM1_MODERN_PBR_PROVENANCE_AUTHORED_SYNTHETIC;
 admission.maps[2][DM1_MODERN_PBR_ROUGHNESS].expectedFnv1a64++;
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 CHECK(!dm1_modern_pbr_assets_bind(&scene,assets));
 CHECK(scene.materials[0].albedo.width==DM1_MODERN_SURFACE_TILE_SIZE);
 admission.maps[2][DM1_MODERN_PBR_ROUGHNESS].expectedFnv1a64--;
 admission.maps[1][DM1_MODERN_PBR_NORMAL].width=2;
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 admission.maps[1][DM1_MODERN_PBR_NORMAL].width=1;
 admission.maps[0][DM1_MODERN_PBR_ALBEDO].path=NULL;
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 admission.maps[0][DM1_MODERN_PBR_ALBEDO].path=path;
 file=fopen(path,"ab");CHECK(file);
 CHECK(fputc(0,file)!=EOF&&fclose(file)==0);
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 file=fopen(path,"wb");CHECK(file);
 CHECK(fwrite(png,1,sizeof(png),file)==sizeof(png));CHECK(fclose(file)==0);
 CHECK(dm1_modern_pbr_assets_load(assets,&admission));
 CHECK(dm1_modern_pbr_assets_bind(&scene,assets));
 for(material=0;material<3;material++){
  const Dm1ModernMaterial *m=&scene.materials[material];
  CHECK(m->albedo.width==64&&m->normal.width==64&&m->roughnessMap.width==64);
  CHECK(m->albedo.rgba8==assets->rgba[material][DM1_MODERN_PBR_ALBEDO]);
  CHECK(m->normal.rgba8==assets->rgba[material][DM1_MODERN_PBR_NORMAL]);
  CHECK(m->roughnessMap.rgba8==assets->rgba[material][DM1_MODERN_PBR_ROUGHNESS]);
  CHECK(m->albedo.rgba8[0]==200&&m->albedo.rgba8[1]==30&&m->albedo.rgba8[2]==20);
  CHECK(!m->metallicMap.rgba8);
 }
 admission.metallic[1]=admission.maps[1][DM1_MODERN_PBR_ROUGHNESS];
 admission.metallic[1].expectedFnv1a64++;
 CHECK(!dm1_modern_pbr_assets_load(assets,&admission));
 CHECK(!dm1_modern_pbr_assets_bind(&scene,assets));
 admission.metallic[1].expectedFnv1a64--;
 CHECK(dm1_modern_pbr_assets_load(assets,&admission));
 CHECK(assets->metallicMask==2u);
 CHECK(dm1_modern_pbr_assets_bind(&scene,assets));
 CHECK(scene.materials[1].metallicMap.rgba8==assets->metallic[1]);
 CHECK(scene.materials[1].metallicMap.rgba8[0]==200);
 CHECK(!scene.materials[0].metallicMap.rgba8);
 memset(&admission.metallic[1],0,sizeof(admission.metallic[1]));
 CHECK(dm1_modern_pbr_assets_load(assets,&admission));
 CHECK(dm1_modern_pbr_assets_bind(&scene,assets));
 CHECK(!scene.materials[1].metallicMap.rgba8);
 CHECK(unlink(path)==0&&rmdir(base)==0);
 free(assets);
 return 0;
}
