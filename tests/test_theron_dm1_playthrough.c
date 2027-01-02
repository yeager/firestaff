/*
 * Plays Theron's Quest from script files, through the game's own input calls
 * only: movement keys, mouse clicks at the screen places a player would use,
 * and waiting.  It reads the world to find its way and to print what happens,
 * but never writes to it (except "stepback", which stops the event list).
 * Needs the original US Track 02:
 *
 *   FIRESTAFF_THERON_US_TRACK02=<zip, bin or iso> \
 *       test_theron_dm1_playthrough [--new] script.txt ...
 *
 * Exits with 77 when the medium is not given.
 */
#include "asset_find_by_hash.h"
#include "theron_v1_track02.h"
#include "m11_csb_modern_hud.h"
#include "m11_game_view.h"
#include "m11_modern_icon.h"
#include "m11_modern_item_pictures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static M11_GameViewState st;
static unsigned char fb[64000];
static int verbose = 1, tail_quiet;
enum { SW = 7 };
static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
#define P (st.world.party)
static int scene(void) {
    return M11_GameView_GetTheronCampaignFrame(&st, 0, 0, 0);
}
static int ended;
/* A lost game starts again from the same save.  A few ticks are then waited
 * before one of the walks, so that the dice fall differently. */
static int shake, walks;
static unsigned last_tick;
static int last_health; /* of the whole party, before the dungeon ended */
static M11_Dm1RecoveryStore recovery; /* serviced as main_loop_m11.c does */
static int stepped;
/* A mouse and a clock like the main loop's, for a button held down. */
static uint64_t clock_ms = 1000;
static int mouse_x, mouse_y, mouse_down;
static int read_clock(void *user, uint64_t *now) {
    (void)user;
    *now = clock_ms;
    return 1;
}
static int read_mouse(void *user, struct M11_Dm1CurrentMouseState *out) {
    (void)user;
    memset(out, 0, sizeof *out);
    out->x = mouse_x;
    out->y = mouse_y;
    out->buttons = (unsigned)mouse_down;
    return 1;
}
static void tick(int n) {
    while (n-- > 0 && !ended) {
        M11_GameInputResult r = M11_GameView_AdvanceIdleTick(&st);
        if (M11_GameView_ServiceDm1Recovery(&st, &recovery)) stepped++;
        if (r == M11_GAME_INPUT_RETURN_TO_MENU)
            ended = 1;
        if (scene()) {
            ended = 2;
            printf("   the dungeon ends at t%u\n", last_tick);
        } else {
            int i;
            last_tick = (unsigned)st.world.gameTick;
            for (last_health = i = 0; i < P.championCount; i++)
                last_health += P.champions[i].hp.current;
        }
    }
}
static void click(int x, int y) {
    if (ended)
        return;
    if (!scene())
        M11_GameView_Draw(&st, fb, 320, 200);
    M11_GameView_HandlePointer(&st, x, y, 1);
    if (!scene())
        M11_GameView_HandlePointerButtonRelease(&st, x, y, 1);
    tick(1);
}
/* What hangs on the wall ahead, where it is drawn. */
static unsigned hand(void);
static int ahead_holds_thing(void);
static void touch(void) {
    int x = 96, y = 35, w = 32, h = 29;
    M11_GameView_GetD1CWallOrnamentZone(&st, &x, &y, &w, &h);
    if (getenv("TOUCHES"))
        printf("   touch %d %d %dx%d\n", x, y, w, h);
    if (hand() >= 0xfffe) {
        /* A thing in an alcove wants the click on itself. */
        int box[4];
        unsigned short thing;
        /* Another picture draws from the dice: only when a thing is there. */
        if (ahead_holds_thing())
            M11_GameView_Draw(&st, fb, 320, 200);
        if (ahead_holds_thing() &&
            M11_GameView_TheronPileBox(&st, 4, box, &thing)) {
            click((box[0] + box[1]) / 2, 33 + (box[2] + box[3]) / 2);
            return;
        }
    }
    click(x + w / 2, 33 + y + h / 2);
}
static unsigned sq(int x, int y) {
    struct DungeonMapDesc_Compat *m = &st.world.dungeon->maps[P.mapIndex];
    if (x < 0 || y < 0 || x >= m->width || y >= m->height)
        return 0;
    return st.world.dungeon->tiles[P.mapIndex].squareData[x * m->height + y];
}
static unsigned short first(int m, int x, int y) {
    int h = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(st.world.dungeon, m, x, y);
    if (h < 0 || h >= st.world.things->squareFirstThingCount)
        return 0xfffe;
    return st.world.things->squareFirstThings[h];
}
static const int SZ[16] = {4, 6, 4, 8, 16, 4, 4, 4, 4, 8, 4, 0, 0, 0, 8, 4};
static const unsigned char *raw(unsigned short t) {
    int k = t >> 10 & 15;
    return st.world.things->rawThingData[k] + SZ[k] * (t & 1023);
}
static unsigned short nx(unsigned short t) {
    const unsigned char *r = raw(t);
    return r[0] | r[1] << 8;
}
static int group(int x, int y) {
    if (ended)
        return -1;
    unsigned short t;
    int g = 0;
    if (!(sq(x, y) & 16))
        return -1;
    for (t = first(P.mapIndex, x, y); t < 0xfffe && g++ < 60; t = nx(t))
        if ((t >> 10 & 15) == 4)
            return t & 1023;
    return -1;
}
static int doorbtn(int x, int y) {
    unsigned short t;
    if (!(sq(x, y) & 16))
        return 0;
    for (t = first(P.mapIndex, x, y); t < 0xfffe; t = nx(t))
        if ((t >> 10 & 15) == 0)
            return raw(t)[2] & 64;
    return 0;
}
static int avoid[40][3], na, usebtn = 1;
static int belt; /* walk onto teleporters as if they were floor */
static int pass(int x, int y) {
    unsigned q = sq(x, y);
    int i;
    for (i = 0; i < na; i++)
        if (avoid[i][0] == P.mapIndex && avoid[i][1] == x && avoid[i][2] == y)
            return 0;
    switch (q >> 5) {
    case 1:
        return 1;
    case 2:
        return !(q & 8);
    case 3:
        return 0;
    case 4:
        return (q & 7) <= 1 || (q & 7) == 5 || (usebtn && doorbtn(x, y));
    case 5:
        if (!(q & 8) || belt)
            return 1;
        {
            unsigned short t;
            for (t = first(P.mapIndex, x, y); t < 0xfffe; t = nx(t))
                if ((t >> 10 & 15) == 1) {
                    const unsigned char *r = raw(t);
                    int d = r[2] | r[3] << 8;
                    if (!(d >> 14 & 1))
                        return 1;
                    return r[5] == P.mapIndex && (d & 31) == x && (d >> 5 & 31) == y;
                }
            return 0;
        }
    case 6:
        return (q & 5) != 0;
    }
    return 0;
}
static void where(const char *w) {
    int i;
    if (scene()) {
        printf("[%s] scene\n", w);
        return;
    }
    printf("[%s] m%d (%d,%d)%c t%u hand %04x", w, P.mapIndex, P.mapX, P.mapY,
           "NESW"[P.direction & 3], (unsigned)st.world.gameTick,
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&st));
    for (i = 0; i < P.championCount; i++)
        printf(" | %d s%d f%d%s", P.champions[i].hp.current,
               P.champions[i].stamina.current / 10, P.champions[i].food,
               P.champions[i].poisonDose ? " POIS" : "");
    printf("\n");
}
static void in(int k) {
    if (ended)
        return;
    M11_GameView_HandleInput(&st, k);
}
static int face(int d) {
    int n = 0;
    while (!ended && (P.direction & 3) != d && n++ < 12) {
        in(((d - P.direction) & 3) == 3 ? 7 : 8);
        tick(1);
    }
    return (P.direction & 3) == d;
}
/* Stop the event list the way a rejected event does.  The game must go back a
 * few seconds and stay the same campaign, with the disc's own monsters. */
