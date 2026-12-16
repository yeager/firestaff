#include "theron_v1_scene_input_idle.h"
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
    TheronV1SceneInputCurrentSource current;
    TheronV1SceneInputDispatchSource dispatch;
    TheronV1SceneDirectionCheckSource check;
    TheronV1SceneIdleDispatchSource idle;
    assert(theron_v1_scene_input_current_read(track,(size_t)length,md5,&current));
    assert(theron_v1_scene_input_dispatch_read(track,(size_t)length,md5,&dispatch));
    assert(theron_v1_scene_direction_check_read(track,(size_t)length,md5,&check));
    assert(theron_v1_scene_idle_dispatch_read(track,(size_t)length,md5,&idle));
    size_t base=(current.jp?0x81800u:0x82000u)+3u*8192u;
    uint8_t bank[8192];
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    free(track);
    unsigned direct_count=0,checked_count=0,returns=0,searches=0,other=0;
    static const uint8_t inputs[]={0,0x10,0x40,0x80};
    static const uint8_t xs[]={0,0x2d,0x2e,0x80,0xff};
    static const uint8_t ys[]={0,0xa9,0xaa,0xdd,0xde,0xff};
    for (unsigned mode=1;mode<=12;++mode) for (unsigned aux=0;aux<16;++aux)
    for (size_t in=0;in<sizeof inputs;++in) for (size_t xi=0;xi<sizeof xs;++xi)
    for (size_t yi=0;yi<sizeof ys;++yi) for (unsigned db=0;db<2;++db)
    for (unsigned bit=0;bit<2;++bit) {
        TheronV1SceneInputDispatchState state={.gate={.input_28b8=inputs[in],
            .mode_290d=(uint8_t)mode,.aux_290e=(uint8_t)aux,.repeat_2920=7},
            .c9=0,.ca=0,.sprite_y_2e3a=ys[yi]};
        TheronV1SceneDirectionSprite sprite={0x11,ys[yi],(uint8_t)(0xa0|bit),
            0x33,xs[xi]};
        TheronV1SceneSearchState search={.scratch_20cb=0xa5,.scratch_20cc=0x5a};
        TheronV1SceneDirectionCheckReceipt receipt={.c8=0x55};
        TheronV1SceneInputDispatchState expected=state;
        TheronV1SceneDirectionSprite expected_sprite=sprite;
        TheronV1SceneSearchState expected_search=search;
        TheronV1SceneDirectionCheckReceipt expected_receipt=receipt;
        TheronV1SceneInputCurrentRoute cr=theron_v1_scene_input_current(&current,
            &dispatch,&check,bank,sizeof bank,NULL,&expected,&expected_sprite,
            &expected_search,&expected_receipt);
        assert(cr!=THERON_INPUT_CURRENT_INVALID);
        bool did=cr==THERON_INPUT_CURRENT_IDLE;
        bool entered=did;
        if (cr==THERON_INPUT_CURRENT_OTHER)
            entered=theron_v1_scene_input_dispatch(&dispatch,&expected)==
                THERON_INPUT_DISPATCH_IDLE;
        TheronV1SceneInputIdleRoute result=THERON_INPUT_IDLE_OTHER;
        if (entered) {
            TheronV1SceneIdleDispatchState i={.zp_db=db,.mode_290d=expected.gate.mode_290d,
                .repeat_2920=expected.gate.repeat_2920,
                .sprite_x_2e7a=expected_sprite.sprite_x_2e7a,
                .sprite_y_2e3a=expected_sprite.sprite_y_2e3a,
                .sprite_flags_2eba=expected_sprite.sprite_flags_2eba,.visibility_2e1c=1};
            TheronV1SceneIdleDispatchRoute ir=theron_v1_scene_idle_dispatch(&idle,&i);
            assert(ir!=THERON_IDLE_DISPATCH_INVALID);
            expected.gate.mode_290d=i.mode_290d;
            expected.gate.repeat_2920=i.repeat_2920;
            expected_sprite.sprite_x_2e7a=i.sprite_x_2e7a;
            expected_sprite.sprite_y_2e3a=i.sprite_y_2e3a;
            expected_sprite.sprite_flags_2eba=i.sprite_flags_2eba;
            expected.sprite_y_2e3a=i.sprite_y_2e3a;
            if (ir==THERON_IDLE_DISPATCH_SEARCH) {
                expected_search.mode_290d=i.mode_290d;
                expected_search.packed_2eba=expected_sprite.sprite_flags_2eba;
                expected_search.coord_2e3a=expected_sprite.sprite_y_2e3a;
                expected_search.zp_cd=expected_sprite.zp_cd;
                assert(theron_v1_scene_search_begin(&check.search,&expected_search)==
                    THERON_SEARCH_CHECK);
                expected.gate.aux_290e=expected_search.aux_290e;
                result=THERON_INPUT_IDLE_SEARCH;
            } else result=THERON_INPUT_IDLE_RETURN;
            if (did) ++checked_count; else ++direct_count;
            if (db) ++searches; else ++returns;
        } else {
            expected=state; expected_sprite=sprite; expected_search=search;
            expected_receipt=receipt;
            ++other;
        }
        bool checked=false;
        TheronV1SceneInputIdleRoute actual=theron_v1_scene_input_idle(&current,
            &dispatch,&check,&idle,bank,sizeof bank,NULL,db,1,&state,&sprite,
            &search,&receipt,&checked);
        assert(actual==result);
        assert(!memcmp(&state,&expected,sizeof state) &&
            !memcmp(&sprite,&expected_sprite,sizeof sprite) &&
            !memcmp(&search,&expected_search,sizeof search));
        if (entered) {
            assert(checked==did);
            assert(receipt.c8==expected_receipt.c8 &&
                receipt.pointer==expected_receipt.pointer);
        } else assert(!checked && receipt.c8==0x55);
    }
    assert(direct_count && checked_count && returns && searches && other);
    printf("PASS: %s idle composition direct=%u checked=%u return=%u search=%u other=%u\n",
        kind,direct_count,checked_count,returns,searches,other);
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
