#include "theron_v1_scene_input_search.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *kind,const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneDirectionCheckSource source;
    TheronV1SceneDirectionSpecialSource special;
    assert(theron_v1_scene_direction_check_read(track,(size_t)length,md5,&source));
    assert(theron_v1_scene_direction_special_read(track,(size_t)length,md5,&special));
    bool jp=source.dispatch.coordinates.jp;
    size_t base=(jp?0x81800u:0x82000u)+3u*8192u;
    uint8_t bank[8192], table[14];
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    assert(scene_media_copy_user(track,(size_t)length,md5,
        base+((jp?0xd5a7u:0xd5b5u)&8191u),table,sizeof table));
    free(track);
    unsigned steps=0,terminal=0,pending=0,swapped=0;
    for (unsigned mode=1;mode<=12;++mode)
    for (unsigned x=0;x<256;x+=17)
    for (unsigned y=0;y<256;y+=31)
    for (unsigned flag=0;flag<2;++flag) {
        TheronV1SceneDirectionSprite sprite={0x11,(uint8_t)y,(uint8_t)flag,0x33,(uint8_t)x};
        TheronV1SceneInputDispatchState state={.gate={.mode_290d=(uint8_t)mode},
            .sprite_y_2e3a=(uint8_t)y};
        TheronV1SceneSearchState search={.mode_290d=(uint8_t)mode,
            .packed_2eba=(uint8_t)flag,.coord_2e3a=(uint8_t)y,.zp_cd=0x11,
            .scratch_20cb=0xa5,.scratch_20cc=0x5a};
        assert(theron_v1_scene_search_begin(&source.search,&search)==THERON_SEARCH_CHECK);
        state.gate.aux_290e=search.aux_290e;
        for (unsigned n=0;n<64;++n) {
            TheronV1SceneInputDispatchState saved=state;
            TheronV1SceneDirectionSprite saved_sprite=sprite;
            TheronV1SceneSearchState saved_search=search;
            TheronV1SceneInputSearchReceipt receipt={.return_a=0x55};
            assert(theron_v1_scene_input_search_step(&source,bank,8191,NULL,&state,
                &sprite,&search,&receipt)==THERON_SEARCH_INVALID);
            assert(!memcmp(&state,&saved,sizeof state) &&
                !memcmp(&sprite,&saved_sprite,sizeof sprite) &&
                !memcmp(&search,&saved_search,sizeof search) && receipt.return_a==0x55);
            TheronV1SceneDirectionCheckReceipt expected;
            TheronV1SceneSearchRoute route=theron_v1_scene_direction_search_check(
                &source,bank,sizeof bank,&search,&sprite,&expected);
            assert(route!=THERON_SEARCH_INVALID);
            state.gate.mode_290d=search.mode_290d;
            state.gate.aux_290e=search.aux_290e;
            state.c7=expected.c7; state.c8=expected.c8;
            state.c9=expected.cpu.c9; state.ca=expected.cpu.ca;
            state.sprite_y_2e3a=sprite.sprite_y_2e3a;
            TheronV1SceneInputDispatchState expected_state=state;
            TheronV1SceneDirectionSprite expected_sprite=sprite;
            TheronV1SceneSearchState expected_search=search;
            state=saved; sprite=saved_sprite; search=saved_search;
            assert(theron_v1_scene_input_search_step(&source,bank,sizeof bank,NULL,
                &state,&sprite,&search,&receipt)==route);
            assert(!memcmp(&state,&expected_state,sizeof state) &&
                !memcmp(&sprite,&expected_sprite,sizeof sprite) &&
                !memcmp(&search,&expected_search,sizeof search));
            assert(receipt.check.pointer==expected.pointer &&
                receipt.check.c7==expected.c7 && receipt.check.c8==expected.c8 &&
                receipt.check.cpu.a==expected.cpu.a);
            bool done=route==THERON_SEARCH_ZERO || route==THERON_SEARCH_ONE ||
                route==THERON_SEARCH_TAIL_RESULT;
            assert(receipt.returned==done);
            if (done) {
                uint8_t a=route==THERON_SEARCH_ZERO?0:
                    route==THERON_SEARCH_ONE?1:expected.cpu.a;
                assert(receipt.return_a==a);
                ++terminal;
                break;
            }
            assert(route==THERON_SEARCH_CHECK || route==THERON_SEARCH_TAIL_CHECK);
            ++pending; ++steps;
            if (!swapped && search.mode_290d>=1 && search.mode_290d<=12) {
                /* A caller may change the mapped view between checks.
                 * Redirect this private directory to another authentic record. */
                uint8_t alternate[8192];
                memcpy(alternate,bank,sizeof alternate);
                size_t off=(jp?0x17ceu:0x17dcu)+2u*search.mode_290d;
                size_t other=(jp?0x17ceu:0x17dcu)+2u*(search.mode_290d%12u+1u);
                unsigned oldptr=alternate[off] | (unsigned)alternate[off+1u]<<8;
                unsigned newptr=alternate[other] | (unsigned)alternate[other+1u]<<8;
                assert(oldptr!=newptr);
                alternate[off]=(uint8_t)newptr;
                alternate[off+1u]=(uint8_t)(newptr>>8u);
                TheronV1SceneInputDispatchState a=state;
                TheronV1SceneDirectionSprite b=sprite;
                TheronV1SceneSearchState c=search;
                assert(theron_v1_scene_input_search_step(&source,alternate,
                    sizeof alternate,NULL,&a,&b,&c,&receipt)!=THERON_SEARCH_INVALID);
                assert(receipt.check.pointer==newptr);
                ++swapped;
            }
        }
    }
    assert(terminal && pending && steps && swapped);
    /* Redirect a private directory entry to the authentic $FE record.
     * This exercises the special branch without asserting live selection. */
    unsigned off=jp?0x17ceu:0x17dcu, record=jp?0x78e2u:0x78f0u;
    assert(bank[(record&8191u)+2u]==0xfe);
    bank[off+2u]=(uint8_t)record; bank[off+3u]=(uint8_t)(record>>8);
    TheronV1SceneDirectionSprite sprite={0x11,0x40,0,0x33,0x71};
    TheronV1SceneInputDispatchState state={.gate={.mode_290d=1},.sprite_y_2e3a=0x40};
    TheronV1SceneSearchState search={.mode_290d=1,.coord_2e3a=0x40,.zp_cd=0x11};
    assert(theron_v1_scene_search_begin(&source.search,&search)==THERON_SEARCH_CHECK);
    TheronV1SceneInputSearchReceipt receipt={.return_a=0x55};
    assert(theron_v1_scene_input_search_step(&source,bank,sizeof bank,NULL,&state,
        &sprite,&search,&receipt)==THERON_SEARCH_INVALID);
    assert(receipt.return_a==0x55);
    TheronV1SceneDirectionSpecialInputs in={&special,table,sizeof table,0x71,1};
    assert(theron_v1_scene_input_search_step(&source,bank,sizeof bank,&in,&state,
        &sprite,&search,&receipt)!=THERON_SEARCH_INVALID);
    printf("PASS: %s search handoff terminal=%u pending=%u, redirected special\n",
        kind,terminal,pending);
    return 0;
}
int main(void)
{
    static const struct { const char *kind,*env,*md5; } variants[]={
        {"jp-bin","FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"jp-iso","FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"us-bin","FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"us-iso","FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        int result=run(variants[i].kind,path,variants[i].md5);
        if (result) return result;
        ran=true;
    }
    return ran?0:77;
}
