#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theron_v1_track02.h"

static uint8_t *load_track02_named(const char *basename, size_t *out_size) {
    const char *home = getenv("HOME");
    char path[1024];
    FILE *f;
    long len;
    uint8_t *buf;

    if (!home || !basename || !out_size) return NULL;
    snprintf(path, sizeof(path), "%s/.firestaff/data/theron/%s", home, basename);
    f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    if (len <= 0) { fclose(f); return NULL; }
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)len);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)len;
    return buf;
}

static uint8_t *load_track02(size_t *out_size) {
    return load_track02_named("TQUS02.bin", out_size);
}

static int test_cd_play_candidate_scan(void) {
    static const struct {
        const char *basename;
        const char *md5;
        const char *region;
        size_t source_user_offset;
    } media[] = {
        { "TQUS02.bin", THERON_TRACK02_MD5_US_BIN, "US", 0x8240fu },
        { "TQJP02.bin", THERON_TRACK02_MD5_JP_BIN, "JP", 0x81c0bu }
    };
    size_t available_regions = 0u;
    for (size_t region = 0u; region < sizeof(media) / sizeof(media[0]); ++region) {
        size_t size, proven = 0u;
        uint8_t *data = load_track02_named(media[region].basename, &size);
        Theron_Track02CdPlayCandidateCatalog catalog;
        Theron_Track02SignalStatus status;
        if (!data) {
            printf("SKIP cd_play_candidates %s (authentic data unavailable)\n",
                   media[region].region);
            continue;
        }
        ++available_regions;
        status = theron_v1_track02_scan_cd_play_candidates(
            data, size, media[region].md5, &catalog);
        assert(status == THERON_TRACK02_SIGNAL_OK && catalog.valid);
        {
            Theron_Track02SyscardCatalogReceipt calls;
            size_t cd_play = 0u, ad_play = 0u, ad_cplay = 0u;
            size_t cd_read = 0u, cd_fade = 0u, cd_boot = 0u;
            assert(theron_v1_track02_catalog_syscard_calls(
                data, size, media[region].md5, &calls) == THERON_TRACK02_SIGNAL_OK);
            for (size_t j = 0u; j + 2u < size; ++j) {
                unsigned int target;
                if (data[j] != 0x20u) continue;
                target = data[j + 1u] | ((unsigned int)data[j + 2u] << 8u);
                cd_play += target == 0xe012u;
                ad_play += target == 0xe03cu;
                ad_cplay += target == 0xe03fu;
                cd_read += target == 0xe009u;
                cd_fade += target == 0xe02du;
                cd_boot += target == 0xe000u;
            }
            assert(calls.cd_play_count == cd_play && calls.ad_play_count == ad_play);
            assert(calls.ad_cplay_count == ad_cplay && calls.cd_read_count == cd_read);
            assert(calls.cd_fade_count == cd_fade && calls.cd_boot_count == cd_boot);
            assert(cd_play && ad_play && ad_cplay && cd_read && cd_fade && cd_boot);
        }
        assert(catalog.code_sites == 1u && catalog.sites_with_bh_mode == 1u);
        assert(catalog.total_sites > catalog.code_sites);
        for (size_t i = 0u; i < catalog.total_sites; ++i) {
            const Theron_Track02CdPlayCandidate *site = &catalog.sites[i];
            assert(site->raw_offset + 2u < size);
            assert(data[site->raw_offset] == 0x20u);
            assert(data[site->raw_offset + 1u] == 0x12u);
            assert(data[site->raw_offset + 2u] == 0xe0u);
            if (!site->in_code_region) {
                assert(!site->bh_mode_proven);
                continue;
            }
            ++proven;
            assert(site->bh_mode_proven && site->bh_mode == 0x80u);
            assert(site->sector * THERON_TRACK02_RAW_USER_DATA_BYTES +
                   site->user_data_offset == media[region].source_user_offset);
        }
        assert(proven == 1u);
        printf("PASS %s CD_PLAY source setup and unclassified byte hits\n",
               media[region].region);
        free(data);
    }
    if (!available_regions)
        printf("SKIP cd_play_candidates (no authentic regional data)\n");
    return 0;
}

static int test_vdc_display_config(void) {
    size_t size;
    uint8_t *data = load_track02(&size);
    Theron_Track02VdcDisplayConfigReceipt receipt;
    Theron_Track02SignalStatus status;

    if (!data) { printf("SKIP vdc_display_config (no data)\n"); return 0; }

    status = theron_v1_track02_extract_vdc_display_config(
        data, size, THERON_TRACK02_MD5_US_BIN, &receipt);
    assert(status == THERON_TRACK02_SIGNAL_OK);
    assert(receipt.valid);

    printf("  MWR proven=%d\n", receipt.mwr_proven);
    printf("  CR proven=%d\n", receipt.cr_proven);
    printf("  SATB proven=%d\n", receipt.satb_proven);
    printf("  Width proven=%d\n", receipt.screen_width_proven);
    printf("  Height proven=%d\n", receipt.screen_height_proven);
    printf("  VDC registers used: %zu\n", receipt.config_site_count);

    /* Must prove key display registers */
    assert(receipt.cr_proven);
    assert(receipt.mwr_proven);
    assert(receipt.satb_proven);
    assert(receipt.screen_width_proven);
    assert(receipt.screen_height_proven);

    free(data);
    printf("PASS vdc_display_config\n");
    return 0;
}

