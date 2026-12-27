#ifndef NEXUS_V1_SCENE_FLUSH_PLAN_H
#define NEXUS_V1_SCENE_FLUSH_PLAN_H

#include <stdint.h>
#include <stddef.h>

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

/* Apply the three VDP1 VRAM word stores from the plan to a bus-order image.
 * The existing control word must match input->previous_control. The caller
 * owns the count and stack-link stores described by the returned plan.
 * Input, output and VRAM must be distinct. Failure changes neither output nor
 * VRAM. This does not submit the command list to VDP1. */
int nexus_v1_scene_flush_apply(const Nexus_V1_SceneFlushInput *input,
    uint8_t *vram, size_t size, Nexus_V1_SceneFlushPlan *output);

/* Read the packet order consumed by the two-worker bucket linker at
 * 0608D678. Packet addresses refer to high work RAM. The two bucket tables
 * and packet counts are read from the published scene pool state.
 * Query with output == NULL and capacity == 0. Failure leaves output and
 * count unchanged. This does not rewrite links or submit packets. */
int nexus_v1_scene_bucket_sequence(const uint8_t *ram, size_t size, int verified,
    uint32_t *output, size_t capacity, size_t *count);

typedef struct {
    uint32_t last_packet;
    uint32_t first_link;
    size_t count;
} Nexus_V1_SceneBucketLinks;

/* Apply the full-range 0608D678 bucket linker to high work RAM. The
 * returned first link is the SH-2 register value. Its low word is stored
 * in the VDP1 command list in eight-byte units.
 * The last packet retains its original link until the caller closes the list.
 * RAM and output must be distinct. Failure changes neither. */
int nexus_v1_scene_bucket_link(uint8_t *ram, size_t size, int verified,
    Nexus_V1_SceneBucketLinks *output);

/* Materialize linked source packets in a host VDP1 VRAM image at their
 * command-list positions. This is a host replay of the packet layout and
 * links, without hardware DMA or list termination. The caller closes the
 * list separately. Buffers and output must be distinct. Failure changes
 * neither image nor output. */
int nexus_v1_scene_bucket_materialize(uint8_t *ram, size_t size, int verified,
    uint8_t *vram, size_t vram_size, Nexus_V1_SceneBucketLinks *output);

#endif
