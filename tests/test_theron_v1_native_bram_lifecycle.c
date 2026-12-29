/* Test-only access to the live mapped bus. No game state is synthesized.
 * The test supplies an authenticated original save and writes a bounded
 * transaction through the same guest bus used by the native session. */
#include "../src/theron/theron_v1_native_frontend.c"
#include "theron_v1_native_bram_file.h"
#include "theron_v1_srm_classifier.h"
#include "theron_v1_syscard_bm_write.h"
#include "theron_v1_jp_original_disc.h"
#include "theron_v1_cd_toc.h"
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
 assert(argc==6 || (argc==7 && !strcmp(argv[6],"us")));
 bool us=argc==7;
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
 const char *id2=us ? THERON_TRACK02_MD5_US_ISO : THERON_TRACK02_MD5_JP_ISO;
 const char *id19=us ? "51b40a17b92a30339957ba564aa0015c" : THERON_V1_TRACK19_JP_REV1_RAW_MD5;
 TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,id2);
 TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,id19);
 TheronV1CdToc toc;
 assert(m2 && m19 && theron_v1_cd_media_region(m2)==(us ? 2u : 1u) &&
     theron_v1_cd_media_region(m19)==(us ? 2u : 1u));
 assert(us ? theron_v1_cd_toc_resolve_us_clonecd_bytes(cue,ncue,&toc) :
     theron_v1_jp_original_toc(cue,ncue,m2,m19,&toc));
 theron_v1_cd_media_close(m2);theron_v1_cd_media_close(m19);
 Theron_V1_Viewport vp={0};vp.initialized=1;vp.fb.data=malloc(1);vp.fb.w=vp.fb.h=vp.fb.stride=1;
 TheronV1NativeFrontendConfig c={.track02=t2,.track19=t19,.size02=n2,.size19=n19,
 .md5_02=id2,.md5_19=id19,.toc=&toc,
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
 /* Roll back the deliberately interrupted test transaction before asking
  * the real System Card BM_WRITE owner to update the authentic record. */
 assert(theron_v1_scene_cold_bus_write(bus,0x8040,orig[0x40]));
 assert(theron_v1_scene_cold_bus_set_backup(bus,false));
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) && !memcmp(snap,orig,2048));
 /* Supply the BIOS request using the authenticated record's actual name
  * and complete payload. Only the single test byte differs. */
 unsigned payload_size=len-16u;
 assert(payload_size==0x199u);
 /* Direct start has not installed the BIOS MPRs yet. Establish only the
  * System Card call's required I/O and work-RAM mappings. */
 uint8_t original_mpr0=bus->mpr[0],original_mpr1=bus->mpr[1];
 assert(theron_v1_scene_cold_bus_set_mpr(bus,0,0xff));
 assert(theron_v1_scene_cold_bus_set_mpr(bus,1,0xf8));
 for (unsigned i=0;i<12;i++)
     assert(theron_v1_scene_cold_bus_write(bus,0x2400+i,orig[20+i]));
 for (unsigned i=0;i<payload_size;i++)
     assert(theron_v1_scene_cold_bus_write(bus,0x2500+i,target[32+i]));
 const uint8_t request[8]={0,0x24,0,0x25,(uint8_t)payload_size,
     (uint8_t)(payload_size>>8),0,0};
 for (unsigned i=0;i<8;i++)
     assert(theron_v1_scene_cold_bus_write(bus,0x20f8+i,request[i]));
 uint8_t mapping[8]; memcpy(mapping,bus->mpr,8);
 TheronV1BmWriteHandoff h={0};
 assert(theron_v1_syscard_bm_write_supported(0xe051,bus));
 assert(theron_v1_syscard_bm_write_begin(0xe051,bus,&h)==THERON_V1_BM_WRITE_WAIT);
 assert(!h.return_a && h.continuation==0xfcac && !h.unwind_signature_failure);
 assert(!bus->backup_enabled && !memcmp(mapping,bus->mpr,8));
 assert(theron_v1_scene_cold_bus_set_mpr(bus,0,original_mpr0));
 assert(theron_v1_scene_cold_bus_set_mpr(bus,1,original_mpr1));
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) && !memcmp(snap,target,2048));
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
 /* A later invalid closed transaction may occur before the host
  * observes the complete image. Preserve the last accepted retail image
  * while leaving physical BRAM and the unfiltered commit unchanged. */
 assert(theron_v1_scene_cold_bus_set_backup(bus,true));
 assert(theron_v1_scene_cold_bus_write(bus,0x8042,target2[0x42]^1));
 assert(theron_v1_scene_cold_bus_set_backup(bus,false));
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) &&
     !theron_v1_native_bram_game_valid(snap));
 assert(theron_v1_native_frontend_accepted_bram(s,snap,2048) &&
     !memcmp(snap,target2,2048));
 /* A complete write is observed but still inside the debounce.
  * A later interrupted transaction must not erase that pending save. */
 test_now++; m11_theron_native_save(&owner,false);
 assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists &&
     !memcmp(bram,target,2048));
 assert(theron_v1_scene_cold_bus_set_backup(bus,true));
 assert(theron_v1_scene_cold_bus_write(bus,0x8042,target2[0x42]^1));
 assert(theron_v1_scene_cold_bus_set_backup(bus,false));
 assert(theron_v1_native_frontend_committed_bram(s,snap,2048) &&
     !theron_v1_native_bram_game_valid(snap));
 /* A host I/O failure must leave the complete image available to retry. */
 int bad_path=snprintf(owner.save_path,sizeof owner.save_path,"%s/missing",argv[5]);
 assert(bad_path>0 && (size_t)bad_path<sizeof owner.save_path);
 m11_theron_native_save(&owner,true);
 assert(!memcmp(owner.saved_backup,target,2048) &&
     !memcmp(owner.observed_backup,target2,2048));
 assert(strlen(argv[5])<sizeof owner.save_path); strcpy(owner.save_path,argv[5]);
 m11_theron_native_save(&owner,true);
 theron_v1_native_frontend_close(s);
 assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists && !memcmp(bram,target2,2048));
 /* The JP file manager can write $0193 bytes into an existing $0199
  * payload. Preserve the six-byte suffix through commit and disk reopen.
  * Only a test byte is changed in a copy of the authentic reference. */
 if (!us) {
  unsigned char short_expected[2048];
  memcpy(short_expected,target2,2048);
  short_expected[0x42]^=1u;
  sum=0; for (unsigned i=20;i<16+len;i++) sum+=short_expected[i];
  sum=(-sum)&65535; short_expected[18]=sum; short_expected[19]=sum>>8;
  assert(theron_v1_native_bram_game_valid(short_expected));
  s=theron_v1_native_frontend_open(&c); assert(s);
  bus=&s->power.bus; owner.session=s;
  original_mpr0=bus->mpr[0]; original_mpr1=bus->mpr[1];
  assert(theron_v1_scene_cold_bus_set_mpr(bus,0,0xff));
  assert(theron_v1_scene_cold_bus_set_mpr(bus,1,0xf8));
  for (unsigned i=0;i<12;i++)
   assert(theron_v1_scene_cold_bus_write(bus,0x2400+i,target2[20+i]));
  for (unsigned i=0;i<0x193u;i++)
   assert(theron_v1_scene_cold_bus_write(bus,0x2500+i,short_expected[32+i]));
  const uint8_t short_request[8]={0,0x24,0,0x25,0x93,1,0,0};
  for (unsigned i=0;i<8;i++)
   assert(theron_v1_scene_cold_bus_write(bus,0x20f8+i,short_request[i]));
  memcpy(mapping,bus->mpr,8); h=(TheronV1BmWriteHandoff){0};
  assert(theron_v1_syscard_bm_write_begin(0xe051,bus,&h)==THERON_V1_BM_WRITE_WAIT);
  assert(!h.return_a && !h.unwind_signature_failure && !bus->backup_enabled);
  assert(!memcmp(mapping,bus->mpr,8));
  assert(theron_v1_scene_cold_bus_set_mpr(bus,0,original_mpr0));
  assert(theron_v1_scene_cold_bus_set_mpr(bus,1,original_mpr1));
  assert(theron_v1_native_frontend_committed_bram(s,snap,2048) &&
      !memcmp(snap,short_expected,2048));
  assert(!memcmp(snap+32+0x193,target2+32+0x193,6));
  test_now++; m11_theron_native_save(&owner,true);
  theron_v1_native_frontend_close(s);
  assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists &&
      !memcmp(bram,short_expected,2048));
  s=theron_v1_native_frontend_open(&c); assert(s);
  assert(theron_v1_native_frontend_committed_bram(s,snap,2048) &&
      !memcmp(snap,short_expected,2048));
  theron_v1_native_frontend_close(s);
  /* The source-proven JP creation path clears $0193 bytes, producing
   * a $01A3 record. Exercise the real BM_WRITE owner on a private empty
   * directory derived from the authentic header, then persist/reopen it. */
  unsigned char blank[2048],empty_bram[2048],invalid[2048];
  memcpy(empty_bram,orig,16); memset(empty_bram+16,0,2048-16);
  empty_bram[6]=0x10; empty_bram[7]=0x80;
  assert(theron_v1_native_bram_store(argv[5],empty_bram));
  assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists);
  s=theron_v1_native_frontend_open(&c); assert(s);
  bus=&s->power.bus; owner.session=s;
  memcpy(owner.saved_backup,empty_bram,2048);
  memcpy(owner.observed_backup,empty_bram,2048);
  owner.backup_changed_ns=0; owner.backup_attempt_ns=0;
  assert(theron_v1_scene_cold_bus_set_mpr(bus,0,0xff));
  assert(theron_v1_scene_cold_bus_set_mpr(bus,1,0xf8));
  for (unsigned i=0;i<12;i++)
   assert(theron_v1_scene_cold_bus_write(bus,0x2400+i,orig[20+i]));
  for (unsigned i=0;i<0x193u;i++)
   assert(theron_v1_scene_cold_bus_write(bus,0x2500+i,0));
  const uint8_t create_request[8]={0,0x24,0,0x25,0x93,1,0,0};
  for (unsigned i=0;i<8;i++)
   assert(theron_v1_scene_cold_bus_write(bus,0x20f8+i,create_request[i]));
  h=(TheronV1BmWriteHandoff){0};
  assert(theron_v1_syscard_bm_write_begin(0xe051,bus,&h)==THERON_V1_BM_WRITE_WAIT);
  assert(!h.return_a && !h.unwind_signature_failure && !bus->backup_enabled);
  assert(theron_v1_native_frontend_committed_bram(s,blank,2048));
  assert((blank[16]|(blank[17]<<8))==0x1a3u);
  assert(theron_v1_native_bram_game_valid(blank));
  Theron_V1PceBramReceipt blank_receipt;
  assert(theron_v1_pce_bram_classify(blank,sizeof blank,&blank_receipt)==
      THERON_V1_PCE_BRAM_READY);
  assert(!blank_receipt.save_record_layout_proven &&
      !blank_receipt.selected_slot_layout_proven &&
      !blank_receipt.save_body_layout_proven);
  memcpy(invalid,blank,2048); invalid[33]=1;
  sum=0; for(unsigned i=20;i<16+0x1a3u;i++) sum+=invalid[i];
  sum=(-sum)&65535u; invalid[18]=sum; invalid[19]=sum>>8;
  assert(!theron_v1_native_bram_game_valid(invalid));
  test_now++; m11_theron_native_save(&owner,true);
  theron_v1_native_frontend_close(s);
  assert(theron_v1_native_bram_load(argv[5],bram,&exists) && exists &&
      !memcmp(bram,blank,2048));
  s=theron_v1_native_frontend_open(&c); assert(s);
  assert(theron_v1_native_frontend_committed_bram(s,snap,2048) &&
      !memcmp(snap,blank,2048));
  theron_v1_native_frontend_close(s);
 }
 puts("PASS native open, guest write, commit, persist, interrupted write, reopen");
 free(vp.fb.data);free(m);free(cd);free(t2);free(t19);free(cue);
}
