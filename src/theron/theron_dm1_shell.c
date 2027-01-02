#include "theron_dm1_shell.h"
#include "theron_jp_font.h"

#include <stdlib.h>
#include <string.h>

/*
 * Theron's Quest scene player.  Addresses in the comments are those of the
 * US start program (Track 02 user sectors 0x3E7..0x3F7), where each command
 * was read.  The script command table is at $410D, the frame command table
 * at $51E8 and the movement command table at $5386.
 */

#define FILE_COUNT 256
#define SECTOR 2048u
#define BAT_W 64
#define BAT_H 32
#define VRAM_WORDS 0x8000u
#define MEM_BASE 0x6000u
#define MEM_SIZE 0x2000u
#define OBJ_COUNT 8
#define WIN_MAX 8

typedef struct {
    uint8_t* bytes;
    size_t size;
    int tried;
} ShellFile;

typedef struct {
    uint8_t flags;       /* 0x80 shown, 2 frame script, 1 movement script */
    int16_t x, y;
    uint8_t frame;
    uint16_t framePc, frameList;
    uint8_t frameWait, frameLoops;
    uint16_t frameLoopPc;
    uint16_t movePc, moveList;
    uint8_t moveWait, moveLoops;
    uint16_t moveLoopPc;
} ShellObject;

typedef struct {
    int x, y, w, h;
    unsigned int pattern, attr;
} ShellSprite;

typedef struct {
    int x, y, w, h;
    uint16_t cells[BAT_W * BAT_H];
} ShellWindow;

typedef enum {
    WAIT_NONE = 0,
    WAIT_FRAMES,
    WAIT_FADE_IN,
    WAIT_FADE_OUT,
    WAIT_FLASH,
    WAIT_FLAG,
    WAIT_SCROLL,
    WAIT_BUTTON,
    WAIT_MUSIC_OR_BUTTON,
    WAIT_PAGES,
    WAIT_TILE_WIPE,
    WAIT_CHOICE,
    WAIT_TEXT,
    WAIT_MENU
} ShellWait;

typedef struct {
    int active;
    uint16_t text;
    int x, y, startX, startY;
    int lines, linesLeft;
    int fg, bg, typed, autoPage, held, pageWait, wrap;
    int delay;             /* frames before the first letter */
    int letGo;             /* the page is read: wait for the release */
    int window;            /* close and clear a window at the end */
    int innerX, innerY, innerW, innerH;
} ShellText;

typedef struct {
    int active, depth;
    struct { uint16_t record; uint16_t menu, list, vars; int first; } level[3];
    int released;
} ShellMenu;

struct TheronDm1Shell {
    TheronDm1Disc disc;
    uint32_t directory;     /* byte offset of the file directory */
    uint32_t directorySector;
    uint32_t scripts;       /* byte offset of the main script bank */
    uint32_t engine;        /* byte offset of the first program bank */
    ShellFile files[FILE_COUNT];

    uint8_t mem[MEM_SIZE];
    uint8_t vars[128];
    uint16_t pc;
    uint16_t stack[16];
    int depth;
    uint16_t skipPc;
    TheronDm1ShellStatus status;
    TheronDm1ShellEntry entry;
    int unknown;

    uint16_t vram[VRAM_WORDS];   /* the tile map is its first 2048 words */
    uint16_t cram[512];
    uint16_t fadeFrom[512];
    uint16_t backdrop;
    int displayOn, bgOn, spritesOn, objectsOn;
    int blinkOff, blinkFrames;   /* the mark of a menu or a full page */
    ShellSprite sprites[64];
    int spriteCount;
    int scrollX, scrollY;

    int map;                /* file number, -1 when none */
    int sourceX, sourceY;   /* map pixel shown at the screen origin */
    uint16_t target[512];   /* colours the next fade leads to */
    int holdPalette;

    int anim;
    ShellObject objects[OBJ_COUNT];
    uint8_t flags[64];

    int cycleOn, cycleFile, cyclePos, cycleWait, cycleDest;

    ShellWait wait;
    int waitCount, waitArg, waitStep, waitTotal;
    int scrollDir, scrollSpeed;
    int pagesList, pagesIndex;
    int choiceKind, choicePhase;

    int textFile;
    struct { uint16_t address, code; uint8_t fg, bg; } jpCache[512];
    unsigned int jpCacheCount;
    uint16_t tilePtr;       /* VRAM word address of the next text tile */
    uint16_t tileStack[16];
    int tileDepth;
    ShellWindow windows[WIN_MAX];
    int windowDepth, frameDepth;
    uint16_t frameTiles;
    ShellText text;
    ShellMenu menu;
    uint16_t postCommands;
    int textFrame;

    unsigned int held, previous;
    int pointed;            /* entry of the map a click asked for, or -1 */
    unsigned int click;     /* buttons a click holds down for some frames */
    int clickFrames;
    int music, musicChanged, musicPlaying, musicFrames;
    uint8_t save[THERON_DM1_SAVE_SIZE];
    int saveChanged, slot;
};

static unsigned int le16(const uint8_t* p) {
    return (unsigned int)p[0] | (unsigned int)p[1] << 8;
}

/* --- disc files ---------------------------------------------------------- */

/* Packed files start with 0A 82.  Codes begin at nine bits; 0x100 widens
 * them, lower codes are bytes and higher ones repeat an earlier stretch that
 * lies between two consecutive code pairs. */
static int unpack_file(const uint8_t* in, size_t inSize, uint8_t** out,
                       size_t* outSize) {
    size_t packed, total, limit, bit = 0, end, produced = 0, pairs = 0;
    size_t* starts;
    uint8_t* bytes;
    int width = 9;
    if (inSize < 8 || in[0] != 0x0a || in[1] != 0x82) return 0;
    packed = le16(in + 2);
    total = le16(in + 4);
    if (packed < 7 || packed > inSize || !total) return 0;
    end = (packed - 6) * 8;
    limit = end / 18 + 2;
    bytes = (uint8_t*)calloc(1, total);
    starts = (size_t*)malloc(sizeof(*starts) * limit);
    if (!bytes || !starts) {
        free(bytes);
        free(starts);
        return 0;
    }
    while (produced < total) {
        int half;
        if (pairs >= limit) break;
        starts[pairs++] = produced;
        for (half = 0; half < 2 && produced < total; ++half) {
            unsigned int code;
            for (;;) {
                int i;
                if (bit + (size_t)width > end) goto done;
                code = 0;
                for (i = 0; i < width; ++i, ++bit)
                    code = code << 1 |
                           ((in[6 + (bit >> 3)] >> (7 - (bit & 7))) & 1u);
                if (code != 0x100u) break;
                if (++width > 16) goto done;
            }
            if (code < 0x100u) {
                bytes[produced++] = (uint8_t)code;
            } else {
                size_t i = code - 0x101u, from, to;
                if (i + 1 >= pairs) goto done;
                for (from = starts[i], to = starts[i + 1];
                     from < to && produced < total; ++from)
                    bytes[produced++] = bytes[from];
            }
        }
    }
done:
    free(starts);
    if (produced != total) {
        free(bytes);
        return 0;
    }
    *out = bytes;
    *outSize = total;
    return 1;
}

static const ShellFile* shell_file(TheronDm1Shell* s, int id) {
    ShellFile* f;
    const uint8_t *entry, *data;
    size_t offset, size;
    if (id < 0 || id >= FILE_COUNT) return NULL;
    f = &s->files[id];
    if (f->tried) return f->bytes ? f : NULL;
    f->tried = 1;
    if (s->directory + 3u + 6u * (unsigned int)(id + 1) >
        s->disc.userDataSize)
        return NULL;
    entry = s->disc.userData + s->directory + 3 + 6 * id;
    offset = ((size_t)s->directorySector + le16(entry)) * SECTOR;
    size = le16(entry + 3);
    if (!size) size = entry[2] * SECTOR;
    if (!size || offset + size > s->disc.userDataSize) return NULL;
    data = s->disc.userData + offset;
    if (data[0] == 0x0a && data[1] == 0x82)
        return unpack_file(data, size, &f->bytes, &f->size) ? f : NULL;
    f->bytes = (uint8_t*)malloc(size);
    if (!f->bytes) return NULL;
    memcpy(f->bytes, data, size);
    f->size = size;
    return f;
}

static unsigned int file8(const ShellFile* f, unsigned int at) {
    return f && at < f->size ? f->bytes[at] : 0u;
}

static unsigned int file16(const ShellFile* f, unsigned int at) {
    return file8(f, at) | file8(f, at + 1) << 8;
}

static void file_to_vram(TheronDm1Shell* s, int id, unsigned int address) {
    const ShellFile* f = shell_file(s, id);
    size_t i;
    if (!f) return;
    s->jpCacheCount = 0;
    for (i = 0; i + 1 < f->size && address < VRAM_WORDS; i += 2)
        s->vram[address++] = (uint16_t)le16(f->bytes + i);
}

/* --- background map ------------------------------------------------------ */

/* Map files: height and width in 16x16-block screens at bytes 4 and 5, 512
 * blocks of four cells at 8 and the block numbers at 0x1008 ($43A1). */
static uint16_t map_cell(TheronDm1Shell* s, int column, int row) {
    const ShellFile* f = shell_file(s, s->map);
    int wide, high, screen;
    unsigned int block;
    if (!f) return 0x100;
    wide = (int)file8(f, 5) * 32;
    high = (int)file8(f, 4) * 32;
    if (!wide || !high) return 0x100;
    column = ((column % wide) + wide) % wide;
    row = ((row % high) + high) % high;
    screen = row / 32 * (wide / 32) + column / 32;
    block = file16(f, 0x1008u + 0x200u * (unsigned int)screen +
        2u * (unsigned int)((row % 32) / 2 * 16 + (column % 32) / 2));
    return (uint16_t)file16(f, 8u + 8u * block +
        2u * (unsigned int)((row & 1) * 2 + (column & 1)));
}

