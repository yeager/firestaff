#include "m11_modern_page_pictures.h"
#include "m11_modern_item_pictures.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

enum { W = 320, H = 200, CODES = M11_PAGE_WINDOW - 1, SIEVE = 4096 };
static const uint64_t ACROSS = 0x9E3779B97F4A7C15u, DOWN = 0xC2B2AE3D27D4EB4Fu;

typedef struct {
    uint64_t pattern;
    const char *name;
    int8_t x, y, width, height; /* The picture's place from the window's corner. */
    int8_t ground_x, ground_y, ink_x, ink_y; /* From the picture's corner. */
    int8_t inked;
    uint8_t only; /* The page's color at the ink, if that tells it from another. */
} Part;

#ifndef M11_PAGE_PATTERNS /* The test has a list of its own. */
#define M11_PAGE_PATTERNS "m11_modern_page_patterns.inc"
#endif
static const Part PARTS[] = {
#include M11_PAGE_PATTERNS
};
enum { PART_COUNT = (int)(sizeof(PARTS) / sizeof(PARTS[0])) };

/* Whether a pixel equals the next one and the one below. */
static uint64_t code(const uint8_t *at, int stride)
{
    return 1u + (at[0] == at[1]) + 2u * (at[0] == at[stride]);
}

static uint64_t power(uint64_t base, int n)
{
    uint64_t value = 1;
    while (n-- > 0) value *= base;
    return value;
}

uint64_t m11_modern_page_pattern(const uint8_t *window, int stride)
{
    uint64_t pattern = 0;
    for (int y = 0; y < CODES; ++y) {
        uint64_t row = 0;
        for (int x = 0; x < CODES; ++x) row = row * ACROSS + code(window + y * stride + x, stride);
        pattern = pattern * DOWN + row;
    }
    return pattern ? pattern : 1;
}

/* Calls back for every window of the page that passes the sieve, from rolling
 * sums over its rows and columns. */
typedef int (*Found)(void *context, int x, int y, uint64_t pattern);

static void scan(const uint8_t *page, const uint8_t sieve[SIEVE], Found found, void *context)
{
    uint64_t rows[CODES][W], columns[W];
    const uint64_t leave_row = power(ACROSS, CODES), leave_column = power(DOWN, CODES);
    memset(rows, 0, sizeof(rows));
    memset(columns, 0, sizeof(columns));
    for (int y = 0; y < H - 1; ++y) {
        uint64_t *row = rows[y % CODES], sum = 0;
        const uint8_t *line = page + y * W;
        for (int x = 0; x < W - 1; ++x) {
            const int first = x - CODES + 1;
            sum = sum * ACROSS + code(line + x, W);
            if (first > 0) sum -= leave_row * code(line + first - 1, W);
            if (first < 0) continue;
            const uint64_t pattern = columns[first] =
                columns[first] * DOWN + sum - leave_column * row[first];
            row[first] = sum;
            if (y >= CODES - 1 && sieve[pattern >> 52] &&
                found(context, first, y - CODES + 1, pattern)) return;
        }
    }
}

typedef struct { uint64_t pattern; int x, y, found; } Search;

static int search_found(void *context, int x, int y, uint64_t pattern)
{
    Search *search = context;
    if (pattern != search->pattern) return 0;
    search->x = x;
    search->y = y;
    return search->found = 1;
}

int m11_modern_page_search(const uint8_t *page, uint64_t pattern, int *x, int *y)
{
    uint8_t sieve[SIEVE] = {0};
    Search search = {pattern, 0, 0, 0};
    sieve[pattern >> 52] = 1;
    scan(page, sieve, search_found, &search);
    if (!search.found) return 0;
    *x = search.x;
    *y = search.y;
    return 1;
}

typedef struct {
    const uint8_t *page;
    int viewport_x, viewport_y, skip, count;
    M11_PagePart *parts;
} Listing;

