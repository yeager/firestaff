/* Controlled F31 square selection with original C696/GRAPHICS.DAT. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=704, H=216 };
static uint8_t plain[W*H*4], decorated[sizeof(plain)], shared[sizeof(plain)];
static uint8_t layout[65536];

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb");
    long n;
    uint8_t *p;
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>32*1024*1024 ||
        fseek(f,0,SEEK_SET) || !(p=malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}

#define FAIL() do { fprintf(stderr,"Wall viewport failed at line %d: %s\n", \
    __LINE__,SDL_GetError()); goto done; } while (0)

static unsigned read16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1]<<8);
}

static void write16(uint8_t *p,unsigned v)
{
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
}

/* The controlled map replaces every square on this level with an unlinked
 * square. Insert a single explicit C03 in the source square-first-Thing table.
 * F0161 uses the per-column cumulative count and earlier list-present bits. */
static int install_front_sensor(CSB_V1_DungeonData *d,int level,int x,int y)
{
    int column=x, index, offset, record;
    for (int l=0;l<level;++l) column+=d->level_widths[l];
    offset=44+d->level_count*16+column*2;
    if (offset<0 || offset+2>d->raw_size || d->thing_type_counts[3]<1) return 0;
    index=(int)read16(d->raw_data+offset);
    for (int yy=0;yy<y;++yy)
        if (d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+yy]&0x10)
            ++index;
    offset=d->square_first_thing_base+index*2;
    record=d->thing_data_bases[3];
    if (index<0 || index>=d->square_first_thing_count || offset<0 ||
        offset+2>d->raw_size || record<0 || record+6>d->raw_size) return 0;
    write16(d->raw_data+offset,(2u<<14)|(3u<<10));
    write16(d->raw_data+record,0xfffeu);
    write16(d->raw_data+record+4,0x1000u);
    int square=d->level_offsets[level]+x*d->level_heights[level]+y;
    d->raw_data[square]=0xd0u; /* closed fake wall plus Thing list */
    return csb_v1_dungeon_get_first_thing(d,level,x,y)==((2u<<14)|(3u<<10));
}

