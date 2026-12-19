#include "theron_v1_startup_49b4.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) { fprintf(stderr,"line %d: %s pc=%04x sp=%02x\n",__LINE__,#x,cpu.pc,cpu.sp); goto done; } } while(0)
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v; ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8); }
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0},old[8192]; TheronV1ColdCpu cpu={0}; unsigned n=0;
 C(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 C(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<6u*8192u;i++) {
  size_t o=base+i, physical=o/2048u*2352u+16u+o%2048u;
  C(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x71,0x72,0x87,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 uint16_t caller=jp?0x49fb:0x4a01, target=jp?0xd909:0xd944;
 w(ram,0xe1,1,jp?0x4621:0x4627); ram[0x1e4]=0x69; w(ram,0xe1,4,caller+4);
 ram[0x1e7]=0x28; ram[0x1e8]=0x6b;
 w(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 w(ram,0xe8,4,jp?0x5dd7:0x5dd9); w(ram,0xe8,6,jp?0xccd6:0xcce4);
 w(ram,0xe8,8,jp?0x4577:0x457d); w(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; w(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 w(ram,0xe8,15,jp?0x4577:0x457d); w(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xe8,20,jp?0x4204:0x4207); w(ram,0xe8,22,0x403f);
 for(unsigned i=0xe00;i<0x1000;i++) ram[i]=(uint8_t)(i*17u+(i>>4));
 memcpy(old,ram,sizeof old);
 cpu=(TheronV1ColdCpu){.pc=target,.sp=0xe1,.a=0x9a,.x=0x34,.y=0x56,.p=0};
 for(unsigned i=0;i<113;i++) {
  unsigned off=5u*8192u+(target&8191u)+i; cd[off]^=1;
  C(!theron_v1_startup_sprite_child_step(&bus,&cpu,&n,jp)); cd[off]^=1;
 }
 for(unsigned i=1;i<=30;i++) {
  if(i==6 || i==7) continue; /* saved X and MPR3 are live data */
  unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
  C(!theron_v1_startup_sprite_child_step(&bus,&cpu,&n,jp)); ram[a]^=1;
 }
 unsigned steps=0;
 while(cpu.pc!=0x4622 && cpu.pc!=0x4628 && steps++<400)
  C(theron_v1_startup_sprite_child_step(&bus,&cpu,&n,jp) && n>0);
 C(steps<400 && cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xe3 &&
   cpu.x==7 && cpu.y==0xfe && cpu.a==0x7c+(!jp));
 for(unsigned row=0;row<8;row++) {
  unsigned col=14u-2u*row;
  for(unsigned i=0;i<16;i++) {
   /* Source and destination address pairs are encoded in authentic code. */
   unsigned so=5u*8192u+(target&8191u)+4u+6u*i;
   unsigned src=cd[so+1]|(unsigned)cd[so+2]<<8;
   unsigned dst=cd[so+4]|(unsigned)cd[so+5]<<8;
   C(ram[(dst+col)&8191u]==old[(src+col)&8191u]);
  }
 }
 ok=true;
done: if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US sprite far callee"); return 0;
}
