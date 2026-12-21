#ifndef COMPILE_H
#include "COMPILE.H"
#endif
#include <stdlib.h>
#include <string.h>
#include "memory_graphics_dat_header_pc34_compat.h"
#include "memory_graphics_dat_metadata_pc34_compat.h"

#define GRAPHICS_DAT_NEW_FORMAT_MASK 0x8000u
#define GRAPHICS_DAT_NEW_FORMAT_ID_MASK 0x7FFFu

/* F0479 uses the same bounded cursor for file and immutable archive data.
 * The file cursor is private to this header transaction. */
typedef struct GraphicsDatHeaderReader {
        struct MemoryGraphicsDatState_Compat *state;
        long position;
} GraphicsDatHeaderReader;

static int graphics_header_seek(GraphicsDatHeaderReader *reader,
                                long offset, int origin) {
        long position;
        if (!reader || !reader->state) return -1;
        if (origin == SEEK_END) {
                if (offset > 0 || offset < -reader->state->fileSize) return -1;
                position = reader->state->fileSize + offset;
        } else if (origin == SEEK_SET) {
                position = offset;
        } else {
                return -1;
        }
        if (position < 0 || position > reader->state->fileSize) return -1;
        if (!reader->state->memoryData &&
            (!reader->state->file ||
             fseek(reader->state->file, position, SEEK_SET) != 0)) return -1;
        reader->position = position;
        return 0;
}

static size_t graphics_header_read(GraphicsDatHeaderReader *reader,
                                   void *destination, size_t count) {
        size_t actual;
        if (!reader || !reader->state || reader->position < 0 ||
            reader->position > reader->state->fileSize ||
            count > (size_t)(reader->state->fileSize - reader->position)) return 0;
        if (reader->state->memoryData) {
                memcpy(destination, reader->state->memoryData + reader->position, count);
                actual = count;
        } else if (reader->state->file) {
                actual = fread(destination, 1, count, reader->state->file);
        } else {
                return 0;
        }
        reader->position += (long)actual;
        return actual;
}

static int read_u16_le(GraphicsDatHeaderReader* file, unsigned short* outValue) {
        unsigned char bytes[2];


        if (graphics_header_read(file, bytes, 2) != 2) {
                return 0;
        }
        *outValue = (unsigned short)(bytes[0] | ((unsigned short)bytes[1] << 8));
        return 1;
}

static int read_u16_be(GraphicsDatHeaderReader* file, unsigned short* outValue) {
        unsigned char bytes[2];


        if (graphics_header_read(file, bytes, 2) != 2) {
                return 0;
        }
        *outValue = (unsigned short)(((unsigned short)bytes[0] << 8) | bytes[1]);
        return 1;
}

static int read_u16_ordered(GraphicsDatHeaderReader* file,
                            unsigned short* outValue,
                            int bigEndian) {
        return bigEndian ? read_u16_be(file, outValue)
                         : read_u16_le(file, outValue);
}

static int read_u16_array(GraphicsDatHeaderReader* file,
                          unsigned short* outValues,
                          unsigned short count,
                          int bigEndian) {
        unsigned short i;


        for (i = 0; i < count; i++) {
                if (!read_u16_ordered(file, &outValues[i], bigEndian)) {
                        return 0;
                }
        }
        return 1;
}

static int read_width_height_array(GraphicsDatHeaderReader* file,
                                   struct GraphicWidthHeight_Compat* outValues,
                                   unsigned short count,
                                   int bigEndian) {
        unsigned short i;


        for (i = 0; i < count; i++) {
                if (!read_u16_ordered(file, &outValues[i].Width, bigEndian) ||
                    !read_u16_ordered(file, &outValues[i].Height, bigEndian)) {
                        return 0;
                }
        }
        return 1;
}

