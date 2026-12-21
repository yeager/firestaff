#if defined(_WIN32) && (!defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0600)
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#elif defined(__linux__)
#define _DEFAULT_SOURCE
#endif
#endif
#include "theron_v1_native_bram_file.h"
#include "theron_v1_srm_classifier.h"
#include "fs_portable_compat.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <share.h>
#include <sys/stat.h>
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

/* The System Card searches the HUBM directory by its 12-byte name
 * ($FB96/$FBC3). The legacy save classifier proves the first record only.
 * Validate a bounded, canonical view of the matching record without changing
 * the physical image that the guest will read and write. The caller has
 * already verified every directory record and checksum. */
bool theron_v1_native_bram_game_valid(const uint8_t backup[THERON_NATIVE_BRAM_BYTES])
{
    bool empty;
    if (!theron_v1_native_bram_formatted(backup,&empty)) return false;
    static const uint8_t name[12]={0,0x0b,'D','M','S','-','S','G','.','0','0','1'};
    unsigned end=(backup[6]|((unsigned)backup[7]<<8))-0x8000u;
    for (unsigned pos=16;pos<end;) {
        if (end-pos<16u) return false;
        unsigned size=backup[pos]|((unsigned)backup[pos+1u]<<8);
        if (size<16u || size>end-pos) return false;
        if (!memcmp(backup+pos+4u,name,sizeof name)) {
            /* The JP file manager creates $0193 payload bytes.
             * System Card expands it to $0196 when the third $86-byte
             * body is written at $0110. Neither layout has the US
             * $0198 selected-slot byte. */
            if (size==0x1a3u || size==0x1a6u) {
                const uint8_t *data=backup+pos+16u;
                for (unsigned slot=0;slot<(size==0x1a6u ? 3u : 2u);++slot) {
                    const uint8_t *body=data+slot*0x88u;
                    /* The resident writer ORs one of six masks
                     * ($01,$02,$04,$08,$10,$20) into the body byte. */
                    if (body[0] & 0x40u) return false;
                    if (!body[0])
                        for (unsigned i=1;i<0x86u;++i)
                            if (body[i]) return false;
                    /* The two inter-slot padding bytes are never written. */
                    if (slot<2u && (body[0x86] || body[0x87])) return false;
                }
                if (size==0x1a3u)
                    for (unsigned i=0x110u;i<0x193u;++i)
                        if (data[i]) return false;
                pos+=size;
                continue;
            }
            if (size!=THERON_V1_PCE_BRAM_RECORD_BYTES) return false;
            uint8_t view[THERON_NATIVE_BRAM_BYTES]={0};
            memcpy(view,backup,16u);
            memcpy(view+16u,backup+pos,size);
            unsigned used=0x8010u+size;
            view[6]=(uint8_t)used; view[7]=(uint8_t)(used>>8);
            Theron_V1PceBramReceipt receipt;
            if (!(theron_v1_pce_bram_classify(view,sizeof view,&receipt)==
                    THERON_V1_PCE_BRAM_READY &&
                receipt.save_record_layout_proven &&
                receipt.selected_slot_layout_proven &&
                receipt.save_body_layout_proven &&
                !(receipt.serialized_campaign_byte & 0x40u) &&
                receipt.save_slot_tail_unconsumed_padding)) return false;
        }
        pos+=size;
    }
    /* A valid directory may contain only other games. The guest's
     * BM_READ reports the missing name and BM_WRITE can append it. */
    return true;
}


bool theron_v1_native_bram_resolve(char *out,size_t size,const char *path)
{
    if (!out || !size || !path || !*path) return false;
#ifdef _WIN32
    /* Opening without FILE_FLAG_OPEN_REPARSE_POINT follows the link.
     * Resolve before opening the lock or replacing the destination. */
    DWORD attributes=GetFileAttributesA(path);
    if (attributes!=INVALID_FILE_ATTRIBUTES) {
        HANDLE h=CreateFileA(path,FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
            OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
        if (h==INVALID_HANDLE_VALUE) return false;
        char resolved[FSP_PATH_MAX];
        DWORD n=GetFinalPathNameByHandleA(h,resolved,sizeof resolved,0);
        CloseHandle(h);
        if (!n || n>=sizeof resolved || n>=size) return false;
        memcpy(out,resolved,(size_t)n+1u);
        return true;
    }
    DWORD error=GetLastError();
    if (error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND) return false;
#else
    struct stat st;
    if (lstat(path,&st)==0) {
        char *resolved=realpath(path,NULL);
        if (!resolved) return false;
        size_t n=strlen(resolved);
        bool ok=n<size;
        if (ok) memcpy(out,resolved,n+1u);
        free(resolved);
        return ok;
    }
    if (errno!=ENOENT) return false;
#endif
    size_t n=strlen(path);
    if (n>=size) return false;
    memmove(out,path,n+1u);
    return true;
}


FILE *theron_v1_native_bram_lock(const char *path)
{
    char name[FSP_PATH_MAX],resolved[FSP_PATH_MAX];
    if (!theron_v1_native_bram_resolve(resolved,sizeof resolved,path)) return NULL;
    int n=snprintf(name,sizeof name,"%s.lock",resolved);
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
    char resolved[FSP_PATH_MAX];
    if (!theron_v1_native_bram_resolve(resolved,sizeof resolved,path)) return false;
    FILE *f=fopen(resolved,"rb");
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

/* Allocate a new file beside the destination. Old temporary files from
 * interrupted saves must not exhaust a fixed sequence of filenames. */
static FILE *open_backup_temp(const char *destination,char *path,size_t capacity)
{
    int n=snprintf(path,capacity,"%s.tmp.XXXXXX",destination);
    if (n<0 || (size_t)n>=capacity) return NULL;
#ifdef _WIN32
    int fd;
    if (_mktemp_s(path,capacity)!=0 ||
        _sopen_s(&fd,path,_O_CREAT|_O_EXCL|_O_WRONLY|_O_BINARY,
            _SH_DENYRW,_S_IREAD|_S_IWRITE)!=0) return NULL;
    FILE *f=_fdopen(fd,"wb");
    if (!f) { _close(fd); (void)remove(path); }
#else
    int fd=mkstemp(path);
    if (fd<0) return NULL;
    FILE *f=fdopen(fd,"wb");
    if (!f) { close(fd); (void)remove(path); }
#endif
    return f;
}

bool theron_v1_native_bram_store(const char *path,
    const uint8_t bytes[THERON_NATIVE_BRAM_BYTES])
{
    bool exists;
    /* A closed hardware latch can still contain an incomplete directory
     * after a failed guest write. Never replace a good save with it. */
    if (!path || !*path || !bytes ||
        !theron_v1_native_bram_game_valid(bytes)) return false;
    char resolved[FSP_PATH_MAX];
    if (!theron_v1_native_bram_resolve(resolved,sizeof resolved,path)) return false;
    path=resolved;
    uint8_t previous[THERON_NATIVE_BRAM_BYTES];
    if (!theron_v1_native_bram_load(path,previous,&exists) ||
        (exists && !theron_v1_native_bram_game_valid(previous))) return false;
    char temporary[FSP_PATH_MAX];
    FILE *f=open_backup_temp(path,temporary,sizeof temporary);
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
