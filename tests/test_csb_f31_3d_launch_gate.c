#include "csb_f31_3d_launch_gate.h"
#include "menu_startup_m12.h"

#include <stdio.h>
#include <string.h>

static M12_AssetVersionStatus versions[3];

const M12_AssetVersionStatus *M12_AssetStatus_GetVersion(
    const M12_AssetStatus *status, const char *game, size_t index)
{
    return status && game && strcmp(game, "csb") == 0 && index < 3
        ? &versions[index] : NULL;
}

int M12_AssetStatus_GetVersionArchitecture(const char *game, size_t index)
{
    if (!game || strcmp(game, "csb") || index >= 3) return -1;
    return index == 2 ? M12_ARCH_ATARI_ST : M12_ARCH_FM_TOWNS;
}

int M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
    const M12_AssetStatus *status, const char *game, int architecture)
{
    for (size_t i = 0; i < 3; ++i)
        if (M12_AssetStatus_GetVersion(status, game, i) && versions[i].matched &&
            (architecture == M12_ARCH_AUTO ||
             M12_AssetStatus_GetVersionArchitecture(game, i) == architecture))
            return (int)i;
    return -1;
}

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "failed line %d: %s\n", __LINE__, #expr); return 1; \
} } while (0)

int main(void)
{
    static M12_AssetStatus status;
    versions[0].versionId = "fmtowns-en";
    versions[1].versionId = "fmtowns-ja";
    versions[2].versionId = "atari-st";
    versions[0].matched = versions[1].matched = versions[2].matched = 1;
    CHECK(csb_f31_3d_launch_available(&status, 1, M12_ARCH_FM_TOWNS));
    CHECK(csb_f31_3d_launch_available(&status, 2, M12_ARCH_AUTO));
    CHECK(!csb_f31_3d_launch_available(&status, 2, M12_ARCH_ATARI_ST));
    CHECK(csb_f31_3d_launch_available(&status, 2, M12_ARCH_FM_TOWNS));
    versions[0].matched = versions[1].matched = 0;
    CHECK(!csb_f31_3d_launch_available(&status, 1, M12_ARCH_FM_TOWNS));
    CHECK(!csb_f31_3d_launch_available(NULL, 0, M12_ARCH_AUTO));
    return 0;
}
