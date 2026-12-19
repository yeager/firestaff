#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static uint8_t mem[65536];
static uint8_t peek(void *ctx,uint16_t a) { (void)ctx; return mem[a]; }
static void write_byte(void *ctx,uint16_t a,uint8_t v) { (void)ctx; mem[a]=v; }
static void word(uint8_t sp,unsigned off,uint16_t v)
{
 mem[0x2100u|(uint8_t)(sp+off)]=(uint8_t)v;
 mem[0x2100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static void byte(uint8_t sp,unsigned off,uint8_t v)
{ mem[0x2100u|(uint8_t)(sp+off)]=v; }
static void parent(uint8_t sp,bool jp,unsigned kind,bool cf57)
{
 unsigned n=1;
 uint16_t tramp=jp?0x4577:0x457d, outer=jp?0x4621:0x4627;
 if(kind==0) { word(sp,n,tramp); n+=2; }
 else {
  if(kind==1) { word(sp,n,jp?0xd678:0xd68b); n+=2; }
  else { byte(sp,n,0x12); ++n; }
  word(sp,n,outer); byte(sp,n+2,0x6d); word(sp,n+3,cf57?0xcf5b:0xcf31);
  word(sp,n+5,tramp); n+=7;
 }
 word(sp,n,outer); byte(sp,n+2,0x6a); word(sp,n+3,jp?0xcc0d:0xcc20);
 word(sp,n+5,tramp); word(sp,n+7,outer); byte(sp,n+9,0x69);
 word(sp,n+10,jp?0x4204:0x4207); word(sp,n+12,0x403f);
}
static bool run(const char *path,const char *md5,bool jp,unsigned kind)
{

 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL;
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 CHECK(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f); f=NULL;
 TheronV1StartupFarSource source={0};
 CHECK(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&source));
 memset(mem,0,sizeof mem); mem[0x2000]=0x68;
 size_t base=jp?0x81800u:0x82000u;
 uint16_t wrapper=jp?0x45dd:0x45e3, caller=0xd75e;
 CHECK(scene_media_copy_user(raw,(size_t)len,md5,base+(wrapper&8191u),
       mem+wrapper,sizeof source.wrapper));
 CHECK(scene_media_copy_user(raw,(size_t)len,md5,base+6u*8192u+(caller&8191u),
       mem+caller,5));
 TheronV1HostCpuIrqBus bus={.peek=peek,.read=peek,.write=write_byte};
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
 uint8_t sp=0xd9;
 byte(sp,1,0x78); word(sp,2,jp?0x4577:0x457d);
 word(sp,4,jp?0x4621:0x4627); byte(sp,6,0x6c);
 word(sp,7,0xd308); byte(sp,9,0x12);
 word(sp,10,jp?0x4577:0x457d);
 word(sp,12,jp?0x4621:0x4627); byte(sp,14,0x6a);
 word(sp,15,jp?0xd699:0xd6ac);
 parent((uint8_t)(sp+16u),jp,2,kind!=0);
 TheronV1SystemIrq1Cpu cpu={.core={.pc=caller,.sp=sp,.p=0},.a=0x34,.x=0x56,.y=0x78};
 TheronV1StartupFarEntry state={0};
 mem[0x2100u|(uint8_t)(sp+15u)]^=1;
 CHECK(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
 mem[0x2100u|(uint8_t)(sp+15u)]^=1;
 mem[caller+3]^=1;
 CHECK(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
 mem[caller+3]^=1;
 mpr[6]=0x6c;
 CHECK(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
 mpr[6]=0x6e;
 TheronV1StartupFarResult r; unsigned steps=0;
 do {
  r=theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus);
  CHECK(r!=THERON_START_FAR_INVALID && ++steps<60);
 } while(r==THERON_START_FAR_STEP);
 CHECK(r==THERON_START_FAR_CALLEE && cpu.core.pc==(jp?0xd2b7u:0xd2cau) && mpr[6]==0x6a);
 /* The actual callee is separate. Construct its RTS boundary only. */
 cpu.core.sp+=2; cpu.core.pc=jp?0x4622:0x4628;
 mem[0x2100u|(uint8_t)(cpu.core.sp+5u)]^=1;
 CHECK(theron_v1_startup_far_return_step(&source,0x6e,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
 mem[0x2100u|(uint8_t)(cpu.core.sp+5u)]^=1;
 TheronV1StartupFarReturn rr; steps=0;
 do {
  rr=theron_v1_startup_far_return_step(&source,0x6e,&cpu,mpr,&bus);
  if(rr==THERON_START_FRET_INVALID) { fprintf(stderr,"return pc=%04x sp=%02x bank=%02x stack=",cpu.core.pc,cpu.core.sp,mpr[6]); for(unsigned j=1;j<=23;j++) fprintf(stderr,"%02x ",mem[0x2100u|(uint8_t)(cpu.core.sp+j)]); fprintf(stderr,"\n"); }
  CHECK(rr!=THERON_START_FRET_INVALID && ++steps<10);
 } while(rr==THERON_START_FRET_STEP);
 CHECK(rr==THERON_START_FRET_CALLER && cpu.core.pc==0xd763 &&
       cpu.core.sp==sp && mpr[6]==0x6e);
 ok=true;
done:
 if(f) fclose(f); free(raw); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 for(unsigned kind=0;kind<2;kind++)
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,kind) ||
    !run(us,THERON_TRACK02_MD5_US_BIN,false,kind)) return 1;
 puts("PASS: authentic JP/US D75E far calls and returns"); return 0;
}
