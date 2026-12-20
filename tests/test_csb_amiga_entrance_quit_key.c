#include "m11_csb_amiga_credits_input.h"
#include "m11_csb_amiga_credits_fade.h"
#include "m11_csb_amiga_entrance_timing.h"
#include <stdio.h>
#include <string.h>

/* VDEOAMIG.C G3248 and PALETTE.C F1127. Each bit records the
 * source VBlank on which a component advances toward the target. */
static int check_amiga_credit_palette_steps(void)
{
    static const unsigned masks[16] = {
        0x0000, 0x0080, 0x0410, 0x1084, 0x4442, 0x4891, 0x4949, 0x4aa9,
        0x5555, 0x55d5, 0x6db5, 0x5ddd, 0x6f7b, 0x7bef, 0x7f7f, 0x7fff
    };
    int failures = 0;
    for (unsigned value = 0; value < 16; ++value) {
        unsigned delta = 0;
        for (unsigned step = 0; step <= 15; ++step) {
            uint16_t color = (uint16_t)(value * 0x111u);
            uint16_t in = (uint16_t)(delta * 0x111u);
            uint16_t out = (uint16_t)((value - delta) * 0x111u);
            if (m11_csb_amiga_credits_fade_rgb4(color, M11_CSB_ST_FADE_IN, step) != in ||
                m11_csb_amiga_credits_fade_rgb4(color, M11_CSB_ST_FADE_OUT, step) != out)
                ++failures;
            if (step < 15) delta += (masks[value] >> step) & 1u;
        }
        if (delta != value) ++failures;
    }
    return failures;
}

