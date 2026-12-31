/* The places of pictures in the Theron's Quest dungeon view.  The arithmetic
 * is checked always; the tables read from the disc only with the user's own
 * Track 02 (FIRESTAFF_THERON_US_TRACK02, or files named as arguments). */
#include "theron_dm1_campaign.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void doors(void)
{
    /* A closed door at the far distance, straight on and to the right. */
    int srcX = 0, x = 90, y = 30, w = 44, h = 38;
    theron_dm1_door_rect(246, 0, 48, 48, &srcX, 0, &x, &y, &w, &h);
    assert(srcX == 0 && x == 88 && y == 28 && w == 48 && h == 48);
    srcX = 0; x = 151; y = 29; w = 43; h = 38;
    theron_dm1_door_rect(249, 1, 48, 48, &srcX, 0, &x, &y, &w, &h);
    assert(srcX == 0 && x == 152 && y == 28 && w == 48 && h == 48);
    /* Two squares ahead on the left the engine cuts four columns off. */
    srcX = 4; x = 0; y = 24; w = 60; h = 59;
    theron_dm1_door_rect(247, -1, 64, 64, &srcX, 0, &x, &y, &w, &h);
    assert(srcX == 0 && x == 0 && y == 24 && w == 64 && h == 64);
    /* One square ahead the visible third of the door keeps its columns. */
    srcX = 64; x = 0; y = 18; w = 32; h = 86;
    theron_dm1_door_rect(248, -1, 96, 88, &srcX, 0, &x, &y, &w, &h);
    assert(srcX == 64 && x == 0 && y == 17 && w == 32 && h == 88);
    /* A half open door never reads outside its picture. */
    srcX = 0; x = 64; y = 16; w = 96; h = 44;
    theron_dm1_door_rect(248, 0, 96, 88, &srcX, 44, &x, &y, &w, &h);
    assert(y == 17 && w == 96 && 44 + h <= 88);
}

static void pieces(void)
{
    int dx, dy;
    /* The door frame one square ahead, left and right. */
    assert(theron_dm1_piece_shift(87, 44, 13, 25, 94, &dx, &dy) && dx == -1 && dy == 1);
    assert(theron_dm1_piece_shift(87, 155, 13, 25, 94, &dx, &dy) && dx == 1 && dy == 1);
    assert(!theron_dm1_piece_shift(87, 100, 13, 25, 94, &dx, &dy) && !dx && !dy);
    assert(!theron_dm1_piece_shift(1, 0, 0, 25, 94, &dx, &dy));
}

static void whole_pieces(void)
{
    /* Whole pictures at their own place, whatever part the engine asks for. */
    int x = 133, y = 28, w = 75, h = 41, flip = 0;
    /* Far stairs down on the right: the mirror image of those on the left. */
    assert(theron_dm1_piece_rect(115, &x, &y, &w, &h, &flip) && flip == 1);
    assert(x == 149 && y == 28 && w == 75 && h == 41);
    x = 0; y = 28; w = 75; h = 41;
    assert(theron_dm1_piece_rect(115, &x, &y, &w, &h, &flip) && !flip && x == 0);
    /* The beam over a door is never mirrored. */
    x = 206; y = 14; w = 18; h = 4;
    assert(theron_dm1_piece_rect(91, &x, &y, &w, &h, &flip) && !flip && x == 205 && w == 102);
    /* The outline of a hidden pit one square ahead. */
    x = 41; y = 94; w = 144; h = 24;
    assert(theron_dm1_piece_rect(61, &x, &y, &w, &h, &flip) && !flip);
    assert(x == 42 && y == 93 && w == 140 && h == 24);
    assert(!theron_dm1_piece_rect(97, &x, &y, &w, &h, &flip));
    assert(!theron_dm1_piece_rect(500, &x, &y, &w, &h, &flip));
}

