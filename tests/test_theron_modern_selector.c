/* Launcher settings only. No game media or fabricated asset receipts. */
#include "config_m12.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    int w=0,h=0;
    assert(M12_Resolution_Dimensions(loaded.gameResolution[M12_GAME_SELECT_THERON],&w,&h));
    assert(w==3840 && h==2160);
    int x,y,rw,rh,fx,fy;
    assert(M11_Render_ComputePresentationRect(3840,2160,w,h,M11_SCALE_FIT,0,
        M11_DISPLAY_ASPECT_32_9,&x,&y,&rw,&rh)==M11_RENDER_OK);
    assert(x==0 && y==540 && rw==3840 && rh==1080);
    assert(M11_Render_ComputePresentationRect(5120,1440,w,h,M11_SCALE_FIT,0,
        M11_DISPLAY_ASPECT_32_9,&x,&y,&rw,&rh)==M11_RENDER_OK);
    assert(x==0 && y==0 && rw==5120 && rh==1440);
    assert(M11_Render_ComputePresentationRect(7680,2160,w,h,M11_SCALE_FIT,0,
        M11_DISPLAY_ASPECT_32_9,&x,&y,&rw,&rh)==M11_RENDER_OK);
    assert(x==0 && y==0 && rw==7680 && rh==2160);
    assert(M11_Render_MapPointToDrawableFramebuffer(3840,1080,7680,2160,
        7680,2160,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_32_9,&fx,&fy));
    assert(fx==1920 && fy==1080);
    assert(M11_Render_MapPointToDrawableFramebuffer(1920,1080,3840,2160,
        3840,2160,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_32_9,&fx,&fy));
    assert(fx==1920 && fy==1080);
    assert(!M11_Render_MapPointToDrawableFramebuffer(1920,100,3840,2160,
        3840,2160,w,h,M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_32_9,&fx,&fy));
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
    assert(!intent.valid); /* No authenticated campaign media in this fixture. */
    free(state);
    assert(remove(argv[1])==0);
    return 0;
}
