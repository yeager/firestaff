#include "theron_v1_scene_direction_zero.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Independent arithmetic projection of the source's little-endian ADCs.
 * The sign-extension byte is loaded after the first ADC, so its carry is
 * propagated through the Y low-byte update into the flags update. */
static TheronV1SceneDirectionZeroRoute reference(
    const TheronV1SceneDirectionZeroSource *src,TheronV1SceneDirectionZeroState *s)
{
    s->last_2911=80;
    unsigned row=src->rows[s->input_28b8/16];
    if (row>=128) {
        s->step_2921=0; s->last_dirs_2912=0; s->phase_2920=0;
        return THERON_DIRECTION_ZERO_RETURN;
    }
    unsigned offset=((row+s->phase_2920)*2)&255;
    unsigned t=s->tmp_291e+src->table[offset];
    s->tmp_291e=t&255;
    unsigned y=s->y_2e3a+src->table[offset+1]+(t>=256);
    s->y_2e3a=y&255;
    s->flags_2eba=(s->flags_2eba+(src->table[offset+1]>=128)+(y>=256))&1;
    unsigned x=s->tmp_291f+src->table[offset+64]+
        ((unsigned)s->x_2e7a<<8)+((unsigned)src->table[offset+65]<<8)+
        ((unsigned)s->x_hi_2e7b<<16);
    s->tmp_291f=x&255;
    s->x_2e7a=(x>>8)&255;
    s->x_hi_2e7b=(x>>16)&255;
    s->step_2921=(uint8_t)(s->step_2921+1);
    if (s->step_2921>=7) {
        s->step_2921=0;
        unsigned p=(s->phase_2920+8)&255;
        if (p<32) s->phase_2920=p;
    }
    return THERON_DIRECTION_ZERO_CALL_D5C1;
}

static int run(const char *kind,const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long n=ftell(f);
    assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)n);
    assert(track && fread(track,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    TheronV1SceneDirectionZeroSource src;
    assert(theron_v1_scene_direction_zero_read(track,(size_t)n,md5,&src));
    assert(!theron_v1_scene_direction_zero_read(track,(size_t)n-1,md5,&src));
    free(track);
    unsigned seed=1234567;
    static const uint8_t phases[]={0,8,16,24,255};
    for (unsigned dir=0;dir<16;dir++) for (unsigned ph=0;ph<5;ph++)
    for (unsigned step=0;step<256;step++) for (unsigned sample=0;sample<4;sample++) {
        uint8_t r[8];
        for (unsigned i=0;i<8;i++) { seed=seed*1664525u+1013904223u; r[i]=seed>>24; }
        TheronV1SceneDirectionZeroState a={
            .input_28b8=(uint8_t)(dir*16+(r[0]&15)),.last_2911=r[1],
            .last_dirs_2912=r[2],.phase_2920=phases[ph],.step_2921=step,
            .partial_2927=r[3],.tmp_291e=r[4],.tmp_291f=r[5],
            .x_2e7a=r[6],.x_hi_2e7b=r[7],.y_2e3a=(uint8_t)(r[0]+r[3]),
            .flags_2eba=r[1]};
        TheronV1SceneDirectionZeroState b=a,old=a;
        assert(theron_v1_scene_direction_zero_begin(&src,&a,true)==THERON_DIRECTION_ZERO_INVALID);
        assert(!memcmp(&a,&old,sizeof a));
        TheronV1SceneDirectionZeroRoute expected=reference(&src,&b);
        assert(theron_v1_scene_direction_zero_begin(&src,&a,false)==expected);
        assert(!memcmp(&a,&b,sizeof a));
    }
    printf("PASS: %s mode-zero direction source\n",kind);
    return 0;
}
int main(void)
{
    static const struct { const char *env,*md5,*kind; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,"JP BIN"},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,"JP ISO"},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,"US BIN"},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,"US ISO"}
    };
    bool ran=false;
    for (unsigned i=0;i<4;i++) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        int ret=run(variants[i].kind,path,variants[i].md5);
        if (ret) return ret;
        ran=true;
    }
    return ran?0:77;
}
