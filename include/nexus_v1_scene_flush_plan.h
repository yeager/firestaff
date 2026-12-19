#ifndef NEXUS_V1_SCENE_FLUSH_PLAN_H
#define NEXUS_V1_SCENE_FLUSH_PLAN_H

#include <stdint.h>

typedef struct {
    uint32_t count;       /* 060951c0 before the flush */
    uint32_t vdp1_bus;    /* 060951cc, command buffer bus address */
    uint32_t pending;     /* 060951dc */
    uint32_t extra;       /* 060951e8 */
    uint16_t link_base;   /* high word at 060951d0 */
    uint16_t previous_control;
    uint16_t link_word;   /* low word of the value in r0 at 06083f02 */
} Nexus_V1_SceneFlushInput;

typedef struct {
    uint32_t previous_address;
    uint32_t count_before_increment;
    uint32_t updated_count;
    uint32_t end_marker_address;
    uint16_t previous_control;
    uint16_t previous_link;
    uint16_t stack_link;
    uint16_t end_marker;
} Nexus_V1_SceneFlushPlan;

/* Model 06083ee4..06083f32 after the earlier hardware/status calls.
 * Addresses are VDP1 bus addresses. The caller supplies the previous command
 * word and the r0 value from the preceding calls. This only plans writes and
 * does not submit commands or establish their ownership. Rejects arithmetic
 * wrap, unaligned commands and writes outside VDP1 VRAM. On failure output
 * remains unchanged. */
int nexus_v1_scene_flush_plan(const Nexus_V1_SceneFlushInput *input,
                              Nexus_V1_SceneFlushPlan *output);

#endif
