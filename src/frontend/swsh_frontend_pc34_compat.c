#include "swsh_frontend_pc34_compat.h"
#include "lzexe_unpack_v091.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static unsigned int swsh_le16(const unsigned char* p) {
        return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static void swsh_put_pixel(unsigned char* bitmap,
                           unsigned int pixelOffset,
                           unsigned int color) {
        unsigned char* b = bitmap + (pixelOffset >> 1);
        if ((pixelOffset & 1u) == 0u) {
                *b = (unsigned char)((*b & 0x0fu) | ((color & 0x0fu) << 4));
        } else {
                *b = (unsigned char)((*b & 0xf0u) | (color & 0x0fu));
        }
}

static unsigned int swsh_get_pixel(const unsigned char* bitmap,
                                   unsigned int pixelOffset) {
        unsigned char b = bitmap[pixelOffset >> 1];
        return (pixelOffset & 1u) == 0u ? ((unsigned int)b >> 4) & 0x0fu
                                        : (unsigned int)b & 0x0fu;
}

static int swsh_fill_pixels(unsigned char* bitmap,
                            unsigned int pixelOffset,
                            unsigned int pixelCount,
                            unsigned int color,
                            unsigned int totalPixels) {
        unsigned int i;
        if (pixelOffset > totalPixels || pixelCount > totalPixels - pixelOffset) return 0;
        for (i = 0u; i < pixelCount; ++i) {
                swsh_put_pixel(bitmap, pixelOffset + i, color);
        }
        return 1;
}

static int swsh_copy_raw_nibbles(const unsigned char* source,
                                 unsigned int sourceBytes,
                                 unsigned int sourceOffset,
                                 unsigned char* bitmap,
                                 unsigned int pixelOffset,
                                 unsigned int pixelCount,
                                 unsigned int totalPixels) {
        unsigned int i;
        if (pixelOffset > totalPixels || pixelCount > totalPixels - pixelOffset) return 0;
        if (sourceOffset > sourceBytes || ((pixelCount + 1u) >> 1) > sourceBytes - sourceOffset) return 0;
        for (i = 0u; i < pixelCount; ++i) {
                unsigned char b = source[sourceOffset + (i >> 1)];
                unsigned int color = (i & 1u) == 0u ? ((unsigned int)b >> 4) & 0x0fu
                                                    : (unsigned int)b & 0x0fu;
                swsh_put_pixel(bitmap, pixelOffset + i, color);
        }
        return 1;
}

static int swsh_copy_previous_line(unsigned char* bitmap,
                                   unsigned int pixelOffset,
                                   unsigned int pixelCount,
                                   unsigned int width,
                                   unsigned int totalPixels) {
        unsigned int i;
        if (pixelOffset < width) return 0;
        if (pixelOffset > totalPixels || pixelCount > totalPixels - pixelOffset) return 0;
        for (i = 0u; i < pixelCount; ++i) {
                swsh_put_pixel(bitmap,
                               pixelOffset + i,
                               swsh_get_pixel(bitmap, pixelOffset - width + i));
        }
        return 1;
}

