/* Hardware behavior reference and ISC notice are in
 * docs/source-lock/theron-disassembly/theron-adpcm-device.md. */
#include "theron_v1_adpcm_device.h"
#include <string.h>

static bool range_ok(uint32_t address, size_t count)
{
    return address <= THERON_V1_ADPCM_RAM_SIZE &&
        count <= THERON_V1_ADPCM_RAM_SIZE - address;
}

static bool loaded(const Theron_V1_AdpcmDevice *d, uint32_t address, size_t n)
{
    for (size_t i=0; i<n; ++i) {
        uint32_t p=address+(uint32_t)i;
        if (!(d->valid[p >> 3] & (1u << (p & 7u)))) return false;
    }
    return true;
}

void theron_v1_adpcm_init(Theron_V1_AdpcmDevice *d)
{
    if (d) memset(d,0,sizeof *d);
}

bool theron_v1_adpcm_write(Theron_V1_AdpcmDevice *d, uint32_t address,
    const uint8_t *bytes, size_t n)
{
    if (!d || (!bytes && n) || !range_ok(address,n)) return false;
    if (n) memmove(d->ram+address,bytes,n);
    for (size_t i=0; i<n; ++i) {
        uint32_t p=address+(uint32_t)i;
        d->valid[p >> 3] |= (uint8_t)(1u << (p & 7u));
    }
    return true;
}

bool theron_v1_adpcm_read(const Theron_V1_AdpcmDevice *d, uint32_t address,
    uint8_t *bytes, size_t n)
{
    if (!d || (!bytes && n) || !range_ok(address,n) || !loaded(d,address,n))
        return false;
    if (n) memmove(bytes,d->ram+address,n);
    return true;
}

Theron_V1_AdpcmResult theron_v1_adpcm_play(Theron_V1_AdpcmDevice *d,
    const Theron_V1_SyscardAdPlayRequest *r)
{
    if (!d || !r) return THERON_V1_ADPCM_INVALID;
    if (d->busy) return THERON_V1_ADPCM_BUSY;
    if (r->reuse_parameters && !d->configured) return THERON_V1_ADPCM_NO_PARAMETERS;
    Theron_V1_SyscardAdPlayRequest p=r->reuse_parameters ? d->previous : *r;
    if (!p.length || p.rate>14u || !range_ok(p.start,p.length))
        return THERON_V1_ADPCM_INVALID;
    if (!loaded(d,p.start,p.length)) return THERON_V1_ADPCM_UNLOADED;
    p.reuse_parameters=false;
    p.repeat=r->repeat;
    d->previous=p;
    d->configured=true;
    d->begin=d->position=p.start;
    d->end=(uint32_t)p.start+p.length;
    d->low_nibble=false;
    d->repeat=p.repeat;
    d->busy=true;
    return THERON_V1_ADPCM_OK;
}

void theron_v1_adpcm_stop(Theron_V1_AdpcmDevice *d)
{
    if (d) d->busy=false;
}

Theron_V1_AdpcmStatus theron_v1_adpcm_status(const Theron_V1_AdpcmDevice *d)
{
    Theron_V1_AdpcmStatus s={0};
    if (!d) return s;
    s.busy=d->busy;
    s.bytes_remaining=d->busy ? d->end-d->position : 0;
    s.low_nibble_pending=d->busy && d->low_nibble;
    s.rate=d->configured ? d->previous.rate : 0;
    return s;
}

/* MSM5205 step scale, floor(16 * (11/10)^index). */
static const int16_t scale[49] = {
    16, 17, 19, 21, 23, 25, 28, 31, 34, 37,
    41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253,
    279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
};

bool theron_v1_adpcm_decode_nibble(Theron_V1_AdpcmDevice *d,uint8_t nibble,int16_t *sample)
{
    static const int8_t adjust[8]={-1,-1,-1,-1,2,4,6,8};
    if (!d || !sample || nibble>15u) return false;
    int s=scale[d->step];
    int delta=s/8;
    if (nibble & 4u) delta+=s;
    if (nibble & 2u) delta+=s/2;
    if (nibble & 1u) delta+=s/4;
    int value=d->predictor+((nibble & 8u) ? -delta : delta);
    if (value>2047) value=2047;
    if (value< -2048) value= -2048;
    d->predictor=(int16_t)value;
    int next=(int)d->step+adjust[nibble & 7u];
    d->step=(uint8_t)(next<0 ? 0 : next>48 ? 48 : next);
    *sample=d->predictor;
    return true;
}

bool theron_v1_adpcm_clock(Theron_V1_AdpcmDevice *d, int16_t *sample)
{
    if (!d || !sample || !d->busy) return false;
    if (!d->low_nibble) d->byte_latch=d->ram[d->position];
    uint8_t nibble=d->low_nibble ? d->byte_latch & 15u : d->byte_latch >> 4;
    if (!theron_v1_adpcm_decode_nibble(d,nibble,sample)) return false;
    if (d->low_nibble) {
        d->low_nibble=false;
        if (++d->position==d->end) {
            if (d->repeat) d->position=d->begin;
            else d->busy=false;
        }
    } else d->low_nibble=true;
    return true;
}
