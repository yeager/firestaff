#include "theron_v1_stage2_dispatch.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; bool available; } Bank;
static bool read_bank(void *ctx,uint8_t bank,const uint8_t **bytes,size_t *size)
{
    Bank *b=ctx;
    if (bank!=0x80 || !b->available) return false;
    *bytes=b->bytes; *size=sizeof b->bytes; return true;
}
static uint64_t fnv(const uint8_t *p,size_t n)
{
    uint64_t h=UINT64_C(0xcbf29ce484222325);
    while (n--) h=(h^*p++)*UINT64_C(0x100000001b3);
    return h;
}

static void loop_test(Bank *bank)
{
    uint8_t ram[8192]={0}, mpr[8]={0};
    mpr[1]=0xf8; mpr[2]=0x80;
    ram[0x1c]=0; ram[0x1d]=0x21; ram[0x227]=0x1f;
    /* Controlled live stream with two verified ID $0B handlers. */
    ram[0x100]=0x0b; ram[0x101]=0x0a; ram[0x102]=0xfe;
    ram[0x103]=0x0b; ram[0x104]=0x0b; ram[0x105]=0x11;
    ram[0x106]=0;
    TheronV1Stage2PadRead pads[5];
    for (unsigned i=0;i<5;i++) pads[i]=(TheronV1Stage2PadRead){15,15};
    TheronV1Stage2Step step={0};
    assert(theron_v1_stage2_loop_step(mpr,ram,sizeof ram,false,pads,
           read_bank,bank,&step)==THERON_STAGE2_STEP_ID0B);
    assert(step.next_pc==0x40cc && mpr[3]==0x81 && ram[0x78a]==0xfe &&
           ram[0x1c]==3 && ram[0x1d]==0x21);
    pads[0].second=14;
    assert(theron_v1_stage2_loop_step(mpr,ram,sizeof ram,false,pads,
           read_bank,bank,&step)==THERON_STAGE2_STEP_ID0B);
    assert(ram[0x78b]==0x11 && ram[0x1c]==6 && ram[0x22d]==1);
    assert(theron_v1_stage2_loop_step(mpr,ram,sizeof ram,false,pads,
           read_bank,bank,&step)==THERON_STAGE2_STEP_OTHER);
    assert(step.next_pc==0x41c5 && ram[0x1c]==6 && ram[0x22d]==0);
    /* Poll completes before a missing code-bank view blocks dispatch. */
    ram[0x1c]=0; bank->available=false; pads[0].second=15;
    assert(theron_v1_stage2_loop_step(mpr,ram,sizeof ram,false,pads,
           read_bank,bank,&step)==THERON_STAGE2_STEP_DISPATCH_BLOCKED);
    assert(step.next_pc==0x40dc && step.gate.gate_executed &&
           ram[0x228]==0 && ram[0x1c]==0);
    bank->available=true;
    TheronV1Stage2Handler handler;
    assert(theron_v1_stage2_dispatch_id0b(&step.gate,mpr,ram,sizeof ram,false,
           read_bank,bank,&handler)==THERON_STAGE2_HANDLER_ID0B);
    /* Callback stops before dispatch, preserving the cursor. */
    ram[0x1c]=0; ram[0x228]=8; ram[0x284]=0x67; ram[0x285]=0x45;
    pads[0].second=3;
    assert(theron_v1_stage2_loop_step(mpr,ram,sizeof ram,false,pads,
           read_bank,bank,&step)==THERON_STAGE2_STEP_CALLBACK);
    assert(step.next_pc==0x4567 && !step.gate.gate_executed && ram[0x1c]==0);
}

