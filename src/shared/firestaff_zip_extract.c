#include "firestaff_zip_extract.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#endif

#ifdef FIRESTAFF_HAS_ZLIB
#include <zlib.h>
#endif

static uint16_t zr_u16le(const unsigned char *p) {
    return (uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8));
}

static uint32_t zr_u32le(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int str_iends_with(const char *s, const char *suffix) {
    size_t slen = strlen(s);
    size_t plen = strlen(suffix);
    if (plen > slen) return 0;
    for (size_t i = 0; i < plen; ++i) {
        if (tolower((unsigned char)s[slen - plen + i]) !=
            tolower((unsigned char)suffix[i]))
            return 0;
    }
    return 1;
}

static const char *basename_of(const char *path) {
    const char *p = strrchr(path, '/');
    return p ? p + 1 : path;
}

typedef enum {
    ZIP_MATCH_SUFFIX,
    ZIP_MATCH_BASENAME
} ZipMatchMode;

static uint8_t *zip_mapped_allocate(size_t size) {
    if (size == 0U) return NULL;
#if defined(_WIN32)
    return (uint8_t *)VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE,
                                   PAGE_READWRITE);
#elif defined(__unix__) || defined(__APPLE__)
    void *memory = mmap(NULL, size, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return memory == MAP_FAILED ? NULL : (uint8_t *)memory;
#else
    (void)size;
    return NULL;
#endif
}

void firestaff_zip_free_mapped(uint8_t *data, size_t size) {
    if (!data || size == 0U) return;
#if defined(_WIN32)
    (void)VirtualFree(data, 0U, MEM_RELEASE);
#elif defined(__unix__) || defined(__APPLE__)
    (void)munmap(data, size);
#else
    (void)data;
    (void)size;
#endif
}

static void zip_output_free(uint8_t *data, size_t size, int mapped) {
    if (mapped) firestaff_zip_free_mapped(data, size);
    else free(data);
}

static int zip_extract_impl(const char *zip_path,
                            const char *pattern,
                            ZipMatchMode mode,
                            uint8_t **out_data,
                            size_t *out_size,
                            FirestaffZipExtractProgressFn progressFn,
                            void *progressUserData,
                            int mapOutput, size_t exactSize)
{
    FILE *fp;
    long fileSize;
    long searchStart;
    long eocdOffset = -1;
    unsigned char *tail;
    size_t tailSize;
    uint32_t cdOffset, cdSize;
    uint16_t entryCount;
    uint32_t pos;

    if (out_data) *out_data = NULL;
    if (out_size) *out_size = 0;
    if (!zip_path || !pattern || !out_data || !out_size)
        return -1;

    fp = fopen(zip_path, "rb");
    if (!fp) return -1;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return -1; }
    fileSize = ftell(fp);
    if (fileSize < 22) { fclose(fp); return -1; }

    tailSize = (size_t)(fileSize < 65557L ? fileSize : 65557L);
    searchStart = fileSize - (long)tailSize;
    tail = (unsigned char *)malloc(tailSize);
    if (!tail) { fclose(fp); return -1; }
    if (fseek(fp, searchStart, SEEK_SET) != 0 ||
        fread(tail, 1, tailSize, fp) != tailSize) {
        free(tail); fclose(fp); return -1;
    }

    for (long j = (long)tailSize - 22; j >= 0; --j) {
        if (tail[j] == 0x50 && tail[j+1] == 0x4b &&
            tail[j+2] == 0x05 && tail[j+3] == 0x06) {
            eocdOffset = searchStart + j;
            entryCount = zr_u16le(tail + j + 10);
            cdSize = zr_u32le(tail + j + 12);
            cdOffset = zr_u32le(tail + j + 16);
            break;
        }
    }
    free(tail);
    if (eocdOffset < 0 || cdOffset + cdSize > (uint32_t)fileSize) {
        fclose(fp); return -1;
    }

    pos = cdOffset;
    for (uint16_t i = 0; i < entryCount && pos + 46U <= cdOffset + cdSize; ++i) {
        unsigned char hdr[46];
        uint16_t method, nameLen, extraLen, commentLen;
        uint32_t compressedSize, uncompressedSize, localOffset;
        char name[512];
        int match;

        if (fseek(fp, (long)pos, SEEK_SET) != 0 ||
            fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr)) break;
        if (zr_u32le(hdr) != 0x02014b50U) break;

        method = zr_u16le(hdr + 10);
        compressedSize = zr_u32le(hdr + 20);
        uncompressedSize = zr_u32le(hdr + 24);
        nameLen = zr_u16le(hdr + 28);
        extraLen = zr_u16le(hdr + 30);
        commentLen = zr_u16le(hdr + 32);
        localOffset = zr_u32le(hdr + 42);

        if (nameLen == 0 || nameLen >= sizeof(name)) {
            pos += 46U + nameLen + extraLen + commentLen;
            continue;
        }
        if (fread(name, 1, nameLen, fp) != nameLen) break;
        name[nameLen] = '\0';
        pos += 46U + nameLen + extraLen + commentLen;

        if (name[nameLen - 1] == '/') continue;

        if (mode == ZIP_MATCH_SUFFIX)
            match = str_iends_with(name, pattern);
        else
            match = (strcasecmp(basename_of(name), pattern) == 0);

        if (!match) continue;

        /* Found matching entry — extract it */
        {
            unsigned char local[30];
            uint16_t localNameLen, localExtraLen;
            uint32_t dataOffset;
            uint8_t *buf;
            uint64_t progressStep = (uint64_t)uncompressedSize / 40U;
            uint64_t nextProgress;

            if (progressStep < 1024U * 1024U) progressStep = 1024U * 1024U;
            if (progressStep > 16U * 1024U * 1024U)
                progressStep = 16U * 1024U * 1024U;
            nextProgress = progressStep;

            if (fseek(fp, (long)localOffset, SEEK_SET) != 0 ||
                fread(local, 1, sizeof(local), fp) != sizeof(local) ||
                zr_u32le(local) != 0x04034b50U) {
                fclose(fp); return -1;
            }
            localNameLen = zr_u16le(local + 26);
            localExtraLen = zr_u16le(local + 28);
            dataOffset = localOffset + 30U + localNameLen + localExtraLen;

            if (exactSize && uncompressedSize != exactSize) { fclose(fp); return -1; }
            buf = mapOutput
                ? zip_mapped_allocate((size_t)uncompressedSize)
                : (uint8_t *)malloc((size_t)uncompressedSize);
            if (!buf) { fclose(fp); return -1; }

            if (method == 0) {
                /* Stored */
                if (fseek(fp, (long)dataOffset, SEEK_SET) != 0) {
                    zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                    fclose(fp); return -1;
                }
                if (!progressFn) {
                    if (fread(buf, 1, uncompressedSize, fp) != uncompressedSize) {
                        zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                        fclose(fp); return -1;
                    }
                } else {
                    uint32_t copied = 0U;
                    while (copied < uncompressedSize) {
                        size_t chunk = uncompressedSize - copied;
                        if (chunk > 1024U * 1024U) chunk = 1024U * 1024U;
                        if (fread(buf + copied, 1U, chunk, fp) != chunk) {
                            zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                            fclose(fp); return -1;
                        }
                        copied += (uint32_t)chunk;
                        if ((uint64_t)copied >= nextProgress ||
                            copied == uncompressedSize) {
                            if (!progressFn(copied, uncompressedSize,
                                            progressUserData)) {
                                zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                                fclose(fp); return -2;
                            }
                            while (nextProgress <= copied)
                                nextProgress += progressStep;
                        }
                    }
                }
            } else if (method == 8) {
                /* Deflate */
#ifdef FIRESTAFF_HAS_ZLIB
                unsigned char inBuf[32768];
                uint32_t remaining = compressedSize;
                uint32_t produced = 0;
                z_stream zs;
                int ret;

                if (fseek(fp, (long)dataOffset, SEEK_SET) != 0) {
                    zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                    fclose(fp); return -1;
                }
                memset(&zs, 0, sizeof(zs));
                if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) {
                    zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                    fclose(fp); return -1;
                }
                zs.next_out = buf;
                zs.avail_out = uncompressedSize;
                do {
                    if (zs.avail_in == 0 && remaining > 0) {
                        size_t chunk = remaining > sizeof(inBuf)
                                           ? sizeof(inBuf)
                                           : (size_t)remaining;
                        if (fread(inBuf, 1, chunk, fp) != chunk) {
                            inflateEnd(&zs);
                            zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                            fclose(fp); return -1;
                        }
                        remaining -= (uint32_t)chunk;
                        zs.next_in = inBuf;
                        zs.avail_in = (uInt)chunk;
                    }
                    ret = inflate(&zs, remaining == 0 ? Z_FINISH : Z_NO_FLUSH);
                    if (ret != Z_OK && ret != Z_STREAM_END &&
                        ret != Z_BUF_ERROR) {
                        inflateEnd(&zs);
                        zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                        fclose(fp); return -1;
                    }
                    produced = uncompressedSize - zs.avail_out;
                    if (progressFn &&
                        ((uint64_t)produced >= nextProgress ||
                         produced == uncompressedSize)) {
                        if (!progressFn(produced, uncompressedSize,
                                        progressUserData)) {
                            inflateEnd(&zs);
                            zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                            fclose(fp); return -2;
                        }
                        while (nextProgress <= produced)
                            nextProgress += progressStep;
                    }
                } while (ret != Z_STREAM_END &&
                         (remaining > 0 || zs.avail_in > 0));
                inflateEnd(&zs);
                if (produced != uncompressedSize) {
                    zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                    fclose(fp); return -1;
                }
#else
                zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                fclose(fp); return -1;
#endif
            } else {
                zip_output_free(buf, (size_t)uncompressedSize, mapOutput);
                fclose(fp); return -1;
            }

            fclose(fp);
            *out_data = buf;
            *out_size = (size_t)uncompressedSize;
            return 0;
        }
    }
    fclose(fp);
    return -1;
}

