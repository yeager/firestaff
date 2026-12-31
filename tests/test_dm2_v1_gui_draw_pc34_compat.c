#include "dm2_v1_gui_draw_pc34_compat.h"
#include "dm2_v1_gui_vp_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int tests_passed = 0;
static int tests_total  = 0;

#define RUN(fn) do { \
    tests_total++; \
    fn(); \
    tests_passed++; \
    printf("  PASS  %s\n", #fn); \
} while (0)

/* ── Null-safety tests ─────────────────────────────────────────────── */

static void test_draw_icon_pict_buff_null_cb(void) {
    DM2_V1_Rect r = {0,0,10,10};
    dm2_v1_draw_icon_pict_buff(NULL, 0, &r, 0, 0, 0, 0, NULL, NULL, NULL);
}

static void test_draw_icon_pict_entry_null_cb(void) {
    dm2_v1_draw_icon_pict_entry(0, 0, 0, 0, 0, 0, NULL, NULL);
}

static void test_draw_dialogue_progress_null_cb(void) {
    DM2_V1_DrawDialogueProgressReceipt r;
    memset(&r, 0xFF, sizeof(r));
    dm2_v1_draw_dialogue_progress(500, NULL, NULL, &r);
    assert(!r.progress_drawn);
}

static void test_draw_dialogue_progress_null_receipt(void) {
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    dm2_v1_draw_dialogue_progress(500, &cb, NULL, NULL);
}

static void test_draw_wake_up_text_null_cb(void) {
    dm2_v1_draw_wake_up_text(NULL, NULL);
}

static void test_draw_player_3stat_health_bar_null_cb(void) {
    dm2_v1_draw_player_3stat_health_bar(0, NULL, NULL);
}

static void test_draw_cur_max_hms_null_cb(void) {
    dm2_v1_draw_cur_max_hms(0, 50, 100, NULL, NULL);
}

static void test_draw_player_3stat_text_null_cb(void) {
    dm2_v1_draw_player_3stat_text(0, NULL, NULL);
}

static void test_draw_player_name_at_cmdslot_null_cb(void) {
    dm2_v1_draw_player_name_at_cmdslot(NULL, NULL);
}

static void test_draw_player_damage_null_cb(void) {
    dm2_v1_draw_player_damage(0, NULL, NULL);
}

static void test_draw_chip_of_magic_map_null_cb(void) {
    dm2_v1_draw_chip_of_magic_map(NULL, 0, 0, 0, 0, NULL, NULL, NULL);
}

static void test_query_gdat_squad_icon_null_cb(void) {
    dm2_v1_query_gdat_squad_icon(NULL, 0, NULL, NULL, NULL);
}

static void test_draw_cryocell_lever_null_cb(void) {
    dm2_v1_draw_cryocell_lever(0, NULL, NULL);
}

static void test_draw_charsheet_option_icon_null_cb(void) {
    dm2_v1_draw_charsheet_option_icon(0, 0, 0, NULL, NULL);
}

static void test_money_box_survey_null_cb(void) {
    dm2_v1_money_box_survey(0, NULL, NULL);
}

static void test_draw_moneybox_null_cb(void) {
    dm2_v1_draw_moneybox(0, NULL, NULL);
}

static void test_draw_player_3stat_pane_null_cb(void) {
    dm2_v1_draw_player_3stat_pane(0, 0, NULL, NULL);
}

static void test_draw_cmd_slot_null_cb(void) {
    dm2_v1_draw_cmd_slot(0, 0, NULL, NULL);
}

typedef struct {
    int variant;
    int map_flags;
    int8_t category;
    int8_t index;
    int8_t entry;
    int8_t held_type;
    int image_queries;
    int8_t image_cls;
    int8_t image_sub;
    int8_t image_idx;
    int name_queries;
    int8_t name_args[3];
    int name_draws;
    int32_t name_button;
} CmdSlotFixture;

static int cmd_slot_variant(void *ctx) {
    return ((CmdSlotFixture *)ctx)->variant;
}
static int16_t cmd_slot_map_flags(void *ctx) {
    return (int16_t)((CmdSlotFixture *)ctx)->map_flags;
}
static bool cmd_slot_fields(void *ctx, int32_t slot, uint8_t *category,
                            uint8_t *index, uint8_t *entry) {
    CmdSlotFixture *f = ctx;
    if (slot != 1) return false;
    *category = (uint8_t)f->category;
    *index = (uint8_t)f->index;
    *entry = (uint8_t)f->entry;
    return true;
}
static int8_t cmd_slot_held_type(void *ctx) {
    return ((CmdSlotFixture *)ctx)->held_type;
}
static void *cmd_slot_image(void *ctx, int8_t cls, int8_t sub, int8_t idx) {
    CmdSlotFixture *f = ctx;
    f->image_queries++;
    f->image_cls = cls;
    f->image_sub = sub;
    f->image_idx = idx;
    return f;
}
static void *cmd_slot_palette(void *ctx, int8_t cls, int8_t sub, int8_t idx) {
    (void)cls; (void)sub; (void)idx;
    return ctx;
}
static uint8_t cmd_slot_palette_to_ui8(void *ctx, int32_t index) {
    (void)ctx;
    return (uint8_t)index;
}
static void *cmd_slot_name(void *ctx, int8_t a, int8_t b, int8_t c) {
    CmdSlotFixture *f = ctx;
    f->name_queries++;
    f->name_args[0] = a;
    f->name_args[1] = b;
    f->name_args[2] = c;
    return f;
}
static void cmd_slot_draw_name(void *ctx, int32_t group, int32_t button,
                               int16_t fg, int16_t bg, void *name) {
    CmdSlotFixture *f = ctx;
    assert(group == 2 && fg == 15 && bg == 0x4000 && name == f);
    f->name_draws++;
    f->name_button = button;
}

