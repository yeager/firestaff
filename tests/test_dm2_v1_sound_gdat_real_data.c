/* test_dm2_v1_sound_gdat_real_data.c — DM2-008 real GDAT sound backend.
 *
 * Verifies that DM2_PLAY_MUSIC, DM2_PLAY_SOUND, DM2_QUERY_SND_ENTRY_INDEX,
 * and the dm2sound.xsndptr2 seven-byte runtime queue are source-locked against
 * verified GRAPHICS.DAT audio raw entries.  When no local DM2 data is present
 * the test skips; when present it requires the exact fail-closed / real-data
 * behaviour documented in dm2_v1_sound.c.
 */

#include "dm2_v1_asset_loader.h"
#include "dm2_v1_sound.h"
#include "firestaff_zip_extract.h"

/* This is a real-retail media receipt. Its source-structure assertions must
 * execute in release-style builds as well; otherwise GDAT query results are
 * discarded and later HMP inspection reads an uninitialised receipt. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 201112L
#error "This test requires C11 or later."
#endif

static int load_graphics_dat(uint8_t **graphics, size_t *graphics_size)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");

    if (!archive || !archive[0] || !graphics || !graphics_size) return 0;
    *graphics = NULL;
    *graphics_size = 0u;
    return firestaff_zip_extract_by_suffix(archive, "data/graphics.dat",
                                            graphics, graphics_size) == 0 &&
           *graphics && *graphics_size;
}

/* Find any loadable SOUND entry so the test does not hard-code a specific
 * (category, index, field) triple that might differ across variants. */
static int find_first_sound_entry(const DM2_V1_AssetLoader *loader,
                                  uint8_t *out_cat,
                                  uint8_t *out_idx,
                                  uint8_t *out_field)
{
    DM2_V1_GdatEntryIterator iterator;
    DM2_V1_GdatEntryQueryReceipt entry;

    if (!loader || !out_cat || !out_idx || !out_field) return 0;
    memset(&iterator, 0, sizeof(iterator));
    iterator.category_first = 0;
    iterator.category_last = DM2_GDAT_CATEGORY_LIMIT;
    iterator.index_filter = -1;
    iterator.type_filter = DM2_GDAT_ENTRY_TYPE_SOUND;
    iterator.field_filter = -1;
    while (dm2_v1_query_next_gdat_entry(loader, &iterator, &entry)) {
        if (entry.loadable_raw && entry.raw_length > 2u) {
            *out_cat = entry.category;
            *out_idx = entry.index;
            *out_field = entry.field;
            return 1;
        }
    }
    return 0;
}

/* Retail SOUND rows carry sample payloads only. A class triple is not an
 * English label, so keep the sound-name API fail-closed. */
static int count_sound_text_entries(const DM2_V1_AssetLoader *loader)
{
    DM2_V1_GdatEntryIterator iterator;
    DM2_V1_GdatEntryQueryReceipt entry;
    int count = 0;

    if (!loader) return 0;
    memset(&iterator, 0, sizeof(iterator));
    iterator.category_first = 0;
    iterator.category_last = DM2_GDAT_CATEGORY_LIMIT;
    iterator.index_filter = -1;
    iterator.type_filter = DM2_GDAT_ENTRY_TYPE_TEXT;
    iterator.field_filter = -1;
    while (dm2_v1_query_next_gdat_entry(loader, &iterator, &entry)) {
        if (entry.category == 0x02u) ++count;
    }
    return count;
}

static int find_dyn4_materialized_sound(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_GdatDyn4MaterializedSelection *selection,
    uint8_t *out_cat,
    uint8_t *out_idx,
    uint8_t *out_field,
    uint16_t *out_raw_index)
{
    DM2_V1_GdatEntryIterator iterator;
    DM2_V1_GdatEntryQueryReceipt entry;
    uint16_t i;

    if (!loader || !selection || !selection->valid || !out_cat ||
        !out_idx || !out_field || !out_raw_index) return 0;
    memset(&iterator, 0, sizeof(iterator));
    iterator.category_first = 0x16;
    iterator.category_last = 0x16;
    iterator.index_filter = -1;
    iterator.type_filter = DM2_GDAT_ENTRY_TYPE_SOUND;
    iterator.field_filter = -1;
    while (dm2_v1_query_next_gdat_entry(loader, &iterator, &entry)) {
        if (!entry.loadable_raw || entry.raw_length <= 2u) continue;
        for (i = 0; i < selection->block_count; ++i) {
            if (selection->raw_indices[i] == entry.raw_index) {
                *out_cat = entry.category;
                *out_idx = entry.index;
                *out_field = entry.field;
                *out_raw_index = entry.raw_index;
                return 1;
            }
        }
    }
    return 0;
}