int main(int argc, char **argv)
{
    static CSB_V1_BootProfile profile;
    CSB_V1_DungeonData dungeon={0};
    CSB_V22_GLViewport viewport={0};
    CSB_V1_RuntimeProfile *runtime, *other=NULL;
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL,*exe=NULL,palette[256][3];
    size_t graphics_size=0,exe_size=0,changed=0;
    float projection[16];
    int result=1,level=-1,x,y,target=-1,quads=-1,shared_quads=-1;
    unsigned texture;
    if (argc!=5) return 1;
    graphics=read_file(argv[2],&graphics_size);
    exe=read_file(argv[3],&exe_size);
    FILE *f=fopen(argv[1],"rb");
    if (!graphics || !exe || !f) { if (f) fclose(f); result=77; FAIL(); }
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon,argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,0,palette) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,graphics_size,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) FAIL();
    size_t layout_size=receipt.stream_byte_count;
    for (int l=0;l<dungeon.level_count;++l)
        if (dungeon.level_widths[l]>=16 && dungeon.level_heights[l]>=12 && dungeon.map_wall_ornament_count[l]>=1) {
            level=l; break;
        }
    if (level<0) FAIL();
    x=dungeon.level_widths[level]/2; y=dungeon.level_heights[level]/2;
    for (int xx=0;xx<dungeon.level_widths[level];++xx)
        for (int yy=0;yy<dungeon.level_heights[level];++yy) {
            int offset=dungeon.level_offsets[level]+xx*dungeon.level_heights[level]+yy;
            int wall=xx==0 || yy==0 || xx==dungeon.level_widths[level]-1 ||
                yy==dungeon.level_heights[level]-1 || yy==y-2;
            dungeon.raw_data[offset]=wall ? 0 : 0x20;
        }
    dungeon.map_random_wall_ornament_count[level]=1;
    dungeon.map_random_floor_ornament_count[level]=0;
    int ornament_offset=dungeon.level_offsets[level]+
        dungeon.level_widths[level]*dungeon.level_heights[level]+
        dungeon.map_creature_type_count[level];
    if (ornament_offset<0 || ornament_offset>=dungeon.raw_size) FAIL();
    dungeon.raw_data[ornament_offset]=4;
    profile.variant_id=!strcmp(argv[4],"J") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile.fmtowns_graphics_bytes=graphics;
    profile.fmtowns_graphics_size=graphics_size;
    profile.fmtowns_executable_bytes=exe;
    profile.fmtowns_executable_size=exe_size;
    profile.fmtowns_layout696_bytes=layout;
    profile.fmtowns_layout696_size=layout_size;
    runtime=&profile.runtime;
    csb_v1_runtime_init(runtime,NULL);
    runtime->variant_id=profile.variant_id;
    runtime->dungeon_handle=&dungeon;
    runtime->current_level=level; runtime->party_x=x; runtime->party_y=y;
    runtime->party_dir=0; runtime->dungeon_view_palette_index=0;
    /* Select one F0170-positive D2C front wall face. */
    int wall_y=y-2;
    target=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+wall_y;
    for (int seed=0;seed<256;++seed) {
        dungeon.ornament_random_seed=(uint16_t)seed;
        dungeon.raw_data[target]=2;
        if (csb_v1_wall_aspect_inscription_ordinal_callback(
                runtime,x,wall_y,10,NULL)==5) break;
        dungeon.raw_data[target]=0;
    }
    if (dungeon.raw_data[target]!=2) FAIL();
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; FAIL(); }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB wide wall viewport",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette)) FAIL();
    /* Read the unmodified F31 map independently of the controlled wall
     * fixture. The occupied imaginary wall at (15,6) is walkable under
     * F0366, while the same square remains a wall to other observers. */
    {
        CSB_V1_DungeonData original={0};
        int original_level=runtime->current_level, original_x=runtime->party_x;
        int original_y=runtime->party_y, original_dir=runtime->party_dir;
        int offset;
        if (csb_v1_dungeon_load_from_file(&original,argv[1]) ||
            csb_v1_dungeon_initialize_new_game_sft_pc34(&original) ||
            csb_v1_dungeon_initialize_new_game_things_pc34(&original)) FAIL();
        if ((csb_v1_dungeon_get_raw_square(&original,0,15,6)&0xe5)!=0xc1) FAIL();
        offset=original.level_offsets[0]+15*original.level_heights[0]+6;
        uint8_t raw=original.raw_data[offset];
        runtime->dungeon_handle=&original;
        runtime->current_level=0; runtime->party_x=15; runtime->party_y=6;
        for (int heading=0;heading<4;++heading) {
            runtime->party_dir=heading;
            original.raw_data[offset]=0x20;
            if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                    projection,plain,sizeof(plain),W*4,&quads)) FAIL();
            original.raw_data[offset]=raw;
            if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                    projection,decorated,sizeof(decorated),W*4,&quads) ||
                memcmp(plain,decorated,sizeof(plain))) FAIL();
            original.raw_data[offset]=0xc0;
            if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                    projection,decorated,sizeof(decorated),W*4,&quads) ||
                !memcmp(plain,decorated,sizeof(plain))) FAIL();
        }
        /* Slogar's original mirror. Change only the C127 portrait field
         * in the private copy, retaining the same frame and GL cache. */
        original.raw_data[offset]=raw;
        runtime->party_x=16; runtime->party_y=2; runtime->party_dir=1;
        int portrait=csb_v1_fmtowns_front_wall_portrait_index(runtime);
        if (portrait!=10 ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
        uint16_t thing=(uint16_t)csb_v1_dungeon_get_first_thing(&original,0,17,2);
        uint8_t *sensor=NULL;
        for (int n=0;n<64 && thing<0xfffeu;++n) {
            int length=0;
            const uint8_t *record=csb_v1_dungeon_get_thing_record(
                &original,thing,NULL,NULL,&length);
            if (!record || length<2) FAIL();
            if (((thing>>10)&15)==3 && length>=4 &&
                read16(record+2)==((unsigned)portrait<<7 | 127u))
                sensor=original.raw_data+(record-original.raw_data)+2;
            thing=(uint16_t)read16(record);
        }
        if (!sensor) FAIL();
        unsigned saved=read16(sensor);
        write16(sensor,0);
        if (csb_v1_fmtowns_front_wall_portrait_index(runtime)!=-1 ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&quads)) FAIL();
        size_t pixels=0;
        for (size_t i=0;i<sizeof(plain);i+=4)
            pixels+=memcmp(plain+i,decorated+i,3)!=0;
        if (pixels<100) FAIL();
        write16(sensor,saved^128u);
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,shared,sizeof(shared),W*4,&quads) ||
            !memcmp(shared,plain,sizeof(shared)) ||
            !memcmp(shared,decorated,sizeof(shared))) FAIL();
        write16(sensor,saved);
        texture=csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,runtime,palette,projection,&shared_quads);
        if (!texture || shared_quads!=quads) FAIL();
        glBindTexture(GL_TEXTURE_2D,texture);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
        if (glGetError()!=GL_NO_ERROR || memcmp(shared,decorated,sizeof(shared))) FAIL();
        printf("F31%s Slogar portrait %d, %zu changed pixels, CPU/shared equal\n",
            argv[4],portrait,pixels);
        runtime->dungeon_handle=&dungeon;
        runtime->current_level=original_level; runtime->party_x=original_x;
        runtime->party_y=original_y; runtime->party_dir=original_dir;
        csb_v1_dungeon_free(&original);
    }
    dungeon.raw_data[target]=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    dungeon.raw_data[target]=2;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    for (size_t i=0;i<sizeof(plain);i+=4)
        changed+=memcmp(plain+i,decorated+i,3)!=0;
    if (changed<20) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* VIDEODRV.C G8151/G8152 are distinct original light rows. A live
     * panoramic session must accept the new row without reopening, and
     * switching back must restore the exact original rendered frame. */
    {
        uint8_t dim[256][3];
        int dim_quads;
        if (!csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,1,dim) ||
            !memcmp(palette,dim,16u*3u) ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,dim,
                projection,plain,sizeof(plain),W*4,&dim_quads) ||
            dim_quads!=quads || !memcmp(plain,decorated,sizeof(plain))) FAIL();
        texture=csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,runtime,dim,projection,&shared_quads);
        if (!texture || shared_quads!=dim_quads) FAIL();
        glBindTexture(GL_TEXTURE_2D,texture);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
        if (glGetError()!=GL_NO_ERROR || memcmp(plain,shared,sizeof(shared)) ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&dim_quads) ||
            memcmp(plain,decorated,sizeof(plain))) FAIL();
        printf("F31%s original light row round trip, CPU/shared equal\n",argv[4]);
    }
    /* PANEL.C F0337 has six light rows. Each must be darker than the one
     * before, and the weakest torchlight, row 4, must still show the room:
     * its original palette keeps about a fifth of the full brightness. */
    {
        double light[6]={0};
        for (int row=0;row<6;++row) {
            uint8_t colors[256][3];
            int row_quads;
            runtime->dungeon_view_palette_index=row;
            if (!csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,row,colors) ||
                !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,colors,
                    projection,plain,sizeof(plain),W*4,&row_quads)) FAIL();
            for (size_t i=0;i<sizeof(plain);i+=4)
                light[row]+=plain[i]+plain[i+1]+plain[i+2];
            if (row && light[row]>=light[row-1]) FAIL();
        }
        runtime->dungeon_view_palette_index=0;
        printf("F31%s light rows: %.3f %.3f %.3f %.3f %.3f\n",argv[4],
            light[1]/light[0],light[2]/light[0],light[3]/light[0],
            light[4]/light[0],light[5]/light[0]);
        if (light[4]<light[0]*0.12 || light[4]>light[0]*0.30) FAIL();
    }
    /* F0124 C00: Thieves' Eye opens C041 in the wall straight ahead. The
     * picture changes inside that box only, shows what is behind the wall,
     * leaves the dungeon alone, and closes again without a trace. */
    {
        static uint8_t eye[sizeof(plain)];
        const int step=dungeon.level_offsets[level]+x*dungeon.level_heights[level];
        const uint8_t behind=dungeon.raw_data[step+wall_y-1];
        uint8_t *before=malloc((size_t)dungeon.raw_size);
        /* C041 covers (64,19) to (159,113) of 224x136. The picture is wider
         * than that, with the original view in the middle at full height. */
        const float half=(float)W/2, unit=(float)H/136;
        const int left=(int)(half-49*unit), right=(int)(half+49*unit);
        int eye_quads, outside=0, inside=0, seen=0;
        if (!before) FAIL();
        runtime->party_y=wall_y+1;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&quads)) { free(before); FAIL(); }
        runtime->party_state.Event73CountThievesEye=1;
        memcpy(before,dungeon.raw_data,(size_t)dungeon.raw_size);
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,eye,sizeof(eye),W*4,&eye_quads) || eye_quads!=quads ||
            memcmp(before,dungeon.raw_data,(size_t)dungeon.raw_size)) { free(before); FAIL(); }
        free(before);
        /* The edges of the box are smoothed, so a pixel just outside may round
         * the other way. One step of 255 is no trace of the hole. */
        for (int i=0;i<W*H;++i) if (abs(eye[4*i]-plain[4*i])>1 ||
                abs(eye[4*i+1]-plain[4*i+1])>1 || abs(eye[4*i+2]-plain[4*i+2])>1) {
            const int px=i%W, py=i/W;
            if (px<left || px>right || py<(int)(18*unit) || py>(int)(115*unit)) ++outside;
            else ++inside;
        }
        if (outside || inside<2000) FAIL();
        texture=csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,runtime,palette,projection,&shared_quads);
        if (!texture || shared_quads!=quads) FAIL();
        glBindTexture(GL_TEXTURE_2D,texture);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
        if (glGetError()!=GL_NO_ERROR || memcmp(eye,shared,sizeof(shared))) FAIL();
        dungeon.raw_data[step+wall_y-1]=0; /* a second wall behind the first */
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&eye_quads)) FAIL();
        for (int i=0;i<W*H;++i) seen+=memcmp(decorated+4*i,eye+4*i,3)!=0;
        if (seen<1000) FAIL();
        dungeon.raw_data[step+wall_y-1]=behind;
        runtime->party_state.Event73CountThievesEye=0;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&eye_quads) ||
            memcmp(decorated,plain,sizeof(plain))) FAIL();
        runtime->party_y=y;
        printf("F31%s Thieves' Eye: %d pixels open, %d follow the square behind\n",
            argv[4],inside,seen);
    }
    /* F0111 cuts C16 into the door bitmap before it draws the panel. The hole
     * stays in the door and goes up with it, or to both sides of a split door. */
    {
        static const int step_x[4]={0,1,0,-1}, step_y[4]={-1,0,1,0};
        static uint8_t eye[sizeof(plain)];
        const int home_dir=runtime->party_dir;
        CSB_V1_DungeonData real={0};
        const float half=(float)W/2, unit=(float)H/136;
        int kinds=0;
        if (csb_v1_dungeon_load_from_file(&real,argv[1]) ||
            csb_v1_dungeon_initialize_new_game_sft_pc34(&real) ||
            csb_v1_dungeon_initialize_new_game_things_pc34(&real)) FAIL();
        runtime->dungeon_handle=&real;
        for (int l=0;l<real.level_count && kinds!=3;++l)
        for (int s=0;s<real.level_widths[l]*real.level_heights[l] && kinds!=3;++s) {
            const int height=real.level_heights[l], width=real.level_widths[l];
            const int door_x=s/height, door_y=s%height, at=real.level_offsets[l]+s;
            const uint8_t raw=real.raw_data[at];
            /* Bit 3 is set when the door runs across the way north. */
            const int dir=raw&8 ? 0 : 3;
            const int from_x=door_x-step_x[dir], from_y=door_y-step_y[dir];
            int cut[5]={0}, rows[5]={0}, wide[5]={0};
            if (raw>>5!=4 || from_x<0 || from_y<0 || from_x>=width || from_y>=height ||
                real.raw_data[real.level_offsets[l]+from_x*height+from_y]>>5!=1) continue;
            runtime->current_level=l; runtime->party_x=from_x; runtime->party_y=from_y; runtime->party_dir=dir;
            for (int state=1;state<=4;++state) {
                int eye_quads, first=W, last=0;
                double sum=0;
                real.raw_data[at]=(uint8_t)((raw&~7)|state);
                if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                        projection,plain,sizeof(plain),W*4,&quads)) FAIL();
                runtime->party_state.Event73CountThievesEye=1;
                if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                        projection,eye,sizeof(eye),W*4,&eye_quads) || eye_quads!=quads) FAIL();
                runtime->party_state.Event73CountThievesEye=0;
                for (int i=0;i<W*H;++i) if (memcmp(eye+4*i,plain+4*i,3)) {
                    const int px=i%W, py=i/W;
                    /* The opening is 96x88 pixels from (64,17). */
                    if (px<(int)(half-50*unit) || px>(int)(half+50*unit) ||
                        py<(int)(15*unit) || py>(int)(107*unit)) FAIL();
                    ++cut[state]; sum+=py;
                    if (px<first) first=px;
                    if (px>last) last=px;
                }
                rows[state]=cut[state] ? (int)(sum/cut[state]) : 0;
                wide[state]=last-first;
            }
            real.raw_data[at]=raw;
            printf("F31%s Thieves' Eye in the door at %d,%d,%d: %d %d %d %d pixels, rows %d %d %d %d, width %d to %d\n",
                argv[4],l,door_x,door_y,cut[1],cut[2],cut[3],cut[4],rows[1],rows[2],rows[3],rows[4],
                wide[4],wide[3]);
            if (cut[4]<1000 || cut[3]<300 || !cut[2] || cut[1]>=cut[4]) FAIL();
            /* A rising door lifts the hole, a split one pulls it apart. */
            if (rows[3]<rows[4]-4) kinds|=1;
            else if (wide[3]>wide[4]+4) kinds|=2;
            else FAIL();
        }
        if (!kinds) FAIL();
        csb_v1_dungeon_free(&real);
        runtime->dungeon_handle=&dungeon; runtime->current_level=level;
        runtime->party_x=x; runtime->party_y=y; runtime->party_dir=home_dir;
    }
    /* F0172 skips random F0171 decoration on closed fake walls. Explicit
     * C03 still selects the ornament on the matching face. */
    /* Bit 1 would allow the selected random ordinary-wall ornament. */
    dungeon.raw_data[target]=0xc2u;
    if (csb_v1_wall_aspect_inscription_ordinal_callback(
            runtime,x,wall_y,10,NULL)!=0 ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    if (!install_front_sensor(&dungeon,level,x,wall_y) ||
        csb_v1_wall_aspect_inscription_ordinal_callback(
            runtime,x,wall_y,10,NULL)!=5 ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    size_t fake_changed=0;
    for (size_t i=0;i<sizeof(plain);i+=4)
        fake_changed+=memcmp(plain+i,decorated+i,3)!=0;
    if (fake_changed<20) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* The same C03 on a different face must not decorate this face. */
    int column=x;
    for (int l=0;l<level;++l) column+=dungeon.level_widths[l];
    int column_offset=44+dungeon.level_count*16+column*2;
    int first_index=(int)read16(dungeon.raw_data+column_offset);
    for (int yy=0;yy<wall_y;++yy)
        if (dungeon.raw_data[dungeon.level_offsets[level]+x*dungeon.level_heights[level]+yy]&0x10)
            ++first_index;
    int first_offset=dungeon.square_first_thing_base+first_index*2;
    write16(dungeon.raw_data+first_offset,(1u<<14)|(3u<<10));
    if (csb_v1_wall_aspect_inscription_ordinal_callback(
            runtime,x,wall_y,10,NULL)!=0 ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads) ||
        memcmp(plain,decorated,sizeof(plain))) FAIL();
    write16(dungeon.raw_data+first_offset,(2u<<14)|(3u<<10));
    /* A later zero assignment clears the face even with random decoration
     * enabled. An open fake wall has no wall surface for the same sensor. */
    write16(dungeon.raw_data+dungeon.thing_data_bases[3]+4,0);
    if (csb_v1_wall_aspect_inscription_ordinal_callback(
            runtime,x,wall_y,10,NULL)!=0 ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads) ||
        memcmp(plain,decorated,sizeof(plain))) FAIL();
    write16(dungeon.raw_data+dungeon.thing_data_bases[3]+4,0x1000u);
    dungeon.raw_data[target]=0xd4u;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    dungeon.raw_data[target]=0xc4u;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads) ||
        memcmp(plain,decorated,sizeof(plain))) FAIL();
    printf("F31%s closed fake wall explicit sensor: %zu changed pixels; "
           "random, zero and open suppressed\n",argv[4],fake_changed);
    dungeon.raw_data[target]=2;
    /* F0107 draws G0192 alcoves (1..3) and G0193 fountain (35)
     * through the ordinary source bitmap path. Force an explicit C03
     * because F0171 does not randomly place alcoves. */
    dungeon.raw_data[target]=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_front_sensor(&dungeon,level,x,wall_y)) FAIL();
    dungeon.raw_data[target]=0x10u; /* ordinary wall with explicit C03 */
    const int specials[]={1,2,3,35};
    for (size_t j=0;j<sizeof(specials)/sizeof(specials[0]);++j) {
        dungeon.raw_data[ornament_offset]=(uint8_t)specials[j];
        if (csb_v1_wall_aspect_inscription_ordinal_callback(
                runtime,x,wall_y,10,NULL)!=specials[j]+1 ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
        size_t pixels=0;
        for (size_t i=0;i<sizeof(plain);i+=4)
            pixels+=memcmp(plain+i,decorated+i,3)!=0;
        if (pixels<20) FAIL();
        texture=csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,runtime,palette,projection,&shared_quads);
        if (!texture || shared_quads!=quads) FAIL();
        glBindTexture(GL_TEXTURE_2D,texture);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
        if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
        printf("F31%s wall special %d: %zu changed pixels, CPU/shared equal\n",
            argv[4],specials[j],pixels);
    }
    /* Global zero is the unreadable plaque. Without a text Thing the
     * whole plaque hangs there, since F0107 has no lines to cut it by. */
    dungeon.raw_data[ornament_offset]=0;
    {
        size_t pixels=0;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
        for (size_t i=0;i<sizeof(plain);i+=4)
            pixels+=memcmp(plain+i,decorated+i,3)!=0;
        if (pixels<20) FAIL();
    }
    dungeon.raw_data[target]=2;
    dungeon.raw_data[ornament_offset]=4;
    /* A player can stand inside an imaginary fake wall. It must not
     * enclose the virtual camera. Use the same source map and materials
     * for the corridor and occupied-wall frames. */
    {
        int center=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y;
        uint8_t saved_center=dungeon.raw_data[center];
        uint8_t saved_target=dungeon.raw_data[target];
        dungeon.map_random_wall_ornament_count[level]=0;
        dungeon.raw_data[target]=0;
        dungeon.raw_data[center]=0x20;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&quads)) FAIL();
        dungeon.raw_data[center]=0xc1;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads) ||
            memcmp(plain,decorated,sizeof(plain))) FAIL();
        /* A closed imaginary wall in another square still renders solid. */
        dungeon.raw_data[target]=0xc0;
        if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&quads)) FAIL();
        dungeon.raw_data[target]=0xc1;
        if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads) ||
            memcmp(plain,decorated,sizeof(plain))) FAIL();
        dungeon.raw_data[target]=0;
        /* The narrow source-framed path must use the same camera rule.
         * Check every heading with the actual F31 square and materials.
         * A non-imaginary closed fake wall remains solid. */
        for (int heading=0;heading<4;++heading) {
            runtime->party_dir=heading;
            dungeon.raw_data[center]=0x20;
            if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                    projection,plain,sizeof(plain),W*4,&quads)) FAIL();
            dungeon.raw_data[center]=0xc1;
            if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                    projection,decorated,sizeof(decorated),W*4,&quads) ||
                memcmp(plain,decorated,sizeof(plain))) FAIL();
            dungeon.raw_data[center]=0xc0;
            if (!csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                    projection,decorated,sizeof(decorated),W*4,&quads) ||
                !memcmp(plain,decorated,sizeof(plain))) FAIL();
        }
        runtime->party_dir=0;
        dungeon.raw_data[center]=0xc0;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads) ||
            !memcmp(plain,decorated,sizeof(plain))) FAIL();
        dungeon.raw_data[center]=saved_center;
        dungeon.raw_data[target]=saved_target;
    }
    printf("F31%s controlled wall decal: %zu changed pixels, CPU/shared equal\n",
           argv[4],changed);
    result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (profile.runtime.dungeon_handle) {
        profile.runtime.dungeon_handle=NULL;
        csb_v1_runtime_cleanup(&profile.runtime);
    }
    free(other); csb_v1_dungeon_free(&dungeon); free(graphics); free(exe);
    return result;
}
