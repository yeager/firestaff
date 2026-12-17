#include "theron_v1_scene_direction_sub312.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len);
    assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneDirectionSub312Source src={0};
    assert(theron_v1_scene_direction_sub312_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    raw[0]^=1;
    assert(!theron_v1_scene_direction_sub312_read(raw,(size_t)len,md5,&src));
    free(raw);

    /* Each pending byte independently wins over the reset flag. */
    for (unsigned i=0;i<3;i++) {
        TheronV1SceneJoypadIrq pad={.input_28b8=0x40,.mode_290d=7,.byte_2920=9};
        TheronV1SceneSpriteIrq v={0}; v.x_low[0]=1; v.y_low[0]=2; v.flags[0]=1;
        TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&v};
        TheronV1SceneDirectionSub312State s={.flag_2dfa=1};
        if (i==0) s.queue_a_2e02=1;
        if (i==1) s.queue_b_2e04=1;
        if (i==2) s.count_2925=1;
        TheronV1SceneDirectionSub312Continuation c={0};
        assert(theron_v1_scene_direction_sub312_begin(&src,&irq,&s,&c)==THERON_SUB312_RETURN);
        assert(pad.mode_290d==7 && pad.byte_2920==9 && v.x_low[0]==1 &&
            v.y_low[0]==2 && v.flags[0]==1);
        assert(theron_v1_scene_direction_sub312_resume(&src,&irq,&s,&c)==THERON_SUB312_INVALID);
    }

    /* $D440 only clamps X below $2E and resets Y/flags on bit 0 or Y >= $DE. */
    for (unsigned x=0;x<256;x++) for (unsigned y=0;y<256;y++)
    for (unsigned flag=0;flag<2;flag++) {
        TheronV1SceneJoypadIrq pad={.input_28b8=0xab,.mode_290d=7,.byte_2920=9};
        TheronV1SceneSpriteIrq v={0}; v.x_low[0]=(uint8_t)x; v.y_low[0]=(uint8_t)y;
        v.flags[0]=(uint8_t)(0x80u|flag); v.x_low[1]=0x12;
        TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&v};
        TheronV1SceneDirectionSub312State s={.flag_2dfa=0x80};
        TheronV1SceneDirectionSub312Continuation c={0};
        assert(theron_v1_scene_direction_sub312_begin(&src,&irq,&s,&c)==THERON_SUB312_RETURN);
        assert(pad.mode_290d==0 && pad.byte_2920==0 && pad.input_28b8==0xab);
        assert(v.x_low[0]==(x<0x2e?0x2e:x) && v.x_low[1]==0x12);
        bool reset=flag || y>=0xde;
        assert(v.y_low[0]==(reset?0xde:y) && v.flags[0]==(reset?0:(0x80u|flag)));
    }

    /* $D4EC is caller-owned. Its resulting live input/mode/phase must be
     * sampled before $D328; the two exits have different continuations. */
    for (unsigned input=0;input<256;input++) for (unsigned repeat=0;repeat<256;repeat++) {
        TheronV1SceneJoypadIrq pad={.input_28b8=0x11,.mode_290d=4,.byte_2920=3};
        TheronV1SceneSpriteIrq v={0};
        TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&v};
        TheronV1SceneDirectionSub312State s={.gate={.last_directions_2912=0x20,
            .aux_290e=0x34,.saved_290f=0x56,.saved_2910=0x78}};
        TheronV1SceneDirectionSub312Continuation c={0};
        assert(theron_v1_scene_direction_sub312_begin(&src,&irq,&s,&c)==THERON_SUB312_CALL_D4EC);
        assert(theron_v1_scene_direction_sub312_begin(&src,&irq,&s,&c)==THERON_SUB312_INVALID);
        pad.input_28b8=(uint8_t)input; pad.mode_290d=8; pad.byte_2920=(uint8_t)repeat;
        s.gate.aux_290e=0x42;
        TheronV1SceneDirectionSub312Route route=theron_v1_scene_direction_sub312_resume(&src,&irq,&s,&c);
        uint8_t dirs=(uint8_t)(input&0xf0u), next=(uint8_t)(repeat+1);
        bool same=dirs==0x20u, other=(input&15u) || (same && next<12u);
        assert(route==(other?THERON_SUB312_CONTINUE_D3BC:THERON_SUB312_CONTINUE_D353));
        assert(pad.byte_2920==((input&15u)?repeat:other?next:0));
        assert(s.gate.last_directions_2912==(other?0x20:dirs));
        assert(s.gate.saved_290f==(other?0x56:8) && s.gate.saved_2910==(other?0x78:0x42));
        assert(theron_v1_scene_direction_sub312_resume(&src,&irq,&s,&c)==THERON_SUB312_INVALID);
    }
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    for (int i=1;i<9;i+=2) check(argv[i],argv[i+1],i<5);
    puts("PASS: authentic regional D312 continuation");
    return 0;
}