static void map_open(TheronDm1Shell* s, int id) {
    const ShellFile* f = shell_file(s, id);
    unsigned int at, i, count;
    s->map = id;
    s->scrollX = s->scrollY = 0;
    s->sourceX = s->sourceY = 0;
    if (!f) return;
    at = file16(f, 2);
    count = file8(f, 6) * 16u;
    if (count > 256u) count = 256u;
    for (i = 0; i < count; ++i) s->target[i] = (uint16_t)(file16(f, at + 2 * i) & 0x1ff);
    if (!s->holdPalette) memcpy(s->cram, s->target, count * sizeof(uint16_t));
}

static void map_draw(TheronDm1Shell* s, int column, int row, int width,
                     int height, int toColumn, int toRow) {
    int x, y;
    for (y = 0; y < height && y < BAT_H; ++y)
        for (x = 0; x < width && x < BAT_W; ++x)
            s->vram[((toRow + y) & (BAT_H - 1)) * BAT_W +
                    ((toColumn + x) & (BAT_W - 1))] =
                map_cell(s, column + x, row + y);
    s->sourceX = (column - toColumn) * 8;
    s->sourceY = (row - toRow) * 8;
}

/* One pixel of scrolling; a new column or row of the map comes in ahead of
 * the edge it moves towards ($4175, $49FA). */
static void map_scroll(TheronDm1Shell* s, int dx, int dy) {
    int i, column, row, ahead;
    s->scrollX += dx;
    s->scrollY += dy;
    column = s->scrollX >> 3;
    row = s->scrollY >> 3;
    if (dx) {
        ahead = dx > 0 ? column + 32 : column;
        for (i = 0; i < BAT_H; ++i)
            s->vram[((row + i) & (BAT_H - 1)) * BAT_W +
                    (ahead & (BAT_W - 1))] =
                map_cell(s, (s->sourceX >> 3) + ahead,
                         (s->sourceY >> 3) + row + i);
    }
    if (dy) {
        ahead = dy > 0 ? row + 30 : row;
        for (i = 0; i < 33; ++i)
            s->vram[(ahead & (BAT_H - 1)) * BAT_W +
                    ((column + i) & (BAT_W - 1))] =
                map_cell(s, (s->sourceX >> 3) + column + i,
                         (s->sourceY >> 3) + ahead);
    }
}

/* --- sprite animation ---------------------------------------------------- */

static void anim_open(TheronDm1Shell* s, int id) {
    const ShellFile* f = shell_file(s, id);
    unsigned int at, i;
    s->anim = id;
    memset(s->objects, 0, sizeof(s->objects));
    memset(s->flags, 0, sizeof(s->flags));
    s->objectsOn = 0;
    if (!f) return;
    at = file16(f, 6);
    for (i = 0; i < 256u; ++i) {
        s->target[256 + i] = (uint16_t)(file16(f, at + 2 * i) & 0x1ff);
    }
    /* Unlike a map's colours these load even while the picture is held dark
     * for a fade ($4CB3). */
    memcpy(s->cram + 256, s->target + 256, 256 * sizeof(uint16_t));
}

static void frame_script(TheronDm1Shell* s, ShellObject* o,
                         const ShellFile* f) {
    int guard;
    unsigned int pc = o->framePc, a, b;
    if (!(o->flags & 2)) return;
    if (o->frameWait && --o->frameWait) return;
    for (guard = 0; guard < 256; ++guard) {
        unsigned int op = file8(f, pc++);
        switch (op) {
        case 0:
            o->frame = (uint8_t)file8(f, pc++);
            o->flags |= 0x80;
            break;
        case 1:
            o->frame = (uint8_t)file8(f, o->frameList);
            o->flags |= 0x80;
            o->frameWait = (uint8_t)(file8(f, o->frameList + 1u) - 1u);
            o->frameList = (uint16_t)(o->frameList + 2);
            if (o->frameWait == 0) o->frameWait = 1;
            goto yield;
        case 2:
            o->frameList = (uint16_t)file16(f, pc);
            pc += 2;
            break;
        case 3:
            o->frameWait = (uint8_t)(file8(f, pc++) - 1u);
            if (o->frameWait == 0) o->frameWait = 1;
            goto yield;
        case 4:
            if (!s->flags[file8(f, pc) & 63]) --pc; else ++pc;
            goto yield;
        case 5: pc = file16(f, pc); break;
        case 6:
            o->frameLoops = (uint8_t)file8(f, pc++);
            o->frameLoopPc = (uint16_t)pc;
            break;
        case 7:
            if (--o->frameLoops) pc = o->frameLoopPc;
            break;
        case 8:
            a = file8(f, pc);
            b = file8(f, pc + 1);
            pc = s->vars[a & 127] == b ? file16(f, pc + 2) : pc + 4;
            break;
        case 9: s->flags[file8(f, pc++) & 63] = 1; goto yield;
        case 10: s->flags[file8(f, pc++) & 63] = 0; goto yield;
        case 11: goto yield;
        case 12: o->flags &= (uint8_t)~1u; goto yield;
        case 13: o->flags &= (uint8_t)~2u; goto yield;
        case 14: o->flags &= (uint8_t)~0x80u; goto yield;
        default: o->flags &= (uint8_t)~2u; goto yield;
        }
    }
yield:
    o->framePc = (uint16_t)pc;
}

static void move_script(TheronDm1Shell* s, ShellObject* o,
                        const ShellFile* f) {
    int guard;
    unsigned int pc = o->movePc, a, b;
    if (!(o->flags & 1)) return;
    if (o->moveWait && --o->moveWait) return;
    for (guard = 0; guard < 256; ++guard) {
        unsigned int op = file8(f, pc++);
        switch (op) {
        case 0:
            o->x = (int16_t)(o->x + (int16_t)file16(f, pc));
            o->y = (int16_t)(o->y + (int16_t)file16(f, pc + 2));
            pc += 4;
            break;
        case 1:
            o->x = (int16_t)file16(f, pc);
            o->y = (int16_t)file16(f, pc + 2);
            pc += 4;
            break;
        case 2:
            a = file8(f, pc) & 126u;
            b = file8(f, pc + 1) & 126u;
            o->x = (int16_t)le16(s->vars + a);
            o->y = (int16_t)le16(s->vars + b);
            pc += 2;
            break;
        case 3:
            o->x = (int16_t)(o->x + (int16_t)file16(f, o->moveList));
            o->y = (int16_t)(o->y + (int16_t)file16(f, o->moveList + 2u));
            o->moveWait = (uint8_t)(file8(f, o->moveList + 4u) - 1u);
            if (o->moveWait == 0) o->moveWait = 1;
            o->moveList = (uint16_t)(o->moveList + 5);
            goto yield;
        case 4:
            o->moveList = (uint16_t)file16(f, pc);
            pc += 2;
            break;
        case 5:
            o->moveWait = (uint8_t)(file8(f, pc++) - 1u);
            if (o->moveWait == 0) o->moveWait = 1;
            goto yield;
        case 6:
            if (!s->flags[file8(f, pc) & 63]) --pc; else ++pc;
            goto yield;
        case 7: pc = file16(f, pc); break;
        case 8:
            o->moveLoops = (uint8_t)file8(f, pc++);
            o->moveLoopPc = (uint16_t)pc;
            break;
        case 9:
            if (--o->moveLoops) pc = o->moveLoopPc;
            break;
        case 10:
            a = file8(f, pc);
            b = file8(f, pc + 1);
            pc = s->vars[a & 127] == b ? file16(f, pc + 2) : pc + 4;
            break;
        case 11: s->flags[file8(f, pc++) & 63] = 1; goto yield;
        case 12: s->flags[file8(f, pc++) & 63] = 0; goto yield;
        case 13: goto yield;
        case 14: o->flags &= (uint8_t)~2u; goto yield;
        case 15: o->flags &= (uint8_t)~1u; goto yield;
        default: o->flags &= (uint8_t)~1u; goto yield;
        }
    }
yield:
    o->movePc = (uint16_t)pc;
}

/* The sprites that the animation shows now.  They stay on the screen when the
 * animation stops ($74F2 in the scripts' memory clears only $27D9). */
static void sprite_list(TheronDm1Shell* s, const ShellFile* f) {
    ShellSprite* list = s->sprites;
    int count = 0, i;
    for (i = 0; i < OBJ_COUNT; ++i) {
        const ShellObject* o = &s->objects[i];
        unsigned int base, at;
        if (!(o->flags & 0x80)) continue;
        base = file16(f, file16(f, 4) + 2u * (unsigned int)i);
        at = base + file16(f, base + 2u * o->frame);
        while (count < 64 && at + 8 <= f->size && file8(f, at + 6) != 0xff) {
            unsigned int attr = file16(f, at + 6);
            int height = (int)(attr >> 12 & 3u);
            list[count].y = (int)(int16_t)file16(f, at) + o->y - 64;
            list[count].x = (int)(int16_t)file16(f, at + 2) + o->x - 32;
            list[count].pattern = file16(f, at + 4) >> 1 & 0x3ffu;
            list[count].attr = attr;
            list[count].w = attr & 0x100u ? 32 : 16;
            list[count].h = height == 0 ? 16 : height == 1 ? 32 : 64;
            ++count;
            at += 8;
        }
    }
    s->spriteCount = count;
}

static void anim_tick(TheronDm1Shell* s) {
    const ShellFile* f;
    int i;
    if (!s->objectsOn) return;
    f = shell_file(s, s->anim);
    if (!f) return;
    for (i = 0; i < OBJ_COUNT; ++i) {
        frame_script(s, &s->objects[i], f);
        move_script(s, &s->objects[i], f);
    }
    sprite_list(s, f);
}

/* --- colours ------------------------------------------------------------- */

static void load_target_palette(TheronDm1Shell* s, int id) {
    const ShellFile* f = shell_file(s, id);
    unsigned int i;
    if (!f) return;
    for (i = 0; i < 512u; ++i) s->target[i] = (uint16_t)(file16(f, 2 * i) & 0x1ff);
}

