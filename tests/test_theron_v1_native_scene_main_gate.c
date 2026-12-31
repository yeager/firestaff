#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The external service is represented by its actual RTS stack effect.
 * The test supplies the post-service RAM values at this boundary. */
static void service_return(TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu)
{
    uint8_t lo,hi;
    ++cpu->sp;
    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|cpu->sp),&lo));
    ++cpu->sp;
    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|cpu->sp),&hi));
    cpu->pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
}

typedef struct {
    unsigned reads,writes;
    uint8_t ports[40],values[40];
} DrawIo;
static bool draw_read(void *context,uint32_t address,uint8_t *v)
{
    DrawIo *io=context;
    if (address!=0x1fe002u && address!=0x1fe003u) return false;
    *v=(uint8_t)(io->reads++ ^ 0x5au);
    return true;
}
static bool draw_write(void *context,uint32_t address,uint8_t v)
{
    DrawIo *io=context;
    if (address<0x1fe000u || address>0x1fe003u || io->writes>=40u) return false;
    io->ports[io->writes]=(uint8_t)(address-0x1fe000u);
    io->values[io->writes++]=v; return true;
}
/* Exercise both clipping branches and the four bit-plane updates. */
static void vertical_helper_cases(const TheronV1NativeSceneMainSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd,bool jp)
{
    const unsigned starts[]={2,6,0}, lengths[]={3,2,8}, sizes[]={3,5,9};
    bus->mpr[2]=0x68; bus->mpr[5]=0x70;
    for (unsigned test=0;test<3;test++) {
        memset(ram,0,8192);
        unsigned ret=jp?0xbba7u:0xbc2au;
        ram[0x1fc]=(uint8_t)ret; ram[0x1fd]=(uint8_t)(ret>>8);
        ram[0xba]=(uint8_t)starts[test]; ram[0xb8]=(uint8_t)sizes[test];
        ram[0xa8]=0xff; ram[0xa9]=0x11; ram[0xb7]=5;
        for (unsigned j=0;j<lengths[test];j++) {
            unsigned x=starts[test]*2u+j*2u;
            ram[0x62u+x]=ram[0x63u+x]=ram[0x72u+x]=ram[0x73u+x]=0x80;
        }
        TheronV1ColdCpu c={.pc=(uint16_t)(jp?0xba05:0xba88),.p=4,.sp=0xfb};
        unsigned n=0,steps=0;
        for (;steps<300;steps++) {
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            if (c.pc==(uint16_t)(ret+1u)) break;
        }
        assert(steps<300 && c.sp==0xfd && c.y==0 &&
               c.x==(uint8_t)(2u*(starts[test]+lengths[test])));
        for (unsigned j=0;j<lengths[test];j++) {
            unsigned x=starts[test]*2u+j*2u;
            assert(ram[0x62u+x]==0x91 && ram[0x63u+x]==0x80 &&
                   ram[0x72u+x]==0x91 && ram[0x73u+x]==0x80);
        }
    }
    unsigned pc=jp?0xba05u:0xba88u, idx=8u*8192u+(pc&8191u),n=0;
    TheronV1ColdCpu c={.pc=(uint16_t)pc,.p=4,.sp=0xfb};
    cd[idx]^=1u;
    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
    cd[idx]^=1u;
}
static void draw_bodies(const TheronV1NativeSceneMainSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd,bool jp)
{
    DrawIo io={0};
    bus->storage.read_other=draw_read;
    bus->storage.write_other=draw_write;
    bus->storage.other_context=&io;
    bus->mpr[2]=0x68; bus->mpr[5]=0x70;
    for (unsigned vertical=0;vertical<2;vertical++) {
        memset(&io,0,sizeof io); memset(ram,0,8192);
        unsigned ret=vertical?(jp?0xbb67u:0xbbeau):(jp?0xbaceu:0xbb51u);
        ram[0x1fc]=(uint8_t)ret; ram[0x1fd]=(uint8_t)(ret>>8);
        ram[0xaa]=0x34; ram[0xab]=0x12; ram[0xb4]=0x78; ram[0xb5]=0x56;
        ram[0xb7]=0x0f; ram[0xb9]=2; ram[0xba]=2; ram[0xb8]=3;
        TheronV1ColdCpu c={.pc=(uint16_t)(vertical?(jp?0xbb86:0xbc09):
            (jp?0xbae5:0xbb68)),.a=3,.x=1,.y=2,.p=4,.sp=0xfb};
        unsigned n=0,steps=0,blocks=0,external=0;
        for (;steps<150;steps++) {
            TheronV1NativeSceneMainResult r=theron_v1_native_scene_main_step(source,bus,&c,&n);
            assert(r!=THERON_NATIVE_MAIN_INVALID && n);
            if (n==209) ++blocks;
            assert(r==THERON_NATIVE_MAIN_STEP);
            if (c.pc==(jp?0xba05:0xba88)) {
                assert(vertical); ++external;
            }
            if (c.pc==(uint16_t)(ret+1u)) break;
        }
        assert(steps<150 && blocks==2u && external==vertical);
        assert(c.sp==0xfd && !(c.p&4u) && io.reads==32 && io.writes==40);
        assert(io.ports[0]==0 && io.values[0]==1 && io.ports[1]==2 &&
               io.ports[2]==3 && io.ports[3]==0 && io.values[3]==2);
        assert(io.ports[4]==0 && io.values[4]==0 && io.ports[5]==2 &&
               io.ports[6]==3 && io.ports[7]==0 && io.values[7]==2);
        for (unsigned j=0;j<32;j++) {
            assert(io.ports[j+8u]==2u+(j&1u));
            assert(io.values[j+8u]==ram[0x62u+j]);
        }
        c.pc=(uint16_t)(vertical?(jp?0xbb86:0xbc09):(jp?0xbae5:0xbb68));
        unsigned pos=8u*8192u+(c.pc&8191u);
        cd[pos]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        cd[pos]^=1u;
    }
    bus->storage.read_other=NULL; bus->storage.write_other=NULL;
    bus->storage.other_context=NULL;
}

/* Exercise both authentic branches through their first external JSR.
 * The external target is deliberately not simulated. */
