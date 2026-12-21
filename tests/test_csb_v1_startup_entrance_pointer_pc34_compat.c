#include "firestaff/csb/v1/startup_entrance_pointer_pc34_compat.h"
#include "firestaff/csb/v1/startup_sequence_pc34_compat.h"
#include "csb_v1_boot.h"
#include "vga_palette_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static void put_f31_word(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
}

static void put_f31_record(unsigned char *layout, unsigned index,
                           unsigned type, unsigned parent, unsigned x, unsigned y)
{
    unsigned char *p = layout + 8u + (index - 1u) * 8u;
    put_f31_word(p, type);
    put_f31_word(p + 2, parent);
    put_f31_word(p + 4, x);
    put_f31_word(p + 6, y);
}

static int g_passed;
static int g_failed;

unsigned int ENTRANCE_Compat_GetMouseRouteCount(void)
{
    return 5u;
}

int ENTRANCE_Compat_GetMouseRoute(unsigned int ordinal,
                                  EntranceMouseRouteCompat *outRoute)
{
    (void)ordinal;
    if (outRoute) {
        memset(outRoute, 0, sizeof(*outRoute));
    }
    return 0;
}

int ENTRANCE_Compat_HitTestMouseRoute(int screenX,
                                      int screenY,
                                      unsigned int buttonMask,
                                      EntranceMouseRouteCompat *outRoute)
{
    if (!outRoute) {
        return 0;
    }
    memset(outRoute, 0, sizeof(*outRoute));
    if (screenX == 244 && screenY == 45 &&
        buttonMask == ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT) {
        outRoute->commandId = 200u;
        return 1;
    }
    if (screenX == 244 && screenY == 45 &&
        buttonMask == ENTRANCE_MOUSE_BUTTON_BONUS_DUNGEON_COMPAT) {
        outRoute->commandId = 201u;
        return 1;
    }
    if (screenX == 244 && screenY == 76 &&
        buttonMask == ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT) {
        outRoute->commandId = 202u;
        return 1;
    }
    if (screenX == 248 && screenY == 186 &&
        buttonMask == ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT) {
        outRoute->commandId = 203u;
        return 1;
    }
    if (screenX == 243 && screenY == 110 &&
        buttonMask == ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT) {
        outRoute->commandId = 216u;
        return 1;
    }
    return 0;
}

int ENTRANCE_Compat_DispatchMouseRouteCommand(int screenX,
                                              int screenY,
                                              unsigned int buttonMask)
{
    EntranceMouseRouteCompat route;
    if (!ENTRANCE_Compat_HitTestMouseRoute(screenX, screenY, buttonMask,
                                           &route)) {
        return 0;
    }
    return (int)route.commandId;
}

const char *ENTRANCE_Compat_GetMouseRouteEvidence(void)
{
    return "test stub";
}

static void check(int condition, const char *message)
{
    if (condition) {
        ++g_passed;
        printf("PASS %s\n", message);
    } else {
        ++g_failed;
        printf("FAIL %s\n", message);
    }
}

static int build_render_plan_from_host_receipt(
    const CSB_V1_StartupRenderState_PC34 *state,
    CSB_V1_StartupRenderPlan_PC34 *out_plan)
{
    CSB_V1_StartupHostFacts_PC34 facts;
    CSB_V1_StartupPresentationReceipt_PC34 receipt;
    CSB_V1_BootProfile profile;
    const void *boot_profile = NULL;

    if (!state || !out_plan) {
        return 0;
    }
    if (state->runtime_start_valid) {
        memset(&profile, 0, sizeof(profile));
        profile.runtime.party_x = state->runtime_start_x;
        profile.runtime.party_y = state->runtime_start_y;
        profile.runtime.party_dir = state->runtime_start_dir;
        boot_profile = &profile;
    }
    if (!csb_v1_startup_host_facts_from_runtime_state_pc34(
            &facts,
            state->title_active,
            state->title_frame,
            (int)csb_v1_startup_title_source_step_for_frame_pc34(
                state->title_frame),
            state->entrance_active,
            state->entrance_source_step,
            0,
            state->credits_active,
            state->credits_active ? 1 : 0,
            state->opening_active,
            state->opening_delay_ticks,
            state->opening_step,
            0,
            state->entrance_frame,
            state->utility_overlay_active,
            0,
            0,
            0,
            NULL,
            state->resume_available,
            NULL,
            boot_profile) ||
        !csb_v1_startup_presentation_receipt_from_host_facts_pc34(
            &facts, &receipt)) {
        return 0;
    }
    *out_plan = receipt.render_plan;
    return 1;
}

static void expect_action(const char *message,
                          int x,
                          int y,
                          unsigned int mask,
                          CSB_V1_StartupEntrancePointerAction_PC34 expected,
                          int expectedCommand)
{
    CSB_V1_StartupEntrancePointerAction_PC34 action =
        CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34;
    int hit = csb_v1_startup_entrance_pointer_action_pc34(
        0, x, y, mask, &action);
    check(hit && action == expected &&
              csb_v1_startup_entrance_command_for_pointer_action_pc34(
                  action) == expectedCommand,
          message);
}

