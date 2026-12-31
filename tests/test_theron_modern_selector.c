/* Launcher settings only. No game media or fabricated asset receipts. */
#include "asset_find_by_hash.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_zip.h"
#include "config_m12.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"
#include "theron_modern_scale.h"
#include "m11_game_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_decoded_shell_pixels(M11_GameViewState *view)
{
    {
        const unsigned char *source = NULL;
        int w = 0, h = 0;
        static uint8_t scaled[512u * 448u * 4u];
        assert(M11_GameView_GetTheronCampaignFrame(view, &source, &w, &h));
        assert(source && w == 256 && h == 224);
        assert(!theron_modern_scale2x(source, w, h, scaled, sizeof(scaled)-1));
        assert(!theron_modern_scale2x(source, SIZE_MAX, h, scaled, sizeof(scaled)));
        int distinct = 0;
        for (int i=1; i<w*h; ++i)
            if (memcmp(source, source+4*i, 4)) { distinct = 1; break; }
        assert(distinct);
        assert(theron_modern_scale2x(source, w, h, scaled, sizeof(scaled)));
        for (int y=0; y<h; ++y) for (int x=0; x<w; ++x) {
            const uint8_t *neighbors[5] = {
                source+4*(y*w+x),
                source+4*((y ? y-1 : y)*w+x),
                source+4*((y+1<h ? y+1 : y)*w+x),
                source+4*(y*w+(x ? x-1 : x)),
                source+4*(y*w+(x+1<w ? x+1 : x))
            };
            for (int dy=0; dy<2; ++dy) for (int dx=0; dx<2; ++dx) {
                const uint8_t *pixel = scaled+4*((2*y+dy)*2*w+2*x+dx);
                int k=0;
                while (k<5 && memcmp(pixel, neighbors[k], 4)) ++k;
                assert(k<5);
            }
        }
    }
}

/* Optional real-media integration test. The caller supplies an authenticated
 * US Track 02 image and an isolated save path. No game data is fabricated. */
static void test_campaign_modern_handoff(const char *save_path,
                                           const char *media, const char *ccd, int jp)
{
    char img[ASSET_PATH_MAX], sub[ASSET_PATH_MAX], slice[ASSET_PATH_MAX];
    TheronV1CdToc toc;
    char media_md5[33];
    M11_GameLaunchSpec spec;
    M11_GameViewState *view;
    int tick;
    if (ccd && ccd[0]) {
        assert(theron_v1_native_clonecd_paths_us(ccd, img, sizeof(img),
            sub, sizeof(sub), slice, sizeof(slice), &toc));
        media = slice;
    }
    if (!media || !media[0]) return;
    /* The Japanese shell requires the separately supplied original firmware. */
    if (jp && !getenv("FIRESTAFF_THERON_SYSCARD3_RAW")) return;
    assert(asset_file_md5_hex(media, media_md5));
    if (ccd && ccd[0])
        assert(!strcmp(media_md5, THERON_TRACK02_MD5_US_CLONECD_BIN));
    else if (jp)
        assert(!strcmp(media_md5, THERON_TRACK02_MD5_JP_BIN) ||
               !strcmp(media_md5, THERON_TRACK02_MD5_JP_ISO));
    else
        assert(!strcmp(media_md5, THERON_TRACK02_MD5_US_BIN) ||
               !strcmp(media_md5, THERON_TRACK02_MD5_US_ISO));
    view = calloc(1, sizeof(*view));
    assert(view);
    M11_GameView_Init(view);
    memset(&spec, 0, sizeof(spec));
    spec.title = "THERON'S QUEST";
    spec.gameId = "theron";
    spec.sourceId = "theron";
    spec.dataDir = ccd && ccd[0] ? ccd : media;
    spec.verifiedAssetPath = media;
    spec.verifiedAssetMd5 = media_md5;
    spec.savePath = save_path;
    spec.languageIndex = -1;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = M12_PRESENTATION_V22_MODERN;
    spec.presentationWidth = 3840;
    spec.presentationHeight = 1080;
    assert(M11_GameView_Start(view, &spec));
    assert(M11_GameView_TheronCampaignActive(view));
    assert(view->presentationMode == spec.presentationMode);
    for (tick = 0; tick < 40000; ++tick) {
        if (tick % 12 == 0)
            M11_GameView_HandleInput(view, M12_MENU_INPUT_ACTION);
        assert(M11_GameView_AdvanceIdleTick(view) != M11_GAME_INPUT_RETURN_TO_MENU);
        if (tick == 1200) test_decoded_shell_pixels(view);
        assert(M11_GameView_TheronCampaignActive(view));
        assert(view->presentationMode == spec.presentationMode);
        assert(view->presentationWidth == spec.presentationWidth);
        assert(view->presentationHeight == spec.presentationHeight);
        if (strcmp(view->sourceId, "dm1") == 0) break;
    }
    assert(tick < 40000);
    assert(view->active && view->world.dungeon && view->world.party.championCount > 0);
    assert(view->world.party.champions[0].present);
    M11_GameView_Shutdown(view);
    free(view);
}

