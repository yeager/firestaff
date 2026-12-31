#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define TAG UINT32_C(0x4d474131)

bool theron_v1_native_scene_main_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1NativeSceneMainSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneMainSource s={0};
    s.wait_pc=jp ? 0x4526 : 0x452c;
    s.display_pc=jp ? 0x4222 : 0x4225;
    s.mapper_pc=jp ? 0x44fb : 0x4501;
    if (!scene_media_copy_user(track,size,md5,base+0x50,s.main,sizeof s.main) ||
        !scene_media_copy_user(track,size,md5,base+(s.wait_pc&8191u),s.wait,sizeof s.wait) ||
        !scene_media_copy_user(track,size,md5,base+(s.display_pc&8191u),s.display,sizeof s.display) ||
        !scene_media_copy_user(track,size,md5,base+(s.mapper_pc&8191u),s.mapper,sizeof s.mapper))
        return false;
    static const uint8_t wait[]={0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
    if (s.main[0]!=0x20 || s.main[1]!=(uint8_t)s.wait_pc ||
        s.main[2]!=0x45 || memcmp(s.wait,wait,sizeof wait) || s.wait[10]!=0x28 || s.wait[11]!=0x60 ||
        memcmp(s.mapper,mapper,sizeof mapper) || s.display[0]!=0xa9 ||
        s.display[1]!=8 || s.display[2]!=0x20 || s.display[3]!=(uint8_t)s.mapper_pc ||
        s.display[4]!=(uint8_t)(s.mapper_pc>>8) || s.display[5]!=0x20 ||
        s.display[6]!=0x97 || s.display[7]!=0xa0) return false;
    /* The main-loop initializer calls a different bank-$68 routine from
     * the similarly addressed cold loader. Authenticate both spans. */
    unsigned prefix=jp ? 0x4210u : 0x4213u;
    unsigned refresh=jp ? 0x5d7bu : 0x5d7du;
    unsigned wrapper=jp ? 0x45ddu : 0x45e3u;
    const uint8_t prefix_code[]={0x73,0x40,0x20,0x45,0x20,0x02,0x00,
        0xa2,0xff,0xc2,0x4c,(uint8_t)refresh,(uint8_t)(refresh>>8)};
    const uint8_t refresh_code[]={0xa9,0xff,0x8d,0x36,0x20,0xa9,0xff,0x8d,0x37,0x20,
        0x20,(uint8_t)wrapper,(uint8_t)(wrapper>>8),0x41,0xc1,0x60};
    uint8_t actual[sizeof refresh_code];
    if (!scene_media_copy_user(track,size,md5,base+(prefix&8191u),actual,sizeof prefix_code) ||
        memcmp(actual,prefix_code,sizeof prefix_code) ||
        !scene_media_copy_user(track,size,md5,base+(refresh&8191u),actual,sizeof refresh_code) ||
        memcmp(actual,refresh_code,sizeof refresh_code)) return false;
    unsigned present=jp ? 0x4dbdu : 0x4dbcu;
    if (!scene_media_copy_user(track,size,md5,base+(present&8191u),
                               s.present,sizeof s.present)) return false;
    if (s.present[0]!=0xad || s.present[1]!=(jp ? 8u : 9u) ||
        s.present[2]!=0x2e || s.present[3]!=0xf0 || s.present[4]!=0x16 ||
        s.present[5]!=0x9c || s.present[8]!=0xa9 ||
        s.present[10]!=0x20 || s.present[11]!=(uint8_t)s.mapper_pc ||
        s.present[12]!=(uint8_t)(s.mapper_pc>>8) ||
        s.present[19]!=0x20 || s.present[20]!=(jp ? 0x4au : 0xcdu) ||
        s.present[21]!=0xba || s.present[26]!=0xff || s.present[27]!=0x60)
        return false;
    if (!scene_media_copy_user(track,size,md5,base+0x7au,s.present_next,
                               sizeof s.present_next)) return false;
    const uint8_t next[]={0x20,(uint8_t)(jp?0x45dd:0x45e3),0x45,0xc7,0xd5,
        0xad,(uint8_t)(jp?0xfc:0xfd),0x2d,0xf0,0x05,0x20,
        (uint8_t)(jp?0x45dd:0x45e3),0x45,(uint8_t)(jp?0x60:0x12),(uint8_t)(jp?0xbc:0xbe)};
    if (memcmp(s.present_next,next,sizeof next)) return false;
    {
        const uint8_t call[]={0x20,(uint8_t)(jp?0xdd:0xe3),0x45};
        const unsigned calls[]={0x19u,0x26u,0x39u,0x4eu,0x60u,0x70u,0x75u};
        if (!scene_media_copy_user(track,size,md5,base+0x89u,s.us_loop_tail,
                                   sizeof s.us_loop_tail)) return false;
        for(unsigned i=0;i<sizeof calls/sizeof calls[0];i++)
            if(calls[i]+sizeof call>sizeof s.us_loop_tail ||
               memcmp(s.us_loop_tail+calls[i],call,sizeof call)) return false;
        if(s.us_loop_tail[0]!=0xee || s.us_loop_tail[1]!=0x2b ||
           s.us_loop_tail[2]!=0x29) return false;
    }
    if (jp) {
        static const uint8_t after[]={0xa5,0x3d,0xd0,0x03,0x20,0xbd,0x4d,
            0xad,0xb7,0x28,0xcd,0xfc,0x2f,0x90,0x02,0x87,0x3d,
            0x0f,0x3d,0xc7,0x20,0x11,0x44,0x4c,0x50,0x40};
        if (!scene_media_copy_user(track,size,md5,base+0x103u,
            s.us_after_upload,sizeof s.us_after_upload) ||
            memcmp(s.us_after_upload,after,sizeof after)) return false;
        static const uint8_t entry[]={0xe6,0x08,0xad,0xba,0x42,0xd0,0x46};
        static const uint8_t helper[]={0xa9,0xcc,0x85,0xfa,0xa9,0x43,0x85,0xfb,0x20,0x1e,0xe0};
        static const uint8_t prior[]={0xa9,0x01,0xa2,0x13,0x8d,0xd6,0x43};
        static const uint8_t service[]={0x20,0x12,0xe0,0xc6,0x08,0x60};
        if (!scene_media_copy_user(track,size,md5,base+0x3f7u,
                s.jp_43f7,sizeof s.jp_43f7) ||
            memcmp(s.jp_43f7,prior,sizeof prior) ||
            memcmp(s.jp_43f7+0x14,service,sizeof service)) return false;
        if (!scene_media_copy_user(track,size,md5,base+0x411u,
                s.jp_4411,sizeof s.jp_4411) ||
            memcmp(s.jp_4411,entry,sizeof entry) ||
            memcmp(s.jp_4411+0x50,helper,sizeof helper) ||
            s.jp_4411[0x17]!=0x44 || s.jp_4411[0x18]!=0x37 ||
            s.jp_4411[0x28]!=0x44 || s.jp_4411[0x29]!=0x26 ||
            s.jp_4411[0x4d]!=0xc6 || s.jp_4411[0x4f]!=0x60) return false;

    }
    if (!jp) {
        static const uint8_t us_after_upload[]={
            0xa5,0x3d,0xd0,0x03,0x20,0xbc,0x4d,0xad,0xb7,0x28,
            0xcd,0xfd,0x2f,0x90,0x02,0x87,0x3d,0x0f,0x3d,0xc7,
            0x20,0x15,0x44,0x4c,0x50,0x40};
        if (!scene_media_copy_user(track,size,md5,base+0x103u,
                s.us_after_upload,sizeof s.us_after_upload) ||
            memcmp(s.us_after_upload,us_after_upload,sizeof us_after_upload)) return false;
        static const uint8_t flag_entry[]={0xe6,0x08,0xad,0xbd,0x42,0xd0,0x48};
        static const uint8_t flag_return[]={0xc6,0x08,0x60};
        if (!scene_media_copy_user(track,size,md5,base+0x415u,s.us_4415,sizeof s.us_4415) ||
            !scene_media_copy_user(track,size,md5,base+0x464u,s.us_4464,sizeof s.us_4464) ||
            memcmp(s.us_4415,flag_entry,sizeof flag_entry) ||
            memcmp(s.us_4464,flag_return,sizeof flag_return)) return false;
        if (!scene_media_copy_user(track,size,md5,base+0x41cu,s.us_441c,sizeof s.us_441c) ||
            s.us_441c[0]!=0xa9 || s.us_441c[1]!=0x0a ||
            s.us_441c[2]!=0x8d || s.us_441c[3]!=0xbd || s.us_441c[4]!=0x42 ||
            s.us_441c[0x33]!=0xd0 || s.us_441c[0x34]!=0x13) return false;
        static const uint8_t subq_prefix[]={0xa9,0xcf,0x85,0xfa,0xa9,0x43,0x85,0xfb};
        if (!scene_media_copy_user(track,size,md5,base+0x467u,s.us_4467,sizeof s.us_4467) ||
            memcmp(s.us_4467,subq_prefix,sizeof subq_prefix) ||
            s.us_441c[0x10]!=0x44 || s.us_441c[0x11]!=0x39 ||
            s.us_441c[0x21]!=0x44 || s.us_441c[0x22]!=0x28 ||
            s.us_441c[0x35]!=0xad || s.us_441c[0x36]!=0xbe ||
            s.us_441c[0x37]!=0x42 || s.us_441c[0x38]!=0xd0 ||
            s.us_441c[0x39]!=0x0e) return false;
    }
    unsigned outline=jp ? 0xba4au : 0xbacdu;
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(outline&8191u),
                               s.outline_prefix,sizeof s.outline_prefix)) return false;
    const uint8_t prefix_bytes[]={0x73,0xa7,0x20,(uint8_t)(jp?0x2c:0x09),
        0x2f,0x15,0x00,0x85,0xb7,0x20,(uint8_t)(jp?0x81:0x83),0x59};
    if (memcmp(s.outline_prefix,prefix_bytes,sizeof prefix_bytes)) return false;
    unsigned helper=jp ? 0x5981u : 0x5983u;
    static const uint8_t helper_code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,
        0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,
        0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
    if (sizeof helper_code!=sizeof s.outline_helper ||
        !scene_media_copy_user(track,size,md5,base+(helper&8191u),
                               s.outline_helper,sizeof s.outline_helper) ||
        memcmp(s.outline_helper,helper_code,sizeof helper_code)) return false;
    unsigned reader=jp ? 0xba56u : 0xbad9u;
    const uint8_t reader_code[]={0xa0,0x01,0xb1,0x01,0xc8,0xc9,0xff,0xf0,0x55,
        0x85,0xb1,0xb1,0x01,0xc8,0x85,0xaf,0xb1,0x01,0xc8,0x85,0xb0,
        0xb1,0x01,0xc8,0x85,0xae,0x5a,0x20,(uint8_t)(jp?0xc3:0x46),
        (uint8_t)(jp?0xb8:0xb9)};
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(reader&8191u),
                               s.outline_reader,sizeof s.outline_reader) ||
        memcmp(s.outline_reader,reader_code,sizeof reader_code)) return false;
    const uint8_t end_code[]={0x73,(uint8_t)(jp?0x2c:0x09),0x2f,0xa7,0x20,
        0x15,0x00,0x98,0x4c,(uint8_t)(jp?0xa3:0xa5),0x59};
    unsigned end=jp ? 0xbab4u : 0xbb37u;
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(end&8191u),
                               s.outline_end,sizeof s.outline_end) ||
        memcmp(s.outline_end,end_code,sizeof end_code)) return false;
    unsigned surface=jp ? 0xb8c3u : 0xb946u;
    const uint8_t surface_code[]={0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,
        0xbd,(uint8_t)(jp?0x42:0x48),0x48,0x64,0xb3,0x0a,0x26,0xb3,
        0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60};
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(surface&8191u),
                               s.surface_helper,sizeof s.surface_helper) ||
        memcmp(s.surface_helper,surface_code,sizeof surface_code)) return false;
    unsigned dispatch=jp ? 0x59a3u : 0x59a5u;
    static const uint8_t dispatch_code[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,
        0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
    if (!scene_media_copy_user(track,size,md5,base+(dispatch&8191u),
                               s.outline_dispatch,sizeof s.outline_dispatch) ||
        memcmp(s.outline_dispatch,dispatch_code,sizeof dispatch_code)) return false;
    unsigned record=jp ? 0xba74u : 0xbaf7u;
    const uint8_t record_code[]={0xa5,0xaf,0xc5,0xb1,0xf0,0x1a,0x38,0xe5,0xb1,
        0x1a,0x85,0xad,0xa6,0xb1,0xa4,0xb0,0x44,0x39,0xa5,0xae,0xc5,0xb0,
        0xf0,0x25,0xa5,0xad,0xa6,0xb1,0xa4,0xae,0x44,0x2b,0xa5,0xae,0x38,
        0xe5,0xb0,0x85,0xac,0xa6,0xb1,0xa4,0xb0,0x20,
        (uint8_t)(jp?0x5d:0xe0),0xbb,
        0xa5,0xaf,0xc5,0xb1,0xf0,0x09,0xa5,0xac,0xa6,0xaf,0xa4,0xb0,
        0x20,(uint8_t)(jp?0x5d:0xe0),0xbb,0x7a,0x80,0xa4};
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(record&8191u),
                               s.outline_record,sizeof s.outline_record) ||
        memcmp(s.outline_record,record_code,sizeof record_code)) return false;
    /* The outline record calls these two bank-$70 drawing loops. */
    unsigned horizontal=jp ? 0xbabfu : 0xbb42u;
    unsigned vertical=jp ? 0xbb5du : 0xbbe0u;
    unsigned address=jp ? 0xb8dfu : 0xb962u;
    const uint8_t h[]={0x86,0xbb,0x84,0xba,0x85,0xb9,0x20,(uint8_t)address,
        (uint8_t)(address>>8),0xa5,0xba,0x0a,0x85,0xba,0x44,0x16,0xa5,0xb9,
        0x18,0x65,0xbb,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,0x85,0xb9,
        0x64,0xbb,0x20,(uint8_t)(jp?0xb7:0x3a),(uint8_t)(jp?0xb8:0xb9),
        0x80,0xe9,0x60};
    const uint8_t v[]={0x86,0xbb,0x84,0xba,0x85,0xb8,0x20,(uint8_t)address,
        (uint8_t)(address>>8),0x44,0x1e,0xa5,0xb8,0x18,0x65,0xba,0x38,
        0xe9,0x08,0x90,0x0b,0xf0,0x09,0x85,0xb8,0x64,0xba,0x20,
        (uint8_t)(jp?0xa9:0x2c),(uint8_t)(jp?0xb8:0xb9),0x80,0xe9,0x60};
    const uint8_t a[]={0xa6,0xb6,0xbd,(uint8_t)(jp?0x44:0x4a),0x48,0x85,0xaa,
        0xbd,(uint8_t)(jp?0x45:0x4b),0x48,0x85,0xab,
        0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,0x05,0x44,0xb4,0x88,0xd0,0xfb,
        0x73,0xaa,0x20,0xb4,0x20,0x02,0x00,0xa5,0xbb,0x4a,0x4a,0x4a,
        0xa8,0xf0,0x0c,0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,
        0x02,0x00,0xa5,0xba,0x29,0x07,0x85,0xba,0xa5,0xbb,0x29,0x07,0x85,0xbb,0x60};
    const uint8_t ops[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,0xab,0x65,
        0xb3,0x85,0xab,0x60,0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,0x02,
        0xe6,0xb5,0x60};
    unsigned ops_pc=jp ? 0xb8a9u : 0xb92cu;
    if (sizeof h!=sizeof s.horizontal || sizeof v!=sizeof s.vertical ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(horizontal&8191u),
                               s.horizontal,sizeof s.horizontal) ||
        memcmp(s.horizontal,h,sizeof h) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(vertical&8191u),
                               s.vertical,sizeof s.vertical) ||
        memcmp(s.vertical,v,sizeof v) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(address&8191u),
                               s.surface_address,sizeof s.surface_address) ||
        memcmp(s.surface_address,a,sizeof a) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(ops_pc&8191u),
                               s.surface_ops,sizeof s.surface_ops) ||
        memcmp(s.surface_ops,ops,sizeof ops)) return false;
    /* Drawing routines and their indexed bit masks in bank $70. */
    unsigned hd=jp ? 0xbae5u : 0xbb68u, vd=jp ? 0xbb86u : 0xbc09u;
    unsigned hm=jp ? 0xb991u : 0xba14u, vm=jp ? 0xbb7eu : 0xbc01u;
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(hd&8191u),
                               s.horizontal_draw,sizeof s.horizontal_draw) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(vd&8191u),
                               s.vertical_draw,sizeof s.vertical_draw) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(hm&8191u),
                               s.horizontal_masks,sizeof s.horizontal_masks) ||
        !scene_media_copy_user(track,size,md5,base+8u*8192u+(vm&8191u),
                               s.vertical_masks,sizeof s.vertical_masks) ||
        s.horizontal_draw[0]!=0x78 || s.horizontal_draw[119]!=0x60 ||
        s.vertical_draw[0]!=0x78 || s.vertical_draw[54]!=0x60) return false;
    unsigned vh=jp ? 0xba05u : 0xba88u;
    if (!scene_media_copy_user(track,size,md5,base+8u*8192u+(vh&8191u),
                               s.vertical_helper,sizeof s.vertical_helper) ||
        s.vertical_helper[0]!=0xa5 || s.vertical_helper[11]!=0x90 ||
        s.vertical_helper[23]!=0x0f || s.vertical_helper[66]!=0xd0 ||
        s.vertical_helper[68]!=0x60) return false;
    s.tag=TAG; *out=s; return true;
}

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t pc,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint8_t v;
        if (!rd(b,(uint16_t)(pc+i),&v) || v!=p[i]) return false;
    }
    return true;
}
/* The startup caller retains the selected far gateway and its reverse
 * trampoline. depth is the number of bytes above the raw $4621/$4627. */
