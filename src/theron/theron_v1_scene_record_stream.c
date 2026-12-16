#include "theron_v1_scene_record_stream.h"
#include "theron_v1_scene_record_snapshot.h"
#include "theron_v1_scene_record_us.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

static bool append(uint8_t dst[256], unsigned *n, uint8_t c)
{
    /* Reserve two bytes for the source's final stores. */
    if (*n>=254u) return false;
    dst[(*n)++]=c;
    return true;
}

static bool decode(const uint8_t bank[8192], uint16_t packed, bool jp,
    uint8_t dst[256], uint16_t *length, uint8_t *newlines, uint8_t *fits)
{
    unsigned n=0;
    bool ended=false;
    if (jp) {
        unsigned start=0x11d8u+(packed>>3u);
        for (unsigned y=0;y<256u && start+y<8192u;++y) {
            uint8_t c=bank[start+y];
            if (!c) { ended=true; break; }
            if (!append(dst,&n,c)) return false;
            /* $DAxx copies a second byte for a high-bit lead byte. */
            if (c & 0x80u) {
                if (++y>=256u || start+y>=8192u || !append(dst,&n,bank[start+y]))
                    return false;
            }
        }
    } else {
        unsigned start=0x11d8u+((packed & 0xfff8u)>>2u), mode=0;
        for (unsigned i=0;i<768u;++i) {
            unsigned at=start+2u*(i/3u);
            if (at+1u>=8192u) return false;
            unsigned pair=bank[at] | (unsigned)bank[at+1u]<<8u;
            unsigned sym=(pair>>(10u-5u*(i%3u))) & 31u;
            if (mode) {
                unsigned index=mode==30u ? 32u+sym*4u : sym;
                unsigned count=mode==30u ? 4u : 1u;
                for (unsigned k=0;k<count;++k) {
                    uint8_t c=bank[0x1450u+index+k];
                    if (!c) break;
                    if (!append(dst,&n,c)) return false;
                }
                mode=0;
            } else if (sym==31u) { ended=true; break; }
            else if (sym>=29u) mode=sym;
            else {
                uint8_t c=sym<26u ? (uint8_t)(0x41u+sym) :
                          sym==26u ? 0x20u : sym==27u ? 0x2eu : 0x0au;
                if (!append(dst,&n,c)) return false;
            }
        }
    }
    if (!ended) return false;
    dst[n]=0; dst[n+1u]=0;
    unsigned lines=0, sizes[3]={0}, field=0;
    for (unsigned i=0;i<n;++i) {
        if (dst[i]==0x0au) { ++lines; if (field<3u) ++field; }
        else if (field<3u) ++sizes[field];
    }
    *length=(uint16_t)n;
    *newlines=(uint8_t)lines;
    *fits=(uint8_t)(lines>=3u && sizes[0]<=7u && sizes[1]+sizes[2]<=19u);
    return true;
}

static bool read_streams(const uint8_t *track, size_t size, const char *md5,
    bool jp, TheronV1SceneRecordStreams *out)
{
    static const uint8_t jp_entry[]={
        0x20,0x3a,0x45,0x05,0x9c,0x76,0x28,0x85,0xbb,0x20,0x2a,0x51,
        0x20,0x53,0x53,0x82,0xd0,0x09,0xa5,0xbb,0x29,0x80,0xd0,0x03,
        0x4c,0xdb,0xda
    };
    static const uint8_t jp_copy[]={
        0xb1,0xb7,0xf0,0x1c,0x10,0x0a,0xc8,0x9d,0xf3,0x27,0xe8,0xb1,
        0xb7,0xc8,0x80,0x0a,0xc8,0xc9,0x0a,0xd0,0x05,0xee,0x76,0x28,
        0xa5,0xb9,0x9d,0xf3,0x27,0xe8,0x80,0xe0,0x62,0xa4,0xbb,0xc0,
        0x00,0xd0,0x02,0xa9,0x81,0xbc,0xf2,0x27,0xc4,0xb9,0xf0,0x03,
        0xee,0x76,0x28,0x9d,0xf3,0x27,0x9d,0xf4,0x27,0x60
    };
    static const uint8_t us_end[]={
        0x62,0xa6,0xbb,0xe0,0x00,0xd0,0x02,0xa9,0x81,0xa4,0xba,0xbe,
        0xf2,0x27,0xe4,0xb9,0xf0,0x03,0xee,0x76,0x28,0x99,0xf3,0x27,
        0x99,0xf4,0x27,0x60
    };
    TheronV1SceneRecordStreams result={0};
    uint8_t bank[8192];
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!track || !md5 || !out) return false;
    if (jp) {
        TheronV1SceneRecordSnapshot snapshot;
        uint8_t code[sizeof jp_copy];
        size_t codebase=base+5u*8192u;
        if (!theron_v1_scene_record_snapshot_read_jp(track,size,md5,&snapshot) ||
            !scene_media_copy_user(track,size,md5,codebase+0x1a6du,code,sizeof jp_entry) ||
            memcmp(code,jp_entry,sizeof jp_entry) ||
            !scene_media_copy_user(track,size,md5,codebase+0x1abbu,code,sizeof jp_copy) ||
            memcmp(code,jp_copy,sizeof jp_copy)) return false;
        memcpy(result.packed,snapshot.entries+99u,sizeof result.packed);
    } else {
        TheronV1SceneRecordSnapshotUS snapshot;
        uint8_t code[sizeof us_end];
        if (!theron_v1_scene_record_snapshot_read_us(track,size,md5,&snapshot) ||
            !scene_media_copy_user(track,size,md5,base+5u*8192u+0x1c8bu,
                                   code,sizeof code) ||
            memcmp(code,us_end,sizeof code)) return false;
        memcpy(result.packed,snapshot.entries+99u,sizeof result.packed);
    }
    if (!scene_media_copy_user(track,size,md5,base+13u*8192u,bank,sizeof bank))
        return false;
    for (unsigned i=0;i<17u;++i) {
        if (decode(bank,result.packed[i],jp,result.bytes[i],&result.length[i],
                   &result.newlines[i],&result.first_three_fit[i]))
            result.valid[i]=1;
    }
    result.ready=true;
    *out=result;
    return true;
}

bool theron_v1_scene_record_streams_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordStreams *out)
{
    return read_streams(track,size,md5,true,out);
}

bool theron_v1_scene_record_streams_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordStreams *out)
{
    return read_streams(track,size,md5,false,out);
}
