/* F31 C696 and GRAPHICS.DAT source anchors, plus controlled door metadata.
 * Mutations are confined to the loaded in-memory dungeon and restored. */
#include "csb_v22_wide_door_decor.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int main(int argc, char **argv)
{
    static CSB_V1_DungeonData d;
    static uint8_t layout[65536], pixels[96*88];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideDoorDecor out, old;
    uint8_t *graphics = NULL;
    size_t size;
    FILE *f;
    long n;
    int result = 1, level = -1, x = -1, y = -1, count = 0;
    int natural = 0, natural_ornaments = 0, natural_buttons = 0;
    if (argc != 3) return 1;
    f = fopen(argv[2], "rb");
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f)) <= 0 || n > 1024*1024 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) { fclose(f); return 1; }
    size = (size_t)n;
    if (fread(graphics,1,size,f) != size) { fclose(f); goto done; }
    fclose(f);
    f = fopen(argv[1], "rb");
    if (!f) { result = 77; goto done; }
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&d, argv[1]) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,size,696,layout,sizeof(layout),
            &receipt) || !receipt.valid) goto done;
    size_t layout_size = receipt.stream_byte_count;
    for (int l=0; l<d.level_count; ++l)
        for (int yy=0; yy<32; ++yy)
            for (int xx=0; xx<32; ++xx) {
                int raw=csb_v1_dungeon_get_raw_square(&d,l,xx,yy);
                if (raw<0 || raw>>5!=4 || (raw&7)>5) continue;
                cells.count=1;
                cells.cells[0]=(CSB_V22_WideCell){2,3,xx,yy,raw};
                if (!csb_v22_wide_door_decor_build(&d,&cells,0,l,graphics,size,
                        layout,layout_size,&out)) goto done;
                int thing=csb_v1_dungeon_get_first_thing(&d,l,xx,yy), type, bytes;
                const uint8_t *door=csb_v1_dungeon_get_thing_record(
                    &d,(uint16_t)thing,&type,NULL,&bytes);
                if (!door || type!=0 || bytes<4) goto done;
                int flags=door[2] | door[3]<<8;
                if (out.ornament.present!=((raw&7)!=0 && ((flags>>1)&15)!=0) ||
                    out.button.present!=!!(flags&0x40)) goto done;
                ++natural; natural_ornaments+=out.ornament.present;
                natural_buttons+=out.button.present;
            }
    if (!natural) goto done;
    for (int l=0; l<d.level_count && level<0; ++l)
        for (int yy=0; yy<32 && level<0; ++yy)
            for (int xx=0; xx<32; ++xx) {
                int raw=csb_v1_dungeon_get_raw_square(&d,l,xx,yy);
                if (raw>=0 && raw>>5==4) {
                    int t=csb_v1_dungeon_get_first_thing(&d,l,xx,yy), type, bytes;
                    if (t>=0 && t<0xfffe &&
                        csb_v1_dungeon_get_thing_record(&d,(uint16_t)t,&type,NULL,&bytes) &&
                        type==0 && bytes>=4) { level=l; x=xx; y=yy; break; }
                }
            }
    if (level<0) goto done;
    cells.count=1;
    cells.cells[0]=(CSB_V22_WideCell){2,3,x,y,csb_v1_dungeon_get_raw_square(&d,level,x,y)};
    if (!csb_v22_wide_door_decor_build(&d,&cells,0,level,graphics,size,layout,layout_size,&out))
        goto done;
    printf("F31 natural doors: %d, ornaments %d, buttons %d\n",
           natural,natural_ornaments,natural_buttons);
    int thing=csb_v1_dungeon_get_first_thing(&d,level,x,y), type, bytes;
    const uint8_t *record=csb_v1_dungeon_get_thing_record(&d,(uint16_t)thing,&type,NULL,&bytes);
    if (!record || record<d.raw_data || record+4>d.raw_data+d.raw_size) goto done;
    size_t door_offset=(size_t)(record-d.raw_data)+2;
    size_t desc=44u+(size_t)level*16u;
    size_t table=(size_t)d.level_offsets[level]+(size_t)d.level_widths[level]*d.level_heights[level]+
        d.map_creature_type_count[level]+d.map_wall_ornament_count[level]+d.map_floor_ornament_count[level];
    if (desc+16> (size_t)d.raw_size || table >= (size_t)d.raw_size) goto done;
    uint8_t saved_desc=d.raw_data[desc+12], saved_table=d.raw_data[table];
    uint8_t saved_door[2]={d.raw_data[door_offset],d.raw_data[door_offset+1]};
    d.raw_data[desc+12]=(saved_desc & 0xf0)|1;
    d.raw_data[door_offset]=(saved_door[0] & ~0x5e)|0x42; /* ordinal 1, button */
    /* DUNVIEW.C G0196 (1018-1030). */
    static const int sets[12]={0,1,1,1,0,1,2,1,1,1,1,1};
    for (int global=0; global<12; ++global) {
        d.raw_data[table]=(uint8_t)global;
        for (int state=0; state<=5; ++state) {
            cells.cells[0].raw_square=(cells.cells[0].raw_square & ~7)|state;
            if (!csb_v22_wide_door_decor_build(&d,&cells,0,level,graphics,size,
                    layout,layout_size,&out) || !out.button.present ||
                out.button.graphic_index!=453 || out.button.x!=103 || out.button.y!=27 ||
                out.ornament.present!=(state!=0)) goto done;
            if (state) {
                CSB_V22_DoorDecorRect r=out.ornament;
                if (!csb_v1_fmtowns_graphics_decode_item(graphics,size,(uint16_t)(441+global),
                        pixels,sizeof(pixels),&receipt) ||
                    r.graphic_index!=441+global || r.width!=receipt.width ||
                    r.height!=receipt.height) goto done;
                int expected_x=48-(r.width+1)/2;
                int expected_y=22;
                if (sets[global]==1) expected_y=44-(r.height+1)/2;
                if (sets[global]==2) { expected_x+=12; expected_y=80-r.height; }
                if (r.x!=expected_x || r.y!=expected_y) goto done;
            }
            ++count;
        }
    }
    d.raw_data[desc+12]=saved_desc; d.raw_data[table]=saved_table;
    d.raw_data[door_offset]=saved_door[0]; d.raw_data[door_offset+1]=saved_door[1];
    old=out;
    if (csb_v22_wide_door_decor_build(&d,&cells,0,level,graphics,size,layout,4,&out) ||
        memcmp(&old,&out,sizeof(out))) goto done;
    printf("F31 door decor: %d controlled graphic/state placements match C696 anchors\n",count);
    result=count==72 ? 0 : 1;
done:
    csb_v1_dungeon_free(&d); free(graphics); return result;
}
