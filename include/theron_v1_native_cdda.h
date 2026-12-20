#ifndef THERON_V1_NATIVE_CDDA_H
#define THERON_V1_NATIVE_CDDA_H
#include "theron_v1_cd_drive.h"
#include <stddef.h>

struct TheronV1AdpcmDma;
#define THERON_CDDA_EVENTS 256u
typedef enum {
    THERON_CDDA_STOPPED, THERON_CDDA_SEEK_PLAY, THERON_CDDA_SEEK_PAUSE,
    THERON_CDDA_PLAYING, THERON_CDDA_PAUSED
} TheronV1CddaMode;
typedef struct {
    uint64_t tick, sector;
    uint32_t start,end;
    TheronV1CddaMode mode;
    /* Master-clock time spent paused, and optional next-sector completion
     * for a SAPEP endpoint already behind the current read position. */
    uint64_t paused_ticks,finish_tick;
} TheronV1CddaEvent;
/* The owner and its immutable audio buffers must outlive the drive and mixer.
 * Only explicitly pinned regional PCM tracks are admitted. */
typedef struct TheronV1NativeCdda {
    struct TheronV1AdpcmDma *dma;
    TheronV1CdDrive *drive;
    uint8_t *audio[2];
    size_t bytes[2];
    uint32_t start[2],end[2];
    TheronV1CddaEvent live,mix,events[THERON_CDDA_EVENTS];
    unsigned head,count,play_mode;
    uint32_t head_lba;
    bool bound,cd_active;
    /* Additional original audio tracks. US bytes are borrowed from the IMG;
     * JP ZIP members are mapped during initialization. */
    const uint8_t *extra[19];
    size_t extra_bytes[19];
    uint32_t extra_base[19],extra_end[19];
    bool extra_mapped[19];
    char *jp_zip_path;
    bool audio_borrowed;
    bool extra_owned[19];
    char *jp_cue_path,*us_img_path;
    /* Next CDDA sample at which a P-W symbol is clocked. */
    uint64_t subcode_next_sample;
    bool subcode_active;
    /* Last accepted SAPSP, in the same master clock as drive commands. */
    uint64_t last_sapsp_tick;
    bool sapsp_seen;
} TheronV1NativeCdda;

/* Original JP Rev 1 CUE/BIN is preferred. The historical pinned CUE
 * with OGG-derived PCM WAVE companions is accepted as a lossy fallback.
 * Files must remain available for on-demand track access until close. */
bool theron_v1_native_cdda_bind(TheronV1NativeCdda *,TheronV1CdDrive *,
    struct TheronV1AdpcmDma *,const char *cue,const char *verified_track02_md5);
/* Original US CloneCD CCD/IMG. Each used raw span is hash-verified and
 * Track 02 must match the live authenticated drive sector by sector. */
bool theron_v1_native_cdda_bind_us_clonecd(TheronV1NativeCdda *,TheronV1CdDrive *,
    struct TheronV1AdpcmDma *,const char *ccd,const char *img);
/* Memory-backed CloneCD. The authenticated IMG is borrowed until close.
 * The CCD may be released after binding. */
bool theron_v1_native_cdda_bind_us_clonecd_bytes(TheronV1NativeCdda *,
    TheronV1CdDrive *,struct TheronV1AdpcmDma *,const uint8_t *,size_t,
    const uint8_t *,size_t);
/* Authenticate and map the remaining original JP ZIP audio at initialization.
 * The pathname is copied. At most the original disc size is retained until
 * close. Existing tracks 13/17 remain owned by the binder. */
bool theron_v1_native_cdda_enable_jp_zip(TheronV1NativeCdda *,const char *path);
/* Close after all clock/mixer activity and before destroying the bus or DMA. */
void theron_v1_native_cdda_close(TheronV1NativeCdda *);
bool theron_v1_native_cdda_command(TheronV1NativeCdda *,const TheronV1CdToc *,
    uint64_t tick,const uint8_t command[10],uint8_t *status,bool *completed);
bool theron_v1_native_cdda_advance(TheronV1NativeCdda *,uint64_t tick,bool *completed);
bool theron_v1_native_cdda_stop(TheronV1NativeCdda *,uint64_t tick);
void theron_v1_native_cdda_data_head(TheronV1NativeCdda *,uint32_t lba);
void theron_v1_native_cdda_sample(TheronV1NativeCdda *,uint64_t tick,
    int16_t *left,int16_t *right);
#endif
