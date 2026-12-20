#include "theron_v1_native_stage_343f.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_native_irq_scroll.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_scene_physical_pad.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Check the instruction runner against an independent expression of the
 * source's bit operations. Original media bytes supply varied test inputs. */
static void check_sprite(FILE *f,unsigned sector)
{
    uint8_t code[75],call[3],irqcall[3],input[128];
    struct { unsigned addr; uint8_t *dst; unsigned size; } spans[]={
        {0x5823,code,sizeof code},{0x576c,call,sizeof call},
        {0x49cf,irqcall,sizeof irqcall},{0x5823,input,sizeof input}};
    for (unsigned j=0;j<sizeof spans/sizeof spans[0];j++)
        for (unsigned i=0;i<spans[j].size;i++) {
            unsigned u=sector*2048u+0x143u+spans[j].addr+i-0x4943u;
            assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
            assert(fread(spans[j].dst+i,1,1,f)==1);
        }
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    memcpy(cd+base+0x1823,code,sizeof code);
    memcpy(cd+base+0x176c,call,sizeof call);
    memcpy(cd+base+0x9cf,irqcall,sizeof irqcall);
    memcpy(cd+base+0x18e0,input,sizeof input);
    cd[base+0x18dc]=8;
    ram[0x42]=0xe0; ram[0x43]=0x58;
    ram[0x1fc]=0x6e; ram[0x1fd]=0x57;
    ram[0x1fe]=0xd1; ram[0x1ff]=0x49;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x5823,.sp=0xfb,.p=4};
    unsigned cycles,steps=0;
    cd[base+0x1823]^=1;
    assert(!theron_v1_native_irq_sprite_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x5823 && cpu.sp==0xfb);
    cd[base+0x1823]^=1;
    while(cpu.pc!=0x576f && steps++<10000)
        assert(theron_v1_native_irq_sprite_step(&bus,&cpu,&cycles) && cycles);
    assert(steps<10000 && cpu.pc==0x576f && cpu.sp==0xfd && cpu.y==0x80);
    for (unsigned i=0;i<sizeof input;i+=2) {
        uint8_t low=input[i],high=input[i+1];
        uint8_t packed=(low&7u) ? (uint8_t)((low&7u)-1u) : 0;
        if (low&0x38u) packed|=(uint8_t)((low&0x38u)-8u);
        uint8_t shifted=(uint8_t)((low>>1)|((high&1u)<<7));
        uint8_t top=shifted&0xe0u, out_hi=0;
        if (top) {
            packed|=(uint8_t)((top-0x20u)<<1);
            out_hi=(uint8_t)((top-0x20u)>>7);
        }
        assert(cd[base+0x18e0+i]==packed);
        assert(cd[base+0x18e0+i+1]==out_hi);
    }
    free(cd);
}
/* Exercise the alternate source branch with constructed machine state.
 * This verifies the transformation and call frames, not live reachability. */
static void check_alt(FILE *f,unsigned sector)
{
    uint8_t code[87],service[47],irqcall[3],input[128];
    struct { unsigned addr; uint8_t *dst; unsigned size; } spans[]={
        {0x586e,code,sizeof code},{0x57c2,service,sizeof service},
        {0x49cf,irqcall,sizeof irqcall},{0x5823,input,sizeof input}};
    for (unsigned j=0;j<sizeof spans/sizeof spans[0];j++)
        for (unsigned i=0;i<spans[j].size;i++) {
            unsigned u=sector*2048u+0x143u+spans[j].addr+i-0x4943u;
            assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
            assert(fread(spans[j].dst+i,1,1,f)==1);
        }
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    memcpy(cd+base+0x186e,code,sizeof code);
    memcpy(cd+base+0x17c2,service,sizeof service);
    memcpy(cd+base+0x9cf,irqcall,sizeof irqcall);
    memcpy(cd+base+0x1be0,input,sizeof input);
    cd[base+0x18dc]=3;
    cd[base+0x18de]=0xe0; cd[base+0x18df]=0x5b;
    ram[0x1fe]=0xd1; ram[0x1ff]=0x49;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x57c2,.sp=0xfd,.p=4};
    unsigned cycles,steps=0;
    cd[base+0x17c2]^=1;
    assert(!theron_v1_native_irq_palette_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x57c2 && cpu.sp==0xfd);
    cd[base+0x17c2]^=1;
    bool corrupted=false;
    while(cpu.pc!=0x49d2 && steps++<10000) {
        if (cpu.pc==0x586e && !corrupted) {
            cd[base+0x186e]^=1;
            assert(!theron_v1_native_irq_sprite_alt_step(&bus,&cpu,&cycles));
            assert(cpu.pc==0x586e && cpu.sp==0xfb);
            cd[base+0x186e]^=1; corrupted=true;
        }
        bool sprite=cpu.pc>=0x586e && cpu.pc<=0x58c4;
        assert((sprite ? theron_v1_native_irq_sprite_alt_step(&bus,&cpu,&cycles) :
            theron_v1_native_irq_palette_step(&bus,&cpu,&cycles)) && cycles);
    }
    assert(corrupted && steps<10000 && cpu.pc==0x49d2 && cpu.sp==0xff);
    assert(cd[base+0x18dc]==2 && cd[base+0x18de]==0x60 && cd[base+0x18df]==0x5c);
    for (unsigned i=0;i<sizeof input;i+=2) {
        uint8_t low=input[i],high=input[i+1];
        uint8_t packed=((low+1u)&7u) ? (uint8_t)((low+1u)&7u) : 0xffu;
        uint8_t middle=(uint8_t)((low+8u)&0x38u);
        if (middle) packed|=middle;
        uint8_t shifted=(uint8_t)((low>>1)|((high&1u)<<7));
        uint8_t top=(uint8_t)(shifted+0x20u)&0xe0u, out_hi;
        if (top) {
            packed|=(uint8_t)(top<<1);
            out_hi=(uint8_t)((shifted<<1)|(top>>7));
        } else { packed|=0xc0u; out_hi=1; }
        assert(cd[base+0x1be0+i]==packed);
        assert(cd[base+0x1be0+i+1]==out_hi);
    }
    free(cd);
}
/* Exercise both palette-pending branches with the original service bytes. */
static void check_palette(FILE *f,unsigned sector)
{
    uint8_t code[0x73],caller[3],ram[8192]={0},backup[2048]={0};
    struct { unsigned addr; uint8_t *dst; unsigned size; } spans[]={
        {0x5732,code,sizeof code},{0x49cf,caller,sizeof caller}};
    for (unsigned j=0;j<sizeof spans/sizeof spans[0];j++)
        for (unsigned i=0;i<spans[j].size;i++) {
            unsigned u=sector*2048u+0x143u+spans[j].addr+i-0x4943u;
            assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
            assert(fread(spans[j].dst+i,1,1,f)==1);
        }
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82-0x68)*8192;
    memcpy(cd+base+0x1732,code,sizeof code);
    memcpy(cd+base+0x9cf,caller,sizeof caller);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* The far-call trampoline saves five MPRs. The caller saves the
     * variable stream pointer between its two return frames and the
     * actual stage root. Exercise that layout with original service code. */
    {
        static const uint8_t prefix[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,
            0xd1,0x44,0xbc,0x42,0x9c,0x42};
        const uint8_t pointers[][2]={{0x60,0x3e},{0x61,0x4d},{0x60,0xa2}};
        const unsigned sp=0xe0, start=0x100u+sp+1u;
        memcpy(ram+start,prefix,sizeof prefix);
        ram[start+15]=0x1d; ram[start+16]=0x40;
        for (unsigned j=0;j<sizeof pointers/sizeof pointers[0];j++) {
            memcpy(ram+start+13,pointers[j],2);
            TheronV1ColdCpu cpu={.pc=0x5732,.sp=sp,.p=4};
            unsigned cycles=0;
            assert(theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles));
            assert(cpu.pc==0x5734 && cpu.sp==sp && cycles==2);
        }
        for (unsigned i=0;i<sizeof prefix;i++) {
            ram[start+i]^=1;
            TheronV1ColdCpu cpu={.pc=0x5732,.sp=sp,.p=4};
            unsigned cycles=0;
            assert(!theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles));
            assert(cpu.pc==0x5732 && cpu.sp==sp);
            ram[start+i]^=1;
        }
        ram[start+15]^=1;
        TheronV1ColdCpu cpu={.pc=0x5732,.sp=sp,.p=4};
        unsigned cycles=0;
        assert(!theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles));
        ram[start+15]^=1;
        /* A nested source stage call has the same saved pointer layout. */
        ram[start+15]=0xc9; ram[start+16]=0x42;
        ram[start+17]=0x60; ram[start+18]=0x3e;
        ram[start+19]=0x1d; ram[start+20]=0x40;
        assert(theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles));
        ram[start+19]^=1;
        cpu.pc=0x5732; cpu.sp=sp;
        assert(!theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles));
    }
    for (unsigned count=1;count<=2;count++) {
        ram[0x1fe]=0xd1; ram[0x1ff]=0x49;
        cd[base+0x18db]=0x05; cd[base+0x18dd]=(uint8_t)count;
        TheronV1ColdCpu cpu={.pc=0x5785,.sp=0xfd,.p=4};
        unsigned cycles,steps=0;
        cd[base+0x17a4]^=1;
        assert(!theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x5785 && cpu.sp==0xfd);
        cd[base+0x17a4]^=1;
        while (cpu.pc!=0x49d2 && steps++<32)
            assert(theron_v1_native_vdc_wait_step(&bus,&cpu,&cycles) && cycles);
        assert(steps<32 && cpu.sp==0xff);
        assert(cd[base+0x18de]==0xe0 && cd[base+0x18df]==0x58);
        assert(cd[base+0x18dc]==9 && cd[base+0x18dd]==count-1);
        assert(cd[base+0x18db]==(count==1 ? 0 : 0x45));
    }
    free(cd);
}
/* Structural regression for source-defined $313F dispatch frames. */
static void check_stage_dispatch(void)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x113f]=0x7c; ram[0x1140]=0x56; ram[0x1141]=0x31;
    static const uint8_t entries[][3]={{4,0x9b,0x32},{6,0xe7,0x32},
        {0x0e,0xf6,0x35},{0x10,0x9f,0x36},{0x12,0xcc,0x36}};
    for (unsigned i=0;i<sizeof entries/sizeof entries[0];i++) {
        unsigned a=0x1156u+entries[i][0];
        ram[a]=entries[i][1]; ram[a+1]=entries[i][2];
    }
    static const uint8_t stack[]={0x41,0x31,0,0,0x17,0x31,0x64,0x4f,
        0xd0,0x49,0xbc,0x42,0x9c,0x42,0,0,0x1d,0x40};
    memcpy(ram+0x1e1,stack,sizeof stack);
    TheronV1ColdCpu initial={.pc=0x313f,.sp=0xe0,.x=0x0e,.p=0};
    TheronV1ColdCpu cpu=initial;
    unsigned cycles=0;
    assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x35f6 && cpu.sp==0xe0 && cycles==7);
    for (unsigned x=0;x<256;x++) if (x!=0x0e) {
        cpu=initial; cpu.x=(uint8_t)x;
        assert(!theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
        assert(cpu.pc==initial.pc && cpu.sp==initial.sp && cpu.x==x);
    }
    static const unsigned fixed[]={0,1,4,5,6,7,8,9,10,11,12,16,17};
    for (unsigned i=0;i<sizeof fixed/sizeof fixed[0];i++) {
        unsigned a=0x1e1u+fixed[i]; ram[a]^=1; cpu=initial;
        assert(!theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
        assert(cpu.pc==initial.pc && cpu.sp==initial.sp); ram[a]^=1;
    }
    for (unsigned a=0x113f;a<=0x1141;a++) {
        ram[a]^=1; cpu=initial;
        assert(!theron_v1_native_boot_return_step(&bus,&cpu,&cycles)); ram[a]^=1;
    }
    for (unsigned a=0x1164;a<=0x1165;a++) {
        ram[a]^=1; cpu=initial;
        assert(!theron_v1_native_boot_return_step(&bus,&cpu,&cycles)); ram[a]^=1;
    }
    for (unsigned page=2;page<=6;page++) {
        bus.mpr[page]^=1; cpu=initial;
        assert(!theron_v1_native_boot_return_step(&bus,&cpu,&cycles)); bus.mpr[page]^=1;
    }
    /* Legacy dispatches retain their own calling contexts. */
    static const unsigned legacy[]={0,1,3,4};
    for (unsigned i=0;i<sizeof legacy/sizeof legacy[0];i++) {
        unsigned j=legacy[i]; memset(ram+0x1e1,0,32);
        if (entries[j][0]==0x10) {
            static const uint8_t frame[]={0x41,0x31,0,0,0x17,0x31,0x64,0x4f,
                0xb1,0x49,0x1d,0x40};
            memcpy(ram+0x1e1,frame,sizeof frame);
        }
        cpu=initial; cpu.x=entries[j][0];
        assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
        assert(cpu.pc==(uint16_t)(entries[j][1]|(entries[j][2]<<8)) && cycles==7);
    }
    free(cd);
}
/* Exercise the source-defined $35F6 caller and the reset/scan handoff.
 * These are instruction-level CPU frames, not a saved game. */
static void check_stage_record(void)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t entry[]={0xad,0x01,0x30,0x8d,0xcc,0x37,0x20,0x2c,0x3a,0xb0,0x22,
        0x20,0x85,0x37,0xad,0x04,0x30,0xd0,0x1c,
        0xad,0x02,0x30,0x85,0x28,0xad,0x03,0x30,0x85,0x29,0xa9,0xff,
        0x85,0x2d,0xc6,0x5a,0x20,0x5f,0x38,0x64,0x5a,0x20,0x92,0x36,0x18,0x60};
    static const uint8_t transfer[]={0x44,0x08,0x20,0x36,0xe0,0xc9,0x00,
        0xd0,0xf7,0x60,0xa9,0x26,0x8d,0x37,0x38,0xa9,0x20,0x8d,0x38,
        0x38,0x44,0xc1,0x60};
    static const uint8_t block[]={
        0x73,0x1e,0x20,0xf8,0x20,0x08,0x00,0x60,
        0x44,0x08,0x20,0x09,0xe0,0xc9,0x00,0xd0,0xf7,0x60,
        0xa9,0x1e,0x8d,0x37,0x38,0xa9,0x20,0x8d,0x38,0x38,0x44,0xe2,0x60};
    static const uint8_t fields[]={0xad,0xce,0x37,0x85,0x2a,0xad,0xcf,0x37,
        0x85,0x2b,0xad,0xd0,0x37,0x85,0x26,0xad,0xd1,0x37,0x85,0x27,0x60};
    static const uint8_t scan[]={0x44,0xec,0x44,0x05,0xb0,0x02,0x44,0x2b,0x60};
    static const uint8_t reset[]={0xa9,0x0b,0x85,0x00,0xa9,0x30,0x85,0x01,0x60};
    memcpy(ram+0x15f6,entry,sizeof entry);
    memcpy(ram+0x1785,fields,sizeof fields);
    memcpy(ram+0x185f,transfer,sizeof transfer);
    memcpy(ram+0x1836,block,sizeof block);
    memcpy(ram+0x1a2c,scan,sizeof scan);
    memcpy(ram+0x1a1a,reset,sizeof reset);
    static const uint8_t stack[]={0x41,0x31,0,0,0x17,0x31,0x64,0x4f,
        0xd0,0x49,0xbc,0x42,0x9c,0x42,0,0,0x1d,0x40};
    memcpy(ram+0x1e1,stack,sizeof stack);
    ram[0x1001]=0x71;
    TheronV1ColdCpu initial={.pc=0x35f6,.sp=0xe0,.p=0};
    TheronV1ColdCpu cpu=initial;
    unsigned cycles=0;
    for (unsigned a=0x15f6;a<0x15f6+sizeof entry;a++) {
        ram[a]^=1; cpu=initial;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[a]^=1;
    }
    for (unsigned i=0;i<sizeof reset;i++) {
        ram[0x1a1a+i]^=1; cpu=initial;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1a1a+i]^=1;
    }
    for (unsigned i=0;i<sizeof scan;i++) {
        ram[0x1a2c+i]^=1; cpu=initial;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1a2c+i]^=1;
    }
    static const unsigned fixed[]={0,1,4,5,6,7,8,9,10,11,12,16,17};
    for (unsigned i=0;i<sizeof fixed/sizeof fixed[0];i++) {
        ram[0x1e1+fixed[i]]^=1; cpu=initial;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1e1+fixed[i]]^=1;
    }
    cpu=initial;
    static const uint16_t pcs[]={0x35f6,0x35f9,0x35fc,0x3a2c,0x3a1a,0x3a1c,
        0x3a1e,0x3a20,0x3a22};
    static const unsigned timing[]={5,5,7,8,2,4,2,4,7};
    for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
        assert(cpu.pc==pcs[i]);
        TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (result!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"Stage record step %u at %04x failed\n",i,pcs[i]);
        assert(result==THERON_LOADED_ENTRY_STEP);
        assert(cycles==timing[i]);
    }
    assert(cpu.pc==0x3a2e && cpu.sp==0xde);
    assert(ram[0x17cc]==0x71 && ram[0]==0x0b && ram[1]==0x30);
    assert(ram[0x1df]==0xfe && ram[0x1e0]==0x35);
    /* Both carry outcomes at the subsequent BCS, including the live
     * return to $35FF. The stream frame remains below the reset frame. */
    cpu.p|=1u;
    assert(theron_v1_native_stage_3a2e_step(&bus,&cpu,&cycles) && cpu.pc==0x3a35 && cycles==8);
    /* Restore the $3A2E caller layout for the isolated branch check. */
    cpu.pc=0x3a30; cpu.sp=0xde; cpu.p|=1u;
    assert(theron_v1_native_stage_3a2e_step(&bus,&cpu,&cycles) && cpu.pc==0x3a34 && cycles==4);
    assert(theron_v1_native_stage_3a2e_step(&bus,&cpu,&cycles) && cpu.pc==0x35ff && cpu.sp==0xe0);
    cpu.pc=0x3a30; cpu.sp=0xde; cpu.p&=(uint8_t)~1u;
    assert(theron_v1_native_stage_3a2e_step(&bus,&cpu,&cycles) && cpu.pc==0x3a32 && cycles==2);
    /* Carry set skips the field copy, carry clear enters the JSR. */
    cpu=initial; cpu.pc=0x35ff; cpu.p=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3623 && cpu.sp==0xe0 && cycles==4);
    cpu=initial; cpu.pc=0x35ff; cpu.p=0;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3601 && cycles==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3785 && cpu.sp==0xde && cycles==7);
    assert(ram[0x1df]==0x03 && ram[0x1e0]==0x36);
    for (unsigned i=0;i<sizeof fields;i++) {
        ram[0x1785+i]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1785+i]^=1;
    }
    for (unsigned i=0;i<2;i++) {
        ram[0x1df+i]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1df+i]^=1;
    }
    ram[0x17ce]=0x12; ram[0x17cf]=0x34; ram[0x17d0]=0x56; ram[0x17d1]=0x78;
    static const uint16_t field_pcs[]={0x3785,0x3788,0x378a,0x378d,0x378f,
        0x3792,0x3794,0x3797,0x3799};
    static const unsigned field_cycles[]={5,4,5,4,5,4,5,4,7};
    for (unsigned i=0;i<sizeof field_pcs/sizeof field_pcs[0];i++) {
        assert(cpu.pc==field_pcs[i]);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==field_cycles[i]);
    }
    assert(cpu.pc==0x3604 && cpu.sp==0xe0);
    assert(ram[0x2a]==0x12 && ram[0x2b]==0x34 && ram[0x26]==0x56 && ram[0x27]==0x78);
    ram[0x1004]=0;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3607 && (cpu.p&2u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3609 && cycles==2);
    cpu.pc=0x3604; ram[0x1004]=0x80;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3607 && (cpu.p&0x80u) && !(cpu.p&2u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3625 && cycles==4);
    /* Zero at $3004 enters the source setup and its nested transfer.
     * The block-transfer owner executes the actual $3836 TII and RTS. */
    cpu=initial; cpu.pc=0x3609; cpu.p=2;
    ram[0x1002]=0x12; ram[0x1003]=0x34; ram[0x5a]=0;
    for (unsigned i=0;i<sizeof transfer;i++) {
        ram[0x185f+i]^=1; TheronV1ColdCpu copy=cpu; copy.pc=0x3619;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x185f+i]^=1;
    }
    static const uint16_t setup_pc[]={0x3609,0x360c,0x360e,0x3611,0x3613,
        0x3615,0x3617,0x3619,0x385f,0x3869,0x386b,0x386e,0x3870,0x3873};
    static const unsigned setup_cycles[]={5,4,5,4,2,4,6,7,8,2,5,2,5,8};
    for (unsigned i=0;i<sizeof setup_pc/sizeof setup_pc[0];i++) {
        assert(cpu.pc==setup_pc[i]);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==setup_cycles[i]);
    }
    assert(cpu.pc==0x3836 && cpu.sp==0xda);
    assert(ram[0x28]==0x12 && ram[0x29]==0x34 && ram[0x2d]==0xff && ram[0x5a]==0xff);
    assert(ram[0x1db]==0x74 && ram[0x1dc]==0x38 &&
        ram[0x1dd]==0x60 && ram[0x1de]==0x38 && ram[0x1df]==0x1b && ram[0x1e0]==0x36);
    for (unsigned i=0;i<8;i++) ram[0x26+i]=(uint8_t)(0x40+i);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x383d && cycles==65);
    assert(!memcmp(ram+0xf8,ram+0x26,8));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3875 && cpu.sp==0xdc && cycles==7);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3861 && cpu.sp==0xde && cycles==7);
    free(cd);
}
/* $38C4 is the $3879 helper in bank $80 when MPR3..6 hold a
 * different contiguous window. The same logical address is a stage-three
 * descriptor when MPR2..5 hold its window. Test the public dispatcher. */
