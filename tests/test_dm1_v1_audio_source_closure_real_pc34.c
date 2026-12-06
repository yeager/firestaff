/* Optional original-media gate. Archive members remain in bounded RAM;
 * independent derived hashes cover source-byte attenuation, not host devices. */
#include "dm1_v1_sound_pc34_compat.h"
#include "graphics_dat_snd3_loader_v1.h"
#include "sound_event_snd3_map_v1.h"
#include "asset_find_by_hash.h"
#include "dm1_pc34_sound_blaster_pcm_hashes.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t hash_bytes(const unsigned char* bytes, size_t count)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0; i < count; ++i)
        hash = (hash ^ bytes[i]) * UINT32_C(16777619);
    return hash;
}
static int verify_event(const char* path, const V1_GraphicsSnd3Manifest* manifest,
                        const unsigned char* bank, size_t bytes, int index)
{
    const V1_SoundEventSnd3MapEntry* mapping = V1_SoundEventSnd3_Find(index);
    const DM1_SoundData* row = DM1_Sound_GetDefaultSoundData((int16_t)index);
    V1_GraphicsSnd3Buffer decoded;
    V1_GraphicsSnd3View view;
    char error[256] = {0};
    float* samples = NULL;
    unsigned char* quantized = NULL;
    int valid = 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!mapping || !row || row->graphicIndex != (int16_t)mapping->snd3ItemIndex ||
        !V1_GraphicsSnd3_DecodeItem(path, manifest, mapping->snd3ItemIndex,
                                   &decoded, error, sizeof(error)) ||
        !V1_GraphicsSnd3_BorrowItemFromMemory(bank, bytes, mapping->snd3ItemIndex, &view) ||
        !decoded.samples || decoded.sampleRateHz != 6000 ||
        view.count != decoded.decodedSampleCount ||
        view.count != pc34_sound_blaster_hashes[index].count ||
        memcmp(view.samples, decoded.samples, view.count) ||
        hash_bytes(view.samples, view.count) != pc34_sound_blaster_hashes[index].raw)
        goto done;
    size_t capacity = ((size_t)view.count * 22050 + 5999) / 6000;
    samples = (float*)malloc(capacity * sizeof(*samples));
    quantized = (unsigned char*)malloc(view.count);
    if (!samples || !quantized) goto done;
    for (int volume = -1; volume <= 3; ++volume) {
        size_t count = 0;
        for (size_t i = 0; i < view.count; ++i)
            if (!V1_GraphicsSnd3_SoundBlasterByte(view.samples[i], volume, &quantized[i]))
                goto done;
        if (hash_bytes(quantized, view.count) != pc34_sound_blaster_hashes[index].volume[volume + 1] ||
            !V1_GraphicsSnd3_RenderSoundBlasterPcm(&view, volume, samples, capacity, &count) ||
            count != capacity || samples[0] != ((int)quantized[0] - 128) / 128.0f ||
            samples[count - 1] != ((int)quantized[view.count - 1] - 128) / 128.0f)
            goto done;
        for (size_t i = 0; i < count; ++i)
            if (!isfinite(samples[i]) || samples[i] < -1.0f || samples[i] > 1.0f)
                goto done;
    }
    valid = 1;
done:
    if (!valid) fprintf(stderr, "FAIL PC34 sound%d resident/source-byte PCM: %s\n", index, error);
    free(samples);
    free(quantized);
    V1_GraphicsSnd3_FreeBuffer(&decoded);
    return valid;
}
int main(void)
{
    const char* archive = getenv("FIRESTAFF_DM1_DOS_PC34_ARCHIVE");
    char path[4096], error[256];
    V1_GraphicsSnd3Manifest manifest;
    unsigned char* bank = NULL;
    size_t bytes = 0;
    if (!archive || !archive[0]) { puts("SKIP: no DM1 DOS PC34 archive"); return 0; }
    FILE* file = fopen(archive, "rb");
    if (!file) {
        if (errno == ENOENT) { puts("SKIP: DM1 DOS PC34 archive is not installed"); return 0; }
        perror("PC34 archive"); return 1;
    }
    fclose(file);
    if (snprintf(path, sizeof(path), "%s::DATA/GRAPHICS.DAT", archive) >= (int)sizeof(path) ||
        !V1_GraphicsSnd3_ParseManifest(path, &manifest, error, sizeof(error)) ||
        !asset_read_path_alloc(path, &bank, &bytes) ||
        !asset_memory_matches_md5(bank, bytes, "fa6b1aa29e191418713bf2cda93d962e")) {
        fputs("FAIL: cannot admit original English PC34 SND3 bank\n", stderr);
        free(bank); return 1;
    }
    for (int index = 0; index < DM1_SND_COUNT; ++index)
        if (!verify_event(path, &manifest, bank, bytes, index)) { free(bank); return 1; }
    free(bank);
    puts("PASS35 original PC34 resident payloads and175 source-byte attenuation hashes");
    return 0;
}
