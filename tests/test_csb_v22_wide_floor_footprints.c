#include "csb_v22_wide_floor_footprints.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v22_source_projection.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CSB_V1_BootProfile profile;
static CSB_V1_DungeonData dungeon;
static CSB_V22_WideCells cells;
static int native_checks;
static const int depths[11]={3,3,3,3,3,2,2,2,1,1,1};
static const int sides[11]={-2,2,-1,0,1,-1,0,1,-1,0,1};
static const int offsets[11]={0,0,0,1,0,2,3,2,4,5,4};

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"footprints line %d: %s\n", \
    __LINE__,#x); return 0; } } while (0)

static void set_scent(int level, int x, int y)
{
    DM1_V1_NeedsScentListPc34Compat *s=&profile.runtime.pc34_party_scents;
    memset(s,0,sizeof(*s));
    s->count=1; s->lastScentIndex=1;
    s->entries[0].mapIndex=(uint16_t)level;
    s->entries[0].mapX=(uint16_t)x;
    s->entries[0].mapY=(uint16_t)y;
}

static int check_cell(int slot, int lateral, const uint8_t *layout, size_t size,
                      int width, int height)
{
    CSB_V22_WideFloorFootprints f, saved;
    CSB_V22_FloorOrnamentWorld world;
    float p[16];
    int x,y,ox,oy;
    CHECK(!csb_v1_dungeon_f0150_get_relative_location_pc34(
        profile.runtime.party_dir,depths[slot],lateral,
        profile.runtime.party_x,profile.runtime.party_y,&x,&y));
    int raw=csb_v1_dungeon_f0151_get_square_pc34(&dungeon,
        profile.runtime.current_level,x,y);
    cells.count=1;
    cells.cells[0]=(CSB_V22_WideCell){depths[slot],lateral,x,y,raw};
    set_scent(profile.runtime.current_level,x,y);
    CHECK(csb_v22_wide_floor_footprints_build(&profile,&cells,0,&f));
    CHECK(f.present && f.source_slot==slot && f.zone_index==1500+slot &&
          f.graphic_index==379+offsets[slot]);
    int mirror=lateral>0 || (lateral==0 &&
        ((profile.runtime.party_x ^ profile.runtime.party_y ^
          profile.runtime.party_dir)&1));
    CHECK(f.mirror==mirror);
    CHECK(csb_v22_floor_footprints_world_build(layout,size,&f,&cells.cells[0],
                                                width,height,&world));
    CHECK(csb_v22_source_projection(224,136,p));
    int native=csb_v1_fmtowns_media720_floor_ornament_layout_origin(
        layout,size,f.graphic_index,f.zone_index,width,height,&ox,&oy);
    for (int i=0;i<4;++i) {
        int right=i==1 || i==2, bottom=i>=2;
        double w=p[11]*world.position[i][2]+p[15];
        double px=(p[0]*world.position[i][0]+p[12])/w;
        double py=(p[5]*world.position[i][1]+p[9]*world.position[i][2]+p[13])/w;
        CHECK(isfinite(w) && w>0 && isfinite(px) && isfinite(py));
        CHECK(world.uv[i][0]==(float)(mirror ? !right : right) &&
              world.uv[i][1]==(float)bottom && world.position[i][1]==0);
        if (native) {
            /* Extended lanes translate the native source anchor by whole
             * squares. Native coordinates are directly comparable at the
             * canonical lane. */
            if (lateral==sides[slot]) {
                if (i==0) ++native_checks;
                CHECK(fabs((px+1)*112-(ox+(right ? width : 0)))<0.003);
                CHECK(fabs((1-py)*68-(oy+(bottom ? height : 0)))<0.003);
            }
        }
    }
    profile.runtime.pc34_party_scents.lastScentIndex=0;
    CHECK(csb_v22_wide_floor_footprints_build(&profile,&cells,0,&f) && !f.present);
    saved=f; cells.cells[0].raw_square^=1;
    CHECK(!csb_v22_wide_floor_footprints_build(&profile,&cells,0,&f) &&
          !memcmp(&saved,&f,sizeof(f)));
    return 1;
}