#ifdef FIRESTAFF_HAS_ZLIB
/* Inflate only as far as the requested interval. The fixed-size buffers
 * bound working memory independently of the uncompressed member size. */
static int zip_inflate_range(FILE *fp, uint32_t compressed_size,
                             uint32_t uncompressed_size, uint32_t expected_crc,
                             uint64_t offset, size_t range_size, uint8_t *range)
{
    unsigned char input[32768], output[32768];
    uint32_t remaining = compressed_size;
    uint64_t produced = 0U, end = offset + range_size;
    z_stream stream;
    uLong crc = crc32(0L, Z_NULL, 0);
    int status = Z_OK, result = -1;

    memset(&stream, 0, sizeof(stream));
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) return -1;
    while (status != Z_STREAM_END) {
        size_t count;
        uint64_t chunk_end, copy_start, copy_end;
        if (!stream.avail_in && remaining) {
            size_t n = remaining > sizeof(input) ? sizeof(input) : remaining;
            if (fread(input, 1U, n, fp) != n) goto done;
            remaining -= (uint32_t)n;
            stream.next_in = input;
            stream.avail_in = (uInt)n;
        }
        stream.next_out = output;
        stream.avail_out = sizeof(output);
        status = inflate(&stream, Z_NO_FLUSH);
        if (status != Z_OK && status != Z_STREAM_END) goto done;
        count = sizeof(output) - stream.avail_out;
        if (!count && !stream.avail_in && !remaining && status != Z_STREAM_END)
            goto done;
        chunk_end = produced + count;
        if (chunk_end > uncompressed_size) goto done;
        crc = crc32(crc, output, (uInt)count);
        copy_start = produced > offset ? produced : offset;
        copy_end = chunk_end < end ? chunk_end : end;
        if (copy_end > copy_start)
            memcpy(range + (size_t)(copy_start - offset),
                   output + (size_t)(copy_start - produced),
                   (size_t)(copy_end - copy_start));
        produced = chunk_end;
        if (produced >= end && end < uncompressed_size) {
            result = 0;
            goto done;
        }
    }
    if (produced == uncompressed_size && produced >= end &&
        remaining == 0U && stream.avail_in == 0U && crc == expected_crc)
        result = 0;
