/* Exercise automatic Modern panorama selection with original F31 media. */
#include "m11_csb_v22_present.h"
#include "m11_csb_v22_wide.h"
#include "render_sdl_m11.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_gl_viewport.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"wide M11 failed at %d: %s (%s)\n", \
    __LINE__,#x,SDL_GetError()); goto done; } } while (0)

/* Independently recover the source HUD coordinates. Check every HUD pixel
 * against the indexed page and DAC, and sample the world for variation. */
static int check_capture(int width, int height, int viewport_y,
                         const uint8_t page[320*200], const uint8_t palette[256][3])
{
    int w=0,h=0, varied=0, samples=0;
    int left=(224*height+100)/200, right=(96*height+100)/200;
    int top=(viewport_y*height+100)/200;
    int bottom=((viewport_y+136)*height+100)/200;
    const uint8_t *pixels=M11_Render_GetPresentedRGBA(&w,&h);
    uint8_t first[3]={0};
    if (!pixels || w!=width || h!=height) return 0;
    /* The complete HUD keeps its 320x200 arrangement in the middle. */
    int origin=(width-left-right)/2;
    for (int y=0;y<height;++y) for (int column=0;column<width;++column) {
        int sx,sy,x=column-origin,inside=x>=0 && x<left+right;
        const uint8_t *p=pixels+((size_t)y*width+column)*4u;
        if (inside && x>=left && (viewport_y==31 || y<bottom)) {
            sx=224+(int)((int64_t)(x-left)*96/right);
            sy=(int)((int64_t)y*(viewport_y==33 ? viewport_y+136 : 200) /
                     (viewport_y==33 ? bottom : height));
        } else if (inside && x<left && y<top) {
            sx=(int)((int64_t)x*224/left);
            sy=(int)((int64_t)y*viewport_y/top);
        } else if (inside && y>=bottom && x<(viewport_y==33 ? left+right : left)) {
            int sw=viewport_y==33 ? 320 : 224;
            int dw=viewport_y==33 ? left+right : left;
            sx=(int)((int64_t)x*sw/dw);
            sy=viewport_y+136+(int)((int64_t)(y-bottom)*(200-viewport_y-136)/(height-bottom));
        } else {
            if ((!inside || origin<width/64) && y>=top && y<bottom &&
                column%(width/64)==0 && y%(height/64)==0) {
                if (!samples) memcpy(first,p,3);
                else if (memcmp(first,p,3)) ++varied;
                ++samples;
            }
            continue;
        }
        unsigned index=page[sy*320+sx];
        for (int c=0;c<3;++c) {
            uint8_t v=palette[index][c];
            if (p[c]!=(uint8_t)((v<<2)|(v>>4))) {
                fprintf(stderr,"HUD mismatch at %d,%d channel %d: %u != %u\n",
                        column,y,c,p[c],(unsigned)((v<<2)|(v>>4)));
                return 0;
            }
        }
        if (p[3]!=255) return 0;
    }
    if (samples<=10 || varied<=5)
        fprintf(stderr,"World samples %d, varied %d\n",samples,varied);
    return samples>10 && varied>5 && M11_Render_GetPresentedRGBA(NULL,NULL)==pixels;
}

/* Sample only the world inside the source viewport. */
static double world_brightness(int width, int height, int viewport_y)
{
    int w=0,h=0,n=0;
    uint64_t sum=0;
    const uint8_t *pixels=M11_Render_GetPresentedRGBA(&w,&h);
    if (!pixels || w!=width || h!=height) return -1.0;
    int left=(224*height+100)/200, right=(96*height+100)/200;
    int top=(viewport_y*height+100)/200, bottom=((viewport_y+136)*height+100)/200;
    for (int y=top;y<bottom;y+=4) for (int x=(width-left-right)/2;x<(width+left-right)/2;x+=4) {
        const uint8_t *p=pixels+((size_t)y*width+x)*4u;
        sum+=(unsigned)p[0]+p[1]+p[2];
        ++n;
    }
    return n ? (double)sum/n : -1.0;
}