static void test_draw_cmd_slot_source_variants(void) {
    static const int variants[] = {
        DM2_V1_GUI_COMMAND_SLOT_DOS,
        DM2_V1_GUI_COMMAND_SLOT_SPX_V4,
        DM2_V1_GUI_COMMAND_SLOT_SPX_V5
    };
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CmdSlotFixture f;
        DM2_V1_GuiDrawCallbacks cb;
        memset(&f, 0, sizeof(f));
        memset(&cb, 0, sizeof(cb));
        f.variant = variants[i];
        f.category = 3;
        f.index = 7;
        f.entry = 9;
        f.held_type = 4;
        cb.get_command_slot_draw_variant = cmd_slot_variant;
        cb.get_v1e0b62 = cmd_slot_map_flags;
        cb.get_command_slot_fields = cmd_slot_fields;
        cb.get_held_container_type = cmd_slot_held_type;
        cb.query_gdat_image = cmd_slot_image;
        cb.query_gdat_palette = cmd_slot_palette;
        cb.palette_to_ui8 = cmd_slot_palette_to_ui8;
        cb.query_cmdstr_name = cmd_slot_name;
        cb.draw_name_str = cmd_slot_draw_name;

        dm2_v1_draw_cmd_slot(1, 0, &cb, &f);
        assert(f.image_queries == 1 && f.image_cls == 1 &&
               f.image_sub == 4 && f.image_idx == 21);
        assert(f.name_queries == 1 && f.name_draws == 1 &&
               f.name_button == 0x43);
        assert(f.name_args[0] == 3 &&
               f.name_args[1] == (variants[i] == DM2_V1_GUI_COMMAND_SLOT_DOS
                                      ? 9 : 7) &&
               f.name_args[2] == (variants[i] == DM2_V1_GUI_COMMAND_SLOT_DOS
                                      ? 7 : 9));

        memset(&f, 0, sizeof(f));
        f.variant = variants[i];
        f.map_flags = 1;
        f.category = 3;
        f.index = 7;
        f.entry = 9;
        f.held_type = 4;
        dm2_v1_draw_cmd_slot(1, 0, &cb, &f);
        assert(f.image_queries == 1 && f.image_cls == 20 &&
               f.image_sub == 4 && f.image_idx == 0x43);
        assert(f.name_queries == 0 && f.name_draws == 0);
    }
}

static void test_draw_spell_to_be_cast_null_cb(void) {
    dm2_v1_draw_spell_to_be_cast(0, NULL, NULL);
}

static void test_draw_player_attack_dir_null_cb(void) {
    dm2_v1_draw_player_attack_dir(NULL, NULL);
}

static void test_draw_spell_panel_null_cb(void) {
    dm2_v1_draw_spell_panel(NULL, NULL);
}

static void test_show_attack_result_null_cb(void) {
    dm2_v1_show_attack_result(0, NULL, NULL);
}

static void test_draw_squad_spell_null_cb(void) {
    dm2_v1_draw_squad_spell_and_leader_icon(0, 0, NULL, NULL);
}

static void test_draw_food_water_poison_null_cb(void) {
    dm2_v1_draw_food_water_poison_panel(NULL, NULL);
}

static void test_draw_item_stats_bar_null_cb(void) {
    dm2_v1_draw_item_stats_bar(0, 0, 100, 'A', 5, NULL, NULL);
}

static void test_draw_item_in_hand_null_cb(void) {
    int dummy;
    dm2_v1_draw_item_in_hand(&dummy, NULL, NULL);
}

static void test_draw_container_panel_null_cb(void) {
    dm2_v1_draw_container_panel(0, 0, NULL, NULL);
}

typedef struct ContainerPanelFixture {
    int image_queries;
    int blits;
    int blit_rect_queries;
    int container_item_queries;
    int cls1_queries;
    int cls2_queries;
    int dbspec_queries;
    int8_t classes[2];
    int8_t subs[2];
    int8_t indices[2];
    int16_t blit_rect_ids[2];
    int32_t last_cls1_record;
    int32_t last_cls2_record;
} ContainerPanelFixture;

static void *container_panel_image(void *ctx, int8_t cls, int8_t sub,
                                   int8_t idx) {
    ContainerPanelFixture *fixture = ctx;
    int slot = fixture->image_queries++;
    if (slot < 2) {
        fixture->classes[slot] = cls;
        fixture->subs[slot] = sub;
        fixture->indices[slot] = idx;
    }
    return fixture;
}

static DM2_V1_Rect *container_panel_blit_rect(void *ctx, void *bmp,
                                               DM2_V1_Rect *out,
                                               int16_t id, int16_t *srcx,
                                               int16_t *srcy) {
    ContainerPanelFixture *fixture = ctx;
    (void)bmp;
    int slot = fixture->blit_rect_queries++;
    if (slot < 2) fixture->blit_rect_ids[slot] = id;
    *srcx = 0;
    *srcy = 0;
    *out = (DM2_V1_Rect){0, 0, 16, 16};
    return out;
}

static int16_t container_panel_item(void *ctx, int32_t container,
                                    int32_t slot) {
    ContainerPanelFixture *fixture = ctx;
    (void)container;
    fixture->container_item_queries++;
    return slot == 0 ? 42 : -1;
}

static int8_t container_panel_cls1(void *ctx, int32_t record) {
    ContainerPanelFixture *fixture = ctx;
    fixture->cls1_queries++;
    fixture->last_cls1_record = record;
    return 3;
}

static int8_t container_panel_cls2(void *ctx, int32_t record) {
    ContainerPanelFixture *fixture = ctx;
    fixture->cls2_queries++;
    fixture->last_cls2_record = record;
    return record == 42 ? 4 : 2;
}

static int32_t container_panel_dbspec(void *ctx, int32_t record,
                                      int32_t field) {
    ContainerPanelFixture *fixture = ctx;
    (void)record;
    (void)field;
    fixture->dbspec_queries++;
    return 0;
}

static int16_t container_panel_bmp_width(void *ctx, void *bmp) {
    (void)ctx;
    (void)bmp;
    return 16;
}

static int16_t container_panel_button_group_width(void *ctx,
                                                   int32_t button_group) {
    (void)ctx;
    (void)button_group;
    return 16;
}