static void test(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)len); assert(p);
    assert(fread(p,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(p,(size_t)len,md5));
    Bank b={{0},true};
    size_t sector=(jp?THERON_TRACK02_IPL_JP_INDEX01_RAW_SECTOR:
                      THERON_TRACK02_IPL_US_INDEX01_RAW_SECTOR)+
                  THERON_TRACK02_IPL_STAGE2_RECORD;
    assert(scene_media_copy_user(p,(size_t)len,md5,sector*2048u,b.bytes,2048));
    free(p);
    assert(fnv(b.bytes+0xdc,8)==UINT64_C(0x820a12ee9c7b1d3b));
    assert(fnv(b.bytes+0x10d,0xb8)==UINT64_C(0xc914d0846b43c530));
    loop_test(&b);
    static const uint8_t id0b[]={0x20,0xf8,0x41,0xb1,0x1c,0x9d,0x80,
                                 0x27,0x80,0x1a};
    static const uint8_t tail[]={0x4c,0xf9,0x40};
    assert(!memcmp(b.bytes+0x259,id0b,sizeof id0b));
    assert(!memcmp(b.bytes+0x27d,tail,sizeof tail));

    uint8_t ram[8192]={0}, mpr[8]={0}, mpr3=0;
    mpr[1]=0xf8; mpr[2]=0x80;
    ram[0x1c]=0; ram[0x1d]=0x21; ram[0x100]=0x0b;
    ram[0x227]=0x1f;
    TheronV1Stage2PadRead pads[5];
    for (unsigned i=0;i<5;i++) pads[i]=(TheronV1Stage2PadRead){15,15};
    TheronV1Stage2PollGate gate;
    assert(theron_v1_stage2_poll_gate(ram,sizeof ram,&mpr3,false,pads,&gate)
           ==THERON_STAGE2_POLL_RETURN);
    mpr[3]=mpr3;
    TheronV1Stage2Dispatch result={0};
    assert(theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    assert(result.target==0x4259 && result.opcode==0x0b && result.a==0x16 &&
           result.x==0x16 && result.y==0 && !result.carry && !result.zero &&
           !result.negative);
    /* Source ID $0B executes its indexed store and +3 cursor tail. */
    ram[0x101]=0x0a; ram[0x102]=0xfe;
    TheronV1Stage2Handler handler={0};
    assert(theron_v1_stage2_dispatch_id0b(&gate,mpr,ram,sizeof ram,false,
             read_bank,&b,&handler)==THERON_STAGE2_HANDLER_ID0B);
    assert(handler.dispatch.target==0x4259 && handler.advance.next_pc==0x40cc &&
           handler.advance.cursor==0x2103 && ram[0x78a]==0xfe &&
           ram[0x1c]==3 && ram[0x1d]==0x21);
    ram[0x1c]=0; ram[0x1d]=0x21;
    assert(theron_v1_stage2_dispatch_id0b(&gate,mpr,ram,sizeof ram,true,
             read_bank,&b,&handler)==THERON_STAGE2_HANDLER_INVALID);
    assert(ram[0x1c]==0 && ram[0x1d]==0x21);
    uint8_t saved=b.bytes[0x123]; b.bytes[0x123]^=1;
    assert(theron_v1_stage2_dispatch_id0b(&gate,mpr,ram,sizeof ram,false,
             read_bank,&b,&handler)==THERON_STAGE2_HANDLER_INVALID);
    b.bytes[0x123]=saved;
    /* A higher table entry sets N after ASL/TAX. */
    ram[0x100]=0x4f;
    assert(theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    assert(result.a==0x9e && result.negative);
    assert(theron_v1_stage2_dispatch_id0b(&gate,mpr,ram,sizeof ram,false,
             read_bank,&b,&handler)==THERON_STAGE2_HANDLER_OTHER);
    assert(handler.dispatch.opcode==0x4f && ram[0x1c]==0);

    ram[0x100]=0;
    assert(theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    assert(result.target==0x41c5 && result.zero);
    ram[0x100]=0x5b;
    assert(theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    assert(result.target==(uint16_t)(b.bytes[0x1c3]|(b.bytes[0x1c4]<<8)));
    uint16_t old=result.target;
    ram[0x100]=0x5c;
    assert(!theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    ram[0x100]=0x0b; b.available=false;
    assert(!theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    b.available=true; gate.gate_executed=false;
    assert(!theron_v1_stage2_dispatch(&gate,mpr,ram,sizeof ram,read_bank,&b,&result));
    assert(result.target==old);
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_US_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *hashes[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
                         THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    bool ran=false;
    for (unsigned i=0;i<4;i++) if (paths[i] && *paths[i]) {
        test(paths[i],hashes[i],i<2); ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated stage-two dispatch and poll-gate continuation");
    return 0;
}
