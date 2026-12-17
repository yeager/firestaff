#include "nexus_v1_warning_decision.h"

static Nexus_V1_WarningAction action(Nexus_V1_WarningActionKind kind,
                                      unsigned selector, int result, int flag)
{
    Nexus_V1_WarningAction a = { kind, selector, result, flag };
    return a;
}

Nexus_V1_WarningAction nexus_v1_warning_before_scan(
    uint32_t base_status, uint32_t cartridge_status,
    int stat_available, int32_t stat_result)
{
    /* 0x06021dd0..1dda tests the first status, calls selector 0
     * on zero and returns 1 irrespective of the warning result. */
    if (!base_status)
        return action(NEXUS_WARNING_DISPLAY_AND_RETURN, 0, 1, 0);
    /* 0x06021e2c..1e4a calls BUP_Stat for device 1 only when
     * the second status is nonzero. Its return value 2 selects 1. */
    if (cartridge_status) {
        if (!stat_available)
            return action(NEXUS_WARNING_REQUEST_STAT, 0, 0, 0);
        if (stat_result == 2)
            return action(NEXUS_WARNING_DISPLAY_AND_RETURN, 1, 1, 0);
    }
    return action(NEXUS_WARNING_SCAN_DIRECTORY, 0, 0, 0);
}

Nexus_V1_WarningAction nexus_v1_warning_after_scan(uint32_t result_mask)
{
    /* 0x06022062..2080 branches on the accumulated mask. */
    if (result_mask) {
        /* Values 1, 2 and 3 branch to the zero-return epilogue.
         * Other nonzero values reach the epilogue with r0 unchanged. */
        return action(NEXUS_WARNING_RETURN, 0,
                      result_mask <= 3U ? 0 : (int32_t)result_mask, 0);
    }
    return action(NEXUS_WARNING_DISPLAY_AND_ASK, 2, 0, 0);
}

Nexus_V1_WarningAction nexus_v1_warning_after_question(int32_t warning_result)
{
    /* 0x0602207e..208e sets 0x0604a614 when the result is 1.
     * Other results call selector 3 and return 1. */
    if (warning_result == 1)
        return action(NEXUS_WARNING_RETURN, 0, 0, 1);
    return action(NEXUS_WARNING_DISPLAY_AND_RETURN, 3, 1, 0);
}
