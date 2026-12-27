#include "csb_v22_wide_floor_ornament.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int local(void)
{
    static CSB_V1_BootProfile profile;
    static CSB_V1_DungeonData dungeon;
    uint8_t raw[81];
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideFloorOrnament out, saved;
    static const int expected[3][5] = {
        {8,8,9,10,10}, {5,5,6,7,7}, {0,2,3,4,1}
    };
    memset(raw, 0x20, sizeof(raw)); /* Corridors, no random ornaments. */
    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.level_count = 1; dungeon.square_bytes = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 9;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile.runtime.dungeon_handle = &dungeon;
    profile.runtime.party_x = profile.runtime.party_y = 4;
    cells.count = 1;
    for (int dir=0; dir<4; ++dir)
        for (int depth=1; depth<=3; ++depth)
            for (int side=-3; side<=3; ++side) {
                int x, y, clamped = side < -2 ? -2 : side > 2 ? 2 : side;
                profile.runtime.party_dir = dir;
                if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                        dir,depth,side,4,4,&x,&y)) return 0;
                cells.cells[0] = (CSB_V22_WideCell){depth,side,x,y,0x20};
                if (!csb_v22_wide_floor_ornament_build(&profile,&cells,0,&out) ||
                    out.present || out.source_slot != expected[depth-1][clamped+2])
                    return 0;
            }
    memset(&out,0x5a,sizeof(out)); saved=out;
    cells.cells[0].map_x++;
    if (csb_v22_wide_floor_ornament_build(&profile,&cells,0,&out) ||
        memcmp(&out,&saved,sizeof(out))) return 0;
    return 1;
}

