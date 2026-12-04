#include "dm1_amiga_flat_adf_zip.h"

#include <string.h>

enum {
    DM1_AMIGA_ADF_MAX_BYTES = 4 * 1024 * 1024,
    DM1_AMIGA_ZIP_MAX_BYTES = 16 * 1024 * 1024
};

static uint16_t zip_u16le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t zip_u32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int ascii_ends_adf(const char *name, size_t length) {
    static const char suffix[] = ".adf";
    size_t i;
    if (length < sizeof(suffix) - 1U) return 0;
    for (i = 0U; i < sizeof(suffix) - 1U; ++i) {
        unsigned char c = (unsigned char)name[length - sizeof(suffix) + 1U + i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        if (c != (unsigned char)suffix[i]) return 0;
    }
    return 1;
}

static int zip_extra_is_supported(const uint8_t *extra, size_t extra_size) {
    size_t offset = 0U;
    while (offset < extra_size) {
        uint16_t tag, length;
        if (extra_size - offset < 4U) return 0;
        tag = zip_u16le(extra + offset);
        length = zip_u16le(extra + offset + 2U);
        offset += 4U;
        if ((size_t)length > extra_size - offset || tag == 0x0001U) return 0;
        offset += length;
    }
    return 1;
}

static int zip_find_eocd(const uint8_t *zip, size_t zip_size, size_t *out_eocd) {
    size_t start, pos;
    if (!zip || !out_eocd || zip_size < 22U) return 0;
    start = zip_size > 65557U ? zip_size - 65557U : 0U;
    for (pos = zip_size - 22U;; --pos) {
        if (zip_u32le(zip + pos) == 0x06054b50U) {
            uint16_t comment_size = zip_u16le(zip + pos + 20U);
            /* The subsequent shared ZIP disk reader selects the last EOCD
             * signature in this same search window. Do not skip a malformed
             * trailing signature and validate a different directory: that
             * would leave the selected member's size/identity unbound to the
             * directory actually used for decompression. */
            if ((size_t)comment_size == zip_size - pos - 22U) {
                *out_eocd = pos;
                return 1;
            }
            return 0;
        }
        if (pos == start) break;
    }
    return 0;
}

int dm1_amiga_flat_adf_zip_find_single_member(
    const uint8_t *zip, size_t zip_size,
    char *out_name, size_t out_name_size, size_t *out_size) {
    size_t eocd, cd_offset, cd_size, cd_end, pos;
    uint16_t disk, cd_disk, disk_entries, total_entries, index;
    size_t selected_size = 0U;
    uint32_t selected_comp_size = 0U, selected_uncomp_size = 0U;
    uint32_t selected_local_offset = 0U;
    uint16_t selected_flags = 0U, selected_method = 0U;
    unsigned int adf_count = 0U;
    char selected[512] = "";

    if (out_name && out_name_size) out_name[0] = '\0';
    if (out_size) *out_size = 0U;
    if (!zip || !out_name || out_name_size == 0U || !out_size ||
        zip_size < 22U || zip_size > DM1_AMIGA_ZIP_MAX_BYTES ||
        !zip_find_eocd(zip, zip_size, &eocd)) return 0;

    disk = zip_u16le(zip + eocd + 4U);
    cd_disk = zip_u16le(zip + eocd + 6U);
    disk_entries = zip_u16le(zip + eocd + 8U);
    total_entries = zip_u16le(zip + eocd + 10U);
    cd_size = zip_u32le(zip + eocd + 12U);
    cd_offset = zip_u32le(zip + eocd + 16U);
    if (disk != 0U || cd_disk != 0U || disk_entries != total_entries ||
        disk_entries == 0xffffU || cd_size == 0xffffffffU ||
        cd_offset == 0xffffffffU || cd_offset > eocd ||
        cd_size > eocd - cd_offset) return 0;
    cd_end = cd_offset + cd_size;
    pos = cd_offset;
    for (index = 0U; index < total_entries; ++index) {
        const uint8_t *header;
        uint16_t name_size, extra_size, comment_size;
        uint32_t compressed_size, uncompressed_size, local_offset;
        uint16_t flags, method, start_disk;
        size_t remaining, entry_size;
        char name[512];
        if (pos > cd_end || cd_end - pos < 46U) return 0;
        header = zip + pos;
        if (zip_u32le(header) != 0x02014b50U) return 0;
        flags = zip_u16le(header + 8U);
        method = zip_u16le(header + 10U);
        compressed_size = zip_u32le(header + 20U);
        uncompressed_size = zip_u32le(header + 24U);
        name_size = zip_u16le(header + 28U);
        extra_size = zip_u16le(header + 30U);
        comment_size = zip_u16le(header + 32U);
        start_disk = zip_u16le(header + 34U);
        local_offset = zip_u32le(header + 42U);
        remaining = cd_end - pos - 46U;
        if (name_size == 0U || name_size >= sizeof(name) ||
            (size_t)name_size + extra_size + comment_size > remaining ||
            memchr(header + 46U, '\0', name_size) != NULL ||
            !zip_extra_is_supported(header + 46U + name_size, extra_size)) return 0;
        memcpy(name, header + 46U, name_size);
        name[name_size] = '\0';
        entry_size = 46U + (size_t)name_size + extra_size + comment_size;
        pos += entry_size;
        if (name[name_size - 1U] == '/' || !ascii_ends_adf(name, name_size)) continue;

        if (++adf_count > 1U || compressed_size == 0xffffffffU ||
            uncompressed_size == 0xffffffffU || local_offset == 0xffffffffU ||
            start_disk != 0U || uncompressed_size == 0U ||
            uncompressed_size > DM1_AMIGA_ADF_MAX_BYTES ||
            (method != 0U && method != 8U) ||
            (method == 0U && compressed_size != uncompressed_size) ||
            compressed_size == 0U ||
            (flags & (uint16_t)~(0x0808U | (method == 8U ? 0x0006U : 0U))) != 0U ||
            strstr(name, "::") != NULL ||
            strlen(name) >= out_name_size) return 0;
        selected_size = name_size;
        selected_comp_size = compressed_size;
        selected_uncomp_size = uncompressed_size;
        selected_local_offset = local_offset;
        selected_flags = flags;
        selected_method = method;
        memcpy(selected, name, (size_t)name_size + 1U);
    }
    if (pos != cd_end || adf_count != 1U) return 0;

    /* Bind the central-directory identity to its local record and ensure the
     * compressed member lies entirely before the central directory. */
    if ((size_t)selected_local_offset > cd_offset ||
        cd_offset - (size_t)selected_local_offset < 30U) return 0;
    {
        const uint8_t *local = zip + selected_local_offset;
        uint16_t local_name_size, local_extra_size, local_flags, local_method;
        uint32_t local_comp_size, local_uncomp_size;
        size_t data_offset, name_end;
        if (zip_u32le(local) != 0x04034b50U) return 0;
        local_flags = zip_u16le(local + 6U);
        local_method = zip_u16le(local + 8U);
        local_comp_size = zip_u32le(local + 18U);
        local_uncomp_size = zip_u32le(local + 22U);
        local_name_size = zip_u16le(local + 26U);
        local_extra_size = zip_u16le(local + 28U);
        name_end = (size_t)selected_local_offset + 30U + local_name_size;
        data_offset = name_end + local_extra_size;
        if (name_end < (size_t)selected_local_offset || data_offset < name_end ||
            data_offset > cd_offset ||
            local_name_size != selected_size ||
            memcmp(local + 30U, selected, selected_size) != 0 ||
            !zip_extra_is_supported(local + 30U + local_name_size,
                                    local_extra_size) ||
            local_method != selected_method || local_flags != selected_flags ||
            local_comp_size == 0xffffffffU || local_uncomp_size == 0xffffffffU ||
            (!(local_flags & 0x0008U) &&
             (local_comp_size != selected_comp_size ||
              local_uncomp_size != selected_uncomp_size)) ||
            selected_comp_size > cd_offset - data_offset) return 0;
    }
    memcpy(out_name, selected, selected_size + 1U);
    *out_size = selected_uncomp_size;
    return 1;
}
