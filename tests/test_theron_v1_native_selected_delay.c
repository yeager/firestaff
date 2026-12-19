#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cdda_pause_continue.h"
#include "theron_v1_syscard_cdda_fade.h"

static bool vdc_read(void *ctx,uint32_t address,uint8_t *value)
{
    if (address<0x1fe000u || address>0x1fe003u) return false;
    *value=((uint8_t *)ctx)[address-0x1fe000u]; return true;
}
static bool vdc_write(void *ctx,uint32_t address,uint8_t value)
{
    if (address==0x1ff80fu) { ((uint8_t *)ctx)[4]=value; return true; }
    if (address<0x1fe000u || address>0x1fe003u) return false;
    ((uint8_t *)ctx)[address-0x1fe000u]=value; return true;
}
static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
    ram[0x100u+(uint8_t)(sp+off+1u)]=(uint8_t)v;
    ram[0x100u+(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static unsigned step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    unsigned n=0;
    uint16_t pc=c->pc;
    TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(b,c,&n);
    if (r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"pc=%04x sp=%02x result=%d\n",pc,c->sp,r);
    assert(r==THERON_LOADED_ENTRY_STEP);
    return n;
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)len,md5));
    uint8_t *ram=calloc(8192,1),*cd=calloc(262144,1),backup[2048]={0};
    assert(ram && cd);
    size_t base=jp ? 0x25f800u : 0x260000u;
    for (unsigned i=0;i<8192;i++) {
        size_t user=base+0x4000u+i,raw=user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len); cd[(0x80u-0x68u)*8192u+i]=track[raw];
    }
    uint8_t vdc[5]={0};
    TheronV1SceneColdBusStorage storage={.read_other=vdc_read,.write_other=vdc_write,.other_context=vdc,.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus b;
    assert(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
    /* Explicit caller frame with the original code and constructed saved bytes. */
    TheronV1ColdCpu initial={.pc=jp ? 0x514d : 0x5117,.sp=0xe0,.a=0x42,.x=0x73,.y=0x18,.p=1};
    ram[0x1e1]=0x34; ram[0x1e2]=0x12;
    frame(ram,initial.sp,2,jp ? 0x5131 : 0x50fc);
    frame(ram,initial.sp,4,jp ? 0x5117 : 0x50e5);
    frame(ram,initial.sp,6,jp ? 0x50b0 : 0x5090);
    frame(ram,initial.sp,8,jp ? 0x5075 : 0x5068);
    frame(ram,initial.sp,10,jp ? 0x5971 : 0x58f7);
    frame(ram,initial.sp,12,jp ? 0x5949 : 0x58cf);
    frame(ram,initial.sp,16,jp ? 0x575a : 0x56e0);
    frame(ram,initial.sp,18,0x3a79); frame(ram,initial.sp,20,0x4315);
    frame(ram,initial.sp,22,0x42bc); frame(ram,initial.sp,24,0x429c); frame(ram,initial.sp,26,0x4d60);
    assert(theron_v1_scene_cold_bus_write(&b,0x4fde,0));
    TheronV1ColdCpu c=initial;
    assert(step(&b,&c)==5 && (c.p&2));
    assert(step(&b,&c)==2 && c.pc==(jp ? 0x5152 : 0x511c));
    assert(step(&b,&c)==8 && c.pc==(jp ? 0x51b3 : 0x517d) && c.sp==0xde);
    assert(ram[0x1df]==(uint8_t)(jp ? 0x53 : 0x1d));
    assert(theron_v1_scene_cold_bus_write(&b,0x4fde,1));
    c=initial;
    assert(step(&b,&c)==5 && !(c.p&2));
    assert(step(&b,&c)==4 && c.pc==(jp ? 0x5156 : 0x5120));
    assert(step(&b,&c)==2 && c.a==(jp ? 0x14 : 0x1a));
    assert(step(&b,&c)==7 && c.pc==0x4f66);
    uint8_t saved_a=c.a;
    assert(step(&b,&c)==3); assert(step(&b,&c)==3); assert(step(&b,&c)==3);
    assert(step(&b,&c)==2 && c.a==3);
    assert(step(&b,&c)==2 && c.x==0); assert(step(&b,&c)==2 && c.y==0);
    assert(step(&b,&c)==2 && c.y==255);
    assert(step(&b,&c)==4 && c.pc==0x4f6d);
    /* Execute the complete delay against the authenticated regional code.
     * Save the intermediate CPU state for the separate bounded tail checks. */
    TheronV1ColdCpu partial=c;
    unsigned instructions=8, elapsed=21;
    uint16_t returned=jp ? 0x515b : 0x5125;
    while (c.pc!=returned && instructions<400000) {
        elapsed+=step(&b,&c);
        instructions++;
    }
    /* CLY runs 768 times and CLX runs three times. */
    assert(c.pc==returned && instructions==395537 && elapsed==1184302);
    assert(c.sp==initial.sp && c.a==saved_a && c.x==initial.x && c.y==initial.y);
    c=partial;
    /* Bound the loop test at authentic instruction boundaries, with explicit CPU state. */
    c.pc=0x4f70; c.x=1; c.y=0; c.a=1;
    assert(step(&b,&c)==2 && c.x==0);
    assert(step(&b,&c)==2 && c.pc==0x4f73);
    assert(step(&b,&c)==2 && c.a==0);
    assert(step(&b,&c)==2 && c.pc==0x4f76);
    assert(step(&b,&c)==4 && c.y==0x18);
    assert(step(&b,&c)==4 && c.x==0x73);
    assert(step(&b,&c)==4 && c.a==saved_a);
    assert(step(&b,&c)==7 && c.pc==(jp ? 0x515b : 0x5125));
    assert(step(&b,&c)==2 && c.a==(uint8_t)(saved_a-1));
    assert(step(&b,&c)==4 && c.pc==(jp ? 0x5158 : 0x5122));
    c.pc=jp ? 0x515b : 0x5125; c.a=1;
    assert(step(&b,&c)==2 && (c.p&2));
    assert(step(&b,&c)==2 && c.pc==(jp ? 0x515e : 0x5128));
    assert(step(&b,&c)==4 && c.a==0x34);
    assert(step(&b,&c)==5);
    assert(step(&b,&c)==4 && c.a==0x12);
    assert(step(&b,&c)==5 && c.pc==(jp ? 0x5166 : 0x5130) && c.sp==initial.sp+2);
    uint8_t v;
    assert(theron_v1_scene_cold_bus_read(&b,0x4f8e,&v) && v==0x34);
    assert(theron_v1_scene_cold_bus_read(&b,0x4f8d,&v) && v==0x12);
    /* The restored descriptor feeds the selected display row. */
    unsigned prefix_steps=0;
    uint16_t draw=jp ? 0x5197 : 0x5161;
    while (c.pc!=draw && prefix_steps++<100u) (void)step(&b,&c);
    assert(c.pc==draw && c.sp==(uint8_t)(initial.sp-1u));
    assert(step(&b,&c)==7 && c.pc==(jp ? 0x565a : 0x55e0));
    unsigned draw_steps=0;
    while (c.pc!=(jp ? 0x519a : 0x5164) && draw_steps++<1024u)
        (void)step(&b,&c);
    assert(c.pc==(jp ? 0x519a : 0x5164));
    /* The restored draw caller must retain its source-owned outer frame. */
    unsigned corrupt_at=0x100u+(uint8_t)(c.sp+4u), rejected_cycles=0;
    TheronV1ColdCpu rejected_draw=c;
    ram[corrupt_at]^=1u;
    assert(theron_v1_native_loaded_entry_step(&b,&rejected_draw,&rejected_cycles)==
        THERON_LOADED_ENTRY_INVALID);
    ram[corrupt_at]^=1u;
    uint8_t saved_low=ram[0x100u+(uint8_t)(c.sp+2u)];
    uint8_t saved_high=ram[0x100u+(uint8_t)(c.sp+1u)];
    assert(step(&b,&c)==4); assert(step(&b,&c)==4);
    assert(step(&b,&c)==4); assert(step(&b,&c)==4);
    assert(c.pc==(jp ? 0x51a0 : 0x516a) && c.sp==(uint8_t)(initial.sp+1u));
    assert(theron_v1_scene_cold_bus_read(&b,0x200e,&v) && v==saved_low);
    assert(theron_v1_scene_cold_bus_read(&b,0x200f,&v) && v==saved_high);
    assert(step(&b,&c)==7 && c.pc==(jp ? 0x5251 : 0x5213));
    unsigned row_steps=0;
    while (c.pc!=(jp ? 0x51a3 : 0x516d) && row_steps++<20u) (void)step(&b,&c);
    assert(c.pc==(jp ? 0x51a3 : 0x516d));
    assert(step(&b,&c)==4); assert(step(&b,&c)==2); (void)step(&b,&c);
    assert(c.pc==(jp ? 0x5190 : 0x515a) || c.pc==(jp ? 0x51a7 : 0x5171));
    assert(theron_v1_scene_cold_bus_read(&b,0x2006,&v));
    assert(theron_v1_scene_cold_bus_read(&b,0x2007,&v));
    /* The post-scan continuation retains the foreground caller. */
    TheronV1ColdCpu post={.pc=jp ? 0x5972 : 0x58f8,.sp=0xc0};
    frame(ram,post.sp,0,jp ? 0x5949 : 0x58cf);
    frame(ram,post.sp,4,jp ? 0x575a : 0x56e0);
    frame(ram,post.sp,6,0x3a79); frame(ram,post.sp,8,0x4315);
    frame(ram,post.sp,10,0x42bc); frame(ram,post.sp,12,0x429c); frame(ram,post.sp,14,0x4d60);
    assert(theron_v1_scene_cold_bus_write(&b,0x4fde,0));
    assert(step(&b,&post)==5); assert(step(&b,&post)==2);
    assert(post.pc==(jp ? 0x5977 : 0x58fd));
    post.pc=jp ? 0x5972 : 0x58f8;
    assert(theron_v1_scene_cold_bus_write(&b,0x4fde,1));
    assert(step(&b,&post)==5); assert(step(&b,&post)==4);
    assert(step(&b,&post)==5 && post.pc==(jp ? 0x597d : 0x5903));
    /* Keep this caller-path exercise isolated from subsequent fixtures. */
    uint8_t ram_snapshot[8192], *cd_snapshot=malloc(262144), vdc_snapshot[sizeof vdc];
    assert(cd_snapshot);
    memcpy(ram_snapshot,ram,8192); memcpy(cd_snapshot,cd,262144);
    memcpy(vdc_snapshot,vdc,sizeof vdc);
    TheronV1ColdCpu call=post;
    assert(step(&b,&post)==7 && post.pc==(jp ? 0x553f : 0x54c5));
    post=call; post.pc=jp ? 0x5977 : 0x58fd;
    assert(step(&b,&post)==7 && post.pc==(jp ? 0x5141 : 0x510b));
    for (unsigned i=0;i<64u && post.pc!=(jp ? 0x514d : 0x5117);i++)
        (void)step(&b,&post);
    /* The wrapper leaves the two descriptor bytes above its caller. */
    assert(post.pc==(jp ? 0x514d : 0x5117) && post.sp==0xbc);
    assert(step(&b,&post)==5);

    /* Post-11 second pair and gate retain the outer foreground frame. */
    TheronV1ColdCpu gate={.pc=jp ? 0x555d : 0x54e3,.sp=0xc0};
    frame(ram,gate.sp,0,jp ? 0x5982 : 0x5908);
    frame(ram,gate.sp,2,jp ? 0x5949 : 0x58cf);
    frame(ram,gate.sp,6,jp ? 0x575a : 0x56e0);
    frame(ram,gate.sp,8,0x3a79); frame(ram,gate.sp,10,0x4315);
    frame(ram,gate.sp,12,0x42bc); frame(ram,gate.sp,14,0x429c); frame(ram,gate.sp,16,0x4d60);
    assert(theron_v1_scene_cold_bus_write(&b,0x4f9c,1));
    assert(step(&b,&gate)==7); assert(step(&b,&gate)==2);
    assert(step(&b,&gate)==7 && gate.pc==(jp ? 0x553f : 0x54c5));
    unsigned pair_steps=0;
    while (gate.pc!=(jp ? 0x5565 : 0x54eb) && pair_steps++<20u) (void)step(&b,&gate);
    assert(gate.pc==(jp ? 0x5565 : 0x54eb));
    assert(step(&b,&gate)==7 && gate.pc==(jp ? 0x54b3 : 0x5439));
    assert(step(&b,&gate)==7);
    ram[0x1c3]^=1; unsigned bad_cycles;
    assert(theron_v1_native_loaded_entry_step(&b,&gate,&bad_cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1c3]^=1;
    memcpy(ram,ram_snapshot,8192); memcpy(cd,cd_snapshot,262144);
    memcpy(vdc,vdc_snapshot,sizeof vdc); free(cd_snapshot);
    /* The direct retry-work caller has a single return word below
     * the selected-advance frame, followed by the foreground parent. */
    frame(ram,initial.sp,6,jp ? 0x5087 : 0x507a);
    frame(ram,initial.sp,8,jp ? 0x5971 : 0x58f7);
    frame(ram,initial.sp,10,jp ? 0x5949 : 0x58cf);
    frame(ram,initial.sp,14,jp ? 0x575a : 0x56e0);
    frame(ram,initial.sp,16,0x3a79);
    frame(ram,initial.sp,18,0x4315);
    frame(ram,initial.sp,20,0x42bc);
    frame(ram,initial.sp,22,0x429c);
    frame(ram,initial.sp,24,0x4d60);
    assert(theron_v1_scene_cold_bus_write(&b,0x4fde,0));
    c=initial;
    assert(step(&b,&c)==5 && (c.p&2));
    assert(step(&b,&c)==2 && c.pc==(jp ? 0x5152 : 0x511c));
    assert(step(&b,&c)==8 && c.pc==(jp ? 0x51b3 : 0x517d));
    /* The delay callee retains the same shorter caller below its JSR. */
    assert(theron_v1_scene_cold_bus_write(&b,0x4fde,1));
    c=initial;
    assert(step(&b,&c)==5);
    assert(step(&b,&c)==4);
    assert(step(&b,&c)==2);
    assert(step(&b,&c)==7 && c.pc==0x4f66);
    assert(step(&b,&c)==3 && c.sp==0xdd);
    c=initial; ram[0x1e9]^=1; unsigned rejected;
    assert(theron_v1_native_loaded_entry_step(&b,&c,&rejected)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1e9]^=1;
    /* The display call keeps the saved descriptor above the index
     * return and the direct foreground caller. */
    uint8_t stack_copy[256];
    for (unsigned i=0;i<256;i++) stack_copy[i]=ram[0x100u+i];
    TheronV1ColdCpu display={.pc=jp ? 0x51b3 : 0x517d,.sp=0xe0};
    frame(ram,display.sp,0,jp ? 0x5153 : 0x511d);
    frame(ram,display.sp,4,jp ? 0x5131 : 0x50fc);
    frame(ram,display.sp,6,jp ? 0x5117 : 0x50e5);
    frame(ram,display.sp,8,jp ? 0x5087 : 0x507a);
    frame(ram,display.sp,10,jp ? 0x5971 : 0x58f7);
    frame(ram,display.sp,12,jp ? 0x5949 : 0x58cf);
    frame(ram,display.sp,16,jp ? 0x575a : 0x56e0);
    frame(ram,display.sp,18,0x3a79); frame(ram,display.sp,20,0x4315);
    frame(ram,display.sp,22,0x42bc); frame(ram,display.sp,24,0x429c);
    frame(ram,display.sp,26,0x4d60);
    assert(step(&b,&display)==7 && display.pc==(jp ? 0x5c77 : 0x5bf5));
    for (unsigned i=0;i<64 && display.pc!=(jp ? 0x51b6 : 0x5180);i++)
        assert(step(&b,&display)>0);
    assert(display.pc==(jp ? 0x51b6 : 0x5180) && display.sp==0xe0);
    assert(step(&b,&display)==7 && display.pc==(jp ? 0x5d0e : 0x5c8c));
    /* The second display call has its own return above the saved descriptor.
     * Exercise both the expired and non-expired toggle count. */
    assert(theron_v1_scene_cold_bus_write(&b,0x4fd1,2));
    TheronV1ColdCpu toggle={.pc=jp ? 0x51b6 : 0x5180,.sp=0xe0};
    assert(step(&b,&toggle)==7 && toggle.pc==(jp ? 0x5d0e : 0x5c8c));
    assert(step(&b,&toggle)==7 && toggle.pc==(jp ? 0x5c88 : 0x5c06));
    assert(step(&b,&toggle)==7 && !(toggle.p&2));
    assert(step(&b,&toggle)==2);
    assert(step(&b,&toggle)==7 && toggle.pc==(jp ? 0x5d11 : 0x5c8f));
    assert(step(&b,&toggle)==2 && toggle.pc==(jp ? 0x5d13 : 0x5c91));
    assert(theron_v1_scene_cold_bus_write(&b,0x4fd1,1));
    assert(theron_v1_scene_cold_bus_write(&b,0x4fd2,0));
    toggle=(TheronV1ColdCpu){.pc=jp ? 0x51b6 : 0x5180,.sp=0xe0};
    assert(step(&b,&toggle)==7); assert(step(&b,&toggle)==7);
    for (unsigned i=0;i<16 && toggle.pc!=(jp ? 0x5ca7 : 0x5c25);i++)
        assert(step(&b,&toggle)>0);
    assert(toggle.pc==(jp ? 0x5ca7 : 0x5c25));
    assert(step(&b,&toggle)==2 && toggle.a==0xf0);
    /* The third display call saves A/X/Y and polls the live joy reader. */
    TheronV1ColdCpu wait={.pc=jp ? 0x51b9 : 0x5183,.sp=0xe0,.a=0x12,.x=0x34,.y=0x56};
    assert(step(&b,&wait)==7 && wait.pc==(jp ? 0x5d32 : 0x5cb0));
    assert(step(&b,&wait)==3); assert(step(&b,&wait)==3); assert(step(&b,&wait)==3);
    assert(step(&b,&wait)==7 && wait.pc==0xe063);
    /* Resume the source caller after the joy subroutine returns. */
    wait.pc=jp ? 0x5d38 : 0x5cb6; wait.sp=0xdb;
    assert(theron_v1_scene_cold_bus_write(&b,0x2228,0));
    assert(step(&b,&wait)==5); assert(step(&b,&wait)==2);
    assert(step(&b,&wait)==4); assert(step(&b,&wait)==4); assert(step(&b,&wait)==4);
    assert(step(&b,&wait)==7 && wait.pc==(jp ? 0x51bc : 0x5186));
    assert(wait.a==0x12 && wait.x==0x34 && wait.y==0x56 && wait.sp==0xe0);
    /* The fourth display call reaches the same toggle service directly. */
    assert(step(&b,&wait)==7 && wait.pc==(jp ? 0x5ca7 : 0x5c25));
    assert(step(&b,&wait)==2 && wait.a==0xf0);
    assert(step(&b,&wait)==5);
    assert(step(&b,&wait)==4 && wait.pc==(jp ? 0x5cb3 : 0x5c31));
    assert(step(&b,&wait)==7 && wait.pc==(jp ? 0x53e8 : 0x536e));
    /* The graphics service saves X after inserting the live descriptor. */
    for (unsigned i=0;i<12;i++) assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x5402 : 0x5388));
    for (unsigned i=0;i<1000000 && wait.pc!=(jp ? 0x5cb6 : 0x5c34);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x5cb6 : 0x5c34) && wait.sp==0xde);
    assert(step(&b,&wait)==5);
    /* The selected display's byte stream retains the toggle caller
     * below its saved X/Y, through the nested address helper. */
    for (unsigned i=0;i<100000 && wait.pc!=(jp ? 0x550c : 0x5492);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x550c : 0x5492));
    assert(step(&b,&wait)==2);
    for (unsigned i=0;i<1000 && wait.pc!=(jp ? 0x5cd5 : 0x5c53);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x5cd5 : 0x5c53));
    assert(step(&b,&wait)==4); assert(step(&b,&wait)==4);
    assert(step(&b,&wait)==2); assert(step(&b,&wait)==4);
    for (unsigned i=0;i<5000000 && wait.pc!=(jp ? 0x54b3 : 0x5439);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x54b3 : 0x5439));
    assert(step(&b,&wait)==7);
    for (unsigned i=0;i<1000 && wait.pc!=(jp ? 0x54ef : 0x5475);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x54ef : 0x5475));
    assert(step(&b,&wait)>0);
    assert(step(&b,&wait)==3);
    assert(step(&b,&wait)==7 && wait.pc==0x4f7a);
    assert(step(&b,&wait)==3);
    for (unsigned i=0;i<100000 && wait.pc!=(jp ? 0x54f4 : 0x547a);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x54f4 : 0x547a));
    assert(step(&b,&wait)==8);
    /* Finish the row upload and the remaining graphics rows. */
    for (unsigned i=0;i<5000000 && wait.pc!=(jp ? 0x5ce6 : 0x5c64);i++)
        assert(step(&b,&wait)>0);
    assert(wait.pc==(jp ? 0x5ce6 : 0x5c64));
    for (unsigned i=0;i<8;i++) assert(step(&b,&wait)>0);
    /* Selector-11 retains its saved stream pointer between the indexed
     * service and the mapped stage caller. Follow the actual source path
     * through the callback, VDC setup, upload and row stride. */
    TheronV1ColdCpu resumed={.pc=jp ? 0x54b3 : 0x5439,.sp=0xd0,.p=0};
    frame(ram,resumed.sp,0,jp ? 0x5567 : 0x54ed);
    frame(ram,resumed.sp,2,jp ? 0x5982 : 0x5908);
    frame(ram,resumed.sp,4,jp ? 0x5949 : 0x58cf);
    frame(ram,resumed.sp,6,0x004f);
    frame(ram,resumed.sp,8,jp ? 0x575a : 0x56e0);
    frame(ram,resumed.sp,10,0x3a79);
    frame(ram,resumed.sp,12,0x4670);
    frame(ram,resumed.sp,14,0x42bc);
    frame(ram,resumed.sp,16,0x429c);
    frame(ram,resumed.sp,18,0x4d60); frame(ram,resumed.sp,20,0x401d);
    assert(theron_v1_scene_cold_bus_write(&b,0x4fb8,2));
    assert(theron_v1_scene_cold_bus_write(&b,0x4fbb,0));
    assert(theron_v1_scene_cold_bus_write(&b,0x4fbc,0x4f));
    assert(theron_v1_scene_cold_bus_write(&b,0x4f03,1));
    assert(theron_v1_scene_cold_bus_write(&b,0x4fd4,1));
    assert(theron_v1_scene_cold_bus_write(&b,0x4f9c,1));
    TheronV1ColdCpu good=resumed;
    unsigned bad;
    ram[0x1d3]^=1;
    assert(theron_v1_native_loaded_entry_step(&b,&resumed,&bad)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1d3]^=1;
    bool saw_callback=false,saw_upload=false,saw_stride=false;
    for (unsigned i=0;i<5000000 && resumed.pc!=(jp ? 0x5568 : 0x54ee);i++) {
        saw_callback |= resumed.pc==0x4f7a;
        saw_upload |= resumed.pc==(jp ? 0x53d8 : 0x535e);
        saw_stride |= resumed.pc==(jp ? 0x5251 : 0x5213);
        assert(step(&b,&resumed)>0);
    }
    assert(resumed.pc==(jp ? 0x5568 : 0x54ee) && resumed.sp==(uint8_t)(good.sp+2u));
    assert(saw_callback && saw_upload && saw_stride);
    /* Return through the selector and resume the saved stream pointer. */
    assert(step(&b,&resumed)==7 && resumed.pc==(jp ? 0x5983 : 0x5909));
    assert(step(&b,&resumed)==7 && resumed.pc==(jp ? 0x594a : 0x58d0));
    assert(step(&b,&resumed)==4 && resumed.pc==(jp ? 0x5919 : 0x589f));
    assert(step(&b,&resumed)==2 && resumed.a==12);
    assert(step(&b,&resumed)==4);
    assert(step(&b,&resumed)==4 && resumed.pc==(jp ? 0x582c : 0x57b2));
    for (unsigned i=0;i<20 && resumed.pc!=(jp ? 0x5800 : 0x5786);i++)
        assert(step(&b,&resumed)>0);
    assert(resumed.pc==(jp ? 0x5800 : 0x5786));
    assert(step(&b,&resumed)==7);
    /* $4671 returns to the source stage advance with the banked
     * $42BC/$429C frames still active. Follow the pointer and bank call. */
    TheronV1ColdCpu restart={.pc=0x40f9,.sp=0xc0,.p=0};
    frame(ram,restart.sp,0,0x42bc); frame(ram,restart.sp,2,0x429c);
    frame(ram,restart.sp,4,0x4d60); frame(ram,restart.sp,6,0x401d);
    assert(theron_v1_scene_cold_bus_write(&b,0x201c,0xfe));
    assert(theron_v1_scene_cold_bus_write(&b,0x201d,0x60));
    ram[0x1c1]^=1; unsigned invalid_restart;
    assert(theron_v1_native_loaded_entry_step(&b,&restart,&invalid_restart)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1c1]^=1;
    assert(step(&b,&restart)==2 && restart.a==3);
    assert(step(&b,&restart)==4 && restart.pc==0x40e4);
    for (unsigned i=0;i<20 && restart.pc!=0x40cc;i++) assert(step(&b,&restart)>0);
    uint8_t low,high;
    assert(restart.pc==0x40cc && theron_v1_scene_cold_bus_read(&b,0x201c,&low) &&
        theron_v1_scene_cold_bus_read(&b,0x201d,&high) && low==1 && high==0x61);
    for (unsigned i=0;i<10 && restart.pc!=0x40cf;i++) assert(step(&b,&restart)>0);
    assert(restart.pc==0x40cf && b.mpr[3]==0x81);
    b.mpr[3]=0x68;

    assert(theron_v1_scene_cold_bus_write(&b,0x4fb8,2));
    /* World-choice stream: the two saved X/Y bytes precede the
     * choice caller. This is the live $550C stack layout. */
    TheronV1ColdCpu world={.pc=jp ? 0x550c : 0x5492,.sp=0xe5};
    frame(ram,world.sp,0,jp ? 0x5d0c : 0x5c8a);
    frame(ram,world.sp,2,jp ? 0x5cd4 : 0x5c52);
    frame(ram,world.sp,6,jp ? 0x5b5e : 0x5adc);
    frame(ram,world.sp,8,jp ? 0x5b46 : 0x5ac4);
    frame(ram,world.sp,12,jp ? 0x578a : 0x5710);
    frame(ram,world.sp,18,0x4315);
    frame(ram,world.sp,20,0x42bc); frame(ram,world.sp,22,0x429c);
    frame(ram,world.sp,24,0x4d60);
    assert(step(&b,&world)==2);
    world.pc=jp ? 0x550c : 0x5492;
    ram[0x1ecu]^=1; unsigned invalid_cycles;
    assert(theron_v1_native_loaded_entry_step(&b,&world,&invalid_cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1ecu]^=1;
    for (unsigned i=0;i<256;i++) ram[0x100u+i]=stack_copy[i];
    c=initial; ram[0x1e3]^=1; unsigned n;
    assert(theron_v1_native_loaded_entry_step(&b,&c,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1e3]^=1;
    cd[(0x80u-0x68u)*8192u+(0x4f66u&0x1fffu)]^=1;
    c=initial; c.pc=jp ? 0x5158 : 0x5122; c.p=0;
    assert(step(&b,&c)==7 && c.pc==0x4f66);
    assert(theron_v1_native_loaded_entry_step(&b,&c,&n)==THERON_LOADED_ENTRY_INVALID);
    /* The bank-$80 stage calls the physical pad reader and branches on
     * the live pad result. Preserve the mapped root below its JSR. */
    b.mpr[3]=0x81;
    TheronV1ColdCpu pad={.pc=0x4862,.sp=0xc0,.p=0};
    frame(ram,pad.sp,0,0x42bc); frame(ram,pad.sp,2,0x429c);
    frame(ram,pad.sp,4,0x4d60); frame(ram,pad.sp,6,0x401d);
    assert(step(&b,&pad)==7 && pad.pc==0xe063 && pad.sp==0xbe);
    assert(step(&b,&pad)==4 && pad.pc==0xe49a);
    /* Verify the source return whitelist with the actual JSR frame. */
    pad.pc=0xe503;
    assert(step(&b,&pad)==7 && pad.pc==0x4865 && pad.sp==0xc0);
    assert(theron_v1_scene_cold_bus_write(&b,0x2228,0));
    assert(step(&b,&pad)==5 && pad.pc==0x4868 && (pad.p&2));
    assert(step(&b,&pad)==2); assert(step(&b,&pad)==2);
    assert(step(&b,&pad)==2 && pad.pc==0x486c);
    assert(step(&b,&pad)==2 && pad.a==0x95);
    assert(step(&b,&pad)==4); assert(step(&b,&pad)==2 && pad.a==0x48);
    assert(step(&b,&pad)==4 && pad.pc==0x4874);
    pad.pc=0x4865;
    assert(theron_v1_scene_cold_bus_write(&b,0x2228,1));
    assert(step(&b,&pad)==5 && !(pad.p&2));
    assert(step(&b,&pad)==2); assert(step(&b,&pad)==2);
    assert(step(&b,&pad)==4 && pad.pc==0x487e);
    pad.pc=0x4862; ram[0x1c1]^=1; unsigned invalid_pad;
    assert(theron_v1_native_loaded_entry_step(&b,&pad,&invalid_pad)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1c1]^=1;
    b.mpr[3]=0x68;
    b.mpr[3]=0x81;
    TheronV1ColdCpu subq={.pc=0x4874,.sp=0xc0,.p=0};
    frame(ram,subq.sp,0,0x42bc); frame(ram,subq.sp,2,0x429c);
    frame(ram,subq.sp,4,0x4d60); frame(ram,subq.sp,6,0x401d);
    assert(step(&b,&subq)==7 && subq.pc==0xe01e && subq.sp==0xbe);
    unsigned cycles=0;
    assert(theron_v1_syscard_cdda_pause_prefix_step(&b,&subq,&cycles)==
        THERON_CDDA_PAUSE_PREFIX_STEP && cycles==4 && subq.pc==0xefbf);
    for (unsigned i=0;i<80 && subq.pc!=0xe900;i++) {
        TheronV1CddaPausePrefixResult r=
            theron_v1_syscard_cdda_pause_prefix_step(&b,&subq,&cycles);
        assert(r==THERON_CDDA_PAUSE_PREFIX_STEP || r==THERON_CDDA_PAUSE_PREFIX_SUBQ);
    }
    assert(subq.pc==0xe900 &&
        theron_v1_syscard_cdda_pause_context(&b,subq.sp,2));
    /* Simulate the completed handshake, keeping the real caller frame. */
    subq.sp=0xbe; subq.pc=0xeff0;
    assert(theron_v1_syscard_cdda_pause_continue_step(&b,&subq,&cycles)==
        THERON_CDDA_PAUSE_CONTINUE_DONE && cycles==7 && subq.pc==0x4877);
    assert(theron_v1_scene_cold_bus_write(&b,0x4895,0));
    assert(step(&b,&subq)==5 && (subq.p&2u));
    assert(step(&b,&subq)==4 && subq.pc==0x4862);
    subq.pc=0x4877;
    assert(theron_v1_scene_cold_bus_write(&b,0x4895,1));
    assert(step(&b,&subq)==5 && !(subq.p&2u));
    assert(step(&b,&subq)==2 && subq.pc==0x487c);
    assert(step(&b,&subq)==4 && subq.pc==0x488b);
    subq.pc=0x4874; ram[0x1c1]^=1;
    assert(theron_v1_native_loaded_entry_step(&b,&subq,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1c1]^=1;
    b.mpr[3]=0x68;
    b.mpr[3]=0x81;
    TheronV1ColdCpu fade={.pc=0x487e,.sp=0xc0,.p=0};
    frame(ram,fade.sp,0,0x42bc); frame(ram,fade.sp,2,0x429c);
    frame(ram,fade.sp,4,0x4d60); frame(ram,fade.sp,6,0x401d);
    assert(step(&b,&fade)==2 && fade.a==12);
    assert(step(&b,&fade)==7 && fade.pc==0xe02d);
    unsigned fc;
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_STEP && fc==4);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_STEP && fc==2);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_STEP && fc==5);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_RETURN &&
        fc==7 && fade.pc==0x4883);
    assert(step(&b,&fade)==2 && fade.x==0x14);
    assert(step(&b,&fade)==7 && fade.pc==0x4b2d);
    assert(step(&b,&fade)==3); assert(step(&b,&fade)==3);
    assert(step(&b,&fade)==2 && fade.a==0xff);
    assert(step(&b,&fade)==2 && fade.x==0xff);
    assert(step(&b,&fade)==2 && fade.x==0xfe);
    assert(step(&b,&fade)==4 && fade.pc==0x4b33);
    fade.pc=0x4b36; fade.a=1;
    assert(step(&b,&fade)==2 && fade.a==0);
    assert(step(&b,&fade)==2 && fade.pc==0x4b39);
    assert(step(&b,&fade)==4); assert(step(&b,&fade)==4);
    assert(step(&b,&fade)==7 && fade.pc==0x4888);
    assert(step(&b,&fade)==2 && fade.x==0x13);
    assert(step(&b,&fade)==4 && fade.pc==0x4885);
    fade.pc=0x488b;
    assert(step(&b,&fade)==7 && fade.pc==0xe018);
    assert(theron_v1_syscard_cdda_pause_caller(&b,fade.sp,0));
    fade.pc=0x488e; fade.sp=0xc0; fade.a=0xff;
    assert(step(&b,&fade)==2 && fade.a==0);
    assert(step(&b,&fade)==7 && fade.pc==0xe02d);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_STEP);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_STEP);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_STEP);
    assert(theron_v1_syscard_cdda_fade_step(&b,&fade,&fc)==THERON_CDDA_FADE_RETURN &&
        fade.pc==0x4892);
    assert(step(&b,&fade)==4 && fade.pc==0x40f1);
    assert(step(&b,&fade)==2 && fade.a==1 && fade.pc==0x40f3);
    assert(step(&b,&fade)==4 && fade.pc==0x40e4);
    for (unsigned i=0;i<8 && fade.pc!=0x40cc;i++)
        assert(step(&b,&fade)>0);
    assert(fade.pc==0x40cc);
    /* The live cold-start stage can return with an empty root stack. */
    fade.pc=0x40f1; fade.sp=0xff;
    assert(step(&b,&fade)==2 && fade.pc==0x40f3);
    for (unsigned i=0;i<8 && fade.pc!=0x40cc;i++)
        assert(step(&b,&fade)>0);
    assert(fade.pc==0x40cc);
    fade.sp=0xc0;
    fade.pc=0x40f1; ram[0x1c3]^=1;
    assert(theron_v1_native_loaded_entry_step(&b,&fade,&fc)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1c3]^=1;
    fade.pc=0x4b33; fade.sp=0xbc; ram[0x1bf]^=1;
    assert(theron_v1_native_loaded_entry_step(&b,&fade,&fc)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1bf]^=1;
    /* Follow the top-level sentinel through the next mapped selector.
     * The bank-$81 stream byte comes from the authenticated track. */
    size_t stream_user=base+0x6000u;
    cd[(0x81u-0x68u)*8192u]=track[stream_user/2048u*2352u+16u+stream_user%2048u];
    assert(theron_v1_scene_cold_bus_write(&b,0x201c,0xff));
    assert(theron_v1_scene_cold_bus_write(&b,0x201d,0x5f));
    TheronV1ColdCpu loop={.pc=0x40f1,.sp=0xff,.p=0};
    for (unsigned i=0;i<32 && loop.pc!=0x40cc;i++) assert(step(&b,&loop)>0);
    assert(loop.pc==0x40cc && loop.sp==0xff);
    for (unsigned i=0;i<16 && loop.pc!=0x40cf;i++) assert(step(&b,&loop)>0);
    assert(loop.pc==0x40cf && loop.sp==0xff && b.mpr[3]==0x81);
    assert(step(&b,&loop)==7 && loop.pc==0xe063 && loop.sp==0xfd);
    /* The pad service is tested separately. Resume at its actual return. */
    loop.pc=0x40d2; loop.sp=0xff;
    assert(theron_v1_scene_cold_bus_write(&b,0x2228,0));
    for (unsigned i=0;i<12 && loop.pc!=0x40e1;i++) assert(step(&b,&loop)>0);
    assert(loop.pc==0x40e1 && loop.x==0);
    assert(step(&b,&loop)==7 && loop.pc==0x41c5 && loop.sp==0xff);
    b.mpr[3]=0x68;
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original JP/US selected delay branches, register stack and source guards");
}
