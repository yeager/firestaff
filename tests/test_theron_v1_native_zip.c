#include "theron_v1_native_zip.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "firestaff_theron_media_classify.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv)
{
    char path[2048];
    TheronV1NativeZip z={0};
    assert(!theron_v1_native_zip_path("disc.cue",path,sizeof path));
    assert(!theron_v1_native_zip_path("disc.zip",path,3));
    assert(theron_v1_native_zip_path("disc.ZIP::@suffix=.img::slice@0:1",path,sizeof path));
    assert(!strcmp(path,"disc.ZIP"));
    const char *zip=argc==2 ? argv[1] : getenv("FIRESTAFF_THERON_US_ZIP");
    if (!zip || !zip[0]) return 77;
    assert(!theron_v1_native_zip_open_us("/nonexistent/theron.zip",&z));
    FirestaffTheronMediaStatus status;
    assert(!FirestaffTheronMedia_ClassifyZip(zip,&status));
    assert(status.launch_candidate && strstr(status.track02_path,"::slice@"));
    assert(theron_v1_native_zip_open_us(zip,&z));
    assert(z.toc.count==19 && z.toc.leadout==177709);
    assert(z.size02==3221u*2048u && z.size19==2922u*2048u);
    assert(theron_v1_track02_raw_bytes_match_md5(z.track02,z.size02,THERON_TRACK02_MD5_US_ISO));
    assert(theron_v1_track02_raw_bytes_match_md5(z.track19,z.size19,"51b40a17b92a30339957ba564aa0015c"));
    theron_v1_native_zip_close(&z);
    assert(!z.img && !z.track02);
    puts("US CloneCD ZIP validated in memory");
    return 0;
}
