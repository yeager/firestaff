#include "theron_v1_bitmap_iterator.h"
#include "theron_v1_bitmap_upload_transaction.h"
#include "theron_v1_bitmap_mapped_bus.h"

#include <assert.h>
#include <string.h>

/* Isolate the iterator from the separately tested VDC transaction. */
static unsigned calls;
static bool transaction_ok;
bool theron_v1_bitmap_upload_transaction(Theron_V1_VdcDevice *device,
    const TheronV1BitmapBlockBus *bus, bool decimal)
{
    assert(device && bus && !decimal);
    ++calls;
    return transaction_ok;
}

static uint8_t bytes[65536], before[65536], expected[65536];
static Theron_V1_VdcDevice device;
static uint8_t read_byte(void *context, uint16_t address)
{
    (void)context; return bytes[address];
}
static void write_byte(void *context, uint16_t address, uint8_t value)
{
    (void)context; bytes[address]=value;
}
static TheronV1BitmapBlockBus bus={NULL,read_byte,write_byte,NULL};

static void check(unsigned width, unsigned height, unsigned b1, unsigned ba,
                  unsigned base, unsigned delta, unsigned dest)
{
    memset(bytes,0,sizeof bytes);
    bytes[0x20ad]=(uint8_t)width; bytes[0x20b8]=(uint8_t)height;
    bytes[0x20b1]=(uint8_t)b1; bytes[0x20ba]=(uint8_t)ba;
    bytes[0x20b9]=0x23; bytes[0x20bb]=5; bytes[0x20a7]=0x47;
    bytes[0x20aa]=(uint8_t)base; bytes[0x20ab]=(uint8_t)(base>>8u);
    bytes[0x20b2]=(uint8_t)delta; bytes[0x20b3]=(uint8_t)(delta>>8u);
    bytes[0x20b4]=(uint8_t)dest; bytes[0x20b5]=(uint8_t)(dest>>8u);
    memcpy(expected,bytes,sizeof bytes);
    /* Model ADC, SEC/SBC and BCC/BEQ using wrapped bytes. */
    unsigned x=(width+b1)&255u, y=(height+ba)&255u;
    TheronV1BitmapIteratorAction want;
    if (x>8) {
        expected[0x20ad]=(uint8_t)(x-8u); expected[0x20b1]=0;
        unsigned d=(dest+16u)&65535u;
        expected[0x20b4]=(uint8_t)d; expected[0x20b5]=(uint8_t)(d>>8u);
        want=THERON_BITMAP_NEXT_COLUMN;
    } else if (y>8) {
        expected[0x20b8]=(uint8_t)(y-8u); expected[0x20ba]=0;
        unsigned a=(base+delta)&65535u;
        expected[0x20aa]=(uint8_t)a; expected[0x20ab]=(uint8_t)(a>>8u);
        expected[0x20a7]=0; expected[0x20b1]=5; expected[0x20ad]=0x23;
        expected[0x20b4]=(uint8_t)a; expected[0x20b5]=(uint8_t)(a>>8u);
        want=THERON_BITMAP_NEXT_ROW;
    } else want=THERON_BITMAP_ITERATION_DONE;
    TheronV1BitmapIteratorAction action=THERON_BITMAP_ITERATION_DONE;
    unsigned old=calls;
    assert(theron_v1_bitmap_iterator_tile(&device,&bus,false,&action));
    assert(calls==old+1 && action==want && !memcmp(bytes,expected,sizeof bytes));
}

static uint8_t physical[256][8192];
static uint8_t physical_read(void *context, uint8_t bank, uint16_t offset)
{
    (void)context; assert(offset<8192); return physical[bank][offset];
}
static void physical_write(void *context, uint8_t bank, uint16_t offset, uint8_t v)
{
    (void)context; assert(offset<8192); physical[bank][offset]=v;
}

