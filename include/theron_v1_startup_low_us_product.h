#ifndef THERON_V1_STARTUP_LOW_US_PRODUCT_H
#define THERON_V1_STARTUP_LOW_US_PRODUCT_H
#include "theron_v1_startup_low_us_bat_next.h"
static inline bool lub_product_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 return sp==0xe5u && lub_frame(b,3) && b->mpr[5]==0x70u &&
  lub_word(b,0x21e6u,0xd9eeu) &&
  (lub_word(b,0x21e9u,0xd98bu) || lub_word(b,0x21e9u,0xd9a1u) ||
   lub_word(b,0x21e9u,0xd9c9u)) &&
  lub_eq(b,0xd9ecu,0x20u) && lub_word(b,0xd9edu,0x59bbu);
}
#endif
