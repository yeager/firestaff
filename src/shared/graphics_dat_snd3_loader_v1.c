/*
 * graphics_dat_snd3_loader_v1.c — Pass 51.
 *
 * Bounded loader/probe support for the DM PC v3.4 English GRAPHICS.DAT
 * SND3 in-game SFX bank.  No runtime playback integration here.
 */

#include "graphics_dat_snd3_loader_v1.h"

#include "asset_find_by_hash.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>

static const unsigned short kSnd3Indices[V1_GRAPHICS_DAT_SND3_COUNT] = {
    671, 672, 673, 674, 675,
    677, 678, 679, 680, 681, 682, 683, 684, 685,
    687, 688, 689, 690, 691, 692, 693,
    701, 702, 703, 704, 705, 706, 707, 708, 709, 710, 711, 712
};

static const char* const kSnd3Labels[V1_GRAPHICS_DAT_SND3_COUNT] = {
    "Sound 00 (Falling item)",
    "Sound 01 (Switch)",
    "Sound 02 (Door)",
    "Sound 03 (Attack (Trolin - Stone Golem) - Touching Wall)",
    "Sound 04 (Exploding Fireball)",
    "Sound 05 (Falling and Dying)",
    "Sound 06 (Swallowing)",
    "Sound 07 (Champion Wounded 1)",
    "Sound 08 (Champion Wounded 2)",
    "Sound 09 (Champion Wounded 3)",
    "Sound 10 (Champion Wounded 4)",
    "Sound 11 (Exploding Spell)",
    "Sound 12 (Attack (Skeleton - Animated Armour - Party Slash))",
    "Sound 13 (Teleporting)",
    "Sound 14 (Running Into A Wall)",
    "Sound 15 (Attack (Pain Rat - Red Dragon))",
    "Sound 16 (Attack (Mummy - Ghost))",
    "Sound 17 (Attack (Screamer - Oitu))",
    "Sound 18 (Attack (Giant Scorpion))",
    "Sound 19 (Attack (Magenta Worm))",
    "Sound 20 (Attack (Giggler))",
    "Sound 21 (Move (Animated Armour))",
    "Sound 22 (Move (Giant Wasp - Couatl))",
    "Sound 23 (Move (Mummy - Trolin - Stone Golem - Giggler - Vexirk - Demon))",
    "Sound 24 (Blowing Horn Of Fear)",
    "Sound 25 (Move (Screamer - Rockpile - Magenta Worm - Pain Rat - Ruster - Giant Scorpion - Oitu))",
    "Sound 26 (Move (Swamp Slime - Water Elemental))",
    "Sound 27 (War Cry)",
    "Sound 28 (Attack (Rockpile))",
    "Sound 29 (Attack (Water Elemental))",
    "Sound 30 (Attack (Couatl))",
    "Sound 31 (Move (Red Dragon))",
    "Sound 32 (Move (Skeleton))"
};

const unsigned short* V1_GraphicsSnd3_ItemIndices(unsigned int* outCount) {
    if (outCount) *outCount = V1_GRAPHICS_DAT_SND3_COUNT;
    return kSnd3Indices;
}

static int v1_snd3_slot_for_index(unsigned int itemIndex) {
    unsigned int i;
    for (i = 0; i < V1_GRAPHICS_DAT_SND3_COUNT; ++i) {
        if (kSnd3Indices[i] == itemIndex) return (int)i;
    }
    return -1;
}

int V1_GraphicsSnd3_IsItemIndex(unsigned int itemIndex) {
    return v1_snd3_slot_for_index(itemIndex) >= 0;
}

const char* V1_GraphicsSnd3_ItemLabel(unsigned int itemIndex) {
    int slot = v1_snd3_slot_for_index(itemIndex);
    if (slot < 0) return "(not a DM PC v3.4 SND3 item)";
    return kSnd3Labels[slot];
}

static void set_err(char* dst, size_t cap, const char* msg) {
    size_t n;
    if (!dst || cap == 0) return;
    n = strlen(msg);
    if (n >= cap) n = cap - 1;
    memcpy(dst, msg, n);
    dst[n] = '\0';
}

