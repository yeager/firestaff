#include "theron_v1_scene_input_dispatch.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise all input bit combinations and wraparound aux values. */
static void routes(void)
{
    const TheronV1SceneInputDispatchSource source={true,true};
    const uint8_t values[]={0,1,5,0xff};
    for (unsigned input=0;input<256;input++)
    for (unsigned i=0;i<sizeof values;i++)
    for (unsigned j=0;j<sizeof values;j++)
    for (unsigned aux=0;aux<256;aux++) {
        TheronV1SceneInputDispatchState s={
            .gate={.input_28b8=(uint8_t)input,.mode_290d=values[i],
                .aux_290e=(uint8_t)aux},
            .c7=values[j],.c8=5,.c9=1,.ca=5,.cb=0x77,
            .sprite_y_2e3a=0x99};
        TheronV1SceneInputDispatchState expected=s;
        TheronV1SceneInputDispatchRoute want;
        unsigned value=0;
        if (input&0x40) value=5;
        else if (input&0x10) value=1;
        else if (input&0xa0) {
            expected.gate.aux_290e=(uint8_t)(aux+((input&0x80)?-1:1));
            expected.cb=expected.gate.aux_290e;
            if (values[i]) {
                want=THERON_INPUT_DISPATCH_CHECK_TURN;
                goto check;
            }
            value=(expected.cb&0x80)?expected.c7:expected.c8;
        } else {
            want=THERON_INPUT_DISPATCH_CHECK_CURRENT;
            goto check;
        }
        if (value==0xff) want=THERON_INPUT_DISPATCH_CHECK_CURRENT;
        else if (!value) want=THERON_INPUT_DISPATCH_IDLE;
        else {
            want=THERON_INPUT_DISPATCH_SEARCH;
            expected.gate.mode_290d=(uint8_t)value;
            if (value==5) expected.sprite_y_2e3a=0;
        }
check:
        assert(theron_v1_scene_input_dispatch(&source,&s)==want);
        assert(!memcmp(&s,&expected,sizeof s));
    }
    TheronV1SceneInputDispatchState s={0}, before=s;
    assert(theron_v1_scene_input_dispatch(NULL,&s)==THERON_INPUT_DISPATCH_INVALID);
    assert(!memcmp(&s,&before,sizeof s));
}

static void media(const char *env,const char *md5,bool jp)
{
    const char *path=getenv(env);
    if (!path) return;
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0);
    rewind(f);
    uint8_t *bytes=malloc((size_t)length); assert(bytes);
    assert(fread(bytes,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1SceneInputDispatchSource s={0};
    assert(theron_v1_scene_input_dispatch_read(bytes,(size_t)length,md5,&s));
    assert(s.ready && s.jp==jp);
    bytes[(size_t)length/2]^=1;
    assert(!theron_v1_scene_input_dispatch_read(bytes,(size_t)length,md5,&s));
    free(bytes);
}

int main(void)
{
    routes();
    media("FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true);
    media("FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true);
    media("FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false);
    media("FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false);
    puts("PASS: bounded Theron input dispatch");
    return 0;
}
