#include "theron_v1_scene_post_commands.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x50434d31)
enum { WAIT_LOOKUP=1, FINISHED, DISPLAY_ENTERED };

static const uint8_t tail_jp[]={
    0xad,0x1c,0x27,0xd0,0x06,0x20,0x1d,0xa6,0x21,0x34,0x01,
    0x20,0x75,0xb0,0xd0,0x07,0x20,0x88,0xc1,0x5c,0x7f,0x12,0x82,0x60
};
static const uint8_t tail_us[]={
    0xad,0x1c,0x27,0xd0,0x06,0x20,0x2b,0xa6,0x21,0x34,0x01,
    0x20,0xf8,0xb0,0xd0,0x07,0x20,0x88,0xc1,0x4d,0x7c,0x12,0x82,0x60
};
static const uint8_t display_jp[]={0xa9,0x86,0x85,0xbe,0xa9,0x6c,0x85,0xbf,0xa9,0x0f,0x85,0xc1,0x20,0x81,0x59,0x20,0x9e,0xc3,0xf0,0x3a};
static const uint8_t display_us[]={0xa9,0x2b,0x85,0xbe,0xa9,0x6c,0x85,0xbf,0xa9,0x0f,0x85,0xc1,0x20,0x83,0x59,0x20,0x9e,0xc3,0xf0,0x3a};
static const uint8_t pred[]={0xa5,0x47,0xc9,0xa0,0xd0,0x06,0xa5,0x48,0x29,0x0c,0xc9,0x0c,0x60};
static const uint8_t lookup_prefix[]={
    0x20,0x81,0x59,0x86,0x57,0x84,0x58,0xa0,0x03,0xb1,0x01,0x85,0x52,
    0xa5,0x4b,0xc9,0xfe,0xd0,0x04,0xa5,0x4c,0xc9,0xff,0xd0,0x03
};
static const uint8_t frame_code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
static const uint8_t lookup_end_jp[]={0xa9,0x04,0x4c,0xa3,0x59};
static const uint8_t lookup_end_us[]={0xa9,0x04,0x4c,0xa5,0x59};
static bool check(const uint8_t *data,size_t size,const char *md5,size_t base,
    unsigned bank,unsigned pc,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    return n<=sizeof bytes && scene_media_copy_user(data,size,md5,
        base+bank*8192u+(pc&8191u),bytes,n) && !memcmp(bytes,expected,n);
}
bool theron_v1_scene_post_commands_read(const uint8_t *data,size_t size,const char *md5,
    TheronV1ScenePostCommandsSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(data,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp?0x81800u:0x82000u;
    uint8_t prefix[sizeof lookup_prefix];
    memcpy(prefix,lookup_prefix,sizeof prefix); prefix[1]=jp?0x81:0x83;
    if (!check(data,size,md5,base,8,jp?0xb0ecu:0xb16fu,jp?tail_jp:tail_us,sizeof tail_jp) ||
        !check(data,size,md5,base,0,jp?0x5981u:0x5983u,frame_code,sizeof frame_code) ||
        !check(data,size,md5,base,1,0xc188u,jp?display_jp:display_us,sizeof display_jp) ||
        !check(data,size,md5,base,8,jp?0xb075u:0xb0f8u,pred,sizeof pred) ||
        !check(data,size,md5,base,8,jp?0xa61du:0xa62bu,prefix,sizeof prefix) ||
        !check(data,size,md5,base,8,jp?0xa6dcu:0xa6eau,
            jp?lookup_end_jp:lookup_end_us,sizeof lookup_end_jp)) return false;
    static const uint8_t cleanup_jp[]={0x20,0x17,0x59,0xad,0x2b,0x27,0x4c,0xa3,0x59};
    static const uint8_t cleanup_us[]={0x20,0x19,0x59,0xad,0x2b,0x27,0x4c,0xa5,0x59};
    static const uint8_t clear[]={0x9c,0x27,0x27,0x9c,0x20,0x27,0x9c,0x21,0x27,
        0xa9,0xff,0x8d,0x1b,0x27,0x60};
    TheronV1ScenePostCommandsSource s={.tag=TAG,.jp=jp};
    if (!check(data,size,md5,base,1,0xc1d6u,jp?cleanup_jp:cleanup_us,sizeof cleanup_jp) ||
        !check(data,size,md5,base,0,jp?0x5917u:0x5919u,clear,sizeof clear) ||
        !theron_v1_scene_clip_pipeline_read(data,size,md5,&s.clip) ||
        !theron_v1_scene_descriptor_source_read(data,size,md5,&s.descriptor))
        return false;
    *out=s; return true;
}
static uint16_t addr(const TheronV1ScenePostCommandsSource *s,unsigned jp)
{ return (uint16_t)(jp+(s->jp?0u:0x83u)); }
static bool valid(const TheronV1ScenePostCommandsSource *s,const TheronV1BitmapBlockBus *b,
    uint8_t *ram,size_t size,uint8_t mpr5,bool decimal,TheronV1ScenePostCommands *st,
    TheronV1ScenePostCommandsCall *out)
{
    return s && s->tag==TAG && b && b->read && b->write && ram && size>=8192u &&
        mpr5==0x70u && !decimal && st && out;
}
static void empty(uint8_t *ram,uint16_t call,uint8_t x,uint8_t y)
{
    uint16_t next=(uint16_t)(call+6u);
    ram[0x57]=x; ram[0x58]=y; ram[0x52]=1;
    ram[3]=(uint8_t)next; ram[4]=(uint8_t)(next>>8);
}
static TheronV1ScenePostCommandsAction predicate(
    const TheronV1ScenePostCommandsSource *s,const uint8_t *ram,uint8_t x,uint8_t y,
    TheronV1ScenePostCommands *st,TheronV1ScenePostCommandsCall *out)
{
    uint8_t a=ram[0x47], cmp=0xa0;
    if (a==0xa0u) { a=ram[0x48]&0x0cu; cmp=0x0c; }
    uint8_t diff=(uint8_t)(a-cmp);
    uint8_t flags=(uint8_t)((diff&0x80u)|(!diff?2u:0u)|(a>=cmp?1u:0u));
    st->phase=FINISHED;
    if (diff) {
        *out=(TheronV1ScenePostCommandsCall){.pc=addr(s,0xb103u),
            .a=a,.x=x,.y=y,.nzcc=flags};
        return THERON_POST_COMMANDS_NEXT;
    }
    *out=(TheronV1ScenePostCommandsCall){.pc=0xc188u,
        .inline_address=addr(s,0xb0ffu),
        .a=a,.x=x,.y=y,.nzcc=flags};
    return THERON_POST_COMMANDS_DISPLAY;
}
TheronV1ScenePostCommandsAction theron_v1_scene_post_commands_begin(
    const TheronV1ScenePostCommandsSource *s,const TheronV1BitmapBlockBus *b,
    uint8_t *ram,size_t size,uint16_t done,uint8_t mpr5,bool decimal,
    uint8_t x,uint8_t y,TheronV1ScenePostCommands *st,TheronV1ScenePostCommandsCall *out)
{
    if (!valid(s,b,ram,size,mpr5,decimal,st,out) || st->phase ||
        done!=addr(s,0xb0ecu)) return THERON_POST_COMMANDS_INVALID;
    if (!ram[0x71c]) {
        if (ram[0x4b]!=0xfeu || ram[0x4c]!=0xffu) {
            st->phase=WAIT_LOOKUP;
            *out=(TheronV1ScenePostCommandsCall){.pc=s->jp?0xa61du:0xa62bu,
                .return_pc=addr(s,0xb0f7u),.inline_address=addr(s,0xb0f4u),
                .a=0,.x=x,.y=y,.nzcc=2};
            return THERON_POST_COMMANDS_LOOKUP;
        }
        /* $A61D's immediate $FFFE branch restores $01/$02, leaves
         * $03/$04 at the continuation, and returns A=4, Y=3. */
        empty(ram,addr(s,0xb0f1u),x,y); y=3;
    }
    return predicate(s,ram,x,y,st,out);
}
TheronV1ScenePostCommandsAction theron_v1_scene_post_commands_resume(
    const TheronV1ScenePostCommandsSource *s,const TheronV1BitmapBlockBus *b,
    uint8_t *ram,size_t size,uint8_t mpr5,bool decimal,uint16_t returned,
    uint8_t x,uint8_t y,TheronV1ScenePostCommands *st,TheronV1ScenePostCommandsCall *out)
{
    if (!valid(s,b,ram,size,mpr5,decimal,st,out) || st->phase!=WAIT_LOOKUP ||
        returned!=addr(s,0xb0f7u)) return THERON_POST_COMMANDS_INVALID;
    return predicate(s,ram,x,y,st,out);
}

bool theron_v1_scene_post_commands_display_begin(const TheronV1ScenePostCommandsSource *s,
    const TheronV1BitmapBlockBus *b,uint8_t *ram,size_t size,
    const TheronV1ScenePostCommandsCall *call,TheronV1ScenePostCommands *st,
    TheronV1ScenePostCommandsCall *next)
{
    if (!valid(s,b,ram,size,0x70,false,st,next) || !call || st->phase!=FINISHED ||
        call->pc!=0xc188u || call->inline_address!=addr(s,0xb0ffu))
        return false;
    const uint8_t *code=s->jp?display_jp:display_us;
    const uint8_t *inline_bytes=s->jp?tail_jp+19:tail_us+19;
    for (unsigned i=0;i<sizeof display_jp;++i)
        if (b->read(b->context,(uint16_t)(0xc188u+i))!=code[i]) return false;
    for (unsigned i=0;i<4u;++i)
        if (b->read(b->context,(uint16_t)(call->inline_address+i))!=inline_bytes[i])
            return false;
    /* $C188 sets the fixed descriptor, then $5981 consumes the outer
     * JSR $C188 return. $03/$04 receive the inner JSR $5981 continuation. */
    st->display_saved_pointer=(uint16_t)(ram[1]|(unsigned)ram[2]<<8u);
    ram[0xbe]=s->jp?0x86:0x2b; ram[0xbf]=0x6c; ram[0xc1]=0x0f;
    uint16_t raw=(uint16_t)(call->inline_address-1u);
    ram[1]=(uint8_t)raw; ram[2]=(uint8_t)(raw>>8u);
    ram[3]=0x97; ram[4]=0xc1;
    st->phase=DISPLAY_ENTERED;
    *next=(TheronV1ScenePostCommandsCall){.pc=0xc39e,.return_pc=0xc19a,
        .a=inline_bytes[1],.x=inline_bytes[0],.y=inline_bytes[1]};
    return true;
}

TheronV1ScenePostClipAction theron_v1_scene_post_commands_display_clip(
    const TheronV1ScenePostCommandsSource *s,const TheronV1BitmapBlockBus *b,
    TheronV1SceneMapMpr map,uint8_t *ram,size_t size,uint8_t mpr5,uint8_t mpr6,
    bool decimal,const TheronV1ScenePostCommandsCall *entry,
    TheronV1ScenePostCommands *st,TheronV1ScenePostCommandsCall *next)
{
    if (!valid(s,b,ram,size,mpr5,decimal,st,next) || !map || mpr6!=0x69u ||
        st->phase!=DISPLAY_ENTERED || !entry || entry->pc!=0xc39eu ||
        entry->return_pc!=0xc19au || entry->x!=(s->jp?0x5cu:0x4du) ||
        entry->y!=(s->jp?0x7fu:0x7cu)) return THERON_POST_CLIP_INVALID;
    st->phase=FINISHED;
    TheronV1SceneDescriptorResult descriptor;
    uint8_t a;
    if (!theron_v1_scene_clip_prepare(&s->clip.prefix,b,false) ||
        !theron_v1_scene_descriptor_decode(&s->descriptor,b,map,entry->x,entry->y,
            false,&descriptor) ||
        !theron_v1_scene_clip_pipeline_run(&s->clip,b,descriptor.y,false,&a))
        return THERON_POST_CLIP_INVALID;
    if (a) {
        /* $C19C immediately reloads A from $C1. Its direct VDC code
         * differs from the $C515 bitmap renderer. */
        *next=(TheronV1ScenePostCommandsCall){.pc=0xc19c,.a=1};
        return THERON_POST_CLIP_DRAW;
    }
    /* $C1D6: JSR $5917; LDA $272B; JMP $59A3. */
    ram[0x727]=0; ram[0x720]=0; ram[0x721]=0; ram[0x71b]=0xff;
    a=ram[0x72b];
    unsigned lo=(unsigned)ram[1]+a;
    uint8_t hi=ram[2];
    if (lo>255u) hi=(uint8_t)(hi+1u);
    ram[3]=(uint8_t)lo; ram[4]=hi;
    ram[1]=(uint8_t)st->display_saved_pointer;
    ram[2]=(uint8_t)(st->display_saved_pointer>>8u);
    *next=(TheronV1ScenePostCommandsCall){.pc=(uint16_t)(((unsigned)hi<<8u)|(uint8_t)lo),
        .a=ram[2]};
    return THERON_POST_CLIP_RETURN;
}
