#include "src/shared/dm1_amiga_flat_adf_zip.h"

#include <stdio.h>
#include <string.h>

enum { ZIP_TEST_CAPACITY = 1024, ZIP_TEST_LOCAL_BASE = 30 };

typedef struct ZipLayout {
    size_t central;
    size_t second_central;
    size_t eocd;
} ZipLayout;

static void put16(unsigned char *p, unsigned value) {
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
}

static void put32(unsigned char *p, unsigned value) {
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
    p[2] = (unsigned char)(value >> 16);
    p[3] = (unsigned char)(value >> 24);
}

static size_t append_entry(unsigned char *zip, size_t offset, const char *name,
                           unsigned flags, unsigned method,
                           unsigned compressed, unsigned uncompressed) {
    static const unsigned char payload[] = {0x44, 0x4d};
    const size_t name_size = strlen(name);
    put32(zip + offset, 0x04034b50U);
    put16(zip + offset + 4U, 20U);
    put16(zip + offset + 6U, flags);
    put16(zip + offset + 8U, method);
    put32(zip + offset + 14U, 0U);
    put32(zip + offset + 18U, compressed);
    put32(zip + offset + 22U, uncompressed);
    put16(zip + offset + 26U, (unsigned)name_size);
    put16(zip + offset + 28U, 0U);
    memcpy(zip + offset + ZIP_TEST_LOCAL_BASE, name, name_size);
    memcpy(zip + offset + ZIP_TEST_LOCAL_BASE + name_size, payload, sizeof(payload));
    return offset + ZIP_TEST_LOCAL_BASE + name_size + sizeof(payload);
}

static size_t append_central(unsigned char *zip, size_t offset, const char *name,
                             unsigned flags, unsigned method,
                             unsigned compressed, unsigned uncompressed,
                             unsigned local_offset, unsigned start_disk) {
    const size_t name_size = strlen(name);
    put32(zip + offset, 0x02014b50U);
    put16(zip + offset + 4U, 20U);
    put16(zip + offset + 6U, 20U);
    put16(zip + offset + 8U, flags);
    put16(zip + offset + 10U, method);
    put32(zip + offset + 16U, 0U);
    put32(zip + offset + 20U, compressed);
    put32(zip + offset + 24U, uncompressed);
    put16(zip + offset + 28U, (unsigned)name_size);
    put16(zip + offset + 30U, 0U);
    put16(zip + offset + 32U, 0U);
    put16(zip + offset + 34U, start_disk);
    put32(zip + offset + 42U, local_offset);
    memcpy(zip + offset + 46U, name, name_size);
    return offset + 46U + name_size;
}

static size_t make_zip(unsigned char *zip, size_t capacity, unsigned entries,
                       unsigned flags, unsigned method, unsigned compressed,
                       unsigned uncompressed, ZipLayout *layout) {
    size_t offset = 0U, central_end, i;
    const char *names[2] = {"Disk.ADF", "second.adf"};
    if (!zip || capacity < ZIP_TEST_CAPACITY || entries > 2U || !layout) return 0U;
    memset(zip, 0, capacity);
    memset(layout, 0, sizeof(*layout));
    for (i = 0U; i < entries; ++i) {
        unsigned local_compressed = compressed;
        unsigned local_uncompressed = uncompressed;
        if (flags & 0x0008U) local_compressed = local_uncompressed = 0U;
        if (i == 0U) layout->central = 0U;
        offset = append_entry(zip, offset, names[i], flags, method,
                              local_compressed, local_uncompressed);
        if (i == 0U) layout->second_central = offset;
    }
    central_end = offset;
    for (i = 0U; i < entries; ++i) {
        const size_t central_offset = offset;
        if (i == 0U) layout->central = central_offset;
        else layout->second_central = central_offset;
        offset = append_central(zip, offset, names[i], flags, method,
                                compressed, uncompressed,
                                i == 0U ? 0U : (unsigned)(ZIP_TEST_LOCAL_BASE + 8U + 2U),
                                0U);
    }
    layout->eocd = offset;
    put32(zip + offset, 0x06054b50U);
    put16(zip + offset + 4U, 0U);
    put16(zip + offset + 6U, 0U);
    put16(zip + offset + 8U, entries);
    put16(zip + offset + 10U, entries);
    put32(zip + offset + 12U, (unsigned)(offset - central_end));
    put32(zip + offset + 16U, (unsigned)central_end);
    put16(zip + offset + 20U, 0U);
    return offset + 22U;
}