static int stepback(void) {
    unsigned before, after;
    int i, health = 0, health2 = 0, heroes = P.championCount, map = P.mapIndex;
    tick(70);
    for (i = 0; i < P.championCount; i++) health += P.champions[i].hp.current;
    before = (unsigned)st.world.gameTick;
    stepped = 0;
    st.world.pc34NativeTimelineFault = 1; /* the one write to the world */
    tick(1);
    after = (unsigned)st.world.gameTick;
    if (stepped != 1 || st.world.pc34NativeTimelineFault) return 0;
    tick(30);
    for (i = 0; i < P.championCount; i++) health2 += P.champions[i].hp.current;
    printf("   stepped back from t%u to t%u, health %d and %d\n", before, after,
           health, health2);
    return stepped == 1 && after < before && st.world.gameTick == after + 30 &&
           M11_GameView_TheronCampaignActive(&st) && !scene() &&
           P.championCount == heroes && P.mapIndex == map &&
           health > 0 && health2 > 0;
}
/* The whole party walks into a wall until nobody is left. */
static int bump(void) {
    int n, first = -1;
    for (n = 0; n < 6000 && !ended; n++) {
        int x = P.mapX, y = P.mapY, i, health = 0;
        in(1);
        tick(3);
        if (ended)
            break;
        if (P.mapX != x || P.mapY != y || P.direction < 0) {
            in(8); /* no wall here: turn and try the next side */
            tick(2);
            continue;
        }
        for (i = 0; i < P.championCount; i++)
            health += P.champions[i].hp.current;
        if (first < 0)
            first = health;
    }
    printf("   %d steps into a wall, health %d before\n", n, first);
    return ended == 2 && scene() && first > 0;
}
static unsigned char pref[4] = {0, 0, 0, 0};
static int fightlog;
static int hittable(void) {
    return group(P.mapX + DX[P.direction & 3], P.mapY + DY[P.direction & 3]) >= 0;
}
/* the health left in the group ahead */
static int foe(void) {
    int g = group(P.mapX + DX[P.direction & 3], P.mapY + DY[P.direction & 3]), i, sum = 0;
    const unsigned char *r;
    if (g < 0)
        return 0;
    r = raw((unsigned short)(4 << 10 | g));
    for (i = 0; i <= (r[14] >> 5 & 3); i++)
        sum += r[6 + 2 * i] | r[7 + 2 * i] << 8;
    return sum;
}
static void swing(void) {
    int i, before;
    for (i = 0; i < P.championCount && !ended; i++) {
        int x, y, w, h;
        if (P.champions[i].hp.current <= 0 || M11_GameView_ShouldHatchV1ActionIconCell(&st, i))
            continue;
        if (pref[i] == 9)
            continue;
        if (!M11_GameView_GetV1ActionIconCellZone(i, &x, &y, &w, &h))
            continue;
        before = foe();
        click(x + w / 2, y + h / 2);
        if (M11_GameView_GetV1ActionMenuRowZone(pref[i], &x, &y, &w, &h))
            click(x + w / 2, y + h / 2);
        if (fightlog)
            printf("   t%d champion %d: foe %d->%d\n", (int)st.world.gameTick, i, before, foe());
        if (!hittable())
            break;
    }
}
/* one champion may throw fireballs: "mage CHAMPION POWER" */
static int mage = -1;
static char ball[4] = "144";
static int cast(int c, const char *symbols);
static int dispel; /* also use the dispel spell on flames and materializers */
static int ghost(int x, int y) {
    int g = group(x, y);
    int type = g < 0 ? -1 : raw((unsigned short)(4 << 10 | g))[4];
    return type == 8 || (dispel && (type == 11 || type == 19));
}
static int overpits; /* also cast at monsters behind an open pit */
static int zap(void) {
    static const int cost[7] = {0, 13, 20, 27, 34, 41, 48};
    static char q[4] = "152";
    int d, k, x, y;
    if (ended || mage < 0 || mage >= P.championCount || P.champions[mage].hp.current <= 0 ||
        P.champions[mage].mana.current < cost[ball[0] - '0'])
        return 0;
    for (d = 0; d < 4; d++)
        for (k = 1; k < 7; k++) {
            x = P.mapX + k * DX[d];
            y = P.mapY + k * DY[d];
            if (((!overpits || (sq(x, y) >> 5) != 2) && !pass(x, y)) ||
                ((sq(x, y) >> 5) == 4 && (sq(x, y) & 7) > 1))
                break;
            if (group(x, y) < 0)
                continue;
            /* ghosts, flames and the like only feel the dispel spell */
            q[0] = ball[0];
            if (!face(d) || !cast(mage, ghost(x, y) ? q : ball))
                return 0;
            tick(k + 1);
            if (fightlog)
                printf("   t%d spell at %d: foe %d\n", (int)st.world.gameTick, k, foe());
            return 1;
        }
    return 0;
}
static int fight(int max) {
    int n = 0, hp0 = P.champions[0].hp.current, t0 = st.world.gameTick;
    int fx = P.mapX + DX[P.direction & 3], fy = P.mapY + DY[P.direction & 3], g = group(fx, fy);
    int type = g < 0 ? -1 : raw((unsigned short)(4 << 10 | g))[4];
    while (!ended && hittable() && n++ < max) {
        if (zap())
            continue;
        swing();
        tick(1);
    }
    if (n && verbose)
        printf("   fight type %d at (%d,%d) %d rounds t%d hp %d->%d%s\n", type, fx, fy, n, (int)st.world.gameTick - t0, hp0,
               ended ? -1 : P.champions[0].hp.current, hittable() ? " UNFINISHED" : "");
    return !ended;
}
static int side(void) {
    int d;
    for (d = 0; d < 4; d++)
        if (group(P.mapX + DX[d], P.mapY + DY[d]) >= 0 &&
            ((sq(P.mapX + DX[d], P.mapY + DY[d]) >> 5) != 4 ||
             pass(P.mapX + DX[d], P.mapY + DY[d])))
            return d;
    return -1;
}
static int dofight = 1;
static int skirt; /* walk around monsters instead of up to them */
static int fwd(void) {
    int m = P.mapIndex, x = P.mapX, y = P.mapY, d = P.direction, i;
    int tx = x + DX[d], ty = y + DY[d];
    if (group(tx, ty) >= 0 && dofight)
        fight(400);
    if (ended)
        return 0;
    if ((sq(tx, ty) >> 5) == 4 && (sq(tx, ty) & 7) != 0 && (sq(tx, ty) & 7) != 5 &&
        doorbtn(tx, ty) && (sq(tx, ty) & 7) >= 4) {
        click(168, 33 + 48);
        tick(8);
    }
    for (i = 0;
         i < 8 && (sq(tx, ty) >> 5) == 4 && (sq(tx, ty) & 7) != 0 && (sq(tx, ty) & 7) != 5; i++)
        tick(1);
    /* whoever waited behind the door may stand in it now */
    if (!ended && dofight && group(tx, ty) >= 0) fight(400);
    if (ended) return 0;
    in(1);
    tick(1);
    for (i = 0; i < 8 && !ended && P.mapIndex == m && P.mapX == x && P.mapY == y; i++)
        tick(1);
    if (ended)
        return 0;
    return P.mapIndex != m || P.mapX != x || P.mapY != y;
}
static int go(int tx, int ty, int maxs) {
    if ((sq(tx, ty) >> 5) == 0) {
        printf("   WALL\n");
        return 0;
    }
    static int dist[32][32];
    int steps = 0, m = P.mapIndex, stuck = 0;
    while (!ended && (P.mapX != tx || P.mapY != ty) && steps++ < maxs) {
        int qx[1024], qy[1024], a = 0, b = 0, x, y, d, best = -1;
        if (P.mapIndex != m) {
            printf("   moved to other map %d\n", P.mapIndex);
            return 1;
        }
        if (dofight && (d = side()) >= 0) {
            face(d);
            fight(400);
            if (ended)
                return 0;
            continue;
        }
        memset(dist, -1, sizeof dist);
        dist[tx][ty] = 0;
        qx[b] = tx;
        qy[b++] = ty;
        while (a < b) {
            x = qx[a];
            y = qy[a++];
            for (d = 0; d < 4; d++) {
                int u = x + DX[d], v = y + DY[d];
                if (u < 0 || v < 0 || u > 31 || v > 31 || dist[u][v] >= 0)
                    continue;
                if ((u != P.mapX || v != P.mapY) &&
                    (!pass(u, v) || (skirt && group(u, v) >= 0)))
                    continue;
                dist[u][v] = dist[x][y] + 1;
                qx[b] = u;
                qy[b++] = v;
            }
        }
        if (dist[P.mapX][P.mapY] < 0 && skirt && stuck++ < 60) {
            tick(1); /* a monster stands in the way */
            continue;
        }
        if (dist[P.mapX][P.mapY] < 0) {
            printf("   NO WAY to (%d,%d) from (%d,%d)\n", tx, ty, P.mapX, P.mapY);
            return 0;
        }
        {
            int o[4], k;
            o[0] = P.direction & 3;
            o[1] = (o[0] + 1) & 3;
            o[2] = (o[0] + 3) & 3;
            o[3] = (o[0] + 2) & 3;
            for (k = 0; k < 4; k++) {
                d = o[k];
                x = P.mapX + DX[d];
                y = P.mapY + DY[d];
                if (x < 0 || y < 0 || x > 31 || y > 31)
                    continue;
                if (dist[x][y] >= 0 && dist[x][y] == dist[P.mapX][P.mapY] - 1) {
                    best = d;
                    break;
                }
            }
        }
        if (best < 0) {
            printf("   LOST at %d,%d dist %d n%d e%d s%d w%d\n", P.mapX, P.mapY,
                   dist[P.mapX][P.mapY], dist[P.mapX][P.mapY - 1], dist[P.mapX + 1][P.mapY],
                   dist[P.mapX][P.mapY + 1], dist[P.mapX - 1][P.mapY]);
            return 0;
        }
        face(best);
        {
            int ox = P.mapX, oy = P.mapY;
            fwd();
            if (P.mapIndex == m && P.mapX == ox && P.mapY == oy) {
                if (++stuck > 12) {
                    printf("   STUCK\n");
                    return 0;
                }
            } else
                stuck = 0;
            if (P.mapIndex == m && abs(P.mapX - ox) + abs(P.mapY - oy) > 1) {
                printf("   teleported to (%d,%d)\n", P.mapX, P.mapY);
                return !ended;
            }
        }
    }
    return !ended && (P.mapIndex != m || (P.mapX == tx && P.mapY == ty));
}
/* chase the nearest group that can be walked to; returns when none is left or n ticks have
 * passed */
