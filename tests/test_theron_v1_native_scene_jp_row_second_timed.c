#include "theron_v1_native_scene_jp_row_return.h"
#include "theron_v1_native_scene_jp_row_mask_timed.h"
#include <assert.h>
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f);
 unsigned char ram[8192]={0},cd[262144]={0},bram[2048]={0};
 assert(!fseek(f,0,SEEK_END)); long length=ftell(f); assert(length>0);
 rewind(f); uint8_t *track=malloc((size_t)length); assert(track);
 assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
 const char *md5=THERON_TRACK02_MD5_JP_BIN;
 assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)length,md5));
 size_t offset=0;
 assert(theron_v1_track02_copy_raw_user_data_range(track,(size_t)length,md5,
     (0x81800u/2048u)*2352u+16u,sizeof cd,cd,sizeof cd,&offset)==THERON_TRACK02_SIGNAL_OK);
 free(track);
 TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
 const uint8_t mpr[]={0xff,0xf8,0x68,0x77,0x78,0x70,0x69,0};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 static const uint8_t frame[]={0x9b,0xcb,0xc0,0x2b,0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,frame,sizeof frame);
 ram[0]=0x68; ram[0x20]=1; ram[0x9d]=0x17; ram[0x9f]=0x10;
 ram[0xa0]=0xc8; ram[0xa1]=0x7a;
 ram[0xbe]=0x86; ram[0xbf]=0x6c; ram[0xc0]=0xae; ram[0xc1]=0x0f; ram[0xc2]=0x1d;
 TheronV1ColdCpu cpu={.pc=0xcc9b,.sp=0xee,.a=0xc0,.x=0,.y=0xae,.p=0x80},before=cpu;
 unsigned cycles=0;
 ram[0x1f3]^=1; assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f3]^=1;
 for(unsigned i=0;i<200 && cpu.pc!=0xcd0a;i++) {
  if(!jr149_step(&bus,&cpu,&cycles)) {fprintf(stderr,"failed pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr=%02x/%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4]); return 1;}
 }
 assert(cpu.pc==0xcd0a && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 assert(ram[0x9b]==0 && ram[0x9e]==0xc0 && ram[0x20]==cpu.y);
 before=cpu; ram[0x1f3]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu)); ram[0x1f3]^=1;
 uint8_t opcode;
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd0a,&opcode));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd0a,(uint8_t)(opcode^1u)));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd0a,opcode));
 for(unsigned i=0;i<200 && cpu.pc!=0xcd6e;i++) {
  if(!jr150_step(&bus,&cpu,&cycles)) {fprintf(stderr,"failed pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr=%02x/%02x\n",cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4]); return 1;}
 }
 assert(cpu.pc==0xcd6e && cpu.sp==0xed && cpu.x==0x35 && cpu.a==0x6d);
 assert(ram[0x9e]==0x44 && ram[0x15]==0x6d && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 uint8_t lo,hi;
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd6f,&lo) && lo==0x35);
 assert(theron_v1_scene_cold_bus_read(&bus,0xcd70,&hi) && hi==0x6d);
 /* The preceding $CC38 copy leaves MPR5 at $72. The $CD0C/$CD10
  * mapper calls then change MPR3 and MPR4 independently. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 ram[0x1eb]=0x0f; ram[0x1ec]=0x10; ram[0x1ed]=0x0e; ram[0x1ee]=0xcd;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0x48,.y=0x0f};
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44f0);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0f && cpu.sp==0xee);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd10);
 for(unsigned i=0;i<16 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x76));
 assert(!jr149_frame(&bus));
 /* $CD48 can skip the masked pass when $C2 bit 4 is clear. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 ram[0xc2]=0; ram[0x1ee]=0;
 cpu=(TheronV1ColdCpu){.pc=0xcd48,.sp=0xed,.p=3,.a=0,.x=0x48,.y=0xaf};
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd79 && cycles==8);
 for(unsigned i=0;i<4;i++) assert(jr151_step(&bus,&cpu,&cycles) && cycles==8);
 assert(cpu.pc==0xcdc5 && cpu.sp==0xed);
 /* $CD51's set-bit path merges the selected eight-byte source. */
 uint8_t expected[8];
 for(unsigned i=0;i<8;i++) {
  assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x6d35+i),&expected[i]));
  ram[0x82+i]=0x55;
 }
 ram[0x9b]=1;
 cpu=(TheronV1ColdCpu){.pc=0xcd51,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd54 && cycles==6);
 for(unsigned i=0;i<64 && cpu.pc!=0xcd75;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd75 && cpu.x==0xff && cpu.sp==0xed);
 for(unsigned i=0;i<8;i++) assert(ram[0x82+i]==(uint8_t)(expected[i]|0x55));
 assert(jb29_code(&bus,0xcd5f,(const uint8_t[]){0x35,0x6d},2));
 /* The first mapper has restored MPR3 while MPR4 still holds $79.
  * Saved coordinates vary with the live row. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 const uint8_t live[]={0x0f,0x50,0x0e,0xcd,0x9b,0xcb,0x80,0x2d,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,live,sizeof live);
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0x74,.y=0x81};
 before=cpu;
 /* Only bank $72 is observed for this dynamic-coordinate transition. */
 const uint8_t other_banks[]={0x71,0x73,0x74,0x75,0x76};
 for(unsigned i=0;i<sizeof other_banks;i++) {
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,other_banks[i]));
  assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 }
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 ram[0x1ed]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1; ram[0x1f3]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f3]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.a==0x0f);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44f0);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0f && cpu.sp==0xee);
 /* ZIP replay at frame 3395: $44EE restores the first $CD0C
  * mapper call with the original $32C0 row pointer still on the stack. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 const uint8_t live_32c0[]={0x0f,0x10,0x0e,0xcd,0x9b,0xcb,0xc0,0x32,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,live_32c0,sizeof live_32c0);
 ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0,.y=0xb0};
 before=cpu;
 for(unsigned i=0x1ed;i<=0x1f3;i++) {
  ram[i]^=1;
  assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[i]^=1;
 }
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu.sp--; before=cpu;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 cpu.sp++;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.a==0x0f);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44f0 && cpu.p==0);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0f && cpu.sp==0xee);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd10 && cpu.a==0x10);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44f1);
 before=cpu; ram[0x1ed]=0x0e;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]=0x12;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x77));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 for(unsigned i=0;i<16 && cpu.pc!=0xcd13;i++)
  assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* The captured $32C0 row takes the source-owned $CD47 PHA.
  * The saved accumulator occupies the old mapper return high byte. */
 cpu=(TheronV1ColdCpu){.pc=0xcd47,.sp=0xee,.p=3,.a=0,.x=0,.y=0xaf};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd48 && cpu.sp==0xed && cycles==3);
 assert(ram[0x1ee]==0);
 before=cpu; ram[0x1ee]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ee]^=1;
 /* Authentic ZIP replay $CC5F: $209E=$89 selects the carry
  * branch, with the $CD50 return above the saved zero accumulator. */
 const uint8_t cc5f_frame[]={0x50,0xcd,0x00,0x9b,0xcb,0xc0,0x32,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cc5f_frame,sizeof cc5f_frame);
 ram[0x9e]=0x89; ram[0xc2]=0x1d;
 cpu=(TheronV1ColdCpu){.pc=0xcc5f,.sp=0xeb,.p=3,.a=0,.x=0,.y=0xaf};
 before=cpu;
 for(unsigned i=0x1ec;i<=0x1f3;i++) {
  ram[i]^=1;
  assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[i]^=1;
 }
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcc61 && (cpu.p&1) && ram[0x9e]==0x44);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcc7d);
 for(unsigned i=0;i<16 && cpu.pc!=0xcd51;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd51 && cpu.sp==0xed);
 /* The captured non-merge path patches $CD6F/$CD70 from X:A.
  * $20BE/$20BF plus (Y-8) independently resolves the source. */
 ram[0xbe]=0x86; ram[0xbf]=0x6c;
 cpu=(TheronV1ColdCpu){.pc=0xcd68,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
 before=cpu; ram[0x1ec]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ec]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd6b && cycles==5);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd6e && cycles==5);
 assert(jr150_tii_source(&bus,&cpu));
 /* The clocked TII saves Y/A/X over the completed nested return. */
 TheronV1ColdCpu pushed=cpu;
 assert(jb29_push(&bus,&pushed,pushed.y) && jb29_push(&bus,&pushed,pushed.a) &&
        jb29_push(&bus,&pushed,pushed.x) && pushed.sp==0xea);
 assert(!jr150_tii_source(&bus,&cpu));
 assert(jr150_tii_resume(&bus,&cpu,0x6d35,0x2082,8,3));
 for(unsigned i=0x1eb;i<=0x1ef;i++) {
  ram[i]^=1; assert(!jr150_tii_resume(&bus,&cpu,0x6d35,0x2082,8,3)); ram[i]^=1;
 }
 assert(!jr150_tii_resume(&bus,&cpu,0x6d34,0x2082,8,3));
 assert(!jr150_tii_resume(&bus,&cpu,0x6d35,0x2083,8,3));
 assert(!jr150_tii_resume(&bus,&cpu,0x6d35,0x2082,7,3));
 assert(!jr150_tii_resume(&bus,&cpu,0x6d35,0x2082,8,2));
 /* The completed TII leaves the $32C0 plane row and saved A intact. */
 TheronV1ColdCpu plane=cpu; plane.pc=0xcd75;
 assert(jr151_frame(&bus));
 TheronV1ColdCpu plane_before=plane;
 ram[0x1f1]^=1;
 assert(!jr151_step(&bus,&plane,&cycles) && !memcmp(&plane,&plane_before,sizeof plane));
 ram[0x1f1]^=1; ram[0x1ee]^=1;
 assert(!jr151_step(&bus,&plane,&cycles) && !memcmp(&plane,&plane_before,sizeof plane));
 ram[0x1ee]^=1;
 assert(jr151_step(&bus,&plane,&cycles) && plane.pc==0xcd77 && plane.a==1);
 assert(jr151_step(&bus,&plane,&cycles) && plane.pc==0xcd79 && ram[0x9b]==1);
 assert(jr151_step(&bus,&plane,&cycles) && plane.pc==0xcd7c);
 before=cpu; before.x^=1; assert(!jr150_tii_source(&bus,&before));
 ram[0xbe]^=1; assert(!jr150_tii_source(&bus,&cpu)); ram[0xbe]^=1;
 ram[0x1f1]^=1; assert(!jr150_tii_source(&bus,&cpu)); ram[0x1f1]^=1;
 /* The plane owner executes the same LSR $9E opcode. Its input
  * carry must not enter bit 7 either. Use the existing $2D80 row. */
 ram[0x1f1]=0x80; ram[0x1f2]=0x2d; ram[0x9e]=0x89;
 cpu=(TheronV1ColdCpu){.pc=0xcc5f,.sp=0xeb,.p=3,.a=0,.x=0,.y=0xaf};
 assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcc61 &&
        (cpu.p&1) && ram[0x9e]==0x44);
 /* Resume the independent $CD15 test below with its prior mapper. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 /* $CD15 loads live indirect data. These are unit test inputs,
  * not a captured runtime state. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 ram[0xbe]=0x00; ram[0xbf]=0x22; ram[0xc0]=4;
 ram[0x204]=0x37;
 cpu=(TheronV1ColdCpu){.pc=0xcd13,.sp=0xee,.p=0};
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd15 && cpu.y==4 && cycles==4);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd17 && cpu.a==0x37 && cycles==7);
 assert(jr150_step(&bus,&cpu,&cycles) && ram[0x9e]==0x37);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.y==5);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd1c);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd23);
 ram[0xbf]=0; ram[0xbe]=0;
 cpu=(TheronV1ColdCpu){.pc=0xcd15,.sp=0xee,.y=4};
 before=cpu;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0xbf]=0x22; ram[0x204]=0;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.a==0 && (cpu.p&2u));
 /* Exercise the alternate branches with controlled unit inputs. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 ram[0xc0]=0; ram[0xbe]=0; ram[0xbf]=0x22; ram[0x200]=0;
 cpu=(TheronV1ColdCpu){.pc=0xcd13,.sp=0xee,.p=0};
 for(unsigned i=0;i<8 && cpu.pc!=0xcd20;i++)
  assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd20 && ram[0xc0]==1);
 before=cpu;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x9e]=0x20; ram[0x204]=0x40; ram[0x205]=0x81;
 cpu=(TheronV1ColdCpu){.pc=0xcd24,.sp=0xee,.y=4,.p=0};
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd27 && cycles==6);
 for(unsigned i=0;i<40 && cpu.pc!=0xcd44;i++) {
  if(!jr150_step(&bus,&cpu,&cycles)) {
   fprintf(stderr,"alternate failed pc=%04x sp=%02x mpr3=%02x\n",cpu.pc,cpu.sp,bus.mpr[3]); return 1;
  }
 }
 assert(cpu.pc==0xcd44 && cpu.sp==0xeb && bus.mpr[3]==0x74);
 assert(ram[0xbe]==0x81 && ram[0xbf]==0xa3);
 before=cpu; cpu.sp--;
 assert(!jr150_step(&bus,&cpu,&cycles)); cpu=before;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x73));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 ram[0x1ea]^=1; before=cpu;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ea]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd45 && cpu.y==0);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd47 && cpu.a==1);
 /* $CD47 requires a separate continuation for the saved coordinates. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x75));
 before=(TheronV1ColdCpu){.pc=0xcd44,.sp=0xeb,.p=0}; cpu=before;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 /* Captured $44EE mapper return for the $2F40 row pointer. */
 const uint8_t live_frame[]={0x0f,0x11,0x0e,0xcd,0x9b,0xcb,0x40,0x2f,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,live_frame,sizeof live_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0,.y=0};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.a==0x0f);
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* Captured $44EE mapper return with the $3100 row pointer. */
 const uint8_t frame_3100[]={0x0f,0x10,0x0e,0xcd,0x9b,0xcb,0x00,0x31,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,frame_3100,sizeof frame_3100);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0,.y=0x4c};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.a==0x0f);
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* Captured $CD48 with the $3100 row pointer and saved accumulator. */
 const uint8_t frame_cd48[]={0,0x9b,0xcb,0x00,0x31,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ee,frame_cd48,sizeof frame_cd48);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0xc2]=0x1d; ram[0x9e]=0x89;
 cpu=(TheronV1ColdCpu){.pc=0xcd48,.sp=0xed,.p=3,.a=0,.x=0,.y=0x5b};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd4b && cycles==6);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd4e && cycles==6);
 for(unsigned i=0;i<32 && cpu.pc!=0xcd51;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd51 && cpu.sp==0xed && ram[0x9e]==0x44);
 /* Continue the captured $3100 row through both $CD51 branches.
  * $209B is controlled here to exercise each source-defined branch. */
 for(unsigned branch=0;branch<2;branch++) {
  memcpy(ram+0x1ee,frame_cd48,sizeof frame_cd48);
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
  ram[0xbe]=0x86; ram[0xbf]=0x6c; ram[0xc0]=0x5a;
  ram[0xc1]=0x0f; ram[0xc2]=0x1d; ram[0x9e]=0x89; ram[0x9b]=branch;
  cpu=(TheronV1ColdCpu){.pc=0xcd48,.sp=0xed,.p=3,.a=0,.x=0,.y=0x5b};
  for(unsigned i=0;i<32 && cpu.pc!=0xcd51;i++) assert(jr150_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcd51 && cpu.a==0x6c && cpu.x==0xe1 && cpu.y==0x63);
  assert(jr150_step(&bus,&cpu,&cycles));
  assert(cpu.pc==(branch?0xcd54:0xcd68));
  if(!branch) {
   for(unsigned i=0;i<4 && cpu.pc!=0xcd6e;i++) assert(jr150_step(&bus,&cpu,&cycles));
   assert(cpu.pc==0xcd6e && jr150_tii_source(&bus,&cpu));
   assert(jr150_tii_resume(&bus,&cpu,0x6ce1,0x2082,8,3));
   ram[0x1f2]^=1; assert(!jr150_tii_source(&bus,&cpu)); ram[0x1f2]^=1;
  } else {
   for(unsigned i=0;i<80 && cpu.pc!=0xcd75;i++) assert(jr150_step(&bus,&cpu,&cycles));
   assert(cpu.pc==0xcd75 && jr151_frame(&bus));
   assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd77);
   assert(jr151_step(&bus,&cpu,&cycles) && cpu.pc==0xcd79);
   ram[0x1f2]^=1; before=cpu;
   assert(!jr151_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
   ram[0x1f2]^=1;
   /* Continue the source-defined plane selections. Transfer timing is
    * covered by the loaded-TII tests; copy the mapped bytes for this
    * CPU-owner continuation test. */
   unsigned transfers=0,steps=0;
   while(cpu.pc!=0xcdc5u) {
    assert(++steps<500);
    if(cpu.pc==0xcd85u || cpu.pc==0xcd98u || cpu.pc==0xcdabu || cpu.pc==0xcdbeu) {
     uint16_t src,dst;
     assert(jr151_tii_source(&bus,&cpu,&src,&dst));
     assert(dst==(transfers==0?0x2062u:transfers==1?0x2072u:0x207au));
     for(unsigned j=0;j<8;j++) {
      uint8_t v;
      assert(theron_v1_scene_cold_bus_read(&bus,src+j,&v));
      assert(theron_v1_scene_cold_bus_write(&bus,dst+j,v));
     }
     ++transfers; cpu.pc+=7;
    } else assert(jr151_step(&bus,&cpu,&cycles));
   }
   assert(transfers==3 && cpu.sp==0xed && bus.mpr[5]==0x72);
   for(steps=0;cpu.pc!=0xc6c3u;steps++) {
    assert(steps<500 && jr152_step(&bus,&cpu,&cycles));
   }
   assert(jr152_tile_entry(&bus,&cpu));
   before=cpu; ram[0x1f2]^=1;
   assert(!jr152_tile_entry(&bus,&cpu) && !memcmp(&cpu,&before,sizeof cpu));
   ram[0x1f2]^=1;
  }
 }
 /* Captured $CB9C return with the $3100 row pointer. The
  * accumulator and registers are from the live callback return. */
 const uint8_t cb9c_frame[]={0x9b,0xcb,0x00,0x31,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,cb9c_frame,sizeof cb9c_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0,.a=0x10,.x=8,.y=0x10};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr237_frame(&bus,&cpu));
 /* Control $27A4 to exercise the source-defined increment and branch. */
 assert(theron_v1_scene_cold_bus_write(&bus,0x27a4,0));
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cpu.a==0 && cycles==5);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcba0 && cpu.a==1);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcba2 && cpu.a==1);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcba5);
 assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcbae);
 /* Captured $44EE during the $CC9B callback's first mapper call. */
 const uint8_t callback_44ee[]={0x10,0x10,0x9f,0xcc,0x9b,0xcb,0x00,0x31,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,callback_44ee,sizeof callback_44ee);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68;
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x78,.x=8,.y=0x10};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef && cpu.a==0x10);
 for(unsigned i=0;i<32 && cpu.pc!=0xcca4;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcca4 && cpu.sp==0xee && bus.mpr[3]==0x78 && bus.mpr[4]==0x79);
 /* The $CCF8 return retains the captured $3100 row pointer.
  * Control Y to exercise the coordinate carry path in $C589. */
 const uint8_t carry_frame[]={0xf8,0xcc,0,0x9b,0xcb,0x00,0x31,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,carry_frame,sizeof carry_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0xa0]=0xfa; ram[0xa1]=0x20;
 cpu=(TheronV1ColdCpu){.pc=0xc589,.sp=0xeb,.p=1,.y=0xc8};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58b);
 for(unsigned i=0;i<16 && cpu.pc!=0xcd08;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd08 && cpu.sp==0xee && ram[0xa0]==0xc2 && ram[0xa1]==0x21);
 /* $CD0A after the mapped $CCF8 tile-cursor return. */
 const uint8_t cd0a_frame[]={0xf8,0xcc,0,0x9b,0xcb,0xc0,0x32,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cd0a_frame,sizeof cd0a_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2,.a=0,.x=0,.y=0xb0};
 before=cpu; ram[0x1ec]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ec]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0c);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44e7 && cpu.sp==0xec);
 /* Strict $44EE mapper for the $3480 row, first return $CD0E. */
 const uint8_t row3480_frame[]={0x0f,0x10,0x0e,0xcd,0x9b,0xcb,0x80,0x34,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1eb,row3480_frame,sizeof row3480_frame);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0,.y=0x45};
 before=cpu; ram[0x1ed]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ed]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef);
 for(unsigned i=0;i<4 && cpu.pc!=0xcd0f;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd0f && cpu.sp==0xee);
 /* Strict $CD0A following $CCF8 on row $3480. */
 const uint8_t cd0a_3480[]={0xf8,0xcc,0,0x9b,0xcb,0x80,0x34,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cd0a_3480,sizeof cd0a_3480);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2,.a=0,.x=0,.y=0x45};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0c);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44e7 && cpu.sp==0xec);
 /* The preceding authentic $2BC0 row also returns through $CCF8. */
 const uint8_t cd0a_2bc0[]={0xf8,0xcc,0,0x9b,0xcb,0xc0,0x2b,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cd0a_2bc0,sizeof cd0a_2bc0);
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2,.a=0,.x=0xf3,.y=0x4b};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0c);
 /* Strict $CD6E transfer on $3480: source $6D5E + ($33-$08). */
 const uint8_t tii3480[]={0x50,0xcd,0,0x9b,0xcb,0x80,0x34,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,tii3480,sizeof tii3480);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0xbe]=0x5e; ram[0xbf]=0x6d;
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x89));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd70,0x6d));
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6d,.x=0x89,.y=0x33};
 assert(jr150_tii_source(&bus,&cpu));
 pushed=cpu;
 assert(jb29_push(&bus,&pushed,pushed.y) && jb29_push(&bus,&pushed,pushed.a) &&
        jb29_push(&bus,&pushed,pushed.x));
 assert(!jr150_tii_source(&bus,&cpu));
 assert(jr150_tii_resume(&bus,&cpu,0x6d89,0x2082,8,3));
 ram[0x1f2]^=1;
 assert(!jr150_tii_resume(&bus,&cpu,0x6d89,0x2082,8,3));
 ram[0x1f2]^=1;
 /* Strict $CD6E transfer on the $3640 row, observed in JP live replay.
  * $CC7D resolves $6C86 + ($0F-$08) = $6C8D. */
 const uint8_t tii3640[]={0x50,0xcd,0,0x9b,0xcb,0x40,0x36,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,tii3640,sizeof tii3640);
 ram[0xbe]=0x86; ram[0xbf]=0x6c;
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x8d));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd70,0x6c));
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6c,.x=0x8d,.y=0x0f};
 assert(jr150_tii_source(&bus,&cpu));
 pushed=cpu;
 assert(jb29_push(&bus,&pushed,pushed.y) && jb29_push(&bus,&pushed,pushed.a) &&
        jb29_push(&bus,&pushed,pushed.x));
 assert(jr150_tii_resume(&bus,&cpu,0x6c8d,0x2082,8,3));
 ram[0x1f2]^=1;
 assert(!jr150_tii_resume(&bus,&cpu,0x6c8d,0x2082,8,3));
 ram[0x1f2]^=1;
 /* The live $3800 row begins after $3640 and retains the $CCF8 return. */
 const uint8_t next3800[]={0xf8,0xcc,0,0x9b,0xcb,0,0x38,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,next3800,sizeof next3800);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2,.y=0x32};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0c);
 /* The cold $3480 callback reaches $CD0A directly, without
  * the $CCF8 return. Retain the saved accumulator and outer row. */
 const uint8_t direct3480[]={0x10,0x9b,0xc7,0x9b,0xcb,0x80,0x34,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,direct3480,sizeof direct3480);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=0};
 before=cpu; ram[0x1f1]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f1]^=1;
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd0c);
 assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0x44e7);
 for(unsigned i=0;i<16 && cpu.pc!=0xcd0f;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd0f && cpu.sp==0xee);
 /* The cold $3640 cursor return retains $CCF8 and the same
  * outer frame while both mapper calls change the banks. */
 const uint8_t cursor3640[]={0xf8,0xcc,0,0x9b,0xcb,0x40,0x36,
  0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cursor3640,sizeof cursor3640);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++)
  assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee);
 /* $3800 traverses both mapper calls with $CD0E on the stack. */
 memcpy(ram+0x1ec,next3800,sizeof next3800);
 ram[0x1eb]=0x0f; /* Saved mapper input, restored by PLA. */
 ram[0x1ec]=0; /* PHP overwrote the completed $CCF8 low byte. */
 ram[0x1ed]=0x0e; ram[0x1ee]=0xcd;
 ram[0x1ef]=0x9b; ram[0x1f0]=0xcb; ram[0x1f1]=0; ram[0x1f2]=0x38;
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xea,.p=0,.a=0x77,.x=0,.y=0x32};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++)
  assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* $3800 resolves $6C86 + ($63-$08) = $6CE1. */
 const uint8_t tii3800[]={0x50,0xcd,0,0x9b,0xcb,0,0x38,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,tii3800,sizeof tii3800);
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0xe1));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd70,0x6c));
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6c,.x=0xe1,.y=0x63};
 assert(jr150_tii_source(&bus,&cpu));
 pushed=cpu;
 assert(jb29_push(&bus,&pushed,pushed.y) && jb29_push(&bus,&pushed,pushed.a) &&
        jb29_push(&bus,&pushed,pushed.x));
 assert(jr150_tii_resume(&bus,&cpu,0x6ce1,0x2082,8,3));
 ram[0x1f2]^=1; assert(!jr150_tii_resume(&bus,&cpu,0x6ce1,0x2082,8,3));
 ram[0x1f2]^=1;
 /* The $3800 plane returns to the scanner at $CB9C with the
  * callback return removed and the row pointer still saved. */
 const uint8_t returned3800[]={0x9b,0xcb,0,0x38,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ef,returned3800,sizeof returned3800);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0,.a=0x10,.x=8,.y=0x10};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr237_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1; ram[0x7a4]=3;
 for(unsigned i=0;i<5;i++) assert(jr237_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcba7 && ram[0x7a4]==0);
 /* $CB99 calls $CC9B again after the $3800 plane returns.
  * The saved row and source frame must survive both mapper calls. */
 const uint8_t reentry3800[]={0x9b,0xc7,0x9b,0xcb,0,0x38,0xd2,0xc1,0x70,0x4d,
  0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ed,reentry3800,sizeof reentry3800);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68; ram[0x9f]=0x0f; ram[0x9d]=0;
 cpu=(TheronV1ColdCpu){.pc=0xcc9b,.sp=0xee,.p=0,.a=1,.x=8,.y=0x10};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcd0a;i++) assert(jr149_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd0a && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* $39C0 resolves $6C86 + ($B7-$08) = $6D35. */
 const uint8_t tii39c0[]={0x50,0xcd,0,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,tii39c0,sizeof tii39c0);
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd6f,0x35));
 assert(theron_v1_scene_cold_bus_write(&bus,0xcd70,0x6d));
 cpu=(TheronV1ColdCpu){.pc=0xcd6e,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
 assert(theron_v1_scene_cold_bus_write(&bus,0x20be,0x86));
 assert(theron_v1_scene_cold_bus_write(&bus,0x20bf,0x6c));
 assert(jr150_tii_source(&bus,&cpu));
 pushed=cpu;
 assert(jb29_push(&bus,&pushed,pushed.y) && jb29_push(&bus,&pushed,pushed.a) &&
        jb29_push(&bus,&pushed,pushed.x));
 assert(jr150_tii_resume(&bus,&cpu,0x6d35,0x2082,8,3));
 ram[0x1f2]^=1; assert(!jr150_tii_resume(&bus,&cpu,0x6d35,0x2082,8,3));
 ram[0x1f2]^=1;
 {
  uint8_t lo=ram[0x1f1], hi=ram[0x1f2];
  for(unsigned n=0;n<=10;n++) {
   unsigned row=0x2bc0u+n*0x1c0u;
   ram[0x1f1]=(uint8_t)row; ram[0x1f2]=(uint8_t)(row>>8);
   assert(jr150_row_pointer(&bus,0x21f1));
   ram[0x1f1]^=1; assert(!jr150_row_pointer(&bus,0x21f1));
  }
  ram[0x1f1]=0; ram[0x1f2]=0x3f;
  assert(!jr150_row_pointer(&bus,0x21f1));
  ram[0x1f1]=lo; ram[0x1f2]=hi;
 }
 {
  uint8_t lo=ram[0x1f1], hi=ram[0x1f2];
  ram[0x1ef]=0x9b; ram[0x1f0]=0xcb;
  for(unsigned n=0;n<10;n++) {
   unsigned row=0x2bc0u+n*0x1c0u;
   ram[0x1f1]=(uint8_t)row; ram[0x1f2]=(uint8_t)(row>>8);
   assert(jr237_row_return(&bus,0xcb9b));
   assert(!jr237_row_return(&bus,0xcbd6));
   ram[0x1f1]^=1; assert(!jr237_row_return(&bus,0xcb9b));
  }
  ram[0x1f1]=0x40; ram[0x1f2]=0x3d;
  assert(jr237_row_return(&bus,0xcb9b));
  ram[0x1f1]^=1; assert(!jr237_row_return(&bus,0xcb9b));
  ram[0x1f1]=lo; ram[0x1f2]=hi;
 }
 {
  /* $C799 -> $C758 -> $CB99 -> $CC9B: retain the outer return. */
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
  const uint8_t frame[]={0x9b,0xc7,0x9b,0xcb,0xc0,0x39,0xd2,0xc1,
   0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ed,frame,sizeof frame);
  assert(jr149_nested_frame(&bus));
  for(unsigned n=0;n<=10;n++) {
   unsigned row=0x2bc0u+n*0x1c0u;
   ram[0x1f1]=(uint8_t)row; ram[0x1f2]=(uint8_t)(row>>8);
   assert(jr149_nested_frame(&bus) && jr149_frame(&bus));
   ram[0x1f1]^=1; assert(!jr149_nested_frame(&bus));
  }
  ram[0x1f1]=0x41; ram[0x1f2]=0x3d;
  assert(!jr149_nested_frame(&bus));
  ram[0x1f1]=0xc0; ram[0x1f2]=0x39;
  for(unsigned i=0;i<sizeof frame;i++) {
   if(i==4 || i==5) continue;
   ram[0x1ed+i]^=1; assert(!jr149_nested_frame(&bus)); ram[0x1ed+i]^=1;
  }
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x79));
  assert(!jr149_nested_frame(&bus));
 }
 /* The live $3B80 row enters $CD0A after the $CCF8 return. */
 const uint8_t cd0a_3b80[]={0xf8,0xcc,0,0x9b,0xcb,0x80,0x3b,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cd0a_3b80,sizeof cd0a_3b80);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68; ram[0xc1]=0x0f;
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 /* The observed $3D40 row returns through $CCF8 into $CD0A. */
 const uint8_t cd0a_3d40[]={0xf8,0xcc,0,0x9b,0xcb,0x40,0x3d,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cd0a_3d40,sizeof cd0a_3d40);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
 ram[0]=0x68; ram[0xc1]=0x0f;
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 && bus.mpr[4]==0x78);
 {
 /* The observed $2BC0 row also enters the mapper with MPR5=$72.
  * The saved return and row must both remain intact. */
 const uint8_t cd0a_2bc0[]={0xf8,0xcc,0,0x9b,0xcb,0xc0,0x2b,0xd2,0xc1,
  0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
 memcpy(ram+0x1ec,cd0a_2bc0,sizeof cd0a_2bc0);
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
 ram[0]=0x68; ram[0xc1]=0x0f;
 cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2};
 before=cpu; ram[0x1f2]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1f2]^=1; ram[0x1ec]^=1;
 assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
 ram[0x1ec]^=1;
 for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
 assert(cpu.pc==0xcd13 && cpu.sp==0xee && bus.mpr[3]==0x77 &&
        bus.mpr[4]==0x78 && bus.mpr[5]==0x72);
 }
 {
  /* The next observed $72-bank row is $2D80. */
  const uint8_t frame[]={0xf8,0xcc,0,0x9b,0xcb,0x80,0x2d,0xd2,0xc1,
   0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ec,frame,sizeof frame);
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
  cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2};
  before=cpu; ram[0x1f1]^=1;
  assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[0x1f1]^=1;
  for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcd13 && bus.mpr[5]==0x72);
 }
 {
  /* Captured masked merge after $CC8F, with MPR5=$72 and row $2BC0. */
  const uint8_t frame[]={0x50,0xcd,0,0x9b,0xcb,0xc0,0x2b,0xd2,0xc1,
   0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ec,frame,sizeof frame);
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
  cpu=(TheronV1ColdCpu){.pc=0xcd54,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
  before=cpu; ram[0x1f3]^=1;
  assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[0x1f3]^=1;
  for(unsigned i=0;i<64 && cpu.pc!=0xcd75;i++) assert(jr150_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcd75 && cpu.sp==0xed && cpu.x==0xff);
  assert(jb29_code(&bus,0xcd5f,(const uint8_t[]){0x35,0x6d},2));
 }
 {
  /* Captured masked merge after $CC8F, with MPR5=$72 and row $2D80. */
  const uint8_t frame[]={0x50,0xcd,0,0x9b,0xcb,0x80,0x2d,0xd2,0xc1,
   0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ec,frame,sizeof frame);
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
  cpu=(TheronV1ColdCpu){.pc=0xcd54,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
  before=cpu; ram[0x1f3]^=1;
  assert(!jr150_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[0x1f3]^=1;
  for(unsigned i=0;i<64 && cpu.pc!=0xcd75;i++) assert(jr150_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcd75 && cpu.sp==0xed && cpu.x==0xff);
  assert(jb29_code(&bus,0xcd5f,(const uint8_t[]){0x35,0x6d},2));
 }
 {
  /* All bounded rows share the same saved frame during the plane calls. */
  const uint8_t prefix[]={0,0x9b,0xcb};
  memcpy(ram+0x1ee,prefix,sizeof prefix);
  const uint8_t tail[]={0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1f3,tail,sizeof tail);
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  for(unsigned bank=0;bank<2;bank++) {
   assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,bank?0x72:0x69));
   for(unsigned n=0;n<=9;n++) {
    unsigned row=0x2bc0+n*0x1c0;
    ram[0x1f1]=(uint8_t)row; ram[0x1f2]=(uint8_t)(row>>8);
    assert(jr151_frame(&bus));
    ram[0x1f1]^=1; assert(!jr151_frame(&bus)); ram[0x1f1]^=1;
   }
  }
 }
 {
  /* Exercise the complete mapper and masked merge over the saved span. */
  for(unsigned n=0;n<10;n++) {
   unsigned row=0x2bc0+n*0x1c0;
   const uint8_t entry[]={0xf8,0xcc,0,0x9b,0xcb,0,0,0xd2,0xc1,0x70,0x4d,
    0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
   memcpy(ram+0x1ec,entry,sizeof entry);
   ram[0x1f1]=(uint8_t)row; ram[0x1f2]=(uint8_t)(row>>8);
   assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
   assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
   assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x72));
   ram[0]=0x68; ram[0xc1]=0x0f;
   cpu=(TheronV1ColdCpu){.pc=0xcd0a,.sp=0xee,.p=2};
   for(unsigned i=0;i<32 && cpu.pc!=0xcd13;i++) assert(jr150_step(&bus,&cpu,&cycles));
   assert(cpu.pc==0xcd13 && cpu.sp==0xee);
   ram[0x1ec]=0x50; ram[0x1ed]=0xcd; ram[0x1ee]=0;
   cpu=(TheronV1ColdCpu){.pc=0xcd54,.sp=0xed,.p=0,.a=0x6d,.x=0x35,.y=0xb7};
   for(unsigned i=0;i<64 && cpu.pc!=0xcd75;i++) assert(jr150_step(&bus,&cpu,&cycles));
   assert(cpu.pc==0xcd75 && cpu.sp==0xed && cpu.x==0xff);
  }
 }
 {
  /* $CBD4 and $CC95 call the same plane service with different returns. */
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
  for(unsigned n=0;n<=10;n++) {
   unsigned row=0x2bc0+n*0x1c0;
   const uint8_t tail[]={0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
   memcpy(ram+0x1f3,tail,sizeof tail);
   ram[0x1f1]=(uint8_t)row; ram[0x1f2]=(uint8_t)(row>>8);
   ram[0x1ef]=0xd6; ram[0x1f0]=0xcb;
   assert(jblookup_row_frame(&bus));
   cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xee,.a=4,.p=0};
   assert(jblookup_plane_dispatch(&bus,&cpu,&cycles,false) && cpu.pc==0xcbfa);
   ram[0x1ed]=0x97; ram[0x1ee]=0xcc; ram[0x1ef]=0x9b; ram[0x1f0]=0xcb;
   assert(jblookup_callback_row_frame(&bus));
   cpu=(TheronV1ColdCpu){.pc=0xcbf9,.sp=0xec,.a=4,.p=0};
   assert(jblookup_plane_dispatch(&bus,&cpu,&cycles,false) && cpu.pc==0xcbfa);
   ram[0x1f1]^=1;
   assert(!jblookup_callback_row_frame(&bus)); ram[0x1f1]^=1;
  }
 }
 {
  /* $CC90 in the nested renderer may retain the live $47C0 row
   * after the mapper has selected $78/$79. */
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
  const uint8_t frame[]={0xa3,0xcc,0x9b,0xcb,0xc0,0x47,0xd2,0xc1,0x70,0x4d,
   0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ed,frame,sizeof frame);
  ram[0x26]=0x1c; ram[0x94]=0xc0; ram[0x95]=1; ram[0x96]=0x10;
  ram[0x79f]=0; ram[0x8e]=1; ram[0x71b]=0xff; ram[0x21]=0xc0; ram[0x22]=0x47;
  assert(jr149_nested_frame(&bus));
  cpu=(TheronV1ColdCpu){.pc=0xcc90,.sp=0xee,.p=2};
  TheronV1ColdCpu before=cpu;
  ram[0x1f1]^=1;
  assert(!jr149_step(&bus,&cpu,&cycles) && !memcmp(&cpu,&before,sizeof cpu));
  ram[0x1f1]^=1;
  assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc91 && cpu.y==1);
  assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xcc93 && ram[0x20]==1);
  /* First mapper updates MPR3 before MPR4 changes from $79. */
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
  ram[0x1ed]=0x97; ram[0x1ec]=0xcc; ram[0x1eb]=0; ram[0x1ea]=0x10; ram[0x1e9]=0x0f;
  cpu=(TheronV1ColdCpu){.pc=0x44ee,.sp=0xe8,.p=0};
  assert(jblookup_callback_row_frame(&bus));
  assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0x44ef);
  assert(cpu.a==0x0f && cpu.sp==0xe9);
  ram[0x1ed]^=1; assert(!jblookup_callback_row_frame(&bus)); ram[0x1ed]^=1;
  /* Return from the plane callback resumes $CC98 with the saved row. */
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  cpu=(TheronV1ColdCpu){.pc=0xcc37,.sp=0xec,.p=2};
  assert(jblookup_plane_step(&bus,&cpu,&cycles) && cpu.pc==0xcc98 && cpu.sp==0xee);
  assert(jr149_nested_frame(&bus));
  assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc721);
  ram[0x1f1]^=1; assert(!jr149_nested_frame(&bus)); ram[0x1f1]^=1;
 }
 {
  /* Captured $3F00 mapped cursor and live table geometry. */
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
  const uint8_t frame[]={0xf8,0xcc,0,0x9b,0xcb,0,0x3f,0xd2,0xc1,0x70,0x4d,
   0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ec,frame,sizeof frame);
  ram[0x26]=0x1c; ram[0x94]=0xc0; ram[0x95]=1; ram[0x96]=0x10;
  ram[0x79f]=0; ram[0x8e]=6; ram[0x71b]=0xff; ram[0x21]=0; ram[0x22]=0x3f;
  assert(jr149_c589_frame(&bus) && jr149_frame(&bus));
  cpu=(TheronV1ColdCpu){.pc=0xc589,.sp=0xeb,.p=1};
  assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58b);
  assert(jr149_step(&bus,&cpu,&cycles) && cpu.pc==0xc58c);
  ram[0x22]^=1; assert(!jr149_c589_frame(&bus)); ram[0x22]^=1;
  ram[0x94]^=1; assert(!jr149_c589_frame(&bus)); ram[0x94]^=1;
  /* $CB9C sees the same saved row after the cursor advances one tile. */
  ram[0x21]=0x10;
  assert(jb29_scene_cursor_row(&bus,0x21f1));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  ram[0x1ef]=0x9b; ram[0x1f0]=0xcb;
  cpu=(TheronV1ColdCpu){.pc=0xcb9c,.sp=0xf0,.p=0};
  assert(jr237_step(&bus,&cpu,&cycles) && cpu.pc==0xcb9f && cycles==5);
  ram[0x21]=0x11; assert(!jb29_scene_cursor_row(&bus,0x21f1));
  ram[0x21]=0xd0; ram[0x22]=0x40; assert(!jb29_scene_cursor_row(&bus,0x21f1));
  /* $CD19 is after the mapper's RTS. Bytes below SP are stale. */
  ram[0x21]=0x10; ram[0x22]=0x3f;
  ram[0x1ed]=0x19; ram[0x1ee]=0xcd;
  cpu=(TheronV1ColdCpu){.pc=0xcd19,.sp=0xee,.p=0x80,.a=0x89,.y=0x99};
  assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd1a && cpu.y==0x9a);
  /* $CD47 pushes A over the old mapper return. */
  cpu=(TheronV1ColdCpu){.pc=0xcd47,.sp=0xee,.p=0,.a=0};
  assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd48 && cpu.sp==0xed);
  ram[0xc2]=0;
  assert(jr150_step(&bus,&cpu,&cycles) && cpu.pc==0xcd79);



 }
 {
  /* A live structural row must retain the masked-merge owner in bank $69. */
  const uint8_t frame[]={0x50,0xcd,0,0x9b,0xcb,0xc0,0x2b,0xd2,0xc1,
   0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
  memcpy(ram+0x1ec,frame,sizeof frame);
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x77));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
  assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
  ram[0x26]=0x1c; ram[0x94]=0xc0; ram[0x95]=1; ram[0x96]=0x10;
  ram[0x79f]=0; ram[0x8e]=6; ram[0x71b]=0xff; ram[0x21]=0xc0; ram[0x22]=0x2b;
  assert(jb29_scene_row_pointer(&bus,0x21f1));
  cpu=(TheronV1ColdCpu){.pc=0xcd54,.sp=0xed,.p=0,.a=0x6d,.x=0x5f,.y=0xe1};
  for(unsigned i=0;i<64 && cpu.pc!=0xcd75;i++) assert(jr150_step(&bus,&cpu,&cycles));
  assert(cpu.pc==0xcd75 && cpu.sp==0xed);
 }
 /* Structural row validation uses the original table and live stride.
  * The next row is beyond the previously observed fixed bounds. */
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,2,0x68));
 assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x69));
 ram[0x26]=0x1c; ram[0x94]=0xc0; ram[0x95]=0x01; ram[0x96]=0x10;
 ram[0x79f]=0; ram[0x8e]=6; ram[0x71b]=0xff;
 ram[0x21]=0; ram[0x22]=0x3f; ram[0x1f1]=0; ram[0x1f2]=0x3f;
 assert(jb29_scene_row_pointer(&bus,0x21f1));
 ram[0x94]^=1; assert(!jb29_scene_row_pointer(&bus,0x21f1)); ram[0x94]^=1;
 ram[0x8e]=0; assert(!jb29_scene_row_pointer(&bus,0x21f1)); ram[0x8e]=6;
 ram[0x22]^=1; assert(!jb29_scene_row_pointer(&bus,0x21f1)); ram[0x22]^=1;
 ram[0x1f1]^=1; assert(!jb29_scene_row_pointer(&bus,0x21f1)); ram[0x1f1]^=1;
 {
  uint8_t opcode; assert(jb29_read(&bus,0xc382,&opcode));
  assert(jb29_write(&bus,0xc382,(uint8_t)(opcode^1)));
  assert(!jb29_scene_row_pointer(&bus,0x21f1));
  assert(jb29_write(&bus,0xc382,opcode));
 }
 puts("PASS: qualified JP second row and resolved transfer source");
 return 0;
}
