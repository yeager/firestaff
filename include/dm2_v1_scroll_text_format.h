#ifndef DM2_V1_SCROLL_TEXT_FORMAT_H
#define DM2_V1_SCROLL_TEXT_FORMAT_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* SKWINDOS/dm2byf.cpp:7247-7440 recursively expands .Zddd and
 * byte-1 escapes. dm2data.cpp:50-57,72-78,1526-1534,1548-1551
 * initializes the DOS drive strings to C: and the data path templates.
 * Other substitutions require their own live source globals. */
static inline const char *dm2_v1_scroll_text_substitution(unsigned code,
                                                           int dos_paths)
{
    if (code == 5u || code == 6u || code == 16u || code == 18u ||
        code == 19u || code == 21u || code > 28u) return "";
    if (!dos_paths) return NULL;
    switch (code) {
        case 3u: case 4u: case 8u: case 9u:
            return "C:";
        /* The source recursively formats .Z008DATA\\ and .Z009DATA\\. */
        case 20u: case 26u:
            return "C:DATA\\";
        default:
            return NULL;
    }
}

/* Source and destination must be distinct. Reject unowned substitutions and
 * truncation before publishing the formatted text to the renderer. */
static inline int dm2_v1_scroll_text_format(const char *source, char *dest,
                                            size_t capacity, int dos_paths)
{
    size_t r = 0u, w = 0u;
    if (!source || !dest || !capacity || source == dest) return 0;
    dest[0] = '\0';
    while (source[r]) {
        unsigned code;
        const char *replacement;
        if (source[r] == '.' && source[r + 1u] == 'Z') {
            code = 0u;
            for (size_t i = 2u; i < 5u; ++i) {
                if (source[r + i] < '0' || source[r + i] > '9') return 0;
                code = code * 10u + (unsigned)(source[r + i] - '0');
            }
            r += 5u;
        } else if ((uint8_t)source[r] == 1u) {
            uint8_t c = (uint8_t)source[r + 1u];
            if (c < 0x20u) return 0;
            code = c - 0x20u;
            r += 2u;
        } else {
            uint8_t c = (uint8_t)source[r++];
            if (c >= 128u || (c < 32u && c != '\n') || w + 1u >= capacity)
                return 0;
            dest[w++] = (char)c;
            continue;
        }
        replacement = dm2_v1_scroll_text_substitution(code, dos_paths);
        if (!replacement) return 0;
        size_t length = strlen(replacement);
        if (length >= capacity - w) return 0;
        memcpy(dest + w, replacement, length);
        w += length;
    }
    dest[w] = '\0';
    return 1;
}
#endif
