#include "theron_v1_scene_palette_owner.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void bank_read(const uint8_t *raw, size_t base, unsigned bank, uint8_t *out)
{
    size_t start = base + (bank-0x68u)*8192u;
    for (size_t j=0; j<8192u; ++j) {
        size_t i=start+j;
        out[j]=raw[(i/2048u)*2352u+16u+i%2048u];
    }
}

static int run(const char *path, const char *md5, bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *raw=malloc((size_t)size);
    if (!raw || fread(raw,1,(size_t)size,f)!=(size_t)size) return 1;
    fclose(f);
    TheronV1ScenePaletteOwnerSource source;
    assert(theron_v1_scene_palette_owner_read(raw,(size_t)size,md5,&source));
    assert(source.region == (jp ? 1 : 2));
    uint8_t bank74_bytes[8192], bank76_bytes[8192], table[8192];
    size_t base=jp ? 0x81800u : 0x82000u;
    bank_read(raw,base,0x74,bank74_bytes);
    bank_read(raw,base,0x76,bank76_bytes);
    bank_read(raw,base,0x6a,table);
    raw[0]^=1u;
    TheronV1ScenePaletteOwnerSource saved=source;
    assert(!theron_v1_scene_palette_owner_read(raw,(size_t)size,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source));
    free(raw);

    TheronV1ScenePaletteBank bank74={0x74,bank74_bytes,sizeof bank74_bytes};
    TheronV1ScenePaletteBank bank76={0x76,bank76_bytes,sizeof bank76_bytes};
    uint8_t scratch[64], mpr3=0, selector=9, counter=255;
    TheronV1SceneIrqPalette q={0};
    TheronV1ScenePaletteOwner state={0};
    assert(theron_v1_scene_background_begin(&state,&source,0x68,&bank76,&mpr3,
        scratch,&q)==THERON_PALETTE_OWNER_WAIT_FIRST);
    assert(mpr3==0x76 && q.source==0x28bc && q.destination==0x10 && q.count==32);
    assert(!memcmp(scratch,bank76_bytes+0xbf7,32));
    assert(!memcmp(scratch+32,bank76_bytes+0xc57,16));
    assert(scratch[48]==0x82 && !scratch[49]);
    assert(!memcmp(scratch+50,bank76_bytes+0xc69,14));
    /* IRQ work may have changed the queue while the first wait ran. */
    q.source=0x1234; q.destination=0xabcd; q.count=0;
    assert(theron_v1_scene_background_after_first_wait(&state,scratch,&q)
        ==THERON_PALETTE_OWNER_WAIT_SECOND);
    assert(scratch[18]==0x82 && !scratch[19] && q.source==0x1234 &&
           q.destination==0xab30 && q.count==16);
    assert(theron_v1_scene_background_after_second_wait(&state)==THERON_PALETTE_OWNER_DONE);
    assert(theron_v1_scene_background_after_second_wait(&state)==THERON_PALETTE_OWNER_INVALID);

    size_t off=jp ? 0x93du : 0x911u;
    /* Exercise both branches with caller-owned live bank state. */
    bank74_bytes[off+7]=0;
    assert(theron_v1_scene_base_zero(&source,0x68,7,&bank74,&bank76,&mpr3,
        &selector,scratch,&counter)==THERON_PALETTE_OWNER_DONE);
    assert(mpr3==0x76 && selector==0 && counter==0);
    assert(!memcmp(scratch,bank76_bytes+0xbf7,32));
    bank74_bytes[off+7]=1;
    assert(theron_v1_scene_base_zero(&source,0x68,7,&bank74,NULL,&mpr3,
        &selector,scratch,&counter)==THERON_PALETTE_OWNER_CONTINUE_C1E4);
    assert(mpr3==0x74 && selector==0 && counter==0);
    bank76.bank=0x75;
    bank74_bytes[off+7]=0;
    assert(theron_v1_scene_base_zero(&source,0x68,7,&bank74,&bank76,&mpr3,
        &selector,scratch,&counter)==THERON_PALETTE_OWNER_INVALID);
    bank76.bank=0x76;
    for (unsigned y=0;y<256;++y) {
        unsigned i=(y&128u)?0u:y>=9u?8u:y;
        uint8_t expected=table[0x283u+i];
        assert(theron_v1_scene_base_index(&source,0x68,(uint8_t)y,table+0x283,
            9,&bank76,&mpr3,&selector,scratch,&counter)==THERON_PALETTE_OWNER_DONE);
        assert(selector==expected && mpr3==0x76);
        assert(!memcmp(scratch,bank76_bytes+0xbf7u+32u*expected,32));
    }
    return 0;
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp,"b7afb338ad31be1025b53f9aff12d73a",true)) return 1;
    if (us && run(us,"f23601102138f87c33025877767ebf76",false)) return 1;
    puts("PASS: authenticated palette owner, mapping and wait boundaries");
    return 0;
}
