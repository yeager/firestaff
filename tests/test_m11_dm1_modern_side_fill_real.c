/* Original PC34 maps through the real DM1 Modern presenter on a wide
 * drawable. Every sampled pose must fill both bands and leave the
 * original canvas between them untouched.
 *
 * Optional: FIRESTAFF_SIDE_FILL_STRIDE=1 visits every corridor square,
 * FIRESTAFF_SIDE_FILL_DUMP=<dir> writes images and
 * FIRESTAFF_SIDE_FILL_TIMING=1 prints frame times instead. */
#include "main_loop_m11.h"
#include "m11_dm1_modern_progressive.h"
#include "menu_startup_m12.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "render_sdl_m11.h"
#include "dm1_modern_stage.h"
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_gl_adapter.h"
#endif
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState view;

#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
static Dm1ModernGlAdapter central,side;
static int render_central(void *user,const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
    uint64_t revision,Dm1ModernFrame *frame)
{
    Dm1ModernGlAdapter *adapter=(Dm1ModernGlAdapter *)user;
    int ww,wh;
    M11_Render_GetWindowAndDrawableSize(&ww,&wh,&adapter->drawableWidth,&adapter->drawableHeight);
    adapter->upscaled=M11_Render_GetScaleFilter()==M11_SCALE_FILTER_FSR;
    return dm1_modern_gl_adapter_render(adapter,scene,camera,revision,frame);
}
static int present_central(void *user,const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
    uint8_t *rgba,int stride,float exposure,const Dm1ModernPostFx *post,float history,int cut)
{
    return dm1_modern_gl_adapter_present((Dm1ModernGlAdapter *)user,scene,camera,rgba,stride,
                                          exposure,post,history,cut);
}
static void backend(int enable)
{
    dm1_modern_backend_register(enable?render_central:NULL,&central);
    dm1_modern_backend_register_materials(enable?render_central:NULL,&central);
    dm1_modern_backend_register_present_only(enable?render_central:NULL,&central);
    dm1_modern_backend_register_present(enable?present_central:NULL,&central);
    dm1_modern_backend_register_upscale(enable?dm1_modern_gl_adapter_upscale:NULL,&central);
    dm1_modern_backend_register_lateral(enable?dm1_modern_gl_adapter_lateral_hdr:NULL,&side);
    if(!enable){
        dm1_modern_gl_adapter_destroy(&central);
        dm1_modern_gl_adapter_destroy(&side);
    }
}
#else
static void backend(int enable){(void)enable;}
#endif

static int palette(void)
{
    uint8_t rgb6[256][3];
    return dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view),
            &view.world.dungeon->maps[view.world.party.mapIndex],rgb6) &&
        M11_Render_SetIndexedPaletteRgb6(rgb6)==M11_RENDER_OK;
}

static void place(int map,int x,int z,int direction)
{
    view.world.party.mapIndex=view.world.newPartyMapIndex=view.world.partyMapIndex=map;
    view.world.party.mapX=x;view.world.party.mapY=z;view.world.party.direction=direction;
}

static SDL_Surface *frame(void)
{
    if(!palette())return NULL;
    M11_GameView_Draw(&view,M11_Render_GetFramebuffer(),320,200);
    if(!M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100))return NULL;
    SDL_Surface *raw=SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL);
    if(!raw)return NULL;
    SDL_Surface *rgba=SDL_ConvertSurface(raw,SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    return rgba;
}

/* Percentage of nonblack samples between two columns. */
static int covered(const SDL_Surface *s,int left,int right)
{
    int lit=0,total=0;
    for(int y=0;y<s->h;y+=3){
        const uint8_t *row=(const uint8_t *)s->pixels+(size_t)y*(size_t)s->pitch;
        for(int x=left;x<right;x+=3,total++)
            lit+=row[x*4]||row[x*4+1]||row[x*4+2];
    }
    return total?100*lit/total:0;
}