static int chase(int n) {
    int e = (int)st.world.gameTick + n;
    while (!ended && !scene() && (int)st.world.gameTick < e) {
        static int dist[32][32];
        if (zap())
            continue;
        int qx[1024], qy[1024], a = 0, b = 0, d, fx = -1, fy = 0;
        memset(dist, -1, sizeof dist);
        dist[P.mapX][P.mapY] = 0;
        qx[b] = P.mapX;
        qy[b++] = P.mapY;
        while (a < b && fx < 0) {
            int x = qx[a], y = qy[a++];
            for (d = 0; d < 4; d++) {
                int u = x + DX[d], v = y + DY[d];
                if (u < 0 || v < 0 || u > 31 || v > 31 || dist[u][v] >= 0 || !pass(u, v))
                    continue;
                dist[u][v] = 1;
                if (group(u, v) >= 0) {
                    fx = u;
                    fy = v;
                    break;
                }
                qx[b] = u;
                qy[b++] = v;
            }
        }
        if (fx < 0) {
            tick(1);
            if ((d = side()) < 0)
                return 1;
        } else {
            unsigned t = (unsigned)st.world.gameTick;
            go(fx, fy, 1);
            if (!ended && (unsigned)st.world.gameTick == t)
                tick(1);
        }
    }
    return !ended;
}
/* items: slot boxes */
static const int BX[30][2] = {{6, 53},   {62, 53},  {34, 26},  {34, 46},  {34, 66},  {34, 86},
                              {6, 90},   {79, 73},  {62, 90},  {79, 90},  {6, 33},   {6, 73},
                              {62, 73},  {66, 33},  {83, 16},  {100, 16}, {117, 16}, {134, 16},
                              {151, 16}, {168, 16}, {185, 16}, {202, 16}, {83, 33},  {100, 33},
                              {117, 33}, {134, 33}, {151, 33}, {168, 33}, {185, 33}, {202, 33}};
static int ahead_holds_thing(void) {
    int d = P.direction & 3, x = P.mapX + DX[d], y = P.mapY + DY[d], n = 0;
    unsigned short t;
    if (sq(x, y) >> 5)
        return 0;
    for (t = first(P.mapIndex, x, y); t < 0xfffe && n++ < 60; t = nx(t))
        if (t >> 14 == ((d + 2) & 3) && (t >> 10 & 15) >= 5 && (t >> 10 & 15) <= 10)
            return 1;
    return 0;
}
static unsigned hand(void) {
    return DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&st);
}
static int box(int host) {
    return M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(host) - 8;
}
static void inv(int c) {
    in(33 + c);
    tick(1);
}
static void clickbox(int b) {
    click(BX[b][0] + 8, 33 + BX[b][1] + 8);
}
static int hostof(int b) {
    int i;
    for (i = 0; i < CHAMPION_SLOT_COUNT; i++)
        if (box(i) == b)
            return i;
    return -1;
}
static int sub(unsigned t) {
    int k = t >> 10 & 15;
    const unsigned char *r = raw(t);
    if (k == 8)
        return r[3] & 127;
    if (k == 7 || k == 9)
        return 0;
    return r[2] & 127;
}
static const char *nm(unsigned t) {
    static char b[4][24];
    static int i;
    i = (i + 1) & 3;
    if (t >= 0xfffe)
        return "none";
    sprintf(b[i], "%d:%d", t >> 10 & 15, sub(t));
    return b[i];
}
static int stowone(void) {
    int c, b;
    unsigned h = hand();
    if (h >= 0xfffe)
        return 1;
    for (c = 0; c < P.championCount; c++) {
        if (P.champions[c].hp.current <= 0)
            continue;
        for (b = 13; b < 30; b++) {
            int s = hostof(b);
            if (s >= 0 && P.champions[c].inventory[s] >= 0xfffe) {
                inv(c);
                clickbox(b);
                inv(c);
                if (hand() >= 0xfffe) {
                    printf("   stowed %s with %d\n", nm(h), c);
                    return 1;
                }
                printf("   stow failed %s\n", nm(h));
                return 0;
            }
        }
    }
    return 0;
}
static int findit(int k, int s, int *oc, int *ob) {
    int c, i;
    for (c = 0; c < P.championCount; c++)
        for (i = 0; i < CHAMPION_SLOT_COUNT; i++) {
            unsigned t = P.champions[c].inventory[i];
            if (t < 0xfffe && (int)(t >> 10 & 15) == k && sub(t) == s) {
                *oc = c;
                *ob = box(i);
                if (*ob >= 0)
                    return 1;
            }
        }
    return 0;
}
static int take(int k, int s) {
    int c, b;
    if (hand() < 0xfffe) {
        if ((int)(hand() >> 10 & 15) == k && sub(hand()) == s)
            return 1;
        stowone();
    }
    if (!findit(k, s, &c, &b)) {
        printf("   do not have %d:%d\n", k, s);
        return 0;
    }
    inv(c);
    clickbox(b);
    inv(c);
    return hand() < 0xfffe;
}
static int own(int cell) {
    unsigned short t;
    int g = 0;
    if (!(sq(P.mapX, P.mapY) & 16))
        return 0;
    for (t = first(P.mapIndex, P.mapX, P.mapY); t < 0xfffe && g++ < 60; t = nx(t)) {
        int k = t >> 10 & 15;
        if (k >= 5 && k <= 10 && (t >> 14) == cell)
            return 1;
    }
    return 0;
}
static int grab(void) {
    int guard = 0, cell;
    for (cell = 0; cell < 4; cell++)
        while (own(cell) && guard++ < 40 && !ended) {
            int d = P.direction & 3, right, x, y, ok = 0;
            if (cell == d)
                right = 0;
            else if (cell == ((d + 1) & 3))
                right = 1;
            else {
                face(cell);
                continue;
            }
            for (y = 164; y >= 146 && !ok; y -= 4)
                for (x = right ? 130 : 36; x <= (right ? 186 : 96) && !ok; x += 6) {
                    click(x, y);
                    if (hand() < 0xfffe) {
                        ok = 1;
                    }
                }
            if (!ok) {
                printf("   cannot reach item in cell %d\n", cell);
                return 0;
            }
            if (!stowone())
                return 0;
        }
    return 1;
}
/* click the spell area: the champion's tab, two to four symbols, then the cast bar */
static int caster; /* whose spell tab is open */
static int cast(int c, const char *symbols) {
    int before, x;
    if (c >= P.championCount || P.champions[c].hp.current <= 0)
        return 0;
    before = P.champions[c].mana.current;
    if (caster != c) {
        x = c < caster ? 14 * c : 45 + 14 * (c - 1);
        click(233 + x + 7, 46);
        caster = c;
    }
    for (; *symbols; symbols++)
        click(235 + 14 * (*symbols - '1') + 6, 56);
    click(260, 68);
    printf("   champion %d mana %d->%d\n", c, before, P.champions[c].mana.current);
    return P.champions[c].mana.current < before;
}
/* open the chest that a champion holds and move all of it to packs; the empty chest is dropped
 */
