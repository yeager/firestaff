#ifndef NEXUS_V1_TITLE_INITIAL_ANGLE_H
#define NEXUS_V1_TITLE_INITIAL_ANGLE_H

#include <stddef.h>
#include <stdint.h>

/* Reproduce the mode-zero literal store at 060110FA..060110FC.
 * The caller must establish the active mode and that no later writer
 * supersedes the value before the copy at 06021092. Other modes are
 * unsupported. Failure leaves output unchanged. */
int nexus_v1_title_initial_angle(const uint8_t *dm, size_t size,
    uint32_t mode, uint16_t *output);

/* Resolve the first call's mode at 0601100C..06011074. state is the
 * live long at 0604BE2C when the source reads it. Later loop iterations
 * use a different mode-selection path. Failure leaves output unchanged. */
int nexus_v1_title_initial_mode(const uint8_t *dm, size_t size,
    uint32_t state, uint32_t *output);

#endif
