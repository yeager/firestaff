#include "csb_v22_wide_teleporter.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <string.h>

int csb_v22_wide_teleporters_build(const CSB_V22_WideCells *cells,
                                   CSB_V22_WideTeleporters *output)
{
    CSB_V22_WideTeleporters next={0};
    if (!cells || !output || cells->count<0 ||
        cells->count>CSB_V22_WIDE_MAX_CELLS) return 0;
    for (int i=0;i<cells->count;++i) {
        const CSB_V22_WideCell *c=&cells->cells[i];
        if (c->depth<0 || c->depth>4 || c->lateral< -16 || c->lateral>16 ||
            c->raw_square<0 || c->raw_square>255) return 0;
        for (int j=0;j<i;++j)
            if (cells->cells[j].depth==c->depth && cells->cells[j].lateral==c->lateral)
                return 0;
    }
    for (int depth=3;depth>=0;--depth) for (int i=0;i<cells->count;++i) {
        const CSB_V22_WideCell *c=&cells->cells[i];
        if (c->depth!=depth || (c->raw_square>>5)!=5 || (c->raw_square&12)!=12) continue;
        if (next.count>=CSB_V22_MAX_WIDE_TELEPORTERS) return 0;
        CSB_V22_TeleporterField *f=&next.fields[next.count++];
        float left=(float)c->lateral-.5f, right=left+1, z=-(float)depth;
        const float p[4][3]={{left,0,z},{right,0,z},{right,1,z},{left,1,z}};
        memcpy(f->position,p,sizeof(p));
    }
    *output=next;
    return 1;
}

int csb_v22_teleporter_texture(const uint8_t *graphics,size_t graphics_size,
                               const uint8_t palette[16][3],
                               uint8_t output[CSB_V22_TELEPORTER_RGBA_BYTES])
{
    uint8_t pixels[1024],rgba[CSB_V22_TELEPORTER_RGBA_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!graphics || !palette || !output ||
        !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,76,pixels,
            sizeof(pixels),&receipt) || receipt.width!=32 || receipt.height!=32 ||
        receipt.pixel_count!=1024) return 0;
    for (int i=0;i<1024;++i) {
        unsigned index=pixels[i];
        if (index>=16) return 0;
        for (int k=0;k<3;++k) {
            if (palette[index][k]>63) return 0;
            rgba[4*i+k]=(uint8_t)((palette[index][k]*255u+31u)/63u);
        }
        rgba[4*i+3]=index==0 || index==10 ? 0 : 255;
    }
    memcpy(output,rgba,sizeof(rgba));
    return 1;
}
