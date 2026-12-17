#ifndef THERON_V1_SYSCARD_CDDA_TRANSACTION_H
#define THERON_V1_SYSCARD_CDDA_TRANSACTION_H
#include "theron_v1_cd_drive.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_syscard_audio_source.h"

/* Register order is System Card $20F8..$20FF (AL,AH,BL,BH,CL,CH,DL,DH).
 * This is a bounded device transaction, not a CPU/BIOS instruction emulator.
 * The caller owns CPU registers, stack, timing, IRQs and the BIOS return.
 * CD_SUBQ is rejected until authentic subchannel data is available. */
typedef struct {
    TheronV1CdDrive *drive;
    TheronV1AdpcmDma *dma;
    uint8_t cdb[2][10];
    unsigned count,command,byte;
    unsigned phase;
    bool active;
} TheronV1SyscardCddaTransaction;
typedef enum {
    THERON_SYSCARD_CDDA_INVALID=-1,
    THERON_SYSCARD_CDDA_WAIT,
    THERON_SYSCARD_CDDA_STEP,
    THERON_SYSCARD_CDDA_DONE,
    THERON_SYSCARD_CDDA_CHECK
} TheronV1SyscardCddaResult;

/* Only the observed track-mode CD_PLAY, CD_PAUSE and CD_FADE paths are
 * admitted. The caller must establish the CD_PAUSE subQ condition before
 * beginning. No device side effects occur until step. */
bool theron_v1_syscard_cdda_begin(TheronV1SyscardCddaTransaction *,
    TheronV1CdDrive *,TheronV1AdpcmDma *,uint16_t vector,const uint8_t regs[8]);
/* One bounded bus operation or handshake. The caller advances the real CD
 * clock independently. CHECK ends the transaction without inventing success.
 * This owner does not supply CPU cycles or emulate BIOS retry/recovery. */
TheronV1SyscardCddaResult theron_v1_syscard_cdda_step(TheronV1SyscardCddaTransaction *);
#endif
