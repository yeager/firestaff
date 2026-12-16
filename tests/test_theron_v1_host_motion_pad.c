#include "theron_v1_host_motion_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_scene_direction_select.h"
#include "theron_v1_scene_input_action.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The source selector's C9/CA inputs are supplied explicitly. This tests the
 * host binding and source latch/selector boundary, not the live IRQ or a
 * successful map movement. No game media is distributed with this test. */
static int run(const char *kind,const char *path)
{
    const char *md5=!strcmp(kind,"jp-bin")?THERON_TRACK02_MD5_JP_BIN:
        !strcmp(kind,"jp-iso")?THERON_TRACK02_MD5_JP_ISO:
        !strcmp(kind,"us-bin")?THERON_TRACK02_MD5_US_BIN:
        !strcmp(kind,"us-iso")?THERON_TRACK02_MD5_US_ISO:NULL;
    if (!md5) return 77;
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneInputActionSource action;
    TheronV1SceneDirectionSource direction;
    if (!theron_v1_scene_input_action_source_read(track,(size_t)length,md5,&action) ||
        !theron_v1_scene_direction_source_read(track,(size_t)length,md5,&direction)) {
        free(track);
        return 77;
    }
    free(track);
    static const struct {
        M12_MenuInput input;
        uint8_t bit,first,second;
        TheronV1SceneDirectionSelection result;
        uint8_t aux;
    } cases[]={
        {M12_MENU_INPUT_UP,THERON_PAD_UP,14,15,THERON_SELECT_MODE,0},
        {M12_MENU_INPUT_DOWN,THERON_PAD_DOWN,11,15,THERON_SELECT_MODE,0},
        {M12_MENU_INPUT_TURN_LEFT,THERON_PAD_LEFT,7,15,THERON_SELECT_TURN_CHECK,255},
        {M12_MENU_INPUT_TURN_RIGHT,THERON_PAD_RIGHT,13,15,THERON_SELECT_TURN_CHECK,1}
    };
    for (size_t i=0;i<sizeof cases/sizeof cases[0];++i) {
        uint8_t bit=0;
        assert(theron_v1_host_motion_pad_bit(cases[i].input,&bit) && bit==cases[i].bit);
        TheronV1PadReads reads=theron_v1_host_pad_reads(bit);
        assert(reads.first==cases[i].first && reads.second==cases[i].second);
        TheronV1SceneJoypadIrq pad={0};
        assert(theron_v1_host_pad_latch(&pad,bit)==THERON_PAD_RETURN);
        assert(pad.input_28b8==bit);
        TheronV1SceneDirectionGate gate={.input_28b8=pad.input_28b8,
            .last_directions_2912=0xff};
        assert(theron_v1_scene_direction_gate(&action,&gate)==THERON_DIRECTION_CONTINUE);
        TheronV1SceneDirectionSelect select={.input_28b8=gate.input_28b8,
            .zp_c9=1,.zp_ca=1};
        assert(theron_v1_scene_direction_select(&direction,&select)==cases[i].result);
        assert(select.aux_290e==cases[i].aux);
    }
    uint8_t untouched=0x5a;
    assert(!theron_v1_host_motion_pad_bit(M12_MENU_INPUT_STRAFE_LEFT,&untouched));
    assert(!theron_v1_host_motion_pad_bit(M12_MENU_INPUT_STRAFE_RIGHT,&untouched));
    assert(!theron_v1_host_motion_pad_bit(M12_MENU_INPUT_NONE,&untouched));
    assert(untouched==0x5a && !theron_v1_host_motion_pad_bit(M12_MENU_INPUT_UP,NULL));
    printf("PASS: %s host direction binding, source latch and selector\n",kind);
    return 0;
}

int main(void)
{
    static const struct { const char *kind,*env; } variants[]={
        {"jp-bin","FIRESTAFF_THERON_TRACK02_JP_RAW"},
        {"jp-iso","FIRESTAFF_THERON_TRACK02_JP_ISO"},
        {"us-bin","FIRESTAFF_THERON_TRACK02_US_RAW"},
        {"us-iso","FIRESTAFF_THERON_TRACK02_US_ISO"}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) {
            int result=run(variants[i].kind,path);
            if (result) return result;
            ran=true;
        }
    }
    return ran?0:77;
}