static int list_found(void *context, int x, int y, uint64_t pattern)
{
    Listing *list = context;
    for (int i = 0; i < PART_COUNT; ++i) {
        const Part *known = &PARTS[i];
        if (known->pattern != pattern) continue;
        M11_PagePart part = {.x = x + known->x, .y = y + known->y,
            .width = known->width, .height = known->height, .inked = known->inked};
        const int ground_x = part.x + known->ground_x, ground_y = part.y + known->ground_y;
        const int ink_x = part.x + known->ink_x, ink_y = part.y + known->ink_y;
        if (part.x < 0 || part.y < 0 || part.x + part.width > W || part.y + part.height > H ||
            ground_x < 0 || ground_y < 0 || ground_x >= W || ground_y >= H ||
            ink_x < 0 || ink_y < 0 || ink_x >= W || ink_y >= H ||
            (known->only && list->page[ink_y * W + ink_x] != known->only) ||
            (list->skip && part.x + part.width > list->viewport_x && part.x < list->viewport_x + 224 &&
             part.y + part.height > list->viewport_y && part.y < list->viewport_y + 136)) continue;
        for (int k = 0; k < list->count; ++k) {
            const M11_PagePart *other = &list->parts[k];
            if (part.x < other->x + other->width && other->x < part.x + part.width &&
                part.y < other->y + other->height && other->y < part.y + part.height) return 0;
        }
        if (part.inked != M11_PAGE_FLOW) {
            part.rgba = m11_modern_page_picture(known->name, &part.pictureWidth, &part.pictureHeight);
            if (!part.rgba) continue;
        }
        part.ground = list->page[ground_y * W + ground_x];
        part.ink = list->page[ink_y * W + ink_x];
        list->parts[list->count++] = part;
        break;
    }
    return list->count == M11_PAGE_PARTS;
}

enum { SHAPES = 8 };
static struct { int icon, x, y; uint8_t pixels[256]; } shapes[SHAPES];
static int shape_count, shape_cursor;

void m11_modern_page_note_shape(const uint8_t *page, int width, int height,
    int icon, int x, int y)
{
    int i = 0;
    if (!page || width != W || height != H || x < 0 || y < 0 || x > W - 16 || y > H - 16) return;
    while (i < shape_count && (shapes[i].x != x || shapes[i].y != y)) ++i;
    if (i == shape_count) {
        if (shape_count < SHAPES) ++shape_count;
        else i = shape_cursor++ % SHAPES;
    }
    shapes[i].icon = icon;
    shapes[i].x = x;
    shapes[i].y = y;
    for (int row = 0; row < 16; ++row) memcpy(shapes[i].pixels + row * 16, page + (y + row) * W + x, 16);
}

static void list_shape(Listing *list, const uint8_t *drawn, int i)
{
    const uint8_t *noted = shapes[i].pixels, *at = drawn + shapes[i].y * W + shapes[i].x;
    uint8_t ground = 0;
    int kept = 0, bank = -1, clear = -1;
    /* Atari ST 2.1 moves its HUD to the colors from 16, and the light of
     * Theron's Quest to any sixteen. */
    for (int k = 0; k < 256; ++k) {
        const int now = at[k / 16 * W + k % 16];
        if (noted[k]) ground = noted[k];
        if (now % 16) {
            if (bank < 0) bank = now - noted[k];
            if (bank < 0 || bank % 16 || now != noted[k] + bank) return;
            ++kept;
        }
    }
    for (int k = 0; k < 255 && clear < 0; ++k)
        if (k % 16 < 15 && noted[k] == ground && noted[k + 1] == ground) clear = k;
    if (kept < 32 || clear < 0 || list->count == M11_PAGE_PARTS) return;
    const uint8_t *under = list->page + (shapes[i].y + clear / 16) * W + shapes[i].x + clear % 16;
    M11_PagePart part = {.x = shapes[i].x, .y = shapes[i].y, .width = 16, .height = 16,
        .ground = under[0], .ink = under[0], .inked = M11_PAGE_DARK,
        .pictureWidth = 192, .pictureHeight = 192};
    if (under[0] != under[1]) return;
    part.rgba = m11_modern_item_picture(shapes[i].icon);
    if (part.rgba) list->parts[list->count++] = part;
}

