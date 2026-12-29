#include "theron_v1_startup_5be4.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_init_play_attribute.h"
#include "theron_v1_track02.h"
#include "theron_v1_startup_slot.h"
#include "theron_v1_startup_46f9.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_startup_5b60.h"
#include "theron_v1_startup_5be4.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_after_bat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t mapped_read(void *ctx,uint16_t address)
{
 uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,address,&v)); return v;
}
static void mapped_write(void *ctx,uint16_t address,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,address,v)); }
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 size_t n=(size_t)ftell(f); rewind(f);
 uint8_t *raw=malloc(n), *cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
 uint8_t *ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
 uint8_t *backup=calloc(1,THERON_COLD_BUS_BACKUP_BYTES);
 assert(raw && cd && ram && backup && fread(raw,1,n,f)==n); fclose(f);
 TheronV1NativeSceneTileHelperSource source={0};
 assert(theron_v1_native_scene_tile_helper_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&source));
 for(size_t i=0;i<32u*8192u;i++) {
   size_t user=0x81800u+i, off=(user/2048u)*2352u+16u+user%2048u;
   if(off<n) cd[i]=raw[off];
 }
 const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6e,0x70,0x6e,0};
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=THERON_COLD_BUS_MAIN_BYTES,
   .cd_ram=cd,.cd_size=THERON_COLD_BUS_CD_BYTES,.backup_ram=backup,.backup_size=THERON_COLD_BUS_BACKUP_BYTES};
 TheronV1SceneColdMappedBus bus={0};
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));





 static const uint8_t frame[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
 uint8_t *initial=malloc(THERON_COLD_BUS_CD_BYTES);
 assert(initial); memcpy(initial,cd,THERON_COLD_BUS_CD_BYTES);
 for(unsigned test=0;test<4;test++) {
   memcpy(cd,initial,THERON_COLD_BUS_CD_BYTES);
   memset(ram,0,THERON_COLD_BUS_MAIN_BYTES);
   bus.mpr[6]=0x6d; ram[0]=0x68;
   memcpy(ram+0x1ea,frame,sizeof frame);
   ram[0x1e8]=0x99; ram[0x1e9]=0xc4;
   ram[0xe2c]=test==3?1:0xff;
   for(unsigned j=0;j<10;j++) ram[0x934+j]=(uint8_t)(0x51+j);
   TheronV1NativePoseFar far={.phase=2,.caller=0x5d4a,.entry_sp=0xee,.saved_mpr6=0x6e},nested={0};
   TheronV1ColdCpu cpu={.pc=test==0?0xc4a2:0xc4c0,.sp=0xe9,.p=3,.a=0,.x=3,.y=1};
   unsigned cycles=0;
   if(test!=0) {
     /* Save the caller's original $C141 inline reference before entering
      * $C23E. The later $C14E return restores this exact frame. */
     bus.mpr[6]=0x6e;
     ram[0x1f5]=0x43; ram[0x1f6]=0xc1;
     ram[0x1f7]=0x21; ram[0x1f8]=0x46; ram[0x1f9]=0x69;
     ram[0x1fa]=0x89; ram[0x1fb]=0x5d; ram[0x1fc]=0x09;
     ram[0x1fd]=0x42; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
     cpu.pc=0x453a; cpu.sp=0xf4;
     for(unsigned j=0;j<100 && cpu.pc!=0xc145;j++)
       if(!theron_v1_native_game_command_helper_step(&bus,&cpu,true,&cycles)) {
         fprintf(stderr,"initial helper stopped %04x sp %02x\n",cpu.pc,cpu.sp); return 1;
       }
     if(cpu.pc!=0xc145 || cpu.sp!=0xf4) {
       fprintf(stderr,"initial helper result pc %04x sp %02x\n",cpu.pc,cpu.sp); return 1;
     }
     bus.mpr[6]=0x6d;
     /* Establish the real $C23E inline save before entering the later
      * $C4C0 branch. Its saved reference must survive the nested $C0C2 call. */
     ram[0x1ec]=0x21; ram[0x1ed]=0x46; ram[0x1ee]=0x6e;
     ram[0x1ef]=0x4e; ram[0x1f0]=0x5d; ram[0x1f1]=0xe2; ram[0x1f2]=0xc5;
     static const uint8_t outer[]={0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,
                                   0x89,0x5d,0x09,0x42,0x3f,0x40};
     memcpy(ram+0x1f3,outer,sizeof outer);
     cpu.pc=0xc23e; cpu.sp=0xeb;
     assert(theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles));
     for(unsigned j=0;j<100 && cpu.pc!=0xc242;j++)
       if(!theron_v1_native_game_command_helper_step(&bus,&cpu,true,&cycles)) {
         fprintf(stderr,"outer helper stopped %04x sp %02x\n",cpu.pc,cpu.sp); return 1;
       }
     assert(cpu.pc==0xc242 && cpu.sp==0xe9);
     cpu.pc=0xc4c0;
   }
   if(test==1) {
     uint8_t op;
     assert(theron_v1_scene_cold_bus_read(&bus,0xc4c0,&op));
     assert(theron_v1_scene_cold_bus_write(&bus,0xc4c0,0xea));
     assert(!theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles));
     assert(theron_v1_scene_cold_bus_write(&bus,0xc4c0,op));
   }
   for(unsigned i=0;i<1000;i++) {
     if((test==0 && cpu.pc==0xd124u) || (test==3 && cpu.pc==0xc0dcu) ||
        ((test==1 || test==2) && cpu.pc==0xc4c5u)) break;
     bool ok;
     if(nested.phase) ok=theron_v1_native_pose_far_step(&bus,&cpu,true,&nested,&cycles);
     else if(cpu.pc==0x45dd) {
       if(test==2) {
         uint8_t saved=ram[0x1e8]; ram[0x1e8]^=1;
         assert(!theron_v1_native_pose_nested_far_begin(&bus,&cpu,true,&far,&nested));
         ram[0x1e8]=saved;
       }
       ok=theron_v1_native_pose_nested_far_begin(&bus,&cpu,true,&far,&nested);
     }
     else ok=theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles);
     if(!ok) {
       fprintf(stderr,"JP bounds test %u failed at %04x sp %02x phase %u\n",
               test,cpu.pc,cpu.sp,nested.phase); return 1;
     }
   }
   if(test==0) {
     assert(cpu.pc==0xd124 && cpu.sp==0xe0 && bus.mpr[6]==0x6b);
     assert(!memcmp(ram+0x400,ram+0x934,10));
     assert(ram[0x1e1]==0xc6 && ram[0x1e2]==0x45);
   } else if(test==3) {
     assert(cpu.pc==0xc0dc && cpu.sp==0xe2 && nested.phase==2);
   } else {
     assert(cpu.pc==0xc4c5 && cpu.sp==0xe9 && bus.mpr[6]==0x6d && !nested.phase);
     /* The timed TII advances to the source-owned RTS at $C4CC. */
     for(unsigned j=0;j<2;j++) {
       uint8_t v;
       assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x2036+j),&v));
       assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x20a8+j),v));
     }

     cpu.pc=0xc4cc;
     uint8_t c4cc_saved=ram[0x1ea]; ram[0x1ea]^=1;
     assert(!theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles));
     ram[0x1ea]=c4cc_saved;
     assert(theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles));
     for(unsigned j=0;j<100 && cpu.pc!=0x4622;j++)
       if(!theron_v1_native_game_command_reference_restore_step(&bus,&cpu,true,&cycles)) {
         uint8_t d6=0,lo=0,hi=0;
         theron_v1_scene_cold_bus_read(&bus,0x20d6,&d6);
         theron_v1_scene_cold_bus_read(&bus,0x4594,&lo);
         theron_v1_scene_cold_bus_read(&bus,0x4598,&hi);
         fprintf(stderr,"outer restore stopped %04x sp %02x y %02x d6 %02x len %02x lo %02x\n",
                  cpu.pc,cpu.sp,cpu.y,d6,hi,lo); return 1;
       }
     assert(cpu.pc==0x4622 && cpu.sp==0xed);
     for(unsigned j=0;j<20 && far.phase;j++)
       assert(theron_v1_native_pose_far_step(&bus,&cpu,true,&far,&cycles));
     if(far.phase || cpu.pc!=0x5d4f || cpu.sp!=0xf0 || bus.mpr[6]!=0x6e) {
       fprintf(stderr,"outer far return phase %u pc %04x sp %02x mpr6 %02x\n",
         far.phase,cpu.pc,cpu.sp,bus.mpr[6]); return 1;
     }
     uint8_t saved=ram[0x1f3]; ram[0x1f3]^=1;
     assert(!theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     ram[0x1f3]=saved;
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc5e3 && cpu.sp==0xf2 && cycles==7);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc5ec && cycles==4);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc6fc && cycles==4);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc6fe && cycles==2);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc14e && cpu.sp==0xf4);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc14f && cpu.sp==0xf3);
     for(unsigned j=0;j<2;j++) {
       uint8_t v;
       assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x20ba+j),&v));
       assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x2036+j),v));
     }
     cpu.pc=0xc156;
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0xc157 && cpu.sp==0xf4);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0x4578 && cpu.sp==0xf6);
     for(unsigned j=0;j<100 && cpu.pc!=0x4622;j++)
       if(!theron_v1_native_game_command_reference_restore_step(&bus,&cpu,true,&cycles)) {
         fprintf(stderr,"caller restore stopped %04x sp %02x\n",cpu.pc,cpu.sp); return 1;
       }
     assert(cpu.pc==0x4622 && cpu.sp==0xf8);
     far=(TheronV1NativePoseFar){.caller=0x5d85,.next_pc=0x4622,
         .entry_sp=0xf9,.saved_mpr6=0x69,.phase=2};
     uint8_t saved_bank=ram[0x1f9]; ram[0x1f9]^=1;
     assert(!theron_v1_native_pose_far_step(&bus,&cpu,true,&far,&cycles));
     ram[0x1f9]=saved_bank;
     for(unsigned j=0;j<20 && far.phase;j++)
       assert(theron_v1_native_pose_far_step(&bus,&cpu,true,&far,&cycles));
     assert(!far.phase && cpu.pc==0x5d8a && cpu.sp==0xfb && bus.mpr[6]==0x69);
     assert(theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles));
     assert(cpu.pc==0x420a && cpu.sp==0xfd && cycles==7);
     /* The finish far call sees the original startup return frame, even
      * though the nested scene owner entered with a different stack depth. */
     static const uint8_t finish_call[]={0x20,0xdd,0x45,0x3a,0xac,0x60};
     for(unsigned j=0;j<sizeof finish_call;j++) {
       uint8_t v;
       assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x420au+j),&v));
       assert(v==finish_call[j]);
     }
     assert(ram[0x1fe]==0x3f && ram[0x1ff]==0x40 && bus.mpr[6]==0x69);
     TheronV1StartupFarSource far_source={0};
     TheronV1StartupAfterBatSource after={0};
     assert(theron_v1_startup_far_source_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&far_source));
     assert(theron_v1_startup_after_bat_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&after));
     TheronV1HostCpuIrqBus io={.context=&bus,.read=mapped_read,.peek=mapped_read,.write=mapped_write};
     TheronV1SystemIrq1Cpu sys={.core={.pc=cpu.pc,.sp=cpu.sp,.p=cpu.p},
                               .a=cpu.a,.x=cpu.x,.y=cpu.y};
     TheronV1StartupFarEntry entry={0};
     for(unsigned j=0;j<100;j++) {
       TheronV1StartupFarResult r=theron_v1_startup_far_entry_step(&far_source,&entry,&sys,bus.mpr,&io);
       assert(r!=THERON_START_FAR_INVALID);
       if(r==THERON_START_FAR_CALLEE) break;
     }
     assert(sys.core.pc==0xcc3a && sys.core.sp==0xf8 && bus.mpr[6]==0x6d);
     cpu=(TheronV1ColdCpu){.pc=sys.core.pc,.sp=sys.core.sp,.p=sys.core.p,
                           .a=sys.a,.x=sys.x,.y=sys.y};
     uint8_t v;
     assert(theron_v1_scene_cold_bus_write(&bus,0x2904,0xff));
     assert(theron_v1_scene_cold_bus_write(&bus,0x2909,0xff));
     for(unsigned j=0;j<100 && cpu.pc!=0x4622;j++)
       assert(theron_v1_startup_finish_clear_step(&after,&bus,&cpu,&cycles));
     assert(cpu.pc==0x4622 && cpu.sp==0xfa);
     for(unsigned j=0;j<6;j++) {
       assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x2904+j),&v));
       assert(v==(j==5?1:0));
     }
     sys=(TheronV1SystemIrq1Cpu){.core={.pc=cpu.pc,.sp=cpu.sp,.p=cpu.p},
                                .a=cpu.a,.x=cpu.x,.y=cpu.y};
     for(unsigned j=0;j<100 && sys.core.pc!=0x420f;j++) {
       TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(
          &far_source,0x69,&sys,bus.mpr,&io);
       assert(r!=THERON_START_FRET_INVALID);
     }
     assert(sys.core.pc==0x420f && sys.core.sp==0xfd && bus.mpr[6]==0x69);
     cpu=(TheronV1ColdCpu){.pc=sys.core.pc,.sp=sys.core.sp,.p=sys.core.p,
                           .a=sys.a,.x=sys.x,.y=sys.y};
     assert(theron_v1_startup_finish_return_step(&after,&bus,&cpu,&cycles));
     assert(cpu.pc==0x4040 && cpu.sp==0xff && cycles==7);




   }
 }
 free(initial);
 puts("JP bounds far and inline helper differential paths PASS");
 free(raw); free(cd); free(ram); free(backup); return 0;
}
