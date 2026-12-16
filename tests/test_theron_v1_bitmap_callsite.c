#include "theron_v1_bitmap_callsite.h"

#include <assert.h>
#include <string.h>

static uint8_t physical[256][8192];
static Theron_V1_VdcDevice device;
static unsigned commits;
static uint8_t read_byte(void *context, uint8_t bank, uint16_t offset)
{
    (void)context; assert(offset<8192); return physical[bank][offset];
}
static void write_byte(void *context, uint8_t bank, uint16_t offset, uint8_t value)
{
    (void)context; assert(offset<8192); physical[bank][offset]=value;
}
static void commit(void *context, uint16_t address, uint16_t word)
{
    (void)context; (void)word; assert(address<0x8000); ++commits;
}

int main(void)
{
    static const uint16_t returns[2][5]={
      {0xc800,0xc871,0xda3a,0xda42,0xdac7},
      {0xc80e,0xc87f,0xdb83,0xdb8b,0xdada}};
    static const uint8_t banks[]={0x6b,0x6b,0x6d,0x6d,0x6a};
    static const uint8_t records[5][5]={
      {0,0,0,0x60,0x28},{0,0x0a,0x16,0x45,9},{0,0,0,0xa0,0x10},
      {0,0xa0,0,0xa0,0x10},{2,0,0,0x2b,7}};
    static const uint8_t modes[]={8,8,11,11,11};
    static const unsigned tiles[]={60,18,40,40,6};
    for(unsigned us=0;us<2;++us) for(unsigned i=0;i<5;++i) {
        memset(physical,0,sizeof physical);
        uint8_t mpr[8]={0xff,0xf8,0x68,0x69,0x70,0x70,banks[i],0};
        TheronV1BitmapMappedBus mapped; TheronV1BitmapBlockBus bus;
        assert(theron_v1_bitmap_mapped_bus(&mapped,mpr,NULL,read_byte,write_byte,&bus));
        uint16_t ret=returns[us][i], off=ret&0x1fff;
        physical[banks[i]][off-2]=0x20;
        physical[banks[i]][off-1]=us ? 0xa3 : 0x20;
        physical[banks[i]][off]=0xb9;
        for(unsigned j=0;j<5;++j) physical[banks[i]][off+1+j]=records[i][j];
        if(us && (i==2 || i==3)) physical[banks[i]][off+5]=6;
        physical[0xf8][1]=0x34; physical[0xf8][2]=0x12; physical[0xf8][7]=modes[i];
        unsigned table=us ? 0x848 : 0x842;
        physical[0x68][table+8*8]=0x0c;
        physical[0x68][table+8*8+2]=0; physical[0x68][table+8*8+3]=0x52;
        physical[0x68][table+11*8]=0x0c;
        physical[0x68][table+11*8+2]=0; physical[0x68][table+11*8+3]=0x60;
        TheronV1BitmapCallsite state={0};
        assert(!theron_v1_bitmap_callsite_start(&state,&mapped,ret,us!=0,true));
        assert(theron_v1_bitmap_callsite_start(&state,&mapped,ret,us!=0,false));
        unsigned limit=tiles[i];
        if(us && (i==2 || i==3)) limit=20;
        assert(state.tile_limit==limit);
        theron_v1_vdc_device_init(&device); commits=0;
        theron_v1_vdc_device_set_vwr_observer(&device,commit,NULL);
        mpr[6]^=1; assert(!theron_v1_bitmap_callsite_step(&state,&device));
        assert(!commits && !state.tiles); mpr[6]^=1;
        while(!state.done) assert(theron_v1_bitmap_callsite_step(&state,&device));
        assert(state.tiles==limit && commits==16u*limit && state.next_pc==(uint16_t)(ret+6));
        assert(state.accumulator==6 && physical[0xf8][1]==0x34 && physical[0xf8][2]==0x12);
        assert(!theron_v1_bitmap_callsite_step(&state,&device));
        physical[banks[i]][off-2]=0;
        assert(!theron_v1_bitmap_callsite_start(&state,&mapped,ret,us!=0,false));
    }
    return 0;
}