static void check_stage_alias(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    assert(!fseek(f,(long)((jp ? 224u : 225u)+0x3e4u)*2352+137,SEEK_SET));
    assert(fread(ram+0x1879,1,86,f)==86);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Nested $387B call, record helper and outer stage frames. */
    const uint8_t frames[]={0x7d,0x38,0x0d,0x4f,0xe4,0x4b,0xd7,0x49,
        0xbc,0x42,0x9c,0x42,0,0,0x1d,0x40};
    memcpy(ram+0x1d1,frames,sizeof frames);
    TheronV1ColdCpu initial={.pc=0x38c4,.sp=0xd0}, expected=initial, actual=initial;
    unsigned expected_cycles=0,cycles=0;
    assert(theron_v1_native_stage_3879_step(&bus,&expected,&expected_cycles));
    assert(theron_v1_native_loaded_entry_step(&bus,&actual,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(!memcmp(&actual,&expected,sizeof actual) && cycles==expected_cycles &&
        actual.pc==0x38c5 && cycles==2);
    /* A crossed mapping must not inherit either owner. */
    bus.mpr[3]=0x69; actual=initial;
    assert(theron_v1_native_loaded_entry_step(&bus,&actual,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&actual,&initial,sizeof actual));
    free(cd);
}
/* Run the source owners with the original stage-two bank bytes. Stack
 * words and the stream cursor are controlled CPU inputs, not a save. */
static void check_stage_tails(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x80u-0x68u)*8192u;
    unsigned sector=(jp ? 224u : 225u)+0x3e7u;
    for (unsigned i=0;i<8;i++) {
        assert(!fseek(f,(long)(sector+i)*2352+16,SEEK_SET));
        assert(fread(cd+base+i*2048,1,2048,f)==2048);
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t frames[]={0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1e1,frames,sizeof frames);
    TheronV1ColdCpu initial={.pc=0x49d1,.sp=0xe0,.p=0};
    TheronV1ColdCpu cpu=initial;
    unsigned cycles;
    for (unsigned i=0;i<13;i++) {
        cd[base+0x9d1+i]^=1; cpu=initial;
        assert(!theron_v1_native_stage_descriptor_step(&bus,&cpu,&cycles));
        cd[base+0x9d1+i]^=1;
    }
    static const unsigned fixed[]={0,1,2,3,6,7};
    for (unsigned i=0;i<sizeof fixed/sizeof fixed[0];i++) {
        ram[0x1e1+fixed[i]]^=1; cpu=initial;
        assert(!theron_v1_native_stage_descriptor_step(&bus,&cpu,&cycles));
        ram[0x1e1+fixed[i]]^=1;
    }
    static const uint16_t tail_pc[]={0x49d1,0x49db,0x40fd,0x40ff};
    static const unsigned tail_cycles[]={4,4,2,4};
    cpu=initial;
    for (unsigned i=0;i<sizeof tail_pc/sizeof tail_pc[0];i++) {
        assert(cpu.pc==tail_pc[i]);
        assert(theron_v1_native_stage_descriptor_step(&bus,&cpu,&cycles));
        assert(cycles==tail_cycles[i]);
    }
    assert(cpu.pc==0x40e4 && cpu.sp==0xe0 && cpu.a==4);
    initial.pc=0x4a14; initial.y=0;
    for (unsigned i=0;i<7;i++) {
        cd[base+0xa14+i]^=1; cpu=initial;
        assert(!theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        cd[base+0xa14+i]^=1;
    }
    cpu=initial; ram[0x1c]=0x14; ram[0x1d]=0x4a;
    assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x49e1 && cpu.sp==0xde && cycles==8);
    assert(ram[0x1df]==0x15 && ram[0x1e0]==0x4a);
    for (unsigned page=3;page<=3;page++) {
        bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
        assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
        bus.mpr[page]^=1;
    }
    for (unsigned i=0;i<2;i++) {
        ram[0x1df+i]^=1; TheronV1ColdCpu copy=cpu;
        assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
        ram[0x1df+i]^=1;
    }
    static const uint16_t reader_pc[]={0x49e1,0x49e2,0x49e4,0x49e7,0x4a16};
    static const unsigned reader_cycles[]={2,7,5,7,7};
    for (unsigned i=0;i<sizeof reader_pc/sizeof reader_pc[0];i++) {
        assert(cpu.pc==reader_pc[i]);
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(cycles==reader_cycles[i]);
    }
    assert(cpu.pc==0x4c17 && cpu.sp==0xde && cpu.y==1);
    assert(cd[base+0xec2]==0xcb && ram[0x1df]==0x18 && ram[0x1e0]==0x4a);
    /* $4C17 calls the live table lookup, then the service. */
    for (unsigned i=0;i<25;i++) {
        cd[base+0xc17+i]^=1; TheronV1ColdCpu copy=cpu;
        assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
        cd[base+0xc17+i]^=1;
    }
    unsigned steps=0;
    while (cpu.pc!=0x4f5e && steps++<100) {
        if (cpu.pc==0x4f48 || cpu.pc==0x4f31) {
            for (unsigned page=3;page<=6;page++) {
                bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
                assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
                bus.mpr[page]^=1;
            }
        }
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles) && cycles);
    }
    assert(steps<100 && cpu.pc==0x4f5e && cpu.a==5 && cpu.sp==0xdc);
    assert(cd[base+0xec1]==0 && cd[base+0xec5]==1);
    assert(ram[0x1dd]==0x29 && ram[0x1de]==0x4c);
    assert(ram[0x1df]==0x18 && ram[0x1e0]==0x4a);
    /* Exercise both outcomes after the service's RTS. */
    cpu.pc=0x4c2a; cpu.sp=0xde; cpu.p|=1u;
    assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x4c2f && cycles==4);
    assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x4a19 && cpu.sp==0xe0 && cycles==7);
    cpu.pc=0x4c2a; cpu.sp=0xde; cpu.p&=(uint8_t)~1u;
    assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x4c2c && cycles==2);
    assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x4ef4 && cpu.sp==0xdc && cycles==7);
    assert(ram[0x1dd]==0x2e && ram[0x1de]==0x4c);
    for (unsigned page=3;page<=6;page++) {
        bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
        assert(!theron_v1_native_boot_return_step(&bus,&copy,&cycles));
        bus.mpr[page]^=1;
    }
    ram[0x5b]=1;
    assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x4ef6 && cycles==6 && ram[0x5b]==0);
    /* $4EF4 reads its source operands and calls $4F31 then the
     * RAM-resident $3879 helper. Load that helper from the original
     * stage payload, not a fabricated instruction stream. */
    assert(!fseek(f,(long)((jp ? 224u : 225u)+0x3e4u)*2352+137,SEEK_SET));
    assert(fread(ram+0x1879,1,86,f)==86);
    bool pointer=false, pointer_return=false, helper=false, helper_return=false;
    bool helper_sub=false, final_rts=false, routed_3887=false;
    for (unsigned j=0;j<1000 && cpu.pc!=0x4a19;j++) {
        if (cpu.pc==0x4f31) pointer=true;
        if (cpu.pc==0x4f0b) pointer_return=true;
        if (cpu.pc==0x3879) helper=true;
        if (cpu.pc==0x38c4) helper_sub=true;
        if (cpu.pc==0x4f0e) helper_return=true;
        if (cpu.pc==0x4f10) final_rts=true;
        /* Check the new caller frames before executing each boundary.
         * The two saved registers below the IRQ frames remain live data. */
        if (cpu.pc==0x4f31 || cpu.pc==0x3879 ||
            cpu.pc==0x38c4 || cpu.pc==0x4f10) {
            for (unsigned page=3;page<=6;page++) {
                bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
                bool ok=cpu.pc==0x4f10 ?
                    theron_v1_native_boot_return_step(&bus,&copy,&cycles) :
                    cpu.pc==0x4f31 ?
                    theron_v1_native_stage_49d3_step(&bus,&copy,&cycles) :
                    theron_v1_native_stage_3879_step(&bus,&copy,&cycles);
                assert(!ok && !memcmp(&copy,&cpu,sizeof cpu));
                bus.mpr[page]^=1;
            }
            if (cpu.pc==0x4f31 || cpu.pc==0x3879 || cpu.pc==0x38c4 ||
                cpu.pc==0x4f10) {
                unsigned size=cpu.pc==0x4f31 ? 43u :
                    cpu.pc==0x4f10 ? 1u : 86u;
                for (unsigned k=0;k<size;k++) {
                    if ((cpu.pc==0x3879 || cpu.pc==0x38c4) && k==0x4au) continue;
                    uint8_t *byte=cpu.pc==0x4f31 ? cd+base+0xf31u+k :
                        cpu.pc==0x4f10 ? cd+base+0xf10u : ram+0x1879u+k;
                    *byte^=1; TheronV1ColdCpu copy=cpu;
                    bool ok=cpu.pc==0x4f10 ?
                        theron_v1_native_boot_return_step(&bus,&copy,&cycles) :
                        cpu.pc==0x4f31 ?
                        theron_v1_native_stage_49d3_step(&bus,&copy,&cycles) :
                        theron_v1_native_stage_3879_step(&bus,&copy,&cycles);
                    *byte^=1;
                    assert(!ok && !memcmp(&copy,&cpu,sizeof cpu));
                }
            }
            unsigned prefix=cpu.pc==0x38c4 ? 2u : 0u;
            unsigned saved=cpu.pc==0x4f10 ? 8u : prefix+10u;
            unsigned length=cpu.pc==0x4f10 ? 12u : prefix+14u;
            /* Each return address, excluding the two saved registers. */
            for (unsigned k=0;k<length;k++) {
                if (k==saved || k==saved+1u) continue;
                unsigned off=(uint8_t)(cpu.sp+1u+k);
                ram[0x100u+off]^=1; TheronV1ColdCpu copy=cpu;
                bool ok=cpu.pc==0x4f10 ?
                    theron_v1_native_boot_return_step(&bus,&copy,&cycles) :
                    cpu.pc==0x4f31 ?
                    theron_v1_native_stage_49d3_step(&bus,&copy,&cycles) :
                    theron_v1_native_stage_3879_step(&bus,&copy,&cycles);
                ram[0x100u+off]^=1;
                assert(!ok && !memcmp(&copy,&cpu,sizeof cpu));
            }
        }
        /* $3887 is LDA $37CD in the $3879 helper, while the
         * reset caller has CMP #$00 at $3886. The public dispatcher
         * must select the helper even with the same mapped pages. */
        if (cpu.pc==0x3887) {
            TheronV1ColdCpu expected=cpu;
            unsigned expected_cycles;
            assert(theron_v1_native_stage_3879_step(&bus,&expected,&expected_cycles));
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
                THERON_LOADED_ENTRY_STEP);
            assert(!memcmp(&cpu,&expected,sizeof cpu) && cycles==expected_cycles);
            routed_3887=true;
            continue;
        }
        bool ok=theron_v1_native_stage_3879_owns(cpu.pc) ?
            theron_v1_native_stage_3879_step(&bus,&cpu,&cycles) :
            theron_v1_native_stage_49d3_owns(cpu.pc) ?
            theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles) :
            theron_v1_native_boot_return_step(&bus,&cpu,&cycles);
        assert(ok && cycles);
    }
    assert(pointer && pointer_return && helper && helper_sub &&
        helper_return && final_rts && routed_3887 && cpu.pc==0x4a19 && cpu.sp==0xe0);
    /* The $4A19 BRA and $49D8 JMP return to the stage advance,
     * which adds the returned A to the live stream cursor before
     * reentering the dispatcher and calling the joy service. */
    static const uint16_t continuation[]={0x49d8,0x40f5,0x40f7,0x40e4,
        0x40e5,0x40e7,0x40e9,0x40ea,0x40ec,0x40ee,0x40cc,0x4af7,
        0x4af8,0x4afb,0x4afd,0x4aff,0x40cf,0xe063};
    static const unsigned clocks[]={4,4,2,4,2,4,4,2,4,4,4,7,2,5,2,5,7,7};
    for (unsigned i=0;i<sizeof continuation/sizeof *continuation;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
            THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==continuation[i] && cycles==clocks[i]);
    }
    assert(cpu.sp==0xde && ram[0x1df]==0xd1 && ram[0x1e0]==0x40 &&
        bus.mpr[3]==0x81);

    free(cd);
}
/* The stage initializer enters the same scan through a different caller.
 * The RAM code comes from the original stage payload. The stack and P
 * are controlled CPU inputs, not a captured gameplay state. */