static DM2_V1_Rect *container_panel_offset_rect(void *ctx,
                                                int32_t button_group,
                                                DM2_V1_Rect *out,
                                                DM2_V1_Rect *in) {
    (void)ctx;
    (void)button_group;
    *out = *in;
    return out;
}

static int32_t container_panel_bmp_bpp(void *ctx, void *bmp) {
    (void)ctx;
    (void)bmp;
    return 4;
}

static void *container_panel_bmp(void *ctx, int16_t dbidx) {
    (void)dbidx;
    return ctx;
}

static void container_panel_blit(void *ctx, void *src, void *dst,
                                 DM2_V1_Rect *rect, int16_t srcx,
                                 int16_t srcy, int16_t srcw, int16_t dstw,
                                 int16_t alpha, int32_t mode, int32_t srcbpp,
                                 int32_t dstbpp, void *palette) {
    ContainerPanelFixture *fixture = ctx;
    (void)src;
    (void)dst;
    (void)rect;
    (void)srcx;
    (void)srcy;
    (void)srcw;
    (void)dstw;
    (void)alpha;
    (void)mode;
    (void)srcbpp;
    (void)dstbpp;
    (void)palette;
    fixture->blits++;
}

static void setup_container_panel_callbacks(DM2_V1_GuiDrawCallbacks *cb) {
    memset(cb, 0, sizeof(*cb));
    cb->query_gdat_image = container_panel_image;
    cb->query_blit_rect = container_panel_blit_rect;
    cb->get_bmp_width = container_panel_bmp_width;
    cb->get_button_group_width = container_panel_button_group_width;
    cb->get_bmp = container_panel_bmp;
    cb->get_bmp_bpp = container_panel_bmp_bpp;
    cb->blit = container_panel_blit;
    cb->offset_rect = container_panel_offset_rect;
    cb->get_container_item = container_panel_item;
    cb->query_cls1 = container_panel_cls1;
    cb->query_cls2 = container_panel_cls2;
    cb->query_gdat_dbspec_word = container_panel_dbspec;
}

static void test_draw_container_panel_keeps_frame_without_cls2_query(void) {
    ContainerPanelFixture fixture = {0};
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.query_gdat_image = container_panel_image;
    cb.query_blit_rect = container_panel_blit_rect;
    cb.get_bmp_width = container_panel_bmp_width;
    cb.get_button_group_width = container_panel_button_group_width;
    cb.get_bmp = container_panel_bmp;
    cb.get_bmp_bpp = container_panel_bmp_bpp;
    cb.blit = container_panel_blit;
    cb.offset_rect = container_panel_offset_rect;

    dm2_v1_draw_container_panel(0, 1, &cb, &fixture);

    assert(fixture.image_queries == 2);
    assert(fixture.blits == 2);
    assert(fixture.classes[0] == 20 && fixture.classes[1] == 20);
    assert(fixture.subs[0] == 0 && fixture.subs[1] == 0);
    assert(fixture.indices[0] == 0x10 && fixture.indices[1] == 0x12);
}

static void test_draw_container_panel_renders_occupied_item_from_source(void) {
    ContainerPanelFixture fixture = {0};
    DM2_V1_GuiDrawCallbacks cb;
    setup_container_panel_callbacks(&cb);

    dm2_v1_draw_container_panel(7, 0, &cb, &fixture);

    assert(fixture.container_item_queries == 8);
    assert(fixture.cls1_queries == 1 && fixture.last_cls1_record == 42);
    assert(fixture.cls2_queries == 2 && fixture.last_cls2_record == 42);
    assert(fixture.dbspec_queries == 1);
    assert(fixture.image_queries == 1 && fixture.blits == 1);
    assert(fixture.classes[0] == 3 && fixture.subs[0] == 4);
    assert(fixture.indices[0] == 0x18);
    assert(fixture.blit_rect_queries == 1 && fixture.blit_rect_ids[0] == 0xe5);
}

static void test_draw_container_panel_requires_slot_callbacks(void) {
    for (int missing = 0; missing < 4; ++missing) {
        ContainerPanelFixture fixture = {0};
        DM2_V1_GuiDrawCallbacks cb;
        setup_container_panel_callbacks(&cb);
        switch (missing) {
        case 0: cb.get_container_item = NULL; break;
        case 1: cb.query_cls1 = NULL; break;
        case 2: cb.query_cls2 = NULL; break;
        case 3: cb.query_gdat_dbspec_word = NULL; break;
        }

        dm2_v1_draw_container_panel(7, 0, &cb, &fixture);

        assert(fixture.container_item_queries == 0);
        assert(fixture.image_queries == 0 && fixture.blits == 0);
    }
}

typedef struct ItemStatsBarFixture {
    int16_t rect_id;
    int16_t scale_num;
    int16_t scale_den;
    int scale_calls;
} ItemStatsBarFixture;

static DM2_V1_Rect *item_stats_bar_rect(void *ctx, int16_t id,
                                       DM2_V1_Rect *out) {
    (void)ctx;
    (void)id;
    *out = (DM2_V1_Rect){10, 20, 40, 5};
    return out;
}

static DM2_V1_Rect *item_stats_bar_scale(void *ctx, int16_t id,
                                         int16_t num, int16_t den,
                                         DM2_V1_Rect *out) {
    ItemStatsBarFixture *fixture = ctx;
    fixture->rect_id = id;
    fixture->scale_num = num;
    fixture->scale_den = den;
    fixture->scale_calls++;
    *out = (DM2_V1_Rect){10, 20, 30, 5};
    return out;
}

static void test_draw_item_stats_bar_maps_helper_arguments(void) {
    ItemStatsBarFixture fixture = {0};
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.query_expanded_rect = item_stats_bar_rect;
    cb.scale_rect = item_stats_bar_scale;

    dm2_v1_draw_item_stats_bar(0x1f0, 75, 100, 'K', 5, &cb, &fixture);

    assert(fixture.scale_calls == 1);
    assert(fixture.rect_id == 0x1f0);
    assert(fixture.scale_num == 7500);
    assert(fixture.scale_den == 10000);
}