static int swsh_expand_logo_to_bitmap_bounded(const unsigned char* graphic,
                                              unsigned int graphicBytes,
                                              unsigned char* bitmap,
                                              unsigned int* outPixelsWritten) {
        unsigned int width;
        unsigned int height;
        unsigned int evenWidth;
        unsigned int totalPixels;
        unsigned int pos = 4u;
        unsigned int dst = 0u;

        if (outPixelsWritten) *outPixelsWritten = 0u;
        if (!graphic || !bitmap || graphicBytes < 4u) return 0;
        width = swsh_le16(graphic);
        height = swsh_le16(graphic + 2u);
        if (width == 0u || height == 0u || width > 320u || height > 200u) return 0;
        evenWidth = (width + 1u) & ~1u;
        if (height > 0xffffffffu / evenWidth) return 0;
        totalPixels = evenWidth * height;

        /* ReDMCSB PC/I34E source lock:
         * - SWSH.C:2999-3002 expands G8187_Graphic_FTLLogo and copies
         *   320-pixel rows to the screen.
         * - IMAGE2.C:120-337 is the C01_SWOOSH IMG2 decoder; for the
         *   320x200 logo the same-stride branch at IMAGE2.C:294-336 is used.
         * - IMAGE4.C:7-154 defines the packed-nibble write/fill/raw-copy
         *   helpers mirrored below. */
        memset(bitmap, 0, (totalPixels + 1u) >> 1);
        while (dst < totalPixels) {
                unsigned int command;
                unsigned int color;
                unsigned int count;
                if (pos >= graphicBytes) return 0;
                command = graphic[pos++];
                color = command & 0x0fu;
                if ((command & 0x80u) == 0u) {
                        count = (command >> 4) + 1u;
                        if (!swsh_fill_pixels(bitmap, dst, count, color, totalPixels)) return 0;
                        dst += count;
                        continue;
                }
                if ((command & 0x40u) == 0u) {
                        if (pos >= graphicBytes) return 0;
                        count = (unsigned int)graphic[pos++] + 1u;
                } else {
                        if (pos + 1u >= graphicBytes) return 0;
                        count = (((unsigned int)graphic[pos] << 8) | (unsigned int)graphic[pos + 1u]) + 1u;
                        pos += 2u;
                }
                switch (command & 0x30u) {
                case 0x00u:
                        if (!swsh_fill_pixels(bitmap, dst, count, color, totalPixels)) return 0;
                        dst += count;
                        break;
                case 0x10u:
                        if ((count & 1u) != 0u) {
                                if (!swsh_fill_pixels(bitmap, dst, 1u, color, totalPixels)) return 0;
                                dst++;
                                count--;
                        }
                        if (!swsh_copy_raw_nibbles(graphic, graphicBytes, pos, bitmap, dst, count, totalPixels)) return 0;
                        pos += count >> 1;
                        dst += count;
                        break;
                case 0x30u:
                        if (!swsh_copy_previous_line(bitmap, dst, count, evenWidth, totalPixels)) return 0;
                        dst += count;
                        if (!swsh_fill_pixels(bitmap, dst, 1u, color, totalPixels)) return 0;
                        dst++;
                        break;
                default:
                        return 0;
                }
        }
        if (outPixelsWritten) *outPixelsWritten = dst;
        return 1;
}

void SWSH_Compat_ExpandLogoToBitmap(const unsigned char* graphic,
                                     unsigned char* bitmap)
{
        (void)swsh_expand_logo_to_bitmap_bounded(graphic, 65536u, bitmap, 0);
}

static int swsh_logo_shape_matches_source(const unsigned char* payload,
                                          unsigned int payloadBytes) {
        unsigned char packed[32000];
        unsigned int pixels = 0u;
        unsigned int i;
        unsigned int x;
        unsigned int y;
        unsigned int nonzero = 0u;
        unsigned int firstRow = 200u;
        unsigned int lastRow = 0u;
        unsigned int firstCol = 320u;
        unsigned int lastCol = 0u;

        if (!payload || payloadBytes < 4u) return 0;
        if (swsh_le16(payload) != 320u || swsh_le16(payload + 2u) != 200u) return 0;
        if (!swsh_expand_logo_to_bitmap_bounded(payload, payloadBytes, packed, &pixels)) return 0;
        if (pixels != 320u * 200u) return 0;
        for (i = 0u; i < 320u * 200u; ++i) {
                unsigned int color = swsh_get_pixel(packed, i);
                if (color == 0u) continue;
                x = i % 320u;
                y = i / 320u;
                nonzero++;
                if (y < firstRow) firstRow = y;
                if (y > lastRow) lastRow = y;
                if (x < firstCol) firstCol = x;
                if (x > lastCol) lastCol = x;
        }
        return nonzero >= 8000u && nonzero <= 12000u &&
               firstRow >= 45u && firstRow <= 60u &&
               lastRow >= 160u && lastRow <= 180u &&
               firstCol >= 15u && firstCol <= 35u &&
               lastCol >= 250u && lastCol <= 280u;
}