/* Closed doors in the lanes beside the party (ReDMCSB DUNVIEW.C F0111). They
 * have no ornament, and once were not drawn at all. */
static int side_doors(void)
{
    /* Map, x, y, direction, the panel's zone and the least of its pixels. */
    static const int door[][9]={
        {0,4,10,1,  0,18, 32,86,900},   /* A grate at D1L. */
        {0,2,12,2,164,23, 60,59,1800},  /* Wood at D2R, beside a wall. */
        {0,2,11,2,151,29, 43,38,1500},  /* The same door at D3R. */
        {1,2,16,1, 30,29, 43,38,400}};  /* A grate at D3L. */
    static uint8_t owner[224*136];
    int good=1;
    for(unsigned i=0;i<sizeof(door)/sizeof(door[0]);i++){
        const int *d=door[i];
        int inside=0,outside=0;
        place(d[0],d[1],d[2],d[3]);
        SDL_Surface *shown=frame();
        SDL_DestroySurface(shown);
        if(!shown || !M11_GameView_CopyDm1ModernProgressiveDoorOwners(&view,owner,sizeof(owner)))
            memset(owner,0,sizeof(owner));
        for(int y=0;y<136;y++)for(int x=0;x<224;x++)if(owner[y*224+x]){
            const int in=x>=d[4] && x<d[4]+d[6] && y>=d[5] && y<d[5]+d[7];
            inside+=in;outside+=!in;
        }
        if(inside<d[8] || outside){
            fprintf(stderr,"side door map=%d x=%d y=%d dir=%d: %d pixels, %d outside\n",
                    d[0],d[1],d[2],d[3],inside,outside);
            good=0;
        }
    }
    return good;
}

/* At the edge of a map only the stone beyond the grid fills the lower corners
 * of the bands. They once kept the single color of an empty picture. */
static int map_edges(void)
{
    static const int edge[][4]={{1,0,0,1},{1,0,0,2},{1,1,0,1}};
    int good=1;
    for(unsigned i=0;i<sizeof(edge)/sizeof(edge[0]);i++){
        const int *e=edge[i];
        place(e[0],e[1],e[2],e[3]);
        SDL_Surface *s=frame();
        int plain=0;
        for(int x=0;s && x+40<=s->w;x+=40){
            if(x+40>350 && x<930)continue;
            const uint8_t *first=(const uint8_t *)s->pixels+(size_t)(s->h-20)*(size_t)s->pitch+x*4;
            int same=1;
            for(int y=0;same && y<16;y++)for(int k=0;same && k<40;k++)
                same=!memcmp(first+(size_t)y*(size_t)s->pitch+k*4,first,3);
            plain+=same;
        }
        if(!s || plain){
            fprintf(stderr,"map edge map=%d x=%d y=%d dir=%d: %d empty blocks\n",
                    e[0],e[1],e[2],e[3],plain);
            good=0;
        }
        SDL_DestroySurface(s);
    }
    return good;
}

/* A creature on the square beside the party stands in the side view with its
 * whole body: a Ghost of map 3 to the left. */
static int beside_party(void)
{
    struct DungeonThings_Compat *things=view.world.things;
    const int groups=things->groupCount;
    int top=0,bottom=-1;
    const int light=view.world.magic.magicalLightAmount;
    place(3,28,17,0);
    view.world.magic.magicalLightAmount=99;
    SDL_Surface *with=frame();
    things->groupCount=0;
    SDL_Surface *without=frame();
    things->groupCount=groups;
    view.world.magic.magicalLightAmount=light;
    for(int y=0;with && without && y<with->h;y++){
        const uint8_t *a=(const uint8_t *)with->pixels+(size_t)y*(size_t)with->pitch;
        const uint8_t *b=(const uint8_t *)without->pixels+(size_t)y*(size_t)without->pitch;
        int changed=0;
        for(int x=0;x<340*4;x++)changed+=abs(a[x]-b[x])>24;
        if(changed<8)continue;
        if(bottom<0)top=y;
        bottom=y;
    }
    const int good=with && without && bottom-top>with->h/2 && bottom>with->h*2/3;
    if(!good)fprintf(stderr,"creature beside the party covers rows %d to %d of %d\n",top,bottom,with?with->h:0);
    SDL_DestroySurface(with);SDL_DestroySurface(without);
    return good;
}