static uint16_t colour_towards(uint16_t from, uint16_t to, int step) {
    unsigned int out = 0;
    int shift;
    for (shift = 0; shift <= 6; shift += 3) {
        int a = (from >> shift) & 7, b = (to >> shift) & 7;
        int v = a < b ? a + step : a - step;
        if ((a < b && v > b) || (a >= b && v < b)) v = b;
        out |= (unsigned int)v << shift;
    }
    return (uint16_t)out;
}

/* One step to white ($586E of the engine's second bank), with its faults: full
 * blue fills red too, and full red falls back to none while green still
 * rises. */
static uint16_t colour_whiter(uint16_t from) {
    unsigned int blue = (from + 1u) & 7u, red = (from + 8u) & 0x38u;
    unsigned int green = (from >> 6 & 7u) + 1u;
    unsigned int low = blue ? blue | red : 0xffu;
    if (green > 7u) return (uint16_t)(0x100u | 0xc0u | low);
    return (uint16_t)(green >> 2 << 8 | (green & 3u) << 6 | low);
}

static void cycle_tick(TheronDm1Shell* s) {
    const ShellFile* f;
    unsigned int at, i;
    if (!s->cycleOn) return;
    f = shell_file(s, s->cycleFile);
    if (!f) return;
    if (!s->cycleWait) {
        unsigned int op = file8(f, (unsigned int)s->cyclePos);
        if (op == 0) {
            s->cycleOn = 0;
            return;
        }
        if (op == 1) {
            s->cyclePos = (int)file16(f, (unsigned int)s->cyclePos + 1);
            return;
        }
        at = file16(f, (unsigned int)s->cyclePos + 1);
        for (i = 0; i < 16u; ++i)
            s->cram[((unsigned int)s->cycleDest + i) & 511] =
                (uint16_t)(file16(f, at + 2 * i) & 0x1ff);
        s->cycleWait = (int)file8(f, (unsigned int)s->cyclePos + 3);
        s->cyclePos += 4;
    }
    if (s->cycleWait) --s->cycleWait;
}

static int is_jp(const TheronDm1Shell* s) {
    return s->disc.edition == THERON_DM1_EDITION_JP;
}

/* --- text ---------------------------------------------------------------- */

/* The two text palettes at $5E5F of the first program bank ($5E4D), $5E8F in
 * the Japanese program ($5E7D). */
static void text_palette(TheronDm1Shell* s) {
    size_t at = (size_t)s->engine + (is_jp(s) ? 0x1e8fu : 0x1e5fu);
    unsigned int i;
    if (at + 64 > s->disc.userDataSize) return;
    for (i = 0; i < 32u; ++i)
        s->cram[0xe0 + i] =
            (uint16_t)(le16(s->disc.userData + at + 2 * i) & 511u);
}

static uint16_t* bat_at(TheronDm1Shell* s, int x, int y) {
    return &s->vram[(y & (BAT_H - 1)) * BAT_W + (x & (BAT_W - 1))];
}

static void put_tile(TheronDm1Shell* s, unsigned int address,
                     const uint8_t rows[8], int fg, int bg) {
    int y;
    for (y = 0; y < 8; ++y) {
        unsigned int low = 0, high = 0;
        int plane;
        for (plane = 0; plane < 2; ++plane) {
            unsigned int on = (fg >> plane & 1) ? rows[y] : 0u;
            unsigned int off = (bg >> plane & 1) ? (uint8_t)~rows[y] : 0u;
            low |= (on | off) << (8 * plane);
            on = (fg >> (plane + 2) & 1) ? rows[y] : 0u;
            off = (bg >> (plane + 2) & 1) ? (uint8_t)~rows[y] : 0u;
            high |= (on | off) << (8 * plane);
        }
        if (address + (unsigned int)y + 8u < VRAM_WORDS) {
            s->vram[address + (unsigned int)y] = (uint16_t)low;
            s->vram[address + (unsigned int)y + 8u] = (uint16_t)high;
        }
    }
}

/* The Japanese script uses Shift-JIS pairs. Each letter occupies
 * four 8x8 cells in the shell's tile map. */
static int put_jp_glyph(TheronDm1Shell* s, unsigned int high,
                        unsigned int low, int x, int y, int fg, int bg) {
    uint8_t rows[32], tile[8];
    if (!theron_jp_font_glyph((uint8_t)(high?high:low),(uint8_t)(high?low:0),rows)) {
        s->unknown=(int)(high<<8|low);
        s->status=THERON_DM1_SHELL_FAILED;
        return 0;
    }
    unsigned int code = high << 8 | low;
    for (unsigned int i=0;i<s->jpCacheCount;i++) {
        if (s->jpCache[i].code != code || s->jpCache[i].fg != fg ||
            s->jpCache[i].bg != bg) continue;
        unsigned int address=s->jpCache[i].address;
        for (unsigned int dy=0;dy<2;dy++)
            for (unsigned int dx=0;dx<2;dx++)
                *bat_at(s,x+(int)dx,y+(int)dy) =
                    (uint16_t)(0xf000u | ((address >> 4) + dy*2+dx));
        return 1;
    }
    if (s->tilePtr > 0x7fc0u) return 0;
    unsigned int address=s->tilePtr;
    for (unsigned int dy=0;dy<2;dy++) {
        for (unsigned int dx=0;dx<2;dx++) {
            for (unsigned int row=0;row<8;row++)
                tile[row]=rows[(dy*8+row)*2+dx];
            put_tile(s,s->tilePtr,tile,fg,bg);
            *bat_at(s,x+(int)dx,y+(int)dy)=(uint16_t)(0xf000u|s->tilePtr>>4);
            s->tilePtr=(uint16_t)(s->tilePtr+16);
        }
    }
    if (s->jpCacheCount < 512) {
        unsigned int i=s->jpCacheCount++;
        s->jpCache[i].address=(uint16_t)address;
        s->jpCache[i].code=(uint16_t)code;
        s->jpCache[i].fg=(uint8_t)fg;
        s->jpCache[i].bg=(uint8_t)bg;
    }
    return 1;
}

enum { TEXT_END, TEXT_LINE, TEXT_AT_ONCE, TEXT_TYPED, TEXT_PAUSE, TEXT_AUTO,
       TEXT_GLYPH };

/* Reads one letter or control code.  The American texts hold bytes.  The
 * Japanese ones hold two-byte letters only, and six punctuation marks in
 * them are control codes ($5097-$50F3 and $5989 of the program). */
static int text_code(const TheronDm1Shell* s, const ShellFile* f,
                     unsigned int* at, unsigned int* high, unsigned int* low) {
    *high = 0;
    *low = file8(f, (*at)++);
    if (!is_jp(s)) return *low < 6 ? (int)*low : TEXT_GLYPH;
    *high = *low;
    *low = file8(f, (*at)++);
    if (!*high) return TEXT_END;
    if (*high == 0x81u) {
        switch (*low) {
        case 0x97: return TEXT_END;
        case 0x8f: return TEXT_LINE;
        case 0x4e: return TEXT_AT_ONCE;
        case 0x50: return TEXT_TYPED;
        case 0x4f: return TEXT_PAUSE;
        case 0x96: return TEXT_AUTO;
        default: break;
        }
    }
    return TEXT_GLYPH;
}

static void put_glyph(TheronDm1Shell* s, int c, int x, int y, int fg, int bg) {
    /* 8x8 letters at $61C7 of the second program bank. */
    size_t at = (size_t)s->engine + 0x21c7u + (size_t)(c - 0x20) * 8;
    uint8_t rows[8] = {0};
    if (c >= 0x20 && at + 8 <= s->disc.userDataSize)
        memcpy(rows, s->disc.userData + at, 8);
    if (s->tilePtr >= 0x7fc1u) return;
    put_tile(s, s->tilePtr, rows, fg, bg);
    *bat_at(s, x, y) = (uint16_t)(0xf000u | s->tilePtr >> 4);
    s->tilePtr = (uint16_t)(s->tilePtr + 16);
}

static void tile_push(TheronDm1Shell* s) {
    if (s->tileDepth < 16) s->tileStack[s->tileDepth++] = s->tilePtr;
}

static void tile_pop(TheronDm1Shell* s) {
    s->jpCacheCount=0;
    if (s->tileDepth > 0) s->tilePtr = s->tileStack[--s->tileDepth];
}

static void window_keep(TheronDm1Shell* s, int x, int y, int w, int h) {
    ShellWindow* win;
    int i, j;
    if (s->windowDepth >= WIN_MAX) return;
    win = &s->windows[s->windowDepth++];
    win->x = x;
    win->y = y;
    win->w = w < BAT_W ? w : BAT_W;
    win->h = h < BAT_H ? h : BAT_H;
    for (j = 0; j < win->h; ++j)
        for (i = 0; i < win->w; ++i)
            win->cells[j * BAT_W + i] = *bat_at(s, x + i, y + j);
}

static void window_restore(TheronDm1Shell* s) {
    ShellWindow* win;
    int i, j;
    if (s->windowDepth <= 0) return;
    win = &s->windows[--s->windowDepth];
    for (j = 0; j < win->h; ++j)
        for (i = 0; i < win->w; ++i)
            *bat_at(s, win->x + i, win->y + j) = win->cells[j * BAT_W + i];
}