static int legacy_graphics_dat_extent_matches(GraphicsDatHeaderReader* file,
                                              unsigned short graphicCount,
                                              int bigEndian,
                                              long actualFileSize) {
        unsigned short i;
        unsigned short compressedByteCount;
        long expectedFileSize;

        if (file == 0 || graphicCount == 0) {
                return 0;
        }
        expectedFileSize = (long)sizeof(short) +
            (long)graphicCount * (long)(sizeof(short) * 2);
        if (expectedFileSize > actualFileSize ||
            graphics_header_seek(file, (long)sizeof(short), SEEK_SET) != 0) {
                return 0;
        }
        for (i = 0; i < graphicCount; ++i) {
                if (!read_u16_ordered(file, &compressedByteCount, bigEndian) ||
                    compressedByteCount > actualFileSize - expectedFileSize) {
                        return 0;
                }
                expectedFileSize += compressedByteCount;
        }
        return expectedFileSize == actualFileSize;
}

void F0479_MEMORY_FreeGraphicsDatHeader_Compat(
struct MemoryGraphicsDatHeader_Compat* header FINAL_SEPARATOR
{
        free(header->compressedByteCounts);
        free(header->decompressedByteCounts);
        free(header->widthHeight);
        memset(header, 0, sizeof(*header));
}

static int parse_graphics_dat_header_from_open_state(
struct MemoryGraphicsDatState_Compat* state SEPARATOR
struct MemoryGraphicsDatHeader_Compat* header FINAL_SEPARATOR
{
        GraphicsDatHeaderReader reader = { state, 0 };
        unsigned short signatureOrCount;
        unsigned short littleEndianCount;
        unsigned short bigEndianCount;
        unsigned short i;
        int bigEndian = 0;
        int littleEndianExtentMatches;
        int bigEndianExtentMatches;
        long actualFileSize;
        if (graphics_header_seek(&reader, 0, SEEK_SET) != 0) {
                F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                return 0;
        }
        if (!read_u16_le(&reader, &signatureOrCount)) {
                F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                return 0;
        }
        /* ReDMCSB MEMORY.C F0479 reads platform-native GRAPHICS.DAT tables.
         * PC DM1 stores the new-format marker as little-endian 0x8001
         * (`01 80`), while the verified CSB PC media stores the same marker
         * big-endian (`80 01`). Normalize both forms here so M11's shared V1
         * asset loader can bind CSB graphics without inventing a second path. */
        if (signatureOrCount == 0x0180u) {
                signatureOrCount = 0x8001u;
                bigEndian = 1;
        }
        if ((signatureOrCount & GRAPHICS_DAT_NEW_FORMAT_MASK) != 0) {
                header->format = (int)(signatureOrCount & GRAPHICS_DAT_NEW_FORMAT_ID_MASK);
                if ((header->format != 1) ||
                    !read_u16_ordered(&reader,
                                      &header->graphicCount,
                                      bigEndian)) {
                        F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                        return 0;
                }
        } else {
                /* Legacy CSB archives have no 0x8001 marker. Select the byte
                 * order only when its size table reaches the real file end. */
                if (graphics_header_seek(&reader, 0, SEEK_END) != 0 ||
                    (actualFileSize = reader.position) < (long)sizeof(short)) {
                        F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                        return 0;
                }
                littleEndianCount = signatureOrCount;
                bigEndianCount = (unsigned short)(((signatureOrCount & 0x00ffu) << 8) |
                                                   ((signatureOrCount & 0xff00u) >> 8));
                littleEndianExtentMatches = legacy_graphics_dat_extent_matches(
                    &reader, littleEndianCount, 0, actualFileSize);
                bigEndianExtentMatches = legacy_graphics_dat_extent_matches(
                    &reader, bigEndianCount, 1, actualFileSize);
                if (littleEndianExtentMatches == bigEndianExtentMatches) {
                        F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                        return 0;
                }
                bigEndian = bigEndianExtentMatches;
                header->format = 0;
                header->graphicCount = bigEndian ? bigEndianCount : littleEndianCount;
                if (graphics_header_seek(&reader, (long)sizeof(short), SEEK_SET) != 0) {
                        F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                        return 0;
                }
        }
        /* An empty archive has no last entry, so the fileSize computation
         * below would index compressedByteCounts[graphicCount - 1] at -1 and
         * pass 0xFFFFFFFF to F0467 as the graphic index. The legacy path
         * already rejects this via legacy_graphics_dat_extent_matches; the
         * format-1 path reads graphicCount straight from the file, so reject
         * it here for both. calloc(0, n) may also return a non-NULL pointer,
         * so the allocation check below cannot stand in for this. */
        if (header->graphicCount == 0) {
                F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                return 0;
        }
        header->compressedByteCounts = (unsigned short*)calloc(header->graphicCount, sizeof(unsigned short));
        header->decompressedByteCounts = (unsigned short*)calloc(header->graphicCount, sizeof(unsigned short));
        header->widthHeight = (struct GraphicWidthHeight_Compat*)calloc(header->graphicCount, sizeof(struct GraphicWidthHeight_Compat));
        if ((header->compressedByteCounts == 0) || (header->decompressedByteCounts == 0) || (header->widthHeight == 0)) {
                F0479_MEMORY_FreeGraphicsDatHeader_Compat(header);
                F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                return 0;
        }
        if (!read_u16_array(&reader,
                            header->compressedByteCounts,
                            header->graphicCount,
                            bigEndian)
         || !read_u16_array(&reader,
                            header->decompressedByteCounts,
                            header->graphicCount,
                            bigEndian)) {
                F0479_MEMORY_FreeGraphicsDatHeader_Compat(header);
                F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                return 0;
        }
        if (header->format == 1) {
                if (!read_width_height_array(&reader,
                                             header->widthHeight,
                                             header->graphicCount,
                                             bigEndian)) {
                        F0479_MEMORY_FreeGraphicsDatHeader_Compat(header);
                        F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                        return 0;
                }
        } else {
                for (i = 0; i < header->graphicCount; i++) {
                        long offset = F0467_MEMORY_GetGraphicOffset_Compat(
                            header->format,
                            header->graphicCount,
                            header->compressedByteCounts,
                            i);
                        if ((graphics_header_seek(&reader, offset, SEEK_SET) != 0)
                         || !read_u16_ordered(&reader,
                                              &header->widthHeight[i].Width,
                                              bigEndian)
                         || !read_u16_ordered(&reader,
                                              &header->widthHeight[i].Height,
                                              bigEndian)) {
                                F0479_MEMORY_FreeGraphicsDatHeader_Compat(header);
                                F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state);
                                return 0;
                        }
                }
        }
        header->fileSize = F0467_MEMORY_GetGraphicOffset_Compat(
            header->format,
            header->graphicCount,
            header->compressedByteCounts,
            (unsigned int)(header->graphicCount - 1))
            + header->compressedByteCounts[header->graphicCount - 1];
        if (!F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(state)) {
                F0479_MEMORY_FreeGraphicsDatHeader_Compat(header);
                return 0;
        }
        return 1;
}

int F0479_MEMORY_LoadGraphicsDatHeader_Compat(
const char*                          path   SEPARATOR
struct MemoryGraphicsDatState_Compat* state SEPARATOR
struct MemoryGraphicsDatHeader_Compat* header FINAL_SEPARATOR
{
        memset(header, 0, sizeof(*header));
        if (!F0477_MEMORY_OpenGraphicsDat_CPSDF_Compat(path, state)) {
                return 0;
        }
        return parse_graphics_dat_header_from_open_state(state, header);
}

int F0479_MEMORY_LoadGraphicsDatHeader_FromBuffer_Compat(
const unsigned char *data SEPARATOR
long size SEPARATOR
struct MemoryGraphicsDatState_Compat* state SEPARATOR
struct MemoryGraphicsDatHeader_Compat* header FINAL_SEPARATOR
{
        memset(header, 0, sizeof(*header));
        if (!F0477_MEMORY_OpenGraphicsDat_FromBuffer_Compat(data, size, state)) {
                return 0;
        }
        return parse_graphics_dat_header_from_open_state(state, header);
}
