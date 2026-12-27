#include "csb_v22_inscription_world.h"
#include "csb_v22_source_projection.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"

#include <string.h>

int csb_v22_inscription_world_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCell *cell,
    const uint8_t *font, size_t font_size, int font_width, int plaque_width,
    CSB_V1_F31JGlyphProvider glyph_provider, void *glyph_context,
    CSB_V22_InscriptionWorld *output)
{
    CSB_V22_InscriptionWorld next;
    CSB_V1_WallAspectInscriptionReceipt receipt;
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    int x,y,raw,ax[4],ay[4],left=224,top=136,right=0,bottom=0;
    if (!profile || !cell || !font || !output || !profile->fmtowns_layout696_bytes ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        cell->depth != 1 || cell->lateral < -16 || cell->lateral > 16)
        return 0;
    runtime=&profile->runtime;
    dungeon=runtime->dungeon_handle;
    if (runtime->variant_id != profile->variant_id ||
        !dungeon || runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        runtime->party_dir < 0 || runtime->party_dir > 3 ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir,1,cell->lateral,runtime->party_x,runtime->party_y,&x,&y) ||
        x != cell->map_x || y != cell->map_y) return 0;
    raw=csb_v1_dungeon_f0151_get_square_pc34(dungeon,runtime->current_level,x,y);
    if (raw < 0 || raw > 255 || raw != cell->raw_square ||
        ((raw>>5) != 0 && !((raw>>5)==6 && !(raw&4)))) return 0;
    if (!csb_v1_wall_aspect_inscription_receipt(runtime,x,y,
            DM1_V1_VIEW_WALL_D1C_FRONT_PC34,&receipt) ||
        !csb_v1_inscription_media720_f0635_lines(profile->fmtowns_layout696_bytes,
            profile->fmtowns_layout696_size,0,ax,ay)) return 0;
    memset(&next,CSB_V22_INSCRIPTION_CLEAR,sizeof(next));
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        char text[256];
        if (font_size != 768u ||
            !csb_v1_runtime_decode_visible_inscription_text_pc34(
                runtime,receipt.selected_text_thing,text,sizeof(text)) ||
            !csb_v1_f31j_inscription_raster((const uint8_t *)text,strlen(text)+1u,
                plaque_width,ax,ay,glyph_provider,glyph_context,font,font_size,
                next.pixels,224u,224,136)) return 0;
    } else {
        uint8_t glyphs[256];
        size_t size=0,at=0;
        int line=0;
        if (font_width < 288 || font_width > 4096 ||
            font_size < (size_t)font_width*8u ||
            !csb_v1_m648_decode_glyphs(runtime,receipt.selected_text_thing,
                glyphs,sizeof(glyphs),&size)) return 0;
        /* M648 is an indexed 8x8 sprite sheet. F0107 centers each native
         * glyph row and F0644 blits with colour 10 transparent. */
        while (at<size && line<4) {
            size_t end=at;
            while (end<size && glyphs[end]!=0x80 && glyphs[end]!=0x81) ++end;
            if (end==size) return 0;
            int left_x=ax[line]-(int)(end-at)*4;
            for (size_t i=at;i<end;++i) {
                unsigned glyph=glyphs[i];
                if ((glyph+1u)*8u>(unsigned)font_width) return 0;
                for (int row=0;row<8;++row) for (int col=0;col<8;++col) {
                    int px=left_x+(int)(i-at)*8+col, py=ay[line]-7+row;
                    uint8_t colour=font[(size_t)row*font_width+glyph*8u+col];
                    if (colour>15) return 0;
                    if (colour!=10 && px>=0 && px<224 && py>=0 && py<136)
                        next.pixels[py*224+px]=colour;
                }
            }
            if (glyphs[end]==0x81) break;
            at=end+1u; ++line;
        }
    }
    for (int py=0;py<136;++py) for (int px=0;px<224;++px)
        if (next.pixels[py*224+px]!=CSB_V22_INSCRIPTION_CLEAR) {
            if (px<left) left=px;
            if (py<top) top=py;
            if (px+1>right) right=px+1;
            if (py+1>bottom) bottom=py+1;
        }
    if (left>=right || top>=bottom) return 0;
    next.left=left; next.top=top; next.right=right; next.bottom=bottom;
    next.text_thing=receipt.selected_text_thing;
    /* Invert the calibrated source projection at the D1C wall's front
     * plane, z=-0.5. All corners have equal clip W. */
    for (int i=0;i<4;++i) {
        int px=(i==1 || i==2) ? right : left, py=i>=2 ? bottom : top;
        float w=CSB_V22_PROJECTION_A+0.5f*CSB_V22_PROJECTION_B;
        float nx=2.0f*px/224.0f-1.0f, ny=1.0f-2.0f*py/136.0f;
        next.position[i][0]=nx*w/(160.0f/224.0f)+(float)cell->lateral;
        next.position[i][1]=CSB_V22_PROJECTION_EYE_Y+
            (ny-CSB_V22_PROJECTION_HORIZON)*w/(111.0f/136.0f);
        next.position[i][2]=-0.5f;
        next.uv[i][0]=(float)px/224.0f;
        next.uv[i][1]=(float)py/136.0f;
        next.q[i]=w;
    }
    *output=next;
    return 1;
}