int main(void)
{
    uint8_t *graphics = NULL;
    size_t graphics_size = 0u;
    DM2_V1_AssetLoader loader;
    DM2_V1_SoundQueueState state;
    DM2_V1_GdatDyn4MaterializedSelection dyn4_selection;
    DM2_V1_GdatDyn4MaterializedSelection dyn4_without_sounds;
    DM2_V1_GdatDyn4SoundState dyn4_sound_state;
    DM2_V1_Dyn4SoundResolveReceipt dyn4_resolve;
    uint8_t sound_cat = 0;
    uint8_t sound_idx = 0;
    uint8_t sound_field = 0;
    uint16_t dyn4_raw_index = 0u;
    uint16_t index;
    (void)index;
    int failures = 0;

    if (!getenv("FIRESTAFF_DM2_DOS_ARCHIVE") ||
        !getenv("FIRESTAFF_DM2_DOS_ARCHIVE")[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set");
        return 0;
    }
    if (!load_graphics_dat(&graphics, &graphics_size)) {
        fputs("FAIL: selected canonical DM2 data is unreadable\n", stderr);
        return 1;
    }

    memset(&loader, 0, sizeof(loader));
    memset(&dyn4_selection, 0, sizeof(dyn4_selection));
    memset(&dyn4_without_sounds, 0, sizeof(dyn4_without_sounds));
    if (dm2_v1_asset_loader_init(&loader, graphics, graphics_size) != 0) {
        fputs("FAIL: canonical DM2 GRAPHICS.DAT was not accepted\n", stderr);
        failures = 1;
        goto done;
    }

    /* The supplied PC-DOS GRAPHICS.DAT has no SOUND text rows. */
    assert(count_sound_text_entries(&loader) == 0);

    /* ── Fail-closed before any binding ── */
    assert(dm2_v1_sound_query_entry(0x0E, 0, 0x81) == -1);
    assert(dm2_v1_sound_play(0, 127) == -1);
    assert(dm2_v1_sound_play_positional(0, 1, 2, 3, 4) == -1);
    assert(dm2_v1_sound_play_music(0) == -1);

    /* DM2_SOUND9 without a binding queues an explicitly unbound entry. */
    dm2_v1_sound_queue_state_init(&state, 8);
    assert(dm2_v1_sound9(&state, 9, 9, 9, -1, &index) == 1);
    assert(state.ssound[index - 1u].w_00 == -1); /* unavailable, not faked */

    /* ── Bind verified GDAT loader ── */
    dm2_v1_sound_bind_gdat_loader(&loader, 1);

    /* DOS food/water GEN2 calls supply (category, field, fallback index,
     * hero index). The retail fallback is GDAT (0x16,0xfe,0x02,0x83), whose
     * stored index/field bytes must be queried in the source call order. */
    {
        DM2_V1_GdatSoundEntryReceipt mouth_entry;
        DM2_V1_SoundQueueState mouth_queue;
        DM2_V1_SoundQueueEnv mouth_env;
        DM2_V1_SoundQueueReceipt mouth_sound;
        uint16_t mouth_index = 0u;
        memset(&mouth_entry, 0, sizeof(mouth_entry));
        assert(dm2_v1_gdat_sound_entry_receipt(&loader, 0x16, 0xfe, 0x83,
                                                0, 0, &mouth_entry) == 1);
        assert(mouth_entry.accepted && mouth_entry.raw_length > 2u);
        dm2_v1_sound_queue_state_init(&mouth_queue, 1u);
        assert(dm2_v1_sound_queue_sound9(&mouth_queue, 0x16, (int8_t)0xfe,
                                         (int8_t)0x83, -1,
                                         &mouth_index) == 1);
        assert(mouth_index == 1u);
        mouth_queue.ssound[0].w_00 = 0;
        mouth_queue.ssound[0].w_05 = (int16_t)mouth_entry.raw_index;
        memset(&mouth_env, 0, sizeof(mouth_env));
        mouth_env.current_map = 0;
        mouth_env.gate_map_a = 0;
        mouth_env.facing = 0;
        memset(&mouth_sound, 0, sizeof(mouth_sound));
        assert(dm2_v1_sound_queue_noise_gen2(&mouth_queue, 0x16,
               (int8_t)0x83, (int8_t)0xfe, 14, 0, 0, 0, 0x96, 0x80,
               &mouth_env, &mouth_sound) == 1);
        assert(mouth_sound.valid && mouth_sound.play_sound_requested &&
               mouth_sound.sample_id == 0 && mouth_sound.priority == 0x96 &&
               mouth_sound.volume == 0x80);
    }

    /* c_gdatfile.cpp::DM2_482b_0684 may bind a queue entry only after DYN4
     * owns its exact raw block. This uses the actual G1 champion selector,
     * never a caller-supplied raw index or a disk-expanded copy. */
    dm2_v1_gdat_dyn4_sound_state_init(&dyn4_sound_state);
    assert(dm2_v1_gdat_dyn4_materialize_selection(
               &loader, 0x16ffffffu, &dyn4_sound_state,
               &dyn4_selection) == 1);
    assert(dm2_v1_gdat_dyn4_materialize_selection(
               &loader, 0x16ffffffu, NULL,
               &dyn4_without_sounds) == 1);
    assert(find_dyn4_materialized_sound(
               &loader, &dyn4_selection, &sound_cat, &sound_idx,
               &sound_field, &dyn4_raw_index));
    dm2_v1_sound_queue_state_init(&state, 8);
    assert(dm2_v1_sound9(&state, (int8_t)sound_cat, (int8_t)sound_idx,
                         (int8_t)sound_field, -1, &index) == 1);
    assert(dm2_v1_sound_resolve_dyn4_samples(
               &state, &loader, &dyn4_selection, 8u,
               &dyn4_resolve) == 1);
    assert(dyn4_resolve.valid && dyn4_resolve.newly_bound_count == 1u);
    assert(!dyn4_resolve.stopped_pool_full &&
           state.ssound[0].w_05 == (int16_t)dyn4_raw_index &&
           state.ssound[0].w_00 == 0 && state.sample_binding_count == 1u);
    assert(dm2_v1_sound_resolve_dyn4_samples(
               &state, &loader, &dyn4_selection, 8u,
               &dyn4_resolve) == 1);
    assert(dyn4_resolve.newly_bound_count == 0u &&
           dyn4_resolve.active_sample_count == 1u);
    dm2_v1_sound_queue_state_init(&state, 8);
    assert(dm2_v1_sound9(&state, (int8_t)sound_cat, (int8_t)sound_idx,
                         (int8_t)sound_field, -1, &index) == 1);
    assert(dm2_v1_sound_resolve_dyn4_samples(
               &state, &loader, &dyn4_without_sounds, 8u,
               &dyn4_resolve) == 1);
    assert(dyn4_resolve.deferred_missing_material_count == 1u &&
           state.ssound[0].w_05 == -1);
    assert(dm2_v1_sound_resolve_dyn4_samples(
               &state, &loader, &dyn4_selection, 0u,
               &dyn4_resolve) == 1);
    assert(dyn4_resolve.stopped_pool_full && state.ssound[0].w_05 == -1);

    /* The PC corpus owns 29 HMP records: index 00 through 1c inclusive.
     * Keep the final source track admitted; an old 28-entry limit silently
     * discarded index 1c despite the real GDAT entry being present. */
    {
        int track;
        for (track = 0; track < DM2_MUSIC_TRACK_COUNT; ++track) {
            DM2_V1_GdatEntryQueryReceipt entry;
            DM2_V1_MusicQueueReceipt music;
            DM2_V1_MusicStreamReceipt stream;
            const uint8_t *hmp_bytes;
            size_t hmp_size = 0u;
            char expected_path[sizeof(music.asset_path)];
            assert(dm2_v1_query_gdat_entry(
                &loader, DM2_GDAT_CATEGORY_MUSICS, track,
                DM2_GDAT_ENTRY_TYPE_HMP, 0, &entry) == 1);
            assert(entry.loadable_raw && entry.raw_length > 0u);
            hmp_bytes = dm2_v1_load_gdat_raw_data(&loader, entry.raw_index,
                                                   &hmp_size);
            /* Each original stream is inspected directly from its GDAT raw
             * entry. The parser proves all HMP 013195 track boundaries and
             * events but intentionally does not grant MIDI playback. */
            assert(hmp_bytes != NULL && hmp_size == entry.raw_length);
            if (dm2_v1_sound_inspect_music_data(hmp_bytes, hmp_size,
                                                &stream) !=
                DM2_V1_MUSIC_INSPECT_OK) {
                fprintf(stderr, "FAIL: HMP track %d was not structurally valid\n",
                        track);
                ++failures;
                continue;
            }
            assert(stream.valid &&
                   stream.format == DM2_V1_MUSIC_FORMAT_HMP_V1 &&
                   stream.track_count > 0u && stream.event_count > 0u &&
                   stream.channel_event_count > 0u &&
                   !stream.schedule_handoff_ready &&
                   !stream.midi_handoff_ready);
            /* Every original HMP payload must remain source-resolved but
             * fail-closed. A valid-looking header in any non-title track
             * cannot reopen the unproven direct-HMP scheduler path. */
            snprintf(expected_path, sizeof(expected_path),
                     "GRAPHICS.DAT::GDAT(04,%02x,03,00)", track);
            assert(dm2_v1_sound_queue_music(track, 1, &music) ==
                   DM2_V1_MUSIC_QUEUE_DECODER_BACKEND_UNAVAILABLE);
            assert(music.asset_resolved && !music.decoder_proven);
            assert(!music.schedule_handoff_ready);
            assert(music.schedule_event_count == 0u);
            assert(strcmp(music.asset_path, expected_path) == 0);
        }
    }

    /* SKWIN c_sound.cpp::DM2_PLAY_MUSIC(0, true) probes the title cue at
     * MUSICS/0/dtHMP/0.  It must come from the admitted PC GRAPHICS.DAT,
     * never a loose 00.hmp.mid sidecar.  A platform without a native MIDI
     * backend remains honestly silent after proving this source payload. */
    /* Track 00 is covered as part of the complete source corpus above. */

    /* ── DM2_SOUND9 populates the seven-byte xsndptr2 runtime queue ── */
    dm2_v1_sound_queue_state_init(&state, 8);
    assert(dm2_v1_sound9(&state, 1, 2, 3, 7, &index) == 1);
    assert(index == 1);
    assert(state.ssound[0].w_00 == -1);
    assert(state.ssound[0].b_02 == 1);
    assert(state.ssound[0].b_03 == 2);
    assert(state.ssound[0].b_04 == 3);
    assert(state.ssound[0].w_05 == -1);

    /* ── DM2_QUERY_SND_ENTRY_INDEX preserves original 1-based scan order ── */
    assert(dm2_v1_query_snd_entry_index(&state, 1, 2, 3) == 1);
    assert(dm2_v1_query_snd_entry_index(&state, 1, 2, 4) == 0);

    /* Duplicate DM2_SOUND9 is rejected (source order: query first). */
    assert(dm2_v1_sound9(&state, 1, 2, 3, 8, &index) == 0);

    /* ── DM2_QUERY_SND_ENTRY_INDEX against the live xsndptr2 queue ── */
    if (find_first_sound_entry(&loader, &sound_cat, &sound_idx, &sound_field)) {
        int q;
        (void)q;
        DM2_V1_GdatSoundEntryReceipt receipt;

        /* GDAT proves the later resolver's source entry, but DM2_SOUND9
         * itself must not fabricate the c_gdatfile.cpp binding or pool slot. */
        assert(dm2_v1_gdat_sound_entry_receipt(&loader, sound_cat, sound_idx,
                                               sound_field, 0, 0,
                                               &receipt) == 1);
        assert(receipt.accepted);
        dm2_v1_sound_queue_state_init(&state, 8);
        assert(dm2_v1_sound9(&state, (int8_t)sound_cat, (int8_t)sound_idx,
                             (int8_t)sound_field, -1, &index) == 1);
        assert(state.ssound[index - 1u].w_00 == -1);
        assert(state.ssound[index - 1u].w_05 == -1);

        /* A verified loader alone cannot construct a host-side queue. */
        assert(dm2_v1_sound_query_entry(sound_cat, sound_idx, sound_field) == -1);
        dm2_v1_sound_bind_runtime_queue(&state);
        /* First query materialises the entry in the explicitly bound live
         * queue, exactly as the source's xsndptr2 ownership requires. */
        q = dm2_v1_sound_query_entry(sound_cat, sound_idx, sound_field);
        assert(q == 1);
        /* Second call finds it in that same live queue. */
        assert(dm2_v1_sound_query_entry(sound_cat, sound_idx, sound_field) == q);

        /* ── PCM decode from the verified GDAT entry (cycle 16) ── */
        {
            DM2_V1_SoundPcmReceipt pcm;
            DM2_V1_SoundPlaybackReceipt play;
            (void)play;
            uint32_t count = dm2_v1_sound_gdat_pcm_sample_count(
                sound_cat, sound_idx, sound_field);
            uint8_t *decoded;
            size_t raw_size = 0u;
            const uint8_t *raw;
            (void)raw;
            uint32_t i;

            assert(count == receipt.payload_length);
            assert(count > 0u);

            /* Query-only decode receipts the converted payload hash. */
            assert(dm2_v1_sound_decode_gdat_pcm(sound_cat, sound_idx,
                                                sound_field, NULL, 0u,
                                                &pcm) == 1);
            assert(pcm.accepted);
            assert(pcm.raw_index == receipt.raw_index);
            assert(pcm.sample_count == count);
            assert(pcm.sample_rate_hz == DM2_V1_SOUND_PCM_SAMPLE_RATE_HZ);
            assert(pcm.pcm_hash != 0u);

            /* Undersized destination is rejected without decoding. */
            memset(&pcm, 0, sizeof(pcm));
            assert(dm2_v1_sound_decode_gdat_pcm(sound_cat, sound_idx,
                                                sound_field,
                                                (uint8_t *)&raw_size,
                                                count - 1u, &pcm) == 0);
            assert(pcm.rejected_capacity);

            /* Full decode matches payload ^ 0x80 byte for byte. */
            decoded = (uint8_t *)malloc(count);
            assert(decoded != NULL);
            assert(dm2_v1_sound_decode_gdat_pcm(sound_cat, sound_idx,
                                                sound_field, decoded, count,
                                                &pcm) == 1);
            raw = dm2_v1_load_gdat_raw_data(&loader, receipt.raw_index,
                                            &raw_size);
            assert(raw != NULL);
            assert(raw_size >= receipt.raw_length);
            for (i = 0; i < count; ++i)
                assert(decoded[i] ==
                       (uint8_t)(raw[receipt.header_skip_bytes + i] ^ 0x80u));
            free(decoded);

            /* Unknown entry is rejected explicitly. */
            memset(&pcm, 0, sizeof(pcm));
            assert(dm2_v1_sound_decode_gdat_pcm(0xEE, 0xEE, 0xEE, NULL, 0u,
                                                &pcm) == 0);
            assert(pcm.rejected_entry_missing);

            /* Audible playback stays fail-closed without a playback backend:
             * the sample decodes, but no voice is allocated and nothing is
             * synthesized. */
            assert(dm2_v1_sound_play_gdat_entry(sound_cat, sound_idx,
                                                sound_field, 127,
                                                &play) == 0);
            assert(play.valid && play.rejected_no_backend);
            assert(!play.playback_started);
            assert(dm2_v1_sound_play_gdat_entry_positional(
                       sound_cat, sound_idx, sound_field, 127, 1, 2,
                       &play) == 0);
            assert(play.rejected_no_backend);
        }
    } else {
        puts("SKIP: no loadable SOUND entries in local GRAPHICS.DAT");
        goto done;
    }

    /* ── Playback remains fail-closed: no playback backend is bound ── */
    assert(dm2_v1_sound_play(0, 127) == -1);
    assert(dm2_v1_sound_play_positional(0, 1, 2, 3, 4) == -1);

    /* ── Music playback remains fail-closed without verified assets/backend ── */
    assert(dm2_v1_sound_play_music(0) == -1);

    printf("PASS: GDAT sound backend verified against real GRAPHICS.DAT "
           "(sound entry %u/%u/%u)\n",
           (unsigned)sound_cat, (unsigned)sound_idx, (unsigned)sound_field);

done:
    dm2_v1_gdat_dyn4_materialized_selection_free(&dyn4_without_sounds);
    dm2_v1_gdat_dyn4_materialized_selection_free(&dyn4_selection);
    dm2_v1_sound_bind_runtime_queue(NULL);
    dm2_v1_sound_bind_gdat_loader(NULL, 0);
    free(graphics);
    return failures;
}
