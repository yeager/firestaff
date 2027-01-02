/* Capture CSB Modern views of the original dungeon.
 * The output holds original graphics. Keep it out of Git. */
#include <SDL3/SDL.h>
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v22_scene_source.h"
#include "csb_v22_gl_sculpt.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_wide_present.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned read16(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static void write16(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}

/* Put a spell in flight (0x80 to 0x87) or an explosion (type 0 to 40) on a
 * square, in the spare record at the end of raw_data. With spell -1, put a
 * thing of the dungeon on the floor. */
static int add_effect(CSB_V1_DungeonData *d,int record,int level,int x,int y,
                      int spell,int what,int cell)
{
    const int type=spell?14:15;
    int column=x,columns=0,square=d->level_offsets[level]+x*d->level_heights[level]+y;
    for(int l=0;l<level;l++)column+=d->level_widths[l];
    for(int l=0;l<d->level_count;l++)columns+=d->level_widths[l];
    uint8_t *counts=d->raw_data+44+d->level_count*16;
    int index=(int)read16(counts+column*2);
    for(int row=0;row<y;row++)
        index+=(d->raw_data[square-y+row]&0x10)!=0;
    uint8_t *first=d->raw_data+d->square_first_thing_base;
    uint8_t *link=first+index*2;
    /* Last on the square, as F0163 links it. A door must stay first. */
    if(d->raw_data[square]&0x10){
        while(read16(link)!=0xfffeu){
            const uint8_t *thing=csb_v1_dungeon_get_thing_record(d,
                (uint16_t)read16(link),NULL,NULL,NULL);
            if(!thing)return 0;
            link=d->raw_data+(thing-d->raw_data);
        }
    }else{
        memmove(first+index*2+2,first+index*2,
                (size_t)(d->square_first_thing_count-index-1)*2u);
        for(int c=column+1;c<columns;c++)write16(counts+c*2,read16(counts+c*2)+1u);
        d->raw_data[square]|=0x10;
    }
    if(spell<0){
        /* A thing of the dungeon lies here instead of where it was. */
        uint8_t *thing=(uint8_t *)(uintptr_t)csb_v1_dungeon_get_thing_record(d,
            (uint16_t)what,NULL,NULL,NULL);
        if(!thing)return 0;
        write16(link,((unsigned)what&0x3fffu)|(unsigned)cell<<14);
        write16(thing,0xfffeu);
        return 1;
    }
    write16(link,(unsigned)type<<10|(unsigned)cell<<14);
    d->thing_data_bases[type]=record;
    d->thing_type_counts[type]=1;
    write16(d->raw_data+record,0xfffeu);
    write16(d->raw_data+record+2,spell?(what>0xff?0u:0xff00u)|(unsigned)what:0xc080u|(unsigned)what);
    write16(d->raw_data+record+4,0x80c0u);
    write16(d->raw_data+record+6,0xffffu);
    return 1;
}