done:
    inflateEnd(&stream);
    return result;
}
#endif

static int zip_extract_range_impl(
    const char *zip_path, const char *filename, uint64_t offset,
    size_t requested_size, uint8_t **out_data, size_t *out_size, int allow_deflate) {
    FILE *fp = NULL;
    long file_size;
    long search_start;
    long eocd_offset = -1;
    unsigned char *tail = NULL;
    size_t tail_size;
    uint32_t cd_offset = 0U, cd_size = 0U, pos;
    uint16_t entry_count = 0U;
    uint64_t cd_end;
    int result = -1;

    if (out_data) *out_data = NULL;
    if (out_size) *out_size = 0U;
    if (!zip_path || !filename || !filename[0] || !out_data || !out_size)
        return -1;
    fp = fopen(zip_path, "rb");
    if (!fp || fseek(fp, 0L, SEEK_END) != 0 ||
        (file_size = ftell(fp)) < 22L) goto done;

    tail_size = (size_t)(file_size < 65557L ? file_size : 65557L);
    search_start = file_size - (long)tail_size;
    tail = (unsigned char *)malloc(tail_size);
    if (!tail || fseek(fp, search_start, SEEK_SET) != 0 ||
        fread(tail, 1U, tail_size, fp) != tail_size) goto done;
    for (long j = (long)tail_size - 22L; j >= 0L; --j) {
        if (tail[j] == 0x50 && tail[j + 1L] == 0x4b &&
            tail[j + 2L] == 0x05 && tail[j + 3L] == 0x06) {
            eocd_offset = search_start + j;
            entry_count = zr_u16le(tail + j + 10L);
            cd_size = zr_u32le(tail + j + 12L);
            cd_offset = zr_u32le(tail + j + 16L);
            break;
        }
    }
    free(tail);
    tail = NULL;
    cd_end = (uint64_t)cd_offset + (uint64_t)cd_size;
    if (eocd_offset < 0L || cd_end > (uint64_t)file_size ||
        cd_end > UINT32_MAX) goto done;

    pos = cd_offset;
    for (uint16_t i = 0U; i < entry_count &&
         (uint64_t)pos + 46U <= cd_end; ++i) {
        unsigned char hdr[46];
        uint16_t flags, method, name_len, extra_len, comment_len;
        uint32_t compressed_size, uncompressed_size, local_offset, expected_crc;
        char name[512];
        uint64_t next_pos;

        if (fseek(fp, (long)pos, SEEK_SET) != 0 ||
            fread(hdr, 1U, sizeof(hdr), fp) != sizeof(hdr) ||
            zr_u32le(hdr) != 0x02014b50U) goto done;
        flags = zr_u16le(hdr + 8U);
        expected_crc = zr_u32le(hdr + 16U);
        method = zr_u16le(hdr + 10U);
        compressed_size = zr_u32le(hdr + 20U);
        uncompressed_size = zr_u32le(hdr + 24U);
        name_len = zr_u16le(hdr + 28U);
        extra_len = zr_u16le(hdr + 30U);
        comment_len = zr_u16le(hdr + 32U);
        local_offset = zr_u32le(hdr + 42U);
        next_pos = (uint64_t)pos + 46U + name_len + extra_len + comment_len;
        if (next_pos > cd_end) goto done;
        if (name_len == 0U || name_len >= sizeof(name)) {
            pos = (uint32_t)next_pos;
            continue;
        }
        if (fread(name, 1U, name_len, fp) != name_len) goto done;
        name[name_len] = '\0';
        pos = (uint32_t)next_pos;
        if (name[name_len - 1U] == '/' ||
            strcasecmp(basename_of(name), filename) != 0) continue;

        if (flags & 1U) goto done; /* Encrypted ZIP members are unsupported. */
        if (method != 0U && (!allow_deflate || method != 8U)) {
            result = allow_deflate ? -1 : 1;
            goto done;
        }
#ifndef FIRESTAFF_HAS_ZLIB
        (void)expected_crc;
        if (method == 8U) goto done;
#endif
        if ((method == 0U && compressed_size != uncompressed_size) ||
            offset >= uncompressed_size) goto done;
        {
            unsigned char local[30];
            unsigned char local_name[512];
            uint16_t local_name_len, local_extra_len;
            uint64_t data_offset, range_size;
            uint8_t *range;

#if LONG_MAX < 4294967295L
            if (local_offset > (uint32_t)LONG_MAX) goto done;
#endif
            if (fseek(fp, (long)local_offset, SEEK_SET) != 0 ||
                fread(local, 1U, sizeof(local), fp) != sizeof(local) ||
                zr_u32le(local) != 0x04034b50U ||
                (zr_u16le(local + 6U) & 1U) != 0U ||
                zr_u16le(local + 8U) != method) goto done;
            local_name_len = zr_u16le(local + 26U);
            local_extra_len = zr_u16le(local + 28U);
            if (local_name_len != name_len ||
                fread(local_name, 1U, local_name_len, fp) != local_name_len ||
                memcmp(local_name, name, name_len) != 0) goto done;
            data_offset = (uint64_t)local_offset + sizeof(local) +
                          local_name_len + local_extra_len;
            if (data_offset > (uint64_t)file_size ||
                compressed_size > (uint64_t)file_size - data_offset ||
                data_offset + compressed_size > cd_offset)
                goto done;
            range_size = requested_size == 0U
                ? (uint64_t)uncompressed_size - offset
                : (uint64_t)requested_size;
            if (range_size == 0U ||
                range_size > (uint64_t)uncompressed_size - offset ||
                range_size > SIZE_MAX ||
                fseek(fp, (long)(data_offset + (method == 0U ? offset : 0U)), SEEK_SET) != 0)
                goto done;
            range = (uint8_t *)malloc((size_t)range_size);
            if (!range) goto done;
            if (method == 0U) {
                if (fread(range, 1U, (size_t)range_size, fp) != (size_t)range_size) {
                    free(range);
                    goto done;
                }
            } else {
#ifdef FIRESTAFF_HAS_ZLIB
                if (zip_inflate_range(fp, compressed_size, uncompressed_size,
                                      expected_crc, offset, (size_t)range_size,
                                      range) != 0) {
                    free(range);
                    goto done;
                }
#else
                free(range);
                goto done;
#endif
            }
            *out_data = range;
            *out_size = (size_t)range_size;
            result = 0;
            goto done;
        }
    }
done:
    free(tail);
    if (fp) fclose(fp);
    return result;
}

