#ifndef NEXUS_V1_VDP2_SCENE_COMPOSITOR_H
#define NEXUS_V1_VDP2_SCENE_COMPOSITOR_H

#include <stddef.h>
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_vdp2_capture_compositor.h"
#include "nexus_v1_vdp2_tilemap_capture_compositor.h"

typedef struct Nexus_V1_Vdp2GameplayWorkspace Nexus_V1_Vdp2GameplayWorkspace;

/* Sequential renders may reuse this storage. It must not be shared by
 * concurrent compositions. */
Nexus_V1_Vdp2GameplayWorkspace *nexus_v1_vdp2_gameplay_workspace_create(void);
void nexus_v1_vdp2_gameplay_workspace_destroy(Nexus_V1_Vdp2GameplayWorkspace *workspace);

typedef struct {
    uint32_t rgba[NEXUS_FB_W * NEXUS_FB_H];
} Nexus_V1_Vdp2SceneFrame;

typedef struct {
    const Nexus_V1_SceneVdp1WordSurface *display;
    const uint8_t *vram, *cram, *registers;
    size_t vram_size, cram_size, registers_size;
    /* All spans describe the same display state. Saturn bus byte order. */
    int display_state_verified;
} Nexus_V1_Vdp2SceneInput;

typedef struct {
    int valid;
    unsigned int direct_pixels, palette_pixels, nbg0_pixels, nbg1_pixels, nbg2_pixels;
} Nexus_V1_Vdp2SceneReceipt;

/* Execute the shadow initialization at 06085060 on the game's work RAM.
 * The caller supplies the live, verified RAM image. Hardware registers are
 * unchanged until the game transfers the shadows. */
