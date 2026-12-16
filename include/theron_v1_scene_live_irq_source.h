#ifndef THERON_V1_SCENE_LIVE_IRQ_SOURCE_H
#define THERON_V1_SCENE_LIVE_IRQ_SOURCE_H

#include "theron_v1_scene_irq_dispatch_source.h"
#include "theron_v1_scene_joypad_irq_source.h"

typedef struct {
    TheronV1SceneIrqPalette *palette;
    const uint8_t *ram_28bc;
    size_t ram_size;
    TheronV1VcePalettePorts *vce;
    Theron_V1_VdcDevice *vdc;
    uint8_t *zp05, *zp06;
    bool decimal_mode;
} TheronV1SceneLiveDisplay;

typedef enum {
    THERON_LIVE_IRQ_INVALID = -1,
    THERON_LIVE_IRQ_UNSUPPORTED = -2,
    THERON_LIVE_IRQ_SKIPPED = 0,
    THERON_LIVE_IRQ_POLL_PAD,
    THERON_LIVE_IRQ_CALL_D26B,
    THERON_LIVE_IRQ_CALL_CC4D,
    THERON_LIVE_IRQ_DONE,
    THERON_LIVE_IRQ_RESET_E000
} TheronV1SceneLiveIrqResult;

/* Zero initialize per invocation. Keep the referenced live objects valid
 * through all continuations. Do not copy or reuse an active invocation. */
typedef struct {
    unsigned stage;
    TheronV1SceneClock *clock;
    TheronV1SceneSpriteIrq *sprites;
    TheronV1SceneJoypadIrq *pad;
} TheronV1SceneLiveIrq;

/* Dispatch the IRQ through palette, $D6ED and VDC work. BUSY takes the
 * same pad continuation without display work. A raster skip returns
 * immediately. Unsupported display may have applied earlier work and
 * leaves the clock IRQ active for the caller to handle. */
TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_begin(
    TheronV1SceneLiveIrq *irq, TheronV1SceneClock *clock,
    Theron_V1_CddaSequence *sequence, TheronV1SceneSpriteIrq *sprites,
    TheronV1SceneJoypadIrq *pad, uint8_t status, uint8_t zp08,
    const TheronV1SceneLiveDisplay *display);

/* Supply the two actual $44B0/$44B6 port samples. Reset abandons the
 * invocation without incrementing $28B7 or running the gameplay consumer.
 * The caller owns the ensuing machine reset and reinitialization. */
TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_pad(
    TheronV1SceneLiveIrq *irq, uint8_t first, uint8_t second);

/* Call after executing the indicated external source subroutine with
 * live shadows updated. These do not execute either external routine. */
TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_after_d26b(
    TheronV1SceneLiveIrq *irq);
TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_after_cc4d(
    TheronV1SceneLiveIrq *irq);

#endif
