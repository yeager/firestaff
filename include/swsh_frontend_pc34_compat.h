#ifndef REDMCSB_SWSH_FRONTEND_PC34_COMPAT_H
#define REDMCSB_SWSH_FRONTEND_PC34_COMPAT_H

typedef enum SWSH_CompatSourceEventKind {
    SWSH_COMPAT_SOURCE_EVENT_LOAD_LOGO_BITMAP = 0,
    SWSH_COMPAT_SOURCE_EVENT_START_SOUND = 1,
    SWSH_COMPAT_SOURCE_EVENT_SET_PALETTE_COLOR = 2,
    SWSH_COMPAT_SOURCE_EVENT_WAIT_VBLANKS = 3,
    SWSH_COMPAT_SOURCE_EVENT_RUN_START_PROGRAM = 4
} SWSH_CompatSourceEventKind;

typedef struct SWSH_CompatSourceAnimationStep {
    unsigned int sourceStepOrdinal;
    SWSH_CompatSourceEventKind kind;
    unsigned int colorIndex;
    unsigned int colorValue;
    unsigned int vblankCount;
    unsigned int sourceLine;
    const char* sourceLineEvidence;
} SWSH_CompatSourceAnimationStep;

typedef struct SWSH_CompatSourceTiming {
    unsigned int paletteCommandCount;
    unsigned int paletteColorSetCount;
    unsigned int paletteWaitCommandCount;
    unsigned int paletteWaitVblankCount;
    unsigned int soundRegisterWriteCount;
    unsigned int soundWaitCommandCount;
    unsigned int soundWaitVblankCount;
    const char* sourceFile;
    const char* sourceFunction;
    const char* evidenceNote;
} SWSH_CompatSourceTiming;

typedef struct SWSH_CompatLogoPayload {
    const unsigned char* payload;
    unsigned char* ownedBytes;
    unsigned int ownedByteCount;
} SWSH_CompatLogoPayload;

void SWSH_Compat_ExpandLogoToBitmap(const unsigned char* graphic, unsigned char* bitmap);
const unsigned char* SWSH_Compat_FindLogoImagePayload(const unsigned char* data,
                                                       unsigned int dataBytes);
int SWSH_Compat_FindLogoImagePayloadEx(const unsigned char* data,
                                       unsigned int dataBytes,
                                       SWSH_CompatLogoPayload* outPayload);
void SWSH_Compat_ReleaseLogoImagePayload(SWSH_CompatLogoPayload* payload);
void SWSH_Compat_ConvertPcSwooshRgbWordToRgb8(unsigned int colorValue,
                                              unsigned char outRgb[3]);
unsigned int SWSH_Compat_GetSourceAnimationStepCount(void);
int SWSH_Compat_GetSourceAnimationStep(unsigned int sourceStepOrdinal,
                                       SWSH_CompatSourceAnimationStep* outStep);
SWSH_CompatSourceTiming SWSH_Compat_GetSourceTimingEvidence(void);
const char* SWSH_Compat_GetSourceAnimationEvidence(void);
unsigned int SWSH_Compat_GetRuntimeDelayMsForVblankCount(unsigned int vblankCount);
unsigned int SWSH_Compat_GetRuntimeInitialLogoHoldMs(void);
unsigned int SWSH_Compat_GetRuntimeFinalHoldMs(void);
/* The Atari ST XBIOS Dosound() byte program used by SWSH.C. This PSG source
 * is not the PC34 sound path, which uses the unsigned I34E sample. */
const unsigned char* SWSH_Compat_GetAtariDosoundProgram(unsigned int* outByteCount);
unsigned int SWSH_Compat_GetAtariDosoundProgramFingerprint(void);
int SWSH_Compat_ValidateAtariDosoundProgram(const unsigned char* program,
                                             unsigned int byteCount);

#define SWSH_COMPAT_SOURCE_PALETTE_COMMAND_COUNT 26u
#define SWSH_COMPAT_SOURCE_PALETTE_COLOR_SET_COUNT 17u
#define SWSH_COMPAT_SOURCE_PALETTE_WAIT_COMMAND_COUNT 9u
#define SWSH_COMPAT_SOURCE_PALETTE_WAIT_VBLANK_COUNT 30u
#define SWSH_COMPAT_SOURCE_SOUND_REGISTER_WRITE_COUNT 17u
#define SWSH_COMPAT_SOURCE_SOUND_WAIT_COMMAND_COUNT 10u
#define SWSH_COMPAT_SOURCE_SOUND_WAIT_VBLANK_COUNT 20u
#define SWSH_COMPAT_RUNTIME_VBLANK_MS 20u
/* Extract the 9078-byte SWSHSND PCM sound data from a SWOOSH executable.
 * Returns 1 if found, with the data copied to outBytes (must be >= 9078).
 * The hash is returned in outFnv1a for downstream validation. */
int SWSH_Compat_ExtractSoundFromExe(const unsigned char* exeData,
                                    unsigned int exeDataBytes,
                                    unsigned char* outBytes,
                                    unsigned int outCapacity,
                                    unsigned int* outFnv1a);
#define SWSH_COMPAT_SWSHSND_BYTE_COUNT 9078u
#define SWSH_COMPAT_PC34_PCM_SAMPLE_RATE_HZ 6000u
/* ReDMCSB SWSHSDAT.C's I34E/P20JB buffer selected by MEDIA462. */
#define SWSH_COMPAT_PC34_SWSHSND_BYTE_COUNT 4232u
#define SWSH_COMPAT_PC34_SWSHSND_FNV1A 0x8e5c0295u
#define SWSH_COMPAT_PC34_SWSHSND_ROLLING_HASH 0x178463b0602d53f2ULL
int SWSH_Compat_ExtractDm1Pc34SoundFromExe(const unsigned char* exeData,
                                           unsigned int exeDataBytes,
                                           unsigned char* outBytes,
                                           unsigned int outCapacity,
                                           unsigned int* outFnv1a);

#define SWSH_COMPAT_SOURCE_INITIAL_LOGO_HOLD_VBLANKS 20u
/* ReDMCSB SWSH.C:3037: the PC 3.4 I34E branch waits 120 VBlanks after
 * sound completion before handing off to START.PRG.  The 20-VBlank branch
 * immediately above it is for P20JB, not PC34. */
#define SWSH_COMPAT_SOURCE_FINAL_HOLD_VBLANKS 120u

#endif
