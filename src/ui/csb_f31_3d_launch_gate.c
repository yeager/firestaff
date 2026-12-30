#include "csb_f31_3d_launch_gate.h"
#include "menu_startup_m12.h"

#include <string.h>

/* Editions whose original pictures csb_v22_scene_source.c can use. */
static const char *const editions[] = {
    "fmtowns-en", "fmtowns-ja", "amiga31-en", "amiga31-multi", "amiga35-en",
    "amiga35-multi", "st20-21-en", "st20-21-hd-en"
};

/* Match GetLaunchIntent's explicit architecture and AUTO selection.
 * ReDMCSB DUNVIEW.C F0128:2750-2814 owns the live F31 viewport. */
int csb_f31_3d_launch_available(const M12_AssetStatus *status,
                                int selected_version, int architecture)
{
    const M12_AssetVersionStatus *version = NULL;
    if (!status) return 0;
    if (architecture != M12_ARCH_AUTO && selected_version >= 0 &&
        M12_AssetStatus_GetVersionArchitecture("csb", (size_t)selected_version) ==
            architecture) {
        version = M12_AssetStatus_GetVersion(status, "csb", (size_t)selected_version);
    }
    if (!version || !version->matched) {
        selected_version = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
            status, "csb", architecture);
        version = selected_version >= 0
            ? M12_AssetStatus_GetVersion(status, "csb", (size_t)selected_version)
            : NULL;
    }
    if (!version || !version->matched || !version->versionId) return 0;
    for (size_t i = 0; i < sizeof(editions) / sizeof(editions[0]); ++i)
        if (!strcmp(version->versionId, editions[i])) return 1;
    return 0;
}
