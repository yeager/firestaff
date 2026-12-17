#include "theron_v1_syscard_ad_play.h"
#include "theron_v1_syscard_audio_source.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Track 02 mode 1 data are sector payloads, not contiguous raw bytes. */
static int payload(FILE *f, size_t pos, uint8_t *out, size_t size)
{
    for (size_t i = 0; i < size; ++i, ++pos) {
        size_t raw = pos / 2048u * 2352u + 16u + pos % 2048u;
        if (fseek(f, (long)raw, SEEK_SET) || fread(out+i, 1, 1, f) != 1)
            return 0;
    }
    return 1;
}

static void test_modes(void)
{
    uint8_t z[8] = {0x34,0x12,0x78,0x56,0,0,0x80,14};
    Theron_V1_SyscardAdPlayRequest r;
    assert(theron_v1_syscard_ad_play_request(THERON_V1_AUDIO_AD_PLAY,z,&r));
    assert(r.start==0x5678 && r.length==0x1234 && r.rate==14 &&
        r.repeat && !r.reuse_parameters);
    z[6]=0x81; z[7]=0xff;
    assert(theron_v1_syscard_ad_play_request(THERON_V1_AUDIO_AD_PLAY,z,&r));
    assert(r.reuse_parameters && r.repeat && !r.start && !r.length && !r.rate);
    r.start=0x1234; z[6]=0; z[7]=15;
    assert(!theron_v1_syscard_ad_play_request(THERON_V1_AUDIO_AD_PLAY,z,&r));
    assert(r.start==0x1234);
    z[7]=0; z[6]=2;
    assert(!theron_v1_syscard_ad_play_request(THERON_V1_AUDIO_AD_PLAY,z,&r));
    assert(!theron_v1_syscard_ad_play_request(THERON_V1_AUDIO_AD_STOP,z,&r));
}

static int test_track(const char *path, int jp, const char *md5)
{
    if (!path || !*path) return 77;
    FILE *f=fopen(path,"rb");
    if (!f) return 1;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 1; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 1; }
    uint8_t *track=malloc((size_t)n);
    if (!track) { fclose(f); return 1; }
    int ok=fread(track,1,(size_t)n,f)==(size_t)n &&
        theron_v1_track02_raw_bytes_match_md5(track,(size_t)n,md5);
    free(track);
    if (!ok) { fclose(f); return 1; }
    uint8_t code[3], b[5];
    size_t base=(jp?0x81800u:0x82000u)+3u*8192u;
    size_t jump=base+((jp?0xd1bbu:0xd1c9u)&8191u);
    ok=payload(f,jump,code,3) && code[0]==0x4c && code[1]==0x3c && code[2]==0xe0;
    /* Index zero is a source table entry, not a claim of live selection.
     * $D18B/$D199 stores bytes 0..4 to $FA,$FB,$F8,$F9,$FF and clears $FE. */
    ok=ok && payload(f,base+(jp?0x102fu:0x103du),b,5);
    fclose(f);
    if (!ok) return 1;
    uint8_t z[8]={b[2],b[3],b[0],b[1],0,0,0,b[4]};
    Theron_V1_SyscardAdPlayRequest r;
    if (!theron_v1_syscard_ad_play_request(THERON_V1_AUDIO_AD_PLAY,z,&r))
        return 1;
    return !(r.start==((unsigned)b[0]|((unsigned)b[1]<<8)) &&
        r.length==((unsigned)b[2]|((unsigned)b[3]<<8)) &&
        r.rate==b[4] && !r.repeat && !r.reuse_parameters);
}

int main(void)
{
    test_modes();
    int jp=test_track(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),1,
        THERON_TRACK02_MD5_JP_BIN);
    int us=test_track(getenv("FIRESTAFF_THERON_TRACK02_RAW"),0,
        THERON_TRACK02_MD5_US_BIN);
    if (jp==1 || us==1) return 1;
    if (jp==77 && us==77) return 77;
    puts("AD_PLAY request decoding and authenticated table entry verified");
    return 0;
}
