#ifndef THERON_V1_SCENE_PHYSICAL_VIDEO_IO_H
#define THERON_V1_SCENE_PHYSICAL_VIDEO_IO_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_vdc_display_clock.h"
#include "theron_v1_vce_palette_ports.h"

/* Borrow live owners. Install read/write as the cold bus's other callbacks
 * with this object as other_context. Bind the cold bus first, then this
 * adapter. The optional fallback handles all unimplemented physical I/O. */
typedef struct {
    TheronV1SceneColdMappedBus *cold;
    TheronV1VdcDisplayClock *display;
    TheronV1VcePalettePorts *vce;
    uint8_t *vce_control;
    TheronColdBusReadOther read_fallback;
    TheronColdBusWriteOther write_fallback;
    void *fallback_context;
} TheronV1ScenePhysicalVideoIo;

bool theron_v1_scene_physical_video_io_bind(TheronV1ScenePhysicalVideoIo *,
    TheronV1SceneColdMappedBus *,TheronV1VdcDisplayClock *,
    TheronV1VcePalettePorts *,uint8_t *vce_control,
    TheronColdBusReadOther,TheronColdBusWriteOther,void *fallback_context);
/* These are actual bus accesses and may acknowledge VDC status or change
 * palette/backup latches. They are unsuitable for debugger peeks. */
bool theron_v1_scene_physical_video_io_read(void *,uint32_t,uint8_t *);
bool theron_v1_scene_physical_video_io_write(void *,uint32_t,uint8_t);
#endif