static void test_draw_item_icon_null_cb(void) {
    dm2_v1_draw_item_icon(0, 0, 0, 0, 0, NULL, NULL);
}

static void test_draw_container_survey_null_cb(void) {
    int dummy;
    dm2_v1_draw_container_survey(&dummy, NULL, NULL);
}

static void test_draw_eye_mouth_null_cb(void) {
    dm2_v1_draw_eye_mouth_colored_rectangle(0, 0, NULL, NULL);
}

static void test_draw_scroll_text_null_cb(void) {
    dm2_v1_draw_scroll_text(0, NULL, NULL);
}

struct ScrollTextFixture {
    const char *message;
    char lines[8][0xc8];
    int line_count;
    int16_t y[8];
};

static void scroll_query_message(void *ctx, void *buf, int32_t id,
                                 int32_t flags) {
    struct ScrollTextFixture *fixture = (struct ScrollTextFixture *)ctx;
    assert(id == 0 && flags == (int32_t)0xffff8002);
    snprintf((char *)buf, 0xc8, "%s", fixture->message);
}

static void scroll_query_topleft(void *ctx, int32_t rectid,
                                 int16_t *x, int16_t *y) {
    (void)ctx;
    assert(rectid == 0x230);
    *x = 10;
    *y = 20;
}

static DM2_V1_Rect *scroll_query_rect(void *ctx, int16_t id,
                                      DM2_V1_Rect *out) {
    (void)ctx;
    assert(id == 0x1ee);
    *out = (DM2_V1_Rect){ 0, 0, 80, 40 };
    return out;
}

static void scroll_linebreak(void *ctx, void *src, void *dst,
                             int16_t *position, int32_t width) {
    const char *message = (const char *)src;
    char *line = (char *)dst;
    size_t out = 0;
    (void)ctx;
    (void)width;
    while (message[*position] != '\0' && message[*position] != '\n')
        line[out++] = message[(*position)++];
    line[out] = '\0';
}

static void scroll_draw_line(void *ctx, int32_t x, int32_t y, void *text) {
    struct ScrollTextFixture *fixture = (struct ScrollTextFixture *)ctx;
    int i = fixture->line_count++;
    assert(x == 10 && i < 8);
    snprintf(fixture->lines[i], sizeof(fixture->lines[i]), "%s",
             (const char *)text);
    fixture->y[i] = (int16_t)y;
}

static int16_t scroll_line_height(void *ctx) {
    (void)ctx;
    return 10;
}

static int16_t scroll_gfxstrw1(void *ctx) {
    (void)ctx;
    return 6;
}

static int16_t scroll_gfxstrw3(void *ctx) {
    (void)ctx;
    return 1;
}

static bool scroll_is_mbcs(void *ctx, const char *message) {
    (void)ctx;
    (void)message;
    return false;
}

static bool scroll_is_mbcs_true(void *ctx, const char *message) {
    (void)ctx;
    (void)message;
    return true;
}

static void test_draw_scroll_text_renders_leading_and_consecutive_empty_lines(void) {
    DM2_V1_GuiDrawCallbacks cb;
    struct ScrollTextFixture fixture;
    memset(&cb, 0, sizeof(cb));
    memset(&fixture, 0, sizeof(fixture));
    fixture.message = "\nA\n\nB";
    cb.query_message_text = scroll_query_message;
    cb.query_topleft = scroll_query_topleft;
    cb.query_expanded_rect = scroll_query_rect;
    cb.gfxstr_linebreak = scroll_linebreak;
    cb.gfxstr_draw_line = scroll_draw_line;
    cb.get_strdat_strxplus = scroll_line_height;
    cb.get_strdat_gfxstrw1 = scroll_gfxstrw1;
    cb.get_strdat_gfxstrw3 = scroll_gfxstrw3;
    cb.query_text_is_mbcs = scroll_is_mbcs;

    dm2_v1_draw_scroll_text(0, &cb, &fixture);

    assert(fixture.line_count == 4);
    assert(strcmp(fixture.lines[0], "") == 0);
    assert(strcmp(fixture.lines[1], "A") == 0);
    assert(strcmp(fixture.lines[2], "") == 0);
    assert(strcmp(fixture.lines[3], "B") == 0);
    assert(fixture.y[0] == 7);
    assert(fixture.y[0] < fixture.y[1] && fixture.y[1] < fixture.y[2] &&
           fixture.y[2] < fixture.y[3]);
}

static void test_draw_scroll_text_uses_mbcs_centering_without_ascii_metrics(void) {
    DM2_V1_GuiDrawCallbacks cb;
    struct ScrollTextFixture fixture;
    memset(&cb, 0, sizeof(cb));
    memset(&fixture, 0, sizeof(fixture));
    fixture.message = "\nA";
    cb.query_message_text = scroll_query_message;
    cb.query_topleft = scroll_query_topleft;
    cb.query_expanded_rect = scroll_query_rect;
    cb.gfxstr_linebreak = scroll_linebreak;
    cb.gfxstr_draw_line = scroll_draw_line;
    cb.query_text_is_mbcs = scroll_is_mbcs_true;

    dm2_v1_draw_scroll_text(0, &cb, &fixture);

    assert(fixture.line_count == 2);
    assert(strcmp(fixture.lines[0], "") == 0);
    assert(strcmp(fixture.lines[1], "A") == 0);
    assert(fixture.y[0] == 20 && fixture.y[1] == 35);
}

static void test_draw_item_survey_null_cb(void) {
    DM2_V1_DrawItemSurveyReceipt r;
    memset(&r, 0xFF, sizeof(r));
    int32_t res = dm2_v1_draw_item_survey(0, 0, NULL, NULL, &r);
    assert(res == 0);
    assert(!r.survey_drawn);
}

static void test_draw_hand_action_icons_null_cb(void) {
    dm2_v1_draw_hand_action_icons(0, 0, 0, NULL, NULL);
}

static void test_draw_map_chip_null_cb(void) {
    dm2_v1_draw_map_chip(0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL);
}

