#include "theron_v1_native_bram_file.h"
#include "theron_v1_srm_classifier.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Optional original emulator save. The reference stays read-only. The
 * mutation changes only the selected slot and repairs the record checksum
 * to exercise the payload validation independently of HUBM integrity. */
static void check_original_payload(const char *path)
{
    const char *reference=getenv("FIRESTAFF_THERON_BRAM_CLI_REFERENCE");
    if (!reference || !*reference) return;
    uint8_t original[THERON_NATIVE_BRAM_BYTES],bad[THERON_NATIVE_BRAM_BYTES];
    uint8_t loaded[THERON_NATIVE_BRAM_BYTES];
    bool exists=false,empty=false;
    assert(theron_v1_native_bram_load(reference,original,&exists) && exists);
    assert(theron_v1_native_bram_game_valid(original));
    assert(!memcmp(original+0x16,"DMS-SG.001",10));
    unsigned size=original[0x10]|((unsigned)original[0x11]<<8);
    assert(size>=0x199u && size<=sizeof original-0x10u);
    memcpy(bad,original,sizeof bad);
    bad[0x20u+0x198u]=0xff;
    unsigned checksum=0;
    for (unsigned i=0x14;i<0x10u+size;++i) checksum+=bad[i];
    checksum=(-checksum)&0xffffu;
    bad[0x12]=(uint8_t)checksum; bad[0x13]=(uint8_t)(checksum>>8);
    assert(theron_v1_native_bram_formatted(bad,&empty) && !empty);
    assert(!theron_v1_native_bram_game_valid(bad));
    /* The original writer emits 1 << ordinal. The restore consumer
     * independently rejects masked values >= 7. Physical BRAM must
     * preserve every writer output, including those rejected by restore. */
    uint8_t writer[THERON_NATIVE_BRAM_BYTES];
    unsigned selected=original[0x20u+0x198u];
    assert(selected<3u);
    assert(!theron_v1_pce_bram_campaign_byte_restorable(0));
    for (unsigned ordinal=0;ordinal<6;ordinal++) {
        uint8_t mask=(uint8_t)(1u<<ordinal);
        memcpy(writer,original,sizeof writer);
        writer[0x20u+selected*0x88u]=mask;
        checksum=0;
        for (unsigned i=0x14;i<0x10u+size;++i) checksum+=writer[i];
        checksum=(-checksum)&0xffffu;
        writer[0x12]=(uint8_t)checksum; writer[0x13]=(uint8_t)(checksum>>8);
        assert(theron_v1_pce_bram_campaign_byte_restorable(mask)==(ordinal<3u));
        assert(theron_v1_native_bram_formatted(writer,&empty) && !empty);
        assert(theron_v1_native_bram_game_valid(writer));
        assert(theron_v1_native_bram_store(path,writer));
        assert(theron_v1_native_bram_load(path,loaded,&exists) && exists &&
            !memcmp(writer,loaded,sizeof writer));
    }
    /* The card directory may contain duplicate names. A later record
     * becomes visible to BM_READ if the first is deleted. Validate all
     * named records before accepting the physical image. */
    uint8_t duplicate[THERON_NATIVE_BRAM_BYTES];
    assert(16u+2u*size+2u<=sizeof duplicate);
    memcpy(duplicate,original,sizeof duplicate);
    memcpy(duplicate+16u+size,original+16u,size);
    unsigned end=16u+2u*size;
    duplicate[6]=(uint8_t)(0x8000u+end);
    duplicate[7]=(uint8_t)((0x8000u+end)>>8);
    duplicate[end]=duplicate[end+1u]=0;
    assert(theron_v1_native_bram_game_valid(duplicate));
    duplicate[16u+size+16u+0x198u]=0xff;
    checksum=0;
    for (unsigned i=16u+size+4u;i<end;++i) checksum+=duplicate[i];
    checksum=(-checksum)&0xffffu;
    duplicate[16u+size+2u]=(uint8_t)checksum;
    duplicate[16u+size+3u]=(uint8_t)(checksum>>8);
    assert(theron_v1_native_bram_formatted(duplicate,&empty) && !empty);
    assert(!theron_v1_native_bram_game_valid(duplicate));
    /* A crashed process can leave every former temporary name behind.
     * Saving a genuine image must still succeed and preserve those files. */
    char stale[1024];
    for (unsigned i=0;i<32u;i++) {
        int n=snprintf(stale,sizeof stale,"%s.tmp-%u",path,i);
        assert(n>0 && (size_t)n<sizeof stale);
        FILE *f=fopen(stale,"wbx"); assert(f && fputc('x',f)=='x' && !fclose(f));
    }
    assert(theron_v1_native_bram_store(path,original));
    for (unsigned i=0;i<32u;i++) {
        int n=snprintf(stale,sizeof stale,"%s.tmp-%u",path,i);
        assert(n>0 && (size_t)n<sizeof stale);
        FILE *f=fopen(stale,"rb"); assert(f && fgetc(f)=='x' && fgetc(f)==EOF);
        assert(!fclose(f) && !remove(stale));
    }
    assert(!theron_v1_native_bram_store(path,bad));
    assert(!theron_v1_native_bram_store(path,duplicate));
    assert(theron_v1_native_bram_load(path,loaded,&exists) && exists &&
        !memcmp(loaded,original,sizeof loaded));
    assert(remove(path)==0);
    assert(theron_v1_native_bram_load(reference,loaded,&exists) && exists &&
        !memcmp(loaded,original,sizeof loaded));
}

