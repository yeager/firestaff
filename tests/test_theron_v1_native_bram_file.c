#include "theron_v1_native_bram_file.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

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
    return 0;
}
