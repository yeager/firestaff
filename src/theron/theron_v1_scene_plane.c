#include "theron_v1_scene_plane.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x504c4e31)
static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60,
    0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
static const uint8_t code_jp[]={
    0xaa,0xf0,0x3b,0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,
    0xa4,0xc0,0xb1,0xbe,0xf0,0x17,0x85,0x9e,0x5f,0x9e,0x03,0xc8,
    0x80,0x0f,0x29,0x1f,0x42,0x18,0x79,0x47,0xc5,0xef,0x9e,0x02,
    0x1a,0x1a,0x65,0xc3,0xa8,0xc8,0xc0,0xc8,0x90,0x0b,0x18,0x98,
    0xc2,0x65,0xbe,0x85,0xbe,0x90,0x02,0xe6,0xbf,0xca,0xd0,0xd2,
    0x84,0xc0,0x60,
};
static const uint8_t code_us[]={
    0xaa,0xf0,0x3b,0xa5,0xc1,0x20,0xed,0x44,0x1a,0x20,0xf7,0x44,
    0xa4,0xc0,0xb1,0xbe,0xf0,0x17,0x85,0x9e,0x5f,0x9e,0x03,0xc8,
    0x80,0x0f,0x29,0x1f,0x42,0x18,0x79,0x47,0xc5,0xef,0x9e,0x02,
    0x1a,0x1a,0x65,0xc3,0xa8,0xc8,0xc0,0xc8,0x90,0x0b,0x18,0x98,
    0xc2,0x65,0xbe,0x85,0xbe,0x90,0x02,0xe6,0xbf,0xca,0xd0,0xd2,
    0x84,0xc0,0x60,
};
static bool check(const uint8_t *data,size_t size,const char *md5,size_t base,
    unsigned bank,unsigned pc,const uint8_t *code,size_t n)
{
    uint8_t actual[80];
    return n<=sizeof actual && scene_media_copy_user(data,size,md5,
        base+bank*8192u+(pc&8191u),actual,n) && !memcmp(actual,code,n);
}
bool theron_v1_scene_plane_read(const uint8_t *data,size_t size,const char *md5,
    TheronV1ScenePlaneSource *out)
{
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_track02_raw_bytes_match_md5(data,size,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp?0x81800u:0x82000u;
    if (!check(data,size,md5,base,1,0xcbf9u,jp?code_jp:code_us,sizeof code_jp) ||
        !check(data,size,md5,base,0,jp?0x44e7u:0x44edu,mapper,sizeof mapper))
        return false;
    *out=(TheronV1ScenePlaneSource){TAG,jp}; return true;
}
static uint8_t rd(const TheronV1BitmapBlockBus *b,unsigned a)
{ return b->read(b->context,(uint16_t)a); }
static uint8_t z(const TheronV1BitmapBlockBus *b,unsigned a)
{ return rd(b,0x2000u+a); }
static void put(const TheronV1BitmapBlockBus *b,unsigned a,uint8_t v)
{ b->write(b->context,(uint16_t)(0x2000u+a),v); }
bool theron_v1_scene_plane_execute(const TheronV1ScenePlaneSource *s,
    const TheronV1BitmapBlockBus *b,TheronV1SceneMapMpr map,uint8_t mpr6,
    bool decimal,TheronV1ScenePlaneResult *out)
{
    if (!s || s->tag!=TAG || !b || !b->read || !b->write || !map ||
        mpr6!=0x69u || decimal || !out) return false;
    const uint8_t *code=s->jp?code_jp:code_us;
    for (unsigned i=0;i<sizeof code_jp;++i)
        if (rd(b,0xcbf9u+i)!=code[i]) return false;
    uint8_t base=z(b,0), bank=z(b,0xc1);
    map(b->context,3,(uint8_t)(base+bank));
    map(b->context,4,(uint8_t)(base+(uint8_t)(bank+1u)));
    uint8_t y=z(b,0xc0),a=4,carry=0;
    for (unsigned x=4;x;--x) {
        uint16_t ptr=(uint16_t)(z(b,0xbe)|((unsigned)z(b,0xbf)<<8));
        a=rd(b,(uint16_t)(ptr+y));
        if (a) {
            uint8_t flag=a;
            put(b,0x9e,flag);
            if (flag&0x20u) ++y;
            else {
                /* $CC15 SAY exchanges A/Y. CLC; ADC $C547,Y.
                 * The two INA instructions preserve carry. */
                unsigned sum=(unsigned)y+rd(b,0xc547u+(flag&31u));
                a=(uint8_t)sum; carry=(uint8_t)(sum>>8);
                if (!(flag&0x40u)) { ++a; ++a; }
                sum=(unsigned)a+z(b,0xc3)+carry;
                y=(uint8_t)sum; carry=(uint8_t)(sum>>8);
                a=y;
            }
        }
        ++y; /* $CC22 INY; CPY #$C8 */
        if (y>=0xc8u) {
            uint16_t ptr=(uint16_t)(z(b,0xbe)|((unsigned)z(b,0xbf)<<8));
            unsigned sum=(ptr&255u)+y;
            a=(uint8_t)sum; carry=(uint8_t)(sum>>8); y=0;
            put(b,0xbe,a);
            if (carry) put(b,0xbf,(uint8_t)((ptr>>8)+1u));
        } else carry=0; /* CPY #$C8 */
    }
    put(b,0xc0,y);
    *out=(TheronV1ScenePlaneResult){a,0,y,carry,0xcb81};
    return true;
}