int firestaff_zip_extract_stored_range_by_name(
    const char *zip_path, const char *filename, uint64_t offset,
    size_t requested_size, uint8_t **out_data, size_t *out_size)
{
    return zip_extract_range_impl(zip_path, filename, offset, requested_size,
                                  out_data, out_size, 0);
}

int firestaff_zip_extract_range_by_name(
    const char *zip_path, const char *filename, uint64_t offset,
    size_t requested_size, uint8_t **out_data, size_t *out_size)
{
    return zip_extract_range_impl(zip_path, filename, offset, requested_size,
                                  out_data, out_size, 1);
}

int firestaff_zip_extract_by_suffix(const char *zip_path,
                                    const char *suffix,
                                    uint8_t **out_data,
                                    size_t *out_size)
{
    return zip_extract_impl(zip_path, suffix, ZIP_MATCH_SUFFIX,
                            out_data, out_size, NULL, NULL, 0, 0);
}

int firestaff_zip_extract_by_name(const char *zip_path,
                                  const char *filename,
                                  uint8_t **out_data,
                                  size_t *out_size)
{
    return zip_extract_impl(zip_path, filename, ZIP_MATCH_BASENAME,
                            out_data, out_size, NULL, NULL, 0, 0);
}

/* Strict metadata-only ZIP32 reader. No payload allocation or decompression. */
static int zip_verify_members_file(FILE *fp,const FirestaffZipExpectedMember *expected,
    size_t count)
{
    unsigned char tail[65557],hdr[46];
    unsigned char seen[128]={0};
    long file_size,tail_start;
    size_t tail_size;
    uint32_t cd_offset=0,cd_size=0;
    uint16_t entries=0;
    long eocd=-1;
    if (!fp || !expected || !count || count>sizeof seen ||
        fseek(fp,0,SEEK_END) || (file_size=ftell(fp))<22) return -1;
    for (size_t i=0;i<count;i++) {
        const char *name=expected[i].name;
        if (!name || !*name || strchr(name,'/') || strchr(name,'\\') ||
            expected[i].size>UINT32_MAX) return -1;
        for (size_t j=0;j<i;j++)
            if (!strcasecmp(name,expected[j].name)) return -1;
    }
    tail_size=(size_t)(file_size<65557L ? file_size : 65557L);
    tail_start=file_size-(long)tail_size;
    if (fseek(fp,tail_start,SEEK_SET) || fread(tail,1,tail_size,fp)!=tail_size)
        return -1;
    for (long i=(long)tail_size-22;i>=0;i--) {
        if (zr_u32le(tail+i)==0x06054b50u &&
            (size_t)i+22u+zr_u16le(tail+i+20)==tail_size) {
            if (zr_u16le(tail+i+4) || zr_u16le(tail+i+6) ||
                zr_u16le(tail+i+8)!=zr_u16le(tail+i+10)) return -1;
            entries=zr_u16le(tail+i+10);
            cd_size=zr_u32le(tail+i+12); cd_offset=zr_u32le(tail+i+16);
            eocd=tail_start+i; break;
        }
    }
    if (eocd<0 || entries>4096u || cd_size>64u*1024u*1024u ||
        (uint64_t)cd_offset+cd_size>(uint64_t)eocd) return -1;
    uint64_t pos=cd_offset,end=(uint64_t)cd_offset+cd_size;
    for (unsigned i=0;i<entries;i++) {
        char name[512];
        if (pos+sizeof hdr>end || pos>LONG_MAX || fseek(fp,(long)pos,SEEK_SET) ||
            fread(hdr,1,sizeof hdr,fp)!=sizeof hdr || zr_u32le(hdr)!=0x02014b50u)
            return -1;
        uint16_t flags=zr_u16le(hdr+8),method=zr_u16le(hdr+10);
        uint16_t name_len=zr_u16le(hdr+28),extra=zr_u16le(hdr+30),comment=zr_u16le(hdr+32);
        uint32_t compressed=zr_u32le(hdr+20),size=zr_u32le(hdr+24),local=zr_u32le(hdr+42);
        uint64_t next=pos+sizeof hdr+name_len+extra+comment;
        if (!name_len || name_len>=sizeof name || next>end ||
            fread(name,1,name_len,fp)!=name_len || memchr(name,0,name_len)) return -1;
        name[name_len]=0; pos=next;
        if (name[name_len-1]=='/') continue;
        for (size_t j=0;j<count;j++) {
            if (strcasecmp(basename_of(name),expected[j].name)) continue;
            if (seen[j] || (flags&1u) || (method!=0u && method!=8u) ||
                (method==0u && compressed!=size) || size!=expected[j].size ||
                local>=cd_offset || (uint64_t)local+30u+compressed>cd_offset)
                return -1;
            seen[j]=1;
        }
    }
    if (pos!=end) return -1;
    for (size_t i=0;i<count;i++) if (!seen[i]) return -1;
    return 0;
}
int firestaff_zip_verify_members(const char *path,const FirestaffZipExpectedMember *expected,
    size_t count)
{
    if (!path) return -1;
    FILE *fp=fopen(path,"rb");
    if (!fp) return -1;
    int result=zip_verify_members_file(fp,expected,count);
    fclose(fp); return result;
}