static void text_panel(void)
{
    static uint8_t view[136 * 224];
    int x, y, inside = 0, outside = 0;
    for (y = 0; y < 136 * 224; ++y) view[y] = 10u;
    theron_dm1_text_panel(12, view, 224);
    for (y = 0; y < 136; ++y) {
        for (x = 0; x < 224; ++x) {
            if (view[y * 224 + x] == 10u) continue;
            if (x >= 45 && x < 181 && y >= 36 && y < 92) ++inside; else ++outside;
        }
    }
    assert(inside > 136 * 50 && outside == 0);
    assert(THERON_DM1_WALL_TEXT_X(8) == 80 && THERON_DM1_WALL_TEXT_Y(1, 3) == 61);
}

static void objects(void)
{
    TheronDm1Screen* s = calloc(1, sizeof(*s));
    int x, y, w, h, size, dark, colour;
    assert(s);
    s->objects[2].known = 1;
    s->objects[2].x = 96;
    s->objects[2].width = 32;
    s->objects[2].height = 16;
    s->objectBottom[9 * 5] = 120;
    s->objectX[9 * 5] = -40;
    s->objectBottom[2] = 70;
    s->objectX[2] = 15;
    assert(theron_dm1_object_place(s, 500, 9, 0, 0, 0, &x, &y, &w, &h, &size, &dark) == 1);
    assert(x == 56 && y == 105 && w == 32 && h == 16 && size == 32 && dark == 0);
    /* Far away: half the size, darker, a pile shift of two; the engine makes the column even. */
    assert(theron_dm1_object_place(s, 500, 0, 2, 1, 1, &x, &y, &w, &h, &size, &dark) == 1);
    assert(x == 121 && y == 64 && w == 16 && h == 8 && size == 16 && dark == 2);
    assert(theron_dm1_object_place(s, 500, 1, 0, 0, 0, &x, &y, &w, &h, &size, &dark) == -1);
    assert(theron_dm1_object_place(s, 501, 9, 0, 0, 0, &x, &y, &w, &h, &size, &dark) == 0);
    assert(theron_dm1_object_place(s, 500, 10, 0, 0, 0, &x, &y, &w, &h, &size, &dark) == 0);
    assert(theron_dm1_object_place(NULL, 500, 9, 0, 0, 0, &x, &y, &w, &h, &size, &dark) == 0);
    for (colour = 0; colour < 16; ++colour) {
        assert(theron_dm1_object_colour(0, (uint8_t)colour) == colour);
        assert(theron_dm1_object_colour(1, (uint8_t)colour) < 16);
        assert(theron_dm1_object_colour(2, (uint8_t)colour) < 16);
    }
    assert(theron_dm1_object_colour(2, 10) == 10);   /* transparent stays so */
    free(s);
}

