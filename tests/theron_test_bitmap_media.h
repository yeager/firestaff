#ifndef THERON_TEST_BITMAP_MEDIA_H
#define THERON_TEST_BITMAP_MEDIA_H

#include "theron_v1_bitmap_bank_source.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void load_bitmap_banks(int argc, char **argv, TheronV1BitmapBankSource *banks)
{
    assert(argc == 4);
    bool jp = !strcmp(argv[1],"jp"), us = !strcmp(argv[1],"us");
    bool bin = !strcmp(argv[2],"bin"), iso = !strcmp(argv[2],"iso");
    assert((jp || us) && (bin || iso));
    const char *md5 = jp ? (bin ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_JP_ISO) :
                           (bin ? THERON_TRACK02_MD5_US_BIN : THERON_TRACK02_MD5_US_ISO);
    FILE *f = fopen(argv[3],"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f,0,SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f) == (size_t)length);
    fclose(f);
    assert(theron_v1_bitmap_bank_source_read(media,(size_t)length,md5,banks));
    TheronV1BitmapBankSource previous = *banks;
    assert(!theron_v1_bitmap_bank_source_read(media,32,md5,banks));
    assert(!memcmp(banks,&previous,sizeof previous));
    free(media);
}
#endif
