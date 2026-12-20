#ifndef NEXUS_V1_MAGIC_FEEDBACK_H
#define NEXUS_V1_MAGIC_FEEDBACK_H

#include "nexus_v1_magic_composer.h"

typedef enum {
    NEXUS_MAGIC_REJECT_SKILL = 0,
    NEXUS_MAGIC_REJECT_UNKNOWN = 1,
    NEXUS_MAGIC_REJECT_NO_TARGET = 10
} Nexus_V1_MagicRejectionReason;

typedef struct {
    uint16_t duration;
    uint16_t code;
} Nexus_V1_MagicFeedback;

/* Project the composer clear and two status writes of 0602c438.
 * Sound and other callbacks remain caller-owned. Invalid input leaves
 * both outputs unchanged. */
int nexus_v1_magic_spell_reject(Nexus_V1_MagicComposer *composer,
    Nexus_V1_MagicRejectionReason reason, Nexus_V1_MagicFeedback *feedback);

#endif
