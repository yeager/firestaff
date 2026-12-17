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

/* Each step attenuates by 1.5 dB. The DAC silences at 60 dB. */
static const double attenuation[40]={
    1,
    0.841395141645,
    0.707945784384,
    0.595662143529,
    0.501187233627,
    0.421696503429,
    0.354813389234,
    0.298538261892,
    0.251188643151,
    0.211348903984,
    0.177827941004,
    0.149623565609,
    0.125892541179,
    0.105925372518,
    0.0891250938134,
    0.0749894209332,
    0.063095734448,
    0.0530884444231,
    0.0446683592151,
    0.0375837404288,
    0.0316227766017,
    0.026607250598,
    0.0223872113857,
    0.0188364908949,
    0.0158489319246,
    0.0133352143216,
    0.011220184543,
    0.00944060876286,
    0.00794328234724,
    0.00668343917569,
    0.0056234132519,
    0.00473151258961,
    0.00398107170553,
    0.00334965439158,
    0.00281838293126,
    0.00237137370566,
    0.00199526231497,
    0.00167880401812,
    0.00141253754462,
    0.00118850222744,
};
static int sample_channel(const TheronV1PsgChannel *c)
{
    if (c->control&0x40u) return (int)c->dda_sample-16;
    if (c->noise_control&0x80u) return c->noise_out ? 15 : -16;
    return (int)c->wave[c->phase]-16;
}
void theron_v1_psg_init(TheronV1Psg *p)
{
    if (!p) return;
    memset(p,0,sizeof *p);
    for (unsigned i=0;i<6;i++) {
        p->channel[i].lfsr=1;
        p->channel[i].noise_timer=1;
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
            if ((v&0x80u) && !(c->control&0x80u)) c->write_index=0;
            if (!(v&0x80u)) c->phase=0;
            c->control=v;
        }
        break;
    case 5: if (c) c->balance=v; break;
    case 6:
        if (c) {
            if (c->control&0x40u) c->dda_sample=v&31u;
            else {
                c->wave[c->write_index]=v&31u;
                c->write_index=(c->write_index+1u)&31u;
                if (!(c->control&0x80u)) c->phase=0;
            }
        }
        break;
    case 7: if (c && p->selected>=4u) c->noise_control=v&0x9fu; break;
    case 8: p->lfo_frequency=v; break;
    case 9: p->lfo_control=v; break;
    default: break; /* Unconnected register addresses. */
    }
    return true;
}
static void advance_channel(TheronV1PsgChannel *c,uint32_t clocks,uint16_t period)
{
    if (!(c->control&0x80u) || (c->control&0x40u) || !clocks) return;
    if (c->noise_control&0x80u) {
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
        return;
    }
    if (clocks<=c->timer) { c->timer-=clocks; return; }
    uint32_t divider=period ? period : 4096u;
    uint32_t rest=clocks-((uint32_t)c->timer+1u);
    c->phase=(c->phase+1u+rest/divider)&31u;
    c->timer=(uint16_t)(divider-1u-rest%divider);
}
void theron_v1_psg_advance(TheronV1Psg *p,uint32_t clocks)
{
    if (!p) return;
    bool lfo=!(p->lfo_control&0x80u) && (p->lfo_control&3u);
    if (!lfo) {
        for (unsigned i=0;i<6;i++) advance_channel(&p->channel[i],clocks,p->channel[i].period);
        return;
    }
    /* Channel 2 changes the effective divider of channel 1. Split at
     * channel 2 waveform transitions so each interval uses its live sample. */
    static const unsigned shift[4]={0,0,4,8};
    while (clocks) {
        TheronV1PsgChannel *a=&p->channel[0],*b=&p->channel[1];
        uint32_t part=clocks;
        if ((b->control&0xc0u)==0x80u && part>(uint32_t)b->timer+1u)
            part=(uint32_t)b->timer+1u;
        uint16_t period=(uint16_t)((a->period+
            (uint32_t)(sample_channel(b)*(1<<shift[p->lfo_control&3u])))&0xfffu);
        advance_channel(a,part,period);
        advance_channel(b,part,p->lfo_frequency);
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
        if (!(c->control&0x80u) || (i==1u && !(p->lfo_control&0x80u) && (p->lfo_control&3u))) continue;
        unsigned vol=31u-(c->control&31u);
        unsigned al=vol+15u-(c->balance>>4)+15u-(p->balance>>4);
        unsigned ar=vol+15u-(c->balance&15u)+15u-(p->balance&15u);
        int sample=sample_channel(c);
        if (al<40u) l+=sample*attenuation[al];
        if (ar<40u) r+=sample*attenuation[ar];
    }
    *left=(int16_t)(l*(32767.0/96.0));
    *right=(int16_t)(r*(32767.0/96.0));
}