static const unsigned char* swsh_find_logo_in_unpacked_bytes(const unsigned char* data,
                                                             unsigned int dataBytes) {
        unsigned int i;
        if (!data || dataBytes < 4u) return 0;
        if ((unsigned int)(data[0] | (data[1] << 8)) == 320u &&
            (unsigned int)(data[2] | (data[3] << 8)) == 200u &&
            swsh_logo_shape_matches_source(data, dataBytes)) {
                return data;
        }
        for (i = 1u; i + 4u <= dataBytes; ++i) {
                if ((unsigned int)(data[i] | (data[i + 1u] << 8)) == 320u &&
                    (unsigned int)(data[i + 2u] | (data[i + 3u] << 8)) == 200u &&
                    swsh_logo_shape_matches_source(data + i, dataBytes - i)) {
                        return data + i;
                }
        }
        return 0;
}

int SWSH_Compat_FindLogoImagePayloadEx(const unsigned char* data,
                                       unsigned int dataBytes,
                                       SWSH_CompatLogoPayload* outPayload) {
        const unsigned char* payload;
        unsigned char* unpacked = 0;
        unsigned int unpackedBytes = 0u;
        if (!outPayload) return 0;
        memset(outPayload, 0, sizeof(*outPayload));
        payload = swsh_find_logo_in_unpacked_bytes(data, dataBytes);
        if (payload) {
                outPayload->payload = payload;
                return 1;
        }
        if (V1_LZEXE_UnpackLoadModule091(data, dataBytes, &unpacked, &unpackedBytes)) {
                payload = swsh_find_logo_in_unpacked_bytes(unpacked, unpackedBytes);
                if (payload) {
                        outPayload->payload = payload;
                        outPayload->ownedBytes = unpacked;
                        outPayload->ownedByteCount = unpackedBytes;
                        return 1;
                }
                free(unpacked);
        }
        return 0;
}

const unsigned char* SWSH_Compat_FindLogoImagePayload(const unsigned char* data,
                                                       unsigned int dataBytes) {
        SWSH_CompatLogoPayload payload;
        if (!SWSH_Compat_FindLogoImagePayloadEx(data, dataBytes, &payload)) return 0;
        if (payload.ownedBytes) {
                free(payload.ownedBytes);
                return 0;
        }
        return payload.payload;
}

void SWSH_Compat_ReleaseLogoImagePayload(SWSH_CompatLogoPayload* payload) {
        if (!payload) return;
        if (payload->ownedBytes) free(payload->ownedBytes);
        memset(payload, 0, sizeof(*payload));
}

static unsigned char SWSH_Compat_SwooshComponentToRgb8(unsigned int component) {
        static const unsigned char sourceUsed[8] = {
                0u, 36u, 125u, 146u, 164u, 190u, 219u, 255u
        };
        return sourceUsed[component & 7u];
}

void SWSH_Compat_ConvertPcSwooshRgbWordToRgb8(unsigned int colorValue,
                                              unsigned char outRgb[3]) {
        unsigned int r3, g3, b3;
        if (!outRgb) return;
        /* ReDMCSB SWSH.C:281-307 only animates 777, 555, 222, 770, and 000.
         * The F20E PC port displays those source words through the DM PC
         * palette curve, not a linear Atari-3-bit to VGA-DAC ramp: 222 is
         * the dark-grey swoosh step (125), 555 is light grey (190), and
         * 777 is white. */
        r3 = (colorValue >> 8) & 7u;
        g3 = (colorValue >> 4) & 7u;
        b3 =  colorValue       & 7u;
        outRgb[0] = SWSH_Compat_SwooshComponentToRgb8(r3);
        outRgb[1] = SWSH_Compat_SwooshComponentToRgb8(g3);
        outRgb[2] = SWSH_Compat_SwooshComponentToRgb8(b3);
}


typedef struct SWSH_CompatPaletteCommand {
        unsigned short word;
        unsigned int sourceLine;
} SWSH_CompatPaletteCommand;

