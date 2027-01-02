#ifndef M11_CSB_LOSS_H
#define M11_CSB_LOSS_H
#include <stdint.h>
#include "m11_csb_amiga_credits_fade.h"

/* ENDGAME.C F0444 after GAMELOOP.C F0002 returns with G0303_B_PartyDead.
 * Every step is one VBlank. S20/S21, A31/A33/A35 and F31 share this order;
 * F0436 takes 8 VBlanks on Atari ST and 15 on Amiga. F31 switches its
 * palette curtain at once (F1012), so its fades have no length. DM1 on Atari ST
 * and Amiga uses the same F0444 with the differences in M11_LossEdition. */
typedef enum M11_CsbLossPhase {
    M11_CSB_LOSS_NONE = 0,
    M11_CSB_LOSS_SCREAM,      /* F0022 Delay(240) on the last dungeon page */
    M11_CSB_LOSS_FADE_OUT,    /* that page to black */
    M11_CSB_LOSS_END_IN,      /* C006 THE END fades in */
    M11_CSB_LOSS_END,         /* F0022 Delay(300) */
    M11_CSB_LOSS_BUTTONS_IN,  /* restart box fades in */
    M11_CSB_LOSS_BUTTONS,     /* 899 VBlanks (599 in DM1 1.x) for the player to click */
    M11_CSB_LOSS_RESTART_OUT, /* fade to dark blue, then F0435 */
    M11_CSB_LOSS_LOAD,        /* the host must load the saved game */
    M11_CSB_LOSS_END_OUT,     /* fade to dark blue before the credits */
    M11_CSB_LOSS_CREDITS_IN,
    M11_CSB_LOSS_CREDITS,     /* wait for a key or mouse button */
    M11_CSB_LOSS_CREDITS_OUT,
    /* The won game in DM1 on Atari ST and Amiga: ENDGAME.C F0446, then the
     * champion page of F0444. Amiga 3.6 goes on with END_IN. */
    M11_DM1_WIN_STEPS,        /* one mutation and F0445 frame after another */
    M11_DM1_WIN_TEXT,         /* one message and Delay(780) */
    M11_DM1_WIN_HARM,         /* MEDIA439: six more bursts on Amiga */
    M11_DM1_WIN_DELAY,        /* Delay(600) */
    M11_DM1_WIN_FADE_OUT,     /* the dungeon page to black */
    M11_DM1_WIN_PAGE_IN,
    M11_DM1_WIN_PAGE,         /* waits for the player */
    M11_DM1_WIN_PAGE_OUT
} M11_CsbLossPhase;

/* THE END, its buttons, the champions of a won DM1 game and the credits fill
 * the screen. The dungeon is still there until its page has faded. */
static inline int m11_csb_loss_full_page(int phase)
{
    return phase > M11_CSB_LOSS_FADE_OUT &&
        (phase < M11_DM1_WIN_STEPS || phase > M11_DM1_WIN_FADE_OUT);
}

/* BUG0_71: F0445 on Atari ST and Amiga does not wait at all, a frame lasts as
 * long as the machine draws. Five VBlanks is an estimate for the originals. */
enum { M11_DM1_WIN_FRAME_VBLANKS = 5, M11_DM1_WIN_TEXT_VBLANKS = 780,
       M11_DM1_WIN_DELAY_VBLANKS = 600 };

enum { M11_CSB_LOSS_SCREAM_VBLANKS = 240, M11_CSB_LOSS_END_VBLANKS = 300,
       M11_CSB_LOSS_BUTTON_VBLANKS = 899 };

typedef struct M11_CsbLossSequence {
    int phase;
    unsigned int ticks;      /* VBlanks spent in this phase */
    int skipEndDelay;        /* L1423 is false after the credits */
    unsigned int buttonVblanks; /* 0 means M11_CSB_LOSS_BUTTON_VBLANKS */
} M11_CsbLossSequence;

static inline void m11_csb_loss_enter(M11_CsbLossSequence *loss, int phase)
{
    loss->phase = phase;
    loss->ticks = 0u;
}

/* One VBlank. The LOAD and CREDITS phases wait for the host. */
static inline void m11_csb_loss_vblank(M11_CsbLossSequence *loss,
                                       unsigned int fadeVblanks,
                                       int restartAllowed)
{
    unsigned int length;
    int next;
    switch (loss->phase) {
    case M11_CSB_LOSS_SCREAM:
        length = M11_CSB_LOSS_SCREAM_VBLANKS; next = M11_CSB_LOSS_FADE_OUT; break;
    case M11_CSB_LOSS_FADE_OUT:
        length = fadeVblanks; next = M11_CSB_LOSS_END_IN; break;
    case M11_CSB_LOSS_END_IN:
        length = fadeVblanks; next = M11_CSB_LOSS_END; break;
    case M11_CSB_LOSS_END:
        length = loss->skipEndDelay ? 0u : M11_CSB_LOSS_END_VBLANKS;
        next = restartAllowed ? M11_CSB_LOSS_BUTTONS_IN : M11_CSB_LOSS_END_OUT;
        break;
    case M11_CSB_LOSS_BUTTONS_IN:
        length = fadeVblanks; next = M11_CSB_LOSS_BUTTONS; break;
    case M11_CSB_LOSS_BUTTONS:
        length = loss->buttonVblanks ? loss->buttonVblanks
                                     : M11_CSB_LOSS_BUTTON_VBLANKS;
        next = M11_CSB_LOSS_END_OUT; break;
    case M11_CSB_LOSS_RESTART_OUT:
        length = fadeVblanks; next = M11_CSB_LOSS_LOAD; break;
    case M11_CSB_LOSS_END_OUT:
        length = fadeVblanks; next = M11_CSB_LOSS_CREDITS_IN; break;
    case M11_CSB_LOSS_CREDITS_IN:
        length = fadeVblanks; next = M11_CSB_LOSS_CREDITS; break;
    case M11_CSB_LOSS_CREDITS_OUT:
        length = fadeVblanks; next = M11_CSB_LOSS_END_IN; break;
    default:
        return;
    }
    if (++loss->ticks >= length) m11_csb_loss_enter(loss, next);
}

/* F0436 between two palette registers. Atari ST moves each 3-bit channel
 * one level per VBlank. The Amiga table is indexed by the distance. Amiga
 * programs before 3.0 (amiga == 2) move each 4-bit channel two levels. */
static inline uint16_t m11_csb_loss_fade_color(uint16_t from, uint16_t to,
                                               unsigned int step, int amiga)
{
    uint16_t result = 0u;
    for (unsigned int shift = 0u; shift <= 8u; shift += 4u) {
        const int a = (from >> shift) & 15, b = (to >> shift) & 15;
        const unsigned int distance = (unsigned int)(a < b ? b - a : a - b);
        const unsigned int early = distance < step * 2u ? distance : step * 2u;
        const int moved = (int)(amiga == 2 ? early : amiga
            ? m11_csb_amiga_credits_fade_rgb4((uint16_t)distance,
                                              M11_CSB_ST_FADE_IN, step)
            : (distance < step ? distance : step));
        result |= (uint16_t)((unsigned int)(a < b ? a + moved : a - moved)
                             << shift);
    }
    return result;
}
#endif
