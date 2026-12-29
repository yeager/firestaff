/* Compare the CSB Water Elemental's projected currents with F31 G651/652.
 * The palette encodes ink IDs for measurement, independent of map lighting. */
#include "csb_v22_creature_motion.h"
#include "csb_v22_shared_creature.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int compare(const uint8_t *graphics, size_t bytes, int attack, int peak)
{
    const int width=attack ? 85 : 95, height=attack ? 80 : 26;
    const int item=attack ? 652 : 651;
    const float unit=0.9f/82;
    uint8_t indexed[111*93], palette[16][3]={{0}};
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    size_t capacity=CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8u;
    float *vertices=malloc(capacity*sizeof(float));
    uint8_t *atlas=malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    int count=0, overlap=0, combined=0, gold=0, navy=0, blue=0, white=0, dark=0;
    unsigned source_colors=0, mesh_colors=0;
    int ok=0;
    for(int i=0;i<16;++i) palette[i][0]=(uint8_t)(4*i);
    if(!vertices || !atlas ||
       !csb_v1_fmtowns_graphics_decode_item(graphics,bytes,item,indexed,sizeof(indexed),&receipt) ||
       receipt.width!=width || receipt.height!=height ||
       !csb_v22_shared_creature_build(20,2,attack,vertices,capacity,&count) ||
       !csb_v22_shared_creature_texture(20,(const uint8_t (*)[3])palette,
                                       atlas,CSB_V22_SHARED_TEXTURE_BYTES)) goto done;
    if(peak && csb_v22_creature_motion(vertices,count,(float[3]){0},20,2,
                                      attack ? 2 : 1,1,peak*(attack ? 8 : 4))!=1) goto done;
    for(int y=0;y<height;++y) for(int x=0;x<width;++x) {
        float sx=(x+0.5f-width*0.5f)*(attack ? unit : 0.98f/width);
        float sy=(height-y-0.5f)*unit, nearest=-INFINITY;
        int source=indexed[y*width+x], projected=4;
        if(source>15) goto done;
        for(int i=0;i<count;i+=3) {
            const float *a=vertices+8*i, *b=a+8, *c=b+8;
            float bx=b[0]-a[0], by=b[1]-a[1], cx=c[0]-a[0], cy=c[1]-a[1];
            float dx=sx-a[0], dy=sy-a[1], det=bx*cy-by*cx;
            if(det<=0) continue;
            float u=(dx*cy-dy*cx)/det, v=(bx*dy-by*dx)/det;
            if(u<0 || v<0 || u+v>1) continue;
            float z=a[2]+u*(b[2]-a[2])+v*(c[2]-a[2]);
            if(z<=nearest) continue;
            int tx=(int)(576*(a[3]+u*(b[3]-a[3])+v*(c[3]-a[3])));
            int ty=(int)(384*(a[4]+u*(b[4]-a[4])+v*(c[4]-a[4])));
            if(tx<0 || tx>=576 || ty<0 || ty>=384) goto done;
            projected=atlas[(ty*576+tx)*4]/16;
            nearest=z;
        }
        source_colors|=1u<<source;
        mesh_colors|=1u<<projected;
        overlap+=projected!=4 && source!=4;
        combined+=projected!=4 || source!=4;
        gold+=projected==9 && source==9;
        navy+=projected==10 && source==10;
        blue+=projected==14 && source==14;
        white+=projected==15;
        dark+=projected==0 && source==0;
    }
    printf("G%d quarter=%d overlap=%d/%d currents=%d/%d blue=%d white=%d\n",
           item,peak,overlap,combined,gold,navy,blue,white);
    ok=mesh_colors==source_colors && 100*overlap>=(attack ? 78 : 81)*combined &&
       gold>=(attack ? 350 : 120) && navy>=(attack ? 420 : 150) &&
       blue>=(attack ? 250 : 95) && white>=45 && white<=140 && (!attack || dark>=7);
done:
    free(atlas);
    free(vertices);
    return ok;
}

int main(int argc, char **argv)
{
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");
    if(!f) return 77;
    if(fseek(f,0,SEEK_END)) {fclose(f); return 1;}
    long n=ftell(f);
    if(n<=0 || n>16*1024*1024 || fseek(f,0,SEEK_SET)) {fclose(f); return 1;}
    uint8_t *bytes=malloc((size_t)n);
    if(!bytes || fread(bytes,1,(size_t)n,f)!=(size_t)n) {
        free(bytes); fclose(f); return 1;
    }
    fclose(f);
    int ok=1;
    for(int attack=0;attack<=1;++attack) {
        ok &= compare(bytes,(size_t)n,attack,0);
        ok &= compare(bytes,(size_t)n,attack,1);
        ok &= compare(bytes,(size_t)n,attack,3);
    }
    free(bytes);
    return !ok;
}