static void test_mapping(void)
{
    uint8_t mpr[8]={0xff,0xf8,0x68,0x74,0x73,0x70,0x6b,0};
    TheronV1BitmapMappedBus mapped;
    TheronV1BitmapBlockBus live;
    assert(theron_v1_bitmap_mapped_bus(&mapped,mpr,NULL,physical_read,physical_write,&live));
    physical[0xf8][0xaa]=0x20; physical[0xf8][0xab]=0x52;
    physical[0xf8][0xbb]=3; physical[0xf8][0xb9]=17;
    assert(theron_v1_bitmap_iterator_row_start(&live));
    assert(physical[0xf8][0xb4]==0x20 && physical[0xf8][0xb5]==0x52 &&
           physical[0xf8][0xb1]==3 && physical[0xf8][0xad]==17);
    physical[0x70][0x123]=0x75; physical[0x71][0x123]=0x89;
    assert(live.read(live.context,0xa123)==0x75);
    live.map_mpr5(live.context,0x71);
    assert(mpr[5]==0x71 && live.read(live.context,0xa123)==0x89);
    mpr[1]=0xf9;
    assert(theron_v1_bitmap_iterator_row_start(&live));
    assert(!physical[0xf9][0xb4] && !physical[0xf9][0xb5]);
    assert(physical[0xf8][0xb4]==0x20);
}

int main(void)
{
    transaction_ok=true;
    test_mapping();
    static const unsigned edge[]={0,1,7,8,9,15,16,127,248,255};
    for (unsigned i=0;i<sizeof edge/sizeof edge[0];++i)
        for (unsigned j=0;j<sizeof edge/sizeof edge[0];++j)
            for (unsigned x=0;x<8;++x)
                for (unsigned y=0;y<8;++y)
                    check(edge[i],edge[j],x,y,0xfffc,0x109,0xfff8);
    memset(bytes,0,sizeof bytes);
    bytes[0x20aa]=0xfe; bytes[0x20ab]=0x35; bytes[0x20bb]=6; bytes[0x20b9]=9;
    assert(theron_v1_bitmap_iterator_row_start(&bus));
    assert(!bytes[0x20a7] && bytes[0x20b1]==6 && bytes[0x20ad]==9 &&
           bytes[0x20b4]==0xfe && bytes[0x20b5]==0x35);
    for (unsigned i=0;i<21;++i) bytes[0x20a7+i]=(uint8_t)(i+29u);
    assert(theron_v1_bitmap_iterator_save(&bus,false));
    assert(!memcmp(bytes+0x20a7,bytes+0x2f2c,21));
    assert(theron_v1_bitmap_iterator_save(&bus,true));
    assert(!memcmp(bytes+0x20a7,bytes+0x2f09,21));
    for (unsigned i=0;i<21;++i) bytes[0x2f2c+i]=(uint8_t)(i+19u);
    uint8_t a=0;
    assert(theron_v1_bitmap_iterator_finish(&bus,false,&a) && a==6);
    assert(!memcmp(bytes+0x20a7,bytes+0x2f2c,21));
    for (unsigned i=0;i<21;++i) bytes[0x2f09+i]=(uint8_t)(i+71u);
    assert(theron_v1_bitmap_iterator_finish(&bus,true,&a) && a==6);
    assert(!memcmp(bytes+0x20a7,bytes+0x2f09,21));
    TheronV1BitmapIteratorAction action=THERON_BITMAP_NEXT_ROW;
    memcpy(before,bytes,sizeof bytes);
    assert(!theron_v1_bitmap_iterator_tile(&device,&bus,true,&action));
    assert(action==THERON_BITMAP_NEXT_ROW && !memcmp(bytes,before,sizeof bytes));
    bytes[0x20b1]=8; memcpy(before,bytes,sizeof bytes);
    assert(!theron_v1_bitmap_iterator_tile(&device,&bus,false,&action));
    assert(!memcmp(bytes,before,sizeof bytes));
    bytes[0x20b1]=0; bytes[0x20ba]=0; transaction_ok=false;
    memcpy(before,bytes,sizeof bytes);
    assert(!theron_v1_bitmap_iterator_tile(&device,&bus,false,&action));
    assert(action==THERON_BITMAP_NEXT_ROW && !memcmp(bytes,before,sizeof bytes));
    return 0;
}
