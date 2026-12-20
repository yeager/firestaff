#ifndef M11_CSB_FMTOWNS_UTILITY_KEYS_H
#define M11_CSB_FMTOWNS_UTILITY_KEYS_H

/* CEDT006.C G2305 maps F1..F4 to champion selection, F10 to Quit
 * and Ctrl+F4 to Undo. SDL key constants must be in scope. */
enum { M11_CSB_UTILITY_MOD_CTRL = 1, M11_CSB_UTILITY_MOD_OTHER = 2 };

static inline int m11_csb_fmtowns_utility_function_number(int key, int modifiers)
{
    if (modifiers) return modifiers == M11_CSB_UTILITY_MOD_CTRL && key == SDLK_F4 ? 6 : 0;
    switch (key) {
    case SDLK_F1: return 1;
    case SDLK_F2: return 2;
    case SDLK_F3: return 3;
    case SDLK_F4: return 4;
    case SDLK_F10: return 5;
    default: return 0;
    }
}

static inline int m11_csb_fmtowns_utility_reserved_host_key(int key, int modifiers)
{
    return key == SDLK_F5 || key == SDLK_F6 || key == SDLK_F9 ||
        (modifiers && !m11_csb_fmtowns_utility_function_number(key, modifiers) &&
         (key == SDLK_F1 || key == SDLK_F2 || key == SDLK_F3 ||
          key == SDLK_F4 || key == SDLK_F10));
}

#endif
