#include "theron_v1_adpcm_host.h"
#include "theron_v1_adpcm_media.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static Theron_V1_AdpcmDevice a,b,reference;
static int16_t one[1024],chunks[1024];
static int16_t sum(int16_t input,int16_t sample)
{
    int n=input+sample*16;
    return (int16_t)(n>INT16_MAX?INT16_MAX:n<INT16_MIN?INT16_MIN:n);
}
static void play(Theron_V1_AdpcmMedia *media,Theron_V1_AdpcmDevice *d,
    uint32_t lba,uint8_t rate)
{
    theron_v1_adpcm_init(d);
    assert(theron_v1_adpcm_media_load(media,d,lba,32,0,8));
    Theron_V1_SyscardAdPlayRequest r={.length=8,.rate=rate};
    assert(theron_v1_adpcm_play(d,&r)==THERON_V1_ADPCM_OK);
}
static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    Theron_V1_AdpcmMedia *media=theron_v1_adpcm_media_open(raw,(size_t)len,md5);
    free(raw); assert(media);
    uint32_t lba=(jp?3590u:3234u)+1626u;
    for(unsigned rate=0;rate<=14;rate+=14) {
        play(media,&a,lba,(uint8_t)rate); play(media,&b,lba,(uint8_t)rate);
        play(media,&reference,lba,(uint8_t)rate);
        TheronV1AdpcmHost x={0},y={0};
        assert(theron_v1_adpcm_host_begin(&x,&a,48000));
        assert(theron_v1_adpcm_host_begin(&y,&b,48000));
        size_t expected=rate?48u:384u, hold=rate?3u:24u;
        for(size_t i=0;i<512;++i) {
            one[2*i]=chunks[2*i]=32000;
            one[2*i+1]=chunks[2*i+1]=-32000;
        }
        assert(theron_v1_adpcm_host_mix(&x,one,512)==expected);
        size_t pos=0;
        const size_t sizes[]={1,7,11,33,127,333};
        for(unsigned i=0;i<sizeof sizes/sizeof *sizes;++i) {
            size_t count=sizes[i]; if(count>512-pos) count=512-pos;
            size_t n=theron_v1_adpcm_host_mix(&y,chunks+2*pos,count);
            pos+=n;
            if(n<count) break;
        }
        assert(pos==expected && !memcmp(one,chunks,sizeof one));
        int16_t sample=0;
        for(size_t i=0;i<expected;++i) {
            if(i%hold==0) assert(theron_v1_adpcm_clock(&reference,&sample));
            assert(one[2*i]==sum(32000,sample) && one[2*i+1]==sum(-32000,sample));
        }
        assert(!theron_v1_adpcm_clock(&reference,&sample));
        assert(!theron_v1_adpcm_host_mix(&x,one,1));
        theron_v1_adpcm_host_reset(&x);
        assert(!theron_v1_adpcm_host_mix(&x,one,1));
    }
    play(media,&a,lba,14);
    TheronV1AdpcmHost host={0}; assert(theron_v1_adpcm_host_begin(&host,&a,48000));
    SDL_AudioSpec spec={.format=SDL_AUDIO_S16,.channels=2,.freq=48000};
    SDL_AudioStream *stream=SDL_CreateAudioStream(&spec,&spec); assert(stream);
    size_t consumed=99;
    assert(!theron_v1_adpcm_host_queue(&host,stream,257,&consumed) && !consumed);
    assert(theron_v1_adpcm_host_queue(&host,stream,16,&consumed) && consumed==16);
    assert(SDL_GetAudioStreamQueued(stream)==64);
    SDL_DestroyAudioStream(stream);
    theron_v1_adpcm_stop(&a); theron_v1_adpcm_host_reset(&host);
    assert(!theron_v1_adpcm_host_begin(&host,&a,48000));
    theron_v1_adpcm_media_close(media);
}
int main(void)
{
    const struct {const char *env,*md5; bool jp;} cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for(unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if(path) {check(path,cases[i].md5,cases[i].jp); ran=true;}
    }
    if(!ran) return 77;
    puts("PASS: authenticated ADPCM host mixing and SDL queue");
    return 0;
}
