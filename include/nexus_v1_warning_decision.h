#ifndef NEXUS_V1_WARNING_DECISION_H
#define NEXUS_V1_WARNING_DECISION_H

#include <stdint.h>

typedef enum {
    NEXUS_WARNING_REQUEST_STAT,
    NEXUS_WARNING_SCAN_DIRECTORY,
    NEXUS_WARNING_DISPLAY_AND_RETURN,
    NEXUS_WARNING_DISPLAY_AND_ASK,
    NEXUS_WARNING_RETURN
} Nexus_V1_WarningActionKind;

typedef struct {
    Nexus_V1_WarningActionKind kind;
    unsigned selector;
    int return_value;
    int set_continue_flag;
} Nexus_V1_WarningAction;

/* Models the observed branches of FUN_06021cfc. Status words are the
 * nonzero/zero dwords at 0x0607952c and 0x0607956c. The caller supplies
 * the actual BUP_Stat result when requested. */
Nexus_V1_WarningAction nexus_v1_warning_before_scan(
    uint32_t base_status, uint32_t cartridge_status,
    int stat_available, int32_t stat_result);

/* The mask is the accumulated result at stack +12 in FUN_06021cfc.
 * A zero mask asks through warning 2. */
Nexus_V1_WarningAction nexus_v1_warning_after_scan(uint32_t result_mask);

/* Called only after warning 2 returns. The flag refers to 0x0604a614. */
Nexus_V1_WarningAction nexus_v1_warning_after_question(int32_t warning_result);
#endif