typedef struct {
    uint8_t atlas[56u * 7u];
    uint8_t destination[320u * 200u];
    uint8_t palette[16];
    uint8_t ornament_word6;
    int32_t tick;
    int16_t last_srcx;
    int blit_count;
    uint16_t words[8];
    int category, index;
    int categories[8], indices[8], frames[8], flips[8];
} MapChipPitFixture;

static void map_chip_pit_summary(void *ctx, void *out, int32_t heading,
                                 int32_t x, int32_t y) {
    MapChipPitFixture *fixture = (MapChipPitFixture *)ctx;
    DM2_V1_StoneRoomSummary *room = (DM2_V1_StoneRoomSummary *)out;
    (void)heading;
    (void)x;
    (void)y;
    room->tile_type = 2;
    room->ornament_word6 = fixture->ornament_word6;
}

static void map_chip_pit_atlas(void *ctx, int32_t cls, int32_t sub,
                               void **pixels, void *palette) {
    MapChipPitFixture *fixture = (MapChipPitFixture *)ctx;
    fixture->category = cls;
    fixture->index = sub;
    *pixels = fixture->atlas;
    memcpy(palette, fixture->palette, sizeof(fixture->palette));
}

static int16_t map_chip_pit_dimension(void *ctx) {
    (void)ctx;
    return 7;
}

static int16_t map_chip_pit_bmp_width(void *ctx, void *bmp) {
    (void)ctx;
    (void)bmp;
    return 56;
}

static void *map_chip_pit_destination(void *ctx, int16_t dbidx) {
    MapChipPitFixture *fixture = (MapChipPitFixture *)ctx;
    (void)dbidx;
    return fixture->destination;
}

static int16_t map_chip_pit_group_width(void *ctx, int32_t group) {
    (void)ctx;
    (void)group;
    return 320;
}

static int32_t map_chip_pit_bpp(void *ctx, void *bmp) {
    (void)ctx;
    (void)bmp;
    return 8;
}

static DM2_V1_Rect *map_chip_pit_clip(void *ctx, DM2_V1_Rect *out) {
    (void)ctx;
    out->x = 0;
    out->y = 0;
    out->w = 320;
    out->h = 200;
    return out;
}

static DM2_V1_Rect *map_chip_pit_offset(void *ctx, int32_t group,
                                       DM2_V1_Rect *out,
                                       DM2_V1_Rect *in) {
    (void)ctx;
    (void)group;
    *out = *in;
    return out;
}

static int32_t map_chip_pit_tick(void *ctx) {
    return ((MapChipPitFixture *)ctx)->tick;
}

static void map_chip_pit_blit(void *ctx, void *src, void *dst,
                              DM2_V1_Rect *rect, int16_t srcx,
                              int16_t srcy, int16_t srcw, int16_t dstw,
                              int16_t alpha, int32_t mode, int32_t srcbpp,
                              int32_t dstbpp, void *palette) {
    MapChipPitFixture *fixture = (MapChipPitFixture *)ctx;
    (void)src;
    (void)dst;
    (void)rect;
    (void)srcy;
    (void)srcw;
    (void)dstw;
    (void)alpha;
    (void)mode;
    (void)srcbpp;
    (void)dstbpp;
    (void)palette;
    fixture->last_srcx = srcx;
    if (fixture->blit_count < 8) {
        int i = fixture->blit_count;
        fixture->categories[i] = fixture->category;
        fixture->indices[i] = fixture->index;
        fixture->frames[i] = srcx / 7;
        fixture->flips[i] = mode;
    }
    ++fixture->blit_count;
}

static bool map_chip_source_words(void *ctx, int32_t heading, int32_t x,
                                  int32_t y, uint16_t words[8]) {
    MapChipPitFixture *fixture = ctx;
    (void)heading;
    (void)x;
    (void)y;
    memcpy(words, fixture->words, sizeof(fixture->words));
    return true;
}

static int16_t map_chip_source_width(void *ctx, void *bmp) {
    (void)ctx;
    (void)bmp;
    return 168;
}

static void test_map_chip_source_layers(void) {
    DM2_V1_GuiDrawCallbacks cb = {0};
    MapChipPitFixture f = {0};
    cb.query_magic_map_tile_words = map_chip_source_words;
    cb.query_4bpp_pict_buff = map_chip_pit_atlas;
    cb.get_v1d274a = map_chip_pit_dimension;
    cb.get_v1d274c = map_chip_pit_dimension;
    cb.get_bmp_width = map_chip_source_width;
    cb.get_bmp = map_chip_pit_destination;
    cb.get_button_group_width = map_chip_pit_group_width;
    cb.get_bmp_bpp = map_chip_pit_bpp;
    cb.get_magic_map_clip_rect = map_chip_pit_clip;
    cb.offset_rect = map_chip_pit_offset;
    cb.get_gametick = map_chip_pit_tick;
    cb.blit = map_chip_pit_blit;
    memset(f.words, 0xff, sizeof(f.words));
    f.words[0] = 0;
    f.words[1] = 0;
    f.words[3] = 2;
    f.words[5] = (2u << 10) | 4u;
    dm2_v1_draw_map_chip(0, 2, 3, 0, 20, 20, 6, 2, &cb, &f);
    assert(f.blit_count == 3);
    assert(f.categories[0] == 8 && f.indices[0] == 6 && f.frames[0] == 0);
    assert(f.categories[1] == 9 && f.indices[1] == 2 && f.frames[1] == 0);
    assert(f.categories[2] == 9 && f.indices[2] == 4 && f.frames[2] == 4);
    assert(f.flips[1] == 0 && f.flips[2] == 3);
    f.blit_count = 0;
    f.words[0] = 5;
    f.words[5] = (20u << 8) | 3u;
    f.tick = 3;
    dm2_v1_draw_map_chip(0, 2, 3, 0, 20, 20, 6, 2, &cb, &f);
    assert(f.blit_count == 3);
    assert(f.categories[0] == 8 && f.frames[0] == 2);
    assert(f.categories[1] == 10 && f.indices[1] == 3 && f.frames[1] == 2);
    assert(f.categories[2] == 24 && f.frames[2] == 3);
}

