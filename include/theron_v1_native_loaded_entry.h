#ifndef THERON_V1_NATIVE_LOADED_ENTRY_H
#define THERON_V1_NATIVE_LOADED_ENTRY_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_host_audio_clock_bridge.h"

/* Resumable block transfer. Modes 0 and 1 alternate VDC destination and
 * source respectively. Modes 2 and 3 increment both addresses, with mode 3
 * restricted to main RAM. Mode 4 is the source-qualified $DA89 memory TIA
 * with alternating main-RAM destination. Zero-initialize before first use. A FRAME does
 * not complete the instruction or permit IRQ sampling. */
typedef struct {
    uint16_t src, dst;
    unsigned mode;
    unsigned len,index,ratio,phase;
    uint64_t left;
    TheronV1ColdCpu cpu;
    uint8_t mpr[8],byte;
    bool active;
} TheronV1NativeLoadedTia;
typedef enum {
    THERON_NATIVE_TIA_ERROR=-1, THERON_NATIVE_TIA_STEP,
    THERON_NATIVE_TIA_FRAME, THERON_NATIVE_TIA_DONE
} TheronV1NativeTiaResult;
bool theron_v1_native_loaded_tia_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned master_per_cycle);
TheronV1NativeTiaResult theron_v1_native_loaded_tia_step(
    TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,
    TheronV1HostAudioClockBridge *,uint64_t boundary_budget);

typedef enum {
    THERON_LOADED_ENTRY_INVALID=-1,
    THERON_LOADED_ENTRY_STEP,
    THERON_LOADED_ENTRY_CALL,
    THERON_LOADED_ENTRY_RETURN
} TheronV1LoadedEntryResult;
/* Source-checked CD_EXEC entry through the JSR $8000. CALL leaves the
 * destination unexecuted with the source return frame on the live stack.
 * The same owner executes the $804B and $823F calls and the live
 * VBlank wait, $8243 table copy and $81D4 setup. The $E006
 * CD_GET_DIR vector enters $EB8F. The loaded track-address path
 * reads the directory from the live drive, converts its MSF address,
 * restores MPR6 and returns through $81E3 to $8012. Other supported
 * continuations stop at their next source boundary.
 * The caller owns instruction timing and interrupt sampling between steps.
 * $FFF5 is the verified System Card 3 vector-bank byte for this boot ABI. */
TheronV1LoadedEntryResult theron_v1_native_loaded_entry_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Loaded $CF02 prefix. The block transfer and later calls remain external. */
TheronV1LoadedEntryResult theron_v1_native_loaded_startup_cf02_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *,bool jp);
/* Shared bank-one MSF conversion. The cold selector owns the caller and
 * must clock each returned instruction. */
TheronV1LoadedEntryResult theron_v1_native_syscard_msf_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
