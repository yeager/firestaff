#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

/* US bank $6B: direct $40AF far target and its first nested call. */
/* US bank $6D, $D70C. The two bytes at $D72F are patched by
 * the first TII with the live $208A/$208B coordinate. */
static const uint8_t us_actor_46bd_upload[]={
    0x73,0x8a,0x20,0x2f,0xd7,0x02,0x00,0x86,0x8c,0x62,0x46,0x8c,
    0x6a,0x46,0x8c,0x6a,0x18,0x69,0x00,0x78,0x03,0x00,0x8d,0x02,
    0x00,0xa5,0x8c,0x69,0x6f,0x8d,0x03,0x00,0x03,0x02,0xe3
};
static const uint8_t us_actor_46bd_finish[]={0x02,0x00,0x80,0x00,0x58,0x60};
static const uint8_t us_actor_40fe_position[]={
    0xee,0x22,0x29,0x4a,0x6a,0x69,0x02,0x85,0x8a,0xa2,0x00,0xa9,
    0x0e,0x20,0xed,0x44,0xa9,0xf5,0x18,0x65,0x8a,0x85,0x8a,0xa9,
    0x6a,0x69,0x00,0x85,0x8b,0x20,0xe3,0x45,0x0c,0xb7,0xce,0x22,
    0x29,0x60,
};
static const uint8_t us_actor_40fe_upload[]={
    0x9c,0x24,0x29,0xc9,0xff,0xf0,0x29,0x48,0x20,0x2c,0x45,0x68,
    0xc9,0xfd,0xd0,0x04,0xa9,0x01,0x80,0x05,0xc9,0xfe,0xd0,0x06,
    0x62,0x20,0xa0,0x46,0x80,0x0f,0xee,0x24,0x29,0x48,0xa2,0x00,
    0x20,0xd5,0x5d,0x68,0xa2,0x01,0x20,0xd5,0x5d,0xee,0x27,0x29,
    0x60,
};
static const uint8_t us_actor_40fe_wait[]={
    0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28,0x60,
};
static const uint8_t us_actor_40fe[]={
    0x20,0xe3,0x45,0xcc,0x71,0xae,0x08,0x29,0xbd,0x04,0x29,0xc9,
    0x00,0xd0,0x12,0xe8,0xe0,0x04,0x90,0x02,0xa2,0x00,0xec,0x09,
    0x29,0xf0,0x05,0x8e,0x08,0x29,0x80,0xe0,0x60,
};
static const uint8_t us_actor_40fe_child[]={
    0xad,0x28,0x29,0xf0,0x1a,0xad,0x7b,0x2e,0xc9,0x1c,0xb0,0x0e,
    0xad,0xbb,0x2e,0x29,0x01,0xf0,0x07,0xad,0x3b,0x2e,0xc9,0x18,
    0xb0,0x05,0x20,0xe3,0x45,0x29,0xb3,0xad,
};
static const uint8_t us_actor_40fe_tail[]={
    0xad,0x23,0x29,0xf0,0x3e,0xad,0x0d,0x29,0x48,0xee,0x25,0x29,
    0xad,0x28,0x29,0xd0,0x23,0xa9,0x03,0x20,0xed,0x44,0xac,0x0d,
    0x29,0xb9,0x02,0x78,0xf0,0x04,0xa9,0xfe,0x80,0x0a,0xa9,0xfd,
    0xac,0xf8,0x2d,0xd0,0x03,0xad,0xf7,0x2d,0x20,0xe3,0x45,0x1b,
    0x1d,0xee,0x27,0x29,0x9c,0x25,0x29,0x9c,0x22,0x29,0x68,0xcd,
    0x0d,0x29,0xd0,0x03,0x9c,0x23,0x29,0x60,
};
static const uint8_t us_loop_actor[]={
    0xa5,0xda,0xd0,0x01,0x60,0x20,0x0f,0xcf,0xad,0xfb,0x2d,0x0d,0xfa,0x2d,
    0xf0,0x10,0xad,0x1d,0x2e,0xf0,0x03,0x4c,0xee,0xcd,0xad,0xfa,0x2d,0xf0,0x01,0x60,
    0x80,0x2f};
static const uint8_t us_actor_list[]={
    0x82,0xec,0xf4,0x2d,0xf0,0x21,0x8a,0x1a,0xcd,0x1d,0x2e,0xf0,
    0x1a,0xbd,0x60,0x29,0xf0,0x15,0xbd,0x5c,0x29,0xdd,0x44,0x29,
    0xf0,0x0d,0x9d,0x44,0x29,0xa9,0x04,0x20,0xa5,0x5b,0x20,0xe3,
    0x45,0x52,0x1d,0x9e,0x60,0x29,0xe8,0xe4,0xda,0x90,0xd2,0xad,
    0x1f,0x2e,0xf0,0x2f,0xad,0x1d,0x2e,0xd0,0x1a,0xad,0x29,0x2e,
    0xf0,0x0d,
};
static const uint8_t us_loop_actor_init[]={
    0xa5,0xda,0xf0,0x13,0xad,0x20,0x2e,0xf0,0x0e,0xad,0x1d,0x2e,0xd0,0x09,
    0x82,0x20,0x85,0xcc,0xe8,0xe4,0xda,0x90,0xf8,0x9c,0x20,0x2e,0x60};
/* $40C2 selects a separate actor gate with the same initial zero test. */
static const uint8_t us_loop_visibility_gate[]={0xa5,0xda,0xd0,0x01,0x60,0x82,0x8a,0x1a,0xcd,0x8f,0x2d,0xb0,0x2e,0xa5,0x40,0xdd,0x93,0x2d,0xd0,0x24,0xa5,0x41,0xdd,0xab,0x2d,0xd0,0x1d,0xa5,0x3e,0xdd,0xc3,0x2d,0xd0,0x16,0xde,0xdb,0x2d,0x10,0x11,0x9e,0xdb,0x2d,0xe0,0x00,0xf0,0x0a,0xda,0x62,0x20,0xe3,0x45,0xf8,0xd0,0xfa,0x80,0xce,0xe8,0x80,0xcb};
/* $40D7 scans four upload slots. The empty path never calls the uploader. */
static const uint8_t us_upload_scan[]={
    0x43,0x20,0x48,0xa9,0x08,0x20,0x01,0x45,0xa9,
    0x0b,0x85,0x07,0x82,0xbd,0x31,0x29,0xf0,0x21,0x3a,0x9d,0x31,0x29,0xd0,0x1b
};
static const uint8_t us_upload_scan_tail[]={0xe8,0xe0,0x04,0xd0,0xd5,0x68,0x53,0x20,0x60};
static const uint8_t us_upload_active[]={
    0xda,0xbd,0x9b,0xdb,0x8d,0x86,0xdb,0x8d,0x8e,0xdb,0x20,0xa3,0xb9,
    0x00,0x00,0x00,0xa0,0x06,0x20,0xa3,0xb9,0x00,0xa0,0x00,0xa0,0x06,0xfa
};
static const uint8_t us_upload_offsets[]={0x00,0x06,0x0c,0x12};
static const uint8_t us_upload_bitmap[]={0x73,0xa7,0x20,0x09,0x2f,0x15,0x00,0x20,0x83,0x59};
static const uint8_t us_upload_trampoline[]={
    0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,0xa6,0x01,0xa4,0x02,
    0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,0xa0,0x01,0xb1,0x01,0xaa,0xc8,
    0xb1,0x01,0xa8,0x6c,0x03,0x20
};
/* The upload's two inline descriptors enter the same rectangle
 * conversion with distinct saved $01/$02 values and the live slot frame. */
static const uint8_t us_upload_body[]={
    0x86,0xb7,0x84,0xbb,0xa0,0x03,0xb1,0x01,0x85,0xba,0xc8,0xb1,0x01,
    0xf0,0x4c,0x85,0xb9,0xc8,0xb1,0x01,0xf0,0x45,0x85,0xb8,0xc8,0x20,0x46,0xb9
};
static const uint8_t us_upload_rect[]={
    0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,0x48,0x48,0x64,0xb3,
    0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60
};
static const uint8_t us_upload_pixel[]={
    0xa5,0xb1,0x05,0xba,0xd0,0x12,0xa5,0xad,0xc9,0x08,0x90,0x0c,0xa5,0xb8,0xc9,0x08,0x90,0x06,0xa5,0xa7,0x87,0xa7,0xd0,0x37,0x78,0x03,0x01,0x73,0xb4,0x20,0x02,0x00,0x02,0x00,0x03,0x02,0xf3,0x02,0x00,0x62,0x20,0x20,0x00,0x58
};
static const uint8_t us_upload_table[]={0xff,0x7f,0x3f,0x1f,0x0f,0x07,0x03,0x01,0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe,0xff};
static const uint8_t us_upload_loop[]={0xa6,0xb1,0xbd,0x14,0xba,0x85,0xa9,0x49,0xff,0x85,0xa8,0xa5,0xb1,0x18,0x65,0xad,0x3a,0xc9,0x08,0xb0,0x0c,0xaa,0xbd,0x1c,0xba,0x25,0xa9,0x85,0xa9,0x49,0xff,0x85,0xa8,0x44,0x15,0x78,0x03,0x00,0x73,0xb4,0x20,0x02,0x00,0x02,0x00,0x03,0x02,0xe3,0x62,0x20,0x02,0x00,0x20,0x00,0x58,0x60};
static const uint8_t us_upload_mask[]={0xa5,0xba,0x0a,0xaa,0xa5,0xb8,0x18,0x65,0xba,0xc9,0x09,0x90,0x02,0xa9,0x08,0x38,0xe5,0xba,0xa8,0xb5,0x62,0x25,0xa8,0x0f,0xb7,0x02,0x05,0xa9,0x95,0x62,0xb5,0x63,0x25,0xa8,0x1f,0xb7,0x02,0x05,0xa9,0x95,0x63,0xb5,0x72,0x25,0xa8,0x2f,0xb7,0x02,0x05,0xa9,0x95,0x72,0xb5,0x73,0x25,0xa8,0x3f,0xb7,0x02,0x05,0xa9,0x95,0x73,0xe8,0xe8,0x88,0xd0,0xcf,0x60};
static const uint8_t us_upload_post[]={0xa5,0xad,0x18,0x65,0xb1,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,0x85,0xad,0x64,0xb1,0x20,0x3a,0xb9,0x80,0xe9,0xa5,0xb8,0x18,0x65,0xba,0x38,0xe9,0x08,0x90,0x0b,0xf0,0x09,0x85,0xb8,0x64,0xba,0x20,0x2c,0xb9,0x80,0xc3};
static const uint8_t us_upload_empty[]={0x73,0x09,0x2f,0xa7,0x20,0x15,0x00,0xa9,0x06,0x4c,0xa5,0x59};
static const uint8_t us_upload_restore[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
static const uint8_t us_upload_mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
/* $40A2 enters a separate banked inline-copy caller. The $4540
 * helper patches its TDD destination and length in resident CD RAM. */
static const uint8_t us_inline_caller[]={0x20,0x40,0x45,0x02,0x64,0xbb};
static const uint8_t us_inline_helper[]={
    0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,0x85,0xd4,0x68,0x69,0x00,0x85,0xd5,0xa9,0x45,0x48,0xa9,0x7d,0x48,0xa5,0xd5,0x48,0xa5,0xd4,0x48,0xc2,0xb1,0xd4,0x8d,0x77,0x45,0x38,0x65,0xd6,0x85,0xd6,0xa8,0xe9,0x01,0x8d,0x75,0x45,0xad,0x77,0x45,0x99,0xff,0x22,0xc3,0xbb,0x20,0x00,0x23,0x00,0x00,0xa4,0xd9,0xa5,0xd8,0x60
};
static const uint8_t us_inline_body[]={0x64,0xbb,0xa6,0xda,0xad,0xfa,0x2d,0xf0,0x01,0xca,0xca,0x30,0x10,0x86,0xba,0x20,0x62,0x5b,0x44,0x14,0xa9,0x00,0x20,0x64,0x5b,0x44,0x0d,0x80,0xed,0xa5,0xbb,0xf0,0x06,0x20,0xcd,0xc1,0x20,0x0d,0xdc,0x60};
static const uint8_t us_inline_restore[]={0x85,0xd8,0x84,0xd9,0xa4,0xd6,0xb9,0xff,0x22,0x8d,0x9e,0x45,0x98,0x38,0xe9,0x02,0x8d,0x9a,0x45,0xa5,0xd6,0x18,0xed,0x9e,0x45,0x85,0xd6,0xc3,0x00,0x23,0xbb,0x20,0x00,0x00,0xa4,0xd9,0xa5,0xd8,0x60};
static const uint8_t us_inline_slot[]={0xa9,0x01,0xda,0x20,0x8f,0x5b,0xb9,0x0c,0x2c,0x85,0x36,0xb9,0x84,0x2c,0x85,0x37,0xa5,0x36,0xc9,0xff,0xd0,0x06,0xa5,0x37,0xc9,0xff,0xf0,0x0d,0x20,0xe6,0x5b,0x48,0x20,0xf1,0x53,0x20,0x36,0x54,0x68,0x80,0x02,0xa9,0xff,0xfa,0x60,0x0a,0x0a,0x85,0x8a,0x8a,0x18,0x65,0x8a,0xa8,0x60,0x8a};
static const uint8_t us_inline_query[]={0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0f,0x20,0xf1,0x53,0xc9,0xff,0xf0,0x08,0x20,0x36,0x54,0xa0,0x00,0xb1,0x14,0x60,0xa9,0xff};
static const uint8_t us_inline_range[]={0xc8,0x84,0x8b,0xc5,0x8a,0x90,0x07,0xc5,0x8b,0xb0,0x03,0xa9,0x01,0x60,0xa9,0x00,0x60,0xa0,0x00,0x84,0x8a,0xc8,0xc8,0xc8,0x80,0xe6,0xa0,0x04,0x80,0xf5};
static const uint8_t us_pair_wrap[]={0x20,0xc8,0x5b,0xc9,0xff,0xd0,0x01,0x60,0x85,0x8a,0xa5,0x8a,0xc9,0x00,0xd0,0x08,0x18,0x65,0x3f,0x85,0x8a,0x4c,0x72,0x5c,0xc9,0x04,0xd0,0x1f,0x20};
static const uint8_t us_pair_tail[]={0xa5,0x8a,0x60};
static const uint8_t us_pair_decode[]={0x20,0x11,0x51,0xaa,0xe0,0x07,0xd0,0x03,0xa9,0x00,0x60,0xe0,0x09,0xd0,0x07,0x20,0x5e,0x52,0x18,0x69,0x01,0x60,0xe0,0x0a,0xd0,0x07,0x20,0x67,0x52,0x18,0x69,0x7f,0x60,0xe0,0x05,0xd0,0x07,0x20,0x67,0x52,0x18,0x69,0x17,0x60,0xe0,0x06,0xd0,0x07,0x20,0x67,0x52,0x18,0x69,0x45,0x60,0xe0,0x08,0xd0,0x07,0x20,0x6f,0x52,0x18,0x69,0x02,0x60,0xa9,0xff,0x60};
static const uint8_t us_pair_project[]={0xaa,0xa9,0x0d,0x20,0xed,0x44,0xbd,0x13,0x7a,0x85,0x14,0x64,0x15,0x0a,0x26,0x15,0x0a,0x26,0x15,0x18,0x65,0x14,0x85,0x14,0x62,0x65,0x15,0x85,0x15,0xa9,0xc7,0x18,0x65,0x14,0x85,0x14,0xa9,0x7a,0x65,0x15,0x85,0x15,0x60};
static const uint8_t us_pair_leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
static const uint8_t us_pair_mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
static const uint8_t us_inline_row[]={0x20,0xc8,0x5b,0x20,0xe2,0x58,0xf0,0x0b,0x20,0xa6,0x52,0xf0,0x06,0x3a,0x20,0xb0,0x52,0xe6,0xbb,0xa6,0xba,0x60};
#define TAG UINT32_C(0x4d494e31)
/* $D5C7 scene-main far target. Inline $06 is consumed by $453A/$4540. */
static const uint8_t present_target_jp[]={
    0x20,0x3a,0x45,0x06,0x64,0xbb,0xa6,0xbb,0xe4,0xda,0x90,0x03,
    0x4c,0x9f,0xd6,0xbd,0xd3,0x29,0x85,0xba,0x1d,0x73,0x29,0x9d,
    0x73,0x29,0x62,0x9d,0xd3,0x29,0xbd,0xcb,0x29,0x85,0xb8,0xbd,
    0xcf,0x29,0x85,0xb9,0x05,0xb8,0xf0,0x2b,0x62,0x9d,0xcb,0x29,
    0x9d,0xcf,0x29,0xbd,0x77,0x29,0x85,0xb6,0xbd,0x7b,0x29,0x85,
    0xb7,0x05,0xb6,0xf0,0x16,0xa5,0xb6,0x38,0xe5,0xb8,0x85,0xb6,
    0xa5,0xb7,0xe5,0xb9,0x85,0xb7,0x90,0x04,0x05,0xb6,0xd0,0x06,
    0x20,0x20,0xd4,0x4c,0x9a,0xd6
};
/* The $D621 branch writes the two position bytes and invokes the
 * $5BA3/$5BA5 bit setter before the mapper call at $D63B. */
static const uint8_t present_position_jp[]={
    0xa5,0xb6,0x9d,0x77,0x29,0xa5,0xb7,0x9d,0x7b,0x29,0xa9,0x02,
    0x20,0xa3,0x5b,0xa5,0xba,0xf0,0x05,0xa9,0x20,0x20,0xa3,0x5b,
    0xa2,0x6c,0x20,0xe3,0x5d,0xa6,0xbb,0xa5,0xb8,0x20,0xdd,0x45,0x4a,0x21
};
/* Bank 9  is the nested presentation target. The two
 *  calls consume inline records, so their continuations are owned
 * by the dispatcher. */
static const uint8_t nested_present_jp[]={
    0x20,0x3a,0x45,0x02,0x86,0xbb,0xa0,0x15,0xc9,0x0a,0x90,0x08,
    0xa0,0x12,0xc9,0x64,0x90,0x02,0xa0,0x0f,0x84,0xba,0x8a,0x18,
    0x69,0x03,0x85,0x07,0xa5,0xbb,0x1a,0xc5,0xdb,0xd0,0x0b,
    0x20,0xdf,0xc1,0x9f,0x7b,0x07,0x82,0xa0,0x0c,0x80,0x0d,
    0x20,0xdf,0xc1,0xf7,0x7e,0x00,0x82,0xc6,0xba,0xc6,0xba,
    0xa0,0x01,0xa6,0xba,0x60
};
static void nested_present_code(uint8_t *p,bool jp)
{
    memcpy(p,nested_present_jp,sizeof nested_present_jp);
    if (!jp) { p[1]=0x40; p[49]=0x63; p[50]=0x7f; p[51]=0x03; }
}
/* $D647 saves the selected position, then formats it through the
 * $D0EA display routine and calls the inline glyph renderer. */
static const uint8_t nested_display_jp[]={
    0x8e,0x68,0xd6,0x8c,0x69,0xd6,0xa5,0xb8,0x85,0x8a,0x64,0x8b,
    0x20,0xdd,0x45,0xea,0x90,0x8a,0x18,0x69,0xf3,0x8d,0x6a,0xd6,
    0x62,0x69,0x27,0x8d,0x6b,0xd6,0x20,0x3a,0x5e
};
static void nested_display_code(uint8_t *p,bool jp)
{
    memcpy(p,nested_display_jp,sizeof nested_display_jp);
    if (!jp) { p[13]=0xe3; p[31]=0x60; }
}
static void present_position_code(uint8_t *p,bool jp)
{
    memcpy(p,present_position_jp,sizeof present_position_jp);
    if (!jp) {
        p[3]=0x78; p[8]=0x7c; p[13]=p[22]=0xa5; p[27]=0xe5; p[34]=0xe3;
    }
}
static void present_target_code(uint8_t *p,bool jp)
{
    memcpy(p,present_target_jp,sizeof present_target_jp);
    if (!jp) {
        p[1]=0x40; p[16]=0xd4; p[21]=p[24]=0x74; p[28]=0xd4;
        p[31]=p[46]=0xcc; p[36]=p[49]=0xd0; p[52]=0x78; p[57]=0x7c;
    }
}

static void visibility_pointer_code(uint8_t out[42],bool jp)
{
    static const uint8_t bytes[42]={
        0x64,0x8a,0x98,0x0a,0x26,0x8a,0x48,0x18,0x69,0xff,0x85,0xbc,
        0xa9,0x60,0x65,0x8a,0x85,0xbd,0x68,0x0a,0x26,0x8a,0x0a,0x26,
        0x8a,0x18,0x65,0xbc,0x85,0xbc,0xa5,0xbd,0x65,0x8a,0x85,0xbd,
        0xa9,0x0e,0x20,0xed,0x44,0x60};
    memcpy(out,bytes,sizeof bytes);
    if (jp) out[39]=0xe7;
}
static void visibility_post_code(uint8_t out[13],bool jp)
{
    const uint8_t bytes[]={0xa8,0x20,jp?0x91:0x93,0x5d,
        0xa0,0x09,0xb1,0xbc,0x29,0x0c,0x4a,0x4a,0x60};
    memcpy(out,bytes,sizeof bytes);
}
static bool code(const uint8_t *t,size_t n,const char *md5,size_t base,
    unsigned bank,unsigned pc,uint8_t *out,size_t len)
{
    return scene_media_copy_user(t,n,md5,base+(bank-0x68u)*8192u+(pc&8191u),out,len);
}
bool theron_v1_native_main_init_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1NativeMainInitSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(t,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    TheronV1NativeMainInitSource s={.wrapper_pc=jp?0x45dd:0x45e3,
        .palette_pc=jp?0x4f6e:0x4f73,.mapper_pc=jp?0x44e7:0x44ed,.upload_pc=jp?0xdbfc:0xddae,
        .writer_pc=jp?0xdb91:0xdd43,.draw_pc=0xd57f,.route_pc=jp?0x50fb:0x5100,
        .route_inner_pc=jp?0x50c7:0x50cc,.sprite_pc=0xcd73};
    size_t base=jp?0x81800u:0x82000u;
    if(us) {
        uint8_t actual[sizeof us_loop_actor];
        if(!code(t,n,md5,base,0x6b,0xce8b,actual,sizeof actual) ||
           memcmp(actual,us_loop_actor,sizeof actual)) return false;
        uint8_t init_actual[sizeof us_loop_actor_init];
        if(!code(t,n,md5,base,0x6b,0xcf0f,init_actual,sizeof init_actual) ||
           memcmp(init_actual,us_loop_actor_init,sizeof init_actual)) return false;
        uint8_t gate[sizeof us_loop_visibility_gate];
        if(!code(t,n,md5,base,0x6e,0xd8ef,gate,sizeof gate) ||
           memcmp(gate,us_loop_visibility_gate,sizeof gate)) return false;
        uint8_t scan[sizeof us_upload_scan],tail[sizeof us_upload_scan_tail];
        uint8_t active[sizeof us_upload_active], offsets[sizeof us_upload_offsets];
        uint8_t bitmap[sizeof us_upload_bitmap], trampoline[sizeof us_upload_trampoline];
        if(!code(t,n,md5,base,0x6d,0xdb77,active,sizeof active) ||
           !code(t,n,md5,base,0x6d,0xdb9b,offsets,sizeof offsets) ||
           !code(t,n,md5,base,0x70,0xb9a3,bitmap,sizeof bitmap) ||
           !code(t,n,md5,base,0x68,0x5983,trampoline,sizeof trampoline) ||
           memcmp(active,us_upload_active,sizeof active) ||
           memcmp(offsets,us_upload_offsets,sizeof offsets) ||
           memcmp(bitmap,us_upload_bitmap,sizeof bitmap) ||
           memcmp(trampoline,us_upload_trampoline,sizeof trampoline)) return false;
        uint8_t ub[sizeof us_upload_body], ur[sizeof us_upload_rect], table;
        if(!code(t,n,md5,base,0x70,0xb9ad,ub,sizeof ub) ||
           !code(t,n,md5,base,0x70,0xb946,ur,sizeof ur) ||
           !code(t,n,md5,base,0x68,0x48a0,&table,1) || table!=0x28u ||
           memcmp(ub,us_upload_body,sizeof ub) || memcmp(ur,us_upload_rect,sizeof ur))
            return false;
        uint8_t table2[sizeof us_upload_table], loop[sizeof us_upload_loop], mask[sizeof us_upload_mask];
        if(!code(t,n,md5,base,0x70,0xba14,table2,sizeof table2) ||
           !code(t,n,md5,base,0x70,0xba50,loop,sizeof loop) ||
           !code(t,n,md5,base,0x70,0xba88,mask,sizeof mask) ||
           memcmp(table2,us_upload_table,sizeof table2) ||
           memcmp(loop,us_upload_loop,sizeof loop) || memcmp(mask,us_upload_mask,sizeof mask))
            return false;
        uint8_t post[sizeof us_upload_post], empty[sizeof us_upload_empty], ret[sizeof us_upload_restore];
        if(!code(t,n,md5,base,0x70,0xb9de,post,sizeof post) ||
           !code(t,n,md5,base,0x70,0xba08,empty,sizeof empty) ||
           !code(t,n,md5,base,0x68,0x59a5,ret,sizeof ret) ||
           memcmp(post,us_upload_post,sizeof post) || memcmp(empty,us_upload_empty,sizeof empty) ||
           memcmp(ret,us_upload_restore,sizeof ret)) return false;
        uint8_t pixel[sizeof us_upload_pixel];
        if(!code(t,n,md5,base,0x70,0xba24,pixel,sizeof pixel) ||
           memcmp(pixel,us_upload_pixel,sizeof pixel)) return false;
        uint8_t mapper[sizeof us_upload_mapper];
        if(!code(t,n,md5,base,0x6d,0xdb5f,scan,sizeof scan) ||
           !code(t,n,md5,base,0x6d,0xdb92,tail,sizeof tail) ||
           !code(t,n,md5,base,0x68,0x4501,mapper,sizeof mapper) ||
           memcmp(scan,us_upload_scan,sizeof scan) ||
           memcmp(tail,us_upload_scan_tail,sizeof tail) ||
           memcmp(mapper,us_upload_mapper,sizeof mapper)) return false;
        uint8_t caller[sizeof us_inline_caller],helper[sizeof us_inline_helper];
        if(!code(t,n,md5,base,0x6a,0xc29a,caller,sizeof caller) ||
           !code(t,n,md5,base,0x68,0x4540,helper,sizeof helper) ||
           memcmp(caller,us_inline_caller,sizeof caller) ||
           memcmp(helper,us_inline_helper,sizeof helper)) return false;
        uint8_t body[sizeof us_inline_body],restore[sizeof us_inline_restore];
        if(!code(t,n,md5,base,0x6a,0xc29e,body,sizeof body) ||
           !code(t,n,md5,base,0x68,0x457e,restore,sizeof restore) ||
           memcmp(body,us_inline_body,sizeof body) ||
           memcmp(restore,us_inline_restore,sizeof restore)) return false;
        uint8_t slot[sizeof us_inline_slot],query[sizeof us_inline_query];
        uint8_t pw[sizeof us_pair_wrap],pt[sizeof us_pair_tail],pd[sizeof us_pair_decode];
        uint8_t pp[sizeof us_pair_project],pl[sizeof us_pair_leaf],pm[sizeof us_pair_mapper];
        if(!code(t,n,md5,base,0x68,0x5be6,pw,sizeof pw) ||
           !code(t,n,md5,base,0x68,0x5c72,pt,sizeof pt) ||
           !code(t,n,md5,base,0x68,0x53f1,pd,sizeof pd) ||
           !code(t,n,md5,base,0x68,0x5436,pp,sizeof pp) ||
           !code(t,n,md5,base,0x68,0x5111,pl,sizeof pl) ||
           !code(t,n,md5,base,0x68,0x44ed,pm,sizeof pm) ||
           memcmp(pw,us_pair_wrap,sizeof pw) || memcmp(pt,us_pair_tail,sizeof pt) ||
           memcmp(pd,us_pair_decode,sizeof pd) || memcmp(pp,us_pair_project,sizeof pp) ||
           memcmp(pl,us_pair_leaf,sizeof pl) || memcmp(pm,us_pair_mapper,sizeof pm)) return false;
        uint8_t range[sizeof us_inline_range],row[sizeof us_inline_row];
        if(!code(t,n,md5,base,0x68,0x5b62,slot,sizeof slot) ||
           !code(t,n,md5,base,0x68,0x5bc8,query,sizeof query) ||
           !code(t,n,md5,base,0x68,0x58c8,range,sizeof range) ||
           !code(t,n,md5,base,0x6a,0xc2c6,row,sizeof row) ||
           memcmp(slot,us_inline_slot,sizeof slot) || memcmp(query,us_inline_query,sizeof query) ||
           memcmp(range,us_inline_range,sizeof range) || memcmp(row,us_inline_row,sizeof row))
            return false;
    }
    if (!code(t,n,md5,base,0x68,0x418a,s.startup_call,sizeof s.startup_call) ||
        !code(t,n,md5,base,0x6e,0xdd99,s.startup_child,sizeof s.startup_child) ||
        !code(t,n,md5,base,0x68,0x411f,s.main,sizeof s.main) ||
        !code(t,n,md5,base,0x68,s.wrapper_pc,s.wrapper,sizeof s.wrapper) ||
        !code(t,n,md5,base,0x6f,0xd570,s.first,sizeof s.first) ||
        !code(t,n,md5,base,0x68,s.palette_pc,s.palette,sizeof s.palette) ||
        !code(t,n,md5,base,0x68,s.mapper_pc,s.mapper,sizeof s.mapper) ||
        !code(t,n,md5,base,0x6d,s.upload_pc,s.upload,sizeof s.upload) ||
        !code(t,n,md5,base,0x6d,s.writer_pc,s.writer,sizeof s.writer) ||
        !code(t,n,md5,base,0x6f,s.draw_pc,s.draw,sizeof s.draw) ||
        !code(t,n,md5,base,0x68,s.route_pc,s.route,sizeof s.route) ||
        !code(t,n,md5,base,0x68,s.route_inner_pc,s.route_inner,sizeof s.route_inner) ||
        !code(t,n,md5,base,0x6f,s.sprite_pc,s.sprite,sizeof s.sprite) ||
        !code(t,n,md5,base,0x6e,0xc141,s.nested,sizeof s.nested) ||
        !code(t,n,md5,base,0x6e,0xc1df,s.clip_dispatch,sizeof s.clip_dispatch) ||
        !code(t,n,md5,base,0x68,jp?0x51c5:0x51ca,s.index_child,sizeof s.index_child) ||
        !code(t,n,md5,base,0x6e,0xc761,s.visibility,sizeof s.visibility) ||
        !code(t,n,md5,base,0x68,jp?0x5b40:0x5b42,s.find_slot,sizeof s.find_slot) ||
        !code(t,n,md5,base,0x6e,0xc7d4,s.visibility_next,sizeof s.visibility_next) ||
        !code(t,n,md5,base,0x68,jp?0x5136:0x513b,s.sample_prepare,sizeof s.sample_prepare) ||
        !code(t,n,md5,base,0x6e,0xc7a6,s.visibility_scan,sizeof s.visibility_scan) ||
        !code(t,n,md5,base,0x6e,0xc7f4,s.visibility_adj,sizeof s.visibility_adj) ||
        !code(t,n,md5,base,0x6e,0xc7bf,s.visibility_after,sizeof s.visibility_after) ||
        !code(t,n,md5,base,0x6e,0xc804,s.visibility_join,sizeof s.visibility_join) ||
        !code(t,n,md5,base,0x6e,0xc877,s.visibility_post,sizeof s.visibility_post) ||
        !code(t,n,md5,base,0x68,jp?0x532c:0x5331,s.index_prepare,sizeof s.index_prepare) ||
        !code(t,n,md5,base,0x68,jp?0x5334:0x5339,s.index_post,sizeof s.index_post) ||
        !code(t,n,md5,base,0x68,jp?0x5d91:0x5d93,s.visibility_bridge,sizeof s.visibility_bridge)) return false;
    uint8_t target_code[sizeof present_target_jp], target_actual[sizeof present_target_jp];
    present_target_code(target_code,jp);
    if (!code(t,n,md5,base,0x6e,0xd5c7,target_actual,sizeof target_actual) ||
        memcmp(target_code,target_actual,sizeof target_actual)) return false;
    uint8_t position_code[sizeof present_position_jp], position_actual[sizeof present_position_jp];
    present_position_code(position_code,jp);
    const uint8_t bit_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
    uint8_t bit_actual[sizeof bit_code];
    if (!code(t,n,md5,base,0x6e,0xd621,position_actual,sizeof position_actual) ||
        memcmp(position_code,position_actual,sizeof position_actual) ||
        !code(t,n,md5,base,0x68,jp?0x5ba3u:0x5ba5u,bit_actual,sizeof bit_actual) ||
        memcmp(bit_code,bit_actual,sizeof bit_actual)) return false;
    const uint8_t mapper_code[]={0x86,0x09,0x60};
    uint8_t mapper_actual[sizeof mapper_code];
    if (!code(t,n,md5,base,0x68,jp?0x5de3u:0x5de5u,mapper_actual,sizeof mapper_actual) ||
        memcmp(mapper_code,mapper_actual,sizeof mapper_actual)) return false;
    uint8_t display_code[sizeof nested_display_jp], display_actual[sizeof nested_display_jp];
    nested_display_code(display_code,jp);
    if (!code(t,n,md5,base,0x6e,0xd647,display_actual,sizeof display_actual) ||
        memcmp(display_code,display_actual,sizeof display_actual)) return false;
    uint8_t nested_code[sizeof nested_present_jp], nested_actual[sizeof nested_present_jp];
    nested_present_code(nested_code,jp);
    if (!code(t,n,md5,base,0x69,0xc14a,nested_actual,sizeof nested_actual) ||
        memcmp(nested_code,nested_actual,sizeof nested_actual)) return false;
    uint8_t expected[]={0xda,0x20,0,0x45,0x70,0xf5,0xfa,0x86,0x3e,0xa9,0xff,
        0x85,0x29,0x20,0,0,0x20,0,0x45,0,0,0x20,0,0x45,0x7f,0xf5,
        0x20,0,0x45,0xcd,0x41,0x60};
    expected[2]=expected[17]=expected[22]=expected[27]=(uint8_t)s.wrapper_pc;
    expected[14]=(uint8_t)s.palette_pc; expected[15]=0x4f;
    expected[19]=jp?0xfc:0xae; expected[20]=jp?0xbb:0xbd;
    uint8_t startup_child[26]={
        0xa9,0xff,0x8d,0,0x2d,0xa9,0xff,0x8d,0,0x2d,
        0xa9,0xff,0x8d,0,0x2d,0xa9,0xff,0x8d,0,0x2d,
        0xa9,0x01,0x8d,0,0x2d,0x60};
    for (unsigned i=0;i<5;i++) startup_child[3u+5u*i]=(uint8_t)((jp?0xf3u:0xf4u)+i);
    if (memcmp(s.startup_call,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x99,0xdd},5) ||
        memcmp(s.startup_child,startup_child,sizeof startup_child)) return false;
    static const uint8_t first[]={0x82,0xa5,0x61,0xf0,0x09,0xda,0x8a,0x20,
        0x53,0xce,0xfa,0xe8,0x80,0xf3,0x60};
    if (s.visibility_adj[11]!=0x20 || s.visibility_adj[12]!=(jp?0xdd:0xe3) ||
        s.visibility_adj[13]!=0x45 || s.visibility_adj[14]!=0x2b ||
        memcmp(s.visibility,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x16,0x86,0xba,0x64,0xbb},8) ||
        s.visibility[0x2e]!=0x20 || s.visibility_next[0]!=0xff ||
        s.sample_prepare[0]!=0x44 || s.sample_prepare[11]!=0x60 || s.find_slot[0]!=0xda || s.find_slot[31]!=0x60 ||
        s.nested[0]!=0x20 || s.nested[1]!=(jp?0x3a:0x40) ||
        s.nested[2]!=0x45 || memcmp(s.nested+3,(const uint8_t[]){0x18,0x73,0x36,0x20,0xba,0x20,0x02,0x00,0x44,0x1d},10) ||
        s.nested[0x2a]!=0x86 || s.nested[0x35]!=0x64 ||
        memcmp(s.index_child,(const uint8_t[]){0x48,0xda,0x20,jp?0x42:0x47,
            0x51,0xfa,0x7a,0xb1,0x3a,0x60},sizeof s.index_child) ||
        memcmp(s.clip_dispatch,(const uint8_t[]){0xa5,0x29,0x85,0xb0,0x85,0xaf,
          0xa5,0xaf,0xc5,0x3e,0xd0,0x05,0xff,0xb6,0x02,0xe6,0xaa,0xa5,0xba,
          0xc9,0xff,0xd0,0x04,0xa5,0xbb,0xc9,0xff,0xd0,0x1c,0x73,0xb4,0x20,
          0x40,0x20,0x02,0x00},sizeof s.clip_dispatch) ||
        memcmp(s.main,expected,sizeof expected) || memcmp(s.first,first,sizeof first) ||
        s.sprite[0]!=0x20 || s.sprite[1]!=(jp?0x3a:0x40) || s.sprite[2]!=0x45 ||
        s.sprite[3]!=4 || memcmp(s.sprite+4,(const uint8_t[]){0x86,0xbb,0x84,0xba,0xc2,0x5a,0x20},7) ||
        s.sprite[60]!=0x60 || s.draw[0]!=0x82 || s.draw[6]!=0xd4 || s.draw[0x55]!=0x60 ||
        s.route[0]!=0x44 || s.route[1]!=0xca || s.route[5]!=0x60 ||
        s.route_inner[0]!=0xda || s.route_inner[41]!=0x60 ||
        s.upload[0]!=0xa9 || s.upload[2]!=0x20 || s.upload[0x4a]!=0x60 ||
        s.writer[0]!=0x5a || s.writer[2]!=0x3a || s.writer[0x34]!=0x60 ||
        s.palette[0]!=0xe4 || s.palette[1]!=0x29 || s.palette[2]!=0xf0 ||
        s.palette[3]!=0x34 || s.palette[6]!=0x20 ||
        s.palette[7]!=(uint8_t)s.mapper_pc || s.palette[8]!=0x44 ||
        s.palette[0x22]!=0x20 || s.palette[0x38]!=0x60 ||
        s.palette[0x39]!=0x29 || s.palette[0x43]!=0x60 ||
        memcmp(s.mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60},10) ||
        s.wrapper[0]!=0x85 || s.wrapper[0x42]!=0x20 ||
        s.wrapper[0x45]!=0x85 || s.wrapper[0x4a]!=0xa5 ||
        s.main[0x1a]!=0x20) return false;
    const uint8_t select_code[]={0xc9,0x40,0xd0,0x0e,0xa5,0xab,0xd0,0x0a,
        0x8a,0x29,0x08,0xf0,0x05,0x8a,0x29,0x01,0xf0,0x03,0x4c,0xe3,0xc3};
    const uint8_t classify_code[]={0xc9,0x60,0xd0,0x12}, exit_code[]={0x4c,0x46,0xc4};
    uint8_t select_actual[sizeof select_code], classify_actual[sizeof classify_code],
        exit_actual[sizeof exit_code];
    if (!code(t,n,md5,base,0x6e,0xc332,select_actual,sizeof select_actual) ||
        memcmp(select_actual,select_code,sizeof select_code) ||
        !code(t,n,md5,base,0x6e,0xc3e3,classify_actual,sizeof classify_actual) ||
        memcmp(classify_actual,classify_code,sizeof classify_code) ||
        !code(t,n,md5,base,0x6e,0xc3f9,exit_actual,sizeof exit_actual) ||
        memcmp(exit_actual,exit_code,sizeof exit_code)) return false;
    uint8_t pointer_actual[42], post_actual[13], pointer_expected[42];
    visibility_pointer_code(pointer_expected,jp);
    const uint8_t post_expected[]={0xa8,0x20,jp?0x91:0x93,0x5d,
        0xa0,0x09,0xb1,0xbc,0x29,0x0c,0x4a,0x4a,0x60};
    if (!code(t,n,md5,base,0x6d,0xc9c5,pointer_actual,sizeof pointer_actual) ||
        memcmp(pointer_actual,pointer_expected,sizeof pointer_actual) ||
        !code(t,n,md5,base,0x68,jp?0x5334:0x5339,post_actual,sizeof post_actual) ||
        memcmp(post_actual,post_expected,sizeof post_actual)) return false;
    /* Final inline descriptor and RTS are read separately below. */
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool match(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for(size_t i=0;i<n;++i) {
        uint8_t v;
        if(!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
/* The far wrapper patches the JSR operand before each call. */
static bool match_wrapper(TheronV1SceneColdMappedBus *b,const TheronV1NativeMainInitSource *s)
{
    for (unsigned i=0;i<sizeof s->wrapper;i++) {
        uint8_t v;
        if (i==0x43u || i==0x44u) continue;
        if (!rd(b,(uint16_t)(s->wrapper_pc+i),&v) || v!=s->wrapper[i]) return false;
    }
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if(!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if(!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); return true;
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x20d4,&lo) && rd(b,0x20d5,&hi) &&
        rd(b,(uint16_t)(((unsigned)hi<<8|lo)+y),v);
}
/* $6D:$C9C5 is reached through the visibility bridge, with its own
 * far frame above the index caller. The two mapper calls in the general
 * $C9BD routine surround this body. Here the first has already run. */
bool theron_v1_native_main_visibility_step(const TheronV1NativeMainInitSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6du || b->mpr[7]!=0) return false;
    bool jp=s->wrapper_pc==0x45ddu;
    uint16_t map=jp?0x44e7u:0x44edu;
    unsigned off=(uint16_t)(cpu->pc-0xc9bdu), mo=(uint16_t)(cpu->pc-map);
    bool mapper=mo<sizeof s->mapper;
    unsigned depth=0;
    uint8_t pointer[42];
    visibility_pointer_code(pointer,jp);
    if (!match(b,0xc9c5,pointer,sizeof pointer)) return false;
    if (mapper) {
        if (!match(b,map,s->mapper,sizeof s->mapper)) return false;
        switch(mo) {
        case 0: case 9: depth=2; break;
        case 1: case 8: depth=3; break;
        case 2: case 3: case 5: case 7: depth=4; break;
        default: return false;
        }
    } else {
        static const uint8_t length[50]={[8]=2,[10]=1,[11]=1,[12]=2,[14]=1,
            [15]=1,[16]=2,[18]=2,[20]=2,[22]=2,[24]=2,[26]=1,[27]=1,
            [28]=2,[30]=1,[31]=2,[33]=1,[34]=2,[36]=2,[38]=2,[40]=2,
            [42]=2,[44]=2,[46]=3,[49]=1};
        if (off>=sizeof length || !length[off]) return false;
        depth=(off>=15u && off<=26u)?1u:0u;
    }
    uint8_t lo,hi,v;
    uint8_t sp=cpu->sp;
    const uint16_t raw[]={jp?0x4621u:0x4627u,jp?0x5d95u:0x5d97u,
        jp?0x5337u:0x533cu,0xc230u};
    const unsigned pos[]={1,4,6,8};
    for (unsigned i=0;i<4;i++) {
        unsigned d=depth+pos[i];
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+d)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+d+1u)),&hi) ||
            (uint16_t)(lo|((unsigned)hi<<8))!=raw[i]) return false;
    }
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+3u)),&v) || v!=0x6eu)
        return false;
    if (mapper) {
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth-1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth)),&hi) ||
            (uint16_t)(lo|((unsigned)hi<<8))!=0xc9edu) return false;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    if (mapper) switch(mo) {
    case 0: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if (!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if (!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
    case 9: if (!rts(b,&c)) return false; n=7; break;
    default: return false;
    } else switch(off) {
    case 8: if (!wr(b,0x208a,0)) return false; c.pc+=2; n=4; break;
    case 10: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 11: case 27: case 30:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 12: case 28: case 31: {
        if (!rd(b,0x208a,&v)) return false;
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry);
        if (!wr(b,0x208a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 14: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 15: case 33: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 16: adc(&c,0xff); c.pc+=2; n=2; break;
    case 18: if (!wr(b,0x20bc,c.a)) return false; c.pc+=2; n=4; break;
    case 20: c.a=0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    case 22: case 40:
        if (!rd(b,0x208a,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 24: case 42:
        if (!wr(b,0x20bd,c.a)) return false;
        c.pc+=2; n=4; break;
    case 26: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 34: if (!rd(b,0x20bc,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 36: if (!wr(b,0x20bc,c.a)) return false;
        c.pc+=2; n=4; break;
    case 38: if (!rd(b,0x20bd,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 44: c.a=0x0e; nz(&c,c.a); c.pc+=2; n=2; break;
    case 46: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=map; n=7; break;
    }
    case 49: if (!rts(b,&c)) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Paired slot projection retains the exact caller and mapper frames. */
static bool pair_eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t q; return rd(b,a,&q) && q==v; }
static void pair_cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static bool pair_stack(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t value)
{
    return pair_eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off)),(uint8_t)value) &&
        pair_eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),(uint8_t)(value>>8));
}
/* The two $5B62 callers share a far frame but retain distinct return PCs. */
static bool pair_root(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x69,0xa6,0x40};
    if(!pair_stack(b,sp,off,0xc2afu) && !pair_stack(b,sp,off,0xc2b6u) &&
       !pair_stack(b,sp,off,0xc2b1u) && !pair_stack(b,sp,off,0xc2b8u)) return false;
    if(!match(b,0xc2c6,us_inline_row,sizeof us_inline_row)) return false;
    for(unsigned i=0;i<sizeof outer;i++)
        if(!pair_eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u+i)),outer[i])) return false;
    return match(b,0x5b62,us_inline_slot,sizeof us_inline_slot);
}
static bool pair_map(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    return b && b->bound && c && !(c->p&0x28u) && b->mpr[0]==0xffu &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6au && b->mpr[7]==0u;
}
/* Query, wrapper and paired slot continuation. The $5C21 type-specific
 * wrapper paths remain separate owners. */
