#include "firestaff_zip_extract.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include <zlib.h>

#define N 100000U
#define CRC 0xb353b8faU
static void u16(FILE *f, unsigned x) { fputc(x&255U,f); fputc((x>>8)&255U,f); }
static void u32(FILE *f, uint32_t x) { u16(f,x); u16(f,x>>16); }
static int fixture(const char *path, int method, int fault)
{
    FILE *f = fopen(path, "wb");
    unsigned char data[N], deflated[N + 128U];
    size_t packed = N;
    unsigned crc = fault == 2 ? 0U : CRC;
    long central, end;
    const char name[] = "disc.img";
    if (!f) return 0;
    for (unsigned i=0;i<N;++i) data[i]=(unsigned char)(i%251U);
    if (method) {
        z_stream stream;
        memset(&stream, 0, sizeof(stream));
        if (deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED,
                         -MAX_WBITS, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
            fclose(f); return 0;
        }
        stream.next_in = data;
        stream.avail_in = N;
        stream.next_out = deflated;
        stream.avail_out = sizeof(deflated);
        if (deflate(&stream, Z_FINISH) != Z_STREAM_END) {
            deflateEnd(&stream); fclose(f); return 0;
        }
        packed = sizeof(deflated) - stream.avail_out;
        deflateEnd(&stream);
    }
    u32(f,0x04034b50U); u16(f,20); u16(f,0); u16(f,method ? 8U : 0U);
    u32(f,0); u32(f,crc); u32(f,(uint32_t)packed); u32(f,N);
    u16(f,8); u16(f,0); fwrite(name,1,8,f);
    if (method) {
        if (fault == 1) { for (unsigned i=0;i<8;i++) fputc(255,f); fwrite(deflated+8,1,packed-8,f); }
        else fwrite(deflated,1,packed,f);
    } else fwrite(data,1,N,f);
    central=ftell(f);
    u32(f,0x02014b50U); u16(f,20); u16(f,20); u16(f,0); u16(f,method ? 8U : 0U);
    u32(f,0); u32(f,crc); u32(f,(uint32_t)(fault == 3 ? packed-8 : packed)); u32(f,N);
    u16(f,8); u16(f,0); u16(f,0); u16(f,0); u16(f,0); u32(f,0); u32(f,0);
    fwrite(name,1,8,f); end=ftell(f);
    u32(f,0x06054b50U); u16(f,0); u16(f,0); u16(f,1); u16(f,1);
    u32(f,(uint32_t)(end-central)); u32(f,(uint32_t)central); u16(f,0);
    return fclose(f)==0;
}
static int check_range(const char *path, uint64_t off, size_t count, int success)
{
    uint8_t *p=NULL; size_t n=0U;
    int rc=firestaff_zip_extract_range_by_name(path,"disc.img",off,count,&p,&n);
    if (!success) { int ok=rc==-1 && !p && n==0U; free(p); return ok; }
    size_t wanted=count ? count : N-(size_t)off;
    int ok=rc==0 && p && n==wanted;
    if (ok) for (size_t i=0;i<n;++i)
        if (p[i] != (uint8_t)((off+i)%251U)) { ok=0; break; }
    free(p); return ok;
}
int main(void)
{
    char path[128];
    int ok=1;
    snprintf(path,sizeof(path),"firestaff-zip-range-%p.zip",(void *)&ok);
    for (int method=0;method<=1;++method) {
        ok &= fixture(path,method,0);
        ok &= check_range(path,0,1,1);
        ok &= check_range(path,32760,50,1);
        ok &= check_range(path,65536,32769,1);
        ok &= check_range(path,N-1,1,1);
        ok &= check_range(path,12345,0,1);
        ok &= check_range(path,N,0,0);
        ok &= check_range(path,1,N,0);
    }
    for (int fault=1;fault<=3;++fault) {
        ok &= fixture(path,1,fault);
        ok &= check_range(path,0,0,0);
    }
    remove(path);
    if (!ok) { fputs("FAIL: ZIP range regression\n",stderr); return 1; }
    puts("PASS: stored/deflated ZIP ranges and damaged members");
    return 0;
}
