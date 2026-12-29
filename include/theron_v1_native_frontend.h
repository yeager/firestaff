#ifndef THERON_V1_NATIVE_FRONTEND_H
#define THERON_V1_NATIVE_FRONTEND_H
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_host_scene_scan.h"
#include "theron_v1_cd_drive.h"
#include "theron_v1_scene_physical_pad.h"

/* Stable-address native session. All media bytes, TOC, storage, peripheral
 * callbacks and viewport are supplied by the host. Storage and viewport must
 * remain live until close. The initialized viewport owns a heap-allocated
 * framebuffer, which scanout publication may replace. Track bytes and
 * descriptor paths remain live until close. No firmware image is required. */
typedef struct TheronV1NativeFrontend TheronV1NativeFrontend;
typedef struct {
    const uint8_t *track02, *track19;
    size_t size02, size19;
    const char *md5_02, *md5_19;
    const TheronV1CdToc *toc;
    TheronV1SceneColdBusStorage storage;
    Theron_V1_Viewport *viewport;
    unsigned audio_rate;
    bool direct_start, mouse, debug_loaded_trace;
    /* Optional original audio track descriptors, paired by region. */
    const char *cue, *ccd, *img;
    /* Optional original US CloneCD subchannel image. Verified and copied
     * during open, so the caller may release it after open returns. */
    const uint8_t *subchannel;
    size_t subchannel_size;
    /* Optional immutable in-memory CloneCD descriptor and image. Borrowed
     * until close. Mutually exclusive with cue/ccd/img paths. */
    const uint8_t *ccd_bytes,*img_bytes;
    size_t ccd_size,img_size;
    /* Borrowed original Japanese Rev 1 PCM until close. Mutually exclusive
     * with the path-based CUE and CloneCD descriptors. */
    const uint8_t *jp_audio13,*jp_audio17;
    size_t jp_size13,jp_size17;
    /* Optional original JP ZIP pathname for other audio tracks. The path
     * is copied on open. Members are authenticated before playback. */
    const char *jp_zip_path;
    /* Optional authenticated bitmap-only JP font asset, borrowed until close. */
    const uint8_t *jp_font;
    size_t jp_font_size;
    /* Optional separate 12-by-12 bitmap data, borrowed until close. */
    const uint8_t *jp_font_small;
    size_t jp_font_small_size;
} TheronV1NativeFrontendConfig;

typedef enum {
    THERON_FRONTEND_ERROR=-1,
    THERON_FRONTEND_STEP=0,
    THERON_FRONTEND_FRAME,
    THERON_FRONTEND_AUDIO,
    THERON_FRONTEND_BOUNDARY
} TheronV1NativeFrontendResult;

TheronV1NativeFrontend *theron_v1_native_frontend_open(const TheronV1NativeFrontendConfig *);
/* Advance one source instruction or drain clock debt. On FRAME, drain audio
 * and call next_frame before stepping again. The budget must be at least
 * 200 scanlines for bounded source block transfers. On AUDIO, drain the
 * scheduled samples and retry the same step. A boundary preserves live state
 * for inspection and cannot be resumed by this owner. */
TheronV1NativeFrontendResult theron_v1_native_frontend_step(
    TheronV1NativeFrontend *,uint64_t scanline_budget);
bool theron_v1_native_frontend_next_frame(TheronV1NativeFrontend *);
/* The selected mouse attaches at the live game handoff. Firmware uses a
 * standard pad; motion before handoff is discarded. */
TheronV1ScenePhysicalPad *theron_v1_native_frontend_port(TheronV1NativeFrontend *);
uint64_t theron_v1_native_frontend_master(const TheronV1NativeFrontend *);
bool theron_v1_native_frontend_game_started(const TheronV1NativeFrontend *);
/* The live source has entered the gameplay main loop. */
bool theron_v1_native_frontend_gameplay_ready(const TheronV1NativeFrontend *);
/* Publish held physical buttons (I, II, Select, Run, Up, Right, Down, Left).
 * Mouse deltas are accumulated by the live serial port. Unfocused samples
 * release buttons and discard incoming motion. */
bool theron_v1_native_frontend_pad(TheronV1NativeFrontend *,uint8_t held,bool focused);
/* Log changes to the nibbles actually sampled by the guest standard port.
 * The diagnostic is disabled by default and has no effect on input. */
void theron_v1_native_frontend_debug_input(TheronV1NativeFrontend *,bool enabled);
/* Retain a non-repeating host key make until the corresponding standard-pad
 * nibble is read. Held state is still published separately by pad().
 * Returns false for a physical mouse or before the standard pad attaches. */
bool theron_v1_native_frontend_key_press(TheronV1NativeFrontend *,uint8_t bits);
/* Ordered host key edges. The opaque key identity distinguishes aliases.
 * Direction makes remain held for mouse-chord detection until release. */
bool theron_v1_native_frontend_key_make(TheronV1NativeFrontend *,unsigned key,uint8_t bits);
void theron_v1_native_frontend_key_release(TheronV1NativeFrontend *,unsigned key);
/* Absolute host pointer in the M11 320x200 presented coordinate system.
 * Publish observed changes only; a stationary pointer does not reclaim
 * ownership after keyboard/gamepad takeover. Unfocused samples release it. */
void theron_v1_native_frontend_pointer(TheronV1NativeFrontend *,int x,int y,
    bool left,bool right,bool focused);
/* Publish ordered host motion without creating a button edge. An excursion
 * outside the presented image cancels a held target until its release. */
