#ifndef THERON_DM1_CAMPAIGN_H
#define THERON_DM1_CAMPAIGN_H

#include <stddef.h>
#include <stdint.h>

/*
 * Theron's Quest runs on the Dungeon Master engine.  Each of the seven
 * dungeons on the Super CD-ROM is one 256 KB block that holds the game
 * program, a dungeon in Dungeon Master's own record layout and the graphics
 * that dungeon needs.  This module reads such a block in memory and rebuilds
 * the two files the Dungeon Master engine starts from: a PC 3.4 DUNGEON.DAT
 * image and a PC 3.4 GRAPHICS.DAT image.  Nothing is written to disk and no
 * original data is stored in the source.
 */

#define THERON_DM1_DUNGEON_COUNT 7
#define THERON_DM1_GRAPHIC_COUNT 713

typedef enum {
    THERON_DM1_EDITION_NONE = 0,
    THERON_DM1_EDITION_US = 1,
    THERON_DM1_EDITION_JP = 2
} TheronDm1Edition;

typedef struct {
    const uint8_t* userData;   /* Track 02 as 2048-byte user sectors */
    size_t userDataSize;
    TheronDm1Edition edition;
} TheronDm1Disc;

/* Recognise the user data of Track 02.  Returns 1 and fills `disc`, which
 * keeps a borrowed pointer to `userData`. */
int theron_dm1_disc_open(const uint8_t* userData, size_t userDataSize,
                         TheronDm1Disc* disc);

/* Turn a raw 2352-byte-per-sector image (or 2048-byte user data) of Track 02
 * into 2048-byte user data.  The caller frees *outUserData. */
int theron_dm1_user_data_alloc(const uint8_t* image, size_t imageSize,
                               uint8_t** outUserData, size_t* outSize);

/* Build the DUNGEON.DAT image of dungeon 0..6.  The caller frees *outBytes. */
int theron_dm1_build_dungeon(const TheronDm1Disc* disc, int dungeon,
                             uint8_t** outBytes, size_t* outSize);

/* Build the GRAPHICS.DAT image of dungeon 0..6.  The caller frees *outBytes. */
int theron_dm1_build_graphics(const TheronDm1Disc* disc, int dungeon,
                              uint8_t** outBytes, size_t* outSize);

/* Borrowed JP source text. The original TextString offset is a byte offset,
 * and strings end in NUL. The disc must outlive the pool and its strings. */
typedef struct {
    const uint8_t* records;
    const uint8_t* bytes;
    size_t byte_count;
    unsigned record_count;
} TheronDm1JpTextPool;
int theron_dm1_jp_text_pool(const TheronDm1Disc* disc, int dungeon,
                            TheronDm1JpTextPool* out);
int theron_dm1_jp_text(const TheronDm1JpTextPool* pool, unsigned index,
                       const uint8_t** text, size_t* length);

const char* theron_dm1_source_evidence(void);

#endif
