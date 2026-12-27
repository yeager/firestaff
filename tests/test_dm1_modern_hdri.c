#include "dm1_modern_hdri.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t hash_file(const char *path){
 FILE *f=fopen(path,"rb");uint64_t h=UINT64_C(14695981039346656037);int c;
 if(!f)return 0;
 while((c=fgetc(f))!=EOF){h^=(unsigned char)c;h*=UINT64_C(1099511628211);}
 fclose(f);return h;
}
int main(int argc,char **argv){
 Dm1ModernHdri owner={0};Dm1ModernScene scene={0};Dm1ModernHdriAdmission a={0};
 float *before;FILE *f;char path[256];unsigned char *bytes;long size;
 if(argc!=3)return 2;
 a.path=argv[1];a.width=128;a.height=64;a.expectedFnv1a64=hash_file(argv[1]);
 a.explicitOptIn=1;a.provenance=DM1_MODERN_HDRI_PROVENANCE_AUTHORED_SYNTHETIC;
 if(!dm1_modern_hdri_load(&owner,&a)||!dm1_modern_hdri_bind(&scene,&owner))return 3;
 if(scene.environment.linearRgb!=owner.linearRgb||owner.linearRgb[0]<0.1f)return 4;
 {
  static float pixels[DM1_MODERN_ATRIUM_FLOATS];
  Dm1ModernEnvironment builtin={0};
  float maximumError=0.0f;
  if(dm1_modern_hdri_make_atrium(pixels,DM1_MODERN_ATRIUM_FLOATS-1,&builtin)||
     !dm1_modern_hdri_make_atrium(pixels,DM1_MODERN_ATRIUM_FLOATS,&builtin))return 26;
  if(builtin.width!=owner.width||builtin.height!=owner.height)return 27;
  for(int i=0;i<DM1_MODERN_ATRIUM_FLOATS;i++)
   maximumError=fmaxf(maximumError,fabsf(pixels[i]-owner.linearRgb[i]));
  if(maximumError>0.00001f)return 28;
  printf("Built-in atrium versus authored PFM max error %.8f\n",maximumError);
  if(dm1_modern_hdri_make_cellar(NULL,DM1_MODERN_ATRIUM_FLOATS,&builtin)||
     dm1_modern_hdri_make_cellar(pixels,DM1_MODERN_ATRIUM_FLOATS-1,&builtin)||
     !dm1_modern_hdri_make_cellar(pixels,DM1_MODERN_ATRIUM_FLOATS,&builtin))return 29;
  {
   float low=100.0f,high=0.0f;
   for(int i=0;i<DM1_MODERN_ATRIUM_FLOATS;i++){
    if(!isfinite(pixels[i])||pixels[i]<0.0f||pixels[i]>16.0f)return 30;
    low=fminf(low,pixels[i]);high=fmaxf(high,pixels[i]);
   }
   if(high<1.0f||high-low<0.5f||builtin.width!=128||builtin.height!=64)return 31;
   printf("Built-in cellar radiance range %.5f to %.5f\n",low,high);
  }
 }
 /* The admitted image must change the shared CPU scene reflection response. */
 {
  enum { W=64,H=40,N=W*H };
  float rgb[N*3],depth[N],normal[N*3],velocity[N*2];uint16_t material[N];
  Dm1ModernFrame frame={W,H,rgb,depth,normal,velocity,material};
  Dm1ModernCamera camera={0};float baseline,admitted;
  dm1_modern_scene_init(&scene);
  scene.materials[0].metallic=1.0f;scene.materials[0].roughness=0.1f;
  dm1_modern_scene_set_cell(&scene,2,1,1,0);
  camera.x=1.5f;camera.z=1.5f;camera.fieldOfViewRadians=1.0f;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 20;
  baseline=rgb[(H/2*W+W/2)*3];
  if(!dm1_modern_hdri_bind(&scene,&owner)||
     !dm1_modern_scene_render(&scene,&camera,&frame))return 21;
  admitted=rgb[(H/2*W+W/2)*3];
  if(fabsf(admitted-baseline)<0.001f)return 22;
 }
 before=owner.linearRgb;
 a.explicitOptIn=0;if(dm1_modern_hdri_load(&owner,&a))return 5;a.explicitOptIn=1;
 a.width=1024;if(dm1_modern_hdri_load(&owner,&a))return 6;a.width=128;
 a.expectedFnv1a64++;if(dm1_modern_hdri_load(&owner,&a))return 7;a.expectedFnv1a64--;
 if(owner.linearRgb!=before)return 8;
 f=fopen(argv[1],"rb");if(!f)return 9;
 if(fseek(f,0,SEEK_END)||(size=ftell(f))<0||fseek(f,0,SEEK_SET))return 10;
 bytes=(unsigned char *)malloc((size_t)size);if(!bytes)return 11;
 if(fread(bytes,1,(size_t)size,f)!=(size_t)size)return 12;
 fclose(f);
 snprintf(path,sizeof(path),"%s/corrupt.pfm",argv[2]);
 bytes[0]='X';f=fopen(path,"wb");if(!f)return 13;
 if(fwrite(bytes,1,(size_t)size,f)!=(size_t)size)return 14;
 fclose(f);
 a.path=path;a.expectedFnv1a64=hash_file(path);
 if(dm1_modern_hdri_load(&owner,&a))return 15;
 bytes[0]='P';
 /* First payload float is a quiet NaN in little-endian PFM bytes. */
 {size_t offset=(size_t)size-128*64*3*4;
  bytes[offset]=0;bytes[offset+1]=0;bytes[offset+2]=0xc0;bytes[offset+3]=0x7f;}
 f=fopen(path,"wb");if(!f)return 16;
 if(fwrite(bytes,1,(size_t)size,f)!=(size_t)size)return 17;
 fclose(f);
 a.expectedFnv1a64=hash_file(path);
 if(dm1_modern_hdri_load(&owner,&a)||owner.linearRgb!=before)return 18;
 /* A well-hashed file with an extra payload byte must still fail. */
 f=fopen(path,"wb");if(!f)return 23;
 if(fwrite(bytes,1,(size_t)size,f)!=(size_t)size||fputc(0,f)==EOF)return 24;
 fclose(f);a.expectedFnv1a64=hash_file(path);
 if(dm1_modern_hdri_load(&owner,&a)||owner.linearRgb!=before)return 25;
 remove(path);free(bytes);dm1_modern_hdri_destroy(&owner);
 if(owner.linearRgb||owner.width||owner.height)return 19;
 return 0;
}
