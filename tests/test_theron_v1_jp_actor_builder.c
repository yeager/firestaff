#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theron_v1_native_scene_actor_builder_frame.h"
int main(void) {
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"); if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 size_t n=(size_t)ftell(f); rewind(f);
 uint8_t *raw=malloc(n),*cd=calloc(1,THERON_COLD_BUS_CD_BYTES),
 *ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES),*backup=calloc(1,THERON_COLD_BUS_BACKUP_BYTES);
 assert(raw && cd && ram && backup && fread(raw,1,n,f)==n); fclose(f);
 for(size_t i=0;i<32u*8192u;i++) {
   size_t u=0x81800u+i, off=u/2048u*2352u+16u+u%2048u;
   if(off<n) cd[i]=raw[off];
 }
 TheronV1NativeSceneTileHelperSource src={0};
 assert(theron_v1_native_scene_tile_helper_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&src));
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6e,0x70,0x69,0};
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=THERON_COLD_BUS_MAIN_BYTES,
   .cd_ram=cd,.cd_size=THERON_COLD_BUS_CD_BYTES,.backup_ram=backup,.backup_size=THERON_COLD_BUS_BACKUP_BYTES};
 TheronV1SceneColdMappedBus bus={0}; assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0xdc,0x55,0x03,0x02,0x77,0x45,0x24,0xb0,0x00,0x00,0x29,0x42,0x76,0x40};
 ram[0]=0x68; memcpy(ram+0x1f4,frame+2,sizeof frame-2);
 TheronV1ColdCpu cpu={.pc=0x55da,.sp=0xf3,.p=0x11,.a=2,.x=2,.y=3};
 unsigned cycles=0; bool done=false;
 TheronV1NativeSceneTileHelperResult call=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
 assert(cpu.pc==0x5142 && cpu.sp==0xf1 && cycles==7);
 assert(theron_v1_native_scene_actor_builder_route(true,true,call,cpu.pc));
 assert(!theron_v1_native_scene_actor_builder_route(false,true,call,cpu.pc));
 assert(!theron_v1_native_scene_actor_builder_route(true,false,call,cpu.pc));
 assert(!theron_v1_native_scene_actor_builder_route(true,true,call,0x5143));
 assert(theron_v1_native_scene_actor_builder_frame(&bus,cpu.sp,true));
 ram[0x1f6]^=1; assert(!theron_v1_native_scene_actor_builder_frame(&bus,cpu.sp,true)); ram[0x1f6]^=1;
 for(unsigned i=0;i<500;i++) {
   unsigned r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
   if(r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) { done=true; break; }
   if((int)r==THERON_NATIVE_TILE_HELPER_INVALID) {
     fprintf(stderr,"stopped pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,i); return 1;
   }
 }
 assert(done && cpu.pc==0x55dd && cpu.sp==0xf3);
 assert(theron_v1_native_scene_actor_builder_frame(&bus,cpu.sp,false));
 /* Restore the actor's Y/X, then compare Y with the source immediate. */
 for(unsigned i=0;i<3;i++)
   assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_STEP);
 assert(cpu.pc==0x55e1 && cpu.sp==0xf5 && cpu.y==3 && cpu.x==2 &&
        (cpu.p&0x83u)==1u);
 /* The actor's packed-field reader returns to the indexed zero-page store. */
 assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_STEP);
 assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_READER_CALL);
 for(unsigned i=0;i<100 && cpu.pc!=0x55f8;i++)
   assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)!=THERON_NATIVE_TILE_HELPER_INVALID);
 assert(cpu.pc==0x55f8);
 TheronV1ColdCpu wrap=cpu; wrap.x=0xb3; wrap.a=0x5a;
 assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&wrap,&cycles)==THERON_NATIVE_TILE_HELPER_STEP);
 assert(wrap.pc==0x55fa && cycles==4 && ram[0]==0x5a);
 ram[0]=0x68;
 assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_STEP);
 assert(cpu.pc==0x55fa && cycles==4 && ram[0x4f]==cpu.a);
 /* The actor jumps into the projection tail with its caller frame
  * intact, and the projection returns to the trampoline. */
 bool project=false,returned=false;
 for(unsigned i=0;i<10000;i++) {
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
   assert(r!=THERON_NATIVE_TILE_HELPER_INVALID);
   if(r==THERON_NATIVE_TILE_HELPER_ROUTE && cpu.pc==0x5705) {
     assert(ram[0x100u+((cpu.sp+1u)&255u)]==0x77 &&
            ram[0x100u+((cpu.sp+2u)&255u)]==0x45);
     project=true;
   }
   if(project && r==THERON_NATIVE_TILE_HELPER_PROJECT_RETURN) {
     assert(cpu.pc==0x4578); returned=true; break;
   }
   assert(cpu.pc!=0x4578);
 }
 assert(project && returned);
 free(raw); free(cd); free(ram); free(backup); puts("JP actor builder PASS"); return 0;
}