/* A scroll lies in the altar one lane to the left of map 0, 3 17, as a model
 * in the scene of the band. */
static int alcove_thing(void)
{
    struct DungeonThings_Compat *things=view.world.things;
    const int scrolls=things->scrollCount,light=view.world.magic.magicalLightAmount;
    int left=9999,right=-1,top=9999,bottom=-1,colors=0;
    static uint8_t seen[4096];
    memset(seen,0,sizeof(seen));
    place(0,3,17,2);
    view.world.magic.magicalLightAmount=99;
    SDL_Surface *with=frame();
    things->scrollCount=0;
    SDL_Surface *without=frame();
    things->scrollCount=scrolls;
    view.world.magic.magicalLightAmount=light;
    for(int y=0;with && without && y<with->h;y++){
        const uint8_t *a=(const uint8_t *)with->pixels+(size_t)y*(size_t)with->pitch;
        const uint8_t *b=(const uint8_t *)without->pixels+(size_t)y*(size_t)without->pitch;
        for(int x=0;x<with->w;x++){
            if(abs(a[x*4]-b[x*4])<=24)continue;
            const int color=(a[x*4]>>4)<<8|(a[x*4+1]>>4)<<4|a[x*4+2]>>4;
            if(!seen[color]){seen[color]=1;colors++;}
            if(x<left)left=x;
            if(x>right)right=x;
            if(y<top)top=y;
            if(y>bottom)bottom=y;
        }
    }
    printf("thing in an alcove: %d colors at %d,%d to %d,%d\n",colors,left,top,right,bottom);
    const int good=colors>=40 && right<352 && right-left>=40 && with && top>with->h/2;
    SDL_DestroySurface(with);SDL_DestroySurface(without);
    return good;
}

/* The gold lock on the wall of map 3, 28 8 stands in the left band from 29,6.
 * The shader paints it there as it does in the view, without the raw yellow
 * of the palette. */
static int band_lock(void)
{
    const int light=view.world.magic.magicalLightAmount;
    int gold=0,raw=0;
    place(3,29,6,3);
    view.world.magic.magicalLightAmount=99;
    SDL_Surface *wide=frame();
    view.world.magic.magicalLightAmount=light;
    for(int y=wide?wide->h/4:0;wide && y<wide->h/2;y++){
        const uint8_t *p=(const uint8_t *)wide->pixels+(size_t)y*(size_t)wide->pitch;
        for(int x=0;x<wide->w/5;x++){
            const int r=p[x*4],g=p[x*4+1],b=p[x*4+2];
            raw+=r>150 && g>130 && b<r/4;
            gold+=r>90 && g*10>r*6 && g*10<r*9 && b*2<r;
        }
    }
    printf("lock in a band: %d gold and %d raw yellow pixels\n",gold,raw);
    SDL_DestroySurface(wide);
    return gold>=300 && !raw;
}

/* Pixels that the creatures, armour and potions of a view change inside a part of the frame, in
 * thousandths of its width and height. */
