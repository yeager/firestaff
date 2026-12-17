#ifndef THERON_V1_NATIVE_LOADED_VDC_H
#define THERON_V1_NATIVE_LOADED_VDC_H
#include "theron_v1_native_loaded_entry.h"
/* Execute the loaded $8012 regional VCE/VDC table call through RTS.
 * Each step uses the live code, table, stack and device bus. */
TheronV1LoadedEntryResult theron_v1_native_loaded_vdc_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Execute $8015 and the bank-switch wrapper at $8054. CALL leaves
 * $8066 unexecuted with its BSR frame on the live stack. Once that
 * routine returns to $805E, resume here through RTS to $8018. */
TheronV1LoadedEntryResult theron_v1_native_loaded_video_bank_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