int main(int argc, char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch={0};
    M11_GameViewState *view=calloc(1,sizeof(*view));
    uint8_t page[320*200], palette[256][3];
    int result=1,w=0,h=0,x,y;
    /* check_capture() recovers source pixels. test_csb_v22_wide_sdl covers
     * the smoothed page's sampling. */
    if (SDL_setenv_unsafe("FIRESTAFF_MODERN_HUD_SMOOTH","0",1)!=0) return 1;
    if (argc!=3 || !view) return 1;
    {
        char path[4096];
        int n=snprintf(path,sizeof(path),"%s/%s/DUNGEON.DAT",argv[1],
                       !strcmp(argv[2],"ja") ? "CJDATA" : "CDATA");
        FILE *media=n>0 && (size_t)n<sizeof(path) ? fopen(path,"rb") : NULL;
        if (!media) { free(view); return 77; }
        fclose(media);
    }
    int variant=!strcmp(argv[2],"ja") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    if (!SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengl") ||
        M11_Render_InitWithWindowMode(1280,360,1,M11_WINDOW_MODE_WINDOWED)!=M11_RENDER_OK) {
        result=77; goto done;
    }
    CHECK(SDL_setenv_unsafe("FIRESTAFF_CSB_WIDE_MODERN","0",1)==0);
    CHECK(!M11_CsbV22Wide_Requested());
    CHECK(SDL_setenv_unsafe("FIRESTAFF_CSB_WIDE_MODERN","1",1)==0);
    CHECK(M11_CsbV22Wide_Requested());
    CHECK(SDL_unsetenv_unsafe("FIRESTAFF_CSB_WIDE_MODERN")==0);
    CHECK(M11_CsbV22Wide_Requested());
    CHECK(csb_v1_boot_startup_launch_alloc_with_variant_pc34(
        argv[1],NULL,NULL,NULL,NULL,variant,&launch));
    CHECK(launch.profile && csb_v22_fmtowns_base_palette_rgb6(
        launch.profile->fmtowns_executable_bytes,launch.profile->fmtowns_executable_size,0,palette));
    {
        CSB_V22_GLViewport invalid={0};
        CHECK(!csb_v22_gl_viewport_open_scaled(&invalid,640,400,NAN,
                                               launch.profile,(const uint8_t (*)[3])palette));
        CHECK(!csb_v22_gl_viewport_open_scaled(&invalid,640,400,0.49f,
                                               launch.profile,(const uint8_t (*)[3])palette));
        CHECK(!invalid.state);
    }
    CHECK(M11_Render_SetIndexedPaletteRgb6((const uint8_t (*)[3])palette)==M11_RENDER_OK);
    for (int y=0;y<200;++y) for (int x=0;x<320;++x)
        page[y*320+x]=(uint8_t)((x/5+y/3+(x*y)%7)&15);
    view->active=1;
    view->sourceKind=M11_GAME_SOURCE_CSB_BOOT;
    view->presentationMode=M12_PRESENTATION_V22_MODERN;
    view->csbBootProfile=launch.profile;
    view->csbFmtownsDungeonPalettesValid=1;
    memcpy(view->csbFmtownsDungeonRegistersRgb6,palette,16u*3u);
    launch.profile->runtime.current_level=0;
    launch.profile->runtime.party_x=8;
    launch.profile->runtime.party_y=15;
    launch.profile->runtime.party_dir=3;
    /* Keep the original F31 media and map metadata, but use a bounded
     * corridor so this tests presentation independently of unsupported
     * wide scene contents in an arbitrary saved pose. */
    {
        CSB_V1_DungeonData *d=launch.profile->runtime.dungeon_handle;
        int level=0, x0, y0;
        CHECK(d);
        x0=d->level_widths[level]/2; y0=d->level_heights[level]/2;
        CHECK(x0>=3 && y0>=5);
        launch.profile->runtime.party_x=x0;
        launch.profile->runtime.party_y=y0;
        launch.profile->runtime.party_dir=0;
        for (int xx=0;xx<d->level_widths[level];++xx)
            for (int yy=0;yy<d->level_heights[level];++yy) {
                int wall=xx==0 || yy==0 || xx==d->level_widths[level]-1 ||
                    yy==d->level_heights[level]-1 || (yy==y0-4 && abs(xx-x0)<=2);
                d->raw_data[d->level_offsets[level]+xx*d->level_heights[level]+yy]=
                    wall ? 0 : 0x20;
            }
        d->map_random_wall_ornament_count[level]=0;
        d->map_random_floor_ornament_count[level]=0;
    }
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(352,0,&x,&y)==1 && x==0 && y==0);
    CHECK(M11_CsbV22Wide_MapPointer(927,0,&x,&y)==1 && x==319 && y==0);
    CHECK(M11_CsbV22Wide_MapPointer(0,0,&x,&y)==0);
    CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    CHECK(M11_CsbV22Wide_MapPointer(300,180,&x,&y)==0);
    CHECK(M11_Render_GetPresentedRGBA(&w,&h) && w==1280 && h==360);
    CHECK(check_capture(1280,360,variant==CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33,
                        page,(const uint8_t (*)[3])palette));
    {
        uint8_t dim[256][3];
        int viewport_y=variant==CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33;
        double before=world_brightness(1280,360,viewport_y);
        CHECK(before>0 && csb_v22_fmtowns_base_palette_rgb6(
            launch.profile->fmtowns_executable_bytes,
            launch.profile->fmtowns_executable_size,1,dim));
        memcpy(view->csbFmtownsDungeonRegistersRgb6,dim,16u*3u);
        launch.profile->runtime.dungeon_view_palette_index=1;
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
        CHECK(check_capture(1280,360,viewport_y,page,(const uint8_t (*)[3])palette));
        double dimmed=world_brightness(1280,360,viewport_y);
        CHECK(dimmed>0 && dimmed<before*0.98);
        memcpy(view->csbFmtownsDungeonRegistersRgb6,palette,16u*3u);
        launch.profile->runtime.dungeon_view_palette_index=0;
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
        CHECK(world_brightness(1280,360,viewport_y)>dimmed*1.03);
    }
    /* A changed source HUD must invalidate the cached texture and capture. */
    for (size_t i=0;i<sizeof(page);++i) page[i]^=7;
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(check_capture(1280,360,variant==CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33,
                        page,(const uint8_t (*)[3])palette));
    {
        CSB_V1_DungeonData *d=launch.profile->runtime.dungeon_handle;
        int pos=d->level_offsets[0]+launch.profile->runtime.party_x*d->level_heights[0]+
                launch.profile->runtime.party_y-1;
        uint8_t saved=d->raw_data[pos];
        d->raw_data[pos]=0xac; /* visible open teleporter */
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
        d->raw_data[pos]=saved;
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    }
    /* A step glides: the picture changes on the way and ends as a still
     * view. Without a clock the new square shows at once. */
    {
        CSB_V1_RuntimeProfile *game=&launch.profile->runtime;
        const size_t bytes=(size_t)1280*360*4;
        uint8_t *shots=malloc(bytes*4);
        const int y0=game->party_y;
        int same=1;
        CHECK(shots);
        for (int i=0;i<4;++i) {
            /* 0: still, 1: on its way, 2: there, 3: there without a clock. */
            static const uint64_t clock[4]={5000,5090,5400,0};
            M11_CsbV22Wide_SetClock(clock[i]);
            if (i==1) game->party_y=y0-1;
            if (i==3) {
                CHECK(M11_CsbV22Present_Draw(view,page));
                M11_CsbV22Present_Close();
            }
            CHECK(M11_CsbV22Present_Draw(view,page));
            if (i==1) {
                M11_CsbV22Wide_SetClock(5130);
                CHECK(M11_CsbV22Wide_Gliding() && M11_CsbV22Present_Draw(view,page));
                CHECK(M11_CsbV22Wide_Gliding());
                /* No older frame is mixed in, so the same moment looks the same. */
                const uint8_t *again=M11_Render_GetPresentedRGBA(&w,&h);
                CHECK(again && w==1280 && h==360);
                memcpy(shots+bytes*2,again,bytes);
                CHECK(M11_CsbV22Present_Draw(view,page));
                again=M11_Render_GetPresentedRGBA(&w,&h);
                CHECK(again && memcmp(shots+bytes*2,again,bytes)==0);
            } else CHECK(!M11_CsbV22Wide_Gliding());
            const uint8_t *shown=M11_Render_GetPresentedRGBA(&w,&h);
            CHECK(shown && w==1280 && h==360);
            memcpy(shots+bytes*i,shown,bytes);
        }
        /* The world is between the strips of the page. */
        int way=0, end=0;
        double total=0.0;
        for (size_t i=0;i<bytes;++i) {
            way+=abs(shots[i]-shots[bytes+i])>24;
            end+=abs(shots[bytes+i]-shots[bytes*2+i])>24;
            total+=abs(shots[bytes*2+i]-shots[bytes*3+i]);
        }
        same=total/(double)bytes<6.0;
        printf("glide: %d and %d changed samples, end differs by %.2f\n",way,end,total/(double)bytes);
        CHECK(way>2000 && end>2000 && same);
        CHECK(SDL_setenv_unsafe("FIRESTAFF_CSB_MODERN_GLIDE","0",1)==0);
        M11_CsbV22Wide_SetClock(6000);
        CHECK(M11_CsbV22Present_Draw(view,page));
        game->party_y=y0;
        CHECK(M11_CsbV22Present_Draw(view,page) && !M11_CsbV22Wide_Gliding());
        CHECK(SDL_unsetenv_unsafe("FIRESTAFF_CSB_MODERN_GLIDE")==0);
        M11_CsbV22Wide_SetClock(0);
        CHECK(M11_CsbV22Present_Draw(view,page));
        free(shots);
    }
    view->graphicsPopupActive=1;
    CHECK(!M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(0,0,&x,&y)==-1);
    view->graphicsPopupActive=0;
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    if (getenv("FIRESTAFF_CSB_WIDE_TEST_ADAPTIVE")) {
        CHECK(SDL_setenv_unsafe("FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE","1",1)==0);
        CHECK(M11_Render_SetWindowSize(960,300)==M11_RENDER_OK);
        for (int i=0;i<36;++i) {
            CHECK(M11_CsbV22Present_Draw(view,page));
            CHECK(M11_CsbV22Wide_MapPointer(480,150,&x,&y)==1);
        }
        /* A fixed percentage takes precedence even while adaptation is requested. */
        CHECK(SDL_setenv_unsafe("FIRESTAFF_CSB_WIDE_PERCENT","100",1)==0);
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(check_capture(960,300,variant==CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33,
                            page,(const uint8_t (*)[3])palette));
        CHECK(SDL_unsetenv_unsafe("FIRESTAFF_CSB_WIDE_PERCENT")==0);
        CHECK(SDL_unsetenv_unsafe("FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE")==0);
        CHECK(M11_CsbV22Present_Draw(view,page));
    }
    {
        static const int sizes[][2]={{1280,720},{1920,540},{1280,360},
            {3840,2160},{3840,1080},{5120,1440},{7680,2160}};
        int count=getenv("FIRESTAFF_CSB_WIDE_TEST_4K")
            ? (int)(sizeof(sizes)/sizeof(sizes[0])) : 3;
        for (int i=0;i<count;++i) {
            int rw=sizes[i][0],rh=sizes[i][1];
            /* Exercise native scene resolution on the high-resolution displays. */
            if (i==3) CHECK(SDL_setenv_unsafe("FIRESTAFF_CSB_WIDE_PERCENT","100",1)==0);
            CHECK(M11_Render_SetWindowSize(rw,rh)==M11_RENDER_OK);
            CHECK(M11_CsbV22Present_Draw(view,page));
            CHECK(M11_CsbV22Wide_MapPointer(rw/2,rh/2,&x,&y)==1);
            CHECK(check_capture(rw,rh,variant==CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33,
                                page,(const uint8_t (*)[3])palette));
        }
    }
    CHECK(M11_Render_SetWindowSize(8193,1)==M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_SetWindowSize(8192,4096)==M11_RENDER_ERR_INVALID_ARG);
    CHECK(SDL_unsetenv_unsafe("FIRESTAFF_CSB_WIDE_PERCENT")==0);
    CHECK(M11_Render_SetWindowSize(640,480)==M11_RENDER_OK);
    CHECK(!M11_CsbV22Wide_Requested());
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(320,240,&x,&y)==-1);
    CHECK(M11_Render_SetWindowSize(1280,360)==M11_RENDER_OK);
    CHECK(M11_CsbV22Wide_Requested());
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    printf("F31%s live wide SDL: resize, HUD/world capture, input and fallback OK\n",argv[2]);
    result=0;
done:
    M11_CsbV22Present_Close();
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    M11_Render_Shutdown();
    free(view);
    return result;
}