static void presentation(const TheronV1NativeSceneMainSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd,bool jp)
{
    unsigned base=jp ? 0x4dbd : 0x4dbc;
    memcpy(cd+(base&8191u),source->present,sizeof source->present);
    memcpy(cd+0x7a,source->present_next,sizeof source->present_next);
    memcpy(cd+0x89,source->us_loop_tail,sizeof source->us_loop_tail);
    if (jp) {
        memcpy(cd+0x411,source->jp_4411,sizeof source->jp_4411);
        memcpy(cd+0x103,source->us_after_upload,sizeof source->us_after_upload);
        uint8_t old_mode=cd[0x2ba],old_state=cd[0x3d6];
        memset(ram,0,8192);
        unsigned n=0;
        /* The caller is the real $4117 JSR; the BSR pushes its own word.
         * The System Card call remains an external owner. */
        for (unsigned state=1;state<=4;state++) {
            cd[0x2ba]=0; cd[0x3d6]=(uint8_t)state; ram[8]=0;
            TheronV1ColdCpu c={.pc=0x4411,.sp=0xfd};
            ram[0x1fe]=0x19; ram[0x1ff]=0x41;
            unsigned steps=0;
            while(c.pc!=0x4461 && steps++<20)
                assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && n);
            assert(steps<20 && c.sp==0xfb && ram[8]==1 &&
                   ram[0x1fc]==(state==1 || state==3 ? 0x29:0x3a) &&
                   ram[0x1fd]==0x44);
            cd[0x411]^=1u;
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
            cd[0x411]^=1u;
            ram[0x1fc]^=1u;
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
            ram[0x1fc]^=1u;
            for(unsigned j=0;j<4;j++)
                assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(c.pc==0x4469 && ram[0xfa]==0xcc && ram[0xfb]==0x43);
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_CALL &&
                   c.pc==0xe01e && c.sp==0xf9 && n==7);
            /* Controlled System Card return values exercise both source
             * continuations without simulating the hardware service. */
            service_return(bus,&c);
            assert(c.pc==0x446c && c.sp==0xfb);
            c.a=(uint8_t)(state%2u ? 0u : 1u);
            cd[0x3cc]=0x55;
            unsigned resume_steps=0;
            while(c.pc!=0x442a && c.pc!=0x443b && c.pc!=0x411a && resume_steps++<12)
                assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && n);
            assert(resume_steps<12 && c.a==0x55);
            if (state%2u)
                assert(c.pc==(state==1u || state==3u ? 0x442a:0x443b) &&
                       c.sp==0xfd && ram[8]==1 && cd[0x3d6]==state);
            else
                assert(c.pc==0x411a && c.sp==0xff && !ram[8] && !cd[0x3d6]);
        }
        cd[0x2ba]=1; ram[8]=0;
        TheronV1ColdCpu c={.pc=0x4411,.sp=0xfd};
        ram[0x1fe]=0x19; ram[0x1ff]=0x41;
        for(unsigned j=0;j<5;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x411a && c.sp==0xff && ram[8]==0);
        memcpy(cd+0x3f7,source->jp_43f7,sizeof source->jp_43f7);
        /* Both source branches enter the same CDDA argument setup.
         * The System Card result is supplied by the test. */
        for (unsigned direct=0;direct<2;direct++) {
            ram[8]=1; cd[0x3d6]=5;
            ram[0x1fe]=0x19; ram[0x1ff]=0x41;
            c=(TheronV1ColdCpu){.pc=(uint16_t)(direct?0x445c:0x443d),
                .sp=0xfd,.p=2};
            unsigned steps=0;
            while(c.pc!=0x43fb && steps++<8)
                assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(steps<8 && c.a==(direct?1:3) && c.x==(direct?0x13:0x17));
            cd[0x3f7]^=1u;
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
            cd[0x3f7]^=1u;
            while(c.pc!=0x440b && steps++<24)
                assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(steps<24 && cd[0x3d6]==(direct?1:3) && ram[0xfb]==0x80 &&
                   ram[0xff]==0x83 && ram[0xf8]==(direct?0x13:0x17) &&
                   ram[0xfc]==(direct?0x14:0x18));
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_CALL &&
                   c.pc==0xe012 && c.sp==0xfb && ram[0x1fc]==0x0d && ram[0x1fd]==0x44);
            service_return(bus,&c);
            assert(c.pc==0x440e && c.sp==0xfd);
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                   c.pc==0x411a && c.sp==0xff && !ram[8]);
        }
        cd[0x2ba]=old_mode; cd[0x3d6]=old_state;
        memset(ram,0,8192);
    }
    if (jp) {
        memcpy(cd+0x103,source->us_after_upload,sizeof source->us_after_upload);
        memset(ram,0,8192);
        ram[0x92b]=0xff;
        TheronV1ColdCpu c={.pc=0x4082,.sp=0xff,.p=2};
        unsigned n=0;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x4089 && n==4);
        assert(theron_v1_native_scene_main_owns(source,bus,c.pc));
        cd[0x89]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        cd[0x89]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x408c && ram[0x92b]==0 && n==6);
        for (unsigned j=0;j<3;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x4096 && ram[0x92c]==1);
        /* Exercise the conditional wrapper call using the original code. */
        c=(TheronV1ColdCpu){.pc=0x409e,.sp=0xff};
        ram[0x92c]=1;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x40a0);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x40a2);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_CALL &&
               c.pc==0x45dd && c.sp==0xfd && ram[0x1fe]==0xa4 && ram[0x1ff]==0x40);
        service_return(bus,&c);
        assert(c.pc==0x40a5);
        /* The post-upload call returns through the JP presentation body. */
        c=(TheronV1ColdCpu){.pc=0x4103,.sp=0xff};
        ram[0x3d]=0;
        for (unsigned j=0;j<3;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x4dbd && c.sp==0xfd && ram[0x1fe]==9 && ram[0x1ff]==0x41);
        ram[0x1fe]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        ram[0x1fe]^=1u;
        /* The external presentation service preserves its real return. */
        service_return(bus,&c);
        assert(c.pc==0x410a);
        ram[0x8b7]=0; ram[0xffc]=1; ram[0x3d]=0;
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x40de && !(ram[0x3d]&1u));
        c=(TheronV1ColdCpu){.pc=0x4117,.sp=0xff};
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_CALL &&
               c.pc==0x4411 && c.sp==0xfd && ram[0x1fe]==0x19 && ram[0x1ff]==0x41);
        service_return(bus,&c);
        assert(c.pc==0x411a);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x4050);
        memset(ram,0,8192);
    }
    if (!jp) {
        memcpy(cd+0x103,source->us_after_upload,sizeof source->us_after_upload);
        uint8_t saved_mpr6=bus->mpr[6];
        bus->mpr[6]=0x69;
        memset(ram,0,8192);
        TheronV1ColdCpu c={.pc=0x4103,.sp=0xff,.p=3,.a=0,.x=1,.y=1};
        unsigned n=0;
        cd[0x103]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        cd[0x103]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && c.pc==0x4105);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && c.pc==0x4107);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && c.pc==0x4dbc && c.sp==0xfd);
        ram[0x1fe]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        ram[0x1fe]^=1u;
        for (unsigned j=0;j<3;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x410a && c.sp==0xff);
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x4114 && (ram[0x3d]&1u));
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && c.pc==0x4117);
        memcpy(cd+0x415,source->us_4415,sizeof source->us_4415);
        memcpy(cd+0x464,source->us_4464,sizeof source->us_4464);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x4415 && c.sp==0xfd && n==7);
        cd[0x415]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        cd[0x415]^=1u;
        ram[0x1fe]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        ram[0x1fe]^=1u;
        bus->mpr[6]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        bus->mpr[6]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x4417 && ram[8]==1 && n==6);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x441a && c.a==0x0a && n==5);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x4464 && n==4);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x4466 && ram[8]==0 && n==6);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
               c.pc==0x411a && c.sp==0xff && n==7);
        memcpy(cd+0x41c,source->us_441c,sizeof source->us_441c);
        memcpy(cd+0x467,source->us_4467,sizeof source->us_4467);
        for (unsigned state=0;state<8;state++) {
            cd[0x2bd]=0; cd[0x3d9]=(uint8_t)state; ram[8]=0;
            c=(TheronV1ColdCpu){.pc=0x4117,.sp=0xff};
            unsigned steps=0;
            while (c.pc!=0x411a && c.pc!=0x442c && c.pc!=0x443d &&
                   c.pc!=0x4451 && steps++<32)
                assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP && n);
            assert(steps<32 && cd[0x2bd]==0x0a);
            if (state==0 || state==7) {
                assert(c.pc==0x411a && c.sp==0xff && ram[8]==0);
            } else {
                assert(c.pc==(state==1 || state==3 ? 0x442c :
                              state==2 || state==4 ? 0x443d : 0x4451));
                assert(theron_v1_native_scene_main_owns(source,bus,c.pc));
                if (state<=4) {
                    unsigned caller=c.pc;
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                           c.pc==0x4467 && c.sp==0xfb && n==8);
                    assert(ram[0x1fc]==(uint8_t)(caller+1u) && ram[0x1fd]==0x44);
                    cd[0x467]^=1u;
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
                    cd[0x467]^=1u;
                    ram[0x1fe]^=1u;
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
                    ram[0x1fe]^=1u;
                    for(unsigned j=0;j<4;j++)
                        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
                    assert(c.pc==0x446f && ram[0xfa]==0xcf && ram[0xfb]==0x43);
                    assert(!theron_v1_native_scene_main_owns(source,bus,c.pc));
                } else {
                    TheronV1ColdCpu saved=c;
                    cd[0x2be]=0;
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                           c.pc==0x4454);
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                           c.pc==0x4456 && !theron_v1_native_scene_main_owns(source,bus,c.pc));
                    c=saved;
                    cd[0x2be]=1;
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                           c.pc==0x4454);
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                           c.pc==0x4464);
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
                    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP &&
                           c.pc==0x411a && c.sp==0xff);
                    cd[0x2be]=0;
                }
            }
        }
        c=(TheronV1ColdCpu){.pc=0x441c,.sp=0xfd};
        ram[0x1fe]=0x19; ram[0x1ff]=0x41;
        cd[0x41c]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        cd[0x41c]^=1u;


        c=(TheronV1ColdCpu){.pc=0x410a,.sp=0xff,.p=0};
        ram[0x8b7]=0; ram[0xffd]=1; ram[0x3d]=0;
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x40de && !(ram[0x3d]&1u));
        /* Nonzero $2E09 takes the real $4501 mapper and $BACD
         * outline path under the distinct $4107 caller frame. */
        uint8_t saved_mpr5=bus->mpr[5];
        memset(ram,0,8192);
        ram[0]=0x68; ram[0xe09]=1;
        memcpy(cd+8u*8192u+(0xbacdu&8191u),source->outline_prefix,
               sizeof source->outline_prefix);
        c=(TheronV1ColdCpu){.pc=0x4103,.sp=0xff,.p=3};
        unsigned steps=0;
        while (c.pc!=0x4501 && steps++<20)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x4501 && c.sp==0xfb);
        cd[0x4501u&8191u]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        cd[0x4501u&8191u]^=1u;
        while (c.pc!=0x4dc9 && steps++<40)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x4dc9 && c.sp==0xfd && bus->mpr[5]==0x70);
        while (c.pc!=0xbacd && steps++<50)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0xbacd && c.sp==0xfb);
        ram[0x1fc]^=1u;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        ram[0x1fc]^=1u;
        for (unsigned j=0;j<3;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x5983 && c.sp==0xf9);
        bus->mpr[5]=saved_mpr5;
        bus->mpr[6]=saved_mpr6;
        memset(ram,0,8192);
    }

    memcpy(cd+8u*8192u+((jp?0xba4au:0xbacdu)&8191u),source->outline_prefix,
           sizeof source->outline_prefix);
    memcpy(cd+((jp?0x5981u:0x5983u)&8191u),source->outline_helper,
           sizeof source->outline_helper);
    memcpy(cd+8u*8192u+((jp?0xba56u:0xbad9u)&8191u),source->outline_reader,
           sizeof source->outline_reader);
    memcpy(cd+8u*8192u+((jp?0xb8c3u:0xb946u)&8191u),source->surface_helper,
           sizeof source->surface_helper);
    memcpy(cd+8u*8192u+((jp?0xbabfu:0xbb42u)&8191u),source->horizontal,
           sizeof source->horizontal);
    memcpy(cd+8u*8192u+((jp?0xbb5du:0xbbe0u)&8191u),source->vertical,
           sizeof source->vertical);
    memcpy(cd+8u*8192u+((jp?0xb8dfu:0xb962u)&8191u),source->surface_address,
           sizeof source->surface_address);
    memcpy(cd+8u*8192u+((jp?0xb8a9u:0xb92cu)&8191u),source->surface_ops,
           sizeof source->surface_ops);
    memcpy(cd+8u*8192u+((jp?0xbae5u:0xbb68u)&8191u),source->horizontal_draw,
           sizeof source->horizontal_draw);
    memcpy(cd+8u*8192u+((jp?0xbb86u:0xbc09u)&8191u),source->vertical_draw,
           sizeof source->vertical_draw);
    memcpy(cd+8u*8192u+((jp?0xb991u:0xba14u)&8191u),source->horizontal_masks,
           sizeof source->horizontal_masks);
    memcpy(cd+8u*8192u+((jp?0xbb7eu:0xbc01u)&8191u),source->vertical_masks,
           sizeof source->vertical_masks);
    memcpy(cd+8u*8192u+((jp?0xba05u:0xba88u)&8191u),source->vertical_helper,
           sizeof source->vertical_helper);
    memcpy(cd+8u*8192u+((jp?0xba74u:0xbaf7u)&8191u),source->outline_record,
           sizeof source->outline_record);
    memcpy(cd+8u*8192u+((jp?0xbab4u:0xbb37u)&8191u),source->outline_end,
           sizeof source->outline_end);
    vertical_helper_cases(source,bus,ram,cd,jp);
    draw_bodies(source,bus,ram,cd,jp);
    /* Execute both source loops through the first actual draw call. The
     * surface table is given a controlled RAM pointer for the transfer. */
    {
        unsigned table=((jp?0x4844u:0x484au)+80u)&8191u;
        uint8_t saved0=cd[table],saved1=cd[table+1u];
        cd[table]=0x00; cd[table+1u]=0x24;
        for (unsigned vertical=0;vertical<2;vertical++) {
            memset(ram,0,8192);
            for (unsigned j=0;j<32;j++) ram[0x400u+j]=(uint8_t)(j+1u);
            ram[0xb6]=80;
            bus->mpr[2]=0x68; bus->mpr[5]=0x70;
            /* The raw return word belongs to the outline record. */
            unsigned ret=vertical?(jp?0xbaa1u:0xbb24u):(jp?0xba85u:0xbb08u);
            ram[0x1fe]=(uint8_t)ret; ram[0x1ff]=(uint8_t)(ret>>8);
            TheronV1ColdCpu c={.pc=(uint16_t)(vertical?(jp?0xbb5du:0xbbe0u):
                (jp?0xbabfu:0xbb42u)),.a=0x18,.x=2,.y=3,.p=4,.sp=0xfd};
            unsigned n=0,steps=0,transfers=0;
            TheronV1NativeSceneMainResult r=THERON_NATIVE_MAIN_STEP;
            for (;steps<150 && r==THERON_NATIVE_MAIN_STEP;steps++) {
                uint16_t pc=c.pc;
                r=theron_v1_native_scene_main_step(source,bus,&c,&n);

                assert(r!=THERON_NATIVE_MAIN_INVALID && n);
                if (n==29) ++transfers;
                if (c.pc==(vertical?(jp?0xbb86:0xbc09):(jp?0xbae5:0xbb68))) break;
                if (pc==(jp?0xb8df:0xb962)) assert(c.x==80);
            }
            assert(r==THERON_NATIVE_MAIN_STEP && transfers>=1 && steps<150);
            assert(c.pc==(vertical?(jp?0xbb86:0xbc09):(jp?0xbae5:0xbb68)));
            assert(c.sp==0xfb && ram[0xb4]==0 && ram[0xb5]==0x24);
            assert(ram[0xaa]==0 && ram[0xab]==0x24);
            /* A corrupted instruction must be rejected before the next step. */
            c.pc=(uint16_t)(vertical?(jp?0xbb5du:0xbbe0u):(jp?0xbabfu:0xbb42u));
            unsigned off=8u*8192u+(c.pc&8191u);
            cd[off]^=1u;
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
            cd[off]^=1u;
        }
        cd[table]=saved0; cd[table+1u]=saved1;
    }
    for (unsigned flag=0;flag<2;flag++) {
        memset(ram,0,8192);
        bus->mpr[2]=0x68; bus->mpr[5]=0x83; bus->mpr[6]=0x84;
        ram[0]=0x68; ram[0xe08u+(jp ? 0u : 1u)]=flag ? 0x80 : 0;
        TheronV1ColdCpu cpu={.pc=0x4077,.p=0x04,.sp=0xff};
        unsigned cycles=0,steps=0,total=0;
        for (;steps<140;steps++) {
            TheronV1NativeSceneMainResult r=
                theron_v1_native_scene_main_step(source,bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_MAIN_INVALID && cycles);
            total+=cycles;
            if (r==THERON_NATIVE_MAIN_CALL || cpu.pc==(jp?0xbabfu:0xbb42u) || cpu.pc==0x407a ||
                cpu.pc==0xffff) break;
        }
        assert(steps<140 && ram[0xe08u+(jp ? 0u : 1u)]==0);
        if (flag) {
            assert(cpu.pc==(jp?0xbabf:0xbb42));
            assert(bus->mpr[5]==0x70 && ram[7]==10 && cpu.sp==0xf8);
            assert(ram[0xb7]==8 && ram[0xb1]==0x0a && ram[0xaf]==0x0c &&
                   ram[0xb0]==0x0a && ram[0xae]==0x0c);
            assert(cpu.x==0x0a && cpu.y==0x0a && ram[0xad]==3 && ram[0xb6]==80);
            unsigned table=(jp?0x4842u:0x4848u)+80u;
            assert(ram[0xb2]==(uint8_t)(cd[table&8191u]<<4));
            assert(ram[0xb3]==(uint8_t)(cd[table&8191u]>>4));
            unsigned dst=jp?0xf2c:0xf09;
            assert(ram[dst+16]==0 && ram[0xb7]==8);
        } else {
            assert(cpu.pc==0x407a && cpu.sp==0xff);
            assert(bus->mpr[6]==0x84 && bus->mpr[5]==0x83 && ram[7]==0);
            assert(total==23);
        }
    }
    /* The source terminator branches directly to the outline tail. */
    {
        unsigned offset=(base+22u)&8191u,cycles=0;
        uint8_t saved=cd[offset];
        cd[offset]=0xff;
        ram[1]=(uint8_t)(base+21u); ram[2]=(uint8_t)((base+21u)>>8);
        bus->mpr[5]=0x70;
        TheronV1ColdCpu c={.pc=jp?0xba56:0xbad9,.p=4,.sp=0xfb};
        for (unsigned j=0;j<4;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(jp?0xba5d:0xbae0) && (c.p&3u)==3u);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(jp?0xbab4:0xbb37) && cycles==4);
        assert(theron_v1_native_scene_main_owns(source,bus,c.pc));
        unsigned src=jp?0xf2cu:0xf09u;
        for (unsigned j=0;j<21;j++) { ram[src+j]=(uint8_t)(j+40); ram[0xa7+j]=0; }
        uint8_t a=c.a,x=c.x,y=c.y,sp=c.sp;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(cycles==143 && c.a==a && c.x==x && c.y==y && c.sp==sp);
        for (unsigned j=0;j<21;j++) assert(ram[0xa7+j]==(uint8_t)(j+40));
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.a==y && cycles==2);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(jp?0x59a3:0x59a5) && cycles==4);
        assert(theron_v1_native_scene_main_owns(source,bus,c.pc));
        cd[offset]=saved;
    }
    /* Select vertical and second-horizontal paths independently. */
    for (unsigned route=0;route<3;route++) {
        unsigned pc=jp?0xba74u:0xbaf7u,n=0;
        bus->mpr[5]=0x70;
        ram[0xb1]=2; ram[0xaf]=route==2?2:6;
        ram[0xb0]=3; ram[0xae]=route==1?7:3;
        TheronV1ColdCpu c={.pc=(uint16_t)pc,.p=4,.sp=0xff};
        TheronV1NativeSceneMainResult r=THERON_NATIVE_MAIN_STEP;
        bool resumed=false;
        for (unsigned j=0;j<20 && r==THERON_NATIVE_MAIN_STEP;j++) {
            r=theron_v1_native_scene_main_step(source,bus,&c,&n);
            if (c.pc==(jp?0xbabfu:0xbb42u) || c.pc==(jp?0xbb5du:0xbbe0u)) {
                if (route==1 && !resumed) {
                    service_return(bus,&c); c.a=3; c.x=2; c.y=3; resumed=true;
                } else break;
            }
        }
        assert(r==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(route==2 ? (jp?0xbb5d:0xbbe0) : (jp?0xbabf:0xbb42)));
        assert(resumed==(route==1));
    }
    /* The outline tail restores the saved pointer and jumps through $03/$04.
     * Exercise both low-byte carry outcomes with live stack values. */
    for (unsigned carry=0;carry<2;carry++) {
        unsigned pc=jp?0x59a3u:0x59a5u,n=0;
        memcpy(cd+(pc&8191u),source->outline_dispatch,sizeof source->outline_dispatch);
        bus->mpr[5]=0x70;
        ram[1]=carry?0xfcu:0x20u; ram[2]=0x4d;
        ram[0x1fc]=0x34; ram[0x1fd]=0x56;
        TheronV1ColdCpu c={.pc=(uint16_t)pc,.a=6,.p=4,.sp=0xfb};
        for (unsigned j=0;j<20 && c.pc>=pc && c.pc<pc+22u;j++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(carry?0x4e02u:0x4d26u) && c.sp==0xfd);
        assert(ram[1]==0x34 && ram[2]==0x56);
    }
    /* The helper consumes both the inner and outer return frames. */
    {
        TheronV1ColdCpu c={.pc=jp?0x5981:0x5983,.p=4,.sp=0xf9},before=c;
        unsigned n=0;
        ram[0x1fa]=(uint8_t)(jp?0xba55:0xbad8);
        ram[0x1fb]=(uint8_t)((jp?0xba55:0xbad8)>>8);
        ram[0x1fc]=(uint8_t)(jp?0x4dd2:0x4dd1);
        ram[0x1fd]=0x4d;
        ram[0x1fc]^=1;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        assert(!memcmp(&c,&before,sizeof c));
        ram[0x1fc]^=1;
        cd[(jp?0x5981u:0x5983u)&8191u]^=1;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        assert(!memcmp(&c,&before,sizeof c));
        cd[(jp?0x5981u:0x5983u)&8191u]^=1;
        bus->mpr[5]=0x71;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        bus->mpr[5]=0x70;
    }
    /* Both returns enter the same wrapper. Its two inline bytes belong to
     * the caller and are consumed by the wrapper, not executed as code. */
    unsigned cycles=0;
    for (unsigned optional=0;optional<2;optional++) {
        ram[0xdfcu+(jp?0u:1u)]=optional ? 0x80 : 0;
        TheronV1ColdCpu c={.pc=0x407a,.p=0x04,.sp=0xff};
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_CALL);
        assert(c.pc==(jp?0x45dd:0x45e3) && cycles==7 && c.sp==0xfd);
        service_return(bus,&c); assert(c.pc==0x407d); c.pc+=2;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x4082 && cycles==5 && c.a==(optional?0x80:0));
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(optional?0x4084:0x4089) && cycles==(optional?2u:4u));
        if (optional) {
            assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_CALL);
            assert(c.pc==(jp?0x45dd:0x45e3) && cycles==7);
            service_return(bus,&c); assert(c.pc==0x4087); c.pc+=2;
            assert(c.pc==0x4089 && c.sp==0xff);
        }
    }
    if(!jp) {
        /* $4089 advances the live counters before the next inline call. */
        TheronV1ColdCpu c={.pc=0x4089,.p=4,.sp=0xff};
        bus->mpr[6]=0x69;
        ram[0x92b]=0xff; ram[0x92c]=0xff; ram[0x92d]=0;
        ram[0xd90]=0;
        for(unsigned i=0;i<10;i++)
            assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x40a2 && ram[0x92b]==0 && ram[0x92c]==0 && ram[0x92d]==1);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_CALL);
        assert(c.pc==0x45e3 && c.sp==0xfd && ram[0x1ff]==0x40 && ram[0x1fe]==0xa4);
        c=(TheronV1ColdCpu){.pc=0x4099,.p=0,.sp=0xff};
        ram[0xd90]=0;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x40a7);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x40af);
        cd[0x89]^=1;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_INVALID);
        cd[0x89]^=1;
        c.pc=0x40dc; ram[0x3d]=0xff;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&cycles)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==0x40de && ram[0x3d]==0);
    }
    cd[0x7d]^=1;
    TheronV1ColdCpu bad={.pc=0x407a,.p=4,.sp=0xff};
    assert(theron_v1_native_scene_main_step(source,bus,&bad,&cycles)==THERON_NATIVE_MAIN_INVALID);
    assert(bad.pc==0x407a && bad.sp==0xff);
    cd[0x7d]^=1;
    bus->mpr[2]=0x68;
    TheronV1ColdCpu cpu={.pc=(uint16_t)base,.p=0x04,.sp=0xff},before=cpu;
    cycles=99;
    cd[base&8191u]^=1;
    assert(theron_v1_native_scene_main_step(source,bus,&cpu,&cycles)==THERON_NATIVE_MAIN_INVALID);
    assert(!memcmp(&cpu,&before,sizeof cpu));
    cd[base&8191u]^=1;
    /* An unrelated caller must not be accepted at the same entry. */
    ram[0x1fe]=0x79; ram[0x1ff]=0x41;
    cpu.sp=0xfd; before=cpu;
    assert(theron_v1_native_scene_main_step(source,bus,&cpu,&cycles)==THERON_NATIVE_MAIN_INVALID);
    assert(!memcmp(&cpu,&before,sizeof cpu));

}

