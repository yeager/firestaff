#include "dm1_v1_action_list_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        ++failures; \
    } \
} while (0)

static DM1_V1_ActionListBuildInputPc34 input_for(
    const DM1_V1_ActionSetPc34 *actionSet,
    const unsigned short *skills)
{
    DM1_V1_ActionListBuildInputPc34 input;
    memset(&input, 0, sizeof(input));
    input.actionSet = actionSet;
    input.actionSkillLevels = skills;
    input.actionSkillLevelCount = 44;
    input.actionObjectChargeCount = 1;
    input.actionObjectChargeCountKnown = 1;
    return input;
}

static void test_compacts_only_source_eligible_actions(void)
{
    DM1_V1_ActionSetPc34 actionSet = {{2, 17, 32}, {3, 0x0084}};
    DM1_V1_ActionListPc34 list = {{99, 99, 99}, {99, 99, 99}};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    unsigned short skills[44] = {0};
    DM1_V1_ActionListBuildInputPc34 input;

    skills[17] = 3;
    skills[32] = 4;
    input = input_for(&actionSet, skills);
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.valid && receipt.actionCount == 3);
    CHECK(list.actionIndices[0] == 2 && list.minimumSkillLevel[0] == 1);
    CHECK(list.actionIndices[1] == 17 && list.minimumSkillLevel[1] == 3);
    CHECK(list.actionIndices[2] == 32 && list.minimumSkillLevel[2] == 4);
}

static void test_charge_and_skill_gates_compact_without_fallback(void)
{
    DM1_V1_ActionSetPc34 actionSet = {{2, 17, 32}, {0x0083, 4}};
    DM1_V1_ActionListPc34 list = {{99, 99, 99}, {99, 77, 88}};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    unsigned short skills[44] = {0};
    DM1_V1_ActionListBuildInputPc34 input;

    skills[17] = 3;
    skills[32] = 3;
    input = input_for(&actionSet, skills);
    input.actionObjectChargeCount = 0;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 1);
    CHECK(list.actionIndices[0] == 2);
    CHECK(list.actionIndices[1] == DM1_V1_ACTION_NONE_PC34);
    CHECK(list.actionIndices[2] == DM1_V1_ACTION_NONE_PC34);
    CHECK(list.minimumSkillLevel[1] == 77 && list.minimumSkillLevel[2] == 88);
}

static void test_incomplete_runtime_receipt_rejects_without_mutation(void)
{
    DM1_V1_ActionSetPc34 actionSet = {{2, 17, DM1_V1_ACTION_NONE_PC34}, {3, 0}};
    DM1_V1_ActionListPc34 list = {{9, 8, 7}, {6, 5, 4}};
    DM1_V1_ActionListPc34 original = list;
    unsigned short skills[17] = {0};
    DM1_V1_ActionListBuildInputPc34 input = input_for(&actionSet, skills);

    input.actionSkillLevelCount = 17;
    CHECK(!dm1_v1_action_list_set_f0383_pc34(&list, &input, NULL));
    CHECK(memcmp(&list, &original, sizeof(list)) == 0);
}

static void test_unknown_charge_receipt_rejects_without_mutation(void)
{
    DM1_V1_ActionSetPc34 actionSet = {{2, 17, DM1_V1_ACTION_NONE_PC34}, {0x0083, 0}};
    DM1_V1_ActionListPc34 list = {{9, 8, 7}, {6, 5, 4}};
    DM1_V1_ActionListPc34 original = list;
    unsigned short skills[44] = {0};
    DM1_V1_ActionListBuildInputPc34 input = input_for(&actionSet, skills);

    skills[17] = 3;
    input.actionObjectChargeCountKnown = 0;
    CHECK(!dm1_v1_action_list_set_f0383_pc34(&list, &input, NULL));
    CHECK(memcmp(&list, &original, sizeof(list)) == 0);
}

/* MENU.C:120/635-671: source Wand set28. A charged SPELLSHIELD still
 * needs skill2; HEAL skill3 has no charge gate and moves into the vacant
 * row1 when optional source row1 is rejected. */
static void test_source_wand_optional_rows_compact_and_combine_gates(void)
{
    const DM1_V1_ActionSetPc34 set = {{37, 33, 36}, {0x0082, 3}};
    unsigned short skills[44] = {0};
    DM1_V1_ActionListPc34 list = {{99,99,99}, {99,99,99}};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    DM1_V1_ActionListBuildInputPc34 input = input_for(&set, skills);
    skills[33] = 1;
    skills[36] = 3;
    input.actionObjectChargeCount = 15;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 2);
    CHECK(list.actionIndices[0] == 37 && list.minimumSkillLevel[0] == 1);
    CHECK(list.actionIndices[1] == 36 && list.minimumSkillLevel[1] == 3);
    CHECK(list.actionIndices[2] == 255);
    skills[33] = 2;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 3 && list.actionIndices[1] == 33 &&
          list.minimumSkillLevel[1] == 2 && list.actionIndices[2] == 36 &&
          list.minimumSkillLevel[2] == 3);
    input.actionObjectChargeCount = 0;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 2 && list.actionIndices[1] == 36 &&
          list.minimumSkillLevel[1] == 3 && list.actionIndices[2] == 255);
}

/* Source C560 byte owners verified independently in original EN1256 and
 * DE1356 records: G0496 at108; G0489 at672/772. Padding and name-pool
 * lengths are not PC's packed six-byte ACTION_SET layout. */
