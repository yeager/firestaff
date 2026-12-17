#include "theron_v1_scene_activation_refresh.h"
#include "theron_v1_track02.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path, const char *md5)
{
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    assert(media && fread(media, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    TheronV1SceneActivationRefreshSource source = {0};
    assert(!theron_v1_scene_activation_refresh_read(media, 16u, md5, &source));
    assert(!theron_v1_scene_activation_refresh_read(media, (size_t)length, "invalid", &source));
    assert(theron_v1_scene_activation_refresh_read(media, (size_t)length, md5, &source));
    assert(theron_v1_scene_activation_refresh_requested(&source, 0, 0, 2, 3, 2, 3));
    assert(!theron_v1_scene_activation_refresh_requested(&source, 1, 0, 2, 3, 2, 3));
    assert(!theron_v1_scene_activation_refresh_requested(&source, 0, 0, 2, 3, 1, 3));
    assert(!theron_v1_scene_activation_refresh_requested(&source, 0, 0, 2, 3, 2, 4));
    assert(!theron_v1_scene_activation_refresh_requested(NULL, 0, 0, 2, 3, 2, 3));
    source.tag = 0;
    assert(!theron_v1_scene_activation_refresh_requested(&source, 0, 0, 2, 3, 2, 3));
    /* Identity must cover the whole image, including bytes outside the anchors. */
    media[0] ^= 1u;
    assert(!theron_v1_scene_activation_refresh_read(media, (size_t)length, md5, &source));
    assert(!source.tag);
    free(media);
}

int main(void)
{
    static const struct { const char *env, *md5; } variants[] = {
        {"FIRESTAFF_THERON_TRACK02_JP_RAW", THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO", THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW", THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO", THERON_TRACK02_MD5_US_ISO}
    };
    bool ran = false;
    for (unsigned i = 0; i < sizeof variants / sizeof variants[0]; ++i) {
        const char *path = getenv(variants[i].env);
        if (!path) continue;
        check(path, variants[i].md5);
        ran = true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated regional activation refresh gate");
    return 0;
}