static int creature_pixels(int map,int x,int z,int direction,const int box[4])
{
    struct DungeonThings_Compat *things=view.world.things;
    const int groups=things->groupCount,armours=things->armourCount,potions=things->potionCount,
              light=view.world.magic.magicalLightAmount;
    int covers=0;
    if(map!=view.world.partyMapIndex)(void)F0196_DM1_GROUP_InitializeActiveGroups_Compat(&view.world);
    place(map,x,z,direction);
    /* F0003 activates the groups when the party arrives. */
    const int active=F0195_DM1_GROUP_AddAllActiveGroups_Compat(&view.world);
    view.world.magic.magicalLightAmount=99;
    SDL_Surface *with=frame();
    things->groupCount=things->armourCount=things->potionCount=0;
    SDL_Surface *without=frame();
    things->groupCount=groups;things->armourCount=armours;things->potionCount=potions;
    view.world.magic.magicalLightAmount=light;
    for(int y=with?with->h*box[1]/1000:0;with && without && y<with->h*box[3]/1000;y++){
        const uint8_t *a=(const uint8_t *)with->pixels+(size_t)y*(size_t)with->pitch;
        const uint8_t *b=(const uint8_t *)without->pixels+(size_t)y*(size_t)without->pitch;
        for(int px=with->w*box[0]/1000;px<with->w*box[2]/1000;px++)covers+=abs(a[px*4]-b[px*4])>24;
    }
    printf("creatures of map %d: %d groups, %d pixels\n",map,active,covers);
    SDL_DestroySurface(with);SDL_DestroySurface(without);
    return covers;
}

/* The Oitu of map 11, 0 12 stands in front of a door, and its body covers the
 * door also where the original sprite left it visible. Of the Oitu of 24 13,
 * seen from 21 12, a strip is missing beside the wall when the depth of that
 * wall is wider than its picture. The Beholder three squares from 9, 2 28
 * loses the stalks to a ceiling that hangs too low. From 1, 12 9 the wall
 * ahead hides the boots that lie beside and behind it, but not the flasks in
 * the alcove ahead of 6, 4 2. The left worm ahead of 3, 14 27 has its tail
 * beside the wall, not in it. */
static int whole_creatures(void)
{
    static const int door[4]={275,333,590,600},corner[4]={507,390,517,515},stalks[4]={317,315,360,353},
                     boots[4]={322,520,355,605},
                     flasks[4]={419,525,447,625},
                     tail[4]={327,610,337,694};
    return (creature_pixels(11,0,13,0,door)>=5000) &
           (creature_pixels(11,21,12,1,corner)>=100) &
           (creature_pixels(9,2,28,1,stalks)>=150) &
           (creature_pixels(1,12,9,1,boots)==0) &
           (creature_pixels(6,4,2,3,flasks)>=100) &
           (creature_pixels(3,14,27,0,tail)>=100);
}

/* A map that begins at column or row 0 has its outer walls at -1, and F0172
 * hangs random ornaments there too. The fountain ahead of map 4, 3 0 and the
 * ring beside 11, 0 25 must show in Modern. */
static int edge_ornament(int map,int x,int z,int direction,const int box[4])
{
    struct DungeonMapDesc_Compat *desc=&view.world.dungeon->maps[map];
    const int count=desc->randomWallOrnamentCount,light=view.world.magic.magicalLightAmount;
    int covers=0;
    place(map,x,z,direction);
    view.world.magic.magicalLightAmount=99;
    SDL_Surface *with=frame();
    desc->randomWallOrnamentCount=0;
    SDL_Surface *without=frame();
    desc->randomWallOrnamentCount=count;
    view.world.magic.magicalLightAmount=light;
    for(int y=with?with->h*box[1]/1000:0;with && without && y<with->h*box[3]/1000;y++){
        const uint8_t *a=(const uint8_t *)with->pixels+(size_t)y*(size_t)with->pitch;
        const uint8_t *b=(const uint8_t *)without->pixels+(size_t)y*(size_t)without->pitch;
        for(int px=with->w*box[0]/1000;px<with->w*box[2]/1000;px++)covers+=abs(a[px*4]-b[px*4])>24;
    }
    printf("ornament at the edge of map %d: %d pixels\n",map,covers);
    SDL_DestroySurface(with);SDL_DestroySurface(without);
    return covers;
}

static int edge_ornaments(void)
{
    static const int middle[4]={275,250,590,750};
    return (edge_ornament(4,3,0,0,middle)>=2000) &
           (edge_ornament(11,0,25,3,middle)>=300);
}

