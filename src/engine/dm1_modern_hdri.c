#include "dm1_modern_hdri.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HDRI_MAX_WIDTH 512
#define HDRI_MAX_HEIGHT 256
#define HDRI_MAX_BYTES (HDRI_MAX_WIDTH*HDRI_MAX_HEIGHT*3*4+64)

static const unsigned char cellarRgbe[DM1_MODERN_ATRIUM_WIDTH *
                                     DM1_MODERN_ATRIUM_HEIGHT][4]={
#include "dm1_modern_cellar_rgbe.inc"
};

int dm1_modern_hdri_make_cellar(float *pixels,size_t capacity,
                                Dm1ModernEnvironment *environment){
 size_t i;
 if(!pixels||capacity<DM1_MODERN_ATRIUM_FLOATS||!environment)return 0;
 for(i=0;i<DM1_MODERN_ATRIUM_WIDTH*DM1_MODERN_ATRIUM_HEIGHT;i++){
  int exponent=cellarRgbe[i][3];
  float scale=exponent?ldexpf(1.0f,exponent-136):0.0f;
  for(int c=0;c<3;c++)pixels[i*3+c]=cellarRgbe[i][c]*scale;
 }
 *environment=(Dm1ModernEnvironment){pixels,DM1_MODERN_ATRIUM_WIDTH,
     DM1_MODERN_ATRIUM_HEIGHT,DM1_MODERN_ATRIUM_WIDTH*3};
 return 1;
}

int dm1_modern_hdri_make_atrium(float *pixels,size_t capacity,
                                Dm1ModernEnvironment *environment){
 int x,y;
 if(!pixels||capacity<DM1_MODERN_ATRIUM_FLOATS||!environment)return 0;
 for(y=0;y<DM1_MODERN_ATRIUM_HEIGHT;y++)for(x=0;x<DM1_MODERN_ATRIUM_WIDTH;x++){
  float latitude=(y+0.5f)/DM1_MODERN_ATRIUM_HEIGHT;
  float longitude=(x+0.5f)/DM1_MODERN_ATRIUM_WIDTH;
  float sky=fmaxf(0.0f,1.0f-latitude*1.7f);
  float angle=fabsf(longitude-0.19f);
  angle=fminf(angle,1.0f-angle);
  angle/=0.047f;
  float vertical=(latitude-0.38f)/0.11f;
  float lamp=5.0f*expf(-(angle*angle+vertical*vertical));
  size_t at=((size_t)y*DM1_MODERN_ATRIUM_WIDTH+x)*3;
  pixels[at]=0.13f+0.20f*sky+lamp;
  pixels[at+1]=0.12f+0.26f*sky+lamp*0.72f;
  pixels[at+2]=0.11f+0.39f*sky+lamp*0.38f;
 }
 *environment=(Dm1ModernEnvironment){pixels,DM1_MODERN_ATRIUM_WIDTH,
     DM1_MODERN_ATRIUM_HEIGHT,DM1_MODERN_ATRIUM_WIDTH*3};
 return 1;
}

static int line(const unsigned char *data,size_t size,size_t *at,char *out,size_t cap){
 size_t n=0;
 while(*at<size && data[*at]!='\n'){
  if(n+1>=cap||data[*at]=='\r'||data[*at]==0)return 0;
  out[n++]=(char)data[(*at)++];
 }
 if(*at>=size)return 0;
 (*at)++;out[n]=0;return 1;
}

int dm1_modern_hdri_load(Dm1ModernHdri *owner,const Dm1ModernHdriAdmission *a){
 FILE *f=NULL;unsigned char *data=NULL;float *pixels=NULL;
 long length;size_t at=0,n,i;uint64_t hash=UINT64_C(14695981039346656037);
 char header[64];int width,height,ok=0;
 if(!owner||!a||!a->explicitOptIn||a->provenance!=DM1_MODERN_HDRI_PROVENANCE_AUTHORED_SYNTHETIC||
    !a->path||!a->path[0]||!a->expectedFnv1a64||sizeof(float)!=4||
    a->width<2||a->width>HDRI_MAX_WIDTH||a->height<1||a->height>HDRI_MAX_HEIGHT||
    a->width!=2*a->height)return 0;
 f=fopen(a->path,"rb");if(!f)goto done;
 if(fseek(f,0,SEEK_END)|| (length=ftell(f))<0||length>HDRI_MAX_BYTES||
    fseek(f,0,SEEK_SET))goto done;
 data=(unsigned char *)malloc((size_t)length);if(!data)goto done;
 if(fread(data,1,(size_t)length,f)!=(size_t)length)goto done;
 for(i=0;i<(size_t)length;i++){hash^=data[i];hash*=UINT64_C(1099511628211);}
 if(hash!=a->expectedFnv1a64)goto done;
 if(!line(data,(size_t)length,&at,header,sizeof(header))||strcmp(header,"PF")||
    !line(data,(size_t)length,&at,header,sizeof(header)))goto done;
 {char tail; if(sscanf(header,"%d %d%c",&width,&height,&tail)!=2||
    width!=a->width||height!=a->height)goto done;}
 if(!line(data,(size_t)length,&at,header,sizeof(header))||strcmp(header,"-1.0"))goto done;
 n=(size_t)width*height*3;
 if((size_t)length-at!=n*4)goto done;
 pixels=(float *)malloc(n*sizeof(float));if(!pixels)goto done;
 for(i=0;i<n;i++){
  size_t offset=at+i*4;uint32_t bits=(uint32_t)data[offset]|
      ((uint32_t)data[offset+1]<<8)|((uint32_t)data[offset+2]<<16)|
      ((uint32_t)data[offset+3]<<24);
  float value;size_t row=i/((size_t)width*3),column=i%((size_t)width*3);
  memcpy(&value,&bits,4);
  if(!isfinite(value)||value<0.0f||value>64.0f)goto done;
  pixels[((size_t)(height-1)-row)*width*3+column]=value;
 }
 free(owner->linearRgb);owner->linearRgb=pixels;owner->width=width;owner->height=height;
 pixels=NULL;ok=1;
done:
 free(pixels);free(data);if(f)fclose(f);return ok;
}
int dm1_modern_hdri_bind(Dm1ModernScene *scene,const Dm1ModernHdri *owner){
 if(!scene||!owner||!owner->linearRgb||owner->width<2||owner->height<1)return 0;
 scene->environment=(Dm1ModernEnvironment){owner->linearRgb,owner->width,owner->height,owner->width*3};
 return 1;
}
void dm1_modern_hdri_destroy(Dm1ModernHdri *owner){
 if(!owner)return;
 free(owner->linearRgb);
 memset(owner,0,sizeof(*owner));
}
