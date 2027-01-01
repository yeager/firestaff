#include "dm1_modern_creature_skin.h"

#include <SDL3/SDL.h>
#define STBI_ONLY_JPEG
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int skin_file(const char *directory,int type,const char *map,char *path,size_t size){
 int n=snprintf(path,size,"%s/%02d_%s",directory,type,map);
 FILE *file;
 if(n<0||(size_t)n>=size||!(file=fopen(path,"rb")))return 0;
 fclose(file);
 return 1;
}

/* Installed files come first, beside bin/ on Linux and beside the program on
 * Windows and macOS, then the source tree in developer builds.
 * An empty FIRESTAFF_CREATURE_SKINS turns all maps off for diagnostics, and an
 * empty FIRESTAFF_ITEM_SKINS those of the items. */
static int skin_directory(const char *kind,const char *map,int type,char *directory,size_t size){
 char path[2048];
 const char *override=getenv("FIRESTAFF_CREATURE_SKINS"),*base;
 if(kind[0]=='i'&&(!override||override[0]))override=getenv("FIRESTAFF_ITEM_SKINS");
 int n;
 if(override){
  if(!override[0])return 0;
  n=snprintf(directory,size,"%s",override);
  return n>0&&(size_t)n<size&&skin_file(directory,type,map,path,sizeof(path));
 }
 base=SDL_GetBasePath();
 for(int i=0;base&&i<2;i++){
  n=snprintf(directory,size,"%s%sshare/firestaff/%s/skins",base,i?"":"../",kind);
  if(n>0&&(size_t)n<size&&skin_file(directory,type,map,path,sizeof(path)))return 1;
 }
#ifdef FIRESTAFF_SOURCE_DIR
 n=snprintf(directory,size,"%s/assets-v2/%s/skins",FIRESTAFF_SOURCE_DIR,kind);
 if(n>0&&(size_t)n<size&&skin_file(directory,type,map,path,sizeof(path)))return 1;
#endif
 return 0;
}

int dm1_modern_creature_skin_directory(int type,char *directory,size_t size){
 return skin_directory("creatures","surface.jpg",type,directory,size);
}

/* Bilinear 2x enlargement of one channel with texel centres kept in place. */
static uint8_t enlarge(const uint8_t *map,int side,int channels,int x,int y){
 int x0=x/2,y0=y/2,x1=x0+(x&1?1:-1),y1=y0+(y&1?1:-1);
 if(x1<0||x1>=side)x1=x0;
 if(y1<0||y1>=side)y1=y0;
#define AT(x,y) map[((size_t)(y)*side+(x))*channels]
 return (uint8_t)((9*AT(x0,y0)+3*AT(x1,y0)+3*AT(x0,y1)+AT(x1,y1)+8)/16);
#undef AT
}

static uint8_t *skin_map(const char *directory,int type,const char *map,int width,int height,int channels){
 char path[2048];
 int w,h,n;
 uint8_t *pixels;
 if(!skin_file(directory,type,map,path,sizeof(path)))return NULL;
 pixels=stbi_load(path,&w,&h,&n,channels);
 if(pixels&&w==width/2&&h==height/2){
  /* Half-size maps fill the same page. */
  uint8_t *wide=malloc((size_t)width*height*channels);
  int side=w,squares=h/w;
  if(wide)for(int q=0;q<squares;q++)for(int y=0;y<2*side;y++)for(int x=0;x<2*side;x++)
   for(int c=0;c<channels;c++)
    wide[(((size_t)(2*side*q+y)*width+x)*channels)+c]=
        enlarge(pixels+((size_t)q*side*side)*channels+c,side,channels,x,y);
  stbi_image_free(pixels);
  return wide;
 }
 if(pixels&&(w!=width||h!=height)){stbi_image_free(pixels);pixels=NULL;}
 return pixels;
}