/* Whether noted pixels are still on the page: 1, or 2 when every second one
 * was painted over with a single color since. */
static int still_shown(const uint8_t *noted, int stride, const uint8_t *drawn,
    int x, int y, int width, int height)
{
    int parity = -1, color = -1;
    for (int row = 0; row < height; ++row) {
        const uint8_t *was = noted + row * stride, *now = drawn + (y + row) * W + x;
        for (int k = 0; k < width; ++k) {
            if (was[k] == now[k]) continue;
            if (parity < 0) {
                parity = (row ^ k) & 1;
                color = now[k];
            }
            if (((row ^ k) & 1) != parity || now[k] != color) return 0;
        }
    }
    if (parity < 0) return 1;
    for (int row = 0; row < height; ++row)
        for (int k = (row ^ parity) & 1; k < width; k += 2)
            if (drawn[(y + row) * W + x + k] != color) return 0;
    return 2;
}

static struct { int x, y, width, height; } dimmings[2];
static uint8_t before[W * H]; /* The page inside them, before it was dimmed. */

void m11_modern_page_note_dimming(const uint8_t *page, int width, int height,
    int box, int x, int y, int boxWidth, int boxHeight)
{
    if (!page || width != W || height != H || (box & ~1) || x < 0 || y < 0 || boxWidth < 1 ||
        boxHeight < 1 || x + boxWidth > W || y + boxHeight > H) return;
    dimmings[box].x = x;
    dimmings[box].y = y;
    dimmings[box].width = boxWidth;
    dimmings[box].height = boxHeight;
    for (int row = y; row < y + boxHeight; ++row)
        memcpy(before + row * W + x, page + row * W + x, (size_t)boxWidth);
}

/* Look for parts in a dimmed box as it was before. */
static void list_dimmed(Listing *list, const uint8_t *drawn, const uint8_t sieve[SIEVE], int box)
{
    const int x = dimmings[box].x, y = dimmings[box].y;
    const int right = x + dimmings[box].width, bottom = y + dimmings[box].height;
    const uint8_t *page = list->page;
    const int first = list->count;
    int kept = first;
    if (right == x || still_shown(before + y * W + x, W, drawn, x, y, right - x, bottom - y) != 2) return;
    list->page = before;
    scan(before, sieve, list_found, list);
    list->page = page;
    for (int i = first; i < list->count; ++i) {
        M11_PagePart part = list->parts[i];
        if (part.x < x || part.y < y || part.x + part.width > right || part.y + part.height > bottom) continue;
        part.greyed = 1;
        list->parts[kept++] = part;
    }
    list->count = kept;
}

enum { BOARDS = 8, BOARD = 21 };
static struct { int x, y, object, tone, pressed, greyed; uint8_t pixels[BOARD * BOARD]; } boards[BOARDS];
static int board_count, board_cursor;

void m11_modern_page_note_board(const uint8_t *page, int stride, int x, int y,
    int object, int tone, int pressed, int greyed)
{
    int i = 0;
    if (!page || stride != W || x < 0 || y < 0 || x > W - BOARD || y > H - BOARD) return;
    while (i < board_count && (boards[i].x != x || boards[i].y != y)) ++i;
    if (i == board_count) {
        if (board_count < BOARDS) ++board_count;
        else i = board_cursor++ % BOARDS;
    }
    boards[i].x = x;
    boards[i].y = y;
    boards[i].object = object;
    boards[i].tone = tone;
    boards[i].pressed = pressed;
    boards[i].greyed = greyed;
    for (int row = 0; row < BOARD; ++row)
        memcpy(boards[i].pixels + row * BOARD, page + (y + row) * W + x, BOARD);
}

