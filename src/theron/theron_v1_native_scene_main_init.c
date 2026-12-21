#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x4d494e31)
/* $D5C7 scene-main far target. Inline $06 is consumed by $453A/$4540. */
static const uint8_t present_target_jp[]={
    0x20,0x3a,0x45,0x06,0x64,0xbb,0xa6,0xbb,0xe4,0xda,0x90,0x03,
    0x4c,0x9f,0xd6,0xbd,0xd3,0x29,0x85,0xba,0x1d,0x73,0x29,0x9d,
    0x73,0x29,0x62,0x9d,0xd3,0x29,0xbd,0xcb,0x29,0x85,0xb8,0xbd,
    0xcf,0x29,0x85,0xb9,0x05,0xb8,0xf0,0x2b,0x62,0x9d,0xcb,0x29,
    0x9d,0xcf,0x29,0xbd,0x77,0x29,0x85,0xb6,0xbd,0x7b,0x29,0x85,
    0xb7,0x05,0xb6,0xf0,0x16,0xa5,0xb6,0x38,0xe5,0xb8,0x85,0xb6,
    0xa5,0xb7,0xe5,0xb9,0x85,0xb7,0x90,0x04,0x05,0xb6,0xd0,0x06,
    0x20,0x20,0xd4,0x4c,0x9a,0xd6
};
/* The $D621 branch writes the two position bytes and invokes the
 * $5BA3/$5BA5 bit setter before the mapper call at $D63B. */
static const uint8_t present_position_jp[]={
    0xa5,0xb6,0x9d,0x77,0x29,0xa5,0xb7,0x9d,0x7b,0x29,0xa9,0x02,
    0x20,0xa3,0x5b,0xa5,0xba,0xf0,0x05,0xa9,0x20,0x20,0xa3,0x5b,
    0xa2,0x6c,0x20,0xe3,0x5d,0xa6,0xbb,0xa5,0xb8,0x20,0xdd,0x45,0x4a,0x21
};
/* Bank 9  is the nested presentation target. The two
 *  calls consume inline records, so their continuations are owned
 * by the dispatcher. */
static const uint8_t nested_present_jp[]={
    0x20,0x3a,0x45,0x02,0x86,0xbb,0xa0,0x15,0xc9,0x0a,0x90,0x08,
    0xa0,0x12,0xc9,0x64,0x90,0x02,0xa0,0x0f,0x84,0xba,0x8a,0x18,
    0x69,0x03,0x85,0x07,0xa5,0xbb,0x1a,0xc5,0xdb,0xd0,0x0b,
    0x20,0xdf,0xc1,0x9f,0x7b,0x07,0x82,0xa0,0x0c,0x80,0x0d,
    0x20,0xdf,0xc1,0xf7,0x7e,0x00,0x82,0xc6,0xba,0xc6,0xba,
    0xa0,0x01,0xa6,0xba,0x60
};
static void nested_present_code(uint8_t *p,bool jp)
{
    memcpy(p,nested_present_jp,sizeof nested_present_jp);
    if (!jp) { p[1]=0x40; p[49]=0x63; p[50]=0x7f; p[51]=0x03; }
}
/* $D647 saves the selected position, then formats it through the
 * $D0EA display routine and calls the inline glyph renderer. */
static const uint8_t nested_display_jp[]={
    0x8e,0x68,0xd6,0x8c,0x69,0xd6,0xa5,0xb8,0x85,0x8a,0x64,0x8b,
    0x20,0xdd,0x45,0xea,0x90,0x8a,0x18,0x69,0xf3,0x8d,0x6a,0xd6,
    0x62,0x69,0x27,0x8d,0x6b,0xd6,0x20,0x3a,0x5e
};
static void nested_display_code(uint8_t *p,bool jp)
{
    memcpy(p,nested_display_jp,sizeof nested_display_jp);
    if (!jp) { p[13]=0xe3; p[31]=0x60; }
}
static void present_position_code(uint8_t *p,bool jp)
{
    memcpy(p,present_position_jp,sizeof present_position_jp);
    if (!jp) {
        p[3]=0x78; p[8]=0x7c; p[13]=p[22]=0xa5; p[27]=0xe5; p[34]=0xe3;
    }
}
static void present_target_code(uint8_t *p,bool jp)
{
    memcpy(p,present_target_jp,sizeof present_target_jp);
    if (!jp) {
        p[1]=0x40; p[16]=0xd4; p[21]=p[24]=0x74; p[28]=0xd4;
        p[31]=p[46]=0xcc; p[36]=p[49]=0xd0; p[52]=0x78; p[57]=0x7c;
    }
}