static void window_open(TheronDm1Shell* s, int x, int y, int w, int h, int fg,
                        int bg) {
    static const uint8_t left = 0xc0, right = 0x03;
    int i, j;
    window_keep(s, x, y, w, h);
    if (s->frameDepth == 0) {
        s->frameTiles = s->tilePtr;
        tile_push(s);
        for (i = 0; i < 9; ++i) {
            uint8_t rows[8];
            for (j = 0; j < 8; ++j) {
                rows[j] = i % 3 == 0 ? left : i % 3 == 2 ? right : 0;
                if ((i < 3 && j < 2) || (i >= 6 && j == 7)) rows[j] = 0xff;
            }
            put_tile(s, s->tilePtr, rows, fg, bg);
            s->tilePtr = (uint16_t)(s->tilePtr + 16);
        }
    }
    ++s->frameDepth;
    for (j = 0; j < h; ++j)
        for (i = 0; i < w; ++i) {
            int k = (j == 0 ? 0 : j == h - 1 ? 6 : 3) +
                    (i == 0 ? 0 : i == w - 1 ? 2 : 1);
            *bat_at(s, x + i, y + j) =
                (uint16_t)(0xf000u | ((s->frameTiles >> 4) + (unsigned)k));
        }
}

static void window_close(TheronDm1Shell* s) {
    if (s->frameDepth > 0 && --s->frameDepth == 0) tile_pop(s);
    window_restore(s);
}

static void window_clear(TheronDm1Shell* s, int x, int y, int w, int h) {
    int i, j;
    for (j = 0; j < h; ++j)
        for (i = 0; i < w; ++i)
            *bat_at(s, x + i, y + j) =
                (uint16_t)(0xf000u | ((s->frameTiles >> 4) + 4u));
}

static void highlight(TheronDm1Shell* s, int x, int y, int w, int h, int on) {
    int i, j;
    for (j = 0; j < h; ++j)
        for (i = 0; i < w; ++i) {
            uint16_t* cell = bat_at(s, x + i, y + j);
            *cell = (uint16_t)(on ? *cell & 0xefffu : *cell | 0x1000u);
        }
}

/* Text without a typing pace, as menus use it. */
static void text_print_now(TheronDm1Shell* s, unsigned int at, int x, int y,
                           int fg, int bg) {
    const ShellFile* f = shell_file(s, s->textFile);
    int column = x, guard;
    for (guard = 0; guard < 2048; ++guard) {
        unsigned int high, low;
        int code = text_code(s, f, &at, &high, &low);
        if (code == TEXT_END) return;
        if (code == TEXT_LINE) {
            column = x;
            y += is_jp(s) ? 2 : 1;
        } else if (code != TEXT_GLYPH) {
            continue;
        } else if (is_jp(s)) {
            put_jp_glyph(s, high, low, column, y, fg, bg);
            column += 2;
        } else if (low >= 0x20) {
            put_glyph(s, (int)low, column++, y, fg, bg);
        }
    }
}

static unsigned int skip_strings(const TheronDm1Shell* s, const ShellFile* f,
                                 unsigned int at, int count) {
    unsigned int high, low, guard = 0;
    while (count > 0 && guard++ < 0x10000u)
        if (text_code(s, f, &at, &high, &low) == TEXT_END) --count;
    return at;
}

/* Window and text commands of a text file ($5796).  Returns when the list is
 * done or when a typed text has to run first; the rest continues from
 * `postCommands`. */
static void text_commands(TheronDm1Shell* s, unsigned int at, int textIndex,
                          int depth) {
    const ShellFile* f = shell_file(s, s->textFile);
    int guard;
    if (!f || depth > 4) return;
    for (guard = 0; guard < 64; ++guard) {
        unsigned int op = file8(f, at);
        int x = (int)file8(f, at + 1), y = (int)file8(f, at + 2);
        int w = (int)file8(f, at + 3), h = (int)file8(f, at + 4);
        switch (op) {
        case 0: return;
        case 1:
            window_open(s, x, y, w, h, (int)file8(f, at + 5),
                        (int)file8(f, at + 6));
            at += 7;
            break;
        case 2:
            tile_push(s);
            text_print_now(s, file16(f, at + 6), x, y, w, h);
            at += 10;
            break;
        case 3: window_keep(s, x, y, w, h); at += 5; break;
        case 4: window_restore(s); ++at; break;
        case 5: tile_push(s); ++at; break;
        case 6:
        case 7: tile_pop(s); ++at; break;
        case 8: window_close(s); ++at; break;
        case 9: ++at; break;
        case 10:
        case 11: {
            ShellText* t = &s->text;
            memset(t, 0, sizeof(*t));
            window_open(s, x, y, w, h, (int)file8(f, at + 5),
                        (int)file8(f, at + 6));
            tile_push(s);
            t->active = 1;
            t->delay = 16;
            s->blinkFrames = 0;
            t->innerX = t->startX = op == 10 ? x + 1 : x;
            t->innerY = t->startY = op == 10 ? y + 1 : y;
            t->innerW = op == 10 ? w - 2 : w;
            t->innerH = op == 10 ? h - 2 : h;
            t->x = t->startX;
            t->y = t->startY;
            t->fg = (int)file8(f, at + 7);
            t->bg = (int)file8(f, at + 6);
            t->lines = t->linesLeft = (int)file8(f, at + 9);
            t->text = (uint16_t)skip_strings(s, f, file16(f, at + 10),
                                             textIndex);
            {
                unsigned int next = t->text, high, low;
                if (text_code(s, f, &next, &high, &low) == TEXT_AUTO) {
                    t->autoPage = 1;
                    t->text = (uint16_t)next;
                }
            }
            return;
        }
        case 12:
            text_commands(s, file16(f, at + 1), textIndex, depth + 1);
            at += 3;
            break;
        default: return;
        }
    }
}

/* The mark goes on and off while the program counts its key checks: about 24
 * frames a turn in a menu, 26 under a text ($5C06).  The turn goes on from one
 * menu or page to the next. */
static int blink_turn(TheronDm1Shell* s, int frames) {
    if (++s->blinkFrames < frames) return 0;
    s->blinkFrames = 0;
    s->blinkOff ^= 1;
    return 1;
}

static int text_page_done(TheronDm1Shell* s, unsigned int pressed) {
    ShellText* t = &s->text;
    if (t->autoPage) return --t->pageWait <= 0;
    if (blink_turn(s, 26))
        highlight(s, t->x > t->startX ? t->x - 1 : t->x, t->y, 1,
                  is_jp(s) ? 2 : 1, !s->blinkOff);
    if (!pressed) return 0;
    highlight(s, t->x > t->startX ? t->x - 1 : t->x, t->y, 1,
              is_jp(s) ? 2 : 1, 0);
    return 1;
}

/* One frame of typed text ($4FE4).  Returns 1 when all is shown. */
static int text_tick(TheronDm1Shell* s, unsigned int pressed) {
    const ShellFile* f = shell_file(s, s->textFile);
    ShellText* t = &s->text;
    int guard;
    if (!t->active) return 1;
    if (t->pageWait) {
        if (!t->letGo) {
            if (!text_page_done(s, pressed)) return 0;
            t->letGo = !t->autoPage;
        }
        if (t->letGo && s->held) return 0;     /* $5CB0 */
        t->letGo = 0;
        s->blinkFrames = 0;
        t->pageWait = 0;
        if (t->held == 2) {                /* pause inside the text */
            t->held = 0;
            return 0;
        }
        window_clear(s, t->innerX, t->innerY, t->innerW, t->innerH);
        tile_pop(s);
        tile_push(s);
        t->linesLeft = t->lines;
        t->x = t->startX;
        t->y = t->startY;
        if (t->held == 1) {
            t->active = 0;
            tile_pop(s);
            window_close(s);
            return 1;
        }
    }
    if (t->delay > 0) {
        --t->delay;
        return 0;
    }
    for (guard = 0; guard < 512; ++guard) {
        unsigned int next = t->text, high = 0, low = 0;
        int step = is_jp(s) ? 2 : 1;
        int full = t->x - t->startX + step > t->innerW;
        int code = t->wrap ? TEXT_LINE : text_code(s, f, &next, &high, &low);
        if (code == TEXT_END) {
            t->held = 1;
            if (t->autoPage) {
                t->active = 0;
                tile_pop(s);
                window_close(s);
                return 1;
            }
            t->pageWait = 1;
            return 0;
        }
        /* A full line goes on below; a line end right after it does not
         * count twice ($505F).  The Japanese program also takes one other
         * control code along before it turns the line. */
        if (t->wrap) {
            t->wrap = 0;
        } else if (full && code != TEXT_LINE) {
            if (is_jp(s) && code != TEXT_GLYPH && code != TEXT_AUTO) {
                t->text = (uint16_t)next;
                t->wrap = 1;
            } else {
                code = TEXT_LINE;
            }
        } else {
            t->text = (uint16_t)next;
        }
        if (code == TEXT_LINE) {
            if (--t->linesLeft == 0) {
                t->pageWait = t->autoPage ? 260 : 1;
                return 0;
            }
            t->x = t->startX;
            t->y += step;
        } else if (code == TEXT_AT_ONCE) {
            t->typed = 0;
        } else if (code == TEXT_TYPED) {
            t->typed = 1;
        } else if (code == TEXT_PAUSE) {
            t->held = 2;
            t->pageWait = 1;
            return 0;
        } else if (code == TEXT_GLYPH && (is_jp(s) || low >= 0x20)) {
            if (is_jp(s)) put_jp_glyph(s, high, low, t->x, t->y, t->fg, t->bg);
            else put_glyph(s, (int)low, t->x, t->y, t->fg, t->bg);
            t->x += step;
            if (t->typed && !s->held) return 0;
        }
    }
    return 0;
}

/* --- menus ($591C) ------------------------------------------------------- */

static uint8_t* menu_var(TheronDm1Shell* s, int level) {
    const ShellFile* f = shell_file(s, s->textFile);
    unsigned int at = s->menu.level[level].vars - 0x2780u +
                      file8(f, s->menu.level[level].menu + 14u);
    return &s->vars[at & 127];
}

