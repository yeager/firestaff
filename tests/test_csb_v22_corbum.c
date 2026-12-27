#include "csb_v22_corbum.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v1_viewport_pc34_compat.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Corbum check failed at %d: %s\n",__LINE__,#x); return 1; } } while (0)

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb"); long n; unsigned char *p;
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>32*1024*1024 ||
        fseek(f,0,SEEK_SET) || !(p=malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}

int main(int argc,char **argv)
{
    float vertices[192*8], again[192*8];
    uint8_t palette[256][3]={{0}}, color[128*64*4], detail[128*64*4];
    int n=0,m=0;
    CHECK(!csb_v22_corbum_build(vertices,191*8,&n));
    CHECK(csb_v22_corbum_build(vertices,192*8,&n) && n==192);
    CHECK(csb_v22_corbum_build(again,192*8,&m) && m==n &&
          !memcmp(vertices,again,sizeof(vertices)));
    for (int i=0;i<n;++i) {
        const float *v=vertices+i*8;
        float length=v[5]*v[5]+v[6]*v[6]+v[7]*v[7];
        CHECK(isfinite(length) && fabsf(length-1.0f)<0.0001f &&
              v[1]>=-0.00001f && v[1]<=0.05201f);
    }
    CHECK(csb_v1_viewport_f0115_first_object_native_graphic_pc34(10,46)==572);
    palette[11][0]=63; palette[11][1]=45;
    CHECK(!csb_v22_corbum_textures(palette,color,detail,sizeof(color)-1));
    CHECK(csb_v22_corbum_textures(palette,color,detail,sizeof(color)));
    CHECK(color[0]==255 && color[1]==182 && color[2]==0 && color[3]==255 &&
          detail[2]==255 && detail[3]==65);
    if (argc==2) {
        size_t size=0; uint8_t *graphics=read_file(argv[1],&size);
        uint8_t pixels[256]; CSB_V1_FmtownsItemDecodeReceipt receipt={0};
        int yellow=0,highlight=0;
        if (!graphics) return 77;
        CHECK(csb_v1_fmtowns_graphics_decode_item(graphics,size,572,pixels,
              sizeof(pixels),&receipt) && receipt.width==16 && receipt.height==7);
        for (size_t i=0;i<receipt.pixel_count;++i) {
            yellow+=pixels[i]==11; highlight+=pixels[i]==15;
        }
        free(graphics);
        CHECK(yellow>0 && highlight>0);
        printf("F31 G572 Corbum: %d yellow and %d highlight pixels, %d mesh vertices\n",
               yellow,highlight,n);
    } else puts("Corbum geometry, source mapping and material checks passed");
    return 0;
}
