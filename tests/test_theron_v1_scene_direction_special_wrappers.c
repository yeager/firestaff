#include "theron_v1_scene_direction_check.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void same_receipt(const TheronV1SceneDirectionCheckReceipt *a,
    const TheronV1SceneDirectionCheckReceipt *b)
{
    assert(a->pointer==b->pointer && a->c7==b->c7 && a->c8==b->c8 &&
        a->cpu.a==b->cpu.a && a->cpu.x==b->cpu.x && a->cpu.y==b->cpu.y &&
        a->cpu.c9==b->cpu.c9 && a->cpu.ca==b->cpu.ca);
}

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
    /* Redirect a private directory entry to an authentic $FE record in
     * mode-7 data. The original directory does not select it at entry. */
    size_t off=jp?0x17ceu:0x17dcu;
    unsigned mode7=bank[off+14u] | (unsigned)bank[off+15u]<<8;
    unsigned record=jp?0x78e2u:0x78f0u;
    assert(mode7<=record && (record-mode7)%3u==0 &&
        bank[(record&8191u)+2u]==0xfeu);
    bank[off+2u]=(uint8_t)record;
    bank[off+3u]=(uint8_t)(record>>8);
    static const uint8_t xs[]={0,0x40,0x71,0x86,0xff}, vs[]={0,1,0x80};
    unsigned cases=0;
    for (size_t xi=0;xi<sizeof xs;++xi) for (size_t vi=0;vi<sizeof vs;++vi) {
        TheronV1SceneDirectionSpecialInputs in={&special,table,sizeof table,
            xs[xi],vs[vi]};
        TheronV1SceneDirectionSprite initial={0x11,0x40,0,0x33,xs[xi]};
        TheronV1SceneDirectionSprite expected=initial, actual=initial;
        TheronV1SceneDirectionCheckReceipt direct,receipt={.c8=0x55};
        assert(theron_v1_scene_direction_check_with_special(&source,bank,
            sizeof bank,1,0,&in,&expected,&direct));

        TheronV1SceneSearchState search={.mode_290d=1,
            .packed_2eba=initial.sprite_flags_2eba,.coord_2e3a=initial.sprite_y_2e3a,
            .zp_cd=initial.zp_cd};
        assert(theron_v1_scene_search_begin(&source.search,&search)==THERON_SEARCH_CHECK);
        TheronV1SceneSearchState expected_search=search, saved_search=search;
        assert(theron_v1_scene_direction_search_check(&source,bank,sizeof bank,
            &search,&actual,&receipt)==THERON_SEARCH_INVALID);
        assert(!memcmp(&search,&saved_search,sizeof search) &&
            !memcmp(&actual,&initial,sizeof actual) && receipt.c8==0x55);
        in.table_size=13;
        assert(theron_v1_scene_direction_search_check_with_special(&source,bank,
            sizeof bank,&in,&search,&actual,&receipt)==THERON_SEARCH_INVALID);
        assert(!memcmp(&search,&saved_search,sizeof search) &&
            !memcmp(&actual,&initial,sizeof actual) && receipt.c8==0x55);
        in.table_size=sizeof table;
        search.phase=0; /* The direct check succeeds, but resume rejects it. */
        TheronV1SceneSearchState invalid_search=search;
        assert(theron_v1_scene_direction_search_check_with_special(&source,bank,
            sizeof bank,&in,&search,&actual,&receipt)==THERON_SEARCH_INVALID);
        assert(!memcmp(&search,&invalid_search,sizeof search) &&
            !memcmp(&actual,&initial,sizeof actual) && receipt.c8==0x55);
        search=saved_search;
        expected_search.zp_cd=expected.zp_cd;
        expected_search.coord_2e3a=expected.sprite_y_2e3a;
        expected_search.packed_2eba=expected.sprite_flags_2eba;
        TheronV1SceneSearchCheck check=(direct.cpu.a&0x80u)?THERON_SEARCH_NEGATIVE:
            direct.cpu.a?THERON_SEARCH_NONZERO:THERON_SEARCH_IS_ZERO;
        TheronV1SceneSearchRoute sr=theron_v1_scene_search_resume(&source.search,
            &expected_search,check);
        assert(sr!=THERON_SEARCH_INVALID);
        assert(theron_v1_scene_direction_search_check_with_special(&source,bank,
            sizeof bank,&in,&search,&actual,&receipt)==sr);
        same_receipt(&receipt,&direct);
        assert(!memcmp(&search,&expected_search,sizeof search) &&
            !memcmp(&actual,&expected,sizeof actual));

        TheronV1SceneTurnState turn={.mode_290d=1,.aux_290e=0,.saved_2910=4};
        assert(theron_v1_scene_turn_begin(&source.turn,&turn)==THERON_TURN_NEEDS_CHECK);
        TheronV1SceneTurnState expected_turn=turn, saved_turn=turn;
        actual=initial; receipt.c8=0x55;
        assert(theron_v1_scene_direction_turn_check(&source,bank,sizeof bank,
            &turn,&actual,&receipt)==THERON_TURN_INVALID);
        assert(!memcmp(&turn,&saved_turn,sizeof turn) &&
            !memcmp(&actual,&initial,sizeof actual) && receipt.c8==0x55);
        in.sprite_x^=1u;
        assert(theron_v1_scene_direction_turn_check_with_special(&source,bank,
            sizeof bank,&in,&turn,&actual,&receipt)==THERON_TURN_INVALID);
        assert(!memcmp(&turn,&saved_turn,sizeof turn) &&
            !memcmp(&actual,&initial,sizeof actual) && receipt.c8==0x55);
        in.sprite_x=xs[xi];
        TheronV1SceneDirectionCheckSource bad=source;
        bad.turn.ready=false; /* Finish rejects after the direct check. */
        assert(theron_v1_scene_direction_turn_check_with_special(&bad,bank,
            sizeof bank,&in,&turn,&actual,&receipt)==THERON_TURN_INVALID);
        assert(!memcmp(&turn,&saved_turn,sizeof turn) &&
            !memcmp(&actual,&initial,sizeof actual) && receipt.c8==0x55);
        expected_turn.zp_c7=direct.c7; expected_turn.zp_c8=direct.c8;
        TheronV1SceneTurnCheck tc=(direct.cpu.a&0x80u)?THERON_CHECK_NEGATIVE:
            direct.cpu.a?THERON_CHECK_NONZERO:THERON_CHECK_ZERO;
        TheronV1SceneTurnRoute tr=theron_v1_scene_turn_finish(&source.turn,&expected_turn,tc);
        assert(tr!=THERON_TURN_INVALID);
        assert(theron_v1_scene_direction_turn_check_with_special(&source,bank,
            sizeof bank,&in,&turn,&actual,&receipt)==tr);
        same_receipt(&receipt,&direct);
        assert(!memcmp(&turn,&expected_turn,sizeof turn) &&
            !memcmp(&actual,&expected,sizeof actual));
        ++cases;
    }
    printf("PASS: %s redirected authentic special search/turn (%u cases)\n",kind,cases);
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
        if (path) {
            int result=run(variants[i].kind,path,variants[i].md5);
            if (result) return result;
            ran=true;
        }
    }
    return ran?0:77;
}
