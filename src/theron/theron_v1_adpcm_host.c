#include "theron_v1_adpcm_host.h"
#include <limits.h>
#include <string.h>

bool theron_v1_adpcm_host_begin(TheronV1AdpcmHost *h,Theron_V1_AdpcmDevice *d,
    uint32_t rate)
{
    if(!h || !d || !rate) return false;
    Theron_V1_AdpcmStatus status=theron_v1_adpcm_status(d);
    if(!status.busy || status.rate>14u) return false;
    *h=(TheronV1AdpcmHost){.device=d,.host_rate=rate,.rate=status.rate,.active=true};
    return true;
}
void theron_v1_adpcm_host_reset(TheronV1AdpcmHost *h)
{ if(h) *h=(TheronV1AdpcmHost){0}; }

static int16_t add_sample(int16_t input,int16_t sample)
{
    /* The decoder returns signed 12-bit values. Scale to host S16. */
    int32_t n=(int32_t)input+(int32_t)sample*16;
    return (int16_t)(n>INT16_MAX?INT16_MAX:n<INT16_MIN?INT16_MIN:n);
}
size_t theron_v1_adpcm_host_mix(TheronV1AdpcmHost *h,int16_t *out,size_t frames)
{
    if(!h || !h->active || !h->device || !h->host_rate || h->rate>14u || !out ||
       frames>SIZE_MAX/2u) return 0;
    Theron_V1_AdpcmStatus status=theron_v1_adpcm_status(h->device);
    if(status.rate!=h->rate) { h->active=false; return 0; }
    uint64_t denominator=(uint64_t)h->host_rate*(16u-h->rate);
    size_t n=0;
    for(;n<frames;++n) {
        if(!h->primed) {
            if(!theron_v1_adpcm_clock(h->device,&h->sample)) { h->active=false; break; }
            h->primed=true;
        }
        while(h->phase>=denominator) {
            h->phase-=denominator;
            if(!theron_v1_adpcm_clock(h->device,&h->sample)) {
                h->active=false; return n;
            }
        }
        out[2u*n]=add_sample(out[2u*n],h->sample);
        out[2u*n+1u]=add_sample(out[2u*n+1u],h->sample);
        h->phase+=32000u;
    }
    return n;
}
bool theron_v1_adpcm_host_queue(TheronV1AdpcmHost *h,SDL_AudioStream *stream,
    size_t frames,size_t *consumed)
{
    if(consumed) *consumed=0;
    if(!h || !stream || !consumed || !h->host_rate ||
       h->host_rate>INT_MAX || frames>THERON_ADPCM_HOST_QUEUE_FRAMES) return false;
    SDL_AudioSpec spec;
    if(!SDL_GetAudioStreamFormat(stream,&spec,NULL) || spec.format!=SDL_AUDIO_S16 ||
       spec.channels!=2 || spec.freq!=(int)h->host_rate) return false;
    int16_t pcm[THERON_ADPCM_HOST_QUEUE_FRAMES*2u]={0};
    size_t n=theron_v1_adpcm_host_mix(h,pcm,frames);
    *consumed=n;
    return !n || SDL_PutAudioStreamData(stream,pcm,(int)(n*2u*sizeof *pcm));
}
