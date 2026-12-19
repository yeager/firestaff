#ifndef THERON_V1_HOST_SCENE_SCAN_H
#define THERON_V1_HOST_SCENE_SCAN_H
#include "theron_v1_host_scan_frame.h"
#include "theron_v1_viewport_native_frame.h"
#include "theron_v1_boot_scene_present_jp.h"
#include "theron_v1_boot_scene_present_us.h"

typedef enum {
    THERON_HOST_SCENE_JP=1,
    THERON_HOST_SCENE_US=2
} TheronV1HostSceneRegion;

typedef enum {
    THERON_HOST_SCENE_NO_PUBLICATION,
    THERON_HOST_SCENE_PUBLISHED,
    THERON_HOST_SCENE_PUBLICATION_FAILED
} TheronV1HostScenePublication;

/* The caller owns all devices, source execution and frame storage. A pending
 * draw must belong to the supplied device. The selected presentation and all
 * of its resources must remain live throughout the scan. */
typedef struct {
    TheronV1HostSceneRegion region;
    union {
        TheronV1BootScenePresentationJP *jp;
        TheronV1BootScenePresentationUS *us;
    } presentation;
    const TheronV1VcePalettePorts *vce;
    const uint8_t *vce_control;
    int presentation_is_v2, hud_launch_mode;
    unsigned char *framebuffer;
    int width, height;
    /* Publish to the viewport only. The host can render it later through
     * theron_v1_boot_runtime_render_frame, with its own framebuffer. */
    bool publish_only;
} TheronV1HostSceneScan;

/* Publish a pending draw at the first qualifying active line, before the
 * caller's LINE_STARTED callback. All scan events are forwarded in order.
 * The callback still owns CPU work, IRQs and device changes. It must not
 * advance the scan clock. No source draw or CPU timing is synthesized.
 * A false result can leave scan/device state partially advanced, including a
 * consumed draw. publication reports whether publication was attempted.
 * The caller must recover or discard an interrupted scan clock. */
bool theron_v1_host_scene_scan_frame(TheronV1HostSceneScan *,
    TheronV1VdcDisplayClock *, Theron_V1_VdcDevice *,
    TheronV1HostScanCallback, void *, TheronV1HostScenePublication *);
/* Live active-line scanout. Storage, device, palette and the background Y
 * counter remain caller-owned. Update live state before LINE_STARTED through
 * the callback's BEFORE_LINE work. The callback owns CPU and IRQ timing.
 * Geometry must stay stable for the frame. */
typedef struct {
    Theron_V1_Viewport *viewport;
    const TheronV1VcePalettePorts *vce;
    const uint8_t *vce_control;
    const uint16_t *background_y;
    uint32_t *staging_rgba;
    size_t stride, capacity;
    unsigned width, height;
    /* Publish the PCE Fast display rectangle including overscan. */
    bool project_display;
} TheronV1HostScanout;

/* Sample VDC/VCE before forwarding each active LINE_STARTED event. Publish
 * only after every active line and the entire physical frame succeed.
 * Failure leaves the viewport unchanged. Staging and device state can be
 * partially advanced and must be discarded or recovered by the caller.
 * This generic route does not consume a pending boot-scene presentation. */
bool theron_v1_host_scanout_frame(const TheronV1HostScanout *scanout,
    TheronV1VdcDisplayClock *clock, Theron_V1_VdcDevice *device,
    TheronV1HostScanCallback callback, void *context,
    TheronV1HostScenePublication *publication);

/* Publish a pending cold draw through live scanout. Region, presentation,
 * VDC, VCE and viewport must agree. The pose and presentation remain bound
 * throughout callbacks. On failure the draw remains pending and the viewport
 * is unchanged by this helper. The caller must not modify the viewport,
 * presentation or runtime in callbacks. Device/clock progress is not rolled back.
 * No CPU/IRQ scheduling or source draw is performed here. */
bool theron_v1_host_cold_scanout_frame(const TheronV1HostSceneScan *scene,
    const TheronV1HostScanout *scanout,TheronV1VdcDisplayClock *clock,
    Theron_V1_VdcDevice *device,TheronV1HostScanCallback callback,void *context,
    TheronV1HostScenePublication *publication);

#endif
