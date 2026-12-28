#include "csb_v22_corbum.h"
#include "csb_v1_fmtowns_graphics_dat.h"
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

/* Project onto the native pixel centres and identify the visible material.
 * G573 uses index 10 for transparency and 4 for the detached sparks. */
static int projected_band(const float *v, int n, int column, int row)
{
    float x=(column-7.5f)*0.9f/82, z=(row-7)*0.9f/82;
    float height=0;
    int band=-1;
    for (int i=0;i<n;i+=3) {
        const float *a=v+i*8, *b=a+8, *c=b+8;
        float p=b[0]-a[0], q=b[2]-a[2], r=c[0]-a[0], s=c[2]-a[2];
        float det=p*s-q*r;
        if (fabsf(det)<1e-12f) continue;
        float u=((x-a[0])*s-(z-a[2])*r)/det;
        float w=((z-a[2])*p-(x-a[0])*q)/det;
        if (u<0 || w<0 || u+w>1) continue;
        float h=a[1]+u*(b[1]-a[1])+w*(c[1]-a[1]);
        if (h>height) {
            height=h;
            band=(int)(8*a[3]);
        }
    }
    return band;
}

int main(int argc,char **argv)
{
    enum { VERTICES=2160, DISTANT_VERTICES=1440 };
    float vertices[VERTICES*8], again[VERTICES*8];
    uint8_t palette[16][3], color[128*64*4], detail[128*64*4];
    const int indices[]={8,11,5,0,4};
    int projection[240];
    for (int distant=0;distant<=1;++distant) {
        int (*build)(float *,size_t,int *)=
            distant ? csb_v22_distant_corbum_build : csb_v22_corbum_build;
        int expected=distant ? DISTANT_VERTICES : VERTICES;
        int n=0,m=0;
        unsigned bands=0;
        CHECK(!build(vertices,expected*8-1,&n));
        CHECK(build(vertices,expected*8,&n) && n==expected);
        CHECK(build(again,VERTICES*8,&m) && m==n &&
              !memcmp(vertices,again,(size_t)n*8*sizeof(float)));
        for (int i=0;i<n;++i) {
            const float *v=vertices+i*8;
            float length=v[5]*v[5]+v[6]*v[6]+v[7]*v[7];
            for (int c=0;c<8;++c) CHECK(isfinite(v[c]));
            CHECK(fabsf(length-1.0f)<0.0001f && v[1]>0 && v[1]<0.073f);
            CHECK(v[3]>0 && v[3]<1 && v[4]==0.5f);
            bands|=1u<<(unsigned)(v[3]*8);
        }
        CHECK(bands==31);
        /* F31 G573, including the black crust and the detached sparks. */
        static const int expected_samples[]={39,32,22,6,15};
        int samples[5]={0};
        for (int i=0;i<240;++i) {
            int band=projected_band(vertices,n,i%16,i/16);
            CHECK(band>=-1 && band<=4);
            if (band>=0) ++samples[band];
            if (distant) CHECK(projection[i]==band);
            else projection[i]=band;
        }
        for (int i=0;i<5;++i) CHECK(samples[i]==expected_samples[i]);
    }
    CHECK(csb_v1_viewport_f0115_first_object_native_graphic_pc34(10,47)==573);
    CHECK(csb_v1_viewport_f0115_first_object_native_graphic_pc34(10,51)==573);
    CHECK(csb_v1_viewport_f0115_first_object_native_graphic_pc34(10,46)==572);
    for (int i=0;i<16;++i) for (int c=0;c<3;++c) palette[i][c]=(uint8_t)(4*i+c);
    CHECK(!csb_v22_corbum_textures(palette,color,detail,sizeof(color)-1));
    CHECK(!csb_v22_corbum_textures(palette,color,color,sizeof(color)));
    CHECK(csb_v22_corbum_textures(palette,color,detail,sizeof(color)));
    for (int i=0;i<5;++i) {
        for (int c=0;c<3;++c)
            CHECK(color[i*64+c]==(uint8_t)(palette[indices[i]][c]*255.0f/63+0.5f));
        CHECK(color[i*64+3]==255 && detail[i*64+2]==255);
    }
    CHECK(detail[4*64+3]<detail[3] && detail[3]<detail[2*64+3]);
    palette[11][0]=64;
    CHECK(!csb_v22_corbum_textures(palette,color,detail,sizeof(color)));
    if (argc==2) {
        size_t size=0;
        uint8_t *graphics=read_file(argv[1],&size);
        uint8_t pixels[16*15];
        CSB_V1_FmtownsItemDecodeReceipt receipt={0};
        if (!graphics) return 77;
        int ok=csb_v1_fmtowns_graphics_decode_item(graphics,size,573,pixels,
                                                  sizeof(pixels),&receipt);
        free(graphics);
        CHECK(ok && receipt.width==16 && receipt.height==15 && receipt.pixel_count==240);
        CHECK(receipt.pixel_fnv1a==0x42ece3cbu);
        for (int i=0;i<240;++i) {
            int band=projection[i];
            CHECK((band<0 ? 10 : indices[band])==pixels[i]);
        }
        printf("F31 G573 Corbum and Zokathra: 240 contour and palette samples matched\n");
    } else puts("Corbum geometry, source mapping and material checks passed");
    return 0;
}
