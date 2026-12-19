#ifndef NEXUS_V1_MAGIC_COMPOSER_H
#define NEXUS_V1_MAGIC_COMPOSER_H

#include <stdint.h>

/* Retail champion-row bytes +0x3d through +0x41. */
typedef struct {
    uint8_t cursor;
    uint8_t actions[4];
} Nexus_V1_MagicComposer;

typedef enum {
    NEXUS_MAGIC_COMPOSER_INVALID = -1,
    NEXUS_MAGIC_COMPOSER_REJECTED = 0,
    NEXUS_MAGIC_COMPOSER_APPENDED = 1,
    NEXUS_MAGIC_COMPOSER_FULL = 2
} Nexus_V1_MagicComposerResult;

/* Apply the slot writes of SH-2 0602a2a8..0602a2c6 after the caller
 * has successfully applied the retail mana update. A full buffer does
 * not imply a cast. Other composer commands remain caller-owned. */
Nexus_V1_MagicComposerResult nexus_v1_magic_composer_append(
    Nexus_V1_MagicComposer *composer, unsigned action, int mana_applied);

#endif
