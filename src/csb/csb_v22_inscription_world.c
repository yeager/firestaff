#include "csb_v22_inscription_world.h"
#include "csb_v22_scene_source.h"
#include "csb_v22_source_projection.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

/* Draw the text of a wall face as F0107 does on view wall D1C. `runtime`
 * looks straight at the face. Leaves the positions to the caller. */
static int inscription_raster(
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    int x, int y, const uint8_t *font, size_t font_size, int font_width,
    int plaque_width, CSB_V1_F31JGlyphProvider glyph_provider,
    void *glyph_context, CSB_V22_InscriptionWorld *output)
{
    CSB_V1_WallAspectInscriptionReceipt receipt;
    int ax[4],ay[4],left=224,top=136,right=0,bottom=0;
    if (!csb_v1_wall_aspect_inscription_receipt(runtime,x,y,
            DM1_V1_VIEW_WALL_D1C_FRONT_PC34,&receipt) ||
        !csb_v1_inscription_media720_f0635_lines(csb_v22_scene_layout(profile),
            csb_v22_scene_layout_size(profile),0,ax,ay)) return 0;
    memset(output,CSB_V22_INSCRIPTION_CLEAR,sizeof(*output));
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        char text[256];
        if (font_size != 768u ||
            !csb_v1_runtime_decode_visible_inscription_text_pc34(
                runtime,receipt.selected_text_thing,text,sizeof(text)) ||
            !csb_v1_f31j_inscription_raster((const uint8_t *)text,strlen(text)+1u,
                plaque_width,ax,ay,glyph_provider,glyph_context,font,font_size,
                output->pixels,224u,224,136)) return 0;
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
                        output->pixels[py*224+px]=colour;
                }
            }
            if (glyphs[end]==0x81) break;
            at=end+1u; ++line;
        }
    }
    for (int py=0;py<136;++py) for (int px=0;px<224;++px)
        if (output->pixels[py*224+px]!=CSB_V22_INSCRIPTION_CLEAR) {
            if (px<left) left=px;
            if (py<top) top=py;
            if (px+1>right) right=px+1;
            if (py+1>bottom) bottom=py+1;
        }
    if (left>=right || top>=bottom) return 0;
    output->left=left; output->top=top; output->right=right; output->bottom=bottom;
    output->text_thing=receipt.selected_text_thing;
    return 1;
}

static int inscription_input_valid(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCell *cell,
    const uint8_t *font, const CSB_V22_InscriptionWorld *output)
{
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    int x,y,raw;
    if (!profile || !cell || !font || !output || !csb_v22_scene_layout(profile) ||
        !csb_v22_scene_variant_supported((int)profile->variant_id) ||
        cell->depth < 1 || cell->depth > 3 ||
        cell->lateral < -16 || cell->lateral > 16) return 0;
    runtime=&profile->runtime;
    dungeon=runtime->dungeon_handle;
    if (runtime->variant_id != profile->variant_id ||
        !dungeon || runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        runtime->party_dir < 0 || runtime->party_dir > 3 ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir,cell->depth,cell->lateral,
            runtime->party_x,runtime->party_y,&x,&y) ||
        x != cell->map_x || y != cell->map_y) return 0;
    raw=csb_v1_dungeon_f0151_get_square_pc34(dungeon,runtime->current_level,x,y);
    return raw >= 0 && raw <= 255 && raw == cell->raw_square &&
        ((raw>>5) == 0 || ((raw>>5)==6 && !(raw&4)));
}

/* Corner of the raster on D1C's front plane, relative to its cell. */
static void inscription_corner(const CSB_V22_InscriptionWorld *world, int i,
                               float *across, float *height, float *w)
{
    int px=(i==1 || i==2) ? world->right : world->left;
    int py=i>=2 ? world->bottom : world->top;
    float nx=2.0f*px/224.0f-1.0f, ny=1.0f-2.0f*py/136.0f;
    /* Invert the calibrated source projection at the D1C wall's front
     * plane, z=-0.5. All corners have equal clip W. */
    *w=CSB_V22_PROJECTION_A+0.5f*CSB_V22_PROJECTION_B;
    *across=nx* *w/(160.0f/224.0f);
    *height=CSB_V22_PROJECTION_EYE_Y+
        (ny-CSB_V22_PROJECTION_HORIZON)* *w/(111.0f/136.0f);
}

