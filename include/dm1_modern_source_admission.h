#ifndef DM1_MODERN_SOURCE_ADMISSION_H
#define DM1_MODERN_SOURCE_ADMISSION_H
#include "dm1_v1_pc34_program_identity.h"

/* The source-bound Modern renderer supports the PC 3.4, Atari ST and Amiga
 * graphics. The launch scanner authenticates this hash before passing it
 * here. FM Towns, Apple IIGS and the Amiga demo are not supported. */
static inline int dm1_modern_source_admitted_pc34(const char *graphicsMd5)
{
    static const char *const atariAndAmiga[] = {
        "b3cfd84e44cdf07ce2eeba47e87f772b", /* Atari ST 1.0a English */
        "7eee396993745e8af212f44d75ff6c1a", /* Atari ST 1.0b English */
        "5095a13692702235d2e74f6b2b1367a9", /* Atari ST 1.1 English */
        "9ce2eaf7a9e78620e3f17594437caffa", /* Atari ST 1.2 English */
        "2bdc5f431f84c0ece738f54dbd787c3b", /* Atari ST 1.2 German */
        "0d7af44dd14f383464288abdcec76afc", /* Atari ST 1.3 French */
        "6a2f135b53c2220f0251fa103e2a6e7e", /* Amiga 2.0 English */
        "dd373954b3fb127db7387946131ea322", /* Amiga 2.0 French */
        "0679e39da9dcc2e855cb33c6c64ddcb5", /* Amiga 2.0/2.2 German */
        "b35931b55db649a1bd2d415b61b29801", /* Amiga 2.1/2.2 English */
        "7f9458e4a3972d06e649a6fa85a7f34b"  /* Amiga 3.6 multilingual */
    };
    if (dm1_v1_pc34_program(graphicsMd5)) return 1;
    for (size_t i = 0; graphicsMd5 && i < sizeof(atariAndAmiga) / sizeof(atariAndAmiga[0]); ++i)
        if (!strcmp(graphicsMd5, atariAndAmiga[i])) return 1;
    return 0;
}
#endif
