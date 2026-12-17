#include "theron_v1_scene_direction_follow.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len);
    assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneDirectionFollowSource src={0};
    assert(theron_v1_scene_direction_follow_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    raw[0]^=1;
    assert(!theron_v1_scene_direction_follow_read(raw,(size_t)len,md5,&src));
    free(raw);

    /* Exercise the actual D353 dispatch handoffs into D41A and D3BC. */
    TheronV1SceneDirectionFollowState v={0};
    assert(theron_v1_scene_input_dispatch(&src.dispatch,&v.input)==
        THERON_INPUT_DISPATCH_CHECK_CURRENT);
    TheronV1SceneDirectionFollow c={0};
    assert(theron_v1_scene_direction_follow_current(&src,&v,&c)==THERON_FOLLOW_CALL_D4EC);
    assert(theron_v1_scene_direction_follow_check(&src,&v,&c,0x80,true,false)==
        THERON_FOLLOW_SEARCH);
    assert(theron_v1_scene_direction_follow_search(&src,&v,&c,0,true)==
        THERON_FOLLOW_POST_SEARCH);
    assert(theron_v1_scene_direction_follow_search(&src,&v,&c,0,true)==THERON_FOLLOW_INVALID);
    c=(TheronV1SceneDirectionFollow){0}; v.input.gate.input_28b8=0x40; v.input.ca=0;
    assert(theron_v1_scene_input_dispatch(&src.dispatch,&v.input)==THERON_INPUT_DISPATCH_IDLE);
    assert(theron_v1_scene_direction_follow_idle(&src,&v,&c)==THERON_FOLLOW_RETURN);

    for (unsigned n=0;n<2;n++) for (unsigned z=0;z<2;z++) {
        v=(TheronV1SceneDirectionFollowState){0}; c=(TheronV1SceneDirectionFollow){0};
        v.zp_db=1; v.sprite.sprite_y_2e3a=v.input.sprite_y_2e3a=0xaa;
        assert(theron_v1_scene_direction_follow_current(&src,&v,&c)==THERON_FOLLOW_CALL_D4EC);
        TheronV1SceneDirectionFollowRoute r=theron_v1_scene_direction_follow_check(
            &src,&v,&c,0x91,n,z);
        assert(r==(z?THERON_FOLLOW_TAIL_SEARCH:n?THERON_FOLLOW_SEARCH:THERON_FOLLOW_RETURN));
        if (z) assert(v.input.gate.mode_290d==0x0d);
        if (!z && !n) assert(c.return_a==0x91);
        if (!z && n) {
            assert(theron_v1_scene_direction_follow_search(&src,&v,&c,3,false)==
                THERON_FOLLOW_RETURN && c.return_a==3);
        }
    }

    /* Both D41A branches, including the independent $DB and sprite shadows. */
    for (unsigned y=0;y<256;y++) for (unsigned flag=0;flag<2;flag++)
    for (unsigned db=0;db<2;db++) {
        v=(TheronV1SceneDirectionFollowState){0}; c=(TheronV1SceneDirectionFollow){0};
        v.zp_db=(uint8_t)db; v.input.gate.mode_290d=7; v.input.gate.repeat_2920=9;
        v.sprite.sprite_x_2e7a=1;
        v.sprite.sprite_y_2e3a=v.input.sprite_y_2e3a=(uint8_t)y;
        v.sprite.sprite_flags_2eba=(uint8_t)(0x80u|flag);
        TheronV1SceneDirectionFollowRoute r=theron_v1_scene_direction_follow_idle(&src,&v,&c);
        if (!db) {
            bool reset=flag || y>=0xdeu;
            assert(r==THERON_FOLLOW_RETURN && c.return_a==(reset?0xde:y));
            assert(v.sprite.sprite_x_2e7a==0x2e && v.input.gate.mode_290d==0 &&
                v.input.gate.repeat_2920==0);
            assert(v.sprite.sprite_y_2e3a==(reset?0xde:y) &&
                v.sprite.sprite_flags_2eba==(reset?0:0x80));
        } else if (flag || y>=0xdeu) {
            assert(r==THERON_FOLLOW_CALL_D588);
            assert(theron_v1_scene_direction_follow_special(&src,&v,&c,0x87)==
                THERON_FOLLOW_TAIL_SEARCH && v.input.gate.mode_290d==0x87);
            assert(theron_v1_scene_direction_follow_search(&src,&v,&c,0,true)==
                THERON_FOLLOW_RETURN);
        } else {
            assert(r==THERON_FOLLOW_TAIL_SEARCH &&
                v.input.gate.mode_290d==(y<0xaa?0x0e:0x0d));
            assert(theron_v1_scene_direction_follow_search(&src,&v,&c,1,false)==
                THERON_FOLLOW_RETURN && c.return_a==1);
        }
    }
    v=(TheronV1SceneDirectionFollowState){0}; c=(TheronV1SceneDirectionFollow){0};
    v.input.sprite_y_2e3a=1;
    assert(theron_v1_scene_direction_follow_current(&src,&v,&c)==THERON_FOLLOW_INVALID);
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    for (int i=1;i<9;i+=2) check(argv[i],argv[i+1],i<5);
    puts("PASS: authentic regional direction continuations");
    return 0;
}
