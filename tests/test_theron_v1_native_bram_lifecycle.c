/* Test-only access to the live mapped bus. No game state is synthesized.
 * The test supplies an authenticated original save and writes a bounded
 * transaction through the same guest bus used by the native session. */
#include "../src/theron/theron_v1_native_frontend.c"
#include "theron_v1_native_bram_file.h"
#include "theron_v1_jp_original_disc.h"
#include "theron_v1_track19_inventory.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Compile the exact M11 persistence owner with a deterministic clock.
 * The remaining owner fields are irrelevant to this isolated boundary. */
typedef struct {
 TheronV1NativeFrontend *session;
 uint8_t *backup;
 char save_path[4096];
 uint8_t saved_backup[THERON_NATIVE_BRAM_BYTES], observed_backup[THERON_NATIVE_BRAM_BYTES];
 uint64_t backup_changed_ns, backup_attempt_ns;
 bool backup_exists, backup_ready;
} M11_TheronNativeOwner;
static uint64_t test_now;
#define SDL_GetTicksNS() test_now
#include "../src/engine/m11_theron_native_save.inc"
#undef SDL_GetTicksNS

static unsigned char *load(const char *p,size_t *n) {
 FILE *f=fopen(p,"rb"); assert(f && !fseek(f,0,SEEK_END)); long l=ftell(f);
 assert(l>0 && !fseek(f,0,SEEK_SET)); unsigned char *b=malloc(l); assert(b && fread(b,1,l,f)==(size_t)l);
 fclose(f); *n=l; return b;
}
static bool rd(void *c,uint32_t a,uint8_t *v) { (void)c;(void)a; *v=0; return true; }
static bool wr(void *c,uint32_t a,uint8_t v) { (void)c;(void)a;(void)v; return true; }
int main(int argc,char **argv) {
 assert(argc==6);
 size_t n2,n19,ncue; unsigned char *t2=load(argv[1],&n2),*t19=load(argv[2],&n19),*cue=load(argv[3],&ncue);
 unsigned char *m=calloc(1,8192),*cd=calloc(1,262144),bram[2048],orig[2048],target[2048],snap[2048];
 bool exists=false,empty=false;
 assert(theron_v1_native_bram_load(argv[4],orig,&exists) && exists);
 assert(theron_v1_native_bram_formatted(orig,&empty) && !empty && theron_v1_native_bram_game_valid(orig));
 memcpy(target,orig,2048);
 target[0x40]^=1; unsigned len=target[16]|(target[17]<<8),sum=0;
 for(unsigned i=20;i<16+len;i++) sum+=target[i];
 sum=(-sum)&65535; target[18]=sum;target[19]=sum>>8;
 assert(theron_v1_native_bram_game_valid(target) && memcmp(target,orig,2048));
 assert(theron_v1_native_bram_store(argv[5],orig));
 assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists);
 TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,THERON_TRACK02_MD5_JP_ISO);
 TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,THERON_V1_TRACK19_JP_REV1_RAW_MD5);
 TheronV1CdToc toc; assert(m2 && m19 && theron_v1_jp_original_toc(cue,ncue,m2,m19,&toc));
 theron_v1_cd_media_close(m2);theron_v1_cd_media_close(m19);
 Theron_V1_Viewport vp={0};vp.initialized=1;vp.fb.data=malloc(1);vp.fb.w=vp.fb.h=vp.fb.stride=1;
 TheronV1NativeFrontendConfig c={.track02=t2,.track19=t19,.size02=n2,.size19=n19,
 .md5_02=THERON_TRACK02_MD5_JP_ISO,.md5_19=THERON_V1_TRACK19_JP_REV1_RAW_MD5,.toc=&toc,
 .storage={m,8192,cd,262144,bram,2048,NULL,0,rd,wr,NULL},.viewport=&vp,.audio_rate=44100,.direct_start=true};
 TheronV1NativeFrontend *s=theron_v1_native_frontend_open(&c); assert(s);
 TheronV1SceneColdMappedBus *bus=&s->power.bus;
 M11_TheronNativeOwner owner={.session=s,.backup=bram,.backup_exists=true,.backup_ready=true};
 assert(strlen(argv[5])<sizeof owner.save_path); strcpy(owner.save_path,argv[5]);
 memcpy(owner.saved_backup,orig,2048); memcpy(owner.observed_backup,orig,2048);
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) && !memcmp(snap,orig,2048));
 assert(theron_v1_scene_cold_bus_set_mpr(bus,4,0xf7));
 assert(theron_v1_scene_cold_bus_set_backup(bus,true));
 assert(theron_v1_scene_cold_bus_write(bus,0x8040,target[0x40]));
 test_now=100; m11_theron_native_save(&owner,false);
 assert(theron_v1_native_bram_load(argv[5],snap,&exists) && exists && !memcmp(snap,orig,2048));
 assert(theron_v1_scene_cold_bus_write(bus,0x8012,target[18]));
 assert(theron_v1_scene_cold_bus_write(bus,0x8013,target[19]));
 assert(theron_v1_scene_cold_bus_set_backup(bus,false));
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) && !memcmp(snap,target,2048));
 /* The first observation starts the debounce. */
 test_now=200; m11_theron_native_save(&owner,false);
 test_now=UINT64_C(1000000199); m11_theron_native_save(&owner,false);
 assert(theron_v1_native_bram_load(argv[5],snap,&exists) && exists && !memcmp(snap,orig,2048));
 test_now=UINT64_C(1000000200); m11_theron_native_save(&owner,false);
 assert(theron_v1_native_bram_load(argv[5],snap,&exists) && exists && !memcmp(snap,target,2048));
 /* A subsequent interrupted transaction must not replace the good file
  * even on close. */
 assert(theron_v1_scene_cold_bus_set_backup(bus,true));
 assert(theron_v1_scene_cold_bus_write(bus,0x8041,target[0x41]^1));
 m11_theron_native_save(&owner,true);
 theron_v1_native_frontend_close(s);
 assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists && !memcmp(bram,target,2048));
 s=theron_v1_native_frontend_open(&c); assert(s);
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) && !memcmp(snap,target,2048));
 /* Closing before the debounce expires still flushes a complete write. */
 unsigned char target2[2048]; memcpy(target2,target,2048); target2[0x41]^=1;
 sum=0; for(unsigned i=20;i<16+len;i++) sum+=target2[i];
 sum=(-sum)&65535; target2[18]=sum; target2[19]=sum>>8;
 assert(theron_v1_native_bram_game_valid(target2));
 owner.session=s; memcpy(owner.saved_backup,target,2048);
 memcpy(owner.observed_backup,target,2048); owner.backup_changed_ns=0;
 owner.backup_attempt_ns=0;
 bus=&s->power.bus;
 assert(theron_v1_scene_cold_bus_set_mpr(bus,4,0xf7));
 assert(theron_v1_scene_cold_bus_set_backup(bus,true));
 assert(theron_v1_scene_cold_bus_write(bus,0x8041,target2[0x41]));
 assert(theron_v1_scene_cold_bus_write(bus,0x8012,target2[18]));
 assert(theron_v1_scene_cold_bus_write(bus,0x8013,target2[19]));
 assert(theron_v1_scene_cold_bus_set_backup(bus,false));
 test_now++; m11_theron_native_save(&owner,true);
 theron_v1_native_frontend_close(s);
 assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists && !memcmp(bram,target2,2048));
 puts("PASS native open, guest write, commit, persist, interrupted write, reopen");
 free(vp.fb.data);free(m);free(cd);free(t2);free(t19);free(cue);
}