static int parse(unsigned char *zip, size_t zip_size, char *out_name,
                 size_t out_name_size, size_t *out_size) {
    return dm1_amiga_flat_adf_zip_find_single_member(
        zip, zip_size, out_name, out_name_size, out_size);
}

#define CHECK(condition, label) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s\n", label); \
        return 1; \
    } \
} while (0)

int main(void) {
    unsigned char zip[ZIP_TEST_CAPACITY];
    ZipLayout layout;
    char name[64];
    size_t size, zip_size;

    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 0U, 2U, 2U, &layout);
    CHECK(zip_size && parse(zip, zip_size, name, sizeof(name), &size) == 1,
          "one stored ADF accepted");
    CHECK(strcmp(name, "Disk.ADF") == 0 && size == 2U,
          "case-insensitive extension and exact uncompressed size");

    /* A normal EOCD comment must remain supported. A later signature inside
     * that comment would be selected instead by the shared ZIP disk reader;
     * reject it even when the real EOCD and its directory remain valid. */
    put16(zip + layout.eocd + 20U, 48U);
    memset(zip + zip_size, 'x', 48U);
    zip_size += 48U;
    CHECK(parse(zip, zip_size, name, sizeof(name), &size) == 1,
          "ordinary EOCD comment accepted");
    put32(zip + layout.eocd + 26U, 0x06054b50U);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "false trailing EOCD in valid comment rejected");
    CHECK(name[0] == '\0' && size == 0U,
          "ambiguous EOCD failure clears outputs");

    zip_size = make_zip(zip, sizeof(zip), 1U, 0x000eU, 8U, 2U, 2U, &layout);
    CHECK(zip_size && parse(zip, zip_size, name, sizeof(name), &size) == 1,
          "deflate with supported options and data descriptor accepted");

    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 0U, 2U, 2U, &layout);
    put32(zip + layout.central + 20U, 0xffffffffU);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "ZIP64 compressed-size sentinel rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 0U, 2U, 2U, &layout);
    put32(zip + layout.central + 24U, 0xffffffffU);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "ZIP64 uncompressed-size sentinel rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 0U, 2U, 2U, &layout);
    put32(zip + layout.central + 42U, 0xffffffffU);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "ZIP64 local-offset sentinel rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 0U, 2U, 2U, &layout);
    put16(zip + layout.central + 34U, 1U);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "nonzero start disk rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0x0001U, 0U, 2U, 2U, &layout);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size), "encrypted ADF rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0x0020U, 0U, 2U, 2U, &layout);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "unsupported general-purpose flag rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 99U, 2U, 2U, &layout);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "unsupported compression method rejected");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 8U, 2U,
                        4U * 1024U * 1024U + 1U, &layout);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "oversized ADF member rejected");
    zip_size = make_zip(zip, sizeof(zip), 2U, 0U, 0U, 2U, 2U, &layout);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "multiple ADF members are ambiguous");
    zip_size = make_zip(zip, sizeof(zip), 1U, 0U, 0U, 2U, 2U, &layout);
    put32(zip + layout.eocd + 12U, 0xffffffffU);
    CHECK(!parse(zip, zip_size, name, sizeof(name), &size),
          "ZIP64 EOCD central-directory sentinel rejected");

    puts("PASS bounded unambiguous flat ADF ZIP admission parser");
    return 0;
}
