#include "nexus_v1_magic_feedback.h"

int nexus_v1_magic_spell_reject(Nexus_V1_MagicComposer *composer,
    Nexus_V1_MagicRejectionReason reason, Nexus_V1_MagicFeedback *feedback)
{
    uint16_t code;
    unsigned i;
    if (!composer || !feedback) return 0;
    switch (reason) {
    case NEXUS_MAGIC_REJECT_SKILL: code = 1; break;
    case NEXUS_MAGIC_REJECT_UNKNOWN: code = 0; break;
    case NEXUS_MAGIC_REJECT_NO_TARGET: code = 2; break;
    default: return 0;
    }
    /* 0602c438 clears the four slots and cursor, then writes these words. */
    for (i = 0; i < 4; ++i) composer->actions[i] = 0x80;
    composer->cursor = 0;
    feedback->duration = 0x78;
    feedback->code = code;
    return 1;
}
