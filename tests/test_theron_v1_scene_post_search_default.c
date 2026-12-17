#include "theron_v1_scene_post_search.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len);
    assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneDirectionDefaultSource d={0};
    TheronV1ScenePostSearchSource psrc={0};
    TheronV1SceneModeSource mode={0};
    TheronV1SceneDirectionCheckSource checksrc={0};
    assert(theron_v1_scene_direction_default_read(raw,(size_t)len,md5,&d));
    assert(theron_v1_scene_post_search_read(raw,(size_t)len,md5,&psrc));
    assert(theron_v1_scene_mode_source_read(raw,(size_t)len,md5,&mode));
    assert(theron_v1_scene_direction_check_read(raw,(size_t)len,md5,&checksrc));
    raw[0]^=1;
    assert(!theron_v1_scene_direction_default_read(raw,(size_t)len,md5,&d));
    free(raw);

    TheronV1SceneDirectionDefaultInputs in={&d,d.special.table,sizeof d.special.table,0,0x33,0};
    for (unsigned x=0;x<256;x++) for (unsigned vis=0;vis<256;vis++)
    for (unsigned m=0;m<3;m++) {
        uint8_t value=m==0?0:m==1?13:255;
        TheronV1SceneDirectionSprite sprite={.sprite_x_2e7a=(uint8_t)x,.last_2911=7};
        TheronV1SceneDirectionCheckReceipt r={0};
        in.visibility=(uint8_t)vis;
        TheronV1SceneDirectionSpecialResult expected;
        assert(theron_v1_scene_direction_special(&d.special,in.table,in.table_size,
            (uint8_t)x,in.visibility,&expected));
        assert(theron_v1_scene_direction_check_default(&in,&value,&sprite,&r));
        assert(value==0 && sprite.last_2911==0x50 && sprite.sprite_x_2e7a==x);
        assert(r.c7==0xff && r.c8==expected.a && r.cpu.c9==2 && r.cpu.ca==0xff &&
            r.cpu.a==0x50 && r.cpu.x==expected.x &&
            r.cpu.y==(expected.read_visibility?expected.y:0x33));
    }
    uint8_t badmode=1;
    TheronV1SceneDirectionSprite sprite={.last_2911=7}, prior=sprite;
    TheronV1SceneDirectionCheckReceipt receipt={0}, before=receipt;
    assert(!theron_v1_scene_direction_check_default(&in,&badmode,&sprite,&receipt));
    assert(badmode==1 && !memcmp(&sprite,&prior,sizeof sprite) &&
        !memcmp(&receipt,&before,sizeof receipt));
    badmode=13; in.db=1;
    assert(!theron_v1_scene_direction_check_default(&in,&badmode,&sprite,&receipt));
    in.db=0; in.table_size=0;
    assert(!theron_v1_scene_direction_check_default(&in,&badmode,&sprite,&receipt));
    in.table_size=sizeof d.special.table;

    /* Enter the real fallback route with a live ROM table view. Choose a
     * source row that requests fallback and a helper X that fits D46D. */
    unsigned nibble=0,x=0;
    while (nibble<16 && !(mode.direction_to_row[nibble]&0x80)) ++nibble;
    for (;x<256;x++) {
        TheronV1SceneDirectionSpecialResult r;
        assert(theron_v1_scene_direction_special(&d.special,in.table,in.table_size,
            (uint8_t)x,0,&r));
        if (r.x<8) break;
    }
    assert(nibble<16 && x<256);
    for (unsigned m=0;m<2;m++) {
        TheronV1SceneInputDispatchState state={.gate={.input_28b8=(uint8_t)(nibble<<4),
            .mode_290d=(uint8_t)(m?13:0),.aux_290e=0x37}};
        sprite=(TheronV1SceneDirectionSprite){.sprite_x_2e7a=(uint8_t)x};
        TheronV1SceneSearchState search={0};
        TheronV1ScenePostSearch post={0};
        assert(theron_v1_scene_post_search_begin_on_zero(&psrc,&mode,false,&state,&post)==
            THERON_POST_SEARCH_INVALID);
        assert(theron_v1_scene_post_search_begin_on_zero(&psrc,&mode,true,&state,&post)==
            THERON_POST_SEARCH_RECHECK);
        assert(theron_v1_scene_post_search_step_with_default(&psrc,&mode,&checksrc,
            NULL,0,NULL,&in,&state,&sprite,&search,&post,
            &(TheronV1ScenePostSearchReceipt){0})==THERON_POST_SEARCH_LOOKUP);
        assert(state.gate.mode_290d==0 && sprite.last_2911==0x50);
    }
    /* Branch on returned Z even when A is nonzero. */
    TheronV1SceneInputSearchReceipt returned={.returned=true,.return_a=0x80};
    TheronV1ScenePostSearch post={.phase=4}; /* WAIT_FIRST */
    assert(theron_v1_scene_post_search_resume_on_flags(&returned,true,&post)==
        THERON_POST_SEARCH_LOOKUP);
}
int main(void)
{
    static const struct { const char *env,*md5; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];i++) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5); ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authentic regional D3C8 default fallback");
    return 0;
}
