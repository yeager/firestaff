#include "theron_v1_startup_ground_frame.h"
#include "theron_v1_startup_low_us_collision_frame.h"


#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_live_jp_far.h"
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
static uint16_t stack(uint8_t sp,unsigned n)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+n)); }
static bool pair(const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned n,uint16_t v)
{
    return b->peek(b->context,stack(sp,n))==(uint8_t)v &&
        b->peek(b->context,stack(sp,n+1u))==(uint8_t)(v>>8u);
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{ ++c->core.sp; return b->read(b->context,stack(c->core.sp,0)); }
static void nz(TheronV1SystemIrq1Cpu *c)
{ c->core.p=(uint8_t)((c->core.p&~0x82u)|(c->a&0x80u)|(c->a?0u:2u)); }
static bool command_frame(const TheronV1HostCpuIrqBus *b,bool jp)
{
    const uint8_t frame[]={jp?0x21:0x27,0x46,0x6a,jp?0x8f:0x91,0x5d,
        jp?0xbc:0xcf,0xcd};
    const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    for (unsigned i=0;i<sizeof frame;i++)
        if (b->peek(b->context,(uint16_t)(0x21ebu+i))!=frame[i]) return false;
    for (unsigned i=0;i<sizeof outer;i++)
        if (b->peek(b->context,(uint16_t)(0x21f3u+i))!=outer[i]) return false;
    return b->peek(b->context,0x4036u)==(jp?0x4au:0x50u);
}
TheronV1StartupFarReturn theron_v1_startup_far_return_step(
    const TheronV1StartupFarSource *s,uint8_t saved,TheronV1SystemIrq1Cpu *c,
    uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t code[]={0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60};
    if(!s || s->tag!=UINT32_C(0x46524152) || !c || !mpr || mpr[2]!=0x68u ||
       (c->core.p&0x20u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_FRET_INVALID;
    uint16_t base=s->wrapper_pc==0x45e0u?0x4625u:s->jp?0x4622u:0x4628u, caller=s->jp?0x41e2u:0x41e5u;
    unsigned off=(uint16_t)(c->core.pc-base);
    if(off!=0 && off!=2 && off!=3 && off!=5 && off!=7) return THERON_START_FRET_INVALID;
    /* The live selected coordinate restores its enclosing $6A bank.
     * The saved bank precedes the complete inline/far caller frame. */
    unsigned live_depth=off<=2u?2u:1u;
    static const uint8_t live_frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool live_coordinate=s->jp && saved==0x6au &&
        mpr[0]==0xffu && mpr[1]==0xf8u && mpr[3]>=0x68u && mpr[3]<=0x87u &&
        mpr[5]==0x70u && mpr[6]==(off<=3u?0x6cu:0x6au) && mpr[7]==0 &&
        c->core.sp==(off<=2u?0xebu:0xecu) &&
        pair(b,c->core.sp,live_depth,0xdb30u) &&
        b->peek(b->context,stack(c->core.sp,live_depth-1u))==saved;
    for(unsigned i=0;live_coordinate && i<sizeof live_frame;i++)
        live_coordinate=b->peek(b->context,stack(c->core.sp,live_depth+2u+i))==live_frame[i];
    if(live_coordinate && off>=5u) {
        const uint8_t call[]={0x20,0xdd,0x45};
        for(unsigned i=0;i<sizeof call;i++)
            if(b->peek(b->context,(uint16_t)(0xdb2cu+i))!=call[i]) live_coordinate=false;
    }
    /* The $4200/$4203 caller selects bank $6A. Its adjusted return
     * is below the saved MPR until the wrapper restores it. */
    bool play=pair(b,c->core.sp,off<=2?2u:1u,s->jp?0x4204u:0x4207u);
    bool finish=pair(b,c->core.sp,off<=2?2u:1u,s->jp?0x420eu:0x4211u);
    bool game=pair(b,c->core.sp,off<=2?2u:1u,0x4049u);
    bool command=saved==0x6eu &&
        (pair(b,c->core.sp,off<=2?2u:1u,0xc45cu) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xc46au) ||
         (!s->jp && pair(b,c->core.sp,off<=2?2u:1u,0xc478u)));
    bool live_jp_glyph=s->jp && saved==0x6cu &&
        pair(b,c->core.sp,off<=2?2u:1u,0x5dedu);
    bool glyph_far=(saved==0x6bu &&
        pair(b,c->core.sp,off<=2?2u:1u,s->jp?0x5dedu:0x5defu)) || live_jp_glyph;
    bool glyph_display=!s->jp && saved==0x6cu &&
        pair(b,c->core.sp,off<=2?2u:1u,0x5defu) &&
        lus_display_glyph_host_frame(b);
    /* The $4912 bitmap exit restores $6A and resumes $DB85.
     * Its adjusted return is distinct from the $DB06/$DB29 callers. */
    bool low_bitmap_second=s->jp && saved==0x6au &&
        pair(b,c->core.sp,off<=2?2u:1u,0xcab5u);
    bool low_us_clip=!s->jp && saved==0x6au &&
        (pair(b,c->core.sp,off<=2?2u:1u,0xcac3u) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xcac8u));
    bool low_bitmap=low_us_clip || low_bitmap_second || (s->jp && saved==0x6au &&
        pair(b,c->core.sp,off<=2?2u:1u,0xcab0u));
    bool low_jp_4911=s->jp && saved==0x6au &&
        pair(b,c->core.sp,off<=2?2u:1u,0xdb84u);
    if(low_jp_4911) {
        static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
            0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        const uint8_t call[]={0x20,0xdd,0x45,0xb0,0x08};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[3]<0x68 || mpr[3]>0x87 ||
           mpr[5]!=0x70 || mpr[6]!=(off<=3?0x69:0x6a) || mpr[7]!=0 ||
           c->core.sp!=(off<=2?0xeb:0xec) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a) ||
           b->peek(b->context,0x4911)!=0xfa || b->peek(b->context,0x4912)!=0x60 ||
           b->peek(b->context,0x4036)!=0x4a)
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21ef+i))!=outer[i])
                return THERON_START_FRET_INVALID;
        for(unsigned i=0;off>=5 && i<sizeof call;i++)
            if(b->peek(b->context,(uint16_t)(0xdb80+i))!=call[i])
                return THERON_START_FRET_INVALID;
        if(b->peek(b->context,0x48fc)!=0x20 ||
           b->peek(b->context,0x48fd)!=0xa8 || b->peek(b->context,0x48fe)!=0x48)
            return THERON_START_FRET_INVALID;
    }
    /* The low-bank JP bitmap returns to the direct $DA22 far call.
     * Its saved $6A precedes the complete selected outer frame. */
    bool low_direct=s->jp && saved==0x6au &&
        (pair(b,c->core.sp,off<=2?2u:1u,0xda26u) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xda33u) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xd9c0u));
    bool jp_bitmap=s->jp && saved==0x6au &&
        (pair(b,c->core.sp,off<=2?2u:1u,0xdb06u) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xdb29u));
    bool glyph_direct=saved==0x6au &&
        pair(b,c->core.sp,off<=2?2u:1u,s->jp?0x5dedu:0x5defu);
    bool command_draw=saved==0x6fu &&
        pair(b,c->core.sp,off<=2?2u:1u,0xd01cu);
    bool reference=pair(b,c->core.sp,off<=2?2u:1u,s->jp?0xd83du:0xd850u);
    unsigned nested_depth=off<=2?2u:1u;
    uint16_t nested_first=s->jp?0xcbb9u:0xcbccu;
    uint16_t nested_second=s->jp?0xcbc3u:0xcbd6u;
    bool scene_first=pair(b,c->core.sp,nested_depth,s->jp?0xcbeau:0xcbfdu);
    bool scene_second=pair(b,c->core.sp,nested_depth,s->jp?0xcbf1u:0xcc04u);
    bool deep=pair(b,c->core.sp,nested_depth,s->jp?0x5d9bu:0x5d9du);
    bool slot_child=saved==0x6au &&
        pair(b,c->core.sp,nested_depth,s->jp?0x5d8fu:0x5d91u) &&
        pair(b,c->core.sp,nested_depth+2u,s->jp?0xcdbcu:0xcdcfu);
    bool selected_slot=pair(b,c->core.sp,nested_depth,s->jp?0xce06u:0xce19u);
    bool selected_c7_child=pair(b,c->core.sp,nested_depth,s->jp?0x492bu:0x4931u);
    bool selected_zero=pair(b,c->core.sp,nested_depth,s->jp?0xc7e9u:0xc7f7u);
    bool selected_next=pair(b,c->core.sp,nested_depth,s->jp?0xce0bu:0xce1eu);
    bool target_first=pair(b,c->core.sp,nested_depth,s->jp?0xcc0du:0xcc20u);
    bool target_second=pair(b,c->core.sp,nested_depth,s->jp?0xcc14u:0xcc27u);
    bool selected_cde=pair(b,c->core.sp,nested_depth,s->jp?0xd85cu:0xd86fu);
    bool target_third=pair(b,c->core.sp,nested_depth,s->jp?0xcc1cu:0xcc2fu);
    bool sprite=pair(b,c->core.sp,nested_depth,s->jp?0x5dd7u:0x5dd9u);
    bool sprite_child=pair(b,c->core.sp,nested_depth,s->jp?0x49ffu:0x4a05u) ||
                      pair(b,c->core.sp,nested_depth,s->jp?0x4a05u:0x4a0bu);
    bool object_first=pair(b,c->core.sp,nested_depth,0xcf31u);
    bool object_inner=pair(b,c->core.sp,nested_depth,s->jp?0x5da1u:0x5da3u);
    bool selected_direction=object_inner &&
        pair(b,c->core.sp,nested_depth+2u,s->jp?0xd665u:0xd678u) &&
        pair(b,c->core.sp,nested_depth+4u,s->jp?0xd81du:0xd830u);
    bool object_last=pair(b,c->core.sp,nested_depth,s->jp?0xd699u:0xd6acu);
    bool object_5d50=pair(b,c->core.sp,nested_depth,s->jp?0x5d54u:0x5d56u);
    bool object_cf57=pair(b,c->core.sp,nested_depth,0xcf5bu);
    bool object_lookup=pair(b,c->core.sp,nested_depth,0xd762u);
    bool object_tail=pair(b,c->core.sp,nested_depth,0xd308u);
    bool object=object_5d50 || object_cf57 || object_first || object_inner || object_last || object_tail || object_lookup;
    bool nested=object || selected_slot || selected_next || selected_zero || selected_c7_child || selected_cde || target_first || target_second || target_third || pair(b,c->core.sp,nested_depth,nested_first) ||
        pair(b,c->core.sp,nested_depth,nested_second) || scene_first || scene_second;
    uint8_t nested_bank=object_5d50?0x6au:object_cf57?0x6au:object_lookup?0x6au:object_tail?0x6eu:object_first?0x6au:(selected_cde || target_second || target_third || selected_next || selected_zero || selected_c7_child)?0x6bu:(target_first || selected_slot)?0x6du:deep?0x6eu:scene_first?0x6du:0x6cu;
    /* The selected sprite remaps MPR6 to $69 before its inline RTS.
     * Its enclosing $4622/$4628 wrapper still restores the saved $6B.
     * Admit that bank only for the selected caller's live RTS and frame. */
    bool selected_sprite_return=selected_zero && saved==0x6bu &&
        mpr[6]==0x69u && off<=3u &&
        c->core.sp==(off<=2u?0xe8u:0xe9u) &&
        b->peek(b->context,s->jp?0x4957u:0x495du)==0x60u &&
        theron_v1_startup_selected_c7_frame(b,c->core.sp,nested_depth+1u,s->jp);
    bool low_collision=!s->jp && saved==0x6au &&
        pair(b,c->core.sp,off<=2?2u:1u,0x5defu) &&
        lus_collision_host_frame(b);
    if(low_collision) {
        unsigned d=off<=2?2u:1u;
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[3]!=0x6f ||
           mpr[5]!=0x71 || mpr[7]!=0 || mpr[6]!=(off<=3?0x6du:0x6au) ||
           c->core.sp!=(off<=2?0xdeu:0xdfu) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a) ||
           !pair(b,c->core.sp,d+2u,0xa293u)) return THERON_START_FRET_INVALID;
    }
    /* $4B88 returns through $4628 to the second $C656 far call.
     * The saved bank precedes $C65A/$C6C0 and the live $DBBF frame. */
    bool low_us_draw=!s->jp && saved==0x6au &&
        pair(b,c->core.sp,off<=2?2u:1u,0xc65au);
    if(low_us_draw) {
        static const uint8_t outer[]={0xc0,0xc6,0xbf,0xdb,0x7d,0x45,0x6f,0xce,
            0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        const uint8_t call[]={0x20,0xe3,0x45,0x23,0x0b,0xa9,0x01,0x8d,0xfb,0x2e,0x60};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
           mpr[3]<0x68 || mpr[3]>0x87 || mpr[5]!=0x70 || mpr[7]!=0 ||
           mpr[6]!=(off<=3?0x69:0x6a) ||
           c->core.sp!=(off<=2?0xe7:0xe8) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a))
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=outer[i])
                return THERON_START_FRET_INVALID;
        for(unsigned i=0;off>=5 && i<sizeof call;i++)
            if(b->peek(b->context,(uint16_t)(0xc656u+i))!=call[i])
                return THERON_START_FRET_INVALID;
    }
    bool low_us_direct=!s->jp && saved==0x6au &&
        (pair(b,c->core.sp,off<=2?2u:1u,0xda39u) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xda46u) ||
         pair(b,c->core.sp,off<=2?2u:1u,0xd9d3u));
    unsigned loop_depth=off<=2?2u:1u;
    bool low_loop=!s->jp && saved==0x6au &&
        (pair(b,c->core.sp,loop_depth,0xdb19u) ||
         pair(b,c->core.sp,loop_depth,0xdb3cu) ||
         pair(b,c->core.sp,loop_depth,0xdb43u) ||
         pair(b,c->core.sp,loop_depth,0xdb97u) ||
         pair(b,c->core.sp,loop_depth,0xdbbau) ||
         pair(b,c->core.sp,loop_depth,0xdbd7u));
    if(low_loop) {
        uint16_t call=pair(b,c->core.sp,loop_depth,0xdb19u)?0xdb15u:
            pair(b,c->core.sp,loop_depth,0xdb3cu)?0xdb38u:
            pair(b,c->core.sp,loop_depth,0xdb43u)?0xdb3fu:
            pair(b,c->core.sp,loop_depth,0xdbd7u)?0xdbd3u:
            pair(b,c->core.sp,loop_depth,0xdbbau)?0xdbb6u:0xdb93u;
        static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
            0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        const uint8_t code[]={0x20,0xe3,0x45,call==0xdbb6u?0xf2:call==0xdbd3u?0x85:call==0xdb3fu?0x3f:call==0xdb93u?0xb6:0x99,
            call==0xdbb6u?0x91:call==0xdbd3u?0x6c:call==0xdb3fu?0x91:call==0xdb93u?0x08:0x0a};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
           ((mpr[3]<0x68 || mpr[3]>0x87) &&
            ((call!=0xdb93u && call!=0xdbb6u) || mpr[3]!=(uint8_t)(
                b->peek(b->context,0x2000)+b->peek(b->context,0x209f)) ||
             mpr[4]!=(uint8_t)(mpr[3]+1u))) || mpr[7]!=0 ||
           (mpr[6]!=(off<=3?((call==0xdb3fu || call==0xdbb6u)?0x6cu:call==0xdbd3u?0x6bu:0x6au):0x6au) &&
            !(off<=3 && call==0xdb93u && mpr[6]==0x69u)) ||
           c->core.sp!=(off<=2?0xebu:0xecu) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a))
            return THERON_START_FRET_INVALID;
        if(call==0xdbb6u &&
           (mpr[3]!=(uint8_t)(b->peek(b->context,0x2000)+b->peek(b->context,0x209f)) ||
            mpr[4]!=(uint8_t)(mpr[3]+1u))) return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21efu+i))!=outer[i])
                return THERON_START_FRET_INVALID;
        for(unsigned i=0;off>=5 && i<sizeof code;i++)
            if(b->peek(b->context,(uint16_t)(call+i))!=code[i])
                return THERON_START_FRET_INVALID;
    }
    bool low_us_bat=low_us_direct && pair(b,c->core.sp,off<=2?2u:1u,0xd9d3u);
    if (low_bitmap) {
        static const uint8_t outer[]={0xa7,0xc6,0xac,0xdb,0x77,0x45,0x5c,0xce,
            0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        static const uint8_t us[]={0xba,0xc6,0xbf,0xdb,0x7d,0x45,0x6f,0xce,
            0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        unsigned d=off<=2?2u:1u;
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[3]<0x68 || mpr[3]>0x87 ||
           mpr[5]!=0x70 || mpr[7]!=0 || mpr[6]!=(off<=3?((low_bitmap_second || (low_us_clip && pair(b,c->core.sp,off<=2?2u:1u,0xcac8u)))?0x6b:0x6d):0x6a) ||
           c->core.sp!=(off<=2?0xe7:0xe8) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=saved) ||
           b->peek(b->context,0x4036)!=(low_us_clip?0x50:0x4a)) return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,stack(c->core.sp,d+2u+i))!=(low_us_clip?us[i]:outer[i]))
                return THERON_START_FRET_INVALID;
        if(low_us_clip && off>=5) {
            bool second=pair(b,c->core.sp,1u,0xcac8u);
            const uint8_t call[]={0x20,0xe3,0x45,second?0x2f:0x65,second?0x72:0xb7};
            for(unsigned i=0;i<sizeof call;i++)
                if(b->peek(b->context,(uint16_t)((second?0xcac4u:0xcabfu)+i))!=call[i])
                    return THERON_START_FRET_INVALID;
        }
        if(!low_us_clip && off>=5 && (b->peek(b->context,0xcaac)!=0x20 ||
           b->peek(b->context,0xcab1)!=0x20)) return THERON_START_FRET_INVALID;
    } else if (low_us_bat) {
        static const uint8_t outer[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0x6f,0xce,
            0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        const uint8_t code[]={0x20,0xe3,0x45,0x31,0x0e};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[5]!=0x70 ||
           mpr[7]!=0 || mpr[6]!=(off<=3?0x69u:0x6au) ||
           c->core.sp!=(off<=2?0xe7u:0xe8u) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a) ||
           b->peek(b->context,0x4036)!=0x50) return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=outer[i]) return THERON_START_FRET_INVALID;
        for(unsigned i=0;off>=5 && i<sizeof code;i++)
            if(b->peek(b->context,(uint16_t)(0xd9cfu+i))!=code[i]) return THERON_START_FRET_INVALID;
    } else if (low_us_direct) {
        static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
            0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        bool second=pair(b,c->core.sp,off<=2?2u:1u,0xda46u);
        uint16_t call=second?0xda42u:0xda35u;
        const uint8_t code[]={0x20,0xe3,0x45,0x31,0x0e};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[5]!=0x70 ||
           mpr[7]!=0 || mpr[6]!=(off<=3?0x69u:0x6au) ||
           c->core.sp!=(off<=2?0xebu:0xecu) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a) ||
           b->peek(b->context,0x4036)!=0x50) return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21efu+i))!=outer[i])
                return THERON_START_FRET_INVALID;
        for(unsigned i=0;off>=5 && i<sizeof code;i++)
            if(b->peek(b->context,(uint16_t)(call+i))!=code[i])
                return THERON_START_FRET_INVALID;
    } else if (low_direct && pair(b,c->core.sp,off<=2?2u:1u,0xd9c0u)) {
        static const uint8_t outer[]={0x77,0x45,0xe8,0xda,0x77,0x45,0x5c,0xce,
            0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        const uint8_t code[]={0xa9,4,0x20,0xdd,0x45,0x2c,0x0e,0xa6,0xbb,0x60};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[5]!=0x70 ||
           mpr[7]!=0 || mpr[6]!=(off<=3?0x69:0x6a) ||
           c->core.sp!=(off<=2?0xe7:0xe8) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a))
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21ebu+i))!=outer[i])
                return THERON_START_FRET_INVALID;
        for(unsigned i=0;off>=5 && i<sizeof code;i++)
            if(b->peek(b->context,(uint16_t)(0xd9bau+i))!=code[i])
                return THERON_START_FRET_INVALID;
    } else if (low_direct) {
        unsigned d=off<=2?2u:1u;
        static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
            0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[7]!=0 ||
           mpr[6]!=(off<=3?0x69u:0x6au) ||
           c->core.sp!=(off<=2?0xebu:0xecu) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a))
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21efu+i))!=outer[i])
                return THERON_START_FRET_INVALID;
        if(off>=5 && pair(b,c->core.sp,off<=2?2u:1u,0xda33u) &&
           (b->peek(b->context,0xda2f)!=0x20 || b->peek(b->context,0xda30)!=0xdd ||
            b->peek(b->context,0xda31)!=0x45 || b->peek(b->context,0xda32)!=0x2c ||
            b->peek(b->context,0xda33)!=0x0e)) return THERON_START_FRET_INVALID;
        if(off>=5 && !pair(b,c->core.sp,off<=2?2u:1u,0xda33u) && (b->peek(b->context,0xda22)!=0x20 ||
            b->peek(b->context,0xda23)!=0xdd || b->peek(b->context,0xda24)!=0x45 ||
            b->peek(b->context,0xda25)!=0x2c || b->peek(b->context,0xda26)!=0x0e))
            return THERON_START_FRET_INVALID;
        (void)d;
    } else if (low_collision) {
        /* The low-US list frame was checked above. */
    } else if (glyph_direct) {
        if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[7]!=0 ||
            mpr[6]!=(off<=3?0x6du:0x6au) ||
            c->core.sp!=(off<=2?0xedu:0xeeu) ||
            !pair(b,c->core.sp,(off<=2?2u:1u)+2u,s->jp?0xce18u:0xce2bu) ||
            !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,(off<=2?2u:1u)+3u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (glyph_display) {
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
           mpr[3]<0x68 || mpr[3]>0x87 || mpr[5]!=0x71 || mpr[7]!=0 ||
           mpr[6]!=(off<=3?0x6du:0x6cu) ||
           (c->core.sp!=(off<=2?0xceu:0xcfu) &&
            c->core.sp!=(off<=2?0xd1u:0xd2u)) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6cu))
            return THERON_START_FRET_INVALID;
    } else if (!s->jp && saved==0x6cu &&
        c->core.sp==(off<=2?0xd0u:0xd1u) &&
        pair(b,c->core.sp,off<=2?4u:3u,0xa293u)) {
        static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
          0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
          0x7d,0x45,0x27,0x46,0x69,0x07};
        unsigned n=off<=2?2u:1u;
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 ||
           mpr[3]<0x68 || mpr[3]>0x87 || mpr[5]!=0x71 || mpr[7]!=0 ||
           mpr[6]!=(off<=3?0x6du:0x6cu) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6c) ||
           !pair(b,c->core.sp,n,0x5defu) ||
           !pair(b,c->core.sp,n+2u,0xa293u) ||
           !pair(b,c->core.sp,n+4u,0xa11du) ||
           !pair(b,c->core.sp,n+7u,0xa331u) ||
           !pair(b,c->core.sp,n+10u,0x5e7au) ||
           b->peek(b->context,0x4036u)!=0x50u) return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21e4u+i))!=outer[i])
                return THERON_START_FRET_INVALID;
    } else if (glyph_far && !s->jp && pair(b,c->core.sp,off<=2?4u:3u,0xa293u) &&
        (pair(b,c->core.sp,off<=2?6u:5u,0xa32bu) ||
         pair(b,c->core.sp,off<=2?6u:5u,0xa33fu))) {
        /* Direct US second-list glyph, without the optional $A11D frame. */
        static const uint8_t outer[]={0x7d,0x45,0x2a,0xc8,0x7d,0x45,0x27,0x46,
            0x6a,0x1e,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,
            0x69,0x07,0x42,0x3f,0x40};
        unsigned d=off<=2?2u:1u;
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x68 || mpr[3]!=0x6b ||
           mpr[5]!=0x71 || mpr[7]!=0 || mpr[6]!=(off<=3?0x6du:0x6bu) ||
           c->core.sp!=(off<=2?0xd7u:0xd8u) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6b) ||
           !pair(b,c->core.sp,d,0x5defu) ||
           !pair(b,c->core.sp,d+2u,0xa293u) ||
           !pair(b,c->core.sp,d+7u,0x5e7au) ||
           b->peek(b->context,0x4036u)!=0x50u ||
           b->peek(b->context,0x5debu)!=0x20u ||
           b->peek(b->context,0x5decu)!=0xe3u ||
           b->peek(b->context,0x5dedu)!=0x45u ||
           b->peek(b->context,0x5deeu)!=0x67u ||
           b->peek(b->context,0x5defu)!=0xbau)
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof outer;i++)
            if(b->peek(b->context,(uint16_t)(0x21e8u+i))!=outer[i])
                return THERON_START_FRET_INVALID;
    } else if (live_jp_glyph) {
        if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[5]!=0x71 || mpr[7]!=0 ||
            mpr[6]!=(off<=3?0x6du:0x6cu) ||
            c->core.sp!=(off<=2?0xcfu:0xd0u) ||
            (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6cu) ||
            !live_jp_far_host_frame(b)) return THERON_START_FRET_INVALID;
    } else if (glyph_far) {
        uint8_t lo,hi;
        if (mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[5]!=0x71 || mpr[7]!=0 ||
            mpr[6]!=(off<=3?0x6du:saved) ||
            (c->core.sp!=0xd4u && c->core.sp!=0xd7u && c->core.sp!=0xd5u &&
             c->core.sp!=0xd8u && c->core.sp!=0xd6u && c->core.sp!=0xd9u) ||
            !pair(b,c->core.sp,nested_depth+2u,s->jp?0xa417u:0xa293u) ||
            !pair(b,c->core.sp,nested_depth+4u,s->jp?0xa12eu:0xa11du))
            return THERON_START_FRET_INVALID;
        lo=b->peek(b->context,stack(c->core.sp,nested_depth+7u));
        hi=b->peek(b->context,stack(c->core.sp,nested_depth+8u));
        uint16_t call=(uint16_t)((lo|((unsigned)hi<<8u))-2u);
        if (b->peek(b->context,call)!=0x20 ||
            b->peek(b->context,(uint16_t)(call+1u))!=(s->jp?0x20:0x10) ||
            b->peek(b->context,(uint16_t)(call+2u))!=0xa1)
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<8;i++) {
            const uint8_t expected[]={0x9c,0x73,0x28,0x20,s->jp?0xdd:0xe3,0x45,
                                      s->jp?0x2c:0x67,0xba};
            if(b->peek(b->context,(uint16_t)((s->jp?0x5de6u:0x5de8u)+i))!=expected[i])
                return THERON_START_FRET_INVALID;
        }
    }
    if (jp_bitmap) {
        static const uint8_t frame[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
            0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        const uint8_t call[]={0x20,0xdd,0x45,0x93,0x0a};
        const uint8_t bitmap[]={0x20,0x4a,0xba};
        if(mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[5]!=0x70 ||
           mpr[6]!=0x6a || mpr[7]!=0 || b->peek(b->context,0x4036)!=0x4a ||
           c->core.sp!=(off<=2?0xebu:0xecu) ||
           (off<=2 && b->peek(b->context,stack(c->core.sp,1))!=0x6a))
            return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof frame;i++)
            if(b->peek(b->context,(uint16_t)(0x21efu+i))!=frame[i])
                return THERON_START_FRET_INVALID;
        uint16_t caller=pair(b,c->core.sp,off<=2?2u:1u,0xdb29u)?0xdb25u:0xdb02u;
        for(unsigned i=0;i<sizeof call;i++)
            if(b->peek(b->context,(uint16_t)(caller+i))!=call[i])
                return THERON_START_FRET_INVALID;
        for(unsigned i=0;i<sizeof bitmap;i++)
            if(b->peek(b->context,(uint16_t)(0x4aa3u+i))!=bitmap[i])
                return THERON_START_FRET_INVALID;
    }
    if (low_us_draw || low_bitmap || live_coordinate || low_jp_4911 || jp_bitmap || low_loop || low_direct || low_us_direct || low_collision || glyph_far || glyph_display || glyph_direct ||
        (!s->jp && saved==0x6cu &&
         c->core.sp==(off<=2?0xd0u:0xd1u) &&
         pair(b,c->core.sp,off<=2?4u:3u,0xa293u) &&
         pair(b,c->core.sp,off<=2?6u:5u,0xa11du))) {
        /* The glyph caller and its enclosing mapper frames were checked above. */
    } else if (command_draw) {
        unsigned d=off<=2?2u:1u;
        if (mpr[0]!=0xffu || mpr[1]!=0xf8u || mpr[3]<0x68u || mpr[3]>0x87u ||
            mpr[7]!=0 || mpr[6]!=(off<=3?0x6eu:saved) ||
            c->core.sp!=(off<=2?0xd8u:0xd9u) ||
            !pair(b,c->core.sp,d+2u,s->jp?0x4577u:0x457du) ||
            !pair(b,c->core.sp,d+4u,0xd0a9u)) return THERON_START_FRET_INVALID;
    } else if (command) {
        if (mpr[0]!=0xffu || mpr[1]!=0xf8u || mpr[3]<0x68u ||
            mpr[3]>0x87u || mpr[7]!=0 ||
            mpr[6]!=(off<=3?0x6fu:saved) ||
            c->core.sp!=(off<=2?0xe3u:0xe4u) || !command_frame(b,s->jp))
            return THERON_START_FRET_INVALID;
    } else if(!low_bitmap && !live_coordinate && !low_jp_4911 && !selected_sprite_return &&
       mpr[6]!=(off<=3?(reference?0x6eu:selected_direction?0x6cu:sprite?0x69u:slot_child?0x6eu:deep?nested_bank:nested?nested_bank:play?0x6au:0x6du):saved))
        return THERON_START_FRET_INVALID;
    for(unsigned i=0;i<sizeof code;++i)
        if(s->wrapper[0x45u+i]!=code[i] || b->peek(b->context,(uint16_t)(base+i))!=code[i])
            return THERON_START_FRET_INVALID;
    uint8_t sp=c->core.sp;
    unsigned depth=off<=2 ? 2u : 1u;
    if(off<=2 && b->peek(b->context,stack(sp,1))!=saved)
        return THERON_START_FRET_INVALID;
    if (low_us_draw || low_bitmap || live_coordinate || low_jp_4911 || jp_bitmap || low_loop || low_direct || low_us_direct || low_collision || glyph_far || glyph_display || glyph_direct ||
        (!s->jp && saved==0x6cu &&
         c->core.sp==(off<=2?0xd0u:0xd1u) &&
         pair(b,c->core.sp,off<=2?4u:3u,0xa293u) &&
         pair(b,c->core.sp,off<=2?6u:5u,0xa11du))) {
        /* Caller and mapper source were validated above. */
    } else if (command_draw) {
        const uint8_t call[]={0x20,s->jp?0xdd:0xe3,0x45,0x24,0xce};
        for (unsigned i=0;off>=5u && i<sizeof call;i++)
            if (b->peek(b->context,(uint16_t)(0xd018u+i))!=call[i])
                return THERON_START_FRET_INVALID;
    } else if (command) {
        uint16_t pc=pair(b,sp,depth,0xc45cu)?0xc458u:pair(b,sp,depth,0xc46au)?0xc466u:0xc474u;
        const uint8_t call[]={0x20,s->jp?0xdd:0xe3,0x45,
            pc==0xc458u?0xc3:pc==0xc466u?0x7f:0xb0,pc==0xc458u?0xfa:0xf0};
        /* The caller is visible only after TAM restores MPR6. */
        for (unsigned i=0;off>=5u && i<sizeof call;i++)
            if (b->peek(b->context,(uint16_t)(pc+i))!=call[i])
                return THERON_START_FRET_INVALID;
    } else if (selected_direction) {
        if (saved!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
            !theron_v1_startup_reference_far_frame(b,sp,depth+5u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (reference) {
        if (saved!=0x6au || (uint8_t)(sp+depth+14u)!=0xffu ||
            !theron_v1_startup_reference_far_frame(b,sp,depth+1u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (sprite_child) {
        if (saved!=0x69u ||
            !startup_sprite_pair(b,0xe8u,1u,s->jp?0x4621u:0x4627u) ||
            !startup_sprite_byte(b,0xe8u,3u,0x6bu) ||
            !startup_sprite_pair(b,0xe8u,4u,s->jp?0x5dd7u:0x5dd9u) ||
            !startup_sprite_parent(b,s->jp,0xe8u,6u))
            return THERON_START_FRET_INVALID;
    } else if (sprite) {
        if (saved!=0x6bu || !startup_sprite_parent(b,s->jp,sp,depth+2u))
            return THERON_START_FRET_INVALID;
    } else if (object_5d50) {
        if (saved!=0x6du || !pair(b,sp,depth+2u,0xcf6cu) ||
            !startup_object_parent(b,s->jp,sp,depth+4u,0u))
            return THERON_START_FRET_INVALID;
    } else if (object_cf57) {
        if (saved!=0x6du || !startup_object_parent(b,s->jp,sp,depth+2u,0u))
            return THERON_START_FRET_INVALID;
    } else if (object_lookup) {
        uint8_t parent_sp=(uint8_t)(sp+nested_depth+1u);
        if (saved!=0x6eu ||
            (!(s->jp && startup_object_low_lookup_parent(b,parent_sp)) &&
             !startup_object_lookup_parent(b,s->jp,parent_sp)))
            return THERON_START_FRET_INVALID;
    } else if (object_last && startup_object_pair(b,sp,depth+3u,
                   s->jp?0xd81du:0xd830u)) {
        if (saved!=0x6au || !startup_object_selected_parent(b,s->jp,sp,depth+3u))
            return THERON_START_FRET_INVALID;
    } else if (object_tail && s->jp && pair(b,sp,depth+8u,0xd699u)) {
        if (saved!=0x6cu ||
            !pair(b,sp,depth+3u,0x4577u) ||
            !pair(b,sp,depth+5u,0x4621u) ||
            b->peek(b->context,stack(sp,depth+7u))!=0x6au ||
            !pair(b,sp,depth+8u,0xd699u) ||
            !pair(b,sp,depth+11u,0xdb5du) ||
            !pair(b,sp,depth+13u,0x4577u) ||
            !pair(b,sp,depth+15u,0xce5cu) ||
            !pair(b,sp,depth+17u,0x4577u) ||
            !pair(b,sp,depth+19u,0xcca9u) ||
            !pair(b,sp,depth+21u,0x4577u) ||
            !pair(b,sp,depth+23u,0x4621u) ||
            b->peek(b->context,stack(sp,depth+25u))!=0x69u ||
            !pair(b,sp,depth+26u,0x4204u) ||
            !pair(b,sp,depth+28u,0x403fu))
            return THERON_START_FRET_INVALID;
    } else if (object_tail) {
        if (saved!=0x6cu || !pair(b,sp,nested_depth+3u,s->jp?0x4577u:0x457du) ||
            !startup_object_direction_parent(b,s->jp,sp,nested_depth+5u))
            return THERON_START_FRET_INVALID;
    } else if (object) {
        unsigned kind=object_first?0u:object_inner?1u:2u;
        uint8_t expected_saved=kind==0u?0x6du:0x6au;
        if (saved!=expected_saved ||
            !startup_object_parent(b,s->jp,sp,depth+2u,kind))
            return THERON_START_FRET_INVALID;
    } else if (slot_child) {
        if (saved!=0x6au || (off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !pair(b,sp,depth+2u,s->jp?0xcdbcu:0xcdcfu) ||
            !pair(b,sp,depth+5u,s->jp?0x4577u:0x457du) ||
            !pair(b,sp,depth+7u,s->jp?0xcca9u:0xccbcu) ||
            !pair(b,sp,depth+9u,s->jp?0x4577u:0x457du) ||
            !pair(b,sp,depth+11u,s->jp?0x4621u:0x4627u) ||
            b->peek(b->context,stack(sp,depth+13u))!=0x69u ||
            !pair(b,sp,depth+14u,s->jp?0x4204u:0x4207u) ||
            !pair(b,sp,depth+16u,0x403fu)) return THERON_START_FRET_INVALID;
    } else if (deep && !s->jp && saved==0x6au &&
        pair(b,sp,depth+2u,0xda90u)) {
        if ((off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !low_us_host_frame(b,sp,depth+1u) ||
            b->peek(b->context,0x5d99)!=0x20 || b->peek(b->context,0x5d9a)!=0xe3 ||
            b->peek(b->context,0x5d9b)!=0x45 || b->peek(b->context,0x5d9c)!=0xb3 ||
            b->peek(b->context,0x5d9d)!=0xdd) return THERON_START_FRET_INVALID;
    } else if (deep && s->jp && saved==0x6au &&
        pair(b,sp,depth+2u,0xda7du)) {
        if ((off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !low_jp_host_frame(b,sp,depth+1u) ||
            b->peek(b->context,0x5d97)!=0x20 || b->peek(b->context,0x5d98)!=0xdd ||
            b->peek(b->context,0x5d99)!=0x45 || b->peek(b->context,0x5d9a)!=0xb3 ||
            b->peek(b->context,0x5d9b)!=0xdd) return THERON_START_FRET_INVALID;
    } else if (deep && saved==0x6au &&
        pair(b,sp,depth+2u,s->jp?0xce3bu:0xce4eu)) {
        if ((off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !theron_v1_startup_selected_slot_far_frame(b,sp,depth+3u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (deep && saved==0x6bu) {
        /* The ground band's $5D97 call returns through a different
         * synthetic frame from the older selected-slot caller. */
        if ((off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !pair(b,sp,depth+2u,s->jp?0xc763u:0xc771u) ||
            !pair(b,sp,depth+4u,s->jp?0x4577u:0x457du) ||
            !pair(b,sp,depth+6u,s->jp?0xc810u:0xc81eu) ||
            !theron_v1_startup_selected_c7_frame(b,sp,depth+7u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (deep) {
        uint16_t trampoline=s->jp?0x4577u:0x457du;
        uint16_t outer=s->wrapper_pc==0x45e0u?0x4624u:s->jp?0x4621u:0x4627u;
        uint16_t resumed=s->jp?0x4204u:0x4207u;
        if (saved!=0x6cu || !pair(b,sp,depth+2u,0xd569u) ||
            !pair(b,sp,depth+4u,trampoline) ||
            !pair(b,sp,depth+6u,outer) ||
            b->peek(b->context,stack(sp,depth+8u))!=0x6au ||
            !(pair(b,sp,depth+9u,s->jp?0xcbefu:0xcc04u) ||
              (s->jp && pair(b,sp,depth+9u,0xcbf1u))) ||
            !pair(b,sp,depth+11u,trampoline) ||
            !pair(b,sp,depth+13u,outer) ||
            b->peek(b->context,stack(sp,depth+15u))!=0x69u ||
            !pair(b,sp,depth+16u,resumed) || !pair(b,sp,depth+18u,0x403fu))
            return THERON_START_FRET_INVALID;
    } else if (selected_c7_child) {
        if (saved!=0x6bu || (off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !pair(b,sp,depth+2u,s->jp?0x4621u:0x4627u) ||
            b->peek(b->context,stack(sp,depth+4u))!=0x6bu ||
            !pair(b,sp,depth+5u,s->jp?0xc7e9u:0xc7f7u) ||
            !theron_v1_startup_selected_c7_frame(b,sp,depth+6u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (selected_zero) {
        if (saved!=0x6bu || (off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !theron_v1_startup_selected_c7_frame(b,sp,depth+1u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (selected_slot || selected_next) {
        if (saved!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
            (off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !theron_v1_startup_selected_slot_far_frame(b,sp,depth+1u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (selected_cde) {
        if (saved!=0x6au || mpr[3]<0x68u || mpr[3]>0x87u ||
            (off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !theron_v1_startup_reference_far_frame(b,sp,depth+1u,s->jp))
            return THERON_START_FRET_INVALID;
    } else if (nested) {
        uint16_t trampoline=s->jp?0x4577u:0x457du;
        uint16_t outer=s->wrapper_pc==0x45e0u?0x4624u:s->jp?0x4621u:0x4627u;
        uint16_t resumed=s->jp?0x4204u:0x4207u;
        if (saved!=0x6au || (off<=2 && b->peek(b->context,stack(sp,1))!=saved) ||
            !pair(b,sp,depth+2u,trampoline) ||
            !pair(b,sp,depth+4u,outer) ||
            b->peek(b->context,stack(sp,depth+6u))!=0x69u ||
            !pair(b,sp,depth+7u,resumed) ||
            !pair(b,sp,depth+9u,0x403fu)) return THERON_START_FRET_INVALID;
    } else if (pair(b,sp,depth,0x415du)) {
        if (!pair(b,sp,depth+2u,s->jp?0x41e8u:0x41ebu) ||
            !pair(b,sp,depth+4u,0x403fu)) return THERON_START_FRET_INVALID;
    } else if(game) {
        /* $4045 is reached by a branch, with no enclosing JSR frame. */
        if ((uint8_t)(sp+depth+1u)!=0xffu) return THERON_START_FRET_INVALID;
    } else if(finish || pair(b,sp,depth,s->jp?0x4204u:0x4207u)) {
        if (!pair(b,sp,depth+2u,0x403fu)) return THERON_START_FRET_INVALID;
    } else if(!pair(b,sp,depth,caller) && !pair(b,sp,depth,0x41abu))
        return THERON_START_FRET_INVALID;
    switch(off) {
    case 0: b->write(b->context,0x20d8u,c->a); c->core.pc+=2; break;
    case 2: c->a=pull(c,b); nz(c); c->core.pc++; break;
    case 3:
        if(c->a!=saved) return THERON_START_FRET_INVALID;
        mpr[6]=c->a; c->core.pc+=2; break;
    case 5: c->a=b->read(b->context,0x20d8u); nz(c); c->core.pc+=2; break;
    case 7: {
        uint16_t ret=pull(c,b); ret|=(uint16_t)pull(c,b)<<8u;
        c->core.pc=(uint16_t)(ret+1u); return THERON_START_FRET_CALLER;
    }
    default: return THERON_START_FRET_INVALID;
    }
    return THERON_START_FRET_STEP;
}

bool theron_v1_startup_sprite_resume_step(bool jp,TheronV1SystemIrq1Cpu *c,
    const TheronV1HostCpuIrqBus *b)
{
 if(!c || !b || !b->peek || !b->read ||
    (c->core.p&0x28u) || c->core.pc!=(jp?0x5dd8u:0x5ddau) ||
    c->core.sp!=0xedu || b->peek(b->context,c->core.pc)!=0x60u ||
    !startup_sprite_parent(b,jp,c->core.sp,1u)) return false;
 uint16_t ret=pull(c,b); ret|=(uint16_t)pull(c,b)<<8u;
 c->core.pc=(uint16_t)(ret+1u); return true;
}

bool theron_v1_startup_selected_next_resume(const TheronV1StartupFarSource *s,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if (!s || s->tag!=UINT32_C(0x46524152) || !c || !mpr || !b || !b->peek ||
        (c->core.p&0x28u) || c->core.pc!=(s->jp?0xce0cu:0xce1fu) ||
        c->core.sp!=0xf2u || mpr[0]!=0xffu || mpr[1]!=0xf8u || mpr[2]!=0x68u ||
        mpr[3]<0x68u || mpr[3]>0x87u || mpr[6]!=0x6au || mpr[7]!=0u ||
        !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,0u,s->jp))
        return false;
    for (unsigned i=0;i<sizeof s->selected_next_resume;i++)
        if (b->peek(b->context,(uint16_t)(c->core.pc+i))!=s->selected_next_resume[i])
            return false;
    if (s->selected_next_resume[0]!=0x80u || s->selected_next_resume[1]!=0x08u)
        return false;
    c->core.pc=(uint16_t)(c->core.pc+2u+s->selected_next_resume[1]);
    return true;
}

/* The selected slot calls the mapper directly after its branch. The
 * mapper's far gateway remains the next owner after STZ. */
bool theron_v1_startup_selected_mapper_step(const TheronV1StartupFarSource *s,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b,
    unsigned *cycles)
{
    if (!s || s->tag!=UINT32_C(0x46524152) || !c || !mpr || !b || !b->peek ||
        !b->write || !cycles || (c->core.p&0x28u) || mpr[0]!=0xffu ||
        mpr[1]!=0xf8u || mpr[2]!=0x68u || mpr[3]<0x68u ||
        mpr[3]>0x87u || mpr[6]!=0x6au || mpr[7]!=0u) return false;
    uint16_t caller=s->jp?0xce16u:0xce29u, mapper=s->jp?0x5de6u:0x5de8u;
    if (c->core.pc!=caller && c->core.pc!=mapper) return false;
    if (c->core.sp!=(c->core.pc==caller?0xf2u:0xf0u) ||
        !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,
            c->core.pc==caller?0u:2u,s->jp)) return false;
    if (c->core.pc==mapper && !pair(b,c->core.sp,1u,(uint16_t)(caller+2u)))
        return false;
    const uint8_t jsr[]={0x20,s->jp?0xe6:0xe8,0x5d};
    for (unsigned i=0;i<sizeof jsr;i++)
        if (b->peek(b->context,(uint16_t)(caller+i))!=jsr[i]) return false;
    for (unsigned i=0;i<sizeof s->selected_next_mapper;i++)
        if (b->peek(b->context,(uint16_t)(mapper+i))!=s->selected_next_mapper[i])
            return false;
    if (c->core.pc==caller) {
        uint16_t ret=(uint16_t)(caller+2u);
        b->write(b->context,stack(c->core.sp,0),(uint8_t)(ret>>8u)); --c->core.sp;
        b->write(b->context,stack(c->core.sp,0),(uint8_t)ret); --c->core.sp;
        c->core.pc=mapper; *cycles=7;
    } else {
        b->write(b->context,0x2873u,0); c->core.pc=(uint16_t)(mapper+3u); *cycles=5;
    }
    return true;
}

/* The selected glyph's far trampoline resumes after its inline descriptor.
 * The US mapper copies three overlapping bytes, then clears a fourth. */
static bool selected_glyph_resume_frame(const TheronV1StartupFarSource *s,
    const TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *b)
{
    if (!s || s->tag!=UINT32_C(0x46524152) || !c || !mpr || !b ||
        !b->peek || !b->read || !b->write || (c->core.p&0x28u) ||
        c->core.sp!=0xf0u || mpr[0]!=0xff || mpr[1]!=0xf8 ||
        mpr[2]!=0x68 || mpr[3]<0x68 || mpr[3]>0x87 ||
        mpr[5]<0x68 || mpr[5]>0x87 || mpr[6]!=0x6a || mpr[7]!=0 ||
        !pair(b,c->core.sp,1,s->jp?0xce18u:0xce2bu) ||
        !theron_v1_startup_selected_slot_far_frame(b,c->core.sp,2u,s->jp))
        return false;
    const uint8_t jp_code[]={0x20,0xdd,0x45,0x2c,0xba,0x60};
    const uint8_t us_code[]={0x20,0xe3,0x45,0x67,0xba,0x73,0x32,0x29,0x31,
                             0x29,0x03,0x00,0x9c,0x34,0x29,0x60};
    const uint8_t *code=s->jp?jp_code:us_code;
    uint16_t pc=s->jp?0x5de9u:0x5debu;
    unsigned n=s->jp?sizeof jp_code:sizeof us_code;
    for (unsigned i=0;i<n;i++)
        if (b->peek(b->context,(uint16_t)(pc+i))!=code[i]) return false;
    return true;
}
bool theron_v1_startup_selected_glyph_resume_step(const TheronV1StartupFarSource *s,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b,
    unsigned *cycles)
{
    if (!cycles || !selected_glyph_resume_frame(s,c,mpr,b)) return false;
    if (!s->jp && c->core.pc==0x5df7u) {
        b->write(b->context,0x2934u,0); c->core.pc=0x5dfau; *cycles=5u;
        return true;
    }
    if (c->core.pc!=(s->jp?0x5deeu:0x5dfau)) return false;
    uint16_t ret=pull(c,b); ret|=(uint16_t)pull(c,b)<<8u;
    c->core.pc=(uint16_t)(ret+1u); *cycles=7u; return true;
}
static uint8_t selected_mapped_read(void *ctx,uint16_t addr)
{
    uint8_t v=0;
    (void)theron_v1_scene_cold_bus_read(ctx,addr,&v);
    return v;
}
static void selected_mapped_write(void *ctx,uint16_t addr,uint8_t v)
{ (void)theron_v1_scene_cold_bus_write(ctx,addr,v); }
bool theron_v1_startup_selected_glyph_resume_tii(TheronV1NativeLoadedTia *t,
    const TheronV1StartupFarSource *s,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,unsigned ratio)
{
    if (!t || t->active || !s || s->jp || !b || !b->bound || !cpu ||
        cpu->pc!=0x5df0u || (ratio!=3u && ratio!=12u)) return false;
    TheronV1SystemIrq1Cpu c={.core={cpu->pc,cpu->p,cpu->sp},
                             .a=cpu->a,.x=cpu->x,.y=cpu->y};
    TheronV1HostCpuIrqBus io={.context=b,.read=selected_mapped_read,
        .peek=selected_mapped_read,.write=selected_mapped_write};
    if (!selected_glyph_resume_frame(s,&c,b->mpr,&io)) return false;
    *t=(TheronV1NativeLoadedTia){.src=0x2932,.dst=0x2931,.mode=3,
        .len=3,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    for (unsigned i=0;i<8;i++) t->mpr[i]=b->mpr[i];
    return true;
}
