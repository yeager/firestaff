/* Real-data regression for A31M APPB.FTL's source-owned language picker. */
#include "asset_find_by_hash.h"
#include "csb_v1_amiga_titl_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CI hosts may lack the original archive. A present archive with a bad
 * member or digest still fails the test. */
static int fixture_container_present(const char *path)
{
    const char *separator;
    char *container;
    FILE *file;
    size_t length;
    if (!path || !*path) return 0;
    separator = strstr(path, "::");
    length = separator ? (size_t)(separator - path) : strlen(path);
    container = malloc(length + 1u);
    if (!container) return 1;
    memcpy(container, path, length);
    container[length] = 0;
    file = fopen(container, "rb");
    free(container);
    if (!file) return 0;
    fclose(file);
    return 1;
}

static int load_file(const char *path, uint8_t **bytes, size_t *size)
{
    if (!bytes || !size) return 0;
    *bytes = NULL;
    *size = 0u;
    /* Supports the original ZIP→ADF member directly; no staging copy is
     * acceptable for this real-media language-selection receipt. */
    return asset_read_virtual_path_alloc(path, bytes, size) &&
           *bytes != NULL && *size > 0u;
}

static int verify_choice_blits(const uint8_t *bytes, size_t size, int a35m)
{
    static const unsigned int zones[2][3][4] = {
        {{68u,79u,62u,44u}, {68u,28u,62u,44u}, {68u,130u,62u,44u}},
        {{122u,62u,32u,23u}, {138u,136u,32u,23u}, {194u,91u,32u,23u}}
    };
    uint8_t original[320u * 200u], page[320u * 200u];
    unsigned int language;
    if (!(a35m ? csb_v1_amiga_a35m_appb_decode_language_selection(
                      bytes, size, original, sizeof(original), NULL)
                : csb_v1_amiga_appb_decode_language_selection(
                      bytes, size, original, sizeof(original), NULL))) return 0;
    for (language = 0u; language < 3u; ++language) {
        const unsigned int *zone = zones[a35m][language];
        unsigned int changed = 0u, x, y;
        memcpy(page, original, sizeof(page));
        if (!csb_v1_amiga_appb_blit_language_choice(bytes, size, a35m,
                language, page, sizeof(page))) return 0;
        for (y = 0u; y < 200u; ++y) for (x = 0u; x < 320u; ++x) {
            size_t at = y * 320u + x;
            if (page[at] == original[at]) continue;
            if (x < zone[0] || x >= zone[0] + zone[2] ||
                y < zone[1] || y >= zone[1] + zone[3]) return 0;
            ++changed;
        }
        if (!changed) return 0;
    }
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_AMIGA_APPB");
    const char *a35m_path = getenv("FIRESTAFF_CSB_AMIGA35M_APPB");
    CSB_V1_AmigaAppbSelectionReceipt receipt;
    uint8_t *bytes = NULL;
    uint8_t *pixels = NULL;
    size_t size = 0u;
    char md5[33];
    size_t pixel;
    uint64_t hash = UINT64_C(1469598103934665603);

    if (!fixture_container_present(path)) return 77;
    if (!asset_file_md5_hex(path, md5) ||
        strcmp(md5, "35987d3f0278c6036fcc24786d4a75d7") != 0 ||
        !load_file(path, &bytes, &size)) {
        fputs("FAIL: APPB fixture is not original A31M media\n", stderr);
        return 1;
    }
    if (!verify_choice_blits(bytes, size, 0)) {
        fputs("FAIL: A31M APPB choice blit\n", stderr);
        free(bytes);
        return 1;
    }
    pixels = malloc(320u * 200u);
    if (!pixels || !csb_v1_amiga_appb_decode_language_selection(
            bytes, size, pixels, 320u * 200u, &receipt)) {
        fputs("FAIL: cannot decode original A31M APPB selection\n", stderr);
        free(pixels);
        free(bytes);
        return 1;
    }
    for (pixel = 0u; pixel < 320u * 200u; ++pixel) {
        hash ^= pixels[pixel];
        hash *= UINT64_C(1099511628211);
    }
    if (receipt.width != 320u || receipt.height != 200u ||
        receipt.rgb4[1][2] != 5u || receipt.rgb4[8][0] != 15u ||
        hash != UINT64_C(0x85fd37b1e68676b9)) {
        fputs("FAIL: APPB selection receipt is incomplete\n", stderr);
        free(pixels);
        free(bytes);
        return 1;
    }
    printf("ok: original A31M APPB selection hash %016llx\n",
           (unsigned long long)hash);
    free(pixels);
    free(bytes);
    if (!a35m_path || !*a35m_path) return 0;
    if (!asset_file_md5_hex(a35m_path, md5) ||
        strcmp(md5, "1533410beaeea4fa614ae0f0142e0861") != 0 ||
        !load_file(a35m_path, &bytes, &size)) {
        fputs("FAIL: APPB fixture is not original A35M media\n", stderr);
        return 1;
    }
    if (!verify_choice_blits(bytes, size, 1)) {
        fputs("FAIL: A35M APPB choice blit\n", stderr);
        free(bytes);
        return 1;
    }
    pixels = malloc(320u * 200u);
    if (!pixels || !csb_v1_amiga_a35m_appb_decode_language_selection(
            bytes, size, pixels, 320u * 200u, &receipt)) {
        fputs("FAIL: cannot decode original A35M APPB selection\n", stderr);
        free(pixels);
        free(bytes);
        return 1;
    }
    hash = UINT64_C(1469598103934665603);
    for (pixel = 0u; pixel < 320u * 200u; ++pixel) {
        hash ^= pixels[pixel];
        hash *= UINT64_C(1099511628211);
    }
    if (receipt.width != 320u || receipt.height != 200u ||
        receipt.rgb4[0][0] != 7u || receipt.rgb4[0][1] != 1u ||
        receipt.rgb4[0][2] != 7u ||
        hash != UINT64_C(0xa27f52d5731b435c)) {
        fputs("FAIL: A35M APPB selection receipt is incomplete\n", stderr);
        free(pixels);
        free(bytes);
        return 1;
    }
    printf("ok: original A35M APPB selection hash %016llx\n",
           (unsigned long long)hash);
    free(pixels);
    free(bytes);
    return 0;
}
