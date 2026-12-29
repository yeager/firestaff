#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_scene_media_internal.h"
#define TAG UINT32_C(0x54485031)
bool theron_v1_native_scene_tile_helper_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneTileHelperSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneTileHelperSource s={.entry_pc=jp?0x5527u:0x5529u,
        .trampoline_pc=jp?0x453au:0x4540u,.next_pc=jp?0x5034u:0x5039u,
        .gate_pc=jp?0x50f1u:0x50f6u,.family_pc=jp?0x5629u:0x562bu,.type_pc=jp?0x510cu:0x5111u,.open_scan_pc=jp?0x57cbu:0x57cdu,.kernel_pc=jp?0x5764u:0x5766u,.projection_pc=jp?0x5705u:0x5707u,.product_pc=jp?0x59b9u:0x59bbu,.divide_pc=jp?0x5a74u:0x5a76u,.facing_pc=jp?0x5104u:0x5109u,.direction_pc=jp?0x5192u:0x5197u,.pointer_pc=jp?0x5179u:0x517eu,.builder_pc=jp?0x5142u:0x5147u,.map3_pc=jp?0x44e7u:0x44edu,.map4_pc=jp?0x44f1u:0x44f7u,.reader_pc=jp?0x51a2u:0x51a7u,.reader_inner_pc=jp?0x51c5u:0x51cau,.bit_pc=jp?0x5353u:0x5358u,.split_pc=jp?0x5230u:0x5235u,.position_pc=jp?0x4785u:0x478bu,.sprite_clear_pc=0x3cd0u,.sprite_far_pc=jp?0x5dd3u:0x5dd5u,.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+2u*8192u+0x1cdu,s.actor_prefix,
            sizeof s.actor_prefix) ||
        memcmp(s.actor_prefix,(const uint8_t[]){0x20,(uint8_t)s.trampoline_pc,
            (uint8_t)(s.trampoline_pc>>8),0x0b,0xda,0xa9,0x0c,0x20,
            (uint8_t)(jp?0xe7:0xed),0x44,0xa6,0x29,0xbd,
            (uint8_t)(jp?0x3d:0x11),0x69,0xd0,0x06,0x9c,
            (uint8_t)(jp?0xfd:0xfe),0x2d,0x4c,0x7c,0xc2},23)) return false;
    if (!scene_media_copy_user(track,n,md5,base+(jp?0x1b60u:0x1b62u),
            s.actor_slot,sizeof s.actor_slot) ||
        !scene_media_copy_user(track,n,md5,base+(jp?0x13efu:0x13f1u),
            s.actor_decode,sizeof s.actor_decode) ||
        !scene_media_copy_user(track,n,md5,base+(jp?0x1259u:0x125eu),
            s.actor_extract,sizeof s.actor_extract) ||
        memcmp(s.actor_extract,(const uint8_t[]){0xa9,4,0x20,
            (uint8_t)(jp?0xc5:0xca),0x51,0x4a,0x29,3,0x60},9) ||
        !scene_media_copy_user(track,n,md5,base+(jp?0x1434u:0x1436u),
            s.actor_project,sizeof s.actor_project) ||
        !scene_media_copy_user(track,n,md5,base+(jp?0x1287u:0x128cu),
            s.actor_bits,sizeof s.actor_bits) ||
        memcmp(s.actor_bits,(const uint8_t[]){0xa9,3,0x20,
            (uint8_t)(jp?0xc5:0xca),0x51,0x29,0xfc,0x4a,0x4a,0x60},10) ||
        memcmp(s.actor_project,(const uint8_t[]){0xaa,0xa9,0x0d,0x20,
            (uint8_t)s.map3_pc,0x44,0xbd},7) || s.actor_project[0x2a]!=0x60 ||
        memcmp(s.actor_decode,(const uint8_t[]){0x20,(uint8_t)s.type_pc,
            (uint8_t)(s.type_pc>>8),0xaa,0xe0,7,0xd0,3,0xa9,0,0x60},11) ||
        memcmp(s.actor_slot+0x8cu,(const uint8_t[]){0x85,0x8a,0xa5,0x8a,0xc9,0,
            0xd0,8,0x18,0x65,0x3f,0x85,0x8a,0x4c,
            (uint8_t)(jp?0x70:0x72),0x5c},16) ||
        memcmp(s.actor_slot+0x110u,(const uint8_t[]){0xa5,0x8a,0x60},3) ||
        memcmp(s.actor_slot,(const uint8_t[]){0xa9,1,0xda,0x20,
            (uint8_t)(jp?0x8d:0x8f),0x5b,0xb9,(uint8_t)(jp?0x0b:0x0c),
            0x2c,0x85,0x36,0xb9,(uint8_t)(jp?0x83:0x84),0x2c,0x85,0x37,
            0xa5,0x36,0xc9,0xff},20)) return false;
    uint16_t far_pc=jp?0xd9ffu:0xda3au;
    if (!scene_media_copy_user(track,n,md5,base+2u*8192u+0x27cu,
            s.actor_far_call,sizeof s.actor_far_call) ||
        memcmp(s.actor_far_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,
            jp?0xff:0x3a,jp?0xb9:0xba,0xfa,0x60},7) ||
        !scene_media_copy_user(track,n,md5,base+((jp?0x45ddu:0x45e3u)&8191u),
            s.actor_far_wrapper,sizeof s.actor_far_wrapper) ||
        !scene_media_copy_user(track,n,md5,base+5u*8192u+(far_pc&8191u),
            s.actor_far_body,sizeof s.actor_far_body) ||
        s.actor_far_body[0]!=0xad || s.actor_far_body[0x13]!=0x20 ||
        s.actor_far_body[0x16]!=0x73 || s.actor_far_body[0x1d]!=0xee ||
        s.actor_far_body[0x20]!=0x60) return false;
    const uint8_t prefix[]={0x20,(uint8_t)s.trampoline_pc,(uint8_t)(s.trampoline_pc>>8),
        0x06,0x64,0x4d,0x64,0x4e,0x64,0x4f,0x64,0x50,0x20,
        (uint8_t)s.next_pc,(uint8_t)(s.next_pc>>8)};
    if (!scene_media_copy_user(track,n,md5,base+(s.entry_pc&8191u),s.entry,sizeof s.entry) ||
        !scene_media_copy_user(track,n,md5,base+(s.trampoline_pc&8191u),
            s.trampoline,sizeof s.trampoline) ||
        !scene_media_copy_user(track,n,md5,base+(s.type_pc&8191u),s.type,sizeof s.type) ||
        !scene_media_copy_user(track,n,md5,base+(s.open_scan_pc&8191u),s.open_scan,sizeof s.open_scan) ||
        !scene_media_copy_user(track,n,md5,base+((s.open_scan_pc+56u)&8191u),s.open_step,sizeof s.open_step) ||
        !scene_media_copy_user(track,n,md5,base+(s.kernel_pc&8191u),s.kernel,sizeof s.kernel) ||
        !scene_media_copy_user(track,n,md5,base+(s.projection_pc&8191u),s.projection,sizeof s.projection) ||
        !scene_media_copy_user(track,n,md5,base+(s.product_pc&8191u),s.product,sizeof s.product) ||
        !scene_media_copy_user(track,n,md5,base+(s.divide_pc&8191u),s.divide,sizeof s.divide) ||
        !scene_media_copy_user(track,n,md5,base+(s.facing_pc&8191u),s.facing,sizeof s.facing) ||
        !scene_media_copy_user(track,n,md5,base+(s.direction_pc&8191u),s.direction,sizeof s.direction) ||
        memcmp(s.direction,(const uint8_t[]){0x86,0xc4,0x38,0xe5,0xc4,0x29,3,0x60,
            0x86,0xc4,0x18,0x65,0xc4,0x29,3,0x60},16) ||
        !scene_media_copy_user(track,n,md5,base+(s.pointer_pc&8191u),s.pointer,sizeof s.pointer) ||
        memcmp(s.pointer,(const uint8_t[]){0xa5,0x36,0xc9,0xfe,0xd0,4,0xa5,0x37,0xc9,0xff,
            0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,0xc8,0xb1,0x3a,0x85,0x37,0x60},25) ||
        !scene_media_copy_user(track,n,md5,base+(s.builder_pc&8191u),s.builder,sizeof s.builder) ||
        !scene_media_copy_user(track,n,md5,base+(s.map3_pc&8191u),s.map3,sizeof s.map3) ||
        memcmp(s.map3,(const uint8_t[]){8,0x48,0x18,0x65,0,0x53,8,0x68,0x28,0x60},10) ||
        !scene_media_copy_user(track,n,md5,base+(s.map4_pc&8191u),s.map4,sizeof s.map4) ||
        memcmp(s.map4,(const uint8_t[]){8,0x48,0x18,0x65,0,0x53,0x10,0x68,0x28,0x60},10) ||
        !scene_media_copy_user(track,n,md5,base+(s.reader_pc&8191u),s.reader,sizeof s.reader) ||
        !scene_media_copy_user(track,n,md5,base+(s.reader_inner_pc&8191u),s.reader_inner,sizeof s.reader_inner) ||
        memcmp(s.reader,(const uint8_t[]){0xa9,5,0x44,0x1f,0x4a,0x4a,0x4a,0x4a,0x60},9) ||
        memcmp(s.reader_inner,(const uint8_t[]){0x48,0xda,0x20},3) ||
        !scene_media_copy_user(track,n,md5,base+(s.bit_pc&8191u),s.bit,sizeof s.bit) ||
        memcmp(s.bit,(const uint8_t[]){0xa0,2,0xb1,0x3a,0x29,1,0x60},7) ||
        !scene_media_copy_user(track,n,md5,base+(s.split_pc&8191u),s.split,sizeof s.split) ||
        memcmp(s.split,(const uint8_t[]){0xa9,3,0x44,0x91,0xaa,0x88,0xb1,0x3a,0x60},9) ||
        !scene_media_copy_user(track,n,md5,base+(s.position_pc&8191u),s.position,sizeof s.position) ||
        s.position[0]!=0x8e || s.position[3]!=0x18 || s.position[22]!=0x60 ||
        !scene_media_copy_user(track,n,md5,base+(jp ? 0x1cd0u : 0x1cd2u),s.sprite_clear,sizeof s.sprite_clear) ||
        memcmp(s.sprite_clear,(const uint8_t[]){0x86,0xbb,0x85,0xba,0x02,0x98,0x18,0x69,
            2,0xaa,0x86,0xb9,0xa9,0xff,0x9d},15) ||
        !scene_media_copy_user(track,n,md5,base+(s.sprite_far_pc&8191u),s.sprite_far,sizeof s.sprite_far) ||
        s.sprite_far[0]!=0x20 || s.sprite_far[5]!=0x60 ||
        memcmp(s.entry,prefix,sizeof prefix) || s.entry[15]!=0xa6u ||
        s.entry[16]!=0x42u || s.entry[17]!=0xa4u || s.entry[18]!=0x43u ||
        s.entry[19]!=0x20u || s.entry[20]!=(uint8_t)s.gate_pc ||
        s.entry[21]!=(uint8_t)(s.gate_pc>>8))
        return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneTileHelperSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint8_t e; unsigned off=(uint16_t)(c->pc-s->trampoline_pc);
    if (off<sizeof s->trampoline) e=s->trampoline[off];
    else if ((off=(uint16_t)(c->pc-s->entry_pc))<sizeof s->entry) e=s->entry[off];
    else if ((off=(uint16_t)(c->pc-s->type_pc))<sizeof s->type) e=s->type[off];
    else if ((off=(uint16_t)(c->pc-s->open_scan_pc))<sizeof s->open_scan) e=s->open_scan[off];
    else if ((off=(uint16_t)(c->pc-s->open_scan_pc-56u))<sizeof s->open_step) e=s->open_step[off];
    else if ((off=(uint16_t)(c->pc-s->kernel_pc))<sizeof s->kernel) e=s->kernel[off];
    else if ((off=(uint16_t)(c->pc-s->projection_pc))<sizeof s->projection) e=s->projection[off];
    else if ((off=(uint16_t)(c->pc-s->product_pc))<sizeof s->product) e=s->product[off];
    else if ((off=(uint16_t)(c->pc-s->divide_pc))<sizeof s->divide) e=s->divide[off];
    else if ((off=(uint16_t)(c->pc-s->facing_pc))<sizeof s->facing) e=s->facing[off];
    else if ((off=(uint16_t)(c->pc-s->direction_pc))<sizeof s->direction) e=s->direction[off];
    else if ((off=(uint16_t)(c->pc-s->pointer_pc))<sizeof s->pointer) e=s->pointer[off];
    else if ((off=(uint16_t)(c->pc-s->builder_pc))<sizeof s->builder) e=s->builder[off];
    else if ((off=(uint16_t)(c->pc-s->map3_pc))<sizeof s->map3) e=s->map3[off];
    else if ((off=(uint16_t)(c->pc-s->map4_pc))<sizeof s->map4) e=s->map4[off];
    else if ((off=(uint16_t)(c->pc-s->reader_pc))<sizeof s->reader) e=s->reader[off];
    else if ((off=(uint16_t)(c->pc-s->reader_inner_pc))<sizeof s->reader_inner) e=s->reader_inner[off];
    else if ((off=(uint16_t)(c->pc-s->bit_pc))<sizeof s->bit) e=s->bit[off];
    else if ((off=(uint16_t)(c->pc-s->split_pc))<sizeof s->split) e=s->split[off];
    else if ((off=(uint16_t)(c->pc-s->position_pc))<sizeof s->position) e=s->position[off];
    else if ((off=(uint16_t)(c->pc-s->sprite_clear_pc))<sizeof s->sprite_clear) e=s->sprite_clear[off];
    else if ((off=(uint16_t)(c->pc-s->sprite_far_pc))<sizeof s->sprite_far) e=s->sprite_far[off];
    else if (b->mpr[6]==0x6a && (off=(uint16_t)(c->pc-0xc27cu))<sizeof s->actor_far_call)
        e=s->actor_far_call[off];
    else if ((off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x45ddu:0x45e3u)))<sizeof s->actor_far_wrapper)
        e=s->actor_far_wrapper[off];
    else if (b->mpr[6]==0x6d && (off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0xd9ffu:0xda3au)))<sizeof s->actor_far_body)
        e=s->actor_far_body[off];
    else if (b->mpr[6]==0x6a && (off=(uint16_t)(c->pc-0xc1cdu))<sizeof s->actor_prefix)
        e=s->actor_prefix[off];
    else if ((off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x5b60u:0x5b62u)))<sizeof s->actor_slot)
        e=s->actor_slot[off];
    else if ((off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x53efu:0x53f1u)))<sizeof s->actor_decode)
        e=s->actor_decode[off];
    else if ((off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x5434u:0x5436u)))<sizeof s->actor_project)
        e=s->actor_project[off];
    else if ((off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x5259u:0x525eu)))<sizeof s->actor_extract)
        e=s->actor_extract[off];
    else if ((off=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x5287u:0x528cu)))<sizeof s->actor_bits)
        e=s->actor_bits[off];
    else return false;
    unsigned t=(uint16_t)(c->pc-s->trampoline_pc);
    bool patched=t==0x35u || t==0x37u || t==0x5au || t==0x5eu;
    unsigned w=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0x45ddu:0x45e3u));
    unsigned f=(uint16_t)(c->pc-(s->trampoline_pc==0x453au?0xd9ffu:0xda3au));
    patched=patched || w==0x43u || w==0x44u || f==0x17u || f==0x18u;
    if (!rd(b,c->pc,v) || (!patched && *v!=e)) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