/* A model replaces the torch on the wall ahead at map 0, 4 14. It looks
 * neither like the original graphic, which stays without the carved stone,
 * nor like the bare wall on both sides of it. */
static int wall_torch(int canvasX,int canvasW)
{
    static uint8_t mask[224*136];
    const int light=view.world.magic.magicalLightAmount;
    place(0,4,14,3);
    view.world.magic.magicalLightAmount=99;
    SDL_Surface *model=frame();
    const int marked=M11_GameView_CopyDm1ModernFittings(&view,mask,sizeof(mask));
    SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_STONE","0",1);
    SDL_Surface *painted=frame();
    SDL_unsetenv_unsafe("FIRESTAFF_DM1_MODERN_STONE");
    view.world.magic.magicalLightAmount=light;
    double other=0,wall=0;
    int count=0;
    for(int y=0;model && painted && marked && y<136;y++)for(int x=30;x<194;x++)if(mask[y*224+x]){
        /* The view begins 33 rows down in the 320 x 200 page. */
        const int px=canvasX+(2*x+1)*canvasW/640,py=(2*(y+33)+1)*model->h/400;
        const int beside=canvasX+(2*(x+30)+1)*canvasW/640;
        const uint8_t *row=(const uint8_t *)model->pixels+(size_t)py*(size_t)model->pitch;
        const uint8_t *old=(const uint8_t *)painted->pixels+(size_t)py*(size_t)painted->pitch;
        for(int c=0;c<3;c++){
            other+=abs(row[px*4+c]-old[px*4+c])/3.0;
            wall+=abs(row[px*4+c]-row[beside*4+c])/3.0;
        }
        count++;
    }
    const int good=count>100 && other/count>12 && wall/count>12;
    printf("wall torch: %d pixels, %.1f from the graphic, %.1f from the wall\n",
           count,count?other/count:0,count?wall/count:0);
    SDL_DestroySurface(model);SDL_DestroySurface(painted);
    return good;
}

static int same_canvas(const SDL_Surface *a,const SDL_Surface *b,int x,int w)
{
    for(int y=0;y<a->h;y++)
        if(memcmp((const uint8_t *)a->pixels+(size_t)y*(size_t)a->pitch+x*4,
                  (const uint8_t *)b->pixels+(size_t)y*(size_t)b->pitch+x*4,(size_t)w*4u))return 0;
    return 1;
}

static int open_window(int w,int h,int aspect)
{
    M11_Render_Shutdown();
    return M11_Render_Init(w,h,M11_SCALE_FIT)==M11_RENDER_OK &&
        M11_Render_SetDisplayAspectMode(aspect)==M11_RENDER_OK;
}

/* The player's defaults: temporal filter on, scene scale adapting to the
 * frame time. "full" holds the largest scale and "fsr" adapts with the FSR 1
 * scaling filter. A size in the variable, such
 * as FIRESTAFF_SIDE_FILL_TIMING=3840x2160, limits the run to that size.
 * FIRESTAFF_SIDE_FILL_POSE=map,x,z,direction times one still view, for
 * example one with creatures, instead of a turning party, and
 * FIRESTAFF_SIDE_FILL_LIGHT=99 lights that view, with creature shadows.
 * FIRESTAFF_SIDE_FILL_STAGES=1 also prints the mean time of each step. */
