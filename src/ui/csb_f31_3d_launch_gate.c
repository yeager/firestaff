#include "csb_f31_3d_launch_gate.h"
#include "menu_startup_m12.h"

#include <string.h>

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
    return version && version->matched && version->versionId &&
        (strcmp(version->versionId, "fmtowns-en") == 0 ||
         strcmp(version->versionId, "fmtowns-ja") == 0);
}
