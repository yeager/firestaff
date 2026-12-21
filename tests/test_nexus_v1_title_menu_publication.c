#include "nexus_v1_title_menu_publication.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "failed at line %d: %s\n", __LINE__, #condition); return 1; \
} } while (0)

static uint8_t dm[555144], ram[0x100000];

/* The real DM.BIN supplies the layout. Construct only the work-RAM fields
 * needed to exercise publication, unless a captured RAM image is supplied. */
static int prepare(unsigned row, unsigned frame)
{
    Nexus_V1_TitleMenuLayoutSprite layout[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    size_t i;
    memset(ram, 0, sizeof(ram));
    ram[0x951b4] = 0x06; ram[0x951b5] = 0x04;
    ram[0x951b6] = 0xbe; ram[0x951b7] = 0x44;
    ram[0x82d0f] = (uint8_t)row;
    ram[0x82d11] = (uint8_t)frame;
    if (!nexus_v1_title_menu_layout_from_work_ram(dm, sizeof(dm), ram,
            sizeof(ram), 1, layout, NEXUS_V1_TITLE_MENU_SPRITE_COUNT)) return 0;
    for (i = 0; i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
        uint8_t *d = ram + 0x4be44U + (size_t)layout[i].sprite_id * 10U;
        if (!nexus_v1_title_menu_describe_sprite(layout[i].sprite_id,
                (uint16_t)(0x100U + i * 0x100U), 0x5000U, d, 10U)) return 0;
    }
    return 1;
}

static int check_captured_publication(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_TITLE_MENU_WRAM");
    Nexus_V1_TitleMenuPublication state, before;
    Nexus_V1_TitleMenuPublicationSnapshot display;
    char digest[65];
    FILE *f;
    size_t n;
    int extra;
    if (!path || !*path) return 0;
    f = fopen(path, "rb");
    CHECK(f);
    n = fread(ram, 1, sizeof(ram), f);
    extra = fgetc(f);
    fclose(f);
    CHECK(n == sizeof(ram) && extra == EOF);
    CHECK(!firestaff_x68k_media_receipt_sha256_hex(ram, sizeof(ram), digest, sizeof(digest)));
    CHECK(!strcmp(digest, "ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48"));
    nexus_v1_title_menu_publication_init(&state);
    CHECK(nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 1));
    for (size_t i = 0; i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
        size_t offset = 0x4be44U + (size_t)state.pending.layout[i].sprite_id * 10U;
        CHECK(!memcmp(state.pending.descriptors + i * 10U, ram + offset, 10U));
    }
    CHECK(nexus_v1_title_menu_publication_publish(&state));
    before = state;
    CHECK(!nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 0));
    CHECK(!memcmp(&state, &before, sizeof(state)));
    memset(ram, 0, sizeof(ram));
    CHECK(nexus_v1_title_menu_publication_display(&state, &display));
    CHECK(!memcmp(&display, &before.display, sizeof(display)));
    return 0;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    Nexus_V1_TitleMenuPublication state;
    Nexus_V1_TitleMenuPublicationSnapshot first, second, result, sentinel;
    FILE *f;
    if (!path) return 77;
    f = fopen(path, "rb");
    CHECK(f);
    if (fread(dm, 1, sizeof(dm), f) != sizeof(dm) || fgetc(f) != EOF) {
        fclose(f); return 1;
    }
    fclose(f);
    nexus_v1_title_menu_publication_init(&state);
    memset(&sentinel, 0x5a, sizeof(sentinel));
    result = sentinel;
    CHECK(!nexus_v1_title_menu_publication_display(&state, &result));
    CHECK(!memcmp(&result, &sentinel, sizeof(result)));
    CHECK(!nexus_v1_title_menu_publication_publish(&state));
    CHECK(prepare(0, 5));
    CHECK(!nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 0));
    CHECK(nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 1));
    CHECK(!nexus_v1_title_menu_publication_display(&state, &result));
    CHECK(nexus_v1_title_menu_publication_publish(&state));
    CHECK(nexus_v1_title_menu_publication_display(&state, &first));
    CHECK(first.layout[0].sprite_id == 0x33bU);
    CHECK(prepare(2, 6));
    CHECK(nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 1));
    CHECK(nexus_v1_title_menu_publication_display(&state, &result));
    CHECK(!memcmp(&result, &first, sizeof(result)));
    /* Alter source RAM after capture, including the descriptor table. */
    memset(ram, 0, sizeof(ram));
    CHECK(!nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 1));
    CHECK(nexus_v1_title_menu_publication_publish(&state));
    CHECK(nexus_v1_title_menu_publication_display(&state, &second));
    CHECK(second.layout[2].sprite_id == 0x33cU);
    CHECK(memcmp(&first, &second, sizeof(first)));
    CHECK(second.descriptors[0] != 0 || second.descriptors[1] != 0);
    CHECK(!nexus_v1_title_menu_publication_publish(&state));
    CHECK(nexus_v1_title_menu_publication_display(&state, &result));
    CHECK(!memcmp(&result, &second, sizeof(result)));
    CHECK(prepare(1, 0));
    CHECK(nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 1));
    ram[0x4be44U + (size_t)state.pending.layout[0].sprite_id * 10U + 4U] ^= 1U;
    CHECK(!nexus_v1_title_menu_publication_capture(&state, dm, sizeof(dm), ram, sizeof(ram), 1));
    CHECK(nexus_v1_title_menu_publication_publish(&state));
    CHECK(nexus_v1_title_menu_publication_display(&state, &result));
    /* Compare host-selected layouts with the RAM-decoded route using the
     * same authentic DM.BIN and a test-only descriptor table. */
    for (unsigned row = 0; row < 3; ++row) for (unsigned frame = 0; frame < 15; ++frame) {
        Nexus_V1_TitleMenuPublication from_ram = {0}, from_selection = {0};
        CHECK(prepare(row, frame));
        CHECK(nexus_v1_title_menu_publication_capture(&from_ram, dm, sizeof(dm),
            ram, sizeof(ram), 1));
        CHECK(nexus_v1_title_menu_publication_capture_selection(&from_selection,
            dm, sizeof(dm), ram, sizeof(ram), 1, row, frame));
        CHECK(!memcmp(&from_ram.pending, &from_selection.pending, sizeof(from_ram.pending)));
        CHECK(!nexus_v1_title_menu_publication_capture_selection(&from_selection,
            dm, sizeof(dm), ram, sizeof(ram), 1, 3, frame));
        CHECK(!memcmp(&from_ram.pending, &from_selection.pending, sizeof(from_ram.pending)));
    }
    if (check_captured_publication()) return 1;
    puts("PASS: title menu publication preserves captured and displayed snapshots");
    return 0;
}