int firestaff_zip_resolve_sibling_name(const char *zip_path,
                                       const char *reference_member,
                                       const char *sibling_basename,
                                       char *out_name,
                                       size_t out_name_size)
{
    FILE *fp = NULL;
    long file_size;
    long search_start;
    long eocd_offset = -1;
    unsigned char *tail = NULL;
    size_t tail_size;
    uint32_t cd_offset = 0u, cd_size = 0u, pos;
    uint16_t entry_count = 0u;
    uint64_t cd_end;
    const char *reference_slash;
    size_t reference_parent_len;
    int result = -1;

    if (out_name && out_name_size > 0u) out_name[0] = '\0';
    if (!zip_path || !reference_member || !reference_member[0] ||
        !sibling_basename || !sibling_basename[0] || !out_name ||
        out_name_size == 0u || strchr(sibling_basename, '/') ||
        strchr(sibling_basename, '\\')) {
        return -1;
    }

    reference_slash = strrchr(reference_member, '/');
    reference_parent_len = reference_slash
        ? (size_t)(reference_slash - reference_member + 1)
        : 0u;

    fp = fopen(zip_path, "rb");
    if (!fp || fseek(fp, 0L, SEEK_END) != 0 ||
        (file_size = ftell(fp)) < 22L) goto done;

    tail_size = (size_t)(file_size < 65557L ? file_size : 65557L);
    search_start = file_size - (long)tail_size;
    tail = (unsigned char *)malloc(tail_size);
    if (!tail || fseek(fp, search_start, SEEK_SET) != 0 ||
        fread(tail, 1u, tail_size, fp) != tail_size) goto done;
    for (long j = (long)tail_size - 22L; j >= 0L; --j) {
        if (tail[j] == 0x50 && tail[j + 1L] == 0x4b &&
            tail[j + 2L] == 0x05 && tail[j + 3L] == 0x06) {
            eocd_offset = search_start + j;
            entry_count = zr_u16le(tail + j + 10L);
            cd_size = zr_u32le(tail + j + 12L);
            cd_offset = zr_u32le(tail + j + 16L);
            break;
        }
    }
    free(tail);
    tail = NULL;
    cd_end = (uint64_t)cd_offset + (uint64_t)cd_size;
    if (eocd_offset < 0L || cd_end > (uint64_t)file_size ||
        cd_end > UINT32_MAX) goto done;

    pos = cd_offset;
    result = 0;
    for (uint16_t i = 0u; i < entry_count &&
         (uint64_t)pos + 46u <= cd_end; ++i) {
        unsigned char hdr[46];
        uint16_t name_len, extra_len, comment_len;
        char name[512];
        const char *slash;
        size_t parent_len;
        uint64_t next_pos;

        if (fseek(fp, (long)pos, SEEK_SET) != 0 ||
            fread(hdr, 1u, sizeof(hdr), fp) != sizeof(hdr) ||
            zr_u32le(hdr) != 0x02014b50u) {
            result = -1;
            break;
        }
        name_len = zr_u16le(hdr + 28u);
        extra_len = zr_u16le(hdr + 30u);
        comment_len = zr_u16le(hdr + 32u);
        next_pos = (uint64_t)pos + 46u + name_len + extra_len + comment_len;
        if (next_pos > cd_end) {
            result = -1;
            break;
        }
        pos = (uint32_t)next_pos;
        if (name_len == 0u || name_len >= sizeof(name)) continue;
        if (fread(name, 1u, name_len, fp) != name_len) {
            result = -1;
            break;
        }
        name[name_len] = '\0';
        if (name[name_len - 1u] == '/') continue;
        slash = strrchr(name, '/');
        parent_len = slash ? (size_t)(slash - name + 1) : 0u;
        if (parent_len != reference_parent_len ||
            strncasecmp(name, reference_member, parent_len) != 0 ||
            strcasecmp(basename_of(name), sibling_basename) != 0) {
            continue;
        }
        if ((size_t)name_len >= out_name_size) {
            result = -1;
            break;
        }
        memcpy(out_name, name, (size_t)name_len + 1u);
        result = 1;
        break;
    }

done:
    free(tail);
    if (fp) fclose(fp);
    return result;
}