/* The selected startup caller reaches the same outline through two far
 * trampolines. Its inline list is read directly from the original track. */
static void selected_startup_outline(const TheronV1NativeSceneMainSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd,
    const uint8_t startup[2048],const uint8_t caller[40],bool jp)
{
    memcpy(cd,startup,2048);
    memcpy(cd+((jp?0x4933u:0x4939u)&8191u),caller,40);
    memcpy(cd+8u*8192u+((jp?0xba4au:0xbacdu)&8191u),
        source->outline_prefix,sizeof source->outline_prefix);
    memcpy(cd+((jp?0x5981u:0x5983u)&8191u),source->outline_helper,sizeof source->outline_helper);
    memcpy(cd+8u*8192u+((jp?0xba56u:0xbad9u)&8191u),
        source->outline_reader,sizeof source->outline_reader);
    memset(ram,0,8192);
    bus->mpr[2]=0x68; bus->mpr[3]=0x74; bus->mpr[4]=0x75;
    bus->mpr[5]=0x70; bus->mpr[6]=0x6b;
    const uint8_t frame[]={
        jp?0x35:0x3b,0x49,
        jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
        jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1e5,frame,sizeof frame);
    TheronV1ColdCpu initial={.pc=jp?0xba4a:0xbacd,.a=8,.sp=0xe4},c=initial;
    unsigned n=0;
    for (unsigned i=0;i<sizeof frame;i++) {
        ram[0x1e5+i]^=1;
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
        assert(!memcmp(&c,&initial,sizeof c));
        ram[0x1e5+i]^=1;
    }
    for (unsigned i=0;i<80 && c.pc!=(jp?0xb8c3:0xb946);i++) {
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(n);
    }
    assert(c.pc==(jp?0xb8c3:0xb946) && c.sp==0xe1);
    assert(ram[1]==(jp?0x35:0x3b) && ram[2]==0x49);
    assert(ram[0xb1]==0x09 && ram[0xaf]==0x5f &&
        ram[0xb0]==0x08 && ram[0xae]==0x1f);
}
/* Startup calls the same outline reader with a different inline list and
 * outer frame. Check the first real record and the authentic terminator. */