static void list_board(Listing *list, const uint8_t *drawn, int i)
{
    M11_PagePart part = {.x = boards[i].x, .y = boards[i].y, .width = BOARD, .height = BOARD,
        .objectTone = boards[i].tone, .greyed = boards[i].greyed};
    const int shown = still_shown(boards[i].pixels, BOARD, drawn, part.x, part.y, BOARD, BOARD);
    if (!shown) return;
    part.greyed |= shown == 2;
    if (boards[i].object >= 0 && !(part.object = m11_modern_item_picture(boards[i].object))) return;
    part.rgba = m11_modern_page_picture(boards[i].pressed ? "page-board-blank-pressed" : "page-board-blank",
                                        &part.pictureWidth, &part.pictureHeight);
    if (part.rgba && list->count < M11_PAGE_PARTS) list->parts[list->count++] = part;
}

static int on_page(int x, int y, int width, int height)
{
    return x >= 0 && y >= 0 && x + width <= W && y + height <= H;
}

static void list_picture(Listing *list, M11_PagePart part, const char *name)
{
    part.rgba = m11_modern_page_picture(name, &part.pictureWidth, &part.pictureHeight);
    if (part.rgba && list->count < M11_PAGE_PARTS && on_page(part.x, part.y, part.width, part.height))
        list->parts[list->count++] = part;
}

/* The champions in the corner of DM1 and CSB, 19x14 pixels at four places.
 * One may stand right below another, so a window of the scan does not do. */
static void list_marchers(Listing *list)
{
    enum { MARCHER_W = 19, MARCHER_H = 14 };
    static const struct { uint64_t pattern; const char *name; int ink_x, ink_y; } ways[4] = {
        {0x3E681D370E76282Bu, "page-champion-0", 3, 11},
        {0x568BED8D70B54609u, "page-champion-1", 2, 2},
        {0xC059DBF47643820Eu, "page-champion-2", 4, 3},
        {0xD67CD9BE3A327E84u, "page-champion-3", 16, 1},
    };
    static const int places[4][2] = {{281, 0}, {301, 0}, {301, 15}, {281, 15}};
    for (int i = 0; i < 4; ++i) {
        const int x = places[i][0], y = places[i][1];
        uint64_t pattern = 0;
        for (int j = y; j < y + MARCHER_H - 1; ++j) {
            uint64_t row = 0;
            for (int k = x; k < x + MARCHER_W - 1; ++k) row = row * ACROSS + code(list->page + j * W + k, W);
            pattern = pattern * DOWN + row;
        }
        for (int k = 0; k < 4; ++k)
            if (pattern == ways[k].pattern)
                list_picture(list, (M11_PagePart){.x = x, .y = y, .width = MARCHER_W, .height = MARCHER_H,
                    .ground = list->page[14 * W + x],
                    .ink = list->page[(y + ways[k].ink_y) * W + x + ways[k].ink_x],
                    .inked = M11_PAGE_CLOTH}, ways[k].name);
    }
}

enum { SQUAD = 43, CORNER_W = 24, CORNER_H = 19 };
static struct { M11_PageSquad squad; int noted; uint8_t page[W * H]; } party;

void m11_modern_page_note_squad(const uint8_t *page, int stride, const M11_PageSquad *squad)
{
    party.noted = 0;
    if (!page || !squad || stride != W || squad->ground < 0 || squad->ground > 5 ||
        !on_page(squad->x, squad->y, SQUAD, SQUAD)) return;
    for (int i = 0; i < 4; ++i)
        if ((squad->champions[i].shown && (squad->champions[i].direction & ~3)) ||
            (squad->corners[i].shown &&
             !on_page(squad->corners[i].x, squad->corners[i].y, CORNER_W, CORNER_H))) return;
    party.squad = *squad;
    party.noted = 1;
    memcpy(party.page, page, sizeof(party.page));
}

