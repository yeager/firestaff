#include "dm1_g0380_bounded_reader.h"
#include <string.h>
int dm1_g0380_read_allowed(const DM1G0380RawPool pools[16],uint16_t numericThing,
    int addressMode,int nativeEndian,const uint8_t *allowedTypes,size_t allowedCount,
    DM1G0380ReadReceipt *out)
{
    static const int strides[16]={4,6,4,8,16,4,4,4,4,8,4,0,0,0,8,4};
    const DM1G0380RawPool *pool;
    DM1G0380ReadReceipt r;
    size_t bytes,offset;
    memset(&r,0,sizeof(r));r.numericThing=numericThing;r.derivedType=-1;r.poolType=-1;
    if(!out)return 0;
    *out=r;
    if(!pools||(addressMode!=DM1_G0380_GROUP_INDEX_ONLY&&addressMode!=DM1_G0380_ENCODED_TYPE_INDEX)||
       (nativeEndian!=DM1_G0380_NATIVE_LE&&nativeEndian!=DM1_G0380_NATIVE_BE)||
       allowedCount>16||(!allowedTypes&&allowedCount))return 0;
    /* MEDIA001 ST10 ignores Thing category; MEDIA227 ST11+ follows F0156.
     * Cell bits never affect native ThingData addressing. */
    r.poolType=addressMode==DM1_G0380_GROUP_INDEX_ONLY?4:(numericThing>>10)&15;
    r.recordIndex=numericThing&1023;pool=pools+r.poolType;*out=r;
    if(pool->recordCount<0||pool->recordCount>1024||pool->stride!=strides[r.poolType]||pool->stride==0)return 0;
    bytes=(size_t)pool->recordCount*(size_t)pool->stride;
    if(bytes!=pool->byteCount||(!pool->bytes&&bytes))return 0;
    /* DEFS.H GROUP.Type is native BYTE offset4, even if a stale typed
     * pointer crosses into the next raw record. Bound against the WHOLE
     * authenticated pool, never perform an out-of-record host GROUP cast. */
    r.nativeByteOffset=(size_t)r.recordIndex*(size_t)pool->stride+4u;
    offset=r.nativeByteOffset;
    /* copy_tail_thing_bytes: C04 Type/Cells and C14 KE/Attack are real
     * bytes, not WORDs; inverse native-BE mapping must exempt them. */
    if(nativeEndian==DM1_G0380_NATIVE_BE&&r.poolType!=4&&r.poolType!=14)offset^=1u;
    r.canonicalByteOffset=offset;*out=r;
    if(offset>=bytes||!pool->bytes)return 0;
    r.derivedType=pool->bytes[offset];r.supported=1;
    for(size_t i=0;i<allowedCount;i++)if(allowedTypes[i]==r.derivedType){r.allowed=1;break;}
    *out=r;return 1;
}