int main(void)
{
    CSB_V1_StartupEntrancePointerAction_PC34 action =
        CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_QUIT_PC34;
    CSB_V1_StartupTickState_PC34 tick;
    CSB_V1_StartupTickResult_PC34 result;
    CSB_V1_StartupRenderState_PC34 render_state;
    CSB_V1_StartupRenderPlan_PC34 plan;
    CSB_V1_StartupCommandState_PC34 command_state;
    CSB_V1_StartupCommandStateReceipt_PC34 command_state_receipt;
    CSB_V1_StartupInitStateReceipt_PC34 init_state_receipt;
    CSB_V1_StartupEntranceCommandPlan_PC34 command_plan;
    CSB_V1_StartupEntranceCommandReceipt_PC34 command_receipt;
    CSB_V1_StartupRuntimePlan_PC34 runtime_plan;
    CSB_V1_StartupRuntimeApplyReceipt_PC34 runtime_receipt;
    CSB_V1_StartupHostReceipt_PC34 host_receipt;
    CSB_V1_StartupEntranceHostActionReceipt_PC34 host_action_receipt;
    CSB_V1_StartupPresentationReceipt_PC34 presentation_receipt;
    CSB_V1_StartupHostFacts_PC34 host_facts;
    CSB_V1_StartupSessionOptionsInput_PC34 session_input;
    CSB_V1_StartupSessionOptions_PC34 session_options;
    CSB_V1_StartupEntranceInputOutcome_PC34 outcome;
    CSB_V1_StartupEntranceDecision_PC34 decision;
    CSB_V1_TextMaterial_PC34 material;
    char phase[64];
    char animation[64];
    int startup_active;
    int startup_frame;
    int animation_active;
    int title_frame;
    int title_frame_max;
    int title_ready;
    int command;
    int i;
    material = csb_v1_text_material_pc34(CSB_V1_TEXT_STYLE_TITLE_PC34);
    check(material.scale_x == 2 &&
              material.scale_y == 1 &&
              material.color == 11 &&
              material.shadow_dx == 1 &&
              material.shadow_dy == 1 &&
              material.shadow_color == 0,
          "startup title text material owns CSB title palette");
    material = csb_v1_text_material_pc34(CSB_V1_TEXT_STYLE_SHADOW_PC34);
    check(material.scale_x == 1 &&
              material.color == 15 &&
              material.shadow_dx == 1 &&
              material.shadow_dy == 1,
          "startup shadow text material owns CSB fallback shadow");

    memset(&command_state, 0, sizeof(command_state));
    check(csb_v1_startup_command_state_from_facts_pc34(
              2,
              37,
              CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34,
              1,
              CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34,
              0,
              1,
              444,
              3,
              12,
              4,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_state) &&
              command_state.title_active == 1 &&
              command_state.opening_active == 1 &&
              command_state.credits_remaining_ticks == 444 &&
              command_state.pending_command ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
          "startup command state facts helper owns CSB field adapter");
    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_command_state_receipt_from_state_pc34(
              &command_state,
              &command_state_receipt) &&
              command_state_receipt.title_active == command_state.title_active &&
              command_state_receipt.opening_active == command_state.opening_active &&
              command_state_receipt.pending_command ==
                  command_state.pending_command,
          "startup command state receipt mirrors CSB-owned state");
    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_command_state_receipt_from_facts_pc34(
              2,
              37,
              CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34,
              1,
              CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34,
              0,
              1,
              444,
              3,
              12,
              4,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_state_receipt) &&
              command_state_receipt.title_active == 1 &&
              command_state_receipt.opening_active == 1 &&
              command_state_receipt.pending_command ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
          "startup command state receipt facts helper owns CSB copy contract");
    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_init_command_state_receipt_pc34(
              0,
              &command_state_receipt) &&
              command_state_receipt.title_active &&
              command_state_receipt.entrance_active &&
              !command_state_receipt.entrance_dismissed &&
              command_state_receipt.title_source_step ==
                  CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34,
          "startup init receipt owns new-game title state");
    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_init_command_state_receipt_pc34(
              1,
              &command_state_receipt) &&
              !command_state_receipt.title_active &&
              !command_state_receipt.entrance_active &&
              command_state_receipt.entrance_dismissed &&
              command_state_receipt.entrance_source_step == 0,
          "startup init receipt owns skip-startup runtime state");

    expect_action("enter route becomes CSB startup Enter",
                  244, 45,
                  ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
                  CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_ENTER_DUNGEON_PC34,
                  200);
    expect_action("bonus route becomes CSB startup Bonus",
                  244, 45,
                  ENTRANCE_MOUSE_BUTTON_BONUS_DUNGEON_COMPAT,
                  CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_ENTER_BONUS_DUNGEON_PC34,
                  201);
    expect_action("resume route becomes CSB startup Resume",
                  244, 76,
                  ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
                  CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_RESUME_PC34,
                  202);
    expect_action("credits route becomes CSB startup Credits",
                  248, 186,
                  ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
                  CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_DRAW_CREDITS_PC34,
                  203);
    expect_action("quit route becomes CSB startup Quit",
                  243, 110,
                  ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
                  CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_QUIT_PC34,
                  216);

    check(!csb_v1_startup_entrance_pointer_action_pc34(
              0, 1, 1, ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT, &action) &&
              action == CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34,
          "outside route is ignored");
    command = 0;
    check(csb_v1_startup_entrance_command_for_pointer_pc34(
              0,
              244,
              45,
              ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
              &command) &&
              command == 200,
          "pointer dispatch resolves source entrance command");
    command = 216;
    check(!csb_v1_startup_entrance_command_for_pointer_pc34(
              0,
              1,
              1,
              ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
              &command) &&
              command == 0,
          "pointer dispatch ignores outside route");
    action = CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_QUIT_PC34;
    check(csb_v1_startup_entrance_pointer_action_pc34(
              1, 244, 45, ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT, &action) &&
              action == CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34,
          "credits-active click is consumed as dismiss");
    command = 216;
    check(csb_v1_startup_entrance_command_for_pointer_pc34(
              1,
              244,
              45,
              ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT,
              &command) &&
              command == 0,
          "pointer dispatch owns credits dismiss");
    check(csb_v1_startup_entrance_pointer_action_pc34(
              0, 244, 45, ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT, NULL) == 0,
          "NULL output action is rejected");

    memset(&tick, 0, sizeof(tick));
    tick.title_active = 1;
    tick.title_frame = csb_v1_startup_title_total_ticks_pc34() - 1;
    check(csb_v1_startup_advance_tick_pc34(&tick, &result) &&
              result.redraw &&
              result.title_finished &&
              !tick.title_active &&
              tick.title_frame == csb_v1_startup_title_total_ticks_pc34() &&
              tick.entrance_source_step == 1 &&
              tick.entrance_frame == 0,
          "startup tick hands title to entrance source step");

    memset(&tick, 0, sizeof(tick));
    tick.entrance_source_step = 1;
    for (i = 0; i < csb_v1_startup_entrance_wait_stage_pc34() - 1; ++i) {
        (void)csb_v1_startup_advance_tick_pc34(&tick, &result);
    }
    check(tick.entrance_source_step ==
              csb_v1_startup_entrance_wait_stage_pc34() &&
              result.reached_entrance_wait,
          "startup tick advances entrance prelude to wait stage");
    {
        CSB_V1_StartupTickReceipt_PC34 tick_receipt;
        check(csb_v1_startup_advance_tick_from_facts_with_receipt_pc34(
                  17,
                  0,
                  0,
                  0,
                  csb_v1_startup_entrance_wait_stage_pc34() - 1,
                  1,
                  1,
                  1,
                  0,
                  3,
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
                  3,
                  &tick_receipt) &&
                  tick_receipt.entrance_frame == 18 &&
                  !tick_receipt.tick_result.reached_entrance_wait &&
                  tick_receipt.tick_result.credits_finished &&
                  tick_receipt.tick_result.door_opening_finished &&
                  tick_receipt.state.entrance_active &&
                  tick_receipt.state.entrance_source_step ==
                      csb_v1_startup_entrance_wait_stage_pc34() - 1 &&
                  !tick_receipt.state.credits_active &&
                  tick_receipt.state.opening_active &&
                  tick_receipt.state.pending_command ==
                      CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              "startup tick facts helper returns M11-ready receipt");
        memset(&tick_receipt, 0x7f, sizeof(tick_receipt));
        check(!csb_v1_startup_advance_tick_from_facts_with_receipt_pc34(
                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL),
              "startup tick facts helper rejects NULL receipt");
        memset(&host_facts, 0, sizeof(host_facts));
        host_facts.entrance_frame = 17;
        host_facts.entrance_source_step =
            csb_v1_startup_entrance_wait_stage_pc34() - 1;
        host_facts.credits_active = 1;
        host_facts.credits_remaining_ticks = 1;
        host_facts.opening_active = 1;
        host_facts.opening_step = 3;
        host_facts.pending_command =
            CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
        host_facts.door_step_count = 3;
        check(csb_v1_startup_advance_tick_from_host_facts_with_receipt_pc34(
                  &host_facts,
                  &tick_receipt) &&
                  tick_receipt.entrance_frame == 18 &&
                  tick_receipt.tick_result.credits_finished &&
                  tick_receipt.tick_result.door_opening_finished,
              "startup tick host facts helper returns M11-ready receipt");
        {
            CSB_V1_StartupIdleReceipt_PC34 idle_receipt;
            check(csb_v1_startup_advance_idle_from_host_facts_with_receipt_pc34(
                      &host_facts,
                      &idle_receipt) &&
                      idle_receipt.tick_receipt.entrance_frame == 18 &&
                      idle_receipt.tick_receipt.tick_result
                          .door_opening_finished &&
                      idle_receipt.finish_receipt_valid &&
                      !idle_receipt.finish_receipt.entrance_active &&
                      idle_receipt.finish_receipt.entrance_dismissed &&
                      idle_receipt.host_receipt.input_result ==
                          CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
                      strcmp(idle_receipt.host_receipt.status, "CSB READY") ==
                          0,
                  "startup idle helper owns tick plus door-finish receipt");
        }
    }

    memset(&tick, 0, sizeof(tick));
    tick.credits_active = 1;
    tick.credits_remaining_ticks = 1;
    check(csb_v1_startup_advance_tick_pc34(&tick, &result) &&
              result.credits_finished &&
              !tick.credits_active &&
              tick.credits_remaining_ticks == 0,
          "startup tick owns credits timeout");

    memset(&tick, 0, sizeof(tick));
    tick.opening_active = 1;
    tick.opening_delay_ticks =
        csb_v1_startup_entrance_pre_open_delay_ticks_pc34();
    tick.opening_step = 1;
    tick.door_step_count = 3;
    for (i = 0; i < csb_v1_startup_entrance_pre_open_delay_ticks_pc34(); ++i) {
        (void)csb_v1_startup_advance_tick_pc34(&tick, &result);
    }
    check(tick.opening_delay_ticks == 0 &&
              tick.opening_step == 2 &&
              !result.door_opening_finished,
          "startup tick enters the first legal F0807 door step as pre-open delay ends");
    (void)csb_v1_startup_advance_tick_pc34(&tick, &result);
    check(tick.opening_step == 3 && !result.door_opening_finished,
          "startup tick advances door opening steps");
    (void)csb_v1_startup_advance_tick_pc34(&tick, &result);
    (void)csb_v1_startup_advance_tick_pc34(&tick, &result);
    check(result.door_opening_finished,
          "startup tick reports door-opening completion");

    check(csb_v1_startup_entrance_credits_ticks_pc34() == 1800,
          "startup sequence owns credits timeout");

    memset(&render_state, 0, sizeof(render_state));
    render_state.entrance_active = 1;
    render_state.title_active = 1;
    render_state.title_frame = 0;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface == CSB_V1_STARTUP_RENDER_TITLE_PC34 &&
              plan.source_asset_id == 1 &&
              plan.title_source_step == 1 &&
              plan.title_stage ==
                  CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34 &&
              plan.title_source_x == 0 &&
              plan.title_source_y == 137 &&
              plan.title_source_w == 320 &&
              plan.title_source_h == 16 &&
              plan.title_blit_kind ==
                  CSB_V1_STARTUP_TITLE_BLIT_REGION_PC34 &&
              plan.title_transparent_color == -1 &&
              plan.title_dest_x == 0 &&
              plan.title_dest_y == 90 &&
              plan.title_dest_w == 320 &&
              plan.title_dest_h == 16 &&
              plan.title_special_palette ==
                  VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_PRESENTS &&
              plan.special_palette ==
                  VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_PRESENTS &&
              plan.primitive_command_count == 1 &&
              plan.primitive_commands[0].kind ==
                  CSB_V1_STARTUP_PRIMITIVE_FILL_RECT_PC34 &&
              plan.primitive_commands[0].x == 0 &&
              plan.primitive_commands[0].y == 0 &&
              plan.primitive_commands[0].w == 320 &&
              plan.primitive_commands[0].h == 200 &&
              plan.primitive_commands[0].color == 0 &&
              plan.asset_command_count == 1 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_TITLE_REGION_PC34 &&
              plan.asset_commands[0].asset_id == 1 &&
              plan.asset_commands[0].source_y == 137 &&
              plan.asset_commands[0].dest_y == 90 &&
              plan.asset_commands[0].transparent_color == -1 &&
              !plan.waiting_for_input,
          "startup render plan owns real PRESENTS region, palette, asset blit, and primitive clear without text fallback");
    check(plan.render_command_count == 2 &&
              plan.render_commands[0].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34 &&
              plan.render_commands[1].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_TITLE_PC34,
          "startup render plan owns title clear and draw command");
    check(csb_v1_startup_title_presents_ticks_pc34() == 60 &&
              csb_v1_startup_title_chaos_hold_ticks_pc34() == 20 &&
              csb_v1_startup_title_strikes_back_ticks_pc34() == 2 &&
              csb_v1_startup_title_total_ticks_pc34() == 102 &&
              csb_v1_startup_title_source_step_for_frame_pc34(59) == 1 &&
              csb_v1_startup_title_source_step_for_frame_pc34(60) == 2 &&
              csb_v1_startup_title_source_step_for_frame_pc34(79) == 21 &&
              csb_v1_startup_title_source_step_for_frame_pc34(80) == 21 &&
              csb_v1_startup_title_source_step_for_frame_pc34(99) == 21 &&
              csb_v1_startup_title_source_step_for_frame_pc34(100) == 22 &&
              csb_v1_startup_title_source_step_for_frame_pc34(101) == 22 &&
              csb_v1_startup_title_stage_for_frame_pc34(99) ==
                  CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34 &&
              csb_v1_startup_title_stage_for_frame_pc34(100) ==
                  CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34 &&
              csb_v1_startup_title_stage_for_frame_pc34(101) ==
                  CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34,
          "startup title timing preserves CSB PRESENTS/CHAOS/STRIKES timing and two-VBlank STRIKES hold");

    render_state.title_frame =
        csb_v1_startup_title_presents_ticks_pc34();
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface == CSB_V1_STARTUP_RENDER_TITLE_PC34 &&
              plan.title_stage ==
                  CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34 &&
              plan.title_source_x == 0 &&
              plan.title_source_y == 0 &&
              plan.title_source_w == 320 &&
              plan.title_source_h == 80 &&
              plan.title_blit_kind ==
                  CSB_V1_STARTUP_TITLE_BLIT_SCALED_REGION_PC34 &&
              plan.title_transparent_color == -1 &&
              /* TITLE.C begins CHAOS at source step 2: the first
               * source-owned scaled blit is 16x4, not the old synthetic
               * third-frame 48x12 approximation. */
              plan.title_dest_x == 152 &&
              plan.title_dest_y == 78 &&
              plan.title_dest_w == 16 &&
              plan.title_dest_h == 4 &&
              plan.title_special_palette ==
                  VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_CHAOS &&
              plan.special_palette ==
                  VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_CHAOS &&
              plan.asset_command_count == 1 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_TITLE_SCALED_REGION_PC34 &&
              plan.asset_commands[0].asset_id == 1 &&
              plan.asset_commands[0].source_x == 0 &&
              plan.asset_commands[0].source_y == 0 &&
              plan.asset_commands[0].source_w == 320 &&
              plan.asset_commands[0].source_h == 80 &&
              plan.asset_commands[0].dest_x == 152 &&
              plan.asset_commands[0].dest_y == 78 &&
              plan.asset_commands[0].dest_w == 16 &&
              plan.asset_commands[0].dest_h == 4,
          "startup render plan exposes title CHAOS zoom stage, boxes, palette, and asset blit");

    render_state.title_frame =
        csb_v1_startup_title_presents_ticks_pc34() +
        csb_v1_startup_title_chaos_zoom_ticks_pc34() - 1;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.title_stage ==
                  CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34 &&
              plan.title_source_x == 0 &&
              plan.title_source_y == 0 &&
              plan.title_source_w == 320 &&
              plan.title_source_h == 80 &&
              plan.title_dest_x == 0 &&
              plan.title_dest_y == 40 &&
              plan.title_dest_w == 320 &&
              plan.title_dest_h == 80 &&
              plan.asset_commands[0].source_w == 320 &&
              plan.asset_commands[0].source_h == 80 &&
              plan.asset_commands[0].dest_y == 40,
          "startup render plan grows CSB CHAOS zoom to full centered title");

    render_state.title_frame =
        csb_v1_startup_title_total_ticks_pc34() - 1;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface == CSB_V1_STARTUP_RENDER_TITLE_PC34 &&
              plan.title_stage ==
                  CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34 &&
              plan.title_source_x == 0 &&
              plan.title_source_y == 80 &&
              plan.title_source_w == 320 &&
              plan.title_source_h == 57 &&
              plan.title_blit_kind ==
                  CSB_V1_STARTUP_TITLE_BLIT_REGION_PC34 &&
              plan.title_transparent_color == 0 &&
              plan.title_dest_x == 0 &&
              plan.title_dest_y == 118 &&
              plan.title_dest_w == 320 &&
              plan.title_dest_h == 57 &&
              plan.title_special_palette ==
                  VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_STRIKES &&
              plan.special_palette ==
                  VGA_PALETTE_PC34_SPECIAL_CSB_TITLE_STRIKES &&
              plan.asset_command_count == 1 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_TITLE_REGION_PC34 &&
              plan.asset_commands[0].asset_id == 1 &&
              plan.asset_commands[0].source_y == 80 &&
              plan.asset_commands[0].dest_y == 118 &&
              plan.asset_commands[0].transparent_color == 0,
          "startup render plan exposes title STRIKES BACK stage, boxes, palette, and asset blit");

    memset(&render_state, 0, sizeof(render_state));
    render_state.entrance_active = 1;
    render_state.entrance_source_step = 2;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface == CSB_V1_STARTUP_RENDER_ENTRANCE_BLACK_PC34 &&
              plan.title_special_palette == -1 &&
              plan.special_palette == VGA_PALETTE_PC34_SPECIAL_CSB_ENTRANCE &&
              plan.primitive_command_count == 1 &&
              plan.primitive_commands[0].kind ==
                  CSB_V1_STARTUP_PRIMITIVE_FILL_RECT_PC34 &&
              !plan.waiting_for_input,
          "startup render plan owns entrance blackout");
    check(plan.render_command_count == 1 &&
              plan.render_commands[0].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34,
          "startup render plan owns entrance blackout command");

    memset(&render_state, 0, sizeof(render_state));
    render_state.entrance_active = 1;
    render_state.entrance_frame = 0;
    render_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    render_state.runtime_start_valid = 1;
    render_state.runtime_start_x = 5;
    render_state.runtime_start_y = 7;
    render_state.runtime_start_dir = 2;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface == CSB_V1_STARTUP_RENDER_ENTRANCE_CLOSED_PC34 &&
              plan.source_asset_id == 4 &&
              plan.surface_dest_x == 0 &&
              plan.surface_dest_y == 0 &&
              plan.surface_w == 320 &&
              plan.surface_h == 200 &&
              plan.surface_transparent_color == -1 &&
              plan.closed_left_asset_id == 2 &&
              plan.closed_right_asset_id == 3 &&
              plan.special_palette == VGA_PALETTE_PC34_SPECIAL_CSB_ENTRANCE &&
              plan.waiting_for_input &&
              !plan.blink_prompt_visible &&
              plan.closed_left_source_x == 0 &&
              plan.closed_left_source_y == 0 &&
              plan.closed_left_dest_x == 0 &&
              plan.closed_left_dest_y == 30 &&
              plan.closed_left_w == 105 &&
              plan.closed_left_h == 161 &&
              plan.closed_right_source_x == 0 &&
              plan.closed_right_source_y == 0 &&
              plan.closed_right_dest_x == 105 &&
              plan.closed_right_dest_y == 30 &&
              plan.closed_right_w == 127 &&
              plan.closed_right_h == 161 &&
              plan.primitive_command_count == 1 &&
              plan.primitive_commands[0].kind ==
                  CSB_V1_STARTUP_PRIMITIVE_FILL_RECT_PC34 &&
              plan.asset_command_count == 3 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_FULL_SURFACE_PC34 &&
              plan.asset_commands[0].asset_id == 4 &&
              plan.asset_commands[1].kind ==
                  CSB_V1_STARTUP_ASSET_CLOSED_LEFT_DOOR_PC34 &&
              plan.asset_commands[1].asset_id == 2 &&
              plan.asset_commands[2].kind ==
                  CSB_V1_STARTUP_ASSET_CLOSED_RIGHT_DOOR_PC34 &&
              plan.asset_commands[2].asset_id == 3 &&
              plan.menu_option_count == 4 &&
              plan.menu_options[0].command_id ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34 &&
              plan.menu_options[0].enabled &&
              plan.menu_options[0].selected &&
              strcmp(plan.menu_options[0].label, "ENTER DUNGEON") == 0 &&
              plan.menu_options[1].command_id ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34 &&
              !plan.menu_options[1].enabled &&
              strcmp(plan.menu_options[1].label, "RESUME") == 0 &&
              strcmp(plan.menu_options[1].unavailable_label,
                     "RESUME UNAVAILABLE") == 0 &&
              plan.menu_options[2].command_id ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34 &&
              plan.menu_options[2].enabled &&
              strcmp(plan.menu_options[2].label, "CREDITS") == 0 &&
              plan.menu_options[3].command_id ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34 &&
              plan.menu_options[3].enabled &&
              strcmp(plan.menu_options[3].label, "QUIT") == 0,
          "startup render plan owns closed Entrance source metadata, menu options, and real asset blits without synthetic overlay text");
    check(plan.render_command_count == 4 &&
              plan.render_commands[0].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34 &&
              plan.render_commands[1].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_PC34 &&
              plan.render_commands[2].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_DOORS_IF_SURFACE_PC34 &&
              plan.render_commands[3].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_UTILITY_PANEL_IF_WAITING_PC34,
          "startup render plan owns closed entrance command order");
    render_state.utility_overlay_active = 1;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.menu_option_count == 4 &&
              plan.menu_options[1].command_id ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
          "startup render plan keeps the real-data Entrance free of overlay text behind utility overlay");

    render_state.utility_overlay_active = 0;
    render_state.entrance_frame = 12;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              !plan.blink_prompt_visible,
          "startup render plan does not synthesize an Entrance prompt blink");

    memset(&render_state, 0, sizeof(render_state));
    render_state.entrance_active = 1;
    render_state.credits_active = 1;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface == CSB_V1_STARTUP_RENDER_ENTRANCE_CREDITS_PC34 &&
              plan.source_asset_id == 5 &&
              plan.surface_dest_x == 0 &&
              plan.surface_dest_y == 0 &&
              plan.surface_w == 320 &&
              plan.surface_h == 200 &&
              plan.surface_transparent_color == -1 &&
              plan.special_palette == VGA_PALETTE_PC34_SPECIAL_CREDITS &&
              plan.primitive_command_count == 1 &&
              plan.primitive_commands[0].kind ==
                  CSB_V1_STARTUP_PRIMITIVE_FILL_RECT_PC34 &&
              plan.asset_command_count == 1 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_FULL_SURFACE_PC34 &&
              plan.asset_commands[0].asset_id == 5 &&
              plan.asset_commands[0].dest_w == 320 &&
              plan.asset_commands[0].dest_h == 200,
          "startup render plan owns C005 credits surface and primitive clear without text fallback");
    check(plan.render_command_count == 2 &&
              plan.render_commands[0].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34 &&
              plan.render_commands[1].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_PC34,
          "startup render plan owns credits command order");

    memset(&render_state, 0, sizeof(render_state));
    render_state.entrance_active = 1;
    render_state.opening_active = 1;
    render_state.opening_delay_ticks = 1;
    render_state.opening_step = 0;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface ==
                  CSB_V1_STARTUP_RENDER_ENTRANCE_OPENING_DELAY_PC34 &&
              plan.source_asset_id == 4 &&
              plan.surface_dest_x == 0 &&
              plan.surface_dest_y == 0 &&
              plan.surface_w == 320 &&
              plan.surface_h == 200 &&
              plan.surface_transparent_color == -1 &&
              plan.closed_left_asset_id == 2 &&
              plan.closed_right_asset_id == 3 &&
              plan.special_palette == VGA_PALETTE_PC34_SPECIAL_CSB_ENTRANCE &&
              plan.opening_step == 0 &&
              plan.primitive_command_count == 1 &&
              plan.primitive_commands[0].kind ==
                  CSB_V1_STARTUP_PRIMITIVE_FILL_RECT_PC34 &&
              plan.asset_command_count == 3 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_FULL_SURFACE_PC34 &&
              plan.asset_commands[1].kind ==
                  CSB_V1_STARTUP_ASSET_CLOSED_LEFT_DOOR_PC34 &&
              plan.asset_commands[2].kind ==
                  CSB_V1_STARTUP_ASSET_CLOSED_RIGHT_DOOR_PC34,
          "startup render plan owns door pre-open surface and real door asset blits");
    check(plan.render_command_count == 3 &&
              plan.render_commands[0].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34 &&
              plan.render_commands[1].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_PC34 &&
              plan.render_commands[2].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_DOORS_IF_SURFACE_PC34,
          "startup render plan owns door pre-open command order");

    render_state.opening_delay_ticks = 0;
    render_state.opening_step = 2;
    check(build_render_plan_from_host_receipt(&render_state, &plan) &&
              plan.surface ==
                  CSB_V1_STARTUP_RENDER_ENTRANCE_OPENING_FRAME_PC34 &&
              plan.special_palette == VGA_PALETTE_PC34_SPECIAL_CSB_ENTRANCE &&
              plan.source_asset_id == 4 &&
              plan.surface_dest_x == 0 &&
              plan.surface_dest_y == 0 &&
              plan.surface_w == 320 &&
              plan.surface_h == 200 &&
              plan.surface_transparent_color == -1 &&
              plan.closed_left_asset_id == 2 &&
              plan.closed_right_asset_id == 3 &&
              plan.opening_step == 2 &&
              plan.opening_door_valid &&
              plan.opening_door_step == 2 &&
              plan.opening_left_source_x == 0 &&
              plan.opening_left_dest_x == 0 &&
              plan.opening_left_dest_y == 30 &&
              plan.opening_left_w == 97 &&
              plan.opening_left_h == 161 &&
              plan.opening_right_source_x == 8 &&
              plan.opening_right_dest_x == 113 &&
              plan.opening_right_dest_y == 30 &&
              plan.opening_right_w == 119 &&
              plan.opening_right_h == 161 &&
              plan.opening_composite_valid &&
              plan.opening_composite_screen_asset_id == 4 &&
              plan.opening_composite_left_asset_id == 2 &&
              plan.opening_composite_right_asset_id == 3 &&
              plan.opening_composite_animation_step == 2 &&
              plan.opening_composite_left_box_x == 0 &&
              plan.opening_composite_left_box_y == 30 &&
              plan.opening_composite_left_box_w == 97 &&
              plan.opening_composite_left_box_h == 161 &&
              plan.opening_composite_right_box_x == 113 &&
              plan.opening_composite_right_box_y == 30 &&
              plan.opening_composite_right_box_w == 119 &&
              plan.opening_composite_right_box_h == 161 &&
              plan.opening_composite_left_source_x == 0 &&
              plan.opening_composite_right_source_x == 8 &&
              plan.opening_composite_right_source_y == 0 &&
              plan.primitive_command_count == 1 &&
              plan.asset_command_count == 3 &&
              plan.asset_commands[0].kind ==
                  CSB_V1_STARTUP_ASSET_FULL_SURFACE_PC34 &&
              plan.asset_commands[1].kind ==
                  CSB_V1_STARTUP_ASSET_CLOSED_LEFT_DOOR_PC34 &&
              plan.asset_commands[2].kind ==
                  CSB_V1_STARTUP_ASSET_CLOSED_RIGHT_DOOR_PC34,
          "startup render plan owns door-opening frame surface, boxes, composite plan, and real asset blits");
    check(plan.render_command_count == 4 &&
              plan.render_commands[0].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34 &&
              plan.render_commands[1].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_PC34 &&
              plan.render_commands[2].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_OPENING_FRAME_IF_SURFACE_PC34 &&
              plan.render_commands[3].kind ==
                  CSB_V1_STARTUP_RENDER_COMMAND_DOORS_IF_SURFACE_PC34,
          "startup render plan owns door-opening command order");
    memset(&command_state, 0, sizeof(command_state));
    check(csb_v1_startup_init_command_state_pc34(&command_state, 0) &&
              command_state.title_active &&
              command_state.title_frame == 0 &&
              command_state.title_source_step ==
                  CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34 &&
              command_state.entrance_active &&
              !command_state.entrance_dismissed &&
              command_state.entrance_source_step == 0 &&
              !command_state.credits_active &&
              !command_state.opening_active &&
              command_state.pending_command == 0,
          "startup command state initializes new-game title");
    memset(&render_state, 0, sizeof(render_state));
    render_state.entrance_active = command_state.entrance_active;
    render_state.entrance_frame = 37;
    render_state.title_active = command_state.title_active;
    render_state.title_frame = command_state.title_frame;
    render_state.entrance_source_step = command_state.entrance_source_step;
    render_state.utility_overlay_active = 1;
    render_state.runtime_start_valid = 1;
    render_state.runtime_start_x = 12;
    render_state.runtime_start_y = 22;
    render_state.runtime_start_dir = 3;
    check(
              render_state.entrance_active == command_state.entrance_active &&
              render_state.entrance_frame == 37 &&
              render_state.title_active == command_state.title_active &&
              render_state.title_frame == command_state.title_frame &&
              render_state.entrance_source_step ==
                  command_state.entrance_source_step &&
              render_state.utility_overlay_active == 1 &&
              render_state.runtime_start_valid == 1 &&
              render_state.runtime_start_x == 12 &&
              render_state.runtime_start_y == 22 &&
              render_state.runtime_start_dir == 3,
          "startup render state fixture feeds CSB render plan without public request wrapper");

    memset(&host_facts, 0, sizeof(host_facts));
    host_facts.title_active = command_state.title_active;
    host_facts.title_frame = command_state.title_frame;
    host_facts.title_source_step = command_state.title_source_step;
    host_facts.entrance_active = command_state.entrance_active;
    host_facts.entrance_source_step = command_state.entrance_source_step;
    host_facts.entrance_dismissed = command_state.entrance_dismissed;
    host_facts.credits_active = command_state.credits_active;
    host_facts.credits_remaining_ticks =
        command_state.credits_remaining_ticks;
    host_facts.opening_active = command_state.opening_active;
    host_facts.opening_delay_ticks = command_state.opening_delay_ticks;
    host_facts.opening_step = command_state.opening_step;
    host_facts.pending_command = command_state.pending_command;
    host_facts.entrance_frame = 37;
    host_facts.utility_overlay_active = 1;
    host_facts.utility_selected_action_index = 0;
    host_facts.utility_imported_champion_count = 2;
    host_facts.utility_preview_active = 0;
    memset(&presentation_receipt, 0x7f, sizeof(presentation_receipt));
    check(csb_v1_startup_presentation_receipt_from_host_facts_pc34(
              &host_facts,
              &presentation_receipt) &&
              presentation_receipt.valid &&
              presentation_receipt.render_plan.surface ==
                  CSB_V1_STARTUP_RENDER_TITLE_PC34 &&
              presentation_receipt.render_plan.title_stage ==
                  CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34 &&
              !presentation_receipt.render_plan.waiting_for_input,
          "startup presentation receipt owns M11 title render facts");
    memset(&command_state, 0xff, sizeof(command_state));
    check(csb_v1_startup_init_command_state_pc34(&command_state, 1) &&
              !command_state.title_active &&
              command_state.title_frame == 0 &&
              command_state.title_source_step == 0 &&
              !command_state.entrance_active &&
              command_state.entrance_dismissed &&
              command_state.entrance_source_step == 0 &&
              !command_state.credits_active &&
              !command_state.opening_active &&
              command_state.pending_command == 0,
          "startup command state initializes resume runtime");

    csb_v1_startup_session_options_init_pc34(&session_options);
    check(session_options.import_utility_state == (int)CSB_V1_UTIL_FLOW_INIT &&
              !session_options.import_available &&
              !session_options.entrance_resume_available,
          "startup session options initialize to clean utility state");
    memset(&session_input, 0, sizeof(session_input));
    session_input.direct_resume_loaded = 1;
    session_input.import_dm1_save_path = "/tmp/DM1SAVE.DAT";
    session_input.import_party_loaded = 1;
    session_input.import_champion_count = 2;
    session_input.import_utility_state = (int)CSB_V1_UTIL_FLOW_DONE;
    session_input.import_utility_prompt = "CHAOS STRIKES BACK READY";
    session_input.entrance_resume_save_path = "/tmp/CSBSAVE.DAT";
    session_input.entrance_resume_can_load = 1;
    check(csb_v1_startup_build_session_options_pc34(
              &session_input,
              &session_options) &&
              !session_options.import_available &&
              !session_options.entrance_resume_available &&
              session_options.import_dm1_save_path[0] == '\0' &&
              session_options.entrance_resume_path[0] == '\0',
          "startup session options suppress entrance choices after direct resume");
    memset(&session_input, 0, sizeof(session_input));
    session_input.import_dm1_save_path = "/tmp/DM1SAVE.DAT";
    session_input.import_party_loaded = 1;
    session_input.import_champion_count = 2;
    session_input.import_utility_state = (int)CSB_V1_UTIL_FLOW_DONE;
    session_input.import_utility_prompt = "CHAOS STRIKES BACK READY";
    session_input.entrance_resume_save_path = "/tmp/CSBSAVE.DAT";
    session_input.entrance_resume_can_load = 1;
    check(csb_v1_startup_build_session_options_pc34(
              &session_input,
              &session_options) &&
              session_options.import_available &&
              session_options.import_champion_count == 2 &&
              session_options.import_selected_action_index == 0 &&
              !session_options.import_preview_active &&
              session_options.import_utility_state ==
                  (int)CSB_V1_UTIL_FLOW_DONE &&
              strcmp(session_options.import_dm1_save_path,
                     "/tmp/DM1SAVE.DAT") == 0 &&
              strcmp(session_options.import_utility_prompt,
                     "CHAOS STRIKES BACK READY") == 0 &&
              session_options.entrance_resume_available &&
              strcmp(session_options.entrance_resume_path,
                     "/tmp/CSBSAVE.DAT") == 0,
          "startup session options publish import and validated resume choices");
    memset(&session_input, 0, sizeof(session_input));
    session_input.import_dm1_save_path = "/tmp/DM1SAVE.DAT";
    session_input.import_party_loaded = 1;
    session_input.import_champion_count = 0;
    session_input.entrance_resume_save_path = "/tmp/BAD.DAT";
    session_input.entrance_resume_can_load = 0;
    check(csb_v1_startup_build_session_options_pc34(
              &session_input,
              &session_options) &&
              !session_options.import_available &&
              !session_options.entrance_resume_available,
          "startup session options reject empty import and invalid resume");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.title_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(!csb_v1_startup_entrance_accepts_input_pc34(&command_state),
          "startup entrance gate blocks title phase input");

    command_state.title_active = 0;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34() - 1;
    check(!csb_v1_startup_entrance_accepts_input_pc34(&command_state),
          "startup entrance gate blocks pre-wait input");

    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_entrance_accepts_input_pc34(&command_state),
          "startup entrance gate accepts wait-loop input");
    check(csb_v1_startup_entrance_accepts_input_from_facts_pc34(
              command_state.title_active,
              command_state.title_frame,
              command_state.title_source_step,
              command_state.entrance_active,
              command_state.entrance_source_step,
              command_state.entrance_dismissed,
              command_state.credits_active,
              command_state.credits_remaining_ticks,
              command_state.opening_active,
              command_state.opening_delay_ticks,
              command_state.opening_step,
              command_state.pending_command),
          "startup entrance gate facts helper accepts wait-loop input");
    memset(&host_facts, 0, sizeof(host_facts));
    host_facts.entrance_active = command_state.entrance_active;
    host_facts.entrance_source_step = command_state.entrance_source_step;
    check(csb_v1_startup_entrance_accepts_input_from_host_facts_pc34(
              &host_facts),
          "startup entrance gate host facts helper accepts wait-loop input");
    command_state.opening_active = 1;
    check(!csb_v1_startup_entrance_accepts_input_pc34(&command_state),
          "startup entrance gate blocks door-opening input");

    command_state.opening_active = 0;
    command_state.credits_active = 1;
    command_state.entrance_source_step = 0;
    check(csb_v1_startup_entrance_accepts_input_pc34(&command_state),
          "startup entrance gate accepts credits-dismiss input");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.credits_active = 1;
    command_state.credits_remaining_ticks = 99;
    check(csb_v1_startup_begin_door_opening_pc34(&command_state, 200) &&
              command_state.pending_command == 200 &&
              command_state.opening_active &&
              command_state.entrance_source_step ==
                  CSB_V1_STARTUP_STAGE_ENTRANCE_PRE_OPEN_DELAY_PC34 &&
              command_state.opening_delay_ticks ==
                  csb_v1_startup_entrance_pre_open_delay_ticks_pc34() &&
              command_state.opening_step == 0 &&
              !command_state.credits_active &&
              command_state.credits_remaining_ticks == 0,
          "startup command state begins door opening");

    check(csb_v1_startup_finish_door_opening_pc34(&command_state) &&
              !command_state.opening_active &&
              !command_state.entrance_active &&
              command_state.entrance_dismissed &&
              command_state.pending_command == 0 &&
              command_state.entrance_source_step == 0,
          "startup command state finishes door opening");
    check(csb_v1_startup_finish_door_opening_from_facts_with_receipt_pc34(
              0,
              0,
              0,
              1,
              CSB_V1_STARTUP_STAGE_ENTRANCE_DOOR_OPENING_PC34,
              0,
              0,
              0,
              1,
              0,
              3,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_state_receipt) &&
              !command_state_receipt.opening_active &&
              !command_state_receipt.entrance_active &&
              command_state_receipt.entrance_dismissed &&
              command_state_receipt.pending_command == 0,
          "startup door finish facts helper returns command-state receipt");
    memset(&host_facts, 0, sizeof(host_facts));
    host_facts.entrance_active = 1;
    host_facts.entrance_source_step =
        CSB_V1_STARTUP_STAGE_ENTRANCE_DOOR_OPENING_PC34;
    host_facts.opening_active = 1;
    host_facts.opening_step = 3;
    host_facts.pending_command =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
    check(csb_v1_startup_finish_door_opening_from_host_facts_with_receipt_pc34(
              &host_facts,
              &command_state_receipt) &&
              !command_state_receipt.opening_active &&
              !command_state_receipt.entrance_active &&
              command_state_receipt.entrance_dismissed,
          "startup door finish host facts helper returns command-state receipt");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.opening_active = 1;
    command_state.opening_step = 3;
    check(csb_v1_startup_begin_credits_pc34(&command_state) &&
              command_state.credits_active &&
              command_state.credits_remaining_ticks ==
                  csb_v1_startup_entrance_credits_ticks_pc34() &&
              !command_state.opening_active &&
              command_state.opening_step == 0,
          "startup command state begins credits");

    check(csb_v1_startup_dismiss_credits_pc34(&command_state) &&
              !command_state.credits_active &&
              command_state.credits_remaining_ticks == 0,
          "startup command state dismisses credits");

    check(csb_v1_startup_input_from_firestaff_menu_code_pc34(0) ==
              CSB_V1_STARTUP_INPUT_NONE_PC34 &&
              csb_v1_startup_input_from_firestaff_menu_code_pc34(9) ==
                  CSB_V1_STARTUP_INPUT_ACCEPT_PC34 &&
              csb_v1_startup_input_from_firestaff_menu_code_pc34(10) ==
                  CSB_V1_STARTUP_INPUT_BACK_PC34 &&
              csb_v1_startup_input_from_firestaff_menu_code_pc34(11) ==
                  CSB_V1_STARTUP_INPUT_ACTION_PC34 &&
              csb_v1_startup_input_from_firestaff_menu_code_pc34(32) ==
                  CSB_V1_STARTUP_INPUT_DISK_MENU_PC34,
          "Firestaff menu input codes map through CSB startup input adapter");
    check(csb_v1_startup_input_from_firestaff_menu_code_pc34(999) ==
              CSB_V1_STARTUP_INPUT_NONE_PC34,
          "unknown Firestaff menu input maps to CSB startup idle input");

    check(csb_v1_startup_entrance_command_for_action_pc34(
              CSB_V1_STARTUP_ENTRANCE_ACTION_ENTER_DUNGEON_PC34) ==
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34 &&
              csb_v1_startup_entrance_command_for_action_pc34(
                  CSB_V1_STARTUP_ENTRANCE_ACTION_RESUME_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34 &&
              csb_v1_startup_entrance_command_for_action_pc34(
                  CSB_V1_STARTUP_ENTRANCE_ACTION_QUIT_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34 &&
              csb_v1_startup_entrance_command_for_action_pc34(
                  CSB_V1_STARTUP_ENTRANCE_ACTION_NONE_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
          "startup entrance actions resolve source command ids");
    check(csb_v1_startup_entrance_command_for_input_pc34(
              0,
              CSB_V1_STARTUP_INPUT_ACCEPT_PC34) ==
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34 &&
              csb_v1_startup_entrance_command_for_input_pc34(
                  0,
                  CSB_V1_STARTUP_INPUT_DISK_MENU_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34 &&
              csb_v1_startup_entrance_command_for_input_pc34(
                  0,
                  CSB_V1_STARTUP_INPUT_BACK_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34 &&
              csb_v1_startup_entrance_command_for_input_pc34(
                  1,
              CSB_V1_STARTUP_INPUT_ACCEPT_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
          "startup entrance inputs resolve source command ids");
    command = CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    check(csb_v1_startup_entrance_command_for_firestaff_input_pc34(
              0,
              9,
              &command) &&
              command ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
          "startup Firestaff keyboard dispatch resolves Enter command");
    command = CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34;
    check(!csb_v1_startup_entrance_command_for_firestaff_input_pc34(
              0,
              999,
              &command) &&
              command == CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
          "startup Firestaff keyboard dispatch ignores idle input");
    command = CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34;
    check(csb_v1_startup_entrance_command_for_firestaff_input_pc34(
              1,
              999,
              &command) &&
              command == CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
          "startup Firestaff keyboard dispatch owns credits dismiss");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.credits_active = 1;
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &decision) &&
              decision ==
                  CSB_V1_STARTUP_ENTRANCE_DECISION_DISMISS_CREDITS_PC34,
          "startup command resolver dismisses credits before command dispatch");

    command_state.credits_active = 0;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34() - 1;
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &decision) &&
              decision == CSB_V1_STARTUP_ENTRANCE_DECISION_IGNORED_PC34,
          "startup command resolver blocks pre-wait commands");

    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    command_state.opening_active = 1;
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &decision) &&
              decision == CSB_V1_STARTUP_ENTRANCE_DECISION_IGNORED_PC34,
          "startup command resolver blocks opening commands");

    command_state.opening_active = 0;
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &decision) &&
              decision ==
                  CSB_V1_STARTUP_ENTRANCE_DECISION_ENTER_DUNGEON_PC34,
          "startup command resolver accepts dungeon entry command");
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &decision) &&
              decision ==
                  CSB_V1_STARTUP_ENTRANCE_DECISION_ENTER_BONUS_DUNGEON_PC34,
          "startup command resolver accepts bonus dungeon command");
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
              &decision) &&
              decision == CSB_V1_STARTUP_ENTRANCE_DECISION_RESUME_PC34,
          "startup command resolver accepts resume command");
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &decision) &&
              decision ==
                  CSB_V1_STARTUP_ENTRANCE_DECISION_BEGIN_CREDITS_PC34,
          "startup command resolver accepts credits command");
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34,
              &decision) &&
              decision == CSB_V1_STARTUP_ENTRANCE_DECISION_QUIT_PC34,
          "startup command resolver accepts quit command");
    check(csb_v1_startup_resolve_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
              &decision) &&
              decision == CSB_V1_STARTUP_ENTRANCE_DECISION_IGNORED_PC34,
          "startup command resolver ignores empty command");
    command_state.credits_active = 1;
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_DISMISS_CREDITS_PC34 &&
              strcmp(command_plan.status_scope, "BOOT") == 0 &&
              strcmp(command_plan.status, "CSB ENTRANCE") == 0,
          "startup command plan resolves credits dismissal status");
    command_state.credits_active = 0;
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_ENTER_DUNGEON_PC34 &&
              strcmp(command_plan.status, "CSB DOORS") == 0,
          "startup command plan resolves dungeon entry handoff");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_ENTER_BONUS_DUNGEON_PC34 &&
              strcmp(command_plan.status, "CSB DOORS") == 0,
          "startup command plan resolves bonus dungeon handoff");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_RESUME_PC34 &&
              strcmp(command_plan.status, "CSB DOORS") == 0 &&
              strcmp(command_plan.failure_status,
                     "CSB RESUME FAILED") == 0 &&
              strcmp(command_plan.unavailable_status,
                     "CSB RESUME UNAVAILABLE") == 0,
          "startup command plan resolves resume statuses");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_BEGIN_CREDITS_PC34 &&
              strcmp(command_plan.status, "CSB CREDITS") == 0,
          "startup command plan resolves credits status");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_QUIT_PC34 &&
              strcmp(command_plan.status_scope, "RETURN") == 0 &&
              strcmp(command_plan.status, "BACK TO LAUNCHER") == 0,
          "startup command plan resolves quit status");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
              &command_plan) &&
              command_plan.kind ==
                  CSB_V1_STARTUP_ENTRANCE_PLAN_IGNORE_PC34,
          "startup command plan resolves ignored command");

    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              runtime_plan.kind ==
                  CSB_V1_STARTUP_RUNTIME_PLAN_ENTER_DUNGEON_PC34 &&
              runtime_plan.command_id ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34 &&
              runtime_plan.set_bonus_dungeon &&
              runtime_plan.bonus_dungeon == 0 &&
              !runtime_plan.requires_resume_load &&
              runtime_plan.begin_door_opening,
          "startup runtime plan owns normal dungeon handoff");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              runtime_plan.kind ==
                  CSB_V1_STARTUP_RUNTIME_PLAN_ENTER_BONUS_DUNGEON_PC34 &&
              runtime_plan.set_bonus_dungeon &&
              runtime_plan.bonus_dungeon == 1 &&
              runtime_plan.begin_door_opening,
          "startup runtime plan owns bonus dungeon handoff");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              runtime_plan.kind == CSB_V1_STARTUP_RUNTIME_PLAN_RESUME_PC34 &&
              runtime_plan.requires_resume_load &&
              runtime_plan.begin_door_opening &&
              strcmp(runtime_plan.failure_status, "CSB RESUME FAILED") == 0,
          "startup runtime plan owns resume handoff");
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &command_plan) &&
              !csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan),
          "startup runtime plan rejects pure credits command");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.credits_active = 1;
    check(csb_v1_startup_apply_entrance_command_with_receipt_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &command_receipt) &&
              command_receipt.handled &&
              !command_receipt.requires_runtime_plan &&
              command_receipt.pure_apply_result ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_REDRAW_PC34 &&
              !command_state.credits_active &&
              command_receipt.outcome.status &&
              strcmp(command_receipt.outcome.status, "CSB ENTRANCE") == 0,
          "startup entrance command receipt owns pure credits dismissal");

    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_apply_entrance_command_from_facts_with_receipts_pc34(
              0,
              0,
              0,
              1,
              csb_v1_startup_entrance_wait_stage_pc34(),
              0,
              1,
              99,
              0,
              0,
              0,
              0,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &command_receipt,
              &command_state_receipt) &&
              command_receipt.handled &&
              !command_receipt.requires_runtime_plan &&
              command_receipt.pure_apply_result ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_REDRAW_PC34 &&
              !command_state_receipt.credits_active &&
              command_receipt.outcome.status &&
              strcmp(command_receipt.outcome.status, "CSB ENTRANCE") == 0,
          "startup entrance command facts helper owns pure command receipt");
    memset(&host_facts, 0, sizeof(host_facts));
    host_facts.entrance_active = 1;
    host_facts.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    host_facts.credits_active = 1;
    host_facts.credits_remaining_ticks = 99;
    check(csb_v1_startup_apply_entrance_command_from_host_facts_with_receipts_pc34(
              &host_facts,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &command_receipt,
              &command_state_receipt) &&
              command_receipt.handled &&
              !command_receipt.requires_runtime_plan &&
              command_receipt.pure_apply_result ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_REDRAW_PC34 &&
              !command_state_receipt.credits_active,
          "startup entrance command host facts helper owns pure command receipt");
    check(csb_v1_startup_host_receipt_from_pure_entrance_pc34(
              &command_receipt,
              &host_receipt) &&
              host_receipt.input_result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(host_receipt.status, "CSB ENTRANCE") == 0,
          "startup pure entrance host receipt owns M11 input/status result");
    check(csb_v1_startup_execute_entrance_command_from_host_facts_with_receipts_pc34(
              &host_facts,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &host_action_receipt) &&
              host_action_receipt.handled &&
              host_action_receipt.command_receipt.handled &&
              !host_action_receipt.command_receipt.requires_runtime_plan &&
              host_action_receipt.host_receipt.input_result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(host_action_receipt.host_receipt.status,
                     "CSB ENTRANCE") == 0 &&
              !host_action_receipt.state_receipt.credits_active,
          "startup entrance host action receipt owns pure command result");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_apply_entrance_command_with_receipt_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &command_receipt) &&
              command_receipt.handled &&
              command_receipt.requires_runtime_plan &&
              command_receipt.pure_apply_result ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_NOT_HANDLED_PC34 &&
              command_receipt.runtime_plan.kind ==
                  CSB_V1_STARTUP_RUNTIME_PLAN_ENTER_BONUS_DUNGEON_PC34 &&
              command_receipt.runtime_plan.set_bonus_dungeon &&
              command_receipt.runtime_plan.bonus_dungeon &&
              command_receipt.runtime_plan.begin_door_opening,
          "startup entrance command receipt owns runtime handoff plan");

    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_apply_entrance_command_from_facts_with_receipts_pc34(
              0,
              0,
              0,
              1,
              csb_v1_startup_entrance_wait_stage_pc34(),
              0,
              0,
              0,
              0,
              0,
              0,
              0,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &command_receipt,
              &command_state_receipt) &&
              command_receipt.handled &&
              command_receipt.requires_runtime_plan &&
              command_receipt.runtime_plan.kind ==
                  CSB_V1_STARTUP_RUNTIME_PLAN_ENTER_BONUS_DUNGEON_PC34 &&
              command_receipt.runtime_plan.bonus_dungeon &&
              command_state_receipt.entrance_active,
          "startup entrance command facts helper owns runtime handoff receipt");
    host_facts.credits_active = 0;
    host_facts.credits_remaining_ticks = 0;
    check(csb_v1_startup_apply_entrance_command_from_host_facts_with_receipts_pc34(
              &host_facts,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &command_receipt,
              &command_state_receipt) &&
              command_receipt.handled &&
              command_receipt.requires_runtime_plan &&
              command_receipt.runtime_plan.kind ==
                  CSB_V1_STARTUP_RUNTIME_PLAN_ENTER_BONUS_DUNGEON_PC34,
          "startup entrance command host facts helper owns runtime handoff receipt");
    check(csb_v1_startup_input_result_for_entrance_apply_pc34(
              CSB_V1_STARTUP_ENTRANCE_APPLY_REDRAW_PC34) ==
              CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              csb_v1_startup_input_result_for_entrance_apply_pc34(
                  CSB_V1_STARTUP_ENTRANCE_APPLY_RETURN_TO_LAUNCHER_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_RETURN_TO_LAUNCHER_PC34 &&
              csb_v1_startup_input_result_for_entrance_apply_pc34(
                  CSB_V1_STARTUP_ENTRANCE_APPLY_IGNORED_PC34) ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_IGNORE_PC34,
          "startup entrance apply result maps to input result in CSB module");
    memset(&init_state_receipt, 0xff, sizeof(init_state_receipt));
    check(csb_v1_startup_init_state_receipt_pc34(
              0,
              &init_state_receipt) &&
              init_state_receipt.command_state.title_active &&
              init_state_receipt.command_state.entrance_active &&
              init_state_receipt.entrance_frame == 0 &&
              init_state_receipt.entrance_last_command == 0 &&
              init_state_receipt.entrance_bonus_requested == 0,
          "startup init state receipt owns neutral M11 entrance fields");
    check(csb_v1_startup_init_state_receipt_pc34(
              1,
              &init_state_receipt) &&
              !init_state_receipt.command_state.title_active &&
              init_state_receipt.command_state.entrance_dismissed &&
              init_state_receipt.entrance_frame == 0 &&
              init_state_receipt.entrance_last_command == 0 &&
              init_state_receipt.entrance_bonus_requested == 0,
          "startup init state receipt owns direct-resume neutral fields");

    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
              &command_plan),
          "startup command plan resets to ignored command");
    check(csb_v1_startup_entrance_input_outcome_pc34(
              &command_plan,
              0,
              0,
              &outcome) &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_IGNORE_PC34 &&
              outcome.status == NULL,
          "startup input outcome ignores ignored command plans");

    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
              &command_plan) &&
              csb_v1_startup_entrance_input_outcome_pc34(
                  &command_plan,
                  0,
                  0,
                  &outcome) &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(outcome.status_scope, "BOOT") == 0 &&
              strcmp(outcome.status, "CSB RESUME UNAVAILABLE") == 0,
          "startup input outcome reports unavailable resume status");
    check(csb_v1_startup_entrance_input_outcome_pc34(
              &command_plan,
              1,
              0,
              &outcome) &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(outcome.status, "CSB RESUME FAILED") == 0,
          "startup input outcome reports failed resume status");
    check(csb_v1_startup_entrance_input_outcome_pc34(
              &command_plan,
              1,
              1,
              &outcome) &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(outcome.status, "CSB DOORS") == 0,
          "startup input outcome reports loaded resume status");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              csb_v1_startup_apply_runtime_plan_pc34(
                  &command_state,
                  &runtime_plan,
                  0,
                  0,
                  &outcome) &&
              command_state.opening_active &&
              command_state.pending_command ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34 &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(outcome.status, "CSB DOORS") == 0,
          "startup runtime apply begins normal dungeon door opening");
    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    csb_v1_startup_runtime_apply_receipt_init_pc34(&runtime_receipt);
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              csb_v1_startup_apply_runtime_plan_with_receipt_pc34(
                  &command_state,
                  &runtime_plan,
                  0,
                  0,
                  &outcome,
                  &runtime_receipt) &&
              runtime_receipt.result ==
                  CSB_V1_STARTUP_RUNTIME_APPLY_REDRAW_PC34 &&
              runtime_receipt.clear_import_preview &&
              runtime_receipt.bonus_requested_changed &&
              runtime_receipt.bonus_requested == 0 &&
              command_state.opening_active,
          "startup runtime receipt owns normal dungeon redraw state");
    check(csb_v1_startup_host_receipt_from_runtime_apply_pc34(
              &runtime_receipt,
              &outcome,
              &host_receipt) &&
              host_receipt.input_result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              host_receipt.clear_import_preview &&
              host_receipt.bonus_requested_changed &&
              host_receipt.bonus_requested == 0 &&
              strcmp(host_receipt.status, "CSB DOORS") == 0,
          "startup runtime host receipt owns M11 redraw/status state");

    memset(&command_state_receipt, 0, sizeof(command_state_receipt));
    check(csb_v1_startup_apply_runtime_plan_from_facts_with_receipts_pc34(
              0,
              0,
              0,
              1,
              csb_v1_startup_entrance_wait_stage_pc34(),
              0,
              0,
              0,
              0,
              0,
              0,
              0,
              &runtime_plan,
              0,
              0,
              &outcome,
              &runtime_receipt,
              &command_state_receipt) &&
              runtime_receipt.result ==
                  CSB_V1_STARTUP_RUNTIME_APPLY_REDRAW_PC34 &&
              runtime_receipt.clear_import_preview &&
              command_state_receipt.opening_active &&
              command_state_receipt.pending_command ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
          "startup runtime facts helper owns normal dungeon receipt");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_BONUS_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              csb_v1_startup_apply_runtime_plan_with_receipt_pc34(
                  &command_state,
                  &runtime_plan,
                  0,
                  0,
                  &outcome,
                  &runtime_receipt) &&
              runtime_receipt.result ==
                  CSB_V1_STARTUP_RUNTIME_APPLY_REDRAW_PC34 &&
              runtime_receipt.bonus_requested_changed &&
              runtime_receipt.bonus_requested == 1,
          "startup runtime receipt owns bonus dungeon redraw state");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              csb_v1_startup_apply_runtime_plan_pc34(
                  &command_state,
                  &runtime_plan,
                  1,
                  0,
                  &outcome) &&
              !command_state.opening_active &&
              strcmp(outcome.status, "CSB RESUME FAILED") == 0,
          "startup runtime apply keeps door shut on failed resume");
    check(csb_v1_startup_apply_runtime_plan_pc34(
              &command_state,
              &runtime_plan,
              1,
              1,
              &outcome) &&
              command_state.opening_active &&
              command_state.pending_command ==
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34 &&
              strcmp(outcome.status, "CSB DOORS") == 0,
          "startup runtime apply begins door after loaded resume");
    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34,
              &command_plan) &&
              csb_v1_startup_runtime_plan_for_entrance_plan_pc34(
                  &command_plan,
                  &runtime_plan) &&
              csb_v1_startup_apply_runtime_plan_with_receipt_pc34(
                  &command_state,
                  &runtime_plan,
                  1,
                  1,
                  &outcome,
                  &runtime_receipt) &&
              runtime_receipt.result ==
                  CSB_V1_STARTUP_RUNTIME_APPLY_REDRAW_PC34 &&
              runtime_receipt.clear_import_preview &&
              !runtime_receipt.bonus_requested_changed &&
              command_state.opening_active,
          "startup runtime receipt owns resume redraw state");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34,
              &command_plan) &&
              csb_v1_startup_entrance_input_outcome_pc34(
                  &command_plan,
                  0,
                  0,
                  &outcome) &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_RETURN_TO_LAUNCHER_PC34 &&
              strcmp(outcome.status_scope, "RETURN") == 0 &&
              strcmp(outcome.status, "BACK TO LAUNCHER") == 0,
          "startup input outcome reports quit-to-launcher result");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.credits_active = 1;
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_apply_pure_entrance_plan_pc34(
                  &command_state,
                  &command_plan,
                  &outcome) ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_REDRAW_PC34 &&
              !command_state.credits_active &&
              outcome.result ==
                  CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 &&
              strcmp(outcome.status, "CSB ENTRANCE") == 0,
          "startup pure command apply dismisses credits");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_DRAW_CREDITS_PC34,
              &command_plan) &&
              csb_v1_startup_apply_pure_entrance_plan_pc34(
                  &command_state,
                  &command_plan,
                  &outcome) ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_REDRAW_PC34 &&
              command_state.credits_active &&
              command_state.credits_remaining_ticks ==
                  csb_v1_startup_entrance_credits_ticks_pc34() &&
              strcmp(outcome.status, "CSB CREDITS") == 0,
          "startup pure command apply begins credits");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_QUIT_PC34,
              &command_plan) &&
              csb_v1_startup_apply_pure_entrance_plan_pc34(
                  &command_state,
                  &command_plan,
                  &outcome) ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_RETURN_TO_LAUNCHER_PC34 &&
              !command_state.entrance_active &&
              command_state.entrance_dismissed &&
              strcmp(outcome.status, "BACK TO LAUNCHER") == 0,
          "startup pure command apply quits to launcher");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.entrance_source_step =
        csb_v1_startup_entrance_wait_stage_pc34();
    check(csb_v1_startup_plan_for_entrance_command_pc34(
              &command_state,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              &command_plan) &&
              csb_v1_startup_apply_pure_entrance_plan_pc34(
                  &command_state,
                  &command_plan,
                  &outcome) ==
                  CSB_V1_STARTUP_ENTRANCE_APPLY_NOT_HANDLED_PC34,
          "startup pure command apply leaves runtime dungeon entry to M11");

    command_state.title_active = 1;
    command_state.title_frame = 7;
    command_state.title_source_step = 2;
    command_state.entrance_active = 1;
    command_state.entrance_source_step = 4;
    command_state.credits_active = 1;
    command_state.credits_remaining_ticks = 1;
    command_state.opening_active = 1;
    command_state.opening_delay_ticks = 1;
    command_state.opening_step = 1;
    command_state.pending_command = 200;
    check(csb_v1_startup_quit_to_launcher_pc34(&command_state) &&
              !command_state.title_active &&
              command_state.title_frame == 0 &&
              command_state.title_source_step == 0 &&
              !command_state.entrance_active &&
              command_state.entrance_dismissed &&
              command_state.entrance_source_step == 0 &&
              !command_state.credits_active &&
              !command_state.opening_active &&
              command_state.pending_command == 0,
          "startup command state quits to launcher");

    memset(&command_state, 0, sizeof(command_state));
    command_state.entrance_active = 1;
    command_state.title_active = 1;
    command_state.title_frame = 7;
    command_state.title_source_step = 2;
    check(csb_v1_startup_receipt_phase_pc34(
              &command_state, 44, phase, sizeof(phase),
              &startup_active, &startup_frame) &&
              strcmp(phase, "csb-title-2") == 0 &&
              startup_active == 1 &&
              startup_frame == 7,
          "startup receipt phase reports title source step");
    check(csb_v1_startup_receipt_phase_from_facts_pc34(
              1,
              7,
              2,
              1,
              CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34,
              0,
              0,
              0,
              0,
              0,
              0,
              0,
              44,
              phase,
              sizeof(phase),
              &startup_active,
              &startup_frame) &&
              strcmp(phase, "csb-title-2") == 0 &&
              startup_active == 1 &&
              startup_frame == 7,
          "startup receipt phase facts helper owns title phase");
    memset(animation, 0, sizeof(animation));
    animation_active = -1;
    title_frame = -1;
    title_frame_max = -1;
    title_ready = -1;
    check(csb_v1_startup_receipt_presentation_from_facts_pc34(
              1,
              7,
              2,
              1,
              CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34,
              0,
              0,
              0,
              0,
              0,
              0,
              0,
              44,
              phase,
              (int)sizeof(phase),
              &startup_active,
              &startup_frame,
              animation,
              (int)sizeof(animation),
              &animation_active,
              &title_frame,
              &title_frame_max,
              &title_ready) &&
              strcmp(animation, "csb-title") == 0 &&
              animation_active == 1 &&
              title_frame == 7 &&
              title_frame_max == csb_v1_startup_title_total_ticks_pc34() &&
              title_ready == 0,
          "startup presentation facts helper owns title animation receipt");
    {
        CSB_V1_StartupHostFacts_PC34 facts;
        memset(&facts, 0, sizeof(facts));
        check(csb_v1_startup_host_facts_from_runtime_state_pc34(
                  &facts,
                  1,
                  7,
                  2,
                  1,
                  CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34,
                  0,
                  0,
                  0,
                  0,
                  0,
                  0,
                  CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
                  3,
                  1,
                  2,
                  4,
                  1,
                  "UTILITY",
                  1,
                  "/tmp/csb-save.dat",
                  (const void *)0x1234) &&
                  facts.title_active == 1 &&
                  facts.title_frame == 7 &&
                  facts.entrance_source_step ==
                      CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34 &&
                  facts.pending_command ==
                      CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34 &&
                  facts.entrance_frame == 3 &&
                  facts.utility_overlay_active == 1 &&
                  facts.utility_selected_action_index == 2 &&
                  facts.utility_imported_champion_count == 4 &&
                  facts.utility_preview_active == 1 &&
                  facts.utility_prompt &&
                  strcmp(facts.utility_prompt, "UTILITY") == 0 &&
                  facts.door_step_count > 0 &&
                  facts.resume_available == 1 &&
                  facts.resume_path &&
                  strcmp(facts.resume_path, "/tmp/csb-save.dat") == 0 &&
                  facts.boot_profile == (const void *)0x1234,
              "startup host facts wrapper owns M11 runtime-state copy contract");
        {
            CSB_V1_StartupHostFacts_PC34 menu_facts = facts;
            menu_facts.title_active = 0;
            menu_facts.entrance_source_step =
                csb_v1_startup_entrance_wait_stage_pc34();
            menu_facts.credits_active = 0;
            menu_facts.opening_active = 0;
            menu_facts.utility_overlay_active = 0;
            menu_facts.boot_profile = NULL;
            memset(&presentation_receipt, 0x7f,
                   sizeof(presentation_receipt));
            check(csb_v1_startup_presentation_receipt_from_host_facts_pc34(
                      &menu_facts,
                      &presentation_receipt) &&
                      presentation_receipt.valid &&
                      presentation_receipt.render_plan.surface ==
                          CSB_V1_STARTUP_RENDER_ENTRANCE_CLOSED_PC34 &&
                      presentation_receipt.render_plan.menu_option_count == 4 &&
                      presentation_receipt.render_plan.menu_options[1].command_id ==
                          CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34 &&
                      presentation_receipt.render_plan.menu_options[1].enabled &&
                      strcmp(presentation_receipt.render_plan.menu_options[1].label,
                             "RESUME") == 0,
                  "startup presentation receipt host facts enable resume menu option");
            memset(&presentation_receipt, 0x7f,
                   sizeof(presentation_receipt));
            check(csb_v1_startup_presentation_receipt_from_host_facts_pc34(
                      &menu_facts,
                      &presentation_receipt) &&
                      presentation_receipt.valid &&
                      strcmp(presentation_receipt.phase,
                             "csb-entrance-4") == 0 &&
                      strcmp(presentation_receipt.animation,
                             "csb-entrance") == 0 &&
                      !presentation_receipt.animation_active &&
                      presentation_receipt.title_ready &&
                      presentation_receipt.accepts_input &&
                      presentation_receipt.waiting_for_input &&
                      presentation_receipt.menu_option_count == 4 &&
                      presentation_receipt.render_command_count == 4 &&
                      presentation_receipt.render_plan.surface ==
                          CSB_V1_STARTUP_RENDER_ENTRANCE_CLOSED_PC34 &&
                      presentation_receipt.render_plan.menu_options[1]
                          .enabled,
                  "startup presentation receipt owns entrance render/menu/input contract");
            memset(&presentation_receipt, 0x7f,
                   sizeof(presentation_receipt));
            check(!csb_v1_startup_presentation_receipt_from_host_facts_pc34(
                      NULL,
                      &presentation_receipt) &&
                      !presentation_receipt.valid &&
                      presentation_receipt.title_ready &&
                      presentation_receipt.title_frame ==
                          csb_v1_startup_title_total_ticks_pc34(),
                  "startup presentation receipt rejects NULL facts cleanly");
        }
        memset(animation, 0, sizeof(animation));
        animation_active = -1;
        title_frame = -1;
        title_frame_max = -1;
        title_ready = -1;
        check(csb_v1_startup_receipt_presentation_from_host_facts_pc34(
                  &facts,
                  phase,
                  (int)sizeof(phase),
                  &startup_active,
                  &startup_frame,
                  animation,
                  (int)sizeof(animation),
                  &animation_active,
                  &title_frame,
                  &title_frame_max,
                  &title_ready) &&
                  strcmp(animation, "csb-title") == 0 &&
                  animation_active == 1 &&
                  title_frame == 7 &&
                  title_frame_max ==
                      csb_v1_startup_title_total_ticks_pc34() &&
                  title_ready == 0,
              "startup presentation host facts helper owns title animation receipt");
    }

    command_state.title_active = 0;
    command_state.opening_active = 1;
    command_state.opening_step = 5;
    check(csb_v1_startup_receipt_phase_pc34(
              &command_state, 44, phase, sizeof(phase),
              &startup_active, &startup_frame) &&
              strcmp(phase, "csb-entrance-opening-5") == 0 &&
              startup_active == 1 &&
              startup_frame == 44,
          "startup receipt phase reports door opening");
    check(csb_v1_startup_receipt_phase_from_facts_pc34(
              0,
              0,
              0,
              1,
              CSB_V1_STARTUP_STAGE_ENTRANCE_PRE_OPEN_DELAY_PC34,
              0,
              0,
              0,
              1,
              0,
              5,
              CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34,
              44,
              phase,
              sizeof(phase),
              &startup_active,
              &startup_frame) &&
              strcmp(phase, "csb-entrance-opening-5") == 0 &&
              startup_active == 1 &&
              startup_frame == 44,
          "startup receipt phase facts helper owns opening phase");

    command_state.opening_active = 0;
    command_state.credits_active = 1;
    check(csb_v1_startup_receipt_phase_pc34(
              &command_state, 44, phase, sizeof(phase),
              &startup_active, &startup_frame) &&
              strcmp(phase, "csb-credits") == 0 &&
              startup_active == 1,
          "startup receipt phase reports credits");

    command_state.credits_active = 0;
    command_state.entrance_source_step = 4;
    check(csb_v1_startup_receipt_phase_pc34(
              &command_state, 44, phase, sizeof(phase),
              &startup_active, &startup_frame) &&
              strcmp(phase, "csb-entrance-4") == 0 &&
              startup_active == 1,
          "startup receipt phase reports entrance source step");

    command_state.entrance_active = 0;
    check(csb_v1_startup_receipt_phase_pc34(
              &command_state, 44, phase, sizeof(phase),
              &startup_active, &startup_frame) &&
              strcmp(phase, "csb-runtime") == 0 &&
              startup_active == 0,
          "startup receipt phase reports runtime");

    check(strstr(csb_v1_startup_entrance_pointer_source_evidence_pc34(),
                 "ENTRANCE.C") != NULL,
          "source evidence cites ENTRANCE.C");

    {
        static CSB_V1_BootProfile profile;
        memset(&profile, 0, sizeof(profile));
        memset(&host_facts, 0, sizeof(host_facts));
        host_facts.entrance_active = 1;
        host_facts.entrance_source_step = CSB_V1_STARTUP_STAGE_ENTRANCE_WAIT_PC34;
        host_facts.boot_profile = &profile;
        host_facts.opening_active = 1;
        host_facts.opening_step = 2;
        for (int japanese = 0; japanese < 2; ++japanese) {
            profile.runtime.variant_id = japanese ? CSB_V1_VARIANT_FMTOWNS_JA :
                                                   CSB_V1_VARIANT_FMTOWNS_EN;
            check(csb_v1_startup_presentation_receipt_from_host_facts_pc34(
                      &host_facts, &presentation_receipt) &&
                  presentation_receipt.render_plan.opening_left_source_x == 8 &&
                  presentation_receipt.render_plan.opening_right_source_x == 0 &&
                  presentation_receipt.render_plan.opening_composite_left_source_x == 8 &&
                  presentation_receipt.render_plan.opening_composite_right_source_x == 0,
                  "F31 doors use the native source offsets");
        }
    }
    {
        /* Synthetic C696 records reproduce the F31E/J source anchors.
         * COMMAND.C F0673 uses inclusive zone edges. */
        unsigned char layout[8 + 434 * 8] = {0};
        put_f31_word(layout, 0xfc0d);
        put_f31_word(layout + 2, 1);
        put_f31_word(layout + 4, 1);
        put_f31_word(layout + 6, 434);
        put_f31_record(layout, 1, 9, 0, 320, 200);
        put_f31_record(layout, 2, 1, 1, 0, 0);
        put_f31_record(layout, 406, 9, 2, 55, 16);
        put_f31_record(layout, 407, 1, 406, 244, 42);
        put_f31_record(layout, 408, 9, 2, 55, 18);
        put_f31_record(layout, 409, 1, 408, 244, 74);
        put_f31_record(layout, 410, 9, 2, 46, 14);
        put_f31_record(layout, 411, 4, 410, 248, 199);
        put_f31_record(layout, 433, 9, 2, 50, 17);
        put_f31_record(layout, 434, 1, 433, 243, 107);
        const struct { int x, y, mask, command; } cases[] = {
            {244, 42, 2, 200}, {298, 57, 2, 200}, {244, 42, 16, 201},
            {244, 74, 2, 202}, {298, 91, 2, 202},
            {243, 107, 2, 216}, {292, 123, 2, 216},
            {248, 186, 2, 203}, {293, 199, 2, 203},
            {244, 41, 2, 0}, {299, 42, 2, 0}, {244, 92, 2, 0},
            {243, 124, 2, 0}, {244, 42, 0, 0}
        };
        for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            command = -1;
            int hit = csb_v1_startup_entrance_command_for_fmtowns_pointer_pc34(
                layout, sizeof(layout), 0, cases[i].x, cases[i].y,
                (unsigned)cases[i].mask, &command);
            check(command == cases[i].command && hit == (cases[i].command != 0),
                  "F31J source entrance bounds and masks");
        }
        put_f31_record(layout, 406, 9, 2, 55, 14);
        put_f31_record(layout, 407, 1, 406, 244, 45);
        put_f31_record(layout, 409, 1, 408, 244, 76);
        put_f31_record(layout, 433, 9, 2, 50, 15);
        put_f31_record(layout, 434, 1, 433, 243, 110);
        check(csb_v1_startup_entrance_command_for_fmtowns_pointer_pc34(
                  layout, sizeof(layout), 0, 298, 58, 2, &command) && command == 200,
              "F31E source entrance bounds");
        check(!csb_v1_startup_entrance_command_for_fmtowns_pointer_pc34(
                  layout, sizeof(layout) - 1, 0, 244, 45, 2, &command) && !command,
              "Truncated C696 is rejected");
        check(csb_v1_startup_entrance_command_for_fmtowns_pointer_pc34(
                  layout, sizeof(layout), 1, 244, 45, 2, &command) && !command,
              "Credits owns input before entrance hit testing");
    }
    printf("# passed=%d failed=%d\n", g_passed, g_failed);
    return g_failed ? 1 : 0;
}