static void list_squad(Listing *list, const uint8_t *drawn)
{
    static const char *const grounds[6] = {
        "page-squad-ground-0", "page-squad-ground-1", "page-squad-ground-2",
        "page-squad-ground-3", "page-squad-ground-4", "page-squad-ground-5"};
    static const char *const champions[4] = {
        "page-squad-champion-0", "page-squad-champion-1",
        "page-squad-champion-2", "page-squad-champion-3"};
    static const char *const bubbles[2][2] = {
        {"page-squad-bubble-ready-high", "page-squad-bubble-ready-low"},
        {"page-squad-bubble-chosen-high", "page-squad-bubble-chosen-low"}};
    static const char *const cards[2][2] = {
        {"page-squad-card-plain-high", "page-squad-card-plain-low"},
        {"page-squad-card-hand-high", "page-squad-card-hand-low"}};
    const M11_PageSquad *squad = &party.squad;
    int shown;
    if (!party.noted) return;
    for (int i = 0; i < 4; ++i) {
        const int x = squad->corners[i].x, y = squad->corners[i].y;
        const int low = squad->corners[i].low != 0, mirrored = squad->corners[i].mirrored != 0;
        if (!squad->corners[i].shown ||
            !(shown = still_shown(party.page + y * W + x, W, drawn, x, y, CORNER_W, CORNER_H))) continue;
        list_picture(list, (M11_PagePart){.x = x, .y = y, .width = CORNER_W, .height = CORNER_H,
            .ground = drawn[(y + low * (CORNER_H - 1)) * W + x + mirrored * (CORNER_W - 1)],
            .mirrored = mirrored, .greyed = squad->corners[i].dimCard || shown == 2},
            cards[squad->corners[i].leader != 0][low]);
        list_picture(list, (M11_PagePart){.x = x + mirrored * (CORNER_W - 18), .y = y + (low ? 0 : 6),
            .width = 18, .height = 13, .over = 100, .mirrored = mirrored,
            .greyed = squad->corners[i].dimBubble || shown == 2}, bubbles[squad->corners[i].chosen != 0][low]);
    }
    shown = still_shown(party.page + squad->y * W + squad->x, W, drawn, squad->x, squad->y, SQUAD, SQUAD);
    if (!shown) return;
    list_picture(list, (M11_PagePart){.x = squad->x, .y = squad->y, .width = SQUAD, .height = SQUAD,
        .ground = drawn[squad->y * W + squad->x + SQUAD / 2], .greyed = shown == 2}, grounds[squad->ground]);
    for (int i = 0; i < 4; ++i)
        if (squad->champions[i].shown)
            list_picture(list, (M11_PagePart){.x = squad->champions[i].x - 1, .y = squad->champions[i].y - 1,
                .width = 19, .height = 19, .ink = squad->champions[i].cloth, .inked = M11_PAGE_CLOTH,
                .over = squad->champions[i].faint ? 45 : 100, .greyed = shown == 2}, champions[squad->champions[i].direction]);
}

/* The slanting lines between the places on a champion's page: steps of one or
 * two pixels across a single color, read as one straight line. */
