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
    assert(theron_v1_native_bram_store(path,bytes));
    assert(theron_v1_native_bram_load(path,loaded,&exists) && exists);
    assert(!memcmp(bytes,loaded,sizeof bytes));
    assert(theron_v1_native_bram_store(path,bytes));
    assert(remove(path)==0);
    /* A malformed existing file must remain untouched. */
    FILE *f=fopen(path,"wbx"); assert(f && fclose(f)==0);
    assert(!theron_v1_native_bram_load(path,loaded,&exists));
    assert(!theron_v1_native_bram_store(path,bytes));
    f=fopen(path,"rb"); assert(f && fgetc(f)==EOF && fclose(f)==0);
    assert(remove(path)==0);
    return 0;
}
