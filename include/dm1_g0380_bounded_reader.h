#ifndef DM1_G0380_BOUNDED_READER_H
#define DM1_G0380_BOUNDED_READER_H
#include <stddef.h>
#include <stdint.h>
enum DM1G0380AddressMode { DM1_G0380_ADDRESS_UNBOUND=0, DM1_G0380_GROUP_INDEX_ONLY=1, DM1_G0380_ENCODED_TYPE_INDEX=2 };
enum DM1G0380NativeEndian { DM1_G0380_ENDIAN_UNBOUND=0, DM1_G0380_NATIVE_LE=1, DM1_G0380_NATIVE_BE=2 };
typedef struct DM1G0380RawPool {
    const uint8_t *bytes;
    size_t byteCount;
    int recordCount, stride;
} DM1G0380RawPool;
typedef struct DM1G0380ReadReceipt {
    uint16_t numericThing;
    int supported, allowed, derivedType, poolType, recordIndex;
    size_t nativeByteOffset, canonicalByteOffset;
} DM1G0380ReadReceipt;
/* Pure DUNGEON.C F0139 source-bug byte lookup. Returns1 for a known byte,
 * INCLUDING known not-allowed values0..255,0 for unavailable/invalid input.
 * Separate contract: never weakens the public strict C04 F0139 API. */
int dm1_g0380_read_allowed(const DM1G0380RawPool pools[16],uint16_t numericThing,
    int addressMode,int nativeEndian,const uint8_t *allowedTypes,size_t allowedCount,
    DM1G0380ReadReceipt *out);
#endif