int firestaff_zip_extract_by_name_mapped(const char *zip_path,
                                         const char *filename,
                                         uint8_t **out_data,
                                         size_t *out_size) {
    return zip_extract_impl(zip_path, filename, ZIP_MATCH_BASENAME,
                            out_data, out_size, NULL, NULL, 1, 0);
}

int firestaff_zip_extract_by_name_mapped_exact_size(const char *zip_path,
    const char *filename,size_t exact_size,uint8_t **out_data,size_t *out_size)
{
    if (!exact_size) return -1;
    return zip_extract_impl(zip_path,filename,ZIP_MATCH_BASENAME,
                            out_data,out_size,NULL,NULL,1,exact_size);
}

int firestaff_zip_extract_by_name_mapped_with_progress(
    const char *zip_path, const char *filename,
    uint8_t **out_data, size_t *out_size,
    FirestaffZipExtractProgressFn progressFn, void *userData) {
    if (!progressFn) return firestaff_zip_extract_by_name_mapped(
        zip_path, filename, out_data, out_size);
    return zip_extract_impl(zip_path, filename, ZIP_MATCH_BASENAME,
                            out_data, out_size, progressFn, userData, 1, 0);
}

int firestaff_zip_extract_by_name_with_progress(
    const char *zip_path, const char *filename,
    uint8_t **out_data, size_t *out_size,
    FirestaffZipExtractProgressFn progressFn, void *userData) {
    if (!progressFn) return firestaff_zip_extract_by_name(
        zip_path, filename, out_data, out_size);
    return zip_extract_impl(zip_path, filename, ZIP_MATCH_BASENAME,
                            out_data, out_size, progressFn, userData, 0, 0);
}