static int timing(const char *only)
{
    static const int sizes[][3]={{1920,1080,M11_DISPLAY_ASPECT_16_9},
        {3840,2160,M11_DISPLAY_ASPECT_16_9},{3440,1440,M11_DISPLAY_ASPECT_21_9},
        {3840,1080,M11_DISPLAY_ASPECT_32_9},{5120,1440,M11_DISPLAY_ASPECT_32_9},
        {7680,2160,M11_DISPLAY_ASPECT_32_9}};
    const char *framesText=getenv("FIRESTAFF_SIDE_FILL_FRAMES");
    int frames=framesText?atoi(framesText):40;
    if(frames<1)frames=1;
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++)for(int adaptive=0;adaptive<3;adaptive++){
        char name[32];
        snprintf(name,sizeof(name),"%dx%d",sizes[i][0],sizes[i][1]);
        if(strcmp(only,"1") && strcmp(only,name))continue;
        if(!open_window(sizes[i][0],sizes[i][1],sizes[i][2]))return 0;
        SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_DYNAMIC_SCALE",adaptive?"1":"0",1);
        if(M11_Render_SetScaleFilter(adaptive==2?M11_SCALE_FILTER_FSR:M11_SCALE_FILTER_NEAREST)!=
           M11_RENDER_OK)return 0;
        backend(1);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(!i || strcmp(only,"1"))printf("video driver %s\n",SDL_GetCurrentVideoDriver());
#endif
        int map=0,column=0,row=5,direction=2;
        const char *pose=getenv("FIRESTAFF_SIDE_FILL_POSE");
        if(pose && sscanf(pose,"%d,%d,%d,%d",&map,&column,&row,&direction)!=4)return 0;
        int loadedMap=view.world.partyMapIndex;
        place(map,column,row,direction);
        /* The active creature list still belongs to the loaded map. */
        if(pose)view.world.partyMapIndex=loadedMap;
        if(getenv("FIRESTAFF_SIDE_FILL_LIGHT"))view.world.magic.magicalLightAmount=atoi(getenv("FIRESTAFF_SIDE_FILL_LIGHT"));
        double total=0,worst=0;
        int count=0,warm=adaptive?60:6;
        if(warm>frames*2)warm=frames*2;
        for(int n=0;n<warm+frames;n++){
            /* Turn every eighth frame, so that some frames rebuild the bands
             * and the others only animate, as in play. */
            if(!pose)view.world.party.direction=(n>>3)&3;
            if(!palette())return 0;
            if(n==warm)dm1_modern_stage_reset(getenv("FIRESTAFF_SIDE_FILL_STAGES")!=NULL);
            dm1_modern_stage("between frames");
            Uint64 start=SDL_GetTicksNS();
            M11_GameView_Draw(&view,M11_Render_GetFramebuffer(),320,200);
            dm1_modern_stage("original frame");
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100))return 0;
            dm1_modern_stage("SDL present");
            double ms=(double)(SDL_GetTicksNS()-start)*1e-6;
            if(n<warm)continue;
            total+=ms;count++;
            if(ms>worst)worst=ms;
        }
        printf("timing %s %s mean %.1f ms worst %.1f ms over %d frames\n",name,
               adaptive==2?"fsr":adaptive?"adaptive":"full",total/count,worst,count);
        double step;
        int marks;
        const char *stage;
        for(int k=0;(stage=dm1_modern_stage_get(k,&step,&marks));k++)
            printf("  step %-28s %7.2f ms x%.2f\n",stage,step/count,(double)marks/count);
        dm1_modern_stage_reset(0);
        fflush(stdout);
        const char *dump=getenv("FIRESTAFF_SIDE_FILL_DUMP");
        SDL_Surface *last=dump?SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL):NULL;
        if(last){
            char path[512];
            snprintf(path,sizeof(path),"%s/%s-%s.bmp",dump,name,
                     adaptive==2?"fsr":adaptive?"adaptive":"full");
            (void)SDL_SaveBMP(last,path);
            SDL_DestroySurface(last);
        }
        backend(0);
    }
    return 1;
}

