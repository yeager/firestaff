#ifndef THERON_V1_M11_SCENE_SCAN_H
#define THERON_V1_M11_SCENE_SCAN_H

#include "m11_game_view.h"
#include "theron_v1_host_scene_scan.h"

/* Publish an explicitly scheduled cold scan through the active M11 view.
 * The caller owns source execution, IRQ timing, devices and scanout storage.
 * This entry does not schedule frames or replace the ordinary render path. */
bool M11_GameView_TheronPublishColdScanout(const M11_GameViewState *,
    const TheronV1HostSceneScan *,const TheronV1HostScanout *,
    TheronV1VdcDisplayClock *,Theron_V1_VdcDevice *,
    TheronV1HostScanCallback,void *,TheronV1HostScenePublication *);
#endif
