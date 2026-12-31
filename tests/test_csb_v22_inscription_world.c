#include "csb_v22_inscription_world.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_wall_ornament_clip.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put16(uint8_t *p,unsigned v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }

/* The text of every visible face reads from left to right and lies in the
 * plane of that face. The party sees the same letters from the front. */
static int check_faces(CSB_V1_BootProfile *p,const CSB_V22_InscriptionWorld *front,
                       uint8_t *raw,const uint8_t *font,size_t font_size,
                       int width,int plaque)
{
    static const struct { int face,depth,lateral,cell; float x,z; } views[]={
        {CSB_V22_WALL_ORNAMENT_FRONT,1,0,2,0.0f,-0.5f},
        {CSB_V22_WALL_ORNAMENT_FRONT,2,0,2,0.0f,-1.5f},
        {CSB_V22_WALL_ORNAMENT_FRONT,2,1,2,1.0f,-1.5f},
        {CSB_V22_WALL_ORNAMENT_RIGHT,1,-1,1,-0.5f,-1.0f},
        {CSB_V22_WALL_ORNAMENT_LEFT,1,1,3,0.5f,-1.0f}};
    static CSB_V22_InscriptionWorld text;
    for (size_t i=0;i<sizeof(views)/sizeof(views[0]);++i) {
        CSB_V22_WideCell cell={views[i].depth,views[i].lateral,0,0,0x10};
        CSB_V22_WallClippedOrnament clip;
        CSB_V22_WallOrnamentWorld world={0};
        const int side=views[i].face==CSB_V22_WALL_ORNAMENT_FRONT ? 0 :
                       views[i].face==CSB_V22_WALL_ORNAMENT_RIGHT ? 1 : -1;
        p->runtime.party_x=1; p->runtime.party_y=2;
        cell.map_x=1+cell.lateral; cell.map_y=2-cell.depth;
        memset(raw,0,9); raw[cell.map_x*3+cell.map_y]=0x10;
        put16(raw+60,0); put16(raw+62,0); put16(raw+64,0);
        put16(raw+66,((unsigned)views[i].cell<<14)|(2u<<10));
        if (!csb_v22_inscription_face_build(p,&cell,(CSB_V22_WallOrnamentFace)views[i].face,
                font,font_size,width,plaque,NULL,NULL,&text) ||
            memcmp(text.pixels,front->pixels,sizeof(text.pixels)) ||
            text.left>front->left || text.right<front->right) return 0;
        const float across=side ? -side*(text.position[1][2]-text.position[0][2])
                                : text.position[1][0]-text.position[0][0];
        const float middle=0.5f*(text.position[0][side ? 2 : 0]+text.position[1][side ? 2 : 0]);
        if (across<=0.0f || text.position[0][1]<=text.position[3][1] ||
            fabsf(text.position[0][side ? 0 : 2]-(side ? views[i].x : views[i].z))>0.00001f ||
            fabsf(middle-(side ? views[i].z : views[i].x))>0.02f) return 0;
        world.normal[side ? 0 : 2]=side<0 ? -1.0f : 1.0f;
        memcpy(world.position,text.position,sizeof(world.position));
        memcpy(world.uv,text.uv,sizeof(world.uv));
        memcpy(world.q,text.q,sizeof(world.q));
        if (!csb_v22_wall_ornament_clip(&world,&cell,(CSB_V22_WallOrnamentFace)views[i].face,&clip) ||
            clip.count<4) return 0;
    }
    /* The other sides of the square have no text. */
    CSB_V22_WideCell cell={1,0,1,1,0x10};
    memset(raw,0,9); raw[4]=0x10;
    put16(raw+66,(0u<<14)|(2u<<10));
    return !csb_v22_inscription_face_build(p,&cell,CSB_V22_WALL_ORNAMENT_RIGHT,
        font,font_size,width,plaque,NULL,NULL,&text);
}

