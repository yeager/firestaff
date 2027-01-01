/* Messages printed by the CSB program itself: why a spell failed (MENU.C
 * F0410), a flipped coin (F0407 C005) and a champion who joins (REVIVE.C
 * F0282:847-893). They must reach the message area of every edition. */
#include "csb_v1_runtime_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static CSB_V1_RuntimeProfile p;
static int failures;

static void setup(CSB_V1_VariantId variant)
{
    memset(&p, 0, sizeof(p));
    p.variant_id = variant;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 2;
    memcpy(p.party_state.Champions[0].Name, "HISSSSA", 7);
    memcpy(p.party_state.Champions[1].Name, "LEYLA", 5);
    p.game_time = 100;
}

static void expect(int printed, const char *text, int color, const char *label)
{
    const CSB_V1_RuntimeTextMessageReceipt *r = &p.csbwin_text_message_receipt;
    int ok = text ? printed && r->valid && !strcmp(r->text, text) &&
                        r->source_color == color && p.csb_party_text_rows_receipt.valid
                  : !printed && !r->valid;
    printf("%s %s\n", ok ? "PASS" : "FAIL", label);
    if (!ok) { printf("  got %d \"%s\"\n", printed, r->text); ++failures; }
}

int main(void)
{
    static const CSB_V1_VariantId english[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_FMTOWNS_EN };
    unsigned int i;
    for (i = 0; i < sizeof(english) / sizeof(english[0]); ++i) {
        CSB_V1_VariantId v = english[i];
        printf("edition %d\n", (int)v);
#define SAY(call, text, color, label) do { int ok_; setup(v); ok_ = (call); expect(ok_, text, color, label); } while (0)
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 1, 10, 0),
            "LEYLA NEEDS AN EMPTY FLASK IN HAND FOR POTION.", 4, "flask");
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 11, 0),
            "HISSSSA NEEDS A MAGIC MAP IN ACTION HAND FOR THIS SPELL.", 4, "magic map");
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 1, 0),
            "HISSSSA MUMBLES A MEANINGLESS SPELL.", 4, "meaningless");
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 0, 3),
            "HISSSSA NEEDS MORE PRACTICE WITH THIS WIZARD SPELL.", 4, "wizard practice");
        /* Skills 4..19 belong to base skill (skill - 4) / 4. */
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 0, 13),
            "HISSSSA NEEDS MORE PRACTICE WITH THIS PRIEST SPELL.", 4, "priest practice");
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 12, 0),
            NULL, 0, "no text for a reason the source lacks");
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 2, 1, 0),
            NULL, 0, "no text for a champion who is not there");
        SAY(csb_v1_runtime_publish_coin_message_pc34(&p, 1),
            "IT COMES UP HEADS.", 4, "heads");
        SAY(csb_v1_runtime_publish_coin_message_pc34(&p, 0),
            "IT COMES UP TAILS.", 4, "tails");
        SAY(csb_v1_runtime_publish_recruit_message_pc34(&p, 0, 0),
            "HISSSSA RESURRECTED.", 7, "resurrected");
        SAY(csb_v1_runtime_publish_recruit_message_pc34(&p, 1, 1),
            "LEYLA REINCARNATED.", 11, "reincarnated");
    }
    /* The multilingual Amiga program takes prefix and suffix from C700. */
    {
        CSB_V1_VariantId v = CSB_V1_VARIANT_AMIGA31_MULTI;
        static const char table[] = "\0BEFORE \0 AFTER";
        SAY(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 1, 0),
            NULL, 0, "multilingual without its text table");
        setup(v);
        memcpy(p.language_text_bytes, table, sizeof(table));
        p.language_text_count = 80;
        p.language_text_offsets[55] = 1;
        p.language_text_offsets[56] = 9;
        p.language_text_offsets[69] = 1;
        expect(csb_v1_runtime_publish_spell_failure_f0410_pc34(&p, 0, 1, 0),
               "BEFORE HISSSSA AFTER", 4, "multilingual meaningless");
        expect(csb_v1_runtime_publish_coin_message_pc34(&p, 1),
               "BEFORE ", 4, "multilingual heads");
    }
    {
        CSB_V1_VariantId v = CSB_V1_VARIANT_FMTOWNS_JA;
        SAY(csb_v1_runtime_publish_coin_message_pc34(&p, 1),
            "\x95\x5c", 4, "Japanese heads");
    }
    /* CLIKCHAM.C F0368 paints both names again: a damage number there goes. */
    setup(CSB_V1_VARIANT_ST21_EN);
    p.leader_index = 0;
    p.party_state.ChampionCount = 3;
    for (i = 0; i < 3; ++i) {
        p.party_state.Champions[i].CurrentHealth = 50;
        p.champion_display_damage[i] = 9;
    }
    (void)csb_v1_runtime_set_leader(&p, 1);
    if (p.champion_display_damage[0] || p.champion_display_damage[1] ||
        p.champion_display_damage[2] != 9) {
        printf("FAIL a new leader's name covers the damage number\n");
        ++failures;
    } else printf("PASS a new leader's name covers the damage number\n");
    printf("%d failed\n", failures);
    return failures != 0;
}
