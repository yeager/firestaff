#include "dm1_modern_pbr_assets.h"

#include "dm1/v2/modern/dm1_v22_asset_pipeline.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_IMAGE_DIMENSION=2048, MAX_PNG_BYTES=16*1024*1024 };

static int file_hash_and_header(const Dm1ModernPbrMapSpec *spec){
 static const uint8_t signature[8]={0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a};
 uint8_t header[24],buffer[4096];
 uint64_t hash=UINT64_C(14695981039346656037);
 size_t count,total=0,i;
 FILE *file;
 if(!spec||!spec->path||!spec->path[0]||!spec->expectedFnv1a64||
    spec->width<1||spec->height<1||spec->width>MAX_IMAGE_DIMENSION||
    spec->height>MAX_IMAGE_DIMENSION)return 0;
 file=fopen(spec->path,"rb");if(!file)return 0;
 if(fread(header,1,sizeof(header),file)!=sizeof(header)){fclose(file);return 0;}
 if(memcmp(header,signature,8)||memcmp(header+12,"IHDR",4)||
    header[8]||header[9]||header[10]||header[11]!=13||
    ((uint32_t)header[16]<<24|(uint32_t)header[17]<<16|
     (uint32_t)header[18]<<8|header[19])!=(uint32_t)spec->width||
    ((uint32_t)header[20]<<24|(uint32_t)header[21]<<16|
     (uint32_t)header[22]<<8|header[23])!=(uint32_t)spec->height){fclose(file);return 0;}
 for(i=0;i<24;i++){hash^=header[i];hash*=UINT64_C(1099511628211);}
 total=24;
 while((count=fread(buffer,1,sizeof(buffer),file))>0){
  if(total+count>MAX_PNG_BYTES){fclose(file);return 0;}
  for(i=0;i<count;i++){hash^=buffer[i];hash*=UINT64_C(1099511628211);}
  total+=count;
 }
 if(ferror(file)){fclose(file);return 0;}
 fclose(file);
 return hash==spec->expectedFnv1a64;
}

int dm1_modern_pbr_assets_load(Dm1ModernPbrAssets *assets,
                                const Dm1ModernPbrAdmission *admission){
 int material,channel;
 if(!assets)return 0;
 memset(assets,0,sizeof(*assets));
 if(!admission||!admission->explicitOptIn||
    admission->provenance!=DM1_MODERN_PBR_PROVENANCE_AUTHORED_SYNTHETIC)
  return 0;
 for(material=0;material<DM1_MODERN_PBR_MATERIAL_COUNT;material++)
  for(channel=0;channel<=DM1_MODERN_PBR_CHANNEL_COUNT;channel++){
   int isMetallic=channel==DM1_MODERN_PBR_CHANNEL_COUNT;
   const Dm1ModernPbrMapSpec *spec=isMetallic?&admission->metallic[material]:
       &admission->maps[material][channel];
   void *decoded=NULL;
   size_t bytes=0;
   int width=0,height=0,x,y,c;
   if(isMetallic&&!spec->path&&!spec->expectedFnv1a64&&
      !spec->width&&!spec->height)continue;
   if(!file_hash_and_header(spec)||
      !dm1_v22_decode_png_rgba(spec->path,&width,&height,&decoded,&bytes))goto fail;
   if(width!=spec->width||height!=spec->height||
      bytes!=(size_t)width*height*4){free(decoded);goto fail;}
   for(y=0;y<DM1_MODERN_PBR_TILE_SIZE;y++)for(x=0;x<DM1_MODERN_PBR_TILE_SIZE;x++){
    const uint8_t *source=(const uint8_t *)decoded+
        ((size_t)(y*height/DM1_MODERN_PBR_TILE_SIZE)*width+
         x*width/DM1_MODERN_PBR_TILE_SIZE)*4;
    uint8_t *target=(isMetallic?assets->metallic[material]:
        assets->rgba[material][channel])+
        ((size_t)y*DM1_MODERN_PBR_TILE_SIZE+x)*4;
    for(c=0;c<4;c++)target[c]=source[c];
   }
   free(decoded);
   if(isMetallic)assets->metallicMask|=1u<<material;
  }
 assets->admitted=1;
 return 1;
fail:
 memset(assets,0,sizeof(*assets));
 return 0;
}

int dm1_modern_pbr_assets_bind(Dm1ModernScene *scene,
                                const Dm1ModernPbrAssets *assets){
 int material;
 if(!scene||!assets||!assets->admitted)return 0;
 for(material=0;material<DM1_MODERN_PBR_MATERIAL_COUNT;material++){
  Dm1ModernTexture *targets[3]={&scene->materials[material].albedo,
                                 &scene->materials[material].normal,
                                 &scene->materials[material].roughnessMap};
  int channel;
  for(channel=0;channel<3;channel++)
   *targets[channel]=(Dm1ModernTexture){assets->rgba[material][channel],
       DM1_MODERN_PBR_TILE_SIZE,DM1_MODERN_PBR_TILE_SIZE,
       DM1_MODERN_PBR_TILE_SIZE*4};
  scene->materials[material].metallicMap=(Dm1ModernTexture){0};
  if(assets->metallicMask&(1u<<material))
   scene->materials[material].metallicMap=(Dm1ModernTexture){
       assets->metallic[material],DM1_MODERN_PBR_TILE_SIZE,
       DM1_MODERN_PBR_TILE_SIZE,DM1_MODERN_PBR_TILE_SIZE*4};
 }
 return 1;
}
