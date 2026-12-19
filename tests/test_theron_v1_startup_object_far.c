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
static void parent(uint8_t sp,bool jp,unsigned kind)
{
 unsigned n=1;
 uint16_t tramp=jp?0x4577:0x457d, outer=jp?0x4621:0x4627;
 if(kind==7) {
  byte(sp,n,0x12); ++n;
  word(sp,n,jp?0xd81d:0xd830); n+=2;
  word(sp,n,tramp); n+=2; word(sp,n,jp?0xcc94:0xcca7); n+=2;
  word(sp,n,tramp); n+=2; word(sp,n,outer); n+=2;
  byte(sp,n,0x69); word(sp,n+1,jp?0x4204:0x4207); word(sp,n+3,0x403f);
  return;
 }
 if(kind==5) { word(sp,n,0xcf6c); n+=2; word(sp,n,tramp); n+=2; }
 else if(kind==0 || kind==3) { word(sp,n,tramp); n+=2; }
 else {
  if(kind==1 || kind==4) { word(sp,n,kind==4?(jp?0xd665:0xd678):(jp?0xd678:0xd68b)); n+=2; }
  else { byte(sp,n,0x12); ++n; }
  word(sp,n,outer); byte(sp,n+2,0x6d); word(sp,n+3,(kind==4 || kind==6)?0xcf5b:0xcf31);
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
 uint16_t wrapper=jp?0x45dd:0x45e3;
 uint16_t caller=kind==5?(jp?0x5d50:0x5d52):kind==3?0xcf57:kind==0?0xcf2d:(kind==1 || kind==4)?(jp?0x5d9d:0x5d9f):(jp?0xd695:0xd6a8);
 unsigned bank=(kind==0 || kind==3)?0x6d:(kind==1 || kind==4 || kind==5)?0x68:0x6a;
 CHECK(scene_media_copy_user(raw,(size_t)len,md5,base+(wrapper&8191u),
       mem+wrapper,sizeof source.wrapper));
 CHECK(scene_media_copy_user(raw,(size_t)len,md5,base+(bank-0x68u)*8192u+(caller&8191u),
       mem+caller,5));
 TheronV1HostCpuIrqBus bus={.peek=peek,.read=peek,.write=write_byte};
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,(kind==0 || kind==3 || kind==5)?0x6d:0x6a,0};
 uint8_t sp=kind==7?0xefu:kind==5?0xedu:(kind==0 || kind==3)?0xef:kind==1?0xe8:kind==4?0xe8:0xe9;
 parent(sp,jp,kind);
 TheronV1SystemIrq1Cpu cpu={.core={.pc=caller,.sp=sp,.p=0},.a=0x34,.x=0x12,.y=0x56};
 TheronV1StartupFarEntry state={0};
 mem[0x2100u|(uint8_t)(sp+(kind==7?2u:1u))]^=1;
 CHECK(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
 mem[0x2100u|(uint8_t)(sp+(kind==7?2u:1u))]^=1;
 mem[caller]^=1;
 CHECK(theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus)==THERON_START_FAR_INVALID);
 mem[caller]^=1;
 TheronV1StartupFarResult r; unsigned steps=0;
 do {
  r=theron_v1_startup_far_entry_step(&source,&state,&cpu,mpr,&bus);
  CHECK(r!=THERON_START_FAR_INVALID && ++steps<60);
 } while(r==THERON_START_FAR_STEP);
 if(r!=THERON_START_FAR_CALLEE) fprintf(stderr,"jp=%d kind=%u pc=%04x sp=%02x steps=%u\n",jp,kind,cpu.core.pc,cpu.core.sp,steps);
 CHECK(r==THERON_START_FAR_CALLEE && cpu.core.pc==(kind==5?(jp?0xd9fb:0xda0e):kind==3?(jp?0xd663:0xd676):kind==0?(jp?0xd676:0xd689):(kind==1 || kind==4)?0xd3fd:0xd2ed));
 CHECK(mpr[6]==((kind==0 || kind==3 || kind==5)?0x6a:0x6c));
 /* Construct the callee's RTS boundary; no callee execution is claimed. */
 cpu.core.sp+=2; cpu.core.pc=jp?0x4622:0x4628;
 uint8_t saved=(kind==0 || kind==3 || kind==5)?0x6d:0x6a;
 mem[0x2100u|(uint8_t)(cpu.core.sp+1u)]^=1;
 CHECK(theron_v1_startup_far_return_step(&source,saved,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
 mem[0x2100u|(uint8_t)(cpu.core.sp+1u)]^=1;
 TheronV1StartupFarReturn rr; steps=0;
 do {
  rr=theron_v1_startup_far_return_step(&source,saved,&cpu,mpr,&bus);
  CHECK(rr!=THERON_START_FRET_INVALID && ++steps<10);
 } while(rr==THERON_START_FRET_STEP);
 CHECK(rr==THERON_START_FRET_CALLER && cpu.core.pc==(uint16_t)(caller+5u) &&
       cpu.core.sp==sp && mpr[6]==saved);
 ok=true;
done:
 if(f) fclose(f); free(raw); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 for(unsigned k=0;k<8;k++)
  if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true,k) ||
     !run(us,THERON_TRACK02_MD5_US_BIN,false,k)) return 1;
 puts("PASS: authentic JP/US nested startup far calls and returns"); return 0;
}