static void menu_mark(TheronDm1Shell* s, int on) {
    int level = s->menu.depth;
    const ShellFile* f = shell_file(s, s->textFile);
    unsigned int m = s->menu.level[level].menu;
    unsigned int i, n = file8(f, m + 15) & 127u, value = *menu_var(s, level);
    for (i = 0; i < n; ++i)
        if (file8(f, m + 16 + 4 * i) == value)
            highlight(s, (int)file8(f, m + 2),
                      (int)file8(f, m + 17 + 4 * i),
                      (int)file8(f, m + 4), (int)file8(f, m + 5), on);
    if (on) s->blinkFrames = 0;
}

static void menu_enter(TheronDm1Shell* s, int level, unsigned int record) {
    const ShellFile* f = shell_file(s, s->textFile);
    unsigned int menu = file16(f, record + 4);
    s->menu.active = 1;
    s->menu.depth = level;
    s->menu.released = 0;
    s->menu.level[level].record = (uint16_t)record;
    s->menu.level[level].vars = (uint16_t)file16(f, record + 2);
    s->menu.level[level].menu = (uint16_t)(menu + 2);
    s->menu.level[level].list =
        (uint16_t)(menu + file16(f, menu));
    text_commands(s, file16(f, record), 0, 0);
    if (file8(f, menu + 2 + 15) & 0x80)
        *menu_var(s, level) = (uint8_t)file8(f, menu + 2 + 16);
    menu_mark(s, 1);
}

static void menu_leave(TheronDm1Shell* s) {
    const ShellFile* f = shell_file(s, s->textFile);
    int level = s->menu.depth;
    text_commands(s, file16(f, s->menu.level[level].record + 6u), 0, 0);
    if (level == 0) s->menu.active = 0;
    else s->menu.depth = level - 1;
}

/* Returns 1 when the choice is made. */
static int menu_tick(TheronDm1Shell* s, unsigned int pressed) {
    const ShellFile* f = shell_file(s, s->textFile);
    int level = s->menu.depth;
    unsigned int m = s->menu.level[level].menu, n, i, code = 0;
    uint8_t* value = menu_var(s, level);
    if (!s->menu.released) {
        if (!s->held) s->menu.released = 1;
        return 0;
    }
    n = file8(f, m + 15) & 127u;
    if (pressed & (THERON_DM1_BUTTON_UP | THERON_DM1_BUTTON_DOWN)) {
        int down = (pressed & THERON_DM1_BUTTON_DOWN) != 0;
        menu_mark(s, 0);
        for (i = 0; i < n; ++i)
            if (file8(f, m + 16 + 4 * i) == *value) {
                i = down ? (i + 1) % n : (i + n - 1) % n;
                *value = (uint8_t)file8(f, m + 16 + 4 * i);
                break;
            }
        menu_mark(s, 1);
        return 0;
    }
    for (i = 0; i < 8; ++i)
        if ((pressed & (0x80u >> i)) && !code) code = file8(f, m + 6 + i);
    if (code == 0xff) {
        unsigned int next = 0;
        menu_mark(s, 1);
        for (i = 0; i < n; ++i)
            if (file8(f, m + 16 + 4 * i) == *value)
                next = file8(f, m + 19 + 4 * i);
        if (next && level < 2) {
            menu_enter(s, level + 1, s->menu.level[level].list + 8u * next);
            return 0;
        }
        do menu_leave(s); while (s->menu.active);
        return 1;
    }
    if (code == 0xfe) {
        int top = level == 0;
        menu_leave(s);
        if (top) return 1;
        s->menu.released = 0;
        return 0;
    }
    if (blink_turn(s, 24)) {
        const int count = s->blinkFrames;
        menu_mark(s, !s->blinkOff);
        s->blinkFrames = count;
    }
    return 0;
}

static void text_start(TheronDm1Shell* s, int string, int index) {
    const ShellFile* f = shell_file(s, s->textFile);
    unsigned int record;
    if (!f) return;
    s->tileDepth = 0;
    s->windowDepth = s->frameDepth = 0;
    s->text.active = 0;
    record = file16(f, 2u * (unsigned int)string);
    if (file16(f, record + 4)) {
        menu_enter(s, 0, record);
        s->wait = WAIT_MENU;
    } else {
        text_commands(s, file16(f, record), index, 0);
        s->wait = WAIT_TEXT;
    }
}

/* --- saves ($7CE1..$7E37) ------------------------------------------------ */

static uint8_t* save_slot(TheronDm1Shell* s) {
    return s->save + THERON_DM1_SAVE_SLOT_SIZE * (s->slot % 3);
}

/* Which dungeons the map offers: the first alone, then five in any order,
 * then the last ($7C7E).  1 open, 2 done, 0 closed. */
static void map_states(TheronDm1Shell* s) {
    static const uint8_t place[7] = {1, 4, 2, 5, 6, 3, 7};
    unsigned int done = s->save[THERON_DM1_SAVE_SLOT_SIZE * s->slot] & 0x7fu;
    int i, count = 0;
    for (i = 1; i < 8; ++i) s->vars[i] = 0;
    if (!(done & 1u)) {
        s->vars[1] = 1;
        return;
    }
    s->vars[1] = 2;
    for (i = 1; i < 6; ++i) {
        int is = (done >> i) & 1u;
        s->vars[place[i]] = is ? 2 : 1;
        count += is;
    }
    if (count == 5) s->vars[7] = (done & 0x40u) ? 2 : 1;
}

/* --- script -------------------------------------------------------------- */

static unsigned int mem8(const TheronDm1Shell* s, unsigned int at) {
    return at >= MEM_BASE && at < MEM_BASE + MEM_SIZE ? s->mem[at - MEM_BASE]
                                                      : 0u;
}

static unsigned int mem16(const TheronDm1Shell* s, unsigned int at) {
    return mem8(s, at) | mem8(s, at + 1) << 8;
}

static void wait_frames(TheronDm1Shell* s, int frames) {
    s->wait = WAIT_FRAMES;
    s->waitCount = frames > 0 ? frames : 1;
}

static void clear_cells(TheronDm1Shell* s) {
    int i;
    for (i = 0; i < BAT_W * BAT_H; ++i) s->vram[i] = 0x100;
}

static void start_fade_out(TheronDm1Shell* s, int kind) {
    /* 0 to black, 1 to white, 2 the quicker fade to black. */
    memcpy(s->fadeFrom, s->cram, sizeof(s->fadeFrom));
    s->cycleOn = 0;
    s->wait = WAIT_FADE_OUT;
    s->waitArg = kind;
    s->waitCount = 0;
    s->waitStep = 0;
    s->waitTotal = kind == 2 ? 5 : 9;
}

/* The program calls these routines from its scripts by address. */
static void run_native(TheronDm1Shell* s, unsigned int address) {
    if (mem8(s, address) == 0xa9 && mem8(s, address + 1) == 0x4c &&
        mem16(s, address + 3) == 0x40d9) {
        /* SELECT or RUN continues the script elsewhere from now on. */
        unsigned int to = mem8(s, address + 6) | mem8(s, address + 11) << 8;
        s->skipPc = (uint16_t)(mem8(s, to + 9) | mem8(s, to + 13) << 8);
        return;
    }
    /* The JP script bank retains the initial helpers and inserts two bytes
     * before the map helpers. Normalize only the routines implemented here.
     * Script addresses and all data pointers remain in the original edition. */
    if (s->disc.edition == THERON_DM1_EDITION_JP) {
        switch (address) {
        case 0x7077: address = 0x7075; break;
        case 0x707f: address = 0x707d; break;
        case 0x7091: address = 0x708f; break;
        case 0x70dc: address = 0x70da; break;
        case 0x70f8: address = 0x70f6; break;
        case 0x7134: address = 0x7132; break;
        case 0x718e: address = 0x718c; break;
        case 0x71a8: address = 0x71a6; break;
        case 0x7318: address = 0x7316; break;
        case 0x7497: address = 0x7495; break;
        case 0x74a9: address = 0x74a7; break;
        case 0x74f4: address = 0x74f2; break;
        case 0x7554: address = 0x7552; break;
        case 0x755f: address = 0x755d; break;
        case 0x75c8: address = 0x75c6; break;
        case 0x7762: address = 0x7760; break;
        case 0x777c: address = 0x777a; break;
        case 0x78ec: address = 0x78ea; break;
        case 0x7c80: address = 0x7c7e; break;
        case 0x7de5: address = 0x7de3; break;
        case 0x7e0f: address = 0x7e0d; break;
        case 0x7e39: address = 0x7e37; break;
        }
    }
    int ending = s->entry == THERON_DM1_SHELL_ENDING && mem16(s, 0x6800) == 0x680a &&
                 address >= 0x7000 && address < 0x7400;
    if (address == 0x6109) {
        s->skipPc = 0;
        return;
    }
    if (address == 0xe018 || address == 0x6d89) {
        s->music = 0;
        s->musicChanged = 1;
        return;
    }
    if (address == 0xe000) {
        s->status = THERON_DM1_SHELL_FINISHED;
        return;
    }
    if (address == 0x61c4) {
        s->status = THERON_DM1_SHELL_START_DUNGEON;
        return;
    }
    if (address == 0x74f2 || (ending && address == 0x70da)) {
        s->objectsOn = 0;
        return;
    }
    if (address == 0x78ea || (ending && address == 0x7316)) {
        load_target_palette(s, s->vars[0]);
        return;
    }
    if (address == 0x7760 || (ending && address == 0x718c)) {
        s->cycleFile = s->vars[0];
        s->cyclePos = 0;
        return;
    }
    if (address == 0x777a || (ending && address == 0x71a6)) {
        load_target_palette(s, s->vars[0]);
        s->holdPalette = 0;
        s->wait = WAIT_FLASH;
        s->waitCount = 0;
        s->waitStep = 0;
        return;
    }
    if (address == 0x7495 || (ending && address == 0x707d)) {
        s->bgOn = 0;
        return;
    }
    if (ending && address == 0x7075) {
        s->bgOn = s->spritesOn = 0;
        return;
    }
    if (address == 0x74a7 || (ending && address == 0x708f)) {
        s->bgOn = s->spritesOn = 1;
        return;
    }
    if (ending && address == 0x7132) {
        s->wait = WAIT_PAGES;
        s->pagesList = (int)le16(s->vars + 1);
        s->pagesIndex = 0;
        s->waitCount = 0;
        return;
    }
    if (ending && address == 0x70f6) {
        s->wait = WAIT_TILE_WIPE;
        s->waitStep = 0;
        s->waitCount = 0;
        return;
    }
    switch (address) {
    case 0x7552: s->wait = WAIT_BUTTON; return;
    case 0x6e3e:
        s->wait = WAIT_CHOICE;
        s->choiceKind = 0;
        s->choicePhase = 0;
        return;
    case 0x6da4:
        s->wait = WAIT_CHOICE;
        s->choiceKind = 1;
        s->choicePhase = 0;
        s->vars[0] = 0;
        s->vars[0x20] = s->vars[1];
        s->vars[0x21] = s->vars[2];
        s->vars[0x22] = s->vars[3];
        s->vars[0x23] = s->vars[4];
        s->vars[0x24] = s->vars[5];
        s->vars[0x25] = s->vars[6];
        s->vars[0x26] = s->vars[7];
        s->vars[1] = 3;
        s->vars[0x0a] = 0;
        return;
    case 0x7e37:            /* is the chosen file in use? */
        s->slot = s->vars[0x0c] % 3;
        s->vars[0] = *save_slot(s) ? 0xff : 0;
        return;
    case 0x755d: s->vars[0x0d] = 0; return;
    case 0x7c7e:            /* open the chosen file */
        s->slot = s->vars[0x0c] % 3;
        if (!s->vars[9]) {
            memset(save_slot(s), 0, THERON_DM1_SAVE_SLOT_SIZE);
            s->saveChanged = 1;
        }
        map_states(s);
        return;
    case 0x7e0d:
        s->slot = s->save[THERON_DM1_SAVE_SIZE - 1] % 3;
        s->vars[0x0c] = (uint8_t)s->slot;
        s->vars[9] = 0xff;
        return;
    case 0x7de3:
        s->save[THERON_DM1_SAVE_SIZE - 1] = (uint8_t)s->slot;
        s->saveChanged = 1;
        return;
    case 0x75c6: {          /* recolour the finished places on the map */
        int i;
        for (i = 0; i < 7; ++i) {
            unsigned int at = mem16(s, (s->disc.edition == THERON_DM1_EDITION_JP ? 0x764bu : 0x7649u) + 2u * (unsigned int)i);
            int guard;
            if (s->vars[i + 1] != 2) continue;
            for (guard = 0; guard < 16 && mem8(s, at) != 0xff; ++guard) {
                int x = (int)mem8(s, at), y = (int)mem8(s, at + 1);
                int n = (int)mem8(s, at + 2);
                for (; n > 0; --n, ++x) {
                    uint16_t* cell = bat_at(s, x, y);
                    *cell = (uint16_t)((*cell & 0xfffu) |
                                       mem8(s, at + 3) << 8);
                }
                at += 4;
            }
        }
        return;
    }
    default:
        s->unknown = (int)address;
        return;
    }
}