static void check_stage_34e1(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned sector=(jp ? 224u : 225u)+0x3e3u;
    for (unsigned i=0;i<2;i++) {
        assert(!fseek(f,(long)(sector+i)*2352+16,SEEK_SET));
        assert(fread(ram+0x1000u+i*2048u,1,2048,f)==2048);
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* $34E7 is entered by the indexed dispatcher. Saved Y/X and the
     * surrounding IRQ frames are live stack values. */
    static const uint8_t stack[]={0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,
        0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1c1,stack,sizeof stack);
    for (unsigned carry=0;carry<2;carry++) {
        TheronV1ColdCpu cpu={.pc=0x34e1,.sp=0xc0,.p=(uint8_t)carry};
        unsigned cycles;
        for (unsigned page=0;page<8;page++) {
            bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
            assert(!memcmp(&copy,&cpu,sizeof cpu)); bus.mpr[page]^=1;
        }
        for (unsigned k=0;k<19;k++) {
            ram[0x14e1u+k]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
            ram[0x14e1u+k]^=1;
        }
        for (unsigned k=0;k<sizeof stack;k++) {
            if (k==2 || k==3 || k==16 || k==17) continue;
            ram[0x1c1u+k]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
            ram[0x1c1u+k]^=1;
        }
        uint8_t value=ram[0x1001];
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x34e4 && cpu.a==value && cycles==5 && (cpu.p&1u)==carry);
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x34e7 && ram[0x17cc]==value && cycles==5);
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x3a2c && cpu.sp==0xbe && cycles==7 &&
            ram[0x1c0]==0x34 && ram[0x1bf]==0xe9);
        static const uint16_t pcs[]={0x3a2c,0x3a1a,0x3a1c,0x3a1e,0x3a20,0x3a22};
        static const unsigned clocks[]={8,2,4,2,4,7};
        for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
            assert(cpu.pc==pcs[i]);
            if (i==0 || i==1) {
                unsigned bank=0x100u+(uint8_t)(cpu.sp+(i==0 ? 5u : 7u));
                ram[bank]^=1; TheronV1ColdCpu copy=cpu;
                assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==
                    THERON_LOADED_ENTRY_INVALID);
                ram[bank]^=1;
                unsigned start=i==0 ? 0x1a2cu : 0x1a1au;
                unsigned length=i==0 ? 4u : 8u;
                for (unsigned k=0;k<length;k++) {
                    ram[start+k]^=1; copy=cpu;
                    assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==
                        THERON_LOADED_ENTRY_INVALID);
                    ram[start+k]^=1;
                }
            }
            if (i==0 || i==1) {
                for (unsigned page=0;page<8;page++) {
                    bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
                    assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==
                        THERON_LOADED_ENTRY_INVALID);
                    assert(!memcmp(&copy,&cpu,sizeof cpu)); bus.mpr[page]^=1;
                }
            }
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
                THERON_LOADED_ENTRY_STEP && cycles==clocks[i]);
        }
        assert(cpu.pc==0x3a2e && cpu.sp==0xbe && cpu.a==0x30 &&
            ram[0]==0x0b && ram[1]==0x30 && (cpu.p&1u)==carry);
        assert(theron_v1_native_stage_3a2e_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x3a35 && cpu.sp==0xbc && cycles==8);
        /* The original payload has an empty list at $300B in this
         * isolated state. The source scan returns carry set. */
        unsigned steps=0;
        while (cpu.pc!=0x34ea && steps++<200) {
            assert(theron_v1_native_stage_3a2e_step(&bus,&cpu,&cycles));
            assert(cycles);
        }
        assert(steps<200 && cpu.pc==0x34ea && cpu.sp==0xc0 && (cpu.p&1u));
        /* $34EA is an explicit next boundary. Its BCS target is $3516;
         * the fallthrough is $34EC. No execution of that branch is claimed. */
        assert(ram[0x14eau]==0xb0 && ram[0x14ebu]==0x2a);
        assert((uint16_t)(0x34ecu+(int8_t)ram[0x14ebu])==0x3516);
        ram[0x1c3]^=1; TheronV1ColdCpu bad_bank=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&bad_bank,&cycles)==
            THERON_LOADED_ENTRY_INVALID);
        ram[0x1c3]^=1;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
            THERON_LOADED_ENTRY_STEP && cpu.pc==0x3516 && cycles==4);
    }
    /* $3518 is a separate branch entry. The preceding scan with the
     * original empty RAM list reaches $3516 above. Enter here with the
     * same source-defined caller frame to check its bounded continuation. */
    for (unsigned carry=0;carry<2;carry++) {
        TheronV1ColdCpu cpu={.pc=0x3518,.sp=0xc0,.p=(uint8_t)carry};
        unsigned cycles;
        ram[0x1c3]^=1; TheronV1ColdCpu bad_bank=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&bad_bank,&cycles)==
            THERON_LOADED_ENTRY_INVALID);
        ram[0x1c3]^=1;
        for (unsigned k=0;k<20;k++) {
            ram[0x1518u+k]^=1; TheronV1ColdCpu copy=cpu;
            assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==
                THERON_LOADED_ENTRY_INVALID);
            ram[0x1518u+k]^=1;
        }
        for (unsigned page=0;page<8;page++) {
            bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
            assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==
                THERON_LOADED_ENTRY_INVALID);
            bus.mpr[page]^=1;
        }
        static const uint16_t pcs[]={0x3518,0x351b,0x351d,0x3520,
            0x3522,0x3525,0x3528};
        static const unsigned clocks[]={5,4,5,4,5,5,7};
        for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
            assert(cpu.pc==pcs[i]);
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
                THERON_LOADED_ENTRY_STEP && cycles==clocks[i]);
        }
        assert(cpu.pc==0x3315 && cpu.sp==0xbe && ram[0x1c0]==0x35 &&
            ram[0x1bf]==0x2a);
        for (unsigned k=0;k<22;k++) {
            if (k==4 || k==5 || k==18 || k==19) continue;
            unsigned off=0x100u+(uint8_t)(cpu.sp+1u+k);
            ram[off]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_boot_return_step(&bus,&copy,&cycles));
            ram[off]^=1;
        }
        for (unsigned page=0;page<8;page++) {
            bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_boot_return_step(&bus,&copy,&cycles));
            bus.mpr[page]^=1;
        }
        unsigned steps=0;
        while (cpu.pc!=0x352b && steps++<2000) {
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
                THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(steps<2000 && cpu.pc==0x352b && cpu.sp==0xc0);
        assert(cpu.p&1u);  /* Original empty input produces carry set. */
        /* Exercise both BCC outcomes as CPU flag inputs. */
        for (unsigned branch=0;branch<2;branch++) {
            TheronV1ColdCpu copy=cpu;
            copy.p=(uint8_t)((copy.p&~1u)|branch);
            assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==
                THERON_LOADED_ENTRY_STEP);
            assert(copy.pc==(branch ? 0x352d : 0x3516) &&
                cycles==(branch ? 2u : 4u));
        }
    }
    free(cd);
}

static void check_stage_3530_3545_3558(FILE *f, bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned sector=(jp ? 224u : 225u)+0x3e3u;
    for (unsigned i=0;i<2;i++) {
        assert(!fseek(f,(long)(sector+i)*2352+16,SEEK_SET));
        assert(fread(ram+0x1000u+i*2048u,1,2048,f)==2048);
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t stack[]={0x41,0x31,0x80,0,0x17,0x31,0x64,0x4f,
        0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1c1,stack,sizeof stack);
    TheronV1ColdCpu cpu={.pc=0x3530,.sp=0xc0};
    unsigned cycles;
    for (unsigned page=0;page<8;page++) {
        bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu)); bus.mpr[page]^=1;
    }
    for (unsigned k=0;k<20;k++) {
        ram[0x1530u+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1530u+k]^=1;
    }
    for (unsigned k=0;k<sizeof stack;k++) {
        if (k==3 || k==16 || k==17) continue;
        ram[0x1c1u+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1c1u+k]^=1;
    }
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x34cc && cpu.sp==0xbe && cycles==7);
    for (unsigned k=0;k<20;k++) {
        ram[0x14ccu+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x14ccu+k]^=1;
    }
    unsigned steps=0;
    while (cpu.pc!=0x3545 && steps++<30) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(steps<30 && cpu.sp==0xc0);
    for (unsigned j=0;j<4;j++) assert(ram[0x1b82u+j]==mpr[3+j]);
    assert(ram[0x2e]==0 && ram[0x2f]==0x60 && ram[0x30]==ram[0x1002] &&
        ram[0x31]==ram[0x1003]);
    for (unsigned k=0;k<2;k++) {
        ram[0x1545u+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1545u+k]^=1;
    }
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3565 && cpu.sp==0xbe && cycles==8);
    for (unsigned k=0;k<30;k++) {
        ram[0x1565u+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1565u+k]^=1;
    }
    uint8_t value=(uint8_t)(0x14u+ram[0x1008]);
    steps=0;
    while (cpu.pc!=0x3547 && steps++<40) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(steps<40 && cpu.sp==0xc0);
    for (unsigned j=0;j<4;j++) {
        assert(bus.mpr[3+j]==(uint8_t)(value+j));
        assert(ram[0x1b7eu+j]==(uint8_t)(value+j));
    }
    /* $354E is called by the BSR at $3547. Enter its $3558 call
     * with the same live outer frame and the BSR's raw return address. */
    ram[0x1bf]=0x48; ram[0x1c0]=0x35;
    cpu.pc=0x3558; cpu.sp=0xbe;
    for (unsigned j=0;j<4;j++) {
        ram[0x1b7eu+j]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu));
        ram[0x1b7eu+j]^=1;
    }
    for (unsigned k=0;k<3;k++) {
        ram[0x1558u+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1558u+k]^=1;
    }
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x3c59 && cpu.sp==0xbc && cycles==7 &&
        ram[0x1bd]==0x5a && ram[0x1be]==0x35);
    for (unsigned k=0;k<21;k++) {
        ram[0x1c59u+k]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        ram[0x1c59u+k]^=1;
    }
    static const uint16_t pcs[]={0x3c59,0x3c5c,0x3c5e,0x3c61,0x3c63,
        0x3c66,0x3c68,0x3c6b,0x3c6d};
    static const unsigned clocks[]={5,5,5,5,5,5,5,5,7};
    for (unsigned k=0;k<sizeof pcs/sizeof pcs[0];k++) {
        assert(cpu.pc==pcs[k]);
        if (k==0 || k==8) {
            for (unsigned j=0;j<8;j++) {
                bus.mpr[j]^=1; TheronV1ColdCpu copy=cpu;
                assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
                bus.mpr[j]^=1;
            }
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==clocks[k]);
        if (!(k&1u) && k<8) assert(cpu.a==ram[0x1b7eu+k/2]);
    }
    assert(cpu.pc==0x355b && cpu.sp==0xbe);
    for (unsigned j=0;j<4;j++) assert(bus.mpr[3+j]==ram[0x1b7eu+j]);
    free(cd);
}
static void check_stage_3516(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned sector=(jp ? 224u : 225u)+0x3e3u;
    for (unsigned i=0;i<2;i++) {
        assert(!fseek(f,(long)(sector+i)*2352+16,SEEK_SET));
        assert(fread(ram+0x1000u+i*2048u,1,2048,f)==2048);
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t stack[]={0x41,0x31,0x80,0,0x17,0x31,0x64,0x4f,
        0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1c1,stack,sizeof stack);
    for (unsigned bank=0;bank<2;bank++) {
        bus.mpr[3]=bank ? 0x68 : 0x81;
        TheronV1ColdCpu cpu={.pc=0x3516,.sp=0xc0,.p=0x82};
        unsigned cycles;
        ram[0x1516]^=1; TheronV1ColdCpu bad=cpu;
        assert(!theron_v1_native_boot_return_step(&bus,&bad,&cycles));
        assert(!memcmp(&cpu,&bad,sizeof cpu)); ram[0x1516]^=1;
        for (unsigned k=0;k<sizeof stack;k++) {
            if (k==3 || k==16 || k==17) continue;
            ram[0x1c1u+k]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_boot_return_step(&bus,&copy,&cycles));
            ram[0x1c1u+k]^=1;
        }
        for (unsigned page=0;page<8;page++) {
            bus.mpr[page]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_boot_return_step(&bus,&copy,&cycles));
            bus.mpr[page]^=1;
        }
        assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x3517 && cpu.sp==0xc0 && cpu.p==0x83 && cycles==2);
        ram[0x1517]^=1; bad=cpu;
        assert(!theron_v1_native_boot_return_step(&bus,&bad,&cycles));
        assert(!memcmp(&cpu,&bad,sizeof cpu)); ram[0x1517]^=1;
        assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
        assert(cpu.pc==0x3142 && cpu.sp==0xc2 && cpu.p==0x83 && cycles==7);
    }
    free(cd);
}

