#ifndef CSB_V1_NATIVE_GROUP_TYPES_PC34_COMPAT_H
#define CSB_V1_NATIVE_GROUP_TYPES_PC34_COMPAT_H

#include <stdint.h>

#define CSB_V1_NATIVE_GROUP_CAP 110

typedef struct {
    uint16_t slot;
    uint8_t bytes[16];
} CSB_V1_NativeGroupRecord;

typedef struct {
    uint16_t count;
    uint16_t capacity;
    CSB_V1_NativeGroupRecord records[CSB_V1_NATIVE_GROUP_CAP];
} CSB_V1_NativeGroupTable;

#endif