bool theron_v1_native_frontend_pointer_motion(TheronV1NativeFrontend *,int x,int y,
    bool focused);
/* Publish an ordered host button edge even when a full click occurs between
 * pointer polls. Coordinates use the same presented raster as pointer().
 * Returns false when this session does not own standard-pad pointer input. */
bool theron_v1_native_frontend_pointer_button(TheronV1NativeFrontend *,int x,int y,
    bool right,bool down,bool focused);
/* SDL presentation uses content framebuffer pixels. These variants retain
 * that precision for inventory hit testing; world/pad steering continues
 * to use the same normalized 320x200 coordinates as the legacy entry points.
 * Coordinates outside the framebuffer cancel the gesture.
 */
bool theron_v1_native_frontend_pointer_motion_framebuffer(TheronV1NativeFrontend *,
    int x,int y,int width,int height,bool focused);
bool theron_v1_native_frontend_pointer_button_framebuffer(TheronV1NativeFrontend *,
    int x,int y,int width,int height,bool right,bool down,bool focused);
/* Returns false for the standard-pad configuration. */
bool theron_v1_native_frontend_mouse_button(TheronV1NativeFrontend *,
    bool right,bool down,bool focused);
bool theron_v1_native_frontend_mouse(TheronV1NativeFrontend *,int16_t dx,int16_t dy,
    uint8_t buttons,bool focused);
/* Mix scheduled stereo into an existing interleaved S16 host buffer. */
size_t theron_v1_native_frontend_mix(TheronV1NativeFrontend *,int16_t *,size_t frames);
/* Last complete backup-latch transaction, never an in-progress write. */
/* Last validated retail image at a closed backup latch. Physical BRAM
 * and the unfiltered committed image remain available separately. */
bool theron_v1_native_frontend_accepted_bram(const TheronV1NativeFrontend *,
    uint8_t *out,size_t size);
bool theron_v1_native_frontend_committed_bram(const TheronV1NativeFrontend *,
    uint8_t *out,size_t size);
/* Number of live guest PSG writes observed since power-on. */
uint64_t theron_v1_native_frontend_psg_writes(const TheronV1NativeFrontend *);
uint16_t theron_v1_native_frontend_vector(const TheronV1NativeFrontend *);
/* Read-only live CPU and phase snapshot, also available after a stop.
 * False means no valid owner is available. The output is always initialized
 * when non-null. No bus reads or clock advances are performed. */
bool theron_v1_native_frontend_snapshot(const TheronV1NativeFrontend *,
    TheronV1NativeSnapshot *);
/* Enable or disable loaded-source tracing. Enabling starts a new history. */
bool theron_v1_native_frontend_set_debug_trace(TheronV1NativeFrontend *,bool);
/* Read the opt-in loaded-source trace without touching the guest bus. */
size_t theron_v1_native_frontend_debug_trace(const TheronV1NativeFrontend *,
    TheronV1NativeTraceEntry *,size_t);
enum { THERON_NATIVE_DEBUG_STACK_MAX = 64 };
/* Copy live stack bytes after SP for debugger diagnostics. Only mapped main
 * RAM is read. Failure leaves the output unchanged. */
bool theron_v1_native_frontend_debug_stack(const TheronV1NativeFrontend *,
    uint8_t *bytes,size_t count);
/* Retrieve bounded AD_TRANS events when loaded tracing is enabled. */
size_t theron_v1_native_frontend_cd_events(const TheronV1NativeFrontend *,
    TheronV1NativeCdEvent *,size_t);
/* Inspect the CD interrupt mask and status without reading the device bus. */
bool theron_v1_native_frontend_debug_cd_irq(const TheronV1NativeFrontend *,
    uint8_t *mask,uint8_t *status);
/* Non-destructive CD/ADPCM timing snapshot. Times use master ticks.
 * Phase uses TheronV1CdPhase values. No guest bus accesses occur. */
typedef struct {
    uint64_t now,sector_due,ack_due,write_due,read_due;
    uint32_t next_lba;
    unsigned sectors_left,sector_pos,sector_len,phase;
    uint8_t irq_flags,irq_mask,dma_enable,write_data,command,data_bus;
    bool req,ack,sector_pending,ack_pending,write_pending,read_pending,dma_ack_pending;
} TheronV1NativeCdDebug;
bool theron_v1_native_frontend_debug_cd_state(const TheronV1NativeFrontend *,
    TheronV1NativeCdDebug *);
/* Non-destructive VDC interrupt state. Reading the guest status port would
 * acknowledge the IRQ, so this copies the device's internal state. */
typedef struct {
    uint16_t control;
    uint8_t status,vblank_phase;
    bool irq_asserted;
} TheronV1NativeVdcDebug;
bool theron_v1_native_frontend_debug_vdc_state(const TheronV1NativeFrontend *,
    TheronV1NativeVdcDebug *);
/* Borrow the last complete active raster before display projection.
 * The pixels remain valid until the next frame is advanced or the owner closes.
 * Returns false when the latest scanout was suppressed or unavailable. */
bool theron_v1_native_frontend_debug_active_raster(const TheronV1NativeFrontend *,
    const uint32_t **pixels,size_t *stride,unsigned *width,unsigned *height);
/* Live logical CPU address, including after a boundary or failed step. */
uint16_t theron_v1_native_frontend_pc(const TheronV1NativeFrontend *);
void theron_v1_native_frontend_close(TheronV1NativeFrontend *);
#endif