static const SWSH_CompatPaletteCommand g_swsh_palette_commands[] = {
        {0x1777u, 282u}, {0x0001u, 283u}, {0x2777u, 284u}, {0x0001u, 285u},
        {0x3777u, 286u}, {0x0002u, 287u}, {0x4777u, 288u}, {0x0002u, 289u},
        {0x5777u, 290u}, {0x0003u, 291u}, {0x6777u, 292u}, {0x0003u, 293u},
        {0x7777u, 294u}, {0x0003u, 295u}, {0x8777u, 296u}, {0x9777u, 297u},
        {0xA555u, 298u}, {0xF777u, 299u}, {0x0003u, 300u}, {0x8000u, 301u},
        {0xB777u, 302u}, {0xC555u, 303u}, {0xD222u, 304u}, {0x0003u, 305u},
        {0xF770u, 306u}, {0xE770u, 307u}
};

/* ReDMCSB SWSH.C V0901005_SoundCommands. The Atari ST XBIOS Dosound()
 * stream programs PSG registers directly.  ff,n waits n VBlanks and ff,00
 * terminates.  Keep it as immutable source material so a startup caller
 * cannot turn the FTL swoosh into a marker, SND3 effect, or arbitrary tone. */
static const unsigned char g_swsh_atari_dosound_program[] = {
    0x08u, 0x10u, 0x09u, 0x10u, 0x0cu, 0x0du, 0x0du, 0x0du,
    0x06u, 0x1fu, 0x07u, 0x27u, 0xffu, 0x02u,
    0x06u, 0x1cu, 0xffu, 0x02u, 0x06u, 0x19u, 0xffu, 0x02u,
    0x06u, 0x16u, 0xffu, 0x02u, 0x06u, 0x13u, 0xffu, 0x02u,
    0x06u, 0x10u, 0xffu, 0x02u, 0x06u, 0x0cu, 0xffu, 0x02u,
    0x06u, 0x08u, 0xffu, 0x02u, 0x06u, 0x04u, 0xffu, 0x02u,
    0x06u, 0x00u, 0xffu, 0x02u, 0x0cu, 0x0au, 0x0du, 0x09u,
    0xffu, 0x00u
};

static unsigned int swsh_atari_dosound_fingerprint(const unsigned char* bytes,
                                                    unsigned int byte_count) {
    unsigned int hash = 2166136261u;
    unsigned int i;

    if (!bytes || byte_count == 0u) return 0u;
    for (i = 0u; i < byte_count; ++i) {
        hash ^= (unsigned int)bytes[i];
        hash *= 16777619u;
    }
    hash ^= byte_count;
    hash *= 16777619u;
    return hash ? hash : 1u;
}

const unsigned char* SWSH_Compat_GetAtariDosoundProgram(unsigned int* outByteCount) {
    if (outByteCount) {
        *outByteCount = (unsigned int)sizeof(g_swsh_atari_dosound_program);
    }
    return g_swsh_atari_dosound_program;
}

unsigned int SWSH_Compat_GetAtariDosoundProgramFingerprint(void) {
    return swsh_atari_dosound_fingerprint(g_swsh_atari_dosound_program,
                                          (unsigned int)sizeof(g_swsh_atari_dosound_program));
}

int SWSH_Compat_ValidateAtariDosoundProgram(const unsigned char* program,
                                            unsigned int byteCount) {
    return program != NULL &&
           byteCount == (unsigned int)sizeof(g_swsh_atari_dosound_program) &&
           swsh_atari_dosound_fingerprint(program, byteCount) ==
               SWSH_Compat_GetAtariDosoundProgramFingerprint() &&
           memcmp(program, g_swsh_atari_dosound_program, byteCount) == 0;
}

static const char* SWSH_Compat_SourceEventLine(SWSH_CompatSourceEventKind kind) {
        switch (kind) {
        case SWSH_COMPAT_SOURCE_EVENT_LOAD_LOGO_BITMAP:
                return "SWSH.C:2999-3002 expands SWSHGDAT.C G8187 through IMAGE2.C C01_SWOOSH and copies the 320-pixel rows";
        case SWSH_COMPAT_SOURCE_EVENT_START_SOUND:
                return "SWSH.C:10-14 starts Dosound() with V0901005_SoundCommands before palette animation";
        case SWSH_COMPAT_SOURCE_EVENT_SET_PALETTE_COLOR:
                return "SWSH.C:15-29 reads a palette word, extracts color index/value, and calls XBIOS Setcolor()";
        case SWSH_COMPAT_SOURCE_EVENT_WAIT_VBLANKS:
                return "SWSH.C:30-38 handles palette wait commands with XBIOS Vsync() loops";
        case SWSH_COMPAT_SOURCE_EVENT_RUN_START_PROGRAM:
                return "SWSH.C:39-47 runs START.PRG via GEMDOS Pexec() after the palette command terminator";
        }
        return "SWSH.C source event";
}

