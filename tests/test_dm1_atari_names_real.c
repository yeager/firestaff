#include "m11_game_view.h"
#include "dm1_v1_atari_st_graphics_dat.h"
#include "asset_find_by_hash.h"
#include "dm1_v1_legacy_graphics_dat.h"
#include "csb_v1_audio_runtime_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "dm1_legacy_scroll_real_check.h"
#include "dm1_legacy_spell_panel_real_check.h"

int main(int argc, char **argv) {
    const char *path = getenv("FIRESTAFF_DM1_ATARI_ARCHIVE");
    M11_GameViewState *state;
    M11_GameLaunchSpec spec = {0};
    char selected[ASSET_PATH_MAX];
    char container[ASSET_PATH_MAX];
    DM1_V1_AtariStGraphicsDat dat;
    unsigned char raw[65535];
    unsigned char *pixels = NULL;
    int count, result = 1;
    size_t cursor = 0;
    FILE *media;
    if (!path || !path[0]) return 77;
    media = fopen(path, "rb");
    if (!media) {
        if (errno == ENOENT) return 77;
        perror("FAIL: cannot read selected Atari archive");
        return 1;
    }
    fclose(media);
    state = calloc(1, sizeof(*state));
    if (!state) return 1;
    M11_GameView_Init(state);
    spec.title = "Dungeon Master";
    spec.gameId = "dm1";
    spec.sourceId = "dm1";
    spec.dataDir = path;
    if (argc == 2) {
        const char *explicitGraphics =
            getenv("FIRESTAFF_DM1_ATARI_GRAPHICS_PATH");
        if (explicitGraphics && explicitGraphics[0]) {
            char selectedMd5[33];
            if (strlen(explicitGraphics) >= sizeof(selected) ||
                !asset_file_md5_hex(explicitGraphics, selectedMd5) ||
                strcmp(selectedMd5, argv[1]) != 0) {
                fprintf(stderr,
                        "FAIL: explicit Atari GRAPHICS.DAT identity mismatch path=%s\n",
                        explicitGraphics);
                goto done;
            }
            snprintf(selected, sizeof(selected), "%s", explicitGraphics);
        } else if (!asset_find_by_md5(path, argv[1], selected,
                                      sizeof(selected), 8)) {
            goto done;
        }
        spec.verifiedAssetPath = selected;
        spec.verifiedAssetMd5 = argv[1];
        snprintf(container, sizeof(container), "%s", selected);
        {
            char *part = container, *last = NULL;
            while ((part = strstr(part, "::")) != NULL) { last = part; part += 2; }
            if (!last) goto done;
            *last = '\0';
        }
        spec.dataDir = container;
    }
    if (!M11_GameView_Start(state, &spec) || !state->assetLoader.atariStDm1 ||
        state->world.pc34F0306FirstOperandFirst != 1 ||
        state->world.skillAccumulatorPolicy != DM1_SKILL_ACCUMULATOR_SIGNED_EARLY) {
        fputs("FAIL: authentic Atari M564 name binding\n", stderr);
        goto done;
    }
    if (argc == 2 && strcmp(state->bootAssetMd5, argv[1]) != 0) {
        fprintf(stderr, "FAIL: selected Atari profile hash %s != %s\n",
                state->bootAssetMd5, argv[1]);
        goto done;
    }
    {
        /* CASTER.C MEDIA009 uses a 96x33 background and MENU.C F0392
         * builds its rows from a 96x36 C011. Establish loader geometry
         * independently of the PC34 compositor before edition dispatch. */
        const M11_AssetSlot *background =
            M11_AssetLoader_Load(&state->assetLoader, 9);
        const M11_AssetSlot *lines =
            M11_AssetLoader_Load(&state->assetLoader, 11);
        if (!background || !lines || !background->loaded || !lines->loaded ||
            !background->pixels || !lines->pixels) goto done;
        printf("Atari spell media: C009=%dx%d C011=%dx%d\n",
               background->width, background->height, lines->width, lines->height);
        if (background->width != 96 || background->height != 33 ||
            lines->width != 96 || lines->height != 36) {
            fputs("FAIL: legacy spell bitmap dimensions differ from source\n", stderr);
            goto done;
        }
    }
    /* PROJEXPL.C:5 initial clock must survive actual original-media start. */
    if (state->world.lifecycle.lastCreatureAttackTime != UINT32_MAX - 199u) {
        fputs("FAIL: Atari startup lost original attack-time sentinel\n", stderr);
        goto done;
    }
    if (!dm1_v1_atari_st_graphics_open(state->assetLoader.atariStData,
            (size_t)state->assetLoader.atariStDataSize, &dat)) goto done;
    count = dm1_v1_atari_st_graphics_read(&dat, 556, raw, sizeof(raw));
    fprintf(stderr, "Atari M564 bytes=%d compressed=%u expanded=%u valid=%d\n", count,
            dat.records[556].compressed_size, dat.records[556].expanded_size,
            state->dm1ObjectNameTableValid);
    if (count <= 0) goto done;
    /* OBJECT.C F0031 MEDIA060: last source character has bit 7 set.
     * Compare every admitted M564 row, without a substitute name catalog. */
    for (int i = 0; i < 199; ++i) {
        size_t ch = 0;
        unsigned char byte;
        do {
            if (cursor >= (size_t)count || ch >= sizeof(state->dm1ObjectNames[i]) - 1)
                goto done;
            byte = raw[cursor++];
            if ((unsigned char)state->dm1ObjectNames[i][ch++] != (byte & 0x7f))
                goto done;
        } while (!(byte & 0x80));
        if (state->dm1ObjectNames[i][ch]) goto done;
    }
    puts("PASS: all 199 authentic Atari DM1 names retain M564 source indices");
    if (state->audioState.originalSnd3Available || state->audioState.originalSnd3LoadedCount) goto done;
    for (unsigned int i = 0; i < DM1_V1_ATARI_ST_GRAPHICS_COUNT; ++i) {
        int expanded = dm1_v1_atari_st_graphics_read(&dat, (uint16_t)i, raw, sizeof(raw));
        if (expanded != dat.records[i].expanded_size) {
            fprintf(stderr, "FAIL: Atari record %u expanded=%d expected=%u\n",
                    i, expanded, dat.records[i].expanded_size);
            goto done;
        }
    }
    puts("PASS: all 563 authentic Atari graphics records decode to original table lengths");
    if (!state->originalFontAvailable ||
        dm1_v1_atari_st_graphics_read(&dat, 557, raw, sizeof(raw)) != M11_FONT_BITMAP_BYTES ||
        memcmp(raw, state->originalFont.bitmap, M11_FONT_BITMAP_BYTES)) {
        fputs("FAIL: Atari interface font does not match original M653\n", stderr);
        goto done;
    }
    pixels = malloc(1024u * 1024u);
    if (!pixels) goto done;
    for (unsigned int i = 0; i < DM1_V1_ATARI_ST_GRAPHICS_COUNT; ++i) {
        uint16_t width = 0, height = 0;
        if (!dm1_v1_legacy_graphics_is_bitmap_index((uint16_t)i)) {
            if (dm1_v1_atari_st_graphics_decode(&dat, (uint16_t)i, pixels,
                    1024u * 1024u, &width, &height)) {
                fprintf(stderr, "FAIL: non-raster Atari record %u accepted as image\n", i);
                goto done;
            }
            continue;
        }
        if (!dm1_v1_atari_st_graphics_decode(&dat, (uint16_t)i, pixels,
                1024u * 1024u, &width, &height)) {
            fprintf(stderr, "FAIL: original Atari bitmap %u\n", i);
            goto done;
        }
        for (size_t p = 0; p < (size_t)width * height; ++p) {
            if (pixels[p] > 15) {
                fprintf(stderr, "FAIL: Atari bitmap %u non-4bpp pixel\n", i);
                goto done;
            }
        }
    }
    puts("PASS: all 532 original Atari bitmap records decode to 4bpp pixels");
    for (int i = 0; i < CSB_V1_ATARI_ST_SOUND_COUNT; ++i) {
        CsbV1AtariStSoundPayload sound = {0};
        CsbV1StSoundDecodeResult decodedSound = {0};
        int decodeStatus;
        errno = 0;
        if (!csb_v1_audio_runtime_load_atari_st_sound_payload(
                state->assetLoader.graphicsDatPath, (int16_t)i, &sound)) {
            int savedErrno = errno;
            const CsbV1AtariStSoundSpec *spec = csb_v1_audio_runtime_atari_st_sound_spec((int16_t)i);
            int residentBytes = spec ? dm1_v1_atari_st_graphics_read(&dat,
                spec->graphicIndex, raw, sizeof(raw)) : -1;
            fprintf(stderr, "FAIL: original Atari SND1 source index %d errno=%d residentBytes=%d path=%s\n",
                i, savedErrno, residentBytes, state->assetLoader.graphicsDatPath);
            goto done;
        }
        count = dm1_v1_atari_st_graphics_read(&dat, sound.spec.graphicIndex,
                                            raw, sizeof(raw));
        if (count < 0 || (size_t)count != sound.byteCount ||
            memcmp(raw, sound.bytes, sound.byteCount)) {
            csb_v1_audio_runtime_atari_st_sound_payload_free(&sound);
            fputs("FAIL: Atari audio transport changed original record bytes\n", stderr);
            goto done;
        }
        decodeStatus = csb_v1_audio_runtime_decode_st_sound(sound.bytes,
                sound.byteCount, 0, pixels, 1024u * 1024u, &decodedSound);
        /* Characterization, not playback parity: these three original records
         * exhaust their bounded stream before the declared sample count.
         * SOUND.C F0060/F0061 reads from runtime RAM; do not invent padding.
         * Keep the strict rejection until that RAM boundary is captured. */
        if (decodeStatus != ((i == 1 || i == 12 || i == 16) ? -2 : 0)) {
            fprintf(stderr, "FAIL: unexpected Atari SND1 decode index %d status %d\n",
                    i, decodeStatus);
            csb_v1_audio_runtime_atari_st_sound_payload_free(&sound);
            goto done;
        }
        csb_v1_audio_runtime_atari_st_sound_payload_free(&sound);
    }
    puts("PASS: 22 Atari sound entries preserve source bytes; 19 decode, 3 known short streams reject safely (not playback parity)");
    {
        static const int expected[35] = {
            0, 1, 2, 2, 4, 5, 20, 6, 8, 9, 10, 11, 12, 16, 17, 18,
            13, -1, -1, 14, 15, 19, 21, 3, -1, 7, -1, -1,
            -1, -1, -1, -1, -1, -1, -1
        };
        if (!state->audioState.initialized && !M11_Audio_Init(&state->audioState)) goto done;
        if (state->audioState.backend != M11_AUDIO_BACKEND_SDL3) {
            fputs("FAIL: SDL dummy playback backend unavailable for Atari SND1 queue test\n",
                  stderr);
            goto done;
        }
        for (int i = 0; i < 35; ++i) {
            int index = expected[i];
            /* Records 1, 12 and 16 end one sample short. The audio backend
             * plays their authenticated prefix instead of dropping them. */
            int playable = index >= 0;
            int markers = state->audioState.playedMarkerCount;
            int queued = state->audioState.csbAtariStSoundQueuedCount;
            if (M11_Audio_Dm1AtariSoundIndex(i) != index ||
                M11_Audio_EmitDm1AtariSoundResident(&state->audioState,
                    state->assetLoader.atariStData,
                    (size_t)state->assetLoader.atariStDataSize, i, 3) != playable ||
                state->audioState.playedMarkerCount != markers) {
                fprintf(stderr, "FAIL: original Atari event transport %d\n", i);
                goto done;
            }
            if (playable && (state->audioState.lastSoundIndex != i ||
                state->audioState.csbAtariStSoundPeriod != (i == 3 ? 145 : i == 15 ? 138 : 112) ||
                state->audioState.csbAtariStSoundQueuedCount != queued + 1)) {
                fprintf(stderr,
                    "FAIL: authentic Atari sound event %d did not queue PCM\n", i);
                goto done;
            }
            if (!playable &&
                state->audioState.csbAtariStSoundQueuedCount != queued) {
                fprintf(stderr,
                    "FAIL: rejected Atari sound event %d changed the PCM queue\n", i);
                goto done;
            }
        }
        if (M11_Audio_Dm1AtariSoundIndex(-1) != -1 ||
            M11_Audio_Dm1AtariSoundIndex(35) != -1) goto done;
    }
    puts("PASS: DM1 event indices select original Atari samples and Timer-A periods without generated markers");
    {
        char savedGraphicsPath[ASSET_PATH_MAX];
        int scrollOk;
        /* check_legacy_scroll_raster drives the real M11 mouse/use-item path
         * through swallow sounds and checks accepted source indices without
         * generated markers. A blank archive path proves the game-view
         * dispatcher consumes retained GRAPHICS.DAT after startup. The
         * direct event loop above checks SDL queueing separately. */
        snprintf(savedGraphicsPath, sizeof(savedGraphicsPath), "%s",
                 state->assetLoader.graphicsDatPath);
        state->assetLoader.graphicsDatPath[0] = '\0';
        scrollOk = check_legacy_scroll_raster(state);
        snprintf(state->assetLoader.graphicsDatPath,
                 sizeof(state->assetLoader.graphicsDatPath), "%s",
                 savedGraphicsPath);
        if (!scrollOk) goto done;
    }
    {
        M11_GameViewState *spellState = calloc(1, sizeof(*spellState));
        int spellOk;
        if (!spellState) goto done;
        M11_GameView_Init(spellState);
        spellOk = M11_GameView_Start(spellState, &spec) &&
                  check_legacy_spell_panel_real(spellState);
        M11_GameView_Shutdown(spellState);
        free(spellState);
        if (!spellOk) goto done;
    }
    result = 0;
done:
    free(pixels);
    M11_GameView_Shutdown(state);
    free(state);
    return result;
}