static unsigned short le16(const unsigned char* p) {
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

static unsigned short be16(const unsigned char* p) {
    return (unsigned short)(((unsigned short)p[0] << 8) | p[1]);
}

/* The multilingual PC 3.4 file has the same first 713 items and 35 more. */
static int v1_snd3_item_count(unsigned int count) {
    return count == V1_GRAPHICS_DAT_ITEM_COUNT ||
        count == V1_GRAPHICS_DAT_MULTI_ITEM_COUNT;
}

int V1_GraphicsSnd3_ParseManifest(const char* graphicsDatPath,
                                  V1_GraphicsSnd3Manifest* outManifest,
                                  char* errMsg,
                                  size_t errMsgBytes) {
    uint8_t* fileData;
    size_t fileBytes;
    const unsigned char* hdr;
    unsigned short signature;
    unsigned short itemCount;
    const unsigned char* pComp;
    const unsigned char* pDecomp;
    const unsigned char* pAttrs;
    unsigned int i;
    unsigned long cur;

    if (!graphicsDatPath || !outManifest) {
        set_err(errMsg, errMsgBytes, "null argument");
        return 0;
    }
    memset(outManifest, 0, sizeof(*outManifest));

    fileData = NULL;
    fileBytes = 0u;
    if (!asset_read_path_alloc(graphicsDatPath, &fileData, &fileBytes) ||
        !fileData || fileBytes > (size_t)ULONG_MAX) {
        set_err(errMsg, errMsgBytes, "cannot open GRAPHICS.DAT");
        return 0;
    }
    if (fileBytes < V1_GRAPHICS_DAT_HEADER_BYTES) {
        free(fileData);
        set_err(errMsg, errMsgBytes, "file too small to be DM PC v3.4 GRAPHICS.DAT");
        return 0;
    }

    hdr = fileData;

    signature = le16(hdr + 0);
    itemCount = le16(hdr + 2);
    if (signature != V1_GRAPHICS_DAT_SIGNATURE ||
        !v1_snd3_item_count(itemCount)) {
        free(fileData);
        set_err(errMsg, errMsgBytes, "not a DM PC v3.4 GRAPHICS.DAT (signature/count mismatch)");
        return 0;
    }

    outManifest->signature = signature;
    outManifest->itemCount = itemCount;
    outManifest->headerBytes = 4u + 8u * itemCount;
    outManifest->fileBytes = (unsigned long)fileBytes;

    pComp = hdr + 4;
    pDecomp = pComp + 2u * itemCount;
    pAttrs = pDecomp + 2u * itemCount;

    cur = outManifest->headerBytes;
    if (cur > (unsigned long)fileBytes) {
        free(fileData);
        set_err(errMsg, errMsgBytes, "GRAPHICS.DAT header is truncated");
        return 0;
    }
    for (i = 0; i < itemCount; ++i) {
        unsigned int comp = le16(pComp + 2u * i);
        int sndSlot = v1_snd3_slot_for_index(i);
        if (sndSlot >= 0) {
            V1_GraphicsSnd3Item* it = &outManifest->items[sndSlot];
            unsigned char first4[4];
            it->itemIndex = i;
            it->soundOrdinal = (unsigned int)sndSlot;
            it->fileOffset = cur;
            it->itemBytes = comp;
            it->decompressedBytes = le16(pDecomp + 2u * i);
            it->attr0 = le16(pAttrs + 4u * i + 0);
            it->attr1 = le16(pAttrs + 4u * i + 2);

            if (comp < 2 || cur + comp > (unsigned long)fileBytes) {
                free(fileData);
                set_err(errMsg, errMsgBytes, "SND3 item has invalid size/offset");
                return 0;
            }
            if (comp < 4u) {
                free(fileData);
                set_err(errMsg, errMsgBytes, "SND3 item prefix is truncated");
                return 0;
            }
            memcpy(first4, fileData + cur, sizeof(first4));
            it->declaredSampleCount = be16(first4);
            if (it->declaredSampleCount + 2u > it->itemBytes) {
                free(fileData);
                set_err(errMsg, errMsgBytes, "SND3 sample count exceeds item size");
                return 0;
            }
            it->trailingBytes = it->itemBytes - 2u - it->declaredSampleCount;
            if (it->trailingBytes > 3u) {
                free(fileData);
                set_err(errMsg, errMsgBytes, "SND3 trailing byte count exceeds dmweb 0..3 bound");
                return 0;
            }
        }
        cur += comp;
    }

    if (cur != (unsigned long)fileBytes) {
        free(fileData);
        set_err(errMsg, errMsgBytes, "GRAPHICS.DAT item size sum does not match file size");
        return 0;
    }

    free(fileData);
    return 1;
}

int V1_GraphicsSnd3_DecodeItem(const char* graphicsDatPath,
                               const V1_GraphicsSnd3Manifest* manifest,
                               unsigned int itemIndex,
                               V1_GraphicsSnd3Buffer* outBuffer,
                               char* errMsg,
                               size_t errMsgBytes) {
    int slot;
    const V1_GraphicsSnd3Item* it;
    uint8_t* fileData = NULL;
    size_t fileBytes = 0u;

    if (!graphicsDatPath || !manifest || !outBuffer) {
        set_err(errMsg, errMsgBytes, "null argument");
        return 0;
    }
    memset(outBuffer, 0, sizeof(*outBuffer));

    slot = v1_snd3_slot_for_index(itemIndex);
    if (slot < 0) {
        set_err(errMsg, errMsgBytes, "itemIndex is not a DM PC v3.4 SND3 item");
        return 0;
    }
    it = &manifest->items[slot];
    if (it->itemIndex != itemIndex || it->itemBytes < 2) {
        set_err(errMsg, errMsgBytes, "manifest missing requested SND3 item");
        return 0;
    }

    outBuffer->samples = (unsigned char*)malloc(it->declaredSampleCount ? it->declaredSampleCount : 1u);
    if (!outBuffer->samples) {
        set_err(errMsg, errMsgBytes, "out of memory (sample buffer)");
        return 0;
    }

    if (!asset_read_path_alloc(graphicsDatPath, &fileData, &fileBytes) ||
        !fileData || it->fileOffset > fileBytes ||
        fileBytes - it->fileOffset < 2u ||
        it->declaredSampleCount > fileBytes - it->fileOffset - 2u) {
        free(fileData);
        V1_GraphicsSnd3_FreeBuffer(outBuffer);
        set_err(errMsg, errMsgBytes, "cannot open GRAPHICS.DAT");
        return 0;
    }
    memcpy(outBuffer->samples, fileData + it->fileOffset + 2u,
           it->declaredSampleCount);
    free(fileData);

    outBuffer->itemIndex = itemIndex;
    outBuffer->soundOrdinal = it->soundOrdinal;
    outBuffer->declaredSampleCount = it->declaredSampleCount;
    outBuffer->decodedSampleCount = it->declaredSampleCount;
    outBuffer->sampleRateHz = V1_GRAPHICS_DAT_SND3_SAMPLE_RATE_HZ;
    return 1;
}

void V1_GraphicsSnd3_FreeBuffer(V1_GraphicsSnd3Buffer* buffer) {
    if (!buffer) return;
    free(buffer->samples);
    buffer->samples = 0;
    buffer->declaredSampleCount = 0;
    buffer->decodedSampleCount = 0;
}

int V1_GraphicsSnd3_BorrowItemFromMemory(const unsigned char* bank, size_t bytes, unsigned int itemIndex, V1_GraphicsSnd3View* out)
{
    size_t cursor, selected=0; unsigned length=0, items;
    if (!out) return 0;
    memset(out,0,sizeof(*out));
    if (!bank || bytes<4 || le16(bank)!=0x8001 || !v1_snd3_item_count(items=le16(bank+2)) ||
        bytes<(cursor=4u+8u*items) || !V1_GraphicsSnd3_IsItemIndex(itemIndex)) return 0;
    for (unsigned i=0;i<items;i++) {
        unsigned n=le16(bank+4+2*i);
        if (cursor>bytes || n>bytes-cursor) return 0;
        if (i==itemIndex) { selected=cursor; length=n; }
        cursor+=n;
    }
    if (cursor!=bytes || !selected || length<4) return 0;
    unsigned n=((unsigned)bank[selected]<<8)|bank[selected+1];
    if (!n || n>length-2 || length-2-n>3) return 0;
    out->samples=bank+selected+2;out->count=n;return 1;
}
int V1_GraphicsSnd3_SoundBlasterByte(unsigned char sample, int source_volume, unsigned char* out)
{
    /* IO.C F0709/F0060:3832-3842,3787-3812 sends unsigned PCM at6000 Hz.
     * IBMIO.C F8122:2055 dispatches Sound Blaster to F8120. F8120:1970-1976
     * converts to signed eight-bit, arithmetic-shifts by3-volume, then adds
     *128. Express the negative floor division without signed-shift UB or
     * implementation-defined signed-char conversion. I34E source rows admit
     * volumes -1..3, including the inclusive SoftDistance endpoint. */
    if (!out || source_volume < -1 || source_volume > 3) return 0;
    int v=(int)sample-128, divisor=1<<(3-source_volume);
    int attenuated=v>=0 ? v/divisor : -((-v+divisor-1)/divisor);
    *out=(unsigned char)(attenuated+128);return 1;
}
int V1_GraphicsSnd3_RenderSoundBlasterPcm(const V1_GraphicsSnd3View* source, int source_volume,
    float* samples, size_t capacity, size_t* count)
{
    if (!count) return 0;
    *count=0;
    if (!source || !source->samples || !source->count || source->count>65535 ||
        source_volume < -1 || source_volume > 3) return 0;
    size_t n=((size_t)source->count*22050+5999)/6000;
    if (!samples || capacity<n) return 0;
    for(size_t i=0;i<n;i++) {
        /* Quantize BEFORE host interpolation, not a gain on resampled PCM. */
        double position=(double)i*6000.0/22050.0;
        size_t base=(size_t)position, next=base+1;
        double fraction=position-(double)base;
        if(base>=source->count)base=source->count-1;
        if(next>=source->count)next=source->count-1;
        unsigned char a,b;
        if(!V1_GraphicsSnd3_SoundBlasterByte(source->samples[base],source_volume,&a)||
           !V1_GraphicsSnd3_SoundBlasterByte(source->samples[next],source_volume,&b))return 0;
        double va=((int)a-128)/128.0,vb=((int)b-128)/128.0;
        samples[i]=(float)(va+(vb-va)*fraction);
    }
    *count=n;return 1;
}