/* Exercise the source-owned $3D1D TII with explicit test-only mappings.
 * Code bytes are the pinned $3D02..$3D2A instructions. Copy data comes
 * from the original Track 02; these cases do not assert gameplay reachability. */
static void check_stage_3d02(FILE *f,unsigned sector)
{
    uint8_t input[0x201],ram[8192]={0},backup[2048]={0};
    assert(!fseek(f,(long)sector*2352+16,SEEK_SET));
    assert(fread(input,1,sizeof input,f)==sizeof input);
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
    uint8_t *before=malloc(THERON_COLD_BUS_CD_BYTES);
    assert(cd && before);
    TheronV1ColdMemoryValidity validity;
    memset(&validity,0xff,sizeof validity);
    static const uint8_t head[]={0xa6,0x05,0xf0,0x24,0xa5,0x36,0x8d,0x1e,0x3d,
        0xa5,0x37,0x8d,0x1f,0x3d,0xa5,0x30,0x8d,0x20,0x3d,0xa5,0x31,0x8d,
        0x21,0x3d,0x8e,0x23,0x3d,0x73};
    static const uint8_t tail[]={0x18,0x8a,0x65,0x31,0x85,0x31,0x60};
    static const uint8_t stack[]={0x0a,0x3c,0x91,0x3b,0x60,0x35,0x48,0x35,
        0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,
        0xbc,0x42,0x9c,0x42,0x60,0x4d};
    memcpy(ram+0x1d02,head,sizeof head);
    memcpy(ram+0x1d24,tail,sizeof tail);
    memcpy(ram+0x1e6,stack,sizeof stack);
    uint8_t mpr[]={0xff,0xf8,0x80,0x70,0x70,0x72,0x73,0};
    memcpy(ram+0x1b82,mpr+3,4);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    bus.validity=&validity;
    unsigned base=(0x70u-0x68u)*8192u;
    for (unsigned mode=0;mode<4;mode++) {
        memset(&validity,0xff,sizeof validity);
        if (mode==3) {
            assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0xff));
            ram[0x1b84]=0xff; /* $9F80 crosses into non-CD page $A000. */
        }
        memcpy(cd+base+0x100,input,sizeof input);
        /* $6100 and $8100 alias the same physical bank. */
        uint16_t src=mode==1 ? 0x8101 : 0x6100;
        uint16_t dst=mode==1 ? 0x6100 : mode==2 ? 0x8300 : mode==3 ? 0x9f80 : 0x8101;
        ram[0x1d1e]=(uint8_t)src; ram[0x1d1f]=(uint8_t)(src>>8);
        ram[0x1d20]=(uint8_t)dst; ram[0x1d21]=(uint8_t)(dst>>8);
        ram[0x1d22]=0; ram[0x1d23]=1;
        if (mode==0) {
            /* The forward copy establishes each later source byte. */
            for (unsigned j=0x101;j<=0x200;j++) {
                unsigned n=base+j;
                validity.cd_known[n>>3]&=(uint8_t)~(1u<<(n&7u));
            }
        } else if (mode==2) {
            /* A late unknown source must not cause earlier destination writes. */
            unsigned n=base+0x1ff;
            validity.cd_known[n>>3]&=(uint8_t)~(1u<<(n&7u));
        }
        memcpy(before,cd,THERON_COLD_BUS_CD_BYTES);
        TheronV1ColdMemoryValidity old_validity=validity;
        TheronV1ColdCpu cpu={.pc=0x3d1d,.sp=0xe5,.x=1},original=cpu;
        unsigned cycles=0;
        TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (mode>=2) {
            assert(result==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&cpu,&original,sizeof cpu));
            assert(!memcmp(cd,before,THERON_COLD_BUS_CD_BYTES));
            assert(!memcmp(&validity,&old_validity,sizeof validity));
        } else {
            assert(result==THERON_LOADED_ENTRY_STEP && cpu.pc==0x3d24 && cycles==1553);
            unsigned s=base+(mode==1 ? 0x101u : 0x100u);
            unsigned d=base+(mode==1 ? 0x100u : 0x101u);
            for (unsigned j=0;j<256;j++) before[d+j]=before[s+j];
            assert(!memcmp(cd,before,THERON_COLD_BUS_CD_BYTES));
            for (unsigned j=0;j<256;j++) {
                unsigned n=d+j;
                assert(validity.cd_known[n>>3]&(1u<<(n&7u)));
            }
        }
    }
    free(before); free(cd);
}

/* $3561 publishes the source cursor through the $367F helper. The code
 * comes from the original stage payload. The cursor and call frame are
 * explicit test inputs, and do not claim a live gameplay state. */
static void check_stage_3561(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned sector=(jp ? 224u : 225u)+0x3e3u;
    for (unsigned i=0;i<2;i++) {
        assert(!fseek(f,(long)(sector+i)*2352+16,SEEK_SET));
        assert(fread(ram+0x1000u+i*2048u,1,2048,f)==2048);
    }
    static const uint8_t stack[]={0x48,0x35,0x41,0x31,0x80,0x00,0x17,0x31,
        0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1ec,stack,sizeof stack);
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    memcpy(ram+0x1b7e,mpr+3,4);
    ram[0x1b7c]=ram[0x1002]; ram[0x1b7d]=ram[0x1003];
    uint8_t lo=ram[0x1b7c],hi=ram[0x1b7d];
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x3561,.sp=0xeb,.p=1};
    unsigned cycles;
    for (unsigned j=0;j<4;j++) {
        ram[0x1561u+j]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu)); ram[0x1561u+j]^=1;
    }
    for (unsigned j=0;j<sizeof stack;j++) {
        if (j==5 || j>=18) continue; /* Beyond the checked outer frame. */
        ram[0x1ecu+j]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu)); ram[0x1ecu+j]^=1;
    }
    for (unsigned j=0;j<8;j++) {
        bus.mpr[j]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu)); bus.mpr[j]^=1;
    }
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x367f && cpu.sp==0xe9 && cycles==7);
    assert(ram[0x1ea]==0x63 && ram[0x1eb]==0x35);
    for (unsigned j=0;j<19;j++) {
        ram[0x167fu+j]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu)); ram[0x167fu+j]^=1;
    }
    for (unsigned j=0;j<2;j++) {
        ram[0x1eau+j]^=1; TheronV1ColdCpu copy=cpu;
        assert(theron_v1_native_loaded_entry_step(&bus,&copy,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&copy,sizeof cpu)); ram[0x1eau+j]^=1;
    }
    static const uint16_t pcs[]={0x367f,0x3682,0x3685,0x3688,0x368b,0x368e,0x3691};
    static const unsigned clocks[]={5,5,5,5,5,5,7};
    for (unsigned j=0;j<sizeof pcs/sizeof pcs[0];j++) {
        assert(cpu.pc==pcs[j]);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==clocks[j]);
    }
    assert(cpu.pc==0x3564 && cpu.sp==0xeb && cpu.a==hi);
    assert(ram[0x1006]==lo && ram[0x17d0]==lo &&
        ram[0x1007]==hi && ram[0x17d1]==hi);
    free(cd);
}

static bool selector11_vdc_read(void *context,uint32_t physical,uint8_t *value)
{
    if (physical<0x1fe000u || physical>0x1fe003u) return false;
    *value=((uint8_t *)context)[physical-0x1fe000u];
    return true;
}
static bool selector11_vdc_write(void *context,uint32_t physical,uint8_t value)
{
    if (physical<0x1fe000u || physical>0x1fe003u) return false;
    ((uint8_t *)context)[physical-0x1fe000u]=value;
    return true;
}
/* Original selector bytes, with a constructed IRQ call stack and item data.
 * This checks the alternate caller and rejects corrupt source/frame state. */
static void check_foreground_record_cross(FILE *f,unsigned source_base,bool jp,
    uint8_t *ram,uint8_t *cd,unsigned bank80,TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu cpu)
{
    const unsigned addresses[]={jp ? 0x5097u : 0x5085u,jp ? 0x502du : 0x5026u};
    const unsigned lengths[]={jp ? 11u : 3u,5u};
    for(unsigned j=0;j<2;j++) for(unsigned k=0;k<lengths[j];k++) {
        unsigned u=source_base+addresses[j]+k;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+bank80+(addresses[j]&0x1fffu)+k,1,1,f)==1);
    }
    uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
    unsigned cycles=0,steps=0;
    while(cpu.pc!=addresses[1] && steps++<40) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"foreground cross %04x sp=%02x\n",pc,cpu.sp);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==addresses[1]);
    memcpy(ram,saved,sizeof saved);
}
static void check_selector11(FILE *f)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned bank80=(0x80-0x68)*8192, bank69=(0x69-0x68)*8192;
    unsigned u=1226u*2048u+326u+(0x5200u-0x5946u);
    for (unsigned i=0;i<0x7a0u;i++,u++) {
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+bank80+0x1200+i,1,1,f)==1);
    }
    /* The source callback executes the original JP bytes at $4F7A. */
    unsigned callback=1226u*2048u+326u-(0x5946u-0x4f7au);
    for (unsigned j=0;j<15u;j++,callback++) {
        assert(!fseek(f,(long)(callback/2048u)*2352+16+callback%2048u,SEEK_SET));
        assert(fread(cd+bank80+0xf7a+j,1,1,f)==1);
    }
    unsigned inc=1226u*2048u+326u+(0x508bu-0x5946u);
    for (unsigned i=0;i<12u;i++,inc++) {
        assert(!fseek(f,(long)(inc/2048u)*2352+16+inc%2048u,SEEK_SET));
        assert(fread(cd+bank80+0x108b+i,1,1,f)==1);
    }
    assert(cd[bank80+0x1946]==0x44 && cd[bank80+0x1947]==0xd9);
    const uint8_t caller[]={0x20,0x29,0x57,0x4c,0xf9,0x40};
    memcpy(cd+bank80+0x66e,caller,sizeof caller);
    /* The source saves and restores a variable stream pointer at $4297. */
    unsigned save=1226u*2048u+326u+(0x4297u-0x5946u);
    for (unsigned i=0;i<12u;i++,save++) {
        assert(!fseek(f,(long)(save/2048u)*2352+16+save%2048u,SEEK_SET));
        assert(fread(cd+bank80+0x297+i,1,1,f)==1);
    }
    cd[bank69+0x31f]=0x8f; /* Mutable data in the live mapped path. */
    const uint8_t stack[]={0x79,0xec,0x5a,0x57,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x80,0x00};
    memcpy(ram+0x1f2,stack,sizeof stack);
    ram[0x18]=0xec; ram[0x19]=0x79;
    /* A writable destination for the constructed service transfer. */
    cd[bank80+0xfd5]=0; cd[bank80+0xfd6]=0x70;
    for (unsigned i=0;i<16;i++) cd[0x19ec+i]=(uint8_t)(0x20+i);
    uint8_t vdc[4]={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,selector11_vdc_read,selector11_vdc_write,vdc};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu initial={.pc=0x5946,.sp=0xf1,.p=0,.a=0x79,.x=0x16,.y=1};
    TheronV1ColdCpu cpu=initial;
    unsigned cycles=0;
    static const unsigned fixed[]={2,3,6,7,8,9,10,11};
    for (unsigned j=0;j<sizeof fixed/sizeof fixed[0];j++) {
        unsigned i=fixed[j];
        ram[0x1f2+i]^=1; cpu=initial;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(cpu.pc==initial.pc && cpu.sp==initial.sp);
        ram[0x1f2+i]^=1;
    }
    cd[bank80+0x1947]^=1; cpu=initial;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[bank80+0x1947]^=1;
    /* The saved $1C/$1D word is data and need not equal $8060. */
    ram[0x1feu]=0x23; ram[0x1ffu]=0x71; cpu=initial;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    ram[0x1feu]=0x60; ram[0x1ffu]=0x80;
    cd[bank80+0x297]^=1; cpu=initial;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[bank80+0x297]^=1;
    cpu=initial;
    unsigned steps=0;
    while(cpu.pc!=0x5984 && steps++<100) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5984 && cpu.sp==0xef && steps<100);
    assert(cd[bank80+0xf8b]==0x21 && cd[bank80+0xf8c]==0x22 &&
        cd[bank80+0xf8d]==0x23 && cd[bank80+0xf8e]==0x24 &&
        cd[bank80+0xf92]==0x25 && cd[bank80+0xf8a]==0x26 &&
        cd[bank80+0xf89]==0x27 && cd[bank80+0xf8f]==0x28 &&
        cd[bank80+0xf96]==0x29 && cd[bank80+0xf9a]==0x2a && cd[bank80+0xf9b]==0x2b);
    steps=0;
    while(cpu.pc!=0x5318 && steps++<30000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 service failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5318 && steps<30000);
    /* A mapped selector must be uniquely identified by its source bytes,
     * even if mutable $831F happens to resemble a regional marker. */
    TheronV1ColdCpu probe=cpu;
    cd[bank69+0x31f]=0x57;
    cd[bank80+0x1946]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&probe,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[bank80+0x1946]^=1;
    uint8_t other_selector[8];
    memcpy(other_selector,cd+bank80+0x18cc,sizeof other_selector);
    memcpy(cd+bank80+0x18cc,cd+bank80+0x1946,sizeof other_selector);
    probe=cpu;
    assert(theron_v1_native_loaded_entry_step(&bus,&probe,&cycles)==THERON_LOADED_ENTRY_INVALID);
    memcpy(cd+bank80+0x18cc,other_selector,sizeof other_selector);
    cd[bank69+0x31f]=0x8f;
    /* The foreground geometry initializer returns to the saved row caller. */
    steps=0;
    while(cpu.pc!=0x5377 && steps++<200) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 geometry failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5377 && steps<200);
    steps=0;
    while(cpu.pc!=0x537c && steps++<20000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row fill failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x537c && steps<20000);
    steps=0;
    while(cpu.pc!=0x53b2 && steps++<20000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 plane failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x53b2 && steps<20000);
    /* The foreground row returns through the source pointer advance. */
    steps=0;
    while(cpu.pc!=0x56ce && steps++<20000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row return failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x56ce && steps<20000);
    steps=0;
    while(cpu.pc!=0x5599 && steps++<2000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row caller failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5599 && steps<2000000);
    steps=0;
    while(cpu.pc!=0x55ad && steps++<2000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row service failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x55ad && steps<2000);
    steps=0;
    bool checked_callback_source=false;
    while(cpu.pc!=0x551a && steps++<1000000) {
        if (cpu.pc==0x4f7a && !checked_callback_source) {
            TheronV1ColdCpu probe=cpu;
            cd[bank80+0xf7a]^=1;
            assert(theron_v1_native_loaded_entry_step(&bus,&probe,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&probe,&cpu,sizeof cpu));
            cd[bank80+0xf7a]^=1;
            checked_callback_source=true;
        }
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 callback failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x551a && steps<1000000 && checked_callback_source);
    steps=0;
    while(cpu.pc!=0x5649 && steps++<2000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 VDC tail failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5649 && steps<2000000);
    steps=0;
    while(cpu.pc!=0x560b && steps++<2000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row advance failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x560b && steps<2000000);
    steps=0;
    while(cpu.pc!=0x561f && steps++<2000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row increment failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x561f && steps<2000000);
    steps=0;
    while(cpu.pc!=0x5623 && steps++<2000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 row resume failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5623 && steps<2000000);
    steps=0;
    while(cpu.pc!=0x55d2 && steps++<2000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 callback resume failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x55d2 && steps<2000000);
    steps=0;
    while(cpu.pc!=0x5606 && steps++<20000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 callback finish failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5606 && steps<20000000);
    steps=0;
    while(cpu.pc!=0x5966 && steps++<20000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 post caller failed at %04x\n",pc); abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5966 && steps<20000000);
    /* Exercise the nonempty source scan and its two-byte JP terminator. */
    cd[bank80+0xf91]=1;
    cd[bank80+0xf9a]=0; cd[bank80+0xf9b]=0x70;
    cd[bank80+0xfd9]=0; cd[bank80+0xfda]=0;
    cd[0x1002]=0x81; cd[0x1003]=0x97;
    steps=0;
    while(cpu.pc!=0x5969 && steps++<20000000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selector11 post scan failed at %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==0x5969 && steps<20000000);
    cd[0x1004]=0x81; cd[0x1005]=0x96;
    steps=0;
    while(cpu.pc!=0x596c && steps++<100) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"JP marker failed %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x596c && ram[0]==6 && ram[1]==0x70 && cd[bank80+0xfde]==0x96);
    unsigned setup=1226u*2048u+326u+(0x4fdfu-0x5946u);
    for(unsigned i=0;i<0x4eu;i++,setup++) {
        assert(!fseek(f,(long)(setup/2048u)*2352+16+setup%2048u,SEEK_SET));
        assert(fread(cd+bank80+0xfdf+i,1,1,f)==1);
    }
    cd[bank80+0xf98]=6; cd[bank80+0xf99]=0x70;
    cd[0x1006]=0x35; cd[0x1007]=0x46;
    cd[bank80+0xf9f]=0; cd[bank80+0xfd7]=0x34; cd[bank80+0xfd8]=0x12;
    steps=0;
    while(cpu.pc!=0x5025 && steps++<200) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"JP pair failed %04x\n",pc);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x5025 && ram[0xf8]==0x46 && ram[0xf9]==0x35 && cd[bank80+0xf9f]==1 &&
        cd[bank80+0xfa0]==0x34 && cd[bank80+0xfa1]==0x12);
    unsigned testcode=1226u*2048u+326u+(0x50b7u-0x5946u);
    for(unsigned k=0;k<21u;k++,testcode++) {
        assert(!fseek(f,(long)(testcode/2048u)*2352+16+testcode%2048u,SEEK_SET));
        assert(fread(cd+bank80+0x10b7+k,1,1,f)==1);
    }
    check_foreground_record_cross(f,1226u*2048u+326u-0x5946u,true,ram,cd,bank80,&bus,cpu);
    ram[0xf8]=0x4f; ram[0xf9]=0x81; steps=0;
    while(cpu.pc!=0x51ce && steps++<30) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"JP pointer test failed %04x sp=%02x stack=",pc,cpu.sp);
            for(unsigned k=1;k<=18;k++) fprintf(stderr,"%02x ",ram[0x100u+(uint8_t)(cpu.sp+k)]);
            fputc('\n',stderr);
        }
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x51ce && ram[0x100u+(uint8_t)(cpu.sp+1u)]==0xc5 &&
        ram[0x100u+(uint8_t)(cpu.sp+2u)]==0x50);
    /* $58EF is also the JP nested handler's JSR, with a different frame
     * from the US selector-11 marker call. */
    const uint8_t nested[]={0x79,0xec,0x5d,0x58,0,0,0,0,0x5a,0x57,
        0x79,0x3a,0x70,0x46,0xbc,0x42,0x9c,0x42,0x60,0x80};
    memcpy(ram+0x1ec,nested,sizeof nested);
    cpu=(TheronV1ColdCpu){.pc=0x58ef,.sp=0xeb};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5555 && cpu.sp==0xe9 && cycles==7 &&
        ram[0x1ea]==0xf1 && ram[0x1eb]==0x58);
    free(cd);
}