static void visibility_pointer_code(uint8_t out[42],bool jp)
{
    static const uint8_t bytes[42]={
        0x64,0x8a,0x98,0x0a,0x26,0x8a,0x48,0x18,0x69,0xff,0x85,0xbc,
        0xa9,0x60,0x65,0x8a,0x85,0xbd,0x68,0x0a,0x26,0x8a,0x0a,0x26,
        0x8a,0x18,0x65,0xbc,0x85,0xbc,0xa5,0xbd,0x65,0x8a,0x85,0xbd,
        0xa9,0x0e,0x20,0xed,0x44,0x60};
    memcpy(out,bytes,sizeof bytes);
    if (jp) out[39]=0xe7;
}
static void visibility_post_code(uint8_t out[13],bool jp)
{
    const uint8_t bytes[]={0xa8,0x20,jp?0x91:0x93,0x5d,
        0xa0,0x09,0xb1,0xbc,0x29,0x0c,0x4a,0x4a,0x60};
    memcpy(out,bytes,sizeof bytes);
}
static bool code(const uint8_t *t,size_t n,const char *md5,size_t base,
    unsigned bank,unsigned pc,uint8_t *out,size_t len)
{
    return scene_media_copy_user(t,n,md5,base+(bank-0x68u)*8192u+(pc&8191u),out,len);
}
bool theron_v1_native_main_init_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1NativeMainInitSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(t,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    TheronV1NativeMainInitSource s={.wrapper_pc=jp?0x45dd:0x45e3,
        .palette_pc=jp?0x4f6e:0x4f73,.mapper_pc=jp?0x44e7:0x44ed,.upload_pc=jp?0xdbfc:0xddae,
        .writer_pc=jp?0xdb91:0xdd43,.draw_pc=0xd57f,.route_pc=jp?0x50fb:0x5100,
        .route_inner_pc=jp?0x50c7:0x50cc,.sprite_pc=0xcd73};
    size_t base=jp?0x81800u:0x82000u;
    if (!code(t,n,md5,base,0x68,0x418a,s.startup_call,sizeof s.startup_call) ||
        !code(t,n,md5,base,0x6e,0xdd99,s.startup_child,sizeof s.startup_child) ||
        !code(t,n,md5,base,0x68,0x411f,s.main,sizeof s.main) ||
        !code(t,n,md5,base,0x68,s.wrapper_pc,s.wrapper,sizeof s.wrapper) ||
        !code(t,n,md5,base,0x6f,0xd570,s.first,sizeof s.first) ||
        !code(t,n,md5,base,0x68,s.palette_pc,s.palette,sizeof s.palette) ||
        !code(t,n,md5,base,0x68,s.mapper_pc,s.mapper,sizeof s.mapper) ||
        !code(t,n,md5,base,0x6d,s.upload_pc,s.upload,sizeof s.upload) ||
        !code(t,n,md5,base,0x6d,s.writer_pc,s.writer,sizeof s.writer) ||
        !code(t,n,md5,base,0x6f,s.draw_pc,s.draw,sizeof s.draw) ||
        !code(t,n,md5,base,0x68,s.route_pc,s.route,sizeof s.route) ||
        !code(t,n,md5,base,0x68,s.route_inner_pc,s.route_inner,sizeof s.route_inner) ||
        !code(t,n,md5,base,0x6f,s.sprite_pc,s.sprite,sizeof s.sprite) ||
        !code(t,n,md5,base,0x6e,0xc141,s.nested,sizeof s.nested) ||
        !code(t,n,md5,base,0x6e,0xc1df,s.clip_dispatch,sizeof s.clip_dispatch) ||
        !code(t,n,md5,base,0x68,jp?0x51c5:0x51ca,s.index_child,sizeof s.index_child) ||
        !code(t,n,md5,base,0x6e,0xc761,s.visibility,sizeof s.visibility) ||
        !code(t,n,md5,base,0x68,jp?0x5b40:0x5b42,s.find_slot,sizeof s.find_slot) ||
        !code(t,n,md5,base,0x6e,0xc7d4,s.visibility_next,sizeof s.visibility_next) ||
        !code(t,n,md5,base,0x68,jp?0x5136:0x513b,s.sample_prepare,sizeof s.sample_prepare) ||
        !code(t,n,md5,base,0x6e,0xc7a6,s.visibility_scan,sizeof s.visibility_scan) ||
        !code(t,n,md5,base,0x6e,0xc7f4,s.visibility_adj,sizeof s.visibility_adj) ||
        !code(t,n,md5,base,0x6e,0xc7bf,s.visibility_after,sizeof s.visibility_after) ||
        !code(t,n,md5,base,0x6e,0xc804,s.visibility_join,sizeof s.visibility_join) ||
        !code(t,n,md5,base,0x6e,0xc877,s.visibility_post,sizeof s.visibility_post) ||
        !code(t,n,md5,base,0x68,jp?0x532c:0x5331,s.index_prepare,sizeof s.index_prepare) ||
        !code(t,n,md5,base,0x68,jp?0x5334:0x5339,s.index_post,sizeof s.index_post) ||
        !code(t,n,md5,base,0x68,jp?0x5d91:0x5d93,s.visibility_bridge,sizeof s.visibility_bridge)) return false;
    uint8_t target_code[sizeof present_target_jp], target_actual[sizeof present_target_jp];
    present_target_code(target_code,jp);
    if (!code(t,n,md5,base,0x6e,0xd5c7,target_actual,sizeof target_actual) ||
        memcmp(target_code,target_actual,sizeof target_actual)) return false;
    uint8_t position_code[sizeof present_position_jp], position_actual[sizeof present_position_jp];
    present_position_code(position_code,jp);
    const uint8_t bit_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
    uint8_t bit_actual[sizeof bit_code];
    if (!code(t,n,md5,base,0x6e,0xd621,position_actual,sizeof position_actual) ||
        memcmp(position_code,position_actual,sizeof position_actual) ||
        !code(t,n,md5,base,0x68,jp?0x5ba3u:0x5ba5u,bit_actual,sizeof bit_actual) ||
        memcmp(bit_code,bit_actual,sizeof bit_actual)) return false;
    const uint8_t mapper_code[]={0x86,0x09,0x60};
    uint8_t mapper_actual[sizeof mapper_code];
    if (!code(t,n,md5,base,0x68,jp?0x5de3u:0x5de5u,mapper_actual,sizeof mapper_actual) ||
        memcmp(mapper_code,mapper_actual,sizeof mapper_actual)) return false;
    uint8_t display_code[sizeof nested_display_jp], display_actual[sizeof nested_display_jp];
    nested_display_code(display_code,jp);
    if (!code(t,n,md5,base,0x6e,0xd647,display_actual,sizeof display_actual) ||
        memcmp(display_code,display_actual,sizeof display_actual)) return false;
    uint8_t nested_code[sizeof nested_present_jp], nested_actual[sizeof nested_present_jp];
    nested_present_code(nested_code,jp);
    if (!code(t,n,md5,base,0x69,0xc14a,nested_actual,sizeof nested_actual) ||
        memcmp(nested_code,nested_actual,sizeof nested_actual)) return false;
    uint8_t expected[]={0xda,0x20,0,0x45,0x70,0xf5,0xfa,0x86,0x3e,0xa9,0xff,
        0x85,0x29,0x20,0,0,0x20,0,0x45,0,0,0x20,0,0x45,0x7f,0xf5,
        0x20,0,0x45,0xcd,0x41,0x60};
    expected[2]=expected[17]=expected[22]=expected[27]=(uint8_t)s.wrapper_pc;
    expected[14]=(uint8_t)s.palette_pc; expected[15]=0x4f;
    expected[19]=jp?0xfc:0xae; expected[20]=jp?0xbb:0xbd;
    uint8_t startup_child[26]={
        0xa9,0xff,0x8d,0,0x2d,0xa9,0xff,0x8d,0,0x2d,
        0xa9,0xff,0x8d,0,0x2d,0xa9,0xff,0x8d,0,0x2d,
        0xa9,0x01,0x8d,0,0x2d,0x60};
    for (unsigned i=0;i<5;i++) startup_child[3u+5u*i]=(uint8_t)((jp?0xf3u:0xf4u)+i);
    if (memcmp(s.startup_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x99,0xdd},5) ||
        memcmp(s.startup_child,startup_child,sizeof startup_child)) return false;
    static const uint8_t first[]={0x82,0xa5,0x61,0xf0,0x09,0xda,0x8a,0x20,
        0x53,0xce,0xfa,0xe8,0x80,0xf3,0x60};
    if (s.visibility_adj[11]!=0x20 || s.visibility_adj[12]!=(jp?0xdd:0xe3) ||
        s.visibility_adj[13]!=0x45 || s.visibility_adj[14]!=0x2b ||
        memcmp(s.visibility,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x16,0x86,0xba,0x64,0xbb},8) ||
        s.visibility[0x2e]!=0x20 || s.visibility_next[0]!=0xff ||
        s.sample_prepare[0]!=0x44 || s.sample_prepare[11]!=0x60 || s.find_slot[0]!=0xda || s.find_slot[31]!=0x60 ||
        s.nested[0]!=0x20 || s.nested[1]!=(jp?0x3a:0x40) ||
        s.nested[2]!=0x45 || memcmp(s.nested+3,(const uint8_t[]){0x18,0x73,0x36,0x20,0xba,0x20,0x02,0x00,0x44,0x1d},10) ||
        s.nested[0x2a]!=0x86 || s.nested[0x35]!=0x64 ||
        memcmp(s.index_child,(const uint8_t[]){0x48,0xda,0x20,jp?0x42:0x47,
            0x51,0xfa,0x7a,0xb1,0x3a,0x60},sizeof s.index_child) ||
        memcmp(s.clip_dispatch,(const uint8_t[]){0xa5,0x29,0x85,0xb0,0x85,0xaf,
          0xa5,0xaf,0xc5,0x3e,0xd0,0x05,0xff,0xb6,0x02,0xe6,0xaa,0xa5,0xba,
          0xc9,0xff,0xd0,0x04,0xa5,0xbb,0xc9,0xff,0xd0,0x1c,0x73,0xb4,0x20,
          0x40,0x20,0x02,0x00},sizeof s.clip_dispatch) ||
        memcmp(s.main,expected,sizeof expected) || memcmp(s.first,first,sizeof first) ||
        s.sprite[0]!=0x20 || s.sprite[1]!=(jp?0x3a:0x40) || s.sprite[2]!=0x45 ||
        s.sprite[3]!=4 || memcmp(s.sprite+4,(const uint8_t[]){0x86,0xbb,0x84,0xba,0xc2,0x5a,0x20},7) ||
        s.sprite[60]!=0x60 || s.draw[0]!=0x82 || s.draw[6]!=0xd4 || s.draw[0x55]!=0x60 ||
        s.route[0]!=0x44 || s.route[1]!=0xca || s.route[5]!=0x60 ||
        s.route_inner[0]!=0xda || s.route_inner[41]!=0x60 ||
        s.upload[0]!=0xa9 || s.upload[2]!=0x20 || s.upload[0x4a]!=0x60 ||
        s.writer[0]!=0x5a || s.writer[2]!=0x3a || s.writer[0x34]!=0x60 ||
        s.palette[0]!=0xe4 || s.palette[1]!=0x29 || s.palette[2]!=0xf0 ||
        s.palette[3]!=0x34 || s.palette[6]!=0x20 ||
        s.palette[7]!=(uint8_t)s.mapper_pc || s.palette[8]!=0x44 ||
        s.palette[0x22]!=0x20 || s.palette[0x38]!=0x60 ||
        s.palette[0x39]!=0x29 || s.palette[0x43]!=0x60 ||
        memcmp(s.mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60},10) ||
        s.wrapper[0]!=0x85 || s.wrapper[0x42]!=0x20 ||
        s.wrapper[0x45]!=0x85 || s.wrapper[0x4a]!=0xa5 ||
        s.main[0x1a]!=0x20) return false;
    const uint8_t select_code[]={0xc9,0x40,0xd0,0x0e,0xa5,0xab,0xd0,0x0a,
        0x8a,0x29,0x08,0xf0,0x05,0x8a,0x29,0x01,0xf0,0x03,0x4c,0xe3,0xc3};
    const uint8_t classify_code[]={0xc9,0x60,0xd0,0x12}, exit_code[]={0x4c,0x46,0xc4};
    uint8_t select_actual[sizeof select_code], classify_actual[sizeof classify_code],
        exit_actual[sizeof exit_code];
    if (!code(t,n,md5,base,0x6e,0xc332,select_actual,sizeof select_actual) ||
        memcmp(select_actual,select_code,sizeof select_code) ||
        !code(t,n,md5,base,0x6e,0xc3e3,classify_actual,sizeof classify_actual) ||
        memcmp(classify_actual,classify_code,sizeof classify_code) ||
        !code(t,n,md5,base,0x6e,0xc3f9,exit_actual,sizeof exit_actual) ||
        memcmp(exit_actual,exit_code,sizeof exit_code)) return false;
    uint8_t pointer_actual[42], post_actual[13], pointer_expected[42];
    visibility_pointer_code(pointer_expected,jp);
    const uint8_t post_expected[]={0xa8,0x20,jp?0x91:0x93,0x5d,
        0xa0,0x09,0xb1,0xbc,0x29,0x0c,0x4a,0x4a,0x60};
    if (!code(t,n,md5,base,0x6d,0xc9c5,pointer_actual,sizeof pointer_actual) ||
        memcmp(pointer_actual,pointer_expected,sizeof pointer_actual) ||
        !code(t,n,md5,base,0x68,jp?0x5334:0x5339,post_actual,sizeof post_actual) ||
        memcmp(post_actual,post_expected,sizeof post_actual)) return false;
    /* Final inline descriptor and RTS are read separately below. */
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool match(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for(size_t i=0;i<n;++i) {
        uint8_t v;
        if(!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
/* The far wrapper patches the JSR operand before each call. */
static bool match_wrapper(TheronV1SceneColdMappedBus *b,const TheronV1NativeMainInitSource *s)
{
    for (unsigned i=0;i<sizeof s->wrapper;i++) {
        uint8_t v;
        if (i==0x43u || i==0x44u) continue;
        if (!rd(b,(uint16_t)(s->wrapper_pc+i),&v) || v!=s->wrapper[i]) return false;
    }
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if(!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if(!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); return true;
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x20d4,&lo) && rd(b,0x20d5,&hi) &&
        rd(b,(uint16_t)(((unsigned)hi<<8|lo)+y),v);
}
/* $6D:$C9C5 is reached through the visibility bridge, with its own
 * far frame above the index caller. The two mapper calls in the general
 * $C9BD routine surround this body. Here the first has already run. */
bool theron_v1_native_main_visibility_step(const TheronV1NativeMainInitSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6du || b->mpr[7]!=0) return false;
    bool jp=s->wrapper_pc==0x45ddu;
    uint16_t map=jp?0x44e7u:0x44edu;
    unsigned off=(uint16_t)(cpu->pc-0xc9bdu), mo=(uint16_t)(cpu->pc-map);
    bool mapper=mo<sizeof s->mapper;
    unsigned depth=0;
    uint8_t pointer[42];
    visibility_pointer_code(pointer,jp);
    if (!match(b,0xc9c5,pointer,sizeof pointer)) return false;
    if (mapper) {
        if (!match(b,map,s->mapper,sizeof s->mapper)) return false;
        switch(mo) {
        case 0: case 9: depth=2; break;
        case 1: case 8: depth=3; break;
        case 2: case 3: case 5: case 7: depth=4; break;
        default: return false;
        }
    } else {
        static const uint8_t length[50]={[8]=2,[10]=1,[11]=1,[12]=2,[14]=1,
            [15]=1,[16]=2,[18]=2,[20]=2,[22]=2,[24]=2,[26]=1,[27]=1,
            [28]=2,[30]=1,[31]=2,[33]=1,[34]=2,[36]=2,[38]=2,[40]=2,
            [42]=2,[44]=2,[46]=3,[49]=1};
        if (off>=sizeof length || !length[off]) return false;
        depth=(off>=15u && off<=26u)?1u:0u;
    }
    uint8_t lo,hi,v;
    uint8_t sp=cpu->sp;
    const uint16_t raw[]={jp?0x4621u:0x4627u,jp?0x5d95u:0x5d97u,
        jp?0x5337u:0x533cu,0xc230u};
    const unsigned pos[]={1,4,6,8};
    for (unsigned i=0;i<4;i++) {
        unsigned d=depth+pos[i];
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+d)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+d+1u)),&hi) ||
            (uint16_t)(lo|((unsigned)hi<<8))!=raw[i]) return false;
    }
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+3u)),&v) || v!=0x6eu)
        return false;
    if (mapper) {
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth-1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth)),&hi) ||
            (uint16_t)(lo|((unsigned)hi<<8))!=0xc9edu) return false;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    if (mapper) switch(mo) {
    case 0: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if (!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if (!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
    case 9: if (!rts(b,&c)) return false; n=7; break;
    default: return false;
    } else switch(off) {
    case 8: if (!wr(b,0x208a,0)) return false; c.pc+=2; n=4; break;
    case 10: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 11: case 27: case 30:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 12: case 28: case 31: {
        if (!rd(b,0x208a,&v)) return false;
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry);
        if (!wr(b,0x208a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 14: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 15: case 33: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 16: adc(&c,0xff); c.pc+=2; n=2; break;
    case 18: if (!wr(b,0x20bc,c.a)) return false; c.pc+=2; n=4; break;
    case 20: c.a=0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    case 22: case 40:
        if (!rd(b,0x208a,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 24: case 42:
        if (!wr(b,0x20bd,c.a)) return false;
        c.pc+=2; n=4; break;
    case 26: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 34: if (!rd(b,0x20bc,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 36: if (!wr(b,0x20bc,c.a)) return false;
        c.pc+=2; n=4; break;
    case 38: if (!rd(b,0x20bd,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 44: c.a=0x0e; nz(&c,c.a); c.pc+=2; n=2; break;
    case 46: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=map; n=7; break;
    }
    case 49: if (!rts(b,&c)) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

TheronV1NativeMainInitResult theron_v1_native_main_init_step(
    const TheronV1NativeMainInitSource *s,TheronV1NativeMainInit *state,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
#define NEED(x) do { if(!(x)) return THERON_MAIN_INIT_INVALID; } while(0)
    NEED(s && s->tag==TAG && state && b && b->bound && cpu && cycles &&
        !(cpu->p&0x28u) && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && b->mpr[7]==0);
    TheronV1ColdCpu c=*cpu;
    TheronV1NativeMainInit f=*state;
    unsigned n=0;
    uint8_t v,lo,hi;
    TheronV1NativeMainInitResult result=THERON_MAIN_INIT_STEP;
    if ((c.pc>=0xc877u && c.pc<0xc8ecu) ||
        (c.pc>=(s->wrapper_pc==0x45ddu?0x532cu:0x5331u) &&
         c.pc<=(s->wrapper_pc==0x45ddu?0x5331u:0x5336u)) ||
        (c.pc>=0x5d91u && c.pc<=0x5d98u)) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t index=(uint16_t)(jp?0x532cu:0x5331u);
        uint16_t bridge=(uint16_t)(jp?0x5d91u:0x5d93u);
        bool idx=c.pc>=index && c.pc<index+sizeof s->index_prepare;
        bool br=c.pc>=bridge && c.pc<bridge+sizeof s->visibility_bridge;
        NEED(idx || br || (c.pc>=0xc877u && c.pc<0xc8ecu));
        uint16_t base=idx ? index : br ? bridge : 0xc877u;
        const uint8_t *src=idx ? s->index_prepare : br ? s->visibility_bridge : s->visibility_post;
        size_t len=idx ? sizeof s->index_prepare : br ? sizeof s->visibility_bridge : sizeof s->visibility_post;
        NEED(f.active && b->mpr[6]==0x6eu && match(b,base,src,len));
        unsigned off=c.pc-base;
        uint8_t op=src[off], arg=off+1u<len ? src[off+1u] : 0;
        uint16_t addr=off+2u<len ? (uint16_t)(arg|((unsigned)src[off+2u]<<8)) : 0;
        if(idx) {
            switch(off) {
            case 0: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
            case 2: NEED(call(b,&c,jp?0x51c5u:0x51cau));
                f.external_resume_pc=(uint16_t)(index+5u); n=7;
                result=THERON_MAIN_INIT_FAR_CHILD; break;
            case 5: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else if(br) {
            switch(off) {
            case 0:
                NEED(!f.inner); f.inner=true; f.inner_saved_mpr=b->mpr[6];
                NEED(call(b,&c,s->wrapper_pc)); n=7;
                f.external_resume_pc=(uint16_t)(bridge+5u); result=THERON_MAIN_INIT_FAR_CHILD; break;
            case 5: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(c.pc) {
            case 0xc877: case 0xc879: case 0xc87b: case 0xc87e: case 0xc87f:
            case 0xc882: case 0xc884: case 0xc886: case 0xc888: case 0xc88a:
            case 0xc88d: case 0xc88e: case 0xc890: case 0xc892: case 0xc893:
            case 0xc895: case 0xc897: case 0xc899: case 0xc89b: case 0xc89d:
            case 0xc89f: case 0xc8a1: case 0xc8a3: case 0xc8a8: case 0xc8aa:
            case 0xc8b1: case 0xc8b6: case 0xc8b9: case 0xc8bb: case 0xc8bd:
            case 0xc8bf: case 0xc8c0: case 0xc8c7: case 0xc8ca: case 0xc8cc:
            case 0xc8ce: case 0xc8d0: case 0xc8d2: case 0xc8d4: case 0xc8d5:
            case 0xc8d7: case 0xc8d9: case 0xc8db: case 0xc8dd: case 0xc8e4:
            case 0xc8e6: case 0xc8e9: case 0xc8eb: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
            switch(op) {
            case 0xc9: {
                c.p=(uint8_t)((c.p&~1u)|(c.a>=arg)); nz(&c,(uint8_t)(c.a-arg));
                c.pc+=2; n=2; break;
            }
            case 0xf0: case 0xd0: case 0x80: {
                bool take=op==0x80 || (op==0xf0 ? !!(c.p&2u) : !(c.p&2u));
                c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
            }
            case 0x20: {
                uint16_t target=c.pc==0xc87bu ? index : c.pc==0xc87fu ? bridge :
                    c.pc==0xc88au ? (jp?0x5104u:0x5109u) :
                    c.pc==0xc8c7u ? (jp?0x5179u:0x517eu) : s->wrapper_pc;
                NEED(addr==target);
                if(target==s->wrapper_pc) {
                    NEED(!f.inner); f.inner=true; f.inner_saved_mpr=b->mpr[6];
                }
                NEED(call(b,&c,target)); n=7; result=THERON_MAIN_INIT_FAR_CHILD;
                f.external_resume_pc=target==s->wrapper_pc ?
                    (off==0x2cu ? 0xc8a8u : 0xc8b6u) :
                    (uint16_t)(base+off+3u);
                break;
            }
            case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
            case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
            case 0xa0: c.y=arg; nz(&c,c.y); c.pc+=2; n=2; break;
            case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; n=2; break;
            case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0xa5: case 0xa6: case 0xa4:
                NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
                if(op==0xa5) c.a=v; else if(op==0xa6) c.x=v; else c.y=v;
                nz(&c,v); c.pc+=2; n=4; break;
            case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
            case 0x84: NEED(wr(b,(uint16_t)(0x2000u|arg),c.y)); c.pc+=2; n=4; break;
            case 0xb1: {
                uint8_t l,h;
                NEED(rd(b,(uint16_t)(0x2000u|arg),&l) &&
                    rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+1u)),&h) &&
                    rd(b,(uint16_t)((l|((unsigned)h<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; break;
            }
            case 0xb5:
                NEED(rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+c.x)),&c.a));
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
            case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
            case 0x64: NEED(wr(b,(uint16_t)(0x2000u|arg),0)); c.pc+=2; n=4; break;
            case 0x73: {
                NEED(off+7u<=len);
                uint16_t dst=(uint16_t)(src[off+3u]|((unsigned)src[off+4u]<<8));
                unsigned count=src[off+5u]|((unsigned)src[off+6u]<<8);
                NEED(count==2u || count==4u);
                NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
                for(unsigned i=0;i<count;i++) {
                    NEED(rd(b,(uint16_t)(addr+i),&v)); NEED(wr(b,(uint16_t)(dst+i),v));
                }
                NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
                c.pc+=7; n=17+6*count; break;
            }
            case 0x8d: NEED(wr(b,addr,c.a)); c.pc+=3; n=5; break;
            case 0xad: NEED(rd(b,addr,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
            case 0x4c: c.pc=addr; n=4; break;
            case 0x60: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if ((c.pc>=0xc7bfu && c.pc<0xc7d4u) ||
        (c.pc>=0xc804u && c.pc<0xc877u)) {
        bool join=c.pc>=0xc804u;
        uint16_t base=join ? 0xc804u : 0xc7bfu;
        const uint8_t *src=join ? s->visibility_join : s->visibility_after;
        size_t len=join ? sizeof s->visibility_join : sizeof s->visibility_after;
        NEED(f.active && b->mpr[6]==0x6eu && match(b,base,src,len));
        unsigned off=c.pc-base;
        uint8_t op=src[off], arg=off+1u<len ? src[off+1u] : 0;
        uint16_t addr=off+2u<len ? (uint16_t)(arg|((unsigned)src[off+2u]<<8)) : 0;
        switch(c.pc) {
        case 0xc7bf: case 0xc7c0: case 0xc7c2: case 0xc7c4: case 0xc7c5:
        case 0xc7c6: case 0xc7c8: case 0xc7c9: case 0xc7cb: case 0xc7cd:
        case 0xc7cf: case 0xc7d1: case 0xc7d3:
        case 0xc804: case 0xc806: case 0xc807: case 0xc809: case 0xc80b:
        case 0xc812: case 0xc814: case 0xc815: case 0xc816: case 0xc818:
        case 0xc819: case 0xc81b: case 0xc81e: case 0xc820: case 0xc822:
        case 0xc824: case 0xc825: case 0xc826: case 0xc828: case 0xc829:
        case 0xc82b: case 0xc82e: case 0xc830: case 0xc832: case 0xc834:
        case 0xc836: case 0xc838: case 0xc839: case 0xc83a: case 0xc83c:
        case 0xc83d: case 0xc840: case 0xc842: case 0xc844: case 0xc846:
        case 0xc848: case 0xc849: case 0xc84a: case 0xc84c: case 0xc84d:
        case 0xc850: case 0xc852: case 0xc854: case 0xc856: case 0xc858:
        case 0xc85a: case 0xc85c: case 0xc85e: case 0xc861: case 0xc863:
        case 0xc865: case 0xc867: case 0xc869: case 0xc86b: case 0xc86d:
        case 0xc874: break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        switch(op) {
        case 0xfa: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xf0: case 0xd0: case 0x90: case 0xb0: {
            bool take=op==0xf0 ? !!(c.p&2u) : op==0xd0 ? !(c.p&2u) :
                op==0x90 ? !(c.p&1u) : !!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa5: case 0xa6: case 0xa4:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            if(op==0xa5) c.a=v; else if(op==0xa6) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0xb5:
            NEED(rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+c.x)),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x95:
            NEED(wr(b,(uint16_t)(0x2000u|(uint8_t)(arg+c.x)),c.a));
            c.pc+=2; n=4; break;
        case 0xb9: NEED(rd(b,(uint16_t)(addr+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x99: NEED(wr(b,(uint16_t)(addr+c.y),c.a)); c.pc+=3; n=5; break;
        case 0xe6: NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); ++v;
            NEED(wr(b,(uint16_t)(0x2000u|arg),v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xe0: case 0xc9: {
            uint8_t q=op==0xe0 ? c.x : c.a;
            c.p=(uint8_t)((c.p&~1u)|(q>=arg)); nz(&c,(uint8_t)(q-arg));
            c.pc+=2; n=2; break;
        }
        case 0x73: case 0xf3: {
            NEED(off+7u<=len);
            unsigned count=src[off+5u]|((unsigned)src[off+6u]<<8);
            uint16_t dst=(uint16_t)(src[off+3u]|((unsigned)src[off+4u]<<8));
            NEED((op==0x73 && count==2u) || (op==0xf3 && count==4u));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<count;i++) {
                NEED(rd(b,(uint16_t)(addr+(op==0xf3 ? (i&1u) : i)),&v));
                NEED(wr(b,(uint16_t)(dst+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=17+6*count; break;
        }
        case 0x20: {
            uint16_t target=c.pc==0xc85eu ? (uint16_t)(s->wrapper_pc==0x45ddu?0x5034u:0x5039u) :
                c.pc==0xc874u ? (uint16_t)(s->wrapper_pc==0x45ddu?0x510cu:0x5111u) : 0;
            NEED(target && addr==target);
            NEED(call(b,&c,target)); f.external_resume_pc=target==0x5034u || target==0x5039u ? 0xc861u : 0xc877u;
            n=7; result=THERON_MAIN_INIT_FAR_CHILD; break;
        }
        case 0x60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else
    if ((c.pc>=0xc7a6u && c.pc<0xc7bdu) || (c.pc>=0xc7f4u && c.pc<0xc802u)) {
        bool adj=c.pc>=0xc7f4u;
        uint16_t base=adj ? 0xc7f4u : 0xc7a6u;
        const uint8_t *src=adj ? s->visibility_adj : s->visibility_scan;
        size_t len=adj ? sizeof s->visibility_adj : sizeof s->visibility_scan;
        NEED(f.active && b->mpr[6]==0x6eu && match(b,base,src,len));
        unsigned off=c.pc-base;
        if(adj) {
            switch(off) {
            case 0:
                NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
                for(unsigned i=0;i<2;i++) {
                    NEED(rd(b,(uint16_t)(0x20b6u+i),&v));
                    NEED(wr(b,(uint16_t)(0x2045u+i),v));
                }
                NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
                c.pc+=7; n=29; break;
            case 7: case 9:
                NEED(rd(b,(uint16_t)(0x2000u|src[off+1]),&v));
                if(off==7) c.x=v; else c.y=v;
                nz(&c,v); c.pc+=2; n=4; break;
            case 11: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else switch(off) {
        case 0: c.x=0; ++c.pc; n=2; break;
        case 1: NEED(wr(b,0x20ac,0)); c.pc+=2; n=4; break;
        case 3: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 4: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 6: adc(&c,src[off+1]); c.pc+=2; n=2; break;
        case 8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 9: case 14: {
            uint8_t lo,hi;
            NEED(rd(b,0x205d,&lo) && rd(b,0x205e,&hi) &&
                rd(b,(uint16_t)(((unsigned)hi<<8|lo)+c.y),&v));
            if(off==9) c.a=v; else c.a|=v;
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 11: NEED(rd(b,0x20ac,&v)); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        case 13: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 16: NEED(wr(b,0x20ac,c.a)); c.pc+=2; n=4; break;
        case 18: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 19: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 20: break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        /* The two source JSRs use inline descriptors. Preserve the outer
         * wrapper's saved bank while the inner wrapper runs. */
        if((!adj && off==20u) || (adj && off==11u)) {
            NEED(!f.inner); f.inner=true; f.inner_saved_mpr=b->mpr[6];
            uint16_t resume=adj ? 0xc804u : 0xc7bfu;
            NEED(call(b,&c,s->wrapper_pc));
            f.external_resume_pc=resume; n=7; result=THERON_MAIN_INIT_FAR_CHILD;
        }
    } else if (c.pc>=0xc7d4u && c.pc<0xc7f4u) {
        NEED(f.active && b->mpr[6]==0x6eu &&
            match(b,0xc7d4,s->visibility_next,sizeof s->visibility_next));
        unsigned off=c.pc-0xc7d4u;
        uint8_t op=s->visibility_next[off];
        uint8_t arg=off+1u<sizeof s->visibility_next?s->visibility_next[off+1u]:0;
        switch(op) {
        case 0xff: {
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            int8_t rel=(int8_t)s->visibility_next[off+2u];
            bool take=!!(v&0x80u);
            c.pc=(uint16_t)(c.pc+3u+(take?rel:0)); n=take?8:6; break;
        }
        case 0xa5:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0x38: c.p|=1u; ++c.pc; n=2; break;
        case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xe5: case 0x65:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            adc(&c,op==0xe5?(uint8_t)~v:v); c.pc+=2; n=4; break;
        case 0x10: case 0xd0: {
            bool take=op==0x10 ? !(c.p&0x80u) : !(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0x49: c.a^=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc9:
            c.p=(uint8_t)((c.p&~1u)|(c.a>=arg)); nz(&c,(uint8_t)(c.a-arg));
            c.pc+=2; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        /* The adjacent path is still owned by the caller. */
        /* $C852 is owned by the visibility continuation. */
    } else if(c.pc>=0x5136u && c.pc<=0x5146u && b->mpr[2]==0x68u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t base=(uint16_t)(jp?0x5136u:0x513bu);
        NEED(f.active && b->mpr[6]==0x6eu && c.pc>=base &&
            match(b,base,s->sample_prepare,sizeof s->sample_prepare));
        unsigned off=c.pc-base;
        switch(off) {
        case 0: {
            uint16_t ret=(uint16_t)(base+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(jp?0x5142u:0x5147u);
            f.external_resume_pc=(uint16_t)(base+2u);
            n=8; result=THERON_MAIN_INIT_FAR_CHILD; break;
        }
        case 2: NEED(wr(b,0x205fu,c.a)); c.pc+=2; n=4; break;
        case 4:
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<2;i++) {
                NEED(rd(b,(uint16_t)(0x203au+i),&v));
                NEED(wr(b,(uint16_t)(0x205du+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        case 11: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if ((c.pc>=0xc761u && c.pc<0xc7a6u) ||
        (c.pc>=0x5b40u+(s->wrapper_pc==0x45e3u?2u:0u) &&
         c.pc<0x5b60u+(s->wrapper_pc==0x45e3u?2u:0u))) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t find=(uint16_t)(jp?0x5b40u:0x5b42u);
        bool slot=c.pc>=find && c.pc<find+32u;
        NEED(f.active && b->mpr[6]==0x6eu &&
            match(b,0xc761,s->visibility,sizeof s->visibility) &&
            (!slot || match(b,find,s->find_slot,sizeof s->find_slot)));
        unsigned off=slot ? (unsigned)(c.pc-find) : (unsigned)(c.pc-0xc761u);
        if(slot) {
            switch(off) {
            case 0: case 1: case 3: case 5: case 6: case 8: case 11:
            case 13: case 15: case 18: case 21: case 23: case 24:
            case 25: case 27: case 28: case 29: case 31: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(off) {
            case 0: case 4: case 6: case 8: case 10: case 12: case 19:
            case 21: case 28: case 30: case 32: case 34: case 36: case 38:
            case 40: case 42: case 44: case 45: case 46: case 49:
            case 51: case 52: case 53: case 55: case 56: case 58: case 60:
            case 62: case 64: case 66: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
        uint8_t op=slot?s->find_slot[off]:s->visibility[off];
        uint8_t arg=slot ? (off+1u<sizeof s->find_slot?s->find_slot[off+1u]:0) :
            (off+1u<sizeof s->visibility?s->visibility[off+1u]:0);
        uint16_t addr=slot ? (off+2u<sizeof s->find_slot ? (uint16_t)(arg|((unsigned)s->find_slot[off+2u]<<8)) : 0) :
            (off+2u<sizeof s->visibility ? (uint16_t)(arg|((unsigned)s->visibility[off+2u]<<8)) : 0);
        if (!slot && off==0) {
            NEED(call(b,&c,jp?0x453a:0x4540)); n=7;
            f.external_resume_pc=0xc765; result=THERON_MAIN_INIT_FAR_CHILD;
        } else if (!slot && off==3) return THERON_MAIN_INIT_INVALID;
        else switch(op) {
        case 0x86: case 0x84: case 0x64:
            NEED(wr(b,(uint16_t)(0x2000u|arg),op==0x86?c.x:op==0x84?c.y:0));
            c.pc+=2; n=4; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0xa5: case 0xa6:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            if(op==0xa5) c.a=v; else c.x=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x82: c.x=0; ++c.pc; n=2; break;
        case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xda: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xfa: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc9: case 0xc5: case 0xe0:
            if(op==0xc5) NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); else v=arg;
            {uint8_t q=op==0xe0?c.x:c.a;
             c.p=(uint8_t)((c.p&~1u)|(q>=v)); nz(&c,(uint8_t)(q-v));}
            c.pc+=2; n=op==0xc5?4:2; break;
        case 0x80: case 0x90: case 0xd0: case 0xf0: case 0x30: case 0x10: {
            bool take=op==0x80 || (op==0x90 && !(c.p&1u)) ||
                (op==0xd0 && !(c.p&2u)) || (op==0xf0 && (c.p&2u)) ||
                (op==0x30 && (c.p&0x80u)) || (op==0x10 && !(c.p&0x80u));
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0xbd: case 0x1d:
            NEED(rd(b,(uint16_t)(addr+c.x),&v));
            if(op==0xbd) c.a=v; else c.a|=v;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x73: case 0xf3: {
            uint8_t q[7]; NEED(match(b,c.pc,slot?s->find_slot+off:s->visibility+off,7));
            const uint8_t *p=slot?s->find_slot+off:s->visibility+off;
            uint16_t dst=(uint16_t)(p[3]|((unsigned)p[4]<<8));
            unsigned len=p[5]|((unsigned)p[6]<<8);
            NEED((op==0x73 && len==2u) || (op==0xf3 && len==4u));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<len;i++) {
                NEED(rd(b,(uint16_t)(addr+(op==0xf3?(i&1u):i)),&v));
                NEED(wr(b,(uint16_t)(dst+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            (void)q; c.pc+=7; n=17+6*len; break;
        }
        case 0x20:
            if(c.pc==0xc7a3u) addr=(uint16_t)(jp?0x5136u:0x513bu);
            NEED(call(b,&c,addr)); n=7;
            if(addr!=find) { f.external_resume_pc=0xc7a6u; result=THERON_MAIN_INIT_FAR_CHILD; }
            break;
        case 0x60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }

    } else if (s->wrapper_pc==0x45ddu && f.inner && f.target==0xd0eau &&
               (c.pc==0xd1e8u || c.pc==0x5e3au ||
                (c.pc>=0x5981u && c.pc<=0x59a2u) ||
                (c.pc>=0x44fbu && c.pc<=0x4504u) ||
                (c.pc>=0x5e3du && c.pc<=0x5e4fu))) {
        unsigned used=0;
        if(c.pc==0xd1e8u)
            NEED(gr_jp_selected_caller_step(b,&c,&used));
        else NEED(gr_jp_selected_wrapper_step(b,&c,&used));
        n=used;
    } else if (s->wrapper_pc==0x45ddu && f.inner && f.target==0xd0eau &&
               ((c.pc>=0xa484u && c.pc<=0xa48au) ||
                (c.pc>=0xa421u && c.pc<=0xa47cu) ||
                (c.pc>=0xa407u && c.pc<=0xa414u))) {
        unsigned used=0;
        NEED(gr_jp_selected_tile_step(b,&c,&used)); n=used;
    } else if (s->wrapper_pc==0x45ddu && f.inner && f.target==0xd0eau &&
               c.pc==0x5e52u && c.sp==0xddu &&
               gr_jp_selected_extra_frame(b)) {
        NEED(call(b,&c,0xa48cu)); n=7;
        f.external_resume_pc=0x5e55u; result=THERON_MAIN_INIT_FAR_CHILD;
    } else if (f.inner && f.target==0xd0eau &&
               ((c.pc>=0xd0eau && c.pc<=0xd13eu) ||
                (c.pc>=(s->wrapper_pc==0x45ddu?0x5a74u:0x5a76u) &&
                 c.pc<=(s->wrapper_pc==0x45ddu?0x5abcu:0x5abeu)))) {
        unsigned used=0;
        NEED(theron_v1_native_selected_display_step(b,&c,&used,s->wrapper_pc==0x45ddu));
        n=used;
    } else if (f.target==0xd5c7u && c.pc>=0xd647u && c.pc<=0xd665u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint8_t bytes[sizeof nested_display_jp];
        nested_display_code(bytes,jp);
        NEED(f.active && !f.inner && b->mpr[6]==0x6eu &&
             match(b,0xd647,bytes,sizeof bytes));
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
        for(unsigned j=0;j<sizeof frame;j++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+j+1u)),&v) && v==frame[j]);
        switch(c.pc) {
        case 0xd647: NEED(wr(b,0xd668,c.x)); c.pc+=3; n=5; break;
        case 0xd64a: NEED(wr(b,0xd669,c.y)); c.pc+=3; n=5; break;
        case 0xd64d: NEED(rd(b,0x20b8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd64f: NEED(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
        case 0xd651: NEED(wr(b,0x208b,0)); c.pc+=2; n=4; break;
        case 0xd653:
            NEED(call(b,&c,s->wrapper_pc)); f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7; break;
        case 0xd658: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd659: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd65a: adc(&c,0xf3); c.pc+=2; n=2; break;
        case 0xd65c: NEED(wr(b,0xd66a,c.a)); c.pc+=3; n=5; break;
        case 0xd65f: c.a=0; /* CLA preserves flags */ ++c.pc; n=2; break;
        case 0xd660: adc(&c,0x27); c.pc+=2; n=2; break;
        case 0xd662: NEED(wr(b,0xd66b,c.a)); c.pc+=3; n=5; break;
        case 0xd665:
            NEED(call(b,&c,jp?0x5e3au:0x5e60u)); n=7;
            f.external_resume_pc=jp?0x5e3au:0x5e60u;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if (f.inner && f.target==0xc14au && b->mpr[6]==0x69u &&
               c.pc>=0xc14au && c.pc<=0xc187u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint8_t bytes[sizeof nested_present_jp];
        nested_present_code(bytes,jp);
        NEED(f.active && match(b,0xc14a,bytes,sizeof bytes));
        unsigned depth=c.pc==0xc14au?0u:2u;
        uint8_t frame[15]={jp?0x21:0x27,0x46,0x6e,0x46,0xd6,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
        /* The inner far call saves the outer bank and its adjusted
         *  return. The inline copier adds the reverse frame. */
        if (depth) NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
            (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x4577u:0x457du));
        for (unsigned j=0;j<12;j++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+j+1u)),&v) && v==frame[j]);
        switch(c.pc) {
        case 0xc14a:
            NEED(call(b,&c,jp?0x453au:0x4540u)); n=7;
            f.external_resume_pc=0xc14eu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xc14e: NEED(wr(b,0x20bb,c.x)); c.pc+=2; n=4; break;
        case 0xc150: c.y=0x15; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc152: case 0xc158: {
            uint8_t q=bytes[c.pc-0xc14au+1u];
            c.p=(uint8_t)((c.p&~1u)|(c.a>=q)); nz(&c,(uint8_t)(c.a-q));
            c.pc+=2; n=2; break;
        }
        case 0xc154: case 0xc15a:
            c.pc=(uint16_t)(c.pc+2u+(!(c.p&1u)?bytes[c.pc-0xc14au+1u]:0u));
            n=!(c.p&1u)?4:2; break;
        case 0xc156: c.y=0x12; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc15c: c.y=0x0f; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc15e: NEED(wr(b,0x20ba,c.y)); c.pc+=2; n=4; break;
        case 0xc160: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc161: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xc162: adc(&c,3); c.pc+=2; n=2; break;
        case 0xc164: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
        case 0xc166: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc168: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc169:
            NEED(rd(b,0x20db,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xc16b: c.pc+=(c.p&2u)?2u:13u; n=(c.p&2u)?2:4; break;
        case 0xc16d: case 0xc178:
            NEED(call(b,&c,0xc1dfu)); n=7;
            /* The dispatcher consumes inline data; it owns the return. */
            f.external_resume_pc=0xc1dfu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xc173: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
        case 0xc174: c.y=0x0c; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc176: c.pc=0xc185; n=4; break;
        case 0xc17e: c.x=0; ++c.pc; n=2; break;
        case 0xc17f: case 0xc181:
            NEED(rd(b,0x20ba,&v)); --v; NEED(wr(b,0x20ba,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xc183: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc185: NEED(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc187: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=0xc1dfu && c.pc<=0xc1fau) {
        /* $C1DF is reached in bank $6E here. Bank $69 uses the
         * same logical address for a different far gateway. */
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            match(b,0xc1df,s->clip_dispatch,sizeof s->clip_dispatch));
        unsigned off=c.pc-0xc1dfu;
        uint8_t op=s->clip_dispatch[off];
        uint8_t arg=s->clip_dispatch[off+1u];
        switch(c.pc) {
        case 0xc1df: case 0xc1e5: case 0xc1f0: case 0xc1f6:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc1e1: case 0xc1e3:
            NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0xc1e7: case 0xc1f2: case 0xc1f8:
            if(op==0xc5) NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); else v=arg;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=op==0xc5 ? 4 : 2; break;
        case 0xc1e9: case 0xc1f4: case 0xc1fa: {
            bool take=!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
            n=take ? 4 : 2; break;
        }
        case 0xc1eb: {
            NEED(rd(b,0x20b6u,&v)); bool take=!!(v&0x80u);
            c.pc=(uint16_t)(c.pc+3u+(take ? (int8_t)s->clip_dispatch[off+2u] : 0));
            n=take ? 8 : 6; break;
        }
        case 0xc1ee:
            NEED(rd(b,0x20aau,&v)); ++v; NEED(wr(b,0x20aau,v));
            nz(&c,v); c.pc+=2; n=6; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=(s->wrapper_pc==0x45ddu?0x51c5u:0x51cau) &&
        c.pc<(s->wrapper_pc==0x45ddu?0x51cfu:0x51d4u)) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t base=jp?0x51c5u:0x51cau;
        unsigned off=c.pc-base;
        unsigned depth=off==0u || off==7u || off==9u ? 0u : off==1u || off==6u ? 1u : 2u;
        const uint16_t raw[]={jp?0x5330u:0x5335u,jp?0x5333u:0x5338u,0xc230u};
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[2]==0x68u &&
            b->mpr[6]==0x6eu && match(b,base,s->index_child,sizeof s->index_child));
        for(unsigned j=0;j<3;j++) {
            uint8_t l,h;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u+2u*j)),&l) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u+2u*j)),&h) &&
                (uint16_t)(l|((unsigned)h<<8))==raw[j]);
        }
        switch(off) {
        case 0: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 2:
            NEED(call(b,&c,jp?0x5142u:0x5147u)); n=7;
            f.external_resume_pc=(uint16_t)(base+5u);
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 5: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 6: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 7: {
            uint8_t lo,hi;
            NEED(rd(b,0x203au,&lo) && rd(b,0x203bu,&hi) &&
                rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 9: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==(s->wrapper_pc==0x45ddu?0x5332u:0x5337u)) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        NEED(c.pc==(s->wrapper_pc==0x45ddu?0x532cu:0x5331u));
    } else if(c.pc>=(s->wrapper_pc==0x45ddu?0x5334u:0x5339u) &&
        c.pc<(s->wrapper_pc==0x45ddu?0x5341u:0x5346u)) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t base=jp?0x5334u:0x5339u;
        uint16_t bridge=jp?0x5d91u:0x5d93u;
        uint8_t post[13];
        visibility_post_code(post,jp);
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[2]==0x68u &&
            b->mpr[6]==0x6eu && match(b,base,post,sizeof post) &&
            memcmp(s->index_post,(const uint8_t[]){0xa8,0x20,jp?0x91:0x93,0x5d},4)==0);
        if(c.pc==base) {
            c.y=c.a; nz(&c,c.y); ++c.pc; n=2;
        } else if(c.pc==base+1u) {
            NEED(call(b,&c,bridge)); n=7;
            f.external_resume_pc=(uint16_t)(base+4u);
            result=THERON_MAIN_INIT_FAR_CHILD;
        } else {
            unsigned off=c.pc-base;
            NEED(off<sizeof post);
            switch(off) {
            case 4: c.y=0x09; nz(&c,c.y); c.pc+=2; n=2; break;
            case 6:
                NEED(rd(b,0x20bc,&lo) && rd(b,0x20bd,&hi) &&
                    rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; break;
            case 8: c.a&=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
            case 10: case 11:
                c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
                nz(&c,c.a); ++c.pc; n=2; break;
            case 12: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if((c.pc>=0xc332u && c.pc<=0xc346u) || c.pc==0xc3e3u ||
        c.pc==0xc3e5u || c.pc==0xc3f9u) {
        const uint8_t select[]={0xc9,0x40,0xd0,0x0e,0xa5,0xab,0xd0,0x0a,
            0x8a,0x29,0x08,0xf0,0x05,0x8a,0x29,0x01,0xf0,0x03,0x4c,0xe3,0xc3};
        const uint8_t classify[]={0xc9,0x60,0xd0,0x12};
        const uint8_t exit[]={0x4c,0x46,0xc4};
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            match(b,0xc332u,select,sizeof select) &&
            match(b,0xc3e3u,classify,sizeof classify) && match(b,0xc3f9u,exit,sizeof exit));
        switch(c.pc) {
        case 0xc332: case 0xc3e3: {
            uint8_t arg=c.pc==0xc332u?0x40u:0x60u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=arg)); nz(&c,(uint8_t)(c.a-arg));
            c.pc+=2; n=2; break;
        }
        case 0xc334: case 0xc338: case 0xc33d: case 0xc342: case 0xc3e5: {
            bool beq=c.pc==0xc33du || c.pc==0xc342u;
            bool take=beq ? !!(c.p&2u) : !(c.p&2u);
            uint8_t arg=c.pc==0xc3e5u ? 0x12u :
                select[c.pc-0xc332u+1u];
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0xc336: NEED(rd(b,0x20ab,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc33a: case 0xc33f: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc33b: case 0xc340:
            c.a&=select[c.pc-0xc332u+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc344: c.pc=0xc3e3u; n=4; break;
        case 0xc3f9: c.pc=0xc446u; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0xc446u || c.pc==0xc448u || c.pc==0xc44au ||
        c.pc==0xc48bu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[2]==0x68u &&
            b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        if(c.pc==0xc14eu) {
            /* The $C48B JSR leaves the $C48D return above the scene frame. */
            f.external_resume_pc=0xc48eu;
        }
    } else if(c.pc>=0xc242u && c.pc<=0xc256u) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
    } else if(c.pc>=0xc203u && c.pc<=0xc23fu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu);
        uint16_t pc=c.pc;
        NEED(theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        if(pc==0xc22eu || pc==0xc23fu) {
            f.external_resume_pc=(uint16_t)(pc+3u);
            result=THERON_MAIN_INIT_FAR_CHILD;
        }
    } else if(c.pc>=0xc141u && c.pc<0xc1dfu) {
        NEED(f.active && b->mpr[6]==0x6eu && match(b,0xc141,s->nested,sizeof s->nested));
        unsigned off=(unsigned)(c.pc-0xc141u);
        uint8_t op=s->nested[off];
        uint8_t arg=off+1u<sizeof s->nested ? s->nested[off+1u] : 0;
        uint16_t addr=off+2u<sizeof s->nested ?
            (uint16_t)(arg|((unsigned)s->nested[off+2u]<<8)) : 0;
        /* Only source instruction boundaries in the $C141/$C16B call tree. */
        switch(c.pc) {
        case 0xc141: case 0xc145: case 0xc14c: case 0xc14e: case 0xc14f:
        case 0xc156: case 0xc157: case 0xc16b: case 0xc16d: case 0xc16f:
        case 0xc176: case 0xc178: case 0xc17a: case 0xc17c: case 0xc17e:
        case 0xc180: case 0xc182: case 0xc184: case 0xc186: case 0xc188:
        case 0xc18a: case 0xc18c: case 0xc18e: case 0xc190: case 0xc192:
        case 0xc194: case 0xc196: case 0xc199: case 0xc19b: case 0xc19e:
        case 0xc1a0: case 0xc1a3: case 0xc1a5: case 0xc1a8: case 0xc1aa:
        case 0xc1ac: case 0xc1ae: case 0xc1b0: case 0xc1b2: case 0xc1b4:
        case 0xc1b6: case 0xc1b8: case 0xc1ba: case 0xc1bc: case 0xc1be:
        case 0xc1c0: case 0xc1c3: case 0xc1ca: case 0xc1cc: case 0xc1ce:
        case 0xc1d1: case 0xc1d3: case 0xc1d5: case 0xc1d6: case 0xc1d9:
            break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        switch(op) {
        case 0x20: case 0x44: {
            uint16_t dest=op==0x20 ? addr : (uint16_t)(c.pc+2u+(int8_t)arg);
            uint16_t ret=(uint16_t)(c.pc+(op==0x20 ? 2u : 1u));
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=dest; n=op==0x20 ? 7 : 8;
            if (dest!=0xc16bu && dest!=0xc14eu) {
                f.external_resume_pc=(uint16_t)(ret+1u);
                if (off==0) f.external_resume_pc=0xc145;
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        }
        case 0x73: {
            unsigned len=(unsigned)s->nested[off+5u]|((unsigned)s->nested[off+6u]<<8);
            NEED(len==2u);
            uint16_t dst=(uint16_t)(s->nested[off+3u]|((unsigned)s->nested[off+4u]<<8));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<len;j++) {
                NEED(rd(b,(uint16_t)(addr+j),&v));
                NEED(wr(b,(uint16_t)(dst+j),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 0x08: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 0x28: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 0x60: NEED(rts(b,&c)); n=7; break;
        case 0x64: NEED(wr(b,(uint16_t)(0x2000u|arg),0)); c.pc+=2; n=4; break;
        case 0x85: case 0x86: case 0x84:
            NEED(wr(b,(uint16_t)(0x2000u|arg),op==0x85 ? c.a : op==0x86 ? c.x : c.y));
            c.pc+=2; n=4; break;
        case 0xa5: case 0xa6: case 0xa4:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            if (op==0xa5) c.a=v; else if (op==0xa6) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc9: case 0xc5:
            if (op==0xc9) v=arg; else NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=op==0xc9 ? 2 : 4; break;
        case 0xd0: case 0xf0: {
            bool take=op==0xd0 ? !(c.p&2u) : !!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0)); n=take ? 4 : 2; break;
        }
        case 0xff: case 0x7f: {
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            bool take=op==0xff ? !!(v&0x80u) : !(v&0x80u);
            int8_t rel=(int8_t)s->nested[off+2u];
            c.pc=(uint16_t)(c.pc+3u+(take ? rel : 0)); n=take ? 8 : 6; break;
        }
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0x418au) {
        NEED(!f.active && b->mpr[6]!=0x6eu &&
            match(b,0x418a,s->startup_call,sizeof s->startup_call));
        f.active=true; f.startup=true; f.saved_mpr=b->mpr[6];
        NEED(call(b,&c,s->wrapper_pc)); n=7;
    } else if(f.startup && c.pc>=0xdd99u && c.pc<0xdd99u+sizeof s->startup_child) {
        NEED(f.active && b->mpr[6]==0x6eu &&
            match(b,0xdd99,s->startup_child,sizeof s->startup_child));
        unsigned off=c.pc-0xdd99u;
        if (off==0u || off==5u || off==10u || off==15u || off==20u) {
            c.a=s->startup_child[off+1u]; nz(&c,c.a); c.pc+=2; n=2;
        } else if (off==2u || off==7u || off==12u || off==17u || off==22u) {
            uint16_t addr=(uint16_t)(s->startup_child[off+1u]|((unsigned)s->startup_child[off+2u]<<8));
            NEED(wr(b,addr,c.a)); c.pc+=3; n=5;
        } else if (off==25u) {
            uint8_t lo,hi;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
                 lo==(uint8_t)(s->wrapper_pc+0x44u) &&
                 hi==(uint8_t)((s->wrapper_pc+0x44u)>>8) && rts(b,&c));
            n=7;
        } else return THERON_MAIN_INIT_INVALID;
    } else if(c.pc>=0x411f && c.pc<=0x413e) {
        NEED(match(b,0x411f,s->main,sizeof s->main));
        switch(c.pc-0x411f) {
        case 0: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 1: case 16: case 21: case 26:
            NEED(!f.active); f.active=true; f.saved_mpr=b->mpr[6];
            NEED(call(b,&c,s->wrapper_pc)); n=7; break;
        case 6: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 7: NEED(wr(b,0x203e,c.x)); c.pc+=2; n=4; break;
        case 9: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 11: NEED(wr(b,0x2029,c.a)); c.pc+=2; n=4; break;
        case 13: NEED(call(b,&c,s->palette_pc)); n=7; break;
        case 31: NEED(rts(b,&c)); n=7; result=THERON_MAIN_INIT_RETURN; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if((c.pc>=s->upload_pc && c.pc<s->upload_pc+sizeof s->upload) ||
              (c.pc>=s->writer_pc && c.pc<s->writer_pc+sizeof s->writer) ||
              (b->mpr[6]==0x6fu && c.pc>=s->draw_pc && c.pc<s->draw_pc+sizeof s->draw) ||
              (c.pc>=s->route_pc && c.pc<s->route_pc+sizeof s->route) ||
              (c.pc>=s->route_inner_pc && c.pc<s->route_inner_pc+sizeof s->route_inner)) {
        bool draw=c.pc>=s->draw_pc && c.pc<s->draw_pc+sizeof s->draw;
        bool route=c.pc>=s->route_pc && c.pc<s->route_pc+sizeof s->route;
        bool inner=c.pc>=s->route_inner_pc && c.pc<s->route_inner_pc+sizeof s->route_inner;
        bool writer=c.pc>=s->writer_pc && c.pc<s->writer_pc+sizeof s->writer;
        NEED(f.active && (draw ? b->mpr[6]==0x6f : (route || inner) ? b->mpr[2]==0x68 : b->mpr[6]==0x6d));
        const uint8_t *bytes=draw?s->draw:route?s->route:inner?s->route_inner:writer?s->writer:s->upload;
        uint16_t base=draw?s->draw_pc:route?s->route_pc:inner?s->route_inner_pc:writer?s->writer_pc:s->upload_pc;
        size_t length=draw?sizeof s->draw:route?sizeof s->route:inner?sizeof s->route_inner:writer?sizeof s->writer:sizeof s->upload;
        NEED(match(b,base,bytes,length));
        unsigned off=(uint16_t)(c.pc-base);
        uint8_t op=bytes[off], arg=off+1u<length?bytes[off+1]:0;
        uint16_t addr=off+2u<length?(uint16_t)(arg|((unsigned)bytes[off+2]<<8)):0;
        switch(op) {
        case 0x82: c.x=0; ++c.pc; n=2; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xa6: NEED(rd(b,(uint16_t)(0x2000u|arg),&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xbd: case 0xb9:
            NEED(rd(b,(uint16_t)(addr+(op==0xbd?c.x:c.y)),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0x9d: NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xb1: {
            uint8_t l,h;
            NEED(rd(b,(uint16_t)(0x2000u|arg),&l) &&
                rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+1u)),&h) &&
                rd(b,(uint16_t)(((unsigned)h<<8|l)+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 0x20:
            NEED(call(b,&c,addr)); n=7;
            if(addr!=s->mapper_pc && addr!=s->writer_pc && addr!=s->route_pc &&
               addr!=s->route_inner_pc && addr!=(uint16_t)(s->palette_pc+0x39u)) {
                f.external_resume_pc=c.pc; /* replaced below with source fallthrough */
                f.external_resume_pc=(uint16_t)(base+off+3u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        case 0x44: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(c.pc+2u+(int8_t)arg); n=8; break;
        }
        case 0x4c:
            NEED(draw && (addr==0xd5d4 || addr==0xd580));
            c.pc=addr; n=4; break;
        case 0x86: case 0x84:
            NEED(wr(b,(uint16_t)(0x2000u|arg),op==0x86?c.x:c.y)); c.pc+=2; n=4; break;
        case 0xa5: NEED(rd(b,(uint16_t)(0x2000u|arg),&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x42: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
        case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x2a: { uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
            c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x6a: { uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
            c.a=(uint8_t)((c.a>>1)|(carry<<7)); nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xe4: case 0xc4: case 0xc9: {
            if(op==0xc9) v=arg; else NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            uint8_t lhs=op==0xe4?c.x:op==0xc4?c.y:c.a;
            c.p=(uint8_t)((c.p&~1u)|(lhs>=v?1u:0u)); nz(&c,(uint8_t)(lhs-v));
            c.pc+=2; n=op==0xc9?2:4; break;
        }
        case 0x48: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x5a: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 0xda: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0x7a: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 0xfa: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc2: c.y=0; ++c.pc; n=2; break;
        case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x69: adc(&c,arg); c.pc+=2; n=2; break;
        case 0x65: NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xc6: NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); --v;
            NEED(wr(b,(uint16_t)(0x2000u|arg),v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xf0: case 0xd0: case 0x30: case 0x90: case 0xb0: case 0x80: {
            bool take=op==0xf0 ? (c.p&2u)!=0 : op==0xd0 ? (c.p&2u)==0 :
                op==0x30 ? (c.p&0x80u)!=0 : op==0x90 ? (c.p&1u)==0 : op==0xb0 ? (c.p&1u)!=0 : true;
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=op==0x80?4:take?4:2; break;
        }
        case 0x60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->sprite_pc && c.pc<s->sprite_pc+sizeof s->sprite) {
        NEED(f.active && b->mpr[6]==0x6f && match(b,s->sprite_pc,s->sprite,sizeof s->sprite));
        unsigned off=(uint16_t)(c.pc-s->sprite_pc);
        switch(off) {
        case 0:
            NEED(call(b,&c,(uint16_t)(s->sprite[1]|((unsigned)s->sprite[2]<<8))));
            n=7; f.external_resume_pc=(uint16_t)(s->sprite_pc+4u);
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 4: case 6:
            NEED(wr(b,(uint16_t)(0x2000u|s->sprite[off+1]),off==4?c.x:c.y));
            c.pc+=2; n=4; break;
        case 8: c.y=0; ++c.pc; n=2; break;
        case 9: case 50: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 10: case 51:
            NEED(call(b,&c,(uint16_t)(s->sprite[off+1]|((unsigned)s->sprite[off+2]<<8))));
            n=7; f.external_resume_pc=(uint16_t)(s->sprite_pc+off+3u);
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 13: case 21: case 33: case 41:
            c.y=s->sprite[off+1]; nz(&c,c.y); c.pc+=2; n=2; break;
        case 15: case 23: case 35: case 43: {
            uint8_t l,h;
            NEED(rd(b,0x20bc,&l) && rd(b,0x20bd,&h) &&
                rd(b,(uint16_t)(((unsigned)h<<8|l)+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 17: case 37: case 45: {
            NEED(rd(b,(uint16_t)(0x2000u|s->sprite[off+1]),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=4; break;
        }
        case 25: case 29:
            v=s->sprite[off+1]; c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
        case 19: case 27: case 31: case 39: case 47: case 58: {
            uint8_t op=s->sprite[off], rel=s->sprite[off+1];
            bool take=op==0xd0 ? !(c.p&2u) : op==0x90 ? !(c.p&1u) : !!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)rel:0)); n=take?4:2; break;
        }
        case 49: case 54: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 55: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 56:
            v=s->sprite[off+1]; c.p=(uint8_t)((c.p&~1u)|(c.y>=v));
            nz(&c,(uint8_t)(c.y-v)); c.pc+=2; n=2; break;
        case 60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->palette_pc && c.pc<s->palette_pc+sizeof s->palette) {
        NEED(match(b,s->palette_pc,s->palette,sizeof s->palette));
        unsigned off=(uint16_t)(c.pc-s->palette_pc);
        switch(off) {
        case 0:
            NEED(rd(b,0x2029,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 2: c.pc+=(c.p&2u)?0x36u:2u; n=(c.p&2u)?4:2; break;
        case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 6: NEED(call(b,&c,s->mapper_pc)); n=7; break;
        case 9: NEED(wr(b,0x2029,c.x)); c.pc+=2; n=4; break;
        case 11: case 16: case 24: case 29: case 41: case 49: {
            uint16_t addr=(uint16_t)(s->palette[off+1]|((unsigned)s->palette[off+2]<<8));
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 14: case 19: case 27: case 37: case 47: case 54:
            NEED(wr(b,(uint16_t)(0x2000u|s->palette[off+1]),c.a)); c.pc+=2; n=4; break;
        case 21: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 22: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 23: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 32: c.y=0x0c; nz(&c,c.y); c.pc+=2; n=2; break;
        case 34: NEED(call(b,&c,(uint16_t)(s->palette_pc+0x39u))); n=7; break;
        case 39: NEED(wr(b,0x202c,c.y)); c.pc+=2; n=4; break;
        case 44: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 45: case 52: adc(&c,s->palette[off+1]); c.pc+=2; n=2; break;
        case 56: NEED(rts(b,&c)); n=7; break;
        case 57: c.a&=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 59: c.pc+=(c.p&0x80u)?2u:8u; n=(c.p&0x80u)?2:4; break;
        case 61: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 62: c.p|=1; ++c.pc; n=2; break;
        case 63: adc(&c,(uint8_t)~0x20u); c.pc+=2; n=2; break;
        case 65: c.pc=(uint16_t)(s->palette_pc+0x39u); n=4; break;
        case 67: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->mapper_pc && c.pc<s->mapper_pc+sizeof s->mapper) {
        NEED(match(b,s->mapper_pc,s->mapper,sizeof s->mapper));
        switch(c.pc-s->mapper_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->wrapper_pc && c.pc<=s->wrapper_pc+0x4cu) {
        NEED(f.active && match_wrapper(b,s));
        unsigned off=(uint16_t)(c.pc-s->wrapper_pc);
        switch(off) {
        case 0: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 2: NEED(wr(b,0x20d9,c.y)); c.pc+=2; n=4; break;
        case 4: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 5: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 6: NEED(wr(b,0x20d4,c.a)); c.pc+=2; n=4; break;
        case 8: NEED(wr(b,0x20d5,c.y)); c.pc+=2; n=4; break;
        case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 11: adc(&c,2); c.pc+=2; n=2; break;
        case 13: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
        case 14: adc(&c,0); c.pc+=2; n=2; break;
        case 16: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 17: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 18: c.a=b->mpr[6]; nz(&c,c.a); c.pc+=2; n=4; break;
        case 20: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 21: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 23: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 25:
            NEED(wr(b,(uint16_t)(s->wrapper_pc+0x43u),c.a));
            f.target=c.a; c.pc+=3; n=5; break;
        case 28: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 29: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 31: c.a&=0x1f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 33: c.a|=0xc0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 35:
            NEED(wr(b,(uint16_t)(s->wrapper_pc+0x44u),c.a));
            f.target=(uint16_t)((f.target&0xffu)|((unsigned)c.a<<8)); c.pc+=3; n=5; break;
        case 38: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 40: case 41: case 42: case 43: case 44:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 45: c.pc+=(c.p&2u)?2u:12u; n=(c.p&2u)?2u:4u; break;
        case 47: c.a=(uint8_t)(f.target>>8); nz(&c,c.a); c.pc+=3; n=5; break;
        case 50: c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 52:
            NEED(wr(b,(uint16_t)(s->wrapper_pc+0x44u),c.a));
            f.target=(uint16_t)((f.target&255u)|((unsigned)c.a<<8)); c.pc+=3; n=5; break;
        case 55: c.pc+=7; n=4; break;
        case 57: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 58: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 60: NEED(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 62: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 64: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 66:
            NEED(rd(b,(uint16_t)(s->wrapper_pc+0x43u),&lo) &&
                 rd(b,(uint16_t)(s->wrapper_pc+0x44u),&hi) &&
                 (uint16_t)(lo|((unsigned)hi<<8))==f.target && call(b,&c,f.target)); n=7;
            if (f.startup) {
                NEED(f.target==0xdd99u && b->mpr[6]==0x6eu);
            } else if(!f.inner && f.target==0xc141u && b->mpr[6]==0x6eu) {
                /* The scene initializer owns the banked $C141 body. */
            } else if(f.inner && f.target==0xd0eau && b->mpr[6]==0x6cu) {
                /* The selected display call remains under main init. */
            } else if(f.inner && f.target==0xc14au && b->mpr[6]==0x69u) {
                /*  calls the nested bank-9 presentation target. */
            } else if(f.target!=0xd570u && f.target!=s->upload_pc && f.target!=s->draw_pc) {
                f.external_resume_pc=(uint16_t)(s->wrapper_pc+0x45u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        case 69: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 71: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 72: NEED(c.a==(f.inner ? f.inner_saved_mpr : f.saved_mpr) &&
            theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 74: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 76: NEED(rts(b,&c));
            if(f.inner && f.target==0xc14au) {
                NEED(c.pc==0xd647u && b->mpr[6]==0x6eu);
                f.inner=false; f.target=0xd5c7u;
                /* Continue with the next selected display call. */
            } else if(f.inner && f.target==0xd0eau) {
                NEED(c.pc==0xd658u && b->mpr[6]==0x6eu);
                f.inner=false; f.target=0xd5c7u;
            } else if(f.inner && f.target==0xc9c5u &&
                c.pc==(s->wrapper_pc==0x45ddu?0x5d96u:0x5d98u)) {
                NEED(b->mpr[6]==0x6eu);
                f.inner=false; f.target=0xc141u;
            } else if(f.inner) f.inner=false; else {
                f.active=false;
                if (f.startup) {
                    NEED(c.pc==0x418fu);
                    f.startup=false; result=THERON_MAIN_INIT_RETURN;
                } else if (c.pc==0x5d8au || c.pc==0x5d8cu ||
                           c.pc==0x407fu || c.pc==0x4089u) {
                    /* A direct scene-main far call has returned through
                     * the inline descriptor. The timed caller checks the
                     * saved continuation and SP before resuming main. */
                    result=THERON_MAIN_INIT_RETURN;
                }
            }
            n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(f.target==0xd5c7u && ((c.pc>=0xd621u && c.pc<=0xd644u) ||
               (c.pc>=(s->wrapper_pc==0x45ddu?0x5ba3u:0x5ba5u) &&
                c.pc<=(s->wrapper_pc==0x45ddu?0x5ba9u:0x5babu)) ||
               (c.pc>=(s->wrapper_pc==0x45ddu?0x5de3u:0x5de5u) &&
                c.pc<=(s->wrapper_pc==0x45ddu?0x5de5u:0x5de7u)))) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t bit=jp?0x5ba3u:0x5ba5u;
        uint8_t bytes[sizeof present_position_jp];
        const uint8_t bit_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
        present_position_code(bytes,jp);
        NEED(f.active && b->mpr[6]==0x6eu && match(b,0xd621,bytes,sizeof bytes) &&
             match(b,bit,bit_code,sizeof bit_code));
        uint16_t mapper=jp?0x5de3u:0x5de5u;
        const uint8_t mapper_code[]={0x86,0x09,0x60};
        NEED(match(b,mapper,mapper_code,sizeof mapper_code));
        bool bit_child=c.pc>=bit && c.pc<=bit+6u;
        bool mapper_child=c.pc>=mapper && c.pc<=mapper+2u;
        bool child=bit_child || mapper_child;
        unsigned depth=child?2u:0u;
        if (child) {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
            uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
            NEED(bit_child ? (raw==0xd62fu || raw==0xd638u) : raw==0xd63du);
        }
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x4577u:0x457du));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+3u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+4u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==s->wrapper_pc+0x44u &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+5u)),&v) && v==f.saved_mpr &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+6u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+7u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==0x407eu);
        if (mapper_child) {
            if (c.pc==mapper) {
                NEED(wr(b,0x2009,c.x)); c.pc+=2; n=4;
            } else if (c.pc==mapper+2u) {
                NEED(rts(b,&c)); n=7;
            } else return THERON_MAIN_INIT_INVALID;
        } else if (bit_child) {
            uint16_t addr=(uint16_t)((jp?0x296fu:0x2970u)+c.x);
            switch (c.pc-bit) {
            case 0: NEED(rd(b,addr,&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
            case 3: NEED(wr(b,addr,c.a)); c.pc+=3; n=5; break;
            case 6: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else switch (c.pc) {
        case 0xd621: case 0xd626:
            NEED(rd(b,c.pc==0xd621u?0x20b6u:0x20b7u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd623: case 0xd628: {
            unsigned off=c.pc-0xd621u;
            uint16_t addr=(uint16_t)(bytes[off+1u]|((unsigned)bytes[off+2u]<<8));
            NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        }
        case 0xd62b: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd62d: case 0xd636: NEED(call(b,&c,bit)); n=7; break;
        case 0xd630: NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd632: c.pc+=(c.p&2u)?7u:2u; n=(c.p&2u)?4u:2u; break;
        case 0xd634: c.a=0x20; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd639: c.x=0x6c; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd63b: NEED(call(b,&c,mapper)); n=7; break;
        case 0xd63e: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd640: NEED(rd(b,0x20b8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd642:
            NEED(!f.inner && call(b,&c,s->wrapper_pc));
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=0xd5c7u && c.pc<=0xd61eu && f.target==0xd5c7u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint8_t bytes[sizeof present_target_jp];
        present_target_code(bytes,jp);
        NEED(f.active && b->mpr[6]==0x6eu && match(b,0xd5c7,bytes,sizeof bytes));
        unsigned depth=c.pc==0xd5c7u ? 0u : 2u;
        if (depth) NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
            (uint16_t)(lo|((unsigned)hi<<8))==(s->wrapper_pc==0x45ddu?0x4577u:0x457du));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==s->wrapper_pc+0x44u);
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+3u)),&v) && v==f.saved_mpr &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+4u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+5u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==0x407eu);
        unsigned off=c.pc-0xd5c7u;
        uint16_t addr=off+2u<sizeof bytes ? (uint16_t)(bytes[off+1u]|((unsigned)bytes[off+2u]<<8)) : 0;
        switch(c.pc) {
        case 0xd5c7:
            NEED(call(b,&c,jp?0x453a:0x4540)); n=7;
            f.external_resume_pc=0xd5cbu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd5cb: NEED(wr(b,0x20bb,0)); c.pc+=2; n=4; break;
        case 0xd5cd: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd5cf: {
            uint8_t q; NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&q));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=q)); nz(&c,(uint8_t)(c.x-q));
            c.pc+=2; n=4; break;
        }
        case 0xd5d1: c.pc+=(c.p&1u)?2u:5u; n=(c.p&1u)?2u:4u; break;
        case 0xd5d3: c.pc=addr; n=4; f.external_resume_pc=c.pc;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd5d6: case 0xd5e5: case 0xd5ea: case 0xd5fa: case 0xd5ff:
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd5d9: case 0xd5e8: case 0xd5ed: case 0xd5fd: case 0xd602:
            NEED(wr(b,(uint16_t)(0x2000u|bytes[off+1u]),c.a)); c.pc+=2; n=4; break;
        case 0xd5db: {
            NEED(rd(b,(uint16_t)(addr+c.x),&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xd5de: case 0xd5e2: case 0xd5f4: case 0xd5f7:
            NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xd5e1: case 0xd5f3: c.y=0; ++c.pc; n=2; break;
        case 0xd5ef: case 0xd604: {
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&v));
            c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        }
        case 0xd5f1: case 0xd606:
            c.pc=(uint16_t)(c.pc+2u+((c.p&2u)?(int8_t)bytes[off+1u]:0));
            n=(c.p&2u)?4:2; break;
        case 0xd608: case 0xd60f:
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd60a: c.p|=1u; ++c.pc; n=2; break;
        case 0xd60b: case 0xd611:
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&v));
            adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xd60d: case 0xd613:
            NEED(wr(b,(uint16_t)(0x2000u|bytes[off+1u]),c.a)); c.pc+=2; n=4; break;
        case 0xd615:
            c.pc=(uint16_t)(c.pc+2u+(!(c.p&1u)?(int8_t)bytes[off+1u]:0));
            n=!(c.p&1u)?4:2; break;
        case 0xd617:
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&v));
            c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd619:
            c.pc=(uint16_t)(c.pc+2u+(!(c.p&2u)?(int8_t)bytes[off+1u]:0));
            n=!(c.p&2u)?4:2;
            break;
        case 0xd61b:
            NEED(call(b,&c,addr)); n=7; f.external_resume_pc=0xd61eu;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd61e:
            c.pc=addr; n=4; f.external_resume_pc=c.pc; result=THERON_MAIN_INIT_FAR_CHILD; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0xd570 || c.pc==0xd571 || c.pc==0xd573 || c.pc==0xd575 ||
        c.pc==0xd576 || c.pc==0xd577 || c.pc==0xd57a || c.pc==0xd57b ||
        c.pc==0xd57d || c.pc==0xd57e) {
        NEED(f.active && b->mpr[6]==0x6f && match(b,0xd570,s->first,sizeof s->first));
        switch(c.pc) {
        case 0xd570: c.x=0; ++c.pc; n=2; break;
        case 0xd571: NEED(rd(b,0x2061,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd573: c.pc+=(c.p&2u)?11u:2u; n=(c.p&2u)?4u:2u; break;
        case 0xd575: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd576: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd577: NEED(call(b,&c,0xce53)); n=7; f.external_resume_pc=0xd57a;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd57a: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xd57b: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd57d: c.pc=0xd571; n=4; break;
        case 0xd57e: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else {
        /* A far callee returned to the instruction after the wrapper JSR.
         * Its address is outside the first child and is owned by the caller. */
        return THERON_MAIN_INIT_INVALID;
    }
    NEED(n);
    if(c.pc==0 && !f.active) return THERON_MAIN_INIT_INVALID;
    (void)lo; (void)hi;
    *cpu=c; *state=f; *cycles=n; return result;
#undef NEED
}
