#include "nexus_v1_warning_decision.h"

#include <stdio.h>
#include <string.h>

static int matches(Nexus_V1_WarningAction a, Nexus_V1_WarningActionKind kind,
                   unsigned selector, int result, int flag)
{
    return a.kind == kind && a.selector == selector &&
           a.return_value == result && a.set_continue_flag == flag;
}

int main(int argc, char **argv)
{
    static unsigned char dm[555144];
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t i;
    FILE *f;
    if (argc != 2) return 77;
    f = fopen(argv[1], "rb");
    if (!f) return 1;
    if (fread(dm, 1, sizeof(dm), f) != sizeof(dm) || fgetc(f) != EOF) {
        fclose(f); return 1;
    }
    fclose(f);
    for (i = 0; i < sizeof(dm); ++i) {
        hash ^= dm[i]; hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x8d82bb551f4c5b67)) return 1;
    /* Check the key SH-2 branch instructions in the authenticated member. */
    if (memcmp(dm + 0x11dd0, "\x61\xe2\x21\x18\x8b\x04", 6) ||
        memcmp(dm + 0x11e42, "\x88\x02\x8b\x04", 4) ||
        memcmp(dm + 0x12062, "\x50\xf3\x88\x00\x89\x07", 6) ||
        memcmp(dm + 0x1207e, "\x88\x01\x8b\x03", 4)) return 1;
    if (!matches(nexus_v1_warning_before_scan(0, 1, 0, 0),
            NEXUS_WARNING_DISPLAY_AND_RETURN, 0, 1, 0) ||
        !matches(nexus_v1_warning_before_scan(1, 1, 0, 0),
            NEXUS_WARNING_REQUEST_STAT, 0, 0, 0) ||
        !matches(nexus_v1_warning_before_scan(1, 1, 1, 2),
            NEXUS_WARNING_DISPLAY_AND_RETURN, 1, 1, 0) ||
        !matches(nexus_v1_warning_before_scan(1, 0, 0, 2),
            NEXUS_WARNING_SCAN_DIRECTORY, 0, 0, 0) ||
        !matches(nexus_v1_warning_before_scan(1, 1, 1, 0),
            NEXUS_WARNING_SCAN_DIRECTORY, 0, 0, 0) ||
        !matches(nexus_v1_warning_before_scan(1, 1, 1, -1),
            NEXUS_WARNING_SCAN_DIRECTORY, 0, 0, 0) ||
        !matches(nexus_v1_warning_after_scan(1),
            NEXUS_WARNING_RETURN, 0, 0, 0) ||
        !matches(nexus_v1_warning_after_scan(2), NEXUS_WARNING_RETURN, 0, 0, 0) ||
        !matches(nexus_v1_warning_after_scan(3), NEXUS_WARNING_RETURN, 0, 0, 0) ||
        !matches(nexus_v1_warning_after_scan(4), NEXUS_WARNING_RETURN, 0, 4, 0) ||
        !matches(nexus_v1_warning_after_scan(7), NEXUS_WARNING_RETURN, 0, 7, 0) ||
        !matches(nexus_v1_warning_after_scan(0),
            NEXUS_WARNING_DISPLAY_AND_ASK, 2, 0, 0) ||
        !matches(nexus_v1_warning_after_question(1),
            NEXUS_WARNING_RETURN, 0, 0, 1) ||
        !matches(nexus_v1_warning_after_question(0),
            NEXUS_WARNING_DISPLAY_AND_RETURN, 3, 1, 0) ||
        !matches(nexus_v1_warning_after_question(-1),
            NEXUS_WARNING_DISPLAY_AND_RETURN, 3, 1, 0)) return 1;
    puts("PASS: authenticated warning decision branches");
    return 0;
}
