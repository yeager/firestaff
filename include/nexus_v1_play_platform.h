#ifndef NEXUS_V1_PLAY_PLATFORM_H
#define NEXUS_V1_PLAY_PLATFORM_H

/*
 * What the native Dungeon Master Nexus rules need from their surroundings:
 * files of the user's own disc image, the display interval, sound and music.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Disc files by name; 0 when missing. Reads go to a Saturn address, bytes
 * past the end of the file are left as they are. */
uint32_t nx_platform_file_open(const char *name);
uint32_t nx_platform_file_size(uint32_t file);
int nx_platform_file_read(uint32_t file, uint32_t offset, uint32_t to, uint32_t size);

/* Wait for the next display interval (60 per second). */
void nx_platform_vblank(void);

/* A request for the sound program, eight bytes at the address. Returns the
 * driver's answer. */
uint32_t nx_platform_sound(uint32_t request);

/* The three films, by the numbers the original gives SWTCHR.BIN. Returns when
 * the film is over or the player went on. */
enum { NX_FILM_OPENING = 1, NX_FILM_MIDDLE = 2, NX_FILM_ENDING = 3 };
void nx_platform_film(uint32_t which);

/* Kept games: store 0 holds one, number 0, and store 1 four. Every function
 * returns 0 when it could not be done. */
int nx_platform_keep_there(void);
int nx_platform_keep_read(uint32_t store, uint32_t number, uint32_t to, uint32_t size);
int nx_platform_keep_write(uint32_t store, uint32_t number, uint32_t from, uint32_t size);

#ifdef __cplusplus
}
#endif
#endif