int main(int argc,char **argv)
{
    assert(argc==2);
    const char *path=argv[1];
    uint8_t bytes[THERON_NATIVE_BRAM_BYTES]={0},loaded[THERON_NATIVE_BRAM_BYTES]={0};
    bool exists=false;
    assert(theron_v1_native_bram_load(path,loaded,&exists) && !exists);
    char lock_path[1024];
    int n=snprintf(lock_path,sizeof lock_path,"%s.lock",path);
    assert(n>0 && (size_t)n<sizeof lock_path);
    FILE *old_lock=fopen(lock_path,"rb"); assert(!old_lock);
    FILE *lock=theron_v1_native_bram_lock(path); assert(lock);
    assert(!theron_v1_native_bram_lock(path));
    assert(fclose(lock)==0);
    lock=theron_v1_native_bram_lock(path); assert(lock && fclose(lock)==0);
    assert(remove(lock_path)==0);
    /* The canonical empty HUBM header produced by the source-backed format. */
    const uint8_t header[]={'H','U','B','M',0,0x88,0x10,0x80};
    memcpy(bytes,header,sizeof header);
    bool empty=false;
    assert(theron_v1_native_bram_formatted(bytes,&empty) && empty);
    /* A directory record with a bounded 16-byte header. */
    bytes[6]=0x20; bytes[16]=16;
    assert(theron_v1_native_bram_formatted(bytes,&empty) && !empty);
    /* A structurally intact record with a damaged body is not writable by
     * the source-backed System Card BM_WRITE service. */
    bytes[20]=1;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    bytes[18]=0xff; bytes[19]=0xff;
    assert(theron_v1_native_bram_formatted(bytes,&empty) && !empty);
    bytes[18]=bytes[19]=bytes[20]=0;
    bytes[16]=15;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    bytes[16]=17;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    bytes[16]=16; bytes[32]=1;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    memset(bytes,0,sizeof bytes); memcpy(bytes,header,sizeof header);
    bytes[4]=0x11;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    bytes[4]=0x88; bytes[5]=0x7f;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    bytes[5]=0x88; bytes[6]=0xff; bytes[7]=0xff;
    assert(!theron_v1_native_bram_formatted(bytes,&empty));
    memset(bytes,0,sizeof bytes); memcpy(bytes,header,sizeof header);

    assert(theron_v1_native_bram_store(path,bytes));
    assert(theron_v1_native_bram_load(path,loaded,&exists) && exists);
    assert(!memcmp(bytes,loaded,sizeof bytes));
    assert(theron_v1_native_bram_store(path,bytes));
    /* Simulate the committed snapshot after an interrupted record update.
     * Its size is valid but its checksum is not. Preserve the prior image. */
    uint8_t partial[THERON_NATIVE_BRAM_BYTES];
    memcpy(partial,bytes,sizeof partial);
    partial[6]=0x20; partial[16]=16; partial[20]=1;
    assert(!theron_v1_native_bram_formatted(partial,&empty));
    assert(!theron_v1_native_bram_store(path,partial));
    assert(theron_v1_native_bram_load(path,loaded,&exists) && exists &&
        !memcmp(bytes,loaded,sizeof bytes));
    assert(remove(path)==0);
    assert(!theron_v1_native_bram_store(path,partial));
    assert(theron_v1_native_bram_load(path,loaded,&exists) && !exists);
    /* A malformed existing file must remain untouched. */
    FILE *f=fopen(path,"wbx"); assert(f && fclose(f)==0);
    assert(!theron_v1_native_bram_load(path,loaded,&exists));
    assert(!theron_v1_native_bram_store(path,bytes));
    f=fopen(path,"rb"); assert(f && fgetc(f)==EOF && fclose(f)==0);
    assert(remove(path)==0);
    /* A full-sized but malformed existing file is also preserved. */
    f=fopen(path,"wbx"); assert(f && fwrite(partial,1,sizeof partial,f)==sizeof partial &&
        fclose(f)==0);
    assert(!theron_v1_native_bram_store(path,bytes));
    assert(theron_v1_native_bram_load(path,loaded,&exists) && exists &&
        !memcmp(partial,loaded,sizeof partial));
    assert(remove(path)==0);
    check_original_payload(path);
    return 0;
}