static int original(const char *dpath, const char *gpath, CSB_V1_VariantId variant)
{
    static CSB_V1_BootProfile profile;
    static CSB_V1_DungeonData dungeon;
    static uint8_t layout[65536], pixels[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    CSB_V22_WideCells cells = {0};
    uint8_t *graphics = NULL;
    FILE *f;
    long n;
    int result=1, central=0, extra=0;
    f=fopen(gpath,"rb");
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) { fclose(f); return 1; }
    if (fread(graphics,1,(size_t)n,f)!=(size_t)n) { fclose(f); goto done; }
    fclose(f);
    f=fopen(dpath,"rb"); if (!f) { result=77; goto done; } fclose(f);
    memset(&dungeon,0,sizeof(dungeon)); memset(&profile,0,sizeof(profile));
    if (csb_v1_dungeon_load_from_file(&dungeon,dpath) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,696,layout,
            sizeof(layout),&receipt) || !receipt.valid) {
        fputs("Unable to load original dungeon or C696 layout\n",stderr);
        goto done;
    }
    profile.variant_id=variant;
    profile.runtime.dungeon_handle=&dungeon;
    profile.fmtowns_layout696_bytes=layout;
    profile.fmtowns_layout696_size=receipt.stream_byte_count;
    cells.count=1;
    for (int level=0; level<dungeon.level_count && (central<20 || extra<20); ++level)
        for (int x=0; x<dungeon.level_widths[level] && (central<20 || extra<20); ++x)
            for (int y=0; y<dungeon.level_heights[level] && (central<20 || extra<20); ++y)
                for (int dir=0; dir<4 && (central<20 || extra<20); ++dir)
                    for (int depth=1; depth<=3; ++depth)
                        for (int side=-4; side<=4; ++side) {
                            int tx,ty,raw,ordinal,global,ox,oy,rx,ry;
                            CSB_V22_WideFloorOrnament out;
                            profile.runtime.current_level=level;
                            profile.runtime.party_x=x; profile.runtime.party_y=y;
                            profile.runtime.party_dir=dir;
                            if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                                    dir,depth,side,x,y,&tx,&ty)) {
                                fputs("F0150 failed\n",stderr); goto done;
                            }
                            /* The original prison dungeon has no floor
                             * ornament table. Exercise F0170 on its real
                             * square coordinates with a controlled in-memory
                             * corridor and selector table. */
                            if (tx<0 || tx>=dungeon.level_widths[level] ||
                                ty<0 || ty>=dungeon.level_heights[level]) continue;
                            int pos=dungeon.level_offsets[level]+
                                tx*dungeon.level_heights[level]+ty;
                            uint8_t saved=dungeon.raw_data[pos];
                            dungeon.raw_data[pos]=0x28;
                            dungeon.map_floor_ornament_count[level]=1;
                            dungeon.map_random_floor_ornament_count[level]=1;
                            dungeon.map_floor_ornament_indices[level][0]=(uint8_t)((x+y)%9);
                            raw=csb_v1_dungeon_f0151_get_square_pc34(&dungeon,level,tx,ty);
                            if (raw<0) { fprintf(stderr,"Invalid F0151 map level=%d count=%d bytes=%d size=%d\n",
                                level,dungeon.level_count,dungeon.square_bytes,dungeon.raw_size); goto done; }
                            cells.cells[0]=(CSB_V22_WideCell){depth,side,tx,ty,raw};
                            ordinal=csb_v1_boot_floor_ornament_ordinal_pc34(&profile,depth,side);
                            if (!csb_v22_wide_floor_ornament_build(&profile,&cells,0,&out)) {
                                fprintf(stderr,"Build failed level=%d party=%d,%d dir=%d depth=%d side=%d raw=%d ordinal=%d count=%d global=%d\n",
                                    level,x,y,dir,depth,side,raw,ordinal,dungeon.map_floor_ornament_count[level],
                                    ordinal>0 && ordinal<=15 ? dungeon.map_floor_ornament_indices[level][ordinal-1] : -1);
                                goto done;
                            }
                            dungeon.raw_data[pos]=saved;
                            if (!ordinal || ordinal>dungeon.map_floor_ornament_count[level]) {
                                if (out.present) goto done;
                                continue;
                            }
                            if (!out.present || out.ordinal!=ordinal) {
                                fprintf(stderr,"Unexpected ordinal=%d count=%d present=%d result=%d\n",
                                    ordinal,dungeon.map_floor_ornament_count[level],out.present,out.ordinal);
                                goto done;
                            }
                            global=dungeon.map_floor_ornament_indices[level][ordinal-1];
                            int decoded=csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)n,
                                (uint16_t)out.graphic_index,pixels,sizeof(pixels),&receipt);
                            int origin=decoded && csb_v22_wide_floor_ornament_origin(&profile,&out,
                                receipt.width,receipt.height,&ox,&oy);
                            int reference=decoded && csb_v1_fmtowns_media720_floor_ornament_layout_origin(layout,
                                profile.fmtowns_layout696_size,out.graphic_index,out.zone_index,
                                receipt.width,receipt.height,&rx,&ry);
                            if (out.graphic_index!=385+global*6+
                                csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(out.source_slot) ||
                                out.zone_index!=1500+out.source_slot || out.mirror!=(out.source_slot==1) ||
                                !decoded || !receipt.width || !receipt.height ||
                                origin!=reference || (origin && (ox!=rx || oy!=ry))) {
                                fprintf(stderr,"Floor ornament mismatch level=%d party=%d,%d dir=%d depth=%d side=%d ordinal=%d graphic=%d zone=%d decoded=%d origin=%d size=%dx%d\n",
                                    level,x,y,dir,depth,side,ordinal,out.graphic_index,out.zone_index,decoded,origin,receipt.width,receipt.height);
                                goto done;
                            }
                            if ((depth==3 && (side < -2 || side > 2)) ||
                                (depth!=3 && (side < -1 || side > 1))) ++extra;
                            else ++central;
                        }
    if (central>=20 && extra>=20) result=0;
    printf("F31 controlled floor ornament placements: central=%d extra=%d\n",central,extra);
done:
    csb_v1_dungeon_free(&dungeon); free(graphics); return result;
}

int main(int argc, char **argv)
{
    if (!local()) { fputs("Synthetic floor ornament test failed\n",stderr); return 1; }
    if (argc==2 && !strcmp(argv[1],"--local")) return 0;
    if (argc!=4) return 1;
    return original(argv[1],argv[2],!strcmp(argv[3],"J") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN);
}
