/* Real CD/ADPCM transfer from the original stage-3 caller. The CPU entry
 * and IRQ mask are constructed for isolation; the media, firmware, bus,
 * DMA and elapsed device clocks are real. Full IRQ arbitration is covered
 * by the native frontend tests. */
#include "theron_v1_native_power_on.h"
#include "theron_v1_syscard_ad_trans.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_cd_toc.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track19_inventory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *load(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long s = ftell(f);
    assert(s > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *v = malloc(s);
    assert(v);
    assert(fread(v, 1, s, f) == (size_t)s && !fclose(f));
    *n = s;
    return v;
}
static bool rd(void *ctx, uint32_t a, uint8_t *v) {
    (void)ctx;
    if (a < 0x1fe000 || a > 0x1fffff)
        return false;
    *v = 0;
    return true;
}
static bool wr(void *ctx, uint32_t a, uint8_t v) {
    (void)ctx;
    (void)v;
    return a >= 0x1fe000 && a <= 0x1fffff;
}
static bool scan(void *ctx, TheronV1HostScanEvent e, unsigned l, int f) {
    (void)ctx;
    (void)e;
    (void)l;
    (void)f;
    return true;
}
int main(int argc, char **argv) {
    if (argc != 6)
        return 2;
    const char *rom_path = getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (!rom_path || !*rom_path) {
        puts("SKIP: private System Card 3 firmware not configured");
        return 77;
    }
    bool jp = !strcmp(argv[2], THERON_TRACK02_MD5_JP_BIN);
    size_t n2, n19, nrom;
    uint8_t *t2 = load(argv[1], &n2), *t19 = load(argv[3], &n19), *rom = load(rom_path, &nrom);
    assert(nrom == 262656 &&
           theron_v1_track02_raw_bytes_match_md5(rom, nrom, "ff1a674273fe3540ccef576376407d1d"));
    assert(theron_v1_track02_raw_bytes_match_md5(t2, n2, argv[2]));
    assert(jp || !strcmp(argv[2], THERON_TRACK02_MD5_US_BIN));
    TheronV1CdMedia *m = theron_v1_cd_media_open(t2, n2, argv[2]);
    TheronV1CdMedia *m19 = theron_v1_cd_media_open_track19(t19, n19, argv[4]);
    assert(m && m19);
    TheronV1CdToc toc = {0};
    FILE *f = fopen(argv[5], "r");
    assert(f);
    assert(fscanf(f, "%u %u", &toc.count, &toc.leadout) == 2 && toc.count <= 99);
    for (unsigned i = 0; i < toc.count; i++) {
        unsigned n, c, l;
        assert(fscanf(f, "%u %u %u", &n, &c, &l) == 3);
        toc.tracks[i] = (TheronV1CdTocTrack){n, c, l};
    }
    fclose(f);
    TheronV1CdDrive drive = {0};
    assert(theron_v1_cd_drive_bind_disc(&drive, m, m19, &toc));
    uint8_t *ram = calloc(1, 8192), *cd = calloc(1, 262144), backup[2048] = {0};
    Theron_V1_VdcDevice *vdc = calloc(1, sizeof *vdc);
    TheronV1NativePowerOn *p = calloc(1, sizeof *p);
    assert(ram && cd && vdc && p);
    TheronV1VdcDisplayClock display = {0};
    TheronV1VcePalettePorts vce = {0};
    TheronV1AdpcmSchedule audio = {0};
    uint8_t control = 0;
    theron_v1_vdc_device_init(vdc);
    theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display, vdc));
    assert(theron_v1_adpcm_schedule_init(&audio, 44100));
    TheronV1SceneColdBusStorage storage = {ram,       8192,   cd, 262144, backup, sizeof backup,
                                           rom + 512, 262144, rd, wr,     NULL};
    assert(theron_v1_native_power_on_bind(p, &storage, &drive, &display, &vce, &control, &audio,
                                          scan, NULL));
    const uint8_t mpr[] = {0xff, 0xf8, 0x80, 0x81, 0x69, 0x6a, 0x6b, 0};
    memcpy(p->bus.mpr, mpr, 8);
    size_t sec = ((jp ? 224u : 225u) + 2u) * 2352u + 16u;
    memcpy(ram + 0x1800, t2 + sec, 2048);
    for (unsigned i = 0; i < 3; i++)
        ram[0x274 + i] = (uint8_t)(toc.tracks[1].start_lba >> (16 - 8 * i));
    /* Constructed caller entry; source and BIOS are authenticated above.
     * Mask IRQ in this isolated service test. The full bridge owns arbitration. */
    TheronV1ColdCpu c = {.pc = 0x3821, .sp = 0xfd, .p = 4, .a = 0, .x = 3, .y = 0};
    unsigned steps = 0, n = 0;
    bool returned = false;
    /* Check that the actual source and return frame are guarded at E033. */
    TheronV1ColdCpu entry = {.pc = 0xe033, .sp = 0xfb, .p = 4, .a = 0x10, .x = 3, .y = 0};
    ram[0x1fc] = 0x3b;
    ram[0x1fd] = 0x38;
    TheronV1ColdCpu unchanged = entry;
    ram[0x1fc] ^= 1;
    assert(theron_v1_syscard_ad_trans_step(&p->bus, &entry, &n) == THERON_AD_TRANS_INVALID &&
           !memcmp(&entry, &unchanged, sizeof entry));
    ram[0x1fc] ^= 1;
    ram[0x183a] ^= 1;
    assert(theron_v1_syscard_ad_trans_step(&p->bus, &entry, &n) == THERON_AD_TRANS_INVALID &&
           !memcmp(&entry, &unchanged, sizeof entry));
    ram[0x183a] ^= 1;
    /* Run the real caller from $3821; its JSR replaces the test frame. */
    for (; steps < 30000000; steps++) {
        if (c.pc == 0x383c) {
            returned = true;
            break;
        }
        if (c.pc < 0xe000 && c.pc >= 0x3821 && c.pc <= 0x3839) {
            if (theron_v1_native_loaded_entry_step(&p->bus, &c, &n) != THERON_LOADED_ENTRY_STEP)
                break;
        } else {
            TheronV1AdTransResult r = theron_v1_syscard_ad_trans_step(&p->bus, &c, &n);
            if (r == THERON_AD_TRANS_INVALID)
                break;
            if (r == THERON_AD_TRANS_RETURN) {
                returned = c.pc == 0x383c;
                break;
            }
        }
        if ((steps & 511u) == 0) {
            int16_t mix[512] = {0};
            while (audio.pending)
                assert(theron_v1_adpcm_schedule_mix(&audio, mix, 256));
        }
        uint64_t used = 0;
        TheronV1HostAudioClockResult z =
            theron_v1_host_audio_clock_advance(&p->audio, n * 3u, 32, &used);
        if (z == THERON_V1_CLOCK_BRIDGE_FRAME) {
            if (!theron_v1_host_audio_clock_next_frame(&p->audio))
                break;
        } else if (z != THERON_V1_CLOCK_BRIDGE_ADVANCED)
            break;
    }
    fprintf(stderr,
            "ADTRANS %s steps=%u pc=%04x sp=%02x p=%02x cdphase=%d unsupported=%d cdb=%02x %02x "
            "%02x %02x %02x %02x dma=%02x addr=%04x valid=%02x now=%llu\n",
            jp ? "JP" : "US", steps, c.pc, c.sp, c.p, drive.phase, drive.unsupported,
            drive.command[0], drive.command[1], drive.command[2], drive.command[3],
            drive.command[4], drive.command[5], p->adpcm_dma, p->adpcm_bus.write_address,
            p->adpcm_device.valid[0], (unsigned long long)drive.now);
    assert(returned && c.sp == 0xfd && drive.phase == THERON_CD_BUS_FREE && !drive.unsupported);
    assert(p->adpcm_dma == 0 && p->adpcm_bus.write_address == 0x8000);
    assert(drive.command[0] == 8 && drive.command[1] == 0 &&
           (((uint32_t)drive.command[2] << 8) | drive.command[3]) == toc.tracks[1].start_lba + 3u &&
           drive.command[4] == 0x10 && drive.command[5] == 0);
    uint8_t actual[2048], expected[2048];
    for (unsigned i = 0; i < 16; i++) {
        assert(theron_v1_cd_media_read_sector(m, 3 + i, expected));
        assert(theron_v1_adpcm_read(&p->adpcm_device, i * 2048, actual, sizeof actual));
        assert(!memcmp(actual, expected, sizeof actual));
    }
    free(p);
    free(vdc);
    free(ram);
    free(cd);
    free(t2);
    free(t19);
    free(rom);
    theron_v1_cd_media_close(m);
    theron_v1_cd_media_close(m19);
    return 0;
}
