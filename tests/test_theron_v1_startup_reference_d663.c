#include "theron_v1_startup_reference_d663.h"
#include "theron_v1_startup_object.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,unsigned at,uint16_t v)
{ ram[at]=(uint8_t)v; ram[at+1]=(uint8_t)(v>>8); }
static void frame(uint8_t *r,bool jp)
{
 word(r,0x1f1,jp?0xd81d:0xd830); word(r,0x1f3,jp?0x4577:0x457d);
 word(r,0x1f5,jp?0xcc94:0xcca7); word(r,0x1f7,jp?0x4577:0x457d);
 word(r,0x1f9,jp?0x4621:0x4627); r[0x1fb]=0x69;
 word(r,0x1fc,jp?0x4204:0x4207); word(r,0x1fe,0x403f);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 for(unsigned bank=0;bank<=6;bank+=2) for(unsigned i=0;i<8192;i++) {
  size_t u=(jp?0x81800u:0x82000u)+bank*8192u+i;
  size_t at=(u/2048u)*2352u+16u+u%2048u;
  CHECK(at<(size_t)len); cd[bank*8192u+i]=raw[at];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 frame(ram,jp);
 uint16_t start=jp?0xd663:0xd676, test=jp?0x5b97:0x5b99;
 TheronV1ColdCpu c={start,0,3,0,0x45,0xf0}, before=c; unsigned n=0;
 for(unsigned i=0xf1;i<=0xff;i++) {
  ram[0x100+i]^=1;
  CHECK(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); ram[0x100+i]^=1;
 }
 bus.mpr[6]=0x6c;
 CHECK(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp)); bus.mpr[6]=0x6a;
 /* Each operand and opcode is checked at its instruction boundary. */
 static const unsigned offsets[]={0,3,4,7,10,11,14,17,19,22,24,26,29,30,32,35,38,40,43,44,47,48,55,56};
 static const unsigned lens[]={3,1,3,3,1,3,3,2,3,2,2,3,1,2,3,3,2,3,1,3,1,2,1,1};
 for(unsigned i=0;i<sizeof offsets/sizeof *offsets;i++) for(unsigned k=0;k<lens[i];k++) {
  unsigned off=offsets[i];
  c=(TheronV1ColdCpu){(uint16_t)(start+off),0,3,0,0x45,
      off==44 || off==47 || off==48 || off==55 ? 0xef : 0xf0};
  before=c;
  unsigned at=2u*8192u+((start+off+k)&8191u); cd[at]^=1;
  CHECK(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); cd[at]^=1;
 }
 for(unsigned i=0;i<256;i++) for(unsigned eqcase=0;eqcase<2;eqcase++) {
  frame(ram,jp); ram[0xdb]=(uint8_t)(eqcase?4:5);
  ram[0x100]=0; /* X=$03 indexes $29C2/$29C6 or $29C3/$29C7. */
  unsigned low=(jp?0x9bf:0x9c0)+3u, high=(jp?0x9c3:0x9c4)+3u;
  /* CD RAM bank $69 is writable at logical $29xx in this mapping. */
  unsigned lphys=low, hphys=high;
  ram[lphys]=(uint8_t)i; ram[hphys]=0x71;
  c=(TheronV1ColdCpu){start,0,3,0,0x45,0xf0};
  CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) && n==7 &&
      c.pc==(jp?0x5d9d:0x5d9f) && c.sp==0xee);
  /* The far bridge owns the trampoline. Inject its returned registers
   * to independently exercise the two arithmetic paths. */
  c.pc=start+3; c.sp=0xf0; c.a=0x8f; c.y=0x17; c.p=0x45;
  uint16_t expected=(uint16_t)((0x7100u|i)+0x178fu);
  for(unsigned steps=0;c.pc!=start+44 && steps<12;steps++)
   if(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp)) { fprintf(stderr,"jp=%d pc=%04x sp=%02x p=%02x\n",jp,c.pc,c.sp,c.p); CHECK(false); }
  CHECK(c.pc==start+44 && c.sp==0xef && ram[lphys]==(uint8_t)expected && ram[hphys]==(uint8_t)(expected>>8));
  CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) && c.pc==test && c.sp==0xed && n==7);
  for(unsigned steps=0;c.pc!=start+47 && steps<8;steps++)
   if(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp)) { fprintf(stderr,"jp=%d pc=%04x sp=%02x p=%02x\n",jp,c.pc,c.sp,c.p); CHECK(false); }
  CHECK(c.pc==start+47 && c.sp==0xef && c.a==(eqcase?1:0) && c.y==4);
  CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) && n==2);
  CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) && n==(eqcase?2:4));
  if(eqcase) {
   CHECK(c.pc==start+50 && !theron_v1_startup_reference_d663_pc(c.pc,jp));
   /* The far owner consumes the inline descriptor and resumes at PLX. */
   c.pc=start+55;
  } else CHECK(c.pc==start+55);
  CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) && c.sp==0xf0 && c.x==3 && n==4);
  CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) && c.sp==0xf2 &&
      c.pc==(jp?0xd81e:0xd831) && n==7);
 }
 /* Selected first far call returned to the wrapper RTS with the
  * $D663/$D676 caller frame still live. */
 frame(ram,jp); word(ram,0x1ef,jp?0xd665:0xd678);
 c=(TheronV1ColdCpu){jp?0x5da2:0x5da4,0x21,0x34,0x56,0x45,0xee}; before=c;
 for(unsigned i=0xef;i<=0xff;i++) {
  ram[0x100u+i]^=1;
  CHECK(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); ram[0x100u+i]^=1;
 }
 for(unsigned i=0;i<6;i++) {
  unsigned at=((jp?0x5d9du:0x5d9fu)&8191u)+i; cd[at]^=1;
  CHECK(!theron_v1_startup_reference_d663_step(&bus,&c,&n,jp));
  CHECK(!memcmp(&c,&before,sizeof c)); cd[at]^=1;
 }
 CHECK(theron_v1_startup_reference_d663_step(&bus,&c,&n,jp) &&
  n==7 && c.pc==(jp?0xd666u:0xd679u) && c.sp==0xf0 &&
  c.a==before.a && c.x==before.x && c.y==before.y && c.p==before.p);
 /* The first far target uses the same $6E:D3FD body as the
  * earlier scene, with the selected-scene frame underneath. */
 bus.mpr[6]=0x6c;
 for(unsigned mode=0;mode<3;mode++) {
  memset(ram,0,8192);
  frame(ram,jp);
  word(ram,0x1ec,jp?0x4621:0x4627); ram[0x1ee]=0x6a;
  word(ram,0x1ef,jp?0xd665:0xd678);
  ram[0x36]=mode==0?0xff:0; ram[0x37]=mode==0?0xff:(uint8_t)(mode*0x14);
  c=(TheronV1ColdCpu){0xd3fd,0,0x23,0,0x45,0xeb};
  ram[0x1ee]^=1;
  CHECK(theron_v1_startup_object_step(&bus,&c,&n,jp)==THERON_START_OBJECT_INVALID);
  ram[0x1ee]^=1;
  TheronV1StartupObjectResult result=THERON_START_OBJECT_STEP;
  for(unsigned steps=0;result==THERON_START_OBJECT_STEP && steps<30;steps++)
   result=theron_v1_startup_object_step(&bus,&c,&n,jp);
  if(result==THERON_START_OBJECT_INVALID) fprintf(stderr,"object mode=%u jp=%d pc=%04x sp=%02x\n",mode,jp,c.pc,c.sp);
  if(mode==0) CHECK(result==THERON_START_OBJECT_RETURN &&
      c.pc==(jp?0x4622:0x4628) && c.sp==0xed);
  else CHECK(result==THERON_START_OBJECT_CALL ||
      result==THERON_START_OBJECT_BOUNDARY || result==THERON_START_OBJECT_STEP);
 }
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 return run(jp,THERON_TRACK02_MD5_JP_BIN,true) &&
        run(us,THERON_TRACK02_MD5_US_BIN,false) ? 0:1;
}