/* $44F1/$44F7 is the selected direction's MPR4 mapper. Its
 * PHP/PHA temporaries may change, but the caller frames must survive. */
/* $D5C7 inline $06 retains the far wrapper and its $407A caller. */
static bool selected_present_copy_frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp)
{
    uint8_t v;
    const uint8_t frame[]={0xca,0xd5,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
    /* The JP $C141 inline copier has the same trampoline with a
     * different enclosing play frame. The trampoline advances the
     * saved JSR address to $C144, the inline length byte. */
    static const uint8_t play_frame[]={
        0x44,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40
    };
    /* The US $C141 play copy retains $420C and the $69 bank.
     * Its inline length is $18, so it uses the same bounded transfer
     * as the selected $6E frame. */
    if (!jp && b->mpr[6]==0x6eu && sp==0xf2u) {
        static const uint8_t us_frame[]={
            0x44,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
        bool matches=true;
        for (unsigned i=0;i<sizeof us_frame;i++)
            if (!rd(b,(uint16_t)(0x21f3u+i),&v) || v!=us_frame[i]) {
                matches=false; break;
            }
        const uint8_t call[]={0x20,0x40,0x45,0x18};
        for (unsigned i=0;matches && i<sizeof call;i++)
            if (!rd(b,(uint16_t)(0xc141u+i),&v) || v!=call[i]) matches=false;
        if (matches) return true;
    }
    if (jp && b->mpr[6]==0x6eu && sp==0xf2u) {
        bool matches=true;
        for (unsigned i=0;i<sizeof play_frame;i++)
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+i+1u)),&v) ||
                v!=play_frame[i]) { matches=false; break; }
        static const uint8_t call[]={0x20,0x3a,0x45,0x18};
        for (unsigned i=0;matches && i<sizeof call;i++)
            if (!rd(b,(uint16_t)(0xc141u+i),&v) || v!=call[i]) matches=false;
        if (matches) return true;
    }
    for (unsigned i=0;i<sizeof frame;i++)
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+i+1u)),&v) || v!=frame[i]) return false;
    const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,0x06,0x64,0xbb};
    for (unsigned i=0;i<sizeof call;i++)
        if (!rd(b,(uint16_t)(0xd5c7u+i),&v) || v!=call[i]) return false;
    return true;
}
/* The nested $C14A inline $02 copy retains the $D642 far frame. */
static bool nested_present_copy_frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp)
{
    const uint8_t frame[]={0x4d,0xc1,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6e,
        0x46,0xd6,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
    uint8_t v;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+i+1u)),&v) || v!=frame[i]) return false;
    return rd(b,0xc14a,&v) && v==0x20 && rd(b,0xc14d,&v) && v==2;
}
static bool nested_present_restore_frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp)
{
    const uint8_t frame[]={jp?0x21:0x27,0x46,0x6e,0x46,0xd6,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
    uint8_t v;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+i+1u)),&v) || v!=frame[i]) return false;
    return true;
}
static bool selected_map4_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t sp,unsigned off)
{
    uint8_t expected=off==0u || off==9u ? 0xe4u :
        off==1u || off==8u ? 0xe3u : 0xe2u;
    if (!(off==0u || off==1u || off==2u || off==3u || off==5u ||
          off==7u || off==8u || off==9u) || sp!=expected || b->mpr[6]!=0x6cu)
        return false;
    const uint16_t words[]={
        jp?0x54ccu:0x54ceu,0xd42au,jp?0x4621u:0x4627u,
        jp?0x5da1u:0x5da3u,jp?0xd665u:0xd678u,jp?0xd81du:0xd830u,
        jp?0x4577u:0x457du,jp?0xcc94u:0xcca7u,jp?0x4577u:0x457du,
        jp?0x4621u:0x4627u,jp?0x4204u:0x4207u,0x403fu
    };
    const unsigned offsets[]={1,3,6,9,11,13,15,17,19,21,24,26};
    uint8_t v;
    for (unsigned i=0;i<sizeof words/sizeof words[0];i++) {
        unsigned a=0x2100u+0xe4u+offsets[i];
        if (!rd(b,(uint16_t)a,&v) || v!=(uint8_t)words[i] ||
            !rd(b,(uint16_t)(a+1u),&v) || v!=(uint8_t)(words[i]>>8)) return false;
    }
    return rd(b,0x21ecu,&v) && v==0x6au &&
        rd(b,0x21fbu,&v) && v==0x69u;
}