/* Run the US single-byte terminator scan from the authentic mapped caller.
 * The controlled data exercises a nonempty scan without changing source. */
static void check_post11_us(FILE *f)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned bank80=(0x80-0x68)*8192;
    static const struct { unsigned addr,len; } ranges[]={
        {0x51d2,39},{0x507e,7},{0x4297,12},{0x466e,6},{0x590f,13},{0x58ef,9},{0x54af,22},{0x4fdf,5},{0x4ff5,49}
    };
    for(unsigned j=0;j<sizeof ranges/sizeof ranges[0];j++) {
        unsigned u=0x260000u+ranges[j].addr;
        for(unsigned i=0;i<ranges[j].len;i++,u++) {
            assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
            assert(fread(cd+bank80+ranges[j].addr-0x4000+i,1,1,f)==1);
        }
    }
    const uint8_t stack[]={0xee,0x58,0xcf,0x58,0x79,0xec,0xe0,0x56,
        0x79,0x3a,0x70,0x46,0xbc,0x42,0x9c,0x42,0x60,0x80};
    memcpy(ram+0x1ee,stack,sizeof stack);
    cd[bank80+0xf91]=1;
    cd[bank80+0xf9a]=0; cd[bank80+0xf9b]=0x70;
    cd[bank80+0xfd9]=0; cd[bank80+0xfda]=0;
    cd[0x1001]=0;
    uint8_t ports[4]={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,selector11_vdc_read,selector11_vdc_write,ports};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x51d2,.sp=0xed};
    unsigned cycles=0,steps=0;
    while(cpu.pc!=0x58ef && steps++<100) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"US scan failed %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
    }
    assert(cpu.pc==0x58ef && ram[0]==2 && ram[1]==0x70 && cpu.sp==0xef);
    cd[0x1002]=5;
    steps=0;
    while(cpu.pc!=0x58f2 && steps++<100) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"US marker failed %04x sp=%02x step=%u\n",pc,cpu.sp,steps);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x58f2 && ram[0]==3 && ram[1]==0x70 && cd[bank80+0xfde]==5);
    cd[bank80+0xf98]=3; cd[bank80+0xf99]=0x70; cd[0x1003]=0x57;
    cd[bank80+0xf9f]=0; cd[bank80+0xfd7]=0x34; cd[bank80+0xfd8]=0x12;
    steps=0;
    while(cpu.pc!=0x4ff5 && steps++<100) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"US pair failed %04x\n",pc);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x4ff5 && cd[bank80+0xf9f]==1 &&
        cd[bank80+0xfa0]==0x34 && cd[bank80+0xfa1]==0x12);
    unsigned u=0x260000u+0x5097u;
    for(unsigned k=0;k<15u;k++,u++) {
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+bank80+0x1097+k,1,1,f)==1);
    }
    steps=0;
    while(cpu.pc!=0x501e && steps++<200) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"US setup failed %04x\n",pc);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x501e && ram[0xf8]==0x57);
    check_foreground_record_cross(f,0x260000u,false,ram,cd,bank80,&bus,cpu);
    ram[0xf8]=4; steps=0;
    while(cpu.pc!=0x5198 && steps++<30) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"US pointer test failed %04x\n",pc);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0x5198 && ram[0x100u+(uint8_t)(cpu.sp+1u)]==0x9f &&
        ram[0x100u+(uint8_t)(cpu.sp+2u)]==0x50);
    free(cd);
}

/* The source terminator saves A across the graphics and input-wait calls.
 * Test the real regional code with a controlled outer stage frame. */
static void check_list_terminator(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned bank80=(0x80-0x68)*8192;
    const struct { unsigned addr,len; } ranges[]={
        {jp ? 0x5a8c : 0x5a0a,9},
        {jp ? 0x5ca7 : 0x5c25,15},
        {jp ? 0x5d32 : 0x5cb0,15}
    };
    for(unsigned j=0;j<sizeof ranges/sizeof ranges[0];j++) {
        unsigned u=jp ? 1226u*2048u+326u+ranges[j].addr-0x5946u :
            0x260000u+ranges[j].addr;
        for(unsigned k=0;k<ranges[j].len;k++,u++) {
            assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
            assert(fread(cd+bank80+ranges[j].addr-0x4000u+k,1,1,f)==1);
        }
    }
    const uint8_t root[]={0x20,jp ? 0x29 : 0xaf,jp ? 0x57 : 0x56,0x4c,0xf5,0x40};
    memcpy(cd+bank80+0x313,root,sizeof root);
    uint8_t ports[4]={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,selector11_vdc_read,selector11_vdc_write,ports};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t stack[]={jp ? 0x8a : 0x10,jp ? 0x57 : 0x57,0,0,0,0,
        0x15,0x43,0xbc,0x42,0x9c,0x42,0x60,0x4d};
    uint8_t frame[sizeof stack]; memcpy(frame,stack,sizeof frame);
    if (!jp) { frame[0]=0x10; frame[1]=0x57; }
    memcpy(ram+0x1f2,frame,sizeof frame);
    uint16_t base=jp ? 0x5a8c : 0x5a0a;
    TheronV1ColdCpu cpu={.pc=base,.sp=0xf1,.a=0x9a};
    unsigned n=0;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(n==3 && cpu.pc==base+1 && cpu.sp==0xf0 && ram[0x1f1]==0x9a);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(n==7 && cpu.pc==(jp ? 0x5ca7 : 0x5c25) && cpu.sp==0xee);
    for(unsigned k=0;k<4;k++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x53e8 : 0x536e) && n==7);
    assert(ram[0x1ed]==(jp ? 0xb5 : 0x33) && ram[0x1ee]==0x5c);
    /* Resume the terminator after the graphics call has returned. */
    cpu.pc=(uint16_t)(base+4u); cpu.sp=0xf0;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(n==7 && cpu.pc==(jp ? 0x5d32 : 0x5cb0));
    for(unsigned k=0;k<4;k++) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&n);
        if(r!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"term wait failed %04x sp %02x p %02x stack ",pc,cpu.sp,cpu.p);
            for(unsigned z=1;z<=16;z++) fprintf(stderr,"%02x ",ram[0x100u+(uint8_t)(cpu.sp+z)]);
            fputc('\n',stderr);
        }
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==0xe063 && n==7);
    cpu.pc=(uint16_t)(base+7u); cpu.sp=0xf0;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(n==4 && cpu.a==0x9a && cpu.sp==0xf1);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(n==7 && cpu.pc==(jp ? 0x578b : 0x5711) && cpu.sp==0xf3);
    /* A crossed outer frame must be rejected before the first push. */
    ram[0x1f2]^=1; cpu=(TheronV1ColdCpu){.pc=base,.sp=0xf1,.a=0x9a};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==base && cpu.sp==0xf1);
    free(cd);
}


/* Foreground selector's record mismatch retains the stream pointer and
 * regional stage frame beneath the return address. Use original track bytes
 * for the complete instruction sequence and exercise the mismatch loop. */
