#ifndef THERON_V1_NATIVE_SAVE_BOOT_H
#define THERON_V1_NATIVE_SAVE_BOOT_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_SAVE_BOOT_INVALID=-1,
    THERON_SAVE_BOOT_STEP,
    THERON_SAVE_BOOT_TII,
    THERON_SAVE_BOOT_FADE,
    THERON_SAVE_BOOT_PSG
} TheronV1SaveBootResult;

/* CD-loaded startup, not the cold IPL. TII leaves the CPU at $4002 for
 * the caller's clocked block transfer. FADE leaves the authentic JSR frame
 * on the stack and PC at $E02D for the System Card service. */
TheronV1SaveBootResult theron_v1_native_save_boot_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Validate the post-save JSR frame's raw return address and its original
 * caller bytes. This is separate from the cold startup PSG caller. */
bool theron_v1_native_save_boot_psg_caller(TheronV1SceneColdMappedBus *,uint16_t raw);
/* Qualify both the $E04E read and $E054 cleanup delete caller. */
bool theron_v1_native_save_boot_bm_caller(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *);
/* Validate the post-BM TII before handing it to the clocked transfer owner. */
bool theron_v1_native_save_boot_tii(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned *length);
/* Clock one mapper instruction after the copied entry is in CD RAM.
 * done marks the following BSR boundary. */
bool theron_v1_native_save_boot_map(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool *done);
/* Execute the post-copy BSR and second CD descriptor setup.
 * service marks the live $E009 JSR handoff. */
bool theron_v1_native_save_boot_cd(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool *service);
/* Resume the post-save CD result. next is 1 for a retry and 2 for
 * the following first-descriptor boundary. */
bool theron_v1_native_save_boot_cd_return(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,unsigned *next);
/* Post-PSG startup through the VCE clear loop. Includes $E05A, regional seed and nested $E04E BM_READ frame. After service return
 * handles the successful caller return through the $73 block-transfer boundary.
 * A nonzero BM result stops before the separate $E054 service.
 * Each successful step owns one instruction and reports its CPU cycles. */
bool theron_v1_native_save_boot_post_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