TheronV1NativeSceneTileHelperResult theron_v1_native_scene_tile_helper_step(
    const TheronV1NativeSceneTileHelperSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68) return THERON_NATIVE_TILE_HELPER_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_TILE_HELPER_INVALID; } while (0)
#define F(v) REQ(fetch(s,b,&c,&(v)))
    TheronV1ColdCpu c=*cpu; uint16_t at=c.pc; uint8_t op,l=0,h=0,v=0; unsigned n=0;
    unsigned map4off=(uint16_t)(at-s->map4_pc);
    if (map4off<sizeof s->map4)
        REQ(selected_map4_frame(b,s->trampoline_pc==0x453au,c.sp,map4off));
    TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
    if (at==0xc1cdu) {
        const uint8_t frame[]={
            s->trampoline_pc==0x453au ? 0x21u : 0x27u,0x46,0x69,0x3d,0x41,
            0x89,0x41,s->trampoline_pc==0x453au ? 0xe8u : 0xebu,0x41,0x3f,0x40};
        REQ(b->mpr[6]==0x6a);
        for (unsigned i=0;i<sizeof frame;i++)
            REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u+i)),&v) && v==frame[i]);
    }
    if (at==0xc27cu) {
        bool jp=s->trampoline_pc==0x453au;
        const uint8_t outer[]={0x45,jp?0x21:0x27,0x46,0x69,0x3d,0x41,
            0x89,0x41,jp?0xe8:0xeb,0x41,0x3f,0x40};
        REQ(b->mpr[6]==0x6a);
        for (unsigned i=0;i<sizeof outer;i++)
            REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u+i)),&v) && v==outer[i]);
    }
    F(op);
    switch (op) {
    case 0x4c: {
        F(l); F(h); uint16_t target=(uint16_t)(l|((unsigned)h<<8));
        bool jp=s->trampoline_pc==0x453au;
        bool slot_end=(at==(jp?0x5bf9u:0x5bfbu) || at==(jp?0x5c1cu:0x5c1eu) ||
            at==(jp?0x5c2au:0x5c2cu) || at==(jp?0x5c44u:0x5c46u)) &&
            target==(jp?0x5c70u:0x5c72u);
        bool extract_tail=at==(jp?0x527fu:0x5284u) && target==s->reader_inner_pc;
        REQ(extract_tail || slot_end || (at==0xc1e1u && target==0xc27cu && b->mpr[6]==0x6a) ||
            target==s->family_pc || target==s->entry_pc+138u ||
            target==s->entry_pc+0x166u || target==s->entry_pc+0x14fu ||
            target==s->entry_pc+0x1a8u || target==s->entry_pc+0x1c4u ||
            target==s->entry_pc+0x1deu || target==0x5764u || target==0x5766u);
        c.pc=target; n=4;

        if (target==s->family_pc) r=THERON_NATIVE_TILE_HELPER_DISPATCH;
        if (target==0x5764u || target==0x5766u) r=THERON_NATIVE_TILE_HELPER_OPEN_TAIL;
        break;
    }
    case 0x80: case 0xf0: case 0xd0: case 0x90: case 0xb0: {
        F(l); bool take=op==0x80 || (op==0x90 ? !(c.p&1u) :
            op==0xb0 ? !!(c.p&1u) : op==0xf0 ? !!(c.p&2u) : !(c.p&2u));
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?4:2; break;
    }
    case 0xc0: case 0xe0: {
        F(l); uint8_t reg=op==0xc0?c.y:c.x;
        c.p=(uint8_t)((c.p&~1u)|(reg>=l)); nz(&c,(uint8_t)(reg-l)); n=2; break;
    }
    case 0xc9: {
        F(l); c.p=(uint8_t)((c.p&~1u)|(c.a>=l)); nz(&c,(uint8_t)(c.a-l)); n=2; break;
    }
    case 0xa8: c.y=c.a; nz(&c,c.y); n=2; break;
    case 0x20: {
        F(l); F(h); uint16_t target=(uint16_t)(l|((unsigned)h<<8));
        bool builder=c.pc>=s->builder_pc && c.pc<=s->builder_pc+sizeof s->builder;
        bool reader_inner=at==s->reader_inner_pc+2u;
        bool sprite_nested=at==s->sprite_clear_pc+24u;
        bool sprite_far=at==s->sprite_far_pc;
        bool jp=s->trampoline_pc==0x453au;
        uint16_t far_base=jp?0x45ddu:0x45e3u, far_body=jp?0xd9ffu:0xda3au;
        bool actor_far=at==0xc27cu && target==far_base && b->mpr[6]==0x6a;
        bool actor_invoke=at==far_base+0x42u && target==far_body && b->mpr[6]==0x6d;
        bool actor_map=at==far_body+0x13u && target==s->map3_pc && b->mpr[6]==0x6d;
        bool slot_map=at==(jp?0x5b63u:0x5b65u) && target==(jp?0x5b8du:0x5b8fu);
        bool slot_work=at==(jp?0x5b7cu:0x5b7eu) && target==(jp?0x5be4u:0x5be6u);
        bool jp_slot=s->trampoline_pc==0x453au;
        bool slot_scan=at==(jp_slot?0x5be4u:0x5be6u) && target==(jp_slot?0x5bc6u:0x5bc8u);
        bool slot_type=(at==(jp_slot?0x5bd2u:0x5bd4u) ||
            at==(jp_slot?0x5b80u:0x5b82u)) && target==(jp_slot?0x53efu:0x53f1u);
        bool decode_type=at==(jp_slot?0x53efu:0x53f1u) && target==s->type_pc;
        bool decode_split=(at>=(jp_slot?0x53efu:0x53f1u) &&
            at<(jp_slot?0x542fu:0x5431u)) &&
            (target==(jp_slot?0x5259u:0x525eu) || target==(jp_slot?0x5262u:0x5267u) ||
             target==(jp_slot?0x526au:0x526fu));
        bool slot_project=(at==(jp_slot?0x5bd9u:0x5bdbu) ||
            at==(jp_slot?0x5b83u:0x5b85u)) && target==(jp_slot?0x5434u:0x5436u);
        bool project_map=at==(jp_slot?0x5437u:0x5439u) && target==s->map3_pc;
        bool slot_tail_map=at==(jp_slot?0x5c0eu:0x5c10u) && target==s->map3_pc;
        bool slot_tail=(at==(jp_slot?0x5c00u:0x5c02u) && target==(jp_slot?0x52bbu:0x52c0u)) ||
            (at==(jp_slot?0x5c08u:0x5c0au) && target==(jp_slot?0x52a1u:0x52a6u)) ||
            (at==(jp_slot?0x5c23u:0x5c25u) && target==(jp_slot?0x5287u:0x528cu)) ||
            (at==(jp_slot?0x5c3du:0x5c3fu) && target==(jp_slot?0x52fcu:0x5301u)) ||
            (at==(jp_slot?0x5c69u:0x5c6bu) && target==(jp_slot?0x52a1u:0x52a6u));
        bool actor_extract_read=at>=(jp_slot?0x5259u:0x525eu) &&
            at<(jp_slot?0x5287u:0x528cu) && target==s->reader_inner_pc;
        bool actor_bit_read=at>=(jp_slot?0x5287u:0x528cu) &&
            at<(jp_slot?0x5309u:0x530eu) && target==s->reader_inner_pc;
        REQ(slot_tail_map || actor_far || actor_invoke || actor_map || actor_bit_read || actor_extract_read || slot_tail || project_map || decode_type || decode_split || slot_project || slot_scan || slot_type || slot_map || slot_work || (at==0xc1e8u && target==(s->trampoline_pc==0x453au?0x5b60u:0x5b62u) && b->mpr[6]==0x6a) ||
            (at==0xc1d4u && target==s->map3_pc && b->mpr[6]==0x6a) ||
            (sprite_far && (target==0x45ddu || target==0x45e3u)) ||
            (sprite_nested && (target==0x5dd3u || target==0x5dd5u)) ||
            target==s->sprite_clear_pc || target==s->position_pc || target==s->split_pc+23u || target==s->split_pc+28u || target==s->bit_pc || (reader_inner && target==s->builder_pc) || (builder && (target==s->type_pc || target==s->map3_pc ||
            target==s->product_pc)) || target==s->trampoline_pc || target==s->next_pc || target==s->gate_pc ||
            (at>=s->entry_pc+136u && (target==0x44e7u || target==0x44edu ||
                target==0x5764u || target==0x5766u || target==0x510cu || target==0x5111u || target==0x503bu || target==0x5040u ||
                target==0x5104u || target==0x5109u || target==0x57cbu || target==0x57cdu || target==0x5142u ||
                target==0x5147u || target==0x5179u || target==0x517eu ||
                target==0x51a2u || target==0x51a7u || target==0x51c5u || target==0x51cau || target==0x5192u || target==0x5197u || target==0x519au || target==0x519fu ||
                target==0x5b0du || target==0x5b0fu || target==0x570du || target==0x570fu ||
                target==0x59b9u || target==0x59bbu || target==0x5a74u || target==0x5a76u)));
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=7;
        if (decode_split) r=THERON_NATIVE_TILE_HELPER_FAMILY_CALL;
        if (sprite_far) r=THERON_NATIVE_TILE_HELPER_SPRITE_FAR_ENTER;
        else if (sprite_nested) r=THERON_NATIVE_TILE_HELPER_SPRITE_NESTED;
        else if (target==s->sprite_clear_pc) r=THERON_NATIVE_TILE_HELPER_SPRITE_CALL;
        else if (reader_inner) r=THERON_NATIVE_TILE_HELPER_READER_BUILDER;
        else if (builder) { /* Execute source callees inline under the builder owner. */ }
        else if (target==s->reader_pc || target==s->reader_inner_pc)
            r=THERON_NATIVE_TILE_HELPER_READER_CALL;
        else if (target==s->bit_pc) r=THERON_NATIVE_TILE_HELPER_BIT_CALL;
        else if (target==s->split_pc+23u || target==s->split_pc+28u)
            r=THERON_NATIVE_TILE_HELPER_SPLIT_CALL;
        else if (target==s->position_pc) r=THERON_NATIVE_TILE_HELPER_POSITION_CALL;
        else if (target==s->pointer_pc) r=THERON_NATIVE_TILE_HELPER_POINTER_CALL;
        if (!builder && target==s->facing_pc) r=THERON_NATIVE_TILE_HELPER_FACING_CALL;
        if (!builder && (target==s->direction_pc || target==s->direction_pc+8u))
            r=THERON_NATIVE_TILE_HELPER_DIRECTION_CALL;
        if (!builder && target==s->next_pc) r=THERON_NATIVE_TILE_HELPER_CALL;
        if (!builder && target==s->gate_pc) r=THERON_NATIVE_TILE_HELPER_GATE;
        if (slot_tail_map || actor_far || actor_invoke || actor_map || slot_tail || project_map || decode_type || decode_split || slot_project ||
            slot_scan || slot_type || slot_map || slot_work ||
            (at==0xc1e8u && target==(jp?0x5b60u:0x5b62u)) ||
            (at==0xc1d4u && target==s->map3_pc && b->mpr[6]==0x6a) ||
            actor_extract_read || sprite_far || sprite_nested || target==s->sprite_clear_pc || target==s->position_pc || target==s->split_pc+23u || target==s->split_pc+28u || target==s->bit_pc || reader_inner || target==s->reader_pc || target==s->reader_inner_pc || builder || target==s->pointer_pc || target==s->facing_pc || target==s->direction_pc ||
            target==s->direction_pc+8u) { /* source direction or facing helper */ }
        else if ((target==0x5a74u || target==0x5a76u) && at>=s->projection_pc &&
            at<s->projection_pc+sizeof s->projection) r=THERON_NATIVE_TILE_HELPER_PROJECT_DIVIDE;
        else if ((target==0x59b9u || target==0x59bbu) && at>=s->projection_pc &&
            at<s->projection_pc+sizeof s->projection) { /* execute source product inline */ }
        else if ((target==0x570du || target==0x570fu) && at>=s->kernel_pc &&
            at<s->kernel_pc+sizeof s->kernel) r=THERON_NATIVE_TILE_HELPER_KERNEL_CALL;
        else if ((target==0x5b0du || target==0x5b0fu) &&
            at>=s->open_scan_pc+56u && at<s->open_scan_pc+75u)
            r=THERON_NATIVE_TILE_HELPER_OPEN_MULTIPLY;
        else if (at>=s->open_scan_pc && at<s->open_scan_pc+sizeof s->open_scan &&
            (target==0x44e7u || target==0x44edu)) r=THERON_NATIVE_TILE_HELPER_OPEN_MAPPER;
        else if (target==s->type_pc) r=THERON_NATIVE_TILE_HELPER_TYPE_CALL;
        else if (target==s->open_scan_pc) r=THERON_NATIVE_TILE_HELPER_OPEN_CALL;
        else if (r==THERON_NATIVE_TILE_HELPER_STEP && target!=s->trampoline_pc &&
            target!=s->next_pc && target!=s->gate_pc)
            r=THERON_NATIVE_TILE_HELPER_FAMILY_CALL;
        break;
    }
    case 0x85: case 0x84: case 0x86:
        F(l); REQ(wr(b,(uint16_t)(0x2000u|l),op==0x85 ? c.a : op==0x84 ? c.y : c.x)); n=4; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0xda: REQ(push(b,&c,c.x)); n=3; break;
    case 0xfa: REQ(pop(b,&c,&c.x)); nz(&c,c.x); n=4; break;
    case 0x1a: ++c.a; nz(&c,c.a); n=2; break;
    case 0x3a: --c.a; nz(&c,c.a); n=2; break;
    case 0xe6: {
        F(l); uint16_t a=(uint16_t)(0x2000u|l);
        REQ(rd(b,a,&v)); ++v; REQ(wr(b,a,v)); nz(&c,v); n=6; break;
    }
    case 0x44: {
        F(l); uint16_t target=(uint16_t)(c.pc+(int8_t)l);
        bool pointer=at==s->pointer_pc+12u, reader=at==s->reader_pc+2u;
        bool split=at>=s->split_pc && at<s->split_pc+sizeof s->split;
        REQ(pointer ? target==s->pointer_pc-0x37u : reader ? target==s->reader_inner_pc :
            split ? (target==s->reader_inner_pc || target==s->split_pc) :
            at>=s->open_scan_pc && at<s->open_scan_pc+sizeof s->open_scan);
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=target; n=8; r=pointer ? THERON_NATIVE_TILE_HELPER_POINTER_MAP :
            split && target==s->reader_inner_pc ? THERON_NATIVE_TILE_HELPER_READER_CALL :
            reader || split ? THERON_NATIVE_TILE_HELPER_STEP : THERON_NATIVE_TILE_HELPER_OPEN_NESTED; break;
    }
    case 0x08: REQ(push(b,&c,(uint8_t)(c.p|0x10u))); n=3; break;
    case 0x28: REQ(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; n=4; break;
    case 0x43: F(l);
        if(l==0x40u) c.a=b->mpr[6];
        else { REQ(l==0x08u && at==(s->trampoline_pc==0x453au?0x5c05u:0x5c07u));
            c.a=b->mpr[3]; }
        n=4; break;
    case 0x53: F(l); REQ((l==8u && theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) ||
        (l==0x10u && at==s->map4_pc+5u && theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) ||
        (l==0x40u && theron_v1_scene_cold_bus_set_mpr(b,6,c.a))); n=5; break;
    case 0x09: F(l); c.a|=l; nz(&c,c.a); n=2; break;
    case 0x48: REQ(push(b,&c,c.a)); n=3; break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x38: c.p|=1u; n=2; break;
    case 0x69: F(l); adc(&c,l); n=2; break;
    case 0xe9: F(l); adc(&c,(uint8_t)~l); n=2; break;
    case 0x65: F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); adc(&c,v); n=4; break;
    case 0x98: c.a=c.y; nz(&c,c.a); n=2; break;
    case 0xbd: {
        F(l); F(h); REQ(rd(b,(uint16_t)((l|((unsigned)h<<8))+c.x),&c.a));
        nz(&c,c.a); n=5; break;
    }
    case 0xb9: {
        F(l); F(h); REQ(rd(b,(uint16_t)((l|((unsigned)h<<8))+c.y),&c.a));
        nz(&c,c.a); n=5; break;
    }
    case 0xed:
        F(l); F(h); REQ(rd(b,(uint16_t)(l|((unsigned)h<<8)),&v));
        adc(&c,(uint8_t)~v); n=5; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); n=2; break;
    case 0xa0: F(c.y); nz(&c,c.y); n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0x88: --c.y; nz(&c,c.y); n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); n=2; break;
    case 0x5a: REQ(push(b,&c,c.y)); n=3; break;
    case 0x7a: REQ(pop(b,&c,&c.y)); nz(&c,c.y); n=4; break;
    case 0x22: v=c.a; c.a=c.x; c.x=v; n=3; break; /* SAX preserves P */
    case 0x2a: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); n=2; break;
    }
    case 0x25: F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); c.a&=v; nz(&c,c.a); n=4; break;
    case 0x49: F(l); c.a^=l; nz(&c,c.a); n=2; break;
    case 0xe5: F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); adc(&c,(uint8_t)~v); n=4; break;
    case 0x05:
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); c.a|=v; nz(&c,c.a); n=4; break;
    case 0x06: case 0x26: case 0x46: case 0x66: {
        F(l); uint16_t a=(uint16_t)(0x2000u|l); REQ(rd(b,a,&v));
        uint8_t carry=c.p&1u, out;
        if (op==0x06 || op==0x26) {
            c.p=(uint8_t)((c.p&~1u)|(v>>7)); out=(uint8_t)((v<<1)|(op==0x26 ? carry : 0u));
        } else {
            c.p=(uint8_t)((c.p&~1u)|(v&1u)); out=(uint8_t)((v>>1)|(op==0x66 ? (unsigned)carry<<7 : 0u));
        }
        REQ(wr(b,a,out)); nz(&c,out); n=6; break;
    }
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); n=2; break;
    case 0xc5:
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v));
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v)); n=4; break;
    case 0x29: F(l); c.a&=l; nz(&c,c.a); n=2; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); n=2; break;
    case 0x45: F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v)); c.a^=v; nz(&c,c.a); n=4; break;
    case 0xa6: case 0xa5: case 0xa4:
        F(l); REQ(rd(b,(uint16_t)(0x2000u|l),&v));
        if (op==0xa5) c.a=v; else if (op==0xa6) c.x=v; else c.y=v; nz(&c,v); n=4; break;
    case 0xad: F(l); F(h); REQ(rd(b,(uint16_t)(l|((unsigned)h<<8)),&c.a));
        nz(&c,c.a); n=5; break;
    case 0x9c: F(l); F(h); REQ(wr(b,(uint16_t)(l|((unsigned)h<<8)),0)); n=5; break;
    case 0x42: v=c.a; c.a=c.y; c.y=v; n=3; break; /* SAY preserves P */
    case 0x02: v=c.x; c.x=c.y; c.y=v; n=3; break; /* SXY */
    case 0x9d: F(l); F(h); REQ(wr(b,(uint16_t)((l|((unsigned)h<<8))+c.x),c.a)); n=5; break;
    case 0x8e: F(l); F(h); REQ(wr(b,(uint16_t)(l|((unsigned)h<<8)),c.x)); n=5; break;
    case 0x6d: F(l); F(h); REQ(rd(b,(uint16_t)(l|((unsigned)h<<8)),&v)); adc(&c,v); n=5; break;
    case 0xee: F(l); F(h); {
        uint16_t a=(uint16_t)(l|((unsigned)h<<8));
        REQ(rd(b,a,&v)); ++v; REQ(wr(b,a,v)); nz(&c,v); n=7; break;
    }
    case 0x8d: F(l); F(h); REQ(wr(b,(uint16_t)(l|((unsigned)h<<8)),c.a)); n=5; break;
    case 0x99: F(l); F(h); REQ(wr(b,(uint16_t)((l|((unsigned)h<<8))+c.y),c.a)); n=5; break;
    case 0xa9: F(c.a); nz(&c,c.a); n=2; break;
    case 0xa2: F(c.x); nz(&c,c.x); n=2; break;
    case 0x83: {
        F(l); F(h); REQ(rd(b,(uint16_t)(0x2000u|h),&v));
        c.p=(uint8_t)((c.p&~0xc2u)|(v&0xc0u)|((v&l)?0u:2u)); n=7; break;
    }
    case 0x62: c.a=0; n=2; break; /* CLA preserves flags */
    case 0x82: c.x=0; n=2; break; /* CLX preserves flags */
    case 0xc2: c.y=0; n=2; break; /* CLY preserves flags */
    case 0xb1: {
        F(l); uint8_t lo,hi;
        REQ(rd(b,(uint16_t)(0x2000u|l),&lo) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(l+1u)),&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); n=7; break;
    }
    case 0x95: F(l); REQ(wr(b,(uint16_t)(0x2000u|(uint8_t)(l+c.x)),c.a)); n=4; break;
    case 0x64: F(l); REQ(wr(b,(uint16_t)(0x2000u|l),0)); n=4; break;
    case 0x73: case 0xc3: {
        uint8_t sh,dh,lh,dl;
        F(l); F(sh); uint16_t src=(uint16_t)(l|((unsigned)sh<<8));
        F(l); F(dh); uint16_t dst=(uint16_t)(l|((unsigned)dh<<8));
        F(dl); F(lh); unsigned len=dl|((unsigned)lh<<8);
        REQ(op==0x73 ? (len==2u ||
            (at==(s->trampoline_pc==0x453au?0xda15u:0xda50u) && len==32u && b->mpr[6]==0x6d)) : (len==3u || len==6u ||
            (at==s->trampoline_pc+0x32u && len==11u) ||
            (at==s->trampoline_pc+0x59u && len==11u) ||
            (at==s->trampoline_pc+0x59u && len==2u && b->mpr[6]==0x69u &&
             nested_present_restore_frame(b,s->trampoline_pc==0x453au,c.sp)) ||
            (at==s->trampoline_pc+0x32u && len==2u && b->mpr[6]==0x69u &&
             nested_present_copy_frame(b,s->trampoline_pc==0x453au,c.sp)) ||
            (at==s->trampoline_pc+0x32u && len>0u && len<=32u && b->mpr[6]==0x6eu &&
             selected_present_copy_frame(b,s->trampoline_pc==0x453au,c.sp)) ||
            (at==s->trampoline_pc+0x32u && len==4u) ||
            (at==s->trampoline_pc+0x59u && len==4u)));
        REQ(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<len;i++)
            REQ(rd(b,(uint16_t)(src+(op==0x73 ? i : -i)),&v) &&
                wr(b,(uint16_t)(dst+(op==0x73 ? i : -i)),v));
        REQ(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        n=17u+6u*len; break;
    }
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h));
        c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7;
        if (at==(s->trampoline_pc==0x453au?0x4629u:0x462fu) && c.pc==0xc281u)
            r=THERON_NATIVE_TILE_HELPER_FAMILY_CALL;
        else if (c.pc==(s->trampoline_pc==0x453au?0x5c03u:0x5c05u) ||
            c.pc==(s->trampoline_pc==0x453au?0x5c0bu:0x5c0du) ||
            c.pc==(s->trampoline_pc==0x453au?0x5c26u:0x5c28u) ||
            c.pc==(s->trampoline_pc==0x453au?0x5c40u:0x5c42u) ||
            c.pc==(s->trampoline_pc==0x453au?0x5c6cu:0x5c6eu))
            r=THERON_NATIVE_TILE_HELPER_FAMILY_CALL;
        else if (at==(s->trampoline_pc==0x453au?0x5b8cu:0x5b8eu))
            r=THERON_NATIVE_TILE_HELPER_FAMILY_CALL;
        else if (at==s->sprite_clear_pc+23u) r=THERON_NATIVE_TILE_HELPER_SPRITE_RETURN;
        else if (at==s->position_pc+22u) r=THERON_NATIVE_TILE_HELPER_POSITION_RETURN;
        else if (at==s->split_pc+27u || at==s->split_pc+40u)
            r=THERON_NATIVE_TILE_HELPER_SPLIT_RETURN;
        else if (at==s->bit_pc+sizeof s->bit-1u) r=THERON_NATIVE_TILE_HELPER_BIT_RETURN;
        else if (at==s->reader_pc+sizeof s->reader-1u ||
            at==s->reader_inner_pc+sizeof s->reader_inner-1u)
            r=THERON_NATIVE_TILE_HELPER_READER_RETURN;
        else if (at==s->builder_pc+sizeof s->builder-1u)
            r=THERON_NATIVE_TILE_HELPER_BUILDER_RETURN;
        else if (at==s->pointer_pc+24u)
            r=THERON_NATIVE_TILE_HELPER_POINTER_RETURN;
        else if (at==s->direction_pc+7u || at==s->direction_pc+15u)
            r=THERON_NATIVE_TILE_HELPER_DIRECTION_RETURN;
        else if (at==s->facing_pc+7u) r=THERON_NATIVE_TILE_HELPER_FACING_RETURN;
        else if (at==s->type_pc+6u) r=THERON_NATIVE_TILE_HELPER_TYPE_RETURN;
        else if (at==s->open_scan_pc+55u) r=THERON_NATIVE_TILE_HELPER_OPEN_RETURN;
        else if (at==s->kernel_pc+102u) r=THERON_NATIVE_TILE_HELPER_KERNEL_RETURN;
        else if (at>=s->divide_pc && at<s->divide_pc+sizeof s->divide)
            r=THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN;
        else if (at>=s->projection_pc && at<s->projection_pc+sizeof s->projection)
            r=THERON_NATIVE_TILE_HELPER_PROJECT_RETURN;
        else if (at>=s->entry_pc+136u && at<s->entry_pc+sizeof s->entry)
            r=THERON_NATIVE_TILE_HELPER_SCAN_RETURN;
        break;
    default: return THERON_NATIVE_TILE_HELPER_INVALID;
    }
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    if (at==(s->trampoline_pc==0x453au?0x545eu:0x5460u) &&
        c.pc==(s->trampoline_pc==0x453au?0x5b86u:0x5b88u))
        return THERON_NATIVE_TILE_HELPER_FAMILY_CALL;
    if (c.pc==s->entry_pc+44u) return THERON_NATIVE_TILE_HELPER_FAMILY;
    if (c.pc==s->entry_pc+136u || c.pc==s->entry_pc+138u) return THERON_NATIVE_TILE_HELPER_OPEN;
    if (c.pc==s->entry_pc+0x166u || c.pc==s->entry_pc+0x1c6u ||
        c.pc==s->entry_pc+0x1deu) return THERON_NATIVE_TILE_HELPER_ROUTE;
    return r;
}
