#include "theron_v1_bitmap_chain.h"
#include "theron_v1_bitmap_upload_transaction.h"

#include <assert.h>
#include <string.h>

/* The chain stops at $B948; the iterator transaction is tested separately. */
bool theron_v1_bitmap_upload_transaction(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal)
{
    (void)device; (void)bus; (void)decimal; assert(0); return false;
}
static uint8_t mem[65536], before[65536];
static uint8_t read_byte(void *context, uint16_t a)
{
    (void)context; return mem[a];
}
static void write_byte(void *context, uint16_t a, uint8_t v)
{
    (void)context; mem[a]=v;
}
static TheronV1BitmapBlockBus bus={NULL,read_byte,write_byte,NULL};
static unsigned word(unsigned a) { return mem[a]|((unsigned)mem[a+1]<<8u); }

static void check(bool us, unsigned width, unsigned height, uint16_t ret)
{
    for(unsigned i=0;i<sizeof mem;++i) mem[i]=(uint8_t)(i*13u+(i>>8u));
    mem[0x2001]=0x34; mem[0x2002]=0x12; mem[0x2007]=3;
    unsigned table=us ? 0x4848 : 0x4842;
    mem[table+24]=0x0c; mem[table+26]=0x10; mem[table+27]=0x52;
    const uint8_t record[]={5,9,17,(uint8_t)width,(uint8_t)height};
    for(unsigned i=0;i<5;++i) mem[(uint16_t)(ret+1u+i)]=record[i];
    memcpy(before,mem,sizeof mem);
    TheronV1BitmapChain chain={0};
    assert(theron_v1_bitmap_chain_start(&bus,ret,us,false,&chain));
    assert(chain.pending && chain.has_tiles==(width!=0 && height!=0));
    assert(chain.saved_pointer==0x1234 && word(0x2001)==ret);
    assert(word(0x2003)==(us ? 0xb9ad : 0xb92a));
    assert(mem[0x20b7]==5 && mem[0x20bb]==(chain.has_tiles ? 1 : 9));
    assert(mem[0x20ba]==(chain.has_tiles ? 1 : 17));
    if(chain.has_tiles) {
        assert(word(0x20b2)==0xc0);
        unsigned dest=(0x5210u+2u*0xc0u+16u)&65535u;
        assert(word(0x20aa)==dest && word(0x20b4)==dest);
        assert(mem[0x20b1]==1 && mem[0x20ad]==width && !mem[0x20a7]);
    }
    uint16_t pc=0; uint8_t a=0;
    assert(theron_v1_bitmap_chain_finish(&bus,&chain,&pc,&a));
    assert(!chain.pending && pc==(uint16_t)(ret+6u) && a==6);
    assert(word(0x2001)==0x1234 && word(0x2003)==(uint16_t)(ret+6u));
    assert(!memcmp(mem+0x20a7,before+0x20a7,21));
    assert(!theron_v1_bitmap_chain_finish(&bus,&chain,&pc,&a));
}

int main(void)
{
    for(unsigned us=0;us<2;++us) {
        check(us!=0,0,9,0xc100);
        check(us!=0,9,0,0xc1fa);
        check(us!=0,16,24,0xc1fb);
        check(us!=0,1,1,0xc1ff);
    }
    memcpy(before,mem,sizeof mem);
    TheronV1BitmapChain chain={0};
    assert(!theron_v1_bitmap_chain_start(&bus,0x8000,false,true,&chain));
    assert(!memcmp(before,mem,sizeof mem) && !chain.pending);
    assert(!theron_v1_bitmap_chain_start(NULL,0,false,false,&chain));
    uint16_t pc=0; uint8_t a=0;
    assert(!theron_v1_bitmap_chain_finish(&bus,&chain,&pc,&a));
    assert(!memcmp(before,mem,sizeof mem));
    return 0;
}
