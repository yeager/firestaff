#ifndef THERON_V1_STARTUP_TIMER_SOURCE_H
#define THERON_V1_STARTUP_TIMER_SOURCE_H

#include "theron_v1_rng_source.h"

/* $464A (US $4650) reads $28B7 twice. An interrupt may occur between
 * the reads. The caller supplies both observed bytes in source order. */
void theron_v1_source_rng_seed_samples(Theron_V1_RngState *state,
                                       uint8_t first, uint8_t second);

#endif
