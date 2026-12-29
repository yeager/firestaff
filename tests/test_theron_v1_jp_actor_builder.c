#include "theron_v1_native_scene_us_render_fields.h"
#include "theron_v1_native_scene_us_render_resume.h"
#include "theron_v1_native_scene_us_render.h"
#include "theron_v1_native_scene_us_b0a8.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theron_v1_native_scene_actor_builder_frame.h"
static void check_us_actor_builder(void) {
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_RAW"); if(!path) return;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 size_t n=(size_t)ftell(f); rewind(f);
 uint8_t *raw=malloc(n),*cd=calloc(1,THERON_COLD_BUS_CD_BYTES),
 *ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES),*backup=calloc(1,THERON_COLD_BUS_BACKUP_BYTES);
 assert(raw && cd && ram && backup && fread(raw,1,n,f)==n); fclose(f);
 for(size_t i=0;i<32u*8192u;i++) {
   size_t u=0x82000u+i, off=u/2048u*2352u+16u+u%2048u;
   if(off<n) cd[i]=raw[off];
 }
 TheronV1NativeSceneTileHelperSource src={0};
 assert(theron_v1_native_scene_tile_helper_read(raw,n,THERON_TRACK02_MD5_US_BIN,&src));
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x6e,0x70,0x69,0};
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=THERON_COLD_BUS_MAIN_BYTES,
   .cd_ram=cd,.cd_size=THERON_COLD_BUS_CD_BYTES,.backup_ram=backup,.backup_size=THERON_COLD_BUS_BACKUP_BYTES};
 TheronV1SceneColdMappedBus bus={0}; assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t outer[]={0x03,0x02,0x7d,0x45,0xa7,0xb0,0x00,0x00,0x2c,0x42,0x76,0x40};
 ram[0]=0x68; memcpy(ram+0x1f4,outer,sizeof outer);
 TheronV1ColdCpu cpu={.pc=0x55dc,.sp=0xf3,.p=0x11,.a=2,.x=2,.y=3};
 unsigned cycles=0;
 TheronV1NativeSceneTileHelperResult call=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
 assert(cpu.pc==0x5147 && cpu.sp==0xf1 && cycles==7);
 assert(theron_v1_native_scene_actor_builder_route(false,true,call,cpu.pc));
 assert(!theron_v1_native_scene_actor_builder_route(true,true,call,cpu.pc));
 assert(!theron_v1_native_scene_actor_builder_route(false,false,call,cpu.pc));
 assert(!theron_v1_native_scene_actor_builder_route(false,true,call,0x5142));
 assert(theron_v1_native_scene_us_actor_builder_frame(&bus,cpu.sp,true));
 ram[0x1f6]^=1; assert(!theron_v1_native_scene_us_actor_builder_frame(&bus,cpu.sp,true)); ram[0x1f6]^=1;
 bool done=false;
 for(unsigned i=0;i<500;i++) {
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
   if(r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) { done=true; break; }
   assert(r!=THERON_NATIVE_TILE_HELPER_INVALID);
 }
 assert(done && cpu.pc==0x55df && cpu.sp==0xf3);
 assert(theron_v1_native_scene_us_actor_builder_frame(&bus,cpu.sp,false));
 for(unsigned i=0;i<3;i++)
   assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_TILE_HELPER_STEP);
 assert(cpu.pc==0x55e3 && cpu.sp==0xf5 && cpu.y==3 && cpu.x==2 && (cpu.p&0x83u)==1u);
 bool project=false,returned=false;
 for(unsigned i=0;i<10000;i++) {
   TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
   assert(r!=THERON_NATIVE_TILE_HELPER_INVALID);
   if(r==THERON_NATIVE_TILE_HELPER_ROUTE && cpu.pc==0x5707u) {
     assert(theron_v1_native_scene_us_actor_project_frame(&bus,cpu.sp));
     ram[0x1f8]^=1;
     assert(!theron_v1_native_scene_us_actor_project_frame(&bus,cpu.sp));
     ram[0x1f8]^=1; project=true;
   }
   if(project && r==THERON_NATIVE_TILE_HELPER_PROJECT_RETURN) {
     assert(cpu.pc==0x457eu && cpu.sp==0xf7u); returned=true; break;
   }
 }
 assert(project && returned);
 /* The live actor projection enters the patched US descriptor call. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_write(&bus,0xb0a9,0x22));
 assert(theron_v1_scene_cold_bus_write(&bus,0xb0aa,0xb3));
 const uint8_t b0outer[]={0,0,0x2c,0x42,0x76,0x40};
 memcpy(ram+0x1fa,b0outer,sizeof b0outer);
 cpu=(TheronV1ColdCpu){.pc=0xb0a8,.sp=0xf9,.p=3,.a=0,.x=3,.y=1};
 assert(theron_v1_native_scene_us_b0a8_owns(&bus,&cpu));
 ram[0x1fc]^=1; assert(!theron_v1_native_scene_us_b0a8_owns(&bus,&cpu)); ram[0x1fc]^=1;
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(cpu.pc==0xb322 && cpu.sp==0xf7 && cycles==7);
 assert(ram[0x1f8]==0xaa && ram[0x1f9]==0xb0);
 for(unsigned i=0;i<6;i++)
   assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(cpu.pc==0xb332 && (cpu.p&2u));
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_CLIP);
 assert(cpu.pc==0xc1df && cpu.sp==0xf5 && ram[0x1f6]==0x36 && ram[0x1f7]==0xb3);
 cpu=(TheronV1ColdCpu){.pc=0xb332,.sp=0xf7,.p=0};
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_WORK && cpu.pc==0xb355);
 /* $C1DF's adjusted return resumes the descriptor at $B33E. */
 cpu=(TheronV1ColdCpu){.pc=0xb33e,.sp=0xf7,.p=3};
 ram[0x1f8]=0xaa; ram[0x1f9]=0xb0;
 ram[0x4e]=0;
 for(unsigned i=0;i<2;i++)
   assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_DRAW);
 assert(cpu.pc==0xadbf && cpu.sp==0xf5 && cpu.x==5 && cycles==7);
 for(unsigned i=0;i<4;i++)
   assert(theron_v1_native_scene_us_b0_draw_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(cpu.pc==0xaf9f);
 assert(theron_v1_native_scene_us_b0_draw_step(&bus,&cpu,&cycles)==UB0_DRAW_RETURN);
 assert(cpu.pc==0xb345 && cpu.sp==0xf7);
 /* Exercise the independent nonzero descriptor branch and its first call. */
 cpu=(TheronV1ColdCpu){.pc=0xb332,.sp=0xf7,.p=0};
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_WORK);
 assert(cpu.pc==0xb355);
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP && cpu.x==3);
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_CALL);
 assert(cpu.pc==0xac32 && cpu.sp==0xf5 && ram[0x1f6]==0x59 && ram[0x1f7]==0xb3);
 cpu=(TheronV1ColdCpu){.pc=0xb354,.sp=0xf7,.p=2};
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(cpu.pc==0xb0ab && cpu.sp==0xf9);
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(theron_v1_native_scene_us_b0a8_step(&bus,&cpu,&cycles)==UB0_STEP && cpu.pc==0x59a5);
 /* Nonempty draw retains X and both enclosing return frames. */
 cpu=(TheronV1ColdCpu){.pc=0xadbf,.sp=0xf5,.p=0,.a=1,.x=5};
 ram[0x1f6]=0x44; ram[0x1f7]=0xb3;
 for(unsigned i=0;i<5;i++)
   assert(theron_v1_native_scene_us_b0_draw_step(&bus,&cpu,&cycles)==UB0_STEP);
 assert(cpu.pc==0xadcb && cpu.sp==0xf4);
 assert(theron_v1_native_scene_us_b0_draw_step(&bus,&cpu,&cycles)==UB0_CALL);
 assert(cpu.pc==0xaebb && ram[0x1f5]==5);
 for(unsigned i=0;i<5;i++)
   assert(theron_v1_native_scene_us_render_step(&bus,&cpu,&cycles)==THERON_JP_RENDER_STEP);
 assert(cpu.pc==0xaec3 && cpu.sp==0xf4 && bus.mpr[3]==0x74);
 ram[0x1f8]^=1;
 assert(theron_v1_native_scene_us_render_step(&bus,&cpu,&cycles)==THERON_JP_RENDER_INVALID);
 ram[0x1f8]^=1;
 /* The renderer's $CDF4 call keeps the draw and descriptor frames. */
 cpu=(TheronV1ColdCpu){.pc=0xcdf4,.sp=0xf1,.p=3};
 const uint8_t clipframe[]={0x42,0xaf,5,0x0d,0x44,0xb3,0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40};
 memcpy(ram+0x1f2,clipframe,sizeof clipframe);
 assert(ub0_render_clip_frame(&bus));
 ram[0x1f6]^=1; assert(!ub0_render_clip_frame(&bus)); ram[0x1f6]^=1;
 assert(ub0_render_clip_enter(&bus,&cpu,&cycles));
 assert(cpu.pc==0x5983 && cpu.sp==0xef && cycles==7);
 TheronV1NativeSceneFarCallSource far={0};
 assert(theron_v1_native_scene_far_call_read(raw,n,THERON_TRACK02_MD5_US_BIN,&far));
 assert(ub0_render_clip_outline(&far,&bus,&cpu,&cycles));
 assert(cpu.pc==0x5984 && cpu.sp==0xf0);
 /* Inline dispatch saves the previous zero-page pointer in this slot. */
 ram[0x1f2]=0x1c; ram[0x1f3]=0xa2;
 /* The clip callback's live descriptor uses the US table bytes. */
 ram[0x1ee]=0x16; ram[0x1ef]=0xce; ram[0x1f0]=0xf8; ram[0x1f1]=0xcd;
 ram[0x2001&0x1fff]=0; /* zero-page values are written through the bus below */
 assert(theron_v1_scene_cold_bus_write(&bus,0x2001,0x42));
 assert(theron_v1_scene_cold_bus_write(&bus,0x2002,0xaf));
 assert(theron_v1_scene_cold_bus_write(&bus,0x2003,0xf7));
 assert(theron_v1_scene_cold_bus_write(&bus,0x2004,0xcd));
 cpu=(TheronV1ColdCpu){.pc=0xc247,.sp=0xed,.p=3};
 assert(ub0_render_fields_step(&bus,&cpu,&cycles));
 assert(cpu.pc!=0xc247);
 free(raw); free(cd); free(ram); free(backup); puts("US actor and descriptor PASS");
}
int main(void) {
 check_us_actor_builder();
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"); if(!path) return getenv("FIRESTAFF_THERON_TRACK02_RAW")?0:77;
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