static int16_t map_chip_pit_draw_source_x(uint8_t ornament_word6,
                                          int32_t flags, int32_t tick) {
    DM2_V1_GuiDrawCallbacks cb;
    MapChipPitFixture fixture;
    memset(&cb, 0, sizeof(cb));
    memset(&fixture, 0, sizeof(fixture));
    fixture.ornament_word6 = ornament_word6;
    fixture.tick = tick;
    cb.summarize_stone_room = map_chip_pit_summary;
    cb.query_4bpp_pict_buff = map_chip_pit_atlas;
    cb.get_v1d274a = map_chip_pit_dimension;
    cb.get_v1d274c = map_chip_pit_dimension;
    cb.get_bmp_width = map_chip_pit_bmp_width;
    cb.get_bmp = map_chip_pit_destination;
    cb.get_button_group_width = map_chip_pit_group_width;
    cb.get_bmp_bpp = map_chip_pit_bpp;
    cb.get_magic_map_clip_rect = map_chip_pit_clip;
    cb.offset_rect = map_chip_pit_offset;
    cb.get_gametick = map_chip_pit_tick;
    cb.blit = map_chip_pit_blit;

    dm2_v1_draw_map_chip(0, 2, 3, 0, 20, 20, 0, flags, &cb, &fixture);
    assert(fixture.blit_count == 1);
    return fixture.last_srcx;
}

static void test_draw_map_chip_pit_state_frames(void) {
    assert(map_chip_pit_draw_source_x(0u, 0, 0) == 3 * 7);
    assert(map_chip_pit_draw_source_x(1u, 0, 0) == 4 * 7);
    assert(map_chip_pit_draw_source_x(1u, 0x0002, 2) == 4 * 7);
    assert(map_chip_pit_draw_source_x(1u, 0x0002, 3) == 5 * 7);
}

static void test_draw_majic_map_null_cb(void) {
    DM2_V1_DrawMajicMapReceipt r;
    memset(&r, 0xFF, sizeof(r));
    dm2_v1_draw_majic_map(0, NULL, NULL, &r);
    assert(!r.map_drawn);
}

static void test_display_hint_new_line_null_cb(void) {
    dm2_v1_display_hint_new_line(NULL, NULL);
}

static void test_display_taken_item_name_null_cb(void) {
    dm2_v1_display_taken_item_name(0, NULL, NULL);
}

static void test_highlight_arrow_panel_null_cb(void) {
    dm2_v1_highlight_arrow_panel(0, 0, 0, NULL, NULL);
}

static void test_display_right_panel_squad_hands_null_cb(void) {
    dm2_v1_display_right_panel_squad_hands(NULL, NULL);
}

static void test_refresh_player_stat_disp_null_cb(void) {
    DM2_V1_RefreshPlayerStatDispReceipt r;
    memset(&r, 0xFF, sizeof(r));
    dm2_v1_refresh_player_stat_disp(0, NULL, NULL, &r);
    assert(!r.stats_refreshed);
}

static void test_guidraw_29ee_000f_null_cb(void) {
    DM2_V1_GuiDraw000fReceipt r;
    memset(&r, 0xFF, sizeof(r));
    int32_t res = dm2_v1_guidraw_29ee_000f(NULL, NULL, &r);
    assert(res == 0);
    assert(!r.panel_drawn);
}

static void test_guidraw_24a5_1798_null_cb(void) {
    DM2_V1_GuiDraw1798Receipt r;
    memset(&r, 0xFF, sizeof(r));
    dm2_v1_guidraw_24a5_1798(0, NULL, NULL, &r);
    assert(!r.executed);
}

static void test_update_right_panel_null_cb(void) {
    DM2_V1_UpdateRightPanelReceipt r;
    memset(&r, 0xFF, sizeof(r));
    dm2_v1_update_right_panel(0, NULL, NULL, &r);
    assert(!r.panel_updated);
}

/* ── Internal function null safety ─────────────────────────────────── */

static void test_guidraw_0b36_0c52_null_cb(void) {
    dm2_v1_guidraw_0b36_0c52(0, 0, 0, NULL, NULL);
}

static void test_guidraw_29ee_00a3_null_cb(void) {
    dm2_v1_guidraw_29ee_00a3(0, NULL, NULL);
}

static void test_guidraw_0b36_105b_null_cb(void) {
    DM2_V1_Rect r = {0,0,10,10};
    dm2_v1_guidraw_0b36_105b(0, &r, 0, NULL, NULL);
}

static void test_guidraw_24a5_0e82_null_cb(void) {
    dm2_v1_guidraw_24a5_0e82(0, 0, 0, 0, 100, 0, NULL, NULL);
}

static void test_guidraw_2405_014a_null_cb(void) {
    int8_t res = dm2_v1_guidraw_2405_014a(0, 0, 0, NULL, NULL);
    assert(res == 0x18);
}

static void test_guidraw_2405_011f_null_cb(void) {
    DM2_V1_Rect out;
    dm2_v1_guidraw_2405_011f(0, &out, NULL, NULL);
}

static void test_guidraw_2405_00ec_null_cb(void) {
    DM2_V1_Rect out;
    dm2_v1_guidraw_2405_00ec(0, &out, NULL, NULL);
}

static void test_guidraw_2e62_03b5_null_cb(void) {
    int32_t res = dm2_v1_guidraw_2e62_03b5(0, 0, 0, NULL, NULL);
    assert(res == 0);
}

static void test_guidraw_29ee_1d03_null_cb(void) {
    dm2_v1_guidraw_29ee_1d03(0, NULL, NULL);
}

static void test_guidraw_29ee_1946_null_cb(void) {
    dm2_v1_guidraw_29ee_1946(0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL);
}

/* ── Data table verification ───────────────────────────────────────── */

static void test_table1d275a_entries(void) {
    assert(dm2_guidraw_table1d275a[0][0] == -2);
    assert(dm2_guidraw_table1d275a[0][1] == 10);
    assert(dm2_guidraw_table1d275a[16][0] == 0);
    assert(dm2_guidraw_table1d275a[16][1] == -11);
}