static void check_foreground_record_chain(FILE *f,bool jp)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x80-0x68)*8192;
    for (unsigned addr=0x4000;addr<0x6000;addr++) {
        unsigned u=jp ? 1226u*2048u+326u+addr-0x5946u : 0x260000u+addr;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+base+addr-0x4000u,1,1,f)==1);
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Raw return words and saved stream pointer from the foreground caller. */
    const uint8_t stack[]={jp?0x71:0xf7,jp?0x59:0x58,jp?0x49:0xcf,jp?0x59:0x58,
        0x79,0xec,jp?0x5a:0xe0,jp?0x57:0x56,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1e1,stack,sizeof stack);
    ram[0xf8]=0x44; ram[0xf9]=0x81;
    TheronV1ColdCpu cpu={.pc=jp?0x5025:0x501e,.sp=0xe0,.p=0};
    const uint16_t jpath[]={0x5025,0x5097,0x502d,0x5030,0x50a2,0x5033,
        0x50cc,0x5038,0x50df,0x503d,0x503f,0x5042,0x505a};
    const uint16_t upath[]={0x501e,0x5085,0x5026,0x5029,0x5088,0x502c,
        0x50a6,0x5031,0x50b3,0x5036,0x5038,0x503b,0x5050};
    const uint16_t *path=jp?jpath:upath;
    unsigned next=1,cycles=0;
    for (unsigned n=0;n<100 && next<sizeof jpath/sizeof jpath[0];n++) {
        if (theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"record cross failed pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,n);
            abort();
        }
        assert(cycles);
        if(cpu.pc==path[next]) ++next;
    }
    assert(next==sizeof jpath/sizeof jpath[0] && cpu.sp==0xe0);
    /* The nonzero record flag reaches the source preparation call. Verify
     * saved work registers and the nested worker against this same frame. */
    cpu=(TheronV1ColdCpu){.pc=jp?0x505a:0x5050,.sp=0xe0,.p=0};
    unsigned work=jp?0x525e:0x5220, nested=jp?0x52d9:0x5280;
    unsigned seen_work=0;
    for (unsigned n=0;n<80 && cpu.pc!=nested+3u;n++) {
        if (cpu.pc==work) ++seen_work;
        if (theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"foreground work failed pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,n);
            abort();
        }
        assert(cycles);
    }
    assert(seen_work==1 && cpu.pc==nested+3u);
    /* At the restore routine, four saved bytes precede the caller return. */
    ram[0x1df]=jp?0x5c:0x52; ram[0x1e0]=0x50;
    cpu=(TheronV1ColdCpu){.pc=jp?0x5104:0x50d2,.sp=0xda,.p=0};
    ram[0x1dc]=2;
    unsigned retry=jp?0x5023:0x501c, restored=jp?0x505d:0x5053;
    unsigned seen_restore=0;
    for (unsigned n=0;n<80 && cpu.pc!=retry;n++) {
        if (cpu.pc==restored) ++seen_restore;
        if (theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"foreground return failed pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,n);
            abort();
        }
        assert(cycles);
    }
    assert(seen_restore==1 && cpu.pc==retry && cpu.sp==0xe0 && ram[4]==1);
    cpu=(TheronV1ColdCpu){.pc=jp?0x5025:0x501e,.sp=0xe0,.p=0};
    /* Resume after the joy call with no input. The source compares the
     * live work state before calling the record service. */
    ram[0x228]=0; ram[0x1b33]=2; cd[base+0xfdd]=1;
    cpu=(TheronV1ColdCpu){.pc=jp?0x504a:0x5043,.sp=0xe0,.p=0};
    unsigned target=jp?0x51e4:0x51ae;
    unsigned call=jp?0x5057:0x504d;
    for (unsigned n=0;n<12 && cpu.pc!=call;n++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==call);
    cd[base+(call-0x4000u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==call && cpu.sp==0xe0);
    cd[base+(call-0x4000u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==target && cpu.sp==0xde);
    assert(ram[0x1df]==(uint8_t)(call+2u) && ram[0x1e0]==(uint8_t)((call+2u)>>8));
    /* Check the alternate comparison or wait branch. */
    cpu=(TheronV1ColdCpu){.pc=jp?0x504a:0x5043,.sp=0xe0,.p=0};
    ram[0x1b33]=jp?2:0; cd[base+0xfdd]=3;
    unsigned branch=jp?0x504f:0x5048;
    for (unsigned n=0;n<12;n++) {
        if (n>0 && cpu.pc==branch) break;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==branch && cpu.sp==0xe0);
    if (jp) {
        /* A source value above the live threshold retries the poll. */
        for (unsigned n=0;n<3;n++)
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==0x5047 && cpu.sp==0xe0);
    }
    cpu=(TheronV1ColdCpu){.pc=jp?0x5025:0x501e,.sp=0xe0,.p=0};
    /* The coordinate call retains a saved mapper and work registers
     * above the foreground record frame. These bytes follow the live
     * $E060 / $5DD5 callers, with the original code loaded above. */
    const uint8_t coords[]={
        jp?0xfe:0x8c,0x52,jp?0x7c:0x3e,0x52,0x70,0x40,
        jp?0x03:0xd1,jp?0x51:0x50,0x85,0x0c,0x7a,0x91,
        jp?0x5c:0x52,0x50,jp?0x71:0xf7,jp?0x59:0x58,
        jp?0x49:0xcf,jp?0x59:0x58,0x79,0xec,
        jp?0x5a:0xe0,jp?0x57:0x56,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    for (unsigned k=0;k<sizeof coords;k++)
        ram[0x100u|(uint8_t)(0xe0u+k)]=coords[k];
    cpu=(TheronV1ColdCpu){.pc=jp?0xe060:0x5dd5,.sp=0xdf,.p=0};
    ram[0xf8]=0x20; ram[0xf9]=0x81;
    if (jp) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==0xf124 && cycles==4 && cpu.sp==0xdf);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==0xf1e3 && cycles==7 && cpu.sp==0xdd);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==0xf1e5 && cycles==4);
    } else {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==0x5dd6 && cycles==3 && cpu.sp==0xde);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==0x5dd7 && cycles==3 && cpu.sp==0xdd);
    }
    /* Reject a corrupt outer caller while retaining the inner frame. */
    unsigned corrupt=0x100u|(uint8_t)(0xe0u+24u);
    ram[corrupt]^=1;
    cpu=(TheronV1ColdCpu){.pc=jp?0xe060:0x5dd5,.sp=0xdf,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0xe060:0x5dd5) && cpu.sp==0xdf);
    ram[corrupt]^=1;
    memcpy(ram+0x1e1,stack,sizeof stack);
    cpu.sp=0xe0;
    /* The row and VDC callbacks retain the same foreground frame.
     * Exercise both regional call sites with source bytes from Track 02. */
    const uint8_t row[]={jp?0x8f:0x4a,0x52,jp?0x03:0xd1,jp?0x51:0x50,
        0x85,0x0c,0x7a,0x91,jp?0x5c:0x52,0x50,
        jp?0x71:0xf7,jp?0x59:0x58,jp?0x49:0xcf,jp?0x59:0x58,
        0x79,0xec,jp?0x5a:0xe0,jp?0x57:0x56,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    for (unsigned k=0;k<sizeof row;k++)
        ram[0x100u|(uint8_t)(0xd0u+k)]=row[k];
    cpu=(TheronV1ColdCpu){.pc=jp?0x529b:0x524f,.sp=0xcf,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x551a:0x54a0) && cpu.sp==0xcd && cycles==7);
    assert(ram[0x1ce]==(jp?0x9d:0x51) && ram[0x1cf]==(jp?0x52:0x52));
    uint8_t ports[4]={0};
    bus.storage.read_other=selector11_vdc_read;
    bus.storage.write_other=selector11_vdc_write;
    bus.storage.other_context=ports;
    ram[0x0e]=0x12; ram[0x0f]=0x34;
    ram[0x06]=0x45; ram[0x07]=0x67;
    ram[0x100u|(uint8_t)(cpu.sp+13u)]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    ram[0x100u|(uint8_t)(cpu.sp+13u)]^=1u;
    for (unsigned n=0;n<8 && cpu.pc!=(jp ? 0x529e : 0x5252);n++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x529e : 0x5252) && cpu.sp==0xcf &&
        ports[0]==2 && ports[2]==0x12 && ports[3]==0x34);
    for (unsigned n=0;n<3 && cpu.pc!=(jp ? 0x567a : 0x5600);n++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x567a : 0x5600) && cpu.sp==0xcd);
    ram[0x100u|(uint8_t)(cpu.sp+13u)]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    ram[0x100u|(uint8_t)(cpu.sp+13u)]^=1u;
    for (unsigned n=0;n<6 && cpu.pc!=(jp ? 0x52a3 : 0x5255);n++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x52a3 : 0x5255) && cpu.sp==0xcf &&
        ports[2]==0x45 && ports[3]==0x67);
    cpu=(TheronV1ColdCpu){.pc=jp?0x529e:0x5252,.sp=0xcf,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x52a0:0x5600));
    cpu=(TheronV1ColdCpu){.pc=jp?0x5285:0x5247,.sp=0xd1,.p=0};
    ram[0x205a&0x1fff]=2;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x5287:0x5249));
    ram[0x100u|0xe4u]^=1; /* $4670 outer stage return */
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    ram[0x100u|0xe4u]^=1;
    memcpy(ram+0x1e1,stack,sizeof stack);
    cpu=(TheronV1ColdCpu){.pc=jp?0x5025:0x501e,.sp=0xe0,.p=0};
    /* The foreground call-next sequence has five distinct instruction
     * timings. The mapped selector frame remains live through the JSR. */
    const uint8_t call_next_stack[]={jp?0x5b:0xe1,jp?0x55:0x54,
        jp?0x86:0x0c,jp?0x59:0x59,jp?0x49:0xcf,jp?0x59:0x58,0x79,0xec,
        jp?0x5a:0xe0,jp?0x57:0x56,0x79,0x3a,0x70,0x46,0xbc,0x42,
        0x9c,0x42,0x60,0x4d,0x1d,0x40};
    for (unsigned k=0;k<sizeof call_next_stack;k++)
        ram[0x100u|(uint8_t)(0xe1u+k)]=call_next_stack[k];
    cpu=(TheronV1ColdCpu){.pc=jp?0x558c:0x5512,.sp=0xe0,.p=0};
    const unsigned call_offsets[]={0,3,5,8,10};
    const unsigned call_cycles[]={5,4,5,4,7};
    for (unsigned k=0;k<5;k++) {
        assert(cpu.pc==(jp?0x558c:0x5512)+call_offsets[k]);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==call_cycles[k]);
    }
    assert(cpu.pc==(jp?0x5685:0x560b) && cpu.sp==0xde);
    assert(ram[0x1df]==(jp?0x98:0x1e) && ram[0x1e0]==(jp?0x55:0x55));
    /* The exhausted record count reads the pointer a second time and
     * compares it through the regional BSR. Exercise both outcomes. */
    memcpy(ram+0x1e1,stack,sizeof stack);
    for (unsigned match=0;match<2;match++) {
        ram[0]=0x20; ram[1]=0x20;
        ram[0x20]=jp ? (match ? 0x81 : 0x00) : (match ? 0x00 : 0x01);
        ram[0x21]=match ? 0x97 : 0x00;
        cpu=(TheronV1ColdCpu){.pc=jp ? 0x506c : 0x505f,.sp=0xe0,.p=0};
        unsigned next=jp ? 0x506f : 0x5062;
        for (unsigned n=0;n<12 && cpu.pc!=next;n++) {
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu.pc==next && cpu.sp==0xe0);
        assert(ram[0xf8]==ram[jp ? 0x21 : 0x20] && (!jp || ram[0xf9]==ram[0x20]));
        for (unsigned n=0;n<16 && cpu.pc!=next+4u && cpu.pc!=next+5u;n++) {
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu.pc==next+(match ? 4u : 5u) && cpu.sp==0xe0);
        if (match) {
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cpu.pc==(jp ? 0x5972 : 0x58f8) && cpu.sp==0xe2 && cycles==7);
        }
        memcpy(ram+0x1e1,stack,sizeof stack);
    }
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x4fdf : 0x4fdf,.sp=0xde,.p=0};
    ram[0x1df]=jp ? 0x6e : 0x61; ram[0x1e0]=jp ? 0x50 : 0x50;
    ram[0x1eb]^=1; /* mapped parent return */
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    ram[0x1eb]^=1;
    /* The exhausted-count retry shares the selected-record service.
     * Its BSR frame replaces the earlier selector's JSR frame. */
    const uint8_t selected[]={jp?0xb0:0x90,0x50,jp?0x75:0x68,0x50,
        jp?0x71:0xf7,jp?0x59:0x58,jp?0x49:0xcf,jp?0x59:0x58,0x79,0xec,
        jp?0x5a:0xe0,jp?0x57:0x56,0x79,0x3a,0x70,0x46,0xbc,0x42,
        0x9c,0x42,0x60,0x4d,0x1d,0x40};
    for (unsigned k=0;k<sizeof selected;k++)
        ram[0x100u|(uint8_t)(0xdfu+k)]=selected[k];
    cd[base+0xf97]=2;
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x5111 : 0x50df,.sp=0xde,.p=0};
    for (unsigned k=0;k<32 && cpu.pc!=(jp ? 0x5076 : 0x5069);k++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==(jp ? 0x5076 : 0x5069) && cpu.sp==0xe2 && cd[base+0xf97]==1);
    /* The failed first comparison falls through to two BSRs. The
     * second tests the pointer and returns to the regional branch. */
    ram[0xf8]=0;
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x5078 : 0x506b,.sp=0xe2,.p=1};
    for (unsigned k=0;k<32 && cpu.pc!=(jp ? 0x5080 : 0x5073);k++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==(jp ? 0x5080 : 0x5073) && cpu.sp==0xe2 && (cpu.p&1));
    /* The next JSR tests the following pointer, then advances the selected
     * record. The nonzero count takes the branch past the nested call. */
    cd[base+0xf97]=2;
    for (unsigned k=0;k<64 && cpu.pc!=(jp ? 0x5118 : 0x50e6);k++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==(jp ? 0x5118 : 0x50e6) && cpu.sp==0xe0 && cd[base+0xf97]==1);
    /* The zero count calls the nested pair updater before the index tail. */
    cd[base+0xf97]=1;
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x5111 : 0x50df,.sp=0xe0,.p=0};
    for (unsigned k=0;k<64 && cpu.pc!=(jp ? 0x5130 : 0x50fb);k++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==(jp ? 0x5130 : 0x50fb) && cpu.sp==0xde && cd[base+0xf97]==0);
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x507e : 0x5071,.sp=0xe2,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x5085 : 0x5078) && cycles==4);
    ram[0x1e3]^=1;
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x5078 : 0x506b,.sp=0xe2,.p=1};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    ram[0x1e3]^=1;
    for (unsigned k=0;k<sizeof selected;k++)
        ram[0x100u|(uint8_t)(0xdfu+k)]=selected[k];
    cd[base+0xf97]=1;
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x5111 : 0x50df,.sp=0xde,.p=0};
    for (unsigned k=0;k<3;k++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x512a : 0x50f5) && cpu.sp==0xdc && cycles==8);
    cd[base+0xf9f]=2;
    for (unsigned k=0;k<64 && cpu.pc!=(jp ? 0x5130 : 0x50fb);k++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==(jp ? 0x5130 : 0x50fb) && cpu.sp==0xdc);
    ram[0x1e3]^=1;
    cpu=(TheronV1ColdCpu){.pc=jp ? 0x5111 : 0x50df,.sp=0xde,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    ram[0x1e3]^=1;
    /* Geometry enters from the glyph row with the saved mapper and
     * registers between the return frames. */
    const uint8_t geometry[]={jp?0x04:0x8e,jp?0x53:0x52,jp?0x7c:0x3e,0x52,0x70,0x40,
        jp?0x03:0xd1,jp?0x51:0x50,0x85,0x0c,0x7a,0x91,
        jp?0x5c:0x52,0x50,jp?0x71:0xf7,jp?0x59:0x58,
        jp?0x49:0xcf,jp?0x59:0x58,0x79,0xec,
        jp?0x5a:0xe0,jp?0x57:0x56,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    for (unsigned k=0;k<sizeof geometry;k++)
        ram[0x100u|(uint8_t)(0xd0u+k)]=geometry[k];
    cpu=(TheronV1ColdCpu){.pc=jp?0x5318:0x52a2,.sp=0xcf,.p=0};
    cd[base+0xfd7]=0x27;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x531b:0x52a5) && cpu.a==0x27 && cycles==5);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(ram[6]==0x27 && cycles==4);
    /* The foreground glyph row calls its scale helper through the same
     * saved record and mapped stage frames. */
    const uint8_t service[]={jp?0x84:0x46,0x52,jp?0x03:0xd1,jp?0x51:0x50,
        0x85,0x0c,0x7a,0x91,jp?0x5c:0x52,0x50,jp?0x71:0xf7,jp?0x59:0x58,
        jp?0x49:0xcf,jp?0x59:0x58,0x79,0xec,jp?0x5a:0xe0,jp?0x57:0x56,
        0x79,0x3a,0x70,0x46,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    for (unsigned k=0;k<sizeof service;k++)
        ram[0x100u|(uint8_t)(0xe4u+k)]=service[k];
    cpu=(TheronV1ColdCpu){.pc=jp?0x52c6:0x526d,.sp=0xe3,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x5237:0x51f9) && cpu.sp==0xe1 && cycles==7);
    for (unsigned n=0;n<40 && cpu.pc!=(jp?0x52c9:0x5270);n++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==(jp?0x52c9:0x5270) && cpu.sp==0xe3);
    ram[0x1ee]^=1; /* mapped foreground return */
    cpu=(TheronV1ColdCpu){.pc=jp?0x52c6:0x526d,.sp=0xe3,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x52c6:0x526d) && cpu.sp==0xe3);
    ram[0x1ee]^=1;
    for (unsigned k=0;k<sizeof geometry;k++)
        ram[0x100u|(uint8_t)(0xd0u+k)]=geometry[k];
    /* The mapped caller is verified even when the immediate frame matches. */
    ram[0x100u|0xe8u]^=1;
    cpu=(TheronV1ColdCpu){.pc=jp?0x5318:0x52a2,.sp=0xcf,.p=0};
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x5318:0x52a2) && cpu.sp==0xcf);
    ram[0x100u|0xe8u]^=1;
    memcpy(ram+0x1e1,stack,sizeof stack);
    cpu=(TheronV1ColdCpu){.pc=jp?0x5025:0x501e,.sp=0xe0,.p=0};
    /* A crossed stage return must fail before changing CPU or memory. */
    cpu.pc=jp?0x5025:0x501e;
    ram[0x1e1+10]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp?0x5025:0x501e) && cpu.sp==0xe0);
    /* The foreground poll has its own return above the same caller chain. */
    memcpy(ram+0x1e1,stack,sizeof stack);
    /* Regional flag lives in the same original CD bank. */
    cd[base+(jp ? 0x10f4u : 0x10c2u)]=1;
    cpu=(TheronV1ColdCpu){.pc=jp?0x503f:0x5038,.sp=0xe0,.p=0};
    for (unsigned i=0;i<4;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0xe063 && cpu.sp==0xde);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0xe49a);
    cpu.pc=0xe503;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x504a : 0x5043) && cpu.sp==0xe0);
    cpu.sp=0xde;
    cpu.pc=0xe063; ram[0x1e1+10]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0xe063 && cpu.sp==0xde);
    free(cd);
}
static void check_track_identity(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long size=ftell(f); assert(size>0 && !fseek(f,0,SEEK_SET));
    uint8_t *bytes=malloc((size_t)size); assert(bytes);
    assert(fread(bytes,1,(size_t)size,f)==(size_t)size);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(bytes,(size_t)size,md5));
    free(bytes);
}
static void check(const char *path,unsigned sector)
{
    check_track_identity(path,sector==0x4d0 ? THERON_TRACK02_MD5_JP_BIN :
        THERON_TRACK02_MD5_US_BIN);
    FILE *f=fopen(path,"rb"); assert(f);
    check_foreground_record_chain(f,sector==0x4d0);
    check_list_terminator(f,sector==0x4d0);
    check_stage_alias(f,sector==0x4d0);
    check_stage_tails(f,sector==0x4d0);
    check_stage_34e1(f,sector==0x4d0);
    check_stage_3516(f,sector==0x4d0);
    check_stage_3d02(f,sector);
    check_stage_3561(f,sector==0x4d0);
    check_stage_3530_3545_3558(f,sector==0x4d0);
    if (sector==0x4d0) check_selector11(f);
    if (sector==0x4d1) check_post11_us(f);
    check_sprite(f,sector);
    check_alt(f,sector);
    check_palette(f,sector);
    assert(!fseek(f,(long)sector*2352+960,SEEK_SET));
    uint8_t bytes[96],selector[8]; assert(fread(bytes,1,sizeof bytes,f)==sizeof bytes);
    assert(!fseek(f,(long)(sector-8)*2352+0x76e,SEEK_SET));
    assert(fread(selector,1,sizeof selector,f)==sizeof selector); fclose(f);
    uint64_t hash=UINT64_C(14695981039346656037);
    for (unsigned i=0;i<93;i++) { hash^=bytes[i]; hash*=UINT64_C(1099511628211); }
    assert(hash==UINT64_C(0x9e75a8a513fb0994));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    memcpy(cd+(0x82-0x68)*8192+0xbb0,bytes,sizeof bytes);
    memcpy(cd+(0x80-0x68)*8192+0xf5e,selector,sizeof selector);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x82,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Return frame from the actual JSR $4BB0 at $4984. */
    ram[0x1fe]=0x86; ram[0x1ff]=0x49;
    TheronV1ColdCpu cpu={.pc=0x4bb0,.sp=0xfd,.p=4};
    unsigned cycles,steps=0;
    cd[(0x82-0x68)*8192+0xc11]=0;
    while(cpu.pc!=0x4987 && steps++<100) {
        if (!theron_v1_native_boot_return_step(&bus,&cpu,&cycles) || !cycles) { fprintf(stderr,"failed pc=%04x p=%02x step=%u\n",cpu.pc,cpu.p,steps); abort(); }
    }
    assert(steps==3 && cpu.sp==0xff);
    cd[(0x82-0x68)*8192+0xc11]=1;
    cd[(0x82-0x68)*8192+0xc10]=1;
    cd[(0x82-0x68)*8192+0xc0f]=1;
    cd[(0x82-0x68)*8192+0xc0d]=1;
    cd[(0x82-0x68)*8192+0xc0e]=0xff;
    ram[0x1fe]=0x86; ram[0x1ff]=0x49;
    cpu=(TheronV1ColdCpu){.pc=0x4bb0,.sp=0xfd,.p=4};
    steps=0;
    while(cpu.pc!=0x4987 && steps++<100) {
        if (!theron_v1_native_boot_return_step(&bus,&cpu,&cycles) || !cycles) { fprintf(stderr,"failed pc=%04x p=%02x step=%u\n",cpu.pc,cpu.p,steps); abort(); }
    }
    assert(steps<100 && cpu.sp==0xff && cpu.a==1);
    /* Selector call pushes a genuine nested frame in bank $80. */
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,2,0x80));
    ram[0x1fe]=0x86; ram[0x1ff]=0x49;
    cpu=(TheronV1ColdCpu){.pc=0x4f5e,.sp=0xfd,.p=4};
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_boot_return_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x3114 && cpu.x==0xc1 && cpu.y==0x4e && cpu.sp==0xfb);
    assert(ram[0x1fc]==0x64 && ram[0x1fd]==0x4f);
    free(cd);
}
/* $49FB loads three live stream bytes before the $4C3F service.
 * Restore the original bank rather than a synthetic instruction image. */