int firestaff_zip_extract_memory_by_suffix(const uint8_t *zip_data,
                                           size_t zip_size,
                                           const char *suffix,
                                           uint8_t **out_data,
                                           size_t *out_size) {
    size_t search_start, pos, cd_offset, cd_size;
    uint16_t count, i;
    if (out_data) *out_data = NULL;
    if (out_size) *out_size = 0U;
    if (!zip_data || !suffix || !out_data || !out_size || zip_size < 22U) return -1;
    search_start = zip_size > 65557U ? zip_size - 65557U : 0U;
    for (pos = zip_size - 22U;; --pos) {
        if (zr_u32le(zip_data + pos) == 0x06054b50U) break;
        if (pos == search_start) return -1;
    }
    count = zr_u16le(zip_data + pos + 10U);
    cd_size = zr_u32le(zip_data + pos + 12U);
    cd_offset = zr_u32le(zip_data + pos + 16U);
    if (cd_offset > zip_size || cd_size > zip_size - cd_offset) return -1;
    pos = cd_offset;
    for (i = 0U; i < count; ++i) {
        const uint8_t *header;
        uint16_t method, name_size, extra_size, comment_size, local_name, local_extra;
        uint32_t compressed_size, uncompressed_size, local_offset, data_offset;
        char name[512];
        uint8_t *decoded;
        if (pos > cd_offset + cd_size || cd_offset + cd_size - pos < 46U) return -1;
        header = zip_data + pos;
        if (zr_u32le(header) != 0x02014b50U) return -1;
        method = zr_u16le(header + 10U);
        compressed_size = zr_u32le(header + 20U);
        uncompressed_size = zr_u32le(header + 24U);
        name_size = zr_u16le(header + 28U);
        extra_size = zr_u16le(header + 30U);
        comment_size = zr_u16le(header + 32U);
        local_offset = zr_u32le(header + 42U);
        if (name_size == 0U || name_size >= sizeof(name) ||
            (size_t)name_size > cd_offset + cd_size - pos - 46U ||
            (size_t)extra_size > cd_offset + cd_size - pos - 46U - name_size ||
            (size_t)comment_size > cd_offset + cd_size - pos - 46U - name_size - extra_size)
            return -1;
        memcpy(name, header + 46U, name_size);
        name[name_size] = '\0';
        pos += 46U + name_size + extra_size + comment_size;
        if (name[name_size - 1U] == '/' || !str_iends_with(name, suffix)) continue;
        if (local_offset > zip_size || zip_size - local_offset < 30U ||
            zr_u32le(zip_data + local_offset) != 0x04034b50U) return -1;
        local_name = zr_u16le(zip_data + local_offset + 26U);
        local_extra = zr_u16le(zip_data + local_offset + 28U);
        data_offset = local_offset + 30U + local_name + local_extra;
        if (data_offset < local_offset || data_offset > zip_size ||
            compressed_size > zip_size - data_offset || uncompressed_size == 0U) return -1;
        decoded = (uint8_t *)malloc(uncompressed_size);
        if (!decoded) return -1;
        if (method == 0U) {
            if (compressed_size != uncompressed_size) { free(decoded); return -1; }
            memcpy(decoded, zip_data + data_offset, uncompressed_size);
        } else if (method == 8U) {
#ifdef FIRESTAFF_HAS_ZLIB
            z_stream stream;
            int result;
            memset(&stream, 0, sizeof(stream));
            stream.next_in = (Bytef *)(zip_data + data_offset);
            stream.avail_in = compressed_size;
            stream.next_out = decoded;
            stream.avail_out = uncompressed_size;
            if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) { free(decoded); return -1; }
            result = inflate(&stream, Z_FINISH);
            inflateEnd(&stream);
            if (result != Z_STREAM_END || stream.avail_in != 0U || stream.avail_out != 0U) {
                free(decoded);
                return -1;
            }
#else
            free(decoded);
            return -1;
#endif
        } else {
            free(decoded);
            return -1;
        }
        *out_data = decoded;
        *out_size = uncompressed_size;
        return 0;
    }
    return -1;
}

int firestaff_zip_find_memory_member_by_suffix(const uint8_t *zip_data,
                                               size_t zip_size,
                                               const char *suffix,
                                               char *out_name,
                                               size_t out_name_size) {
    size_t search_start, pos, cd_offset, cd_size;
    uint16_t count, i;
    if (out_name && out_name_size) out_name[0] = '\0';
    if (!zip_data || !suffix || !out_name || out_name_size == 0U ||
        zip_size < 22U) return -1;
    search_start = zip_size > 65557U ? zip_size - 65557U : 0U;
    for (pos = zip_size - 22U;; --pos) {
        if (zr_u32le(zip_data + pos) == 0x06054b50U) break;
        if (pos == search_start) return -1;
    }
    count = zr_u16le(zip_data + pos + 10U);
    cd_size = zr_u32le(zip_data + pos + 12U);
    cd_offset = zr_u32le(zip_data + pos + 16U);
    if (cd_offset > zip_size || cd_size > zip_size - cd_offset) return -1;
    pos = cd_offset;
    for (i = 0U; i < count; ++i) {
        const uint8_t *header;
        uint16_t name_size, extra_size, comment_size;
        char name[512];
        if (pos > cd_offset + cd_size || cd_offset + cd_size - pos < 46U) return -1;
        header = zip_data + pos;
        if (zr_u32le(header) != 0x02014b50U) return -1;
        name_size = zr_u16le(header + 28U);
        extra_size = zr_u16le(header + 30U);
        comment_size = zr_u16le(header + 32U);
        if (name_size == 0U || name_size >= sizeof(name) ||
            (size_t)name_size > cd_offset + cd_size - pos - 46U ||
            (size_t)extra_size > cd_offset + cd_size - pos - 46U - name_size ||
            (size_t)comment_size > cd_offset + cd_size - pos - 46U - name_size - extra_size)
            return -1;
        memcpy(name, header + 46U, name_size);
        name[name_size] = '\0';
        if (name[name_size - 1U] != '/' && str_iends_with(name, suffix)) {
            if (name_size >= out_name_size) return -1;
            memcpy(out_name, name, name_size);
            out_name[name_size] = '\0';
            return 0;
        }
        pos += 46U + name_size + extra_size + comment_size;
    }
    return -1;
}

