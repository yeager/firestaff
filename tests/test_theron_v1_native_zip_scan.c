#include "asset_status_m12.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *root,const char *hash)
{
    M12_AssetStatus status={0};
    M12_AssetStatus_ScanGame(&status,root,"theron");
    assert(M12_AssetStatus_GameAvailable(&status,"theron"));
    const M12_AssetVersionStatus *v=M12_AssetStatus_GetFirstMatchedVersion(&status,"theron");
    assert(v && !strcmp(v->matchedMd5,hash) && strstr(v->matchedPath,".zip::"));
}
int main(void)
{
    const char *us=getenv("FIRESTAFF_THERON_US_ZIP_SCAN_DIR");
    const char *jp=getenv("FIRESTAFF_THERON_JP_ZIP_SCAN_DIR");
    if (!us && !jp) return 77;
    if (us) check(us,THERON_TRACK02_MD5_US_CLONECD_BIN);
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN);
    return 0;
}
