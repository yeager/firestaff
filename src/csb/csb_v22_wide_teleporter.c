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

int csb_v22_wide_fields_build(const CSB_V22_WideCells *cells,
    const CSB_V22_WideThings *things, int fluxcages_suppressed,
    CSB_V22_WideTeleporters *output)
{
    CSB_V22_WideTeleporters next={0}, teleporters;
    uint8_t flux[CSB_V22_WIDE_MAX_CELLS]={0};
    if (!cells || !things || !output || things->count<0 ||
        things->count>CSB_V22_WIDE_MAX_THINGS ||
        !csb_v22_wide_teleporters_build(cells,&teleporters)) return 0;
    for (int i=0;i<things->count;++i) {
        const CSB_V22_SceneThing *t=&things->items[i];
        if (t->type!=15 || t->explosion_type!=50 || fluxcages_suppressed) continue;
        int n=things->cell_indices[i];
        if (n<0 || n>=cells->count) return 0;
        const CSB_V22_WideCell *c=&cells->cells[n];
        if (t->map_x!=c->map_x || t->map_y!=c->map_y ||
            t->depth!=c->depth || t->lateral!=c->lateral) return 0;
        if (c->depth>3) continue; /* F0115: L2475 < 4 */
        /* D2L2/R2 do not invoke F0115. */
        if (c->depth==2 && (c->lateral==-2 || c->lateral==2)) continue;
        int type=c->raw_square>>5;
        if (!(type==1 || type==5 || (type==6 && (c->raw_square&4))))
            return 0; /* wall, door and other special passes need ordering */
        flux[n]=1;
    }
    for (int depth=3;depth>=0;--depth) for (int i=0;i<cells->count;++i) {
        const CSB_V22_WideCell *c=&cells->cells[i];
        if (c->depth!=depth) continue;
        int tele=(c->raw_square>>5)==5 && (c->raw_square&12)==12;
        for (int kind=1;kind>=0;--kind) {
            if (!(kind ? flux[i] : tele)) continue;
            if (next.count>=CSB_V22_MAX_WIDE_TELEPORTERS) return 0;
            CSB_V22_TeleporterField *f=&next.fields[next.count++];
            float left=(float)c->lateral-.5f, right=left+1, z=-(float)depth;
            /* C703 and C705 (F0125, F0126) cover the edge of the view, where
             * the side of a square beside the party shows. A wide view also
             * shows its front. */
            if (!depth && c->lateral) {
                const float side=c->lateral<0 ? right : left;
                const float q[4][3]={{side,0,.5f},{side,0,-.5f},{side,1,-.5f},{side,1,.5f}};
                memcpy(f->position,q,sizeof(q)); f->fluxcage=kind;
                if (next.count>=CSB_V22_MAX_WIDE_TELEPORTERS) return 0;
                f=&next.fields[next.count++];
                z=.5f;
            }
            const float p[4][3]={{left,0,z},{right,0,z},{right,1,z},{left,1,z}};
            memcpy(f->position,p,sizeof(p)); f->fluxcage=kind;
        }
    }
    *output=next;
    return 1;
}

static int field_texture(unsigned graphic,const uint8_t *graphics,size_t graphics_size,
    const uint8_t palette[16][3],uint8_t output[CSB_V22_TELEPORTER_RGBA_BYTES])

{
    uint8_t pixels[1024],rgba[CSB_V22_TELEPORTER_RGBA_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!graphics || !palette || !output ||
        !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,(uint16_t)graphic,pixels,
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

int csb_v22_teleporter_texture(const uint8_t *graphics,size_t size,
    const uint8_t palette[16][3],uint8_t output[CSB_V22_TELEPORTER_RGBA_BYTES])
{
    return field_texture(76,graphics,size,palette,output);
}

int csb_v22_fluxcage_texture(const uint8_t *graphics,size_t size,
    const uint8_t palette[16][3],uint8_t output[CSB_V22_TELEPORTER_RGBA_BYTES])
{
    return field_texture(77,graphics,size,palette,output);
}