static void check_record54(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x80u-0x68u)*8192u;
    for (unsigned i=0;i<8192u;i++) {
        unsigned user=0x1ef800u+0x4000u+i;
        long pos=(long)((jp?224u:225u)+user/2048u)*2352L+16L+user%2048u;
        assert(!fseek(f,pos,SEEK_SET)); assert(fread(cd+base+i,1,1,f)==1);
    }
    /* The scan routine is resident in main RAM after the original
     * $3E3/$3E4 load. Preserve its actual source bytes. */
    for (unsigned i=0;i<2u;i++) {
        assert(!fseek(f,(long)((jp?224u:225u)+0x3e3u+i)*2352L+16L,SEEK_SET));
        assert(fread(ram+0x1000u+i*2048u,1,2048,f)==2048);
    }
    fclose(f);
    /* A controlled empty list exercises the source's carry-set return. */
    cd[base+0xd7b]=0; cd[base+0xd7c]=0; cd[base+0xd7d]=0x28;
    ram[0x800]=0;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x6d,0x6e,0x6f,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t frame[]={0xbc,0x42,0x9c,0x42,0x60,0x3e,0x1d,0x40};
    memcpy(ram+0x1f8,frame,sizeof frame);
    ram[0x1c]=0x20; ram[0x1d]=0x21;
    ram[0x120]=0x11; ram[0x121]=0x22; ram[0x122]=0x33;
    ram[0x123]=0x44; ram[0x124]=0x55;
    TheronV1ColdCpu initial={.pc=0x49fb,.sp=0xf7,.p=0,.y=0};
    TheronV1ColdCpu cpu=initial;
    unsigned cycles=0;
    for (unsigned i=0;i<25u;i++) {
        cd[base+0x9fbu+i]^=1u; cpu=initial;
        assert(!theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        cd[base+0x9fbu+i]^=1u;
    }
    for (unsigned i=0;i<4u;i++) {
        ram[0x1f8u+i]^=1u; cpu=initial;
        assert(!theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        ram[0x1f8u+i]^=1u;
    }
    cpu=initial;
    static const uint16_t pcs[]={0x49fb,0x49e1,0x49e2,0x49e4,0x49e7,0x49fd,
        0x49fe,0x4a00,0x4a03,0x4a04,0x4a06,0x4a09,0x4a0a,0x4a0c,0x4a0f};
    static const unsigned clocks[]={8,2,7,5,7,2,7,5,2,7,5,2,7,5,7};
    for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
        assert(cpu.pc==pcs[i]);
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(cycles==clocks[i]);
    }
    assert(cpu.pc==0x4c3f && cpu.sp==0xf5 && cpu.y==4);
    assert(ram[0x1f6]==0x11 && ram[0x1f7]==0x4a);
    assert(cd[base+0xec2]==0x22 && cd[base+0xec1]==0x33 &&
        cd[base+0xec5]==0x44 && cd[base+0xec6]==0x55);
    /* The existing dynamic service executes with this new caller frame,
     * through its nested $4F31 lookup to the $3A2E scan. */
    unsigned steps=0;
    while(cpu.pc!=0x3a2e && steps++<64u) {
        bool ok=cpu.pc==0x4c3fu ?
            theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles) :
            theron_v1_native_stage_dynamic_step(&bus,&cpu,&cycles);
        if (!ok) fprintf(stderr,"record54 pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,steps);
        assert(ok && cycles);
    }
    assert(steps<64u && cpu.pc==0x3a2e && cpu.sp==0xf1);
    assert(ram[0x1f2]==0xd6 && ram[0x1f3]==0x4e);
    assert(ram[0x1f4]==0x41 && ram[0x1f5]==0x4c);
    assert(ram[0x1f6]==0x11 && ram[0x1f7]==0x4a);
    /* Run the original RAM scan, nested table lookup, and the carry-set
     * return through $4C42/$4C3B/$4C3E to the next dispatch. */
    steps=0;
    bool saw_scan=false,saw_scan_return=false,saw_service_return=false,saw_jump=false;
    bool saw_dispatch=false,saw_advance=false,saw_scan_entry=false;
    while(cpu.pc!=0x40cfu && steps++<200u) {
        if (cpu.pc==0x3a2e) saw_scan=true;
        if (cpu.pc==0x3a30) saw_scan_return=true;
        if (cpu.pc==0x4c42) saw_service_return=true;
        if (cpu.pc==0x49de) saw_jump=true;
        if (cpu.pc==0x4101) { saw_dispatch=true; assert(cpu.p&1u); }
        if (cpu.pc==0x40e4) saw_advance=true;
        if (cpu.pc==0x40cc) saw_scan_entry=true;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
            &bus,&cpu,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"record54 continuation pc=%04x sp=%02x step=%u\n",
                cpu.pc,cpu.sp,steps);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
    }
    assert(steps<200u && cpu.pc==0x40cfu && cpu.sp==0xf7u);
    assert(saw_scan && saw_scan_return && saw_service_return && saw_jump &&
        saw_dispatch && saw_advance && saw_scan_entry);
    assert(ram[0x1c]==0x25 && ram[0x1d]==0x21 && bus.mpr[3]==0x81);
    /* $40CF calls the authentic System Card pad scanner, then returns
     * to $40D2. Run this only with the original BIOS available. */
    const char *bios_path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (bios_path) {
        FILE *bios=fopen(bios_path,"rb"); assert(bios);
        assert(!fseek(bios,512,SEEK_SET));
        uint8_t *rom=malloc(THERON_COLD_BUS_ROM_BYTES); assert(rom);
        assert(fread(rom,1,THERON_COLD_BUS_ROM_BYTES,bios)==THERON_COLD_BUS_ROM_BYTES);
        fclose(bios);
        TheronV1ScenePhysicalPad pad;
        theron_v1_scene_physical_pad_bind(&pad,8,NULL,NULL,NULL);
        bus.storage.system_rom=rom; bus.storage.rom_size=THERON_COLD_BUS_ROM_BYTES;
        bus.storage.read_other=theron_v1_scene_physical_pad_read;
        bus.storage.write_other=theron_v1_scene_physical_pad_write;
        bus.storage.other_context=&pad;
        TheronV1ColdCpu before=cpu;
        cd[base+0xcfu]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
            THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&cpu,&before,sizeof cpu));
        cd[base+0xcfu]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
            THERON_LOADED_ENTRY_STEP && cycles==7u);
        assert(cpu.pc==0xe063u && cpu.sp==0xf5u &&
            ram[0x1f6]==0xd1 && ram[0x1f7]==0x40);
        steps=0;
        while(cpu.pc!=0x40d2u && steps++<1000u) {
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
                &bus,&cpu,&cycles);
            if (r!=THERON_LOADED_ENTRY_STEP)
                fprintf(stderr,"record54 pad pc=%04x sp=%02x step=%u\n",
                    cpu.pc,cpu.sp,steps);
            assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        }
        assert(steps<1000u && cpu.pc==0x40d2u && cpu.sp==0xf7u);
        assert(cpu.a==0 && cpu.y==5 && ram[0x228]==8);
        /* The stream's ID $53 selects $49FB through the original
         * indexed jump table after the System Card returns. */
        ram[0x125]=0x53;
        steps=0;
        bool saw_index=false;
        while(cpu.pc!=0x49fbu && steps++<32u) {
            if (cpu.pc==0x40e1u) {
                saw_index=true;
                TheronV1ColdCpu saved=cpu;
                cd[base+0x1b3u]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==
                    THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&cpu,&saved,sizeof cpu));
                cd[base+0x1b3u]^=1u;
            }
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
                &bus,&cpu,&cycles);
            if (r!=THERON_LOADED_ENTRY_STEP)
                fprintf(stderr,"record54 dispatch pc=%04x sp=%02x step=%u\n",
                    cpu.pc,cpu.sp,steps);
            assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        }
        assert(saw_index && cpu.pc==0x49fbu && cpu.sp==0xf7u && cpu.x==0xa6);
        free(rom);
    }
    free(cd);
}
/* $3221 is executable work RAM populated from the original stage data.
 * Exercise its real JSR frame and reject changes to the code or frame. */
