#include "theron_v1_startup_cde0.h"
#include "theron_v1_startup_ground_frame.h"
#include "theron_v1_startup_low_us_collision_frame.h"


#include "theron_v1_startup_far_entry.h"
#include "theron_v1_native_startup_bounds.h"
static bool low_us_host_frame(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned depth)
{
 static const uint8_t expected[]={0x90,0xda,0x7d,0x45,0x6f,0xce,0x7d,0x45,
  0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 if(b->peek(b->context,0x4036)!=0x50) return false;
 for(unsigned i=0;i<sizeof expected;i++)
  if(b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+depth+i+1u)))!=expected[i]) return false;
 return true;
}
static bool low_jp_host_frame(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned depth)
{
 static const uint8_t expected[]={0x7d,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,
  0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 if(b->peek(b->context,0x4036)!=0x4a) return false;
 for(unsigned i=0;i<sizeof expected;i++)
  if(b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+depth+i+1u)))!=expected[i]) return false;
 return true;
}

#include "theron_v1_startup_object_frame.h"
#include "theron_v1_startup_sprite_frame.h"
#include "theron_v1_startup_reference_far_frame.h"
#include "theron_v1_scene_media_internal.h"

#define FAR_TAG UINT32_C(0x46524152)
static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    while(n--) h=(h^*p++)*UINT32_C(16777619);
    return h;
}
bool theron_v1_startup_far_loaded_bind(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,bool jp,TheronV1StartupFarSource *out)
{
    if(!b || !b->bound || !cpu || !out || cpu->sp!=0xf6u ||
       (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
    uint16_t call=jp?0xcc09u:0xcc1cu,wrapper;
    if(cpu->pc!=call && cpu->pc!=call+7u && cpu->pc!=call+15u) return false;
    if(!theron_v1_native_startup_bounds_far_pair(b,jp,&wrapper)) return false;
    TheronV1StartupFarSource s={.tag=FAR_TAG,.jp=jp,.wrapper_pc=wrapper};
    for(unsigned i=0;i<sizeof s.wrapper;i++) {
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(wrapper+i),&s.wrapper[i]))
            return false;
    }
    /* The writable JSR operand is changed by the wrapper itself. */
    s.wrapper[0x43]=s.wrapper[0x44]=0xff;
    uint32_t hash=fingerprint(s.wrapper,sizeof s.wrapper);
    if(hash!=(wrapper==0x45e0u?UINT32_C(0xc55f5b70):
              jp?UINT32_C(0x456dc974):UINT32_C(0x7f0be268))) return false;
    for(unsigned i=0;i<3;i++) {
        const uint8_t expected[]={0x20,(uint8_t)wrapper,0x45,
            i==2?(jp?0x77:0x85):i?(jp?0xe0:0xee):0x02,
            i==2?0x6c:i?0x6d:0xaf};
        for(unsigned j=0;j<sizeof expected;j++)
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(call+(i==2?15u:7u*i)+j),
                 &s.target_call[i][j]) || s.target_call[i][j]!=expected[j]) return false;
    }
    *out=s; return true;
}
bool theron_v1_startup_far_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1StartupFarSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t base=jp?0x81800u:0x82000u;
    TheronV1StartupFarSource s={.tag=FAR_TAG,.jp=jp};
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x41deu:0x41e1u)&8191u),
            s.call,sizeof s.call) ||
        !scene_media_copy_user(track,size,md5,base+(0x41a7u&8191u),
            s.bat_call,sizeof s.bat_call) ||
        !scene_media_copy_user(track,size,md5,base+(0x4159u&8191u),
            s.scene_call,sizeof s.scene_call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x4200u:0x4203u)&8191u),
            s.play_call,sizeof s.play_call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x420au:0x420du)&8191u),
            s.finish_call,sizeof s.finish_call) ||
        !scene_media_copy_user(track,size,md5,base+0x45u,s.game_call,sizeof s.game_call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x45ddu:0x45e3u)&8191u),
            s.wrapper,sizeof s.wrapper) ||
        fingerprint(s.wrapper,sizeof s.wrapper)!=(jp?UINT32_C(0x456dc974):UINT32_C(0x7f0be268)) ||
        s.call[0]!=0x20u || s.call[1]!=(jp?0xddu:0xe3u) ||
        s.call[2]!=0x45u || s.call[3]!=0xfau || s.call[4]!=0xb5u ||
        s.bat_call[0]!=0x20u || s.bat_call[1]!=(jp?0xddu:0xe3u) ||
        s.bat_call[2]!=0x45u || s.bat_call[3]!=(jp?0x68u:0xa3u) ||
        s.bat_call[4]!=0xb8u ||
        s.scene_call[0]!=0x20u || s.scene_call[1]!=(jp?0xddu:0xe3u) ||
        s.scene_call[2]!=0x45u || s.scene_call[3]!=(jp?0xb5u:0xf0u) ||
        s.scene_call[4]!=0xb9u || s.play_call[0]!=0x20u ||
        s.play_call[1]!=(jp?0xddu:0xe3u) || s.play_call[2]!=0x45u ||
        s.play_call[3]!=(jp?0x9au:0xadu) || s.play_call[4]!=0x4bu ||
        memcmp(s.finish_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x3a,0xac},5) ||
        memcmp(s.game_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0x60:0x12,jp?0xbc:0xbe},5))
        return false;
    if (!scene_media_copy_user(track,size,md5,base+2u*8192u+((jp?0xda22u:0xda35u)&8191u),
             s.selected_direct_call,sizeof s.selected_direct_call) ||
         memcmp(s.selected_direct_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,jp?0x2c:0x31,0x0e},5) ||
         !scene_media_copy_user(track,size,md5,base+((jp?0x4e2cu:0x4e31u)&8191u),
             s.selected_direct_target,sizeof s.selected_direct_target) ||
         memcmp(s.selected_direct_target,(const uint8_t[]){0x85,0x8a,0x86,0x8b,
             0x8a,0x18,0x69,0x03},8)) return false;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x5de6u:0x5de8u)&8191u),
            s.selected_next_mapper,sizeof s.selected_next_mapper) ||
        memcmp(s.selected_next_mapper,(const uint8_t[]){0x9c,0x73,0x28,0x20,
            jp?0xdd:0xe3,0x45,jp?0x2c:0x67,0xba},8)) return false;
    if (!scene_media_copy_user(track,size,md5,base+2u*8192u+((jp?0xce0cu:0xce1fu)&8191u),
            s.selected_next_resume,sizeof s.selected_next_resume) ||
        memcmp(s.selected_next_resume,(const uint8_t[]){0x80,0x08,0xae,jp?0x39:0x3a,0x2e,
            0x20,jp?0xdd:0xe3,0x45,jp?0x10:0x1e,0x67,
            0x20,jp?0xe6:0xe8,0x5d,0xa5,0xba},15))
        return false;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x4927u:0x492du)&8191u),
            s.selected_c7_child_call,5) ||
        memcmp(s.selected_c7_child_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,jp?0xf5:0x03,jp?0x67:0x68},5) ||
        !scene_media_copy_user(track,size,md5,base+3u*8192u+((jp?0xc7f5u:0xc803u)&8191u),
            s.selected_c7_child_target,8) ||
        memcmp(s.selected_c7_child_target,(const uint8_t[]){0xa0,8,0x84,7,0xa9,8,0x20,jp?0xfb:0x01},8))
        return false;
    if (!scene_media_copy_user(track,size,md5,base+3u*8192u+((jp?0xc7e5u:0xc7f3u)&8191u),
            s.selected_zero_call,5) ||
        memcmp(s.selected_zero_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,jp?0x27:0x2d,0x09},5) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x4927u:0x492du)&8191u),
            s.selected_zero_target,8) ||
        memcmp(s.selected_zero_target,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,jp?0xf5:0x03,
            jp?0x67:0x68,0xa9,0x08,0x20},8)) return false;
    if (!scene_media_copy_user(track,size,md5,base+2u*8192u+((jp?0xce07u:0xce1au)&8191u),
            s.selected_next_call,5) ||
        memcmp(s.selected_next_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0xc6:0xd4,0x67},5) ||
        !scene_media_copy_user(track,size,md5,base+3u*8192u+((jp?0xc7c6u:0xc7d4u)&8191u),
            s.selected_next_target,8) ||
        memcmp(s.selected_next_target,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x01,0x86,0xbb,0xec,jp?0x39:0x3a},8))
        return false;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x5d8bu:0x5d8du)&8191u),
            s.slot_call,sizeof s.slot_call) ||
        memcmp(s.slot_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x9a,0xca},5) ||
        !scene_media_copy_user(track,size,md5,base+6u*8192u+(0xca9au&8191u),
            s.slot_target,sizeof s.slot_target) ||
        memcmp(s.slot_target,(const uint8_t[]){0x64,0x38,0x64,0x39,0x20,
            jp?0x3a:0x40,0x45,0x09},8)) return false;
    if (!scene_media_copy_user(track,size,md5,
            base+2u*8192u+((jp?0xd839u:0xd84cu)&8191u),
            s.reference_call,sizeof s.reference_call) ||
        memcmp(s.reference_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x91,0xcf},5) ||
        !scene_media_copy_user(track,size,md5,base+6u*8192u+(0xcf91u&8191u),
            s.reference_target,sizeof s.reference_target) ||
        memcmp(s.reference_target,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06,0x85,0xba,0x86,0xbb},8))
        return false;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x5dd3u:0x5dd5u)&8191u),
            s.sprite_call,sizeof s.sprite_call) ||
        memcmp(s.sprite_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0xb4:0xba,0x09},5)) return false;
    for (unsigned i=0;i<2;i++) {
        uint16_t pc=(uint16_t)((jp?0x49fbu:0x4a01u)+6u*i);
        const uint8_t expected[]={0x20,jp?0xdd:0xe3,0x45,
            i?0x0c:jp?0x09:0x44,i?0xb7:0xb9};
        if (!scene_media_copy_user(track,size,md5,base+(pc&8191u),
                s.sprite_child_call[i],5) ||
            memcmp(s.sprite_child_call[i],expected,5)) return false;
    }
    for (unsigned i=0;i<2;i++) {
        unsigned pc=(jp?0xcbb5u:0xcbc8u)+i*10u;
        const uint8_t expected[]={0x20,jp?0xddu:0xe3u,0x45u,
            i?0xe4u:0xd7u,i?0x94u:0x93u};
        if (!scene_media_copy_user(track,size,md5,base+2u*8192u+(pc&8191u),
                s.nested_call[i],5) || memcmp(s.nested_call[i],expected,5))
            return false;
    }
    for (unsigned i=0;i<2;i++) {
        unsigned pc=i?(jp?0xcbedu:0xcc00u):(jp?0xcbe6u:0xcbf9u);
        const uint8_t expected[]={0x20,jp?0xddu:0xe3u,0x45u,
            i?0x5fu:(jp?0x6du:0x9fu),i?0x95u:(jp?0xbau:0xbbu)};
        if (!scene_media_copy_user(track,size,md5,base+2u*8192u+(pc&8191u),
                s.scene_nested_call[i],5) || memcmp(s.scene_nested_call[i],expected,5))
            return false;
    }
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x5d97u:0x5d99u)&8191u),
            s.deep_call,sizeof s.deep_call) ||
        memcmp(s.deep_call,(const uint8_t[]){0x20,jp?0xddu:0xe3u,0x45,0xb3,0xdd},5))
        return false;
    for (unsigned i=0;i<3;i++) {
        const unsigned pcs[2][3]={{0xcc1c,0xcc23,0xcc2b},{0xcc09,0xcc10,0xcc18}};
        unsigned pc=pcs[jp][i];
        const uint8_t expected[]={0x20,jp?0xddu:0xe3u,0x45u,
            i==2?(jp?0x77u:0x85u):i?(jp?0xe0u:0xeeu):0x02u,i==2?0x6cu:i?0x6du:0xafu};
        if (!scene_media_copy_user(track,size,md5,base+2u*8192u+(pc&8191u),
                s.target_call[i],5) || memcmp(s.target_call[i],expected,5))
            return false;
    }
    for (unsigned i=0;i<3;i++) {
        unsigned bank=i==0u?0x6du:i==1u?0x68u:0x6au;
        unsigned pc=i==0u?0xcf2du:i==1u?(jp?0x5d9du:0x5d9fu):(jp?0xd695u:0xd6a8u);
        const uint8_t expected[]={0x20,jp?0xddu:0xe3u,0x45,
            i==0u?(jp?0x76u:0x89u):i==1u?0xfdu:0xedu,
            i==0u?0x56u:i==1u?0x93u:0x92u};
        if (!scene_media_copy_user(track,size,md5,
                base+(bank-0x68u)*8192u+(pc&8191u),s.object_call[i],5) ||
            memcmp(s.object_call[i],expected,5)) return false;
    }
    if (!scene_media_copy_user(track,size,md5,
            base+4u*8192u+(0xd304u&8191u),s.object_tail_call,5) ||
        memcmp(s.object_tail_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x3b,0xd7},5))
        return false;
    if (!scene_media_copy_user(track,size,md5,
            base+6u*8192u+(0xd75eu&8191u),s.object_lookup_call,5) ||
        memcmp(s.object_lookup_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,jp?0xb7:0xca,0x52},5))
        return false;
    {
        uint8_t call[8],target[8];
        if (!scene_media_copy_user(track,size,md5,base+((jp?0x5de6u:0x5de8u)&8191u),
                call,sizeof call) ||
            memcmp(call,(const uint8_t[]){0x9c,0x73,0x28,0x20,jp?0xdd:0xe3,0x45,
                    jp?0x2c:0x67,0xba},sizeof call) ||
            !scene_media_copy_user(track,size,md5,
                base+5u*8192u+((jp?0xda2cu:0xda67u)&8191u),target,sizeof target) ||
            memcmp(target,jp?(const uint8_t[]){0x43,0x20,0x48,0xa9,0x0b,0x85,0x07,0xa9}:
                               (const uint8_t[]){0xa2,0x06,0xda,0x62,0x48,0x44,0x1b,0x68},
                    sizeof target)) return false;
    }
    if (!jp) {
        uint8_t call[6],target[8];
        if (!scene_media_copy_user(track,size,md5,base+(0x5d64u&8191u),call,sizeof call) ||
            memcmp(call,(const uint8_t[]){0x20,0xe3,0x45,0x2f,0x71,0x60},sizeof call) ||
            !scene_media_copy_user(track,size,md5,base+3u*8192u+(0x712fu&8191u),
                target,sizeof target) ||
            memcmp(target,(const uint8_t[]){0x20,0xa5,0x45,0x86,0x8c,0x84,0x8d,0x85},sizeof target))
            return false;
    }
    if (!scene_media_copy_user(track,size,md5,
            base+5u*8192u+(0xcf57u&8191u),s.object_cf57_call,5) ||
        memcmp(s.object_cf57_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0x63:0x76,0x56},5)) return false;
    if (!scene_media_copy_user(track,size,md5,base+((jp?0x5d50u:0x5d52u)&8191u),
            s.object_5d50_call,5) ||
        memcmp(s.object_5d50_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0xfb:0x0e,jp?0x59:0x5a},5)) return false;
    for (unsigned i=0;i<2;i++) {
        unsigned pc=i?0xc466u:0xc458u;
        unsigned target=i?0xd07fu:0xdac3u;
        const uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,i?0x7f:0xc3,i?0xf0:0xfa};
        const uint8_t prefix[]={0x20,jp?0x3a:0x40,0x45,i?0x03:0x04,
            i?0x86:0x85,i?0xbb:0xb9,i?0x84:0x73,i?0xba:0x36};
        if (!scene_media_copy_user(track,size,md5,base+6u*8192u+(pc&8191u),
                s.command_call[i],5) || memcmp(s.command_call[i],call,5) ||
            !scene_media_copy_user(track,size,md5,base+7u*8192u+(target&8191u),
                s.command_target[i],8) || memcmp(s.command_target[i],prefix,8))
            return false;
    }
    *out=s;
    return true;
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static uint16_t stack(uint8_t sp,unsigned add)
{
    return (uint16_t)(0x2100u|(uint8_t)(sp+add));
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{
    b->write(b->context,stack(c->core.sp,0),v);
    --c->core.sp;
}
static bool command_frame(const TheronV1HostCpuIrqBus *b,bool jp)
{
    const uint8_t frame[]={jp?0x21:0x27,0x46,0x6a,jp?0x8f:0x91,0x5d,
        jp?0xbc:0xcf,0xcd};
    for (unsigned i=0;i<sizeof frame;i++)
        if (b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i]) return false;
    const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    for (unsigned i=0;i<sizeof outer;i++)
        if (b->peek(b->context,(uint16_t)(0x21f3u+i))!=outer[i]) return false;
    return b->peek(b->context,0x4036u)==(jp?0x4au:0x50u);
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    ++c->core.sp;
    return b->read(b->context,stack(c->core.sp,0));
}
static void jsr(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,
    uint16_t target)
{
    uint16_t ret=(uint16_t)(c->core.pc+2u);
    push(c,b,(uint8_t)(ret>>8u)); push(c,b,(uint8_t)ret);
    c->core.pc=target;
}
static void adc(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    uint8_t a=c->a;
    unsigned sum=(unsigned)a+v+(c->core.p&1u);
    c->a=(uint8_t)sum;
    c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>>8u)|
        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
    nz(c,c->a);
}
static uint8_t indirect(const TheronV1HostCpuIrqBus *b,uint8_t y)
{
    uint8_t lo=b->read(b->context,0x20d4u);
    uint8_t hi=b->read(b->context,0x20d5u);
    return b->read(b->context,(uint16_t)((lo|((uint16_t)hi<<8u))+y));
}
unsigned theron_v1_startup_far_entry_cycles(uint16_t pc,bool jp)
{
    if ((jp && pc==0xc643u) || (!jp && pc==0xc656u) || (jp && (pc==0xdb02u || pc==0xdb25u || pc==0xdb2cu || pc==0xdb80u)) || (!jp && (pc==0xdb15u || pc==0xdb38u || pc==0xdb3fu || pc==0xdb93u || pc==0xdbd3u)) || (!jp && pc==0xd9cfu) || (jp && pc==0xd9bcu) || pc==(jp?0xda22u:0xda35u) || (!jp && pc==0xda42u) || (jp && pc==0xda2fu) || pc==(jp?0x5de9u:0x5debu) || (!jp && pc==0x5d64u) || pc==0xd018u || pc==0xc458u || pc==0xc466u || pc==0xc474u || pc==0x41a7u || pc==0x4159u || pc==(jp?0x41deu:0x41e1u) ||
        pc==(jp?0xd839u:0xd84cu) || pc==(jp?0xd858u:0xd86bu) || pc==(jp?0x5dd3u:0x5dd5u) || pc==(jp?0x49fbu:0x4a01u) ||
        pc==(jp?0x4a01u:0x4a07u) || pc==(jp?0x4200u:0x4203u) || pc==(jp?0x420au:0x420du) || pc==0x4045u ||
        pc==(jp?0xcbb5u:0xcbc8u) ||
        pc==(jp?0xcbbfu:0xcbd2u) || pc==(jp?0xcbe6u:0xcbf9u) || pc==(jp?0xce02u:0xce15u) || pc==(jp?0xce07u:0xce1au) || pc==(jp?0xc7e5u:0xc7f3u) || pc==(jp?0x4927u:0x492du) ||
        pc==(jp?0xcbedu:0xcc00u) || pc==(jp?0x5d97u:0x5d99u) || pc==(jp?0x5d8bu:0x5d8du) ||
        (jp && (pc==0xcaacu || pc==0xcab1u)) || (!jp && (pc==0xcabfu || pc==0xcac4u)) || pc==0xcf2du || pc==0xcf57u || pc==0xd304u || pc==0xd75eu ||
        pc==(jp?0x5d9du:0x5d9fu) || pc==(jp?0xd695u:0xd6a8u) ||
        pc==(jp?0x5d50u:0x5d52u) ||
        pc==(jp?0xcc09u:0xcc1cu) || pc==(jp?0xcc10u:0xcc23u) || pc==(jp?0xcc18u:0xcc2bu)) return 7;
    unsigned off=(uint16_t)(pc-(jp?0x45ddu:0x45e3u));
    switch(off) {
    case 0x00: case 0x02: case 0x04: case 0x05: case 0x06: case 0x08:
    case 0x12: case 0x3a: case 0x3e: case 0x40: return 4;
    case 0x0a: case 0x0b: case 0x0e: case 0x15: case 0x1c: case 0x1f:
    case 0x21: case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c:
    case 0x32: case 0x39: return 2;
    case 0x0d: case 0x10: case 0x11: case 0x14: return 3;
    case 0x17: case 0x1d: case 0x26: case 0x42: return 7;
    case 0x19: case 0x23: case 0x2f: case 0x34: case 0x3c: return 5;
    case 0x2d: case 0x37: return 4;
    default: return 0;
    }
}

