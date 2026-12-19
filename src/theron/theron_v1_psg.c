/*
 * PSG behavior adapted from hes-js src/psg.ts at
 * https://github.com/digital-sound-antiques/hes-js/blob/9b9d20cd1b445e3376bea7e8c6b8a052e80a2386/src/psg.ts
 * Copyright (c) 2026 Mitsutaka Okazaki
 * ISC License
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */
#include "theron_v1_psg.h"
#include <string.h>

/* PCE Fast psg.cpp:165-216, PCEFast_PSG::GetVL maps each 4-bit balance through
 * scale_tab before combining it with the 5-bit channel volume.
 * Its dbtable uses 2^(-reduction/4), with reduction 31 silent. */
static const uint8_t balance_scale[16]={
    0,3,5,7,9,11,13,15,16,19,21,23,25,27,29,31
};
static const double attenuation[32]={
    1,
    0.840896415253715,
    0.707106781186548,
    0.594603557501361,
    0.5,
    0.420448207626857,
    0.353553390593274,
    0.29730177875068,
    0.25,
    0.210224103813429,
    0.176776695296637,
    0.14865088937534,
    0.125,
    0.105112051906714,
    0.0883883476483184,
    0.0743254446876701,
    0.0625,
    0.0525560259533572,
    0.0441941738241592,
    0.037162722343835,
    0.03125,
    0.0262780129766786,
    0.0220970869120796,
    0.0185813611719175,
    0.015625,
    0.0131390064883393,
    0.0110485434560398,
    0.00929068058595876,
    0.0078125,
    0.00656950324416964,
    0.0055242717280199,
    0,
};
static int sample_channel(const TheronV1PsgChannel *c)
{
    if (c->noise_control&c->control&0x80u) return c->noise_out ? 15 : -16;
    return (int)c->dda_sample-16;
}
void theron_v1_psg_init(TheronV1Psg *p)
{
    if (!p) return;
    memset(p,0,sizeof *p);
    for (unsigned i=0;i<6;i++) {
        /* PCE Fast Power() loads each waveform counter with the
         * reset frequency cache. Register writes do not reload it. */
        p->channel[i].timer=4095u;
        p->channel[i].lfsr=1;
        p->channel[i].noise_timer=1;
        p->channel[i].noise_out=1;
    }
}
bool theron_v1_psg_write(TheronV1Psg *p,uint16_t offset,uint8_t v)
{
    if (!p || offset>0x3ffu) return false;
    TheronV1PsgChannel *c=p->selected<6u ? &p->channel[p->selected] : NULL;
    switch (offset&15u) {
    case 0: p->selected=v&7u; break;
    case 1: p->balance=v; break;
    case 2: if (c) c->period=(c->period&0xf00u)|v; break;
    case 3: if (c) c->period=(c->period&0x0ffu)|((v&15u)<<8); break;
    case 4:
        if (c) {
            /* PCE Fast Write(4) shares the waveform index and output
             * latch between playback and waveform writes. Leaving DDA
             * resets both, even if the channel stays disabled. */
            if ((c->control&0x40u) && !(v&0x40u)) {
                c->phase=0;
                c->dda_sample=c->wave[0];
                uint32_t divider=c->period ? c->period : 4096u;
                if (p->selected==1u && (p->lfo_control&3u))
                    divider*=p->lfo_frequency ? p->lfo_frequency : 256u;
                c->timer=divider-1u;
            }
            if (!(c->control&0x80u) && (v&0x80u) && !(v&0x40u)) {
                c->phase=(c->phase+1u)&31u;
                c->dda_sample=c->wave[c->phase];
            }
            c->write_index=c->phase;
            c->control=v;
        }
        break;
    case 5: if (c) c->balance=v; break;
    case 6:
        if (c) {
            v&=31u;
            if (!(c->control&0x40u)) c->wave[c->phase]=v;
            if (!(c->control&0xc0u)) c->phase=(c->phase+1u)&31u;
            if (c->control&0x80u) c->dda_sample=v;
            c->write_index=c->phase;
        }
        break;
    case 7: if (c && p->selected>=4u) c->noise_control=v&0x9fu; break;
    case 8: p->lfo_frequency=v; break;
    case 9:
        if (v&0x80u) {
            TheronV1PsgChannel *b=&p->channel[1];
            b->phase=0;
            b->write_index=0;
            b->dda_sample=b->wave[0];
            uint32_t divider=b->period ? b->period : 4096u;
            if (p->lfo_control&3u) divider*=p->lfo_frequency ? p->lfo_frequency : 256u;
            b->timer=divider-1u;
        }
        p->lfo_control=v;
        break;
    default: break; /* Unconnected register addresses. */
    }
    return true;
}
static void advance_channel(TheronV1PsgChannel *c,uint32_t clocks,uint32_t period)
{
    if (!(c->control&0x80u) || (c->control&0x40u) || !clocks) return;
    if (clocks<=c->timer) { c->timer-=clocks; return; }
    uint32_t divider=period ? period : 4096u;
    uint32_t rest=clocks-((uint32_t)c->timer+1u);
    c->phase=(c->phase+1u+rest/divider)&31u;
    c->write_index=c->phase;
    c->dda_sample=c->wave[c->phase];
    c->timer=divider-1u-rest%divider;
}
/* PCE Fast RunChannel clocks the noise generators on channels 4 and 5
 * regardless of channel enable, DDA, or noise output selection. Waveform
 * counters continue independently when noise overrides the output. */
