#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_pce_mouse_port.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_pad(void)
{
    for (unsigned held=0;held<256u;++held) {
        TheronV1PadReads r=theron_v1_host_pad_reads((uint8_t)held);
        assert(r.first<16u && r.second<16u);
        assert((uint8_t)~((r.first<<4u)|r.second)==held);
        TheronV1SceneJoypadIrq state={0};
        TheronV1ScenePadResult result=theron_v1_host_pad_latch(&state,(uint8_t)held);
        assert(state.input_28b8==held);
        assert(result==(held==15u?THERON_PAD_RESET_E000:THERON_PAD_RETURN));
    }
    assert(theron_v1_host_pad_latch(NULL,0)==THERON_PAD_INVALID);
}

static void check_mouse(void)
{
    TheronV1PceMousePort p,old;
    theron_v1_pce_mouse_port_init(&p);
    assert(theron_v1_pce_mouse_port_read(&p)==15u);
    theron_v1_pce_mouse_port_update(&p,20,-35,0x0a);
    assert(theron_v1_pce_mouse_port_read(&p)==5u);
    assert(theron_v1_pce_mouse_port_write(&p,30001,true,true));
    assert(theron_v1_pce_mouse_port_read(&p)==0xeu);
    assert(p.shift==0x32ceu && !p.pending_x && !p.pending_y);
    static const unsigned nibble[]={12,2,3};
    for (unsigned i=0;i<3u;++i) {
        assert(theron_v1_pce_mouse_port_write(&p,30002u+2u*i,true,false));
        assert(theron_v1_pce_mouse_port_write(&p,30003u+2u*i,true,true));
        assert(theron_v1_pce_mouse_port_read(&p)==nibble[i]);
    }
    old=p;
    assert(!theron_v1_pce_mouse_port_write(&p,1,false,false));
    assert(!memcmp(&old,&p,sizeof p));
    theron_v1_pce_mouse_port_update(&p,200,-200,0);
    assert(theron_v1_pce_mouse_port_write(&p,60002,true,false));
    assert(theron_v1_pce_mouse_port_write(&p,60003,true,true));
    assert(p.shift==0xf718u && p.pending_x==73 && p.pending_y== -73);
    assert(theron_v1_pce_mouse_port_write(&p,90004,true,false));
    assert(theron_v1_pce_mouse_port_write(&p,90005,true,true));
    assert(p.shift==0x947bu && !p.pending_x && !p.pending_y);
    p.pending_x=INT32_MAX; p.pending_y=INT32_MIN;
    theron_v1_pce_mouse_port_update(&p,1,-1,255);
    assert(p.pending_x==INT32_MAX && p.pending_y==INT32_MIN && p.buttons==15u);
}

static void check_source(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    static const uint8_t code[]={
        0xa9,1,0x8d,0,0x10,0xa9,3,0x8d,0,0x10,0xa9,1,0x8d,0,0x10,
        0x48,0x68,0xad,0,0x10,0x0a,0x0a,0x0a,0x0a,0x8d,0xb8,0x28,
        0xa9,0,0x8d,0,0x10,0x48,0x68,0xad,0,0x10,0x29,0x0f,0x0d,0xb8,0x28,
        0x49,0xff,0x8d,0xb8,0x28,0xc9,0x0f,0xd0,3,0x4c,0,0xe0,0x60};
    uint8_t b[sizeof code];
    size_t off=jp?0x81800u+0x4b0u:0x82000u+0x4b6u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,off,b,sizeof b));
    assert(!memcmp(code,b,sizeof b));
    free(raw);
}

int main(int argc,char **argv)
{
    check_pad(); check_mouse();
    if (argc!=9) return 77;
    check_source(argv[1],argv[2],true); check_source(argv[3],argv[4],true);
    check_source(argv[5],argv[6],false); check_source(argv[7],argv[8],false);
    puts("PASS: source pad latch and bounded PCE mouse port");
    return 0;
}
