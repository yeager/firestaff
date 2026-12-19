#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_far_return.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t route_read(void *ctx,uint16_t addr)
{
    uint8_t v=0;
    assert(theron_v1_scene_cold_bus_read(ctx,addr,&v));
    return v;
}
static void route_write(void *ctx,uint16_t addr,uint8_t v)
{
    assert(theron_v1_scene_cold_bus_write(ctx,addr,v));
}
static void run(const char *path, bool jp)
{
        FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
        long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
        uint8_t *track=malloc((size_t)len), *ram=calloc(1,8192), *cd=calloc(1,262144);
        uint8_t backup[2048]={0}; assert(track && ram && cd);
        assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
        bool iso=!jp && (size_t)len%2048u==0;
        const char *md5=jp?THERON_TRACK02_MD5_JP_BIN:
            iso?THERON_TRACK02_MD5_US_ISO:THERON_TRACK02_MD5_US_BIN;
        size_t user=jp?0x81800u:0x82000u, raw=(user/2048u)*2352u+16u+user%2048u, ignored;
        if (iso) {
            assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)len,md5));
            memcpy(cd,track+user-225u*2048u,24u*2048u);
        } else assert(theron_v1_track02_copy_raw_user_data_range(track,(size_t)len,md5,
            raw,24u*2048u,cd,262144,&ignored)==THERON_TRACK02_SIGNAL_OK);
        TheronV1StartupFarSource far_source={0};
        assert(theron_v1_startup_far_source_read(track,(size_t)len,md5,&far_source));
        free(track);
        TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
        TheronV1SceneColdMappedBus bus;
        const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        cd[0x36]=jp?0x4a:0x50;
        ram[0x1f9]=jp?0x21:0x27; ram[0x1fa]=0x46; ram[0x1fb]=0x69;
        ram[0x1fc]=jp?0x04:0x07; ram[0x1fd]=0x42; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
        TheronV1ColdCpu c={.pc=jp?0xcb9a:0xcbad,.sp=0xf8,.a=0x5a,.p=0x02},before=c;
        unsigned n=0,steps=0;
        ram[0x1fc]^=1;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1;
        uint16_t call=c.pc;
        uint8_t *op=cd+2*8192+(call&8191);
        *op^=1;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); *op^=1;
        do {
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
            assert(n>0 && ++steps<100);
        } while(c.pc!=call+4);
        assert(c.sp==0xf6 && c.a==0x5a);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==call+6 && c.sp==0xf6 && ram[0xbb]==0x5a && n==4);
        printf("%s startup trampoline PASS (%u steps)\n",jp?"JP":"US",steps);
        /* Exercise both early returns and the nested far call with constructed
         * condition values. The code and the trampoline are from Track 02. */
        const uint8_t first[]={0,1,1,1},second[]={0,1,0,0},kind[]={0,0,4,3};
        for (unsigned scenario=0;scenario<4;scenario++) {
            c=(TheronV1ColdCpu){.pc=call+6u,.sp=0xf6,.p=2};
            ram[0x1f7]=jp?0x77:0x7d; ram[0x1f8]=0x45;
            ram[0xdf7+(jp?0:1)]=first[scenario];
            ram[0xdf9+(jp?0:1)]=second[scenario]; ram[0xda]=kind[scenario];
            before=c; ram[0x1fc]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
            size_t nextop=2u*8192u+((call+6u)&8191u);
            cd[nextop]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            cd[nextop]^=1u;
            steps=0;
            uint16_t endpoint=scenario!=3?(jp?0x4578:0x457e):(jp?0x45dd:0x45e3);
            do {
                uint16_t pc=c.pc;
                int r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
                if (r!=THERON_LOADED_ENTRY_STEP)
                    fprintf(stderr,"target %s scenario=%u pc=%04x sp=%02x step=%u result=%d\n",
                        jp?"JP":"US",scenario,pc,c.sp,steps,r);
                assert(r==THERON_LOADED_ENTRY_STEP);
                assert(n && ++steps<16);
            } while (c.pc!=endpoint);
            if (scenario!=3) assert(c.sp==0xf8);
            else {
                assert(c.sp==0xf4 && ram[0xba]==kind[scenario]);
                assert(ram[0x1f5]==(jp?0xb7:0xca) && ram[0x1f6]==0xcb);
            }
        }
        /* A constructed short trampoline save area exercises the reverse TDD.
         * The code itself comes from the authenticated Track 02 bank. */
        {
        uint16_t base=jp?0x4578u:0x457eu;
        c=(TheronV1ColdCpu){.pc=base,.sp=0xf8,.a=0x5a,.y=3,.x=7,.p=0};
        ram[0xd6]=0x0e; ram[0x30d]=4;
        before=c; ram[0x1fc]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
        size_t op=base&8191u;
        cd[op]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        cd[op]^=1u;
        const unsigned offsets[]={0,2,4,6,9,12,13,14,16,19,21,22,25,27,34,36,38};
        const unsigned ticks[]={4,4,4,5,5,2,2,2,5,4,2,5,4,41,4,4,7};
        for (unsigned j=0;j<sizeof offsets/sizeof *offsets;j++) {
            assert(c.pc==base+offsets[j]);
            if (offsets[j]==27u) {
                uint8_t length=cd[op+0x20u]; cd[op+0x20u]=0;
                before=c;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c)); cd[op+0x20u]=length;
            }
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
            assert(n==ticks[j]);
        }
        assert(c.pc==(jp?0x4622u:0x4628u) && c.sp==0xfa &&
            c.a==0x5a && c.x==7 && c.y==3 && ram[0xd6]==9);
        }
        /* The nested target is mapped in bank $6C. Construct the paired far
         * frames and execute the original regional source through its handoff. */
        for (unsigned target=0;target<2;target++) {
        bool clear=target==0;
        bus.mpr[6]=0x6c;
        ram[0x1f2]=jp?0x21:0x27; ram[0x1f3]=0x46; ram[0x1f4]=0x6a;
        ram[0x1f5]=clear?(jp?0xb9:0xcc):(jp?0xc3:0xd6); ram[0x1f6]=0xcb;
        ram[0x1f7]=jp?0x77:0x7d; ram[0x1f8]=0x45;
        ram[0x1f9]=jp?0x21:0x27; ram[0x1fa]=0x46; ram[0x1fb]=0x69;
        ram[0x1fc]=jp?0x04:0x07; ram[0x1fd]=0x42; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
        uint16_t entry=clear?0xd3d7:0xd4e4;
        c=(TheronV1ColdCpu){.pc=entry,.sp=0xf1,.a=0x5a,.x=7,.y=3,.p=0};
        before=c;
        for (unsigned i=0x1f2;i<=0x1ff;i++) {
            ram[i]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[i]^=1u;
        }
        size_t src=4u*8192u+(entry&8191u); cd[src]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        cd[src]^=1u;
        if (clear) ram[0x93f+(jp?0:1)+7]=0xff;
        uint16_t stop=clear?0xd3e4:0xd4ea;
        unsigned steps=0;
        do {
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
            assert(n && ++steps<100);
        } while (c.pc!=stop);
        if (clear) assert(steps==8 && c.sp==0xf1 && !c.a && c.x==7 && c.y==7 &&
            ram[0x8a]==(jp?0x3f:0x40) && ram[0x8b]==0x29 && !ram[0x946]);
        else assert(steps==34 && c.sp==0xef && ram[0xbb]==7 &&
            ram[0x1f0]==(jp?0x77:0x7d) && ram[0x1f1]==0x45);
        /* Continue the nested target using the source bytes and a controlled pointer. */
        c=(TheronV1ColdCpu){.pc=clear?0xd3e4:0xd4ea,.sp=clear?0xf1:0xef,.a=0x5a,.x=7,.y=7};
        if (clear) ram[0xd16+(jp?0:1)]=0xff;
        stop=clear?(jp?0x4622:0x4628):(jp?0x5b40:0x5b42);
        steps=0;
        do {
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
            if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"nested %s clear=%d pc=%04x sp=%02x p=%02x steps=%u\n",jp?"JP":"US",clear,c.pc,c.sp,c.p,steps);
            assert(r==THERON_LOADED_ENTRY_STEP);
            assert(n && ++steps<4000);
        } while (c.pc!=stop);
        if (clear) assert(steps==3674 && c.sp==0xf3 && ram[0x8a]==(jp?0x13:0x14) &&
            ram[0x8b]==0x2d && !ram[0xd16+(jp?0:1)] && (c.p&3)==3);
        else assert(steps==17 && c.sp==0xed && ram[0x1ee]==0x0f &&
            ram[0x1ef]==0xd5 && ram[0x94c-(jp?1:0)+7]==1 && ram[0x950-(jp?1:0)+7]==2 &&
            ram[0x954-(jp?1:0)+7]==0xff && ram[0x968-(jp?1:0)+7]==0xff && ram[0x96c-(jp?1:0)+7]==0xff);
        /* The indexed target calls the original regional slot search. */
        if (!clear) {
            TheronV1ColdCpu initial=c;
            uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
            before=c; ram[0x1ee]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1ee]^=1u;
            cd[(jp?0x5b40u:0x5b42u)&8191u]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); cd[(jp?0x5b40u:0x5b42u)&8191u]^=1u;
            bus.mpr[6]=0x6b;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); bus.mpr[6]=0x6c;
            /* The US search returns to the original tile helper twice. */
            {
                const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0xc3:0xd6,0xcb,
                    jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
                memcpy(ram+0x1f0,frame,sizeof frame);
                c=(TheronV1ColdCpu){.pc=0xd510,.sp=0xef,.p=0x80};
                before=c; ram[0x1f0]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c)); ram[0x1f0]^=1u;
                size_t at=4u*8192u+(0xd510u&8191u);
                cd[at]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c)); cd[at]^=1u;
                unsigned count=0,calls=0;
                while(c.pc!=(jp?0x4578u:0x457eu)) {
                    if(c.pc==(jp?0x4661u:0x4667u)) ++calls;
                    int r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
                    if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"post-find pc=%04x sp=%02x count=%u\n",c.pc,c.sp,count);
                    assert(r==THERON_LOADED_ENTRY_STEP);
                    assert(n && ++count<10000);
                }
                assert(c.sp==0xf1 && calls==2 && !c.x);
            }
            for (unsigned found=0;found<2;found++) {
                memcpy(ram,saved,sizeof saved); c=initial;
                c.x=0x47; c.a=0x44;
                ram[0xda]=found?2:0;
                ram[0x949-(jp?1:0)]=0x44; ram[0x979-(jp?1:0)]=1; ram[0x97d-(jp?1:0)]=0;
                unsigned count=0;
                while(c.pc!=0xd510u) {
                    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
                    assert(n && ++count<100);
                }
                assert(c.sp==0xef && c.x==0x47 && c.a==(found?1:0xff));
            }
        }
        }
        /* Both nested descriptors return through the reverse TDD with
         * bank $6C still mapped. The saved $6A is restored by $4622/$4628. */
        for (unsigned kind=0;kind<2;kind++) {
            bus.mpr[6]=0x6c;
            const uint8_t frame[]={jp?0x21:0x27,0x46,0x6a,
                kind?(jp?0xc3:0xd6):(jp?0xb9:0xcc),0xcb,
                jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
                jp?0x04:0x07,0x42,0x3f,0x40};
            memcpy(ram+0x1f2,frame,sizeof frame);
            ram[0xd6]=0x10; ram[0x30f]=4;
            for(unsigned i=0;i<4;i++) ram[0x30e - i]=(uint8_t)(0x90+i);
            c=(TheronV1ColdCpu){.pc=jp?0x4578:0x457e,.sp=0xf1,
                .a=0x5a,.x=7,.y=0x0e,.p=0};
            before=c;
            for(unsigned i=0;i<sizeof frame;i++) {
                ram[0x1f2+i]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c)); ram[0x1f2+i]^=1u;
            }
            unsigned count=0;
            while(c.pc!=(jp?0x4622u:0x4628u)) {
                if(c.pc==(jp?0x4593u:0x4599u)) {
                    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
                    assert(n==41);
                    for(unsigned i=0;i<4;i++) {
                        assert(ram[0xbb-i]==(uint8_t)(0x90+i));
                    }
                } else assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
                assert(n && ++count<20);
            }
            assert(c.sp==0xf3 && bus.mpr[6]==0x6c);
            TheronV1SystemIrq1Cpu irq={.core={c.pc,c.p,c.sp},.a=c.a,.x=c.x,.y=c.y};
            TheronV1HostCpuIrqBus io={.context=&bus,.read=route_read,.peek=route_read,.write=route_write};
            for(unsigned i=0;i<5;i++) {
                TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(
                    &far_source,0x6a,&irq,bus.mpr,&io);
                assert(r==(i==4?THERON_START_FRET_CALLER:THERON_START_FRET_STEP));
            }
            assert(irq.core.pc==(kind?(jp?0xcbc4u:0xcbd7u):(jp?0xcbbau:0xcbcdu)) && irq.core.sp==0xf6 &&
                bus.mpr[6]==0x6a);
        }
        /* The BEQ after the item helper can enter the second far call.
         * Its inline descriptor belongs to the far owner, not this fragment. */
        bus.mpr[6]=0x6a;
        ram[0x1f7]=jp?0x77:0x7d; ram[0x1f8]=0x45;
        ram[0x1f9]=jp?0x21:0x27; ram[0x1fa]=0x46; ram[0x1fb]=0x69;
        ram[0x1fc]=jp?0x04:0x07; ram[0x1fd]=0x42; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
        c=(TheronV1ColdCpu){.pc=jp?0xcbdc:0xcbef,.sp=0xf6,
            .a=0x5a,.x=3,.y=4,.p=2};
        before=c; ram[0x1fb]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); ram[0x1fb]^=1u;
        size_t branch_byte=2u*8192u+((jp?0xcbe5u:0xcbf8u)&8191u);
        cd[branch_byte]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); cd[branch_byte]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0xcbe4u:0xcbf7u) && n==4 && c.sp==0xf6);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0xcbe6u:0xcbf9u) && c.a==0x82 && c.x==3 &&
            c.y==4 && c.sp==0xf6 && (c.p&0x82u)==0x80u && n==2);
        c=before; c.p=0;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0xcbdeu:0xcbf1u) && n==2);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0x5179u:0x517eu) && c.sp==0xf4 && n==7);
        /* Resume the outer far wrapper after the regional target. */
        bus.mpr[6]=0x6a;
        ram[0x1f9]=jp?0x21:0x27; ram[0x1fa]=0x46; ram[0x1fb]=0x69;
        ram[0x1fc]=jp?0x04:0x07; ram[0x1fd]=0x42; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
        c=(TheronV1ColdCpu){.pc=jp?0x4622:0x4628,.sp=0xfa,.a=0x5a};
        before=c; ram[0x1fb]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); ram[0x1fb]^=1u;
        const unsigned ticks[]={4,4,5,4,7};
        for (unsigned i=0;i<5;i++) {
            TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(&bus,&c,&n);
            if (result!=THERON_LOADED_ENTRY_STEP)
                fprintf(stderr,"far resume %s step=%u pc=%04x sp=%02x mpr6=%02x region=%02x\n",
                    jp?"JP":"US",i,c.pc,c.sp,bus.mpr[6],cd[0x36]);
            assert(result==THERON_LOADED_ENTRY_STEP);
            assert(n==ticks[i]);
        }
        assert(c.pc==(jp?0x4205:0x4208) && c.sp==0xfd && c.a==0x5a && bus.mpr[6]==0x69);
        /* Resume both nested far returns, then the scene-reference call.
         * The caller and stack are original; the sentinel is a branch fixture. */
        bus.mpr[6]=0x6a;
        const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1f7,outer,sizeof outer);
        ram[0xbb]=0x5a;
        c=(TheronV1ColdCpu){.pc=jp?0xcbba:0xcbcd,.sp=0xf6,.x=3};
        before=c; ram[0x1fb]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); ram[0x1fb]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && n==4);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && n==5);
        assert(c.pc==(jp?0xcbbf:0xcbd2) && ram[(jp?0x93f:0x940)+3]==0x5a);
        c.pc=jp?0xcbc4:0xcbd7; ram[0x40]=7; ram[0x41]=8;
        for (unsigned i=0;i<3;i++)
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0x5034:0x5039) && c.sp==0xf4 && c.x==7 && c.y==8 && n==7);
        assert(ram[0x1f5]==(jp?0xca:0xdd) && ram[0x1f6]==0xcb);
        /* Resume after the reference returns, taking the sentinel exit. */
        c.pc=jp?0xcbcb:0xcbde; c.sp=0xf6; ram[0x36]=0xfe; ram[0x37]=0xff;
        for (unsigned i=0;i<6;i++)
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0xcbe3:0xcbf6));
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp?0x4578:0x457e) && c.sp==0xf8 && n==7);
        free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!us) us=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!jp && !us) return 77;
    if (jp) run(jp,true);
    if (us) run(us,false);
    return 0;
}
