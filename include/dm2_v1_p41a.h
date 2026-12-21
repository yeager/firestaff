#ifndef FIRESTAFF_DM2_V1_P41A_H
#define FIRESTAFF_DM2_V1_P41A_H
#include <stddef.h>
#include <stdint.h>
/* On success the caller owns *out and releases it with free(). */
int dm2_v1_p41a_depack(const uint8_t *input, size_t size,
                       uint8_t **out, size_t *out_size);
#endif
