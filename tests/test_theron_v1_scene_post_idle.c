#include "theron_v1_scene_post_idle.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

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
    TheronV1SceneIdleDispatchSource idle_source;
    TheronV1ScenePostSearchSource post_source;
    TheronV1SceneModeSource mode;
    TheronV1SceneDirectionCheckSource check;
    assert(theron_v1_scene_idle_dispatch_read(track,(size_t)length,md5,&idle_source));
    assert(theron_v1_scene_post_search_read(track,(size_t)length,md5,&post_source));
    assert(theron_v1_scene_mode_source_read(track,(size_t)length,md5,&mode));
    assert(theron_v1_scene_direction_check_read(track,(size_t)length,md5,&check));
    size_t base=(post_source.jp?0x81800u:0x82000u)+3u*8192u;
    uint8_t bank[8192];
    assert(scene_media_copy_user(track,(size_t)length,md5,base,bank,sizeof bank));
    free(track);
    unsigned lookup=0,recheck=0,nested=0,returns=0,idles=0,unsupported=0;
    for (unsigned nibble=0;nibble<16;++nibble)
    for (unsigned mask=0;mask<16;++mask)
    for (unsigned old_mode=1;old_mode<=12;++old_mode) {
        TheronV1SceneInputDispatchState state={.gate={.input_28b8=nibble<<4,
            .mode_290d=(uint8_t)old_mode,.aux_290e=0},
            .c7=(mask&1)?1:0,.c8=(mask&2)?2:0,
            .c9=(mask&4)?3:0xff,.ca=(mask&8)?4:0xff,.sprite_y_2e3a=0x40};
        TheronV1SceneDirectionSprite sprite={0x11,0x40,0,0x33,0x44};
        TheronV1SceneSearchState search={0};
        /* This fixture represents a zero return at the caller's $D3C8 edge.
         * It does not assert that every register combination occurs in play. */
        TheronV1SceneInputSearchReceipt returned={.returned=true,.return_a=0};
        TheronV1ScenePostSearch post={0};
        TheronV1ScenePostSearchRoute route=theron_v1_scene_post_search_begin(
            &post_source,&mode,&returned,&state,&post);
        assert(route==THERON_POST_SEARCH_LOOKUP || route==THERON_POST_SEARCH_RECHECK);
        assert(state.gate.saved_290f==old_mode && !state.gate.saved_2910);
        for (unsigned step=0;step<40;++step) {
            TheronV1SceneInputDispatchState saved=state;
            TheronV1SceneDirectionSprite saved_sprite=sprite;
            TheronV1SceneSearchState saved_search=search;
            TheronV1ScenePostSearch saved_post=post;
            TheronV1ScenePostSearchReceipt receipt={0};
            if (route==THERON_POST_SEARCH_LOOKUP || route==THERON_POST_SEARCH_RECHECK) {
                TheronV1ScenePostSearchRoute next=theron_v1_scene_post_search_step(
                    &post_source,&mode,&check,bank,sizeof bank,NULL,&state,&sprite,
                    &search,&post,&receipt);
                if (next==THERON_POST_SEARCH_INVALID) {
                    assert(route==THERON_POST_SEARCH_RECHECK);
                    assert(!memcmp(&state,&saved,sizeof state) &&
                        !memcmp(&sprite,&saved_sprite,sizeof sprite) &&
                        !memcmp(&search,&saved_search,sizeof search) &&
                        !memcmp(&post,&saved_post,sizeof post));
                    ++unsupported;
                    break;
                }
                if (route==THERON_POST_SEARCH_RECHECK) {
                    ++recheck;
                    assert(receipt.checked && next==THERON_POST_SEARCH_LOOKUP &&
                        post.index==receipt.check.cpu.x &&
                        state.gate.mode_290d==state.gate.saved_290f);
                } else {
                    ++lookup;
                    uint8_t y=post_source.offsets[saved_post.index];
                    const uint8_t zp[]={saved.c7,saved.c8,saved.c9,saved.ca};
                    uint8_t selected=zp[y];
                    assert(!receipt.checked);
                    if (selected && selected!=0xff) {
                        assert(next==THERON_POST_SEARCH_SEARCH &&
                            state.gate.mode_290d==selected && !state.gate.aux_290e);
                    } else {
                        assert(next==THERON_POST_SEARCH_RECHECK ||
                            next==THERON_POST_SEARCH_IDLE);
                    }
                }
                route=next;
            } else if (route==THERON_POST_SEARCH_SEARCH) {
                TheronV1SceneInputSearchReceipt sr;
                TheronV1SceneSearchRoute r=theron_v1_scene_input_search_step(
                    &check,bank,sizeof bank,NULL,&state,&sprite,&search,&sr);
                assert(r!=THERON_SEARCH_INVALID);
                ++nested;
                if (sr.returned) route=theron_v1_scene_post_search_resume(&sr,&post);
            } else {
                if (route==THERON_POST_SEARCH_RETURN) ++returns;
                else if (route==THERON_POST_SEARCH_IDLE) {
                    ++idles;
                    for (unsigned db=0;db<2;++db) {
                        TheronV1SceneInputDispatchState actual=state, expected=state;
                        TheronV1SceneDirectionSprite a=sprite,b=sprite;
                        TheronV1SceneSearchState as=search,bs=search;
                        TheronV1SceneIdleDispatchState i={.zp_db=db,
                            .mode_290d=expected.gate.mode_290d,
                            .repeat_2920=expected.gate.repeat_2920,
                            .sprite_x_2e7a=b.sprite_x_2e7a,
                            .sprite_y_2e3a=b.sprite_y_2e3a,
                            .sprite_flags_2eba=b.sprite_flags_2eba,.visibility_2e1c=1};
                        TheronV1SceneIdleDispatchRoute ir=theron_v1_scene_idle_dispatch(
                            &idle_source,&i);
                        assert(ir!=THERON_IDLE_DISPATCH_INVALID);
                        expected.gate.mode_290d=i.mode_290d;
                        expected.gate.repeat_2920=i.repeat_2920;
                        b.sprite_x_2e7a=i.sprite_x_2e7a;
                        b.sprite_y_2e3a=i.sprite_y_2e3a;
                        b.sprite_flags_2eba=i.sprite_flags_2eba;
                        expected.sprite_y_2e3a=i.sprite_y_2e3a;
                        if (ir==THERON_IDLE_DISPATCH_SEARCH) {
                            bs.mode_290d=i.mode_290d;
                            bs.packed_2eba=b.sprite_flags_2eba;
                            bs.coord_2e3a=b.sprite_y_2e3a;
                            bs.zp_cd=b.zp_cd;
                            assert(theron_v1_scene_search_begin(&check.search,&bs)==
                                THERON_SEARCH_CHECK);
                            expected.gate.aux_290e=bs.aux_290e;
                        }
                        assert(theron_v1_scene_post_idle(route,&idle_source,
                            &check.search,db,1,&actual,&a,&as)==
                            (ir==THERON_IDLE_DISPATCH_SEARCH?THERON_POST_SEARCH_SEARCH:
                                THERON_POST_SEARCH_RETURN));
                        assert(!memcmp(&actual,&expected,sizeof actual) &&
                            !memcmp(&a,&b,sizeof a) && !memcmp(&as,&bs,sizeof as));
                        actual=state; a=sprite; as=search;
                        assert(theron_v1_scene_post_idle(THERON_POST_SEARCH_RETURN,
                            &idle_source,&check.search,db,1,&actual,&a,&as)==
                            THERON_POST_SEARCH_INVALID);
                        assert(!memcmp(&actual,&state,sizeof actual) &&
                            !memcmp(&a,&sprite,sizeof a) && !memcmp(&as,&search,sizeof as));
                    }
                }
                else assert(0);
                break;
            }
        }
    }
    TheronV1ScenePostSearch p={0}, before=p;
    TheronV1SceneInputDispatchState s={0}, old=s;
    TheronV1SceneInputSearchReceipt bad={.returned=true,.return_a=1};
    assert(theron_v1_scene_post_search_begin(&post_source,&mode,&bad,&s,&p)==
        THERON_POST_SEARCH_INVALID);
    assert(!memcmp(&p,&before,sizeof p) && !memcmp(&s,&old,sizeof s));
    assert(lookup && recheck && nested && returns && idles);
    printf("PASS: %s post-idle lookup=%u recheck=%u nested=%u return=%u idle=%u unsupported=%u\n",
        kind,lookup,recheck,nested,returns,idles,unsupported);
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