static void test_table1d69d0_entries(void) {
    assert(dm2_guidraw_table1d69d0[0] == 0x08);
    assert(dm2_guidraw_table1d69d0[3] == 0x02);
}

static void test_table1d67d9_entries(void) {
    assert(dm2_guidraw_table1d67d9[0] == 0);
    assert(dm2_guidraw_table1d67d9[1] == 1);
}

static void test_v1d1124_slash(void) {
    assert(dm2_guidraw_v1d1124[0] == '/');
    assert(dm2_guidraw_v1d1124[1] == '\0');
}

/* ── Callback dispatch tests ───────────────────────────────────────── */

static bool mock_v1e0200_called = false;
static bool mock_get_v1e0200(void *ctx) {
    (void)ctx;
    mock_v1e0200_called = true;
    return false;
}

static void test_dialogue_progress_callback_dispatch(void) {
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_v1e0200 = mock_get_v1e0200;
    mock_v1e0200_called = false;

    DM2_V1_DrawDialogueProgressReceipt r;
    dm2_v1_draw_dialogue_progress(500, &cb, NULL, &r);
    assert(mock_v1e0200_called);
    assert(!r.progress_drawn);
}

static int16_t mock_get_hero_hp(void *ctx, int32_t idx) {
    (void)ctx; (void)idx;
    return 50;
}

static int16_t mock_get_hero_max_hp(void *ctx, int32_t idx) {
    (void)ctx; (void)idx;
    return 100;
}

static void test_refresh_stat_disp_callback_dispatch(void) {
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_hero_hp = mock_get_hero_hp;
    cb.get_hero_max_hp = mock_get_hero_max_hp;

    DM2_V1_RefreshPlayerStatDispReceipt r;
    dm2_v1_refresh_player_stat_disp(0, &cb, NULL, &r);
    assert(r.stats_refreshed);
}

static int16_t mock_get_v1e0288(void *ctx) { (void)ctx; return 0; }
static int16_t mock_get_heros(void *ctx) { (void)ctx; return 0; }

static void test_update_right_panel_no_heroes(void) {
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_v1e0288 = mock_get_v1e0288;
    cb.get_heros_in_party = mock_get_heros;

    DM2_V1_UpdateRightPanelReceipt r;
    dm2_v1_update_right_panel(0, &cb, NULL, &r);
    assert(r.panel_updated);
}

static void test_guidraw_2405_014a_no_flags(void) {
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    int8_t res = dm2_v1_guidraw_2405_014a(0, 0, 0, &cb, NULL);
    assert(res == 0x18);
}

typedef struct {
    int32_t dbspec;
    int32_t tick;
    int16_t direction;
    int16_t charge;
    int16_t max_charge;
    int16_t random_value;
    int16_t random_range;
    int random_calls;
    int acting;
    int worn;
} ItemIconAnimationFixture;

static int32_t item_icon_animation_dbspec(void *ctx, int32_t record,
                                          int32_t field) {
    ItemIconAnimationFixture *f = ctx;
    (void)record;
    assert(field == 6);
    return f->dbspec;
}

static int32_t item_icon_animation_tick(void *ctx) {
    return ((ItemIconAnimationFixture *)ctx)->tick;
}

static int16_t item_icon_animation_direction(void *ctx) {
    return ((ItemIconAnimationFixture *)ctx)->direction;
}

static int16_t item_icon_animation_random(void *ctx, int16_t range) {
    ItemIconAnimationFixture *f = ctx;
    ++f->random_calls;
    f->random_range = range;
    return f->random_value;
}

static int16_t item_icon_animation_charge(void *ctx, int32_t record,
                                          int32_t delta) {
    (void)record;
    assert(delta == 0);
    return ((ItemIconAnimationFixture *)ctx)->charge;
}

static int16_t item_icon_animation_max_charge(void *ctx, int32_t record) {
    (void)record;
    return ((ItemIconAnimationFixture *)ctx)->max_charge;
}

static int16_t item_icon_animation_hero(void *ctx) {
    (void)ctx;
    return 1;
}

static bool item_icon_animation_acting(void *ctx, int32_t record) {
    (void)record;
    return ((ItemIconAnimationFixture *)ctx)->acting != 0;
}

static bool item_icon_animation_fits(void *ctx, int16_t record, int32_t slot,
                                     int32_t mode) {
    (void)record; (void)slot;
    assert(mode == 1);
    return ((ItemIconAnimationFixture *)ctx)->worn != 0;
}

static int8_t item_icon_animation_frame(int32_t record, int mode,
                                        int anim_bits, int phase,
                                        ItemIconAnimationFixture *fixture) {
    DM2_V1_GuiDrawCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.query_gdat_dbspec_word = item_icon_animation_dbspec;
    cb.get_gametick = item_icon_animation_tick;
    cb.get_v1e0258 = item_icon_animation_direction;
    cb.rand16 = item_icon_animation_random;
    cb.add_item_charge = item_icon_animation_charge;
    cb.get_max_charge = item_icon_animation_max_charge;
    cb.get_cur_act_hero = item_icon_animation_hero;
    cb.is_active_hand_item = item_icon_animation_acting;
    cb.is_item_fit_for_equip = item_icon_animation_fits;
    fixture->dbspec = (int32_t)(mode << 8) | (phase << 5) | anim_bits;
    return dm2_v1_guidraw_2405_014a(record, 0x26, 1, &cb, fixture);
}

