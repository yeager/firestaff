#ifndef CSB_V1_ATARI_ST_SWOOSH_H
#define CSB_V1_ATARI_ST_SWOOSH_H

#include <stddef.h>
#include <stdint.h>

enum { CSB_ST_SWOOSH_PIXELS = 320 * 200, CSB_ST_SWOOSH_BYTES = 3016 };

/* Decode the authenticated English ST 2.1 SWOOSH.IMG executable. */
int csb_st_swoosh_decode(const uint8_t *source, size_t size,
                         uint8_t *pixels, size_t capacity);
/* Return the next native Setcolor or Vsync operation. The cursor starts at 0.
 * A zero word terminates the sequence. Vsync count is the word plus one. */
int csb_st_swoosh_event(const uint8_t *source, size_t size, size_t *cursor,
                        int *color_index, uint16_t *value);

#endif