static void test_native_c560_owner_offsets_padding_and_bounds(void)
{
    const size_t lengths[2] = {1256,1356};
    const unsigned char katana[8] = {28,17,25,0xe7,1,5,4,0xa9};
    const unsigned char wand[8] = {37,33,36,0xd3,0x82,3,15,0xb7};
    for (int layout=0;layout<2;++layout) {
        unsigned char bytes[1356], skills[44], preservedSkills[44];
        size_t sets = layout ? 772 : 672;
        DM1_V1_ActionSetPc34 set = {{99,98,97},{96,95}}, preserved;
        memset(bytes,0x5a,sizeof(bytes));
        for (int i=0;i<44;++i) {
            memset(bytes+sets+i*8,0,8);
            memset(bytes+sets+i*8,255,3);
            bytes[108+i]=(unsigned char)(i%20);
        }
        bytes[108+8]=(unsigned char)(layout ? 7 : 14);
        memcpy(bytes+sets+15*8,katana,8);
        memcpy(bytes+sets+28*8,wand,8);
        CHECK(dm1_v1_action_list_read_atari_c560_pc34(bytes,lengths[layout],15,&set,skills));
        CHECK(set.actionIndices[0]==28 && set.actionIndices[1]==17 &&
              set.actionIndices[2]==25 && set.actionProperties[0]==1 && set.actionProperties[1]==5);
        CHECK(skills[8]==(layout ? 7 : 14) && skills[43]==3);
        CHECK(dm1_v1_action_list_read_atari_c560_pc34(bytes,lengths[layout],28,&set,skills));
        CHECK(set.actionIndices[0]==37 && set.actionIndices[1]==33 &&
              set.actionIndices[2]==36 && set.actionProperties[0]==0x82 && set.actionProperties[1]==3);
        preserved=set;memcpy(preservedSkills,skills,sizeof(skills));
        CHECK(!dm1_v1_action_list_read_atari_c560_pc34(bytes,lengths[layout]-1,28,&set,skills));
        CHECK(memcmp(&set,&preserved,sizeof(set))==0 && memcmp(skills,preservedSkills,44)==0);
        CHECK(!dm1_v1_action_list_read_atari_c560_pc34(bytes,lengths[layout],44,&set,skills));
        bytes[sets+43*8+2]=44;
        CHECK(!dm1_v1_action_list_read_atari_c560_pc34(bytes,lengths[layout],28,&set,skills));
        CHECK(memcmp(&set,&preserved,sizeof(set))==0 && memcmp(skills,preservedSkills,44)==0);
        bytes[sets+43*8+2]=255;bytes[108+43]=20;
        CHECK(!dm1_v1_action_list_read_atari_c560_pc34(bytes,lengths[layout],28,&set,skills));
        CHECK(memcmp(&set,&preserved,sizeof(set))==0 && memcmp(skills,preservedSkills,44)==0);
    }
}

static void test_native_c560_menu_boxes_are_source_owned_and_bounded(void)
{
    const size_t lengths[2]={1256,1356};
    for(int layout=0;layout<2;layout++)for(int rows=1;rows<=3;rows++) {
        unsigned char bytes[1356]={0};
        int offset=16+rows*8, source[4]={224,319,77,85+rows*12};
        int box[4]={91,92,93,94}, unchanged[4];
        for(int i=0;i<4;i++) {
            bytes[offset+i*2]=(unsigned char)(source[i]>>8);
            bytes[offset+i*2+1]=(unsigned char)source[i];
        }
        CHECK(dm1_v1_action_list_read_atari_c560_menu_box_pc34(bytes,lengths[layout],rows,box));
        CHECK(box[0]==224 && box[1]==77 && box[2]==96 && box[3]==9+rows*12);
        memcpy(unchanged,box,sizeof(box));
        CHECK(!dm1_v1_action_list_read_atari_c560_menu_box_pc34(bytes,lengths[layout]-1,rows,box));
        CHECK(!dm1_v1_action_list_read_atari_c560_menu_box_pc34(bytes,lengths[layout],0,box));
        CHECK(!dm1_v1_action_list_read_atari_c560_menu_box_pc34(bytes,lengths[layout],4,box));
        bytes[offset+1]=233; /* A PC left edge is not this native owner. */
        CHECK(!dm1_v1_action_list_read_atari_c560_menu_box_pc34(bytes,lengths[layout],rows,box));
        CHECK(memcmp(box,unchanged,sizeof(box))==0);
        bytes[offset]=224;bytes[offset+1]=0; /* Reject reversed word bytes. */
        CHECK(!dm1_v1_action_list_read_atari_c560_menu_box_pc34(bytes,lengths[layout],rows,box));
        CHECK(memcmp(box,unchanged,sizeof(box))==0);
    }
}

int main(void)
{
    test_native_c560_menu_boxes_are_source_owned_and_bounded();
    test_native_c560_owner_offsets_padding_and_bounds();
    test_source_wand_optional_rows_compact_and_combine_gates();
    test_compacts_only_source_eligible_actions();
    test_charge_and_skill_gates_compact_without_fallback();
    test_incomplete_runtime_receipt_rejects_without_mutation();
    test_unknown_charge_receipt_rejects_without_mutation();
    printf("dm1 F0383 action list: %s\n", failures ? "FAIL" : "PASS");
    return failures != 0;
}
