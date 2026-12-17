#include "theron_v1_stage2_poll.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t fnv(const uint8_t *p,size_t n)
{
    uint64_t h=UINT64_C(0xcbf29ce484222325);
    while (n--) h=(h^*p++)*UINT64_C(0x100000001b3);
    return h;
}

static uint8_t *load(const char *path,size_t *size,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(p,(size_t)n,md5));
    *size=(size_t)n; return p;
}

static void card(const char *path)
{
    size_t n; uint8_t *p=load(path,&n,"ff1a674273fe3540ccef576376407d1d");
    assert(n==262656 && p[512+0x1ff5]==0x80);
    assert(fnv(p+512+0x63,3)==UINT64_C(0x28190619bb318d05));
    assert(fnv(p+512+0x49a,0x6a)==UINT64_C(0x3afb1148b1476630));
    assert(fnv(p+512+0x504,5)==UINT64_C(0x3a8d90bf67d0f4a2));
    free(p);
}

static void game(const char *path,const char *md5,bool jp)
{
    size_t n; uint8_t *p=load(path,&n,md5), bytes[8];
    size_t sector=(jp?THERON_TRACK02_IPL_JP_INDEX01_RAW_SECTOR:
                      THERON_TRACK02_IPL_US_INDEX01_RAW_SECTOR)+
                  THERON_TRACK02_IPL_STAGE2_RECORD;
    static const uint8_t expected[]={0x18,0xad,0xf5,0xff,0x69,0x01,0x53,0x08};
    assert(scene_media_copy_user(p,n,md5,sector*2048u+0xaf7u,bytes,sizeof bytes));
    assert(!memcmp(bytes,expected,sizeof bytes));
    static const uint8_t call_site[]={0x20,0xf7,0x4a,0x20,0x63,0xe0};
    uint8_t calls[sizeof call_site];
    assert(scene_media_copy_user(p,n,md5,sector*2048u+0xccu,calls,sizeof calls));
    assert(!memcmp(calls,call_site,sizeof calls));
    static const uint8_t gate[]={0xad,0x28,0x22,0x29,0x0c,0xf0,0x03,
                                 0xea,0xea,0xea,0xc2};
    uint8_t gate_code[sizeof gate];
    assert(scene_media_copy_user(p,n,md5,sector*2048u+0xd2u,
                                 gate_code,sizeof gate_code));
    assert(!memcmp(gate_code,gate,sizeof gate_code));
    free(p);
}

static void exercise(void)
{
    uint8_t ram[8192]={0}, mpr3=0x42;
    TheronV1Stage2PadRead samples[5];
    for (unsigned i=0;i<5;i++) samples[i]=(TheronV1Stage2PadRead){15,15};
    TheronV1Stage2Poll out={0};
    ram[0x227]=0x1f;
    samples[0].second=14; /* held I */
    assert(theron_v1_stage2_syscard3_poll(ram,sizeof ram,&mpr3,false,samples,&out)
           ==THERON_STAGE2_POLL_RETURN);
    assert(mpr3==0x81 && out.next_pc==0x40d2 && out.y==5 &&
           ram[0x228]==1 && ram[0x22d]==1 && ram[0x232]==0);
    assert(theron_v1_stage2_syscard3_poll(ram,sizeof ram,&mpr3,false,samples,&out)
           ==THERON_STAGE2_POLL_RETURN);
    assert(ram[0x228]==1 && ram[0x22d]==0 && ram[0x232]==1);
    /* Exact callback condition: current $0C, rising $04. */
    ram[0x229]=8; ram[0x284]=0x67; ram[0x285]=0x45;
    samples[1].second=3;
    assert(theron_v1_stage2_syscard3_poll(ram,sizeof ram,&mpr3,false,samples,&out)
           ==THERON_STAGE2_POLL_CALLBACK);
    assert(out.next_pc==0x4567 && out.y==1 && out.a==0x80 && ram[0xe7]==0x80);
    /* The same chord is ignored when the slot is masked. */
    ram[0x229]=8; ram[0x227]=1;
    assert(theron_v1_stage2_syscard3_poll(ram,sizeof ram,&mpr3,false,samples,&out)
           ==THERON_STAGE2_POLL_RETURN);
    TheronV1Stage2PollGate gate={0};
    assert(theron_v1_stage2_poll_gate(ram,sizeof ram,&mpr3,false,samples,&gate)
           ==THERON_STAGE2_POLL_RETURN);
    assert(gate.gate_executed && gate.zero && gate.branch_taken &&
           gate.next_pc==0x40dc && gate.a==0);
    /* Held direction bits take the NOP path and converge at $40DC. */
    samples[0].second=3; /* current $0C, rising $0C */
    assert(theron_v1_stage2_poll_gate(ram,sizeof ram,&mpr3,false,samples,&gate)
           ==THERON_STAGE2_POLL_RETURN);
    assert(gate.gate_executed && !gate.zero && !gate.branch_taken &&
           gate.next_pc==0x40dc && gate.a==0x0c);
    ram[0x228]=8; ram[0x227]=1;
    assert(theron_v1_stage2_poll_gate(ram,sizeof ram,&mpr3,false,samples,&gate)
           ==THERON_STAGE2_POLL_CALLBACK);
    assert(!gate.gate_executed && gate.next_pc==0x4567 && gate.a==0x80);
    uint8_t before[8192]; memcpy(before,ram,sizeof ram); mpr3=0x42;
    assert(theron_v1_stage2_syscard3_poll(ram,sizeof ram,&mpr3,true,samples,&out)
           ==THERON_STAGE2_POLL_INVALID);
    assert(mpr3==0x42 && !memcmp(before,ram,sizeof ram));
}

int main(void)
{
    const char *bios=getenv("FIRESTAFF_THERON_TEST_SYSCARD_PATH");
    if (!bios || !*bios) return 77;
    card(bios);
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_US_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *hashes[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
                         THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    for (unsigned i=0;i<4;i++) if (paths[i] && *paths[i])
        game(paths[i],hashes[i],i<2);
    exercise();
    puts("PASS: authenticated System Card 3 poll and stage-two mapping");
    return 0;
}