static int check_pose(CSB_V1_VariantId variant,uint8_t *layout,size_t layout_size,
                      const uint8_t *font,size_t font_size,int width,int plaque)
{
    static CSB_V1_BootProfile p;
    static CSB_V22_InscriptionWorld world,extra,saved;
    CSB_V1_DungeonData d={0};
    CSB_V22_WideCell cell={1,0,0,1,0x10};
    uint8_t raw[128]={0};
    float proj[16];
    memset(&p,0,sizeof(p));
    csb_v1_runtime_init(&p.runtime,NULL);
    p.variant_id=p.runtime.variant_id=variant;
    p.fmtowns_layout696_bytes=layout;
    p.fmtowns_layout696_size=layout_size;
    p.runtime.dungeon_handle=&d;
    p.runtime.party_x=0; p.runtime.party_y=2; p.runtime.party_dir=0;
    d.level_count=1; d.level_widths[0]=3; d.level_heights[0]=3;
    d.square_bytes=1; d.raw_data=raw; d.raw_size=sizeof(raw);
    d.square_first_thing_base=66; d.square_first_thing_count=1;
    d.thing_data_bases[2]=68; d.thing_type_counts[2]=1;
    d.text_data_base=96; d.text_word_count=3;
    raw[1]=0x10; put16(raw+60,0);
    put16(raw+66,(2u<<14)|(2u<<10)); put16(raw+68,0xfffe); put16(raw+70,1);
    if (variant==CSB_V1_VARIANT_FMTOWNS_JA) {
        put16(raw+96,(29u<<10)|(0u<<5)|28u);
        put16(raw+98,(29u<<10)|(1u<<5)|31u);
    } else {
        put16(raw+96,(0u<<10)|(28u<<5)|1u);
        put16(raw+98,(31u<<10)|(31u<<5)|31u);
    }
    if (!csb_v22_inscription_world_build(&p,&cell,font,font_size,width,plaque,
                                         NULL,NULL,&world) ||
        !csb_v22_source_projection(224,136,proj)) return 0;
    if (world.left>=world.right || world.top>=world.bottom) return 0;
    if (variant==CSB_V1_VARIANT_FMTOWNS_EN) {
        int ax[4],ay[4];
        if (!csb_v1_inscription_media720_f0635_lines(layout,layout_size,0,ax,ay))
            return 0;
        /* First native glyph is A (index 0), centered on C1000. */
        for (int row=0;row<8;++row) for (int col=0;col<8;++col) {
            int x=ax[0]-4+col,y=ay[0]-7+row;
            uint8_t colour=font[row*width+col];
            if (x>=0 && x<224 && y>=0 && y<136 &&
                world.pixels[y*224+x]!=(colour==10 ? CSB_V22_INSCRIPTION_CLEAR : colour))
                return 0;
        }
    }
    for (int i=0;i<4;++i) {
        float w=proj[11]*world.position[i][2]+proj[15];
        float x=(proj[0]*world.position[i][0]+proj[12])/w;
        float y=(proj[5]*world.position[i][1]+proj[9]*world.position[i][2]+proj[13])/w;
        int px=(i==1 || i==2) ? world.right : world.left;
        int py=i>=2 ? world.bottom : world.top;
        if (fabsf((x+1)*112-px)>0.001f || fabsf((1-y)*68-py)>0.001f ||
            fabsf(world.q[i]-w)>0.00001f) return 0;
    }
    /* Same source wall in the adjacent lateral lane. Only the synthetic
     * selector moves; the original font and layout remain unchanged. */
    raw[1]=0; raw[4]=0x10; cell.lateral=1; cell.map_x=1;
    put16(raw+60,0); put16(raw+62,0);
    if (!csb_v22_inscription_world_build(&p,&cell,font,font_size,width,plaque,
                                        NULL,NULL,&extra) ||
        memcmp(world.pixels,extra.pixels,sizeof(world.pixels))) return 0;
    for (int i=0;i<4;++i)
        if (fabsf(extra.position[i][0]-world.position[i][0]-1)>0.00001f ||
            extra.position[i][1]!=world.position[i][1] ||
            extra.position[i][2]!=world.position[i][2]) return 0;
    saved=extra; cell.depth=2;
    if (csb_v22_inscription_world_build(&p,&cell,font,font_size,width,plaque,
                                        NULL,NULL,&extra) ||
        memcmp(&saved,&extra,sizeof(saved))) return 0;
    if (!check_faces(&p,&world,raw,font,font_size,width,plaque)) return 0;
    p.runtime.dungeon_handle=NULL;
    csb_v1_runtime_cleanup(&p.runtime);
    return 1;
}

int main(int argc,char **argv)
{
    static uint8_t layout[65536],font[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics;
    long n;
    FILE *f;
    int ja,ok;
    if (argc!=3) return 1;
    ja=!strcmp(argv[2],"J");
    f=fopen(argv[1],"rb");
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)n))) { fclose(f); return 1; }
    if (fread(graphics,1,(size_t)n,f)!=(size_t)n) { fclose(f); free(graphics); return 1; }
    fclose(f);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) { free(graphics); return 1; }
    size_t layout_size=receipt.stream_byte_count;
    if (ja) {
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)n,260,
                font,sizeof(font),&receipt)) { free(graphics); return 1; }
        int plaque=receipt.width;
        if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)n,695,
                font,sizeof(font),&receipt) || !receipt.valid) { free(graphics); return 1; }
        ok=check_pose(CSB_V1_VARIANT_FMTOWNS_JA,layout,layout_size,font,
                      receipt.stream_byte_count,0,plaque);
    } else {
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)n,258,
                font,sizeof(font),&receipt)) { free(graphics); return 1; }
        ok=receipt.height==8 && check_pose(CSB_V1_VARIANT_FMTOWNS_EN,layout,layout_size,
               font,(size_t)receipt.width*receipt.height,receipt.width,0);
    }
    free(graphics);
    if (!ok) { fputs("Inscription world check failed\n",stderr); return 1; }
    printf("F31%s controlled native inscription raster and translated plane verified\n",argv[2]);
    return 0;
}