static void advance_noise(TheronV1PsgChannel *c,uint32_t clocks)
{
    unsigned n=31u-(c->noise_control&31u);
    uint32_t divider=n ? n*64u : 32u;
    while (clocks>=c->noise_timer) {
        clocks-=c->noise_timer;
        uint32_t x=c->lfsr;
        uint32_t bit=(x^(x>>1)^(x>>11)^(x>>12)^(x>>17))&1u;
        c->lfsr=(x>>1)|(bit<<17);
        c->noise_out=c->lfsr&1u;
        c->noise_timer=divider;
    }
    c->noise_timer-=clocks;
}
void theron_v1_psg_advance(TheronV1Psg *p,uint32_t clocks)
{
    if (!p) return;
    advance_noise(&p->channel[4],clocks);
    advance_noise(&p->channel[5],clocks);
    bool lfo=(p->lfo_control&3u)!=0;
    bool hold=(p->lfo_control&0x80u)!=0;
    if (!lfo) {
        for (unsigned i=0;i<6;i++)
            if (i!=1u || !hold) advance_channel(&p->channel[i],clocks,p->channel[i].period);
        return;
    }
    /* PCE Fast RecalcFreqCache: depth shifts 0, 2, 4, with
     * the modulator divider multiplied by LFO frequency (0 means 256).
     * Trigger holds the modulator; its last sample still sets channel 0. */
    static const unsigned shift[4]={0,0,2,4};
    while (clocks) {
        TheronV1PsgChannel *a=&p->channel[0],*b=&p->channel[1];
        uint32_t part=clocks;
        bool moving=!hold && (b->control&0xc0u)==0x80u;
        if (moving && part>b->timer+1u) part=b->timer+1u;
        uint16_t period=(uint16_t)((a->period+
            (uint32_t)(sample_channel(b)*(1<<shift[p->lfo_control&3u])))&0xfffu);
        advance_channel(a,part,period);
        if (!hold) {
            uint32_t divider=b->period ? b->period : 4096u;
            divider*=p->lfo_frequency ? p->lfo_frequency : 256u;
            advance_channel(b,part,divider);
        }
        for (unsigned i=2;i<6;i++) advance_channel(&p->channel[i],part,p->channel[i].period);
        clocks-=part;
    }
}
void theron_v1_psg_sample(const TheronV1Psg *p,int16_t *left,int16_t *right)
{
    if (!left || !right) return;
    double l=0,r=0;
    if (p) for (unsigned i=0;i<6;i++) {
        const TheronV1PsgChannel *c=&p->channel[i];
        /* PCE Fast RecalcUOFunc selects silence only when both the
         * channel-enable and DDA bits are clear. DDA can remain audible
         * with bit 7 clear, and noise then does not override its latch. */
        if (!(c->control&0xc0u)) continue;
        unsigned vol=31u-(c->control&31u);
        unsigned al=vol+31u-balance_scale[c->balance>>4]+31u-balance_scale[p->balance>>4];
        unsigned ar=vol+31u-balance_scale[c->balance&15u]+31u-balance_scale[p->balance&15u];
        if (al>31u) al=31u;
        if (ar>31u) ar=31u;
        int sample=sample_channel(c);
        l+=sample*attenuation[al];
        r+=sample*attenuation[ar];
    }
    *left=(int16_t)(l*(32767.0/96.0));
    *right=(int16_t)(r*(32767.0/96.0));
}
