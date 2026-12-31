#include "theron_v1_native_jp_zip.h"
#include "firestaff_zip_extract.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_JP_ZIP");
    if(!path || !path[0]) return 77;
    TheronV1NativeJpZip z={0};
    assert(theron_v1_native_jp_zip_open(path,&z));
    for(unsigned t=1;t<=19;t++) {
        uint8_t *p=NULL;
        size_t n=0,offset=0,length=0;
        bool ok=theron_v1_native_jp_zip_audio(&z,t,&p,&n,&offset,&length);
        if(t==2 || t==19) {
            assert(!ok && !p && !n && !offset && !length);
            continue;
        }
        assert(ok && p && n==theron_v1_jp_original_track_size(t));
        assert(offset==(t==3?150u*2352u:0u) && length==n-offset);
        assert(length%2352u==0 && length%4u==0);
        unsigned nonzero=0;
        for(size_t i=offset;i<n;i++) nonzero|=p[i];
        assert(nonzero);
        firestaff_zip_free_mapped(p,n);
        printf("track %02u: %zu bytes, index 01 %zu, playable %zu\n",t,n,offset,length);
    }
    uint8_t *p=NULL;
    size_t n=0,o=0,l=0;
    assert(!theron_v1_native_jp_zip_audio(&z,0,&p,&n,&o,&l));
    assert(!theron_v1_native_jp_zip_audio(&z,20,&p,&n,&o,&l));
    char old[sizeof z.archive_path];
    memcpy(old,z.archive_path,sizeof old);
    strcpy(z.archive_path,"/nonexistent/theron.zip");
    assert(!theron_v1_native_jp_zip_audio(&z,7,&p,&n,&o,&l));
    assert(!p && !n && !o && !l);
    memcpy(z.archive_path,old,sizeof old);
    theron_v1_native_jp_zip_close(&z);
    puts("PASS authentic JP audio members, bounds and rejection");
    return 0;
}