int main(int argc,char **argv)
{
    assert(argc==2);
#ifdef _WIN32
    assert(_putenv_s("FIRESTAFF_CONFIG_PATH",argv[1])==0);
#else
    assert(setenv("FIRESTAFF_CONFIG_PATH",argv[1],1)==0);
#endif
    M12_Config config,loaded;
    M12_Config_SetDefaults(&config);
    config.graphicsIndex=M12_PRESENTATION_V22_MODERN;
    config.gameAspectRatio[M12_GAME_SELECT_THERON]=M12_ASPECT_32_9;
    config.gameResolution[M12_GAME_SELECT_THERON]=M12_RES_3840x2160;
    assert(M12_Config_Save(&config));
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.graphicsIndex==M12_PRESENTATION_V22_MODERN);
    assert(loaded.gameAspectRatio[M12_GAME_SELECT_THERON]==M12_ASPECT_32_9);
    assert(loaded.gameResolution[M12_GAME_SELECT_THERON]==M12_RES_3840x2160);
    assert(M12_PresentationMode_AllowsResolutionChoice(loaded.graphicsIndex));
    /* Theron Modern supports DCI 4K and 32:9 with a 4K width limit. */
    const int theron=M12_GAME_SELECT_THERON, modern=M12_PRESENTATION_V22_MODERN;
    assert(M12_CycleResolution(M12_RES_1920x1080,1,theron,modern)==M12_RES_1920x1200);
    assert(M12_CycleResolution(M12_RES_2560x1440,1,theron,modern)==M12_RES_2560x1600);
    assert(M12_CycleResolution(M12_RES_3440x1440,1,theron,modern)==M12_RES_3840x1600);
    assert(M12_CycleResolution(M12_RES_5120x2160,1,theron,modern)==M12_RES_320x200);
    assert(M12_Resolution_ForGame(M12_RES_5120x2160,theron,modern)==M12_RES_3840x1600);
    assert(M12_CycleResolution(M12_RES_3840x2160,1,theron,modern)==M12_RES_4096x2160);
    assert(M12_CycleResolution(M12_RES_4096x2160,-1,theron,modern)==M12_RES_3840x2160);
    assert(M12_CycleResolution(M12_RES_4096x2160,1,theron,modern)==M12_RES_3840x1080);
    assert(M12_Resolution_ForGame(M12_RES_4096x2160,0,modern)==M12_RES_4096x2160);
    assert(M12_CycleResolution(M12_RES_3840x1080,1,theron,modern)==M12_RES_2560x1080);
    assert(M12_CycleResolution(M12_RES_2560x1080,-1,theron,modern)==M12_RES_3840x1080);
    assert(M12_Resolution_ForGame(M12_RES_5120x1440,theron,modern)==M12_RES_3840x1080);
    assert(M12_Resolution_ForGame(M12_RES_7680x2160,theron,modern)==M12_RES_3840x1080);
    assert(M12_CycleResolution(M12_RES_3840x2160,1,0,modern)==M12_RES_4096x2160);
    /* DM1, CSB and DM2 Modern keep their HUD at 21:9 and 32:9 as well. */
    const int wideGames[]={M12_GAME_SELECT_DM1,M12_GAME_SELECT_CSB,
                           M12_GAME_SELECT_DM2,M12_GAME_SELECT_THERON};
    for (unsigned i=0;i<sizeof wideGames/sizeof wideGames[0];i++) {
        assert(M12_AllowsWideOutput(wideGames[i],modern));
        assert(M12_Resolution_ForGame(M12_RES_5120x1440,wideGames[i],modern)==
               (wideGames[i]==theron?M12_RES_3840x1080:M12_RES_5120x1440));
        assert(M12_Resolution_ForGame(M12_RES_7680x2160,wideGames[i],modern)==
               (wideGames[i]==theron?M12_RES_3840x1080:M12_RES_7680x2160));
        for (int mode=0;mode<M12_PRESENTATION_MODE_COUNT;mode++)
            assert(mode==modern || !M12_AllowsWideOutput(wideGames[i],mode));
    }
    assert(!M12_AllowsWideOutput(M12_GAME_SELECT_NEXUS,modern));
    assert(!strcmp(M12_Resolution_Label(M12_RES_3840x2160),"3840x2160"));
    assert(!strcmp(M12_AspectRatio_Label(M12_ASPECT_21_9),"21:9"));
    assert(M12_Resolution_ForGame(M12_RES_7680x2160,theron,M12_PRESENTATION_V21_UPSCALED)==M12_RES_3840x2160);
    /* Persisted IDs and legacy cycles remain unchanged without a wide presenter. */
    for (int game=0;game<M12_GAME_SELECT_COUNT;game++) {
        for (int mode=0;mode<M12_PRESENTATION_MODE_COUNT;mode++) {
            if (M12_AllowsWideOutput(game,mode)) continue;
            for (int r=0;r<=M12_RES_3840x2160;r++) {
                assert(M12_CycleResolution(r,1,game,mode)==(r+1)%(M12_RES_3840x2160+1));
                assert(M12_CycleResolution(r,-1,game,mode)==
                    (r+M12_RES_3840x2160)%(M12_RES_3840x2160+1));
            }
            assert(M12_Resolution_ForGame(M12_RES_4096x2160,game,mode)==M12_RES_3840x2160);
        }
    }
    for (int i=0, r=0;i<M12_RES_COUNT*2;i++) {
        int rw=0,rh=0;
        r=M12_CycleResolution(r,1,theron,modern);
        assert(M12_Resolution_Dimensions(r,&rw,&rh) && rw<=4096 && rh<=2160 && rw*9<=rh*32);
    }
    int w=0,h=0;
    assert(M12_Resolution_Dimensions(loaded.gameResolution[M12_GAME_SELECT_THERON],&w,&h));
    assert(w==3840 && h==2160);
    const int extraResolutions[]={M12_RES_1920x1200,M12_RES_2560x1600,
                                  M12_RES_3840x1600};
    for (unsigned i=0;i<sizeof extraResolutions/sizeof extraResolutions[0];i++) {
        config.gameResolution[theron]=extraResolutions[i];
        assert(M12_Config_Save(&config));
        assert(M12_Config_Load(&loaded,NULL));
        assert(loaded.gameResolution[theron]==extraResolutions[i]);
    }
    config.gameResolution[M12_GAME_SELECT_THERON]=M12_RES_7680x2160;
    assert(M12_Config_Save(&config));
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameResolution[M12_GAME_SELECT_THERON]==M12_RES_7680x2160);
    config.gameResolution[M12_GAME_SELECT_THERON]=M12_RES_4096x2160;
    assert(M12_Config_Save(&config));
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameResolution[M12_GAME_SELECT_THERON]==M12_RES_4096x2160);
    int dciW,dciH;
    assert(M12_Resolution_Dimensions(loaded.gameResolution[M12_GAME_SELECT_THERON],&dciW,&dciH));
    assert(dciW==4096 && dciH==2160);
    config.gameResolution[M12_GAME_SELECT_THERON]=M12_RES_3840x1080;
    assert(M12_Config_Save(&config));
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameResolution[M12_GAME_SELECT_THERON]==M12_RES_3840x1080);
    int wideW,wideH;
    assert(M12_Resolution_Dimensions(loaded.gameResolution[M12_GAME_SELECT_THERON],&wideW,&wideH));
    assert(wideW==3840 && wideH==1080);
    assert(M12_Resolution_Dimensions(M12_RES_3440x1440,&wideW,&wideH));
    assert(wideW==3440 && wideH==1440);
    assert(M12_Resolution_Dimensions(M12_RES_2560x1080,&wideW,&wideH));
    assert(wideW==2560 && wideH==1080);
    config.gameResolution[M12_GAME_SELECT_THERON]=M12_RES_3840x2160;
    assert(M12_Config_Save(&config));
    assert(M12_Config_Load(&loaded,NULL));
    assert(M12_CycleAspect(M12_ASPECT_21_9,1,1)==M12_ASPECT_32_9);
    assert(M12_CycleAspect(M12_ASPECT_32_9,1,0)==M12_ASPECT_ORIGINAL);
    int x,y,rw,rh,fx,fy;
    assert(M11_Render_ComputePresentationRect(3440,1440,2560,1440,M11_SCALE_FIT,0,
        M11_DISPLAY_ASPECT_21_9,&x,&y,&rw,&rh)==M11_RENDER_OK);
    assert(y==0 && rh==1440 && rw==3360 && x==40);
    assert(M11_Render_MapPointToDrawableFramebuffer(1720,720,3440,1440,
        3440,1440,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_21_9,&fx,&fy));
    assert(fx==1920 && fy==1080);
    assert(!M11_Render_MapPointToDrawableFramebuffer(10,720,3440,1440,
        3440,1440,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_21_9,&fx,&fy));
    assert(M11_Render_ComputePresentationRect(3840,2160,w,h,M11_SCALE_FIT,0,
        M11_DISPLAY_ASPECT_32_9,&x,&y,&rw,&rh)==M11_RENDER_OK);
    assert(x==0 && y==540 && rw==3840 && rh==1080);
    assert(M11_Render_MapPointToDrawableFramebuffer(1920,1080,3840,2160,
        3840,2160,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_32_9,&fx,&fy));
    assert(fx==1920 && fy==1080);
    assert(!M11_Render_MapPointToDrawableFramebuffer(1920,100,3840,2160,
        3840,2160,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_32_9,&fx,&fy));
    /* The same viewport and inverse mapping must work on standard and
     * HiDPI drawables across the supported ultrawide aspects. */
    const int aspects[]={M11_DISPLAY_ASPECT_16_9,M11_DISPLAY_ASPECT_21_9,
                         M11_DISPLAY_ASPECT_32_9};
    const int windows[][2]={{1920,1080},{3440,1440},{3840,2160},{4096,2160},{3840,1080},
                            {5120,1440},{7680,2160}};
    for (unsigned a=0;a<sizeof aspects/sizeof aspects[0];a++) {
        for (unsigned v=0;v<sizeof windows/sizeof windows[0];v++) {
            int ww=windows[v][0],wh=windows[v][1];
            for (int density=1;density<=2;density++) {
                int dw=ww*density,dh=wh*density;
                assert(M11_Render_ComputePresentationRect(dw,dh,3840,2160,
                    M11_SCALE_FIT,0,aspects[a],&x,&y,&rw,&rh)==M11_RENDER_OK);
                assert(x>=0 && y>=0 && rw>0 && rh>0 && x+rw<=dw && y+rh<=dh);
                assert(M11_Render_MapPointToDrawableFramebuffer(ww/2,wh/2,
                    ww,wh,dw,dh,3840,2160,M11_SCALE_FIT,0,aspects[a],&fx,&fy));
                assert(abs(fx-1920)<=2 && abs(fy-1080)<=2);
                if (y>0) assert(!M11_Render_MapPointToDrawableFramebuffer(
                    ww/2,0,ww,wh,dw,dh,3840,2160,M11_SCALE_FIT,0,aspects[a],&fx,&fy));
                if (x>0) assert(!M11_Render_MapPointToDrawableFramebuffer(
                    0,wh/2,ww,wh,dw,dh,3840,2160,M11_SCALE_FIT,0,aspects[a],&fx,&fy));
            }
        }
    }
    /* Modern campaign pages fit their source aspect on UHD and 32:9
     * drawables. The inverse mapping uses the same content rectangle. */
    const int targets[][2]={{3840,2160},{4096,2160},{5120,1440}};
    const int pages[][2]={{1280,800},{1024,896}};
    for (unsigned i=0;i<sizeof targets/sizeof targets[0];++i) {
        for (unsigned j=0;j<sizeof pages/sizeof pages[0];++j) {
            int tw=targets[i][0], th=targets[i][1];
            int pw=pages[j][0], ph=pages[j][1];
            assert(M11_Render_ComputeDrawablePresentationRect(tw,th,tw,th,pw,ph,
                M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_CONTENT,&x,&y,&rw,&rh)==M11_RENDER_OK);
            assert(x>=0 && y>=0 && rw>0 && rh>0 && x+rw<=tw && y+rh<=th);
            assert(abs(rw*ph-rh*pw)<=pw+ph);
            assert(M11_Render_MapPointToDrawableFramebuffer(tw/2,th/2,tw,th,tw,th,
                pw,ph,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_CONTENT,&fx,&fy));
            assert(abs(fx-pw/2)<=2 && abs(fy-ph/2)<=2);
            if(x>0) assert(!M11_Render_MapPointToDrawableFramebuffer(0,th/2,tw,th,
                tw,th,pw,ph,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_CONTENT,&fx,&fy));
        }
    }
    M12_StartupMenuState *state=calloc(1,sizeof *state);
    assert(state);
    state->activatedIndex=M12_GAME_SELECT_THERON;
    state->entries[state->activatedIndex].kind=M12_MENU_ENTRY_GAME;
    state->entries[state->activatedIndex].gameId="theron";
    state->gameOptions[M12_GAME_SELECT_THERON].presentationModeIndex=loaded.graphicsIndex;
    state->gameOptions[M12_GAME_SELECT_THERON].aspectRatio=loaded.gameAspectRatio[M12_GAME_SELECT_THERON];
    state->gameOptions[M12_GAME_SELECT_THERON].resolution=loaded.gameResolution[M12_GAME_SELECT_THERON];
    M12_StartupLaunchGate gate;
    assert(M12_StartupMenu_GetLaunchGate(state,state->activatedIndex,&gate));
    assert(gate.requestedPresentationMode==M12_PRESENTATION_V22_MODERN);
    /* Native VDC raster presentation needs no replacement art pack. */
    assert(gate.presentationReady && !gate.presentationFallback &&
           gate.resolvedPresentationMode==M12_PRESENTATION_V22_MODERN);
    M12_LaunchIntent intent=M12_StartupMenu_GetLaunchIntent(state);
    assert(intent.gameId && strcmp(intent.gameId,"theron")==0);
    assert(intent.presentationMode==M12_PRESENTATION_V22_MODERN);
    assert(intent.options.aspectRatio==M12_ASPECT_32_9);
    assert(intent.resolutionWidth==3840 && intent.resolutionHeight==2160);
    state->gameOptions[theron].resolution=M12_RES_7680x2160;
    intent=M12_StartupMenu_GetLaunchIntent(state);
    assert(intent.resolutionWidth==3840 && intent.resolutionHeight==1080);
    assert(!intent.valid); /* No authenticated campaign media in this fixture. */
    /* Selecting Theron from the main menu must retain Modern through
     * the direct activation path, even if media admission blocks launch. */
    state->view=M12_MENU_VIEW_MAIN;
    state->selectedIndex=theron;
    state->activatedIndex=-1;
    state->gameOptions[theron].presentationModeIndex=modern;
    state->gameOptions[theron].resolution=M12_RES_3840x1080;
    M12_StartupMenu_HandleInput(state,M12_MENU_INPUT_ACCEPT);
    assert(state->activatedIndex==theron);
    assert(state->gameOptions[theron].presentationModeIndex==modern);
    intent=M12_StartupMenu_GetLaunchIntent(state);
    assert(intent.presentationMode==modern);
    assert(intent.resolutionWidth==3840 && intent.resolutionHeight==1080);
    free(state);
    /* Switching to Modern normalizes oversized stored output. */
    M11_GameViewState *view=calloc(1,sizeof *view);
    assert(view);
    M12_Config_SetDefaults(&config);
    config.gameResolution[theron]=M12_RES_7680x2160;
    assert(M12_Config_Save(&config));
    view->active=1;
    view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
    view->theronNativeFrontend=view;
    view->presentationMode=M12_PRESENTATION_V21_UPSCALED;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_GRAPHICS_POPUP)==M11_GAME_INPUT_REDRAW);
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_RIGHT)==M11_GAME_INPUT_REDRAW);
    assert(view->presentationMode==modern);
    assert(view->presentationWidth==3840 && view->presentationHeight==1080);
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameResolution[theron]==M12_RES_3840x1080);
    view->graphicsPopupSelectedRow=7;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_RIGHT)==M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameResolution[theron]==M12_RES_2560x1080);
    assert(view->presentationWidth==2560 && view->presentationHeight==1080);
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_LEFT)==M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameResolution[theron]==M12_RES_3840x1080);
    assert(view->presentationWidth==3840 && view->presentationHeight==1080);
    /* FIT owns scale and disables integer snap in Theron Modern. F10
     * consumes these actions without overwriting global preferences. */
    assert(M12_Config_Load(&config,NULL));
    config.scaleModeIndex=M11_SCALE_2X;
    config.integerScaling=1;
    assert(M12_Config_Save(&config));
    view->graphicsPopupSelectedRow=1;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_RIGHT)==M11_GAME_INPUT_REDRAW);
    view->graphicsPopupSelectedRow=4;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_LEFT)==M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.scaleModeIndex==M11_SCALE_2X && loaded.integerScaling==1);
    view->graphicsPopupSelectedRow=3;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_RIGHT)==M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.gameAspectRatio[theron]!=config.gameAspectRatio[theron]);
    /* The same controls remain editable when leaving Modern. */
    view->presentationMode=M12_PRESENTATION_V21_UPSCALED;
    view->graphicsPopupSelectedRow=1;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_RIGHT)==M11_GAME_INPUT_REDRAW);
    view->graphicsPopupSelectedRow=4;
    assert(M11_GameView_HandleInput(view,M12_MENU_INPUT_LEFT)==M11_GAME_INPUT_REDRAW);
    assert(M12_Config_Load(&loaded,NULL));
    assert(loaded.scaleModeIndex==M11_SCALE_2X+1 && loaded.integerScaling==0);
    free(view);
    {
        char save_path[4096];
        int n = snprintf(save_path, sizeof(save_path), "%s.bram", argv[1]);
        assert(n > 0 && (size_t)n < sizeof(save_path));
        test_campaign_modern_handoff(save_path,
            getenv("FIRESTAFF_THERON_TEST_MEDIA"), NULL, 0);
        remove(save_path);
        test_campaign_modern_handoff(save_path, NULL,
            getenv("FIRESTAFF_THERON_TEST_CCD"), 0);
        remove(save_path);
        test_campaign_modern_handoff(save_path,
            getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"), NULL, 1);
        remove(save_path);
        test_campaign_modern_handoff(save_path,
            getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"), NULL, 1);
        remove(save_path);
    }
    assert(remove(argv[1])==0);
    return 0;
}