static void list_line(Listing *list, int x, int y)
{
    const uint8_t *page = list->page, color = page[y * W + x];
    int px = x, py = y, dy = 0, n = 1, top = y, bottom = y;
    float sx = (float)x, sy = (float)y, sxx = (float)(x * x), sxy = (float)(x * y);
    while (px + 1 < W) { /* To the right, straight on or always up or down. */
        int step = 2;
        for (int j = -1; j <= 1; ++j) {
            if (py + j < 0 || py + j >= H || page[(py + j) * W + px + 1] != color) continue;
            if (step != 2 || (j && dy && j != dy)) return;
            step = j;
        }
        if (step == 2) break;
        if (step) dy = step;
        ++px;
        py += step;
        ++n;
        sx += (float)px; sy += (float)py; sxx += (float)(px * px); sxy += (float)(px * py);
    }
    if (py < top) top = py;
    if (py > bottom) bottom = py;
    if (n < 6 || bottom - top < 3 || list->count == M11_PAGE_PARTS) return;
    if (list->skip && px >= list->viewport_x && x < list->viewport_x + 224 &&
        bottom >= list->viewport_y && top < list->viewport_y + 136) return;
    const uint8_t ground = page[(dy > 0 ? bottom : top) * W + x];
    int inked = 0;
    for (int j = top; j <= bottom; ++j) for (int i = x; i <= px; ++i) {
        const uint8_t at = page[j * W + i];
        if (at != color && at != ground) return;
        inked += at == color;
    }
    if (inked != n || ground == color) return;
    const float slope = ((float)n * sxy - sx * sy) / ((float)n * sxx - sx * sx);
    const float start = (sy - slope * sx) / (float)n;
    const float left = (float)x - 0.3f, right = (float)px + 0.3f;
    M11_PagePart part = {.x = x, .y = top, .width = px - x + 1, .height = bottom - top + 1,
        .ground = ground, .ink = color, .inked = M11_PAGE_LINE,
        .line = {left, start + slope * left, right, start + slope * right}};
    list->parts[list->count++] = part;
}

static void list_lines(Listing *list)
{
    for (int y = 1; y + 1 < H; ++y) for (int x = 1; x + 1 < W; ++x) {
        const uint8_t *at = list->page + y * W + x;
        /* A line starts where nothing of its color lies left, above or below. */
        if (at[0] == at[-1] || at[0] == at[-W - 1] || at[0] == at[W - 1] ||
            at[0] == at[-W] || at[0] == at[W]) continue;
        list_line(list, x, y);
    }
}

static void draw_line(const M11_PagePart *part, const uint8_t palette[256][3], int scale, uint8_t *rgba)
{
    const uint8_t *ground = palette[part->ground], *ink = palette[part->ink];
    const float ax = part->line[0], ay = part->line[1];
    const float bx = part->line[2] - ax, by = part->line[3] - ay, length = bx * bx + by * by;
    for (int y = part->y * scale; y < (part->y + part->height) * scale; ++y)
        for (int x = part->x * scale; x < (part->x + part->width) * scale; ++x) {
            uint8_t *to = rgba + ((size_t)y * (size_t)(W * scale) + (size_t)x) * 4u;
            const float px = ((float)x + 0.5f) / (float)scale - 0.5f - ax;
            const float py = ((float)y + 0.5f) / (float)scale - 0.5f - ay;
            float t = (px * bx + py * by) / length, a;
            t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
            a = (0.42f - hypotf(px - t * bx, py - t * by)) * (float)scale + 0.5f;
            a = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
            for (int c = 0; c < 3; ++c)
                to[c] = (uint8_t)((float)ground[c] + ((float)ink[c] - (float)ground[c]) * a + 0.5f);
            to[3] = 255;
        }
}

int m11_modern_page_parts(const uint8_t *page, const uint8_t *drawn, int viewportX, int viewportY,
    int skipViewport, M11_PagePart parts[M11_PAGE_PARTS])
{
    static uint8_t sieve[SIEVE];
    Listing list = {page, viewportX, viewportY, skipViewport, 0, parts};
    for (int i = 0; i < PART_COUNT; ++i) sieve[PARTS[i].pattern >> 52] = 1;
    scan(page, sieve, list_found, &list);
    for (int i = 0; i < 2; ++i) list_dimmed(&list, drawn, sieve, i);
    for (int i = 0; i < shape_count; ++i) list_shape(&list, drawn, i);
    for (int i = 0; i < board_count; ++i) list_board(&list, drawn, i);
    list_marchers(&list);
    list_squad(&list, drawn);
    /* They belong to a champion's page, which shows an eye or an empty place. */
    for (int i = 0; i < list.count; ++i) {
        if (parts[i].width != 16 || parts[i].inked) continue;
        list_lines(&list);
        break;
    }
    return list.count;
}

enum { OBJECT = 192 };

