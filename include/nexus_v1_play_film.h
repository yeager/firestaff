#ifndef FIRESTAFF_NEXUS_V1_PLAY_FILM_H
#define FIRESTAFF_NEXUS_V1_PLAY_FILM_H

/* The films of Dungeon Master Nexus: AVI files with TrueMotion 1 pictures and
 * DK4 sound. The code words of the pictures are read from the disc's own film
 * program TM.BIN, so they are not repeated here. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { NEXUS_V1_PLAY_FILM_W = 320, NEXUS_V1_PLAY_FILM_H = 180, NEXUS_V1_PLAY_FILM_RATE = 22050,
       NEXUS_V1_PLAY_FILM_PICTURES = 15 };

typedef struct Nexus_V1_PlayFilm Nexus_V1_PlayFilm;

/* Reads up to `size` bytes at `offset`; the answer is how many. */
typedef size_t (*Nexus_V1_PlayFilmRead)(void *user, uint32_t offset, uint8_t *to, size_t size);

/* program: TM.BIN. NULL when it or the file is not what is expected. */
Nexus_V1_PlayFilm *nexus_v1_play_film_open(const uint8_t *program, size_t program_size,
                                           Nexus_V1_PlayFilmRead read, void *user);
void nexus_v1_play_film_close(Nexus_V1_PlayFilm *film);

/* Moves on to the next picture. 0 at the end or when the file is damaged. */
int nexus_v1_play_film_next(Nexus_V1_PlayFilm *film);
/* 320 by 180 pixels, five bits each: red from bit 10, green from 5, blue. */
const uint16_t *nexus_v1_play_film_picture(const Nexus_V1_PlayFilm *film);
/* Takes up to `count` samples of sound that came with the pictures so far. */
size_t nexus_v1_play_film_sound(Nexus_V1_PlayFilm *film, int16_t *to, size_t count);

#ifdef __cplusplus
}
#endif

#endif
