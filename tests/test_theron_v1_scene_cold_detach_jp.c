#include "theron_v1_scene_cold_detach_jp.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[2][8192]; } Banks;
static bool get(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Banks *b=ctx;
    if (bank!=0x74 && bank!=0x75) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes[bank-0x74],8192};
    return true;
}
static uint16_t word(const Banks *b,unsigned bank,unsigned offset)
{
    return (uint16_t)(b->bytes[bank-0x74][offset] |
                      (uint16_t)b->bytes[bank-0x74][offset+1]<<8);
}
static void test(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneColdDetachSource source;
    assert(theron_v1_scene_cold_detach_read_jp(media,(size_t)len,md5,&source));
    Banks banks,original;
    assert(scene_media_copy_user(media,(size_t)len,md5,0x81800u+12u*8192u,
                                 banks.bytes[0],8192));
    assert(scene_media_copy_user(media,(size_t)len,md5,0x81800u+13u*8192u,
                                 banks.bytes[1],8192));
    media[0]^=1;
    assert(!theron_v1_scene_cold_detach_read_jp(media,(size_t)len,md5,&source));
    free(media);
    original=banks;
    assert(word(&banks,0x74,0x17a3)==0xd806);
    assert(word(&banks,0x75,0x09b4)==0xd807);
    assert(word(&banks,0x75,0x09b8)==0xd808);
    assert(word(&banks,0x75,0x09bc)==0xfffe);
    uint8_t mpr=0x42;
    TheronV1SceneColdDetachResult r;
    assert(!theron_v1_scene_cold_detach_jp(&source,0x68,0xcc02,0xd809,get,
        &banks,&mpr,&r));
    assert(mpr==0x42 && !memcmp(&banks,&original,sizeof banks));
    const uint16_t candidates[]={0xd808,0xd807,0xd806};
    const uint16_t predecessors[]={0xd807,0xd806,0xcc02};
    for (unsigned i=0;i<3;i++) {
        assert(theron_v1_scene_cold_detach_jp(&source,0x68,0xcc02,
            candidates[i],get,&banks,&mpr,&r));
        assert(r.restored_handle==candidates[i] && r.predecessor==predecessors[i] &&
            mpr==0x75 && r.candidate_bank==0x75);
    }
    assert(word(&banks,0x74,0x17a3)==0xfffe &&
           word(&banks,0x75,0x09b4)==0xfffe &&
           word(&banks,0x75,0x09b8)==0xfffe &&
           word(&banks,0x75,0x09bc)==0xfffe);
    /* A cycle must not change any bank. */
    banks=original; banks.bytes[1][0x9b4]=6; banks.bytes[1][0x9b5]=0xd8;
    Banks cycle=banks; mpr=0x42;
    assert(!theron_v1_scene_cold_detach_jp(&source,0x68,0xcc02,0xd808,get,
        &banks,&mpr,&r));
    assert(mpr==0x42 && !memcmp(&banks,&cycle,sizeof banks));
}
int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!raw && !iso) return 77;
    if (raw) test(raw,THERON_TRACK02_MD5_JP_BIN);
    if (iso) test(iso,THERON_TRACK02_MD5_JP_ISO);
    puts("PASS: authenticated JP cold non-head detach");
    return 0;
}