/* How much of the object's picture covers a point, in its own pixels. */
static int object_alpha(const M11_PagePart *part, int x, int y)
{
    return x < 0 || y < 0 || x >= OBJECT || y >= OBJECT ? 0 : part->object[4 * (y * OBJECT + x) + 3];
}

/* The object and its shadow over a color of the board, at u,v source pixels
 * times 192. */
static void draw_object(const M11_PagePart *part, int u, int v, int color[3])
{
    const int x = (u - (part->width - 16) * OBJECT / 2) / 16, y = (v - (part->height - 16) * OBJECT / 2) / 16;
    const int alpha = object_alpha(part, x, y);
    const int shadow = (object_alpha(part, x - 7, y - 7) + object_alpha(part, x - 10, y - 10) +
                        object_alpha(part, x - 13, y - 13)) / 3;
    for (int c = 0; c < 3; ++c) color[c] -= color[c] * shadow * 7 / 2550;
    if (!alpha) return;
    const uint8_t *from = part->object + 4 * (y * OBJECT + x);
    const int grey = (from[0] * 3 + from[1] * 6 + from[2]) * part->objectTone / 1000;
    for (int c = 0; c < 3; ++c) {
        const int value = !part->objectTone ? from[c] : grey > 255 ? 255 : grey;
        color[c] += (value - color[c]) * alpha / 255;
    }
}

void m11_modern_page_draw(const M11_PagePart *part, const uint8_t palette[256][3],
    int scale, uint8_t *rgba)
{
    if (part->inked == M11_PAGE_LINE) {
        draw_line(part, palette, scale, rgba);
        return;
    }
    const int width = part->width * scale, height = part->height * scale;
    const int n = scale < 6 ? 12 / (scale < 2 ? 2 : scale) : 2;
    const uint8_t *ground = palette[part->ground], *ink = palette[part->ink];
    for (int y = 0; y < height; ++y) {
        uint8_t *to = rgba + ((size_t)(part->y * scale + y) * (size_t)(W * scale) +
                              (size_t)(part->x * scale)) * 4u;
        for (int x = 0; x < width; ++x, to += 4) {
            int sum[3] = {0}, alpha = 0;
            for (int k = 0; k < n * n; ++k) {
                const int along = (2 * (n * x + k % n) + 1) * part->pictureWidth / (2 * n * width);
                const int sx = part->mirrored ? part->pictureWidth - 1 - along : along;
                const int sy = (2 * (n * y + k / n) + 1) * part->pictureHeight / (2 * n * height);
                const uint8_t *from = part->rgba + 4 * (sy * part->pictureWidth + sx);
                int seen[3] = {from[0], from[1], from[2]};
                if (part->object)
                    draw_object(part, (2 * (n * x + k % n) + 1) * OBJECT / (2 * n * scale),
                                (2 * (n * y + k / n) + 1) * OBJECT / (2 * n * scale), seen);
                for (int c = 0; c < 3; ++c) {
                    int value = part->greyed ? seen[c] * 3 / 5 : seen[c];
                    if (part->inked == M11_PAGE_DARK) value /= 4;
                    else if (part->inked && (part->inked != M11_PAGE_CLOTH ||
                             (seen[0] == seen[1] && seen[1] == seen[2]))) value = value < 128 ? ink[c] * value / 128 :
                        ink[c] + (255 - ink[c]) * (value - 128) / 127;
                    sum[c] += value * from[3];
                }
                alpha += from[3];
            }
            if (part->over) { /* Some of it, over what is there. */
                for (int c = 0; c < 3; ++c) sum[c] = sum[c] * part->over / 100;
                alpha = alpha * part->over / 100;
            }
            for (int c = 0; c < 3; ++c)
                to[c] = (uint8_t)((sum[c] + (n * n * 255 - alpha) *
                    (part->inked == M11_PAGE_WORD || part->over ? to[c] : ground[c])) / (n * n * 255));
            to[3] = 255;
        }
    }
}
