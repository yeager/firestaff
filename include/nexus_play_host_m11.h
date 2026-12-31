#ifndef NEXUS_PLAY_HOST_M11_H
#define NEXUS_PLAY_HOST_M11_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum M11_NexusPlayResult {
    M11_NEXUS_PLAY_NOT_STARTED = 0,  /* the media is not the known game disc */
    M11_NEXUS_PLAY_TO_LAUNCHER,
    M11_NEXUS_PLAY_QUIT
} M11_NexusPlayResult;

/* Run Dungeon Master Nexus by its native rules in the M11 window until the
 * player leaves. path: CUE sheet, disc image, ZIP or folder of its files.
 * Volumes 0 to 128. */
M11_NexusPlayResult M11_NexusPlay_Run(const char *path, int master, int music, int effects);

#ifdef __cplusplus
}
#endif
#endif
