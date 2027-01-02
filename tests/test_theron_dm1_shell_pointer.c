/* Theron's Quest's own scenes: the mouse in the title, the file question and
 * the map of dungeons, pictures of the opening and the music of every scene.  The argument names the variable that holds the path of
 * the player's own Track 02, as a loose file. */
#include "theron_dm1_campaign.h"
#include "theron_dm1_shell.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static int run(TheronDm1Shell* shell, int frames)
{
    int status = THERON_DM1_SHELL_RUNNING;
    while (frames-- > 0 && status == THERON_DM1_SHELL_RUNNING) {
        status = theron_dm1_shell_tick(shell, 0);
        assert(!theron_dm1_shell_unknown_command(shell));
    }
    return status;
}

static uint32_t picture(const TheronDm1Shell* shell)
{
    static uint8_t rgba[THERON_DM1_SHELL_WIDTH * THERON_DM1_SHELL_HEIGHT * 4];
    uint32_t sum = 2166136261u;
    size_t i;
    theron_dm1_shell_render_rgba(shell, rgba);
    for (i = 0; i < sizeof(rgba); ++i) sum = (sum ^ rgba[i]) * 16777619u;
    return sum;
}

/* Plays scenes with the music as long as it is on the disc.  Notes the tracks
 * in turn, and holds pictures against sums.  The pictures were compared with
 * the original program's, frame by frame. */
static void scenes(TheronDm1Shell* shell, TheronDm1ShellEntry entry, int dungeon,
                   int press, const int* tracks, const uint32_t (*sums)[2])
{
    static const int seconds[19] = { [3] = 170, [4] = 90, [5] = 73, [14] = 33,
                                     [15] = 186, [16] = 139, [18] = 80 };
    int frame, ends = 0, track, at = 0;
    theron_dm1_shell_start(shell, entry, dungeon);
    for (frame = 0; tracks[at] || (sums && (*sums)[0]); ++frame) {
        assert(frame < 40000);
        track = theron_dm1_shell_take_music(shell);
        if (track > 0) {
            if (track != tracks[at]) printf("track %d at %d\n", track, frame);
            assert(track == tracks[at]);
            ++at;
            ends = frame + seconds[track] * 60;
        } else if (track == 0) {
            ends = 0;
        }
        theron_dm1_shell_set_music_playing(shell, ends > frame);
        assert(theron_dm1_shell_tick(shell, press && frame % press == press - 1
            ? THERON_DM1_BUTTON_I : 0u) == THERON_DM1_SHELL_RUNNING);
        if (sums && (*sums)[0] == (uint32_t)frame) {
            const uint32_t sum = picture(shell);
            if (sum != (*sums)[1]) printf("frame %d 0x%08xu\n", frame, (unsigned)sum);
            assert(sum == (*sums)[1]);
            ++sums;
        }
    }
}