static bool us_inline_pair_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !pair_map(b,cpu) || !match(b,0x5be6,us_pair_wrap,sizeof us_pair_wrap) ||
       !match(b,0x5c72,us_pair_tail,sizeof us_pair_tail) ||
       !match(b,0x5bc8,us_inline_query,sizeof us_inline_query)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
    bool query=c.pc>=0x5bc8u && c.pc<=0x5be5u;
    bool wrap=(c.pc>=0x5be6u && c.pc<=0x5c00u) || c.pc==0x5c72u || c.pc==0x5c74u;
    if(query) {
        bool nested=pair_stack(b,c.sp,1,0x5be8u);
        if(nested) {
            if(!pair_stack(b,c.sp,3,0x5b80u) || !pair_root(b,c.sp,6)) return false;
        } else if(!pair_stack(b,c.sp,1,0xc2c8u) || !pair_root(b,c.sp,3)) return false;
    } else if(wrap) {
        if(!pair_stack(b,c.sp,1,0x5b80u) || !pair_root(b,c.sp,4)) return false;
    } else if(c.pc>=0x5b7eu && c.pc<=0x5b8eu) {
        unsigned off=(c.pc>=0x5b82u && c.pc<=0x5b88u)?3u:
            c.pc==0x5b8eu?1u:2u;
        if(!pair_root(b,c.sp,off)) return false;
    } else return false;
    switch(c.pc) {
    case 0x5bc8: case 0x5bce: case 0x5be8: /* $5BE8 is an operand, rejected below. */
        if(c.pc==0x5be8u) return false;
        if(!rd(b,c.pc==0x5bc8u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5bca: case 0x5bd0: case 0x5bd7: case 0x5be9:
        pair_cmp(&c,0xffu); c.pc+=2; n=2; break;
    case 0x5bcc: case 0x5bd9: case 0x5beb: {
        bool take=c.pc==0x5bd9u ? !!(c.p&2u) : !(c.p&2u);
        int delta=c.pc==0x5bccu?4:c.pc==0x5bd9u?8:1;
        c.pc+=2; if(take) { c.pc=(uint16_t)(c.pc+delta); n=4; } else n=2; break;
    }
    case 0x5bd2:
        if(c.p&2u) { c.pc=0x5be3u; n=4; } else { c.pc+=2; n=2; } break;
    case 0x5bd4: case 0x5bdb:
        if(!call(b,&c,c.pc==0x5bd4u?0x53f1u:0x5436u)) return false;
        n=7; break;
    case 0x5bde: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x5be0: {
        uint8_t lo,hi;
        if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0x5be0+2: case 0x5be5: case 0x5bed:
        if(!rts(b,&c)) return false; n=7; break;
    case 0x5be3: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5be6: if(!call(b,&c,0x5bc8u)) return false; n=7; break;
    case 0x5bee: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
    case 0x5bf0: case 0x5c72:
        if(!rd(b,0x208a,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5bf2: pair_cmp(&c,0); c.pc+=2; n=2; break;
    case 0x5bf4: if(!(c.p&2u)) { c.pc=0x5bfe; n=4; } else { c.pc+=2; n=2; } break;
    case 0x5bf6: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5bf7: if(!rd(b,0x203f,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x5bf9: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
    case 0x5bfb: c.pc=0x5c72; n=4; break;
    case 0x5bfe: pair_cmp(&c,4); c.pc+=2; n=2; break;
    case 0x5c00: if(!(c.p&2u)) { c.pc=0x5c21; n=4; } else { c.pc+=2; n=2; } break;
    case 0x5b7e: if(!call(b,&c,0x5be6)) return false; n=7; break;
    case 0x5b81: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x5b82: case 0x5b85:
        if(!call(b,&c,c.pc==0x5b82u?0x53f1u:0x5436u)) return false; n=7; break;
    case 0x5b88: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x5b89: c.pc=0x5b8d; n=4; break;
    case 0x5b8b: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5b8d: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 0x5b8e: if(!rts(b,&c)) return false; n=7; break;
    case 0x5c74: if(!rts(b,&c)) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static const uint8_t pair_type_code[]={0x20,0xc0,0x52,0xf0,0x17,0x43,0x08,0x48,0x20,0xa6,0x52,0xa8,0xa9,0x03,0x20,0xed,0x44,0xb9,0x1c,0x77,0x18,0x65,0x8a,0x85,0x8a,0x68,0x53,0x08,0x4c,0x72,0x5c,0xc9,0x0e,0xd0,0x0a,0x20,0x8c,0x52,0xf0,0x02,0xe6,0x8a,0x4c,0x72,0x5c,0xc9,0x08,0xd0,0x02,0x80,0x04,0xc9,0x0a,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x0a,0x20,0x01,0x53,0xf0,0x02,0xe6,0x8a,0x4c,0x72,0x5c,0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0x0c,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x02,0x80,0x04,0xc9,0xfa,0xd0,0x07,0x20,0xa6,0x52,0xf0,0x02,0xe6,0x8a};
static const uint8_t pair_type_528c[]={0xa9,0x03,0x20,0xca,0x51,0x29,0xfc,0x4a,0x4a,0x60};
static const uint8_t pair_type_52a6[]={0xa9,0x03,0x20,0xca,0x51,0x29,0x3c,0x4a,0x4a,0x60};
static const uint8_t pair_type_52c0[]={0xa9,0x03,0x20,0xca,0x51,0x29,0x80,0x60};
static const uint8_t pair_type_5301[]={0xa9,0x03,0x20,0xca,0x51,0x29,0xc0,0x0a,0x2a,0x2a,0x60};
static const uint8_t pair_type_builder[]={0x20,0x11,0x51,0xaa,0xa9,0x0c,0x20,0xed,0x44,0xda,0xbd,0xb7,0x69,0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,0x03,0x85,0x15,0x20,0xbb,0x59,0xfa,0xbd,0xc7,0x69,0x18,0x65,0x1a,0x85,0x3a,0xbd,0xd7,0x69,0x65,0x1b,0x85,0x3b,0xbd,0xe7,0x69,0x85,0x3c,0x20,0xed,0x44,0x60};

static const uint8_t pair_decode_525e[]={0xa9,0x04,0x20,0xca,0x51,0x4a,0x29,0x03,0x60};
static const uint8_t pair_decode_5267[]={0xa9,0x02,0x20,0xca,0x51,0x29,0x7f,0x60};
static const uint8_t pair_decode_526f[]={0xa9,0x03,0x20,0xca,0x51,0x29,0x7f,0x60};
static bool us_inline_pair_child_owns(TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *);
static bool pair_type_root(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
                           uint16_t raw)
{
    if(!pair_stack(b,sp,off,raw)) return false;
    switch(raw) {
    case 0x5c04: case 0x5c0c: case 0x5c27:
    case 0x5c41: case 0x5c6d: break;
    default: return false;
    }
    unsigned extra=raw==0x5c0cu?1u:0u;
    return pair_stack(b,sp,off+2u+extra,0x5b80u) && pair_root(b,sp,off+5u+extra);
}
static uint16_t pair_type_base(uint16_t raw)
{
    switch(raw) {
    case 0x5c04: return 0x52c0;
    case 0x5c0c: case 0x5c6d: return 0x52a6;
    case 0x5c27: return 0x528c;
    case 0x5c41: return 0x5301;
    case 0x5402: return 0x525e;
    case 0x540d: case 0x5418: case 0x5423: return 0x5267;
    case 0x542e: return 0x526f;
    default: return 0;
    }
}
/* The helper entry SP is the anchor for each nested reader and builder.
 * Each return is paired with the specific source call site. */
static bool pair_type_anchor(TheronV1SceneColdMappedBus *b,uint8_t h,uint16_t raw)
{
    uint16_t base=pair_type_base(raw);
    if(raw==0x5402u || raw==0x540du || raw==0x5418u || raw==0x5423u || raw==0x542eu) {
        TheronV1ColdCpu decoder={.pc=0x53f1u,.sp=(uint8_t)(h+2u)};
        /* The decoder itself owns either the wrapped, direct or row caller.
         * Pair the helper's return with the exact source dispatch. */
        const uint8_t *bytes=base==0x525e?pair_decode_525e:base==0x5267?pair_decode_5267:pair_decode_526f;
        size_t len=base==0x525e?sizeof pair_decode_525e:base==0x5267?sizeof pair_decode_5267:sizeof pair_decode_526f;
        return base && pair_stack(b,h,1,raw) && match(b,base,bytes,len) &&
            us_inline_pair_child_owns(b,&decoder);
    }
    if(!base || !pair_type_root(b,h,1,raw) ||
       !match(b,0x5c02,pair_type_code,sizeof pair_type_code) ||
       !match(b,0x528c,pair_type_528c,sizeof pair_type_528c) ||
       !match(b,0x52a6,pair_type_52a6,sizeof pair_type_52a6) ||
       !match(b,0x52c0,pair_type_52c0,sizeof pair_type_52c0) ||
       !match(b,0x5301,pair_type_5301,sizeof pair_type_5301) ||
       !match(b,0x51ca,(const uint8_t[]){0x48,0xda,0x20,0x47,0x51,0xfa,0x7a,0xb1,0x3a,0x60},10) ||
       !match(b,0x5147,pair_type_builder,sizeof pair_type_builder) ||
       !match(b,0x5111,us_pair_leaf,sizeof us_pair_leaf) ||
       !match(b,0x44ed,us_pair_mapper,sizeof us_pair_mapper)) return false;
    return true;
}
static bool pair_type_call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t pc)
{ return call(b,c,pc); }
static bool pair_type_product(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
    0x82,0xc2,0x64,0x1c,0x64,0x1d,0xa5,0x16,0x05,0x17,0xf0,0x79,0xa5,0x14,0x05,0x15,
    0xf0,0x73,0x46,0x15,0x66,0x14,0x90,0x0d,0x18,0x8a,0x65,0x16,0xaa,0x98,0x65,0x17,
    0xa8,0x90,0x02,0xe6,0x1c,0x06,0x16,0x26,0x17,0x90,0xe1,0xa9,0x01,0x85,0x18,0xa5,
    0x14,0x05,0x15,0xf0,0x50,0x46,0x15,0x66,0x14,0x90,0x13,0x18,0x8a,0x65,0x16,0xaa,
    0x98,0x65,0x17,0xa8,0xa5,0x1c,0x65,0x18,0x85,0x1c,0x90,0x02,0xe6,0x1d,0x06,0x16,
    0x26,0x17,0x26,0x18,0x90,0xd9,0xa9,0x01,0x85,0x19,0xa5,0x14,0x05,0x15,0xf0,0x25,
    0x46,0x15,0x66,0x14,0x90,0x15,0x18,0x8a,0x65,0x16,0xaa,0x98,0x65,0x17,0xa8,0xa5,
    0x1c,0x65,0x18,0x85,0x1c,0xa5,0x1d,0x65,0x19,0x85,0x1d,0x06,0x16,0x26,0x17,0x26,
    0x18,0x26,0x19,0x80,0xd5,0x86,0x1a,0x84,0x1b,0x60,
    };
    static const uint8_t starts[]={
    0x57,0x55,0x55,0x77,0xab,0xaa,0xaa,0xba,0x5b,0x55,0x55,0x55,0xd5,0xdd,0xaa,0xaa,
    0xaa,0x02,
    };
    uint16_t base=0x59bbu;
    unsigned off=(uint16_t)(cpu->pc-base);
    if (!cycles || off>=sizeof code || !(starts[off>>3]&(1u<<(off&7u))) ||
        !match(b,base,code,sizeof code)) return false;
    uint8_t op=code[off],len=1;
    switch (op) {
    case 0x64: case 0xa5: case 0x05: case 0xf0: case 0x46: case 0x66:
    case 0x90: case 0x65: case 0xe6: case 0x06: case 0x26: case 0xa9:
    case 0x85: case 0x80: case 0x86: case 0x84: len=2; break;
    default: break;
    }
    if (off+len>sizeof code || !match(b,cpu->pc,code+off,len))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t arg=len==2?code[off+1]:0,v,lo,hi;
    uint16_t addr=(uint16_t)(0x2000u|arg);
    unsigned n=2;
    c.pc+=len;
#define RD() do { if (!theron_v1_scene_cold_bus_read(b,addr,&v)) return false; } while (0)
#define WR(value) do { if (!theron_v1_scene_cold_bus_write(b,addr,(value))) return false; } while (0)
    switch (op) {
    case 0x82: c.x=0; break; /* CLX and CLY preserve flags. */
    case 0xc2: c.y=0; break;
    case 0x64: WR(0); n=4; break;
    case 0xa5: RD(); c.a=v; nz(&c,v); n=4; break;
    case 0x05: RD(); c.a|=v; nz(&c,c.a); n=4; break;
    case 0x65: RD(); adc(&c,v); n=4; break;
    case 0x85: WR(c.a); n=4; break;
    case 0x86: WR(c.x); n=4; break;
    case 0x84: WR(c.y); n=4; break;
    case 0xa9: c.a=arg; nz(&c,c.a); break;
    case 0x18: c.p&=(uint8_t)~1u; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); break;
    case 0x98: c.a=c.y; nz(&c,c.a); break;
    case 0xaa: c.x=c.a; nz(&c,c.x); break;
    case 0xa8: c.y=c.a; nz(&c,c.y); break;
    case 0xf0: case 0x90: case 0x80: {
        bool take=op==0x80 || (op==0xf0 ? !!(c.p&2u) : !(c.p&1u));
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)arg);
        n=take?4:2; break;
    }
    case 0xe6: RD(); ++v; WR(v); nz(&c,v); n=6; break;
    case 0x06: case 0x26: case 0x46: case 0x66: {
        RD();
        uint8_t carry=c.p&1u, out;
        if (op==0x06 || op==0x26) {
            c.p=(uint8_t)((c.p&~1u)|(v>>7));
            out=(uint8_t)((v<<1)|(op==0x26?carry:0u));
        } else {
            c.p=(uint8_t)((c.p&~1u)|(v&1u));
            out=(uint8_t)((v>>1)|(op==0x66?(unsigned)carry<<7:0u));
        }
        WR(out); nz(&c,out); n=6; break;
    }
    case 0x60:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
#undef WR
#undef RD
    *cpu=c; *cycles=n; return true;
}


static bool pair_type_builder_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned o=(uint16_t)(cpu->pc-0x5147u),l=(uint16_t)(cpu->pc-0x5111u),
        m=(uint16_t)(cpu->pc-0x44edu);
    bool at_builder=o==0u || o==3u || o==4u || o==6u || o==9u || o==10u ||
        o==13u || o==15u || o==17u || o==19u || o==21u || o==23u || o==25u ||
        o==27u || o==30u || o==31u || o==34u || o==35u || o==37u ||
        o==39u || o==42u || o==44u || o==46u || o==49u || o==51u || o==54u;
    bool leaf=l==0u || l==2u || l==4u || l==5u || l==6u;
    bool map=m==0u || m==1u || m==2u || m==3u || m==5u || m==7u || m==8u || m==9u;
    if(!at_builder && !leaf && !map) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if(at_builder) switch(o) {
    case 0: case 6: case 51: { uint16_t ret=c.pc+2u;
        if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=o==0u?0x5111u:0x44edu; n=7; break; }
    case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 9: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 10: if(!rd(b,(uint16_t)(0x69b7u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 13: case 15: case 19: case 25:
        if(!wr(b,(uint16_t)(0x2000u+(o==13u?0x16u:o==15u?0x17u:o==19u?0x14u:0x15u)),
            o==15u?0u:c.a)) return false;
        c.pc+=2; n=4; break;
    case 17: case 21: if(!rd(b,o==17u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 23: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 30: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 31: case 39: case 46: {
        uint16_t base=o==31u?0x69c7u:o==39u?0x69d7u:0x69e7u;
        if(!rd(b,(uint16_t)(base+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break; }
    case 34: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 35: case 42:
        if(!rd(b,o==35u?0x201au:0x201bu,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 37: case 44: case 49:
        if(!wr(b,o==37u?0x203au:o==44u?0x203bu:0x203cu,c.a)) return false;
        c.pc+=2; n=4; break;
    case 54: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=
        0x51ceu) return false;
        c.pc=0x51cfu; n=7; break;
    case 27: { uint16_t ret=c.pc+2u;
        if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x59bbu; n=7; break; }
    default: return false;
    } else if(leaf) switch(l) {
    case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 6: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=0x5149u) return false;
        c.pc=0x514au; n=7; break;
    default: return false;
    } else switch(m) {
    case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 9: {
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
        if(raw!=0x514fu && raw!=0x517cu && raw!=0x5c12u) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool pair_type_nested(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !pair_map(b,cpu)) return false;
    uint16_t pc=cpu->pc;
    unsigned depth=0, kind=0;
    uint16_t base=0, expected=0;
    /* kind 1: bit helper, 2: packed reader, 3: pointer builder,
     * 4: leaf, 5: mapper, 6: product. */
    const uint16_t bases[]={0x525e,0x5267,0x526f,0x528c,0x52a6,0x52c0,0x5301};
    for(unsigned i=0;i<sizeof bases/sizeof bases[0];i++) {
        unsigned o=(uint16_t)(pc-bases[i]);
        unsigned len=i==0?9u:i<3?8u:i<5?10u:i==5?8u:11u;
        if(o<len) { kind=1; base=bases[i]; depth=0; break; }
    }
    if(!kind && pc>=0x51cau && pc<=0x51d3u) {
        kind=2;
        switch(pc) {
        case 0x51ca: case 0x51d1: case 0x51d3: depth=2; break;
        case 0x51cb: case 0x51d0: depth=3; break;
        case 0x51cc: case 0x51cf: depth=4; break;
        default: return false;
        }
    }
    if(!kind && pc>=0x5147u && pc<=0x517du) {
        kind=3; unsigned o=pc-0x5147u;
        depth=o>=10u && o<=30u?7u:6u;
    }
    if(!kind && pc>=0x5111u && pc<=0x5117u) { kind=4; depth=8; }
    if(!kind && pc>=0x44edu && pc<=0x44f6u) {
        kind=5; unsigned o=pc-0x44edu;
        unsigned pushed=o==0u || o==9u?0u:o==1u || o==8u?1u:2u;
        depth=8u+pushed;
    }
    if(!kind && pc>=0x59bbu && pc<=0x5a44u) { kind=6; depth=9; }
    if(!kind) return false;
    uint8_t h=(uint8_t)(cpu->sp+depth);
    uint8_t lo,hi;
    if(!rd(b,(uint16_t)(0x2100u|(uint8_t)(h+1u)),&lo) ||
       !rd(b,(uint16_t)(0x2100u|(uint8_t)(h+2u)),&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
    base=pair_type_base(raw);
    if(!base || !pair_type_anchor(b,h,raw)) return false;
    if(kind==1 && pc<base) return false;
    if(kind==1 && pc>=base+(base==0x5301?11u:base==0x52c0?8u:10u)) return false;
    if(kind>=2 && !pair_stack(b,h,(unsigned)-1,base+4u)) return false;
    if(kind>=3 && !pair_stack(b,h,(unsigned)-5,0x51ceu)) return false;
    if(kind==4 && !pair_stack(b,h,(unsigned)-7,0x5149u)) return false;
    if(kind==5 && !pair_stack(b,h,(unsigned)-7,0x514fu) &&
                  !pair_stack(b,h,(unsigned)-7,0x517cu)) return false;
    if(kind==6 && !pair_stack(b,h,(unsigned)-8,0x5164u)) return false;
    if(kind==6) return pair_type_product(b,cpu,cycles);
    if(kind>=3) return pair_type_builder_step(b,cpu,cycles);
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
    if(kind==2) switch(pc) {
    case 0x51ca: case 0x51cb:
        if(!push(b,&c,pc==0x51ca?c.a:c.x)) return false;
        ++c.pc; n=3; break;
    case 0x51cc: if(!call(b,&c,0x5147)) return false; n=7; break;
    case 0x51cf: case 0x51d0:
        if(!pop(b,&c,pc==0x51cf?&c.x:&c.y)) return false;
        nz(&c,pc==0x51cf?c.x:c.y); ++c.pc; n=4; break;
    case 0x51d1:
        if(!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi) ||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51d3: if(!rts(b,&c)) return false; n=7; break;
    default: return false;
    } else {
        unsigned o=pc-base;
        if(base==0x525eu || base==0x5267u || base==0x526fu) {
            switch(o) {
            case 0: c.a=base==0x525e?4:base==0x5267?2:3; nz(&c,c.a); c.pc+=2; n=2; break;
            case 2: if(!call(b,&c,0x51ca)) return false; n=7; break;
            case 5:
                if(base==0x525e) { c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; ++c.pc; }
                else { c.a&=0x7f; c.pc+=2; }
                nz(&c,c.a); n=2; break;
            case 6: if(base!=0x525e) return false; c.a&=3; nz(&c,c.a); c.pc+=2; n=2; break;
            case 7: case 8:
                if((base==0x525e && o!=8) || (base!=0x525e && o!=7) || !rts(b,&c)) return false;
                n=7; break;
            default: return false;
            }
        } else switch(o) {
        case 0: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2: if(!call(b,&c,0x51ca)) return false; n=7; break;
        case 5: c.a&=base==0x528c?0xfcu:base==0x52a6?0x3cu:base==0x52c0?0x80u:0xc0u;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 7: case 8: case 9:
            if(base==0x52c0 || (base!=0x5301 && o==9)) {
                if(!rts(b,&c)) return false; n=7; break;
            }
            if(base==0x5301) {
                unsigned carry=c.p&1u; v=c.a;
                c.p=(uint8_t)((c.p&~1u)|(v>>7));
                c.a=(uint8_t)((v<<1)|(o==7?0u:carry));
            } else {
                c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
            }
            nz(&c,c.a); ++c.pc; n=2; break;
        case 10: if(base!=0x5301 || !rts(b,&c)) return false; n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}


static bool pair_type_top(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !pair_map(b,cpu) || !match(b,0x5c02,pair_type_code,sizeof pair_type_code) ||
       !match(b,0x5c72,us_pair_tail,sizeof us_pair_tail)) return false;
    TheronV1ColdCpu c=*cpu;
    bool saved=c.pc>=0x5c0au && c.pc<=0x5c1bu;
    if(!pair_stack(b,c.sp,saved?2u:1u,0x5b80u) ||
       !pair_root(b,c.sp,saved?5u:4u)) return false;
    unsigned n=0; uint8_t v;
    switch(c.pc) {
    case 0x5c02: case 0x5c0a: case 0x5c25: case 0x5c3f: case 0x5c6b: {
        uint16_t dest=c.pc==0x5c02?0x52c0:c.pc==0x5c25?0x528c:
            c.pc==0x5c3f?0x5301:0x52a6;
        if(!call(b,&c,dest)) return false; n=7; break;
    }
    case 0x5c05: case 0x5c28: case 0x5c42: case 0x5c6e: {
        bool take=!!(c.p&2u);
        int8_t delta=(int8_t)pair_type_code[c.pc-0x5c02u+1u];
        c.pc+=2; if(take) { c.pc=(uint16_t)(c.pc+delta); n=4; } else n=2; break;
    }
    case 0x5c07:
        if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
        c.a=b->mpr[3]; c.pc+=2; n=4; break;
    case 0x5c09: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x5c0d: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5c0e: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5c10: if(!call(b,&c,0x44ed)) return false; n=7; break;
    case 0x5c13:
        if(!rd(b,(uint16_t)(0x771cu+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5c16: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5c17: if(!rd(b,0x208a,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x5c19: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
    case 0x5c1b: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x5c1c: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x5c1e: case 0x5c2c: case 0x5c46: c.pc=0x5c72; n=4; break;
    case 0x5c21: case 0x5c2f: case 0x5c35: case 0x5c3b:
    case 0x5c49: case 0x5c4f: case 0x5c55: case 0x5c5b: case 0x5c61: case 0x5c67:
        pair_cmp(&c,pair_type_code[c.pc-0x5c02u+1u]); c.pc+=2; n=2; break;
    case 0x5c23: case 0x5c31: case 0x5c37: case 0x5c3d:
    case 0x5c4b: case 0x5c51: case 0x5c57: case 0x5c5d: case 0x5c63: case 0x5c69: {
        bool take=!(c.p&2u);
        int8_t delta=(int8_t)pair_type_code[c.pc-0x5c02u+1u];
        c.pc+=2; if(take) { c.pc=(uint16_t)(c.pc+delta); n=4; } else n=2; break;
    }
    case 0x5c33: case 0x5c39: case 0x5c4d: case 0x5c53:
    case 0x5c59: case 0x5c5f: case 0x5c65:
        c.pc=(uint16_t)(c.pc+2u+(int8_t)pair_type_code[c.pc-0x5c02u+1u]); n=4; break;
    case 0x5c2a: case 0x5c44: case 0x5c70:
        if(!rd(b,0x208a,&v)) return false; ++v; if(!wr(b,0x208a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x5c72: if(!rd(b,0x208a,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5c74: if(!rts(b,&c)) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static bool us_inline_pair_child_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if(!pair_map(b,c) || !match(b,0x53f1,us_pair_decode,sizeof us_pair_decode) ||
       !match(b,0x5436,us_pair_project,sizeof us_pair_project) ||
       !match(b,0x5111,us_pair_leaf,sizeof us_pair_leaf) ||
       !match(b,0x44ed,us_pair_mapper,sizeof us_pair_mapper)) return false;
    bool leaf=c->pc>=0x5111u && c->pc<=0x5117u;
    bool mapper=c->pc>=0x44edu && c->pc<=0x44f6u;
    bool decode=c->pc>=0x53f1u && c->pc<=0x5435u;
    bool project=c->pc>=0x5436u && c->pc<=0x5460u;
    if(!leaf && !mapper && !decode && !project) return false;
    TheronV1ColdCpu frame=*c;
    if(mapper) {
        unsigned mo=c->pc-0x44edu;
        unsigned pushed=mo==0u || mo==9u?0u:mo==1u || mo==8u?1u:2u;
        frame.sp=(uint8_t)(frame.sp+pushed);
        c=&frame;
    }
    unsigned off=1;
    if(leaf) { if(!pair_stack(b,c->sp,1,0x53f3u)) return false; off+=2; }
    if(mapper) { if(!pair_stack(b,c->sp,1,0x543bu)) return false; off+=2; }
    bool wrapped=pair_stack(b,c->sp,off,decode || leaf?0x5bd6u:0x5bddu);
    bool direct=pair_stack(b,c->sp,off,decode || leaf?0x5b84u:0x5b87u);
    if(wrapped && pair_stack(b,c->sp,off+2u,0xc2c8u))
        return pair_root(b,c->sp,off+4u);
    if(wrapped)
        return pair_stack(b,c->sp,off+2u,0x5be8u) &&
            pair_stack(b,c->sp,off+4u,0x5b80u) && pair_root(b,c->sp,off+7u);
    if(direct) return pair_root(b,c->sp,off+4u);
    return false;
}
static bool us_inline_pair_child_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cycles || !us_inline_pair_child_owns(b,cpu)) return false;
 bool jp=false;
 TheronV1ColdCpu c=*cpu;
 uint16_t dec=jp?0x53ef:0x53f1, leaf=jp?0x510c:0x5111;
 unsigned n=0, off=(uint16_t)(c.pc-leaf);
 uint16_t project=jp?0x5434:0x5436;
 unsigned po=(uint16_t)(c.pc-project);
 uint16_t mapper=jp?0x44e7:0x44ed;
 unsigned mo=(uint16_t)(c.pc-mapper);
 if(mo<=9u) {
  uint8_t v,lo,hi;
  switch(mo) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: {
   if(!rd(b,0x2000,&v)) return false;
   unsigned sum=c.a+v+(c.p&1u); uint8_t old=c.a; c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
   nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else
 if(po>=6u && po<=42u) {
  uint8_t v,old; unsigned sum;
  const uint8_t code[]={0xbd,jp?0xbc:0x13,0x7a,0x85,0x14,0x64,0x15,0x0a,
   0x26,0x15,0x0a,0x26,0x15,0x18,0x65,0x14,0x85,0x14,0x62,0x65,0x15,
   0x85,0x15,0xa9,jp?0x70:0xc7,0x18,0x65,0x14,0x85,0x14,0xa9,
   jp?0x7b:0x7a,0x65,0x15,0x85,0x15,0x60};
  for(unsigned i=0;i<sizeof code;i++) if(!pair_eq(b,(uint16_t)(project+6u+i),code[i])) return false;
  switch(po) {
  case 6: if(!rd(b,(uint16_t)((jp?0x7abcu:0x7a13u)+c.x),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 9: case 27: case 40: if(!wr(b,po==9?0x2014:0x2015,c.a)) return false;
   c.pc+=2; n=4; break;
  case 11: if(!wr(b,0x2015,0)) return false; c.pc+=2; n=4; break;
  case 13: case 16:
   old=c.a; c.a<<=1; c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,c.a);
   ++c.pc; n=2; break;
  case 14: case 17:
   if(!rd(b,0x2015,&v)) return false;
   old=v; v=(uint8_t)((v<<1)|(c.p&1u));
   if(!wr(b,0x2015,v)) return false;
   c.p=(uint8_t)((c.p&~1u)|(old>>7)); nz(&c,v); c.pc+=2; n=6; break;
  case 19: case 31: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 20: case 25: case 32: case 38:
   if(!rd(b,(po==20 || po==32)?0x2014:0x2015,&v)) return false;
   old=c.a; sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
   c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
    ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
  case 22: case 34: if(!wr(b,0x2014,c.a)) return false; c.pc+=2; n=4; break;
  case 24: c.a=0; ++c.pc; n=2; break;
  case 29: case 36: c.a=po==29?(jp?0x70:0xc7):(jp?0x7b:0x7a);
   nz(&c,c.a); c.pc+=2; n=2; break;
  case 42: if(!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else if(po==0 || po==1 || po==3) {
  if(po==0) { c.x=c.a; nz(&c,c.x); ++c.pc; }
  else if(po==1) { c.a=13; nz(&c,c.a); c.pc+=2; }
  else { if(!call(b,&c,mapper)) return false; }
  n=po==3?7:2;
 } else if(c.pc>=leaf && off<=6u) {
  switch(off) {
  case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
  case 6: if(!rts(b,&c)) return false; n=7; break;
  default: return false;
  }
 } else {
  off=(uint16_t)(c.pc-dec);
  switch(off) {
  case 0: if(!call(b,&c,leaf)) return false; n=7; break;
  case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 4: { uint8_t a=c.a; c.a=c.x; pair_cmp(&c,7); c.a=a; c.pc+=2; n=2; break; }
  case 6: if(!(c.p&2u)) { c.pc+=5; n=4; } else { c.pc+=2; n=2; } break;
  case 8: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
  case 10: case 68: if(!rts(b,&c)) return false; n=7; break;
  case 11: case 22: case 33: case 44: case 55: {
   uint8_t a=c.a; c.a=c.x; pair_cmp(&c,off==11?9:off==22?10:off==33?5:off==44?6:8);
   c.a=a; c.pc+=2; n=2; break;
  }
  case 13: case 24: case 35: case 46: case 57:
   if(!(c.p&2u)) { c.pc+=9; n=4; } else { c.pc+=2; n=2; } break;
  case 15: case 26: case 37: case 48: case 59:
   if(!call(b,&c,off==15?0x525e:off==59?0x526f:0x5267)) return false;
   n=7; break;
  case 18: case 29: case 40: case 51: case 62:
   c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 19: case 30: case 41: case 52: case 63:
   adc(&c,off==19?1:off==30?0x7f:off==41?0x17:off==52?0x45:2);
   c.pc+=2; n=2; break;
  case 21: case 32: case 43: case 54: case 65:
   if(!rts(b,&c)) return false; n=7; break;
  case 66: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

static bool us_inline_row_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    unsigned *cycles)
{
#define ROW(x) do { if(!(x)) return false; } while(0)
    TheronV1ColdCpu c=*cpu;
    bool slot=c.pc>=0x5b62u && c.pc<=0x5b99u;
    bool query=c.pc>=0x5bc8u && c.pc<=0x5be4u;
    bool range=c.pc>=0x58c8u && c.pc<=0x58e5u;
    bool row=c.pc>=0xc2c6u && c.pc<=0xc2dbu;
    ROW(slot || query || range || row);
    ROW(b->mpr[2]==0x68u && b->mpr[6]==0x6au &&
        match(b,0x5b62,us_inline_slot,sizeof us_inline_slot) &&
        match(b,0x5bc8,us_inline_query,sizeof us_inline_query) &&
        match(b,0x58c8,us_inline_range,sizeof us_inline_range) &&
        match(b,0xc2c6,us_inline_row,sizeof us_inline_row));
    unsigned frame=0; uint8_t lo,hi;
    if(slot) {
        unsigned caller;
        if(c.pc==0x5b62u || c.pc==0x5b64u || c.pc==0x5b8cu) caller=1;
        else if(c.pc>=0x5b8fu && c.pc<=0x5b99u) {
            ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) && lo==0x67u &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) && hi==0x5bu);
            caller=4;
        } else caller=2;
        ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+caller)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+caller+1u)),&hi) && hi==0xc2u &&
            (lo==0xafu || (lo==0xb6u && c.pc!=0x5b62u)));
        frame=caller+2u;
    } else if(query || range) {
        uint8_t expected=query?0xc8u:0xcbu;
        ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) && lo==expected &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) && hi==0xc2u &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&lo) &&
            (lo==0xb1u || lo==0xb8u) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+4u)),&hi) && hi==0xc2u);
        frame=5;
    } else {
        ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            (lo==0xb1u || lo==0xb8u) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) && hi==0xc2u);
        frame=3;
    }
    const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x69,0xa6,0x40};
    for(unsigned i=0;i<sizeof outer;i++)
        ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+frame+i)),&lo) && lo==outer[i]);
    unsigned n=0;
    switch(c.pc) {
    case 0x5b62: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5b64: ROW(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0x5b65: ROW(call(b,&c,0x5b8f)); n=7; break;
    case 0x5b8f: case 0x5b90: case 0x5b94:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5b91: ROW(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
    case 0x5b93: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5b95: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5b96: ROW(rd(b,0x208a,&lo)); adc(&c,lo); c.pc+=2; n=4; break;
    case 0x5b98: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5b99: ROW(rts(b,&c) && c.pc==0x5b68u); n=7; break;
    case 0x5b68: case 0x5b6d:
        ROW(rd(b,(uint16_t)((c.pc==0x5b68u?0x2c0cu:0x2c84u)+c.y),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x5b6b: case 0x5b70:
        ROW(wr(b,c.pc==0x5b6bu?0x2036u:0x2037u,c.a)); c.pc+=2; n=4; break;
    case 0x5b72: case 0x5b78:
        ROW(rd(b,c.pc==0x5b72u?0x2036u:0x2037u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5b74: case 0x5b7a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
        c.pc+=2; n=2; break;
    case 0x5b76:
        if(!(c.p&2u)) { c.pc=0x5b7e; n=4; } else { c.pc+=2; n=2; } break;
    case 0x5b7c:
        if(c.p&2u) { c.pc=0x5b8b; n=4; } else { c.pc+=2; n=2; } break;
    case 0x5b8b: ROW(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 0x5b8c: ROW(rts(b,&c) && (c.pc==0xc2b0u || c.pc==0xc2b7u)); n=7; break;
    case 0xc2c6: ROW(call(b,&c,0x5bc8)); n=7; break;
    case 0xc2c9: ROW(c.a==0xffu && call(b,&c,0x58e2)); n=7; break;
    case 0xc2cc: ROW(c.p&2u); c.pc=0xc2d9; n=4; break;
    case 0xc2d9: ROW(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xc2db: ROW(rts(b,&c) && (c.pc==0xc2b2u || c.pc==0xc2b9u)); n=7; break;
    case 0x5bc8: case 0x5bce:
        ROW(rd(b,c.pc==0x5bc8u?0x2036u:0x2037u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5bca: case 0x5bd0:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
        c.pc+=2; n=2; break;
    case 0x5bcc: ROW(c.p&2u); c.pc+=2; n=2; break;
    case 0x5bd2: ROW(c.p&2u); c.pc=0x5be1; n=4; break;
    case 0x5be1: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5be3: ROW(rts(b,&c) && c.pc==0xc2c9u); n=7; break;
    case 0x58e2: ROW(c.a==0xffu); c.y=4; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x58e4: c.pc=0x58db; n=4; break;
    case 0x58db: ROW(wr(b,0x208a,c.y)); c.pc+=2; n=4; break;
    case 0x58dd: case 0x58de: case 0x58df: case 0x58c8:
        ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x58e0: c.pc=0x58c8; n=4; break;
    case 0x58c9: ROW(wr(b,0x208b,c.y)); c.pc+=2; n=4; break;
    case 0x58cb: case 0x58cf:
        ROW(rd(b,c.pc==0x58cbu?0x208au:0x208bu,&lo));
        c.p=(uint8_t)((c.p&~1u)|(c.a>=lo)); nz(&c,(uint8_t)(c.a-lo)); c.pc+=2; n=4; break;
    case 0x58cd: ROW(c.p&1u); c.pc+=2; n=2; break;
    case 0x58d1: ROW(c.p&1u); c.pc=0x58d6; n=4; break;
    case 0x58d6: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x58d8: ROW(rts(b,&c) && c.pc==0xc2ccu); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n;
#undef ROW
    return true;
}

static uint16_t upload_st(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool upload_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{
    uint8_t lo,hi;
    return rd(b,a,&lo) && rd(b,(uint16_t)(a+1u),&hi) &&
        (lo|((unsigned)hi<<8))==v;
}
static bool upload_bsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+1u);
    if(!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
/* Live upload has an enclosing slot and saved MPR5, unlike the startup
 * bitmap callers. Each nested BSR retains its own exact return. */
bool theron_v1_native_main_init_us_upload_row_owns(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if(!b || !b->bound || !c || (c->p&0x28u) || b->mpr[0]!=0xffu ||
       b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
       b->mpr[6]!=0x6du || b->mpr[7]!=0u) return false;
    unsigned depth; uint16_t inner=0;
    if(c->pc>=0xb9c9u && c->pc<=0xba11u) depth=4;
    else if(c->pc>=0xb962u && c->pc<=0xb9a2u) { depth=6; inner=0xb9ca; }
    else if(c->pc>=0xb92cu && c->pc<=0xb939u) {
        if(upload_word(b,upload_st(c->sp,1),0xba05u)) { depth=6; inner=0xba05; }
        else { depth=8; inner=0xb977; }
    } else if(c->pc>=0xb93au && c->pc<=0xb945u) {
        if(upload_word(b,upload_st(c->sp,1),0xb9f0u)) { depth=6; inner=0xb9f0; }
        else { depth=8; inner=0xb98b; }
    }
    else return false;
    uint8_t v,slot,lo;
    if(inner && !upload_word(b,upload_st(c->sp,1),inner)) return false;
    if(depth==8 && !upload_word(b,upload_st(c->sp,3),0xb9ca)) return false;
    if(depth==6 && !upload_word(b,upload_st(c->sp,1),inner?inner:0xb9ca)) return false;
    if(!rd(b,upload_st(c->sp,depth-1u),&slot) || slot>=4u ||
       !rd(b,upload_st(c->sp,depth),&v) || v!=0x69u ||
       !upload_word(b,upload_st(c->sp,depth+1u),0x4627u) ||
       !upload_word(b,upload_st(c->sp,depth+3u),0xdb69u) ||
       !rd(b,upload_st(c->sp,depth+5u),&v) || v!=0x40u ||
       !rd(b,0x2001u,&lo) || (lo!=0x83u && lo!=0x8bu) ||
       !rd(b,0x2002u,&v) || v!=0xdbu) return false;
    return upload_word(b,0x2003u,0xb9adu) &&
        rd(b,(uint16_t)(0xdb00u+lo+3u),&v) && v==us_upload_offsets[slot];
}
/* The pixel writer has the $B9DD BSR frame above the live row's
 * saved pointer and slot. Qualify it independently of startup callers. */
bool theron_v1_native_main_init_us_upload_pixel_owns(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if(!b || !c || c->pc<0xba24u || c->pc>0xbaccu) return false;
    bool mask=c->pc>=0xba88u;
    if(mask && !upload_word(b,upload_st(c->sp,1),0xba72u)) return false;
    uint8_t depth=mask?2u:0u;
    if(!upload_word(b,upload_st(c->sp,depth+1u),0xb9ddu)) return false;
    TheronV1ColdCpu caller=*c;
    caller.pc=0xb9c9u; caller.sp=(uint8_t)(caller.sp+depth+2u);
    return theron_v1_native_main_init_us_upload_row_owns(b,&caller) &&
        match(b,0xba24,us_upload_pixel,sizeof us_upload_pixel) &&
        match(b,0xba14,us_upload_table,sizeof us_upload_table) &&
        match(b,0xba50,us_upload_loop,sizeof us_upload_loop) &&
        match(b,0xba88,us_upload_mask,sizeof us_upload_mask);
}
static bool us_upload_pixel_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !theron_v1_native_main_init_us_upload_pixel_owns(b,cpu)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
    switch(c.pc) {
    case 0xba24: case 0xba2a: case 0xba30: case 0xba36:
        if(!rd(b,(uint16_t)(0x2000u|us_upload_pixel[c.pc-0xba24u+1u]),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba26:
        if(!rd(b,0x20ba,&v)) return false;
        c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba28: case 0xba2e: case 0xba34: case 0xba3a: {
        bool take=c.pc==0xba28u || c.pc==0xba3au ? !(c.p&2u) : !(c.p&1u);
        int8_t delta=(int8_t)us_upload_pixel[c.pc-0xba24u+1u];
        c.pc+=2; if(take) { c.pc=(uint16_t)(c.pc+delta); n=4; } else n=2; break;
    }
    case 0xba2c: case 0xba32: {
        uint8_t imm=us_upload_pixel[c.pc-0xba24u+1u];
        c.p=(uint8_t)((c.p&~1u)|(c.a>=imm?1u:0u));
        nz(&c,(uint8_t)(c.a-imm)); c.pc+=2; n=2; break;
    }
    case 0xba38:
        if(!rd(b,0x20a7,&v) || !wr(b,0x20a7,(uint8_t)(v|1u))) return false;
        c.pc+=2; n=7; break;
    case 0xba3c: c.p|=4u; ++c.pc; n=2; break;
    case 0xba3d: case 0xba46:
        if(!wr(b,0x0000u,us_upload_pixel[c.pc-0xba24u+1u])) return false;
        c.pc+=2; n=4; break;
    case 0xba4f: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    /* $BA3F/$BA48 are clocked transfers. $BA50 continues the pixel loop.
     * The $BA73 shortcut requires its own transfer/restore owner. */
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static void upload_cmp(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v?1u:0u)); nz(c,(uint8_t)(c->a-v));
}
static bool us_upload_pixel_loop_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !theron_v1_native_main_init_us_upload_pixel_owns(b,cpu)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t base=0xba50u;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    uint8_t v;
    switch(off) {
    case 0: if (!rd(b,0x20b1,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
    case 2:
        if (c.x>=8 || !rd(b,(uint16_t)(0xba14u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 5: case 9: case 27: case 31:
        if (!wr(b,(off==5 || off==27)?0x20a9:0x20a8,c.a)) return false;
        c.pc+=2; n=4; break;
    case 7: case 29: c.a^=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 11: if (!rd(b,0x20b1,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 13: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 14: {
        if (!rd(b,0x20ad,&v)) return false;
        unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t r=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u)|((~(c.a^v)&(c.a^r)&0x80u)?0x40u:0u));
        c.a=r; nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 16: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 17: upload_cmp(&c,8u); c.pc+=2; n=2; break;
    case 19: if (c.p&1u) { c.pc=(uint16_t)(base+33u); n=4; }
             else { c.pc+=2; n=2; } break;
    case 21: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 22:
        if (c.x>=8 || !rd(b,(uint16_t)(0xba1cu+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 25:
        if (!rd(b,0x20a9,&v)) return false;
        c.a&=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 33: {
        uint16_t raw=(uint16_t)(c.pc+1u);
        if (!wr(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(raw>>8))) return false;
        --c.sp;
        if (!wr(b,(uint16_t)(0x2100u|c.sp),(uint8_t)raw)) return false;
        --c.sp; c.pc=(uint16_t)(base+56u); n=8; break;
    }
    case 35: c.p|=4u; ++c.pc; n=2; break; /* SEI */
    case 36: case 45: /* ST0, dedicated VDC register select */
        if (!b->storage.write_other ||
            !b->storage.write_other(b->storage.other_context,0x1fe000u,off==36?0:2))
            return false;
        c.pc+=2; n=4; break;
    case 54: c.p&=(uint8_t)~4u; ++c.pc; n=2; break; /* CLI */
    case 55: {
        uint8_t lo,hi;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=0xb9ddu) return false;
        c.sp=(uint8_t)(c.sp+2u); c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_upload_pixel_mask_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !theron_v1_native_main_init_us_upload_pixel_owns(b,cpu)) return false;
    unsigned q=(unsigned)(cpu->pc-0x83u);
    if(q<0xba05u || q>0xba49u) return false;
    const uint8_t *code=us_upload_mask+(q-0xba05u);
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v=0;
#define NEED(x) do { if(!(x)) return false; } while(0)
#define ZR(a) NEED(rd(b,(uint16_t)(0x2000u|(uint8_t)(a)),&v))
#define ZW(a,x) NEED(wr(b,(uint16_t)(0x2000u|(uint8_t)(a)),(x)))
    switch(q) {
    case 0xba05: case 0xba09: ZR(code[1]); c.a=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba0e: upload_cmp(&c,code[1]); c.pc+=2; n=2; break;
    case 0xba10: c.pc+=2; if(!(c.p&1u)) { c.pc=(uint16_t)(c.pc+(int8_t)code[1]); n=4; } else n=2; break;
    case 0xba14: c.p|=1u; ++c.pc; n=2; break;
    case 0xba07:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xba08: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xba0b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xba0c: ZR(code[1]); adc(&c,v); c.pc+=2; n=4; break;
    case 0xba12: c.a=code[1]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xba15: {
        ZR(code[1]); uint8_t a=c.a; unsigned sub=(unsigned)v+((c.p&1u)?0u:1u);
        c.a=(uint8_t)(a-sub);
        c.p=(uint8_t)((c.p&~0x41u)|(a>=sub?1u:0u)|
            (((a^v)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xba17: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xba18: case 0xba23: case 0xba2e: case 0xba39:
        ZR((uint8_t)(code[1]+c.x)); c.a=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba1a: case 0xba25: case 0xba30: case 0xba3b:
        ZR(code[1]); c.a&=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba1c: case 0xba27: case 0xba32: case 0xba3d: {
        unsigned bit=(q-0xba1cu)/0xbu; ZR(code[1]); c.pc+=3;
        if (!(v&(1u<<bit))) { c.pc=(uint16_t)(c.pc+(int8_t)code[2]); n=8; } else n=6;
        break;
    }
    case 0xba1f: case 0xba2a: case 0xba35: case 0xba40:
        ZR(code[1]); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xba21: case 0xba2c: case 0xba37: case 0xba42:
        ZW((uint8_t)(code[1]+c.x),c.a); c.pc+=2; n=4; break;
    case 0xba44: case 0xba45: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xba46: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xba47:
        c.pc+=2; if (!(c.p&2u)) { c.pc=(uint16_t)(c.pc+(int8_t)code[1]); n=4; } else n=2; break;
    case 0xba49:
        NEED(rts(b,&c) && c.pc==0xba73u); n=7; break;
    default: return false;
    }
#undef ZW
#undef ZR
#undef NEED
    *cpu=c; *cycles=n; return true;
}
static bool us_upload_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !theron_v1_native_main_init_us_upload_row_owns(b,cpu) ||
       !match(b,0xb9de,us_upload_post,sizeof us_upload_post) ||
       !match(b,0xba08,us_upload_empty,sizeof us_upload_empty)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
    switch(c.pc) {
    case 0xb9de: case 0xb9f3:
        if(!rd(b,c.pc==0xb9deu?0x20adu:0x20b8u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xb9e0: case 0xb9f5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xb9e1: case 0xb9f6:
        if(!rd(b,c.pc==0xb9e1u?0x20b1u:0x20bau,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0xb9e3: case 0xb9f8: c.p|=1u; ++c.pc; n=2; break;
    case 0xb9e4: case 0xb9f9:
        adc(&c,(uint8_t)~8u); c.pc+=2; n=2; break;
    case 0xb9e6: case 0xb9fb:
        if(!(c.p&1u)) { c.pc=c.pc==0xb9e6u?0xb9f3u:0xba08u; n=4; }
        else { c.pc+=2; n=2; } break;
    case 0xb9e8: case 0xb9fd:
        if(c.p&2u) { c.pc=c.pc==0xb9e8u?0xb9f3u:0xba08u; n=4; }
        else { c.pc+=2; n=2; } break;
    case 0xb9ea: case 0xb9ff:
        if(!wr(b,c.pc==0xb9eau?0x20adu:0x20b8u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xb9ec: case 0xba01:
        if(!wr(b,c.pc==0xb9ecu?0x20b1u:0x20bau,0)) return false;
        c.pc+=2; n=4; break;
    case 0xb9ee: case 0xba03:
        if(!call(b,&c,c.pc==0xb9eeu?0xb93au:0xb92cu)) return false;
        n=7; break;
    case 0xb9f1: case 0xba06:
        c.pc=c.pc==0xb9f1u?0xb9dcu:0xb9cbu; n=4; break;
    case 0xba0f: c.a=6u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xba11: c.pc=0x59a5u; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static bool us_upload_restore_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || !b || !cpu || (cpu->p&0x28u) || b->mpr[2]!=0x68u ||
       b->mpr[5]!=0x70u || b->mpr[6]!=0x6du ||
       !match(b,0x59a5,us_upload_restore,sizeof us_upload_restore)) return false;
    TheronV1ColdCpu c=*cpu; unsigned off=c.pc-0x59a5u,depth;
    switch(off) {
    case 0: case 1: case 3: case 5: case 9: case 11: case 13: depth=4; break;
    case 14: case 16: depth=3; break;
    case 17: case 19: depth=2; break;
    default: return false;
    }
    uint8_t slot,v,lo,hi;
    if(!rd(b,upload_st(c.sp,depth-1u),&slot) || slot>=4u ||
       !rd(b,upload_st(c.sp,depth),&v) || v!=0x69u ||
       !upload_word(b,upload_st(c.sp,depth+1u),0x4627u) ||
       !upload_word(b,upload_st(c.sp,depth+3u),0xdb69u) ||
       !rd(b,upload_st(c.sp,depth+5u),&v) || v!=0x40u ||
       !rd(b,0xdb86,&v) || v!=us_upload_offsets[slot] ||
       !rd(b,0xdb8e,&v) || v!=us_upload_offsets[slot]) return false;
    if(off<=3u) {
        if(!rd(b,0x2001,&lo) || (lo!=0x83u && lo!=0x8bu) ||
           !rd(b,0x2002,&hi) || hi!=0xdbu ||
           !upload_word(b,0x2003u,0xb9adu)) return false;
    } else {
        if(!rd(b,0x2003,&lo) || (lo!=0x89u && lo!=0x91u)) return false;
        if(off>=13u && (!rd(b,0x2004,&hi) || hi!=0xdbu)) return false;
        if(off<=13u && (!rd(b,0x2001,&v) || v!=(uint8_t)(lo-6u) ||
           !rd(b,0x2002,&v) || v!=0xdbu)) return false;
    }
    unsigned n=0;
    switch(off) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1:
        if(!rd(b,0x2001,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 3:
        if(!wr(b,0x2003,c.a)) return false;
        c.pc+=2; n=4; break;
    case 5:
        if(c.p&1u) return false; /* Neither authenticated caller crosses a page. */
        c.pc+=4; n=4; break;
    case 9:
        if(!rd(b,0x2002,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 11:
        if(!wr(b,0x2004,c.a)) return false;
        c.pc+=2; n=4; break;
    case 13: case 16:
        if(!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 14: case 17:
        if(!wr(b,off==14u?0x2001u:0x2002u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 19:
        if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) || hi!=0xdbu ||
           (lo!=0x89u && lo!=0x91u)) return false;
        c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static bool us_upload_row_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t caller[]={0x44,0x97,0x64,0xa7,0xa5,0xbb,0x85,0xb1,
  0xa5,0xb9,0x85,0xad,0x73,0xaa,0x20,0xb4,0x20,2,0,0x44,0x46};
 static const uint8_t row[]={0xa6,0xb6,0xbd,0x4a,0x48,0x85,0xaa,0xbd,0x4b,0x48,
  0x85,0xab,0xa5,0xba,0x4a,0x4a,0x4a,0xa8,0xf0,5,0x44,0xb4,0x88,0xd0,0xfb,
  0x73,0xaa,0x20,0xb4,0x20,2,0,0xa5,0xbb,0x4a,0x4a,0x4a,0xa8,0xf0,0x0c,
  0x44,0xae,0x88,0xd0,0xfb,0x73,0xb4,0x20,0xaa,0x20,2,0,0xa5,0xba,0x29,7,
  0x85,0xba,0xa5,0xbb,0x29,7,0x85,0xbb,0x60};
 static const uint8_t inc[]={0xa5,0xaa,0x18,0x65,0xb2,0x85,0xaa,0xa5,0xab,
  0x65,0xb3,0x85,0xab,0x60};
 static const uint8_t stride[]={0xa5,0xb4,0x18,0x69,0x10,0x85,0xb4,0x90,2,0xe6,0xb5,0x60};
 if(!cycles || !theron_v1_native_main_init_us_upload_row_owns(b,cpu)) return false;
 const uint8_t *code; uint16_t base; unsigned size;
 if(cpu->pc>=0xb9c9 && cpu->pc<=0xb9dd) { code=caller;base=0xb9c9;size=sizeof caller; }
 else if(cpu->pc>=0xb962 && cpu->pc<=0xb9a2) { code=row;base=0xb962;size=sizeof row; }
 else if(cpu->pc>=0xb92c && cpu->pc<=0xb939) { code=inc;base=0xb92c;size=sizeof inc; }
 else { code=stride;base=0xb93a;size=sizeof stride; }
 if(!match(b,base,code,size)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 switch(c.pc) {
 case 0xb9c9: if(!upload_bsr(b,&c,0xb962)) return false; n=8; break;
 case 0xb9cb: if(!wr(b,0x20a7,0)) return false; c.pc+=2; n=4; break;
 case 0xb9cd: case 0xb9d1:
  if(!rd(b,c.pc==0xb9cd?0x20bb:0x20b9,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb9cf: case 0xb9d3:
  if(!wr(b,c.pc==0xb9cf?0x20b1:0x20ad,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb9d5: case 0xb97b: case 0xb98f: return false; /* clocked TII */
 case 0xb962:
  if(!rd(b,0x20b6,&c.x)) return false;
  nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xb964: case 0xb969:
  if(!rd(b,(uint16_t)((c.pc==0xb964?0x484au:0x484bu)+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xb967: case 0xb96c: case 0xb931: case 0xb937: case 0xb93f:
  if(!wr(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb96e: case 0xb982: case 0xb92c: case 0xb933: case 0xb93a:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb970: case 0xb971: case 0xb972: case 0xb984: case 0xb985: case 0xb986:
  c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xb973: case 0xb987: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb974: case 0xb988:
  c.pc+=2; if(c.p&2u) { c.pc=(uint16_t)(c.pc+(c.pc==0xb976?5u:12u)); n=4; } else n=2; break;
 case 0xb976: case 0xb98a:
  if(!upload_bsr(b,&c,c.pc==0xb976?0xb92c:0xb93a)) return false;
  n=8; break;
 case 0xb978: case 0xb98c: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 0xb979: case 0xb98d:
  c.pc+=2; if(!(c.p&2u)) { c.pc-=5; n=4; } else n=2; break;
 case 0xb92e: case 0xb93c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xb92f: case 0xb935:
  if(!rd(b,(uint16_t)(0x2000u|code[c.pc-base+1u]),&v)) return false;
  adc(&c,v); c.pc+=2; n=4; break;
 case 0xb93d: adc(&c,0x10); c.pc+=2; n=2; break;
 case 0xb941:
  c.pc+=2; if(!(c.p&1u)) { c.pc+=2; n=4; } else n=2; break;
 case 0xb943:
  if(!rd(b,0x20b5,&v)) return false;
  ++v;
  if(!wr(b,0x20b5,v)) return false;
  nz(&c,v); c.pc+=2; n=6; break;
 case 0xb939: case 0xb945: {
  uint16_t want=c.pc==0xb939?0xb977u:0xb98bu;
  if((!upload_word(b,upload_st(c.sp,1),want) &&
      !(c.pc==0xb945 && upload_word(b,upload_st(c.sp,1),0xb9f0)) &&
      !(c.pc==0xb939 && upload_word(b,upload_st(c.sp,1),0xba05)) &&
      !(c.pc==0xb945 && upload_word(b,upload_st(c.sp,1),0xbb64)) &&
      !(c.pc==0xb939 && upload_word(b,upload_st(c.sp,1),0xbbfd))) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 }
 case 0xb996: case 0xb99c:
  if(!rd(b,c.pc==0xb996?0x20ba:0x20bb,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xb998: case 0xb99e: c.a&=7; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xb99a: case 0xb9a0:
  if(!wr(b,c.pc==0xb99a?0x20ba:0x20bb,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xb9a2:
  if((!upload_word(b,upload_st(c.sp,1),0xb9ca) && !upload_word(b,upload_st(c.sp,1),0xbb4a) &&
      !upload_word(b,upload_st(c.sp,1),0xbbe8)) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

TheronV1NativeMainInitResult theron_v1_native_main_init_step(
    const TheronV1NativeMainInitSource *s,TheronV1NativeMainInit *state,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
#define NEED(x) do { if(!(x)) return THERON_MAIN_INIT_INVALID; } while(0)
    NEED(s && s->tag==TAG && state && b && b->bound && cpu && cycles &&
        !(cpu->p&0x28u) && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && b->mpr[7]==0);
    TheronV1ColdCpu c=*cpu;
    TheronV1NativeMainInit f=*state;
    unsigned n=0;
    uint8_t v,lo,hi;
    TheronV1NativeMainInitResult result=THERON_MAIN_INIT_STEP;
    if(s->wrapper_pc==0x45e3u && f.target==0xc29au &&
        ((c.pc>=0x5c02u && c.pc<=0x5c74u) ||
         (c.pc>=0x525eu && c.pc<=0x530cu) ||
         (c.pc>=0x51cau && c.pc<=0x51d3u) ||
         (c.pc>=0x5147u && c.pc<=0x517du) ||
         (c.pc>=0x5111u && c.pc<=0x5117u) ||
         (c.pc>=0x44edu && c.pc<=0x44f6u) ||
         (c.pc>=0x59bbu && c.pc<=0x5a44u))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u);
        if(c.pc>=0x5c02u && c.pc<=0x5c74u)
            NEED(pair_type_top(b,&c,&n));
        else if(c.pc>=0x44edu && c.pc<=0x44f6u) {
            unsigned mo=c.pc-0x44edu;
            unsigned pushed=mo==0u || mo==9u?0u:mo==1u || mo==8u?1u:2u;
            if(pair_stack(b,c.sp,pushed+1u,0x5c12u)) {
                NEED(pair_map(b,&c) && pair_stack(b,c.sp,pushed+4u,0x5b80u) &&
                    pair_root(b,c.sp,pushed+7u) && match(b,0x5c02,pair_type_code,sizeof pair_type_code) &&
                    match(b,0x44ed,us_pair_mapper,sizeof us_pair_mapper) &&
                    pair_type_builder_step(b,&c,&n));
            } else NEED(pair_type_nested(b,&c,&n) || us_inline_pair_child_step(b,&c,&n));
        } else if(c.pc>=0x5111u && c.pc<=0x5117u)
            NEED(pair_type_nested(b,&c,&n) || us_inline_pair_child_step(b,&c,&n));
        else NEED(pair_type_nested(b,&c,&n));
    } else if ((c.pc>=0xc877u && c.pc<0xc8ecu) ||
        (c.pc>=(s->wrapper_pc==0x45ddu?0x532cu:0x5331u) &&
         c.pc<=(s->wrapper_pc==0x45ddu?0x5331u:0x5336u)) ||
        (c.pc>=0x5d91u && c.pc<=0x5d98u)) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t index=(uint16_t)(jp?0x532cu:0x5331u);
        uint16_t bridge=(uint16_t)(jp?0x5d91u:0x5d93u);
        bool idx=c.pc>=index && c.pc<index+sizeof s->index_prepare;
        bool br=c.pc>=bridge && c.pc<bridge+sizeof s->visibility_bridge;
        NEED(idx || br || (c.pc>=0xc877u && c.pc<0xc8ecu));
        uint16_t base=idx ? index : br ? bridge : 0xc877u;
        const uint8_t *src=idx ? s->index_prepare : br ? s->visibility_bridge : s->visibility_post;
        size_t len=idx ? sizeof s->index_prepare : br ? sizeof s->visibility_bridge : sizeof s->visibility_post;
        NEED(f.active && b->mpr[6]==0x6eu && match(b,base,src,len));
        unsigned off=c.pc-base;
        uint8_t op=src[off], arg=off+1u<len ? src[off+1u] : 0;
        uint16_t addr=off+2u<len ? (uint16_t)(arg|((unsigned)src[off+2u]<<8)) : 0;
        if(idx) {
            switch(off) {
            case 0: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
            case 2: NEED(call(b,&c,jp?0x51c5u:0x51cau));
                f.external_resume_pc=(uint16_t)(index+5u); n=7;
                result=THERON_MAIN_INIT_FAR_CHILD; break;
            case 5: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else if(br) {
            switch(off) {
            case 0:
                NEED(!f.inner); f.inner=true; f.inner_saved_mpr=b->mpr[6];
                NEED(call(b,&c,s->wrapper_pc)); n=7;
                f.external_resume_pc=(uint16_t)(bridge+5u); result=THERON_MAIN_INIT_FAR_CHILD; break;
            case 5: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(c.pc) {
            case 0xc877: case 0xc879: case 0xc87b: case 0xc87e: case 0xc87f:
            case 0xc882: case 0xc884: case 0xc886: case 0xc888: case 0xc88a:
            case 0xc88d: case 0xc88e: case 0xc890: case 0xc892: case 0xc893:
            case 0xc895: case 0xc897: case 0xc899: case 0xc89b: case 0xc89d:
            case 0xc89f: case 0xc8a1: case 0xc8a3: case 0xc8a8: case 0xc8aa:
            case 0xc8b1: case 0xc8b6: case 0xc8b9: case 0xc8bb: case 0xc8bd:
            case 0xc8bf: case 0xc8c0: case 0xc8c7: case 0xc8ca: case 0xc8cc:
            case 0xc8ce: case 0xc8d0: case 0xc8d2: case 0xc8d4: case 0xc8d5:
            case 0xc8d7: case 0xc8d9: case 0xc8db: case 0xc8dd: case 0xc8e4:
            case 0xc8e6: case 0xc8e9: case 0xc8eb: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
            switch(op) {
            case 0xc9: {
                c.p=(uint8_t)((c.p&~1u)|(c.a>=arg)); nz(&c,(uint8_t)(c.a-arg));
                c.pc+=2; n=2; break;
            }
            case 0xf0: case 0xd0: case 0x80: {
                bool take=op==0x80 || (op==0xf0 ? !!(c.p&2u) : !(c.p&2u));
                c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
            }
            case 0x20: {
                uint16_t target=c.pc==0xc87bu ? index : c.pc==0xc87fu ? bridge :
                    c.pc==0xc88au ? (jp?0x5104u:0x5109u) :
                    c.pc==0xc8c7u ? (jp?0x5179u:0x517eu) : s->wrapper_pc;
                NEED(addr==target);
                if(target==s->wrapper_pc) {
                    NEED(!f.inner); f.inner=true; f.inner_saved_mpr=b->mpr[6];
                }
                NEED(call(b,&c,target)); n=7; result=THERON_MAIN_INIT_FAR_CHILD;
                f.external_resume_pc=target==s->wrapper_pc ?
                    (off==0x2cu ? 0xc8a8u : 0xc8b6u) :
                    (uint16_t)(base+off+3u);
                break;
            }
            case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
            case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
            case 0xa0: c.y=arg; nz(&c,c.y); c.pc+=2; n=2; break;
            case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; n=2; break;
            case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0xa5: case 0xa6: case 0xa4:
                NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
                if(op==0xa5) c.a=v; else if(op==0xa6) c.x=v; else c.y=v;
                nz(&c,v); c.pc+=2; n=4; break;
            case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
            case 0x84: NEED(wr(b,(uint16_t)(0x2000u|arg),c.y)); c.pc+=2; n=4; break;
            case 0xb1: {
                uint8_t l,h;
                NEED(rd(b,(uint16_t)(0x2000u|arg),&l) &&
                    rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+1u)),&h) &&
                    rd(b,(uint16_t)((l|((unsigned)h<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; break;
            }
            case 0xb5:
                NEED(rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+c.x)),&c.a));
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
            case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
            case 0x64: NEED(wr(b,(uint16_t)(0x2000u|arg),0)); c.pc+=2; n=4; break;
            case 0x73: {
                NEED(off+7u<=len);
                uint16_t dst=(uint16_t)(src[off+3u]|((unsigned)src[off+4u]<<8));
                unsigned count=src[off+5u]|((unsigned)src[off+6u]<<8);
                NEED(count==2u || count==4u);
                NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
                for(unsigned i=0;i<count;i++) {
                    NEED(rd(b,(uint16_t)(addr+i),&v)); NEED(wr(b,(uint16_t)(dst+i),v));
                }
                NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
                c.pc+=7; n=17+6*count; break;
            }
            case 0x8d: NEED(wr(b,addr,c.a)); c.pc+=3; n=5; break;
            case 0xad: NEED(rd(b,addr,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
            case 0x4c: c.pc=addr; n=4; break;
            case 0x60: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if ((c.pc>=0xc7bfu && c.pc<0xc7d4u) ||
        (c.pc>=0xc804u && c.pc<0xc877u)) {
        bool join=c.pc>=0xc804u;
        uint16_t base=join ? 0xc804u : 0xc7bfu;
        const uint8_t *src=join ? s->visibility_join : s->visibility_after;
        size_t len=join ? sizeof s->visibility_join : sizeof s->visibility_after;
        NEED(f.active && b->mpr[6]==0x6eu && match(b,base,src,len));
        unsigned off=c.pc-base;
        uint8_t op=src[off], arg=off+1u<len ? src[off+1u] : 0;
        uint16_t addr=off+2u<len ? (uint16_t)(arg|((unsigned)src[off+2u]<<8)) : 0;
        switch(c.pc) {
        case 0xc7bf: case 0xc7c0: case 0xc7c2: case 0xc7c4: case 0xc7c5:
        case 0xc7c6: case 0xc7c8: case 0xc7c9: case 0xc7cb: case 0xc7cd:
        case 0xc7cf: case 0xc7d1: case 0xc7d3:
        case 0xc804: case 0xc806: case 0xc807: case 0xc809: case 0xc80b:
        case 0xc812: case 0xc814: case 0xc815: case 0xc816: case 0xc818:
        case 0xc819: case 0xc81b: case 0xc81e: case 0xc820: case 0xc822:
        case 0xc824: case 0xc825: case 0xc826: case 0xc828: case 0xc829:
        case 0xc82b: case 0xc82e: case 0xc830: case 0xc832: case 0xc834:
        case 0xc836: case 0xc838: case 0xc839: case 0xc83a: case 0xc83c:
        case 0xc83d: case 0xc840: case 0xc842: case 0xc844: case 0xc846:
        case 0xc848: case 0xc849: case 0xc84a: case 0xc84c: case 0xc84d:
        case 0xc850: case 0xc852: case 0xc854: case 0xc856: case 0xc858:
        case 0xc85a: case 0xc85c: case 0xc85e: case 0xc861: case 0xc863:
        case 0xc865: case 0xc867: case 0xc869: case 0xc86b: case 0xc86d:
        case 0xc874: break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        switch(op) {
        case 0xfa: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xf0: case 0xd0: case 0x90: case 0xb0: {
            bool take=op==0xf0 ? !!(c.p&2u) : op==0xd0 ? !(c.p&2u) :
                op==0x90 ? !(c.p&1u) : !!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa5: case 0xa6: case 0xa4:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            if(op==0xa5) c.a=v; else if(op==0xa6) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0xb5:
            NEED(rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+c.x)),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x95:
            NEED(wr(b,(uint16_t)(0x2000u|(uint8_t)(arg+c.x)),c.a));
            c.pc+=2; n=4; break;
        case 0xb9: NEED(rd(b,(uint16_t)(addr+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x99: NEED(wr(b,(uint16_t)(addr+c.y),c.a)); c.pc+=3; n=5; break;
        case 0xe6: NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); ++v;
            NEED(wr(b,(uint16_t)(0x2000u|arg),v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xe0: case 0xc9: {
            uint8_t q=op==0xe0 ? c.x : c.a;
            c.p=(uint8_t)((c.p&~1u)|(q>=arg)); nz(&c,(uint8_t)(q-arg));
            c.pc+=2; n=2; break;
        }
        case 0x73: case 0xf3: {
            NEED(off+7u<=len);
            unsigned count=src[off+5u]|((unsigned)src[off+6u]<<8);
            uint16_t dst=(uint16_t)(src[off+3u]|((unsigned)src[off+4u]<<8));
            NEED((op==0x73 && count==2u) || (op==0xf3 && count==4u));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<count;i++) {
                NEED(rd(b,(uint16_t)(addr+(op==0xf3 ? (i&1u) : i)),&v));
                NEED(wr(b,(uint16_t)(dst+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=17+6*count; break;
        }
        case 0x20: {
            uint16_t target=c.pc==0xc85eu ? (uint16_t)(s->wrapper_pc==0x45ddu?0x5034u:0x5039u) :
                c.pc==0xc874u ? (uint16_t)(s->wrapper_pc==0x45ddu?0x510cu:0x5111u) : 0;
            NEED(target && addr==target);
            NEED(call(b,&c,target)); f.external_resume_pc=target==0x5034u || target==0x5039u ? 0xc861u : 0xc877u;
            n=7; result=THERON_MAIN_INIT_FAR_CHILD; break;
        }
        case 0x60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else
    if ((c.pc>=0xc7a6u && c.pc<0xc7bdu) || (c.pc>=0xc7f4u && c.pc<0xc802u)) {
        bool adj=c.pc>=0xc7f4u;
        uint16_t base=adj ? 0xc7f4u : 0xc7a6u;
        const uint8_t *src=adj ? s->visibility_adj : s->visibility_scan;
        size_t len=adj ? sizeof s->visibility_adj : sizeof s->visibility_scan;
        NEED(f.active && b->mpr[6]==0x6eu && match(b,base,src,len));
        unsigned off=c.pc-base;
        if(adj) {
            switch(off) {
            case 0:
                NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
                for(unsigned i=0;i<2;i++) {
                    NEED(rd(b,(uint16_t)(0x20b6u+i),&v));
                    NEED(wr(b,(uint16_t)(0x2045u+i),v));
                }
                NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
                c.pc+=7; n=29; break;
            case 7: case 9:
                NEED(rd(b,(uint16_t)(0x2000u|src[off+1]),&v));
                if(off==7) c.x=v; else c.y=v;
                nz(&c,v); c.pc+=2; n=4; break;
            case 11: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else switch(off) {
        case 0: c.x=0; ++c.pc; n=2; break;
        case 1: NEED(wr(b,0x20ac,0)); c.pc+=2; n=4; break;
        case 3: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 4: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 6: adc(&c,src[off+1]); c.pc+=2; n=2; break;
        case 8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 9: case 14: {
            uint8_t lo,hi;
            NEED(rd(b,0x205d,&lo) && rd(b,0x205e,&hi) &&
                rd(b,(uint16_t)(((unsigned)hi<<8|lo)+c.y),&v));
            if(off==9) c.a=v; else c.a|=v;
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 11: NEED(rd(b,0x20ac,&v)); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        case 13: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 16: NEED(wr(b,0x20ac,c.a)); c.pc+=2; n=4; break;
        case 18: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 19: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 20: break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        /* The two source JSRs use inline descriptors. Preserve the outer
         * wrapper's saved bank while the inner wrapper runs. */
        if((!adj && off==20u) || (adj && off==11u)) {
            NEED(!f.inner); f.inner=true; f.inner_saved_mpr=b->mpr[6];
            uint16_t resume=adj ? 0xc804u : 0xc7bfu;
            NEED(call(b,&c,s->wrapper_pc));
            f.external_resume_pc=resume; n=7; result=THERON_MAIN_INIT_FAR_CHILD;
        }
    } else if (c.pc>=0xc7d4u && c.pc<0xc7f4u) {
        NEED(f.active && b->mpr[6]==0x6eu &&
            match(b,0xc7d4,s->visibility_next,sizeof s->visibility_next));
        unsigned off=c.pc-0xc7d4u;
        uint8_t op=s->visibility_next[off];
        uint8_t arg=off+1u<sizeof s->visibility_next?s->visibility_next[off+1u]:0;
        switch(op) {
        case 0xff: {
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            int8_t rel=(int8_t)s->visibility_next[off+2u];
            bool take=!!(v&0x80u);
            c.pc=(uint16_t)(c.pc+3u+(take?rel:0)); n=take?8:6; break;
        }
        case 0xa5:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0x38: c.p|=1u; ++c.pc; n=2; break;
        case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xe5: case 0x65:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            adc(&c,op==0xe5?(uint8_t)~v:v); c.pc+=2; n=4; break;
        case 0x10: case 0xd0: {
            bool take=op==0x10 ? !(c.p&0x80u) : !(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0x49: c.a^=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc9:
            c.p=(uint8_t)((c.p&~1u)|(c.a>=arg)); nz(&c,(uint8_t)(c.a-arg));
            c.pc+=2; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        /* The adjacent path is still owned by the caller. */
        /* $C852 is owned by the visibility continuation. */
    } else if(c.pc>=0x5136u && c.pc<=0x5146u && b->mpr[2]==0x68u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t base=(uint16_t)(jp?0x5136u:0x513bu);
        NEED(f.active && b->mpr[6]==0x6eu && c.pc>=base &&
            match(b,base,s->sample_prepare,sizeof s->sample_prepare));
        unsigned off=c.pc-base;
        switch(off) {
        case 0: {
            uint16_t ret=(uint16_t)(base+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(jp?0x5142u:0x5147u);
            f.external_resume_pc=(uint16_t)(base+2u);
            n=8; result=THERON_MAIN_INIT_FAR_CHILD; break;
        }
        case 2: NEED(wr(b,0x205fu,c.a)); c.pc+=2; n=4; break;
        case 4:
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<2;i++) {
                NEED(rd(b,(uint16_t)(0x203au+i),&v));
                NEED(wr(b,(uint16_t)(0x205du+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        case 11: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if ((c.pc>=0xc761u && c.pc<0xc7a6u) ||
        (c.pc>=0x5b40u+(s->wrapper_pc==0x45e3u?2u:0u) &&
         c.pc<0x5b60u+(s->wrapper_pc==0x45e3u?2u:0u))) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t find=(uint16_t)(jp?0x5b40u:0x5b42u);
        bool slot=c.pc>=find && c.pc<find+32u;
        NEED(f.active && b->mpr[6]==0x6eu &&
            match(b,0xc761,s->visibility,sizeof s->visibility) &&
            (!slot || match(b,find,s->find_slot,sizeof s->find_slot)));
        unsigned off=slot ? (unsigned)(c.pc-find) : (unsigned)(c.pc-0xc761u);
        if(slot) {
            switch(off) {
            case 0: case 1: case 3: case 5: case 6: case 8: case 11:
            case 13: case 15: case 18: case 21: case 23: case 24:
            case 25: case 27: case 28: case 29: case 31: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(off) {
            case 0: case 4: case 6: case 8: case 10: case 12: case 19:
            case 21: case 28: case 30: case 32: case 34: case 36: case 38:
            case 40: case 42: case 44: case 45: case 46: case 49:
            case 51: case 52: case 53: case 55: case 56: case 58: case 60:
            case 62: case 64: case 66: break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
        uint8_t op=slot?s->find_slot[off]:s->visibility[off];
        uint8_t arg=slot ? (off+1u<sizeof s->find_slot?s->find_slot[off+1u]:0) :
            (off+1u<sizeof s->visibility?s->visibility[off+1u]:0);
        uint16_t addr=slot ? (off+2u<sizeof s->find_slot ? (uint16_t)(arg|((unsigned)s->find_slot[off+2u]<<8)) : 0) :
            (off+2u<sizeof s->visibility ? (uint16_t)(arg|((unsigned)s->visibility[off+2u]<<8)) : 0);
        if (!slot && off==0) {
            NEED(call(b,&c,jp?0x453a:0x4540)); n=7;
            f.external_resume_pc=0xc765; result=THERON_MAIN_INIT_FAR_CHILD;
        } else if (!slot && off==3) return THERON_MAIN_INIT_INVALID;
        else switch(op) {
        case 0x86: case 0x84: case 0x64:
            NEED(wr(b,(uint16_t)(0x2000u|arg),op==0x86?c.x:op==0x84?c.y:0));
            c.pc+=2; n=4; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0xa5: case 0xa6:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            if(op==0xa5) c.a=v; else c.x=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x82: c.x=0; ++c.pc; n=2; break;
        case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xda: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xfa: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x1a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc9: case 0xc5: case 0xe0:
            if(op==0xc5) NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); else v=arg;
            {uint8_t q=op==0xe0?c.x:c.a;
             c.p=(uint8_t)((c.p&~1u)|(q>=v)); nz(&c,(uint8_t)(q-v));}
            c.pc+=2; n=op==0xc5?4:2; break;
        case 0x80: case 0x90: case 0xd0: case 0xf0: case 0x30: case 0x10: {
            bool take=op==0x80 || (op==0x90 && !(c.p&1u)) ||
                (op==0xd0 && !(c.p&2u)) || (op==0xf0 && (c.p&2u)) ||
                (op==0x30 && (c.p&0x80u)) || (op==0x10 && !(c.p&0x80u));
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0xbd: case 0x1d:
            NEED(rd(b,(uint16_t)(addr+c.x),&v));
            if(op==0xbd) c.a=v; else c.a|=v;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x73: case 0xf3: {
            uint8_t q[7]; NEED(match(b,c.pc,slot?s->find_slot+off:s->visibility+off,7));
            const uint8_t *p=slot?s->find_slot+off:s->visibility+off;
            uint16_t dst=(uint16_t)(p[3]|((unsigned)p[4]<<8));
            unsigned len=p[5]|((unsigned)p[6]<<8);
            NEED((op==0x73 && len==2u) || (op==0xf3 && len==4u));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<len;i++) {
                NEED(rd(b,(uint16_t)(addr+(op==0xf3?(i&1u):i)),&v));
                NEED(wr(b,(uint16_t)(dst+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            (void)q; c.pc+=7; n=17+6*len; break;
        }
        case 0x20:
            if(c.pc==0xc7a3u) addr=(uint16_t)(jp?0x5136u:0x513bu);
            NEED(call(b,&c,addr)); n=7;
            if(addr!=find) { f.external_resume_pc=0xc7a6u; result=THERON_MAIN_INIT_FAR_CHILD; }
            break;
        case 0x60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }

    } else if (s->wrapper_pc==0x45ddu && f.inner && f.target==0xd0eau &&
               (c.pc==0xd1e8u || c.pc==0x5e3au ||
                (c.pc>=0x5981u && c.pc<=0x59a2u) ||
                (c.pc>=0x44fbu && c.pc<=0x4504u) ||
                (c.pc>=0x5e3du && c.pc<=0x5e4fu))) {
        unsigned used=0;
        if(c.pc==0xd1e8u)
            NEED(gr_jp_selected_caller_step(b,&c,&used));
        else NEED(gr_jp_selected_wrapper_step(b,&c,&used));
        n=used;
    } else if (s->wrapper_pc==0x45ddu && f.inner && f.target==0xd0eau &&
               ((c.pc>=0xa484u && c.pc<=0xa48au) ||
                (c.pc>=0xa421u && c.pc<=0xa47cu) ||
                (c.pc>=0xa407u && c.pc<=0xa414u))) {
        unsigned used=0;
        NEED(gr_jp_selected_tile_step(b,&c,&used)); n=used;
    } else if (s->wrapper_pc==0x45ddu && f.inner && f.target==0xd0eau &&
               c.pc==0x5e52u && c.sp==0xddu &&
               gr_jp_selected_extra_frame(b)) {
        NEED(call(b,&c,0xa48cu)); n=7;
        f.external_resume_pc=0x5e55u; result=THERON_MAIN_INIT_FAR_CHILD;
    } else if (f.inner && f.target==0xd0eau &&
               ((c.pc>=0xd0eau && c.pc<=0xd13eu) ||
                (c.pc>=(s->wrapper_pc==0x45ddu?0x5a74u:0x5a76u) &&
                 c.pc<=(s->wrapper_pc==0x45ddu?0x5abcu:0x5abeu)))) {
        unsigned used=0;
        NEED(theron_v1_native_selected_display_step(b,&c,&used,s->wrapper_pc==0x45ddu));
        n=used;
    } else if (f.target==0xd5c7u && c.pc>=0xd647u && c.pc<=0xd665u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint8_t bytes[sizeof nested_display_jp];
        nested_display_code(bytes,jp);
        NEED(f.active && !f.inner && b->mpr[6]==0x6eu &&
             match(b,0xd647,bytes,sizeof bytes));
        const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
        for(unsigned j=0;j<sizeof frame;j++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+j+1u)),&v) && v==frame[j]);
        switch(c.pc) {
        case 0xd647: NEED(wr(b,0xd668,c.x)); c.pc+=3; n=5; break;
        case 0xd64a: NEED(wr(b,0xd669,c.y)); c.pc+=3; n=5; break;
        case 0xd64d: NEED(rd(b,0x20b8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd64f: NEED(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
        case 0xd651: NEED(wr(b,0x208b,0)); c.pc+=2; n=4; break;
        case 0xd653:
            NEED(call(b,&c,s->wrapper_pc)); f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7; break;
        case 0xd658: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd659: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd65a: adc(&c,0xf3); c.pc+=2; n=2; break;
        case 0xd65c: NEED(wr(b,0xd66a,c.a)); c.pc+=3; n=5; break;
        case 0xd65f: c.a=0; /* CLA preserves flags */ ++c.pc; n=2; break;
        case 0xd660: adc(&c,0x27); c.pc+=2; n=2; break;
        case 0xd662: NEED(wr(b,0xd66b,c.a)); c.pc+=3; n=5; break;
        case 0xd665:
            NEED(call(b,&c,jp?0x5e3au:0x5e60u)); n=7;
            f.external_resume_pc=jp?0x5e3au:0x5e60u;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if (f.inner && f.target==0xc14au && b->mpr[6]==0x69u &&
               c.pc>=0xc14au && c.pc<=0xc187u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint8_t bytes[sizeof nested_present_jp];
        nested_present_code(bytes,jp);
        NEED(f.active && match(b,0xc14a,bytes,sizeof bytes));
        unsigned depth=c.pc==0xc14au?0u:2u;
        uint8_t frame[15]={jp?0x21:0x27,0x46,0x6e,0x46,0xd6,
            jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,0x7e,0x40};
        /* The inner far call saves the outer bank and its adjusted
         *  return. The inline copier adds the reverse frame. */
        if (depth) NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
            (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x4577u:0x457du));
        for (unsigned j=0;j<12;j++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+j+1u)),&v) && v==frame[j]);
        switch(c.pc) {
        case 0xc14a:
            NEED(call(b,&c,jp?0x453au:0x4540u)); n=7;
            f.external_resume_pc=0xc14eu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xc14e: NEED(wr(b,0x20bb,c.x)); c.pc+=2; n=4; break;
        case 0xc150: c.y=0x15; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc152: case 0xc158: {
            uint8_t q=bytes[c.pc-0xc14au+1u];
            c.p=(uint8_t)((c.p&~1u)|(c.a>=q)); nz(&c,(uint8_t)(c.a-q));
            c.pc+=2; n=2; break;
        }
        case 0xc154: case 0xc15a:
            c.pc=(uint16_t)(c.pc+2u+(!(c.p&1u)?bytes[c.pc-0xc14au+1u]:0u));
            n=!(c.p&1u)?4:2; break;
        case 0xc156: c.y=0x12; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc15c: c.y=0x0f; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc15e: NEED(wr(b,0x20ba,c.y)); c.pc+=2; n=4; break;
        case 0xc160: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc161: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xc162: adc(&c,3); c.pc+=2; n=2; break;
        case 0xc164: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
        case 0xc166: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc168: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc169:
            NEED(rd(b,0x20db,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xc16b: c.pc+=(c.p&2u)?2u:13u; n=(c.p&2u)?2:4; break;
        case 0xc16d: case 0xc178:
            NEED(call(b,&c,0xc1dfu)); n=7;
            /* The dispatcher consumes inline data; it owns the return. */
            f.external_resume_pc=0xc1dfu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xc173: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
        case 0xc174: c.y=0x0c; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc176: c.pc=0xc185; n=4; break;
        case 0xc17e: c.x=0; ++c.pc; n=2; break;
        case 0xc17f: case 0xc181:
            NEED(rd(b,0x20ba,&v)); --v; NEED(wr(b,0x20ba,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xc183: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xc185: NEED(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc187: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=0xc1dfu && c.pc<=0xc1fau) {
        /* $C1DF is reached in bank $6E here. Bank $69 uses the
         * same logical address for a different far gateway. */
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            match(b,0xc1df,s->clip_dispatch,sizeof s->clip_dispatch));
        unsigned off=c.pc-0xc1dfu;
        uint8_t op=s->clip_dispatch[off];
        uint8_t arg=s->clip_dispatch[off+1u];
        switch(c.pc) {
        case 0xc1df: case 0xc1e5: case 0xc1f0: case 0xc1f6:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc1e1: case 0xc1e3:
            NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0xc1e7: case 0xc1f2: case 0xc1f8:
            if(op==0xc5) NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); else v=arg;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=op==0xc5 ? 4 : 2; break;
        case 0xc1e9: case 0xc1f4: case 0xc1fa: {
            bool take=!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0));
            n=take ? 4 : 2; break;
        }
        case 0xc1eb: {
            NEED(rd(b,0x20b6u,&v)); bool take=!!(v&0x80u);
            c.pc=(uint16_t)(c.pc+3u+(take ? (int8_t)s->clip_dispatch[off+2u] : 0));
            n=take ? 8 : 6; break;
        }
        case 0xc1ee:
            NEED(rd(b,0x20aau,&v)); ++v; NEED(wr(b,0x20aau,v));
            nz(&c,v); c.pc+=2; n=6; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=(s->wrapper_pc==0x45ddu?0x51c5u:0x51cau) &&
        c.pc<(s->wrapper_pc==0x45ddu?0x51cfu:0x51d4u)) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t base=jp?0x51c5u:0x51cau;
        unsigned off=c.pc-base;
        unsigned depth=off==0u || off==7u || off==9u ? 0u : off==1u || off==6u ? 1u : 2u;
        const uint16_t raw[]={jp?0x5330u:0x5335u,jp?0x5333u:0x5338u,0xc230u};
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[2]==0x68u &&
            b->mpr[6]==0x6eu && match(b,base,s->index_child,sizeof s->index_child));
        for(unsigned j=0;j<3;j++) {
            uint8_t l,h;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u+2u*j)),&l) &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u+2u*j)),&h) &&
                (uint16_t)(l|((unsigned)h<<8))==raw[j]);
        }
        switch(off) {
        case 0: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 2:
            NEED(call(b,&c,jp?0x5142u:0x5147u)); n=7;
            f.external_resume_pc=(uint16_t)(base+5u);
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 5: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 6: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 7: {
            uint8_t lo,hi;
            NEED(rd(b,0x203au,&lo) && rd(b,0x203bu,&hi) &&
                rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 9: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==(s->wrapper_pc==0x45ddu?0x5332u:0x5337u)) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        NEED(c.pc==(s->wrapper_pc==0x45ddu?0x532cu:0x5331u));
    } else if(c.pc>=(s->wrapper_pc==0x45ddu?0x5334u:0x5339u) &&
        c.pc<(s->wrapper_pc==0x45ddu?0x5341u:0x5346u)) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t base=jp?0x5334u:0x5339u;
        uint16_t bridge=jp?0x5d91u:0x5d93u;
        uint8_t post[13];
        visibility_post_code(post,jp);
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[2]==0x68u &&
            b->mpr[6]==0x6eu && match(b,base,post,sizeof post) &&
            memcmp(s->index_post,(const uint8_t[]){0xa8,0x20,jp?0x91:0x93,0x5d},4)==0);
        if(c.pc==base) {
            c.y=c.a; nz(&c,c.y); ++c.pc; n=2;
        } else if(c.pc==base+1u) {
            NEED(call(b,&c,bridge)); n=7;
            f.external_resume_pc=(uint16_t)(base+4u);
            result=THERON_MAIN_INIT_FAR_CHILD;
        } else {
            unsigned off=c.pc-base;
            NEED(off<sizeof post);
            switch(off) {
            case 4: c.y=0x09; nz(&c,c.y); c.pc+=2; n=2; break;
            case 6:
                NEED(rd(b,0x20bc,&lo) && rd(b,0x20bd,&hi) &&
                    rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; break;
            case 8: c.a&=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
            case 10: case 11:
                c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
                nz(&c,c.a); ++c.pc; n=2; break;
            case 12: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if((c.pc>=0xc332u && c.pc<=0xc346u) || c.pc==0xc3e3u ||
        c.pc==0xc3e5u || c.pc==0xc3f9u) {
        const uint8_t select[]={0xc9,0x40,0xd0,0x0e,0xa5,0xab,0xd0,0x0a,
            0x8a,0x29,0x08,0xf0,0x05,0x8a,0x29,0x01,0xf0,0x03,0x4c,0xe3,0xc3};
        const uint8_t classify[]={0xc9,0x60,0xd0,0x12};
        const uint8_t exit[]={0x4c,0x46,0xc4};
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            match(b,0xc332u,select,sizeof select) &&
            match(b,0xc3e3u,classify,sizeof classify) && match(b,0xc3f9u,exit,sizeof exit));
        switch(c.pc) {
        case 0xc332: case 0xc3e3: {
            uint8_t arg=c.pc==0xc332u?0x40u:0x60u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=arg)); nz(&c,(uint8_t)(c.a-arg));
            c.pc+=2; n=2; break;
        }
        case 0xc334: case 0xc338: case 0xc33d: case 0xc342: case 0xc3e5: {
            bool beq=c.pc==0xc33du || c.pc==0xc342u;
            bool take=beq ? !!(c.p&2u) : !(c.p&2u);
            uint8_t arg=c.pc==0xc3e5u ? 0x12u :
                select[c.pc-0xc332u+1u];
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0xc336: NEED(rd(b,0x20ab,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc33a: case 0xc33f: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc33b: case 0xc340:
            c.a&=select[c.pc-0xc332u+1u]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc344: c.pc=0xc3e3u; n=4; break;
        case 0xc3f9: c.pc=0xc446u; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0xc446u || c.pc==0xc448u || c.pc==0xc44au ||
        c.pc==0xc48bu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[2]==0x68u &&
            b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        if(c.pc==0xc14eu) {
            /* The $C48B JSR leaves the $C48D return above the scene frame. */
            f.external_resume_pc=0xc48eu;
        }
    } else if((c.pc>=0xc242u && c.pc<=0xc256u) || c.pc==0xc25bu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
    } else if(c.pc>=0xc203u && c.pc<=0xc23fu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu);
        uint16_t pc=c.pc;
        NEED(theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        if(pc==0xc22eu || pc==0xc23fu) {
            f.external_resume_pc=(uint16_t)(pc+3u);
            result=THERON_MAIN_INIT_FAR_CHILD;
        }
    } else if(c.pc>=0xc141u && c.pc<0xc1dfu) {
        NEED(f.active && b->mpr[6]==0x6eu && match(b,0xc141,s->nested,sizeof s->nested));
        unsigned off=(unsigned)(c.pc-0xc141u);
        uint8_t op=s->nested[off];
        uint8_t arg=off+1u<sizeof s->nested ? s->nested[off+1u] : 0;
        uint16_t addr=off+2u<sizeof s->nested ?
            (uint16_t)(arg|((unsigned)s->nested[off+2u]<<8)) : 0;
        /* Only source instruction boundaries in the $C141/$C16B call tree. */
        switch(c.pc) {
        case 0xc141: case 0xc145: case 0xc14c: case 0xc14e: case 0xc14f:
        case 0xc156: case 0xc157: case 0xc16b: case 0xc16d: case 0xc16f:
        case 0xc176: case 0xc178: case 0xc17a: case 0xc17c: case 0xc17e:
        case 0xc180: case 0xc182: case 0xc184: case 0xc186: case 0xc188:
        case 0xc18a: case 0xc18c: case 0xc18e: case 0xc190: case 0xc192:
        case 0xc194: case 0xc196: case 0xc199: case 0xc19b: case 0xc19e:
        case 0xc1a0: case 0xc1a3: case 0xc1a5: case 0xc1a8: case 0xc1aa:
        case 0xc1ac: case 0xc1ae: case 0xc1b0: case 0xc1b2: case 0xc1b4:
        case 0xc1b6: case 0xc1b8: case 0xc1ba: case 0xc1bc: case 0xc1be:
        case 0xc1c0: case 0xc1c3: case 0xc1ca: case 0xc1cc: case 0xc1ce:
        case 0xc1d1: case 0xc1d3: case 0xc1d5: case 0xc1d6: case 0xc1d9:
            break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        switch(op) {
        case 0x20: case 0x44: {
            uint16_t dest=op==0x20 ? addr : (uint16_t)(c.pc+2u+(int8_t)arg);
            uint16_t ret=(uint16_t)(c.pc+(op==0x20 ? 2u : 1u));
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=dest; n=op==0x20 ? 7 : 8;
            if (dest!=0xc16bu && dest!=0xc14eu) {
                f.external_resume_pc=(uint16_t)(ret+1u);
                if (off==0) f.external_resume_pc=0xc145;
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        }
        case 0x73: {
            unsigned len=(unsigned)s->nested[off+5u]|((unsigned)s->nested[off+6u]<<8);
            NEED(len==2u);
            uint16_t dst=(uint16_t)(s->nested[off+3u]|((unsigned)s->nested[off+4u]<<8));
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for (unsigned j=0;j<len;j++) {
                NEED(rd(b,(uint16_t)(addr+j),&v));
                NEED(wr(b,(uint16_t)(dst+j),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 0x08: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 0x28: NEED(pop(b,&c,&c.p)); ++c.pc; n=4; break;
        case 0x60: NEED(rts(b,&c)); n=7; break;
        case 0x64: NEED(wr(b,(uint16_t)(0x2000u|arg),0)); c.pc+=2; n=4; break;
        case 0x85: case 0x86: case 0x84:
            NEED(wr(b,(uint16_t)(0x2000u|arg),op==0x85 ? c.a : op==0x86 ? c.x : c.y));
            c.pc+=2; n=4; break;
        case 0xa5: case 0xa6: case 0xa4:
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            if (op==0xa5) c.a=v; else if (op==0xa6) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc9: case 0xc5:
            if (op==0xc9) v=arg; else NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=op==0xc9 ? 2 : 4; break;
        case 0xd0: case 0xf0: {
            bool take=op==0xd0 ? !(c.p&2u) : !!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take ? (int8_t)arg : 0)); n=take ? 4 : 2; break;
        }
        case 0xff: case 0x7f: {
            NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            bool take=op==0xff ? !!(v&0x80u) : !(v&0x80u);
            int8_t rel=(int8_t)s->nested[off+2u];
            c.pc=(uint16_t)(c.pc+3u+(take ? rel : 0)); n=take ? 8 : 6; break;
        }
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0x418au) {
        NEED(!f.active && b->mpr[6]!=0x6eu &&
            match(b,0x418a,s->startup_call,sizeof s->startup_call));
        f.active=true; f.startup=true; f.saved_mpr=b->mpr[6];
        NEED(call(b,&c,s->wrapper_pc)); n=7;
    } else if(f.startup && c.pc>=0xdd99u && c.pc<0xdd99u+sizeof s->startup_child) {
        NEED(f.active && b->mpr[6]==0x6eu &&
            match(b,0xdd99,s->startup_child,sizeof s->startup_child));
        unsigned off=c.pc-0xdd99u;
        if (off==0u || off==5u || off==10u || off==15u || off==20u) {
            c.a=s->startup_child[off+1u]; nz(&c,c.a); c.pc+=2; n=2;
        } else if (off==2u || off==7u || off==12u || off==17u || off==22u) {
            uint16_t addr=(uint16_t)(s->startup_child[off+1u]|((unsigned)s->startup_child[off+2u]<<8));
            NEED(wr(b,addr,c.a)); c.pc+=3; n=5;
        } else if (off==25u) {
            uint8_t lo,hi;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
                 lo==(uint8_t)(s->wrapper_pc+0x44u) &&
                 hi==(uint8_t)((s->wrapper_pc+0x44u)>>8) && rts(b,&c));
            n=7;
        } else return THERON_MAIN_INIT_INVALID;
    } else if(c.pc>=0x411f && c.pc<=0x413e) {
        NEED(match(b,0x411f,s->main,sizeof s->main));
        switch(c.pc-0x411f) {
        case 0: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 1: case 16: case 21: case 26:
            NEED(!f.active); f.active=true; f.saved_mpr=b->mpr[6];
            NEED(call(b,&c,s->wrapper_pc)); n=7; break;
        case 6: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 7: NEED(wr(b,0x203e,c.x)); c.pc+=2; n=4; break;
        case 9: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 11: NEED(wr(b,0x2029,c.a)); c.pc+=2; n=4; break;
        case 13: NEED(call(b,&c,s->palette_pc)); n=7; break;
        case 31: NEED(rts(b,&c)); n=7; result=THERON_MAIN_INIT_RETURN; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if((c.pc>=s->upload_pc && c.pc<s->upload_pc+sizeof s->upload) ||
              (c.pc>=s->writer_pc && c.pc<s->writer_pc+sizeof s->writer) ||
              (b->mpr[6]==0x6fu && c.pc>=s->draw_pc && c.pc<s->draw_pc+sizeof s->draw) ||
              (c.pc>=s->route_pc && c.pc<s->route_pc+sizeof s->route) ||
              (c.pc>=s->route_inner_pc && c.pc<s->route_inner_pc+sizeof s->route_inner)) {
        bool draw=c.pc>=s->draw_pc && c.pc<s->draw_pc+sizeof s->draw;
        bool route=c.pc>=s->route_pc && c.pc<s->route_pc+sizeof s->route;
        bool inner=c.pc>=s->route_inner_pc && c.pc<s->route_inner_pc+sizeof s->route_inner;
        bool writer=c.pc>=s->writer_pc && c.pc<s->writer_pc+sizeof s->writer;
        NEED(f.active && (draw ? b->mpr[6]==0x6f : (route || inner) ? b->mpr[2]==0x68 : b->mpr[6]==0x6d));
        const uint8_t *bytes=draw?s->draw:route?s->route:inner?s->route_inner:writer?s->writer:s->upload;
        uint16_t base=draw?s->draw_pc:route?s->route_pc:inner?s->route_inner_pc:writer?s->writer_pc:s->upload_pc;
        size_t length=draw?sizeof s->draw:route?sizeof s->route:inner?sizeof s->route_inner:writer?sizeof s->writer:sizeof s->upload;
        NEED(match(b,base,bytes,length));
        unsigned off=(uint16_t)(c.pc-base);
        uint8_t op=bytes[off], arg=off+1u<length?bytes[off+1]:0;
        uint16_t addr=off+2u<length?(uint16_t)(arg|((unsigned)bytes[off+2]<<8)):0;
        switch(op) {
        case 0x82: c.x=0; ++c.pc; n=2; break;
        case 0xa9: c.a=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xa6: NEED(rd(b,(uint16_t)(0x2000u|arg),&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xbd: case 0xb9:
            NEED(rd(b,(uint16_t)(addr+(op==0xbd?c.x:c.y)),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x85: NEED(wr(b,(uint16_t)(0x2000u|arg),c.a)); c.pc+=2; n=4; break;
        case 0x9d: NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xb1: {
            uint8_t l,h;
            NEED(rd(b,(uint16_t)(0x2000u|arg),&l) &&
                rd(b,(uint16_t)(0x2000u|(uint8_t)(arg+1u)),&h) &&
                rd(b,(uint16_t)(((unsigned)h<<8|l)+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 0x20:
            NEED(call(b,&c,addr)); n=7;
            if(addr!=s->mapper_pc && addr!=s->writer_pc && addr!=s->route_pc &&
               addr!=s->route_inner_pc && addr!=(uint16_t)(s->palette_pc+0x39u)) {
                f.external_resume_pc=c.pc; /* replaced below with source fallthrough */
                f.external_resume_pc=(uint16_t)(base+off+3u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        case 0x44: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=(uint16_t)(c.pc+2u+(int8_t)arg); n=8; break;
        }
        case 0x4c:
            NEED(draw && (addr==0xd5d4 || addr==0xd580));
            c.pc=addr; n=4; break;
        case 0x86: case 0x84:
            NEED(wr(b,(uint16_t)(0x2000u|arg),op==0x86?c.x:c.y)); c.pc+=2; n=4; break;
        case 0xa5: NEED(rd(b,(uint16_t)(0x2000u|arg),&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x42: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
        case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x2a: { uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
            c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x6a: { uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
            c.a=(uint8_t)((c.a>>1)|(carry<<7)); nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x29: c.a&=arg; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xe4: case 0xc4: case 0xc9: {
            if(op==0xc9) v=arg; else NEED(rd(b,(uint16_t)(0x2000u|arg),&v));
            uint8_t lhs=op==0xe4?c.x:op==0xc4?c.y:c.a;
            c.p=(uint8_t)((c.p&~1u)|(lhs>=v?1u:0u)); nz(&c,(uint8_t)(lhs-v));
            c.pc+=2; n=op==0xc9?2:4; break;
        }
        case 0x48: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x5a: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 0xda: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0x7a: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 0xfa: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc2: c.y=0; ++c.pc; n=2; break;
        case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xca: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x69: adc(&c,arg); c.pc+=2; n=2; break;
        case 0x65: NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xc6: NEED(rd(b,(uint16_t)(0x2000u|arg),&v)); --v;
            NEED(wr(b,(uint16_t)(0x2000u|arg),v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xf0: case 0xd0: case 0x30: case 0x90: case 0xb0: case 0x80: {
            bool take=op==0xf0 ? (c.p&2u)!=0 : op==0xd0 ? (c.p&2u)==0 :
                op==0x30 ? (c.p&0x80u)!=0 : op==0x90 ? (c.p&1u)==0 : op==0xb0 ? (c.p&1u)!=0 : true;
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=op==0x80?4:take?4:2; break;
        }
        case 0x60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->sprite_pc && c.pc<s->sprite_pc+sizeof s->sprite) {
        NEED(f.active && b->mpr[6]==0x6f && match(b,s->sprite_pc,s->sprite,sizeof s->sprite));
        unsigned off=(uint16_t)(c.pc-s->sprite_pc);
        switch(off) {
        case 0:
            NEED(call(b,&c,(uint16_t)(s->sprite[1]|((unsigned)s->sprite[2]<<8))));
            n=7; f.external_resume_pc=(uint16_t)(s->sprite_pc+4u);
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 4: case 6:
            NEED(wr(b,(uint16_t)(0x2000u|s->sprite[off+1]),off==4?c.x:c.y));
            c.pc+=2; n=4; break;
        case 8: c.y=0; ++c.pc; n=2; break;
        case 9: case 50: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 10: case 51:
            NEED(call(b,&c,(uint16_t)(s->sprite[off+1]|((unsigned)s->sprite[off+2]<<8))));
            n=7; f.external_resume_pc=(uint16_t)(s->sprite_pc+off+3u);
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 13: case 21: case 33: case 41:
            c.y=s->sprite[off+1]; nz(&c,c.y); c.pc+=2; n=2; break;
        case 15: case 23: case 35: case 43: {
            uint8_t l,h;
            NEED(rd(b,0x20bc,&l) && rd(b,0x20bd,&h) &&
                rd(b,(uint16_t)(((unsigned)h<<8|l)+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 17: case 37: case 45: {
            NEED(rd(b,(uint16_t)(0x2000u|s->sprite[off+1]),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=4; break;
        }
        case 25: case 29:
            v=s->sprite[off+1]; c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
        case 19: case 27: case 31: case 39: case 47: case 58: {
            uint8_t op=s->sprite[off], rel=s->sprite[off+1];
            bool take=op==0xd0 ? !(c.p&2u) : op==0x90 ? !(c.p&1u) : !!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)rel:0)); n=take?4:2; break;
        }
        case 49: case 54: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 55: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 56:
            v=s->sprite[off+1]; c.p=(uint8_t)((c.p&~1u)|(c.y>=v));
            nz(&c,(uint8_t)(c.y-v)); c.pc+=2; n=2; break;
        case 60: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->palette_pc && c.pc<s->palette_pc+sizeof s->palette) {
        NEED(match(b,s->palette_pc,s->palette,sizeof s->palette));
        unsigned off=(uint16_t)(c.pc-s->palette_pc);
        switch(off) {
        case 0:
            NEED(rd(b,0x2029,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 2: c.pc+=(c.p&2u)?0x36u:2u; n=(c.p&2u)?4:2; break;
        case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 6: NEED(call(b,&c,s->mapper_pc)); n=7; break;
        case 9: NEED(wr(b,0x2029,c.x)); c.pc+=2; n=4; break;
        case 11: case 16: case 24: case 29: case 41: case 49: {
            uint16_t addr=(uint16_t)(s->palette[off+1]|((unsigned)s->palette[off+2]<<8));
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 14: case 19: case 27: case 37: case 47: case 54:
            NEED(wr(b,(uint16_t)(0x2000u|s->palette[off+1]),c.a)); c.pc+=2; n=4; break;
        case 21: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 22: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 23: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 32: c.y=0x0c; nz(&c,c.y); c.pc+=2; n=2; break;
        case 34: NEED(call(b,&c,(uint16_t)(s->palette_pc+0x39u))); n=7; break;
        case 39: NEED(wr(b,0x202c,c.y)); c.pc+=2; n=4; break;
        case 44: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 45: case 52: adc(&c,s->palette[off+1]); c.pc+=2; n=2; break;
        case 56: NEED(rts(b,&c)); n=7; break;
        case 57: c.a&=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 59: c.pc+=(c.p&0x80u)?2u:8u; n=(c.p&0x80u)?2:4; break;
        case 61: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 62: c.p|=1; ++c.pc; n=2; break;
        case 63: adc(&c,(uint8_t)~0x20u); c.pc+=2; n=2; break;
        case 65: c.pc=(uint16_t)(s->palette_pc+0x39u); n=4; break;
        case 67: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->mapper_pc && c.pc<s->mapper_pc+sizeof s->mapper) {
        NEED(match(b,s->mapper_pc,s->mapper,sizeof s->mapper));
        switch(c.pc-s->mapper_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc29au &&
        ((c.pc>=0x5b7eu && c.pc<=0x5b8eu) ||
         (c.pc>=0x5bc8u && c.pc<=0x5c00u) || c.pc==0x5c72u || c.pc==0x5c74u)) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_inline_pair_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc29au &&
        ((c.pc>=0x53f1u && c.pc<=0x5460u) || (c.pc>=0x5111u && c.pc<=0x5117u) ||
         (c.pc>=0x44edu && c.pc<=0x44f6u))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_inline_pair_child_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc29au &&
        ((c.pc>=0x5b62u && c.pc<=0x5b99u) || (c.pc>=0x5bc8u && c.pc<=0x5be4u) ||
         (c.pc>=0x58c8u && c.pc<=0x58e5u) || (c.pc>=0xc2c6u && c.pc<=0xc2dbu))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_inline_row_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc29au &&
        (c.pc==0xc29au || (c.pc>=0xc29eu && c.pc<=0xc2c5u) ||
         (c.pc>=0x4540u && c.pc<=0x45a4u))) {
        unsigned depth;
        switch(c.pc) {
        case 0xc29a: case 0x454b: case 0x454d: case 0x454f: case 0x4551:
        case 0x457e: case 0x4580: case 0x4582: case 0x4584: case 0x4587:
        case 0x458a: case 0x458b: case 0x458c: case 0x458e: case 0x4591:
        case 0x4593: case 0x4594: case 0x4597: case 0x4599: case 0x45a0:
        case 0x45a2: case 0x45a4: depth=0; break;
        case 0xc29e: case 0xc2a0: case 0xc2a2: case 0xc2a5: case 0xc2a7:
        case 0xc2a8: case 0xc2a9: case 0xc2ab: case 0xc2ad: case 0xc2b0:
        case 0xc2b2: case 0xc2b4: case 0xc2b7: case 0xc2b9:
        case 0xc2bb: case 0xc2bd: case 0xc2c5:
            depth=2; break;
        case 0x4540: case 0x4542: case 0x4544: depth=2; break;
        case 0x4545: case 0x4546: case 0x4548: case 0x454a:
        case 0x4552: case 0x4554: depth=1; break;
        case 0x4555: case 0x4557: depth=2; break;
        case 0x4558: case 0x455a: depth=3; break;
        case 0x455b: case 0x455c: case 0x455e: case 0x4561:
        case 0x4562: case 0x4564: case 0x4566: case 0x4567:
        case 0x4569: case 0x456c: case 0x456f: case 0x4572:
        case 0x4579: case 0x457b: case 0x457d: depth=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        const uint8_t frame[]={0x27,0x46,0x69,0xa6,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6au &&
             match(b,0xc29a,us_inline_caller,sizeof us_inline_caller));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) && v==frame[i]);
        for(unsigned i=0;i<sizeof us_inline_helper;i++) {
            NEED(rd(b,(uint16_t)(0x4540u+i),&v));
            if(i!=0x35u && i!=0x37u) NEED(v==us_inline_helper[i]);
        }
        NEED(match(b,0xc29e,us_inline_body,sizeof us_inline_body));
        for(unsigned i=0;i<sizeof us_inline_restore;i++) {
            NEED(rd(b,(uint16_t)(0x457eu+i),&v));
            if(i!=0x1cu && i!=0x20u) NEED(v==us_inline_restore[i]);
        }
        if(c.pc>=0xc29eu && c.pc<=0xc2c5u)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0x7du &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&v) && v==0x45u);
        if(c.pc==0x4540u || c.pc==0x4542u || c.pc==0x4544u)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0x9cu &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&v) && v==0xc2u);
        if(c.pc>=0x455bu && c.pc<=0x457du) {
            const uint8_t inner[]={0x9d,0xc2,0x7d,0x45};
            for(unsigned i=0;i<sizeof inner;i++)
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==inner[i]);
        }
        switch(c.pc) {
        case 0xc29a: NEED(call(b,&c,0x4540)); n=7; break;
        case 0x4540: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 0x4542: NEED(wr(b,0x20d9,c.y)); c.pc+=2; n=4; break;
        case 0x4544: case 0x454a:
            NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x4545: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4546: case 0x454b:
            adc(&c,c.pc==0x4546u?1u:0u); c.pc+=2; n=2; break;
        case 0x4548: case 0x454d:
            NEED(wr(b,c.pc==0x4548u?0x20d4u:0x20d5u,c.a)); c.pc+=2; n=4; break;
        case 0x454f: case 0x4552:
            c.a=c.pc==0x454fu?0x45u:0x7du; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4551: case 0x4554: case 0x4557: case 0x455a:
            NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x4555: case 0x4558:
            NEED(rd(b,c.pc==0x4555u?0x20d5u:0x20d4u,&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x455b: c.y=0; ++c.pc; n=2; break;
        case 0x455c: {
            uint8_t lo,hi;
            NEED(rd(b,0x20d4,&lo) && lo==0x9du && rd(b,0x20d5,&hi) && hi==0xc2u &&
                 rd(b,(uint16_t)(lo|((unsigned)hi<<8)),&c.a) && c.a==2u);
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 0x455e: NEED(wr(b,0x4577,c.a)); c.pc+=3; n=5; break;
        case 0x4561: c.p|=1u; ++c.pc; n=2; break;
        case 0x4562:
            NEED(rd(b,0x20d6,&v) && v<=0xfcu); adc(&c,v); c.pc+=2; n=4; break;
        case 0x4564: NEED(wr(b,0x20d6,c.a)); c.pc+=2; n=4; break;
        case 0x4566: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4567: adc(&c,(uint8_t)~1u); c.pc+=2; n=2; break;
        case 0x4569: NEED(wr(b,0x4575,c.a)); c.pc+=3; n=5; break;
        case 0x456c: NEED(rd(b,0x4577,&c.a) && c.a==2u);
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x456f: NEED(wr(b,(uint16_t)(0x22ffu+c.y),c.a)); c.pc+=3; n=5; break;
        case 0x4572: {
            uint8_t dest,len,offset;
            NEED(rd(b,0x4575,&dest) && rd(b,0x4577,&len) && len==2u &&
                 rd(b,0x20d6,&offset) && offset==c.y && dest==(uint8_t)(offset-2u) &&
                 offset>=3u && push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<2;i++)
                NEED(rd(b,(uint16_t)(0x20bbu-i),&v) &&
                     wr(b,(uint16_t)(0x2300u+dest-i),v));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 0x4579: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0x457b: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x457d: NEED(rts(b,&c) && c.pc==0xc29eu); n=7; break;
        case 0xc29e: NEED(wr(b,0x20bb,0)); c.pc+=2; n=4; break;
        case 0xc2a0: NEED(rd(b,0x20da,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc2a2: NEED(rd(b,0x2dfa,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xc2a5: c.pc=(c.p&2u)?0xc2a8u:0xc2a7u;
            n=(c.p&2u)?4u:2u; break;
        case 0xc2a7: case 0xc2a8: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xc2a9: c.pc=(c.p&0x80u)?0xc2bbu:0xc2abu; n=(c.p&0x80u)?4u:2u; break;
        case 0xc2ab: NEED(wr(b,0x20ba,c.x)); c.pc+=2; n=4; break;
        case 0xc2ad: case 0xc2b4:
            NEED(call(b,&c,c.pc==0xc2adu?0x5b62u:0x5b64u)); n=7; break;
        case 0xc2b0: case 0xc2b7: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0xc2c6; n=8; break;
        }
        case 0xc2b2: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc2b9: c.pc=0xc2a8; n=4; break;
        case 0xc2bb: NEED(rd(b,0x20bb,&c.a) && c.a==0); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc2bd: NEED(c.p&2u); c.pc=0xc2c5; n=4; break;
        case 0xc2c5: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        case 0x457e: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 0x4580: NEED(wr(b,0x20d9,c.y)); c.pc+=2; n=4; break;
        case 0x4582: NEED(rd(b,0x20d6,&c.y) && c.y>=3u); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0x4584: NEED(rd(b,(uint16_t)(0x22ffu+c.y),&c.a) && c.a==2u);
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4587: NEED(wr(b,0x459e,c.a)); c.pc+=3; n=5; break;
        case 0x458a: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x458b: c.p|=1u; ++c.pc; n=2; break;
        case 0x458c: adc(&c,(uint8_t)~2u); c.pc+=2; n=2; break;
        case 0x458e: NEED(wr(b,0x459a,c.a)); c.pc+=3; n=5; break;
        case 0x4591: NEED(rd(b,0x20d6,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x4593: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4594: NEED(rd(b,0x459e,&v) && v==2u);
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0x4597: NEED(wr(b,0x20d6,c.a)); c.pc+=2; n=4; break;
        case 0x4599: {
            uint8_t src,len,offset;
            NEED(rd(b,0x459a,&src) && rd(b,0x459e,&len) && len==2u &&
                 rd(b,0x20d6,&offset) && src==(uint8_t)(offset+1u) &&
                 offset<=0xfcu && push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<2;i++)
                NEED(rd(b,(uint16_t)(0x2300u+src-i),&v) &&
                     wr(b,(uint16_t)(0x20bbu-i),v));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 0x45a0: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0x45a2: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x45a4: NEED(rts(b,&c) && c.pc==0x4628u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        ((c.pc>=0xb9deu && c.pc<=0xba11u) && !(c.pc>=0xb9c9u && c.pc<=0xb9dcu))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_upload_post_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
              c.pc>=0x59a5u && c.pc<=0x59b8u) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_upload_restore_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu && c.pc==0xb9dcu) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             theron_v1_native_main_init_us_upload_row_owns(b,&c) &&
             match(b,0xb9dc,(const uint8_t[]){0x44,0x46},2) &&
             upload_bsr(b,&c,0xba24u)); n=8;
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        c.pc>=0xba24u && c.pc<=0xbaccu) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u);
        if(c.pc<=0xba4fu) NEED(us_upload_pixel_step(b,&c,&n));
        else if(c.pc<=0xba87u) NEED(us_upload_pixel_loop_step(b,&c,&n));
        else NEED(us_upload_pixel_mask_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        ((c.pc>=0xb9c9u && c.pc<=0xb9dcu) ||
         (c.pc>=0xb962u && c.pc<=0xb9a2u) || (c.pc>=0xb92cu && c.pc<=0xb945u))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_upload_row_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        ((c.pc>=0xb9adu && c.pc<=0xb9c6u) || (c.pc>=0xb946u && c.pc<=0xb961u))) {
        bool rect=c.pc>=0xb946u && c.pc<=0xb961u;
        unsigned depth=rect?6u:4u;
        const uint8_t frame[]={0x27,0x46,0x69,0xdb,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[5]==0x70u &&
             b->mpr[6]==0x6du && match(b,0xb9ad,us_upload_body,sizeof us_upload_body) &&
             match(b,0xb946,us_upload_rect,sizeof us_upload_rect));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) && v==frame[i]);
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth-1u)),&lo) && lo<4u &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth)),&hi) && hi==0x69u &&
             rd(b,0x2001,&v) && (v==0x83u || v==0x8bu));
        uint8_t caller=v, offset=us_upload_offsets[lo];
        NEED(rd(b,0x2002,&v) && v==0xdbu &&
             rd(b,(uint16_t)(0xdb00u+caller+1u),&v) && v==0u &&
             rd(b,(uint16_t)(0xdb00u+caller+2u),&v) && v==(caller==0x83u?0u:0xa0u) &&
             rd(b,(uint16_t)(0xdb00u+caller+3u),&v) && v==offset &&
             rd(b,(uint16_t)(0xdb00u+caller+4u),&v) && v==0xa0u &&
             rd(b,(uint16_t)(0xdb00u+caller+5u),&v) && v==6u &&
             rd(b,0x2003,&v) && v==0xadu && rd(b,0x2004,&v) && v==0xb9u &&
             rd(b,0x2007,&v) && v==0x0bu && rd(b,0x48a0,&v) && v==0x28u);
        if(rect) {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0xc8u &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&v) && v==0xb9u);
            switch(c.pc-0xb946u) {
            case 0: NEED(rd(b,0x2007,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
            case 2: case 3: case 4: case 13: case 16: case 19: case 22:
                c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
                nz(&c,c.a); ++c.pc; n=2; break;
            case 5: NEED(wr(b,0x20b6,c.a)); c.pc+=2; n=4; break;
            case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
            case 8: NEED(rd(b,(uint16_t)(0x4848u+c.x),&c.a));
                nz(&c,c.a); c.pc+=3; n=5; break;
            case 11: NEED(wr(b,0x20b3,0)); c.pc+=2; n=4; break;
            case 14: case 17: case 20: case 23: {
                NEED(rd(b,0x20b3,&v));
                uint8_t value=(uint8_t)((v<<1)|(c.p&1u));
                c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,value);
                NEED(wr(b,0x20b3,value)); c.pc+=2; n=6; break;
            }
            case 25: NEED(wr(b,0x20b2,c.a)); c.pc+=2; n=4; break;
            case 27: NEED(rts(b,&c) && c.pc==0xb9c9u); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(c.pc-0xb9adu) {
            case 0: NEED(wr(b,0x20b7,c.x)); c.pc+=2; n=4; break;
            case 2: NEED(wr(b,0x20bb,c.y)); c.pc+=2; n=4; break;
            case 4: c.y=3u; nz(&c,c.y); c.pc+=2; n=2; break;
            case 6: case 11: case 18:
                NEED(rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
                     rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; break;
            case 8: case 15: case 22:
                NEED(wr(b,(uint16_t)(0x2000u|us_upload_body[c.pc-0xb9adu+1u]),c.a));
                c.pc+=2; n=4; break;
            case 10: case 17: case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
            case 13: case 20:
                NEED(!(c.p&2u)); c.pc+=2; n=2; break; /* empty descriptor unowned */
            case 25: NEED(call(b,&c,0xb946u)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        ((c.pc>=0xdb77u && c.pc<=0xdb81u) || c.pc==0xdb87u ||
         c.pc==0xdb89u || c.pc==0xdb8fu || c.pc==0xdb91u || c.pc==0xb9aau ||
         (c.pc>=0x5983u && c.pc<=0x59a2u))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[5]==0x70u &&
             b->mpr[6]==0x6du && match(b,0xb9a3,us_upload_bitmap,sizeof us_upload_bitmap) &&
             match(b,0xb9aa,(const uint8_t[]){0x20,0x83,0x59},3) &&
             match(b,0x5983,us_upload_trampoline,sizeof us_upload_trampoline) &&
             match(b,0xdb9b,us_upload_offsets,sizeof us_upload_offsets));
        for(unsigned i=0;i<sizeof us_upload_active;i++) {
            if(i==15u || i==23u) continue;
            NEED(rd(b,(uint16_t)(0xdb77u+i),&v) && v==us_upload_active[i]);
        }
        unsigned depth=0, off=0;
        bool trampoline=c.pc>=0x5983u && c.pc<=0x59a2u;
        if(trampoline) {
            off=c.pc-0x5983u;
            switch(off) {
            case 0: depth=6; break;
            case 1: depth=5; break;
            case 2: case 3: case 5: case 6: case 8: case 10: case 12: case 14:
                depth=4; break;
            case 15: case 17: depth=3; break;
            case 18: case 20: depth=2; break;
            case 21: depth=3; break;
            case 22: case 24: case 26: case 27: case 28: case 30: case 31:
                depth=4; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(c.pc) {
            case 0xdb77: depth=1; break;
            case 0xdb78: case 0xdb7b: case 0xdb7e: case 0xdb81:
            case 0xdb87: case 0xdb89: case 0xdb8f: case 0xdb91: depth=2; break;
            case 0xb9aa: depth=4; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
        const uint8_t frame[]={0x27,0x46,0x69,0xdb,0x40};
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) && v==frame[i]);
        if(c.pc!=0xdb77u) {
            unsigned xoff=depth-1u;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+xoff)),&v) && v<4u);
            uint8_t slot=v;
            if(c.pc>=0xdb78u && c.pc<=0xdb81u) NEED(c.x==slot);
            if(c.pc==0xdb7eu || c.pc==0xdb81u || c.pc==0xdb87u ||
               c.pc==0xdb89u || c.pc==0xdb8fu || c.pc==0xdb91u || c.pc==0xb9aau || trampoline)
                NEED(rd(b,0xdb86,&v) && v==us_upload_offsets[slot]);
            if(c.pc==0xdb81u || c.pc==0xdb87u || c.pc==0xdb89u ||
               c.pc==0xdb8fu || c.pc==0xdb91u || c.pc==0xb9aau || trampoline)
                NEED(rd(b,0xdb8e,&v) && v==us_upload_offsets[slot]);
        }
        if(c.pc==0xb9aau || trampoline) {
            uint8_t caller=0;
            if(!trampoline || off==0u || (off>=2u && off<=14u)) {
                unsigned d=trampoline && off==0u?2u:0u;
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+d+1u)),&caller));
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+d+2u)),&v) && v==0xdbu);
            } else if(off==1u) {
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&caller));
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&v) && v==0xdbu);
            } else if(off==15u || off==17u) {
                if(off==15u) caller=c.a;
                else NEED(rd(b,0x2001,&caller));
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0xdbu);
            } else {
                NEED(rd(b,0x2001,&caller));
                if(off>=20u) NEED(rd(b,0x2002,&v) && v==0xdbu);
                else NEED(c.a==0xdbu);
            }
            NEED(caller==0x83u || caller==0x8bu);
            if(trampoline && off==0u) {
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0xacu);
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&v) && v==0xb9u);
            } else if(trampoline && off==1u) {
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0xb9u);
            }
            if(trampoline && off>=10u && off<=18u) {
                NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi) && lo==0xadu && hi==0xb9u);
            }
            if(trampoline && off>=20u) {
                NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi) && lo==0xadu && hi==0xb9u);
            }
        }
        if(!trampoline) {
            switch(c.pc) {
            case 0xdb77: NEED((c.p&2u) && c.x<4u && c.a==0u && push(b,&c,c.x)); ++c.pc; n=3; break;
            case 0xdb78: NEED(c.x<4u && rd(b,(uint16_t)(0xdb9bu+c.x),&c.a));
                nz(&c,c.a); c.pc+=3; n=5; break;
            case 0xdb7b: case 0xdb7e:
                NEED(wr(b,c.pc==0xdb7bu?0xdb86u:0xdb8eu,c.a)); c.pc+=3; n=5; break;
            case 0xdb81: case 0xdb89: NEED(call(b,&c,0xb9a3u)); n=7; break;
            case 0xdb91: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
            case 0xdb87: case 0xdb8f: c.y=6u; nz(&c,c.y); c.pc+=2; n=2; break;
            case 0xb9aa: NEED(push(b,&c,0xb9u) && push(b,&c,0xacu));
                c.pc=0x5983u; n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(off) {
            case 0: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
            case 1: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
            case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
            case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
            case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
            case 6: NEED(wr(b,0x2003,c.x)); c.pc+=2; n=4; break;
            case 8: NEED(wr(b,0x2004,c.y)); c.pc+=2; n=4; break;
            case 10: NEED(rd(b,0x2001,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
            case 12: NEED(rd(b,0x2002,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
            case 14: case 17: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
            case 15: case 18: NEED(wr(b,off==15u?0x2001u:0x2002u,c.a)); c.pc+=2; n=4; break;
            case 20: case 21: NEED(push(b,&c,off==20u?c.y:c.x)); ++c.pc; n=3; break;
            case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
            case 24: case 28: NEED(rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
                rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
                nz(&c,c.a); c.pc+=2; n=7; break;
            case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
            case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
            case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
            case 31: NEED(rd(b,0x2003,&lo) && rd(b,0x2004,&hi) && lo==0xadu && hi==0xb9u);
                c.pc=0xb9adu; n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        ((c.pc>=0xdb5fu && c.pc<=0xdb75u) ||
         (c.pc>=0xdb92u && c.pc<=0xdb9au) ||
         (c.pc>=0x4501u && c.pc<=0x450au))) {
        unsigned depth;
        switch(c.pc) {
        case 0xdb5f: case 0xdb61: case 0xdb98: case 0xdb9a: depth=0; break;
        case 0xdb62: case 0xdb64: case 0xdb67: case 0xdb69:
        case 0xdb6b: case 0xdb6c: case 0xdb6f:
        case 0xdb71: case 0xdb72: case 0xdb75:
        case 0xdb92: case 0xdb93: case 0xdb95: case 0xdb97: depth=1; break;
        case 0x4501: case 0x450a: depth=3; break;
        case 0x4502: case 0x4509: depth=4; break;
        case 0x4503: case 0x4504: case 0x4506: case 0x4508: depth=5; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
        const uint8_t frame[]={0x27,0x46,0x69,0xdb,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xdb5f,us_upload_scan,sizeof us_upload_scan) &&
             match(b,0xdb92,us_upload_scan_tail,sizeof us_upload_scan_tail) &&
             match(b,0x4501,us_upload_mapper,sizeof us_upload_mapper));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) && v==frame[i]);
        if(c.pc>=0x4501u && c.pc<=0x450au) {
            unsigned off=depth-3u;
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+off+1u)),&v) && v==0x66u);
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+off+2u)),&v) && v==0xdbu);
        }
        if((c.pc>=0xdb67u && c.pc<=0xdb97u) || c.pc==0x450au)
            NEED(b->mpr[5]==0x70u);
        switch(c.pc) {
        case 0xdb5f: c.a=b->mpr[5]; c.pc+=2; n=4; break;
        case 0xdb61: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0xdb62: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb64: NEED(call(b,&c,0x4501)); n=7; break;
        case 0x4501: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 0x4502: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x4503: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4504: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x4506: NEED(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
        case 0x4508: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x4509: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 0x450a: NEED(rts(b,&c) && c.pc==0xdb67u); n=7; break;
        case 0xdb67: c.a=11; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb69: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
        case 0xdb6b: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
        case 0xdb6c: NEED(rd(b,(uint16_t)(0x2931u+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdb6f:
            c.pc=(c.p&2u)?0xdb92u:0xdb71u; n=(c.p&2u)?4u:2u; break;
        case 0xdb71: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdb72: NEED(wr(b,(uint16_t)(0x2931u+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xdb75:
            c.pc=(c.p&2u)?0xdb77u:0xdb92u; n=(c.p&2u)?2u:4u; break;
        case 0xdb92: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdb93: c.p=(uint8_t)((c.p&~1u)|(c.x>=4u));
            nz(&c,(uint8_t)(c.x-4u)); c.pc+=2; n=2; break;
        case 0xdb95: c.pc=(c.p&2u)?0xdb97u:0xdb6cu; n=(c.p&2u)?2u:4u; break;
        case 0xdb97: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0xdb98: NEED(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
        case 0xdb9a: NEED(rts(b,&c) && c.pc==0x4628u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd8efu &&
              c.pc>=0xd8efu && c.pc<=0xd928u) {
        const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6eu &&
             match(b,0xd8ef,us_loop_visibility_gate,sizeof us_loop_visibility_gate));
        /* $D91E has saved X for the next far call. All other owned
         * instructions retain the original outer far frame. */
        unsigned depth=c.pc==0xd91eu?2u:1u;
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+depth)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd8ef: NEED(rd(b,0x20da,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd8f1: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
        case 0xd8f3: NEED(rts(b,&c)); n=7; break;
        case 0xd8f4: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 0xd8f5: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd8f6: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd8f7: case 0xd8fe: case 0xd905: case 0xd90c: {
            uint16_t addr=c.pc==0xd8f7u?0x2d8fu:c.pc==0xd8feu?
                (uint16_t)(0x2d93u+c.x):c.pc==0xd905u?(uint16_t)(0x2dabu+c.x):
                (uint16_t)(0x2dc3u+c.x);
            NEED(rd(b,addr,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=c.pc==0xd8fau?4u:5u; break;
        }
        case 0xd8fa: case 0xd901: case 0xd908: case 0xd90f: case 0xd914:
        case 0xd91b: {
            bool take=c.pc==0xd8fau?!!(c.p&1u):c.pc==0xd914u?!(c.p&0x80u):
                c.pc==0xd91bu?!!(c.p&2u):!(c.p&2u);
            int8_t delta=(int8_t)us_loop_visibility_gate[c.pc-0xd8efu+1u];
            c.pc+=2; if(take) { c.pc=(uint16_t)(c.pc+delta); n=4; } else n=2; break;
        }
        case 0xd8fc: case 0xd903: case 0xd90a:
            NEED(rd(b,c.pc==0xd8fcu?0x2040u:c.pc==0xd903u?0x2041u:0x203eu,&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd911: {
            uint16_t addr=(uint16_t)(0x2ddbu+c.x);
            NEED(rd(b,addr,&v)); --v; NEED(wr(b,addr,v)); nz(&c,v); c.pc+=3; n=7; break;
        }
        case 0xd916: NEED(wr(b,(uint16_t)(0x2ddbu+c.x),0)); c.pc+=3; n=5; break;
        case 0xd919:
            c.p|=1u; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd91d: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd91e: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
        case 0xd927: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd928: c.pc=0xd8f5; n=4; break;
        /* $D91F enters a separate far call. $D92A is the block-transfer
         * continuation. Both require their own owner. */
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              c.pc>=0xd342u && c.pc<=0xd362u) {
        const uint8_t frame[]={0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xd342,us_actor_40fe,sizeof us_actor_40fe));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd342:
            NEED(!f.inner && call(b,&c,s->wrapper_pc)); f.inner=true;
            f.inner_saved_mpr=b->mpr[6]; n=7; break;
        case 0xd347: NEED(rd(b,0x2908,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
        case 0xd34a: NEED(rd(b,(uint16_t)(0x2904u+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd34d: c.p|=1u;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd34f: if(!(c.p&2u)) return THERON_MAIN_INIT_INVALID;
            c.pc+=2; n=2; break;
        case 0xd351: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd352: c.p=(uint8_t)((c.p&~1u)|(c.x>=4u));
            nz(&c,(uint8_t)(c.x-4u)); c.pc+=2; n=2; break;
        case 0xd354: if(!(c.p&1u)) { c.pc=0xd358; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd356: c.x=0; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd358: NEED(rd(b,0x2909,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=3; n=5; break;
        case 0xd35b: if(c.p&2u) { c.pc=0xd362; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd35d: NEED(wr(b,0x2908,c.x)); c.pc+=3; n=5; break;
        case 0xd360: c.pc=0xd342; n=4; break;
        case 0xd362: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0x46c2u &&
              f.target==0xd70cu && c.pc>=0xd70cu && c.pc<=0xd736u) {
        const uint8_t frame[]={0x27,0x46,0x6b,0xc1,0x46,0x36,0x5d,0x27,0x46,0x6b,0x1b,0xd2};
        const uint8_t outer[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6bu &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6du && c.sp==0xe8u &&
             match(b,0xd70c,us_actor_46bd_upload,sizeof us_actor_46bd_upload) &&
             match(b,0xd731,us_actor_46bd_finish,sizeof us_actor_46bd_finish));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21e9u+i),&v) && v==frame[i]);
        for(unsigned i=0;i<sizeof outer;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==outer[i]);
        if(c.pc!=0xd70cu) {
            uint8_t lo,hi;
            NEED(rd(b,0x208a,&lo) && rd(b,0x208b,&hi) &&
                 rd(b,0xd72f,&v) && v==lo && rd(b,0xd730,&v) && v==hi);
        }
        switch(c.pc) {
        case 0xd70c: {
            uint8_t hi;
            NEED(rd(b,0x208a,&v) && rd(b,0x208b,&hi) &&
                 push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x) &&
                 wr(b,0xd72f,v) && wr(b,0xd730,hi) &&
                 pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 0xd713: NEED(wr(b,0x208c,c.x)); c.pc+=2; n=4; break;
        case 0xd715: c.a=0; ++c.pc; n=2; break; /* CLA */
        case 0xd716: case 0xd719:
            NEED(rd(b,0x208c,&v)); c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1;
            NEED(wr(b,0x208c,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xd718: case 0xd71b: {
            uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
            c.a=(uint8_t)((c.a>>1)|(carry<<7)); nz(&c,c.a); ++c.pc; n=2; break;
        }
        case 0xd71c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd71d: case 0xd727: adc(&c,c.pc==0xd71du?0u:0x6fu);
            c.pc+=2; n=2; break;
        case 0xd71f: c.p|=4u; ++c.pc; n=2; break;
        case 0xd720: case 0xd72c:
            NEED(b->storage.write_other && b->storage.write_other(b->storage.other_context,
                0x1fe000u,c.pc==0xd720u?0u:2u)); c.pc+=2; n=4; break;
        case 0xd722: case 0xd729:
            NEED(wr(b,c.pc==0xd722u?2u:3u,c.a)); c.pc+=3; n=5; break;
        case 0xd725: NEED(rd(b,0x208c,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd72e: {
            uint8_t lo,hi;
            NEED(rd(b,0x208a,&lo) && rd(b,0x208b,&hi) &&
                 push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x) &&
                 wr(b,2,lo) && wr(b,3,hi) &&
                 pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        case 0xd733: c.pc+=2; n=4; break; /* BRA +0 */
        case 0xd735: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
        case 0xd736: NEED(rts(b,&c) && c.pc==0x4628u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xd21cu &&
              f.target==0x5d1bu && c.pc>=0x46a0u && c.pc<=0x46c5u) {
        const uint8_t frame[]={0x36,0x5d,0x27,0x46,0x6b,0x1b,0xd2};
        const uint8_t outer[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6bu && c.sp==0xedu &&
             match(b,0x46a0,us_actor_40fe_position,sizeof us_actor_40fe_position));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21eeu+i),&v) && v==frame[i]);
        for(unsigned i=0;i<sizeof outer;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==outer[i]);
        switch(c.pc) {
        case 0x46a0: NEED(rd(b,0x2922,&v)); ++v; NEED(wr(b,0x2922,v));
            nz(&c,v); c.pc+=3; n=7; break;
        case 0x46a3: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0x46a4: {
            uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
            c.a=(uint8_t)((c.a>>1)|(carry<<7)); nz(&c,c.a); ++c.pc; n=2; break;
        }
        case 0x46a5: case 0x46b3: case 0x46b9:
            if(c.pc==0x46b3u) NEED(rd(b,0x208a,&v));
            else v=c.pc==0x46a5u?2u:0u;
            adc(&c,v); c.pc+=2; n=c.pc==0x46b5u?4u:2u; break;
        case 0x46a7: case 0x46b5: case 0x46bb:
            NEED(wr(b,c.pc==0x46bbu?0x208bu:0x208au,c.a)); c.pc+=2; n=4; break;
        case 0x46a9: c.x=0; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0x46ab: case 0x46b0: case 0x46b7:
            c.a=c.pc==0x46abu?0x0eu:c.pc==0x46b0u?0xf5u:0x6au;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x46ad: NEED(call(b,&c,0x44ed)); n=7; break;
        case 0x46b2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x46bd:
            NEED(call(b,&c,s->wrapper_pc)); f.next_pc=0x46c2u;
            f.inner_saved_mpr=0x6bu; n=7; break;
        case 0x46c2: NEED(rd(b,0x2922,&v)); --v; NEED(wr(b,0x2922,v));
            nz(&c,v); c.pc+=3; n=7; break;
        case 0x46c5: NEED(rts(b,&c) && c.pc==0x5d37u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xd21cu &&
              f.target==0x5d1bu &&
              ((c.pc>=0x5d1bu && c.pc<=0x5d4bu) ||
               (c.pc>=0x452cu && c.pc<=0x4537u))) {
        const uint8_t frame[]={0x27,0x46,0x6b,0x1b,0xd2};
        const uint8_t outer[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
        /* $46AD calls the mapper helper at $44ED. It leaves MPR3
         * set to $0E + [$2000] when $46C5 returns to $5D37.
         * The three post-return instructions do not access MPR3. */
        uint8_t mapper_base;
        bool mapped_return=(c.pc==0x5d37u || c.pc==0x5d48u || c.pc==0x5d4bu) &&
            rd(b,0x2000,&mapper_base) && b->mpr[3]==(uint8_t)(mapper_base+0x0eu);
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && (b->mpr[3]==0x6bu || mapped_return) && b->mpr[6]==0x6bu &&
             match(b,0x5d1b,us_actor_40fe_upload,sizeof us_actor_40fe_upload) &&
             match(b,0x452c,us_actor_40fe_wait,sizeof us_actor_40fe_wait));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f0u+i),&v) && v==frame[i]);
        for(unsigned i=0;i<sizeof outer;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==outer[i]);
        if(c.pc>=0x452cu && c.pc<=0x4537u) {
            switch(c.pc) {
            case 0x452c: NEED(c.sp==0xec && push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
            case 0x452d: NEED(c.sp==0xeb); c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
            case 0x452e: NEED(c.sp==0xeb && rd(b,0x28b7,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
            case 0x4531: NEED(c.sp==0xeb && rd(b,0x28b7,&v));
                c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
                c.pc+=3; n=5; break;
            case 0x4534: NEED(c.sp==0xeb);
                if(c.p&2u) { c.pc=0x4531; n=4; } else { c.pc+=2; n=2; } break;
            case 0x4536: NEED(c.sp==0xeb && pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u;
                ++c.pc; n=4; break;
            case 0x4537: NEED(c.sp==0xec && rts(b,&c) && c.pc==0x5d26); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            bool saved=(c.pc>=0x5d23u && c.pc<=0x5d26u) ||
                       (c.pc>=0x5d3du && c.pc<=0x5d42u);
            NEED(c.sp==(saved?0xeeu:0xefu));
            switch(c.pc) {
            case 0x5d1b: NEED(wr(b,0x2924,0)); c.pc+=3; n=5; break;
            case 0x5d1e: case 0x5d27: case 0x5d2f: {
                uint8_t k=c.pc==0x5d1eu?0xffu:c.pc==0x5d27u?0xfdu:0xfeu;
                c.p=(uint8_t)((c.p&~1u)|(c.a>=k)); nz(&c,(uint8_t)(c.a-k)); c.pc+=2; n=2; break;
            }
            case 0x5d20: case 0x5d29: case 0x5d31: case 0x5d4e: {
                bool take=c.pc==0x5d20u?!!(c.p&2u):!(c.p&2u);
                unsigned off=c.pc-0x5d1bu;
                c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)us_actor_40fe_upload[off+1u]:0));
                n=take?4:2; break;
            }
            case 0x5d22: case 0x5d3c: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
            case 0x5d23: NEED(call(b,&c,0x452c)); n=7; break;
            case 0x5d26: case 0x5d42: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
            case 0x5d2b: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x5d2d: c.pc=0x5d34; n=4; break;
            case 0x5d33: c.a=0; ++c.pc; n=2; break; /* CLA */
            case 0x5d34: case 0x5d3f: case 0x5d45: {
                uint16_t at=c.pc;
                NEED(call(b,&c,at==0x5d34u?0x46a0u:0x5dd5u)); n=7;
                if(at!=0x5d34u) {
                    f.external_resume_pc=(uint16_t)(at+3u);
                    result=THERON_MAIN_INIT_FAR_CHILD;
                }
                break;
            }
            case 0x5d37: c.pc=0x5d48; n=4; break;
            case 0x5d39: case 0x5d48: {
                uint16_t a=c.pc==0x5d39u?0x2924u:0x2927u;
                NEED(rd(b,a,&v)); ++v; NEED(wr(b,a,v)); nz(&c,v); c.pc+=3; n=7; break;
            }
            case 0x5d3d: case 0x5d43: c.x=c.pc==0x5d3du?0u:1u;
                nz(&c,c.x); c.pc+=2; n=2; break;
            case 0x5d4b: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xd21cu &&
              f.target==0x5d1bu && c.pc>=0x44edu && c.pc<=0x44f6u) {
        const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
        const uint8_t frame[]={0xaf,0x46,0x36,0x5d,0x27,0x46,0x6b,0x1b,0xd2};
        const uint8_t outer[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
        unsigned off=c.pc-0x44edu;
        unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6bu &&
             c.sp==(uint8_t)(0xebu-depth) && match(b,0x44ed,mapper,sizeof mapper));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        for(unsigned i=0;i<sizeof outer;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==outer[i]);
        switch(off) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); ++c.pc; n=4; break;
        case 9: NEED(rts(b,&c) && c.pc==0x46b0u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd1ccu && f.inner &&
              c.pc>=0x44edu && c.pc<=0x44f6u) {
        const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
        const uint8_t frame[]={0x00,0xd2}; /* $D1FE JSR return */
        const uint8_t outer[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
        unsigned off=c.pc-0x44edu;
        unsigned depth=off==0u || off==9u?0u:off==1u || off==8u?1u:2u;
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[6]==0x6bu && c.sp==(uint8_t)(0xf2u-depth) &&
             match(b,0x44ed,mapper,sizeof mapper));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f3u+i),&v) && v==frame[i]);
        for(unsigned i=0;i<sizeof outer;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==outer[i]);
        switch(off) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); ++c.pc; n=4; break;
        case 9: NEED(rts(b,&c) && c.pc==0xd201u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd1ccu && f.inner &&
              ((c.pc>=0xd1ccu && c.pc<=0xd1e8u) ||
               (c.pc>=0xd1ebu && c.pc<=0xd217u) ||
               (c.pc>=0xd21cu && c.pc<=0xd22eu))) {
        const uint8_t frame[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
        bool pushed=(c.pc>=0xd1f4u && c.pc<=0xd217u) ||
                    (c.pc>=0xd21cu && c.pc<=0xd225u);
        uint8_t base_sp=pushed?0xf4u:0xf5u;
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             c.sp==base_sp && b->mpr[6]==0x6bu &&
             match(b,0xd1cc,us_actor_40fe_child,sizeof us_actor_40fe_child) &&
             match(b,0xd1eb,us_actor_40fe_tail,sizeof us_actor_40fe_tail) &&
             match(b,0xd22e,(const uint8_t[]){0x60},1));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd1cc: case 0xd1d1: case 0xd1d8: case 0xd1df: case 0xd1eb: case 0xd1f0: case 0xd1f7:
            NEED(rd(b,c.pc==0xd1ccu || c.pc==0xd1f7u?0x2928u:c.pc==0xd1d1u?0x2e7bu:
                c.pc==0xd1d8u?0x2ebbu:c.pc==0xd1dfu?0x2e3bu:
                c.pc==0xd1f0u?0x290du:0x2923u,&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd1d4: case 0xd1e2:
            v=c.pc==0xd1d4u?0x1cu:0x18u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=2; break;
        case 0xd1cf: case 0xd1d6: case 0xd1dd: case 0xd1e4: {
            unsigned off=c.pc-0xd1ccu;
            bool take=c.pc==0xd1d6u || c.pc==0xd1e4u ? !!(c.p&1u) : !!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)us_actor_40fe_child[off+1u]:0));
            n=take?4:2; break;
        }
        case 0xd1db: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd1ee: case 0xd1fa: {
            bool take=c.pc==0xd1eeu?!!(c.p&2u):!(c.p&2u);
            unsigned off=c.pc-0xd1ebu;
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)us_actor_40fe_tail[off+1u]:0));
            n=take?4:2; break;
        }
        case 0xd1f3: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0xd1f4: case 0xd21c: {
            uint16_t addr=c.pc==0xd1f4u?0x2925u:0x2927u;
            NEED(rd(b,addr,&v)); ++v; NEED(wr(b,addr,v)); nz(&c,v); c.pc+=3; n=7; break;
        }
        case 0xd1fc: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd1fe: NEED(call(b,&c,0x44ed)); n=7; break;
        case 0xd201: NEED(rd(b,0x290d,&c.y)); nz(&c,c.y); c.pc+=3; n=5; break;
        case 0xd204: NEED(rd(b,(uint16_t)(0x7802u+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd207: case 0xd212: {
            bool take=c.pc==0xd207u?!!(c.p&2u):!(c.p&2u);
            unsigned off=c.pc-0xd1ebu;
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)us_actor_40fe_tail[off+1u]:0));
            n=take?4:2; break;
        }
        case 0xd209: case 0xd20d: c.a=c.pc==0xd209u?0xfeu:0xfdu;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd20b: c.pc=0xd217; n=4; break;
        case 0xd20f: NEED(rd(b,0x2df8,&c.y)); nz(&c,c.y); c.pc+=3; n=5; break;
        case 0xd214: NEED(rd(b,0x2df7,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd217:
            NEED(!f.next_pc && call(b,&c,s->wrapper_pc));
            f.next_pc=0xd21cu; n=7; break;
        case 0xd21f: case 0xd222: case 0xd22b:
            NEED(wr(b,c.pc==0xd21fu?0x2925u:c.pc==0xd222u?0x2922u:0x2923u,0));
            c.pc+=3; n=5; break;
        case 0xd225: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0xd226: NEED(rd(b,0x290d,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=3; n=5; break;
        case 0xd229: if(!(c.p&2u)) { c.pc=0xd22e; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd22e: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xce8bu &&
              c.pc>=0xce8bu && c.pc<=0xcea9u) {
        const uint8_t frame[]={0x27,0x46,0x69,0xb3,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6bu &&
             match(b,0xce8b,us_loop_actor,sizeof us_loop_actor));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xce8b: NEED(rd(b,0x20da,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xce8d: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
        case 0xce8f: NEED(rts(b,&c)); n=7; break;
        case 0xce90: NEED(call(b,&c,0xcf0fu)); n=7; break;
        case 0xce93: case 0xce9b: case 0xcea3:
            NEED(rd(b,c.pc==0xce93u?0x2dfbu:c.pc==0xce9bu?0x2e1du:0x2dfau,&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xce96: NEED(rd(b,0x2dfa,&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xce99: case 0xce9e: case 0xcea6: {
            unsigned off=c.pc-0xce8bu;
            bool take=!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)us_loop_actor[off+1u]:0));
            n=take?4:2;
            break;
        }
        case 0xcea8: NEED(rts(b,&c)); n=7; break;
        case 0xcea0: case 0xcea9:
            c.pc=c.pc==0xcea0u?0xcdeeu:0xcedau; n=4;
            if(c.pc==0xcdeeu) {
                f.external_resume_pc=0x4628u; result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xce8bu &&
              c.pc>=0xceabu && c.pc<=0xcf0eu) {
        const uint8_t frame[]={0x27,0x46,0x69,0xb3,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6bu &&
             match(b,0xceab,us_actor_list,sizeof us_actor_list) &&
             match(b,0xcf0e,(const uint8_t[]){0x60},1));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xceab: c.x=0; ++c.pc; n=2; break; /* CLX preserves P */
        case 0xceac:
            NEED(rd(b,0x2df4,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=3; n=5; break;
        case 0xceaf: case 0xceb6: case 0xcebb: case 0xcec3: {
            bool take=!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)us_actor_list[c.pc-0xceabu+1u]:0));
            n=take?4:2; break;
        }
        case 0xceb1: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xceb2: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xceb3:
            NEED(rd(b,0x2e1d,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=3; n=5; break;
        case 0xceb8: case 0xcebd:
            NEED(rd(b,(uint16_t)((c.pc==0xceb8u?0x2960u:0x295cu)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xcec0:
            NEED(rd(b,(uint16_t)(0x2944u+c.x),&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=3; n=5; break;
        case 0xcec5: NEED(wr(b,(uint16_t)(0x2944u+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xcec8: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xceca: case 0xcecd: {
            uint16_t resume=(uint16_t)(c.pc+3u);
            NEED(call(b,&c,c.pc==0xcecau?0x5ba5u:0x45e3u)); n=7;
            f.external_resume_pc=resume; result=THERON_MAIN_INIT_FAR_CHILD; break;
        }
        case 0xced0: {
            uint8_t lo,hi;
            NEED(rd(b,0x201d,&lo) && rd(b,0x201e,&hi) &&
                 rd(b,(uint16_t)(lo|((unsigned)hi<<8)),&v));
            c.a^=v; nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 0xced2: NEED(wr(b,(uint16_t)(0x2960u+c.x),0)); c.pc+=3; n=5; break;
        case 0xced5: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xced6:
            NEED(rd(b,0x20da,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 0xced8:
            if(!(c.p&1u)) { c.pc=0xceab; n=4; }
            else { c.pc+=2; n=2; }
            break;
        case 0xceda: case 0xcedf: case 0xcee4: case 0xcee9:
            NEED(rd(b,c.pc==0xcedau?0x2e1fu:c.pc==0xcedfu?0x2e1du:0x2e29u,&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xcedd:
            if(c.p&2u) { c.pc=0xcf0e; n=4; } else { c.pc+=2; n=2; }
            break;
        case 0xcee2:
            if(!(c.p&2u)) { c.pc=0xcefe; n=4;
                f.external_resume_pc=0x4628u; result=THERON_MAIN_INIT_FAR_CHILD;
            } else { c.pc+=2; n=2; }
            break;
        case 0xcee7:
            if(c.p&2u) { c.pc=0xcef6; n=4;
                f.external_resume_pc=0x4628u; result=THERON_MAIN_INIT_FAR_CHILD;
            } else { c.pc+=2; n=2; }
            break;
        case 0xcf0e: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xce8bu &&
              c.pc>=0xcf0fu && c.pc<=0xcf29u) {
        const uint8_t frame[]={0x92,0xce,0x27,0x46,0x69,0xb3,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6bu &&
             match(b,0xcf0f,us_loop_actor_init,sizeof us_loop_actor_init));
        /* The local loop calls $CC85 with its own JSR frame. */
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xcf0f: NEED(rd(b,0x20da,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcf13: case 0xcf18:
            NEED(rd(b,c.pc==0xcf13u?0x2e20u:0x2e1du,&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xcf11: case 0xcf16: case 0xcf1b: case 0xcf24: {
            bool take=c.pc==0xcf1bu ? !(c.p&2u) :
                c.pc==0xcf24u ? !(c.p&1u) : !!(c.p&2u);
            uint8_t arg=us_loop_actor_init[c.pc-0xcf0fu+1u];
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0xcf1d: c.x=0; ++c.pc; n=2; break; /* CLX preserves P */
        case 0xcf1e: NEED(call(b,&c,0xcc85u)); n=7;
            f.external_resume_pc=0xcf21u; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xcf21: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xcf22:
            NEED(rd(b,0x20da,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 0xcf26: NEED(wr(b,0x2e20,0)); c.pc+=3; n=5; break;
        case 0xcf29: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->wrapper_pc && c.pc<=s->wrapper_pc+0x4cu) {
        NEED(f.active && match_wrapper(b,s));
        unsigned off=(uint16_t)(c.pc-s->wrapper_pc);
        switch(off) {
        case 0: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 2: NEED(wr(b,0x20d9,c.y)); c.pc+=2; n=4; break;
        case 4: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 5: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 6: NEED(wr(b,0x20d4,c.a)); c.pc+=2; n=4; break;
        case 8: NEED(wr(b,0x20d5,c.y)); c.pc+=2; n=4; break;
        case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 11: adc(&c,2); c.pc+=2; n=2; break;
        case 13: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
        case 14: adc(&c,0); c.pc+=2; n=2; break;
        case 16: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 17: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 18: c.a=b->mpr[6]; nz(&c,c.a); c.pc+=2; n=4; break;
        case 20: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 21: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 23: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 25:
            NEED(wr(b,(uint16_t)(s->wrapper_pc+0x43u),c.a));
            f.target=c.a; c.pc+=3; n=5; break;
        case 28: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 29: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 31: c.a&=0x1f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 33: c.a|=0xc0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 35:
            NEED(wr(b,(uint16_t)(s->wrapper_pc+0x44u),c.a));
            f.target=(uint16_t)((f.target&0xffu)|((unsigned)c.a<<8)); c.pc+=3; n=5; break;
        case 38: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 40: case 41: case 42: case 43: case 44:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 45: c.pc+=(c.p&2u)?2u:12u; n=(c.p&2u)?2u:4u; break;
        case 47: c.a=(uint8_t)(f.target>>8); nz(&c,c.a); c.pc+=3; n=5; break;
        case 50: c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 52:
            NEED(wr(b,(uint16_t)(s->wrapper_pc+0x44u),c.a));
            f.target=(uint16_t)((f.target&255u)|((unsigned)c.a<<8)); c.pc+=3; n=5; break;
        case 55: c.pc+=7; n=4; break;
        case 57: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 58: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 60: NEED(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 62: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 64: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 66:
            NEED(rd(b,(uint16_t)(s->wrapper_pc+0x43u),&lo) &&
                 rd(b,(uint16_t)(s->wrapper_pc+0x44u),&hi) &&
                 (uint16_t)(lo|((unsigned)hi<<8))==f.target && call(b,&c,f.target)); n=7;
            if (f.startup) {
                NEED(f.target==0xdd99u && b->mpr[6]==0x6eu);
            } else if(!f.inner && f.target==0xc29au && b->mpr[6]==0x6au &&
                      f.saved_mpr==0x69u) {
                f.external_resume_pc=(uint16_t)(s->wrapper_pc+0x45u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            } else if(!f.inner && f.target==0xdb5fu && b->mpr[6]==0x6du &&
                      f.saved_mpr==0x69u) {
                f.external_resume_pc=(uint16_t)(s->wrapper_pc+0x45u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            } else if(!f.inner && f.target==0xd8efu && b->mpr[6]==0x6eu &&
                      f.saved_mpr==0x69u) {
                f.external_resume_pc=(uint16_t)(s->wrapper_pc+0x45u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            } else if(!f.inner && f.target==0xd342u && b->mpr[6]==0x6du &&
                      f.saved_mpr==0x69u) {
                /* The $40FE descriptor selects this banked actor loop. */
            } else if(f.inner && f.next_pc==0x46c2u && f.target==0xd70cu &&
                      b->mpr[6]==0x6du && f.inner_saved_mpr==0x6bu) {
                /* $46BD selects the coordinate upload in bank $6D. */
            } else if(f.inner && f.next_pc==0xd21cu && f.target==0x5d1bu &&
                      b->mpr[6]==0x6bu && f.inner_saved_mpr==0x6du) {
                /* The third trampoline selects the live upload rectangle. */
            } else if(f.inner && f.target==0xd1ccu && b->mpr[6]==0x6bu &&
                      f.inner_saved_mpr==0x6du) {
                /* The actor loop calls its bank-$6B predicate. */
            } else if(!f.inner && f.target==0xc141u && b->mpr[6]==0x6eu) {
                /* The scene initializer owns the banked $C141 body. */
            } else if(f.inner && f.target==0xd0eau && b->mpr[6]==0x6cu) {
                /* The selected display call remains under main init. */
            } else if(f.inner && f.target==0xc14au && b->mpr[6]==0x69u) {
                /*  calls the nested bank-9 presentation target. */
            } else if(f.target!=0xd570u && f.target!=s->upload_pc && f.target!=s->draw_pc) {
                f.external_resume_pc=(uint16_t)(s->wrapper_pc+0x45u);
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        case 69: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 71: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 72: NEED(c.a==(f.next_pc==0xd21cu ? 0x6bu : f.inner ? f.inner_saved_mpr : f.saved_mpr) &&
            theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 74: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 76: NEED(rts(b,&c));
            if(f.inner && f.next_pc==0x46c2u && f.target==0xd70cu) {
                NEED(c.pc==0x46c2u && b->mpr[6]==0x6bu);
                f.next_pc=0xd21cu; f.target=0x5d1bu; f.inner_saved_mpr=0x6du;
            } else if(f.inner && f.next_pc==0xd21cu && f.target==0x5d1bu) {
                NEED(c.pc==0xd21cu && b->mpr[6]==0x6bu);
                f.next_pc=0; f.target=0xd1ccu;
            } else if(f.inner && f.target==0xd1ccu) {
                NEED(c.pc==0xd347u && b->mpr[6]==0x6du);
                f.inner=false; f.target=0xd342u;
            } else if(f.inner && f.target==0xc14au) {
                NEED(c.pc==0xd647u && b->mpr[6]==0x6eu);
                f.inner=false; f.target=0xd5c7u;
                /* Continue with the next selected display call. */
            } else if(f.inner && f.target==0xd0eau) {
                NEED(c.pc==0xd658u && b->mpr[6]==0x6eu);
                f.inner=false; f.target=0xd5c7u;
            } else if(f.inner && f.target==0xc9c5u &&
                c.pc==(s->wrapper_pc==0x45ddu?0x5d96u:0x5d98u)) {
                NEED(b->mpr[6]==0x6eu);
                f.inner=false; f.target=0xc141u;
            } else if(f.inner) f.inner=false; else {
                f.active=false;
                if (f.startup) {
                    NEED(c.pc==0x418fu);
                    f.startup=false; result=THERON_MAIN_INIT_RETURN;
                } else if (f.target==0xc29au && c.pc==0x40a7u) {
                    result=THERON_MAIN_INIT_RETURN;
                } else if (f.target==0xdb5fu && c.pc==0x40dcu) {
                    result=THERON_MAIN_INIT_RETURN;
                } else if (f.target==0xd8efu && c.pc==0x40c7u) {
                    result=THERON_MAIN_INIT_RETURN;
                } else if (f.target==0xd342u && c.pc==0x4103u) {
                    result=THERON_MAIN_INIT_RETURN;
                } else if (f.target==0xce8bu && c.pc==0x40b4u) {
                    result=THERON_MAIN_INIT_RETURN;
                } else if (c.pc==0x5d8au || c.pc==0x5d8cu ||
                           c.pc==0x407fu || c.pc==0x4089u) {
                    /* A direct scene-main far call has returned through
                     * the inline descriptor. The timed caller checks the
                     * saved continuation and SP before resuming main. */
                    result=THERON_MAIN_INIT_RETURN;
                }
            }
            n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(f.target==0xd5c7u && ((c.pc>=0xd621u && c.pc<=0xd644u) ||
               (c.pc>=(s->wrapper_pc==0x45ddu?0x5ba3u:0x5ba5u) &&
                c.pc<=(s->wrapper_pc==0x45ddu?0x5ba9u:0x5babu)) ||
               (c.pc>=(s->wrapper_pc==0x45ddu?0x5de3u:0x5de5u) &&
                c.pc<=(s->wrapper_pc==0x45ddu?0x5de5u:0x5de7u)))) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint16_t bit=jp?0x5ba3u:0x5ba5u;
        uint8_t bytes[sizeof present_position_jp];
        const uint8_t bit_code[]={0x1d,jp?0x6f:0x70,0x29,0x9d,jp?0x6f:0x70,0x29,0x60};
        present_position_code(bytes,jp);
        NEED(f.active && b->mpr[6]==0x6eu && match(b,0xd621,bytes,sizeof bytes) &&
             match(b,bit,bit_code,sizeof bit_code));
        uint16_t mapper=jp?0x5de3u:0x5de5u;
        const uint8_t mapper_code[]={0x86,0x09,0x60};
        NEED(match(b,mapper,mapper_code,sizeof mapper_code));
        bool bit_child=c.pc>=bit && c.pc<=bit+6u;
        bool mapper_child=c.pc>=mapper && c.pc<=mapper+2u;
        bool child=bit_child || mapper_child;
        unsigned depth=child?2u:0u;
        if (child) {
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
            uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
            NEED(bit_child ? (raw==0xd62fu || raw==0xd638u) : raw==0xd63du);
        }
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==(jp?0x4577u:0x457du));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+3u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+4u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==s->wrapper_pc+0x44u &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+5u)),&v) && v==f.saved_mpr &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+6u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+7u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==0x407eu);
        if (mapper_child) {
            if (c.pc==mapper) {
                NEED(wr(b,0x2009,c.x)); c.pc+=2; n=4;
            } else if (c.pc==mapper+2u) {
                NEED(rts(b,&c)); n=7;
            } else return THERON_MAIN_INIT_INVALID;
        } else if (bit_child) {
            uint16_t addr=(uint16_t)((jp?0x296fu:0x2970u)+c.x);
            switch (c.pc-bit) {
            case 0: NEED(rd(b,addr,&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
            case 3: NEED(wr(b,addr,c.a)); c.pc+=3; n=5; break;
            case 6: NEED(rts(b,&c)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else switch (c.pc) {
        case 0xd621: case 0xd626:
            NEED(rd(b,c.pc==0xd621u?0x20b6u:0x20b7u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd623: case 0xd628: {
            unsigned off=c.pc-0xd621u;
            uint16_t addr=(uint16_t)(bytes[off+1u]|((unsigned)bytes[off+2u]<<8));
            NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        }
        case 0xd62b: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd62d: case 0xd636: NEED(call(b,&c,bit)); n=7; break;
        case 0xd630: NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd632: c.pc+=(c.p&2u)?7u:2u; n=(c.p&2u)?4u:2u; break;
        case 0xd634: c.a=0x20; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd639: c.x=0x6c; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd63b: NEED(call(b,&c,mapper)); n=7; break;
        case 0xd63e: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd640: NEED(rd(b,0x20b8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd642:
            NEED(!f.inner && call(b,&c,s->wrapper_pc));
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if ((c.pc==0xd69au || c.pc==0xd69cu || c.pc==0xd69fu) &&
               s->wrapper_pc==0x45e3u && f.target==0xd5c7u) {
        /* $D61E jumps to the local loop tail. */
        static const uint8_t tail[]={0xe6,0xbb,0x4c,0xcd,0xd5,0x60};
        NEED(f.active && !f.inner && b->mpr[6]==0x6eu &&
             match(b,0xd69a,tail,sizeof tail));
        const uint8_t frame[]={0x7d,0x45,0x27,0x46,0x69,0x7e,0x40};
        for (unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        if(c.pc==0xd69au) {
            NEED(rd(b,0x20bb,&v)); ++v; NEED(wr(b,0x20bb,v));
            nz(&c,v); c.pc=0xd69c; n=6;
        } else if(c.pc==0xd69cu) { c.pc=0xd5cd; n=4; }
        else { NEED(rts(b,&c)); n=7; }
    } else if(c.pc>=0xd5c7u && c.pc<=0xd61eu && f.target==0xd5c7u) {
        bool jp=s->wrapper_pc==0x45ddu;
        uint8_t bytes[sizeof present_target_jp];
        present_target_code(bytes,jp);
        NEED(f.active && b->mpr[6]==0x6eu && match(b,0xd5c7,bytes,sizeof bytes));
        unsigned depth=c.pc==0xd5c7u ? 0u : 2u;
        if (depth) NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) &&
            (uint16_t)(lo|((unsigned)hi<<8))==(s->wrapper_pc==0x45ddu?0x4577u:0x457du));
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==s->wrapper_pc+0x44u);
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+3u)),&v) && v==f.saved_mpr &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+4u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+5u)),&hi) &&
             (uint16_t)(lo|((unsigned)hi<<8))==0x407eu);
        unsigned off=c.pc-0xd5c7u;
        uint16_t addr=off+2u<sizeof bytes ? (uint16_t)(bytes[off+1u]|((unsigned)bytes[off+2u]<<8)) : 0;
        switch(c.pc) {
        case 0xd5c7:
            NEED(call(b,&c,jp?0x453a:0x4540)); n=7;
            f.external_resume_pc=0xd5cbu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd5cb: NEED(wr(b,0x20bb,0)); c.pc+=2; n=4; break;
        case 0xd5cd: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd5cf: {
            uint8_t q; NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&q));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=q)); nz(&c,(uint8_t)(c.x-q));
            c.pc+=2; n=4; break;
        }
        case 0xd5d1: c.pc+=(c.p&1u)?2u:5u; n=(c.p&1u)?2u:4u; break;
        case 0xd5d3: c.pc=addr; n=4;
            if (s->wrapper_pc!=0x45e3u || addr!=0xd69fu) {
                f.external_resume_pc=c.pc; result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        case 0xd5d6: case 0xd5e5: case 0xd5ea: case 0xd5fa: case 0xd5ff:
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd5d9: case 0xd5e8: case 0xd5ed: case 0xd5fd: case 0xd602:
            NEED(wr(b,(uint16_t)(0x2000u|bytes[off+1u]),c.a)); c.pc+=2; n=4; break;
        case 0xd5db: {
            NEED(rd(b,(uint16_t)(addr+c.x),&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xd5de: case 0xd5e2: case 0xd5f4: case 0xd5f7:
            NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xd5e1: case 0xd5f3: c.y=0; ++c.pc; n=2; break;
        case 0xd5ef: case 0xd604: {
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&v));
            c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        }
        case 0xd5f1: case 0xd606:
            c.pc=(uint16_t)(c.pc+2u+((c.p&2u)?(int8_t)bytes[off+1u]:0));
            n=(c.p&2u)?4:2; break;
        case 0xd608: case 0xd60f:
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd60a: c.p|=1u; ++c.pc; n=2; break;
        case 0xd60b: case 0xd611:
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&v));
            adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xd60d: case 0xd613:
            NEED(wr(b,(uint16_t)(0x2000u|bytes[off+1u]),c.a)); c.pc+=2; n=4; break;
        case 0xd615:
            c.pc=(uint16_t)(c.pc+2u+(!(c.p&1u)?(int8_t)bytes[off+1u]:0));
            n=!(c.p&1u)?4:2; break;
        case 0xd617:
            NEED(rd(b,(uint16_t)(0x2000u|bytes[off+1u]),&v));
            c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd619:
            c.pc=(uint16_t)(c.pc+2u+(!(c.p&2u)?(int8_t)bytes[off+1u]:0));
            n=!(c.p&2u)?4:2;
            break;
        case 0xd61b:
            NEED(call(b,&c,addr)); n=7; f.external_resume_pc=0xd61eu;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd61e:
            c.pc=addr; n=4;
            if (s->wrapper_pc!=0x45e3u || addr!=0xd69au) {
                f.external_resume_pc=c.pc; result=THERON_MAIN_INIT_FAR_CHILD;
            }
            break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0xd570 || c.pc==0xd571 || c.pc==0xd573 || c.pc==0xd575 ||
        c.pc==0xd576 || c.pc==0xd577 || c.pc==0xd57a || c.pc==0xd57b ||
        c.pc==0xd57d || c.pc==0xd57e) {
        NEED(f.active && b->mpr[6]==0x6f && match(b,0xd570,s->first,sizeof s->first));
        switch(c.pc) {
        case 0xd570: c.x=0; ++c.pc; n=2; break;
        case 0xd571: NEED(rd(b,0x2061,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd573: c.pc+=(c.p&2u)?11u:2u; n=(c.p&2u)?4u:2u; break;
        case 0xd575: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd576: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd577: NEED(call(b,&c,0xce53)); n=7; f.external_resume_pc=0xd57a;
            result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd57a: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xd57b: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd57d: c.pc=0xd571; n=4; break;
        case 0xd57e: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else {
        /* A far callee returned to the instruction after the wrapper JSR.
         * Its address is outside the first child and is owned by the caller. */
        return THERON_MAIN_INIT_INVALID;
    }
    NEED(n);
    if(c.pc==0 && !f.active) return THERON_MAIN_INIT_INVALID;
    (void)lo; (void)hi;
    *cpu=c; *state=f; *cycles=n; return result;
#undef NEED
}