static int chest(int c) {
    static const int cx[8] = {117, 106, 111, 128, 145, 162, 179, 196},
                     cy[8] = {59, 76, 93, 98, 101, 103, 104, 105};
    int i, b;
    int old = P.champions[c].inventory[hostof(1)];
    if (!findit(9, 0, &i, &b)) {
        printf("   no chest\n");
        return 0;
    }
    take(9, 0);
    inv(c);
    clickbox(1);
    {
        unsigned h = hand();
        if (h < 0xfffe)
            printf("   swapped out %s\n", nm(h));
    }
    for (i = 0; i < 8; i++) {
        int k = 0;
        if (hand() < 0xfffe) {
            inv(c);
            stowone();
            inv(c);
        }
        click(cx[i] + 8, 33 + cy[i] + 8);
        if (hand() < 0xfffe)
            printf("   from chest: %s\n", nm(hand()));
        (void)k;
    }
    if (hand() < 0xfffe) {
        inv(c);
        stowone();
        inv(c);
    }
    clickbox(1);
    inv(c);
    (void)old;
    return hand() < 0xfffe;
}
static int R[32][32];
static void reach(void) {
    int qx[1024], qy[1024], a = 0, b = 0, d;
    memset(R, -1, sizeof R);
    R[P.mapX][P.mapY] = 0;
    qx[b] = P.mapX;
    qy[b++] = P.mapY;
    while (a < b) {
        int x = qx[a], y = qy[a++];
        for (d = 0; d < 4; d++) {
            int u = x + DX[d], v = y + DY[d];
            if (u < 0 || v < 0 || u > 31 || v > 31 || R[u][v] >= 0 || !pass(u, v))
                continue;
            R[u][v] = R[x][y] + 1;
            if ((sq(u, v) >> 5) == 5 && (sq(u, v) & 8))
                continue;
            qx[b] = u;
            qy[b++] = v;
        }
    }
}
/* wait and print every missile on this level each tick */
/* have a monster follow the party onto a square: wait there until it comes, then step aside,
 * to one given side when it matters; a monster that comes from there is fought */
static int lure(int x, int y, int n, int aside) {
    int e = (int)st.world.gameTick + n, d, k, f = dofight, ok = 0;
    dofight = 0;
    while (!ended && !ok && (int)st.world.gameTick < e) {
        int s = skirt, there;
        skirt = 1; /* round the monster when it stands in the way */
        there = go(x, y, 60);
        skirt = s;
        if (!there) {
            if ((ok = group(x, y) >= 0)) /* it went there by itself */
                break;
            tick(1);
            continue;
        }
        while (!ended && (d = side()) < 0 && (int)st.world.gameTick < e)
            tick(1);
        if (ended || d < 0)
            break;
        if (aside >= 0) {
            if (group(x + DX[aside], y + DY[aside]) >= 0) {
                face(aside);
                fight(300);
                continue;
            }
            go(x + DX[aside], y + DY[aside], 2);
        }
        for (k = 2; k < 5 && aside < 0; k++) {
            int o = (d + (k == 4 ? 3 : k == 3 ? 1 : 2)) & 3;
            if (pass(x + DX[o], y + DY[o]) && group(x + DX[o], y + DY[o]) < 0) {
                go(x + DX[o], y + DY[o], 2);
                break;
            }
        }
        for (k = 0; k < 14 && !ended && !(ok = group(x, y) >= 0); k++)
            tick(1);
    }
    dofight = f;
    return ok;
}
/* stand here, facing one way, and fight only what comes from that side,
 * until the bits of a square have a value */
static int hold(int d, int x, int y, int mask, int v, int n) {
    int e = (int)st.world.gameTick + n;
    while (!ended && (int)st.world.gameTick < e) {
        if (((int)sq(x, y) & mask) == v)
            return 1;
        if (!face(d))
            break;
        if (group(P.mapX + DX[d], P.mapY + DY[d]) >= 0)
            fight(100);
        else
            tick(1);
    }
    return 0;
}
/* hold this square until the door opens, then run through it to a square; a
 * monster keeps the door open, and it may step off again before the party is in */
static int through(int d, int x, int y, int tx, int ty, int n) {
    int e = (int)st.world.gameTick + n, hx = P.mapX, hy = P.mapY;
    while (!ended && (int)st.world.gameTick < e) {
        if (!hold(d, x, y, 7, 0, e - (int)st.world.gameTick)) return 0;
        if (go(tx, ty, 6) && P.mapX == tx && P.mapY == ty) return 1;
        if (ended || ((P.mapX != hx || P.mapY != hy) && !go(hx, hy, 200))) return 0;
    }
    return 0;
}
/* step off this plate and back on, which calls monsters, until so many groups
 * are inside a rectangle */
static int callgroups(int x0, int y0, int x1, int y1, int want, int tries) {
    int hx = P.mapX, hy = P.mapY, back = (P.direction + 2) & 3, facing = P.direction & 3;
    while (tries-- > 0 && !ended) {
        int x, y, seen = 0;
        for (x = x0; x <= x1; x++)
            for (y = y0; y <= y1; y++)
                seen += group(x, y) >= 0;
        if (seen >= want)
            return 1;
        if (!go(hx + DX[back], hy + DY[back], 200) || !go(hx, hy, 200) || !face(facing))
            return 0;
        tick(100);
    }
    return 0;
}
static void track(int n) {
    int x, y;
    while (n-- > 0 && !ended) {
        tick(1);
        if (ended)
            return;
        printf("   t%u", (unsigned)st.world.gameTick);
        for (x = 0; x < 32; x++)
            for (y = 0; y < 32; y++) {
                unsigned short t;
                int g = 0;
                if (!(sq(x, y) & 16))
                    continue;
                for (t = first(P.mapIndex, x, y); t < 0xfffe && g++ < 60; t = nx(t))
                    if ((t >> 10 & 15) >= 14)
                        printf(" %s(%d,%d)", (t >> 10 & 15) == 14 ? "missile" : "blast", x, y);
            }
        printf("\n");
    }
}
static int hurt(void) {
    int i, sum = 0;
    for (i = 0; i < P.championCount; i++)
        sum += P.champions[i].hp.current;
    return sum;
}
/* sleep until everyone is well; wakes up to fight what comes */
static int rest(int max) {
    int end = (int)st.world.gameTick + max, i, well = 0;
    while (!ended && !well && (int)st.world.gameTick < end) {
        int before = hurt();
        if (side() >= 0) {
            chase(40);
            continue;
        }
        in(15);
        for (i = 0; i < 60 && !ended && st.world.partyIsResting && side() < 0; i++) {
            tick(1);
            if (hurt() < before)
                break;
            before = hurt();
        }
        if (!ended && st.world.partyIsResting)
            in(15);
        tick(1);
        well = 1;
        for (i = 0; i < P.championCount; i++)
            if (P.champions[i].hp.current > 0 &&
                (P.champions[i].hp.current * 10 < P.champions[i].hp.maximum * 9 ||
                 (i == mage &&
                  P.champions[i].mana.current * 10 < P.champions[i].mana.maximum * 9)))
                well = 0;
    }
    return !ended;
}
/* get an object of a kind: hold it, or fetch it from a floor square, or hunt the monsters that
 * may carry it */