static void test_guidraw_2405_014a_source_modes(void) {
    ItemIconAnimationFixture f;
    memset(&f, 0, sizeof(f));
    f.tick = 6;
    f.direction = 3;
    f.charge = 5;
    f.max_charge = 9;
    f.random_value = 2;

    assert(item_icon_animation_frame(0x1000, 0, 4, 0, &f) == 0x1a);
    assert(item_icon_animation_frame(0x1235, 5, 4, 0, &f) == 0x1b);
    assert(item_icon_animation_frame(0x1000, 1, 4, 0, &f) == 0x1a);
    assert(f.random_calls == 1 && f.random_range == 4);
    assert(item_icon_animation_frame(0x1000, 2, 4, 0, &f) == 0x1b);
    assert(item_icon_animation_frame(0x1000, 3, 4, 0, &f) == 0x1b);
    assert(item_icon_animation_frame(0x1000, 4, 4, 4, &f) == 0x1b);
    assert(item_icon_animation_frame(0x1005, 6, 4, 4, &f) == 0x1c);
    /* Four pictures of two frames, five charges of nine. */
    assert(item_icon_animation_frame(0x1000, 4, 8, 2, &f) == 0x1d);
    /* A worn thing and the hand that acts leave the first frame, once. */
    f.charge = 0;
    assert(item_icon_animation_frame(0x1000, 0x83, 5, 0, &f) == 0x18);
    assert(item_icon_animation_frame(0x1000, 0x43, 5, 0, &f) == 0x18);
    f.worn = 1;
    assert(item_icon_animation_frame(0x1000, 0x83, 5, 0, &f) == 0x19);
    assert(item_icon_animation_frame(0x1000, 0xc3, 5, 0, &f) == 0x18);
    f.acting = 1;
    assert(item_icon_animation_frame(0x1000, 0x43, 5, 0, &f) == 0x19);
    assert(item_icon_animation_frame(0x1000, 0xc3, 5, 0, &f) == 0x19);
    f.charge = 0;
    assert(item_icon_animation_frame(0x1005, 6, 4, 4, &f) == 0x18);
}

int main(void) {
    printf("test_dm2_v1_gui_draw_pc34_compat\n");

    /* Null-safety: public functions */
    RUN(test_draw_icon_pict_buff_null_cb);
    RUN(test_draw_icon_pict_entry_null_cb);
    RUN(test_draw_dialogue_progress_null_cb);
    RUN(test_draw_dialogue_progress_null_receipt);
    RUN(test_draw_wake_up_text_null_cb);
    RUN(test_draw_player_3stat_health_bar_null_cb);
    RUN(test_draw_cur_max_hms_null_cb);
    RUN(test_draw_player_3stat_text_null_cb);
    RUN(test_draw_player_name_at_cmdslot_null_cb);
    RUN(test_draw_player_damage_null_cb);
    RUN(test_draw_chip_of_magic_map_null_cb);
    RUN(test_query_gdat_squad_icon_null_cb);
    RUN(test_draw_cryocell_lever_null_cb);
    RUN(test_draw_charsheet_option_icon_null_cb);
    RUN(test_money_box_survey_null_cb);
    RUN(test_draw_moneybox_null_cb);
    RUN(test_draw_player_3stat_pane_null_cb);
    RUN(test_draw_cmd_slot_null_cb);
    RUN(test_draw_cmd_slot_source_variants);
    RUN(test_draw_spell_to_be_cast_null_cb);
    RUN(test_draw_player_attack_dir_null_cb);
    RUN(test_draw_spell_panel_null_cb);
    RUN(test_guidraw_2405_014a_source_modes);
    RUN(test_show_attack_result_null_cb);
    RUN(test_draw_squad_spell_null_cb);
    RUN(test_draw_food_water_poison_null_cb);
    RUN(test_draw_item_stats_bar_null_cb);
    RUN(test_draw_item_in_hand_null_cb);
    RUN(test_draw_container_panel_null_cb);
    RUN(test_draw_container_panel_keeps_frame_without_cls2_query);
    RUN(test_draw_container_panel_renders_occupied_item_from_source);
    RUN(test_draw_container_panel_requires_slot_callbacks);
    RUN(test_draw_item_stats_bar_maps_helper_arguments);
    RUN(test_draw_item_icon_null_cb);
    RUN(test_draw_container_survey_null_cb);
    RUN(test_draw_eye_mouth_null_cb);
    RUN(test_draw_scroll_text_null_cb);
    RUN(test_draw_scroll_text_renders_leading_and_consecutive_empty_lines);
    RUN(test_draw_scroll_text_uses_mbcs_centering_without_ascii_metrics);
    RUN(test_draw_item_survey_null_cb);
    RUN(test_draw_hand_action_icons_null_cb);
    RUN(test_draw_map_chip_null_cb);
    RUN(test_draw_map_chip_pit_state_frames);
    RUN(test_map_chip_source_layers);
    RUN(test_draw_majic_map_null_cb);
    RUN(test_display_hint_new_line_null_cb);
    RUN(test_display_taken_item_name_null_cb);
    RUN(test_highlight_arrow_panel_null_cb);
    RUN(test_display_right_panel_squad_hands_null_cb);
    RUN(test_refresh_player_stat_disp_null_cb);
    RUN(test_guidraw_29ee_000f_null_cb);
    RUN(test_guidraw_24a5_1798_null_cb);
    RUN(test_update_right_panel_null_cb);

    /* Null-safety: internal functions */
    RUN(test_guidraw_0b36_0c52_null_cb);
    RUN(test_guidraw_29ee_00a3_null_cb);
    RUN(test_guidraw_0b36_105b_null_cb);
    RUN(test_guidraw_24a5_0e82_null_cb);
    RUN(test_guidraw_2405_014a_null_cb);
    RUN(test_guidraw_2405_011f_null_cb);
    RUN(test_guidraw_2405_00ec_null_cb);
    RUN(test_guidraw_2e62_03b5_null_cb);
    RUN(test_guidraw_29ee_1d03_null_cb);
    RUN(test_guidraw_29ee_1946_null_cb);

    /* Data tables */
    RUN(test_table1d275a_entries);
    RUN(test_table1d69d0_entries);
    RUN(test_table1d67d9_entries);
    RUN(test_v1d1124_slash);

    /* Callback dispatch */
    RUN(test_dialogue_progress_callback_dispatch);
    RUN(test_refresh_stat_disp_callback_dispatch);
    RUN(test_update_right_panel_no_heroes);
    RUN(test_guidraw_2405_014a_no_flags);

    printf("\n%d / %d tests passed\n", tests_passed, tests_total);
    return (tests_passed == tests_total) ? 0 : 1;
}
