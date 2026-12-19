#include "theron_v1_adpcm_device.h"
#include "theron_v1_adpcm_dma.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_buffer_and_clock(void)
{
    static Theron_V1_AdpcmDevice d;
    theron_v1_adpcm_init(&d);
    uint8_t bytes[]={0x07,0xf0}, out[2]={0};
    Theron_V1_SyscardAdPlayRequest r={.start=65534,.length=2,.rate=14};
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_UNLOADED);
    assert(!theron_v1_adpcm_write(&d,65535,bytes,2));
    assert(!theron_v1_adpcm_read(&d,65534,out,2));
    assert(theron_v1_adpcm_write(&d,65534,bytes,2));
    assert(theron_v1_adpcm_read(&d,65534,out,2) && !memcmp(out,bytes,2));
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_OK);
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_BUSY);
    int16_t sample;
    assert(theron_v1_adpcm_clock(&d,&sample) && sample==2);
    Theron_V1_AdpcmStatus s=theron_v1_adpcm_status(&d);
    assert(s.busy && s.low_nibble_pending && s.bytes_remaining==2 && s.rate==14);
    /* A byte is latched at its first nibble. A subsequent write does not
     * replace the low nibble already in the playback latch. */
    uint8_t replacement=0;
    assert(theron_v1_adpcm_write(&d,65534,&replacement,1));
    assert(theron_v1_adpcm_clock(&d,&sample) && sample==32);
    assert(theron_v1_adpcm_clock(&d,&sample) && sample== -31);
    assert(theron_v1_adpcm_clock(&d,&sample) && sample== -22);
    assert(!theron_v1_adpcm_status(&d).busy);
    assert(!theron_v1_adpcm_clock(&d,&sample));
    r.reuse_parameters=true; r.repeat=true; r.start=0; r.length=0; r.rate=255;
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_OK);
    for (unsigned i=0;i<8;i++) assert(theron_v1_adpcm_clock(&d,&sample));
    assert(theron_v1_adpcm_status(&d).busy);
    theron_v1_adpcm_stop(&d);
    assert(!theron_v1_adpcm_status(&d).busy);
    theron_v1_adpcm_init(&d);
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_NO_PARAMETERS);
    r.reuse_parameters=false; r.start=65535; r.length=2; r.rate=0;
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_INVALID);
}

static void test_saturation(void)
{
    static Theron_V1_AdpcmDevice d;
    uint8_t data[128];
    memset(data,0x77,sizeof data);
    theron_v1_adpcm_init(&d);
    assert(theron_v1_adpcm_write(&d,0,data,sizeof data));
    Theron_V1_SyscardAdPlayRequest r={.length=sizeof data};
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_OK);
    int16_t sample=0;
    for (unsigned i=0;i<sizeof data*2;i++)
        assert(theron_v1_adpcm_clock(&d,&sample));
    assert(sample==2047);
    memset(data,0xff,sizeof data);
    assert(theron_v1_adpcm_write(&d,0,data,sizeof data));
    assert(theron_v1_adpcm_play(&d,&r)==THERON_V1_ADPCM_OK);
    for (unsigned i=0;i<sizeof data*2;i++)
        assert(theron_v1_adpcm_clock(&d,&sample));
    assert(sample== -2048);
}

static void test_dma_unknown_prefetch(void)
{
    static Theron_V1_AdpcmDevice dev;
    static TheronV1AdpcmDma dma;
    TheronV1CdDrive cd={.bound=true};
    uint8_t enabled=0, value=0xff, byte=0xa7;
    theron_v1_adpcm_init(&dev);
    assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    /* The initial latch is readable, and schedules a delayed RAM fetch. */
    assert(theron_v1_adpcm_dma_read(&dma,0x0a,0,&value) && value==0);
    cd.now=dma.read_due;
    assert(theron_v1_adpcm_dma_sync(&dma,&cd,cd.now));
    assert(!dma.read_pending);
    assert(!theron_v1_adpcm_read(&dev,0,&value,1));
    assert(theron_v1_adpcm_dma_read(&dma,0x0a,cd.now,&value) && value==0);
    /* Command reset preserves physical RAM and pending reads. */
    assert(theron_v1_adpcm_write(&dev,0,&byte,1));
    assert(theron_v1_adpcm_dma_write(&dma,0x0d,cd.now,0x80));
    assert(theron_v1_adpcm_dma_read(&dma,0x0a,cd.now,&value) && value==0);
    cd.now=dma.read_due;
    assert(theron_v1_adpcm_dma_sync(&dma,&cd,cd.now));
    assert(theron_v1_adpcm_dma_read(&dma,0x0a,cd.now,&value) && value==byte);
    assert(theron_v1_adpcm_read(&dev,0,&value,1) && value==byte);
    /* Reset retains the nonzero read buffer and both in-flight operations. */
    assert(theron_v1_adpcm_dma_write(&dma,0x0a,cd.now,0x52));
    assert(theron_v1_adpcm_dma_write(&dma,0x0d,cd.now,0x80));
    assert(dma.read_pending && dma.write_pending);
    assert(theron_v1_adpcm_dma_read(&dma,0x0a,cd.now,&value) && value==byte);
    cd.now=dma.read_due>dma.write_due ? dma.read_due : dma.write_due;
    assert(theron_v1_adpcm_dma_sync(&dma,&cd,cd.now));
    assert(!dma.read_pending && !dma.write_pending);
    assert(theron_v1_adpcm_read(&dev,0,&value,1) && value==0x52);
}

/* PCE Fast PCECD_Run clears D0 at the control-phase ACK edge.
 * D1, used by System Card AD_TRANS, stays set until a register write. */
static void test_dma_ack_enable_latch(void)
{
    static Theron_V1_AdpcmDevice dev;
    static TheronV1AdpcmDma dma;
    TheronV1CdDrive cd={.bound=true,.phase=THERON_CD_STATUS};
    const uint8_t before[]={0,1,2,3,0x82};
    const uint8_t after[] ={0,0,2,2,0x82};
    for (unsigned i=0;i<sizeof before;i++) {
        uint8_t enabled=before[i];
        theron_v1_adpcm_init(&dev);
        assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
        dma.dma_ack_pending=true;
        assert(theron_v1_adpcm_dma_sync(&dma,&cd,0));
        assert(!dma.dma_ack_pending && enabled==after[i]);
    }
}
int main(void)
{
    test_dma_ack_enable_latch();
    test_dma_unknown_prefetch();
    test_buffer_and_clock();
    test_saturation();
    puts("ADPCM bounded buffer, playback and decoder tests passed");
    return 0;
}