static int local(void)
{
    uint8_t map[81], layout[8+11*8]={0};
    memset(&profile,0,sizeof(profile)); memset(&dungeon,0,sizeof(dungeon));
    memset(map,0x20,sizeof(map));
    dungeon.level_count=1; dungeon.square_bytes=1;
    dungeon.level_widths[0]=dungeon.level_heights[0]=9;
    dungeon.raw_data=map; dungeon.raw_size=sizeof(map);
    profile.variant_id=CSB_V1_VARIANT_FMTOWNS_EN;
    profile.runtime.dungeon_handle=&dungeon;
    profile.runtime.party_x=profile.runtime.party_y=4;
    layout[0]=0x0d; layout[1]=0xfc; layout[2]=1;
    layout[4]=0xdc; layout[5]=5; layout[6]=0xe6; layout[7]=5;
    for (int i=0;i<11;++i) {
        uint8_t *r=layout+8+i*8;
        r[0]=(uint8_t)(i%9); r[2]=4; r[4]=112; r[6]=90;
    }
    for (int dir=0;dir<4;++dir) for (int slot=0;slot<11;++slot) {
        profile.runtime.party_dir=dir;
        CHECK(check_cell(slot,sides[slot],layout,sizeof(layout),16,8));
    }
    /* F0172 permits door scents; the F0118/F0121/F0124 center
     * views draw only C17 front doors, whereas lateral views also
     * reach the floor pass for C16 side doors. */
    for (int dir=0;dir<4;++dir) for (int slot=0;slot<11;++slot)
        for (int side=0;side<2;++side) for (int state=0;state<6;++state) {
            int x,y,raw=0x80 | (((1-side) ^ (dir & 1)) << 3) | state;
            CSB_V22_WideFloorFootprints f;
            profile.runtime.party_dir=dir;
            CHECK(!csb_v1_dungeon_f0150_get_relative_location_pc34(
                dir,depths[slot],sides[slot],4,4,&x,&y));
            map[x*9+y]=(uint8_t)raw;
            cells.count=1;
            cells.cells[0]=(CSB_V22_WideCell){depths[slot],sides[slot],x,y,raw};
            set_scent(0,x,y);
            CHECK(csb_v22_wide_floor_footprints_build(&profile,&cells,0,&f));
            CHECK(f.present==!(side && sides[slot]==0));
            map[x*9+y]=0x20;
        }
    profile.runtime.party_x=3;
    CHECK(check_cell(9,0,layout,sizeof(layout),16,8));
    /* Additional lanes share the nearest native slot. */
    profile.runtime.party_x=4;
    CHECK(check_cell(0,-3,layout,sizeof(layout),16,8));
    return 1;
}

static int original(const char *dpath, const char *gpath, int variant)
{
    static uint8_t layout[65536], pixels[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL;
    FILE *f=fopen(gpath,"rb");
    long n;
    int seen=0, result=1;
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) {
        fclose(f); return 1;
    }
    if (fread(graphics,1,(size_t)n,f)!=(size_t)n) { fclose(f); goto done; }
    fclose(f);
    f=fopen(dpath,"rb"); if (!f) { result=77; goto done; } fclose(f);
    memset(&profile,0,sizeof(profile)); memset(&dungeon,0,sizeof(dungeon));
    if (csb_v1_dungeon_load_from_file(&dungeon,dpath) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) goto done;
    size_t layout_size=receipt.stream_byte_count;
    profile.variant_id=variant; profile.runtime.dungeon_handle=&dungeon;
    native_checks=0;
    for (int slot=0;slot<11;++slot) {
        int found=0;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)n,
                (uint16_t)(379+offsets[slot]),pixels,sizeof(pixels),&receipt) ||
            !receipt.valid || !receipt.width || !receipt.height) goto done;
        int width=receipt.width, height=receipt.height;
        for (int level=0;level<dungeon.level_count && !found;++level)
            for (int x=0;x<dungeon.level_widths[level] && !found;++x)
                for (int y=0;y<dungeon.level_heights[level] && !found;++y)
                    for (int dir=0;dir<4 && !found;++dir) {
                        int tx,ty;
                        profile.runtime.current_level=level; profile.runtime.party_x=x;
                        profile.runtime.party_y=y; profile.runtime.party_dir=dir;
                        if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                                dir,depths[slot],sides[slot],x,y,&tx,&ty) ||
                            tx<0 || ty<0 || tx>=dungeon.level_widths[level] ||
                            ty>=dungeon.level_heights[level]) continue;
                        set_scent(level,tx,ty);
                        if (!csb_v1_boot_floor_footprints_visible_pc34(
                                &profile,depths[slot],sides[slot])) continue;
                        if (!check_cell(slot,sides[slot],layout,layout_size,width,height))
                            goto done;
                        found=1; ++seen;
                    }
        if (!found) goto done;
    }
    if (!native_checks) goto done;
    printf("F31 original footprints: %d source slots, %d native anchors verified\n",
           seen,native_checks);
    result=0;
done:
    csb_v1_dungeon_free(&dungeon); free(graphics); return result;
}

int main(int argc, char **argv)
{
    if (!local()) return 1;
    if (argc==2 && !strcmp(argv[1],"--local")) return 0;
    if (argc!=4) return 1;
    return original(argv[1],argv[2],!strcmp(argv[3],"J") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN);
}
