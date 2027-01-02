#ifndef NEXUS_V1_PLAY_SESSION_H
#define NEXUS_V1_PLAY_SESSION_H

/*
 * A game of Dungeon Master Nexus by the native rules, from the title to the
 * place where the player leaves. The rules run on the caller's thread and
 * call back once per display interval for a picture and input.
 */

#include "nexus_v1_play_video.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Buttons of the Saturn control pad. */
enum {
    NEXUS_V1_PLAY_L = 0x0008, NEXUS_V1_PLAY_Z = 0x0010, NEXUS_V1_PLAY_Y = 0x0020,
    NEXUS_V1_PLAY_X = 0x0040, NEXUS_V1_PLAY_R = 0x0080, NEXUS_V1_PLAY_B = 0x0100,
    NEXUS_V1_PLAY_C = 0x0200, NEXUS_V1_PLAY_A = 0x0400, NEXUS_V1_PLAY_START = 0x0800,
    NEXUS_V1_PLAY_UP = 0x1000, NEXUS_V1_PLAY_DOWN = 0x2000,
    NEXUS_V1_PLAY_LEFT = 0x4000, NEXUS_V1_PLAY_RIGHT = 0x8000
};

typedef struct Nexus_V1_PlayInput {
    uint16_t held;           /* buttons down now */
    int quarter;             /* -1 or 1: a quarter turn, as pressing twice */
    int point;               /* the pointer goes to x, y in the picture */
    int pick;                /* choose what is at x, y in a menu or a list */
    int x, y;
} Nexus_V1_PlayInput;

/* What the player sees, for a host that gives keys and mouse a meaning. */
typedef struct Nexus_V1_PlayState {
    int title;               /* title, menu or options */
    int paused;
    int pointer;             /* the hand is on screen */
    int panel;               /* the inventory is open */
    int choosing;            /* the page of a champion in a mirror */
    int magic;               /* the ring of symbols or another menu */
    int games;               /* kept games, in the dungeon or from the title */
    int menu;                /* buttons or a list that pick can choose from */
    int film;                /* a film; START, A, B or C goes on */
    int level;               /* 1 and up in the dungeon, 0 at the title */
    int champions;
    int leader;              /* number of the champion who leads, 0 to 3 */
    int living;              /* a bit for each champion who is alive */
    int ring;                /* the menu is a ring of buttons, not a list */
} Nexus_V1_PlayState;

typedef struct Nexus_V1_PlayHost {
    void *user;
    /* Called 60 times per second of the game; waits for the display. Other
     * than 0 leaves the game. */
    int (*interval)(void *user, const Nexus_V1_PlayVideo *video,
                    const Nexus_V1_PlayState *state, Nexus_V1_PlayInput *input);
    /* The sound of one display interval, pairs at 44100 Hz; NULL for none. */
    void (*sound)(void *user, const int16_t *pairs, int count);
    int effect_volume, music_volume;     /* 0 to 128 */
    /* Folder for kept games, made when the first one is kept; NULL for none.
     * A file holds the 20,480 bytes that the original writes to the backup
     * memory of a Saturn as DMNEXUS__01 to DMNEXUS__04. */
    const char *save_folder;
} Nexus_V1_PlayHost;

typedef enum Nexus_V1_PlayEnd {
    NEXUS_V1_PLAY_NO_MEDIA = 0,   /* not the game disc this version knows */
    NEXUS_V1_PLAY_LEFT_GAME       /* the host asked to leave */
} Nexus_V1_PlayEnd;

/* path: a CUE sheet, a disc image, a ZIP with one or a folder of its files. */
Nexus_V1_PlayEnd nexus_v1_play_session(const char *path, const Nexus_V1_PlayHost *host);
/* 1 when the path holds the game program the rules were written from. */
int nexus_v1_play_session_media(const char *path);

#ifdef __cplusplus
}
#endif
#endif
