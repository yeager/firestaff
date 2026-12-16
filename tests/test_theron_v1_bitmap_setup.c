#include "theron_v1_bitmap_setup.h"
#include "theron_v1_bitmap_mapped_bus.h"

#include <assert.h>
#include <string.h>

static uint8_t mem[65536], saved[65536];
static unsigned writes;
static uint16_t log_address[16];
static uint8_t log_value[16];
static bool log_enabled;

static uint8_t read_byte(void *context, uint16_t address)
{
    (void)context; return mem[address];
}
static void write_byte(void *context, uint16_t address, uint8_t value)
{
    (void)context;
    if(log_enabled) {
        assert(writes<16);
        log_address[writes]=address; log_value[writes++]=value;
    }
    mem[address]=value;
}
static TheronV1BitmapBlockBus bus={NULL,read_byte,write_byte,NULL};

static unsigned word(unsigned a)
{
    return mem[a]|((unsigned)mem[a+1]<<8u);
}

static void check(unsigned mode, unsigned ba, unsigned bb, bool us)
{
    unsigned index=(mode*8u)&255u, table=us ? 0x4848u : 0x4842u;
    memset(mem,0,sizeof mem);
    for(unsigned i=0;i<512;++i) mem[table+i]=(uint8_t)(i*37u+(i>>3u)+0xf9u);
    mem[0x2007]=(uint8_t)mode; mem[0x20ba]=(uint8_t)ba; mem[0x20bb]=(uint8_t)bb;
    unsigned delta=(unsigned)mem[table+index]<<4u;
    unsigned origin=word(table+index+2u);
    unsigned final=(origin+(ba>>3u)*delta+(bb>>3u)*16u)&65535u;
    assert(theron_v1_bitmap_setup(&bus,us,false));
    assert(mem[0x20b6]==index && word(0x20b2)==delta);
    assert(word(0x20aa)==final && word(0x20b4)==final);
    assert(mem[0x20ba]==(ba&7u) && mem[0x20bb]==(bb&7u));
}

static uint8_t physical[256][8192];
static uint8_t pread_byte(void *context, uint8_t bank, uint16_t offset)
{
    (void)context; return physical[bank][offset];
}
static void pwrite_byte(void *context, uint8_t bank, uint16_t offset, uint8_t value)
{
    (void)context; physical[bank][offset]=value;
}

int main(void)
{
    static const unsigned edge[]={0,1,7,8,9,15,16,63,64,127,128,247,248,255};
    for(unsigned us=0;us<2;++us)
      for(unsigned mode=0;mode<256;++mode)
        for(unsigned a=0;a<sizeof edge/sizeof edge[0];++a)
          for(unsigned b=0;b<sizeof edge/sizeof edge[0];++b)
            check(mode,edge[a],edge[b],us!=0);

    memset(mem,0,sizeof mem); mem[0x4842]=0xf9;
    writes=0; log_enabled=true;
    assert(theron_v1_bitmap_setup_parameters(&bus,false,false));
    log_enabled=false;
    assert(writes==7);
    assert(log_address[0]==0x20b6 && log_value[0]==0);
    static const uint8_t high[]={0,1,3,7,15};
    for(unsigned i=0;i<5;++i)
      assert(log_address[i+1]==0x20b3 && log_value[i+1]==high[i]);
    assert(log_address[6]==0x20b2 && log_value[6]==0x90);
    /* Standalone $B8DF accepts the live delta and a nonaligned $B6. */
    memset(mem,0,sizeof mem); mem[0x20b6]=1; mem[0x20b2]=0x21;
    mem[0x20b3]=0x01; mem[0x20ba]=0x18; mem[0x20bb]=0x11;
    mem[0x4845]=0xfe; mem[0x4846]=0xff;
    assert(theron_v1_bitmap_setup_destination(&bus,false,false));
    assert(word(0x20aa)==((0xfffeu+3u*0x121u+32u)&65535u));
    assert(word(0x20aa)==word(0x20b4) && !mem[0x20ba] && mem[0x20bb]==1);

    memcpy(saved,mem,sizeof mem);
    assert(!theron_v1_bitmap_setup(&bus,false,true));
    assert(!memcmp(saved,mem,sizeof mem));
    assert(!theron_v1_bitmap_setup(NULL,false,false));

    uint8_t mpr[8]={0xff,0xf8,0x68,0x74,0x73,0x70,0x6b,0};
    TheronV1BitmapMappedBus mapped; TheronV1BitmapBlockBus live;
    assert(theron_v1_bitmap_mapped_bus(&mapped,mpr,NULL,pread_byte,pwrite_byte,&live));
    physical[0xf8][7]=1; physical[0xf8][0xba]=8; physical[0xf8][0xbb]=9;
    physical[0x68][0x84a]=3; physical[0x68][0x84c]=0x40; physical[0x68][0x84d]=0x52;
    assert(theron_v1_bitmap_setup(&live,false,false));
    assert(physical[0xf8][0xb6]==8 && physical[0xf8][0xb2]==0x30);
    assert(physical[0xf8][0xaa]==0x80 && physical[0xf8][0xab]==0x52);
    mpr[2]=0x69; physical[0x69][0x84a]=7; physical[0x69][0x84c]=1;
    physical[0x69][0x84d]=0x60; physical[0xf8][0xba]=8; physical[0xf8][0xbb]=0;
    assert(theron_v1_bitmap_setup(&live,false,false));
    assert(physical[0xf8][0xb2]==0x70 && physical[0xf8][0xaa]==0x71 &&
           physical[0xf8][0xab]==0x60);
    return 0;
}
