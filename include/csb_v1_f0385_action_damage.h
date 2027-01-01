#ifndef FIRESTAFF_CSB_V1_F0385_ACTION_DAMAGE_H
#define FIRESTAFF_CSB_V1_F0385_ACTION_DAMAGE_H

#include <stdint.h>

/* ACTIDRAW.C F0385: the result of a champion's action, shown for one tick in
 * the action area after F0390 has closed the action menu. */

enum {
    CSB_V1_ACTION_DAMAGE_CANT_REACH = -1,
    CSB_V1_ACTION_DAMAGE_NO_AMMUNITION = -2
};

/* The states of the action area. G0509 is true for ICONS only. */
enum {
    CSB_V1_ACTION_AREA_ICONS = 0,
    CSB_V1_ACTION_AREA_MENU = 1,
    CSB_V1_ACTION_AREA_DAMAGE = 2
};

typedef enum {
    CSB_V1_F0385_ATARI_ST = 0, /* MEDIA009 */
    CSB_V1_F0385_MEDIA720 = 1, /* FM Towns English */
    CSB_V1_F0385_F31J = 2,     /* FM Towns Japanese */
    CSB_V1_F0385_AMIGA = 3     /* Amiga 3.x: MEDIA720, own F0129 */
} CSB_V1_F0385Edition;

typedef struct {
    int area_x, area_y, area_width, area_height;
    int x, y, width, height; /* C014, zero size for a message */
    int text_x, text_y;      /* first glyph row; F31J: text_x is the centre */
    char text[8];            /* the number, empty for a message */
} CSB_V1_F0385Plan;

/* text_length is the length of the message that the caller prints for a
 * negative damage; it is ignored for a number and for F31J. */
int csb_v1_f0385_action_damage_plan(CSB_V1_F0385Edition edition, int damage,
    int source_width, int source_height, int text_length,
    CSB_V1_F0385Plan *out);

/* Clears the action area and blits C014, shrunk by F0129, without
 * transparency. source may be NULL for a message. */
int csb_v1_f0385_action_damage_paint(CSB_V1_F0385Edition edition,
    const CSB_V1_F0385Plan *plan, const uint8_t *source,
    int source_width, int source_height, uint8_t *screen, int width, int height);

#endif
