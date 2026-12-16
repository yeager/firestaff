#include "theron_v1_scene_initial_sprite.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

static bool read_bank(const uint8_t *track, size_t size, const char *md5,
    size_t base, unsigned bank, unsigned offset, uint8_t *out, size_t n)
{
    if (bank < 0x68u || bank > 0x87u || offset >= 8192u || n > 8192u-offset)
        return false;
    return scene_media_copy_user(track, size, md5,
        base + (bank - 0x68u)*8192u + offset, out, n);
}

static bool rows_read(const uint8_t *track, size_t size, const char *md5,
    size_t base, const uint8_t *stream, size_t length, size_t *pos,
    bool literal, uint8_t out[8])
{
    if (literal) {
        if (*pos > length || length-*pos < 8u) return false;
        memcpy(out, stream+*pos, 8); *pos += 8u;
        return true;
    }
    if (*pos > length || length-*pos < 2u) return false;
    unsigned lo=stream[(*pos)++], hi=stream[(*pos)++];
    /* $C5E1 maps $0A+(hi&3) relative to the CD RAM base.
     * This bounded reader accepts only pointers into that mapped 8 KB window. */
    if (lo >= 32u) return false;
    return read_bank(track,size,md5,base,0x72u+(hi&3u),
                     (lo<<8)|(hi&0xfcu),out,8);
}

bool theron_v1_scene_initial_sprite_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneInitialSprite *out)
{
    static const uint8_t jp_call[]={0x20,0xdf,0xc1,0xc3,0x7e,0x00,0x82,0x60};
    static const uint8_t us_call[]={0x20,0xdf,0xc1,0xaa,0x7c,0x01,0x82,0x60};
    static const uint8_t header[]={0x02,0x50,0x5f,0x14,0x21,0x18};
    static const uint8_t flags[]={0x83,0x81,0x83};
    uint8_t call[8], stream[52];
    TheronV1SceneInitialSprite result={0};
    size_t base, pos=sizeof header;
    bool jp;
    if (!track || !md5 || !out || !size || size > 128u*1024u*1024u ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    if (scene_media_jp(md5)) { jp=true; base=0x81800u; }
    else if (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5))
        { jp=false; base=0x82000u; }
    else return false;
    if (!read_bank(track,size,md5,base,0x68u,(jp?0x4950u:0x4956u)&8191u,
                   call,sizeof call) || memcmp(call,jp?jp_call:us_call,sizeof call) ||
        !read_bank(track,size,md5,base,jp?0x68u:0x69u,jp?0x1ec3u:0x1caau,
                   stream,sizeof stream) || memcmp(stream,header,sizeof header))
        return false;
    for (unsigned i=0;i<3u;++i) {
        if (pos>=sizeof stream || stream[pos++]!=flags[i]) return false;
        if (!rows_read(track,size,md5,base,stream,sizeof stream,&pos,true,result.mask[i]) ||
            !rows_read(track,size,md5,base,stream,sizeof stream,&pos,i!=1u,result.plane3[i]))
            return false;
    }
    if (pos>=sizeof stream || stream[pos]!=0) return false; /* $C618 terminator */
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_initial_sprite_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, const TheronV1SceneInitialSprite *sprite)
{
    static const unsigned tx[3]={0,1,0}, ty[3]={0,0,1};
    if (!device || !surface || !sprite || !sprite->ready ||
        surface->base_word!=0x5200u || surface->row_stride_words!=0xc0u ||
        (device->ports.registers[5]&0x1800u)) return false;
    /* $C515/$C618 writes each source tile in two four-row spans because
     * the destination starts at Y=20. $C807..$CB13 writes plane pairs. */
    for (unsigned tile=0;tile<3u;++tile) {
        for (unsigned half=0;half<2u;++half) {
            unsigned y=0x14u+8u*ty[tile]+4u*half;
            unsigned base=surface->base_word+(y/8u)*surface->row_stride_words+
                          (0x50u/8u+tx[tile])*16u+(y&7u);
            for (unsigned pair=0;pair<2u;++pair) {
                unsigned addr=base+pair*8u;
                theron_v1_vdc_device_write(device,0,0,NULL);
                theron_v1_vdc_device_write(device,2,(uint8_t)addr,NULL);
                theron_v1_vdc_device_write(device,3,(uint8_t)(addr>>8),NULL);
                theron_v1_vdc_device_write(device,0,2,NULL);
                for (unsigned j=0;j<4u;++j) {
                    unsigned a=addr+j, row=half*4u+j;
                    uint16_t old=(uint16_t)device->vram[2u*a] |
                                 ((uint16_t)device->vram[2u*a+1u]<<8);
                    uint8_t mask=sprite->mask[tile][row];
                    uint16_t word=(uint16_t)(old & (uint16_t)(mask | ((uint16_t)mask<<8)));
                    if (pair) word |= (uint16_t)sprite->plane3[tile][row]<<8;
                    theron_v1_vdc_device_write(device,2,(uint8_t)word,NULL);
                    theron_v1_vdc_device_write(device,3,(uint8_t)(word>>8),NULL);
                }
            }
        }
    }
    return true;
}
