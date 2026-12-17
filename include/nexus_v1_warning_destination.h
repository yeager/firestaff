#ifndef NEXUS_V1_WARNING_DESTINATION_H
#define NEXUS_V1_WARNING_DESTINATION_H

#include <stdint.h>

/* FUN_06022898 reads a big-endian descriptor. The caller supplies its first
 * 20 bytes from emulated memory and the original SH register values. */
uint32_t nexus_v1_warning_destination(const uint8_t descriptor[20],
                                      uint32_t x, uint32_t y);

#endif
