#include "theron_v1_scene_palette_initial.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void verify(const char *path, const char *md5, const char *other)
{
    FILE *f = fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *track = malloc((size_t)length);
    TheronV1BitmapInitialBanks *initial = malloc(sizeof *initial);
    TheronV1ScenePaletteInitialBank *live = malloc(sizeof *live);
    TheronV1ScenePaletteInitialBank *saved = malloc(sizeof *saved);
    TheronV1ScenePaletteOwnerSource source;
    TheronV1ScenePaletteBank view;
    assert(track && initial && live && saved);
    assert(fread(track,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    assert(theron_v1_bitmap_initial_banks_read(track,(size_t)length,md5,initial));
    assert(theron_v1_scene_palette_owner_read(track,(size_t)length,md5,&source));
    free(track);
    assert(theron_v1_scene_palette_initial_bank_init(initial,md5,live));
    const uint8_t *cold = theron_v1_bitmap_initial_bank(initial,0x76);
    assert(cold && !memcmp(cold,live->bytes,8192));
    memcpy(saved,live,sizeof *saved);
    assert(!theron_v1_scene_palette_initial_bank_init(initial,other,live));
    assert(!theron_v1_scene_palette_initial_bank_init(initial,"unknown",live));
    assert(!memcmp(saved,live,sizeof *live));
    assert(theron_v1_scene_palette_initial_bank_view(live,&view));
    assert(view.bank == 0x76 && view.size == 8192 && view.bytes == live->bytes);
    uint8_t mpr3 = 0, scratch[64], counter = 255, selector = 255;
    TheronV1ScenePaletteOwner state = {THERON_PALETTE_OWNER_DONE};
    TheronV1SceneIrqPalette queue = {0};
    live->bytes[0xbf7] ^= 0xff;
    assert(cold[0xbf7] != live->bytes[0xbf7]);
    assert(theron_v1_scene_background_begin(&state,&source,0x68,&view,&mpr3,
        scratch,&queue) == THERON_PALETTE_OWNER_WAIT_FIRST);
    assert(mpr3 == 0x76 && scratch[0] == live->bytes[0xbf7]);
    uint8_t table[9] = {5,4,4,3,2,2,1,1,0};
    assert(theron_v1_scene_base_index(&source,0x68,8,table,sizeof table,&view,
        &mpr3,&selector,scratch,&counter) == THERON_PALETTE_OWNER_DONE);
    assert(selector == 0 && counter == 0 && scratch[0] == live->bytes[0xbf7]);
    assert(!memcmp(cold,saved->bytes,8192));
    live->tag = 0;
    assert(!theron_v1_scene_palette_initial_bank_view(live,&view));
    free(saved);
    free(live);
    free(initial);
}

int main(void)
{
    const char *bin = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *iso = getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    if (!bin && !iso) {
        puts("SKIP: authenticated JP Track 02 required");
        return 77;
    }
    if (bin) verify(bin,THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO);
    if (iso) verify(iso,THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_JP_BIN);
    puts("PASS: JP initial palette bank ownership and live mutation");
    return 0;
}
