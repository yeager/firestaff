#include "csb_v22_wall_ornament_world.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int depths[15]={3,3,3,3,3,3,3,2,2,2,2,2,1,1,1};
static const int lanes[15]={-2,2,-1,1,-1,0,1,-1,1,-1,0,1,-1,1,0};
static const CSB_V22_WallOrnamentFace faces[15]={
    CSB_V22_WALL_ORNAMENT_RIGHT,CSB_V22_WALL_ORNAMENT_LEFT,
    CSB_V22_WALL_ORNAMENT_RIGHT,CSB_V22_WALL_ORNAMENT_LEFT,
    CSB_V22_WALL_ORNAMENT_FRONT,CSB_V22_WALL_ORNAMENT_FRONT,CSB_V22_WALL_ORNAMENT_FRONT,
    CSB_V22_WALL_ORNAMENT_RIGHT,CSB_V22_WALL_ORNAMENT_LEFT,
    CSB_V22_WALL_ORNAMENT_FRONT,CSB_V22_WALL_ORNAMENT_FRONT,CSB_V22_WALL_ORNAMENT_FRONT,
    CSB_V22_WALL_ORNAMENT_RIGHT,CSB_V22_WALL_ORNAMENT_LEFT,CSB_V22_WALL_ORNAMENT_FRONT
};

static int compare(const uint8_t *layout, size_t size, int set, int slot,
                   int width, int height, int cap, int *native_count)
{
    CSB_V22_WideCell cell={depths[slot],lanes[slot],0,0,0};
    CSB_V22_WallOrnamentWorld world, extra;
    float p[16];
    int sx,sy,scalex,scaley,x,y;
    if (!csb_v22_wall_ornament_world_build(layout,size,set,&cell,faces[slot],
            width,height,cap,&world) ||
        !csb_v22_source_projection(224,136,p) ||
        world.source_slot!=slot || world.zone_index!=1004+set*15+slot ||
        world.mirror!=(slot==1 || slot==3 || slot==8 || slot==13)) return 0;
    int visible=csb_v1_fmtowns_media720_wall_ornament_geometry(
        layout,size,set,slot,width,height,cap,&sx,&sy,&scalex,&scaley,&x,&y);
    if (visible) {
        int full_height=(height*scaley+(scaley>>1))>>5;
        if (world.width!=((width*scalex+(scalex>>1))>>5) ||
            world.height!=(cap && cap<full_height ? cap : full_height) ||
            world.uv[2][1]!=(float)world.height/full_height) return 0;
        ++*native_count;
    }
    for (int i=0; i<4; ++i) {
        double wx=world.position[i][0],wy=world.position[i][1],wz=world.position[i][2];
        double w=p[11]*wz+p[15];
        if (w<=0 || fabs(w-world.q[i])>0.00002 ||
            world.uv[i][0]!=(float)(world.mirror ? !(i==1 || i==2) : (i==1 || i==2)))
            return 0;
        if (faces[slot]==CSB_V22_WALL_ORNAMENT_FRONT) {
            if (fabs(wz-(-depths[slot]+0.5))>0.00001 || world.normal[2]!=1) return 0;
        } else {
            double plane=lanes[slot]+(faces[slot]==CSB_V22_WALL_ORNAMENT_RIGHT ? 0.5 : -0.5);
            if (fabs(wx-plane)>0.00001) return 0;
        }
        if (visible) {
            double px=(p[0]*wx+p[12])/w, py=(p[5]*wy+p[9]*wz+p[13])/w;
            if (fabs((px+1)*112-(x+((i==1 || i==2) ? world.width : 0)))>0.003 ||
                fabs((1-py)*68-(y+(i>=2 ? world.height : 0)))>0.003) return 0;
        }
    }
    int side=lanes[slot];
    if ((depths[slot]==3 && (slot==0 || slot==1 || slot==4 || slot==6)) ||
        (depths[slot]<=2 && side!=0) || slot==14) {
        int far_side=side<0 ? -7 : 7;
        cell.lateral=far_side;
        if (!csb_v22_wall_ornament_world_build(layout,size,set,&cell,faces[slot],
                width,height,cap,&extra) || extra.source_slot!=slot) return 0;
        for (int i=0; i<4; ++i) {
            if (fabs(extra.position[i][0]-world.position[i][0]-(far_side-side))>0.0001 ||
                extra.position[i][1]!=world.position[i][1] ||
                extra.position[i][2]!=world.position[i][2] || extra.q[i]!=world.q[i]) return 0;
        }
    }
    return 1;
}

static void put16(uint8_t *p, int v)
{
    p[0]=(uint8_t)v; p[1]=(uint8_t)((unsigned)v>>8);
}

static int local(void)
{
    uint8_t layout[8+15*8]={0};
    CSB_V22_WallOrnamentWorld out,saved;
    CSB_V22_WideCell cell={1,0,0,0,0};
    int count=0;
    put16(layout,0xfc0d); put16(layout+2,1);
    put16(layout+4,1004); put16(layout+6,1018);
    for (int slot=0; slot<15; ++slot) {
        uint8_t *r=layout+8+slot*8;
        put16(r,0); put16(r+2,4);
        put16(r+4,112+lanes[slot]*30); put16(r+6,68);
    }
    for (int slot=0; slot<15; ++slot)
        if (!compare(layout,sizeof(layout),0,slot,24,32,8,&count)) return 0;
    if (!count) return 0;
    memset(&out,0x5a,sizeof(out)); saved=out;
    if (csb_v22_wall_ornament_world_build(layout,7,0,&cell,
            CSB_V22_WALL_ORNAMENT_FRONT,24,32,0,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    if (csb_v22_wall_ornament_world_build(layout,sizeof(layout),0,&cell,
            CSB_V22_WALL_ORNAMENT_RIGHT,24,32,0,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    return 1;
}

static int original(const char *path)
{
    static uint8_t layout[65536],pixels[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics;
    FILE *f=fopen(path,"rb");
    long n;
    int native_count=0, checks=0, result=1;
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) {
        fclose(f); return 1;
    }
    if (fread(graphics,1,(size_t)n,f)!=(size_t)n) { fclose(f); free(graphics); return 1; }
    fclose(f);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) goto done;
    size_t size=receipt.stream_byte_count;
    for (int set=0; set<=8; ++set) for (int slot=0; slot<15; ++slot)
        for (int global=0; global<60; ++global) {
            /* F0174 M615 + global*2; front uses the adjacent graphic. */
            int graphic=259+2*global+(faces[slot]==CSB_V22_WALL_ORNAMENT_FRONT);
            if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)n,
                    (uint16_t)graphic,pixels,sizeof(pixels),&receipt) ||
                !receipt.width || !receipt.height ||
                !compare(layout,size,set,slot,receipt.width,receipt.height,0,&native_count)) {
                fprintf(stderr,"Wall comparison failed set=%d slot=%d graphic=%d size=%dx%d\n",
                    set,slot,graphic,receipt.width,receipt.height);
                goto done;
            }
            ++checks;
        }
    printf("F31 wall ornament quads: %d checks, %d native-visible comparisons\n",
        checks,native_count);
    if (native_count>0) result=0;
done:
    free(graphics); return result;
}

int main(int argc, char **argv)
{
    if (!local()) { fputs("Wall world synthetic test failed\n",stderr); return 1; }
    if (argc==2 && !strcmp(argv[1],"--local")) return 0;
    if (argc!=2) return 1;
    return original(argv[1]);
}