static int command_length(const TheronDm1Shell* s, unsigned int pc) {
    static const uint8_t length[0x56] = {
        3,5,5,5,5,5,5,5, 2,1,3,3,3,3,2,2, 2,4,3,1,3,3,1,2, 2,2,2,2,5,7,2,4,
        1,1,2,2,2,1,1,2, 3,2,2,3,5,2,3,2, 2,1,2,5,2,2,3,2, 4,2,1,2,1,1,4,9,
        3,3,4,2,2,2,2,4, 3,7,2,0,2,4,2,2, 5,3,3,5,2,3};
    unsigned int op = mem8(s, pc);
    if (op == 0x4b) return 4 + 2 * (int)mem8(s, pc + 1);
    return op < 0x56 ? length[op] : 0;
}

static void script_step(TheronDm1Shell* s) {
    unsigned int pc = s->pc, op = mem8(s, pc);
    unsigned int a = mem8(s, pc + 1), b = mem8(s, pc + 2);
    unsigned int c = mem8(s, pc + 3), d = mem8(s, pc + 4);
    int n = command_length(s, pc);
    uint8_t* var = &s->vars[a & 127];
    if (!n) {
        s->unknown = (int)op;
        s->status = THERON_DM1_SHELL_FAILED;
        return;
    }
    s->pc = (uint16_t)(pc + (unsigned int)n);
    switch (op) {
    case 0x00: s->pc = (uint16_t)(a | b << 8); break;
    case 0x01: if (*var == b) s->pc = (uint16_t)(c | d << 8); break;
    case 0x02: if (*var != b) s->pc = (uint16_t)(c | d << 8); break;
    case 0x03: if (*var > b) s->pc = (uint16_t)(c | d << 8); break;
    case 0x04: if (*var < b) s->pc = (uint16_t)(c | d << 8); break;
    case 0x05: if (*var == s->vars[b & 127]) s->pc = (uint16_t)(c | d << 8); break;
    case 0x06: if (*var != s->vars[b & 127]) s->pc = (uint16_t)(c | d << 8); break;
    case 0x07: if (*var > s->vars[b & 127]) s->pc = (uint16_t)(c | d << 8); break;
    case 0x09:
        if (s->depth > 0) s->pc = s->stack[--s->depth];
        else s->status = THERON_DM1_SHELL_FINISHED;
        break;
    case 0x0a: wait_frames(s, (int)(a | b << 8)); break;
    case 0x0b: *var = (uint8_t)b; break;
    case 0x0c: *var = (uint8_t)(*var + b); break;
    case 0x0d: *var = (uint8_t)(*var - b); break;
    case 0x0e: ++*var; break;
    case 0x0f: --*var; break;
    case 0x10:
    case 0x41:
        if (s->depth >= 16) {
            s->status = THERON_DM1_SHELL_FAILED;
            break;
        }
        s->stack[s->depth++] = s->pc;
        s->pc = (uint16_t)(op == 0x41 ? a | b << 8
                                      : mem16(s, 0x6800u + 2u * a));
        break;
    case 0x11:
        s->jpCacheCount=0;
        s->textFile = (int)a;
        s->tilePtr = (uint16_t)(b | c << 8);
        text_palette(s);
        break;
    case 0x12: run_native(s, a | b << 8); break;
    case 0x13: s->spritesOn = s->objectsOn = 1; break;
    case 0x14: {
        const ShellFile* f = shell_file(s, s->anim);
        ShellObject* o = &s->objects[a & 7];
        o->framePc = (uint16_t)file16(f, file16(f, 0) + 2 * b);
        o->flags |= 2;
        break;
    }
    case 0x15: {
        const ShellFile* f = shell_file(s, s->anim);
        ShellObject* o = &s->objects[a & 7];
        o->movePc = (uint16_t)file16(f, file16(f, 2) + 2 * b);
        o->flags |= 1;
        break;
    }
    case 0x16:
        s->objectsOn = 0;
        s->spriteCount = 0;
        memset(s->objects, 0, sizeof(s->objects));
        break;
    case 0x17:
        s->objects[a & 7].flags &= (uint8_t)((a & 0x80) ? 0x7d : 0xfd);
        break;
    case 0x18: s->objects[a & 7].flags &= 0xfe; break;
    case 0x19:
        s->wait = WAIT_FLAG;
        s->waitArg = (int)(a & 63);
        break;
    case 0x1a: s->flags[a & 63] = 1; break;
    case 0x1b: s->flags[a & 63] = 0; break;
    case 0x1c:
        s->wait = WAIT_SCROLL;
        s->scrollDir = (int)a;
        s->waitArg = (int)(b | c << 8);
        s->scrollSpeed = s->waitCount = d ? (int)d : 1;
        break;
    case 0x1d:
        map_draw(s, (int)a, (int)b, (int)c, (int)d, (int)mem8(s, pc + 5),
                 (int)mem8(s, pc + 6));
        break;
    case 0x1e:
    case 0x3b: map_open(s, (int)a); break;
    case 0x1f:
    case 0x47: file_to_vram(s, (int)a, b | c << 8); break;
    case 0x50:
    case 0x53: file_to_vram(s, (int)a, c | d << 8); break;
    case 0x20: s->displayOn = s->bgOn = 1; break;
    case 0x21: s->displayOn = s->spritesOn = 0; break;
    case 0x22: {
        const ShellFile* f = shell_file(s, (int)a);
        if (f) memcpy(s->mem + 0x800, f->bytes,
                      f->size < MEM_SIZE - 0x800 ? f->size : MEM_SIZE - 0x800);
        break;
    }
    case 0x23: text_start(s, (int)a, 0); break;
    case 0x2b:
        text_start(s, (int)a, (int)b);
        break;
    case 0x27:
    case 0x44: anim_open(s, (int)a); break;
    case 0x2a: {
        /* Sixteen tracks, 3 to 18 ($4B3C). */
        s->music = 3 + (int)(a & 15);
        s->musicChanged = 1;
        s->musicPlaying = 1;
        s->musicFrames = 0;
        break;
    }
    case 0x2d: wait_frames(s, (int)a + 1); break;
    case 0x33: s->cram[(a | b << 8) & 511] = (uint16_t)((c | d << 8) & 511); break;
    case 0x34:
        if (a == 0) {
            clear_cells(s);
            wait_frames(s, 1);
        } else {
            start_fade_out(s, a == 1 ? 0 : a == 2 ? 1 : 2);
        }
        break;
    case 0x35:
        if (a == 0) {
            memcpy(s->cram, s->target, sizeof(s->cram));
        } else {
            text_palette(s);
        }
        break;
    case 0x36: {
        int column = (int)a * 32, row = (int)b * 32;
        map_draw(s, column, row, BAT_W, BAT_H, 0, 0);
        break;
    }
    case 0x3a:
    case 0x3d: s->wait = WAIT_BUTTON; break;
    case 0x3c: s->wait = WAIT_MUSIC_OR_BUTTON; break;
    case 0x3e:
        if (a == 0) {
            s->holdPalette = 1;
            if (b == 0) memset(s->cram, 0, sizeof(s->cram));
        } else {
            s->wait = WAIT_FADE_IN;
            s->waitArg = b == 0xff ? 0 : (int)b;
            s->waitTotal = b == 0xff ? 16 : (int)c;
            s->waitCount = 0;
            s->waitStep = 0;
        }
        break;
    case 0x42:
        s->cycleOn = a == 0;
        if (a == 0) {
            s->cycleDest = (int)(b | c << 8) & 511;
            s->cycleWait = 0;
        }
        break;
    /* Loading into and out of the CD unit's memory: files are always at
     * hand here. */
    case 0x08: case 0x25: case 0x26: case 0x39: case 0x45: case 0x46:
    case 0x4c: case 0x4d: case 0x4e: case 0x4f: case 0x51: case 0x52:
    case 0x54: case 0x37: case 0x24: case 0x40:
        break;
    default:
        s->unknown = (int)op;
        break;
    }
}