static int fetch; /* also when one is already carried */
static int need(int k, int u) {
    int n = 30, c, b, x, y;
    while (n-- > 0 && !ended) {
        if (!fetch && findit(k, u, &c, &b))
            return 1;
        {
            int gx = -1, w, h;
            reach();
            w = st.world.dungeon->maps[P.mapIndex].width;
            h = st.world.dungeon->maps[P.mapIndex].height;
            for (x = 0; x < w && gx < 0; x++)
                for (y = 0; y < h; y++) {
                    unsigned short t;
                    int g = 0;
                    if (!(sq(x, y) & 16) || R[x][y] < 0)
                        continue;
                    for (t = first(P.mapIndex, x, y); t < 0xfffe && g++ < 60; t = nx(t))
                        if ((int)(t >> 10 & 15) == k && k >= 5 && sub(t) == u) {
                            gx = x;
                            break;
                        }
                    if (gx >= 0)
                        break;
                }
            if (gx >= 0 && go(gx, y, 200)) {
                grab();
                if (findit(k, u, &c, &b))
                    return 1;
            }
        }
        chase(60);
    }
    return 0;
}
static void items(void) {
    int c, i;
    for (c = 0; c < P.championCount; c++) {
        printf("   c%d:", c);
        for (i = 0; i < CHAMPION_SLOT_COUNT; i++) {
            unsigned t = P.champions[c].inventory[i];
            if (t < 0xfffe)
                printf(" %d=%s", box(i), nm(t));
        }
        printf("\n");
    }
}
static void map(void) {
    int x, y, w = st.world.dungeon->maps[P.mapIndex].width,
              h = st.world.dungeon->maps[P.mapIndex].height;
    for (y = 0; y < h; y++) {
        printf("   %2d ", y);
        for (x = 0; x < w; x++) {
            unsigned q = sq(x, y);
            char c = "#.O>DTF?"[q >> 5];
            if ((q >> 5) == 1 && (q & 16))
                c = ',';
            if ((q >> 5) == 2 && !(q & 8))
                c = 'o';
            if ((q >> 5) == 4 && ((q & 7) == 0 || (q & 7) == 5))
                c = 'd';
            if ((q >> 5) == 5 && !(q & 8))
                c = 't';
            if ((q >> 5) == 6 && (q & 4))
                c = 'f';
            if (group(x, y) >= 0)
                c = 'M';
            if (x == P.mapX && y == P.mapY)
                c = "^)v("[P.direction & 3];
            putchar(c);
        }
        putchar('\n');
    }
}
static void shot(const char *q) {
    const unsigned char *p;
    int w, h, x;
    FILE *f = fopen(q, "wb");
    if (M11_GameView_GetTheronCampaignFrame(&st, &p, &w, &h)) {
        fprintf(f, "P6 %d %d 255\n", w, h);
        for (x = 0; x < w * h; x++)
            fwrite(p + x * 4, 1, 3, f);
    } else {
        M11_GameView_Draw(&st, fb, 320, 200);
        fwrite(fb, 1, 64000, f);
    }
    fclose(f);
}
/* Whether Modern shows the picture of an object at a place of the page. */
static int pictured(int icon, int x, int y) {
    enum { T = 4, SIDE = 16 * T, STEP = M11_MODERN_ICON_SIDE / SIDE };
    static const uint8_t black[256][3];
    static uint8_t rgba[320 * T * 200 * T * 4];
    const uint8_t *picture = m11_modern_item_picture(icon);
    const int mode = st.presentationMode;
    long wrong = 0, seen = 0;
    int i, c, ok;
    if (!picture) return 0;
    st.presentationMode = M12_PRESENTATION_V22_MODERN;
    M11_GameView_Draw(&st, fb, 320, 200);
    ok = M11_CsbModernDrawHud(fb, black, 0, 0, 0, T, rgba);
    st.presentationMode = mode;
    for (i = 0; i < SIDE * SIDE; i++) {
        const uint8_t *to = rgba + (size_t)((y * T + i / SIDE) * 320 * T + x * T + i % SIDE) * 4;
        const uint8_t *from = picture + (size_t)((i / SIDE) * STEP * M11_MODERN_ICON_SIDE +
                                                 i % SIDE * STEP) * 4;
        for (c = 0; c < 3; c++) {
            wrong += labs((long)to[c] - from[c] * from[3] / 255);
            seen += from[c] * from[3] / 255;
        }
    }
    printf("[pictured %d] light %ld, difference %ld\n", icon, seen, wrong);
    return ok && seen > 0 && wrong * 4 < seen;
}
/* Random play on every level of the dungeon, to find events that the game
 * rejects.  The party is moved about and kept alive, so this shows only that
 * the game goes on, not that a player can get there. */
static unsigned dice;
static int roll(int sides) {
    dice = dice * 1103515245u + 12345u;
    return (int)((dice >> 16) % (unsigned)sides);
}
static void strengthen(int hp) {
    int i, s;
    for (i = 0; i < P.championCount; i++) {
        P.champions[i].hp.current = P.champions[i].hp.maximum = (unsigned short)hp;
        P.champions[i].mana.current = P.champions[i].mana.maximum = 900;
        P.champions[i].stamina.current = P.champions[i].stamina.maximum = 9000;
        P.champions[i].food = P.champions[i].water = 1500;
        for (s = 0; s < LIFECYCLE_SKILL_COUNT; s++)
            if (st.world.lifecycle.champions[i].skills20[s].experience < 500000)
                st.world.lifecycle.champions[i].skills20[s].experience = 500000;
    }
}
static int bare(int m, int x, int y) {
    struct DungeonMapDesc_Compat *d = &st.world.dungeon->maps[m];
    unsigned q;
    if (x < 0 || y < 0 || x >= d->width || y >= d->height)
        return 0;
    q = st.world.dungeon->tiles[m].squareData[x * d->height + y];
    return (q >> 5) == 1 && !(q & 16);
}
static int monster(int m, int x, int y) {
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        st.world.dungeon, st.world.things, m, x, y);
    int n = 0;
    while (t != THING_NONE && t != THING_ENDOFLIST && n++ < 64) {
        if (THING_GET_TYPE(t) == THING_TYPE_GROUP)
            return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(st.world.things, t);
    }
    return 0;
}
static int stand(int m, int x, int y, int dir) {
    struct TickResult_Compat result;
    P.mapX = x;
    P.mapY = y;
    F0284_CHAMPION_SetPartyDirection_Compat(&P, dir);
    if (m != st.world.partyMapIndex) {
        memset(&result, 0, sizeof result);
        P.mapIndex = m;
        if (!F0003_WORLD_TransitionPartyMapWithResult_Compat(&st.world, m, &result))
            return 0;
    }
    st.world.newPartyMapIndex = -1;
    return 1;
}
/* Mostly in front of a monster. */
static int place(int m) {
    struct DungeonMapDesc_Compat *d = &st.world.dungeon->maps[m];
    int x = 0, y = 0, dir = roll(4), found = 0, tries, i;
    if (roll(5))
        for (tries = 0; tries < 4000 && !found; tries++) {
            int gx = roll(d->width), gy = roll(d->height), away = 1 + roll(3);
            if (!monster(m, gx, gy))
                continue;
            dir = roll(4);
            found = 1;
            for (i = 1; i <= away; i++)
                found = found && bare(m, gx - DX[dir] * i, gy - DY[dir] * i);
            x = gx - DX[dir] * away;
            y = gy - DY[dir] * away;
        }
    for (tries = 0; tries < 4000 && !found; tries++) {
        x = roll(d->width);
        y = roll(d->height);
        found = bare(m, x, y);
    }
    if (!found)
        return 0;
    return stand(m, x, y, dir);
}
static void anything(void) {
    static const char *spell[8] = {"144", "14", "162", "16", "13", "156", "142", "15"};
    int kind = roll(100);
    if (kind < 45)
        in(1 + roll(8));
    else if (kind < 60)
        cast(roll(P.championCount), spell[roll(8)]);
    else if (kind < 75) {
        click(243 + 22 * roll(4), 100);
        click(270, 91 + 12 * roll(3));
    } else if (kind < 92)
        click(roll(224), 33 + roll(136));
    else
        click(roll(280), roll(29));
}
static int soak(int ticks, int seed) {
    int m, n, levels = st.world.dungeon->header.mapCount, stops = 0;
    const int map = P.mapIndex, x = P.mapX, y = P.mapY, dir = P.direction;
    for (m = 0; m < levels && !ended; m++) {
        int still = 0, moved = 0;
        dice = (unsigned)seed * 7919u + (unsigned)m * 104729u + 1u;
        if (!place(m)) {
            printf("   level %d has no bare floor\n", m);
            continue;
        }
        for (n = 0; n < ticks && !ended; n++) {
            unsigned before = (unsigned)st.world.gameTick;
            strengthen(900);
            if (n % 150 == 149 && (P.mapIndex != m || roll(2)) && !place(m))
                break;
            stepped = 0;
            if (!roll(3))
                anything();
            tick(1);
            if (ended)
                break;
            if (stepped) {
                printf("   STOPPED on level %d at t%u seed %d\n", m, before, seed);
                stops++;
            }
            still = (unsigned)st.world.gameTick != before ? 0 : still + 1;
            moved += !still;
            if (still > 60) {
                printf("   STANDS STILL on level %d at t%u seed %d: %s, %s\n", m, before,
                       seed, st.lastAction, st.lastOutcome);
                stops++;
                break;
            }
        }
        printf("   level %d seed %d: %d ticks%s\n", m, seed, moved,
               ended ? ", the dungeon ended" : "");
    }
    if (ended || !stand(map, x, y, dir))
        return 0;
    if (st.resting)
        click(100, 100);
    if (st.inventoryPanelActive)
        M11_GameView_ToggleInventoryPanel(&st);
    strengthen(100);
    return !stops;
}
static const char *savePath;

