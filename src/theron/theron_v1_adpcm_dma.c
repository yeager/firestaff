#include "theron_v1_adpcm_dma.h"
#include "theron_v1_native_cdda.h"

/* Ares PCE PCD::power uses 9,216,900 Hz. The pinned reference
 * estimates 20 PCD clocks for RAM read/write and SCSI ACK.
 * Master Hz / PCD Hz reduces to 37500 / 16093. */
static bool deadline(uint64_t now,uint64_t *due)
{
    uint64_t phase=((now%37500u)*16093u)%37500u;
    uint64_t ticks=(20u*37500u-phase+16092u)/16093u;
    if (ticks>UINT64_MAX-now) return false;
    *due=now+ticks;
    return true;
}
/* PCD emits one base sample every 288 clocks. The absolute phase keeps
 * rate changes and repeated starts aligned with the same power-on epoch. */
#define SAMPLE_DEN UINT64_C(10800000)
static uint64_t sample_index(uint64_t now)
{
    return (now/SAMPLE_DEN)*16093u+((now%SAMPLE_DEN)*16093u)/SAMPLE_DEN;
}
static bool sample_deadline(uint64_t now,unsigned count,uint64_t *due)
{
    uint64_t phase=((now%SAMPLE_DEN)*16093u)%SAMPLE_DEN;
    uint64_t ticks=(count*SAMPLE_DEN-phase+16092u)/16093u;
    if (!count || count>16u || ticks>UINT64_MAX-now) return false;
    *due=now+ticks; return true;
}
/* First host frame whose sampling time reaches tick. Coalescing events
 * within a frame bounds the queue even when the host rate is below 32 kHz. */
