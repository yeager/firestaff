#ifndef M11_DM1_RAW_KEYBOARD_H
#define M11_DM1_RAW_KEYBOARD_H
#include <stdint.h>
struct M11_GameViewState;
/* Borrowed synchronous frontend service. It owns the persistent driver,
 * window and program lifetime; rebind after every View initialization/copy.
 * cut processes only already queued owned keyboard events and discards the
 * character ring, preserving key bits. No callback may dispatch gameplay. */
enum M11_Dm1RawKeyboardCutReason {
    M11_DM1_RAW_CUT_CHAMPION = 1, M11_DM1_RAW_CUT_RESTART = 2,
    M11_DM1_RAW_CUT_CREDITS = 3, M11_DM1_RAW_CUT_F0357 = 4
};
typedef struct M11_Dm1RawKeyboardProvider {
    int (*cut)(void *user, const struct M11_GameViewState *owner, int reason);
    int (*take)(void *user, const struct M11_GameViewState *owner, uint16_t *word);
    void *user;
    int (*count)(void *user, const struct M11_GameViewState *owner, unsigned *out);
    int (*admitDiscard)(void *user, const struct M11_GameViewState *owner);
    void (*discard)(void *user, const struct M11_GameViewState *owner);
} M11_Dm1RawKeyboardProvider;
#endif
