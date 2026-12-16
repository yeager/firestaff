#include "theron_v1_scene_palette_cycle.h"
#include "theron_v1_scene_palette_owner.h"
#include "theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_cycle(const char *path, const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1ScenePaletteCycleSource source;
    TheronV1ScenePaletteOwnerSource owner_source;
    assert(theron_v1_scene_palette_cycle_read_jp(track,(size_t)length,md5,&source));
    assert(theron_v1_scene_palette_owner_read(track,(size_t)length,md5,&owner_source));
    uint8_t code[8192], target[8192], initial[8192];
    assert(scene_media_copy_user(track,(size_t)length,md5,
        0x81800u+5u*8192u,code,sizeof code));
    assert(scene_media_copy_user(track,(size_t)length,md5,
        0x81800u+14u*8192u,initial,sizeof initial));
    memcpy(target,initial,sizeof target); free(track);
    TheronV1ScenePaletteCycleSourceBank src={0x6d,code,sizeof code};
    TheronV1ScenePaletteCycleLiveBank dst={0x76,target,sizeof target};
    uint8_t mpr=0;
    assert(theron_v1_scene_palette_cycle_jp(&source,0,0,0x68,NULL,NULL,&mpr) && !mpr);
    assert(theron_v1_scene_palette_cycle_jp(&source,129,0,0x68,NULL,NULL,&mpr) && !mpr);
    assert(!theron_v1_scene_palette_cycle_jp(&source,9,16,0x68,&src,&dst,&mpr));
    assert(theron_v1_scene_palette_cycle_jp(&source,9,11,0x68,&src,&dst,&mpr));
    assert(mpr==0x76);
    assert(theron_v1_scene_palette_cycle_jp(&source,13,15,0x68,&src,&dst,&mpr));
    /* A subsequent palette consumer must see the mutable bank, including
     * the cycle writes, rather than the cold CD snapshot. */
    TheronV1ScenePaletteBank bank={0x76,target,sizeof target};
    TheronV1ScenePaletteOwner owner={0};
    TheronV1SceneIrqPalette queue={0};
    uint8_t scratch[64];
    assert(theron_v1_scene_background_begin(&owner,&owner_source,0x68,&bank,
        &mpr,scratch,&queue)==THERON_PALETTE_OWNER_WAIT_FIRST);
    assert(!memcmp(scratch,target+0xbf7,32));
    bool changed=false;
    for (unsigned selected=0; selected<6; ++selected) {
        uint8_t table[9], selector=0, counter=0;
        memset(table,(int)selected,sizeof table);
        assert(theron_v1_scene_base_index(&owner_source,0x68,0,table,sizeof table,
            &bank,&mpr,&selector,scratch,&counter)==THERON_PALETTE_OWNER_DONE);
        size_t offset=0xbf7u+32u*selected;
        assert(!memcmp(scratch,target+offset,32));
        changed |= memcmp(scratch,initial+offset,32)!=0;
    }
    assert(changed);
    /* Replay inputs have equivalent source indices. The observed trace
     * cannot distinguish A from A+64, so it does not prove entry A. */
    const char *trace=getenv("FIRESTAFF_THERON_PALETTE_CYCLE_TRACE");
    if (trace) {
        f=fopen(trace,"r"); assert(f);
        unsigned frame,bank,offset,value,pc,physical,count=0;
        while (fscanf(f,"%u %x %x %x %x %x",&frame,&bank,&offset,&value,&pc,&physical)==6) {
            if (frame<4200 || bank!=0x76) continue;
            assert(count<24 && (pc==0xdbae || pc==0xdbb6) && physical==0xda000u+(pc&8191u));
            unsigned call=count/12, n=count%12, x=call?15:11, a=call?13:9;
            assert(offset==0xbf7u+2*x+(n/2)*32+n%2);
            assert(value==code[0x1af5u+12u*(a-1u)+n]);
            assert(target[offset]==value);
            ++count;
        }
        fclose(f); assert(count==24);
    }
    /* Check every supported register pair, including wrapped source
     * indices, and verify that no other destination bytes change. */
    uint8_t expected[8192];
    for (unsigned a=1; a<=128; ++a) {
        for (unsigned x=0; x<16; ++x) {
            memcpy(target,initial,sizeof target);
            memcpy(expected,initial,sizeof expected);
            mpr=0;
            for (unsigned row=0; row<6; ++row) {
                for (unsigned byte=0; byte<2; ++byte) {
                    unsigned index=(12u*(a-1u)+2u*row+byte)&255u;
                    expected[0xbf7u+2u*x+32u*row+byte]=code[0x1af5u+index];
                }
            }
            assert(theron_v1_scene_palette_cycle_jp(&source,(uint8_t)a,
                (uint8_t)x,0x68,&src,&dst,&mpr));
            assert(mpr==0x76 && !memcmp(target,expected,sizeof target));
        }
    }
    memcpy(target,initial,sizeof target);
    mpr=0;
    dst.bank=0x75;
    assert(!theron_v1_scene_palette_cycle_jp(&source,1,0,0x68,&src,&dst,&mpr));
    assert(!mpr && !memcmp(target,initial,sizeof target));
    dst.bank=0x76;
    dst.bytes=code;
    assert(!theron_v1_scene_palette_cycle_jp(&source,1,0,0x68,&src,&dst,&mpr));
    assert(!mpr && !memcmp(target,initial,sizeof target));
}

int main(void)
{
    const char *raw=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!raw && !iso) return 77;
    if (raw) check_cycle(raw,THERON_TRACK02_MD5_JP_BIN);
    if (iso) check_cycle(iso,THERON_TRACK02_MD5_JP_ISO);
    puts("PASS: authenticated JP palette cycle and optional live write trace");
    return 0;
}
