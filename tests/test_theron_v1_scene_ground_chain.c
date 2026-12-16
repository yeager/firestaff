#include "theron_v1_scene_ground_chain.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned calls; } Bank;
static bool get(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    ++b->calls;
    if (bank!=0x74) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}

static void test(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneGroundChainSource source;
    assert(theron_v1_scene_ground_chain_read_jp(media,(size_t)len,md5,&source));
    Bank b={0};
    assert(scene_media_copy_user(media,(size_t)len,md5,0x81800u+12u*8192u,
                                 b.bytes,sizeof b.bytes));
    media[0]^=1;
    assert(!theron_v1_scene_ground_chain_read_jp(media,(size_t)len,md5,&source));
    free(media);
    uint8_t mpr=0x42;
    TheronV1SceneGroundChainResult r={0};
    assert(theron_v1_scene_ground_chain_jp(&source,0x68,0xfffe,get,&b,&mpr,&r));
    assert(r.end && mpr==0x42 && !b.calls);
    assert(!theron_v1_scene_ground_chain_jp(&source,0x68,0xffff,get,&b,&mpr,&r));
    assert(theron_v1_scene_ground_chain_jp(&source,0x68,0xcc02,get,&b,&mpr,&r));
    assert(!r.end && r.handle==0xcc02 && !r.followed && mpr==0x74 &&
        r.write.address==0x77a5 && b.bytes[0x17a5]==r.write.after);
    /* Change live records, retaining authentic tables and target mapping. */
    unsigned first=0x153fu, second=0x15bdu;
    b.bytes[first]=0x01; b.bytes[first+1]=0x04; /* type 1, index 1 */
    b.bytes[second]=0x02; b.bytes[second+1]=0xcc; /* type 3, index 2 */
    assert(theron_v1_scene_ground_chain_jp(&source,0x68,0x0001,get,&b,&mpr,&r));
    assert(r.handle==0xcc02 && r.followed==2 && !r.end);
    b.bytes[second]=1; b.bytes[second+1]=0; /* cycle */
    unsigned char before[8192]; memcpy(before,b.bytes,sizeof before);
    mpr=0x42;
    assert(!theron_v1_scene_ground_chain_jp(&source,0x68,0x0001,get,&b,&mpr,&r));
    assert(mpr==0x42 && !memcmp(before,b.bytes,sizeof before));
}

int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!raw && !iso) return 77;
    if (raw) test(raw,THERON_TRACK02_MD5_JP_BIN);
    if (iso) test(iso,THERON_TRACK02_MD5_JP_ISO);
    puts("PASS: authenticated JP ground chain and live bank traversal");
    return 0;
}
