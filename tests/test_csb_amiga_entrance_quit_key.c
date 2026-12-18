#include "m11_csb_amiga_credits_input.h"
#include "m11_csb_amiga_credits_fade.h"
#include <stdio.h>
#include <string.h>
int main(void) {
    static M11_GameViewState view;
    static CSB_V1_BootProfile profile;
    M12_MenuInput input = M12_MENU_INPUT_NONE;
    int failures = 0;
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"FAIL line %d\n",__LINE__); ++failures; } } while (0)
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = &profile;
    view.csbState.startup_entrance_active = 1;
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    CHECK(m11_csb_amiga_entrance_quit_keydown(&view,1,1,0,&input));
    CHECK(input == M12_MENU_INPUT_CSB_AMIGA_ENTRANCE_QUIT);
    CHECK(m11_csb_amiga_entrance_quit_keydown(&view,1,1,1,&input) && input == M12_MENU_INPUT_NONE);
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,1,0,0,&input));
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,0,1,0,&input));
    view.csbState.startup_entrance_credits_active = 1;
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,1,1,0,&input));
    view.csbState.startup_entrance_credits_active = 0;
    view.csbState.startup_entrance_opening_active = 1;
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,1,1,0,&input));
    view.csbState.startup_entrance_opening_active = 0;
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,1,1,0,&input));
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,1,1,0,&input));
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    view.csbState.startup_entrance_active = 0;
    CHECK(!m11_csb_amiga_entrance_quit_keydown(&view,1,1,0,&input));
    {
        int phase = M11_CSB_ST_FADE_OUT, credits = 0, remaining = 0;
        unsigned step = 0;
        CHECK(m11_csb_amiga_credits_fade_rgb4(0xf80, phase, 0) == 0xf80);
        CHECK(m11_csb_amiga_credits_fade_rgb4(0xf80, phase, 1) == 0xe70);
        CHECK(m11_csb_amiga_credits_fade_rgb4(0xf80, phase, 15) == 0);
        CHECK(m11_csb_amiga_credits_fade_rgb4(0xf80, M11_CSB_ST_FADE_IN, 1) == 0x110);
        CHECK(m11_csb_amiga_credits_fade_rgb4(0xf80, M11_CSB_ST_FADE_IN, 15) == 0xf80);
        for (int i = 0; i < 14; ++i)
            m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        CHECK(phase == M11_CSB_ST_FADE_OUT && step == 14 && !credits);
        m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        CHECK(phase == M11_CSB_ST_FADE_IN && credits && remaining == 0);
        for (int i = 0; i < 15; ++i)
            m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        CHECK(phase == M11_CSB_ST_FADE_NONE && credits && remaining == 1800);
        for (int i = 0; i < 1800; ++i)
            m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        CHECK(phase == M11_CSB_ST_FADE_OUT && credits && remaining == 0);
        for (int i = 0; i < 15; ++i)
            m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        CHECK(phase == M11_CSB_ST_FADE_IN && !credits && step == 0);
        for (int i = 0; i < 15; ++i)
            m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        CHECK(phase == M11_CSB_ST_FADE_NONE && !credits && remaining == 0);
    }
    printf("A35M entrance quit: %s\n", failures ? "FAIL" : "PASS");
    return failures != 0;
}