static bool frame_at(uint64_t tick,uint32_t rate,uint64_t *frame)
{
    const uint64_t num=UINT64_C(236250000), den=(uint64_t)rate*11u;
    if (!den || den>UINT64_MAX/num) return false;
    uint64_t whole=tick/num, rem=tick%num;
    if (whole>UINT64_MAX/den) return false;
    uint64_t base=whole*den, tail=rem*den;
    uint64_t extra=tail/num+(tail%num!=0);
    if (extra>UINT64_MAX-base) return false;
    *frame=base+extra; return true;
}
static bool pcm_event(TheronV1AdpcmDma *d,uint64_t tick,int16_t sample)
{
    if (d->pcm_count) {
        unsigned last=(d->pcm_head+d->pcm_count-1u)%THERON_V1_ADPCM_PCM_EVENTS;
        if (d->pcm[last].tick>tick) return false;
        uint64_t a,b;
        if (!frame_at(d->pcm[last].tick,d->host_rate,&a) ||
            !frame_at(tick,d->host_rate,&b)) return false;
        if (a==b) {
            d->pcm[last]=(TheronV1AdpcmPcmEvent){tick,sample};
            return true;
        }
    }
    if (d->pcm_count==THERON_V1_ADPCM_PCM_EVENTS) return false;
    unsigned slot=(d->pcm_head+d->pcm_count++)%THERON_V1_ADPCM_PCM_EVENTS;
    d->pcm[slot]=(TheronV1AdpcmPcmEvent){tick,sample};
    return true;
}
static bool play_stop(TheronV1AdpcmDma *d,uint64_t now)
{
    if (d->playing) {
        uint64_t next;
        if (!sample_deadline(now,1,&next) || !pcm_event(d,next,0)) return false;
    }
    d->playing=false; d->sample_due=0;
    theron_v1_adpcm_stop(d->device);
    return true;
}
bool theron_v1_adpcm_dma_bind(TheronV1AdpcmDma *d,Theron_V1_AdpcmDevice *device,
    uint8_t *enabled,uint32_t host_rate)
{
    if (!d || !device || !enabled || !host_rate) return false;
    *d=(TheronV1AdpcmDma){.device=device,.enabled=enabled,.host_rate=host_rate,
        .divider=1,.fade_live={.volume=30000},.fade_mix={.volume=30000},.bound=true};
    return true;
}
bool theron_v1_adpcm_dma_read(TheronV1AdpcmDma *d,uint8_t port,uint64_t now,uint8_t *v)
{
    if (!d || !d->bound || !v) return false;
    switch (port) {
    case 0x0a:
        if (!deadline(now,&d->read_due)) return false;
        *v=d->read_data; d->read_pending=true; return true;
    case 0x0c:
        *v=(uint8_t)((d->end ? 1u : 0u)|(d->write_pending ? 4u : 0u)|
            (d->playing ? 8u : 0u)|(d->read_pending ? 0x80u : 0u));
        return true;
    case 0x0d:
        *v=d->control; return true;
    default: return false;
    }
}
bool theron_v1_adpcm_dma_write(TheronV1AdpcmDma *d,uint8_t port,uint64_t now,uint8_t v)
{
    if (!d || !d->bound) return false;
    switch (port) {
    case 8: d->latch=(uint16_t)((d->latch&0xff00u)|v); break;
    case 9: d->latch=(uint16_t)((d->latch&0x00ffu)|((uint16_t)v<<8)); break;
    case 0x0a:
        if (!deadline(now,&d->write_due)) return false;
        d->write_data=v; d->write_pending=true; return true;
    case 0x0d:
        if (v&0x80u) {
            if (!play_stop(d,now)) return false;
            d->device->predictor=0; d->device->step=0;
            d->latch=d->write_address=d->read_address=d->length=0;
            /* Bit 7 resets the command and addresses. PCE Fast retains
             * the read buffer and pending RAM operations across this reset. */
            d->control=0;
            d->half=d->end=false;
            return true;
        }
        if (v&0x20u) {
            if (!d->playing) {
                uint64_t next,first;
                if (d->device->busy) return false; /* BIOS owns decoder */
                /* A new play command reloads the full divider in
                 * PCE Fast; it does not inherit phase from a rate write. */
                if (!sample_deadline(now,d->divider,&first) ||
                    !sample_deadline(now,1,&next) || !pcm_event(d,next,d->device->predictor))
                    return false;
                /* PCE Fast resets MSM5205 sample and step index on
                 * a new play, even after an earlier stream stopped. */
                d->device->predictor=0; d->device->step=0;
                d->playing=true; d->device->busy=true; d->low_nibble=false;
                d->half=false; /* A new play lowers the half-reached line. */
                d->sample_due=first;
            }
        } else if (!play_stop(d,now)) return false;
        if (!(d->control&2u) && (v&2u))
            d->write_address=(uint16_t)(d->latch-((v&1u) ? 0u : 1u));
        if (!(d->control&8u) && (v&8u))
            d->read_address=(uint16_t)(d->latch-((v&4u) ? 0u : 1u));
        d->control=v;
        if (v&0x10u) { d->length=d->latch; d->end=false; }
        return true;
    case 0x0e:
        d->divider=(uint8_t)(16u-(v&15u));
        d->rate_epoch=sample_index(now);
        /* PCE Fast $180E changes SampleFreq only. The running
         * countdown is preserved; the new divider is loaded at the
         * next playback edge, not at the register write. */
        return true;
    default: return false;
    }
    if (d->control&0x10u) d->length=d->latch;
    return true;
}
uint64_t theron_v1_adpcm_dma_next_event(const TheronV1AdpcmDma *d)
{
    uint64_t next=UINT64_MAX;
    if (!d || !d->bound) return next;
    if (d->write_pending) next=d->write_due;
    if (d->read_pending && d->read_due<next) next=d->read_due;
    if (d->playing && d->sample_due<next) next=d->sample_due;
    return next;
}
bool theron_v1_adpcm_dma_sync(TheronV1AdpcmDma *d,TheronV1CdDrive *cd,uint64_t now)
{
    if (!d || !d->bound || !cd || !cd->bound || cd->now!=now) return false;
    if (d->playing && d->sample_due<=now) {
        uint8_t nibble;
        int16_t sample;
        uint64_t next;
        if (!sample_deadline(now,1,&next)) return false;
        if (!d->low_nibble) {
            /* PCE Fast ADPCM_PB_Run checks the count before fetching
             * the next byte. The fetch still advances the address when
             * the stop-on-end bit prevents decoding that byte. */
            d->half=d->length<0x8000u;
            if (!(d->control&0x10u) && !d->length) {
                if (d->end) d->half=false;
                d->end=true;
                if (d->control&0x40u) { d->playing=false; d->device->busy=false; }
            }
            d->sample_byte=d->device->ram[d->read_address++];
            if (!(d->control&0x10u) && d->length) --d->length;
        }
        if (d->playing) {
            nibble=d->low_nibble ? d->sample_byte&15u : d->sample_byte>>4;
            if (!theron_v1_adpcm_decode_nibble(d->device,nibble,&sample)) return false;
            d->low_nibble=!d->low_nibble;
            /* The new predictor is audible at the next base edge. */
            if (!pcm_event(d,next,sample)) return false;
        }
        if (d->playing && !sample_deadline(now,d->divider,&d->sample_due)) return false;
        if (!d->playing) d->sample_due=0;
    }
    if (d->dma_ack_pending && !cd->ack_pending) {
        /* PCE Fast pcecd.cpp PCECD_Run clears only bit 0 when
         * ACK releases into a control phase. Bit 1 remains latched
         * until software writes $180B. */
        if (cd->phase==THERON_CD_STATUS || cd->phase==THERON_CD_MESSAGE)
            *d->enabled&=(uint8_t)~1u;
        d->dma_ack_pending=false;
    }
    if (d->write_pending && d->write_due<=now) {
        d->half=d->length<0x8000u;
        if (!(d->control&0x10u) && d->length<0xffffu) ++d->length;
        if (!theron_v1_adpcm_write(d->device,d->write_address,&d->write_data,1)) return false;
        ++d->write_address; d->write_pending=false;
    }
    if (d->read_pending && d->read_due<=now) {
        /* PCE Fast PCECD_Power clears the physical 64 KiB ADPCM RAM
         * and ReadBuffer. The bus reads physical RAM, including bytes
         * not yet supplied by a media transfer. The device's separate
         * validity map still protects logical playback and media reads.
         * Reference pce_fast/pcecd.cpp, SHA256
         * c1cabe0ed4e6d0efab287efe15a9033e00ec91b08eb1aae4cfcc8e0f5e5b7ee4. */
        d->read_data=d->device->ram[d->read_address];
        ++d->read_address; d->read_pending=false;
        d->half=d->length<0x8000u;
        if (!(d->control&0x10u)) {
            if (d->length) --d->length;
            else {
                d->half=false; d->end=true;
                /* PCE Fast PCECD_Run applies LastCmd D6 here too,
                 * when a CPU RAM read encounters an exhausted count. */
                if (d->control&0x40u) {
                    d->playing=false; d->device->busy=false; d->sample_due=0;
                }
            }
        }
    }
    if ((*d->enabled&3u) && !d->write_pending && cd->phase==THERON_CD_DATA_IN &&
        cd->req && !cd->ack) {
        uint64_t due;
        uint8_t byte;
        if (!deadline(now,&due) || !theron_v1_cd_drive_read(cd,0x1ff808u,&byte) ||
            !cd->ack_pending) return false;
        /* The SCSI ACK and ADPCM RAM write share the reference's
         * 20-clock delay. CD ACK settles before the RAM commit. */
        cd->ack_due=due;
        d->dma_ack_pending=true;
        d->write_due=due; d->write_data=byte; d->write_pending=true;
    }
    return true;
}