int csb_v22_inscription_world_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCell *cell,
    const uint8_t *font, size_t font_size, int font_width, int plaque_width,
    CSB_V1_F31JGlyphProvider glyph_provider, void *glyph_context,
    CSB_V22_InscriptionWorld *output)
{
    CSB_V22_InscriptionWorld next;
    if (!inscription_input_valid(profile,cell,font,output) || cell->depth != 1 ||
        !inscription_raster(profile,&profile->runtime,cell->map_x,cell->map_y,
            font,font_size,font_width,plaque_width,glyph_provider,glyph_context,
            &next)) return 0;
    for (int i=0;i<4;++i) {
        float across,height,w;
        inscription_corner(&next,i,&across,&height,&w);
        next.position[i][0]=across+(float)cell->lateral;
        next.position[i][1]=height;
        next.position[i][2]=-0.5f;
        next.uv[i][0]=(float)((i==1 || i==2) ? next.right : next.left)/224.0f;
        next.uv[i][1]=(float)(i>=2 ? next.bottom : next.top)/136.0f;
        next.q[i]=w;
    }
    *output=next;
    return 1;
}

int csb_v22_inscription_face_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCell *cell,
    CSB_V22_WallOrnamentFace face,
    const uint8_t *font, size_t font_size, int font_width, int plaque_width,
    CSB_V1_F31JGlyphProvider glyph_provider, void *glyph_context,
    CSB_V22_InscriptionWorld *output)
{
    enum { MARGIN=2 };
    CSB_V22_InscriptionWorld next;
    CSB_V1_RuntimeProfile *facing;
    int ok;
    if (!inscription_input_valid(profile,cell,font,output) ||
        (face != CSB_V22_WALL_ORNAMENT_FRONT && face != CSB_V22_WALL_ORNAMENT_RIGHT &&
         face != CSB_V22_WALL_ORNAMENT_LEFT)) return 0;
    /* F0172 finds the text of a face from the direction of the party. */
    facing=malloc(sizeof(*facing));
    if (!facing) return 0;
    *facing=profile->runtime;
    facing->party_dir=(facing->party_dir+(face==CSB_V22_WALL_ORNAMENT_RIGHT ? 3 :
                                          face==CSB_V22_WALL_ORNAMENT_LEFT ? 1 : 0))&3;
    ok=inscription_raster(profile,facing,cell->map_x,cell->map_y,font,font_size,
                          font_width,plaque_width,glyph_provider,glyph_context,&next);
    free(facing);
    if (!ok) return 0;
    next.left=next.left<MARGIN ? 0 : next.left-MARGIN;
    next.top=next.top<MARGIN ? 0 : next.top-MARGIN;
    next.right=next.right>224-MARGIN ? 224 : next.right+MARGIN;
    next.bottom=next.bottom>136-MARGIN ? 136 : next.bottom+MARGIN;
    for (int i=0;i<4;++i) {
        float across,height,w;
        inscription_corner(&next,i,&across,&height,&w);
        next.position[i][0]=(float)cell->lateral+
            (face==CSB_V22_WALL_ORNAMENT_FRONT ? across :
             face==CSB_V22_WALL_ORNAMENT_RIGHT ? 0.5f : -0.5f);
        next.position[i][1]=height;
        next.position[i][2]=(float)-cell->depth+
            (face==CSB_V22_WALL_ORNAMENT_FRONT ? 0.5f :
             face==CSB_V22_WALL_ORNAMENT_RIGHT ? -across : across);
        next.uv[i][0]=(float)((i==1 || i==2) ? next.right : next.left)/224.0f;
        next.uv[i][1]=(float)(i>=2 ? next.bottom : next.top)/136.0f;
        next.q[i]=1.0f;
    }
    *output=next;
    return 1;
}
