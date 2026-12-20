#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void word(uint8_t *r,unsigned off,uint16_t v)
{ r[off]=(uint8_t)v; r[off+1]=(uint8_t)(v>>8); }
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc(n),*cd=calloc(1,262144),ram[8192]={0},backup[2048]={0};
 assert(raw && cd && fread(raw,1,n,f)==(size_t)n); fclose(f);
 TheronV1SelectedBitmapSource s;
 assert(theron_v1_selected_bitmap_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&s));
 for(unsigned i=0;i<9;i++)
  assert(scene_media_copy_user(raw,n,THERON_TRACK02_MD5_JP_BIN,
         0x81800u+i*8192u,cd+i*8192u,8192));
 free(raw);
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x75,0x70,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t anchors[]={0xcf,0xd0,0xd2};
 for(unsigned k=0;k<sizeof anchors;k++) {
  memset(ram+0x100,0,256);
  uint8_t sp=anchors[k]; unsigned a=0x100u+sp;
  ram[a+3]=0x71; word(ram,a+4,0x4621); ram[a+6]=0x6b;
  word(ram,a+7,0x5deb); word(ram,a+9,0xa417);
  word(ram,a+11,0xa12e); word(ram,a+14,0xa4aa);
  word(ram,1,0xda3a);
  TheronV1ColdCpu cpu={0xb92a,0x55,0x12,0x34,0,sp};
  unsigned cycles=0;
  assert(theron_v1_selected_bitmap_glyph_owns(&bus,&cpu,true));
  for(unsigned i=3;i<=15;i++) {
   if(i==13) continue;
   ram[a+i]^=1;
   assert(!theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles));
   ram[a+i]^=1;
  }
  /* Both sentinels, horizontal/vertical nonzero and the rectangle JSR. */
  for(unsigned mode=0;mode<3;mode++) {
   uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
   uint8_t v=0;
   assert(theron_v1_scene_cold_bus_read(&bus,0xda3du,&v));
   /* Exercise actual source bytes for the normal case. Other modes
    * provide a controlled pointer into writable RAM. */
   unsigned off=5u*8192u+(0x1a3au&8191u);
   uint8_t original[3]; memcpy(original,cd+off+3,3);
   if(mode) {
    /* Set the selected source stream at its real mapped address. */
    cd[off+3]=2; cd[off+4]=mode==1?0:3; cd[off+5]=4;
   }
   cpu=(TheronV1ColdCpu){0xb92a,0x55,0x12,0x34,0,sp};
   unsigned steps=0,total=0;
   while(cpu.pc!=0xb8c3 && cpu.pc!=0xb946 && cpu.pc!=0xb985 && steps++<100) {
    if(!theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles)) { fprintf(stderr,"FAIL pc=%04x sp=%02x mode=%u k=%u\n",cpu.pc,cpu.sp,mode,k); abort(); }
    total+=cycles;
   }
   assert(steps<100 && total);
   if(cpu.pc==0xb8c3) {
    while(cpu.pc!=0xb946 && steps++<150)
     if(!theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles)) { fprintf(stderr,"FAIL pc=%04x sp=%02x mode=%u k=%u\n",cpu.pc,cpu.sp,mode,k); abort(); }
    assert(cpu.pc==0xb946 && cpu.sp==sp);
   } else assert(cpu.sp==sp);
   memcpy(ram,saved,sizeof saved);
   memcpy(cd+off+3,original,3);
  }
 }
 free(cd); puts("PASS: authentic JP glyph bitmap body"); return 0;
}