/* $4DAD calls the same outline renderer with a coordinate-setup frame.
 * The saved page and the enclosing actor/trampoline return are retained. */
static bool us_actor_outline_frame(TheronV1SceneColdMappedBus *b)
{
    uint8_t v;
    const uint8_t outer[]={0xad,0xcd,0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
    return b && b->bound && b->mpr[2]==0x68 && b->mpr[3]==0x6b &&
        b->mpr[5]==0x70 && b->mpr[6]==0x6d &&
        rd(b,0x21f4,&v) &&
        v>=0x68 && v<=0x87 && matches(b,0x21f5,outer,sizeof outer) &&
        matches(b,0x4dad,(const uint8_t[]){0x20,0xcd,0xba},3);
}
static bool startup_outline_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,bool jp)
{
    const uint8_t frame[]={
        jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
        jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    uint8_t v;
    if (b->mpr[6]!=0x6bu || !rd(b,0x4036,&v) || v!=(jp?0x4au:0x50u))
        return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u+i)),&v) ||
            v!=frame[i]) return false;
    const uint8_t caller[]={0x20,jp?0x4a:0xcd,0xba};
    return matches(b,jp?0x4933u:0x4939u,caller,sizeof caller);
}
static bool startup_outline_word(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned depth,uint16_t word)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+2u)),&hi) &&
        (uint16_t)(lo|((unsigned)hi<<8))==word;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
static uint16_t main_target(const TheronV1NativeSceneMainSource *s,uint16_t pc)
{
    size_t i=(size_t)(pc-0x4050u)+1u;
    return (uint16_t)(s->main[i]|(unsigned)s->main[i+1u]<<8);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(!v ? 2u : 0u)); }