unsigned int SWSH_Compat_GetSourceAnimationStepCount(void) {
        return 2u + SWSH_COMPAT_SOURCE_PALETTE_COMMAND_COUNT + 1u;
}

int SWSH_Compat_GetSourceAnimationStep(unsigned int sourceStepOrdinal,
                                       SWSH_CompatSourceAnimationStep* outStep) {
        SWSH_CompatSourceAnimationStep step;
        unsigned int paletteOrdinal;
        unsigned int word;

        if (!outStep || sourceStepOrdinal == 0u || sourceStepOrdinal > SWSH_Compat_GetSourceAnimationStepCount()) return 0;
        memset(&step, 0, sizeof(step));
        step.sourceStepOrdinal = sourceStepOrdinal;

        if (sourceStepOrdinal == 1u) {
                step.kind = SWSH_COMPAT_SOURCE_EVENT_LOAD_LOGO_BITMAP;
        } else if (sourceStepOrdinal == 2u) {
                step.kind = SWSH_COMPAT_SOURCE_EVENT_START_SOUND;
        } else if (sourceStepOrdinal == SWSH_Compat_GetSourceAnimationStepCount()) {
                step.kind = SWSH_COMPAT_SOURCE_EVENT_RUN_START_PROGRAM;
        } else {
                paletteOrdinal = sourceStepOrdinal - 3u;
                word = (unsigned int)g_swsh_palette_commands[paletteOrdinal].word;
                step.sourceLine = g_swsh_palette_commands[paletteOrdinal].sourceLine;
                if (word < 8u) {
                        step.kind = SWSH_COMPAT_SOURCE_EVENT_WAIT_VBLANKS;
                        /* ReDMCSB SWSH.C:33-37 uses 68k DBF after each
                         * Vsync call, so a wait word of N performs N + 1
                         * vertical blanks before returning. */
                        step.vblankCount = word + 1u;
                } else {
                        step.kind = SWSH_COMPAT_SOURCE_EVENT_SET_PALETTE_COLOR;
                        step.colorIndex = (word >> 12) & 0x0fu;
                        step.colorValue = word & 0x0777u;
                }
        }
        step.sourceLineEvidence = SWSH_Compat_SourceEventLine(step.kind);
        *outStep = step;
        return 1;
}

SWSH_CompatSourceTiming SWSH_Compat_GetSourceTimingEvidence(void) {
        SWSH_CompatSourceTiming timing;
        memset(&timing, 0, sizeof(timing));
        timing.paletteCommandCount = SWSH_COMPAT_SOURCE_PALETTE_COMMAND_COUNT;
        timing.paletteColorSetCount = SWSH_COMPAT_SOURCE_PALETTE_COLOR_SET_COUNT;
        timing.paletteWaitCommandCount = SWSH_COMPAT_SOURCE_PALETTE_WAIT_COMMAND_COUNT;
        timing.paletteWaitVblankCount = SWSH_COMPAT_SOURCE_PALETTE_WAIT_VBLANK_COUNT;
        timing.soundRegisterWriteCount = SWSH_COMPAT_SOURCE_SOUND_REGISTER_WRITE_COUNT;
        timing.soundWaitCommandCount = SWSH_COMPAT_SOURCE_SOUND_WAIT_COMMAND_COUNT;
        timing.soundWaitVblankCount = SWSH_COMPAT_SOURCE_SOUND_WAIT_VBLANK_COUNT;
        timing.sourceFile = "ReDMCSB_WIP20210206/Toolchains/Common/Source/SWSH.C";
        timing.sourceFunction = "T0901000_PlaySoundAndAnimatePalette";
        timing.evidenceNote = "PC SWSH.C path: expand SWSHGDAT logo to screen, start Dosound() from V0901005_SoundCommands, process 26 V0901006_PaletteCommands as Setcolor()/Vsync events, then Pexec START.PRG.";
        return timing;
}