int main(int argc, char** argv)
{
    const char* path = argc > 1 ? getenv(argv[1]) : NULL;
    FILE* file = path ? fopen(path, "rb") : NULL;
    uint8_t *data, *user = NULL;
    size_t size, userSize = 0;
    long length;
    TheronDm1Disc disc;
    TheronDm1Shell* shell;
    int i, status = THERON_DM1_SHELL_RUNNING;
    if (!file) return 77;
    assert(!fseek(file, 0, SEEK_END) && (length = ftell(file)) > 0 && !fseek(file, 0, SEEK_SET));
    size = (size_t)length;
    data = malloc(size);
    assert(data && fread(data, 1, size, file) == size);
    fclose(file);
    if (size > 1 && data[0] == 'P' && data[1] == 'K') { /* an archive */
        free(data);
        return 77;
    }
    if (!theron_dm1_disc_open(data, size, &disc))
        assert(theron_dm1_user_data_alloc(data, size, &user, &userSize) &&
               theron_dm1_disc_open(user, userSize, &disc));
    shell = theron_dm1_shell_create(&disc);
    assert(shell);
    theron_dm1_shell_start(shell, THERON_DM1_SHELL_BOOT, 0);

    /* A click leaves the opening.  Beside the two lines of the title page it
     * then does nothing. */
    for (i = 0; i < 40; ++i) {
        theron_dm1_shell_point(shell, 5, 5);
        assert(run(shell, 40) == THERON_DM1_SHELL_RUNNING);
        assert(!theron_dm1_shell_menu_open(shell));
    }
    /* Load game and new game each open the question for a file. */
    for (i = 0; i < 2; ++i) {
        theron_dm1_shell_point(shell, 110, i ? 148 : 165);
        assert(run(shell, 240) == THERON_DM1_SHELL_RUNNING);
        assert(theron_dm1_shell_menu_open(shell));
        theron_dm1_shell_point(shell, 5, 5);
        assert(run(shell, 60) == THERON_DM1_SHELL_RUNNING);
        assert(theron_dm1_shell_menu_open(shell));
        if (!i) {
            theron_dm1_shell_start(shell, THERON_DM1_SHELL_BOOT, 0);
            assert(run(shell, 60) == THERON_DM1_SHELL_RUNNING);
            theron_dm1_shell_point(shell, 5, 5);
            assert(run(shell, 600) == THERON_DM1_SHELL_RUNNING);
            assert(!theron_dm1_shell_menu_open(shell));
        }
    }
    /* The second file is the second line of the list. */
    theron_dm1_shell_point(shell, 40, disc.edition == THERON_DM1_EDITION_JP ? 180 : 170);
    assert(run(shell, 400) == THERON_DM1_SHELL_RUNNING);
    assert(!theron_dm1_shell_menu_open(shell));
    /* The map: a closed dungeon is not entered, the first one is. */
    for (i = 0; i < 10; ++i) {
        theron_dm1_shell_point(shell, 45, 193);
        assert(run(shell, 200) == THERON_DM1_SHELL_RUNNING);
    }
    for (i = 0; i < 20 && status == THERON_DM1_SHELL_RUNNING; ++i) {
        theron_dm1_shell_point(shell, 128, 34);
        status = run(shell, 200);
    }
    printf("slot %d dungeon %d status %d\n", theron_dm1_shell_slot(shell),
           theron_dm1_shell_dungeon(shell), status);
    assert(status == THERON_DM1_SHELL_START_DUNGEON);
    assert(theron_dm1_shell_dungeon(shell) == 0);
    assert(theron_dm1_shell_slot(shell) == 1);

    {
        /* The black bars stay when the animation stops, and the picture turns
         * white with the original's odd colours; much later a white screen
         * that is already switched off still fades to black. */
        static const uint32_t opening[2][5][2] = {
            {{3587, 0x34461db3u}, {3605, 0xb33980f9u}, {3625, 0x47d63cc1u},
             {15900, 0x447d1dc5u}, {0, 0}},
            {{3587, 0xf78d2994u}, {3605, 0x4b3d31beu}, {3625, 0xbdb53f01u},
             {15900, 0x447d1dc5u}, {0, 0}} };
        static const int openingMusic[] = {3, 4, 0};
        static const int returnedMusic[] = {14, 5, 0};
        static const int itemMusic[] = {5, 0};
        static const int endingMusic[] = {15, 16, 18, 0};
        scenes(shell, THERON_DM1_SHELL_BOOT, 0, 0, openingMusic,
               opening[disc.edition == THERON_DM1_EDITION_JP]);
        scenes(shell, THERON_DM1_SHELL_RETURNED, 0, 700, returnedMusic, NULL);
        scenes(shell, THERON_DM1_SHELL_QUEST_ITEM, 2, 700, itemMusic, NULL);
        scenes(shell, THERON_DM1_SHELL_ENDING, 6, 700, endingMusic, NULL);
    }
    theron_dm1_shell_destroy(shell);
    free(user);
    free(data);
    puts("PASS: the mouse, the pictures and the music of the scenes");
    return 0;
}
