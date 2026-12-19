#ifndef THERON_V1_CD_DRIVE_H
#define THERON_V1_CD_DRIVE_H
#include "theron_v1_cd_transfer.h"
#include "theron_v1_cd_subchannel.h"
#include <stdbool.h>
#include <stdint.h>

#define THERON_CD_DRIVE_TRACKS 99u
typedef struct { uint8_t number,control; uint32_t start_lba; } TheronV1CdTocTrack;
/* Actual CUE/TOC INDEX 01 addresses, including the audio tracks and leadout.
 * The caller resolves the complete disc layout from the user's real media. */
typedef struct TheronV1CdToc {
    unsigned count;
    TheronV1CdTocTrack tracks[THERON_CD_DRIVE_TRACKS];
    uint32_t leadout;
} TheronV1CdToc;
typedef enum {
    THERON_CD_BUS_FREE, THERON_CD_COMMAND, THERON_CD_READ_WAIT, THERON_CD_DATA_IN,
    THERON_CD_STATUS, THERON_CD_MESSAGE
} TheronV1CdPhase;

struct TheronV1NativeCdda;
typedef struct {
    const TheronV1CdMedia *media,*track19,*active_media;
    TheronV1CdToc toc;
    uint64_t now,sector_due,ack_due;
    uint32_t next_lba,active_start;
    unsigned sectors_left,command_size,sector_pos,sector_len;
    uint8_t command[12],sector[2048],db,port2,port3,port4,irq_flags;
    /* Persistent REQUEST SENSE fields, cleared when the response is issued. */
    uint8_t sense_key,sense_asc,sense_ascq,sense_fru;
    TheronV1CdPhase phase;
    bool req,ack,sector_pending,ack_pending,bound,unsupported;
    struct TheronV1NativeCdda *cdda;
    TheronV1CdSubchannel *subchannel;
    /* PCE CD subcode FIFO, fed by the audio clock. */
    uint8_t subcode_fifo[16];
    unsigned subcode_head,subcode_count;
} TheronV1CdDrive;

/* The authenticated media must outlive the drive. TOC is copied. This bounded
 * owner handles READ(6) on bound data tracks, GET DIRECTORY INFO and TEST UNIT READY. Other commands or
 * non-data ranges stop as unsupported. It does not invent a successful reply. */
bool theron_v1_cd_drive_bind(TheronV1CdDrive *,const TheronV1CdMedia *,
    const TheronV1CdToc *);
/* Bind optional authentic Track 19 alongside Track 02. Both images must
 * outlive the drive and belong to the same region. */
bool theron_v1_cd_drive_bind_disc(TheronV1CdDrive *,const TheronV1CdMedia *track02,
    const TheronV1CdMedia *track19,const TheronV1CdToc *);
/* Attach an authenticated US subchannel or the original JP CUE-derived
 * protocol owner before the first clock advance. It must outlive the drive. */
bool theron_v1_cd_drive_bind_subchannel(TheronV1CdDrive *,TheronV1CdSubchannel *);
/* Advance master ticks. Timing follows the documented PCE CD reference model.
 * Returns false on overflow or unsupported commands. No wall clock is used. */
bool theron_v1_cd_drive_advance(TheronV1CdDrive *,uint64_t master_ticks);
/* Bus callbacks for physical $1FF800/$1/$2/$4/$8. Other addresses return
 * false so a host can explicitly route other devices. */
bool theron_v1_cd_drive_read(void *,uint32_t physical,uint8_t *);
bool theron_v1_cd_drive_write(void *,uint32_t physical,uint8_t);
bool theron_v1_cd_drive_irq_pending(const TheronV1CdDrive *);
/* Audio clock only. index -2/-1 are sync symbols, 0..95 are raw P-W.
 * Returns false when no authentic raw subcode is bound. */
bool theron_v1_cd_drive_subcode(TheronV1CdDrive *,uint32_t lba,int index);
#endif