const char* SWSH_Compat_GetSourceAnimationEvidence(void) {
        return "ReDMCSB SWSH.C PC path: T0901006 expands the FTL logo bitmap to Physbase using SWSHGDAT.C, then T0901000 starts Dosound(), applies the V0901006 palette command sequence with Setcolor()/Vsync, and hands off to START.PRG via Pexec after the zero terminator.";
}

unsigned int SWSH_Compat_GetRuntimeDelayMsForVblankCount(unsigned int vblankCount) {
        if (vblankCount > 0xffffffffu / SWSH_COMPAT_RUNTIME_VBLANK_MS) {
                return 0xffffffffu;
        }
        return vblankCount * SWSH_COMPAT_RUNTIME_VBLANK_MS;
}

unsigned int SWSH_Compat_GetRuntimeInitialLogoHoldMs(void) {
        /* ReDMCSB SWSH.C:3010 F0022_MAIN_SwooshDelay(20). */
        return SWSH_Compat_GetRuntimeDelayMsForVblankCount(
                SWSH_COMPAT_SOURCE_INITIAL_LOGO_HOLD_VBLANKS);
}

unsigned int SWSH_Compat_GetRuntimeFinalHoldMs(void) {
        /* ReDMCSB SWSH.C:3037 I34E F0022_MAIN_SwooshDelay(120). */
        return SWSH_Compat_GetRuntimeDelayMsForVblankCount(
                SWSH_COMPAT_SOURCE_FINAL_HOLD_VBLANKS);
}

static unsigned int swsh_fnv1a(const unsigned char* bytes, unsigned int count) {
        unsigned int hash = 2166136261u;
        unsigned int i;
        for (i = 0u; i < count; ++i) {
                hash ^= bytes[i];
                hash *= 16777619u;
        }
        return hash ? hash : 1u;
}

/* ReDMCSB SWSHSND.C is a char array compiled into SWOOSH.  After LZEXE
 * unpacking, the 9078-byte PCM payload sits in the data segment.  It is
 * signed 8-bit audio: values cluster around zero with non-trivial
 * variance.  The logo graphic is also in the data segment but its bytes
 * are unsigned pixel data that looks very different statistically.
 *
 * Heuristic: scan the unpacked image for a 9078-byte window whose
 * signed-mean is near zero and whose variance exceeds a threshold that
 * rejects flat/zero regions and unsigned pixel data. */
static int swsh_find_pcm_in_unpacked(const unsigned char* data,
                                     unsigned int dataBytes,
                                     unsigned int* outOffset) {
        unsigned int best_offset = 0u;
        long best_variance = 0;
        int found = 0;
        unsigned int i;
        const unsigned int pcm_len = SWSH_COMPAT_SWSHSND_BYTE_COUNT;

        if (!data || dataBytes < pcm_len || !outOffset) return 0;

        for (i = 0u; i + pcm_len <= dataBytes; i += 2u) {
                long sum = 0;
                long sum_sq = 0;
                long mean, variance;
                unsigned int j;
                int zero_run = 0, max_zero_run = 0;

                for (j = 0u; j < pcm_len; ++j) {
                        int s = (int)(signed char)data[i + j];
                        sum += s;
                        sum_sq += (long)s * s;
                        if (s == 0) { ++zero_run; if (zero_run > max_zero_run) max_zero_run = zero_run; }
                        else zero_run = 0;
                }
                mean = sum / (long)pcm_len;
                variance = sum_sq / (long)pcm_len - mean * mean;

                /* Signed PCM centered near zero with audible content */
                if (mean < -20 || mean > 20) continue;
                /* Must have substantial variance (audio, not silence) */
                if (variance < 100) continue;
                /* Reject regions with long zero runs (code/padding) */
                if (max_zero_run > 64) continue;

                if (variance > best_variance) {
                        best_variance = variance;
                        best_offset = i;
                        found = 1;
                }
        }
        if (found) *outOffset = best_offset;
        return found;
}

