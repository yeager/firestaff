#ifndef THERON_V1_NATIVE_BOOT_BRIDGE_H
#define THERON_V1_NATIVE_BOOT_BRIDGE_H
#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_native_boot_entry.h"
#include "theron_v1_native_power_machine.h"
#include "theron_v1_host_pointer_pad.h"
#include "theron_v1_host_inventory_view.h"

/* Execute the authenticated $D0EA display routine and its decimal helper
 * under the selected scene's nested far-call frame. The caller clocks each
 * instruction and owns the enclosing far return. */
bool theron_v1_native_selected_display_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles,bool jp);

typedef struct TheronV1NativeBootBridge TheronV1NativeBootBridge;
enum { THERON_NATIVE_LOADED_TRACE_MAX = 64 };
/* One attempted instruction in the loaded source executor. */
typedef struct {
    TheronV1ColdCpu cpu;
    uint8_t mpr[8];
    bool irq;
} TheronV1NativeTraceEntry;
/* Return the newest entries in chronological order. Zero means unavailable.
 * Tracing is disabled unless explicitly enabled before stepping. */
size_t theron_v1_native_boot_bridge_trace(const TheronV1NativeBootBridge *,
    TheronV1NativeTraceEntry *,size_t);
bool theron_v1_native_boot_bridge_set_trace(TheronV1NativeBootBridge *,bool enabled);

/* Bounded observation of the most recent AD_TRANS invocation. */
enum { THERON_NATIVE_CD_EVENTS_MAX=256 };
typedef struct {
    uint64_t now;
    TheronV1ColdCpu cpu;
    uint32_t next_lba;
    unsigned phase,sector_pos,sectors_left;
    uint8_t flags,mask,dma;
    bool irq,nested,req,ack,write_pending;
} TheronV1NativeCdEvent;
size_t theron_v1_native_boot_bridge_cd_events(const TheronV1NativeBootBridge *,
    TheronV1NativeCdEvent *,size_t);
/* Read-only architectural snapshot. Phase names describe the current owner,
 * including an IRQ borrowing that owner's CPU. Validity is explicit so a
 * failed handoff never exposes an obsolete CPU. */
typedef enum {
    THERON_NATIVE_PHASE_UNKNOWN=0, THERON_NATIVE_PHASE_POWER,
    THERON_NATIVE_PHASE_GAME, THERON_NATIVE_PHASE_STARTUP,
    THERON_NATIVE_PHASE_COLORS, THERON_NATIVE_PHASE_BM,
    THERON_NATIVE_PHASE_BM_WAIT, THERON_NATIVE_PHASE_CD,
    THERON_NATIVE_PHASE_LOADED, THERON_NATIVE_PHASE_LOADED_DRAIN,
    THERON_NATIVE_PHASE_RAM_IRQ
} TheronV1NativePhase;
typedef struct {
    TheronV1ColdCpu cpu;
    uint8_t mpr[8];
    TheronV1NativePhase phase;
    uint16_t vector;
    bool cpu_valid,phase_valid,irq_active,boundary,failed;
} TheronV1NativeSnapshot;

/* Inspect live registers and ownership without reading the emulated bus. */
bool theron_v1_native_boot_bridge_snapshot(const TheronV1NativeBootBridge *,
    TheronV1NativeSnapshot *);
typedef enum {
    THERON_BOOT_BRIDGE_ERROR=-1,
    THERON_BOOT_BRIDGE_STEP=0,
    THERON_BOOT_BRIDGE_FRAME,
    THERON_BOOT_BRIDGE_BOUNDARY
} TheronV1BootBridgeResult;
/* Start at a fresh, bound power owner using an authenticated profile and
 * the caller's verified $4002 epoch, IRQ mask and prior pad samples. The
 * caller owns the live devices, media, storage and power owner at stable
 * addresses. Publish current input to the power pad before stepping.
 * Initialization can mutate hardware on failure. Discard the power owner
 * after failure or close. No firmware or input timeline is synthesized. */
TheronV1NativeBootBridge *theron_v1_native_boot_bridge_open(
    TheronV1NativePowerOn *,const Theron_V1_BootProfile *,
    const TheronV1NativeGameEntryIo *,uint16_t horizontal_phase,uint8_t irq_mask);
/* Transfer the already-running native power owner at the authenticated
 * $4002 boundary after its boot transport and entry instructions completed.
 * The live CPU, RAM, clock, IRQ controller and peripheral latches are retained.
 * No direct-entry projection is performed. The caller must keep power and
 * its device owners alive until close. On success the old power clock is
 * disabled. Discard the machine if the handoff fails after mutation. */
