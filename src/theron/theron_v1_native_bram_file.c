#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#elif defined(__linux__)
#define _DEFAULT_SOURCE
#endif
#endif
#include "theron_v1_native_bram_file.h"
#include "fs_portable_compat.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

bool theron_v1_native_bram_formatted(const uint8_t bytes[THERON_NATIVE_BRAM_BYTES],
    bool *empty)
{
    if (!bytes || !empty || memcmp(bytes,"HUBM",4)) return false;
    unsigned limit=bytes[4]|((unsigned)bytes[5]<<8);
    if (limit<0x8012u || limit>0x8800u) return false;
    unsigned used=(bytes[6]|((unsigned)bytes[7]<<8))-0x8000u;
    if (used<16u || used>2046u || used+2u>limit-0x8000u) return false;
    unsigned end=16u;
    while (end<used) {
        if (used-end<16u) return false;
        unsigned size=bytes[end]|((unsigned)bytes[end+1u]<<8);
        if (size<16u || size>used-end) return false;
        /* System Card $FA03 stores the 16-bit negative sum of the
         * record bytes starting at its name. Match BM_WRITE preflight. */
        unsigned sum=bytes[end+2u]|((unsigned)bytes[end+3u]<<8);
        for (unsigned i=4u;i<size;++i) sum+=bytes[end+i];
        if (sum&0xffffu) return false;
        end+=size;
    }
    if (bytes[used] || bytes[used+1u]) return false;
    *empty=used==16u;
    return true;
}

FILE *theron_v1_native_bram_lock(const char *path)
{
    char name[FSP_PATH_MAX];
    if (!path || !*path) return NULL;
    int n=snprintf(name,sizeof name,"%s.lock",path);
    if (n<0 || (size_t)n>=sizeof name) return NULL;
    FILE *f=fopen(name,"ab");
    if (!f) return NULL;
#ifdef _WIN32
    OVERLAPPED ov={0};
    HANDLE h=(HANDLE)_get_osfhandle(_fileno(f));
    bool ok=h!=INVALID_HANDLE_VALUE && LockFileEx(h,
        LOCKFILE_EXCLUSIVE_LOCK|LOCKFILE_FAIL_IMMEDIATELY,0,1,0,&ov)!=0;
#else
    bool ok=fchmod(fileno(f),0600)==0 && flock(fileno(f),LOCK_EX|LOCK_NB)==0;
#endif
    if (!ok) { fclose(f); return NULL; }
    return f;
}

bool theron_v1_native_bram_load(const char *path,
    uint8_t bytes[THERON_NATIVE_BRAM_BYTES], bool *exists)
{
    if (!path || !*path || !bytes || !exists) return false;
    *exists=false;
    FILE *f=fopen(path,"rb");
    if (!f) return errno==ENOENT;
    uint8_t buffer[THERON_NATIVE_BRAM_BYTES];
    bool ok=fread(buffer,1,sizeof buffer,f)==sizeof buffer &&
        fgetc(f)==EOF && !ferror(f);
    if (fclose(f)!=0) ok=false;
    if (!ok) return false;
    memcpy(bytes,buffer,sizeof buffer);
    *exists=true;
    return true;
}

bool theron_v1_native_bram_store(const char *path,
    const uint8_t bytes[THERON_NATIVE_BRAM_BYTES])
{
    bool empty,exists;
    /* A closed hardware latch can still contain an incomplete directory
     * after a failed guest write. Never replace a good save with it. */
    if (!path || !*path || !bytes ||
        !theron_v1_native_bram_formatted(bytes,&empty)) return false;
    uint8_t previous[THERON_NATIVE_BRAM_BYTES];
    if (!theron_v1_native_bram_load(path,previous,&exists) ||
        (exists && !theron_v1_native_bram_formatted(previous,&empty))) return false;
    char temporary[FSP_PATH_MAX];
    FILE *f=NULL;
    for (unsigned i=0;i<32 && !f;i++) {
        int n=snprintf(temporary,sizeof temporary,"%s.tmp-%u",path,i);
        if (n<0 || (size_t)n>=sizeof temporary) return false;
        f=fopen(temporary,"wbx");
        if (!f && errno!=EEXIST) return false;
    }
    if (!f) return false;
#ifndef _WIN32
    if (fchmod(fileno(f),0600)!=0) {
        fclose(f); (void)remove(temporary); return false;
    }
#endif
    bool ok=fwrite(bytes,1,THERON_NATIVE_BRAM_BYTES,f)==THERON_NATIVE_BRAM_BYTES;
    if (fflush(f)!=0) ok=false;
#ifdef _WIN32
    if (ok && _commit(_fileno(f))!=0) ok=false;
#else
    if (ok && fsync(fileno(f))!=0) ok=false;
#endif
    if (fclose(f)!=0) ok=false;
    if (ok) {
#ifdef _WIN32
        ok=MoveFileExA(temporary,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        ok=rename(temporary,path)==0;
#endif
    }
    if (!ok) (void)remove(temporary);
    return ok;
}