int SWSH_Compat_ExtractSoundFromExe(const unsigned char* exeData,
                                    unsigned int exeDataBytes,
                                    unsigned char* outBytes,
                                    unsigned int outCapacity,
                                    unsigned int* outFnv1a) {
        unsigned char* unpacked = 0;
        unsigned int unpackedBytes = 0u;
        unsigned int pcmOffset = 0u;

        if (outFnv1a) *outFnv1a = 0u;
        if (!exeData || !outBytes || outCapacity < SWSH_COMPAT_SWSHSND_BYTE_COUNT)
                return 0;

        if (!V1_LZEXE_UnpackLoadModule091(exeData, exeDataBytes,
                                          &unpacked, &unpackedBytes)) {
                return 0;
        }

        if (!swsh_find_pcm_in_unpacked(unpacked, unpackedBytes, &pcmOffset)) {
                free(unpacked);
                return 0;
        }

        memcpy(outBytes, unpacked + pcmOffset, SWSH_COMPAT_SWSHSND_BYTE_COUNT);
        if (outFnv1a) {
                *outFnv1a = swsh_fnv1a(outBytes, SWSH_COMPAT_SWSHSND_BYTE_COUNT);
        }
        free(unpacked);
        return 1;
}

/* ReDMCSB SWSHSDAT.C's P20JB/I34E build uses MEDIA462's 4,232-byte
 * unsigned 8-bit sample. Its waveform is centered near 0x80 and is distinct
 * from the 9,078-byte signed source used by other media editions. */
static int swsh_find_i34e_sample_in_unpacked(const unsigned char* data,
                                              unsigned int dataBytes,
                                              unsigned int* outOffset) {
        const unsigned int sampleBytes = SWSH_COMPAT_PC34_SWSHSND_BYTE_COUNT;
        unsigned int offset;
        unsigned int i;
        uint64_t rollingHash = 0u;
        uint64_t power = 1u;

        if (!data || !outOffset || dataBytes < sampleBytes) return 0;
        for (i = 1u; i < sampleBytes; ++i) power *= UINT64_C(257);
        for (i = 0u; i < sampleBytes; ++i) {
                rollingHash = rollingHash * UINT64_C(257) +
                              (uint64_t)data[i] + UINT64_C(1);
        }
        for (offset = 0u; ; ++offset) {
                if (rollingHash ==
                    (uint64_t)SWSH_COMPAT_PC34_SWSHSND_ROLLING_HASH) {
                        *outOffset = offset;
                        return 1;
                }
                if (offset + sampleBytes >= dataBytes) break;
                {
                        const unsigned int outgoing = data[offset];
                        const unsigned int incoming = data[offset + sampleBytes];
                        rollingHash -=
                            ((uint64_t)outgoing + UINT64_C(1)) * power;
                        rollingHash = rollingHash * UINT64_C(257) +
                                      (uint64_t)incoming + UINT64_C(1);
                }
        }
        return 0;
}

int SWSH_Compat_ExtractDm1Pc34SoundFromExe(const unsigned char* exeData,
                                           unsigned int exeDataBytes,
                                           unsigned char* outBytes,
                                           unsigned int outCapacity,
                                           unsigned int* outFnv1a) {
        unsigned char* unpacked = NULL;
        unsigned int unpackedBytes = 0u;
        unsigned int sampleOffset = 0u;
        if (outFnv1a) *outFnv1a = 0u;
        if (!exeData || !outBytes ||
            outCapacity < SWSH_COMPAT_PC34_SWSHSND_BYTE_COUNT ||
            !V1_LZEXE_UnpackLoadModule091(exeData, exeDataBytes,
                                          &unpacked, &unpackedBytes)) {
                return 0;
        }
        if (!swsh_find_i34e_sample_in_unpacked(unpacked, unpackedBytes,
                                               &sampleOffset)) {
                free(unpacked);
                return 0;
        }
        memcpy(outBytes, unpacked + sampleOffset,
               SWSH_COMPAT_PC34_SWSHSND_BYTE_COUNT);
        if (outFnv1a) {
                *outFnv1a = swsh_fnv1a(
                    outBytes, SWSH_COMPAT_PC34_SWSHSND_BYTE_COUNT);
        }
        free(unpacked);
        return !outFnv1a || *outFnv1a == SWSH_COMPAT_PC34_SWSHSND_FNV1A;
}
