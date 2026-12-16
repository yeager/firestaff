#ifndef THERON_V1_BOOT_SCENE_DRAW_JP_H
#define THERON_V1_BOOT_SCENE_DRAW_JP_H

#include "theron_v1_boot.h"

/* Load optional original firmware into a value-owned profile projection.
 * The file and the Track 02 bytes are released by their respective callers.
 * Failure leaves the previous profile projection unchanged. */
bool theron_v1_boot_scene_jp_load_font(Theron_V1_BootProfile *,
    const uint8_t *track,size_t,const char *system_card_path);

/* Enter at the live $5C76 dispatch boundary. The caller supplies the
 * source-owned selector, mapped page, cursor, flags and VDC. No selector
 * or timing is inferred from the cold $C807 stage. */
TheronV1SceneDrawRecordRoute theron_v1_boot_scene_draw_record_jp(
    const Theron_V1_BootProfile *,uint8_t selector,const uint8_t *page4,
    size_t page4_size,uint8_t base_0000,bool decimal_mode,
    const uint8_t *surface,size_t surface_size,const TheronV1SceneDrawJpLive *,
    Theron_V1_VdcDevice *);
#endif