int nexus_v1_vdp2_scene_init_shadow(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply 060858C8 to the VDP2 color RAM control shadow and dirty flags.
 * Arguments are the three byte-sized SH-2 inputs. */
int nexus_v1_vdp2_scene_color_ram_control(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t mode,
    uint8_t offset, uint8_t entry);

/* Clear selected bits in the VDP2 VRAM allocation shadows (060859CC). */
int nexus_v1_vdp2_scene_clear_vram_mask(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint32_t mask);

/* Allocate a VRAM bank for a single mask from 0100 through 8000 or
 * the platform's combined mask 4013C.
 * Returns its Saturn bus address, or zero when no bank is available.
 * In display modes 0 through 2, the retail routine clears the old allocation
 * for the mask even when no slot is available. Unsupported inputs leave RAM
 * unchanged. Exhaustion is reported as zero. */
uint32_t nexus_v1_vdp2_scene_allocate_vram_bank(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint32_t mask);

/* Apply the selected priority fields with the byte value from 06085B04. */
int nexus_v1_vdp2_scene_priority(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint32_t mask, uint8_t priority);

/* Execute the eight sprite-priority assignments at 06037C3A..06037C6A. */
int nexus_v1_vdp2_scene_init_sprite_priorities(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Execute the platform display setup block at 06037C30..06037C74.
 * The caller supplies the shadows and allocation state at that boundary. */
int nexus_v1_vdp2_scene_init_platform_display(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Set the display mode bits and request a shadow transfer (060856FA). */
int nexus_v1_vdp2_scene_set_display_mode(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, unsigned mode);

/* Execute the mode selection and display setup at 06037C2A..06037C74. */
int nexus_v1_vdp2_scene_init_platform_video(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply the VDP2 VRAM fills performed by 06038108. */
int nexus_v1_vdp2_init_platform_vram(const uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vram, size_t vram_size);

/* Apply the 06086ECC platform call with argument 1. The caller receives
 * the word written to system control address 25D00002. */
int nexus_v1_vdp2_scene_init_platform_system(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint16_t *system_control);

/* Execute the platform block at 06037BEE..06037C74. */
int nexus_v1_scene_init_platform(uint8_t *work_ram_high, size_t work_ram_size,
    int scene_verified, uint8_t *vdp2_vram, size_t vdp2_vram_size,
    uint16_t *system_control);

/* Prepare the four normal-background configuration records at
 * 06037C76..06037D06, before the first format call. */
int nexus_v1_vdp2_scene_init_platform_configs(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply 060846F2(4, 06080AF8) after the platform configuration. */
int nexus_v1_vdp2_scene_init_platform_format0(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply the first background format, priority and VDP2 clear through
 * 06037D90. The following framebuffer transfer remains pending. */
int nexus_v1_scene_init_platform_first_background(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Project 06086F52 through its wait boundary. Returns 1 when complete,
 * 2 when the framebuffer request awaits an interrupt, and 0 on invalid input. */
int nexus_v1_scene_request_framebuffer(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Check the two flags waited on by 06086F52 after a pending request. */
int nexus_v1_scene_poll_framebuffer(const uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Service a pending platform request in system mode zero at VBlank.
 * A written control word belongs to VDP1 register 25D00002. */
typedef struct {
    int control_written;
    uint16_t control_word;
} Nexus_V1_PlatformFramebufferResult;

int nexus_v1_scene_platform_framebuffer_interrupt(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint16_t edsr,
    Nexus_V1_PlatformFramebufferResult *result);

/* Apply the second background and its VRAM initialization through
 * 06037DE4. The following framebuffer request is separate. */
int nexus_v1_scene_init_platform_second_background(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Apply the third background and its VRAM initialization through
 * 06037E38. The following framebuffer request is separate. */
int nexus_v1_scene_init_platform_third_background(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Apply the fourth background and cycle-pattern setup through 06037EDC. */
int nexus_v1_scene_init_platform_fourth_background(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Palette uploads requested by 0603851C after its framebuffer wait.
 * Source addresses refer to the original high work RAM table. */
typedef struct {
    uint32_t source_address;
    uint16_t color_index;
} Nexus_V1_PlatformPaletteRequest;

int nexus_v1_scene_begin_platform_palette(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Returns the number of nonzero entries, or -1 on invalid input.
 * The caller must complete the framebuffer wait before submitting uploads. */
int nexus_v1_scene_platform_palette_requests(const uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified,
    Nexus_V1_PlatformPaletteRequest *requests, size_t capacity);

/* Execute the retail 06085928 uploads into a raw bus aperture beginning
 * at 25F00000. The aperture preserves bus addresses before hardware mirroring. */
int nexus_v1_scene_upload_platform_palette(const uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *bus_aperture,
    size_t aperture_size);

/* Decode the embedded PRS3 resource and apply 060385D8..060385F2.
 * This precedes the command-buffer upload. */
int nexus_v1_scene_load_platform_command_texture(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Apply 06038C02 and its 06084034 command-buffer upload. */
int nexus_v1_scene_init_platform_command_buffer(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Owned platform startup state. Assets are copied or loaded during creation.
 * Hardware responses are supplied at the boundaries reported by advance. */
typedef struct Nexus_V1_PlatformCdStatus Nexus_V1_PlatformCdStatus;
typedef struct Nexus_V1_PlatformBootstrap Nexus_V1_PlatformBootstrap;
typedef struct {
    const uint8_t *high, *low, *vdp1, *vdp2, *aperture, *vdp1_registers;
    uint16_t system_control;
} Nexus_V1_PlatformBootstrapView;

Nexus_V1_PlatformBootstrap *nexus_v1_platform_bootstrap_create(
    const uint8_t *dm, size_t dm_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size, uint32_t low_arena_base);
/* Complete startup for a synchronous software display and local, authenticated
 * media. The returned owner is ready for platform_bootstrap_view. */
Nexus_V1_PlatformBootstrap *nexus_v1_platform_bootstrap_create_ready(
    const uint8_t *dm, size_t dm_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size, uint32_t low_arena_base);
void nexus_v1_platform_bootstrap_destroy(Nexus_V1_PlatformBootstrap *boot);
/* Return 1 when ready, 2 for a framebuffer interrupt, 3 for CD results,
 * 5 for the title VBlank, or 0 on failure. Title pool and video setup
 * are performed internally. Repeated calls preserve a pending boundary. */
int nexus_v1_platform_bootstrap_advance(Nexus_V1_PlatformBootstrap *boot);
int nexus_v1_platform_bootstrap_framebuffer(Nexus_V1_PlatformBootstrap *boot, uint16_t edsr);
int nexus_v1_platform_bootstrap_cd(Nexus_V1_PlatformBootstrap *boot,
    int32_t first_status, int32_t second_status, Nexus_V1_PlatformCdStatus *result);
int nexus_v1_platform_bootstrap_vblank(Nexus_V1_PlatformBootstrap *boot, uint32_t counter);
/* Borrowed spans have sizes 1 MiB per RAM bank, 512 KiB per VRAM bank,
 * 0x3000 bytes for the aperture and 12 bytes for VDP1 registers.
 * The view is available only at the completed platform boundary. */
int nexus_v1_platform_bootstrap_view(const Nexus_V1_PlatformBootstrap *boot,
    Nexus_V1_PlatformBootstrapView *view);

/* Resume the verified platform sequence at its framebuffer boundaries.
 * The caller services pending framebuffer requests through the emulated
 * interrupt path before calling again. Returns 2 while waiting, 1 when
 * the platform tail color selection is ready, and 0 on invalid input.
 * Completion stops before the resource requests. */
typedef enum {
    NEXUS_PLATFORM_START = 0,
    NEXUS_PLATFORM_WAIT_FIRST,
    NEXUS_PLATFORM_WAIT_SECOND,
    NEXUS_PLATFORM_WAIT_PALETTE,
    NEXUS_PLATFORM_WAIT_DISPLAY,
    NEXUS_PLATFORM_COMMAND_BUFFER_READY,
    NEXUS_PLATFORM_WAIT_TAIL,
    NEXUS_PLATFORM_TAIL_COLOR_READY,
    NEXUS_PLATFORM_PALETTES_BOUND,
    NEXUS_PLATFORM_WAIT_NBG3,
    NEXUS_PLATFORM_BOOTSTRAP_READY,
    NEXUS_PLATFORM_WAIT_CD_STATUS,
    NEXUS_PLATFORM_WAIT_NBG0_DISABLED,
    NEXUS_PLATFORM_WAIT_NBG1_DISABLED,
    NEXUS_PLATFORM_WAIT_NBG2_DISABLED,
    NEXUS_PLATFORM_WAIT_TITLE_POOL,
    NEXUS_PLATFORM_WAIT_TITLE_VBLANK,
    NEXUS_PLATFORM_TITLE_VBLANK_READY,
    NEXUS_PLATFORM_WAIT_TITLE_VIDEO
} Nexus_V1_PlatformPhase;

int nexus_v1_scene_platform_advance(Nexus_V1_PlatformPhase *phase,
    uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    uint8_t *vdp2_vram, size_t vdp2_vram_size, uint16_t *system_control,
    uint8_t *palette_aperture, size_t aperture_size);

/* Copy the authenticated Japanese fixed resources into caller-owned
 * allocations and register categories zero and one. Allocation and disc I/O
 * remain the caller's responsibility. */
int nexus_v1_scene_load_fixed_resources(uint8_t *high, size_t high_size,
    uint8_t *low, size_t low_size, uint32_t high_address, uint32_t low_address,
    const uint8_t *rhi, size_t rhi_size, const uint8_t *rlow, size_t rlow_size,
    int scene_verified);

/* Initialize the Japanese boot program and its fixed resource arenas.
 * The low arena base comes from the caller's Saturn memory layout. */
int nexus_v1_scene_bootstrap_begin(uint8_t *high, size_t high_size,
    uint8_t *low, size_t low_size, uint32_t low_arena_base,
    const uint8_t *dm, size_t dm_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size);

/* Advance startup. Service framebuffer interrupts on result 2, supply
 * CD status results on result 3, initialize the title pool on result 4,
 * and continue until result 1. Result 5 waits for the title VBlank counter.
 * Result 6 applies the title video setup with the VDP1 register image. */
int nexus_v1_scene_bootstrap_advance(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t high_size, const uint8_t *low, size_t low_size,
    uint8_t *vram, size_t vram_size, uint16_t *system_control,
    uint8_t *aperture, size_t aperture_size);

/* Allocate the two fixed resources from the live work RAM arenas, then
 * load and register them. Failure leaves both work RAM banks unchanged. */
int nexus_v1_scene_allocate_fixed_resources(uint8_t *high, size_t high_size,
    uint8_t *low, size_t low_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size, int scene_verified);

/* Resolve 060285DC records in either work RAM bank. Missing or invalid
 * records leave address unchanged. */
int nexus_v1_scene_resource_lookup(const uint8_t *high, size_t high_size,
    const uint8_t *low, size_t low_size, unsigned table_index, uint32_t tag,
    uint32_t entry_index, uint32_t *address);

struct Nexus_V1_PlatformCdStatus {
    int first_status_error;
    int retry_required;
};

/* Deliver the scheduler's observed VBlank counter after result 5.
 * A zero counter leaves the startup wait pending. */
int nexus_v1_scene_bootstrap_title_vblank(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t high_size, uint32_t counter);

/* Initialize the title pool and its work tables after result 4. */
int nexus_v1_scene_bootstrap_title_pool(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t high_size, const uint8_t *dm, size_t dm_size,
    uint8_t *vdp1, size_t vdp1_size, uint8_t *registers, size_t registers_size);

/* Supply the actual CD driver results after advance returns 3.
 * The next result follows the same convention as bootstrap_advance. */
int nexus_v1_scene_bootstrap_cd_complete(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t high_size, int32_t first_status, int32_t second_status,
    Nexus_V1_PlatformCdStatus *result);

/* Project the startup bookkeeping after the two CD status calls at
 * 0601E780. The caller supplies the actual CD driver results. */
int nexus_v1_scene_platform_cd_status(uint8_t *high, size_t high_size,
    int scene_verified, int32_t first_status, int32_t second_status,
    Nexus_V1_PlatformCdStatus *result);

/* Resolve the five TEXT records and TABL, then initialize the display
 * descriptor used by the retail startup at 06039378. */
int nexus_v1_scene_bind_platform_text_tables(uint8_t *high, size_t high_size,
    const uint8_t *low, size_t low_size, int scene_verified);

/* Bind both platform PALT records and clear their work area.
 * No state changes occur if either record is unavailable. */
int nexus_v1_scene_bind_platform_palettes(uint8_t *high, size_t high_size,
    const uint8_t *low, size_t low_size, int scene_verified);

/* Disable NBG3 and set its priority at 060388A0 before its VBlank wait. */
int nexus_v1_scene_disable_platform_nbg3(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply the title pool's VDP1 reset and framebuffer bounds. */
int nexus_v1_scene_title_pool_video_initialize(uint8_t *high, size_t high_size,
    uint8_t *vdp1, size_t vdp1_size, uint8_t *registers, size_t registers_size);

/* Project the VDP1 and framebuffer setup after the title VBlank.
 * registers is the 12-byte VDP1 register image in bus order. */
int nexus_v1_scene_bootstrap_title_video(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t high_size, uint8_t *registers, size_t registers_size);

/* Project 0608D41C and return its TVMR hardware write. */
int nexus_v1_scene_platform_tvmr(uint8_t *high, size_t size, int verified,
    uint16_t mode, uint16_t clock_index, uint16_t double_clock,
    uint16_t *tvmr_write);

/* Apply the startup sprite window reset at 06038A24(0,0,0). */
int nexus_v1_scene_reset_platform_sprite_window(uint8_t *high, size_t size, int verified);

/* Disable NBG0, NBG1 or NBG2 at 060388A0 before its VBlank wait. */
int nexus_v1_scene_disable_platform_background(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, unsigned layer);

/* Restore NBG3 using its configured priority at 06038848. */
int nexus_v1_scene_enable_platform_nbg3(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Prepare the VBlank request at 06037F60..06037F92. */
int nexus_v1_scene_prepare_platform_tail(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply the color-control updates at 06037F94..06037FD6 after VBlank. */
int nexus_v1_vdp2_scene_platform_tail_color(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply the four color selections at 06037F2C..06037F4A. */
int nexus_v1_vdp2_scene_init_platform_color_selections(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply the two platform interrupt and VDP2 command setup calls at
 * 06037F4C..06037F56. */
int nexus_v1_scene_init_platform_interrupts(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, uint8_t *vdp2_vram,
    size_t vdp2_vram_size);

/* Apply 060840B4 with zero arguments and no installed callback. */
int nexus_v1_vdp2_scene_init_platform_tv_mode(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Apply 06084274 with the startup configuration prepared at 06037C0C.
 * The preceding 060840B4 setup remains the caller's responsibility. */
int nexus_v1_vdp2_scene_init_platform_layout(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Execute 06037C02..06037C74 with no installed TV mode callback. */
int nexus_v1_vdp2_scene_init_platform_startup(uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);

/* Copy the game's VDP2 register shadows into a bus-order display image.
 * The caller binds the high work RAM to the active Japanese DM scene and
 * initializes registers with the hardware state. Status, counters and the
 * reserved word at 0xfe retain their supplied values. Failure is atomic. */
int nexus_v1_vdp2_scene_registers_from_shadow(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    uint8_t *registers, size_t registers_size);
/* Check the shadow-controlled register banks against a same-frame hardware
 * snapshot. Hardware-only registers are excluded. */
int nexus_v1_vdp2_scene_registers_match_shadow(const uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified, const uint8_t *registers, size_t registers_size);

/* Project the BGON and priority effects of 06038848/060388a0 onto a
 * bus-order register image. This covers those fields only. Other screen
 * settings and the game's work-RAM bookkeeping remain the caller's
 * responsibility. The priority is read from the live game configuration.
 * Failure leaves the register image unchanged. */
int nexus_v1_vdp2_scene_project_normal_display(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    unsigned layer, int enabled, uint8_t *registers, size_t registers_size);

/* Project the NBG0 character format, pattern-name control and plane size
 * fields from the active game configuration (060846f2, selector 4).
 * Remaining registers and fields are preserved. Failure is atomic. */
int nexus_v1_vdp2_scene_project_nbg0_format(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    uint8_t *registers, size_t registers_size);

/* Project the NBG1 format fields from its live configuration. Other
 * register fields remain unchanged. Failure leaves the image unchanged. */
int nexus_v1_vdp2_scene_project_nbg1_format(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    uint8_t *registers, size_t registers_size);

/* Project the NBG2 format and map registers from the active configuration. */
int nexus_v1_vdp2_scene_project_nbg2_format(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    uint8_t *registers, size_t registers_size);

/* Project the NBG3 format and map registers from the active configuration. */
int nexus_v1_vdp2_scene_project_nbg3_format(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    uint8_t *registers, size_t registers_size);

/* Project the NBG0 or NBG1 map bank and four plane addresses. */
int nexus_v1_vdp2_scene_project_nbg01_maps(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    unsigned layer, uint8_t *registers, size_t registers_size);

/* Compose the bounded 320x224 title profile with a zoomed NBG0 bitmap and
 * type-6 sprites. NBG0 scroll uses 11.8 precision and both zoom increments
 * must be nonzero.
 * Sprite priority comes from the priority registers. Priority 5
 * uses the selected color calculation ratio. Normal shadows respect SDCTL
 * and sprite priority. Color offsets are applied after composition.
 * Unsupported display profiles are rejected.
 * The caller supplies live display state and establishes source ownership.
 * Output is unchanged on failure. No presentation permission is implied. */
int nexus_v1_vdp2_scene_compose_title(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneReceipt *receipt);

/* Compose the title's normal-background layer combinations, including
 * intervals with only the back screen and sprites visible.
 * The dual-layer profile admits the title's sprite priority registers.
 * The caller supplies same-state bitmap, map, character data and CRAM.
 * Unsupported register profiles leave the output unchanged. */
int nexus_v1_vdp2_scene_compose_title_nbg1(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneReceipt *receipt);
/* Build NBG0 accumulators from bus-order register snapshots taken at
 * the start of each line. Only non-interlaced, non-mosaic lines without
 * line or vertical-cell scroll are supported. The caller supplies complete
 * snapshots in output order from the same frame. */
int nexus_v1_vdp2_scene_build_startup_rows(
    Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t capacity,
    const uint8_t *line_registers, size_t register_stride, size_t line_count);
/* Build NBG0 or NBG1 row accumulators from ordered line-start snapshots.
 * Layer must be 0 or 1. The same restrictions as build_startup_rows apply. */
int nexus_v1_vdp2_scene_build_normal_rows(
    Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t capacity,
    const uint8_t *line_registers, size_t register_stride, size_t line_count,
    unsigned layer);

typedef struct {
    int valid;
    unsigned int nbg0_pixels, sprite_pixels, back_pixels;
} Nexus_V1_Vdp2StartupRowsReceipt;

/* Compose the startup profile with live NBG0 row accumulators. NBG1 is
 * decoded and checked for transparency from the supplied VRAM. All state
 * must describe the same frame and row span. Output is unchanged on failure. */
int nexus_v1_vdp2_scene_compose_startup_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_Vdp2StartupRowsReceipt *receipt);

typedef struct {
    int valid;
    int vdp1_rgb_pixels, vdp1_palette_pixels;
    int nbg0_pixels, nbg1_pixels, nbg2_pixels;
    int back_pixels;
} Nexus_V1_Vdp2SceneGameplayReceipt;

/* Decode the NBG0 layer of a verified display state without asserting that
 * the state originated in an emulator capture. */
int nexus_v1_vdp2_scene_decode_nbg0(Nexus_V1_Vdp2CapturePlane *plane,
    const Nexus_V1_Vdp2SceneInput *input, Nexus_V1_Vdp2Nbg0CapturePlaneReceipt *receipt);
/* Decode the NBG2 layer from the supplied display state. */
int nexus_v1_vdp2_scene_decode_nbg2(Nexus_V1_Vdp2CapturePlane *plane,
    const Nexus_V1_Vdp2SceneInput *input, Nexus_V1_Vdp2Nbg2CapturePlaneReceipt *receipt);
/* Decode the NBG1 layer from the supplied display state. */
int nexus_v1_vdp2_scene_decode_nbg1(Nexus_V1_Vdp2CapturePlane *plane,
    const Nexus_V1_Vdp2SceneInput *input, Nexus_V1_Vdp2Nbg1CapturePlaneReceipt *receipt);

/* Compose the bounded NBG0/NBG1/NBG2 gameplay register profile. All three
 * support integer scrolling. NBG1 and NBG2 use four 1x1-page map planes.
 * The caller supplies a source-rendered VDP1 word surface and independently
 * verified, same-state VDP2 memory and registers. Unsupported profiles and
 * color-calculation or shadow modes are rejected without changing output.
 * This operation establishes no live source ownership or presentation rights. */
int nexus_v1_vdp2_scene_compose_gameplay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Compose gameplay with NBG0 scroll accumulators for each scanline.
 * Rows must be ordered, contiguous and cover the full frame. All other
 * registers and memories must remain valid for the frame. The caller
 * verifies row ownership and timing. Output is unchanged on failure. */
int nexus_v1_vdp2_scene_compose_gameplay_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Compose NBG0 and NBG1 with independently timed scroll accumulators.
 * Both row arrays use the NBG0 row representation and must cover the frame.
 * Line/cell scroll and mosaic remain unsupported. Other state is fixed. */
int nexus_v1_vdp2_scene_compose_gameplay_layer_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    int row_state_verified, Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* NBG2 has integer scroll registers and a fixed one-pixel line increment. */
typedef struct {
    uint16_t scroll_x, scroll_y;
} Nexus_V1_Vdp2Nbg2LineState;

/* Read NBG2 scroll registers from ordered line-start snapshots. */
int nexus_v1_vdp2_scene_build_nbg2_lines(Nexus_V1_Vdp2Nbg2LineState *lines,
    size_t capacity, const uint8_t *line_registers, size_t register_stride,
    size_t line_count);

/* Build all gameplay scroll lanes from the same ordered bus-order snapshots.
 * The compositor holds other rendering registers fixed. Reject snapshots
 * whose fixed registers differ from the supplied frame state. Outputs remain
 * unchanged on failure. Memory contents and snapshot timing remain the
 * caller's responsibility. */
int nexus_v1_vdp2_scene_build_gameplay_scanlines(
    Nexus_V1_Vdp2YmirNbg0RowState *nbg0,
    Nexus_V1_Vdp2YmirNbg0RowState *nbg1,
    Nexus_V1_Vdp2Nbg2LineState *nbg2, size_t capacity,
    const uint8_t *frame_registers, size_t frame_registers_size,
    const uint8_t *line_registers, size_t register_stride, size_t line_count);

/* Compose all three normal backgrounds with independently timed scroll state.
 * NBG2 requires exactly one register state per output line. */
int nexus_v1_vdp2_scene_compose_gameplay_scanlines(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_lines, size_t nbg2_count,
    int row_state_verified, Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Compose using reusable scratch. Optional row arrays follow the same
 * constraints as the corresponding gameplay, rows and scanlines APIs.
 * Output is unchanged on failure. */
int nexus_v1_vdp2_scene_compose_gameplay_workspace(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_rows, size_t nbg2_count,
    int rows_verified, Nexus_V1_Vdp2GameplayWorkspace *workspace,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);
/* Overlay nonzero indices in the first 320x224 pixels of the NBG0 bitmap
 * before priority and color calculation. The bitmap must be 512x256 at
 * VRAM zero. The caller verifies the source indices and matching palette. */
int nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_rows, size_t nbg2_count,
    int rows_verified, Nexus_V1_Vdp2GameplayWorkspace *workspace,
    const uint8_t *overlay, size_t overlay_size, Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

typedef struct {
    Nexus_V1_SceneVdp1BatchReceipt draws;
    Nexus_V1_Vdp2SceneGameplayReceipt composition;
} Nexus_V1_SceneFrameReceipt;

/* Render ordered source-bound VDP1 draws over input->display, then compose
 * with the same frame's VDP2 state. A zero draw count composes the supplied
 * display directly. The caller owns ordering, base contents and state binding.
 * Output and receipt are unchanged if either stage fails. */
int nexus_v1_vdp2_scene_render_gameplay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneFrameReceipt *receipt);

/* Render ordered VDP1 draws and compose with verified NBG0 scanline state.
 * The row contract is identical to compose_gameplay_rows. Output and receipt
 * remain unchanged if either stage fails. */
int nexus_v1_vdp2_scene_render_gameplay_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_SceneFrameReceipt *receipt);

/* Convert the composed frame to SDL RGBA32 byte order for the host renderer.
 * The output buffer must not overlap the frame. */
int nexus_v1_vdp2_scene_rgba_bytes(const Nexus_V1_Vdp2SceneFrame *frame,
                                  uint8_t *rgba, size_t capacity);
/* Convert an opaque frame to an exact 256-color host palette and indices.
 * The buffers must not overlap. Rejects excess colors or nonopaque pixels
 * without changing either output. */
int nexus_v1_vdp2_scene_indexed(const Nexus_V1_Vdp2SceneFrame *frame,
    uint8_t *indices, size_t capacity, uint8_t rgb[256][3], unsigned *color_count);
#endif
