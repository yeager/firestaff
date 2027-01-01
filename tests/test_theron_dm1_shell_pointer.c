/* The mouse in Theron's Quest's own scenes: the title, the file question and
 * the map of dungeons.  The argument names the variable that holds the path of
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
    theron_dm1_shell_destroy(shell);
    free(user);
    free(data);
    puts("PASS: the mouse in the title, the file list and the map");
    return 0;
}
