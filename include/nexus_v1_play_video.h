#ifndef NEXUS_V1_PLAY_VIDEO_H
#define NEXUS_V1_PLAY_VIDEO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Software stand-in for the parts of VDP1 and VDP2 that Nexus uses. It reads
 * the command list, tile maps, colour memory and register image that the
 * native game rules leave in Nexus_V1_PlayMemory. */

#define NEXUS_V1_PLAY_FB_W 512
#define NEXUS_V1_PLAY_FB_H 256
#define NEXUS_V1_PLAY_MAX_W 704
#define NEXUS_V1_PLAY_MAX_H 512

typedef struct Nexus_V1_PlayVideo {
    uint16_t fb[2][NEXUS_V1_PLAY_FB_H * NEXUS_V1_PLAY_FB_W];
    int draw;                /* index of the buffer being drawn */
    uint32_t rgb[NEXUS_V1_PLAY_MAX_W * NEXUS_V1_PLAY_MAX_H]; /* 0x00rrggbb */
    int width, height;
    uint32_t commands;       /* commands executed by the last draw */
} Nexus_V1_PlayVideo;

/* Swap frame buffers, erase the new draw buffer and run the command list. */
void nexus_v1_play_video_swap(Nexus_V1_PlayVideo *v);
/* Compose the display buffer and the backgrounds into rgb. */
void nexus_v1_play_video_compose(Nexus_V1_PlayVideo *v);

#ifdef __cplusplus
}
#endif
#endif