static void startup_outline(const TheronV1NativeSceneMainSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd,
    const uint8_t startup[2048],bool jp)
{
    memcpy(cd,startup,2048);
    memcpy(cd+8u*8192u+((jp?0xba4au:0xbacdu)&8191u),
        source->outline_prefix,sizeof source->outline_prefix);
    memcpy(cd+((jp?0x5981u:0x5983u)&8191u),source->outline_helper,sizeof source->outline_helper);
    memcpy(cd+8u*8192u+((jp?0xba56u:0xbad9u)&8191u),
        source->outline_reader,sizeof source->outline_reader);
    memcpy(cd+8u*8192u+((jp?0xbab4u:0xbb37u)&8191u),source->outline_end,sizeof source->outline_end);
    memcpy(cd+((jp?0x59a3u:0x59a5u)&8191u),source->outline_dispatch,sizeof source->outline_dispatch);
    memset(ram,0,8192);
    bus->mpr[2]=0x68; bus->mpr[3]=0x69; bus->mpr[4]=0x6a;
    bus->mpr[5]=0x70; bus->mpr[6]=0x69;
    ram[0x1fc]=jp?0xe8:0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    TheronV1ColdCpu c={.pc=0x4175,.a=8,.sp=0xfb},before=c;
    unsigned n=0;
    ram[0x1fe]^=1;
    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1;
    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
    assert(c.pc==(jp?0xba4a:0xbacd) && c.sp==0xf9 && n==7);
    ram[0x1fc]^=1; before=c;
    assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1;
    for (unsigned j=0;j<80 && c.pc!=(jp?0xb8c3:0xb946);j++) {
        unsigned pc=c.pc; int r=theron_v1_native_scene_main_step(source,bus,&c,&n);
        if (r!=THERON_NATIVE_MAIN_STEP) {
            fprintf(stderr,"startup outline pc=%04x sp=%02x step=%u result=%d zp=%02x%02x stack=",pc,c.sp,j,r,ram[2],ram[1]);
            for (unsigned k=1;k<=8;k++) fprintf(stderr,"%02x ",ram[0x100u+(uint8_t)(c.sp+k)]);
            fputc('\n',stderr);
        }
        assert(r==THERON_NATIVE_MAIN_STEP);
    }
    assert(c.pc==(jp?0xb8c3:0xb946) && ram[1]==0x77 && ram[2]==0x41);
    assert(ram[0xb1]==0x09 && ram[0xaf]==0x5f && ram[0xb0]==0x03 && ram[0xae]==0x2f);
    /* Resume the reader at the actual $FF after the three four-byte records. */
    c.pc=jp?0xba58:0xbadb; c.y=13; c.sp=0xf9;
    for (unsigned j=0;j<40 && c.pc!=0x4185;j++)
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
    assert(c.pc==0x4185 && c.sp==0xfb);
    /* Continue after the first vertical outline call, including the optional
     * second call and the branch back to the source reader. */
    unsigned record=jp?0xba74u:0xbaf7u;
    memcpy(cd+8u*8192u+(record&8191u),source->outline_record,sizeof source->outline_record);
    /* Both vertical calls return through the same RTS with distinct frames. */
    for (unsigned i=0;i<2;i++) {
        unsigned ret=record+(i?60u:45u);
        ram[0x1f9]=(uint8_t)ret; ram[0x1fa]=(uint8_t)(ret>>8);
        c=(TheronV1ColdCpu){.pc=jp?0xbb7d:0xbc00,.sp=0xf8};
        assert(theron_v1_native_scene_main_step(source,bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==ret+1u && c.sp==0xfa && n==7);
    }
    for (unsigned equal=0;equal<2;equal++) {
        ram[0xaf]=1; ram[0xb1]=equal?1:2; ram[0xac]=4; ram[0xb0]=3;
        ram[0x1fb]=0x42;
        c=(TheronV1ColdCpu){.pc=(uint16_t)(record+46u),.sp=0xfa};
        for (unsigned j=0;j<12 && c.pc!=record-28u;j++) {
            unsigned pc=c.pc;
            int r=theron_v1_native_scene_main_step(source,bus,&c,&n);
            if (r!=THERON_NATIVE_MAIN_STEP)
                fprintf(stderr,"outline continuation pc=%04x equal=%u step=%u result=%d sp=%02x p=%02x mpr5=%02x\n",
                    pc,equal,j,r,c.sp,c.p,bus->mpr[5]);
            assert(r==THERON_NATIVE_MAIN_STEP);
            if (pc==record+58u) {
                assert(c.pc==(jp?0xbb5d:0xbbe0));
                service_return(bus,&c);
            }
        }
        assert(c.pc==record-28u && c.sp==0xfb && c.y==0x42);
    }
}

static void test(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneMainSource source;
    assert(theron_v1_native_scene_main_read(media,(size_t)len,md5,&source));
    assert(!theron_v1_native_scene_main_read(media,(size_t)len,"00000000000000000000000000000000",&source));
    media[0]^=1;
    assert(!theron_v1_native_scene_main_read(media,(size_t)len,md5,&source));
    media[0]^=1;
    unsigned prefix=jp ? 0x4210u : 0x4213u, refresh=jp ? 0x5d7bu : 0x5d7du;
    bool iso=!strcmp(md5,THERON_TRACK02_MD5_JP_ISO) || !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    uint8_t prefix_code[13], refresh_code[16];
    for (unsigned j=0;j<sizeof prefix_code+sizeof refresh_code;j++) {
        unsigned pc=j<sizeof prefix_code ? prefix+j : refresh+j-sizeof prefix_code;
        size_t user=(jp?0x81800u:0x82000u)+(pc&8191u);
        size_t raw=iso ? user-(jp?224u:225u)*2048u : user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len);
        if (j<sizeof prefix_code) prefix_code[j]=media[raw];
        else refresh_code[j-sizeof prefix_code]=media[raw];
    }
    uint8_t surface[8];
    size_t u=(jp?0x81800u:0x82000u)+(((jp?0x4842u:0x4848u)+80u)&8191u);
    for (unsigned j=0;j<8;j++) {
        size_t v=u+j, raw=iso ? v-(jp?224u:225u)*2048u : v/2048u*2352u+16u+v%2048u;
        assert(raw<(size_t)len); surface[j]=media[raw];
    }
    uint8_t startup[2048];
    size_t startup_user=jp?0x81800u:0x82000u;
    size_t startup_raw=iso ? startup_user-(jp?224u:225u)*2048u :
        startup_user/2048u*2352u+16u+startup_user%2048u;
    assert(startup_raw+sizeof startup<=(size_t)len);
    memcpy(startup,media+startup_raw,sizeof startup);
    uint8_t selected_caller[40];
    size_t caller_user=startup_user+((jp?0x4933u:0x4939u)&8191u);
    size_t caller_raw=iso ? caller_user-(jp?224u:225u)*2048u :
        caller_user/2048u*2352u+16u+caller_user%2048u;
    assert(caller_raw+sizeof selected_caller<=(size_t)len);
    memcpy(selected_caller,media+caller_raw,sizeof selected_caller);
    /* Retain only the authenticated main-call, wrapper and target bytes
     * needed for the composed far handoff below. */
    uint8_t main_call[3],far_call[15],wrapper[0x4d],target[31],calc[50],mapper[10],mapped[8192],finish[6];
    const unsigned starts[]={0x4064u,jp?0x47d3u:0x47d9u,
        jp?0x45ddu:0x45e3u,0xcc1bu,0xc9bdu,jp?0x44e7u:0x44edu,0x6000u,jp?0x4835u:0x483bu};
    uint8_t *destinations[]={main_call,far_call,wrapper,target,calc,mapper,mapped,finish};
    const unsigned lengths[]={sizeof main_call,sizeof far_call,sizeof wrapper,sizeof target,sizeof calc,sizeof mapper,sizeof mapped,sizeof finish};
    for (unsigned j=0;j<8;j++) for (unsigned i=0;i<lengths[j];i++) {
        size_t user=startup_user+(j==3 || j==4 ? 5u*8192u : j==6 ? 14u*8192u : 0u)+
            (j==6 ? i : ((starts[j]+i)&8191u));
        size_t raw=iso ? user-(jp?224u:225u)*2048u :
            user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len); destinations[j][i]=media[raw];
    }
    uint8_t us_flag=0;
    if (!jp) {
        size_t user=0x82000u+0x2bdu;
        size_t raw=iso ? user-225u*2048u : user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len); us_flag=media[raw];
    }
    free(media);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    if (!jp) cd[0x2bd]=us_flag;
    memcpy(cd+(((jp?0x4842u:0x4848u)+80u)&8191u),surface,sizeof surface);
    memcpy(cd+0x50,source.main,sizeof source.main);
    memcpy(cd+(source.wait_pc&8191u),source.wait,sizeof source.wait);
    memcpy(cd+(source.display_pc&8191u),source.display,sizeof source.display);
    memcpy(cd+(source.mapper_pc&8191u),source.mapper,sizeof source.mapper);
    memcpy(cd+(prefix&8191u),prefix_code,sizeof prefix_code);
    memcpy(cd+(refresh&8191u),refresh_code,sizeof refresh_code);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Enter via the actual $4064 JSR. The target body is still a
     * separate owner; the test models only its RTS to verify restoration. */
    for (unsigned nonzero=0;nonzero<2;nonzero++) {
        memset(ram,0,8192);
        memcpy(cd+0x64,main_call,sizeof main_call);
        memcpy(cd+(starts[1]&8191u),far_call,sizeof far_call);
        memcpy(cd+(starts[2]&8191u),wrapper,sizeof wrapper);
        memcpy(cd+5u*8192u+(starts[3]&8191u),target,sizeof target);
        memcpy(cd+5u*8192u+0x9bdu,calc,sizeof calc);
        memcpy(cd+((jp?0x44e7u:0x44edu)&8191u),mapper,sizeof mapper);
        memcpy(cd+14u*8192u,mapped,sizeof mapped);
        memcpy(cd+(starts[7]&8191u),finish,sizeof finish);
        bus.mpr[2]=0x68; bus.mpr[3]=0x81; bus.mpr[6]=0x69;
        ram[0]=0x68;
        TheronV1ColdCpu c={.pc=0x4064,.p=0x81,.sp=0xfd};
        unsigned n=0;
        assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_CALL);
        assert(c.pc==starts[1] && c.sp==0xfb && n==7);
        TheronV1NativePoseFar far={0};
        cd[(starts[1]&8191u)+4u]^=1u;
        assert(!theron_v1_native_main_far_begin(&bus,&c,jp,&far,&n));
        cd[(starts[1]&8191u)+4u]^=1u;
        ram[0x1fc]^=1u;
        assert(!theron_v1_native_main_far_begin(&bus,&c,jp,&far,&n));
        ram[0x1fc]^=1u;
        assert(theron_v1_native_main_far_begin(&bus,&c,jp,&far,&n));
        assert(c.pc==starts[2] && c.sp==0xf9 && n==7);
        unsigned steps=0;
        while (far.phase==1 && steps++<100) {
            if (!theron_v1_native_pose_far_step(&bus,&c,jp,&far,&n) || !n) {
                fprintf(stderr,"main far failed jp=%u pc=%04x sp=%02x p=%02x mpr6=%02x step=%u\n",
                    jp,c.pc,c.sp,c.p,bus.mpr[6],steps);
                abort();
            }
        }
        assert(steps<100 && far.phase==2 && c.pc==0xcc1b && bus.mpr[6]==0x6d);
        assert(ram[0x100u+(uint8_t)(c.sp+1u)]==(jp?0x21:0x27));
        assert(ram[0x100u+(uint8_t)(c.sp+3u)]==0x69);
        /* Execute the real main body; only the nested $C9BD callee is
         * modeled here. The zero case returns without that call. */
        ram[0x929]=(uint8_t)nonzero;
        ram[0x92b]=0x56; ram[0x92c]=0x34; ram[0x92d]=0x12;
        ram[0xbc]=0x00; ram[0xbd]=0x23;
        ram[0x300]=3; ram[0x301]=2; ram[0x302]=1;
        cd[5u*8192u+0xc1bu]^=1u;
        assert(!theron_v1_native_main_body_step(&bus,&c,jp,&far,&n));
        cd[5u*8192u+0xc1bu]^=1u;
        ram[0x100u+(uint8_t)(c.sp+6u)]^=1u;
        assert(!theron_v1_native_main_body_step(&bus,&c,jp,&far,&n));
        ram[0x100u+(uint8_t)(c.sp+6u)]^=1u;
        steps=0;
        while (c.pc>=0xcc1bu && c.pc<=0xcc39u && steps++<32)
            if (!theron_v1_native_main_body_step(&bus,&c,jp,&far,&n) || !n) {
                fprintf(stderr,"body failed pc=%04x sp=%02x p=%02x entry=%02x caller=%04x mpr6=%02x stack=",c.pc,c.sp,c.p,far.entry_sp,far.caller,bus.mpr[6]);
                for(unsigned j=1;j<=9;j++) fprintf(stderr,"%02x,",ram[0x100u+(uint8_t)(c.sp+j)]);
                fprintf(stderr,"\n"); abort();
            }
        assert(steps<32);
        if (nonzero) {
            assert(c.pc==0xc9bd && c.sp==(uint8_t)(far.entry_sp-5u));
            cd[5u*8192u+0x9bdu]^=1u;
            assert(!theron_v1_native_main_calc_step(&bus,&c,jp,&far,&n));
            cd[5u*8192u+0x9bdu]^=1u;
            ram[0x100u+(uint8_t)(c.sp+5u)]^=1u;
            assert(!theron_v1_native_main_calc_step(&bus,&c,jp,&far,&n));
            ram[0x100u+(uint8_t)(c.sp+5u)]^=1u;
            unsigned calc_steps=0;
            while (c.pc!=0xcc25 && calc_steps++<100)
                if (!theron_v1_native_main_calc_step(&bus,&c,jp,&far,&n) || !n) {
                    fprintf(stderr,"calc failed pc=%04x sp=%02x p=%02x entry=%02x mpr3=%02x stack=",c.pc,c.sp,c.p,far.entry_sp,bus.mpr[3]);
                    for(unsigned j=1;j<=12;j++) fprintf(stderr,"%02x,",ram[0x100u+(uint8_t)(c.sp+j)]);
                    fprintf(stderr,"\n"); abort();
                }
            assert(calc_steps<100 && c.pc==0xcc25 && bus.mpr[3]==0x76);
            unsigned ptr=ram[0xbc]|((unsigned)ram[0xbd]<<8);
            uint8_t sub[3];
            for (unsigned i=0;i<3;i++)
                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(ptr+i),&sub[i]));
            unsigned rhs=sub[0]|((unsigned)sub[1]<<8)|((unsigned)sub[2]<<16);
            unsigned difference=(0x123456u-rhs)&0xffffffu;
            while (c.pc>=0xcc1bu && c.pc<=0xcc39u && steps++<32)
                assert(theron_v1_native_main_body_step(&bus,&c,jp,&far,&n) && n);
            assert(steps<32 && c.a==(uint8_t)(difference>>16) &&
                   (c.p&1u)==(0x123456u>=rhs));
        }
        assert(c.pc==(jp?0x4622u:0x4628u));
        while (far.phase==2 || far.phase==3)
            assert(theron_v1_native_pose_far_step(&bus,&c,jp,&far,&n) && n);
        assert(c.pc==starts[1]+5u && c.sp==0xfb && bus.mpr[6]==0x69);
        /* Exercise both actual branches after the far return. The old
         * fixture incorrectly treated this caller as an RTS. */
        c.p=(uint8_t)((c.p&~1u)|nonzero);
        assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
        assert(c.pc==(jp?(nonzero?0x47ddu:0x47dau):(nonzero?0x47e3u:0x47e0u)));
        if (nonzero) {
            assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_CALL);
            assert(c.pc==(jp?0x45ddu:0x45e3u) && c.sp==0xf9);
        } else {
            assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(c.pc==starts[7]);
            assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_CALL);
            assert(c.pc==(jp?0x4f6eu:0x4f73u));
            service_return(&bus,&c); /* Separate $4F6E/$4F73 callee. */
            assert(theron_v1_native_scene_main_step(&source,&bus,&c,&n)==THERON_NATIVE_MAIN_STEP);
            assert(c.pc==0x4067 && c.sp==0xfd);
        }
        memset(ram,0,8192);
    }
    ram[0]=0x68;
    ram[0x44]=0;
    TheronV1ColdCpu cpu={.pc=0x4050,.p=0x04,.sp=0xff};
    unsigned cycles=0,calls=0,wait_compares=0;
    bool saw_a097=false;
    for (unsigned i=0;i<1000;++i) {
        uint16_t pc=cpu.pc;
        TheronV1NativeSceneMainResult r=theron_v1_native_scene_main_step(&source,&bus,&cpu,&cycles);
        assert(r!=THERON_NATIVE_MAIN_INVALID && cycles);
        if (pc==source.wait_pc+5u && ++wait_compares==3u) ram[0x8b7]=1;
        if (r==THERON_NATIVE_MAIN_CALL) {
            ++calls;
            if (calls==1) assert(cpu.pc==0x411f);
            if (calls==2) {
                assert(cpu.pc==(jp ? 0x45dd : 0x45e3));
                assert(ram[0x36]==0xff && ram[0x37]==0xff);
            }
            if (calls==3) { assert(cpu.pc==(jp ? 0x47d3 : 0x47d9)); assert(ram[0x44]==0xff); }
            service_return(&bus,&cpu);
            if (calls==2) cpu.pc+=2; /* Wrapper skips the inline $C141 descriptor. */
        }
        if (r==THERON_NATIVE_MAIN_CALL_A097) {
            assert(cpu.pc==0xa097 && bus.mpr[5]==0x70 && cpu.sp==0xfb);
            uint8_t lo,hi;
            assert(theron_v1_scene_cold_bus_read(&bus,0x2100u|(uint8_t)(cpu.sp+1u),&lo));
            assert(theron_v1_scene_cold_bus_read(&bus,0x2100u|(uint8_t)(cpu.sp+2u),&hi));
            assert((uint16_t)((unsigned)hi<<8|lo)==source.display_pc+7u);
            saw_a097=true; break;
        }
    }
    assert(saw_a097 && calls==3 && wait_compares==4 && ram[0x8b7]==0);
    cpu.pc=0x4050; bus.mpr[2]=0x80;
    assert(!theron_v1_native_scene_main_owns(&source,&bus,cpu.pc));
    bus.mpr[2]=0x68; cd[0x50]^=1;
    assert(theron_v1_native_scene_main_step(&source,&bus,&cpu,&cycles)==THERON_NATIVE_MAIN_INVALID);
    cd[0x50]^=1; bus.mpr[2]=0x68;
    presentation(&source,&bus,ram,cd,jp);
    startup_outline(&source,&bus,ram,cd,startup,jp);
    selected_startup_outline(&source,&bus,ram,cd,startup,selected_caller,jp);
    free(ram); free(cd);
    printf("PASS %s main gate\n",jp ? "JP" : "US");
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *jpi=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    const char *usi=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!jp && !jpi && !us && !usi) return 77;
    if (jp) test(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (jpi) test(jpi,THERON_TRACK02_MD5_JP_ISO,true);
    if (us) test(us,THERON_TRACK02_MD5_US_BIN,false);
    if (usi) test(usi,THERON_TRACK02_MD5_US_ISO,false);
    return 0;
}
