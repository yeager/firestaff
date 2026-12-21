/* Compare authentic CPU, MPR, main RAM and CD RAM at source boundaries.
 * Native cycle counts are reported. Reference timing is not compared. */
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_scene_tile_gate.h"
#include "theron_v1_native_scene_tile_lookup.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SIZE 8214u
#define CD_SIZE 262144u
#define MAX 128u
static unsigned char raw[8+2*CD_SIZE+MAX*SIZE], ram[8192], cd[CD_SIZE], backup[2048];
static int fail(const char *s) { fprintf(stderr,"%s\n",s); return 1; }
int main(int argc,char **argv)
{
 if(argc!=3) return fail("usage: compare FILE-or-stdin-dash JP-ISO");
 FILE *media=fopen(argv[2],"rb");
 if(!media || fseek(media,0,SEEK_END)) return fail("cannot open media");
 long size=ftell(media);
 if(size<=0 || size>128L*1024*1024 || fseek(media,0,SEEK_SET)) return fail("invalid media size");
 unsigned char *iso=malloc((size_t)size);
 if(!iso || fread(iso,1,(size_t)size,media)!=(size_t)size) return fail("cannot read media");
 fclose(media);
 TheronV1NativeSceneTileGateSource gate;
 TheronV1NativeSceneTileLookupSource lookup;
 if(!theron_v1_native_scene_tile_gate_read(iso,(size_t)size,THERON_TRACK02_MD5_JP_ISO,&gate) ||
    !theron_v1_native_scene_tile_lookup_read(iso,(size_t)size,THERON_TRACK02_MD5_JP_ISO,&lookup))
  return fail("native source rejected original media");
 free(iso);
 FILE *f=strcmp(argv[1],"-")==0 ? stdin : fopen(argv[1],"rb");
 if(!f) return fail("cannot open capture");
 size_t n=fread(raw,1,sizeof raw,f);
 if(fgetc(f)!=EOF || ferror(f)) return fail("capture too large or read error");
 if(f!=stdin) fclose(f);
 if(n<8+2*CD_SIZE || memcmp(raw,"TPST0002",8) ||
    (n-8-2*CD_SIZE)%SIZE) return fail("invalid capture format");
 unsigned count=(unsigned)((n-8-2*CD_SIZE)/SIZE);
 if(count<36 || count>=MAX) return fail("invalid capture length");
 unsigned char *records=raw+8+CD_SIZE, *final_cd=records+count*SIZE;
 memcpy(cd,raw+8,CD_SIZE);
 for(unsigned i=0;i<count;i++) {
  unsigned char *r=records+i*SIZE; unsigned pc=r[0]|(r[1]<<8);
  unsigned bank=r[7+(pc>>13)], off=pc&8191;
  if(bank<0x68 || bank>0x87 || off>8192-7 || r[8]!=0xf8 || r[13]!=0x6e)
   return fail("invalid mapping");
  if(memcmp(cd+(bank-0x68)*8192+off,r+15,7)) return fail("instruction window mismatch");
 }
 memcpy(ram,records+22,sizeof ram);
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 if(!theron_v1_scene_cold_bus_bind(&bus,&storage,records+7,false)) return fail("bus bind failed");
 unsigned char *r=records;
 TheronV1ColdCpu cpu={r[0]|(r[1]<<8),r[2],r[3],r[4],r[5],r[6]};
 int phase=0, boundary=0;
 for(unsigned i=0;i<count-1;i++) {
  unsigned cycles=0,pc=cpu.pc;
  if(pc==gate.gate_pc && phase==0) phase=1;
  if(pc==lookup.lookup_pc && phase==1) phase=2;
  if(phase==2) {
   TheronV1NativeSceneTileLookupResult result=theron_v1_native_scene_tile_lookup_step(&lookup,&bus,&cpu,&cycles);
   if(result==THERON_NATIVE_TILE_LOOKUP_INVALID || !cycles) return fail("native lookup rejected step");
   boundary=result==THERON_NATIVE_TILE_LOOKUP_RETURN;
  } else if(phase==1) {
   TheronV1NativeSceneTileGateResult result=theron_v1_native_scene_tile_gate_step(&gate,&bus,&cpu,&cycles);
   if(result==THERON_NATIVE_TILE_GATE_INVALID || !cycles) return fail("native gate rejected step");
   if(result==THERON_NATIVE_TILE_GATE_RETURN) return fail("unexpected alternate gate return");
  } else if(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) || !cycles)
   return fail("native command rejected step");
  r=records+(i+1)*SIZE; unsigned expected=r[0]|(r[1]<<8);
  unsigned diffs=0; for(unsigned j=0;j<sizeof ram;j++) if(ram[j]!=r[22+j]) ++diffs;
  int ok=cpu.pc==expected && cpu.a==r[2] && cpu.x==r[3] && cpu.y==r[4] &&
         cpu.p==r[5] && cpu.sp==r[6] && !memcmp(bus.mpr,r+7,8) && !diffs;
  printf("%03u %04x -> %04x native-cycles=%u RAM-diff=%u %s\n",i,pc,cpu.pc,cycles,diffs,ok?"OK":"MISMATCH");
  if(!ok) return fail("native state mismatch");
  if(boundary && i!=count-2) return fail("premature source boundary");
 }
 if(!boundary || cpu.pc!=0x50fd) return fail("missing source boundary");
 if(memcmp(cd,final_cd,CD_SIZE)) return fail("final CD RAM mismatch");
 puts("source boundary reached, CD RAM matches");
 return 0;
}