static void check_ram3221(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    assert(!fseek(f,jp?0x2bc1c1L:0x2bcaf1L,SEEK_SET));
    assert(fread(ram+0x1221,1,9,f)==9); fclose(f);
    static const uint8_t code[]={0xa9,0xa3,0x85,0x02,0xa9,0x30,0x85,0x03,0x60};
    assert(!memcmp(ram+0x1221,code,sizeof code));
    static const uint8_t frame[]={0x48,0x4c,0x11,0x4a,0xbc,0x42,
        0x9c,0x42,0x60,0x3e,0x1d,0x40};
    memcpy(ram+0x1f4,frame,sizeof frame);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x6d,0x6e,0x6f,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu initial={.pc=0x3221,.sp=0xf3,.p=0x80},cpu=initial;
    unsigned cycles;
    for(unsigned i=0;i<sizeof code;i++) {
        ram[0x1221+i]^=1; cpu=initial;
        assert(!theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(!memcmp(&cpu,&initial,sizeof cpu)); ram[0x1221+i]^=1;
    }
    for(unsigned i=0;i<8;i++) {
        ram[0x1f4+i]^=1; cpu=initial;
        assert(!theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        ram[0x1f4+i]^=1;
    }
    static const uint16_t pcs[]={0x3221,0x3223,0x3225,0x3227,0x3229};
    static const unsigned clocks[]={2,4,2,4,7};
    cpu=initial;
    for(unsigned i=0;i<5;i++) {
        assert(cpu.pc==pcs[i]);
        assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles));
        assert(cycles==clocks[i]);
    }
    assert(cpu.pc==0x4c49 && cpu.sp==0xf5 && ram[2]==0xa3 && ram[3]==0x30);
    free(cd);
}
/* Compose the work-RAM setter with the original selected-record loop. */
static bool scan343(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static void check_343f_transfer(TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu entry,
    uint8_t *ram,uint8_t *cd)
{
    uint8_t snapshot[8192]; memcpy(snapshot,ram,sizeof snapshot);
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    uint8_t control=0;
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan343,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    for(unsigned path=0;path<2;path++) {
        memcpy(ram,snapshot,sizeof snapshot);
        assert(theron_v1_scene_cold_bus_set_mpr(bus,2,0x70));
        ram[0x1447]=(uint8_t)(0x70u-ram[0x1008]);
        /* The program writes these operands before BSR. The fixture supplies
         * a short legal instance of that dynamic transfer. */
        const uint8_t operands[]={0x00,0x22,0x00,0x40,0x04,0x00};
        memcpy(ram+0x1440,operands,sizeof operands);
        ram[0x200]=0x21; ram[0x201]=0x43; ram[0x202]=0x65; ram[0x203]=0x87;
        ram[0x12]=(uint8_t)(4u+path); ram[0x13]=0;
        ram[0x0e]=0xfe; ram[0x0f]=0x01; ram[0x10]=0x20; ram[0x11]=0x03;
        TheronV1NativeLoadedTia tia={0};
        TheronV1ColdCpu c=entry;
        c.y=0;
        ram[0x1448]=(uint8_t)(0x70u-ram[0x1008]);
        uint64_t before=line.master.elapsed_master;
        ram[0x143f]^=1;
        assert(!theron_v1_native_stage_343f_begin(&tia,bus,&c,3));
        ram[0x143f]^=1;
        ram[0x1ed]^=1;
        assert(!theron_v1_native_stage_343f_begin(&tia,bus,&c,3));
        ram[0x1ed]^=1;
        ram[0x1444]=0; ram[0x1445]=0;
        assert(!theron_v1_native_stage_343f_begin(&tia,bus,&c,3));
        ram[0x1444]=4;
        assert(!tia.active && line.master.elapsed_master==before && c.pc==0x343f);
        assert(theron_v1_native_stage_343f_begin(&tia,bus,&c,3));
        unsigned n=0; TheronV1NativeTiaResult r;
        do {
            r=theron_v1_native_loaded_tia_step(&tia,bus,&c,&clock,1000);
            assert(++n<100 && r!=THERON_NATIVE_TIA_ERROR && r!=THERON_NATIVE_TIA_FRAME);
        } while(r!=THERON_NATIVE_TIA_DONE);
        assert(line.master.elapsed_master-before==(17u+6u*4u)*3u);
        assert(c.pc==0x3446 && c.sp==entry.sp && c.a==entry.a &&
            c.x==entry.x && c.y==0 && c.p==entry.p);
        assert(!memcmp(cd+(0x70u-0x68u)*8192u,ram+0x200,4));
        unsigned cycles=0;
        assert(theron_v1_native_stage_343f_step(bus,&c,&cycles) && cycles==7 &&
            c.pc==0x3404 && c.sp==0xee);
        n=0;
        while(c.pc!=0x33b7 && c.pc!=0x4ca0 && n++<60u)
            assert(theron_v1_native_stage_343f_step(bus,&c,&cycles) && cycles);
        assert(n<60u && (path ? c.pc==0x33b7 && c.sp==0xee :
            c.pc==0x4ca0 && c.sp==0xf1 && bus->mpr[2]==0x80));
        if(path) assert(ram[0x0e]==2 && ram[0x0f]==2 &&
            ram[0x10]==0x24 && ram[0x11]==3);
        if(!path) {
            ram[0x1008]=0x70;
            uint8_t saved_mpr[4]; memcpy(saved_mpr,bus->mpr+3,4);
            unsigned clocks=0,steps=0;
            assert(c.pc==0x4ca0 && c.sp==0xf1);
            /* The next bank-map call uses the renderer's outer frame,
             * rather than the earlier boot mapping frame. */
            cd[(0x80u-0x68u)*8192u+0xca0u]^=1;
            TheronV1ColdCpu bad=c;
            assert(theron_v1_native_loaded_entry_step(bus,&bad,&clocks)==THERON_LOADED_ENTRY_INVALID);
            cd[(0x80u-0x68u)*8192u+0xca0u]^=1;
            while(c.pc!=0x4ca3 && steps++<30u)
                assert(theron_v1_native_loaded_entry_step(bus,&c,&clocks)==THERON_LOADED_ENTRY_STEP && clocks);
            assert(steps<30u && c.pc==0x4ca3 && c.sp==0xf1);
            static const uint8_t restored[]={0x6f,0x6e,0x6d,0x81};
            memcpy(ram+0x1b7e,restored,4);
            for(unsigned j=0;j<4;j++)
                assert(bus->mpr[3+j]==(uint8_t)(0x84u+j));
            cd[(0x80u-0x68u)*8192u+0xca3u]^=1;
            bad=c;
            assert(theron_v1_native_loaded_entry_step(bus,&bad,&clocks)==THERON_LOADED_ENTRY_INVALID);
            cd[(0x80u-0x68u)*8192u+0xca3u]^=1;
            steps=0;
            while(c.pc!=0x4ca6 && steps++<30u)
                assert(theron_v1_native_loaded_entry_step(bus,&c,&clocks)==THERON_LOADED_ENTRY_STEP && clocks);
            assert(steps<30u && c.pc==0x4ca6 && c.sp==0xf1);
            ram[0x30]=0xa1; ram[0x31]=0xb2;
            ram[0x1b86]^=1; bad=c;
            assert(theron_v1_native_loaded_entry_step(bus,&bad,&clocks)==THERON_LOADED_ENTRY_INVALID);
            ram[0x1b86]^=1;
            steps=0;
            while(c.pc!=0x3bad && steps++<8u)
                assert(theron_v1_native_loaded_entry_step(bus,&c,&clocks)==THERON_LOADED_ENTRY_STEP && clocks);
            assert(steps<8u && c.pc==0x3bad && c.sp==0xed &&
                ram[0x1b7c]==0xa1 && ram[0x1b7d]==0xb2 &&
                ram[0x1ee]==0x91 && ram[0x1ef]==0x3b &&
                ram[0x1f0]==0xa8 && ram[0x1f1]==0x4c);
            ram[0x2e]=0x40; ram[0x2f]=0x22;
            ram[0x30]=0x60; ram[0x31]=0x22;
            ram[0x242]=0x15; ram[0x243]=0x00;
            steps=0;
            while(c.pc!=0x3c2a && steps++<100u)
                assert(theron_v1_native_loaded_entry_step(bus,&c,&clocks)==THERON_LOADED_ENTRY_STEP && clocks);
            assert(steps<100u && c.pc==0x3c2a && c.sp==0xeb &&
                ram[0x1ec]==0xf4 && ram[0x1ed]==0x3b &&
                ram[0x1ee]==0x91 && ram[0x1ef]==0x3b &&
                ram[0x240]==0x60 && ram[0x241]==0x22);
            ram[0x246]=0xff;
            ram[0x1c2a]^=1; bad=c;
            assert(theron_v1_native_loaded_entry_step(bus,&bad,&clocks)==THERON_LOADED_ENTRY_INVALID);
            ram[0x1c2a]^=1;
            ram[0x1f0]^=1; bad=c;
            assert(theron_v1_native_loaded_entry_step(bus,&bad,&clocks)==THERON_LOADED_ENTRY_INVALID);
            ram[0x1f0]^=1;
            steps=0;
            while(c.pc!=0x3bf5 && steps++<200u)
                assert(theron_v1_native_loaded_entry_step(bus,&c,&clocks)==THERON_LOADED_ENTRY_STEP && clocks);
            assert(steps<200u && c.pc==0x3bf5 && c.sp==0xed &&
                ram[0x1ee]==0x91 && ram[0x1ef]==0x3b &&
                ram[0x1f0]==0xa8 && ram[0x1f1]==0x4c);
            for(unsigned j=0;j<4;j++) {
                assert(bus->mpr[3+j]==restored[j]);
                assert(theron_v1_scene_cold_bus_set_mpr(bus,3+j,saved_mpr[j]));
            }
        }
        if(path) {
            /* The next row reads through the still-mapped CD bank before
             * selecting the next bank. Exercise the public dispatcher at
             * the observed $68 bank, and reject a non-CD mapping. */
            assert(theron_v1_scene_cold_bus_set_mpr(bus,2,0x67));
            TheronV1ColdCpu invalid=c;
            assert(theron_v1_native_loaded_entry_step(bus,&invalid,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(theron_v1_scene_cold_bus_set_mpr(bus,2,0x68));
            assert(theron_v1_native_loaded_entry_step(bus,&c,&cycles)==
                THERON_LOADED_ENTRY_STEP && cycles==7);
            assert(c.pc==0x33b9);
            n=0;
            while(c.pc!=0x33bf && n++<8u)
                assert(theron_v1_native_loaded_entry_step(bus,&c,&cycles)==
                    THERON_LOADED_ENTRY_STEP && cycles);
            assert(n<8u && c.pc==0x33bf && c.y==1 && bus->mpr[2]==0x70);
        }
    }
    memcpy(ram,snapshot,sizeof snapshot);
    assert(theron_v1_scene_cold_bus_set_mpr(bus,2,0x70));
    free(vdc);
}

static void check_loop4c49(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x80u-0x68u)*8192u;
    unsigned user=(jp?224u:225u)*2048u+0x1ef800u+0x4c49u;
    for(unsigned i=0;i<25;i++) {
        unsigned u=user+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+base+0xc49u+i,1,1,f)==1);
    }
    assert(!fseek(f,jp?0x2bc1c1L:0x2bcaf1L,SEEK_SET));
    assert(fread(ram+0x1221,1,9,f)==9);
    user=(jp?224u:225u)*2048u+0x1ef800u+0x4d00u;
    for(unsigned i=0;i<256;i++) {
        unsigned u=user+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x10a3+i,1,1,f)==1);
    }
    for(unsigned i=0;i<15;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1ef800u+0x4c62u+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+base+0xc62u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<15;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1ef800u+0x4b00u+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+base+0xb00u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<47;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1ef800u+0x4c71u+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+base+0xc71u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<30;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1ba1u+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x13a1u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<69;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1bbfu+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x13bfu+i,1,1,f)==1);
    }
    for(unsigned i=0;i<12;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1ef800u+0x4ca0u+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(cd+base+0xca0u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<7;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1ba1u+(0x355eu-0x33a1u)+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x155eu+i,1,1,f)==1);
    }
    for(unsigned i=0;i<0x2f;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1ba1u+(0x3c2au-0x33a1u)+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x1c2au+i,1,1,f)==1);
    }
    for(unsigned i=0;i<0x6f;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1ba1u+(0x3b86u-0x33a1u)+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x1b86u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<21;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1ba1u+(0x3c59u-0x33a1u)+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x1c59u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<30;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1ba1u+(0x3583u-0x33a1u)+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x1583u+i,1,1,f)==1);
    }
    for(unsigned i=0;i<0x43;i++) {
        unsigned u=(jp?224u:225u)*2048u+0x1f1c04u+i;
        assert(!fseek(f,(long)(u/2048u)*2352+16+u%2048u,SEEK_SET));
        assert(fread(ram+0x1404u+i,1,1,f)==1);
    }
    fclose(f);
    static const uint8_t frame[]={0x48,0x4c,0x11,0x4a,0xbc,0x42,
        0x9c,0x42,0x60,0x3e,0x1d,0x40};
    memcpy(ram+0x1f4,frame,sizeof frame);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x6d,0x6e,0x6f,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    static const uint8_t indices[]={0,1,63,255};
    for(unsigned k=0;k<sizeof indices;k++) {
        memcpy(ram+0x1f4,frame,sizeof frame);
        cd[base+0xec1]=indices[k]; ram[0x1008]=(uint8_t)(k*83u);
        uint8_t expected[4],sum[4],y=(uint8_t)(indices[k]*4u);
        for(unsigned j=0;j<4;j++) {
            expected[j]=ram[0x10a3+(uint8_t)(y+j)];
            unsigned n=expected[j]+ram[0x1008];
            sum[j]=(uint8_t)n;
        }
        TheronV1ColdCpu cpu={.pc=0x3221,.sp=0xf3,.p=0x80};
        unsigned cycles,steps=0;
        while(cpu.pc!=0x4c62 && steps++<100u)
            assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles) && cycles);
        assert(steps<100u && cpu.pc==0x4c62 && cpu.sp==0xf5 && cpu.x==4 &&
            cpu.y==(uint8_t)(y+4u) && ram[2]==0xa3 && ram[3]==0x30);
        assert(!memcmp(ram+0x1447,expected,4) && !memcmp(ram+0x1b7e,sum,4));
        ram[0x1009]=0x70;
        steps=0;
        while(cpu.pc!=0x4c71 && steps++<30u)
            assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles) && cycles);
        assert(steps<30u && cpu.pc==0x4c71 && cpu.sp==0xf1);
        assert(bus.mpr[3]==0x70 && bus.mpr[4]==0x71 &&
            bus.mpr[5]==0x72 && bus.mpr[6]==0x73);
        assert(ram[0x1f2]==0x6f && ram[0x1f3]==0x6e &&
            ram[0x1f4]==0x6d && ram[0x1f5]==0x81);
        for(unsigned j=0;j<47;j++) {
            cd[base+0xc71u+j]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
            cd[base+0xc71u+j]^=1;
        }
        for(unsigned j=0;j<4;j++) {
            ram[0x1f2u+j]^=1; TheronV1ColdCpu copy=cpu;
            assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
            ram[0x1f2u+j]^=1;
        }
        steps=0;
        while(cpu.pc!=0x33a1 && steps++<30u)
            assert(theron_v1_native_stage_49d3_step(&bus,&cpu,&cycles) && cycles);
        assert(steps<30u && cpu.pc==0x33a1 && cpu.sp==0xef);
        assert(ram[0]==0x47 && ram[1]==0x34 && ram[0x2e]==0 &&
            ram[0x30]==0 && ram[0x10]==0 && ram[0x2f]==0x60 &&
            ram[0x31]==0x60 && ram[0x11]==0x60);
        assert(ram[0x0e]==cd[base+0xec3] && ram[0x0f]==cd[base+0xec4] &&
            ram[0x12]==cd[base+0xec7] && ram[0x13]==cd[base+0xec8]);
        static const uint8_t thresholds[]={0x00,0x80,0xa0,0xc0};
        for(unsigned t=0;t<4;t++) {
            TheronV1ColdCpu entry=cpu;
            ram[0x11]=thresholds[t];
            entry.pc=0x33a1; entry.sp=0xef;
            for(unsigned j=0;j<30;j++) {
                ram[0x13a1u+j]^=1; TheronV1ColdCpu copy=entry;
                assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
                ram[0x13a1u+j]^=1;
            }
            unsigned y=t;
            uint8_t expected_bank=(uint8_t)(ram[0x1447u+y]+ram[0x1008]);
            unsigned n=0;
            while(entry.pc!=0x33bf && n++<30u)
                assert(theron_v1_native_stage_49d3_step(&bus,&entry,&cycles) && cycles);
            assert(n<30u && entry.pc==0x33bf && entry.sp==0xee && entry.y==y &&
                bus.mpr[2]==expected_bank && ram[0x1ef]==0x80);
            static const uint16_t limits[]={0xffff,0x0000,0x1234,0x5fff};
            ram[0x12]=(uint8_t)limits[t]; ram[0x13]=(uint8_t)(limits[t]>>8);
            uint16_t bound=(uint16_t)(0x6000u-
                (((uint16_t)((ram[0x11]&31u)|0x40u)<<8)|ram[0x10]));
            if (limits[t]<bound) bound=limits[t];
            uint8_t rect[]={ram[0x0e],ram[0x0f],ram[0x10],
                (uint8_t)((ram[0x11]&31u)|0x40u),(uint8_t)bound,(uint8_t)(bound>>8)};
            for(unsigned j=0;j<69;j++) {
                ram[0x13bfu+j]^=1; TheronV1ColdCpu copy=entry;
                assert(!theron_v1_native_stage_49d3_step(&bus,&copy,&cycles));
                ram[0x13bfu+j]^=1;
            }
            assert(theron_v1_native_loaded_entry_step(&bus,&entry,&cycles)==
                THERON_LOADED_ENTRY_STEP && cycles==4 && entry.pc==0x33c1);
            n=0;
            while(entry.pc!=0x343f && n++<60u)
                assert(theron_v1_native_stage_49d3_step(&bus,&entry,&cycles) && cycles);
            assert(n<60u && entry.pc==0x343f && entry.sp==0xec &&
                ram[0x1ed]==0x03 && ram[0x1ee]==0x34);
            assert(!memcmp(ram+0x1440,rect,sizeof rect));
            if(t==3) check_343f_transfer(&bus,entry,ram,cd);
            assert(theron_v1_scene_cold_bus_set_mpr(&bus,2,0x80));
        }
        for(unsigned j=0;j<4;j++)
            assert(theron_v1_scene_cold_bus_set_mpr(&bus,3u+j,
                (const uint8_t[]){0x81,0x6d,0x6e,0x6f}[j]));
    }
    /* Both earlier $355E callers retain their original stream frame.
     * The renderer's $4CA6 caller must not change these offsets. */
    memcpy(ram+0x1b7e,bus.mpr+3,4);
    static const uint8_t legacy[][22]={
        {0x48,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,
         0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x3e,0x1d,0x40},
        {0x55,0x36,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x38,0x4a,
         0xbc,0x42,0x9c,0x42,0x60,0x3e,0x1d,0x40}
    };
    for(unsigned k=0;k<2;k++) {
        memcpy(ram+0x1e1,legacy[k],sizeof legacy[k]);
        TheronV1ColdCpu c={.pc=0x355e,.sp=0xe0}; unsigned cycles=0,n=0;
        while(c.pc!=0x3bad && n++<8u)
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==
                THERON_LOADED_ENTRY_STEP && cycles);
        assert(n<8u && c.pc==0x3bad && c.sp==0xdc &&
            ram[0x1dd]==0x91 && ram[0x1de]==0x3b &&
            ram[0x1df]==0x60 && ram[0x1e0]==0x35);
    }
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check_loop4c49(jp,true); check_loop4c49(us,false);
    check_ram3221(jp,true); check_ram3221(us,false);
    check_record54(jp,true); check_record54(us,false);
    check_stage_dispatch();
    check_stage_record();
    check(jp,0x4d0); check(us,0x4d1);
    puts("PASS JP/US authentic scroll early/full and selector entry"); return 0;
}