static bool horizontal_draw_pc(unsigned off)
{
    switch (off) {
    case 0: return true;
    case 1: return true;
    case 3: return true;
    case 10: return true;
    case 12: return true;
    case 19: return true;
    case 20: return true;
    case 22: return true;
    case 25: return true;
    case 27: return true;
    case 29: return true;
    case 31: return true;
    case 33: return true;
    case 34: return true;
    case 36: return true;
    case 37: return true;
    case 39: return true;
    case 41: return true;
    case 42: return true;
    case 45: return true;
    case 47: return true;
    case 49: return true;
    case 51: return true;
    case 53: return true;
    case 55: return true;
    case 57: return true;
    case 59: return true;
    case 62: return true;
    case 64: return true;
    case 66: return true;
    case 68: return true;
    case 70: return true;
    case 73: return true;
    case 75: return true;
    case 77: return true;
    case 79: return true;
    case 81: return true;
    case 84: return true;
    case 86: return true;
    case 88: return true;
    case 90: return true;
    case 92: return true;
    case 95: return true;
    case 97: return true;
    case 99: return true;
    case 100: return true;
    case 102: return true;
    case 109: return true;
    case 111: return true;
    case 118: return true;
    case 119: return true;
    default: return false;
    }
}
static bool vertical_draw_pc(unsigned off)
{
    switch (off) {
    case 0: return true;
    case 1: return true;
    case 3: return true;
    case 10: return true;
    case 12: return true;
    case 19: return true;
    case 20: return true;
    case 22: return true;
    case 25: return true;
    case 27: return true;
    case 29: return true;
    case 31: return true;
    case 34: return true;
    case 35: return true;
    case 37: return true;
    case 44: return true;
    case 46: return true;
    case 53: return true;
    case 54: return true;
    default: return false;
    }
}
static bool vertical_helper_pc(unsigned off)
{
    switch (off) {
    case 0: return true;
    case 2: return true;
    case 3: return true;
    case 4: return true;
    case 6: return true;
    case 7: return true;
    case 9: return true;
    case 11: return true;
    case 13: return true;
    case 15: return true;
    case 16: return true;
    case 18: return true;
    case 19: return true;
    case 21: return true;
    case 23: return true;
    case 26: return true;
    case 28: return true;
    case 30: return true;
    case 32: return true;
    case 34: return true;
    case 37: return true;
    case 39: return true;
    case 41: return true;
    case 43: return true;
    case 45: return true;
    case 48: return true;
    case 50: return true;
    case 52: return true;
    case 54: return true;
    case 56: return true;
    case 59: return true;
    case 61: return true;
    case 63: return true;
    case 64: return true;
    case 65: return true;
    case 66: return true;
    case 68: return true;
    default: return false;
    }
}
bool theron_v1_native_scene_main_owns(const TheronV1NativeSceneMainSource *s,
    const TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    if (!s || s->tag!=TAG || !b || !b->bound || b->mpr[2]!=0x68u ||
        b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u || b->mpr[7]!=0) return false;
    unsigned prefix=s->display_pc==0x4222u ? 0x4210u : 0x4213u;
    unsigned refresh=s->display_pc==0x4222u ? 0x5d7bu : 0x5d7du;
    if (pc==prefix || pc==prefix+7u || pc==prefix+9u || pc==prefix+10u ||
        pc==refresh || pc==refresh+2u || pc==refresh+5u ||
        pc==refresh+7u || pc==refresh+10u || pc==refresh+15u) return true;
    bool jp=s->display_pc==0x4222u;
    if ((jp || b->mpr[6]==0x69u) && pc>=0x4089u && pc<0x4103u) {
        switch(pc) {
        case 0x4089: case 0x408c: case 0x408e: case 0x4091: case 0x4093:
        case 0x4096: case 0x4099: case 0x409b: case 0x409e: case 0x40a0:
        case 0x40a2: case 0x40a7: case 0x40aa: case 0x40ac: case 0x40af:
        case 0x40b4: case 0x40b6: case 0x40b9: case 0x40bb: case 0x40bd:
        case 0x40c0: case 0x40c2: case 0x40c7: case 0x40ca: case 0x40cc:
        case 0x40cf: case 0x40d2: case 0x40d4: case 0x40d7: case 0x40dc:
        case 0x40de: case 0x40e1: case 0x40e3: case 0x40e6:
        case 0x40e9: case 0x40ee: case 0x40f1: case 0x40f3: case 0x40f6:
        case 0x40f9: case 0x40fe: return true;
        default: return false;
        }
    }
    if ((jp || b->mpr[6]==0x69u)) {
        switch (pc) {
        case 0x4103: case 0x4105: case 0x4107: case 0x410a: case 0x410d:
        case 0x4110: case 0x4112: case 0x4114: case 0x4117: case 0x411a:
            return true;
        default: break;
        }
    }
    if (jp) {
        switch (pc) {
        case 0x43f7: case 0x43f9: case 0x43fb: case 0x43fe: case 0x4400:
        case 0x4402: case 0x4404: case 0x4406: case 0x4408: case 0x4409:
        case 0x440b: case 0x440e: case 0x4410: return true;
        case 0x4411: case 0x4413: case 0x4416: case 0x4418: case 0x441a:
        case 0x441d: case 0x4420: case 0x4422: case 0x4424: case 0x4426:
        case 0x4428: case 0x442a: case 0x442c: case 0x442f: case 0x4431:
        case 0x4433: case 0x4435: case 0x4437: case 0x4439: case 0x443b:
        case 0x443d: case 0x443f: case 0x4441: case 0x4443: case 0x4445:
        case 0x4447: case 0x4449: case 0x444b: case 0x444e: case 0x4450:
        case 0x4453: case 0x4454: case 0x4457: case 0x445a: case 0x445c:
        case 0x445e: case 0x4460: case 0x4461: case 0x4463: case 0x4465:
        case 0x4467: case 0x4469: case 0x446c: case 0x446e: case 0x4470:
        case 0x4471: case 0x4472: case 0x4475: case 0x4477: case 0x447a:
            return true;
        default: break;
        }
    }
    if (!jp && b->mpr[6]==0x69u) {
        switch (pc) {
        case 0x4415: case 0x4417: case 0x441a: case 0x4464: case 0x4466:
            return true;
        case 0x441c: case 0x441e: case 0x4421: case 0x4424: case 0x4426:
        case 0x4428: case 0x442a: case 0x4435: case 0x4437: case 0x4439:
        case 0x443b: case 0x4449: case 0x444b: case 0x444d: case 0x444f:
        case 0x442c: case 0x443d: case 0x4451: case 0x4454:
        case 0x4467: case 0x4469: case 0x446b: case 0x446d:
            return true;
        default: break;
        }
    }
    unsigned after=jp?0x47d8u:0x47deu, clear=jp?0x4835u:0x483bu;
    if (b->mpr[6]==0x69u && (pc==after || pc==after+2u || pc==after+5u ||
        pc==clear || pc==clear+2u || pc==clear+5u)) return true;
    unsigned present=s->display_pc==0x4222u ? 0x4dbdu : 0x4dbcu;
    if (pc>=present && pc<=present+27u) {
        unsigned off=pc-present;
        return off==0 || off==3 || off==5 || off==8 || off==10 ||
            off==13 || off==15 || off==17 || off==19 || off==27;
    }
    if (pc==0x4175u && b->mpr[3]==0x69u && b->mpr[4]==0x6au &&
        b->mpr[5]==0x70u && b->mpr[6]==0x69u) return true;
    unsigned outline=s->display_pc==0x4222u ? 0xba4au : 0xbacdu;
    if (pc==outline || pc==outline+7u || pc==outline+9u) return true;
    unsigned end=s->display_pc==0x4222u ? 0xbab4u : 0xbb37u;
    if (pc==end || pc==end+7u || pc==end+8u) return true;
    unsigned record=s->display_pc==0x4222u ? 0xba74u : 0xbaf7u;
    if (pc>=record && pc<record+64u) {
        switch (pc-record) {
        case 0: case 2: case 4: case 6: case 7: case 9: case 10: case 12:
        case 14: case 16: case 18: case 20: case 22: case 24: case 26:
        case 28: case 30: case 32: case 34: case 35: case 37: case 39:
        case 41: case 43: case 46: case 48: case 50: case 52: case 54:
        case 56: case 58: case 61: case 62: return true;
        default: return false;
        }
    }
    unsigned dispatch=s->display_pc==0x4222u ? 0x59a3u : 0x59a5u;
    if (pc>=dispatch && pc<dispatch+22u) {
        switch (pc-dispatch) {
        case 0: case 1: case 3: case 5: case 7: case 9: case 11:
        case 13: case 14: case 16: case 17: case 19: return true;
        default: return false;
        }
    }
    unsigned surface=s->display_pc==0x4222u ? 0xb8c3u : 0xb946u;
    if (pc>=surface && pc<surface+28u) {
        switch (pc-surface) {
        case 0: case 2: case 3: case 4: case 5: case 7: case 8: case 11:
        case 13: case 14: case 16: case 17: case 19: case 20: case 22:
        case 23: case 25: case 27: return true;
        default: return false;
        }
    }
    unsigned vh=s->display_pc==0x4222u ? 0xba05u : 0xba88u;
    if (pc>=vh && pc<vh+69u) return vertical_helper_pc(pc-vh);
    unsigned hd=s->display_pc==0x4222u ? 0xbae5u : 0xbb68u;
    unsigned vd=s->display_pc==0x4222u ? 0xbb86u : 0xbc09u;
    if (pc>=hd && pc<hd+120u) return horizontal_draw_pc(pc-hd);
    if (pc>=vd && pc<vd+55u) return vertical_draw_pc(pc-vd);
    unsigned horizontal=s->display_pc==0x4222u ? 0xbabfu : 0xbb42u;
    unsigned vertical=s->display_pc==0x4222u ? 0xbb5du : 0xbbe0u;
    unsigned address=s->display_pc==0x4222u ? 0xb8dfu : 0xb962u;
    if (pc>=horizontal && pc<horizontal+38u) {
        switch (pc-horizontal) {
        case 0: case 2: case 4: case 6: case 9: case 11: case 12:
        case 14: case 16: case 18: case 19: case 21: case 22: case 24:
        case 26: case 28: case 30: case 32: case 35: case 37: return true;
        default: return false;
        }
    }
    if (pc>=vertical && pc<vertical+33u) {
        switch (pc-vertical) {
        case 0: case 2: case 4: case 6: case 9: case 11: case 13:
        case 14: case 16: case 17: case 19: case 21: case 23: case 25:
        case 27: case 30: case 32: return true;
        default: return false;
        }
    }
    if (pc>=address && pc<address+65u) {
        switch (pc-address) {
        case 0: case 2: case 5: case 7: case 10: case 12: case 14: case 15:
        case 16: case 17: case 18: case 20: case 22: case 23: case 25:
        case 32: case 34: case 35: case 36: case 37: case 38: case 40:
        case 42: case 43: case 45: case 52: case 54: case 56: case 58:
        case 60: case 62: case 64: return true;
        default: return false;
        }
    }
    unsigned ops=s->display_pc==0x4222u ? 0xb8a9u : 0xb92cu;
    if (pc>=ops && pc<ops+26u) {
        switch (pc-ops) {
        case 0: case 2: case 3: case 5: case 7: case 9: case 11: case 13:
        case 14: case 16: case 17: case 19: case 21: case 23: case 25: return true;
        default: return false;
        }
    }
    unsigned reader=s->display_pc==0x4222u ? 0xba56u : 0xbad9u;
    if (pc>=reader && pc<reader+30u) {
        switch (pc-reader) {
        case 0: case 2: case 4: case 5: case 7: case 9: case 11:
        case 13: case 14: case 16: case 18: case 19: case 21:
        case 23: case 24: case 26: case 27: return true;
        default: return false;
        }
    }
    unsigned helper=s->display_pc==0x4222u ? 0x5981u : 0x5983u;
    if (pc>=helper && pc<helper+34u) {
        unsigned off=pc-helper;
        switch (off) {
        case 0: case 1: case 2: case 3: case 5: case 6: case 8:
        case 10: case 12: case 14: case 15: case 17: case 18: case 20:
        case 21: case 22: case 24: case 26: case 27: case 28: case 30: case 31:
            return true;
        default: return false;
        }
    }
    switch (pc) {
    case 0x4050: case 0x4053: case 0x4056: case 0x4058: case 0x405a:
    case 0x405d: case 0x4060: case 0x4062: case 0x4064: case 0x4067:
    case 0x4069: case 0x406b: case 0x406d: case 0x406f: case 0x4072:
    case 0x4074: case 0x4077: case 0x407a: case 0x407f:
    case 0x4082: case 0x4084: return true;
    default:
        if (pc>=s->wait_pc && pc<=s->wait_pc+11u) {
            unsigned off=pc-s->wait_pc;
            return off==0 || off==1 || off==2 || off==5 || off==8 || off==10 || off==11;
        }
        if (pc>=s->display_pc && pc<=s->display_pc+5u)
            return pc==s->display_pc || pc==s->display_pc+2u || pc==s->display_pc+5u;
        if (pc>=s->mapper_pc && pc<s->mapper_pc+10u) {
            unsigned off=pc-s->mapper_pc;
            return off==0 || off==1 || off==2 || off==3 || off==5 ||
                off==7 || off==8 || off==9;
        }
        return false;
    }
}

/* Execute the source drawing code one instruction at a time. Block transfers
 * use the live VDC ports and preserve the CPU registers on the hardware stack. */