/* The finished dungeons of file 1, from the backup RAM record on disk. */
static int saved_mask(void) {
    static unsigned char b[2048];
    size_t n, i;
    FILE *f = fopen(savePath, "rb");
    if (!f)
        return -1;
    n = fread(b, 1, sizeof b, f);
    fclose(f);
    for (i = 0; i + 11 <= n; i++)
        if (!memcmp(b + i, "DMS-SG.001", 10))
            return b[i + 10];
    return -1;
}

static int script(FILE *file) {
    char l[300], q[200];
    int x, y, z, v, n, ok, d;
    while (fgets(l, sizeof l, file)) {
        char *h = strchr(l, '#');
        if (h)
            *h = 0;
        l[strcspn(l, "\n")] = 0;
        if (!l[strspn(l, " ")])
            continue;
        ok = 1;
        if (ended == 1 && !scene()) {
            printf("LEFT THE GAME\n");
            return 0;
        }
        if (!strcmp(l, "won")) {
            if (!scene() || last_health <= 0) {
                printf("NOT WON\n");
                return 0;
            }
            continue;
        }
        if (!strncmp(l, "skip", 4)) {
            int nn = 0;
            sscanf(l, "skip %d", &nn);
            ended = 0;
            for (x = 0; x < 60000 && scene(); x++) {
                if (x % 40 == 0)
                    M11_GameView_HandleInput(&st, 9);
                M11_GameView_AdvanceIdleTick(&st);
                if (nn && x >= nn)
                    break;
            }
            where(l);
            continue;
        }
        if (sscanf(l, "press %d %d", &x, &y) == 2) {
            M11_GameView_HandleInput(&st, x);
            while (y-- > 0 && scene())
                M11_GameView_AdvanceIdleTick(&st);
            ended = 0;
            where(l);
            continue;
        }
        if (sscanf(l, "sceneidle %d", &x) == 1) {
            while (x-- > 0 && scene())
                M11_GameView_AdvanceIdleTick(&st);
            ended = 0;
            where(l);
            continue;
        }
        if (sscanf(l, "present %d", &x) == 1) { /* Original, filtered, upscaled, Modern */
            st.presentationMode = x;
            where(l);
            continue;
        }
        if (sscanf(l, "place %d %d", &x, &y) == 2) { /* hero X stands at Y, as the party looks */
            z = (P.champions[x].cell + 4 - P.direction) & 3;
            ok = z == y && !st.dm1HeldChampionIconOrdinal;
            printf("[%s] stands at %d, held %u\n", l, z, st.dm1HeldChampionIconOrdinal);
            if (!ok) return 0;
            continue;
        }
        if (!strcmp(l, "party")) { /* the names, and four heroes */
            printf("[party]");
            for (x = 0; x < P.championCount; x++)
                printf(" %.8s", (const char *)P.champions[x].name);
            printf("\n");
            ok = P.championCount == 4;
            if (!ok) break;
            continue;
        }
        if (!strcmp(l, "theme ends")) { /* the one shortcut: four minutes of music */
            if (!M11_Audio_CddaSounding(&st.audioState)) {
                puts("SKIP: this medium has no music");
                exit(77);
            }
            M11_Audio_StopCdda(&st.audioState);
            continue;
        }
        if (sscanf(l, "hears %199s", q) == 1) { /* only the background track loops */
            int loops = st.audioState.cddaLoopPcm != NULL;
            ok = M11_Audio_CddaSounding(&st.audioState) &&
                 loops == !strcmp(q, "background") && st.audioState.cddaSourceVolume == 100;
            printf("[%s] loops %d volume %d\n", l, loops, st.audioState.cddaSourceVolume);
            if (!ok) break;
            continue;
        }
        if (sscanf(l, "point %d %d", &x, &y) == 2) { /* where the player sees it */
            M11_GameView_TheronPointer(&st, &x, &y);
            click(x, y);
            where(l);
            continue;
        }
        if (sscanf(l, "press at %d %d", &x, &y) == 2) { /* the button stays down */
            const struct M11_Dm1CurrentMouseProvider mouse = {read_mouse, NULL};
            const struct M11_Dm1SourceHoldClockProvider clock = {read_clock, NULL};
            M11_GameView_TheronPointer(&st, &x, &y);
            M11_GameView_BindDm1CurrentMouse(&st, &mouse);
            (void)M11_GameView_BindDm1SourceHoldClock(&st, &clock);
            mouse_x = x;
            mouse_y = y;
            mouse_down = 2;
            M11_GameView_HandlePointer(&st, x, y, 1);
            tick(1);
            clock_ms += 500;
            (void)M11_GameView_PollDm1SourceHoldClock(&st);
            where(l);
            continue;
        }
        if (!strcmp(l, "let go")) {
            mouse_down = 0;
            M11_GameView_HandlePointerButtonRelease(&st, mouse_x, mouse_y, 2);
            tick(1);
            continue;
        }
        if (sscanf(l, "shield %d %d %d %d", &x, &y, &z, &n) == 4) { /* fire, spells, party, Theron */
            st.world.magic.fireShieldDefense = x;
            st.world.magic.spellShieldDefense = y;
            st.world.magic.partyShieldDefense = z;
            st.world.lifecycle.champions[0].shieldDefense = (int16_t)n;
            continue;
        }
        if (sscanf(l, "hurt %d", &x) == 1) { /* shows a wound; the health stays */
            st.championDamageTimer[0] = x ? 4 : 0;
            st.championDamageAmount[0] = x;
            continue;
        }
        if (sscanf(l, "blow %d", &x) == 1) { /* shows a result; the blow itself is not made */
            st.dm1ActionResultG0513 = x;
            st.dm1ActionIconsTick = (uint32_t)st.world.gameTick + 1u;
            continue;
        }
        if (sscanf(l, "nearly %d %d", &x, &y) == 2) { /* gives a hero experience in a skill */
            st.world.lifecycle.champions[x].skills20[y].experience = 243; /* 244 is the second level */
            continue;
        }
        if (sscanf(l, "reads %199[^\n]", q) == 1) { /* among the messages */
            for (ok = 0, x = 0; x < DM1_V1_MESSAGE_AREA_ROW_COUNT; x++)
                if (strstr(st.dm1V1TextMessage.rows[x].text, q))
                    ok = 1;
            if (!ok) {
                printf("no message \"%s\"\n", q);
                return 0;
            }
            continue;
        }
        if (sscanf(l, "looks %d %d %d %d %i", &x, &y, &z, &n, &v) == 5) {
            unsigned sum = 2166136261u; /* of the colours in a part of the picture */
            M11_GameView_Draw(&st, fb, 320, 200);
            for (d = y; d < y + n; d++)
                for (int at = x; at < x + z; at++)
                    sum = (sum ^ (fb[d * 320 + at] & 15u)) * 16777619u;
            ok = (int)(sum & 0x7fffffffu) == v;
            if (!ok) {
                printf("looks %d %d %d %d 0x%x\n", x, y, z, n, sum & 0x7fffffffu);
                return 0;
            }
            continue;
        }
        if (sscanf(l, "wall text %d", &x) == 1) { /* hangs a text beside the first room */
            st.world.dungeon->tiles[0].squareData[3 * st.world.dungeon->maps[0].height + 4] = 0x10;
            st.world.things->squareFirstThings[12] = (unsigned short)(0x0800 | x);
            st.world.things->textStrings[x].next = THING_ENDOFLIST;
            st.world.things->textStrings[x].visible = 1;
            P.mapX = P.mapY = 3;
            P.direction = 2;
            tick(2);
            continue;
        }
        if (sscanf(l, "hold scroll %d", &x) == 1) { /* puts a scroll in the hand */
            (void)DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&st, (unsigned short)(0x1c00 | x));
            continue;
        }
        if (!strcmp(l, "frozen") || !strcmp(l, "running")) {
            z = (int)st.world.gameTick;
            tick(5);
            ok = (*l == 'f') == ((int)st.world.gameTick == z) &&
                 (*l == 'f') == M11_GameView_Dm1OriginalFrozen(&st) &&
                 !st.inventoryPanelActive && !st.dialogOverlayActive;
            where(l);
            if (!ok) return 0;
            continue;
        }
        if (sscanf(l, "pictured %d %d %d", &x, &y, &z) == 3) {
            if (pictured(x, y, z)) continue;
            printf("NO PICTURE at: %s\n", l);
            return 0;
        }
        if (sscanf(l, "shot %199s", q) == 1) {
            shot(q);
            continue;
        }
        if (sscanf(l, "saved %i", &x) == 1) {
            printf("[saved] %02x, expected %02x\n", saved_mask(), x);
            if (saved_mask() != x)
                return 0;
            continue;
        }
        if (scene() && ended != 2) {
            printf("STILL A SCENE at: %s\n", l);
            return 0;
        }
        if (ended == 2) {
            printf("DUNGEON ENDED before: %s\n", l);
            return 0;
        }
        if (shake && !strncmp(l, "go ", 3)) {
            if (++walks == 1 + shake % 3 * 12)
                tick(shake);
        }
        if (sscanf(l, "go %d %d %d", &x, &y, &z) == 3) {
            int mm = P.mapIndex;
            ok = go(x, y, 200);
            if (ok && P.mapIndex == mm)
                ok = face(z);
        } else if (sscanf(l, "go %d %d", &x, &y) == 2)
            ok = go(x, y, 200);
        else if (sscanf(l, "face %d", &x) == 1)
            ok = face(x);
        else if (sscanf(l, "fwd %d", &x) == 1) {
            while (x-- > 0 && ok)
                ok = fwd();
        } else if (!strcmp(l, "touch"))
            touch();
        else if (sscanf(l, "click %d %d", &x, &y) == 2)
            click(x, y);
        else if (sscanf(l, "key %d", &x) == 1) {
            in(x);
            tick(1);
        } else if (sscanf(l, "wait %d", &x) == 1)
            tick(x);
        else if (!strcmp(l, "grab"))
            ok = grab();
        else if (!strcmp(l, "alc")) {
            int n = 0;
            while (n++ < 8) {
                touch();
                if (hand() >= 0xfffe)
                    break;
                stowone();
            }
        } else if (sscanf(l, "soak %d %d", &x, &y) == 2)
{
            if (!soak(x, y))
                exit(1); /* another attempt would only repeat it */
        }
        else if (!strcmp(l, "stepback"))
            ok = stepback();
        else if (!strcmp(l, "bump"))
            ok = bump();
        else if (sscanf(l, "need %d %d", &x, &y) == 2)
            ok = need(x, y);
        else if (sscanf(l, "fetch %d %d", &x, &y) == 2) {
            fetch = 1;
            ok = need(x, y);
            fetch = 0;
        }
        else if (sscanf(l, "pillar %d %d %d %d", &x, &y, &n, &z) == 4) {
            /* alcoves on every side: stand before the one that holds thing N:Z */
            unsigned short t;
            int guard = 0;
            for (t = first(P.mapIndex, x, y); t < 0xfffe && guard++ < 60; t = nx(t))
                if ((int)(t >> 10 & 15) == n && sub(t) == z)
                    break;
            ok = t < 0xfffe;
            if (ok && t >> 14 == 3 && !pass(x - 1, y)) {
                /* a door on the west side, and its switch in the wall north of it */
                ok = go(x - 2, y, 900) && face(0);
                if (ok) {
                    touch();
                    tick(12);
                }
            }
            if (ok) ok = go(x + DX[t >> 14], y + DY[t >> 14], 900);
            if (ok) ok = face(((t >> 14) + 2) & 3);
        } else if (sscanf(l, "cross %d %d %d", &x, &y, &n) == 3) {
            /* over pits that open and close: wait for a way and try again */
            z = P.mapIndex;
            while (n-- > 0 && !ended && P.mapIndex == z && (P.mapX != x || P.mapY != y))
                if (!go(x, y, 1))
                    tick(1);
            ok = !ended && P.mapIndex == z && P.mapX == x && P.mapY == y;
        } else if (sscanf(l, "lure %d %d %d %d", &x, &y, &n, &z) == 4)
            ok = lure(x, y, n, z);
        else if (sscanf(l, "lure %d %d %d", &x, &y, &n) == 3)
            ok = lure(x, y, n, -1);
        else if (sscanf(l, "belt %d", &x) == 1)
            belt = x;
        else if (!strcmp(l, "cells")) {
            int i;
            printf("   cells");
            for (i = 0; i < P.championCount; i++)
                printf(" %d", P.champions[i].cell);
            printf(" dir %d\n", P.direction);
        } else if (sscanf(l, "chest %d", &x) == 1)
            ok = chest(x);
        else if (sscanf(l, "cast %d %9s", &x, q) == 2)
            ok = cast(x, q);
        else if (sscanf(l, "mage %d %d", &x, &y) == 2) {
            mage = x;
            ball[0] = (char)('0' + y);
        } else if (sscanf(l, "rest %d", &x) == 1)
            ok = rest(x);
        else if (sscanf(l, "until %d %d %i %i %d", &x, &y, &z, &v, &n) == 5) {
            while (n-- > 0 && !ended && (int)(sq(x, y) & (unsigned)z) != v)
                tick(1);
            ok = !ended && (int)(sq(x, y) & (unsigned)z) == v;
        } else if (!strncmp(l, "callgroups ", 11)) {
            int x1, y1;
            ok = sscanf(l, "callgroups %d %d %d %d %d %d", &x, &y, &x1, &y1, &n, &z) == 6 &&
                 callgroups(x, y, x1, y1, n, z);
        } else if (sscanf(l, "hold %d %d %d %i %i %d", &d, &x, &y, &z, &v, &n) == 6)
            ok = hold(d, x, y, z, v, n);
        else if (!strncmp(l, "through ", 8)) {
            int x1, y1;
            ok = sscanf(l, "through %d %d %d %d %d %d", &d, &x, &y, &x1, &y1, &n) == 6 &&
                 through(d, x, y, x1, y1, n);
        }
        else if (sscanf(l, "unlock %d", &x) == 1) {
            /* dungeon 3: out through the door at (8,4), which a monster may
             * hold open; its switch is west of (8,3) */
            while (x-- > 0 && !ended && !(P.mapX == 8 && P.mapY == 5)) {
                if (P.mapY > 4) {
                    go(8, 5, 100);
                    continue;
                }
                if ((sq(8, 4) & 7) > 1 && (sq(8, 4) & 7) != 5) {
                    if (!go(8, 3, 100))
                        continue;
                    face(3);
                    touch();
                    tick(8);
                }
                face(2);
                if (group(8, 4) >= 0 || group(8, 5) >= 0)
                    chase(4);
                else
                    go(8, 5, 3);
            }
            ok = !ended && P.mapX == 8 && P.mapY == 5;
        }
        else if (sscanf(l, "track %d", &x) == 1)
            track(x);
        else if (!strcmp(l, "maps")) {
            int i;
            printf("   maps");
            for (i = 0; i < st.world.dungeon->header.mapCount; i++)
                printf(" %dx%d", st.world.dungeon->maps[i].width,
                       st.world.dungeon->maps[i].height);
            printf("\n");
        } else if (!strcmp(l, "stow"))
            ok = stowone();
        else if (sscanf(l, "take %d %d", &x, &y) == 2)
            ok = take(x, y);
        else if (sscanf(l, "stand %d %d %d %d", &n, &x, &y, &z) == 4)
            ok = stand(n, x, y, z);
        else if (!strncmp(l, "pile ", 5)) {
            /* the click box of a near pile, and its top thing */
            int want[5], box[4] = {0};
            unsigned top;
            unsigned short thing = 0xffff;
            ok = sscanf(l, "pile %d %d %d %d %d %x", &want[0], &want[1], &want[2],
                        &want[3], &want[4], &top) == 6;
            M11_GameView_Draw(&st, fb, 320, 200);
            ok = ok && M11_GameView_TheronPileBox(&st, want[0], box, &thing) &&
                 !memcmp(box, want + 1, sizeof box) && (thing & 0x3fffu) == top;
            printf("   pile %d..%d %d..%d %04x\n", box[0], box[1], box[2], box[3], thing);
        } else if (sscanf(l, "lift %d %d %x", &x, &y, (unsigned *)&z) == 3) {
            /* a click in the view, and what is in the hand after it */
            click(x, 33 + y);
            printf("   hand %04x\n", hand());
            ok = (hand() & 0x3fff) == ((unsigned)z & 0x3fffu);
        }
        else if (sscanf(l, "put %d %d", &x, &y) == 2) {
            inv(x);
            clickbox(y);
            inv(x);
        } else if (!strcmp(l, "drop")) {
            click(60, 158);
            ok = hand() >= 0xfffe;
        } else if (sscanf(l, "throw %d", &x) == 1) {
            click(x ? 170 : 50, 60);
        } else if (sscanf(l, "pref %d %d", &x, &y) == 2)
            pref[x] = y;
        else if (sscanf(l, "fight %d", &x) == 1)
            ok = fight(x);
        else if (sscanf(l, "hunt %d", &x) == 1) {
            int d;
            while (x-- > 0 && !ended) {
                if ((d = side()) >= 0) {
                    face(d);
                    fight(300);
                } else
                    tick(1);
            }
        } else if (sscanf(l, "chase %d", &x) == 1)
            ok = chase(x);
        else if (sscanf(l, "skirt %d", &x) == 1)
            skirt = x, dofight = !x;
        else if (sscanf(l, "overpits %d", &x) == 1)
            overpits = x;
        else if (sscanf(l, "dispel %d", &x) == 1)
            dispel = x;
        else if (sscanf(l, "fightlog %d", &x) == 1)
            fightlog = x;
        else if (sscanf(l, "dofight %d", &x) == 1)
            dofight = x;
        else if (sscanf(l, "avoid %d %d %d", &x, &y, &z) == 3) {
            avoid[na][0] = x;
            avoid[na][1] = y;
            avoid[na++][2] = z;
        } else if (!strcmp(l, "noavoid"))
            na = 0;
        else if (sscanf(l, "sleep %d", &x) == 1) {
            in(15);
            tick(x);
            if (st.world.partyIsResting)
                in(15);
            tick(2);
        } else if (!strcmp(l, "items"))
            items();
        else if (!strcmp(l, "map"))
            map();
        else if (sscanf(l, "look %d %d", &x, &y) == 2) {
            unsigned short t;
            int g = 0;
            printf("   sq %02x:", sq(x, y));
            if (sq(x, y) & 16)
                for (t = first(P.mapIndex, x, y); t < 0xfffe && g++ < 60; t = nx(t))
                    printf(" %04x=%s@%c", t, (t >> 10 & 15) == 4 ? "GROUP" : nm(t),
                           "NESW"[t >> 14]);
            printf("\n");
        } else if (sscanf(l, "where %d %d", &x, &y) == 2) { /* a kind of thing, in every map */
            int m, u, w, g;
            unsigned short t;
            for (m = 0; m < st.world.dungeon->header.mapCount; m++)
                for (u = 0; u < st.world.dungeon->maps[m].width; u++)
                    for (w = 0; w < st.world.dungeon->maps[m].height; w++)
                        for (t = first(m, u, w), g = 0; t < 0xfffe && g++ < 60; t = nx(t)) {
                            if ((t >> 10 & 15) == 4) {
                                const unsigned char *b = raw(t);
                                unsigned short p = (unsigned short)(b[2] | b[3] << 8);
                                for (v = 0; p < 0xfffe && v++ < 20; p = nx(p))
                                    if ((p >> 10 & 15) == x && sub(p) == y)
                                        printf("   monster at m%d (%d,%d)\n", m, u, w);
                            } else if ((t >> 10 & 15) == x && x >= 5 && sub(t) == y)
                                printf("   m%d (%d,%d)@%c\n", m, u, w, "NESW"[t >> 14]);
                        }
        } else if (!strcmp(l, "stop"))
            break;
        else if (sscanf(l, "sq %d %d", &x, &y) == 2)
            printf("   sq %02x\n", sq(x, y));
        else {
            printf("? %s\n", l);
            continue;
        }
        where(l);
        if (!ok && !ended) {
            printf("FAILED: %s\n", l);
            if (!getenv("KEEP"))
                return 0;
        }
    }
    return 1;
}

