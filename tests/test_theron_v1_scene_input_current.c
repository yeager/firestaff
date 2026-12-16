#include "theron_v1_scene_input_current.h"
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
    assert(theron_v1_scene_input_current_read(track,(size_t)length,md5,&current));
    assert(theron_v1_scene_input_dispatch_read(track,(size_t)length,md5,&dispatch));
    assert(theron_v1_scene_direction_check_read(track,(size_t)length,md5,&check));
    size_t base=(current.jp?0x81800u:0x82000u)+3u*8192u;
    uint8_t bank[8192];
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    free(track);
    unsigned counts[4]={0};
    for (unsigned mode=1;mode<=12;++mode) for (unsigned aux=0;aux<256;++aux) {
        TheronV1SceneInputDispatchState initial={.gate={.input_28b8=0,
            .mode_290d=(uint8_t)mode,.aux_290e=(uint8_t)aux},
            .sprite_y_2e3a=0x40};
        TheronV1SceneDirectionSprite original={0x11,0x40,0,0x33,0x44};
        TheronV1SceneInputDispatchState state=initial;
        TheronV1SceneDirectionSprite sprite=original, expected=original;
        TheronV1SceneSearchState search={.scratch_20cb=0xa5,.scratch_20cc=0x5a};
        TheronV1SceneSearchState expected_search=search;
        TheronV1SceneDirectionCheckReceipt direct,receipt={.c8=0x55};
        assert(theron_v1_scene_direction_check(&check,bank,sizeof bank,
            (uint8_t)mode,(uint8_t)aux,&expected,&direct));
        TheronV1SceneInputCurrentRoute expected_route;
        if (!direct.cpu.a) expected_route=THERON_INPUT_CURRENT_IDLE;
        else if (!(direct.cpu.a&0x80u)) expected_route=THERON_INPUT_CURRENT_RETURN;
        else {
            expected_route=THERON_INPUT_CURRENT_SEARCH;
            expected_search.mode_290d=(uint8_t)mode;
            expected_search.packed_2eba=expected.sprite_flags_2eba;
            expected_search.coord_2e3a=expected.sprite_y_2e3a;
            expected_search.zp_cd=expected.zp_cd;
            assert(theron_v1_scene_search_begin(&check.search,&expected_search)==
                THERON_SEARCH_CHECK);
        }
        TheronV1SceneInputCurrentRoute result=theron_v1_scene_input_current(&current,
            &dispatch,&check,bank,sizeof bank,NULL,&state,&sprite,&search,&receipt);
        assert(result==expected_route);
        ++counts[result];
        assert(!memcmp(&sprite,&expected,sizeof sprite) &&
            !memcmp(&search,&expected_search,sizeof search));
        assert(state.c7==direct.c7 && state.c8==direct.c8 &&
            state.c9==direct.cpu.c9 && state.ca==direct.cpu.ca &&
            state.sprite_y_2e3a==expected.sprite_y_2e3a &&
            state.gate.aux_290e==(result==THERON_INPUT_CURRENT_SEARCH?0:aux));
        assert(receipt.pointer==direct.pointer && receipt.cpu.a==direct.cpu.a);
    }
    TheronV1SceneInputDispatchState state={.gate={.input_28b8=0x80,
        .mode_290d=1,.aux_290e=0},.sprite_y_2e3a=0x40}, saved=state;
    TheronV1SceneDirectionSprite sprite={0x11,0x40,0,0x33,0x44}, saved_sprite=sprite;
    TheronV1SceneSearchState search={0}, saved_search=search;
    TheronV1SceneDirectionCheckReceipt receipt={.c8=0x55};
    assert(theron_v1_scene_input_current(&current,&dispatch,&check,bank,sizeof bank,
        NULL,&state,&sprite,&search,&receipt)==THERON_INPUT_CURRENT_OTHER);
    assert(!memcmp(&state,&saved,sizeof state) &&
        !memcmp(&sprite,&saved_sprite,sizeof sprite) &&
        !memcmp(&search,&saved_search,sizeof search) && receipt.c8==0x55);
    state.gate.input_28b8=0; state.gate.mode_290d=0; saved=state;
    assert(theron_v1_scene_input_current(&current,&dispatch,&check,bank,sizeof bank,
        NULL,&state,&sprite,&search,&receipt)==THERON_INPUT_CURRENT_INVALID);
    assert(!memcmp(&state,&saved,sizeof state) &&
        !memcmp(&sprite,&saved_sprite,sizeof sprite) &&
        !memcmp(&search,&saved_search,sizeof search) && receipt.c8==0x55);
    assert(counts[THERON_INPUT_CURRENT_IDLE] && counts[THERON_INPUT_CURRENT_RETURN] &&
        counts[THERON_INPUT_CURRENT_SEARCH]);
    printf("PASS: %s current check idle=%u return=%u search=%u\n",kind,
        counts[THERON_INPUT_CURRENT_IDLE],counts[THERON_INPUT_CURRENT_RETURN],
        counts[THERON_INPUT_CURRENT_SEARCH]);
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