static TheronV1NativeSceneMainResult draw_step(const TheronV1NativeSceneMainSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,unsigned kind)
{
#define DNEED(x) do { if (!(x)) return THERON_NATIVE_MAIN_INVALID; } while (0)
    bool jp=s->display_pc==0x4222u;
    bool vertical=kind==1, helper=kind==2;
    uint16_t base=helper?(jp?0xba05:0xba88):
        vertical?(jp?0xbb86:0xbc09):(jp?0xbae5:0xbb68);
    const uint8_t *code=helper?s->vertical_helper:
        vertical?s->vertical_draw:s->horizontal_draw;
    size_t size=helper?sizeof s->vertical_helper:
        vertical?sizeof s->vertical_draw:sizeof s->horizontal_draw;
    TheronV1ColdCpu c=*cpu;
    DNEED(b->mpr[5]==0x70 && matches(b,base,code,size));
    unsigned off=c.pc-base;
    uint8_t op=code[off],v=0,lo=0,hi=0;
    unsigned n=0;
    TheronV1NativeSceneMainResult r=THERON_NATIVE_MAIN_STEP;
    if (off==0) {
        DNEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
              rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        uint16_t ret=(uint16_t)((unsigned)hi<<8|lo);
        DNEED(ret==(helper?(jp?0xbba7:0xbc2a):
                    vertical?(jp?0xbb67:0xbbea):(jp?0xbace:0xbb51)));
    }
    if ((op&0x0fu)==0x0fu) {
        DNEED(rd(b,(uint16_t)(0x2000u|code[off+1u]),&v));
        bool take=!!(v&(1u<<((op>>4)&7u)))==!!(op&0x80u);
        c.pc=(uint16_t)(c.pc+3u+(take?(int8_t)code[off+2u]:0));
        n=take?8:6;
    } else switch (op) {
    case 0x78: c.p|=4u; ++c.pc; n=2; break;
    case 0x58: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x03:
        DNEED(wr(b,0,code[off+1u])); c.pc+=2; n=4; break;
    case 0x73: case 0xf3: case 0xe3: {
        uint16_t src=(uint16_t)(code[off+1u]|(unsigned)code[off+2u]<<8);
        uint16_t dst=(uint16_t)(code[off+3u]|(unsigned)code[off+4u]<<8);
        unsigned len=code[off+5u]|(unsigned)code[off+6u]<<8;
        DNEED((op==0x73 && len==2 && (src==0x20aa || src==0x20b4) && dst==2) ||
              (op==0xf3 && src==2 && dst==0x2062 && len==32) ||
              (op==0xe3 && src==0x2062 && dst==2 && len==32));
        DNEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned j=0;j<len;j++) {
            uint16_t from=(uint16_t)(src+(op==0xf3?(j&1u):j));
            uint16_t to=(uint16_t)(dst+(op==0xe3?(j&1u):j));
            DNEED(rd(b,from,&v) && wr(b,to,v));
        }
        DNEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc+=7; n=17u+6u*len; break;
    }
    case 0xa6: case 0xa5: case 0xb5: {
        uint8_t zp=code[off+1u];
        if (op==0xb5) zp=(uint8_t)(zp+c.x);
        DNEED(rd(b,(uint16_t)(0x2000u|zp),&v));
        if (op==0xa6) { c.x=v; nz(&c,c.x); }
        else { c.a=v; nz(&c,c.a); }
        c.pc+=2; n=4; break;
    }
    case 0xbd: {
        uint16_t addr=(uint16_t)(code[off+1u]|(unsigned)code[off+2u]<<8);
        uint16_t hm=jp?0xb991:0xba14, vm=jp?0xbb7e:0xbc01;
        DNEED((addr==hm || addr==(uint16_t)(hm+8u) || addr==vm) && c.x<8u);
        DNEED(addr==vm ? matches(b,vm,s->vertical_masks,sizeof s->vertical_masks) :
              matches(b,hm,s->horizontal_masks,sizeof s->horizontal_masks));
        DNEED(rd(b,(uint16_t)(addr+c.x),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0x85: case 0x95: {
        uint8_t zp=code[off+1u]; if (op==0x95) zp=(uint8_t)(zp+c.x);
        DNEED(wr(b,(uint16_t)(0x2000u|zp),c.a)); c.pc+=2; n=4; break;
    }
    case 0x49: c.a^=code[off+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x65: {
        DNEED(rd(b,(uint16_t)(0x2000u|code[off+1u]),&v));
        unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t value=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
            ((~(c.a^v)&(c.a^value)&0x80u)?0x40u:0u));
        c.a=value; nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xc9: {
        uint8_t rhs=code[off+1u]; c.p=(uint8_t)((c.p&~1u)|(c.a>=rhs?1u:0u));
        nz(&c,(uint8_t)(c.a-rhs)); c.pc+=2; n=2; break;
    }
    case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xb0: {
        bool take=!!(c.p&1u);
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
        n=take?4:2; break;
    }
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x25: case 0x05:
        DNEED(rd(b,(uint16_t)(0x2000u|code[off+1u]),&v));
        c.a=op==0x25?(uint8_t)(c.a&v):(uint8_t)(c.a|v);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x20: {
        uint16_t target=(uint16_t)(code[off+1u]|(unsigned)code[off+2u]<<8);
        DNEED(vertical && target==(jp?0xba05:0xba88));
        DNEED(call(b,&c,target)); n=7; break;
    }
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xa9: c.a=code[off+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x90: case 0xd0: {
        bool take=op==0x90 ? !(c.p&1u) : !(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1u]:0));
        n=take?4:2; break;
    }
    case 0x38: c.p|=1u; ++c.pc; n=2; break;
    case 0xe5: {
        DNEED(rd(b,(uint16_t)(0x2000u|code[off+1u]),&v));
        uint8_t rhs=(uint8_t)~v, old=c.a;
        unsigned sum=(unsigned)old+rhs+(c.p&1u); c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
            (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
        nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x88: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x60: {
        DNEED(pop(b,&c,&lo) && pop(b,&c,&hi));
        uint16_t ret=(uint16_t)((unsigned)hi<<8|lo);
        DNEED(ret==(helper?(jp?0xbba7:0xbc2a):
                    vertical?(jp?0xbb67:0xbbea):(jp?0xbace:0xbb51)));
        c.pc=(uint16_t)(ret+1u); n=7; break;
    }
    default: return THERON_NATIVE_MAIN_INVALID;
    }
    *cpu=c; *cycles=n;
#undef DNEED
    return r;
}

/* Startup and the main loop share the same source-owned horizontal writer.
 * Block transfers must be resumed by the caller's clock, never executed by
 * draw_step's synchronous main-loop path. */
TheronV1NativeSceneMainResult theron_v1_native_scene_horizontal_step(
    const TheronV1NativeSceneMainSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc)) return THERON_NATIVE_MAIN_INVALID;
    unsigned base=s->display_pc==0x4222u ? 0xbae5u : 0xbb68u;
    if (cpu->pc<base || cpu->pc>=base+120u) return THERON_NATIVE_MAIN_INVALID;
    uint8_t op=s->horizontal_draw[cpu->pc-base];
    if (op==0x73u || op==0xf3u || op==0xe3u) return THERON_NATIVE_MAIN_INVALID;
    return draw_step(s,b,cpu,cycles,0);
}

bool theron_v1_native_scene_horizontal_transfer_begin(
    const TheronV1NativeSceneMainSource *s,TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned ratio)
{
    if (!t || t->active || !cpu || (cpu->p&0x28u) ||
        (ratio!=3u && ratio!=12u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc) || b->mpr[5]!=0x70u)
        return false;
    unsigned base=s->display_pc==0x4222u ? 0xbae5u : 0xbb68u;
    if (cpu->pc!=base+3u && cpu->pc!=base+12u &&
        cpu->pc!=base+102u && cpu->pc!=base+111u) return false;
    if (!matches(b,(uint16_t)base,s->horizontal_draw,sizeof s->horizontal_draw))
        return false;
    unsigned off=cpu->pc-base;
    const uint8_t *p=s->horizontal_draw+off;
    uint16_t src=(uint16_t)(p[1]|((unsigned)p[2]<<8));
    uint16_t dst=(uint16_t)(p[3]|((unsigned)p[4]<<8));
    unsigned len=p[5]|((unsigned)p[6]<<8), mode;
    if (p[0]==0x73u && len==2u && (src==0x20aau || src==0x20b4u) && dst==2u)
        mode=0;
    else if (p[0]==0xf3u && src==2u && dst==0x2062u && len==32u) mode=1;
    else if (p[0]==0xe3u && src==0x2062u && dst==2u && len==32u) mode=0;
    else return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=mode,.len=len,
        .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}

TheronV1NativeSceneMainResult theron_v1_native_scene_vertical_step(
    const TheronV1NativeSceneMainSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc)) return THERON_NATIVE_MAIN_INVALID;
    unsigned base=s->display_pc==0x4222u ? 0xbb86u : 0xbc09u;
    if (cpu->pc<base || cpu->pc>=base+55u) return THERON_NATIVE_MAIN_INVALID;
    uint8_t op=s->vertical_draw[cpu->pc-base];
    if (op==0x73u || op==0xf3u || op==0xe3u) return THERON_NATIVE_MAIN_INVALID;
    return draw_step(s,b,cpu,cycles,1);
}

bool theron_v1_native_scene_vertical_transfer_begin(
    const TheronV1NativeSceneMainSource *s,TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned ratio)
{
    if (!t || t->active || !cpu || (cpu->p&0x28u) ||
        (ratio!=3u && ratio!=12u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc) || b->mpr[5]!=0x70u)
        return false;
    unsigned base=s->display_pc==0x4222u ? 0xbb86u : 0xbc09u;
    if (cpu->pc!=base+3u && cpu->pc!=base+12u &&
        cpu->pc!=base+37u && cpu->pc!=base+46u) return false;
    if (!matches(b,(uint16_t)base,s->vertical_draw,sizeof s->vertical_draw))
        return false;
    const uint8_t *p=s->vertical_draw+(cpu->pc-base);
    uint16_t src=(uint16_t)(p[1]|((unsigned)p[2]<<8));
    uint16_t dst=(uint16_t)(p[3]|((unsigned)p[4]<<8));
    unsigned len=p[5]|((unsigned)p[6]<<8), mode;
    if (p[0]==0x73u && src==0x20aau && dst==2u && len==2u) mode=0;
    else if (p[0]==0xf3u && src==2u && dst==0x2062u && len==32u) mode=1;
    else if (p[0]==0xe3u && src==0x2062u && dst==2u && len==32u) mode=0;
    else return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=mode,.len=len,
        .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}

bool theron_v1_native_scene_surface_transfer_begin(
    const TheronV1NativeSceneMainSource *s,TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned ratio)
{
    if (!t || t->active || !cpu || (cpu->p&0x28u) ||
        (ratio!=3u && ratio!=12u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc) || b->mpr[5]!=0x70u)
        return false;
    unsigned base=s->display_pc==0x4222u ? 0xb8dfu : 0xb962u;
    if (cpu->pc!=base+25u && cpu->pc!=base+45u) return false;
    if (!matches(b,(uint16_t)base,s->surface_address,sizeof s->surface_address))
        return false;
    const uint8_t *p=s->surface_address+(cpu->pc-base);
    uint16_t src=(uint16_t)(p[1]|((unsigned)p[2]<<8));
    uint16_t dst=(uint16_t)(p[3]|((unsigned)p[4]<<8));
    if (p[0]!=0x73u || (cpu->pc==base+25u ? (src!=0x20aau || dst!=0x20b4u) :
        (src!=0x20b4u || dst!=0x20aau)) || p[5]!=2u || p[6]!=0u) return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=2,
        .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}

