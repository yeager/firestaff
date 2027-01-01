#include "csb_v22_wide_teleporter.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int local(void)
{
    CSB_V22_WideCells cells={0};
    CSB_V22_WideTeleporters result,saved;
    cells.count=6;
    cells.cells[0]=(CSB_V22_WideCell){0,0,0,0,0xac};
    cells.cells[1]=(CSB_V22_WideCell){2,-2,0,0,0xac};
    cells.cells[2]=(CSB_V22_WideCell){1,0,0,0,0xa4};
    cells.cells[3]=(CSB_V22_WideCell){3,1,0,0,0xa8};
    cells.cells[4]=(CSB_V22_WideCell){4,0,0,0,0xac};
    cells.cells[5]=(CSB_V22_WideCell){3,0,0,0,0xac};
    if (!csb_v22_wide_teleporters_build(&cells,&result) || result.count!=3 ||
        result.fields[0].position[0][2]!=-3 ||
        result.fields[1].position[0][0]!=-2.5f ||
        result.fields[2].position[0][2]!=0) return 0;
    /* Beside the party the field covers the side and the front of its square
     * (C703 and C705). */
    cells.cells[2]=(CSB_V22_WideCell){0,-1,0,0,0xac};
    CSB_V22_WideThings things={0};
    if (!csb_v22_wide_fields_build(&cells,&things,0,&result) || result.count!=5) return 0;
    int beside=0;
    for (int i=0;i<result.count;++i) {
        const float (*q)[3]=(const float (*)[3])result.fields[i].position;
        if (q[0][0]==-.5f && q[1][0]==-.5f && q[0][2]==.5f && q[1][2]==-.5f) beside|=1;
        if (q[0][0]==-1.5f && q[1][0]==-.5f && q[0][2]==.5f && q[1][2]==.5f) beside|=2;
    }
    if (beside!=3) return 0;
    cells.cells[2]=(CSB_V22_WideCell){1,0,0,0,0xa4};
    things.count=2;
    things.items[0].type=things.items[1].type=15;
    things.items[0].explosion_type=things.items[1].explosion_type=50;
    things.cell_indices[0]=things.cell_indices[1]=0;
    if (!csb_v22_wide_fields_build(&cells,&things,0,&result) || result.count!=4 ||
        result.fields[2].fluxcage!=1 || result.fields[3].fluxcage!=0 ||
        !csb_v22_wide_fields_build(&cells,&things,1,&result) || result.count!=3)
        return 0;
    things.items[0].map_x=1;
    if (csb_v22_wide_fields_build(&cells,&things,0,&result)) return 0;
    things.items[0].map_x=0;
    cells.cells[0].raw_square=0;
    if (csb_v22_wide_fields_build(&cells,&things,0,&result)) return 0;
    cells.cells[0].raw_square=0xac;
    if (!csb_v22_wide_teleporters_build(&cells,&result)) return 0;
    saved=result;
    cells.cells[5]=cells.cells[0];
    if (csb_v22_wide_teleporters_build(&cells,&result) ||
        memcmp(&saved,&result,sizeof(result))) return 0;
    cells.cells[5]=(CSB_V22_WideCell){5,0,0,0,0xac};
    return !csb_v22_wide_teleporters_build(&cells,&result) &&
        !memcmp(&saved,&result,sizeof(result));
}

static int original(const char *path)
{
    FILE *f=fopen(path,"rb");
    long size;
    uint8_t *graphics,indices[1024],rgba[CSB_V22_TELEPORTER_RGBA_BYTES];
    uint8_t palette[16][3];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int transparent=0,opaque=0,result=1;
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (size=ftell(f))<=0 || size>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)size))) {
        fclose(f); return 1;
    }
    if (fread(graphics,1,(size_t)size,f)!=(size_t)size) {
        fclose(f); free(graphics); return 1;
    }
    fclose(f);
    for (int i=0;i<16;++i) for (int c=0;c<3;++c) palette[i][c]=(uint8_t)(i*4+c);
    for (int graphic=76;graphic<=77;++graphic) {
        transparent=opaque=0;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)size,(uint16_t)graphic,
                indices,sizeof(indices),&receipt) ||
            !(graphic==76 ? csb_v22_teleporter_texture(graphics,(size_t)size,palette,rgba) :
                            csb_v22_fluxcage_texture(graphics,(size_t)size,palette,rgba))) goto done;
        for (int i=0;i<1024;++i) {
            unsigned n=indices[i];
            if (n>=16) goto done;
            int alpha=n==0 || n==10 ? 0 : 255;
            if (rgba[4*i+3]!=alpha) goto done;
            if (alpha) ++opaque; else ++transparent;
            for (int c=0;c<3;++c)
                if (rgba[4*i+c]!=(palette[n][c]*255u+31u)/63u) goto done;
        }
        printf("F31 field graphic %d: %d opaque, %d transparent texels\n",
            graphic,opaque,transparent);
        if (!opaque || !transparent) goto done;
    }
    result=0;
done:
    free(graphics); return result;
}

int main(int argc,char **argv)
{
    if (!local()) return 1;
    if (argc==2 && !strcmp(argv[1],"--local")) return 0;
    return argc==2 ? original(argv[1]) : 1;
}
