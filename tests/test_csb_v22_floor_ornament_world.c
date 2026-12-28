#include "csb_v22_floor_ornament_world.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put16(uint8_t *p, int v)
{
    p[0]=(uint8_t)v; p[1]=(uint8_t)((unsigned)v>>8);
}

static int projected(const CSB_V22_FloorOrnamentWorld *world, int x, int y,
                     int width, int height)
{
    float p[16];
    if (!csb_v22_source_projection(224,136,p)) return 0;
    for (int i=0; i<4; ++i) {
        double wx=world->position[i][0], wy=world->position[i][1];
        double wz=world->position[i][2];
        double w=p[11]*wz+p[15];
        double px=(p[0]*wx+p[12])/w;
        double py=(p[5]*wy+p[9]*wz+p[13])/w;
        double expected_x=x+((i==1 || i==2) ? width : 0);
        double expected_y=y+(i>=2 ? height : 0);
        if (wy!=0 || w<=0 || fabs(world->q[i]-w)>0.00001 ||
            fabs((px+1)*112-expected_x)>0.002 ||
            fabs((1-py)*68-expected_y)>0.002) return 0;
    }
    /* A projected triangle's interior retains source-screen UV when
     * homogeneous coordinates are interpolated and divided by Q. */
    const double weights[3]={0.2,0.3,0.5};
    for (int axis=0; axis<2; ++axis) {
        double numerator=0, denominator=0, expected=0;
        for (int i=0; i<3; ++i) {
            double w=p[11]*world->position[i][2]+p[15];
            numerator+=weights[i]*world->uv[i][axis]*world->q[i]/w;
            denominator+=weights[i]*world->q[i]/w;
            expected+=weights[i]*world->uv[i][axis];
        }
        if (fabs(numerator/denominator-expected)>0.00001) return 0;
    }
    return 1;
}

static int check_slot(const uint8_t *layout, size_t size, int slot,
                      int graphic, int depth, int side, int width, int height,
                      int *native_count)
{
    static const int canonical_side[11]={-2,2,-1,0,1,-1,0,1,-1,0,1};
    CSB_V22_WideFloorOrnament o={1,1,graphic,1500+slot,slot,slot==1};
    CSB_V22_WideCell c={depth,canonical_side[slot],0,0,0};
    CSB_V22_FloorOrnamentWorld world, extended;
    int x,y,extra_side=canonical_side[slot];
    if (!csb_v22_floor_ornament_world_build(layout,size,&o,&c,width,height,&world))
        return 0;
    if (csb_v1_fmtowns_media720_floor_ornament_layout_origin(
            layout,size,graphic,1500+slot,width,height,&x,&y)) {
        if (!projected(&world,x,y,width,height)) return 0;
        ++*native_count;
    }
    for (int i=0; i<4; ++i) {
        if (world.uv[i][0] != (float)(o.mirror ? !(i==1 || i==2) : (i==1 || i==2)) ||
            world.uv[i][1] != (float)(i>=2)) return 0;
    }
    if (side == canonical_side[slot]) return 1;
    c.lateral=side;
    if (!csb_v22_floor_ornament_world_build(layout,size,&o,&c,width,height,&extended))
        return 0;
    for (int i=0; i<4; ++i)
        if (fabs(extended.position[i][0]-world.position[i][0]-(side-extra_side))>0.0001 ||
            extended.position[i][1]!=world.position[i][1] ||
            extended.position[i][2]!=world.position[i][2] ||
            extended.q[i]!=world.q[i]) return 0;
    return 1;
}

static int local(void)
{
    uint8_t layout[8+11*8]={0};
    CSB_V22_WideFloorOrnament o={1,1,385,1500,0,0};
    CSB_V22_WideCell c={3,-2,0,0,0};
    CSB_V22_FloorOrnamentWorld out, saved;
    int native_count=0;
    put16(layout,0xfc0d); put16(layout+2,1);
    put16(layout+4,1500); put16(layout+6,1510);
    for (int i=0; i<11; ++i) {
        uint8_t *r=layout+8+i*8;
        put16(r,i%9); put16(r+2,4); put16(r+4,112); put16(r+6,90);
    }
    for (int i=0; i<11; ++i) {
        static const int depths[11]={3,3,3,3,3,2,2,2,1,1,1};
        static const int sides[11]={-2,2,-1,0,1,-1,0,1,-1,0,1};
        if (!check_slot(layout,sizeof(layout),i,
                385+csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(i),
                depths[i],sides[i],16,8,&native_count))
            return 0;
    }
    if (!check_slot(layout,sizeof(layout),0,385,3,-8,16,8,&native_count) ||
        !check_slot(layout,sizeof(layout),1,385,3,8,16,8,&native_count) ||
        !check_slot(layout,sizeof(layout),8,389,1,-5,16,8,&native_count) ||
        native_count != 14) return 0;
    memset(&out,0x5a,sizeof(out)); saved=out;
    if (csb_v22_floor_ornament_world_build(layout,7,&o,&c,16,8,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    c.lateral=1;
    if (csb_v22_floor_ornament_world_build(layout,sizeof(layout),&o,&c,16,8,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    c.lateral=-2; put16(layout+8+6,0); /* Above the horizon. */
    if (csb_v22_floor_ornament_world_build(layout,sizeof(layout),&o,&c,16,8,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    return 1;
}

static int original(const char *path)
{
    static uint8_t layout[65536], pixels[65536];
    static const int depths[11]={3,3,3,3,3,2,2,2,1,1,1};
    static const int sides[11]={-2,2,-1,0,1,-1,0,1,-1,0,1};
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics;
    FILE *f=fopen(path,"rb");
    long size;
    int native_count=0, result=1;
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (size=ftell(f))<=0 || size>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)size))) {
        fclose(f); return 1;
    }
    if (fread(graphics,1,(size_t)size,f)!=(size_t)size) {
        fclose(f); free(graphics); return 1;
    }
    fclose(f);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)size,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) goto done;
    size_t layout_size=receipt.stream_byte_count;
    for (int slot=0; slot<11; ++slot) for (int global=0; global<9; ++global) {
        int offset=csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(slot);
        int graphic=385+global*6+offset;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)size,
                (uint16_t)graphic,pixels,sizeof(pixels),&receipt) ||
            !receipt.width || !receipt.height ||
            !check_slot(layout,layout_size,slot,graphic,depths[slot],sides[slot],
                receipt.width,receipt.height,&native_count)) goto done;
        int extra=depths[slot]==3 && slot!=0 && slot!=1 ? 0 :
            sides[slot] < 0 ? -8 : sides[slot] > 0 ? 8 : 0;
        if (extra && !check_slot(layout,layout_size,slot,graphic,depths[slot],extra,
                receipt.width,receipt.height,&native_count)) goto done;
    }
    printf("F31 C696 floor quads: %d native-visible comparisons\n",native_count);
    if (native_count>0) result=0;
done:
    free(graphics); return result;
}

int main(int argc, char **argv)
{
    if (!local()) { fputs("Floor world synthetic test failed\n",stderr); return 1; }
    if (argc==2 && !strcmp(argv[1],"--local")) return 0;
    if (argc!=2) return 1;
    return original(argv[1]);
}