int main(void) {
    static M11_GameViewState view;
    static CSB_V1_BootProfile profile;
    M12_MenuInput input = M12_MENU_INPUT_NONE;
    int failures = 0;
    failures += check_amiga_credit_palette_steps();
    /* F0439 starts at black and reaches G0020 over 15 PAL VBlanks.
     * This transition must not toggle the credits page or start its wait. */
    {
        int phase = M11_CSB_ST_FADE_NONE, credits = 0, remaining = 0;
        unsigned step = 9u;
        m11_csb_amiga_entrance_begin_fade(&phase, &step);
        if (phase != M11_CSB_ST_FADE_IN || step != 0u ||
            m11_csb_amiga_credits_fade_rgb4(0xca8, phase, step) != 0u)
            ++failures;
        for (int i = 0; i < 15; ++i)
            m11_csb_amiga_credits_fade_tick(&phase, &step, &credits, &remaining);
        if (phase != M11_CSB_ST_FADE_NONE || step != 0u || credits ||
            remaining || m11_csb_amiga_credits_fade_rgb4(0xca8, phase, step) != 0xca8)
            ++failures;
    }
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"FAIL line %d\n",__LINE__); ++failures; } } while (0)
    /* ENTRANCE.C F0438 resets the rattle deadline to current VBL + 40.
     * Each of the 64 A31/A35 composites occupies two source VBlanks. */
    for (int step = 1; step <= 64; ++step) {
        CHECK(m11_csb_amiga_entrance_rattle_due(step, 0) ==
              ((step - 1) % 20 == 0));
        CHECK(!m11_csb_amiga_entrance_rattle_due(step, 20));
    }
    {
        int step = 0, debt = 20, cues = 0;
        static const int cue_ticks[] = {20, 60, 100, 140};
        static const int cue_steps[] = {1, 21, 41, 61};
        for (int tick = 1; tick <= 150 && step < 64; ++tick) {
            if (m11_csb_amiga_entrance_tick(&step, &debt)) {
                CHECK(cues < 4);
                if (cues < 4) {
                    CHECK(tick == cue_ticks[cues]);
                    CHECK(step == cue_steps[cues]);
                }
                ++cues;
            }
        }
        CHECK(cues == 4 && step == 64);
    }
    /* A35 F0710 waits for the last C03 sample. A31 compiles F0710
     * empty and does not use this wait. The original C673 has 2269 PCM
     * bytes, source period 112, and a PAL audio clock of 3546895 Hz. */
    CHECK(m11_csb_amiga_entrance_sound_wait_vbl(2269u, 112u, 3546895u) == 15);
    CHECK(m11_csb_amiga_entrance_sound_wait_vbl(130u, 112u, 3546895u) == 0);
    CHECK(m11_csb_amiga_entrance_sound_wait_vbl(0u, 112u, 3546895u) == 0);
    CHECK(m11_csb_amiga_entrance_sound_wait_vbl(2269u, 0u, 3546895u) == 0);
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = &profile;
    /* F0441 shows after the entrance fade, retains the pointer during
     * the switch delay, then hides it for F0438. F0442 hides it for
     * credits and both fades. Verify each supported native edition. */
    {
        static const int variants[] = {
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
        };
        view.csbState.startup_title_active = 0;
        view.csbState.startup_entrance_active = 1;
        for (unsigned i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
            profile.variant_id = variants[i];
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_IN;
            CHECK(m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_NONE;
            CHECK(!m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbState.startup_entrance_opening_active = 1;
            view.csbState.startup_entrance_opening_step = 0;
            CHECK(!m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbState.startup_entrance_opening_step = 1;
            CHECK(m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbState.startup_entrance_opening_active = 0;
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_OUT;
            CHECK(m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbState.startup_entrance_credits_active = 1;
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_IN;
            CHECK(m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_NONE;
            CHECK(m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbState.startup_entrance_credits_active = 0;
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_IN;
            CHECK(m11_csb_amiga_entrance_pointer_hidden(&view));
            view.csbEntranceCreditsFadePhase = M11_CSB_ST_FADE_NONE;
        }
        profile.variant_id = CSB_V1_VARIANT_ST21_EN;
        view.csbState.startup_entrance_credits_active = 1;
        CHECK(!m11_csb_amiga_entrance_pointer_hidden(&view));
        view.csbState.startup_entrance_credits_active = 0;
        view.csbState.startup_entrance_active = 0;
        view.csbState.startup_entrance_opening_step = 0;
    }
    /* USIO2.C only reports left and right mouse buttons. */
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    view.csbState.startup_title_active = 1;
    CHECK(m11_csb_amiga_startup_ignores_middle(&view));
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    CHECK(m11_csb_amiga_startup_ignores_middle(&view));
    view.csbState.startup_title_active = 0;
    view.csbState.startup_entrance_active = 1;
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    CHECK(m11_csb_amiga_startup_ignores_middle(&view));
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    CHECK(m11_csb_amiga_startup_ignores_middle(&view));
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    CHECK(!m11_csb_amiga_startup_ignores_middle(&view));
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    view.csbState.startup_entrance_active = 0;
    CHECK(!m11_csb_amiga_startup_ignores_middle(&view));
    CHECK(!m11_csb_amiga_startup_ignores_middle(NULL));
    view.csbState.startup_entrance_active = 1;
    for (int language = 0; language < 2; ++language) {
        profile.variant_id = language ? CSB_V1_VARIANT_FMTOWNS_JA :
                                        CSB_V1_VARIANT_FMTOWNS_EN;
        CHECK(!m11_csb_fmtowns_entrance_unbound_return(&view,1,0,0));
        CHECK(m11_csb_fmtowns_entrance_unbound_return(&view,1,0,1));
        CHECK(m11_csb_fmtowns_entrance_unbound_return(&view,0,1,0));
        CHECK(!m11_csb_fmtowns_entrance_unbound_return(&view,0,0,1));
        view.csbState.startup_entrance_credits_active = 1;
        CHECK(!m11_csb_fmtowns_entrance_unbound_return(&view,1,0,1));
        CHECK(!m11_csb_fmtowns_entrance_unbound_return(&view,0,1,0));
        view.csbState.startup_entrance_credits_active = 0;
    }
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    CHECK(!m11_csb_fmtowns_entrance_unbound_return(&view,1,0,1));
    CHECK(m11_csb_entrance_quit_keydown(&view,1,1,0,&input));
    CHECK(input == M12_MENU_INPUT_CSB_NATIVE_ENTRANCE_QUIT);
    CHECK(m11_csb_entrance_quit_keydown(&view,1,1,1,&input) && input == M12_MENU_INPUT_NONE);
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,0,0,&input));
    CHECK(!m11_csb_entrance_quit_keydown(&view,0,1,0,&input));
    view.csbState.startup_entrance_credits_active = 1;
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,1,0,&input));
    view.csbState.startup_entrance_credits_active = 0;
    view.csbState.startup_entrance_opening_active = 1;
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,1,0,&input));
    view.csbState.startup_entrance_opening_active = 0;
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,1,0,&input));
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,1,0,&input));
    /* COMMAND.C:575 binds F31E and F31J Ctrl+Q to C216. */
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    CHECK(m11_csb_entrance_quit_keydown(&view,1,1,0,&input) &&
          input == M12_MENU_INPUT_CSB_NATIVE_ENTRANCE_QUIT);
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
    CHECK(m11_csb_entrance_quit_keydown(&view,1,1,0,&input) &&
          input == M12_MENU_INPUT_CSB_NATIVE_ENTRANCE_QUIT);
    CHECK(m11_csb_entrance_quit_keydown(&view,1,1,1,&input) &&
          input == M12_MENU_INPUT_NONE);
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,0,0,&input));
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    view.csbState.startup_entrance_active = 0;
    CHECK(!m11_csb_entrance_quit_keydown(&view,1,1,0,&input));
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
