/* Included by every level program after its addresses: words for the game and
 * the level's own variables. */

static u32 ask(u32 kind, u32 n, const u32 *v)
{
    u32 i;
    for (i = 0; i < n; i++) w32(ARGS + i * 4u, v[i]);
    return nx_program_ask(kind, ARGS);
}
#define ASK(kind, ...) ask(kind, (u32)(sizeof (const u32[]){__VA_ARGS__} / 4u), (const u32[]){__VA_ARGS__})
#define ASK0(kind) nx_program_ask(kind, ARGS)
#define ASK_AT(kind, at) nx_program_ask(kind, at)
#define PRESSED(e) (r8u((e) + 7u) & 8u)
#define SHUT 0xff03u

static inline void vars_init(s32 n, u32 at)
{
    if (n < 0) nx_failed();
    w32(STORE, at); w32(COUNT, (u32)n);
    nx_clear(at, (u32)n * 4u);
}

/* A variable's code: its long, then bits, a byte, half a long or all of it. */
static inline u32 variable(u32 code)
{
    w8(CODE, code);
    if (code & 0x8000u) { w8(CODE + 1u, 0); w8(CODE + 2u, code >> 10 & 0x1fu); w8(CODE + 3u, (code >> 8 & 3u) + 1u); }
    else { w8(CODE + 1u, (code >> 13 & 3u) + 1u); w8(CODE + 2u, code >> 8 & 3u); w8(CODE + 3u, 0); }
    if (r32s(COUNT) <= r8s(CODE)) nx_failed();
    return r32(STORE) + r8u(CODE) * 4u;
}

static inline u32 field(u32 *shift)
{
    u32 part = r8u(CODE + 2u);
    switch (r8u(CODE + 1u)) {
    case 0: *shift = part; return (1u << r8u(CODE + 3u)) - 1u;
    case 1: *shift = part * 8u; return 0xffu;
    case 2: *shift = part ? 16u : 0; return 0xffffu;
    default: *shift = 0; return 0xffffffffu;
    }
}

static inline u32 var(u32 code)
{
    u32 v = r32(variable(code)), shift, mask = field(&shift);
    return v >> shift & mask;
}

/* Returns what the original leaves behind, since some events end with this. */
static inline u32 set_var(u32 code, u32 v)
{
    u32 at = variable(code), shift, mask = field(&shift), bits = (v & mask) << shift;
    w32(at, (r32(at) & ~(mask << shift)) | bits);
    return bits;
}

/* A wall that speaks: a message when somebody touches it. */
static inline u32 say(u32 thing, u32 message)
{
    if (PRESSED(thing)) return SHUT;
    ASK(MESSAGE, message);
    return 1;
}

/* Event 0, the level begins: 0 new, 1 with the variables that were kept,
 * 2 tell which are to be kept. */
static inline u32 begin(u32 p, s32 count, u32 at, u32 kept)
{
    u32 kind = r32(p);
    if (kind < 2u) vars_init(count, at);
    if (kind == 1u) nx_copy(at, r32(p + 4u), kept * 4u);
    if (kind == 2u) { w32(p + 4u, at); w32(p + 8u, kept); }
    return kind;
}

/* A creature: kind, x, y, place, direction, then what it carries. */
#define CREATE(kind, x, y, place, turn, a, b, c) ASK(CREATURE, kind, x, y, place, turn, a, b, c)