/* Three JPEG files unpack to the two RGBA pages that the renderer uploads. */
static int skin_maps(const char *directory,int type,uint8_t *out){
 enum { SIDE=DM1_MODERN_SKIN_SIZE, HALF=SIDE/2 };
 uint8_t *color=skin_map(directory,type,"surface.jpg",SIDE,SIDE,3);
 uint8_t *slope=color?skin_map(directory,type,"slope.jpg",SIDE,2*SIDE,1):NULL;
 uint8_t *masks=slope?skin_map(directory,type,"masks.jpg",HALF,3*HALF,1):NULL;
 uint8_t *relief=out+DM1_MODERN_SKIN_BYTES;
 int ok=masks!=NULL;
 if(ok)for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++){
  size_t i=(size_t)y*SIDE+x;
  memcpy(out+4*i,color+3*i,3);
  out[4*i+3]=enlarge(masks,HALF,1,x,y);
  relief[4*i]=slope[i];
  relief[4*i+1]=slope[(size_t)SIDE*SIDE+i];
  relief[4*i+2]=enlarge(masks+HALF*HALF,HALF,1,x,y);
  relief[4*i+3]=enlarge(masks+2*HALF*HALF,HALF,1,x,y);
 }
 stbi_image_free(color);stbi_image_free(slope);stbi_image_free(masks);
 return ok;
}

uint8_t *dm1_modern_creature_skin_load(int type){
 char directory[2048];
 uint8_t *maps;
 if(type<0||type>999||!dm1_modern_creature_skin_directory(type,directory,sizeof(directory)))return NULL;
 maps=malloc(2u*(size_t)DM1_MODERN_SKIN_BYTES);
 if(maps&&skin_maps(directory,type,maps))return maps;
 free(maps);
 return NULL;
}

uint16_t *dm1_modern_item_skin_corners(unsigned graphic,unsigned corners){
 char directory[2048],path[2048];
 uint8_t head[16],pair[4];
 uint16_t *uv=NULL;
 FILE *file;
 if(graphic>999u||!corners||
    !skin_directory("items","corners.uv",(int)graphic,directory,sizeof(directory))||
    !skin_file(directory,(int)graphic,"corners.uv",path,sizeof(path))||
    !(file=fopen(path,"rb")))return NULL;
#define WORD(p) ((unsigned)(p)[0]|(unsigned)(p)[1]<<8)
 if(fread(head,1,16,file)==16&&!memcmp(head,"FSISKIN1",8)&&WORD(head+8)==graphic&&
    !WORD(head+10)&&(WORD(head+12)|WORD(head+14)<<16)==corners)
  uv=malloc(2u*(size_t)corners*sizeof(*uv));
 for(unsigned i=0;uv&&i<corners;i++){
  if(fread(pair,1,4,file)!=4){free(uv);uv=NULL;break;}
  uv[2*i]=(uint16_t)WORD(pair);uv[2*i+1]=(uint16_t)WORD(pair+2);
 }
#undef WORD
 fclose(file);
 return uv;
}

uint8_t *dm1_modern_item_skin_load(unsigned graphic){
 enum { SIDE=DM1_MODERN_ITEM_SKIN_SIZE, AREA=SIDE*SIDE };
 char directory[2048];
 uint8_t *color,*relief,*out=NULL;
 if(graphic>999u||!skin_directory("items","color.jpg",(int)graphic,directory,sizeof(directory)))return NULL;
 color=skin_map(directory,(int)graphic,"color.jpg",SIDE,SIDE,3);
 relief=color?skin_map(directory,(int)graphic,"relief.jpg",SIDE,3*SIDE,1):NULL;
 if(relief)out=malloc(2u*(size_t)DM1_MODERN_ITEM_SKIN_BYTES);
 if(out)for(size_t i=0;i<AREA;i++){
  uint8_t *a=out+4*i,*b=a+DM1_MODERN_ITEM_SKIN_BYTES;
  memcpy(a,color+3*i,3);a[3]=relief[2*AREA+i];
  b[0]=relief[i];b[1]=relief[AREA+i];b[2]=255;b[3]=0;
 }
 stbi_image_free(color);stbi_image_free(relief);
 return out;
}
