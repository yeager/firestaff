/* Compare a bounded Mednafen trace with the native command owner.
 * The capture supplies RAM and instruction windows. This does not compare
 * cycle timing, interrupt arbitration, devices or the rest of machine state. */
#include "theron_v1_native_game_command.h"
#include <stdio.h>
#include <string.h>
#define RECORD_SIZE 8214
#define RECORD_COUNT 22
static unsigned char mainram[8192], cd[262144], backup[2048];
static unsigned char records[RECORD_COUNT][RECORD_SIZE], known[262144];
static int fail(const char *reason) { fprintf(stderr,"%s\n",reason); return 1; }
int main(int argc,char **argv)
{
 if(argc!=2) return fail("usage: compare FILE or -");
 FILE *f=strcmp(argv[1],"-")==0 ? stdin : fopen(argv[1],"rb");
 char magic[8];
 if(!f || fread(magic,1,8,f)!=8 || memcmp(magic,"TPST0001",8)) return fail("invalid header");
 for(int i=0;i<RECORD_COUNT;i++)
  if(fread(records[i],1,RECORD_SIZE,f)!=RECORD_SIZE) return fail("truncated capture");
 if(fgetc(f)!=EOF || ferror(f)) return fail("trailing data or read error");
 if(f!=stdin) fclose(f);
 for(int i=0;i<RECORD_COUNT;i++) {
  unsigned char *r=records[i]; unsigned pc=r[0]|(r[1]<<8);
  unsigned bank=r[7+(pc>>13)], offset=pc&8191;
  if(bank<0x68 || bank>0x87 || offset>8192-7 || r[8]!=0xf8 || r[13]!=0x6e)
   return fail("invalid mapping");
  unsigned base=(bank-0x68)*8192+offset;
  for(unsigned j=0;j<7;j++) {
   if(known[base+j] && cd[base+j]!=r[15+j]) return fail("conflicting instruction windows");
   known[base+j]=1; cd[base+j]=r[15+j];
  }
 }
 memcpy(mainram,records[0]+22,sizeof mainram);
 TheronV1SceneColdBusStorage storage={mainram,sizeof mainram,cd,sizeof cd,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 if(!theron_v1_scene_cold_bus_bind(&bus,&storage,records[0]+7,false)) return fail("bus bind failed");
 unsigned char *r=records[0];
 TheronV1ColdCpu cpu={r[0]|(r[1]<<8),r[2],r[3],r[4],r[5],r[6]};
 for(int i=0;i<RECORD_COUNT-1;i++) {
  unsigned cycles=0,pc=cpu.pc;
  if(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) || !cycles)
   return fail("native owner rejected step");
  r=records[i+1];
  unsigned expected=r[0]|(r[1]<<8);
  int diffs=0; for(unsigned j=0;j<sizeof mainram;j++) if(mainram[j]!=r[22+j]) ++diffs;
  int ok=cpu.pc==expected && cpu.a==r[2] && cpu.x==r[3] && cpu.y==r[4] &&
         cpu.p==r[5] && cpu.sp==r[6] && !memcmp(bus.mpr,r+7,8) && !diffs;
  printf("%02d %04x -> %04x expected %04x native-cycles=%u RAM-diff=%d %s\n",
         i,pc,cpu.pc,expected,cycles,diffs,ok?"OK":"MISMATCH");
  if(!ok) return fail("native state mismatch");
 }
 return 0;
}