/* --- waiting ------------------------------------------------------------- */

/* The map's cursor goes down the page; these are the dungeons and the signs. */
static const uint8_t toDungeon[7] = {0, 2, 5, 1, 4, 3, 6};
static const uint8_t toPlace[7] = {1, 4, 2, 5, 6, 3, 7};

static int choice_tick(TheronDm1Shell* s) {
    /* The cursor movement is an animation that the sprites acknowledge with
     * flags 1 and 2 ($6E3E, $6DA4). */
    unsigned int held = s->held;
    int cursor = s->vars[0], from, to;
    if (s->choicePhase == 1) {             /* wait for the acknowledge */
        if (s->flags[s->waitArg]) return 0;
        s->choicePhase = 2;
        return 0;
    }
    if (s->choicePhase == 3) return !s->flags[1];
    if (s->pointed >= 0) {       /* go where the click was, then take it */
        held = cursor < s->pointed ? THERON_DM1_BUTTON_DOWN
             : cursor > s->pointed ? THERON_DM1_BUTTON_UP : THERON_DM1_BUTTON_I;
        if (cursor == s->pointed) s->pointed = -1;
    }
    if (s->choiceKind == 0) {
        if (held == THERON_DM1_BUTTON_DOWN || held == THERON_DM1_BUTTON_UP) {
            s->vars[0] = held == THERON_DM1_BUTTON_DOWN;
            s->flags[2] = 1;
            s->waitArg = 2;
            s->choicePhase = 1;
        } else if (held & (THERON_DM1_BUTTON_I | THERON_DM1_BUTTON_RUN)) {
            s->flags[1] = 1;
            s->flags[0] = 0;
            s->choicePhase = 3;
        }
        return 0;
    }
    if (s->choicePhase == 0) {
        s->flags[1] = 1;
        s->waitArg = 1;
        s->choicePhase = 1;
        return 0;
    }
    if (held & THERON_DM1_BUTTON_I)
        return s->vars[0x1f + toPlace[s->vars[0x0a] % 7]] == 1;
    if (held == THERON_DM1_BUTTON_DOWN && cursor < 6) to = cursor + 1;
    else if (held == THERON_DM1_BUTTON_UP && cursor > 0) to = cursor - 1;
    else return 0;
    from = toPlace[toDungeon[cursor]];
    s->vars[from] = s->vars[0x1f + from];
    s->flags[from] = 1;
    s->vars[0] = (uint8_t)to;
    s->vars[0x0a] = toDungeon[to];
    s->vars[toPlace[toDungeon[to]]] = 3;
    s->flags[toPlace[toDungeon[to]]] = 1;
    s->waitArg = toPlace[toDungeon[to]];
    s->choicePhase = 1;
    return 0;
}

/* Returns 1 when the script may go on. */
static int wait_tick(TheronDm1Shell* s) {
    unsigned int pressed = s->held & ~s->previous;
    int i;
    switch (s->wait) {
    case WAIT_FRAMES: return --s->waitCount <= 0;
    case WAIT_FADE_IN:
        /* Each part of a colour rises to its level over eight steps of nine
         * frames ($5CE4). */
        if (s->waitCount++ % 9) return 0;
        if (s->waitStep++ >= 8) {
            s->holdPalette = 0;
            return 1;
        }
        for (i = s->waitArg * 16;
             i < (s->waitArg + s->waitTotal) * 16 && i < 512; ++i) {
            unsigned int to = s->target[i], step = (unsigned)s->waitStep;
            s->cram[i] = (uint16_t)((to & 7u) * step / 8u |
                (to >> 3 & 7u) * step / 8u << 3 |
                (to >> 6 & 7u) * step / 8u << 6);
        }
        return 0;
    case WAIT_FADE_OUT:
        if (s->waitCount++ % s->waitTotal) return 0;
        if (s->waitStep++ >= 8) return 1;
        for (i = 0; i < 512; ++i)
            s->cram[i] = s->waitArg == 1 ? colour_whiter(s->cram[i])
                : colour_towards(s->fadeFrom[i], 0, s->waitStep);
        return 0;
    case WAIT_FLASH:
        if (s->waitCount++ % 3) return 0;
        for (i = 0; i < 512; ++i)
            s->cram[i] = colour_towards(0x1ff, s->target[i], s->waitStep);
        return s->waitStep++ >= 8;
    case WAIT_FLAG: return !s->flags[s->waitArg];
    case WAIT_SCROLL:
        if (--s->waitCount > 0) return 0;
        s->waitCount = s->scrollSpeed;
        if (s->waitArg-- <= 0) return 1;
        map_scroll(s, s->scrollDir == 1 ? 1 : s->scrollDir == 3 ? -1 : 0,
                   s->scrollDir == 2 ? 1 : s->scrollDir == 0 ? -1 : 0);
        return s->waitArg <= 0;
    case WAIT_BUTTON: return pressed != 0;
    case WAIT_MUSIC_OR_BUTTON:
        if (!s->held && s->musicPlaying) return 0;
        s->music = 0;
        s->musicChanged = 1;
        return 1;
    case WAIT_PAGES:
        if (--s->waitCount > 0) return 0;
        if (s->pagesIndex >= s->vars[0]) return 1;
        i = s->pagesList + 2 * s->pagesIndex++;
        map_draw(s, (int)mem8(s, (unsigned)i), (int)mem8(s, (unsigned)i + 1u),
                 32, 32, 0, 0);
        s->waitCount = s->vars[3] ? s->vars[3] : 1;
        return 0;
    case WAIT_TILE_WIPE:
        if (--s->waitCount > 0) return 0;
        if (s->waitStep >= 32) return 1;
        for (i = 0; i < BAT_W; ++i) {
            uint16_t* cell = bat_at(s, i, s->waitStep);
            *cell = (uint16_t)((*cell + 0x200u) | 0x1000u);
        }
        ++s->waitStep;
        s->waitCount = 16;
        return 0;
    case WAIT_CHOICE: return choice_tick(s);
    case WAIT_TEXT: return text_tick(s, pressed);
    case WAIT_MENU: return menu_tick(s, pressed);
    default: return 1;
    }
}

/* --- interface ----------------------------------------------------------- */

TheronDm1Shell* theron_dm1_shell_create(const TheronDm1Disc* disc) {
    TheronDm1Shell* s;
    if (!disc || !disc->userData ||
        (disc->edition != THERON_DM1_EDITION_US &&
         disc->edition != THERON_DM1_EDITION_JP))
        return NULL;
    if (disc->userDataSize < 0x400u * SECTOR) return NULL;
    s = (TheronDm1Shell*)calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->disc = *disc;
    s->directorySector = 0x3ffu;
    s->directory = 0x3ffu * SECTOR;
    s->engine = 0x3e7u * SECTOR;
    s->scripts = 0x3ebu * SECTOR;
    if (!shell_file(s, 0xab) || !shell_file(s, 0xaf)) {
        theron_dm1_shell_destroy(s);
        return NULL;
    }
    return s;
}

void theron_dm1_shell_destroy(TheronDm1Shell* s) {
    int i;
    if (!s) return;
    for (i = 0; i < FILE_COUNT; ++i) free(s->files[i].bytes);
    free(s);
}

void theron_dm1_shell_set_save(TheronDm1Shell* s, const uint8_t* save) {
    if (!s) return;
    if (save) memcpy(s->save, save, sizeof(s->save));
    else memset(s->save, 0, sizeof(s->save));
    s->slot = s->save[THERON_DM1_SAVE_SIZE - 1] % 3;
}

const uint8_t* theron_dm1_shell_save(const TheronDm1Shell* s) {
    return s ? s->save : NULL;
}

int theron_dm1_shell_take_save_changed(TheronDm1Shell* s) {
    int changed = s ? s->saveChanged : 0;
    if (s) s->saveChanged = 0;
    return changed;
}

void theron_dm1_shell_start(TheronDm1Shell* s, TheronDm1ShellEntry entry,
                            int dungeon) {
    if (!s) return;
    memcpy(s->mem, s->disc.userData + s->scripts, MEM_SIZE);
    memset(s->vars, 0, sizeof(s->vars));
    memset(s->vram, 0, sizeof(s->vram));
    memset(s->cram, 0, sizeof(s->cram));
    memset(s->target, 0, sizeof(s->target));
    memset(s->objects, 0, sizeof(s->objects));
    memset(s->flags, 0, sizeof(s->flags));
    s->vars[0] = (uint8_t)entry;
    s->vars[1] = (uint8_t)dungeon;
    s->entry = entry;
    s->jpCacheCount=0;
    s->pc = MEM_BASE;
    s->depth = 0;
    s->skipPc = 0;
    s->status = THERON_DM1_SHELL_RUNNING;
    s->wait = WAIT_NONE;
    s->displayOn = s->bgOn = s->spritesOn = s->objectsOn = 0;
    s->spriteCount = 0;
    s->holdPalette = 0;
    s->cycleOn = 0;
    s->map = s->anim = -1;
    s->music = 0;
    s->musicChanged = 1;
    s->text.active = s->menu.active = 0;
    s->previous = 0xff;
    s->pointed = -1;
    s->blinkOff = s->blinkFrames = 0;
    s->clickFrames = 0;
}