int main(int argc,char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch={0};
    CSB_V1_FmtownsGameHandoffReceipt *receipt=calloc(1,sizeof(*receipt));
    CSB_V1_FmtownsStartupState *startup=calloc(1,sizeof(*startup));
    CSB_V22_GLViewport viewport={0};
    uint8_t palette[256][3];
    float projection[16];
    int failed=0;
    if(argc<6 || !receipt || !startup){
        fprintf(stderr,"Usage: %s [EDITION=]MEDIA_DIR OUTPUT_DIR WIDTH HEIGHT "
                "NAME:LEVEL:X:Y:DIR:PALETTE[:s|e|f|t|a|cHEX:STEPS]...\n"
                "EDITION is fmtowns-en (default), fmtowns-prison, fmtowns-ja, amiga31-en, amiga31-multi,\n"
                "amiga35-en, amiga35-multi or st.\n"
                "s80 is a fireball in flight, e0 its explosion, STEPS ahead.\n"
                "s1400 is the first weapon record in flight, f1400 lies on the floor.\n"
                "t1:0 is Thieves' Eye, which opens a hole in the wall or door ahead.\n"
                "a1:0 shows every creature as it strikes, cHEX:0 as creature type HEX (cHEX:1 strikes too).\n"
                "Add 'map' as a case to print the open squares, 'groups' for the creatures.\n",argv[0]);
        return 2;
    }
    const int width=atoi(argv[3]),height=atoi(argv[4]);
    /* MINI.DAT holds the campaign as a saved game. DUNGEON.DAT is only
     * the prison, so load the campaign as the game does for "resume". */
    static const struct {const char *name;CSB_V1_VariantId variant;} editions[]={
        {"fmtowns-prison=",CSB_V1_VARIANT_FMTOWNS_EN},
        {"fmtowns-en=",CSB_V1_VARIANT_FMTOWNS_EN},{"fmtowns-ja=",CSB_V1_VARIANT_FMTOWNS_JA},
        {"amiga31-en=",CSB_V1_VARIANT_AMIGA31_EN},{"amiga31-multi=",CSB_V1_VARIANT_AMIGA31_MULTI},
        {"amiga35-en=",CSB_V1_VARIANT_AMIGA35_EN},{"amiga35-multi=",CSB_V1_VARIANT_AMIGA35_MULTI},
        {"st=",CSB_V1_VARIANT_ST21_EN}};
    CSB_V1_VariantId variant=CSB_V1_VARIANT_FMTOWNS_EN;
    const char *media=argv[1];
    for(size_t i=0;i<sizeof(editions)/sizeof(editions[0]);i++)
        if(!strncmp(media,editions[i].name,strlen(editions[i].name))){
            variant=editions[i].variant;media+=strlen(editions[i].name);break;
        }
    const int towns=csb_v22_scene_variant_fmtowns((int)variant) &&
        strncmp(argv[1],"fmtowns-prison=",15)!=0;
    if(!csb_v1_boot_startup_launch_alloc_with_variant_pc34(media,NULL,NULL,NULL,NULL,
           variant,&launch) || !launch.profile ||
       !csb_v22_scene_source_prepare(launch.profile)){
        fprintf(stderr,"Original media rejected\n");
        return 1;
    }
    /* The other editions keep the campaign on their utility disk, so they
     * show the prison of DUNGEON.DAT. With FIRESTAFF_CSB_CAPTURE_CAMPAIGN
     * set to the FM Towns files, they show that campaign with their own
     * pictures, so that the editions can be compared view by view. */
    const char *borrowed=towns?NULL:SDL_getenv("FIRESTAFF_CSB_CAPTURE_CAMPAIGN");
    /* A clock in milliseconds shows moving things at that time. */
    const char *clock=SDL_getenv("FIRESTAFF_CAPTURE_CLOCK_MS");
    if(clock)csb_v22_sculpt_set_clock(strtoull(clock,NULL,10));
    CSB_V1_BootStartupLaunch_PC34 campaign={0};
    if(borrowed && !csb_v1_boot_startup_launch_alloc_with_variant_pc34(borrowed,NULL,NULL,NULL,
           NULL,CSB_V1_VARIANT_FMTOWNS_EN,&campaign)){
        fprintf(stderr,"Original campaign rejected\n");
        return 1;
    }
    if((towns || borrowed) && (!csb_v1_fmtowns_game_handoff_open(
           borrowed?campaign.profile:launch.profile,
           towns && variant==CSB_V1_VARIANT_FMTOWNS_JA ? CSB_FMTOWNS_SWITCH_JAPANESE :
               CSB_FMTOWNS_SWITCH_ENGLISH,receipt) ||
       !csb_v1_fmtowns_game_load_startup_state(receipt,startup) ||
       !csb_v1_fmtowns_game_apply_startup_state(startup,&launch.profile->runtime))){
        fprintf(stderr,"Original media rejected\n");
        return 1;
    }
    printf("variant %d\n",(int)launch.profile->variant_id);
    CSB_V1_RuntimeProfile *runtime=&launch.profile->runtime;
    CSB_V1_DungeonData *dungeon=runtime->dungeon_handle;
    const int spare=dungeon->raw_size;
    uint8_t *grown=realloc(dungeon->raw_data,(size_t)spare+16u);
    uint8_t *saved=malloc((size_t)spare+16u);
    if(!grown || !saved)return 1;
    dungeon->raw_data=grown;dungeon->raw_size=spare+16;
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    setvbuf(stdout,NULL,_IOLBF,0);
    SDL_Window *window=SDL_CreateWindow("CSB capture",32,32,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    SDL_GLContext context=window?SDL_GL_CreateContext(window):NULL;
    const size_t bytes=(size_t)width*height*4u;
    uint8_t *pixels=malloc(bytes);
    /* From 16:10 the game continues the original view on all sides. */
    CSB_V22_WideFrame frame;
    const int viewport_y=launch.profile->variant_id==CSB_V1_VARIANT_FMTOWNS_JA?31:33;
    if(csb_v22_wide_frame_build(width,height,0,viewport_y,100,&frame))
        memcpy(projection,frame.projection,sizeof(projection));
    else if(!csb_v22_source_projection(width,height,projection))return 1;
    if(!context || !pixels)return 1;
    for(int i=5;i<argc;i++){
        char name[64],path[1024];
        int level,x,y,direction,light,quads=0,steps=0;
        unsigned what=0;
        char effect=0;
        if(!strcmp(argv[i],"map")){
            for(int l=0;l<dungeon->level_count;l++){
                printf("level %d\n",l);
                for(int row=0;row<dungeon->level_heights[l];row++){
                    for(int col=0;col<dungeon->level_widths[l];col++)
                        putchar("# ofs%t."[dungeon->raw_data[dungeon->level_offsets[l]+
                            col*dungeon->level_heights[l]+row]>>5]);
                    putchar('\n');
                }
            }
            continue;
        }
        if(!strcmp(argv[i],"groups")){
            for(int l=0;l<dungeon->level_count;l++){
                (void)csb_v1_runtime_f0194_remove_all_active_groups_pc34(runtime);
                runtime->current_level=l;
                csb_v1_runtime_f0195_group_add_all_active_groups(runtime);
                for(int g=0;g<CSB_V1_RUNTIME_ACTIVE_GROUP_CAP;g++){
                    const CSB_V1_RuntimeActiveGroupState *group=&runtime->active_group_state[g];
                    const int at=dungeon->thing_data_bases[4]+(group->group_thing&0x3ff)*16;
                    if(group->valid && at>=0 && at+16<=spare)
                        printf("group %d:%d:%d type %d\n",l,group->map_x,group->map_y,
                               dungeon->raw_data[at+4]);
                }
            }
            continue;
        }
        if(sscanf(argv[i],"%63[^:]:%d:%d:%d:%d:%d:%c%x:%d",name,&level,&x,&y,&direction,&light,
                  &effect,&what,&steps)<6 ||
           level<0 || level>=dungeon->level_count || x<0 || y<0 ||
           x>=dungeon->level_widths[level] || y>=dungeon->level_heights[level]){
            fprintf(stderr,"Bad case %s\n",argv[i]);failed=1;continue;
        }
        /* A new level puts the old creatures to sleep and wakes its own
         * (GROUP1.C F0194 and F0195). */
        if(level!=runtime->current_level){
            if(!csb_v1_runtime_f0194_remove_all_active_groups_pc34(runtime))
                fprintf(stderr,"%s: creatures of the old level stay\n",name);
            runtime->current_level=level;
            csb_v1_runtime_f0195_group_add_all_active_groups(runtime);
        }
        runtime->party_x=x;runtime->party_y=y;
        runtime->party_dir=direction&3;runtime->dungeon_view_palette_index=light;
        const int bases[2]={dungeon->thing_data_bases[14],dungeon->thing_data_bases[15]};
        const int counts[2]={dungeon->thing_type_counts[14],dungeon->thing_type_counts[15]};
        memcpy(saved,dungeon->raw_data,(size_t)spare+16u);
        if(!strncmp(name,"door",4) && name[4]>='0' && name[4]<='5'){
            /* "door2" puts every door of the level in state 2. */
            uint8_t *square=dungeon->raw_data+dungeon->level_offsets[level];
            const int squares=dungeon->level_widths[level]*dungeon->level_heights[level];
            for(int n=0;n<squares;n++)
                if(square[n]>>5==4)square[n]=(uint8_t)((square[n]&~7u)|(unsigned)(name[4]-'0'));
        }
        runtime->party_state.Event73CountThievesEye=effect=='t';
        uint8_t aspects[CSB_V1_RUNTIME_ACTIVE_GROUP_CAP][4];
        for(int g=0;g<CSB_V1_RUNTIME_ACTIVE_GROUP_CAP;g++){
            memcpy(aspects[g],runtime->active_group_state[g].aspect,4u);
            for(int m=0;m<4 && (effect=='a' || (effect=='c' && steps));m++)
                runtime->active_group_state[g].aspect[m]|=0x80u;
            const int at=dungeon->thing_data_bases[4]+
                (runtime->active_group_state[g].group_thing&0x3ff)*16;
            if(effect=='c' && runtime->active_group_state[g].valid && at>=0 && at+16<=spare)
                dungeon->raw_data[at+4]=(uint8_t)what;
        }
        if(effect=='s' || effect=='e' || effect=='f'){
            static const int ahead[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
            const int ex=x+ahead[direction&3][0]*steps,ey=y+ahead[direction&3][1]*steps;
            if(ex<0 || ey<0 || ex>=dungeon->level_widths[level] ||
               ey>=dungeon->level_heights[level] ||
               !add_effect(dungeon,spare,level,ex,ey,effect=='s'?1:effect=='f'?-1:0,(int)what,
                   /* A rebirth lies in the alcove that faces the party. */
                   effect=='f' || (effect!='s' && what>=100)?(direction+2)&3:0))
                fprintf(stderr,"%s: effect not added\n",name);
        }
        csb_v22_gl_viewport_close(&viewport);
        const Uint64 start=SDL_GetTicksNS();
        const int drawn=csb_v22_scene_base_palette_rgb6(launch.profile,light,palette) &&
            csb_v22_gl_viewport_open_scaled(&viewport,width,height,1.0f,launch.profile,palette) &&
            csb_v22_gl_viewport_draw_wide_contents(&viewport,launch.profile,runtime,palette,
               projection,pixels,bytes,width*4,&quads);
        memcpy(dungeon->raw_data,saved,(size_t)spare+16u);
        for(int g=0;g<CSB_V1_RUNTIME_ACTIVE_GROUP_CAP;g++)
            memcpy(runtime->active_group_state[g].aspect,aspects[g],4u);
        for(int k=0;k<2;k++){
            dungeon->thing_data_bases[14+k]=bases[k];
            dungeon->thing_type_counts[14+k]=counts[k];
        }
        if(!drawn){
            fflush(stdout);fprintf(stderr,"%s: not drawn\n",name);failed=1;continue;
        }
        SDL_Surface *shot=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_RGBA32,pixels,width*4);
#if SDL_VERSION_ATLEAST(3,4,0)
        snprintf(path,sizeof(path),"%s/%s.png",argv[2],name);
        if(!shot || !SDL_SavePNG(shot,path))failed=1;
#else
        snprintf(path,sizeof(path),"%s/%s.bmp",argv[2],name);
        if(!shot || !SDL_SaveBMP(shot,path))failed=1;
#endif
        else printf("%s: %d quads, %.0f ms\n",name,quads,(SDL_GetTicksNS()-start)/1e6);
        SDL_DestroySurface(shot);
    }
    csb_v22_gl_viewport_close(&viewport);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    free(saved);free(pixels);free(receipt);free(startup);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    return failed;
}