int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    const char *dump=getenv("FIRESTAFF_SIDE_FILL_DUMP");
    const char *strideText=getenv("FIRESTAFF_SIDE_FILL_STRIDE");
    int stride=strideText?atoi(strideText):61;
    SDL_IOStream *probe=archive?SDL_IOFromFile(archive,"rb"):NULL;
    if(!probe)return 77;
    SDL_CloseIO(probe);
    if(stride<1)stride=1;
    /* The bands belong to one frame. Disable the temporal filter so two
     * draws of one pose can be compared byte for byte. */
    const char *time=getenv("FIRESTAFF_SIDE_FILL_TIMING");
    SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_TAA",time?"1":"0",1);
    SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_DYNAMIC_SCALE","0",1);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive) ||
       strcmp(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e"))return 1;
    view.presentationMode=M12_PRESENTATION_V22_MODERN;
    if(time)return timing(time)?0:1;

    const int W=1280,H=360,canvasX=352,canvasW=576;
    if(!open_window(W,H,M11_DISPLAY_ASPECT_32_9))return 1;
    backend(1);
    if(dump)view.world.magic.magicalLightAmount=99; /* Lit pictures for review. */
    const int doors=side_doors(),edges=map_edges(),beside=beside_party(),
        torch=wall_torch(canvasX,canvasW),thing=alcove_thing(),
        lock=band_lock();
    int poses=0,filled=0,failed=0,changed=0,compared=0,strict=0,at=0;
    for(int m=0;m<view.world.dungeon->header.mapCount;m++){
        const struct DungeonMapDesc_Compat *map=&view.world.dungeon->maps[m];
        int mapPoses=0,mapFilled=0;
        for(int x=0;x<map->width;x++)for(int z=0;z<map->height;z++){
            unsigned square=view.world.dungeon->tiles[m].squareData[x*map->height+z];
            if(square>>5!=DUNGEON_ELEMENT_CORRIDOR)continue;
            for(int direction=0;direction<4;direction++){
                if(at++%stride)continue;
                place(m,x,z,direction);
                SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_SIDE_FILL","1",1);
                SDL_Surface *wide=frame();
                poses++;mapPoses++;
                if(!wide){
                    failed++;
                    fprintf(stderr,"no frame map=%d x=%d z=%d dir=%d\n",m,x,z,direction);
                    continue;
                }
                int left=covered(wide,0,canvasX-2),right=covered(wide,canvasX+canvasW+2,W);
                int ok=left>=90 && right>=90;
                filled+=ok;mapFilled+=ok;
                if(!ok)fprintf(stderr,"bands map=%d x=%d z=%d dir=%d left=%d right=%d\n",
                               m,x,z,direction,left,right);
                if(dump && (poses%7==1 || !ok)){
                    char path[512];
                    snprintf(path,sizeof(path),"%s/%s-%02d-%02d-%02d-%d.bmp",dump,ok?"fill":"empty",
                             m,x,z,direction);
                    (void)SDL_SaveBMP(wide,path);
                }
                if(poses%5==0){
                    SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_SIDE_FILL","0",1);
                    SDL_Surface *reference=frame();
                    if(!reference)failed++;
                    else{
                        compared++;
                        strict+=covered(reference,0,canvasX-2)>=90;
                        /* The first frame of a pose differs a little from the
                         * later ones, with or without the side views: compare
                         * a later one before calling it a difference. */
                        SDL_Surface *later=NULL;
                        if(!same_canvas(wide,reference,canvasX,canvasW)){
                            SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_SIDE_FILL","1",1);
                            later=frame();
                        }
                        if(!same_canvas(later?later:wide,reference,canvasX,canvasW)){
                            changed++;
                            fprintf(stderr,"canvas map=%d x=%d z=%d dir=%d\n",m,x,z,direction);
                        }
                        if(later)SDL_DestroySurface(later);
                        SDL_DestroySurface(reference);
                    }
                }
                SDL_DestroySurface(wide);
            }
        }
        printf("map %d: %d of %d poses with both bands\n",m,mapFilled,mapPoses);
    }
    printf("side fill: %d of %d poses, strict walk %d of %d compared, canvas changed %d, failed %d\n",
           filled,poses,strict,compared,changed,failed);
    const int body=whole_creatures()&edge_ornaments();
    backend(0);
    M11_Render_Shutdown();
    M11_GameView_Shutdown(&view);
    return doors && edges && beside && torch && thing && lock && body && poses && filled==poses && !changed && !failed ? 0 : 1;
}
