#ifndef THERON_DM1_SHELL_H
#define THERON_DM1_SHELL_H

#include "theron_dm1_campaign.h"

/*
 * The part of Theron's Quest that surrounds the seven dungeons: opening,
 * title, file selection, map, the story told before each dungeon, the result
 * pages and the ending.
 *
 * On the disc these are scene scripts with their own small command set,
 * read together with tile maps, sprite animations, palettes and text files.
 * This module is a native player for those scripts.  It holds no original
 * pictures or text: everything is read from the opened disc in memory.
 */

#define THERON_DM1_SHELL_WIDTH 256
#define THERON_DM1_SHELL_HEIGHT 224
/* The original keeps its three files in one 409-byte backup RAM record. */
#define THERON_DM1_SAVE_SIZE 0x199
#define THERON_DM1_SAVE_SLOT_SIZE 0x88
#define THERON_DM1_SAVE_SLOTS 3

enum {
    THERON_DM1_BUTTON_I = 0x01,
    THERON_DM1_BUTTON_II = 0x02,
    THERON_DM1_BUTTON_SELECT = 0x04,
    THERON_DM1_BUTTON_RUN = 0x08,
    THERON_DM1_BUTTON_UP = 0x10,
    THERON_DM1_BUTTON_RIGHT = 0x20,
    THERON_DM1_BUTTON_DOWN = 0x40,
    THERON_DM1_BUTTON_LEFT = 0x80
};

/* Why the scenes start: power on, or how the last dungeon ended. */
typedef enum {
    THERON_DM1_SHELL_BOOT = 0,
    THERON_DM1_SHELL_RETURNED = 8,
    THERON_DM1_SHELL_QUEST_ITEM = 9,
    THERON_DM1_SHELL_ENDING = 15
} TheronDm1ShellEntry;

typedef enum {
    THERON_DM1_SHELL_RUNNING = 0,
    THERON_DM1_SHELL_START_DUNGEON = 1,
    THERON_DM1_SHELL_FINISHED = 2,
    THERON_DM1_SHELL_FAILED = 3
} TheronDm1ShellStatus;

typedef struct TheronDm1Shell TheronDm1Shell;

/* `disc` must outlive the shell. */
TheronDm1Shell* theron_dm1_shell_create(const TheronDm1Disc* disc);
void theron_dm1_shell_destroy(TheronDm1Shell* shell);

/* The save record, always THERON_DM1_SAVE_SIZE bytes. */
void theron_dm1_shell_set_save(TheronDm1Shell* shell, const uint8_t* save);
const uint8_t* theron_dm1_shell_save(const TheronDm1Shell* shell);
/* 1 once after the scenes changed the record. */
int theron_dm1_shell_take_save_changed(TheronDm1Shell* shell);

void theron_dm1_shell_start(TheronDm1Shell* shell, TheronDm1ShellEntry entry,
                            int dungeon);
/* Advance one 60 Hz frame with the buttons held now. */
TheronDm1ShellStatus theron_dm1_shell_tick(TheronDm1Shell* shell,
                                           unsigned int heldButtons);
/* The dungeon (0..6) and file (0..2) the player chose. */
int theron_dm1_shell_dungeon(const TheronDm1Shell* shell);
int theron_dm1_shell_slot(const TheronDm1Shell* shell);

/* 1 while a text menu waits for a choice; button II leaves it. */
int theron_dm1_shell_menu_open(const TheronDm1Shell* shell);

/* A pointer, which the original does not have: button I at a point of the
 * 256x224 picture.  A click on a line of a menu, or on a sign of the map,
 * moves the cursor there and takes it.  A click beside them does nothing. */
void theron_dm1_shell_point(TheronDm1Shell* shell, int x, int y);

/* CD music.  Take returns a track number to start, 0 to stop, or -1 when
 * nothing changed.  The host reports whether a track is still sounding. */
int theron_dm1_shell_take_music(TheronDm1Shell* shell);
void theron_dm1_shell_set_music_playing(TheronDm1Shell* shell, int playing);

void theron_dm1_shell_render_rgba(const TheronDm1Shell* shell,
    uint8_t rgba[THERON_DM1_SHELL_WIDTH * THERON_DM1_SHELL_HEIGHT * 4]);

/* Development aid: script address and the last command it could not run. */
unsigned int theron_dm1_shell_script_address(const TheronDm1Shell* shell);
int theron_dm1_shell_unknown_command(const TheronDm1Shell* shell);

#endif
