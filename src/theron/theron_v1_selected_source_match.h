#ifndef THERON_V1_SELECTED_SOURCE_MATCH_H
#define THERON_V1_SELECTED_SOURCE_MATCH_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include <string.h>

/* Compare a source span against the same physical backing and validity
 * bits used by the cold bus. Fall back to the bus for other mappings and
 * for spans crossing an MPR boundary. No cached result survives a write. */
static inline bool selected_source_matches(TheronV1SceneColdMappedBus *b,
    uint16_t address,const uint8_t *expected,size_t size)
{
    if (!b || !b->bound || !expected || size>65536u-(unsigned)address) return false;
    unsigned offset=address&0x1fffu, bank=b->mpr[address>>13];
    const uint8_t *bytes=NULL, *known=NULL;
    if (size<=8192u-offset && bank>=0x68u && bank<=0x87u) {
        unsigned index=(bank-0x68u)*8192u+offset;
        bytes=b->storage.cd_ram+index;
        if (b->validity) known=b->validity->cd_known+index/8u;
        offset=index;
    } else if (size<=8192u-offset && bank>=0xf8u && bank<=0xfbu) {
        bytes=b->storage.main_ram+offset;
        if (b->validity) known=b->validity->main_known+offset/8u;
    }
    if (bytes) {
        if (known) {
            unsigned bit=offset&7u;
            size_t left=size;
            if (bit && left) {
                unsigned n=8u-bit;
                if (n>left) n=(unsigned)left;
                unsigned mask=((1u<<n)-1u)<<bit;
                if ((*known++&mask)!=mask) return false;
                left-=n;
            }
            while (left>=8u) {
                if (*known++!=0xffu) return false;
                left-=8u;
            }
            if (left && (*known&((1u<<left)-1u))!=((1u<<left)-1u)) return false;
        }
        return !memcmp(bytes,expected,size);
    }
    for (size_t i=0;i<size;i++) {
        uint8_t value;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(address+i),&value) ||
            value!=expected[i]) return false;
    }
    return true;
}
#endif