bool theron_v1_native_scene_outline_transfer_begin(
    const TheronV1NativeSceneMainSource *s,TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,unsigned ratio)
{
    if (!t || t->active || !cpu || (cpu->p&0x28u) ||
        (ratio!=3u && ratio!=12u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc) || b->mpr[5]!=0x70u)
        return false;
    bool jp=s->display_pc==0x4222u;
    uint16_t pc=jp?0xbab4u:0xbb37u, src=jp?0x2f2cu:0x2f09u;
    if (cpu->pc!=pc || s->outline_end[0]!=0x73u ||
        s->outline_end[1]!=(uint8_t)src || s->outline_end[2]!=0x2fu ||
        s->outline_end[3]!=0xa7u || s->outline_end[4]!=0x20u ||
        s->outline_end[5]!=0x15u || s->outline_end[6]!=0 ||
        !matches(b,pc,s->outline_end,sizeof s->outline_end)) return false;
    *t=(TheronV1NativeLoadedTia){.src=src,.dst=0x20a7u,.mode=3,.len=21,
        .ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}

TheronV1NativeSceneMainResult theron_v1_native_scene_main_step(
    const TheronV1NativeSceneMainSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_scene_main_owns(s,b,cpu->pc) ||
        !matches(b,0x4050,s->main,sizeof s->main))
        return THERON_NATIVE_MAIN_INVALID;
    unsigned hd=s->display_pc==0x4222u ? 0xbae5u : 0xbb68u;
    unsigned vd=s->display_pc==0x4222u ? 0xbb86u : 0xbc09u;
    unsigned vh=s->display_pc==0x4222u ? 0xba05u : 0xba88u;
    if (cpu->pc>=vh && cpu->pc<vh+69u)
        return draw_step(s,b,cpu,cycles,2);
    if (cpu->pc>=hd && cpu->pc<hd+120u)
        return draw_step(s,b,cpu,cycles,0);
    if (cpu->pc>=vd && cpu->pc<vd+55u)
        return draw_step(s,b,cpu,cycles,1);
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v,lo,hi;
    TheronV1NativeSceneMainResult result=THERON_NATIVE_MAIN_STEP;
#define NEED(x) do { if (!(x)) return THERON_NATIVE_MAIN_INVALID; } while (0)
    unsigned prefix=s->display_pc==0x4222u ? 0x4210u : 0x4213u;
    unsigned refresh=s->display_pc==0x4222u ? 0x5d7bu : 0x5d7du;
    bool jp=s->display_pc==0x4222u;
    uint16_t after=jp?0x47d8u:0x47deu, clear=jp?0x4835u:0x483bu;
    if (c.pc==after || c.pc==after+2u || c.pc==after+5u ||
        c.pc==clear || c.pc==clear+2u || c.pc==clear+5u) {
        const uint8_t post[]={0xb0,0x03,0x4c,(uint8_t)clear,(uint8_t)(clear>>8),
            0x20,jp?0xdd:0xe3,0x45,0x07,0xac};
        const uint8_t finish[]={0xa6,0x3e,0x20,jp?0x6e:0x73,0x4f,0x60};
        NEED(b->mpr[6]==0x69u && matches(b,after,post,sizeof post) &&
             matches(b,clear,finish,sizeof finish));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==0x4066u);
        if (c.pc==after) {
            if (c.p&1u) { c.pc=(uint16_t)(after+5u); n=4; }
            else { c.pc=(uint16_t)(after+2u); n=2; }
        } else if (c.pc==after+2u) { c.pc=clear; n=4; }
        else if (c.pc==after+5u) {
            NEED(call(b,&c,jp?0x45ddu:0x45e3u)); n=7;
            result=THERON_NATIVE_MAIN_CALL;
        } else if (c.pc==clear) {
            NEED(rd(b,0x203e,&c.x)); nz(&c,c.x); c.pc+=2; n=4;
        } else if (c.pc==clear+2u) {
            NEED(call(b,&c,jp?0x4f6eu:0x4f73u)); n=7;
            result=THERON_NATIVE_MAIN_CALL;
        } else {
            NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7;
        }
    } else if (c.pc>=prefix && c.pc<=prefix+10u) {
        const uint8_t code[]={0x73,0x40,0x20,0x45,0x20,0x02,0x00,
            0xa2,0xff,0xc2,0x4c,(uint8_t)refresh,(uint8_t)(refresh>>8)};
        NEED(matches(b,(uint16_t)prefix,code,sizeof code));
        switch (c.pc-prefix) {
        case 0: {
            /* TII preserves registers through the hardware stack. */
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<2u;j++) {
                NEED(rd(b,(uint16_t)(0x2040u+j),&v));
                NEED(wr(b,(uint16_t)(0x2045u+j),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 7: c.x=0xff; nz(&c,c.x); c.pc+=2; n=2; break;
        case 9: c.y=0; ++c.pc; n=2; break; /* CLY does not affect P */
        case 10: c.pc=(uint16_t)refresh; n=4; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=refresh && c.pc<=refresh+15u) {
        unsigned wrapper=s->display_pc==0x4222u ? 0x45ddu : 0x45e3u;
        const uint8_t code[]={0xa9,0xff,0x8d,0x36,0x20,0xa9,0xff,0x8d,0x37,0x20,
            0x20,(uint8_t)wrapper,(uint8_t)(wrapper>>8),0x41,0xc1,0x60};
        NEED(matches(b,(uint16_t)refresh,code,sizeof code));
        switch (c.pc-refresh) {
        case 0: case 5: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2: case 7:
            NEED(wr(b,c.pc-refresh==2u ? 0x2036 : 0x2037,c.a));
            c.pc+=3; n=5; break;
        case 10: NEED(call(b,&c,(uint16_t)wrapper)); n=7;
            result=THERON_NATIVE_MAIN_CALL; break;
        case 15: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=s->wait_pc && c.pc<=s->wait_pc+11u) {
        NEED(matches(b,s->wait_pc,s->wait,sizeof s->wait));
        switch (c.pc-s->wait_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
        case 2: NEED(rd(b,0x28b7,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 5: {
            NEED(rd(b,0x28b7,&v));
            uint8_t d=(uint8_t)(c.a-v);
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u)); nz(&c,d);
            c.pc+=3; n=5; break;
        }
        case 8: c.pc=(uint16_t)(s->wait_pc+((c.p&2u) ? 5u : 10u));
            n=(c.p&2u) ? 4 : 2; break;
        case 10: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 11: NEED(pop(b,&c,&lo) && pop(b,&c,&hi)); c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
            n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=s->display_pc && c.pc<=s->display_pc+5u) {
        NEED(matches(b,s->display_pc,s->display,sizeof s->display));
        if (c.pc==s->display_pc) { c.a=8; nz(&c,c.a); c.pc+=2; n=2; }
        else if (c.pc==s->display_pc+2u) { NEED(call(b,&c,s->mapper_pc)); n=7; }
        else { NEED(call(b,&c,0xa097)); n=7; result=THERON_NATIVE_MAIN_CALL_A097; }
    } else if (c.pc>=(s->display_pc==0x4222u ? 0x4dbdu : 0x4dbcu) &&
               c.pc<=(s->display_pc==0x4222u ? 0x4df4u : 0x4df3u)) {
        uint16_t base=s->display_pc==0x4222u ? 0x4dbd : 0x4dbc;
        NEED(matches(b,base,s->present,sizeof s->present));
        /* $4077 and the post-upload $4107 call share this body. */
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        NEED((lo==0x79u && hi==0x40u) ||
             ((jp || b->mpr[6]==0x69u) && lo==0x09u && hi==0x41u &&
              matches(b,0x4103u,s->us_after_upload,sizeof s->us_after_upload)));
        switch (c.pc-base) {
        case 0: NEED(rd(b,(uint16_t)(0x2e00u|s->present[1]),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 3: c.pc=(uint16_t)(base+((c.p&2u) ? 27u : 5u));
            n=(c.p&2u) ? 4 : 2; break;
        case 5: NEED(wr(b,(uint16_t)(0x2e00u|s->present[6]),0));
            c.pc+=3; n=5; break;
        case 8: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 10: NEED(call(b,&c,s->mapper_pc)); n=7; break;
        case 13: c.a=10; nz(&c,c.a); c.pc+=2; n=2; break;
        case 15: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
        case 17: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 19: NEED(call(b,&c,(uint16_t)(s->present[20]|0xba00u)));
            n=7; break;
        case 27: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=s->mapper_pc && c.pc<s->mapper_pc+10u) {
        NEED(matches(b,s->mapper_pc,s->mapper,sizeof s->mapper));
        switch (c.pc-s->mapper_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: {
            NEED(rd(b,0x2000,&v));
            unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^r)&0x80u) ? 0x40u : 0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: NEED(pop(b,&c,&lo) && pop(b,&c,&hi)); c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
            n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc==0x4175u) {
        bool jp=s->display_pc==0x4222u;
        uint8_t code[]={0x20,(uint8_t)(jp?0x4a:0xcd),0xba};
        NEED(b->mpr[3]==0x69 && b->mpr[4]==0x6a && b->mpr[5]==0x70 &&
             b->mpr[6]==0x69 && matches(b,0x4175,code,sizeof code));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x41e8u:0x41ebu));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==0x403fu);
        NEED(call(b,&c,jp?0xba4a:0xbacd)); n=7;
    } else if (c.pc==(s->display_pc==0x4222u ? 0xba4au : 0xbacdu) ||
               c.pc==(s->display_pc==0x4222u ? 0xba51u : 0xbad4u) ||
               c.pc==(s->display_pc==0x4222u ? 0xba53u : 0xbad6u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xba4a : 0xbacd;
        bool jp=s->display_pc==0x4222u;
        uint16_t main_ret=jp ? 0x4dd2 : 0x4dd1;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_prefix,sizeof s->outline_prefix));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
        if (ret==(jp?0x4935u:0x493bu)) {
            NEED(startup_outline_frame(b,c.sp,2u,jp));
        } else if (!jp && ret==0x4dafu && us_actor_outline_frame(b)) {
            /* Coordinate setup calls the same authenticated renderer. */
        } else if (ret!=main_ret) {
            NEED(ret==0x4177u && b->mpr[3]==0x69 && b->mpr[4]==0x6a && b->mpr[6]==0x69);
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&hi) &&
                 (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x41e8u:0x41ebu));
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+5u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+6u)),&hi) &&
                 (uint16_t)(lo|((unsigned)hi<<8))==0x403fu);
        }
        if (c.pc==base) {
            /* TII $20A7,$2F2C/$2F09,$0015 preserves A/X/Y. */
            uint8_t bytes[21];
            for (unsigned j=0;j<21;j++) NEED(rd(b,(uint16_t)(0x20a7u+j),&bytes[j]));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            uint16_t dst=(uint16_t)(0x2f00u|s->outline_prefix[3]);
            for (unsigned j=0;j<21;j++) NEED(wr(b,(uint16_t)(dst+j),bytes[j]));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=143;
        } else if (c.pc==base+7u) {
            NEED(wr(b,0x20b7,c.a)); c.pc+=2; n=4;
        } else {
            NEED(call(b,&c,(uint16_t)(0x5900u|s->outline_prefix[10])));
            n=7;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0x5981u : 0x5983u) &&
               c.pc< (s->display_pc==0x4222u ? 0x59a3u : 0x59a5u)) {
        uint16_t base=s->display_pc==0x4222u ? 0x5981u : 0x5983u;
        uint16_t resume=s->display_pc==0x4222u ? 0xba56u : 0xbad9u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_helper,sizeof s->outline_helper));
        unsigned off=c.pc-base;
        if (off==0) {
            uint8_t a,d,e,f;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&a) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&d) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&e) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&f));
            NEED((uint16_t)(a|((unsigned)d<<8))==(uint16_t)(resume-1u));
            uint16_t outer=(uint16_t)(e|((unsigned)f<<8));
            bool jp=s->display_pc==0x4222u;
            if (outer==(jp?0x4935u:0x493bu)) {
                NEED(startup_outline_word(b,c.sp,2u,outer) &&
                     startup_outline_frame(b,c.sp,4u,jp));
            } else if (!jp && outer==0x4dafu && us_actor_outline_frame(b)) {
                /* $4DAD inline descriptor. */
            } else if (outer!=(jp ? 0x4dd2u : 0x4dd1u)) {
                NEED(outer==0x4177u && b->mpr[3]==0x69 && b->mpr[4]==0x6a && b->mpr[6]==0x69);
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+5u)),&a) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+6u)),&d) &&
                     (uint16_t)(a|((unsigned)d<<8))==(jp?0x41e8u:0x41ebu));
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+7u)),&a) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+8u)),&d) &&
                     (uint16_t)(a|((unsigned)d<<8))==0x403fu);
            }
        }
        switch (off) {
        case 0: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 1: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
        case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 6: NEED(wr(b,0x2003,c.x)); c.pc+=2; n=4; break;
        case 8: NEED(wr(b,0x2004,c.y)); c.pc+=2; n=4; break;
        case 10: NEED(rd(b,0x2001,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 12: NEED(rd(b,0x2002,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 14: case 17: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 15: NEED(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
        case 18: NEED(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
        case 20: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 21: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 24: case 28:
            NEED(rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
                 rd(b,(uint16_t)(((unsigned)hi<<8|lo)+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 31: NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)((unsigned)hi<<8|lo); NEED(c.pc==resume); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc== (s->display_pc==0x4222u ? 0xbab4u : 0xbb37u) ||
               c.pc== (s->display_pc==0x4222u ? 0xbabbu : 0xbb3eu) ||
               c.pc== (s->display_pc==0x4222u ? 0xbabcu : 0xbb3fu)) {
        uint16_t base=s->display_pc==0x4222u ? 0xbab4u : 0xbb37u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_end,sizeof s->outline_end));
        if (c.pc==base) {
            uint8_t bytes[21];
            uint16_t src=(uint16_t)(0x2f00u|s->outline_end[1]);
            for (unsigned j=0;j<21;j++) NEED(rd(b,(uint16_t)(src+j),&bytes[j]));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<21;j++) NEED(wr(b,(uint16_t)(0x20a7u+j),bytes[j]));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=143;
        } else if (c.pc==base+7u) {
            c.a=c.y; nz(&c,c.a); ++c.pc; n=2;
        } else {
            c.pc=(uint16_t)(s->outline_end[9]|((unsigned)s->outline_end[10]<<8)); n=4;
        }
    } else if ((c.pc>= (s->display_pc==0x4222u ? 0xbabfu : 0xbb42u) &&
               c.pc< (s->display_pc==0x4222u ? 0xbabfu : 0xbb42u)+38u) ||
              (c.pc>= (s->display_pc==0x4222u ? 0xbb5du : 0xbbe0u) &&
               c.pc< (s->display_pc==0x4222u ? 0xbb5du : 0xbbe0u)+33u)) {
        bool jp=s->display_pc==0x4222u;
        uint16_t horizontal=jp?0xbabf:0xbb42, vertical=jp?0xbb5d:0xbbe0;
        bool vert=c.pc>=vertical && c.pc<vertical+33u;
        uint16_t base=vert?vertical:horizontal;
        const uint8_t *code=vert?s->vertical:s->horizontal;
        size_t size=vert?sizeof s->vertical:sizeof s->horizontal;
        NEED(b->mpr[5]==0x70 && matches(b,base,code,size));
        unsigned off=c.pc-base;
        unsigned accum=vert?0xb8u:0xb9u, count=vert?0xbau:0xbbu;
        if (off==0 || off==2 || off==4) {
            uint8_t dst=off==0?0xbbu:off==2?0xbau:(uint8_t)accum;
            NEED(wr(b,(uint16_t)(0x2000u|dst),off==0?c.x:off==2?c.y:c.a));
            c.pc+=2; n=4;
        } else if (off==6) {
            NEED(call(b,&c,jp?0xb8df:0xb962)); n=7;
        } else if (!vert && off==9) {
            NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4;
        } else if (!vert && off==11) {
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2;
        } else if (!vert && off==12) {
            NEED(wr(b,0x20ba,c.a)); c.pc+=2; n=4;
        } else if ((!vert && off==14) || (vert && off==9) ||
                   (!vert && off==32) || (vert && off==27)) {
            bool jsr=(!vert && off==32) || (vert && off==27);
            uint16_t dest=jsr?(uint16_t)(code[off+1]|(unsigned)code[off+2]<<8):
                (uint16_t)(c.pc+2u+(int8_t)code[off+1]);
            if (jsr) { NEED(call(b,&c,dest)); n=7; }
            else {
                uint16_t ret=(uint16_t)(c.pc+1u);
                NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
                c.pc=dest; n=8;
            }
            /* Both the surface preparation and drawing body are owned here. */
            (void)dest;
        } else {
            unsigned k=off-(vert?11u:16u);
            switch (k) {
            case 0: NEED(rd(b,(uint16_t)(0x2000u|accum),&c.a));
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 3: case 6: {
                uint8_t operand;
                if (k==3) NEED(rd(b,(uint16_t)(0x2000u|count),&operand));
                else operand=8;
                uint8_t rhs=k==3?operand:(uint8_t)~operand;
                unsigned sum=(unsigned)c.a+rhs+(c.p&1u);
                uint8_t value=(uint8_t)sum;
                c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
                    ((~(c.a^rhs)&(c.a^value)&0x80u)?0x40u:0u));
                c.a=value; nz(&c,c.a); c.pc+=2; n=4; break;
            }
            case 5: c.p|=1u; ++c.pc; n=2; break;
            case 8: case 10: {
                bool take=k==8 ? !(c.p&1u) : !!(c.p&2u);
                c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1]:0));
                n=take?4:2; break;
            }
            case 12: NEED(wr(b,(uint16_t)(0x2000u|accum),c.a)); c.pc+=2; n=4; break;
            case 14: NEED(wr(b,(uint16_t)(0x2000u|count),0)); c.pc+=2; n=4; break;
            case 19: c.pc=(uint16_t)(c.pc+2u+(int8_t)code[off+1]); n=4; break;
            case 21: {
                NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
                uint16_t ret=(uint16_t)((unsigned)hi<<8|lo);
                uint16_t rec=jp?0xba74:0xbaf7;
                NEED(vert ? (ret==(uint16_t)(rec+45u) || ret==(uint16_t)(rec+60u)) :
                    (ret==(uint16_t)(rec+17u) || ret==(uint16_t)(rec+31u)));
                c.pc=(uint16_t)(ret+1u); n=7; break;
            }
            default: return THERON_NATIVE_MAIN_INVALID;
            }
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xb8dfu : 0xb962u) &&
               c.pc< (s->display_pc==0x4222u ? 0xb8dfu : 0xb962u)+65u) {
        bool jp=s->display_pc==0x4222u;
        uint16_t base=jp?0xb8df:0xb962;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->surface_address,sizeof s->surface_address));
        unsigned off=c.pc-base;
        switch (off) {
        case 0: {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
            uint16_t ret=(uint16_t)((unsigned)hi<<8|lo);
            NEED(ret==(jp?0xbac7:0xbb4a) || ret==(jp?0xbb65:0xbbe8));
            NEED(rd(b,0x20b6,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        }
        case 2: case 7: {
            uint16_t addr=(uint16_t)(s->surface_address[off+1]|
                (unsigned)s->surface_address[off+2]<<8);
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 5: case 10: NEED(wr(b,(uint16_t)(0x2000u|s->surface_address[off+1]),c.a));
            c.pc+=2; n=4; break;
        case 12: case 32:
            NEED(rd(b,(uint16_t)(0x2000u|s->surface_address[off+1]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 14: case 15: case 16: case 34: case 35: case 36:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 17: case 37: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 18: case 23: case 38: case 43: {
            bool take=off==18 || off==38 ? !!(c.p&2u) : !(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)s->surface_address[off+1]:0));
            n=take?4:2; break;
        }
        case 20: case 40: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(c.pc+2u+(int8_t)s->surface_address[off+1]); n=8; break;
        }
        case 22: case 42: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 25: case 45: {
            /* TII increments both addresses, including when source and destination overlap. */
            uint16_t src=off==25?0x20aa:0x20b4, dst=off==25?0x20b4:0x20aa;
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<2;j++) {
                NEED(rd(b,(uint16_t)(src+j),&v) && wr(b,(uint16_t)(dst+j),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 52: case 58: NEED(rd(b,(uint16_t)(0x2000u|s->surface_address[off+1]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 54: case 60: c.a&=s->surface_address[off+1]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 56: case 62: NEED(wr(b,(uint16_t)(0x2000u|s->surface_address[off+1]),c.a));
            c.pc+=2; n=4; break;
        case 64: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xb8a9u : 0xb92cu) &&
               c.pc< (s->display_pc==0x4222u ? 0xb8a9u : 0xb92cu)+26u) {
        bool jp=s->display_pc==0x4222u;
        uint16_t base=jp?0xb8a9:0xb92c;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->surface_ops,sizeof s->surface_ops));
        unsigned off=c.pc-base;
        if (off==0 || off==14) {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
            uint16_t ret=(uint16_t)((unsigned)hi<<8|lo);
            uint16_t surface=jp?0xb8df:0xb962;
            NEED(off==0 ? (ret==(uint16_t)(surface+21u) ||
                           ret==(jp?0xbb7a:0xbbfd)) :
                          (ret==(uint16_t)(surface+41u) ||
                           ret==(jp?0xbae1:0xbb64)));
        }
        switch (off) {
        case 0: case 7: case 14: NEED(rd(b,(uint16_t)(0x2000u|s->surface_ops[off+1]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 16: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: case 9: case 17: {
            uint8_t rhs=0;
            if (off==17) rhs=s->surface_ops[off+1];
            else NEED(rd(b,(uint16_t)(0x2000u|s->surface_ops[off+1]),&rhs));
            unsigned sum=(unsigned)c.a+rhs+(c.p&1u);
            uint8_t value=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
                ((~(c.a^rhs)&(c.a^value)&0x80u)?0x40u:0u));
            c.a=value; nz(&c,c.a); c.pc+=2; n=off==17?2:4; break;
        }
        case 5: case 11: case 19: NEED(wr(b,(uint16_t)(0x2000u|s->surface_ops[off+1]),c.a));
            c.pc+=2; n=4; break;
        case 13: case 25: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        case 21: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
        case 23: NEED(rd(b,(uint16_t)(0x2000u|s->surface_ops[off+1]),&v));
            ++v; nz(&c,v); NEED(wr(b,(uint16_t)(0x2000u|s->surface_ops[off+1]),v));
            c.pc+=2; n=6; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xba74u : 0xbaf7u) &&
               c.pc< (s->display_pc==0x4222u ? 0xbab4u : 0xbb37u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xba74u : 0xbaf7u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_record,sizeof s->outline_record));
        unsigned off=c.pc-base;
        switch (off) {
        case 0: case 18: case 24: case 32: case 46: case 52:
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 20: case 48: {
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&v));
            uint8_t diff=(uint8_t)(c.a-v);
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u)); nz(&c,diff);
            c.pc+=2; n=4; break;
        }
        case 4: case 22: case 50: {
            bool take=!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)s->outline_record[off+1]:0));
            n=take?4:2; break;
        }
        case 6: case 34: c.p|=1u; ++c.pc; n=2; break;
        case 7: case 35: {
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&v));
            unsigned sum=(unsigned)c.a+(uint8_t)~v+(c.p&1u);
            uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
                (((c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 9: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 10: case 37: NEED(wr(b,(uint16_t)(0x2000u|s->outline_record[off+1]),c.a));
            c.pc+=2; n=4; break;
        case 12: case 26: case 39: case 54:
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&c.x));
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 14: case 28: case 41: case 56:
            NEED(rd(b,(uint16_t)(0x2000u|s->outline_record[off+1]),&c.y));
            nz(&c,c.y); c.pc+=2; n=4; break;
        case 16: case 30: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            uint16_t dest=(uint16_t)(c.pc+2u+(int8_t)s->outline_record[off+1]);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=dest; n=8; break;
        }
        case 43: NEED(call(b,&c,(uint16_t)(s->outline_record[44]|
                    ((unsigned)s->outline_record[45]<<8))));
            n=7; break;
        case 58: NEED(call(b,&c,(uint16_t)(s->outline_record[59]|
                    ((unsigned)s->outline_record[60]<<8))));
            n=7; break;
        case 61: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 62: c.pc=(uint16_t)(c.pc+2u+(int8_t)s->outline_record[63]); n=4; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0x59a3u : 0x59a5u) &&
               c.pc< (s->display_pc==0x4222u ? 0x59b9u : 0x59bbu)) {
        uint16_t base=s->display_pc==0x4222u ? 0x59a3u : 0x59a5u;
        NEED(b->mpr[2]==0x68 && b->mpr[5]==0x70 &&
             matches(b,base,s->outline_dispatch,sizeof s->outline_dispatch));
        switch (c.pc-base) {
        case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 1: {
            NEED(rd(b,0x2001,&v));
            unsigned sum=c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^r)&0x80u) ? 0x40u : 0u));
            c.a=r; nz(&c,r); c.pc+=2; n=4; break;
        }
        case 3: NEED(wr(b,0x2003,c.a)); c.pc+=2; n=4; break;
        case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
        case 7: NEED(rd(b,0x2002,&v)); ++v; NEED(wr(b,0x2002,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 9: NEED(rd(b,0x2002,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 11: NEED(wr(b,0x2004,c.a)); c.pc+=2; n=4; break;
        case 13: case 16: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 14: NEED(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
        case 17: NEED(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
        case 19: NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xb8c3u : 0xb946u) &&
               c.pc< (s->display_pc==0x4222u ? 0xb8dfu : 0xb962u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xb8c3u : 0xb946u;
        uint16_t ret=s->display_pc==0x4222u ? 0xba73u : 0xbaf6u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->surface_helper,sizeof s->surface_helper));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==ret);
        switch (c.pc-base) {
        case 0: NEED(rd(b,0x2007,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 3: case 4:
        case 13: case 16: case 19: case 22:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 5: NEED(wr(b,0x20b6,c.a)); c.pc+=2; n=4; break;
        case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 8:
            NEED(rd(b,(uint16_t)(((s->surface_helper[10]<<8)|
                 s->surface_helper[9])+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 11: NEED(wr(b,0x20b3,0)); c.pc+=2; n=4; break;
        case 14: case 17: case 20: case 23: {
            NEED(rd(b,0x20b3,&v));
            uint8_t next=(uint8_t)((v<<1)|(c.p&1u));
            c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,next);
            NEED(wr(b,0x20b3,next)); c.pc+=2; n=6; break;
        }
        case 25: NEED(wr(b,0x20b2,c.a)); c.pc+=2; n=4; break;
        case 27: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>= (s->display_pc==0x4222u ? 0xba56u : 0xbad9u) &&
               c.pc< (s->display_pc==0x4222u ? 0xba74u : 0xbaf7u)) {
        uint16_t base=s->display_pc==0x4222u ? 0xba56u : 0xbad9u;
        NEED(b->mpr[5]==0x70 && matches(b,base,s->outline_reader,sizeof s->outline_reader));
        NEED(rd(b,0x2001,&lo) && rd(b,0x2002,&hi));
        uint16_t outer=(uint16_t)(lo|((unsigned)hi<<8));
        bool jp=s->display_pc==0x4222u;
        if (outer==(jp?0x4935u:0x493bu)) {
            /* The reader saves the previous $01/$02 on the stack. PHY
             * temporarily adds one byte immediately before the surface JSR. */
            unsigned saved=c.pc==base+27u ? 3u : 2u;
            NEED(startup_outline_frame(b,c.sp,saved,jp));
        } else if (!jp && outer==0x4dafu && us_actor_outline_frame(b)) {
            /* Inline descriptor for $4DAD. */
        } else if (outer!=(jp?0x4dd2u:0x4dd1u)) {
            NEED(outer==0x4177u && b->mpr[3]==0x69 && b->mpr[4]==0x6a && b->mpr[6]==0x69);
            if (c.pc==base) {
                /* The helper saved the previous $01/$02 above the caller. */
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&lo) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&hi) &&
                     (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x41e8u:0x41ebu));
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+5u)),&lo) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+6u)),&hi) &&
                     (uint16_t)(lo|((unsigned)hi<<8))==0x403fu);
            }
        }
        unsigned off=c.pc-base;
        switch(off) {
        case 0: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 2: case 11: case 16: case 21:
            NEED(rd(b,(uint16_t)(outer+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 4: case 13: case 18: case 23: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 5: {
            uint8_t d=(uint8_t)(c.a-0xffu);
            c.p=(uint8_t)((c.p&~1u)|(c.a==0xffu ? 1u : 0u));
            nz(&c,d); c.pc+=2; n=2; break;
        }
        case 7: c.pc=(uint16_t)(base+9u+((c.p&2u)?0x55u:0u));
            n=(c.p&2u)?4:2; break;
        case 9: case 14: case 19: case 24: {
            static const uint8_t dst[]={0xb1,0xaf,0xb0,0xae};
            unsigned j=off==9?0u:off==14?1u:off==19?2u:3u;
            NEED(wr(b,(uint16_t)(0x2000u|dst[j]),c.a)); c.pc+=2; n=4; break;
        }
        case 26: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 27: NEED(call(b,&c,(uint16_t)(s->outline_reader[28]|
                    ((unsigned)s->outline_reader[29]<<8))));
            n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (jp && c.pc>=0x43f7u && c.pc<=0x4410u) {
        uint8_t sl,sh;
        NEED(matches(b,0x43f7,s->jp_43f7,sizeof s->jp_43f7) &&
             matches(b,0x4117,s->us_after_upload+0x14,3) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&sl) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&sh) &&
             sl==0x19 && sh==0x41);
        switch (c.pc) {
        case 0x43f7: case 0x43fe: case 0x4402:
            c.a=s->jp_43f7[c.pc-0x43f7u+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x43f9: c.x=s->jp_43f7[3]; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0x43fb: NEED(wr(b,0x43d6,c.a)); c.pc+=3; n=5; break;
        case 0x4400: case 0x4404: case 0x4406: case 0x4409: {
            unsigned off=c.pc-0x43f7u;
            NEED(wr(b,(uint16_t)(0x2000u|s->jp_43f7[off+1u]),
                    c.pc>=0x4406u ? c.x : c.a));
            c.pc+=2; n=4; break;
        }
        case 0x4408: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x440b: NEED(call(b,&c,0xe012)); n=7; result=THERON_NATIVE_MAIN_CALL; break;
        case 0x440e: NEED(rd(b,0x2008,&v)); --v;
            NEED(wr(b,0x2008,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0x4410: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (jp && c.pc>=0x4411u && c.pc<=0x447au) {
        /* 117 owns the enclosing JSR. The two BSRs add a second
         * return word for the 461 helper. Hardware calls remain external. */
        uint8_t sl,sh;
        bool nested=c.pc>=0x4461u;
        NEED(matches(b,0x4411,s->jp_4411,sizeof s->jp_4411) &&
             matches(b,0x4117,s->us_after_upload+0x14,3));
        if (c.pc==0x4471u) {
            NEED((c.a==0x29 || c.a==0x3a) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&sh) && sh==0x44);
            sl=0;
        } else {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&sl) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&sh));
        }
        bool saved_bsr=nested && sh==0x44 && (sl==0x29 || sl==0x3a);
        bool caller=sl==0x19 && sh==0x41;
        if (c.pc==0x4471u) {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&sl) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&sh) &&
                 sl==0x19 && sh==0x41);
        } else if (saved_bsr) {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&sl) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&sh) &&
                 sl==0x19 && sh==0x41);
        } else {
            NEED(caller && (!nested || c.pc>=0x4472u));
        }
        if (c.pc>=0x4461u && c.pc<=0x4470u) NEED(saved_bsr);
        if (c.pc>=0x4472u && c.pc<=0x4475u) NEED(caller);
        switch (c.pc) {
        case 0x4411: NEED(rd(b,0x2008,&v)); ++v;
            NEED(wr(b,0x2008,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0x4413: NEED(rd(b,0x42ba,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4416: case 0x4422: case 0x4426: case 0x442a: case 0x4433: case 0x4437: case 0x443b: case 0x4445: case 0x4449: case 0x444e: case 0x445c: {
            unsigned off=c.pc-0x4411u;
            bool zero=!!(c.p&2u), take=s->jp_4411[off]==0xf0 ? zero : !zero;
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)s->jp_4411[off+1u]:0));
            n=take?4:2; break;
        }
        case 0x4418: case 0x443d: c.a=s->jp_4411[c.pc-0x4411u+1u];
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x441a: NEED(wr(b,0x42ba,c.a)); c.pc+=3; n=5; break;
        case 0x441d: NEED(rd(b,0x43d6,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4420: case 0x4424: case 0x4431: case 0x4435: case 0x4443:
        case 0x4447: case 0x445a: {
            uint8_t x=s->jp_4411[c.pc-0x4411u+1u];
            c.p=(uint8_t)((c.p&~1u)|(c.a>=x)); nz(&c,(uint8_t)(c.a-x));
            c.pc+=2; n=2; break;
        }
        case 0x4428: case 0x4439: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0x4461; n=8; break;
        }
        case 0x442c: NEED(rd(b,0x43d6,&v)); ++v;
            NEED(wr(b,0x43d6,v)); nz(&c,v); c.pc+=3; n=6; break;
        case 0x442f: case 0x4441: {
            unsigned off=c.pc-0x4411u;
            c.pc=(uint16_t)(c.pc+2u+(int8_t)s->jp_4411[off+1u]); n=4; break;
        }
                case 0x443f: c.x=s->jp_4411[c.pc-0x4411u+1u]; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0x444b: NEED(rd(b,0x42bb,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4450: case 0x4454:
            NEED(call(b,&c,c.pc==0x4450?0xe018:0xe02d)); n=7;
            result=THERON_NATIVE_MAIN_CALL; break;
        case 0x4453: c.a=0; c.p=(uint8_t)((c.p&~0x80u)|2u); ++c.pc; n=2; break;
        case 0x4457: NEED(rd(b,0x43d6,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x445e: NEED(rd(b,0x2008,&v)); --v;
            NEED(wr(b,0x2008,v)); nz(&c,v); ++c.pc; ++c.pc; n=6; break;
        case 0x4460: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        case 0x4461: case 0x4465: c.a=s->jp_4411[c.pc-0x4411u+1u];
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4463: case 0x4467: NEED(wr(b,c.pc==0x4463?0x20fa:0x20fb,c.a));
            c.pc+=2; n=4; break;
        case 0x4469: NEED(call(b,&c,0xe01e)); n=7; result=THERON_NATIVE_MAIN_CALL; break;
        case 0x446c:
            c.p=(uint8_t)((c.p&~1u)|1u); nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x446e:
            if (c.p&2u) { c.pc=0x4477; n=4; }
            else { c.pc=0x4470; n=2; } break;
        case 0x4470: case 0x4471:
            NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x4472: NEED(wr(b,0x43d6,0)); c.pc+=3; n=5; break;
        case 0x4475: NEED(rd(b,0x2008,&v)); --v;
            NEED(wr(b,0x2008,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0x4477: NEED(rd(b,0x43cc,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x447a: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (!jp && (c.pc==0x4415u || c.pc==0x4417u || c.pc==0x441au ||
                             c.pc==0x4464u || c.pc==0x4466u ||
                             (c.pc>=0x441cu && c.pc<=0x4454u) ||
                             (c.pc>=0x4467u && c.pc<=0x446du))) {
        /* Retain the actual caller frame through dispatch. System Card
         * calls and the state 5/6 path remain separate owners. */
        const uint8_t entry[]={0xe6,0x08,0xad,0xbd,0x42,0xd0,0x48};
        const uint8_t ret[]={0xc6,0x08,0x60};
        uint8_t stacklo,stackhi;
        NEED(b->mpr[6]==0x69u && matches(b,0x4415,s->us_4415,sizeof s->us_4415) &&
             matches(b,0x4464,s->us_4464,sizeof s->us_4464) &&
             !memcmp(s->us_4415,entry,sizeof entry) && !memcmp(s->us_4464,ret,sizeof ret) &&
             matches(b,0x4117,s->us_after_upload+0x14,3) &&
             ((c.pc>=0x4467u && c.pc<=0x446du) ||
              (rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&stacklo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&stackhi) &&
             stacklo==0x19 && stackhi==0x41)));
        if (c.pc>=0x4467u && c.pc<=0x446du) {
            uint8_t parentlo,parenthi;
            NEED(matches(b,0x4467,s->us_4467,sizeof s->us_4467) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&parentlo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&parenthi) &&
                 parenthi==0x44 && (parentlo==0x2d || parentlo==0x3e) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&stacklo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&stackhi) &&
                 stacklo==0x19 && stackhi==0x41);
            switch (c.pc) {
            case 0x4467: c.a=0xcf; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x4469: NEED(wr(b,0x20fa,c.a)); c.pc+=2; n=4; break;
            case 0x446b: c.a=0x43; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x446d: NEED(wr(b,0x20fb,c.a)); c.pc+=2; n=4; break;
            default: return THERON_NATIVE_MAIN_INVALID;
            }
        } else switch (c.pc) {
        case 0x442c: case 0x443d: {
            NEED(matches(b,0x441c,s->us_441c,sizeof s->us_441c) &&
                 matches(b,0x4467,s->us_4467,sizeof s->us_4467));
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0x4467; n=8; break;
        }
        case 0x4451: case 0x4454:
            NEED(matches(b,0x441c,s->us_441c,sizeof s->us_441c));
            if (c.pc==0x4451) { NEED(rd(b,0x42be,&c.a)); nz(&c,c.a); c.pc+=3; n=5; }
            else if (!(c.p&2u)) { c.pc=0x4464; n=4; }
            else { c.pc=0x4456; n=2; }
            break;
        case 0x4415: NEED(rd(b,0x2008,&v)); ++v;
            NEED(wr(b,0x2008,v)); nz(&c,v); c.pc=0x4417; n=6; break;
        case 0x4417: NEED(rd(b,0x42bd,&c.a)); nz(&c,c.a); c.pc=0x441a; n=5; break;
        case 0x441a: if (!(c.p&2u)) { c.pc=0x4464; n=4; }
            else { c.pc=0x441c; n=2; } break;
        case 0x441c: case 0x441e: case 0x4421: case 0x4424: case 0x4426:
        case 0x4428: case 0x442a: case 0x4435: case 0x4437: case 0x4439:
        case 0x443b: case 0x4449: case 0x444b: case 0x444d: case 0x444f:
            /* Dispatch only. The BSR handlers and the state 5/6 path
             * remain separate owners. */
            NEED(matches(b,0x441c,s->us_441c,sizeof s->us_441c));
            switch (c.pc) {
            case 0x441c: c.a=0x0a; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x441e: NEED(wr(b,0x42bd,c.a)); c.pc+=3; n=5; break;
            case 0x4421: NEED(rd(b,0x43d9,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
            case 0x4424: case 0x4428: case 0x4435: case 0x4439:
            case 0x4449: case 0x444d: {
                uint8_t value=c.pc==0x4424 ? 1u : c.pc==0x4428 ? 3u :
                    c.pc==0x4435 ? 2u : c.pc==0x4439 ? 4u :
                    c.pc==0x4449 ? 5u : 6u;
                c.p=(uint8_t)((c.p&~1u)|(c.a>=value));
                nz(&c,(uint8_t)(c.a-value)); c.pc+=2; n=2; break;
            }
            case 0x4426: case 0x4437: case 0x444b: {
                uint16_t target=c.pc==0x4426 ? 0x442cu : c.pc==0x4437 ? 0x443du : 0x4451u;
                if (c.p&2u) { c.pc=target; n=4; }
                else { c.pc+=2; n=2; } break;
            }
            case 0x442a: case 0x443b: case 0x444f: {
                uint16_t target=c.pc==0x442a ? 0x4435u : c.pc==0x443b ? 0x4449u : 0x4464u;
                if (!(c.p&2u)) { c.pc=target; n=4; }
                else { c.pc+=2; n=2; } break;
            }
            default: return THERON_NATIVE_MAIN_INVALID;
            }
            break;
        case 0x4464: NEED(rd(b,0x2008,&v)); --v;
            NEED(wr(b,0x2008,v)); nz(&c,v); c.pc=0x4466; n=6; break;
        case 0x4466: NEED(pop(b,&c,&lo) && pop(b,&c,&hi));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=0x4103u && c.pc<=0x411au) {
        NEED((jp || b->mpr[6]==0x69u) &&
             matches(b,0x4103u,s->us_after_upload,sizeof s->us_after_upload));
        switch (c.pc) {
        case 0x4103: NEED(rd(b,0x203d,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x4105:
            if (!(c.p&2u)) { c.pc=0x410a; n=4; }
            else { c.pc=0x4107; n=2; } break;
        case 0x4107: NEED(call(b,&c,jp?0x4dbdu:0x4dbcu)); n=7; break;
        case 0x410a: NEED(rd(b,0x28b7,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x410d:
            NEED(rd(b,jp?0x2ffc:0x2ffd,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0x4110:
            if (!(c.p&1u)) { c.pc=0x4114; n=4; }
            else { c.pc=0x4112; n=2; } break;
        case 0x4112: NEED(rd(b,0x203d,&v) && wr(b,0x203d,(uint8_t)(v|1u)));
            c.pc+=2; n=7; break; /* SMB0 */
        case 0x4114:
            NEED(rd(b,0x203d,&v));
            if (!(v&1u)) { c.pc=0x40de; n=8; }
            else { c.pc=0x4117; n=6; } break; /* BBR0 */
        case 0x4117: NEED(call(b,&c,jp?0x4411:0x4415)); n=7;
            if (jp) result=THERON_NATIVE_MAIN_CALL;
            break;
        case 0x411a: c.pc=0x4050; n=4; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=0x4089u && c.pc<0x4103u) {
        NEED((jp || b->mpr[6]==0x69u) && matches(b,0x4089u,s->us_loop_tail,sizeof s->us_loop_tail));
        unsigned off=c.pc-0x4089u;
        uint8_t op=s->us_loop_tail[off];
        uint16_t addr=(uint16_t)(s->us_loop_tail[off+1u]|
            ((unsigned)s->us_loop_tail[off+2u]<<8));
        switch(op) {
        case 0xee: case 0xce:
            NEED(rd(b,addr,&v));
            v=(uint8_t)(v+(op==0xee?1u:255u));
            NEED(wr(b,addr,v)); nz(&c,v); c.pc+=3; n=6; break;
        case 0xad: NEED(rd(b,addr,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xac: NEED(rd(b,addr,&c.y)); nz(&c,c.y); c.pc+=3; n=5; break;
        case 0x9c: NEED(wr(b,addr,0)); c.pc+=3; n=5; break;
        case 0x64:
            NEED(wr(b,(uint16_t)(0x2000u|s->us_loop_tail[off+1u]),0));
            c.pc+=2; n=4; break;
        case 0x2d: NEED(rd(b,addr,&v)); c.a&=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x29: c.a&=s->us_loop_tail[off+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa9: c.a=s->us_loop_tail[off+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd0: case 0xf0: {
            bool take=op==0xf0 ? !!(c.p&2u) : !(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)s->us_loop_tail[off+1u]:0));
            n=take?4:2; break;
        }
        case 0x20:
            NEED(addr==(jp?0x45ddu:0x45e3u) && call(b,&c,addr));
            n=7; result=THERON_NATIVE_MAIN_CALL; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else if (c.pc>=0x407au && c.pc<=0x4084u) {
        NEED(matches(b,0x407a,s->present_next,sizeof s->present_next));
        switch (c.pc) {
        case 0x407a: case 0x4084:
            NEED(call(b,&c,s->display_pc==0x4222u ? 0x45dd : 0x45e3));
            n=7; result=THERON_NATIVE_MAIN_CALL; break;
        case 0x407f:
            NEED(rd(b,(uint16_t)(0x2d00u|s->present_next[6]),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4082:
            c.pc=(c.p&2u) ? 0x4089 : 0x4084;
            n=(c.p&2u) ? 4 : 2; break;
        default: return THERON_NATIVE_MAIN_INVALID;
        }
    } else switch (c.pc) {
    case 0x4050: NEED(call(b,&c,s->wait_pc)); n=7; break;
    case 0x4053: NEED(wr(b,0x28b7,0)); c.pc+=3; n=5; break;
    case 0x4056: NEED(rd(b,0x2044,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x4058: c.pc=(c.p&0x80u) ? 0x4064 : 0x405a; n=(c.p&0x80u) ? 4 : 2; break;
    case 0x405a: NEED(call(b,&c,main_target(s,0x405a))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    case 0x405d: NEED(main_target(s,0x405d)==prefix);
        NEED(call(b,&c,(uint16_t)prefix)); n=7; break;
    case 0x4060: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4062: NEED(wr(b,0x2044,c.a)); c.pc+=2; n=4; break;
    case 0x4064: NEED(call(b,&c,main_target(s,0x4064))); n=7; result=THERON_NATIVE_MAIN_CALL; break;
    case 0x4067: NEED(rd(b,0x2044,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x4069: c.pc=(c.p&0x80u) ? 0x406b : 0x405a; n=(c.p&0x80u) ? 2 : 4; break;
    case 0x406b: NEED(rd(b,0x20db,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x406d: c.pc=(c.p&2u) ? 0x406f : 0x4077; n=(c.p&2u) ? 2 : 4; break;
    case 0x406f: NEED(rd(b,(uint16_t)(s->main[32]|((unsigned)s->main[33]<<8)),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4072: c.pc=(c.p&2u) ? 0x4074 : 0x4077; n=(c.p&2u) ? 2 : 4; break;
    case 0x4074: NEED(call(b,&c,s->display_pc)); n=7; break;
    case 0x4077: {
        uint16_t target=main_target(s,0x4077);
        NEED(target==(s->display_pc==0x4222u ? 0x4dbdu : 0x4dbcu));
        NEED(call(b,&c,target)); n=7; break;
    }
    default: return THERON_NATIVE_MAIN_INVALID;
    }
#undef NEED
    *cpu=c; *cycles=n; return result;
}

/* Authenticated US outline instructions and masks from the original track.
 * The caller validates the live actor frame on every instruction. */
TheronV1NativeSceneMainResult theron_v1_native_scene_main_us_actor_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const TheronV1NativeSceneMainSource s={
        .display_pc=0x4225, .tag=TAG,
        .main={0x20,0x2c,0x45,0x9c,0xb7,0x28,0xa6,0x44,0x30,0x0a,0x20,0x1f,0x41,0x20,0x13,0x42,0xa9,0xff,0x85,0x44,0x20,0xd9,0x47,0xa6,0x44,0x10,0xef,0xa5,0xdb,0xd0,0x08,0xad,0xfb,0x2d,0xd0,0x03,0x20,0x25,0x42,0x20,0xbc,0x4d},
        .outline_prefix={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,0x85,0xb7,0x20,0x83,0x59},
        .outline_helper={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20},
        .outline_reader={0xa0,0x01,0xb1,0x01,0xc8,0xc9,0xff,0xf0,0x55,0x85,0xb1,0xb1,0x01,0xc8,0x85,0xaf,0xb1,0x01,0xc8,0x85,0xb0,0xb1,0x01,0xc8,0x85,0xae,0x5a,0x20,0x46,0xb9},
        .outline_end={0x73,0x09,0x2f,0xa7,0x20,0x15,0x00,0x98,0x4c,0xa5,0x59},
        .surface_helper={0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,0x48,0x48,0x64,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60},
        .outline_dispatch={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20},
        .outline_record={0xa5,0xaf,0xc5,0xb1,0xf0,0x1a,0x38,0xe5,0xb1,0x1a,0x85,0xad,0xa6,0xb1,0xa4,0xb0,0x44,0x39,0xa5,0xae,0xc5,0xb0,0xf0,0x25,0xa5,0xad,0xa6,0xb1,0xa4,0xae,0x44,0x2b,0xa5,0xae,0x38,0xe5,0xb0,0x85,0xac,0xa6,0xb1,0xa4,0xb0,0x20,0xe0,0xbb,0xa5,0xaf,0xc5,0xb1,0xf0,0x09,0xa5,0xac,0xa6,0xaf,0xa4,0xb0,0x20,0xe0,0xbb,0x7a,0x80,0xa4},
        .horizontal={0x86,0xbb,0x84,0xba,0x85,0xb9,0x20,0x62,0xb9,0xa5,0xba,0x0a,0x85,0xba,0x44,0x16,0xa5,0xb9,0x18,0x65,0xbb,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,0x85,0xb9,0x64,0xbb,0x20,0x3a,0xb9,0x80,0xe9,0x60},
        .vertical={0x86,0xbb,0x84,0xba,0x85,0xb8,0x20,0x62,0xb9,0x44,0x1e,0xa5,0xb8,0x18,0x65,0xba,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,0x85,0xb8,0x64,0xba,0x20,0x2c,0xb9,0x80,0xe9,0x60},
        .surface_address={0xa6,0xb6,0xbd,0x4a,0x48,0x85,0xaa,0xbd,0x4b,0x48,0x85,0xab,0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,0x05,0x44,0xb4,0x88,0xd0,0xfb,0x73,0xaa,0x20,0xb4,0x20,0x02,0x00,0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,0x02,0x00,0xa5,0xba,0x29,0x07,0x85,0xba,0xa5,0xbb,0x29,0x07,0x85,0xbb,0x60},
        .surface_ops={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,0xab,0x65,0xb3,0x85,0xab,0x60,0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,0x02,0xe6,0xb5,0x60},
        .horizontal_draw={0x78,0x03,0x01,0x73,0xb4,0x20,0x02,0x00,0x02,0x00,0x03,0x02,0xf3,0x02,0x00,0x62,0x20,0x20,0x00,0x58,0xa6,0xbb,0xbd,0x14,0xba,0x85,0xa9,0x49,0xff,0x85,0xa8,0xa5,0xbb,0x18,0x65,0xb9,0x3a,0xc9,0x08,0xb0,0x0c,0xaa,0xbd,0x1c,0xba,0x25,0xa9,0x85,0xa9,0x49,0xff,0x85,0xa8,0xa6,0xba,0xb5,0x62,0x25,0xa8,0x0f,0xb7,0x02,0x05,0xa9,0x95,0x62,0xb5,0x63,0x25,0xa8,0x1f,0xb7,0x02,0x05,0xa9,0x95,0x63,0xb5,0x72,0x25,0xa8,0x2f,0xb7,0x02,0x05,0xa9,0x95,0x72,0xb5,0x73,0x25,0xa8,0x3f,0xb7,0x02,0x05,0xa9,0x95,0x73,0x78,0x03,0x00,0x73,0xb4,0x20,0x02,0x00,0x02,0x00,0x03,0x02,0xe3,0x62,0x20,0x02,0x00,0x20,0x00,0x58,0x60},
        .vertical_draw={0x78,0x03,0x01,0x73,0xaa,0x20,0x02,0x00,0x02,0x00,0x03,0x02,0xf3,0x02,0x00,0x62,0x20,0x20,0x00,0x58,0xa6,0xbb,0xbd,0x01,0xbc,0x85,0xa9,0x49,0xff,0x85,0xa8,0x20,0x88,0xba,0x78,0x03,0x00,0x73,0xaa,0x20,0x02,0x00,0x02,0x00,0x03,0x02,0xe3,0x62,0x20,0x02,0x00,0x20,0x00,0x58,0x60},
        .horizontal_masks={0xff,0x7f,0x3f,0x1f,0x0f,0x07,0x03,0x01,0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xff},
        .vertical_masks={0x80,0x40,0x20,0x10,0x08,0x04,0x02,0x01},
        .vertical_helper={0xa5,0xba,0x0a,0xaa,0xa5,0xb8,0x18,0x65,0xba,0xc9,0x09,0x90,0x02,0xa9,0x08,0x38,0xe5,0xba,0xa8,0xb5,0x62,0x25,0xa8,0x0f,0xb7,0x02,0x05,0xa9,0x95,0x62,0xb5,0x63,0x25,0xa8,0x1f,0xb7,0x02,0x05,0xa9,0x95,0x63,0xb5,0x72,0x25,0xa8,0x2f,0xb7,0x02,0x05,0xa9,0x95,0x72,0xb5,0x73,0x25,0xa8,0x3f,0xb7,0x02,0x05,0xa9,0x95,0x73,0xe8,0xe8,0x88,0xd0,0xcf,0x60},
    };
    if(!cpu || !cycles || !us_actor_outline_frame(b))
        return THERON_NATIVE_MAIN_INVALID;
    return theron_v1_native_scene_main_step(&s,b,cpu,cycles);
}