unsigned theron_v1_startup_far_entry_cycles_p(uint16_t pc,bool jp,uint8_t p)
{
 if (pc==(uint16_t)((jp?0x45ddu:0x45e3u)+0x2du) && (p&2u)) return 2;
 return theron_v1_startup_far_entry_cycles(pc,jp);
}

TheronV1StartupFarResult theron_v1_startup_far_entry_step(
    const TheronV1StartupFarSource *s,TheronV1StartupFarEntry *state,
    TheronV1SystemIrq1Cpu *c,uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if (!s || s->tag!=FAR_TAG || !state || !c || !mpr || mpr[2]!=0x68u ||
        (c->core.p&0x28u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_FAR_INVALID;
    uint16_t clear_caller=s->jp?0x41deu:0x41e1u, base=s->wrapper_pc?s->wrapper_pc:(s->jp?0x45ddu:0x45e3u);
    uint16_t caller=state->active ? state->caller : c->core.pc;
    int command=caller==0xc458u?0:caller==0xc466u?1:caller==0xc474u && !s->jp?2:-1;
    bool low_clip=!s->jp && (caller==0xcabfu || caller==0xcac4u);
    bool low_bitmap=(s->jp && (caller==0xcaacu || caller==0xcab1u)) || low_clip;
    bool low_bitmap_second=low_bitmap && (caller==0xcab1u || caller==0xcac4u);
    bool low_bat=!s->jp && caller==0xd9cfu;
    bool low_loop=(s->jp && (caller==0xdb02u || caller==0xdb25u || caller==0xdb2cu || caller==0xdb80u)) ||
        (!s->jp && (caller==0xdb15u || caller==0xdb38u || caller==0xdb3fu || caller==0xdb93u || caller==0xdbb6u || caller==0xdbd3u));
    const uint8_t low_loop_call[]={0x20,s->jp?0xdd:0xe3,0x45,
        caller==0xdbb6u?0xf2:caller==0xdbd3u?0x85:caller==0xdb80u?0xb0:(caller==0xdb3fu || caller==0xdb2cu)?0x3f:s->jp?0x93:caller==0xdb93u?0xb6:0x99,
        caller==0xdbb6u?0x91:caller==0xdbd3u?0x6c:caller==0xdb80u?0x08:(caller==0xdb3fu || caller==0xdb2cu)?0x91:caller==0xdb93u?0x08:0x0a};
    bool low_c65_gateway=caller==(s->jp?0xc643u:0xc656u);
    const uint8_t low_c65_gateway_call[]={0x20,s->jp?0xdd:0xe3,0x45,
        s->jp?0x1d:0x23,0x0b};
    bool low_jp_next=s->jp && caller==0xd9bcu;
    bool selected_direct=low_bat || low_jp_next || caller==(s->jp?0xda22u:0xda35u) ||
        (s->jp && caller==0xda2fu) || (!s->jp && caller==0xda42u);
    bool command_draw=caller==0xd018u;
    bool command_collision=!s->jp && caller==0x5d64u;
    bool glyph_far=caller==(s->jp?0x5de9u:0x5debu);
    bool glyph_display=glyph_far && !s->jp &&
        (state->active ? state->saved_mpr6==0x6cu : (c->core.sp==0xd1u || c->core.sp==0xd4u)) &&
        lus_display_glyph_host_frame(b);
    bool glyph_low=glyph_far && !s->jp &&
        (state->active ? state->saved_mpr6==0x6au : c->core.sp==0xe1u) &&
        lus_collision_host_frame(b);
    bool glyph_direct=glyph_far && !glyph_display && !glyph_low && (state->active ?
        state->saved_mpr6==0x6au : c->core.sp==0xf0u);
    const uint8_t glyph_call[]={0x20,s->jp?0xdd:0xe3,0x45,s->jp?0x2c:0x67,0xba};
    const uint8_t collision_call[]={0x20,0xe3,0x45,0x2f,0x71};
    const uint8_t draw_call[]={0x20,s->jp?0xdd:0xe3,0x45,0x24,0xce};
    const uint8_t draw_target[]={0x82,0x20,s->jp?0x3a:0x40,0x45,0x06,0x85,0xbb,0x0a};
    bool play=caller==(s->jp?0x4200u:0x4203u);
    bool finish=caller==(s->jp?0x420au:0x420du);
    bool game=caller==0x4045u;
    bool reference=caller==(s->jp?0xd839u:0xd84cu);
    bool sprite=caller==(s->jp?0x5dd3u:0x5dd5u);
    bool child_c7=caller==(s->jp?0x4927u:0x492du);
    bool zero_c7=caller==(s->jp?0xc7e5u:0xc7f3u);
    int sprite_child=caller==(s->jp?0x49fbu:0x4a01u)?0:
                     caller==(s->jp?0x4a01u:0x4a07u)?1:-1;
    int nested=caller==(s->jp?0xcbb5u:0xcbc8u)?0:
        caller==(s->jp?0xcbbfu:0xcbd2u)?1:
        caller==(s->jp?0xcbe6u:0xcbf9u)?2:
        caller==(s->jp?0xcbedu:0xcc00u)?3:
        caller==(s->jp?0x5d97u:0x5d99u)?4:
        caller==(s->jp?0xcc09u:0xcc1cu) || caller==(s->jp?0xce02u:0xce15u)?5:
        caller==(s->jp?0xcc10u:0xcc23u)?6:
        caller==(s->jp?0xd858u:0xd86bu)?6:
        caller==(s->jp?0xcc18u:0xcc2bu)?7:
        caller==0xcf2du?8:
        caller==(s->jp?0x5d9du:0x5d9fu)?9:
        caller==(s->jp?0xd695u:0xd6a8u)?10:
        caller==0xd304u?11:caller==0xd75eu?12:caller==0xcf57u?13:caller==(s->wrapper_pc==0x45e0u?0x5d53u:s->jp?0x5d50u:0x5d52u)?14:
        caller==(s->jp?0x5d8bu:0x5d8du)?15:caller==(s->jp?0xce07u:0xce1au)?16:zero_c7?17:child_c7?18:-1;
    uint8_t nested_bank=selected_direct?0x68u:command_collision?0x6bu:command_draw?0x6eu:command>=0?0x6fu:(nested==16 || nested==17 || nested==18)?0x6bu:nested==15?0x6eu:nested==14?0x6au:nested==13?0x6au:nested==12?0x6au:nested==11?0x6eu:nested==8?0x6au:(nested==6 || nested==7)?0x6bu:nested==4?0x6eu:
        (nested==2 || nested==5)?0x6du:0x6cu;
    if (caller!=0x41a7u && caller!=0x4159u && caller!=clear_caller && !play && !finish && !game && !reference && !sprite && sprite_child<0 && nested<0 && command<0 && !command_draw && !command_collision && !glyph_far && !selected_direct && !low_loop && !low_bitmap && !low_c65_gateway)
        return THERON_START_FAR_INVALID;
    bool bat=caller==0x41a7u;
    bool scene=caller==0x4159u;
    const uint8_t third_call[]={0x20,0xe3,0x45,0xb0,0xf0};
    const uint8_t bitmap_call[]={0x20,s->jp?0xdd:0xe3,0x45,0x65,0xb7};
    const uint8_t bitmap_second_call[]={0x20,s->jp?0xdd:0xe3,0x45,s->jp?0x21:0x2f,0x72};
    const uint8_t *call=low_c65_gateway ? low_c65_gateway_call : low_bitmap ? (low_bitmap_second ? bitmap_second_call : bitmap_call) : low_loop ? low_loop_call : selected_direct ? s->selected_direct_call : glyph_far ? glyph_call : command_collision ? collision_call : command_draw ? draw_call : command==2 ? third_call : command>=0 ? s->command_call[command] : bat ? s->bat_call : scene ? s->scene_call :
        sprite_child>=0 ? s->sprite_child_call[sprite_child] : reference ? s->reference_call : play ? s->play_call : finish ? s->finish_call : game ? s->game_call : sprite ? s->sprite_call :
        nested==18 ? s->selected_c7_child_call : nested==17 ? s->selected_zero_call : nested==16 ? s->selected_next_call : nested==15 ? s->slot_call : nested==14 ? s->object_5d50_call : nested==13 ? s->object_cf57_call : nested==12 ? s->object_lookup_call : nested==11 ? s->object_tail_call : nested>=8 ? s->object_call[nested-8] : nested>=5 ? s->target_call[nested-5] : nested==4 ? s->deep_call : nested>=2 ? s->scene_nested_call[nested-2] :
        nested>=0 ? s->nested_call[nested] : s->call;
    if (!state->active) {
        if (state->next_pc || c->core.pc!=caller ||
            b->peek(b->context,0x2000u)!=0x68u) return THERON_START_FAR_INVALID;
        if (low_c65_gateway) {
            static const uint8_t jp_frame[]={0xad,0xc6,0xac,0xdb,0x77,0x45,0x5c,0xce,
                0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
            static const uint8_t us_frame[]={0xc0,0xc6,0xbf,0xdb,0x7d,0x45,0x6f,0xce,
                0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
            static const uint8_t jp_code[]={0xa6,0xdb,0xca,0x20,0xdd,0x45,0x1d,0x0b,
                0xa9,0x01,0x8d,0xfa,0x2e,0x60};
            static const uint8_t us_code[]={0xa6,0xdb,0xca,0x20,0xe3,0x45,0x23,0x0b,
                0xa9,0x01,0x8d,0xfb,0x2e,0x60};
            const uint8_t *frame=s->jp?jp_frame:us_frame;
            const uint8_t *code=s->jp?jp_code:us_code;
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[3]<0x68 || mpr[3]>0x87 ||
                mpr[5]!=0x70 || mpr[6]!=0x6a || mpr[7]!=0 || c->core.sp!=0xea ||
                b->peek(b->context,0x4036)!=(s->jp?0x4a:0x50)) return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof jp_frame;i++)
                if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i])
                    return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof jp_code;i++)
                if(b->peek(b->context,(uint16_t)(caller-3u+i))!=code[i])
                    return THERON_START_FAR_INVALID;
        } else if (low_clip) {
            static const uint8_t frame[]={0xba,0xc6,0xbf,0xdb,
                0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,
                0x69,0x07,0x42,0x3f,0x40};
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[5]!=0x70 || mpr[6]!=0x6a ||
                mpr[7]!=0 || c->core.sp!=0xea || b->peek(b->context,0x4036)!=0x50)
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof frame;i++)
                if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i])
                    return THERON_START_FAR_INVALID;
        } else if (low_bitmap) {
            static const uint8_t frame[]={0xa7,0xc6,0xac,0xdb,0x77,0x45,0x5c,0xce,
                0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[5]!=0x70 || mpr[6]!=0x6a ||
                mpr[7]!=0 || c->core.sp!=0xea || b->peek(b->context,0x4036)!=0x4a)
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof frame;i++)
                if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i])
                    return THERON_START_FAR_INVALID;
        } else if (low_loop) {
            if (caller==0xdbb6u &&
                (mpr[3]!=(uint8_t)(b->peek(b->context,0x2000)+b->peek(b->context,0x209f)) ||
                 mpr[4]!=(uint8_t)(mpr[3]+1u) ||
                 b->peek(b->context,0x21edu)!=0xb5 || b->peek(b->context,0x21eeu)!=0xdb))
                return THERON_START_FAR_INVALID;
            if (caller==0xdbd3u && (mpr[5]!=0x70 ||
                b->peek(b->context,0x21edu)!=0xd2 || b->peek(b->context,0x21eeu)!=0xdb ||
                b->peek(b->context,0xdbd8u)!=0xa5)) return THERON_START_FAR_INVALID;
            const uint8_t outer[]={s->jp?0x77:0x7d,0x45,s->jp?0x5c:0x6f,0xce,
                s->jp?0x77:0x7d,0x45,s->jp?0xa9:0xbc,0xcc,
                s->jp?0x77:0x7d,0x45,s->jp?0x21:0x27,0x46,0x69,s->jp?0x04:0x07,0x42,0x3f,0x40};
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[3]<0x68 || mpr[3]>0x87 || mpr[6]!=0x6a || mpr[7]!=0 ||
                c->core.sp!=0xee || b->peek(b->context,0x4036)!=(s->jp?0x4a:0x50))
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof outer;i++)
                if(b->peek(b->context,(uint16_t)(0x21efu+i))!=outer[i])
                    return THERON_START_FAR_INVALID;
        } else if (low_jp_next) {
            static const uint8_t frame[]={0x77,0x45,0xe8,0xda,0x77,0x45,0x5c,0xce,
                0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
            const uint8_t code[]={0xa9,4,0x20,0xdd,0x45,0x2c,0x0e,0xa6,0xbb,0x60};
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[3]!=0x6f || mpr[5]!=0x70 ||
                mpr[6]!=0x6a || mpr[7]!=0 || c->core.sp!=0xea ||
                b->peek(b->context,0x4036)!=0x4a) return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof frame;i++)
                if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i])
                    return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof code;i++)
                if(b->peek(b->context,(uint16_t)(0xd9bau+i))!=code[i])
                    return THERON_START_FAR_INVALID;
        } else if (low_bat) {
            static const uint8_t frame[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0x6f,0xce,
                0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[5]!=0x70 || mpr[6]!=0x6a ||
                mpr[7]!=0 || c->core.sp!=0xea || b->peek(b->context,0x4036)!=0x50)
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof frame;i++)
                if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i])
                    return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<5;i++)
                if(b->peek(b->context,(uint16_t)(caller+i))!=s->selected_direct_call[i])
                    return THERON_START_FAR_INVALID;
        } else if (selected_direct) {
            /* The $DA35 call is nested under the selected $DA0E inline
             * gateway. Preserve its complete outer return chain. */
            const uint8_t frame[]={s->jp?0x77:0x7d,0x45,s->jp?0x5c:0x6f,0xce,
                s->jp?0x77:0x7d,0x45,s->jp?0xa9:0xbc,0xcc,
                s->jp?0x77:0x7d,0x45,s->jp?0x21:0x27,0x46,0x69,
                s->jp?0x04:0x07,0x42,0x3f,0x40};
            if (!s->jp && caller==0xda42u)
                for(unsigned i=0;i<sizeof s->selected_direct_call;i++)
                    if(b->peek(b->context,(uint16_t)(caller+i))!=s->selected_direct_call[i])
                        return THERON_START_FAR_INVALID;
            uint16_t outer=s->wrapper_pc==0x45e0u?0x4624u:s->jp?0x4621u:0x4627u;
            uint8_t retlo=s->wrapper_pc==0x45e0u?0x7a:s->jp?0x77:0x7d;
            const uint8_t live[]={retlo,0x45,(uint8_t)outer,(uint8_t)(outer>>8),
                0x6b,s->wrapper_pc==0x45e0u?0x57:s->jp?0x54:0x56,0x5d,
                s->jp?0xfc:0x0a,s->jp?0xcd:0xce,(uint8_t)outer,(uint8_t)(outer>>8),
                0x6a,s->jp?0x14:0x27,0xcc,s->jp?0x77:0x7d,0x45,
                (uint8_t)outer,(uint8_t)(outer>>8),0x69,
                s->jp?0x04:0x07,0x42,0x3f,0x40};
            bool loaded=mpr[6]==0x6au && c->core.sp==0xe8u;
            for(unsigned i=0;loaded && i<sizeof live;i++)
                loaded=b->peek(b->context,stack(c->core.sp,i+1u))==live[i];
            if (!loaded) {
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[6]!=0x6a ||
                mpr[5]!=0x70 || mpr[7]!=0 || c->core.sp!=0xeeu ||
                b->peek(b->context,0x4036u)!=(s->jp?0x4au:0x50u) ||
                b->peek(b->context,s->jp?0xce5au:0xce6du)!=0x20u ||
                b->peek(b->context,s->jp?0xce5bu:0xce6eu)!=(s->jp?0xfb:0x0e) ||
                b->peek(b->context,s->jp?0xce5cu:0xce6fu)!=(s->jp?0xd9u:0xdau) ||
                b->peek(b->context,s->jp?0xcca7u:0xccbau)!=0x20u ||
                b->peek(b->context,s->jp?0xcca8u:0xccbbu)!=(s->jp?0x3f:0x52) ||
                b->peek(b->context,s->jp?0xcca9u:0xccbcu)!=0xcdu)
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof frame;i++)
                if(b->peek(b->context,stack(c->core.sp,i+1u))!=frame[i])
                    return THERON_START_FAR_INVALID;
            }
        } else if (glyph_display) {
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[3]<0x68 || mpr[3]>0x87 || mpr[5]!=0x71 ||
                mpr[6]!=0x6c || mpr[7]!=0 ||
                (c->core.sp!=0xd1u && c->core.sp!=0xd4u) ||
                !startup_object_pair(b,c->core.sp,1u,0xa293u))
                return THERON_START_FAR_INVALID;
        } else if (glyph_low) {
            if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
               mpr[3]!=0x6f || mpr[5]!=0x71 || mpr[6]!=0x6a || mpr[7]!=0 ||
               c->core.sp!=0xe1u ||
               !startup_object_pair(b,0xe1u,1u,0xa293u) ||
               b->peek(b->context,0x5de8)!=0x9c || b->peek(b->context,0x5deb)!=0x20 ||
               b->peek(b->context,0x5dec)!=0xe3 || b->peek(b->context,0x5ded)!=0x45 ||
               b->peek(b->context,0x5dee)!=0x67 || b->peek(b->context,0x5def)!=0xba)
                return THERON_START_FAR_INVALID;
        } else if (glyph_direct) {
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[6]!=0x6a || mpr[7]!=0 || c->core.sp!=0xf0 ||
                !startup_object_pair(b,c->core.sp,1u,s->jp?0xce18u:0xce2bu) ||
                !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,2u,s->jp))
                return THERON_START_FAR_INVALID;
            for (unsigned i=0;i<sizeof s->selected_next_mapper;i++)
                if (b->peek(b->context,(uint16_t)((s->jp?0x5de6u:0x5de8u)+i))!=
                    s->selected_next_mapper[i]) return THERON_START_FAR_INVALID;
        } else if (glyph_far && c->core.sp==(s->jp?0xe3u:0xe4u)) {
            /* The selected list's nested glyph retains its wrapper and
             * selected scene frames below the mapper's far JSR. */
            uint8_t sp=c->core.sp;
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[5]!=0x71 || mpr[6]!=0x6a || mpr[7]!=0 ||
                !startup_object_pair(b,sp,1u,s->jp?0xa417u:0xa293u) ||
                !startup_object_pair(b,sp,3u,s->jp?0xa12eu:0xa11du) ||
                !startup_object_pair(b,sp,s->jp?7u:6u,s->jp?0xa4aau:0xa331u) ||
                !startup_object_pair(b,sp,s->jp?10u:9u,s->jp?0x5e1bu:0x5e55u) ||
                b->peek(b->context,0x4036u)!=(s->jp?0x4au:0x50u))
                return THERON_START_FAR_INVALID;
            const uint8_t outer[]={s->jp?0x77:0x7d,0x45,s->jp?0xa9:0xbc,0xcc,
                s->jp?0x77:0x7d,0x45,s->jp?0x21:0x27,0x46,0x69,
                s->jp?0x04:0x07,0x42,0x3f,0x40};
            for(unsigned i=0;i<sizeof outer;i++)
                if(b->peek(b->context,(uint16_t)(0x21f3u+i))!=outer[i])
                    return THERON_START_FAR_INVALID;
            if(b->peek(b->context,s->jp?0xa415u:0xa291u)!=0x20u ||
               b->peek(b->context,s->jp?0xa416u:0xa292u)!=(s->jp?0xe6u:0xe8u) ||
               b->peek(b->context,s->jp?0xa417u:0xa293u)!=0x5du ||
               b->peek(b->context,s->jp?0x5de9u:0x5debu)!=0x20u ||
               b->peek(b->context,s->jp?0x5decu:0x5deeu)!=(s->jp?0x2cu:0x67u) ||
               b->peek(b->context,s->jp?0x5dedu:0x5defu)!=0xbau)
                return THERON_START_FAR_INVALID;
        } else if (glyph_far && !s->jp && c->core.sp==0xd3u) {
            /* The live second display glyph retained $A11D and the
             * wrapper's saved A/Y below the address-call return. */
            static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
              0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
              0x7d,0x45,0x27,0x46,0x69,0x07};
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[3]<0x68 || mpr[3]>0x87 || mpr[5]!=0x71 ||
                mpr[6]!=0x6c || mpr[7]!=0 ||
                !startup_object_pair(b,0xd3u,1u,0xa293u) ||
                !startup_object_pair(b,0xd3u,3u,0xa11du) ||
                !startup_object_pair(b,0xd3u,6u,0xa331u) ||
                !startup_object_pair(b,0xd3u,9u,0x5e7au) ||
                b->peek(b->context,0x4036u)!=0x50u ||
                b->peek(b->context,0x2001u)!=0xd0u ||
                b->peek(b->context,0x2002u)!=0xd1u ||
                b->peek(b->context,0xa11bu)!=0x20u ||
                b->peek(b->context,0xa11cu)!=0x91u ||
                b->peek(b->context,0xa11du)!=0xa2u ||
                b->peek(b->context,0xa32eu)!=0x5au ||
                b->peek(b->context,0xa32fu)!=0x20u ||
                b->peek(b->context,0xa330u)!=0x10u ||
                b->peek(b->context,0xa331u)!=0xa1u ||
                b->peek(b->context,0x5debu)!=0x20u ||
                b->peek(b->context,0x5decu)!=0xe3u ||
                b->peek(b->context,0x5dedu)!=0x45u ||
                b->peek(b->context,0x5deeu)!=0x67u ||
                b->peek(b->context,0x5defu)!=0xbau)
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof outer;i++)
                if(b->peek(b->context,(uint16_t)(0x21e4u+i))!=outer[i])
                    return THERON_START_FAR_INVALID;
        } else if (glyph_far && !s->jp && c->core.sp==0xdau &&
            (startup_object_pair(b,0xdau,3u,0xa32bu) ||
             startup_object_pair(b,0xdau,3u,0xa33fu))) {
            /* The second US wrapper calls the address body directly from
             * its list. The saved Y separates that return from $5E7A. */
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[3]!=0x6b || mpr[5]!=0x71 || mpr[6]!=0x6b || mpr[7]!=0 ||
                !startup_object_pair(b,0xdau,1u,0xa293u) ||
                !startup_object_pair(b,0xdau,6u,0x5e7au) ||
                b->peek(b->context,0x21e5u)!=0x70u ||
                !startup_object_pair(b,0xe7u,1u,0x457du) ||
                !startup_object_pair(b,0xe7u,3u,0xc82au) ||
                !startup_object_pair(b,0xe7u,5u,0x457du) ||
                !startup_object_pair(b,0xe7u,7u,0x4627u) ||
                b->peek(b->context,0x21f0u)!=0x6au ||
                b->peek(b->context,0x4036u)!=0x50u ||
                b->peek(b->context,0xa291u)!=0x20u ||
                b->peek(b->context,0xa292u)!=0xe8u ||
                b->peek(b->context,0xa293u)!=0x5du ||
                b->peek(b->context,0x5debu)!=0x20u ||
                b->peek(b->context,0x5decu)!=0xe3u ||
                b->peek(b->context,0x5dedu)!=0x45u ||
                b->peek(b->context,0x5deeu)!=0x67u ||
                b->peek(b->context,0x5defu)!=0xbau ||
                b->peek(b->context,0x2001u)!=0xa1u ||
                b->peek(b->context,0x2002u)!=0xc8u ||
                b->peek(b->context,0x2003u)!=0x63u ||
                b->peek(b->context,0x2004u)!=0x5eu)
                return THERON_START_FAR_INVALID;
        } else if (glyph_far) {
            uint8_t sp=c->core.sp,lo,hi;
            uint16_t glyph_call_pc;
            if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
                mpr[5]!=0x71 || mpr[6]!=0x6b || mpr[7]!=0 ||
                (sp!=0xd7u && sp!=0xdau && sp!=0xd8u) ||
                !startup_object_pair(b,sp,1u,s->jp?0xa417u:0xa293u) ||
                !startup_object_pair(b,sp,3u,s->jp?0xa12eu:0xa11du))
                return THERON_START_FAR_INVALID;
            lo=b->peek(b->context,stack(sp,6)); hi=b->peek(b->context,stack(sp,7));
            glyph_call_pc=(uint16_t)((lo|((unsigned)hi<<8u))-2u);
            if (b->peek(b->context,glyph_call_pc)!=0x20 ||
                b->peek(b->context,(uint16_t)(glyph_call_pc+1u))!=(s->jp?0x20:0x10) ||
                b->peek(b->context,(uint16_t)(glyph_call_pc+2u))!=0xa1)
                return THERON_START_FAR_INVALID;
        }
        if (command_collision) {
            const uint8_t first[]={0x66,0x5d,0x78,0xd1,0x7d,0x45,0x27,0x46,0x6e,0x78,0xc4};
            const uint8_t outer[]={0x27,0x46,0x6a,0x91,0x5d,0xcf,0xcd,0x7d,0x45,
                0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
            if (mpr[0]!=0xffu || mpr[1]!=0xf8u || mpr[3]<0x68u ||
                mpr[3]>0x87u || mpr[6]!=0x6fu || mpr[7]!=0 || c->core.sp!=0xdbu ||
                b->peek(b->context,0x4036u)!=0x50u ||
                b->peek(b->context,0xd176u)!=0x20u ||
                b->peek(b->context,0xd177u)!=0x64u ||
                b->peek(b->context,0xd178u)!=0x5du) return THERON_START_FAR_INVALID;
            for (unsigned i=0;i<sizeof first;i++)
                if (b->peek(b->context,(uint16_t)(0x21dcu+i))!=first[i])
                    return THERON_START_FAR_INVALID;
            for (unsigned i=0;i<sizeof outer;i++)
                if (b->peek(b->context,(uint16_t)(0x21ebu+i))!=outer[i])
                    return THERON_START_FAR_INVALID;
        }
        if (command_draw && (mpr[0]!=0xffu || mpr[1]!=0xf8u ||
            mpr[3]<0x68u || mpr[3]>0x87u || mpr[6]!=0x6fu || mpr[7]!=0 ||
            c->core.sp!=0xdbu ||
            b->peek(b->context,stack(c->core.sp,1))!=(s->jp?0x77:0x7d) ||
            b->peek(b->context,stack(c->core.sp,2))!=0x45 ||
            b->peek(b->context,stack(c->core.sp,3))!=0xa9 ||
            b->peek(b->context,stack(c->core.sp,4))!=0xd0))
            return THERON_START_FAR_INVALID;
        if (command>=0 && (mpr[0]!=0xffu || mpr[1]!=0xf8u ||
            mpr[3]<0x68u || mpr[3]>0x87u || mpr[6]!=0x6eu || mpr[7]!=0 ||
            c->core.sp!=0xe6u || !command_frame(b,s->jp)))
            return THERON_START_FAR_INVALID;
        if ((play || finish) && (mpr[6]!=0x69u ||
            b->peek(b->context,stack(c->core.sp,1))!=0x3fu ||
            b->peek(b->context,stack(c->core.sp,2))!=0x40u))
            return THERON_START_FAR_INVALID;
        if (reference && (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
            c->core.sp!=0xf2u ||
            !theron_v1_startup_reference_far_frame(b,c->core.sp,0u,s->jp)))
            return THERON_START_FAR_INVALID;
        if (game && (mpr[6]!=0x69u || c->core.sp!=0xffu ||
            !(b->peek(b->context,0x267cu)&0x80u))) return THERON_START_FAR_INVALID;
        if (sprite && (mpr[6]!=0x6bu || c->core.sp!=0xedu ||
            !startup_sprite_parent(b,s->jp,c->core.sp,1u)))
            return THERON_START_FAR_INVALID;
        if (sprite_child>=0 && (mpr[6]!=0x69u ||
            c->core.sp!=(sprite_child?0xe7u:0xe6u) ||
            !startup_sprite_pair(b,0xe8u,1u,s->jp?0x4621u:0x4627u) ||
            !startup_sprite_byte(b,0xe8u,3u,0x6bu) ||
            !startup_sprite_pair(b,0xe8u,4u,s->jp?0x5dd7u:0x5dd9u) ||
            !startup_sprite_parent(b,s->jp,0xe8u,6u)))
            return THERON_START_FAR_INVALID;
        if (caller==(s->jp?0xd858u:0xd86bu)) {
            if (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
                c->core.sp!=0xf2u ||
                !theron_v1_startup_reference_far_frame(b,c->core.sp,0u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==15) {
            /* The selected slot's $5D8B/$5D8D wrapper is called with
             * a saved Y above the reference exit frame. */
            uint8_t sp=c->core.sp;
            if (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u || sp!=0xefu ||
                !startup_object_pair(b,sp,1u,s->jp?0xcdbcu:0xcdcfu) ||
                !startup_object_pair(b,sp,4u,s->jp?0x4577u:0x457du) ||
                !startup_object_pair(b,sp,6u,s->jp?0xcca9u:0xccbcu) ||
                !startup_object_pair(b,sp,8u,s->jp?0x4577u:0x457du) ||
                !startup_object_pair(b,sp,10u,s->jp?0x4621u:0x4627u) ||
                startup_object_byte(b,sp,12u)!=0x69u ||
                !startup_object_pair(b,sp,13u,s->jp?0x4204u:0x4207u) ||
                !startup_object_pair(b,sp,15u,0x403fu))
                return THERON_START_FAR_INVALID;
        } else if (nested==9 && c->core.sp==0xeeu) {
            /* The selected scene's $D663/$D676 calls $5D9D/$5D9F.
             * Its saved caller is below the $D665/$D678 return. */
            if (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
                !startup_object_pair(b,c->core.sp,1u,s->jp?0xd665u:0xd678u) ||
                !startup_object_pair(b,c->core.sp,3u,s->jp?0xd81du:0xd830u) ||
                !theron_v1_startup_reference_far_frame(b,c->core.sp,4u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==10 && s->jp && c->core.sp==0xebu) {
            /* The low bitmap preserves X above $DB5D. Its outer
             * return is the selected $DA7D path, not $D81D. */
            const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
                0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
            if (mpr[3]!=0x6fu || mpr[6]!=0x6au || mpr[5]!=0x70u ||
                b->peek(b->context,0x4036u)!=0x4au ||
                !startup_object_pair(b,c->core.sp,2u,0xdb5du))
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof outer;i++)
                if(b->peek(b->context,(uint16_t)(0x21efu+i))!=outer[i])
                    return THERON_START_FAR_INVALID;
        } else if (nested==10 && c->core.sp==0xefu) {
            /* $D695/$D6A8 has PHX above the selected-scene return. */
            if (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
                !startup_object_selected_parent(b,s->jp,c->core.sp,2u))
                return THERON_START_FAR_INVALID;
        } else if (nested==18) {
            uint8_t sp=c->core.sp;
            if (mpr[6]!=0x6bu || mpr[3]<0x68u || mpr[3]>0x87u || sp!=0xe6u ||
                !startup_object_pair(b,sp,1u,s->jp?0x4621u:0x4627u) ||
                startup_object_byte(b,sp,3u)!=0x6bu ||
                !startup_object_pair(b,sp,4u,s->jp?0xc7e9u:0xc7f7u) ||
                !theron_v1_startup_selected_c7_frame(b,sp,5u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==17) {
            if (mpr[6]!=0x6bu || mpr[3]<0x68u || mpr[3]>0x87u ||
                c->core.sp!=0xebu ||
                !theron_v1_startup_selected_c7_frame(b,c->core.sp,0u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==16) {
            if (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
                c->core.sp!=0xf2u ||
                !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,0u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (caller==(s->jp?0xce02u:0xce15u)) {
            /* The selected slot's third far call selects the same $6D:$CF02
             * as $CC09, but retains the reference-exit frame. */
            if (mpr[6]!=0x6au || c->core.sp!=0xf2u ||
                !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,0u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==14) {
            /* The loaded $CDE0 caller is distinct from the $CF57 object frame. */
            uint16_t outer=s->wrapper_pc==0x45e0u?0x4624u:s->jp?0x4621u:0x4627u;
            const uint8_t live[]={s->jp?0xfc:0x0a,s->jp?0xcd:0xce,
                (uint8_t)outer,(uint8_t)(outer>>8),0x6a,s->jp?0x14:0x27,0xcc,
                s->jp?0x77:0x7d,0x45,(uint8_t)outer,(uint8_t)(outer>>8),0x69,
                s->jp?0x04:0x07,0x42,0x3f,0x40};
            bool loaded=mpr[6]==0x6bu && c->core.sp==0xefu;
            for(unsigned i=0;loaded && i<sizeof live;i++)
                loaded=b->peek(b->context,stack(c->core.sp,i+1u))==live[i];
            if (!loaded && (mpr[6]!=0x6du || c->core.sp!=0xedu ||
                !startup_object_pair(b,c->core.sp,1u,0xcf6cu) ||
                !startup_object_parent(b,s->jp,c->core.sp,3u,0u)))
                return THERON_START_FAR_INVALID;
        } else if (nested==13) {
            if (mpr[6]!=0x6du || c->core.sp!=0xefu ||
                !startup_object_parent(b,s->jp,c->core.sp,1u,0u))
                return THERON_START_FAR_INVALID;
        } else if (nested==12) {
            bool low=s->jp && c->core.sp==0xdbu &&
                startup_object_low_lookup_parent(b,c->core.sp);
            if (mpr[6]!=0x6eu || (!low && c->core.sp!=0xd9u) ||
                startup_object_byte(b,c->core.sp,1u)!=c->y ||
                (!low && !startup_object_lookup_parent(b,s->jp,c->core.sp)))
                return THERON_START_FAR_INVALID;
        } else if (nested==11 && s->jp && c->core.sp==0xe3u) {
            /* $D304 is reached through the low-JP direction call.
             * The two saved X bytes belong to $D2F8 and $D68E. */
            uint8_t sp=c->core.sp;
            const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
                0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
            if (mpr[6]!=0x6cu || mpr[3]!=0x6fu || mpr[5]!=0x70u ||
                b->peek(b->context,0x4036u)!=0x4au ||
                !startup_object_pair(b,sp,2u,0x4577u) ||
                !startup_object_pair(b,sp,4u,0x4621u) ||
                b->peek(b->context,0x21e9u)!=0x6au ||
                !startup_object_pair(b,sp,7u,0xd699u) ||
                !startup_object_pair(b,sp,10u,0xdb5du))
                return THERON_START_FAR_INVALID;
            for(unsigned i=0;i<sizeof outer;i++)
                if(b->peek(b->context,(uint16_t)(0x21efu+i))!=outer[i])
                    return THERON_START_FAR_INVALID;
        } else if (nested==11) {
            bool second=c->core.sp==0xdfu;
            bool selected=c->core.sp==0xe7u;
            if (mpr[6]!=0x6cu || (c->core.sp!=0xe1u && !second && !selected) ||
                (!selected && second!=startup_object_pair(b,c->core.sp,13u,0xcf5bu)) ||
                !startup_object_pair(b,c->core.sp,2u,s->jp?0x4577u:0x457du) ||
                !startup_object_direction_parent(b,s->jp,c->core.sp,4u))
                return THERON_START_FAR_INVALID;
        } else if (nested>=8) {
            unsigned kind=(unsigned)(nested-8);
            bool second=(kind==1u && c->core.sp==0xe6u) ||
                        (kind==2u && c->core.sp==0xe7u);
            uint8_t expected_sp=kind==0u?0xefu:kind==1u?(second?0xe6u:0xe8u):
                (second?0xe7u:0xe9u);
            uint8_t expected_bank=kind==0u?0x6du:0x6au;
            if (mpr[6]!=expected_bank || c->core.sp!=expected_sp ||
                !startup_object_parent(b,s->jp,c->core.sp,1u,kind) ||
                (kind==2u && startup_object_byte(b,c->core.sp,1u)!=c->x))
                return THERON_START_FAR_INVALID;
        } else if (nested==4 && c->core.sp==0xf0u &&
                   startup_object_pair(b,c->core.sp,1u,s->jp?0xce3bu:0xce4eu)) {
            /* The selected slot calls $5D97/$5D99 directly. */
            if (mpr[6]!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
                !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,2u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==4 && c->core.sp==0xecu) {
            /* The selected low bitmap calls $5D97/$5D99. */
            if (mpr[6]!=0x6au || !(s->jp?low_jp_host_frame(b,c->core.sp,0u):
                                        low_us_host_frame(b,c->core.sp,0u)))
                return THERON_START_FAR_INVALID;
        } else if (nested==4 && c->core.sp==0xe5u) {
            /* The ground bitmap's second band retains its own return
             * and the synthetic trampoline above the selected scene. */
            uint8_t sp=c->core.sp;
            if (mpr[6]!=0x6bu || mpr[3]!=0x6bu ||
                !startup_object_pair(b,sp,1u,s->jp?0xc763u:0xc771u) ||
                !startup_object_pair(b,sp,3u,s->jp?0x4577u:0x457du) ||
                !startup_object_pair(b,sp,5u,s->jp?0xc810u:0xc81eu) ||
                !theron_v1_startup_selected_c7_frame(b,sp,6u,s->jp))
                return THERON_START_FAR_INVALID;
        } else if (nested==4) {
            /* The second scene call leaves the same frame two bytes lower. */
            const uint8_t frame[]={0x69,0xd5,
                s->jp?0x77:0x7d,0x45,s->jp?0x21:0x27,0x46,0x6a,
                s->jp?0xef:0x04,s->jp?0xcb:0xcc,
                s->jp?0x77:0x7d,0x45,s->jp?0x21:0x27,0x46,0x69,
                s->jp?0x04:0x07,0x42,0x3f,0x40};
            uint8_t sp=c->core.sp;
            if (mpr[6]!=0x6cu || (sp!=0xefu && sp!=0xedu))
                return THERON_START_FAR_INVALID;
            for (unsigned i=0;i<sizeof frame;i++) {
                uint8_t v=frame[i];
                if (sp==0xedu && s->jp && i==7u) v=0xf1u;
                if (b->peek(b->context,stack(sp,i+1u))!=v)
                    return THERON_START_FAR_INVALID;
            }
        } else if (nested>=0) {
            uint16_t outer=s->wrapper_pc==0x45e0u?0x4624u:(s->jp?0x4621u:0x4627u);
            uint16_t trampoline=s->jp?0x4577u:0x457du;
            uint16_t resumed=s->jp?0x4204u:0x4207u;
            const uint8_t frame[]={(uint8_t)trampoline,(uint8_t)(trampoline>>8),
                (uint8_t)outer,(uint8_t)(outer>>8),0x69,
                (uint8_t)resumed,(uint8_t)(resumed>>8),0x3f,0x40};
            if (mpr[6]!=0x6au || c->core.sp!=0xf6u)
                return THERON_START_FAR_INVALID;
            for (unsigned i=0;i<sizeof frame;i++)
                if (b->peek(b->context,stack(c->core.sp,i+1u))!=frame[i])
                    return THERON_START_FAR_INVALID;
        }
        for(unsigned i=0;i<sizeof s->call;++i)
            if (b->peek(b->context,(uint16_t)(caller+i))!=call[i])
                return THERON_START_FAR_INVALID;
        state->saved_mpr6=mpr[6];
        state->caller=caller;
        jsr(c,b,base);
        state->next_pc=c->core.pc; state->active=true;
        return THERON_START_FAR_STEP;
    }
    reference=state->caller==(s->jp?0xd839u:0xd84cu);
    if (c->core.pc!=state->next_pc) return THERON_START_FAR_INVALID;
    unsigned off=(unsigned)(uint16_t)(c->core.pc-base);
    if (off>0x42u || mpr[6]!=(off>0x3cu?(low_c65_gateway?0x6au:low_bitmap_second?0x6bu:low_loop?(caller==0xdbd3u?0x6bu:caller==0xdb80u?0x6au:(caller==0xdb3fu || caller==0xdb2cu || caller==0xdbb6u)?0x6cu:0x6au):selected_direct?0x6au:command_collision?0x6bu:command_draw?0x6eu:command>=0?0x6fu:reference?0x6eu:sprite?0x6bu:nested>=0?nested_bank:play?0x6au:0x6du):state->saved_mpr6))
        return THERON_START_FAR_INVALID;
    /* The wrapper modifies its JSR operand at offsets $43/$44. */
    for(unsigned i=0;i<sizeof s->wrapper;++i)
        if (i!=0x43u && i!=0x44u &&
            b->peek(b->context,(uint16_t)(base+i))!=s->wrapper[i])
            return THERON_START_FAR_INVALID;
    uint8_t op=s->wrapper[off], v=s->wrapper[off+1u];
    unsigned len=1;
    switch(off) {
    case 0x00: b->write(b->context,0x20d8u,c->a); len=2; break;
    case 0x02: b->write(b->context,0x20d9u,c->y); len=2; break;
    case 0x04:
        if (b->peek(b->context,stack(c->core.sp,1))!=(uint8_t)(caller+2u))
            return THERON_START_FAR_INVALID;
        c->a=pull(c,b); nz(c,c->a); break;
    case 0x05:
        if (b->peek(b->context,stack(c->core.sp,1))!=(uint8_t)((caller+2u)>>8u))
            return THERON_START_FAR_INVALID;
        c->y=pull(c,b); nz(c,c->y); break;
    case 0x06: b->write(b->context,0x20d4u,c->a); len=2; break;
    case 0x08: b->write(b->context,0x20d5u,c->y); len=2; break;
    case 0x0a: c->core.p&=(uint8_t)~1u; break;
    case 0x0b: adc(c,v); len=2; break;
    case 0x0d: { uint8_t t=c->a; c->a=c->y; c->y=t; break; }
    case 0x0e: adc(c,v); len=2; break;
    case 0x10: push(c,b,c->a); break;
    case 0x11: push(c,b,c->y); break;
    case 0x12: c->a=mpr[6]; len=2; break;
    case 0x14:
        if (c->a!=state->saved_mpr6) return THERON_START_FAR_INVALID;
        push(c,b,c->a); break;
    case 0x15: c->y=v; nz(c,c->y); len=2; break;
    case 0x17: case 0x1d: case 0x26:
        c->a=indirect(b,c->y); nz(c,c->a); len=2; break;
    case 0x19: case 0x23: {
        uint16_t addr=(uint16_t)(s->wrapper[off+1u]|((uint16_t)s->wrapper[off+2u]<<8u));
        b->write(b->context,addr,c->a); len=3; break;
    }
    case 0x1c: ++c->y; nz(c,c->y); break;
    case 0x1f: c->a&=v; nz(c,c->a); len=2; break;
    case 0x21: c->a|=v; nz(c,c->a); len=2; break;
    case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c:
        c->core.p=(uint8_t)((c->core.p&~1u)|(c->a&1u));
        c->a>>=1u; nz(c,c->a); break;
    case 0x2d:
        if (c->core.p&2u) {
            if (!sprite && !zero_c7 && !selected_direct && !low_loop && !low_c65_gateway) return THERON_START_FAR_INVALID;
            len=2;
        } else len=0x0cu;
        break; /* BNE or fall through for a zero bank selector */
    case 0x2f:
        if (!sprite && !zero_c7 && !selected_direct && !low_loop && !low_c65_gateway) return THERON_START_FAR_INVALID;
        c->a=b->read(b->context,(uint16_t)(base+0x44u)); nz(c,c->a); len=3; break;
    case 0x32:
        if (!sprite && !zero_c7 && !selected_direct && !low_loop && !low_c65_gateway) return THERON_START_FAR_INVALID;
        c->a&=v; nz(c,c->a); len=2; break;
    case 0x34:
        if (!sprite && !zero_c7 && !selected_direct && !low_loop && !low_c65_gateway) return THERON_START_FAR_INVALID;
        b->write(b->context,(uint16_t)(base+0x44u),c->a); len=3; break;
    case 0x37:
        if (!sprite && !zero_c7 && !selected_direct && !low_loop && !low_c65_gateway) return THERON_START_FAR_INVALID;
        len=7; break;
    case 0x39: c->core.p&=(uint8_t)~1u; break;
    case 0x3a:
        v=b->read(b->context,0x2000u);
        if (v!=0x68u) return THERON_START_FAR_INVALID;
        adc(c,v); len=2; break;
    case 0x3c:
        if (c->a!=(low_c65_gateway?0x6au:low_bitmap_second?0x6bu:low_loop?(caller==0xdbd3u?0x6bu:caller==0xdb80u?0x6au:(caller==0xdb3fu || caller==0xdb2cu || caller==0xdbb6u)?0x6cu:0x6au):selected_direct?0x68u:command_collision?0x6bu:command_draw?0x6eu:command>=0?0x6fu:reference?0x6eu:sprite?0x6bu:nested>=0?nested_bank:play?0x6au:0x6du)) return THERON_START_FAR_INVALID;
        mpr[6]=c->a; len=2; break;
    case 0x3e:
        c->y=b->read(b->context,0x20d9u); nz(c,c->y); len=2; break;
    case 0x40:
        c->a=b->read(b->context,0x20d8u); nz(c,c->a); len=2; break;
    case 0x42: {
        uint16_t target=low_c65_gateway?(s->jp?0x4b1du:0x4b23u):low_bitmap?(low_bitmap_second?(s->jp?0xd221u:0xd22fu):0xd765u):low_loop?(caller==0xdbd3u?0xcc85u:caller==0xdb80u?0x48b0u:(caller==0xdb3fu || caller==0xdb2cu)?0xd13fu:caller==0xdb93u?0x48b6u:caller==0xdbb6u?0xd1f2u:s->jp?0x4a93u:0x4a99u):selected_direct?(s->wrapper_pc==0x45e0u && caller==0xda22u?0x4e2fu:s->jp?0x4e2cu:0x4e31u):glyph_far?(s->jp?0xda2cu:0xda67u):command_collision?0xd12fu:command_draw?0xce24u:command>=0?(command==2?0xd0b0u:command?0xd07fu:0xdac3u):child_c7?(s->jp?0xc7f5u:0xc803u):zero_c7?(s->jp?0x4927u:0x492du):nested==16?(s->jp?0xc7c6u:0xc7d4u):reference?0xcf91u:bat?(s->jp?0xd868u:0xd8a3u):
            sprite?(s->jp?0x49b4u:0x49bau):
            sprite_child==0?(s->jp?0xd909u:0xd944u):
            sprite_child==1?0xd70cu:scene?(s->jp?0xd9b5u:0xd9f0u):
            play?(s->jp?0xcb9au:0xcbadu):finish?0xcc3au:game?
            (s->jp?0xdc60u:0xde12u):nested>=0?
            (nested==14?(s->jp?0xd9fbu:0xda0eu):nested==13?(s->jp?0xd663u:0xd676u):nested==12?(s->jp?0xd2b7u:0xd2cau):nested==11?0xd73bu:nested==10?0xd2edu:nested==9?0xd3fdu:nested==8?(s->jp?0xd676u:0xd689u):
             nested==7?(s->jp?0xcc77u:0xcc85u):nested==6?(s->jp?0xcde0u:0xcdeeu):nested==5?0xcf02u:
             nested==15?0xca9au:nested==4?0xddb3u:nested==0?0xd3d7u:nested==1?0xd4e4u:nested==2?
                (s->jp?0xda6du:0xdb9fu):0xd55fu):0xd5fau;
        if (low_c65_gateway) {
            const uint8_t expected[]={0xda,0x20,s->jp?0x26:0x2c,0x45,0x20,
                s->jp?0xbf:0xc2,0x43,0xad};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (low_bitmap) {
            const uint8_t expected[]={0xa9,0x18,0x80,0xe0,0xa9,0x0e,0x80,0xdc};
            const uint8_t second[]={0xa9,0x80,0x44,0x2b,0xa9,0x80,0x48,0xa9};
            const uint8_t *code=low_bitmap_second?second:expected;
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=code[i])
                    return THERON_START_FAR_INVALID;
        }
        if (nested==11 && s->jp) {
            const uint8_t expected[]={0x20,0x3a,0x45,0x02,0x5a,0xb9,0xf7,0x29};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (nested==10 && s->jp) {
            const uint8_t expected[]={0x20,0x3a,0x45,0x06,0x73,0x36,0x20,0xb6};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (low_loop && caller==0xdbb6u) {
            const uint8_t expected[]={0x20,0x40,0x45,0x02,0x20,0xe3,0x45,0x65};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (low_loop && caller==0xdbd3u) {
            const uint8_t expected[]={0x20,0x40,0x45,0x04,0x86,0xbb,0x8a,0x18};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (low_loop && caller==0xdb93u) {
            const uint8_t expected[]={0x85,0x8a,0x20,0x2c,0x45};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (low_loop && caller==0xdb80u) {
            const uint8_t expected[]={0x85,0x8a,0x20,0x26,0x45,0xa9,0x07,0xc0};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (low_loop && caller!=0xdb93u && caller!=0xdb80u && caller!=0xdbd3u && caller!=0xdbb6u) {
            const uint8_t first[]={0x5a,0x8d,s->jp?0xa6:0xac,0x4a,0x8e,s->jp?0xa7:0xad,0x4a,0x20};
            const uint8_t third[]={0x20,s->jp?0x3a:0x40,0x45,0x01,0x86,0xbb,0xbd,s->jp?0x77:0x78};
            const uint8_t *expected=(caller==0xdb3fu || caller==0xdb2cu)?third:first;
            for(unsigned i=0;i<sizeof first;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (nested==14) {
            const uint8_t expected[]={0x20,s->wrapper_pc==0x45e0u?0x3d:s->jp?0x3a:0x40,
                0x45,0x03,0x86,0xbb,0xbd,s->jp?0x6f:0x70};
            for(unsigned i=0;i<sizeof expected;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (selected_direct)
            for(unsigned i=0;i<sizeof s->selected_direct_target;i++)
                if(b->peek(b->context,(uint16_t)(target+i))!=s->selected_direct_target[i])
                    return THERON_START_FAR_INVALID;
        if (glyph_far) {
            const uint8_t expected[]={s->jp?0x43:0xa2,s->jp?0x20:0x06,
                s->jp?0x48:0xda,s->jp?0xa9:0x62,s->jp?0x0b:0x48,
                s->jp?0x85:0x44,s->jp?0x07:0x1b,s->jp?0xa9:0x68};
            for (unsigned i=0;i<sizeof expected;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (command_collision) {
            const uint8_t expected[]={0x20,0xa5,0x45,0x86,0x8c,0x84,0x8d,0x85};
            for (unsigned i=0;i<sizeof expected;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (command_draw) {
            for (unsigned i=0;i<sizeof draw_target;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=draw_target[i])
                    return THERON_START_FAR_INVALID;
        }
        if (command>=0) {
            const uint8_t third_target[]={0x20,0x40,0x45,0x0f,0x73,0x36,0x20,0xb9};
            const uint8_t *expected=command==2?third_target:s->command_target[command];
            for (unsigned i=0;i<sizeof s->command_target[0];i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=expected[i])
                    return THERON_START_FAR_INVALID;
        }
        if (child_c7) {
            for (unsigned i=0;i<sizeof s->selected_c7_child_target;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=s->selected_c7_child_target[i])
                    return THERON_START_FAR_INVALID;
        }
        if (zero_c7) {
            for (unsigned i=0;i<sizeof s->selected_zero_target;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=s->selected_zero_target[i])
                    return THERON_START_FAR_INVALID;
        }
        if (nested==16) {
            for (unsigned i=0;i<sizeof s->selected_next_target;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=s->selected_next_target[i])
                    return THERON_START_FAR_INVALID;
        }
        if (nested==15) {
            for (unsigned i=0;i<sizeof s->slot_target;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=s->slot_target[i])
                    return THERON_START_FAR_INVALID;
        }
        if (reference) {
            for (unsigned i=0;i<sizeof s->reference_target;i++)
                if (b->peek(b->context,(uint16_t)(target+i))!=s->reference_target[i])
                    return THERON_START_FAR_INVALID;
        }
        if (mpr[6]!=(low_c65_gateway?0x6au:low_bitmap_second?0x6bu:low_loop?(caller==0xdbd3u?0x6bu:caller==0xdb80u?0x6au:(caller==0xdb3fu || caller==0xdb2cu || caller==0xdbb6u)?0x6cu:0x6au):selected_direct?0x6au:command_collision?0x6bu:command_draw?0x6eu:command>=0?0x6fu:reference?0x6eu:sprite?0x6bu:nested>=0?nested_bank:play?0x6au:0x6du) ||
            b->peek(b->context,(uint16_t)(base+0x43u))!=(uint8_t)target ||
            b->peek(b->context,(uint16_t)(base+0x44u))!=(uint8_t)(target>>8u))
            return THERON_START_FAR_INVALID;
        jsr(c,b,target);
        *state=(TheronV1StartupFarEntry){0};
        return THERON_START_FAR_CALLEE;
    }
    default: return THERON_START_FAR_INVALID;
    }
    if (!len || (off!=0x2du && op==0)) return THERON_START_FAR_INVALID;
    c->core.pc=(uint16_t)(c->core.pc+len);
    state->next_pc=c->core.pc;
    return THERON_START_FAR_STEP;
}