static void disc_tables(const char* path)
{
    FILE* f = fopen(path, "rb");
    long length;
    uint8_t *file, *user = NULL;
    size_t userSize = 0;
    TheronDm1Disc disc;
    TheronDm1Screen* s = malloc(sizeof(*s));
    int d, i;
    assert(f && s && !fseek(f, 0, SEEK_END));
    length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    file = malloc((size_t)length);
    assert(file && fread(file, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    assert(theron_dm1_user_data_alloc(file, (size_t)length, &user, &userSize));
    assert(theron_dm1_disc_open(user, userSize, &disc));
    for (d = 0; d < 7; ++d) {
        int objects = 0, floors = 0, fittings = 0, x, y;
        assert(theron_dm1_build_screen(&disc, d, s));
        for (i = 0; i < 90; ++i) objects += s->objects[i].known;
        for (i = 0; i < 12; ++i) floors += s->origins[i].known;
        for (i = 0; i < 112; ++i) fittings += s->fittings[i].known;
        printf("edition %d dungeon %d: %d objects, %d floor patterns, %d wall fittings\n",
               (int)disc.edition, d + 1, objects, floors, fittings);
        fflush(stdout);
        assert(objects >= 10 && floors >= 6 && fittings >= 10);
        assert(s->farButtons[0].known && s->farButtons[1].known);
        assert(theron_dm1_picture_origin(s, 453, &x, &y) && x == 168 && y == 44);
        {   /* Monsters: one picture per distance, placed by its own table. */
            int pictures = 0, types = 0, w, h;
            const uint8_t* pixels;
            for (i = 0; i < 36; ++i) pictures += s->creatures[i].graphic > 0;
            for (i = 0; i < 27; ++i) {
                if (s->creatureSet[i] == 0xffu) continue;
                ++types;
                assert(s->creatureSet[i] < 3 && s->creatureProperties[i] && s->creatureRanges[i]);
            }
            printf("  %d monster pictures, %d types\n", pictures, types);
            fflush(stdout);
            assert(pictures >= 12 && types >= 3);
            for (i = 0; i < 36; ++i) {
                if (s->creatures[i].graphic <= 0) continue;
                /* Straight ahead, a lone monster in the middle of the square. */
                assert(theron_dm1_creature_place(s, s->creatures[i].graphic, 10, 6, 4, 0,
                                                 &x, &y, &w, &h, &pixels) >= 0);
                assert(s->creatures[i].width > 0 && s->creatures[i].height > 0);
            }
            assert(theron_dm1_creature_place(s, 1, 10, 6, 4, 0, &x, &y, &w, &h, &pixels) == 0);
        }
        {   /* Spells in flight and explosions, the same in every dungeon. */
            int flying = 0, burst = 0, own = 0, shift, dark, kind;
            TheronDm1Effect e;
            for (i = 0; i < 42; ++i) flying += s->effects[i].known;
            for (; i < 46; ++i) burst += s->effects[i].known;
            for (; i < 58; ++i) own += s->effects[i].known;
            printf("  %d flying pictures, %d explosions, %d fillings\n", flying, burst, own);
            fflush(stdout);
            assert(flying >= 27 && burst == 4 && own == 12 && s->effects[58].known);
            for (kind = 10; kind < 14; ++kind) {
                /* What a spell has left decides its size. */
                assert(theron_dm1_flight_place(s, kind, 0, 6, 2, 255, &e) == 1);
                assert(e.size32 == 28 && e.y + e.height == 48 && e.darkness == 0);
                assert(theron_dm1_flight_place(s, kind, 0, 6, 2, 100, &e) == 1 && e.size32 < 16);
            }
            /* The half of the own square behind the party is never shown. */
            assert(theron_dm1_flight_place(s, 10, 0, 9, 2, 255, &e) == -1);
            assert(theron_dm1_burst_place(s, 0, 200, 6, -1, 0, &e) == 1 && e.size32 == 24);
            x = e.x;
            assert(theron_dm1_burst_place(s, 0, 200, 6, -1, 1, &e) == 1 && e.mirrored);
            assert(x + e.x + e.width == 224);
            assert(theron_dm1_burst_place(s, 40, 200, 0, -1, 0, &e) == 1 && e.darkness == 6);
            /* The altar's flash, never on the party's own square. */
            assert(theron_dm1_burst_place(s, 100, 0, 6, 2, 0, &e) == 1 && e.size32 == 32);
            assert(theron_dm1_burst_place(s, 101, 0, 10, 2, 0, &e) == -1);
            assert(theron_dm1_burst_near(s, 0, 200, 0u, &shift, &dark) && shift == 16);
            assert(theron_dm1_burst_near(s, 0, 200, 2u, &shift, &dark) && shift == 0);
            assert(!theron_dm1_burst_near(s, 100, 0, 0u, &shift, &dark));
            /* Switches 4 squares, strong and weak explosions 8 and 5. */
            assert(theron_dm1_sound_reach(s, 672, 0) == 4 &&
                   theron_dm1_sound_reach(s, 675, 0) == 8 &&
                   theron_dm1_sound_reach(s, 675, 1) == 5 &&
                   theron_dm1_sound_reach(s, 700, 0) == 0);
        }
        /* All dungeons lay objects out alike. */
        assert(s->objectBottom[9 * 5] != 0 && s->objectBottom[5] == 0 && s->objectX[2] == 14);
    }
    free(user);
    free(file);
    free(s);
}

int main(int argc, char** argv)
{
    const char* us = getenv("FIRESTAFF_THERON_US_TRACK02");
    int i;
    doors();
    pieces();
    whole_pieces();
    text_panel();
    objects();
    for (i = 1; i < argc; ++i) disc_tables(argv[i]);
    if (argc < 2 && us && *us) disc_tables(us);
    puts("theron screen: ok");
    return 0;
}
