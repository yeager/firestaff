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

static void test(const char *path,const char *md5,bool us)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneGroundChainSource source;
    assert(us ? theron_v1_scene_ground_chain_read_us(media,(size_t)len,md5,&source) :
        theron_v1_scene_ground_chain_read_jp(media,(size_t)len,md5,&source));
    Bank b={0};
    assert(scene_media_copy_user(media,(size_t)len,md5,(us ? 0x82000u : 0x81800u)+12u*8192u,
                                 b.bytes,sizeof b.bytes));
    media[0]^=1;
    assert(!(us ? theron_v1_scene_ground_chain_read_us(media,(size_t)len,md5,&source) :
        theron_v1_scene_ground_chain_read_jp(media,(size_t)len,md5,&source)));
    free(media);
    bool (*chain)(const TheronV1SceneGroundChainSource *,uint8_t,uint16_t,
        TheronV1SceneGroundBankView,void *,uint8_t *,TheronV1SceneGroundChainResult *)=
        us ? theron_v1_scene_ground_chain_us : theron_v1_scene_ground_chain_jp;
    uint8_t mpr=0x42;
    TheronV1SceneGroundChainResult r={0};
    assert(chain(&source,0x68,0xfffe,get,&b,&mpr,&r));
    assert(r.end && mpr==0x42 && !b.calls);
    assert(!chain(&source,0x68,0xffff,get,&b,&mpr,&r));
    assert(chain(&source,0x68,0xcc02,get,&b,&mpr,&r));
    assert(!r.end && r.handle==0xcc02 && !r.followed && mpr==0x74 &&
        r.write.address==(us ? 0x7779 : 0x77a5) &&
        b.bytes[us ? 0x1779 : 0x17a5]==r.write.after);
    TheronV1SceneGroundTables tables={0x74,b.bytes,sizeof b.bytes};
    TheronV1SceneGroundBank target={0x74,b.bytes,sizeof b.bytes};
    TheronV1SceneGroundWrite write;
    assert(us ? theron_v1_scene_ground_link_write_us(&source.write,0x68,0xcc02,
        0xfffe,&tables,&target,&mpr,&write) :
        theron_v1_scene_ground_link_write_jp(&source.write,0x68,0xcc02,
        0xfffe,&tables,&target,&mpr,&write));
    assert(write.address==(us ? 0x7777 : 0x77a3));
    assert(!(us ? theron_v1_scene_ground_link_write_jp(&source.write,0x68,0xcc02,
        0xfffe,&tables,&target,&mpr,&write) :
        theron_v1_scene_ground_link_write_us(&source.write,0x68,0xcc02,
        0xfffe,&tables,&target,&mpr,&write)));
    assert(!(us ? theron_v1_scene_ground_chain_jp(&source,0x68,0xfffe,get,&b,&mpr,&r) :
        theron_v1_scene_ground_chain_us(&source,0x68,0xfffe,get,&b,&mpr,&r)));
    /* Change live records, retaining authentic tables and target mapping. */
    unsigned first=us ? 0x1513u : 0x153fu, second=us ? 0x1591u : 0x15bdu;
    b.bytes[first]=0x01; b.bytes[first+1]=0x04; /* type 1, index 1 */
    b.bytes[second]=0x02; b.bytes[second+1]=0xcc; /* type 3, index 2 */
    assert(chain(&source,0x68,0x0001,get,&b,&mpr,&r));
    assert(r.handle==0xcc02 && r.followed==2 && !r.end);
    b.bytes[second]=1; b.bytes[second+1]=0; /* cycle */
    unsigned char before[8192]; memcpy(before,b.bytes,sizeof before);
    mpr=0x42;
    assert(!chain(&source,0x68,0x0001,get,&b,&mpr,&r));
    assert(mpr==0x42 && !memcmp(before,b.bytes,sizeof before));
}

int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    const char *uraw=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *uiso=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!raw && !iso && !uraw && !uiso) return 77;
    if (raw) test(raw,THERON_TRACK02_MD5_JP_BIN,false);
    if (iso) test(iso,THERON_TRACK02_MD5_JP_ISO,false);
    if (uraw) test(uraw,THERON_TRACK02_MD5_US_BIN,true);
    if (uiso) test(uiso,THERON_TRACK02_MD5_US_ISO,true);
    puts("PASS: authenticated JP/US ground chain and live bank traversal");
    return 0;
}