TheronDm1ShellStatus theron_dm1_shell_tick(TheronDm1Shell* s,
                                           unsigned int heldButtons) {
    int guard;
    if (!s) return THERON_DM1_SHELL_FAILED;
    if (s->status != THERON_DM1_SHELL_RUNNING) return s->status;
    s->previous = s->held;
    s->held = heldButtons & 0xffu;
    if (s->clickFrames > 0) {
        --s->clickFrames;
        s->held |= s->click;
    }
    /* SELECT or RUN leaves the opening and the pages after a dungeon
     * ($40D9).  The original looks between two commands; a short press during
     * a long pause counts here as well. */
    if (s->skipPc && (s->held & ~s->previous &
                      (THERON_DM1_BUTTON_SELECT | THERON_DM1_BUTTON_RUN))) {
        s->pc = s->skipPc;
        s->skipPc = 0;
        s->depth = 0;
        s->wait = WAIT_NONE;
        s->cycleOn = 0;
        s->text.active = s->menu.active = 0;
    }
    for (guard = 0; guard < 4096; ++guard) {
        if (s->wait != WAIT_NONE) {
            if (!wait_tick(s)) break;
            s->wait = WAIT_NONE;
        }
        script_step(s);
        if (s->status != THERON_DM1_SHELL_RUNNING) break;
    }
    anim_tick(s);
    cycle_tick(s);
    return s->status;
}

int theron_dm1_shell_dungeon(const TheronDm1Shell* s) {
    return s ? s->vars[0x0a] % 7 : 0;
}

int theron_dm1_shell_slot(const TheronDm1Shell* s) { return s ? s->slot : 0; }

int theron_dm1_shell_take_music(TheronDm1Shell* s) {
    if (!s || !s->musicChanged) return -1;
    s->musicChanged = 0;
    return s->music;
}

void theron_dm1_shell_set_music_playing(TheronDm1Shell* s, int playing) {
    if (s && !s->musicChanged) s->musicPlaying = playing;
}

unsigned int theron_dm1_shell_script_address(const TheronDm1Shell* s) {
    return s ? s->pc : 0u;
}

int theron_dm1_shell_unknown_command(const TheronDm1Shell* s) {
    return s ? s->unknown : 0;
}

static int tile_pixel(const uint16_t* vram, unsigned int address, int x) {
    unsigned int low, high;
    int bit = 7 - x;
    if (address + 8u >= VRAM_WORDS) return 0;
    low = vram[address];
    high = vram[address + 8u];
    return (int)((low >> bit & 1u) | (low >> (bit + 8) & 1u) << 1 |
                 (high >> bit & 1u) << 2 | (high >> (bit + 8) & 1u) << 3);
}

void theron_dm1_shell_render_rgba(const TheronDm1Shell* shell,
    uint8_t rgba[THERON_DM1_SHELL_WIDTH * THERON_DM1_SHELL_HEIGHT * 4]) {
    TheronDm1Shell* s = (TheronDm1Shell*)shell;
    enum { W = THERON_DM1_SHELL_WIDTH, H = THERON_DM1_SHELL_HEIGHT };
    static uint16_t line[W];
    static uint8_t solid[W], sprite[W];
    const ShellSprite* list = NULL;
    int x, y, i, count = 0;
    if (!rgba) return;
    if (s && s->displayOn && s->spritesOn) {
        count = s->spriteCount;
        list = s->sprites;
    }
    for (y = 0; y < H; ++y) {
        for (x = 0; x < W; ++x) {
            line[x] = 0;
            solid[x] = sprite[x] = 0;
        }
        if (s && s->displayOn && s->bgOn)
            for (x = 0; x < W; ++x) {
                int px = x + s->scrollX, py = y + s->scrollY;
                unsigned int cell = s->vram[(py >> 3 & (BAT_H - 1)) * BAT_W +
                                            (px >> 3 & (BAT_W - 1))];
                int v = tile_pixel(s->vram, (cell & 0xfffu) * 16u +
                                            (unsigned int)(py & 7), px & 7);
                if (v) {
                    line[x] = (uint16_t)((cell >> 12) * 16u + (unsigned)v);
                    solid[x] = 1;
                }
            }
        for (i = 0; i < count; ++i) {
            int row = y - list[i].y, column;
            unsigned int pattern = list[i].pattern;
            if (row < 0 || row >= list[i].h) continue;
            if (list[i].attr & 0x8000u) row = list[i].h - 1 - row;
            if (list[i].w == 32) pattern &= ~1u;
            if (list[i].h == 32) pattern &= ~2u;
            if (list[i].h == 64) pattern &= ~6u;
            pattern += (unsigned int)(row >> 4) * 2u;
            for (column = 0; column < list[i].w; ++column) {
                int sx = list[i].x + column, from = column, v, plane;
                unsigned int address;
                if (sx < 0 || sx >= W || sprite[sx]) continue;
                if (list[i].attr & 0x800u) from = list[i].w - 1 - column;
                address = (pattern + (unsigned int)(from >> 4)) * 64u +
                          (unsigned int)(row & 15);
                if (address + 48u >= VRAM_WORDS) continue;
                for (v = 0, plane = 0; plane < 4; ++plane)
                    v |= (s->vram[address + 16u * (unsigned int)plane] >>
                          (15 - (from & 15)) & 1) << plane;
                if (!v) continue;
                sprite[sx] = 1;
                if (!(list[i].attr & 0x80u) && solid[sx]) continue;
                line[sx] = (uint16_t)(256u + (list[i].attr & 15u) * 16u +
                                      (unsigned int)v);
            }
        }
        for (x = 0; x < W; ++x) {
            /* A screen that is switched off shows colour 0, so a fade goes on. */
            unsigned int colour = s ? s->cram[line[x]] : 0u;
            uint8_t* p = rgba + (y * W + x) * 4;
            p[0] = (uint8_t)((colour >> 3 & 7u) * 255u / 7u);
            p[1] = (uint8_t)((colour >> 6 & 7u) * 255u / 7u);
            p[2] = (uint8_t)((colour & 7u) * 255u / 7u);
            p[3] = 255;
        }
    }
}

/* The box of one animated object as it is drawn now, left top right bottom. */
static int object_box(TheronDm1Shell* s, int index, int box[4]) {
    const ShellFile* f = shell_file(s, s->anim);
    const ShellObject* o = &s->objects[index];
    unsigned int base, at;
    int any = 0;
    if (!f || !(o->flags & 0x80)) return 0;
    base = file16(f, file16(f, 4) + 2u * (unsigned int)index);
    at = base + file16(f, base + 2u * o->frame);
    for (; at + 8 <= f->size && file8(f, at + 6) != 0xff; at += 8) {
        unsigned int attr = file16(f, at + 6), tall = attr >> 12 & 3u;
        int y = (int)(int16_t)file16(f, at) + o->y - 64;
        int x = (int)(int16_t)file16(f, at + 2) + o->x - 32;
        int right = x + (attr & 0x100u ? 32 : 16);
        int bottom = y + (tall == 0 ? 16 : tall == 1 ? 32 : 64);
        if (!any || x < box[0]) box[0] = x;
        if (!any || y < box[1]) box[1] = y;
        if (!any || right > box[2]) box[2] = right;
        if (!any || bottom > box[3]) box[3] = bottom;
        any = 1;
    }
    return any;
}

void theron_dm1_shell_point(TheronDm1Shell* s, int x, int y) {
    /* New game and load game, as the title page draws them. */
    enum { LEFT = 68, RIGHT = 158, NEW_TOP = 139, LOAD_TOP = 156, BOTTOM = 173 };
    int i;
    if (!s || s->status != THERON_DM1_SHELL_RUNNING || s->clickFrames > 0) return;
    if (s->wait == WAIT_MENU && s->menu.active) {
        const ShellFile* f = shell_file(s, s->textFile);
        unsigned int m = s->menu.level[s->menu.depth].menu;
        int n = (int)(file8(f, m + 15) & 127u);
        int left = (int)file8(f, m + 2) * 8, width = (int)file8(f, m + 4) * 8;
        int height = (int)file8(f, m + 5) * 8;
        for (i = 0; i < n; ++i) {
            int top = (int)file8(f, m + 17u + 4u * (unsigned int)i) * 8;
            if (x < left || x >= left + width || y < top || y >= top + height) continue;
            menu_mark(s, 0);
            *menu_var(s, s->menu.depth) = (uint8_t)file8(f, m + 16u + 4u * (unsigned int)i);
            menu_mark(s, 1);
            break;
        }
        if (i == n) return;
    } else if (s->wait == WAIT_CHOICE && s->choiceKind == 0) {
        if (x >= LEFT && x < RIGHT && y >= NEW_TOP && y < BOTTOM) s->pointed = y >= LOAD_TOP;
        return;
    } else if (s->wait == WAIT_CHOICE) {
        for (i = 0; i < 7; ++i) {
            int box[4];
            if (object_box(s, toPlace[toDungeon[i]] - 1, box) &&
                x >= box[0] && x < box[2] && y >= box[1] && y < box[3]) {
                s->pointed = i;
                break;
            }
        }
        return;
    }
    /* RUN leaves the opening; a menu would not know it. */
    s->click = THERON_DM1_BUTTON_I | (s->wait == WAIT_MENU ? 0u : THERON_DM1_BUTTON_RUN);
    s->clickFrames = 4;
}

int theron_dm1_shell_menu_open(const TheronDm1Shell* s) {
    return s && s->menu.active;
}