/* Ares PCD::main clocks the fader every 9217 PCD clocks. The
 * reference steps by 1/6000 or 1/2500 per fader clock. */
static uint64_t fade_index(uint64_t now)
{
    const uint64_t den=UINT64_C(37500)*9217u;
    return (now/den)*16093u+((now%den)*16093u)/den;
}
static uint16_t fade_volume(TheronV1FadeState f,uint64_t now)
{
    if (!(f.control&8u) || now<=f.tick) return f.volume;
    uint64_t ticks=fade_index(now)-fade_index(f.tick);
    unsigned step=(f.control&4u) ? 12u : 5u;
    if (ticks>=(f.volume+step-1u)/step) return 0;
    return (uint16_t)(f.volume-ticks*step);
}
uint16_t theron_v1_adpcm_fade_gain(const TheronV1AdpcmDma *d,uint64_t now,bool cdda)
{
    if (!d || !d->bound || now<d->fade_live.tick) return 0;
    uint8_t control=d->fade_live.control;
    if (!(control&8u) || ((control&2u)==0)!=cdda) return 30000;
    return fade_volume(d->fade_live,now);
}
bool theron_v1_adpcm_fade_write(TheronV1AdpcmDma *d,uint64_t now,uint8_t control)
{
    if (!d || !d->bound || now<d->fade_live.tick) return false;
    if (control==d->fade_live.control) return true;
    TheronV1FadeState next={.tick=now,.control=control,
        .volume=(control&8u) ? fade_volume(d->fade_live,now) : 30000u};
    if (d->fade_count) {
        unsigned last=(d->fade_head+d->fade_count-1u)%THERON_V1_ADPCM_PCM_EVENTS;
        uint64_t a,b;
        if (!frame_at(d->fade_events[last].tick,d->host_rate,&a) ||
            !frame_at(now,d->host_rate,&b) || a>b) return false;
        if (a==b) {
            d->fade_events[last]=next; d->fade_live=next; return true;
        }
    }
    if (d->fade_count==THERON_V1_ADPCM_PCM_EVENTS) return false;
    unsigned slot=(d->fade_head+d->fade_count++)%THERON_V1_ADPCM_PCM_EVENTS;
    d->fade_events[slot]=next; d->fade_live=next;
    return true;
}
static int64_t mix_sample(int16_t input,int16_t logical,int16_t sample,uint16_t gain)
{
    int64_t contribution=(int64_t)logical+(int64_t)sample*16;
    int64_t n=input+contribution*gain/30000;
    return n;
}
static int16_t clip_sample(int64_t n)
{ return (int16_t)(n>INT16_MAX ? INT16_MAX : n<INT16_MIN ? INT16_MIN : n); }
void theron_v1_adpcm_dma_mix(TheronV1AdpcmDma *d,uint32_t rate,int16_t *out,
    const int16_t *logical,size_t frames)
{
    if (!d || !d->bound || !rate || rate!=d->host_rate || !out) return;
    uint64_t denominator=(uint64_t)rate*11u;
    for (size_t i=0;i<frames;i++) {
        uint64_t phase=d->mix_remainder+UINT64_C(236250000);
        uint64_t ticks=phase/denominator;
        if (ticks>UINT64_MAX-d->mix_tick) return;
        d->mix_tick+=ticks; d->mix_remainder=phase%denominator;
        while (d->pcm_count && d->pcm[d->pcm_head].tick<=d->mix_tick) {
            d->mix_sample=d->pcm[d->pcm_head].sample;
            d->pcm_head=(d->pcm_head+1u)%THERON_V1_ADPCM_PCM_EVENTS;
            --d->pcm_count;
        }
        while (d->fade_count && d->fade_events[d->fade_head].tick<=d->mix_tick) {
            d->fade_mix=d->fade_events[d->fade_head];
            d->fade_head=(d->fade_head+1u)%THERON_V1_ADPCM_PCM_EVENTS;
            --d->fade_count;
        }
        uint16_t gain=((d->fade_mix.control&0x0au)==0x0au) ?
            fade_volume(d->fade_mix,d->mix_tick) : 30000u;
        int64_t left=mix_sample(out[2u*i],logical ? logical[2u*i] : 0,d->mix_sample,gain);
        int64_t right=mix_sample(out[2u*i+1u],logical ? logical[2u*i+1u] : 0,
            d->mix_sample,gain);
        if (d->cdda) {
            int16_t l,r;
            theron_v1_native_cdda_sample(d->cdda,d->mix_tick,&l,&r);
            uint16_t cg=((d->fade_mix.control&0x0au)==0x08u) ?
                fade_volume(d->fade_mix,d->mix_tick) : 30000u;
            left+=(int64_t)l*cg/30000;
            right+=(int64_t)r*cg/30000;
        }
        out[2u*i]=clip_sample(left);
        out[2u*i+1u]=clip_sample(right);
    }
}