int firestaff_zip_extract_by_suffix_to_path(const char *zip_path,
                                            const char *suffix,
                                            const char *out_path)
{
    FILE *in = NULL, *out = NULL;
    long size, start, eocd = -1;
    unsigned char *tail = NULL;
    size_t tail_size;
    uint32_t cd_offset, cd_size, pos;
    uint16_t count, i;
    if (!zip_path || !suffix || !out_path) return -1;
    in = fopen(zip_path, "rb");
    if (!in || fseek(in, 0L, SEEK_END) != 0 || (size = ftell(in)) < 22L) goto fail;
    tail_size = (size_t)(size < 65557L ? size : 65557L);
    start = size - (long)tail_size;
    tail = (unsigned char *)malloc(tail_size);
    if (!tail || fseek(in, start, SEEK_SET) != 0 ||
        fread(tail, 1U, tail_size, in) != tail_size) goto fail;
    for (long j = (long)tail_size - 22L; j >= 0L; --j) {
        if (zr_u32le(tail + j) == 0x06054b50U) {
            eocd = start + j;
            count = zr_u16le(tail + j + 10);
            cd_size = zr_u32le(tail + j + 12);
            cd_offset = zr_u32le(tail + j + 16);
            break;
        }
    }
    free(tail); tail = NULL;
    if (eocd < 0L || cd_offset + cd_size > (uint32_t)size) goto fail;
    pos = cd_offset;
    for (i = 0U; i < count && pos + 46U <= cd_offset + cd_size; ++i) {
        unsigned char h[46], local[30];
        char name[512];
        uint16_t method, name_len, extra_len, comment_len, local_name, local_extra;
        uint32_t packed, unpacked, local_offset, data_offset;
        if (fseek(in, (long)pos, SEEK_SET) != 0 || fread(h,1U,sizeof(h),in) != sizeof(h) ||
            zr_u32le(h) != 0x02014b50U) break;
        method=zr_u16le(h+10); packed=zr_u32le(h+20); unpacked=zr_u32le(h+24);
        name_len=zr_u16le(h+28); extra_len=zr_u16le(h+30); comment_len=zr_u16le(h+32);
        local_offset=zr_u32le(h+42); pos += 46U+name_len+extra_len+comment_len;
        if (!name_len || name_len >= sizeof(name) || fread(name,1U,name_len,in) != name_len) break;
        name[name_len]='\0';
        if (name[name_len-1U]=='/' || !str_iends_with(name,suffix)) continue;
        if (fseek(in,(long)local_offset,SEEK_SET)!=0 || fread(local,1U,sizeof(local),in)!=sizeof(local) ||
            zr_u32le(local)!=0x04034b50U) goto fail;
        local_name=zr_u16le(local+26); local_extra=zr_u16le(local+28);
        data_offset=local_offset+30U+local_name+local_extra;
        if (fseek(in,(long)data_offset,SEEK_SET)!=0 || !(out=fopen(out_path,"wb"))) goto fail;
        if (method == 0U) { unsigned char b[32768]; uint32_t left=unpacked; while(left){size_t n=left>sizeof(b)?sizeof(b):left;if(fread(b,1U,n,in)!=n||fwrite(b,1U,n,out)!=n)goto fail;left-=(uint32_t)n;} }
#ifdef FIRESTAFF_HAS_ZLIB
        else if (method == 8U) { unsigned char ib[32768],ob[32768]; uint32_t left=packed,done=0U; z_stream z; int rc=Z_OK; memset(&z,0,sizeof(z)); if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)goto fail; while(rc!=Z_STREAM_END){if(!z.avail_in&&left){size_t n=left>sizeof(ib)?sizeof(ib):left;if(fread(ib,1U,n,in)!=n){inflateEnd(&z);goto fail;}left-=(uint32_t)n;z.next_in=ib;z.avail_in=(uInt)n;}z.next_out=ob;z.avail_out=sizeof(ob);rc=inflate(&z,Z_NO_FLUSH);if(rc!=Z_OK&&rc!=Z_STREAM_END){inflateEnd(&z);goto fail;} {size_t n=sizeof(ob)-z.avail_out;if(n&&fwrite(ob,1U,n,out)!=n){inflateEnd(&z);goto fail;}done+=(uint32_t)n;} } inflateEnd(&z); if(done!=unpacked)goto fail; }
#endif
        else goto fail;
        if (fclose(out)!=0) { out=NULL; goto fail; } fclose(in); return 0;
    }
fail:
    free(tail); if (out) { fclose(out); remove(out_path); } if (in) fclose(in); return -1;
}