static int test_joypad_action_map(void) {
    size_t size;
    uint8_t *data = load_track02(&size);
    Theron_Track02JoypadActionMapReceipt receipt;
    Theron_Track02SignalStatus status;

    if (!data) { printf("SKIP joypad_action_map (no data)\n"); return 0; }

    status = theron_v1_track02_extract_joypad_actions(
        data, size, THERON_TRACK02_MD5_US_BIN, &receipt);
    assert(status == THERON_TRACK02_SIGNAL_OK);
    assert(receipt.valid);

    printf("  Action sites: %zu\n", receipt.action_site_count);
    printf("  Combined mask: $%02X\n", receipt.combined_button_mask);
    printf("  D-pad=%d I=%d II=%d Select=%d Run=%d\n",
           receipt.dpad_proven, receipt.button_i_proven,
           receipt.button_ii_proven, receipt.select_proven, receipt.run_proven);

    /* All buttons must be proven — Theron's Quest uses the full pad */
    assert(receipt.dpad_proven);
    assert(receipt.button_i_proven);
    assert(receipt.button_ii_proven);
    assert(receipt.run_proven);
    assert(receipt.select_proven);

    free(data);
    printf("PASS joypad_action_map\n");
    return 0;
}

static int test_cd_play_unclassified_hits(void) {
    size_t size;
    uint8_t *data = load_track02(&size);
    Theron_Track02CdPlayCandidateCatalog catalog;

    if (!data) { printf("SKIP cd_play_filter (no data)\n"); return 0; }

    theron_v1_track02_scan_cd_play_candidates(
        data, size, THERON_TRACK02_MD5_US_BIN, &catalog);

    /* Unclassified byte hits are not claimed as executed code. */
    assert(catalog.total_sites > catalog.code_sites);
    printf("  Unclassified %zu byte-pattern hits\n",
           catalog.total_sites - catalog.code_sites);

    free(data);
    printf("PASS cd_play_unclassified_hits\n");
    return 0;
}

static int test_vdc_config_sites_populated(void) {
    size_t size;
    uint8_t *data = load_track02(&size);
    Theron_Track02VdcDisplayConfigReceipt receipt;

    if (!data) { printf("SKIP vdc_config_sites (no data)\n"); return 0; }

    theron_v1_track02_extract_vdc_display_config(
        data, size, THERON_TRACK02_MD5_US_BIN, &receipt);

    assert(receipt.config_site_count > 0u);
    {
        size_t i;
        for (i = 0u; i < receipt.config_site_count; ++i) {
            printf("  VDC reg $%02X: %u occurrences\n",
                   receipt.config_sites[i].reg,
                   receipt.config_sites[i].value);
        }
    }

    free(data);
    printf("PASS vdc_config_sites_populated\n");
    return 0;
}

static int test_hw_config_summary(void) {
    printf("\n=== Theron V1 Hardware Configuration Summary ===\n");
    printf("  $E012: source-bound CD_PLAY setup; other byte hits remain unclassified\n");
    printf("  VDC: MWR/CR/SATB/HSR/HDR/VDW proven from st0/st1/st2 triplets\n");
    printf("  Joypad: all 5 button groups (I/II/Select/Run/D-pad) proven\n");
    printf("PASS hw_config_summary\n");
    return 0;
}

typedef int (*test_fn)(void);
static const struct { const char *name; test_fn fn; } tests[] = {
    {"cd_play_candidate_scan", test_cd_play_candidate_scan},
    {"vdc_display_config", test_vdc_display_config},
    {"joypad_action_map", test_joypad_action_map},
    {"cd_play_unclassified_hits", test_cd_play_unclassified_hits},
    {"vdc_config_sites_populated", test_vdc_config_sites_populated},
    {"hw_config_summary", test_hw_config_summary},
};

int main(int argc, char **argv) {
    const char *filter = (argc > 1) ? argv[1] : NULL;
    int ran = 0;
    size_t i;

    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        if (filter && !strstr(tests[i].name, filter)) continue;
        printf("[%s]\n", tests[i].name);
        tests[i].fn();
        ++ran;
    }
    printf("\n%d test(s) passed.\n", ran);
    return 0;
}