enum { ATTEMPTS = 24 };
int main(int argc, char **argv) {
    M11_GameLaunchSpec sp;
    char md5[33], folder[1024], *slash;
    int jp = argc > 1 && !strcmp(argv[1], "--jp");
    int fresh = argc > 1 + jp && !strcmp(argv[1 + jp], "--new");
    int first_script = 1 + jp + fresh;
    const char *medium = getenv(jp ? "FIRESTAFF_THERON_JP_TRACK02" :
                                    "FIRESTAFF_THERON_US_TRACK02");
    if (jp && !medium) medium = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    int i, ok = 1;
    setvbuf(stdout, 0, _IOLBF, 0);
    if (!medium || !*medium || argc <= first_script) {
        puts("SKIP: original media and a script are required");
        return 77;
    }
    savePath = getenv("SAVE");
    if (!savePath) {
        savePath = jp ? "theron_jp_playthrough.bram" : "theron_playthrough.bram";
        remove(savePath);
    }
    if (fresh) /* a campaign from the start */
        remove(savePath);
    if (strlen(medium) >= sizeof folder)
        return puts("media path is too long"), 1;
    const char *extension = strrchr(medium, '.');
    if (extension && !strcmp(extension, ".zip")) {
        /* The campaign authenticates the archive members on opening it. */
        strcpy(md5, jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_ISO);
    } else if (!asset_file_md5_hex(medium, md5)) {
        return puts("cannot read the medium"), 1;
    }
    strcpy(folder, medium);
    slash = strrchr(folder, '/');
    if (slash)
        *slash = 0;
    else
        strcpy(folder, ".");
    memset(&sp, 0, sizeof sp);
    sp.title = "THERON";
    sp.gameId = "theron";
    sp.sourceId = "theron";
    sp.dataDir = folder;
    sp.languageIndex = -1;
    sp.verifiedAssetPath = medium;
    sp.verifiedAssetMd5 = md5;
    sp.savePath = savePath;
    sp.sourceKind = M11_GAME_SOURCE_THERON_TRACK02;
    /* The monsters move by the game's own dice, and every change to what is
     * drawn or done shifts them.  A script may therefore lose, like a player,
     * who then loads the last save and tries again. */
    static unsigned char kept[2048];
    size_t keptSize = 0;
    FILE *save = fopen(savePath, "rb");
    int attempt;
    if (save) {
        keptSize = fread(kept, 1, sizeof kept, save);
        fclose(save);
    }
    for (attempt = 0; attempt < ATTEMPTS; attempt++) {
        ended = belt = fightlog = dispel = overpits = skirt = fetch = caster = 0;
        mage = -1;
        na = 0;
        usebtn = 1;
        memset(pref, 0, sizeof pref);
        dofight = ok = 1;
        shake = attempt;
        walks = 0;
        if (attempt) {
            printf("LOST, attempt %d from the same save\n", attempt + 1);
            remove(savePath);
            if (keptSize) {
                save = fopen(savePath, "wb");
                if (!save || fwrite(kept, 1, keptSize, save) != keptSize)
                    return puts("cannot restore the save"), 1;
                fclose(save);
            }
        }
        memset(&st, 0, sizeof st);
        M11_GameView_Init(&st);
        if (!M11_GameView_Start(&st, &sp))
            return puts("no start"), 1;
        if (st.theronNativeFrontend || !st.theronCampaign) {
            fprintf(stderr, "Playthrough requires the converted campaign world\n");
            M11_GameView_Shutdown(&st);
            return 1;
        }
        for (i = first_script; i < argc && ok; i++) {
            FILE *f = strcmp(argv[i], "-") ? fopen(argv[i], "r") : stdin;
            if (!f)
                return printf("cannot open %s\n", argv[i]), 1;
            ok = script(f);
            if (f != stdin)
                fclose(f);
            else
                attempt = ATTEMPTS;
        }
        M11_GameView_Shutdown(&st);
        if (ok)
            break;
    }
    puts(ok ? "PASS" : "FAIL");
    return !ok;
}
