#include "../src/theron/theron_v1_native_scene_jp_blookup.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv)
{
 assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
 unsigned char media[0x51800],ram[8192]={0},cd[262144]={0},bram[2048]={0};
 assert(fread(media,1,sizeof media,f)==sizeof media); fclose(f);
 memcpy(cd,media+0x11800,sizeof cd);
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x79,0x7a,0x70,0x69,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1f8,frame,sizeof frame);
 ram[1]=0x44; ram[2]=0xa2; ram[3]=0x91; ram[4]=0xb7;
 ram[0x4b]=0xfe; ram[0x4c]=0xff;
 TheronV1ColdCpu cpu={.pc=0xb791,.sp=0xf7,.p=0x80},before=cpu;
 unsigned cycles=0;
 assert(jblookup_frame(&bus)); ram[0x1fc]^=1;
 assert(!jblookup_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1fc]^=1;
 for(unsigned i=0;i<5 && cpu.pc!=0x5981;i++) assert(jblookup_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x5981 && cpu.sp==0xf3);
 /* $5981 consumed both JSR frames and saved the old pointer. */
 ram[0x1f6]=0x44; ram[0x1f7]=0xa2;
 ram[1]=0x98; ram[2]=0xb7; ram[3]=0x20; ram[4]=0xa6;
 cpu.pc=0xa620; cpu.sp=0xf5; cpu.x=2; cpu.y=0;
 for(unsigned i=0;i<20 && cpu.pc!=0x59a3;i++) assert(jblookup_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x59a3 && ram[0x52]==0x0a && ram[0x57]==2 && ram[0x58]==0);
 for(unsigned i=0;i<20 && cpu.pc!=0xb79c;i++) assert(jblookup_tail_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb79c && cpu.sp==0xf7 && ram[1]==0x44 && ram[2]==0xa2);
 cpu=(TheronV1ColdCpu){.pc=0xb79c,.sp=0xf7,.p=2};
 ram[0x47]=0;
 for(unsigned i=0;i<20 && cpu.pc!=0xb028;i++) assert(jbpred_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb028 && cpu.sp==0xf9);
 /* The second scanner row enters the same lookup at $B7EA. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 memcpy(ram+0x1f8,frame,sizeof frame);
 ram[1]=0x4d; ram[2]=0xa2; ram[3]=0xea; ram[4]=0xb7;
 cpu=(TheronV1ColdCpu){.pc=0xb7ea,.sp=0xf7,.p=0};
 before=cpu;
 assert(jblookup_alt_frame(&bus)); ram[0x1fc]^=1;
 assert(!jblookup_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1fc]^=1;
 for(unsigned i=0;i<5 && cpu.pc!=0x5981;i++) assert(jblookup_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x5981 && cpu.sp==0xf3);
 ram[0x1f6]=0x4d; ram[0x1f7]=0xa2;
 ram[1]=0xf1; ram[2]=0xb7; ram[3]=0x20; ram[4]=0xa6;
 cpu.pc=0xa620; cpu.sp=0xf5;
 for(unsigned i=0;i<20 && cpu.pc!=0x59a3;i++) assert(jblookup_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x59a3 && ram[0x52]==0x0b);
 for(unsigned i=0;i<20 && cpu.pc!=0xb7f5;i++) assert(jblookup_tail_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb7f5 && cpu.sp==0xf7);
 ram[0x47]=0;
 for(unsigned i=0;i<20 && cpu.pc!=0xb7f8;i++) assert(jbpred_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xb7f8 && cpu.sp==0xf7);
 assert(jblookup_post_step(&bus,&cpu,&cycles) && cpu.pc==0xb7fa);
 assert(cpu.pc==0xb7fa && cpu.sp==0xf7);
 for(unsigned i=0;i<10 && cpu.pc!=0x5981;i++) assert(jblookup_post_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0x5981 && cpu.sp==0xf3);
 ram[0x1f6]=0x4d; ram[0x1f7]=0xa2;
 ram[1]=0xfc; ram[2]=0xb7; ram[3]=0x97; ram[4]=0xc1;
 cpu.pc=0xc197; cpu.sp=0xf5;
 assert(jblookup_post_step(&bus,&cpu,&cycles) && cpu.pc==0xc39e && cpu.sp==0xf3);
 /* $C39E TAI and the following JSR use the second-row frame. */
 ram[0x1f4]=0x99; ram[0x1f5]=0xc1; ram[0x1f6]=0x4d; ram[0x1f7]=0xa2;
 ram[1]=0xfc; ram[2]=0xb7; ram[3]=0x97; ram[4]=0xc1;
 cpu=(TheronV1ColdCpu){.pc=0xc39e,.sp=0xf3,.p=0};
 assert(jblookup_clip_frame(&bus,&cpu));
 before=cpu; ram[0x1f4]^=1;
 assert(!jblookup_clip_frame(&bus,&cpu) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f4]^=1;
 cpu.pc=0xc3a5; assert(jblookup_clip_jsr(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc200 && cpu.sp==0xf1 && cycles==7 &&
        ram[0x1f2]==0xa7 && ram[0x1f3]==0xc3);
 /* A nonzero clip selects the direct row and its two mapper calls. */
 ram[0x1f6]=0x4d; ram[0x1f7]=0xa2;
 ram[0x1f8]=0x27; ram[0x1f9]=0xb0;
 ram[1]=0xfc; ram[2]=0xb7; ram[3]=0x97; ram[4]=0xc1;
 ram[0]=0; ram[0xc1]=0x7a; ram[0xbe]=0x86; ram[0xbf]=0x6c;
 cpu=(TheronV1ColdCpu){.pc=0xc19a,.sp=0xf5,.p=0}; before=cpu;
 ram[0x1f6]^=1;
 assert(!jblookup_direct_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f6]^=1;
 for(unsigned i=0;i<100 && cpu.pc!=0xc1b0;i++) assert(jblookup_direct_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc1b0 && cpu.sp==0xf5 && bus.mpr[3]==0x7a && bus.mpr[4]==0x7b);
 unsigned bits=0; for(unsigned i=0;i<5;i++) bits+=(ram[0xc2]>>i)&1u;
 for(unsigned i=0;i<100 && cpu.pc!=0xcb5a;i++) assert(jblookup_direct_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcb5a && cpu.sp==0xf2 && ram[0xc3]==(uint8_t)(2u*bits-2u));
 assert(ram[0x1f3]==0xd2 && ram[0x1f4]==0xc1 && ram[0x1f5]==0x70);
 /* Resume after the clocked $CB5A TII and map the next plane. */
 cpu.pc=0xcb61;
 ram[0x9f]=0x76;
 for(unsigned i=0;i<100 && cpu.pc!=0xc4ab;i++) assert(jblookup_direct_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xc4ab && cpu.sp==0xf0 && bus.mpr[3]==0x76 && bus.mpr[4]==0x77);
 assert(ram[0x1f1]==0x6c && ram[0x1f2]==0xcb);
 /* $C4AB returns to the direct row's count and plane loop. */
 cpu.pc=0xcb6d; cpu.sp=0xf2;
 assert(jb29_write(&bus,0x27a2,0));
 for(unsigned i=0;i<20 && cpu.pc!=0xcbf9;i++) assert(jblookup_direct_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbf9 && cpu.sp==0xef && cpu.a==4);
 assert(ram[0x1f0]==0x80 && ram[0x1f1]==0xcb);
 /* The plane uses the live direct-row frame and returns to $CB81. */
 cpu.pc=0xcbf9; cpu.sp=0xef;
 before=cpu; ram[0x1f3]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 for(unsigned i=0;i<1000 && cpu.pc!=0xcb81;i++) assert(jblookup_plane_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcb81 && cpu.sp==0xf1);
 /* The final row setup brackets the $CC9B call with two saved bytes. */
 cpu.pc=0xcb85; cpu.sp=0xf2;
 ram[0x8f]=7; ram[0x22]=0x42; ram[0x21]=0x76;
 for(unsigned i=0;i<5 && cpu.pc!=0xcb8c;i++) assert(jblookup_direct_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcb8c && ram[0xc4]==7);
 /* The timed TII resumes at $CB93. */
 cpu.pc=0xcb93;
 for(unsigned i=0;i<10 && cpu.pc!=0xcc9b;i++) assert(jblookup_direct_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcc9b && cpu.sp==0xee && ram[0x1ef]==0x9b &&
        ram[0x1f0]==0xcb && ram[0x1f1]==0x76 && ram[0x1f2]==0x42);
 /* The alternate direct-row caller has $CBD6 at $21EF and two
  * saved coordinates above the original caller frame. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t alt[]={0xd6,0xcb,0xc0,0x2b,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,alt,sizeof alt);
 ram[0]=0x68; ram[0x9f]=0x10; ram[0xc1]=0x0f; ram[0xbe]=0; ram[0xbf]=0x6d;
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.a=4,.p=0};
 /* $3800 returns through the same $CBD6 call to $CBF9. */
 ram[0x1f1]=0; ram[0x1f2]=0x38;
 before=cpu; ram[0x1f2]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa);
 cpu.pc=0xcbf9;
 /* Live $3640 row at $CBF9 retains the original $CBD6 return. */
 ram[0x1f1]=0x40; ram[0x1f2]=0x36;
 before=cpu; ram[0x1f3]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcbfa);
 ram[0x1f1]=0xc0; ram[0x1f2]=0x2b;
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.a=4,.p=0};
 before=cpu; ram[0x1ef]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ef]^=1;
 for(unsigned i=0;i<2000 && cpu.pc!=0xcbd7;i++) {
  if(!jblookup_plane_step(&bus,&cpu,&cycles)) {
   fprintf(stderr,"plane pc=%04x sp=%02x p=%02x mpr=%02x/%02x/%02x\n",
       cpu.pc,cpu.sp,cpu.p,bus.mpr[3],bus.mpr[4],bus.mpr[5]); return 1;
  }
 }
 assert(cpu.pc==0xcbd7 && cpu.sp==0xf0 && bus.mpr[5]==0x69);
 /* The final nested $39C0 row calls $CBF9 from $CBD4. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 ram[0x1f1]=0xc0; ram[0x1f2]=0x39; ram[0xc1]=0x0f; ram[0xbe]=0; ram[0xbf]=0x6d;
 cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.a=4,.p=0};
 before=cpu; ram[0x1f3]^=1;
 assert(!jblookup_plane_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 for(unsigned i=0;i<2000 && cpu.pc!=0xcbd7;i++) assert(jblookup_plane_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcbd7 && cpu.sp==0xf0 && bus.mpr[5]==0x69);
 puts("PASS: qualified JP sentinel lookup and predicate"); return 0;
}