TheronV1NativeBootBridge *theron_v1_native_boot_bridge_open_live(
    TheronV1NativePowerOn *,const Theron_V1_BootProfile *,
    const TheronV1NativeBootTransport *,TheronV1CpuClockSpeed);
/* Transfer a completed native cold boot at $4002. The caller retains the
 * power machine and all borrowed devices until the bridge is closed. */
TheronV1NativeBootBridge *theron_v1_native_boot_bridge_open_power(
    TheronV1NativePowerMachine *,const Theron_V1_BootProfile *);

/* Authenticate and enable the regional game IRQ continuations before the
 * first step. The track is borrowed only for this call. */
bool theron_v1_native_boot_bridge_enable_game_sources(
    TheronV1NativeBootBridge *,const uint8_t *,size_t,const char *md5);
/* Bind authenticated original CD-DA before stepping. The bridge owns the
 * authenticated PCM and detaches it on close. JP requires the original CUE and
 * referenced PCM files. US requires the original CloneCD CCD and IMG.
 * Missing or unverified audio is rejected. */
bool theron_v1_native_boot_bridge_enable_cdda_jp_zip(TheronV1NativeBootBridge *,
    const char *path);
bool theron_v1_native_boot_bridge_bind_cdda_cue(TheronV1NativeBootBridge *,const char *cue);
bool theron_v1_native_boot_bridge_bind_cdda_jp_original(TheronV1NativeBootBridge *,
    const uint8_t *,size_t,const uint8_t *,size_t);
bool theron_v1_native_boot_bridge_bind_cdda_clonecd_bytes(TheronV1NativeBootBridge *,
    const uint8_t *,size_t,const uint8_t *,size_t);
bool theron_v1_native_boot_bridge_bind_cdda_clonecd(TheronV1NativeBootBridge *,
    const char *ccd,const char *img);
/* Budget must be at least 32 scanlines to accommodate grouped source
 * instructions without partially issuing them. */
TheronV1BootBridgeResult theron_v1_native_boot_bridge_step(
    TheronV1NativeBootBridge *,uint64_t scanline_budget);
/* Publish live VDC/VCE pixels through the stage-two clock. Begin at a
 * frame origin, finish after FRAME and before next_frame. The caller owns
 * the viewport, staging storage and background counter until finish/abort.
 * Aborting discards staging and leaves hardware time unchanged. */
bool theron_v1_native_boot_bridge_scanout_begin(
    TheronV1NativeBootBridge *,const TheronV1HostScanout *);
bool theron_v1_native_boot_bridge_scanout_finish(TheronV1NativeBootBridge *);
bool theron_v1_native_boot_bridge_scanout_abort(TheronV1NativeBootBridge *);
/* Call after FRAME and before stepping again. Finish any active scanout
 * first. The runtime exposes scanout and the live physical input port. */
bool theron_v1_native_boot_bridge_next_frame(TheronV1NativeBootBridge *);
TheronV1NativeColdStage2 *theron_v1_native_boot_bridge_stage(TheronV1NativeBootBridge *);
TheronV1ScenePhysicalPad *theron_v1_native_boot_bridge_pad(TheronV1NativeBootBridge *);
/* Read-only cursor projection, available only after the authenticated sprite
 * owner has begun on this live game bus. */
/* True after the authenticated gameplay main loop is entered. */
bool theron_v1_native_boot_bridge_gameplay_ready(const TheronV1NativeBootBridge *);
bool theron_v1_native_boot_bridge_world_mode(const TheronV1NativeBootBridge *);
TheronV1HostPointerCursor theron_v1_native_boot_bridge_cursor(const TheronV1NativeBootBridge *);
/* A recognized inventory mode returns true even if its live table cannot
 * be read. In that case valid is false and pointer clicks must be blocked.
 */

bool theron_v1_native_boot_bridge_inventory(TheronV1NativeBootBridge *,
    TheronV1HostInventoryView *);

/* BOUNDARY stops at $8006 or at an unsupported interrupt/service. The
 * stage remains live for inspection or transfer. A nonzero vector denotes
 * an external IRQ. The bridge cannot resume after a boundary. */
uint16_t theron_v1_native_boot_bridge_vector(const TheronV1NativeBootBridge *);
void theron_v1_native_boot_bridge_close(TheronV1NativeBootBridge *);
#endif
