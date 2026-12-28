#include "csb_v22_wide_alcove.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_viewport_pc34_compat.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int test_layout(const uint8_t *layout, size_t size, const uint8_t *graphics,
                       size_t graphics_size)
{
    static const int slots[3][3]={{14,14,14},{9,10,11},{4,5,6}};
    uint8_t pixels[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    for (int depth=1;depth<=3;++depth) for (int side=-1;side<=1;++side)
        for (int dir=0;dir<4;++dir) for (int type=5;type<=10;++type) {
            CSB_V22_WideCell cell={depth,side,10+side,10-depth,0};
            CSB_V22_SceneThing thing={0};
            CSB_V22_WideAlcoveObject result, saved;
            CSB_V1_F0115AlcovePlan plan;
            int slot=slots[depth-1][side+1];
            int native;
            thing.type=type; thing.object_subtype=0; thing.cell=(dir+2)&3;
            thing.map_x=cell.map_x; thing.map_y=cell.map_y;
            thing.depth=depth; thing.lateral=side;
            native=csb_v1_viewport_f0115_first_object_native_graphic_pc34(type,0);
            if (!csb_v1_viewport_f0115_alcove_plan_pc34(native,slot,dir,0,&plan) ||
                !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,plan.graphic,
                    pixels,sizeof(pixels),&receipt) ||
                !csb_v22_wide_alcove_object_build(layout,size,&cell,&thing,dir,slot,
                    0,receipt.width,receipt.height,&result) ||
                result.graphic!=plan.graphic ||
                result.mirror!=plan.mirror || result.world.source_slot!=slot) return 0;
            int x,y,scale=depth==1?27:depth==2?18:12;
            static const int shifts[16][2]={{2,5},{0,6},{5,7},{3,0},{7,1},{1,2},{6,3},{3,3},
                {5,5},{2,6},{7,7},{1,0},{3,1},{6,2},{1,3},{5,3}};
            static const int sets[3][8]={{0,1,2,3,0,-3,-2,-1},
                {0,1,1,2,0,-2,-1,-1},{0,1,1,1,0,-1,-1,-1}};
            /* G2029 source rows for D3L/C/R, D2L/C/R and D1C. */
            static const int rows[7]={1,0,2,4,3,5,6};
            int row=slot<=6 ? slot-4 : slot<=11 ? slot-9+3 : 6;
            if (plan.zone<2548 || (plan.zone-2548)%7!=rows[row]) return 0;
            if (result.zone!=plan.zone ||
                result.width!=((receipt.width*scale+(scale>>1))>>5) ||
                result.height!=((receipt.height*scale+(scale>>1))>>5) ||
                !csb_v1_media720_f0635_object_origin(layout,size,plan.zone,result.width,
                    result.height,sets[depth-1][shifts[plan.shift_index][0]],
                    sets[depth-1][shifts[plan.shift_index][1]],&x,&y)) return 0;
            for (int v=0;v<4;++v) {
                int right=v==1||v==2, bottom=v>=2;
                double nx=2.0*(x+(right?result.width:0))/224.0-1;
                double ny=1-2.0*(y+(bottom?result.height:0))/136.0;
                double w=result.world.q[v];
                double lane=depth==1?0:side;
                double projected_x=(result.world.position[v][0]-side+lane)*(160.0/224.0)/w;
                double projected_y=CSB_V22_PROJECTION_HORIZON +
                    (result.world.position[v][1]-CSB_V22_PROJECTION_EYE_Y)*(111.0/136.0)/w;
                if (fabs(result.world.position[v][2]-(0.5-depth))>1e-5 ||
                    fabs(projected_x-nx)>1e-5 || fabs(projected_y-ny)>1e-5 ||
                    result.world.uv[v][0]!=(float)(plan.mirror?!right:right)) return 0;
            }
            saved=result; thing.cell^=1;
            if (csb_v22_wide_alcove_object_build(layout,size,&cell,&thing,dir,slot,
                    0,receipt.width,receipt.height,&result) ||
                memcmp(&saved,&result,sizeof(result))) return 0;
        }
    return 1;
}

int main(int argc,char **argv)
{
    static uint8_t layout[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL;
    FILE *f;
    long n;
    int ok;
    if (argc!=2) return 1;
    f=fopen(argv[1],"rb"); if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) { fclose(f); return 1; }
    if (fread(graphics,1,(size_t)n,f)!=(size_t)n) { fclose(f); free(graphics); return 1; }
    fclose(f);
    ok=csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,696,layout,
        sizeof(layout),&receipt) && receipt.valid &&
        test_layout(layout,receipt.stream_byte_count,graphics,(size_t)n);
    free(graphics);
    if (!ok) { fputs("F31 alcove placement failed\n",stderr); return 1; }
    puts("F31 alcove placement: all source slots, headings and object classes verified");
    return 0;
}
