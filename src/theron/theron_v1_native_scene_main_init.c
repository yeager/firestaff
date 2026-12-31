#include "theron_v1_native_scene_main_gate.h"
extern TheronV1NativeSceneMainResult theron_v1_native_scene_main_us_actor_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_startup_jp_selected_return.h"
#include "theron_v1_startup_low_divide.h"
#include "theron_v1_startup_cf3a.h"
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
/* Bank $6D continues at the taken $D34F branch. */
static const uint8_t us_actor_40fe_next[]={
    0xc9,0x03,0x90,0x1c,0xc9,0x07,0xb0,0x18,0xae,0x00,0x2e,
    0xd0,0x12,0xae,0x01,0x2e,0xf0,0x0e,0x38,0xe9,0x03,0x18,
    0x65,0x3f,0x29,0x03,0xcd,0x02,0x2e,0xd0,0x01,0x60,
    0xae,0x08,0x29,0xbd,0xfc,0x28,0x8d,0x0a,0x29,0xbd,0x00,
    0x29,0x8d,0x0b,0x29,0xbd,0x04,0x29,0x20,0xb0,0xd3
};
/* Source-qualified branches of the US bank-$6D actor dispatcher. */
static const struct { uint16_t pc; uint8_t op,arg; } us_actor_dispatch[]={
    {0xd3b0,0xc9,0x01},
    {0xd3b2,0xf0,0x04},
    {0xd3b4,0xc9,0x02},
    {0xd3b6,0xd0,0x07},
    {0xd3bf,0xc9,0x03},
    {0xd3c1,0x90,0x0b},
    {0xd3c3,0xc9,0x07},
    {0xd3c5,0xb0,0x07},
    {0xd3ce,0xc9,0x14},
    {0xd3d0,0x90,0x1e},
    {0xd3d2,0xc9,0x1c},
    {0xd3d4,0xb0,0x1a},
    {0xd3f0,0xc9,0x10},
    {0xd3f2,0x90,0x14},
    {0xd3f4,0xc9,0x14},
    {0xd3f6,0xb0,0x10},
    {0xd408,0xc9,0x7d},
    {0xd40a,0x90,0x0a},
    {0xd416,0xc9,0x1c},
    {0xd418,0x90,0x14},
    {0xd41a,0xc9,0x43},
    {0xd41c,0xb0,0x10},
    {0xd42e,0xc9,0x07},
    {0xd430,0x90,0x19},
    {0xd432,0xc9,0x0c},
    {0xd434,0xb0,0x15},
    {0xd44b,0xc9,0x53},
    {0xd44d,0xd0,0x1f},
    {0xd46e,0xc9,0x54},
    {0xd470,0xd0,0x1c},
    {0xd48e,0xc9,0x64},
    {0xd490,0x90,0x42},
    {0xd4d4,0xc9,0x6f},
    {0xd4d6,0x90,0x55},
    {0xd52d,0xc9,0x46},
    {0xd52f,0xd0,0x06},
    {0xd537,0xc9,0x47},
    {0xd539,0xd0,0x06},
    {0xd541,0xc9,0x50},
    {0xd543,0xd0,0x10},
    {0xd548,0xf0,0x07},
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
static const uint8_t us_visibility_coordinates[]={
    0x73,0x2b,0x29,0xb7,0x20,0x02,0x00,0xa5,0xb7,0x29,0x80,0x85,
    0xb5,0xa5,0xb8,0x29,0x01,0xf0,0x02,0xa9,0x40,0x18,0x65,0xb5,
    0x4a,0x4a,0x85,0xb5,0xa5,0xb7,0x29,0x40,0x18,0x65,0xb5,0x85,
    0xb5,0x64,0xb6,0x82,0x86,0xb7,0xe8,0xec,0xfa,0x2d,0xd0,0x03,
    0x4c,0x59,0xdc,0xca,0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x03,
    0x4c,0x59,0xdc,
};
static const uint8_t us_visibility_bounds[]={
    0xbd,0x98,0x29,0xdd,0xa0,0x29,0xbd,0x9c,0x29,0xfd,0xa4,0x29,
    0xb0,0x73,0xa9,0x02,0x20,0xcf,0x5d,0x85,0xbb,0xa9,0x03,0x20,
    0xcf,0x5d,0x18,0x65,0xbb,0x85,0xba,0x7d,0x00,0x2a,0xc5,0xb5,
    0x90,0x5b,0xbd,0xa4,0x29,0xa8,0xbd,0xa0,0x29,0xaa,0xa9,0x28,
    0x20,0x76,0x5a,0x86,0xb3,0x84,0xb4,0xa6,0xb7,0xad,0xfb,0x2d,
    0xf0,0x04,0x06,0xb3,0x26,0xb4,0xe6,0xb3,0xd0,0x02,0xe6,0xb4,
    0xa9,0x10,0x38,0xe5,0xba,0xc9,0x07,0x90,0x02,0xa9,0x07,0x20,
    0x08,0xdd,0x18,0xbd,0x98,0x29,0x65,0xb3,0x9d,0x98,0x29,0xbd,
    0x9c,0x29,0x65,0xb4,0x9d,0x9c,0x29,0xbd,0xa0,0x29,0xdd,0x98,
    0x29,0xbd,0xa4,0x29,0xfd,0x9c,0x29,0xb0,0x0c,0xbd,0xa0,0x29,
    0x9d,0x98,0x29,0xbd,0xa4,0x29,0x9d,0x9c,0x29,0xbd,0xa0,0x29,
    0xdd,0x98,0x29,0xb0,0x11,0x38,0xbd,0x98,0x29,0xe9,0x01,0x9d,
    0x98,0x29,0xbd,0x9c,0x29,0xe9,0x00,0x9d,0x9c,0x29,0xa4,0xb7,
    0xad,0x2c,0x2a,0x0d,0x7c,0x2a,0xf0,0x11,0x38,0xad,0x2c,0x2a,
    0xe9,0x01,0x8d,0x2c,0x2a,0xad,0x7c,0x2a,0xe9,0x00,0x8d,0x7c,
    0x2a,0xc8,0xc8,0xc8,0xc8,0xc0,0x50,0x90,0xdf,
};
static const uint8_t us_visibility_scale[]={
    0xa6,0xb7,0xa9,0x04,0x85,0xb3,0xbd,0x90,0x29,0x85,0xb1,0xbd,
    0x94,0x29,0x85,0xb2,0x46,0xb2,0x66,0xb1,0xbd,0x88,0x29,0xc5,
    0xb1,0xbd,0x8c,0x29,0xe5,0xb2,0xb0,0x06,0xe6,0xb3,0xe6,0xb3,
    0x80,0xea,0x64,0xb1,0x64,0xb2,0xbd,0x94,0x29,0x3a,0xf0,0x08,
    0xc9,0x06,0x90,0x05,0xa9,0x06,0x80,0x01,0x1a,0x85,0xb9,0xad,
    0xfb,0x2d,0xf0,0x02,0x06,0xb9,0xad,0x2b,0x29,0x38,0xed,0x2e,
    0x29,0x85,0x8a,0xad,0x2c,0x29,0xed,0x2f,0x29,0x85,0x8b,0xad,
    0x2d,0x29,0xed,0x30,0x29,0x05,0x8b,0xd0,0x06,0xa5,0x8a,0xc9,
    0x50,0x90,0x08,0xe6,0xb9,0xa5,0x8b,0xf0,0x02,0xe6,0xb9,0x64,
    0xba,0xa9,0x04,0xc5,0xb3,0x90,0x02,0xe6,0xba,0xbd,0xb4,0x29,
    0x10,0x11,0xc9,0xfe,0xb0,0x14,0xa5,0xba,0xf0,0x07,0xa5,0xb9,
    0x20,0x69,0xdc,
};
/* $DB44 clamps the two signed geometry extents after $DD09 returns. */
/* $DB6A computes the signed projection terms after the extent clamp. */
/* $DB93 checks the projected length, then prepares the lookup index. */
/* $DBEA selects the visibility mask and updates seven indexed entries.
 * $DC16 is a separate far call and remains outside this owner. */
/* $DC16 calls the bank-$6A three-byte difference helper. */
/* $DC1B updates visibility bits and chooses the next coordinate pass. */
/* $DC63 selects the bank-$6A index loop at $DBE8. */
/* $DA0E uses the three-byte inline copy, then tests the indexed slot.
 * Its nonempty branch calls $5B99 and remains a separate owner. */
static const uint8_t us_visibility_loop_body[]={
    0x20,0x40,0x45,0x03,0x86,0xbb,0xbd,0x70,0x29,0x85,0xb9,0xa5,0xb9,0xd0,0x01,0x60
};
/* $DA1E calls the resident slot predicate, then tests bit $10 of $B9. */
static const uint8_t us_visibility_slot_test[]={
    0x20,0x99,0x5b,0x85,0xba,0xa5,0xb9,0x29,0x10,0xf0,0x45
};
static const uint8_t us_visibility_slot_predicate[]={
    0x8a,0x1a,0xa8,0xc5,0xdb,0xd0,0x03,0xa9,0x01,0x60,0x62,0x60
};
static const uint8_t us_visibility_slot_nonempty[]={
    0xa6,0xbb,0xbd,0x78,0x29,0x1d,0x7c,0x29,0xf0,0x24,0xa9,0x01,
};
static const uint8_t us_visibility_slot_empty[]={
    0x8a,
};
static const uint8_t us_visibility_slot_tail[]={
    0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x03,0x4c,0xe2,0xdb,0xa5,
    0xb9,0x29,0x01,0xf0,0x72,0xa5,0xbb,0xcd,0xf4,0x2d,0xd0,0x04,
    0xa0,0xb0,0x80,0x02,0xa0,0x40,0x84,0x09,
};
static const uint8_t us_visibility_draw_transfer[]={
    0x20,0xc2,0x43,0xa9,0x03,0x20,0xed,0x44,0xa4,0xb7,0xb9,0x2c,
    0x77,0x3a,0x8d,0xd5,0xd7,0x18,0x69,0x11,0x8d,0xd6,0xd7,0xb9,
    0x5a,0x77,0x38,0xe9,0x29,0x8d,0xd7,0xd7,0x18,0x69,0x11,0x8d,
    0xd8,0xd7,0xa5,0xb5,0x30,0x08,
};
static const uint8_t us_visibility_draw_status[]={
    0xad,0xa1,0x27,0x85,0x07,0x60,
};
static const uint8_t us_visibility_draw_follow[]={
    0x20,0xe6,0x5b,0x85,0xb6,0xa6,0xb9,0xf0,0x10,0xa6,0xbb,0xe0,
    0x01,0xd0,0x0a,0xc9,0x3e,0xf0,0x04,0xc9,0x0e,0xd0,0x02,0xe6,
    0xb6,0xa9,0x05,0xc5,0xbb,0x90,0x10,0xa6,0xba,0xa4,0xbb,0xb9,
    0xe4,0xd7,0x3d,0x74,0x29,0xf0,0x04,0xa9,0x0c,0x85,0xb5,
};
static const uint8_t us_visibility_draw_finish[]={
    0xa5,0xbb,0xc9,0x01,0xd0,0x12,0xa5,0xb5,0x10,0x02,0xa9,0x02,
    0xa6,0xba,0xe8,0xec,0x1d,0x2e,0xd0,0x02,0xa9,0x08,0x85,0xb5,
    0xa5,0xb9,0xf0,0x32,
};
static const uint8_t us_visibility_draw_out[]={
    0xa6,0xb7,0xa5,0xb6,0x20,0xce,
};
static const uint8_t us_visibility_draw_projection[]={
    0x20,0x8f,0x5b,0xb9,0x0c,0x2c,0x85,0x36,0xb9,0x84,0x2c,0x85,
    0x37,
};
static const uint8_t us_visibility_draw_bounds[]={
    0xa5,0x36,0xc9,0xff,0xd0,0x40,0xa5,0x37,0xc9,0xff,0xd0,0x3a,
    0xa9,0x05,0xc5,0xbb,0x90,0x1a,0xa5,0xbb,0x0a,0x18,0x69,0x64,
    0x85,0xb6,0xa4,0xbb,0xb9,0xe4,0xd7,0x3d,0x74,0x29,0xf0,0x06,
    0xe6,0xb6,0xa9,0x0c,0x85,0xb5,0x80,0x18,0xa5,0xbb,0xc9,0x0a,
    0x90,0x0e,0xc9,0x0e,0xb0,0x0a,0x38,0xe9,0x0a,0x18,0x69,0x60,
    0x85,0xb6,0x80,0x04,0xa9,0xff,0x85,0xb6,0x80,0x2f,
};
static const uint8_t us_visibility_draw_extent[]={0xa5,0xba,0x0a,0x18,0x65,0xbb,0x80,0x05,0xa5,0xbb,0x18,0x69,0x08,0x85,0xb7,0xa5,0xbb,0xc9,0x1e,0x90,0x13,0xa5,0xbb,0x38,0xe9,0x1e,0x0a,0xaa,0xbd,0x0b,0x2e,0x85,0x36,0xbd,0x0c,0x2e,0x85,0x37,0x80,0x11,0xa6,0xba,0xa5,0xbb};
static const uint8_t us_visibility_draw_result[]={0x20,0x99,0x5b,0x84,0xb8,0x85,0xb9,0xa5,0xb9,0xd0,0x17,0xa9,0x01,0xc5,0xbb,0xb0,0x01,0x60,0xad,0xfa,0x2d,0xc5,0xb8,0xd0,0x01,0x60};
static const uint8_t us_visibility_draw_copy[]={
    0x20,0x40,0x45,0x07,0x85,0xbb,0x86,0xba,0xa9,0xff,0x85,0xb5,
    0xbd,0x78,0x29,0x1d,0x7c,0x29,0xd0,0x01,0x60,
};
static const uint8_t us_visibility_draw_counter[]={
    0x20,0xaf,0xd6,0x68,0x38,0xe9,0x01,0xb0,0xf4,0xa5,0xba,0xf0,
    0x06,0xa5,0xb9,0x09,0x40,0x85,
};
static const uint8_t us_visibility_draw_predicate[]={
    0xda,0x20,0x99,0x5b,0xa8,0xf0,0x05,0x20,0xe3,0x45,0xed,0x92,
    0xfa,0x60,
};
static const uint8_t us_visibility_draw_tail[]={
    0x20,0xa1,0xd6,0xa5,0xb9,0x09,0x40,0x85,0xb9,0xa6,0xbb,0xbd,
    0x48,0x29,0x38,0xe5,0x3f,0x29,0x03,0x85,0x8a,0xa5,0xb9,0x29,
    0x04,0xf0,0x0f,0xbd,0x44,0x29,0x38,0xe5,0x3f,0x29,0x03,0xa4,
    0x8a,0x20,0xe3,0x45,0xb6,0x08,0xa5,0xb9,0x29,0x08,0xf0,0x28,
};
static const uint8_t us_visibility_slot_extent[]={
    0x86,0xbb,0x9c,0xb4,0x28,0xa9,0x00,0xdd,0x78,0x29,0xa9,0x00,
    0xfd,0x7c,0x29,0xb0,0x06,0x62,0x44,0x4b,0x8d,0xb4,0x28,0x9c,
    0xb5,0x28,0xa9,0x00,0xdd,0x88,0x29,0xa9,0x00,0xfd,0x8c,0x29,
    0xb0,0x07,0xa9,0x10,0x44,0x35,0x8d,0xb5,0x28,0x9c,0xb6,0x28,
};
/* $D98A/$D9A0 BSR $D9D7 computes the live extent pointers. */
static const uint8_t us_visibility_extent_helper[]={
    0x18,0x65,0xbb,0xaa,0xbd,0x78,0x29,0x85,0x14,0xbd,0x7c,0x29,
    0x85,0x15,0xda,0xa9,0x19,0x85,0x16,0x64,0x17,0x20,0xbb,0x59
};
static const uint8_t us_visibility_extent_finish[]={
    0x73,0x1a,0x20,0x0d,0x20,0x04,0x00,0xfa,0xbd,0x80,0x29,0x85,0x11,
    0xbd,0x84,0x29,0x85,0x12,0x20,0xbf,0x5a,0x8a,0xc9,0x1a,0x90,0x02,
    0xa9,0x19,0xa6,0xbb,0x60
};
static const uint8_t us_visibility_slot_flags_tail[]={0xa5,0xba,0xf0,0x0b,0xa6,0xbb};
static const uint8_t us_visibility_slot_draw[]={
    0x20,0x99,0x5d,
};
static const uint8_t us_visibility_slot_flags[]={
    0xa5,0xb9,0x29,0x02,0xf0,0x4d,0xa6,0xbb,0x20,0x74,0xd9,
};
static const uint8_t us_visibility_slot_draw_flags[]={
    0xa5,0xb9,0x29,0x20,0xf0,0x1e,0xa9,0x01,0xa4,0xba,0xf0,0x02,
    0xa9,0x05,0xa6,0xbb,0x48,
};
static const uint8_t us_visibility_slot_clear[]={
    0xa6,0xbb,0x9e,0x70,0x29,0x60,
};
static const uint8_t us_visibility_loop_call[]={0x20,0xe3,0x45,0xe8,0x5b};
static const uint8_t us_visibility_loop[]={
    0x82,0xe4,0xda,0xb0,0x08,0xda,0x20,0x0e,0xda,0xfa,0xe8,0x80,0xf4,0x60
};
static const uint8_t us_visibility_post[]={
    0xc9,0x3c,0xb0,0x19,0xad,0xfb,0x2d,0xd0,0x14,0xbd,0x44,0x29,
    0xc5,0x3f,0xf0,0x0d,0xa5,0x3f,0x9d,0x44,0x29,0x9e,0x60,0x29,
    0xa9,0x04,0x20,0xa5,0x5b,0xa9,0x02,0x20,0xa5,0x5b,0x8a,0x1a,
    0xc5,0xdb,0xd0,0x16,0xad,0x0a,0x2e,0xc9,0x00,0xd0,0x02,0x80,
    0x08,0xad,0x05,0x2e,0x0d,0x03,0x2e,0xf0,0x05,0xa9,0x08,0x20,
    0xa5,0x5b,0xa6,0xb7,0xe8,0xe4,0xda,0xb0,0x03,0x4c,0x52,0xd9,
};
static const uint8_t us_visibility_call[]={0x20,0xe3,0x45,0x7e,0x52};
static const uint8_t us_visibility_difference[]={
    0xad,0x2b,0x29,0x38,0xed,0xeb,0x27,0x85,0x8a,0xad,0x2c,0x29,0xed,0xec,
    0x27,0xd0,0x0b,0xad,0x2d,0x29,0xed,0xed,0x27,0xd0,0x03,0xa5,0x8a,0x60,
    0xa9,0xff,0x60
};
static const uint8_t us_visibility_mask[]={
    0xa9,0x3f,0xac,0xfb,0x2d,0xd0,0x02,0xa9,0xff,0x2d,0x2b,0x29,0xd0,0x1e,
    0xa9,0x00,0x48,0x20,0x8f,0x5b,0x02,0xbd,0xf4,0x29,0xdd,0x10,0x2a,0xf0,
    0x08,0xb0,0x02,0x1a,0x1a,0x3a,0x9d,0xf4,0x29,0x02,0x68,0x1a,0xc9,0x07,
    0x90,0xe4
};
static const uint8_t us_visibility_index[]={
    0xbd,0x04,0x2a,0x18,0x69,0x0c,0xc5,0xb5,0xf0,0x4d,0x90,0x4b,0xbd,0x80,
    0x29,0x0a,0xbd,0x84,0x29,0x2a,0x1a,0x85,0xb9,0xad,0xfb,0x2d,0xf0,0x02,
    0x06,0xb9,0xa9,0x0a
};
static const uint8_t us_visibility_projection[]={
    0xbd,0x78,0x29,0xdd,0x80,0x29,0xbd,0x7c,0x29,0xfd,0x84,0x29,0xb0,0x72,
    0xbd,0x94,0x29,0x4a,0x85,0x8b,0xbd,0x90,0x29,0x6a,0x46,0x8b,0x6a,0x85,
    0x8a,0xbd,0x88,0x29,0xc5,0x8a,0xbd,0x8c,0x29,0xe5,0x8b,0x90,0x57
};
static const uint8_t us_visibility_clamp[]={
    0xbd,0xb4,0x29,0x10,0x0e,0xc9,0xfc,0xb0,0x0a,0xa9,0x00,0x9d,0xb0,
    0x29,0xa9,0xfc,0x9d,0xb4,0x29,0xbd,0xbc,0x29,0x10,0x0e,0xc9,0xfc,
    0xb0,0x0a,0xa9,0x00,0x9d,0xb8,0x29,0xa9,0xfc,0x9d,0xbc,0x29
};
static const uint8_t us_visibility_geometry[]={
    0x20,0x69,0xdc,0x80,0x0d,0x80,0x28,0x62,0x38,0xe5,0xb9,0x20,
    0x69,0xdc,0xa5,0xba,0xf0,0x0a,0xbd,0xb0,0x29,0x38,0xe9,0x02,
    0x80,0x0d,0x80,0x13,0xa5,0xb3,0x4a,0x85,0x8a,0xbd,0xb0,0x29,
    0x38,0xe5,0x8a,0x9d,0xb0,0x29,0xb0,0x03,0xde,0xb4,0x29,0xbd,
    0xbc,0x29,0x10,0x11,0xc9,0xfe,0xb0,0x14,0xa5,0xba,0xf0,0x07,
    0xa5,0xb9,0x20,0x69,0xdc,0x80,0x0d,0x80,0x2c,0x62,0x38,0xe5,
    0xb9,0x20,0x69,0xdc,0xa5,0xba,0xf0,0x0d,0xbd,0xb8,0x29,0xd0,
    0x03,0xde,0xbc,0x29,0xde,0xb8,0x29,0x80,0x14,0xa5,0xb3,0x4a,
    0x4a,0x85,0x8a,0xbd,0xb8,0x29,0x38,0xe5,0x8a,0x9d,0xb8,0x29,
    0xb0,0x03,0xde,0xbc,0x29,0xc6,0xb3,0xf0,0x1e,0x38,0xbd,0x88,
    0x29,0xe5,0xb1,0x85,0x8a,0xbd,0x8c,0x29,0xe5,0xb2,0x85,0x8b,
    0xa5,0x8a,0xdd,0x90,0x29,0xa5,0x8b,0xfd,0x94,0x29,0xb0,0x03,
    0x4c,0x91,0xda,0xa5,0xb1,0xa4,0xb2,0x20,0x09,0xdd,
};
static const uint8_t us_visibility_offset[]={
    0xc2,0xc9,0x80,0x90,0x01,0x88,0x18,0x65,0xb1,0x85,0xb1,0x98,
    0x65,0xb2,0x85,0xb2,0x60,
};
static const uint8_t us_visibility_clip[]={
    0xe0,0xff,0xf0,0x59,0x85,0x8a,0x84,0x8b,0xbd,0x88,0x29,0x38,
    0xe5,0x8a,0x9d,0x88,0x29,0xbd,0x8c,0x29,0xe5,0x8b,0x9d,0x8c,
    0x29,0x10,0x23,0x62,0x38,0xfd,0x88,0x29,0x85,0x8a,0x62,0xfd,
    0x8c,0x29,0x4a,0x85,0x8b,0x66,0x8a,0x8a,0xda,0x9e,0x88,0x29,
    0x9e,0x8c,0x29,0x82,0xa0,0x00,0x20,0xe3,0x45,0xb8,0xd1,0xfa,
    0x80,0x1a,0xbd,0x90,0x29,0xdd,0x88,0x29,0xbd,0x94,0x29,0xfd,
    0x8c,0x29,0xb0,0x0c,0xbd,0x90,0x29,0x9d,0x88,0x29,0xbd,0x94,
    0x29,0x9d,0x8c,0x29,0xa9,0x02,0x20,0xa5,0x5b,0x60,
};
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
        uint8_t bounds[sizeof us_visibility_bounds];
        if(!code(t,n,md5,base,0x6e,0xd969,bounds,sizeof bounds) ||
           memcmp(bounds,us_visibility_bounds,sizeof bounds)) return false;
        uint8_t clip[sizeof us_visibility_clip],bit[7];
        static const uint8_t bit_code[]={0x1d,0x70,0x29,0x9d,0x70,0x29,0x60};
        if(!code(t,n,md5,base,0x6e,0xdd09,clip,sizeof clip) ||
           memcmp(clip,us_visibility_clip,sizeof clip) ||
           !code(t,n,md5,base,0x68,0x5ba5,bit,sizeof bit) ||
           memcmp(bit,bit_code,sizeof bit)) return false;
        uint8_t transfer[sizeof us_visibility_draw_transfer],status[sizeof us_visibility_draw_status];
        if(!code(t,n,md5,base,0x6a,0xd7a8,transfer,sizeof transfer) ||
           memcmp(transfer,us_visibility_draw_transfer,sizeof transfer) ||
           !code(t,n,md5,base,0x68,0x43c2,status,sizeof status) ||
           memcmp(status,us_visibility_draw_status,sizeof status)) return false;
        uint8_t draw_projection_bytes[sizeof us_visibility_draw_projection],draw_bounds_bytes[sizeof us_visibility_draw_bounds];
        if(!code(t,n,md5,base,0x6a,0xd70a,draw_projection_bytes,sizeof draw_projection_bytes) ||
           memcmp(draw_projection_bytes,us_visibility_draw_projection,sizeof draw_projection_bytes) ||
           !code(t,n,md5,base,0x6a,0xd717,draw_bounds_bytes,sizeof draw_bounds_bytes) ||
           memcmp(draw_bounds_bytes,us_visibility_draw_bounds,sizeof draw_bounds_bytes)) return false;
        uint8_t draw_extent[sizeof us_visibility_draw_extent];
        if(!code(t,n,md5,base,0x6a,0xd6de,draw_extent,sizeof draw_extent) ||
           memcmp(draw_extent,us_visibility_draw_extent,sizeof draw_extent)) return false;
        uint8_t draw_result[sizeof us_visibility_draw_result];
        if(!code(t,n,md5,base,0x6a,0xd6c4,draw_result,sizeof draw_result) ||
           memcmp(draw_result,us_visibility_draw_result,sizeof draw_result)) return false;
        uint8_t draw_copy[sizeof us_visibility_draw_copy],counter[sizeof us_visibility_draw_counter];
        if(!code(t,n,md5,base,0x6a,0xd6af,draw_copy,sizeof draw_copy) ||
           memcmp(draw_copy,us_visibility_draw_copy,sizeof draw_copy) ||
           !code(t,n,md5,base,0x6a,0xdb55,counter,sizeof counter) ||
           memcmp(counter,us_visibility_draw_counter,sizeof counter)) return false;
        uint8_t draw_pred[sizeof us_visibility_draw_predicate],draw_tail[sizeof us_visibility_draw_tail];
        if(!code(t,n,md5,base,0x6a,0xd6a1,draw_pred,sizeof draw_pred) ||
           memcmp(draw_pred,us_visibility_draw_predicate,sizeof draw_pred) ||
           !code(t,n,md5,base,0x6a,0xdb6e,draw_tail,sizeof draw_tail) ||
           memcmp(draw_tail,us_visibility_draw_tail,sizeof draw_tail)) return false;
        uint8_t extent[sizeof us_visibility_slot_extent];
        if(!code(t,n,md5,base,0x6a,0xd978,extent,sizeof extent) ||
           memcmp(extent,us_visibility_slot_extent,sizeof extent)) return false;
        uint8_t slot_copy[6];
        if(!code(t,n,md5,base,0x6a,0xd974,slot_copy,sizeof slot_copy) ||
           memcmp(slot_copy,(const uint8_t[]){0x20,0x40,0x45,0x01,0x86,0xbb},sizeof slot_copy)) return false;
        uint8_t draw[sizeof us_visibility_slot_draw],flags[sizeof us_visibility_slot_flags];
        uint8_t draw_flags[sizeof us_visibility_slot_draw_flags],clear[sizeof us_visibility_slot_clear];
        uint8_t flags_tail[sizeof us_visibility_slot_flags_tail];
        if(!code(t,n,md5,base,0x6a,0xda8e,draw,sizeof draw) ||
           memcmp(draw,us_visibility_slot_draw,sizeof draw) ||
           !code(t,n,md5,base,0x6a,0xdaf1,flags,sizeof flags) ||
           memcmp(flags,us_visibility_slot_flags,sizeof flags) ||
           !code(t,n,md5,base,0x6a,0xdb44,draw_flags,sizeof draw_flags) ||
           memcmp(draw_flags,us_visibility_slot_draw_flags,sizeof draw_flags) ||
           !code(t,n,md5,base,0x6a,0xdbe2,clear,sizeof clear) ||
           memcmp(clear,us_visibility_slot_clear,sizeof clear) ||
           !code(t,n,md5,base,0x6a,0xdb68,flags_tail,sizeof flags_tail) ||
           memcmp(flags_tail,us_visibility_slot_flags_tail,sizeof flags_tail)) return false;
        uint8_t slot_nonempty[sizeof us_visibility_slot_nonempty],slot_empty[sizeof us_visibility_slot_empty],slot_tail[sizeof us_visibility_slot_tail];
        if(!code(t,n,md5,base,0x6a,0xda29,slot_nonempty,sizeof slot_nonempty) ||
           memcmp(slot_nonempty,us_visibility_slot_nonempty,sizeof slot_nonempty) ||
           !code(t,n,md5,base,0x6a,0xda57,slot_empty,sizeof slot_empty) ||
           memcmp(slot_empty,us_visibility_slot_empty,sizeof slot_empty) ||
           !code(t,n,md5,base,0x6a,0xda6e,slot_tail,sizeof slot_tail) ||
           memcmp(slot_tail,us_visibility_slot_tail,sizeof slot_tail)) return false;
        uint8_t slot_test[sizeof us_visibility_slot_test],slot_predicate[sizeof us_visibility_slot_predicate];
        if(!code(t,n,md5,base,0x6a,0xda1e,slot_test,sizeof slot_test) ||
           memcmp(slot_test,us_visibility_slot_test,sizeof slot_test) ||
           !code(t,n,md5,base,0x68,0x5b99,slot_predicate,sizeof slot_predicate) ||
           memcmp(slot_predicate,us_visibility_slot_predicate,sizeof slot_predicate)) return false;
        uint8_t loop_body[sizeof us_visibility_loop_body];
        if(!code(t,n,md5,base,0x6a,0xda0e,loop_body,sizeof loop_body) ||
           memcmp(loop_body,us_visibility_loop_body,sizeof loop_body)) return false;
        uint8_t loop_call[sizeof us_visibility_loop_call],loop_code[sizeof us_visibility_loop];
        if(!code(t,n,md5,base,0x6e,0xdc63,loop_call,sizeof loop_call) ||
           memcmp(loop_call,us_visibility_loop_call,sizeof loop_call) ||
           !code(t,n,md5,base,0x6a,0xdbe8,loop_code,sizeof loop_code) ||
           memcmp(loop_code,us_visibility_loop,sizeof loop_code)) return false;
        uint8_t post_code[sizeof us_visibility_post];
        if(!code(t,n,md5,base,0x6e,0xdc1b,post_code,sizeof post_code) ||
           memcmp(post_code,us_visibility_post,sizeof post_code)) return false;
        uint8_t dc_call[sizeof us_visibility_call],difference[sizeof us_visibility_difference];
        if(!code(t,n,md5,base,0x6e,0xdc16,dc_call,sizeof dc_call) ||
           memcmp(dc_call,us_visibility_call,sizeof dc_call) ||
           !code(t,n,md5,base,0x6a,0xd27e,difference,sizeof difference) ||
           memcmp(difference,us_visibility_difference,sizeof difference)) return false;
        uint8_t mask_code[sizeof us_visibility_mask];
        if(!code(t,n,md5,base,0x6e,0xdbea,mask_code,sizeof mask_code) ||
           memcmp(mask_code,us_visibility_mask,sizeof mask_code)) return false;
        uint8_t index[sizeof us_visibility_index];
        if(!code(t,n,md5,base,0x6e,0xdb93,index,sizeof index) ||
           memcmp(index,us_visibility_index,sizeof index)) return false;
        uint8_t projection[sizeof us_visibility_projection];
        if(!code(t,n,md5,base,0x6e,0xdb6a,projection,sizeof projection) ||
           memcmp(projection,us_visibility_projection,sizeof projection)) return false;
        uint8_t clamp[sizeof us_visibility_clamp];
        if(!code(t,n,md5,base,0x6e,0xdb44,clamp,sizeof clamp) ||
           memcmp(clamp,us_visibility_clamp,sizeof clamp)) return false;
        uint8_t geometry[sizeof us_visibility_geometry],offset[sizeof us_visibility_offset];
        if(!code(t,n,md5,base,0x6e,0xdaaa,geometry,sizeof geometry) ||
           memcmp(geometry,us_visibility_geometry,sizeof geometry) ||
           !code(t,n,md5,base,0x6e,0xdc69,offset,sizeof offset) ||
           memcmp(offset,us_visibility_offset,sizeof offset)) return false;
        uint8_t scale[sizeof us_visibility_scale];
        if(!code(t,n,md5,base,0x6e,0xda26,scale,sizeof scale) ||
           memcmp(scale,us_visibility_scale,sizeof scale)) return false;
        uint8_t coords[sizeof us_visibility_coordinates];
        if(!code(t,n,md5,base,0x6e,0xd92a,coords,sizeof coords) ||
           memcmp(coords,us_visibility_coordinates,sizeof coords)) return false;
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
/* $D9EF follows the product return. The saved X and the two BSR
 * callers remain live until $D9F6 restores X. */
static bool us_extent_finish_frame(const TheronV1NativeMainInit *f,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool saved)
{
    if(!f || !f->active || !f->inner || f->target!=0xdbe8u ||
       f->next_pc!=0xdc68u || f->saved_mpr!=0x69u || f->inner_saved_mpr!=0x6eu ||
       !b || b->mpr[6]!=0x6au || !c || c->sp!=(saved?0xe9u:0xeau)) return false;
    const uint8_t frame[]={0x8b,0xd9,0x7d,0x45,0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,
        0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
    uint8_t v;
    for(unsigned i=0;i<sizeof frame;i++) {
        if(i==10u) continue;
        if(!rd(b,(uint16_t)(0x21ebu+i),&v) ||
           (i==0u ? (v!=0x8bu && v!=0xa1u && v!=0xc9u) : v!=frame[i])) return false;
    }
    return match(b,0xd9ef,us_visibility_extent_finish,sizeof us_visibility_extent_finish) &&
           match(b,0xd9d7,us_visibility_extent_helper,sizeof us_visibility_extent_helper);
}
bool theron_v1_native_main_init_us_extent_tii_owns(const TheronV1NativeMainInit *f,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    return c && c->pc==0xd9efu && !(c->p&0x28u) &&
           us_extent_finish_frame(f,b,c,true);
}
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
    /* $D799's slot query retains PHY and the inline-helper restore frame. */
    if(pair_stack(b,sp,off,0xd79bu) && pair_stack(b,sp,off+3u,0x457du)) {
        static const uint8_t outer[]={0x27,0x46,0x6e,0xfa,0xdc};
        for(unsigned i=0;i<sizeof outer;i++)
            if(!pair_eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+5u+i)),outer[i])) return false;
        return match(b,0xd799,(const uint8_t[]){0x20,0x64,0x5b,0xc9,0xfa},5);
    }
    /* $D75D enters the same pair query from the visibility loop. */
    if(pair_stack(b,sp,off,0xd75fu)) {
        static const uint8_t draw[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,
            0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        for(unsigned i=0;i<sizeof draw;i++)
            if(i!=4u && i!=9u &&
               !pair_eq(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u+i)),draw[i])) return false;
        return match(b,0xd75d,us_visibility_draw_follow,sizeof us_visibility_draw_follow) &&
            match(b,0xd6c4,us_visibility_draw_result,sizeof us_visibility_draw_result);
    }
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
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && (b->mpr[6]==0x6au || b->mpr[6]==0x6eu) && b->mpr[7]==0u;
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
            if(!pair_root(b,c.sp,3) &&
               (!pair_stack(b,c.sp,3,0x5b80u) || !pair_root(b,c.sp,6))) return false;
        } else if(!pair_stack(b,c.sp,1,0xc2c8u) || !pair_root(b,c.sp,3)) return false;
    } else if(wrap) {
        if(!pair_root(b,c.sp,1) &&
           (!pair_stack(b,c.sp,1,0x5b80u) || !pair_root(b,c.sp,4))) return false;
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
/* $5A76 divides the rectangle extent. The $D7D5 caller
 * retains its saved Y and the banked rectangle frame. */
static bool us_actor_rectangle_divide(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xc9, 0x00, 0xf0, 0x42, 0x84, 0x0d, 0xa0, 0xff, 0x84, 0x13, 0xc2, 0xc5, 0x0d, 0x90, 0x02, 0xd0, 0x06, 0xc8, 0x0a, 0x06, 0x13, 0x80, 0xf4, 0x85, 0x11, 0x5a, 0x98, 0x18, 0x69, 0x08, 0xa8, 0xa5, 0x0d, 0x22, 0x0a, 0x22, 0x2a, 0xb0, 0x04, 0xc5, 0x11, 0x90, 0x03, 0xe5, 0x11, 0xe8, 0x88, 0xd0, 0xf0, 0x85, 0x0d, 0x25, 0x13, 0x7a, 0xf0, 0x04, 0x4a, 0x88, 0xd0, 0xfc, 0x85, 0x0b, 0xa5, 0x13, 0x49, 0xff, 0x25, 0x0d, 0xa8, 0x60, 0xaa, 0xa8, 0x60};
    uint8_t v;
    const uint8_t frame[]={0xd7,0xd7};
    if(!cpu || !cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68u ||
       b->mpr[6]!=0x6eu || !match(b,0x5a76,code,sizeof code) ||
       !match(b,0x21e6,frame,sizeof frame) ||
       !match(b,0x21e9,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0xfa,0xdc},7))
        return false;
    unsigned off=(uint16_t)(cpu->pc-0x5a76u);
    switch(off) { case 0x00u: case 0x02u: case 0x04u: case 0x06u: case 0x08u: case 0x0au: case 0x0bu: case 0x0du: case 0x0fu: case 0x11u: case 0x12u: case 0x13u: case 0x15u: case 0x17u: case 0x19u: case 0x1au: case 0x1bu: case 0x1cu: case 0x1eu: case 0x1fu: case 0x21u: case 0x22u: case 0x23u: case 0x24u: case 0x25u: case 0x27u: case 0x29u: case 0x2bu: case 0x2du: case 0x2eu: case 0x2fu: case 0x31u: case 0x33u: case 0x35u: case 0x36u: case 0x38u: case 0x39u: case 0x3au: case 0x3cu: case 0x3eu: case 0x40u: case 0x42u: case 0x44u: case 0x45u: case 0x46u: case 0x47u: case 0x48u: break; default: return false; }

    bool saved=off>=0x1au && off<=0x35u;
    if(cpu->sp!=(saved?0xe4u:0xe5u)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=2; uint8_t lo=0,hi=0;
    uint8_t op=code[off], arg=off+1u<sizeof code?code[off+1u]:0;
#define R(dst) do { if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|arg),&(dst))) return false; } while(0)
#define W(val) do { if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|arg),(val))) return false; } while(0)
    switch(op) {
    case 0xc9: c.p=(uint8_t)((c.p&~1u)|(c.a>=arg?1u:0u)); nz(&c,(uint8_t)(c.a-arg)); c.pc+=2; break;
    case 0xf0: case 0x90: case 0xd0: case 0xb0: case 0x80: {
        bool take=op==0x80 || (op==0xf0?!!(c.p&2u):op==0xd0?!(c.p&2u):
                  op==0x90?!(c.p&1u):!!(c.p&1u));
        c.pc+=2; if(take) c.pc=(uint16_t)(c.pc+(int8_t)arg);
        n=take?4:2; break;
    }
    case 0x84: W(c.y); c.pc+=2; n=4; break;
    case 0x85: W(c.a); c.pc+=2; n=4; break;
    case 0xa0: c.y=arg; nz(&c,c.y); c.pc+=2; break;
    case 0xc2: c.y=0; ++c.pc; break;
    case 0xc5: R(v); c.p=(uint8_t)((c.p&~1u)|(c.a>=v?1u:0u)); nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; break;
    case 0x0a: case 0x2a: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|(op==0x2a?carry:0u)); nz(&c,c.a); ++c.pc; break;
    }
    case 0x06: R(v); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v<<=1;
        W(v); nz(&c,v); c.pc+=2; n=6; break;
    case 0x5a: if(!push(b,&c,c.y)) return false; ++c.pc; n=3; break;
    case 0x7a: if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
    case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; break;
    case 0x69: adc(&c,arg); c.pc+=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; break;
    case 0xa5: R(c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x22: v=c.a; c.a=c.x; c.x=v; ++c.pc; n=3; break;
    case 0xe5: {
        R(v); uint8_t old=c.a; unsigned borrow=(c.p&1u)?0u:1u;
        c.a=(uint8_t)(old-v-borrow);
        c.p=(uint8_t)((c.p&~0x41u)|((unsigned)old>=(unsigned)v+borrow?1u:0u)|
            (((old^v)&(old^c.a)&0x80u)?0x40u:0u));
        nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; break;
    case 0x88: --c.y; nz(&c,c.y); ++c.pc; break;
    case 0x25: R(v); c.a&=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; break;
    case 0x49: c.a^=arg; nz(&c,c.a); c.pc+=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; break;
    case 0x60:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xd7u || hi!=0xd7u) return false;
        c.pc=0xd7d8u; n=7; break;
    default: return false;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}


/* $5ABF is the division entry used by $D2CA. The zero case shares
 * the final TXA/TAY/RTS with the preceding division routine. */
/* Shared clip instructions. Callers authenticate their own live frame. */
static bool us_visibility_clip_body(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
       !match(b,0xdd09,us_visibility_clip,sizeof us_visibility_clip)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v;
#define CNEED(x) do { if(!(x)) return false; } while(0)
    switch(c.pc) {
        case 0xdd09: c.p=(uint8_t)((c.p&~1u)|(c.x>=0xffu));
            nz(&c,(uint8_t)(c.x-0xffu)); c.pc+=2; n=2; break;
        case 0xdd0b: c.pc=(c.p&2u)?0xdd66u:0xdd0du; n=(c.p&2u)?4:2; break;
        case 0xdd0d: case 0xdd0f:
            CNEED(wr(b,c.pc==0xdd0du?0x208au:0x208bu,c.pc==0xdd0du?c.a:c.y));
            c.pc+=2; n=4; break;
        case 0xdd11: case 0xdd1a: case 0xdd47: case 0xdd4d: case 0xdd55: case 0xdd5b: {
            unsigned off=c.pc-0xdd09u;
            uint16_t addr=(uint16_t)(us_visibility_clip[off+1u] |
                                    ((unsigned)us_visibility_clip[off+2u]<<8));
            CNEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xdd14: c.p|=1u; ++c.pc; n=2; break;
        case 0xdd15: case 0xdd1d:
            CNEED(rd(b,c.pc==0xdd15u?0x208au:0x208bu,&v));
            adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xdd17: case 0xdd1f: case 0xdd58: case 0xdd5e: {
            unsigned off=c.pc-0xdd09u;
            uint16_t addr=(uint16_t)(us_visibility_clip[off+1u] |
                                    ((unsigned)us_visibility_clip[off+2u]<<8));
            CNEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        }
        case 0xdd22: c.pc=(c.p&0x80u)?0xdd24u:0xdd47u; n=(c.p&0x80u)?2:4; break;
        case 0xdd24: case 0xdd2b: c.a=0; ++c.pc; n=2; break;
        case 0xdd25: c.p|=1u; ++c.pc; n=2; break;
        case 0xdd26: case 0xdd2c: case 0xdd50:
            CNEED(rd(b,(uint16_t)((c.pc==0xdd26u?0x2988u:0x298cu)+c.x),&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xdd29: case 0xdd30:
            CNEED(wr(b,c.pc==0xdd29u?0x208au:0x208bu,c.a)); c.pc+=2; n=4; break;
        case 0xdd2f: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0xdd32: CNEED(rd(b,0x208a,&v)); {
            uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7));
            CNEED(wr(b,0x208a,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xdd34: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdd35: CNEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xdd36: case 0xdd39: {
            uint16_t addr=c.pc==0xdd36u?0x2988u:0x298cu;
            CNEED(wr(b,(uint16_t)(addr+c.x),0)); c.pc+=3; n=5; break;
        }
        case 0xdd3c: c.x=0; ++c.pc; n=2; break;
        case 0xdd3d: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xdd44: CNEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xdd45: c.pc=0xdd61u; n=4; break;
        case 0xdd4a: CNEED(rd(b,(uint16_t)(0x2988u+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xdd53: c.pc=(c.p&1u)?0xdd61u:0xdd55u; n=(c.p&1u)?4:2; break;
        case 0xdd61: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdd63: CNEED(call(b,&c,0x5ba5u)); n=7; break;
        default: return false;
    }
#undef CNEED
    *cpu=c; *cycles=n; return true;
}

static bool us_actor_distance_divide(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xaa,0xa8,0x60,0xa5,0x11,0x05,0x12,0xf0,0xf7,0x64,0x13,0xa2,0x10,0x86,0xc4,0xa6,0x0f,0xa4,0x10,0xc4,0x12,0x90,0x11,0xd0,0x04,0xe4,0x11,0x90,0x0b,0xe6,0xc4,0x06,0x11,0x26,0x12,0x38,0x26,0x13,0x80,0xeb,0x06,0x0d,0x26,0x0e,0x8a,0x2a,0xaa,0x98,0x2a,0xa8,0xc4,0x12,0x90,0x11,0xd0,0x04,0xe4,0x11,0x90,0x0b,0x8a,0x38,0xe5,0x11,0xaa,0x98,0xe5,0x12,0xa8,0xe6,0x0d,0xc6,0xc4,0xd0,0xdd,0x8a,0x25,0x13,0xa4,0x0e,0xa6,0x0d,0x60};
    if(!cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68u || (b->mpr[6]!=0x6au && b->mpr[6]!=0x6eu) ||
       !match(b,0x5abc,code,sizeof code)) return false;
    bool rectangle=b->mpr[6]==0x6eu && cpu->sp==0xedu &&
        match(b,0x21ee,(const uint8_t[]){0x04,0xdd,0,0x27,0x46,0x6d,0x9b,0xcd,0,0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41},18);
    if(!rectangle && (b->mpr[6]!=0x6au || cpu->sp!=0xe0u ||
       !match(b,0x21e1,(const uint8_t[]){0x0a,0xd3,0x27,0x46,0x6e},5))) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=2; uint8_t v=0,lo,hi;
    unsigned off=(uint16_t)(c.pc-0x5abcu);
    if(off>=sizeof code) return false;
    uint8_t op=code[off],arg=off+1<sizeof code?code[off+1]:0;
    uint16_t addr=(uint16_t)(0x2000u|arg);
    switch(op) {
    case 0xa5: if(!rd(b,addr,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x05: if(!rd(b,addr,&v)) return false; c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x64: if(!wr(b,addr,0)) return false; c.pc+=2; n=4; break;
    case 0xa2: c.x=arg; nz(&c,c.x); c.pc+=2; break;
    case 0x86: if(!wr(b,addr,c.x)) return false; c.pc+=2; n=4; break;
    case 0xa6: case 0xa4:
        if(!rd(b,addr,op==0xa6?&c.x:&c.y)) return false;
        nz(&c,op==0xa6?c.x:c.y); c.pc+=2; n=4; break;
    case 0xc4: case 0xe4: {
        if(!rd(b,addr,&v)) return false;
        uint8_t reg=op==0xc4?c.y:c.x;
        c.p=(uint8_t)((c.p&~1u)|(reg>=v)); nz(&c,(uint8_t)(reg-v));
        c.pc+=2; n=4; break;
    }
    case 0xf0: case 0x90: case 0xd0: case 0x80: {
        bool take=op==0x80 || (op==0xf0?!!(c.p&2u):
                  op==0x90?!(c.p&1u):!(c.p&2u));
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
    }
    case 0xe6: case 0xc6:
        if(!rd(b,addr,&v)) return false;
        v=(uint8_t)(v+(op==0xe6?1:-1)); if(!wr(b,addr,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x06: case 0x26: {
        if(!rd(b,addr,&v)) return false;
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)((v<<1)|(op==0x26?carry:0u));
        if(!wr(b,addr,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0x38: c.p|=1u; ++c.pc; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); ++c.pc; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; break;
    case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; break;
    case 0x2a: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; break;
    }
    case 0xe5:
        if(!rd(b,addr,&v)) return false;
        adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 0x25:
        if(!rd(b,addr,&v)) return false;
        c.a&=v; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x60:
        if(c.pc!=0x5b0eu && c.pc!=0x5abeu) return false;
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
           lo!=(rectangle?0x04u:0x0au) || hi!=(rectangle?0xddu:0xd3u)) return false;
        c.pc=rectangle?0xdd05u:0xd30bu; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $D2CA retains the $D75E far-call frame through both arithmetic calls. */
static bool us_actor_distance_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xb9,0x90,0x29,0x85,0x8c,0xb9,0x94,0x29,0x4a,0x66,0x8c,0x85,0x8d,0xbe,0x88,0x29,0x86,0x16,0xb9,0x8c,0x29,0x85,0x17,0xc5,0x8d,0x90,0x06,0xd0,0x30,0xe4,0x8c,0xb0,0x2c,0x5a,0x46,0x8b,0x66,0x8a,0x73,0x8a,0x20,0x14,0x20,0x02,0x00,0x20,0xbb,0x59,0x73,0x1a,0x20,0x0d,0x20,0x02,0x00,0x73,0x8c,0x20,0x11,0x20,0x02,0x00,0x20,0xbf,0x5a,0x8a,0x18,0x65,0x8a,0x85,0x8a,0x98,0x65,0x8b,0x85,0x8b,0x7a,0x60};
    if(!cycles || (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[6]!=0x6au ||
       !match(b,0xd2ca,code,sizeof code) ||
       !match(b,0x21e3,(const uint8_t[]){0x27,0x46,0x6e},3) ||
       !match(b,0x21e6,(const uint8_t[]){0x62,0xd7},2) ||
       !match(b,0x21e9,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0xfa,0xdc},7))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-0xd2cau),n;
    uint8_t v;
    if(c.sp!=(off>=34u && off<=76u?0xe1u:0xe2u)) return false;
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),&(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
#define G(x) do { if(!(x)) return false; } while(0)
    switch(off) {
    case 0: case 5: case 18: {
        uint16_t base=(uint16_t)((0x2990u)+
            (off==5u?4:off==18u?-4:0));
        G(R((uint16_t)(base+c.y),c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 3: case 11: case 21:
        G(W((uint16_t)(0x2080u+(off==3u?0x0cu:off==11u?0x0du:0x17u)),
            c.a));
        c.pc+=2; n=4; break;
    case 8:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
        ++c.pc; n=2; break;
    case 9: {
        G(R(0x208c,v)); uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7));
        G(W(0x208c,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 13:
        G(R((uint16_t)((0x2988u)+c.y),c.x));
        nz(&c,c.x); c.pc+=3; n=5; break;
    case 16: G(W(0x2016,c.x)); c.pc+=2; n=4; break;
    case 23: G(R(0x208d,v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
    case 25:
        if (!(c.p&1u)) { c.pc+=8; n=4; } else { c.pc+=2; n=2; }
        break;
    case 27:
        if (!(c.p&2u)) { c.pc+=0x32; n=4; } else { c.pc+=2; n=2; }
        break;
    case 29:
        G(R(0x208c,v));
        c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u));
        nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
    case 31:
        if (c.p&1u) { c.pc+=46; n=4; }
        else { c.pc+=2; n=2; }
        break;
    case 33: G(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 34: {
        G(R(0x208b,v)); c.p=(uint8_t)((c.p&~1u)|(v&1u));
        v>>=1; G(W(0x208b,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 36: {
        G(R(0x208a,v)); uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7));
        G(W(0x208a,v)); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 38: case 48: case 55: {
        uint16_t src=off==38?0x208au:off==48?0x201au:0x208cu;
        uint16_t dst=off==38?0x2014u:off==48?0x200du:0x2011u;
        for (unsigned i=0;i<2;i++) { G(R((uint16_t)(src+i),v)); G(W((uint16_t)(dst+i),v)); }
        c.pc+=7; n=29; break;
    }
    case 45: case 62: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        G(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=off==45?(0x59bbu):(0x5abfu);
        n=7; break;
    }
    case 65: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 66: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 67: G(R(0x208a,v)); adc(&c,v); c.pc+=2; n=4; break;
    case 69: G(W(0x208a,c.a)); c.pc+=2; n=4; break;
    case 71: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 72: G(R(0x208b,v)); adc(&c,v); c.pc+=2; n=4; break;
    case 74: G(W(0x208b,c.a)); c.pc+=2; n=4; break;
    case 76: G(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 77: {
        uint8_t lo,hi; G(pop(b,&c,&lo) && pop(b,&c,&hi));
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    }
    default: return false;
    }

    *cpu=c; *cycles=n;
#undef G
#undef W
#undef R
    return true;
}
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
            (pair_root(b,c->sp,off+4u) ||
             (pair_stack(b,c->sp,off+4u,0x5b80u) && pair_root(b,c->sp,off+7u)));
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
    bool slot=c.pc>=0x5b62u && c.pc<=0x5b98u;
    bool query=c.pc>=0x5bc8u && c.pc<=0x5be4u;
    bool range=c.pc>=0x58c8u && c.pc<=0x58e5u;
    bool row=c.pc>=0xc2c6u && c.pc<=0xc2dbu;
    ROW(slot || query || range || row);
    ROW(b->mpr[2]==0x68u && (b->mpr[6]==0x6au || b->mpr[6]==0x6eu) &&
        match(b,0x5b62,us_inline_slot,sizeof us_inline_slot) &&
        match(b,0x5bc8,us_inline_query,sizeof us_inline_query) &&
        match(b,0x58c8,us_inline_range,sizeof us_inline_range) &&
        (b->mpr[6]==0x6eu || match(b,0xc2c6,us_inline_row,sizeof us_inline_row)));
    unsigned frame=0; uint8_t lo,hi;
    if(slot) {
        unsigned caller;
        if(c.pc==0x5b62u || c.pc==0x5b64u || c.pc==0x5b8cu) caller=1;
        else if(c.pc>=0x5b8fu && c.pc<=0x5b98u) {
            ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) && lo==0x67u &&
                rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) && hi==0x5bu);
            caller=4;
        } else caller=2;
        ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+caller)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+caller+1u)),&hi) &&
            ((hi==0xd7u && lo==0x9bu) || (hi==0xc2u &&
            (lo==0xafu || (lo==0xb6u && c.pc!=0x5b62u)))));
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
    if(slot && pair_stack(b,c.sp,frame-2u,0xd79bu)) {
        ROW(pair_root(b,c.sp,frame-2u));
    } else {
        const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x69,0xa6,0x40};
        for(unsigned i=0;i<sizeof outer;i++)
            ROW(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+frame+i)),&lo) && lo==outer[i]);
    }
    unsigned n=0;
    switch(c.pc) {
    case 0x5b62: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5b64: ROW(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0x5b65: ROW(call(b,&c,0x5b8f)); n=7; break;
    case 0x5b8f: case 0x5b90:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5b91: ROW(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
    case 0x5b93: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5b94: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5b95: ROW(rd(b,0x208a,&lo)); adc(&c,lo); c.pc+=2; n=4; break;
    case 0x5b97: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5b98: ROW(rts(b,&c) && c.pc==0x5b68u); n=7; break;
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
    bool row=theron_v1_native_main_init_us_upload_row_owns(b,&caller);
    if(!row && theron_v1_startup_extent_bitmap_owns(b,&caller))
        row=true;
    if(!row && theron_v1_startup_4e44_row_owns(b,&caller))
        row=true;
    return row &&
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
static bool extent_post_row_owns(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    if(!c || c->pc<0xb9deu || c->pc>0xba06u) return false;
    TheronV1ColdCpu root=*c; root.pc=0xb9c9u;
    return theron_v1_startup_extent_bitmap_owns(b,&root) ||
        (upload_word(b,0x2001u,0x4f0du) &&
         (upload_word(b,0x21e6u,0x4ee1u) ||
          (upload_word(b,0x21e6u,0x4eedu) && upload_word(b,0x4eecu,0x1144u)) ||
          (upload_word(b,0x4eecu,0x1144u) && upload_word(b,0x4f0cu,0x48aeu))) &&
         theron_v1_startup_4e44_row_owns(b,&root));
}
static bool us_upload_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cycles || (!theron_v1_native_main_init_us_upload_row_owns(b,cpu) &&
       !extent_post_row_owns(b,cpu)) ||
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

#include "theron_v1_native_scene_us_cdae.h"
#include "theron_v1_native_scene_us_ce15.h"
#include "theron_v1_native_scene_us_refresh.h"

/* Restore the nine scene scratch bytes saved by the banked $4540
 * trampoline. The enclosing $4627/$5D8B returns remain on the stack. */
static bool us_scene_restore_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!b || !cpu || !cycles || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
       (cpu->p&0x28u) || !pair_stack(b,cpu->sp,1,0x4627u) ||
       !pair_stack(b,cpu->sp,4,0x5d8bu)) return false;
    uint8_t v,bank;
    if(!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+3u)),&bank) || bank!=0x6du)
        return false;
    for(unsigned i=0;i<sizeof us_inline_restore;i++)
        if(!rd(b,(uint16_t)(0x457eu+i),&v) ||
           (i!=0x1cu && i!=0x20u && v!=us_inline_restore[i])) return false;
    TheronV1ColdCpu c=*cpu; unsigned n;
    switch(c.pc) {
    case 0x457e: case 0x4580:
        if(!wr(b,c.pc==0x457eu?0x20d8u:0x20d9u,c.pc==0x457eu?c.a:c.y)) return false;
        c.pc+=2; n=4; break;
    case 0x4582: if(!rd(b,0x20d6,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x4584: if(!rd(b,(uint16_t)(0x22ffu+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x4587: case 0x458e: if(!wr(b,c.pc==0x4587u?0x459eu:0x459au,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x458a: case 0x458b: case 0x458c:
    case 0x4591: case 0x4593: case 0x4594: {
        goto tail;
    }
    default: goto tail;
    }
    *cpu=c; *cycles=n; return true;
tail:
    switch(c.pc) {
    case 0x458a: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x458b: c.p|=1u; ++c.pc; n=2; break;
    case 0x458c: adc(&c,(uint8_t)~2u); c.pc+=2; n=2; break;
    case 0x4591: if(!rd(b,0x20d6,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4593: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x4594: if(!rd(b,0x459e,&v) || v!=9u) return false;
        adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
    case 0x4597: if(!wr(b,0x20d6,c.a)) return false; c.pc+=2; n=4; break;
    case 0x4599: {
        uint8_t src,len,offset;
        if(!rd(b,0x459a,&src) || !rd(b,0x459e,&len) || len!=9u ||
           !rd(b,0x20d6,&offset) || src!=(uint8_t)(offset+8u) || offset>0xf7u ||
           !push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for(unsigned i=0;i<9;i++)
            if(!rd(b,(uint16_t)(0x2300u+src-i),&v) ||
               !wr(b,(uint16_t)(0x20bbu-i),v)) return false;
        if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc+=7; n=71; break;
    }
    case 0x45a0: if(!rd(b,0x20d9,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x45a2: if(!rd(b,0x20d8,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x45a4: if(!rts(b,&c) || c.pc!=0x4628u) return false; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_scene_tile_frame(TheronV1SceneColdMappedBus *b,uint8_t anchor)
{
    uint8_t bank;
    return pair_stack(b,anchor,1,0xc241u) && pair_stack(b,anchor,3,0xc14du) &&
        pair_stack(b,anchor,5,0x457du) && pair_stack(b,anchor,7,0x4627u) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+9u)),&bank) && bank==0x6du &&
        pair_stack(b,anchor,10,0x5d8bu);
}
static bool us_scene_tile_lookup_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    for(unsigned off=1;off<=6;off++)
        if(pair_stack(b,sp,off,0x5101u) &&
           us_scene_tile_frame(b,(uint8_t)(sp+off+1u))) return true;
    return false;
}
static bool us_c28a_square_stack(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    for(unsigned off=1;off<=10;off++)
        if(pair_stack(b,sp,off,0xc2a8u) && pair_stack(b,sp,off+2u,0x457du))
            return true;
    return false;
}
#include "theron_v1_native_scene_us_square_post.h"
#include "theron_v1_native_scene_us_pose_tail.h"
static bool us_nested_square_owns(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    for(unsigned off=0;off<=9;off++)
        if(us_nested_square_frame(b,(uint8_t)(sp+off))) return true;
    return false;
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
    if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xc23eu &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       c.pc>=0xc313u && c.pc<=0xc33eu && us_nested_tail_frame(b,c.sp)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_nested_pose_postcopy(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xc23eu &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       c.pc>=0x59bbu && c.pc<=0x5a44u && pair_stack(b,c.sp,1,0x5164u) &&
       pair_stack(b,c.sp,4,0x518bu) &&
       (pair_stack(b,c.sp,6,0xc2ecu) || pair_stack(b,c.sp,6,0xc310u)) &&
       us_nested_tail_frame(b,(uint8_t)(c.sp+7u))) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             pair_type_product(b,&c,&n));
        if(c.pc==0x5165u) NEED(c.sp==(uint8_t)(cpu->sp+2u));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xc23eu &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0x5147u && c.pc<=0x517du) ||
        (c.pc>=0x5111u && c.pc<=0x5117u) ||
        (c.pc>=0x44edu && c.pc<=0x44f6u)) &&
       (pair_stack(b,c.sp,1,0x518bu) ||
        pair_stack(b,(uint8_t)(c.sp+1u),1,0x518bu) ||
        pair_stack(b,(uint8_t)(c.sp+2u),1,0x518bu) ||
        pair_stack(b,(uint8_t)(c.sp+3u),1,0x518bu) ||
        pair_stack(b,(uint8_t)(c.sp+4u),1,0x518bu))) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_nested_pose_builder(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xc23eu &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0xc2a9u && c.pc<=0xc311u) ||
        (c.pc>=0x5109u && c.pc<=0x5117u &&
         (pair_stack(b,c.sp,1,0xc2bdu) || pair_stack(b,c.sp,1,0xc2ffu) ||
          pair_stack(b,c.sp,1,0xc306u)))) &&
       us_nested_tail_frame(b,(uint8_t)(c.sp+((c.pc>=0x5109u && c.pc<=0x5117u)?2u:0u)))) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_nested_pose_tail(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xc23eu &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6du && c.pc>=0x517eu && c.pc<=0x5196u &&
       (pair_stack(b,c.sp,1,0xc2ecu) || pair_stack(b,c.sp,1,0xc310u)) &&
       us_nested_tail_frame(b,(uint8_t)(c.sp+2u))) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_nested_pose_pointer(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xc23eu &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0x4fd3u && c.pc<=0x502au) ||
        (c.pc>=0x50ccu && c.pc<=0x50f5u) ||
        (c.pc>=0x4facu && c.pc<=0x4fb6u) ||
        (c.pc>=0x44edu && c.pc<=0x44f6u) ||
        (c.pc>=0x4515u && c.pc<=0x452bu)) && us_nested_square_owns(b,c.sp)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_nested_square_post(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && c.pc>=0x457eu && c.pc<=0x45a4u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             us_scene_restore_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0x50ccu && c.pc<0x50f6u) ||
        (c.pc>=0x4facu && c.pc<=0x4fb6u) ||
        (c.pc>=0x44edu && c.pc<=0x44f6u && !us_c28a_square_stack(b,c.sp)))) {
        bool frame=false;
        const uint8_t outer[]={0x8c,0xc2,0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,
            0x78,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        /* The lookup's BSR return sits beneath its temporary registers,
         * normalization call and mapper frame. */
        for(unsigned off=1;off<=6;off++)
            if(pair_stack(b,c.sp,off,0x5101u) &&
               match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+off+2u)),outer,sizeof outer))
                frame=true;
        NEED(frame && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             match(b,0xc28a,(const uint8_t[]){0x20,0xf6,0x50},3));
        TheronV1NativeSceneTileLookupResult lr=theron_v1_native_scene_tile_lookup_step(
            &us_cdae_lookup,b,&c,&n);
        NEED(lr!=THERON_NATIVE_TILE_LOOKUP_INVALID);
        if(lr==THERON_NATIVE_TILE_LOOKUP_RETURN) NEED(c.pc==0x5102u);
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       (c.pc==0x50f6u || c.pc==0x50f9u || c.pc==0x50fbu || c.pc==0x50feu ||
        c.pc==0x5100u || c.pc==0x5102u || c.pc==0x5103u || c.pc==0x5105u ||
        c.pc==0x5106u || c.pc==0x5108u ||
        c.pc==0x4fb7u || c.pc==0x4fb9u || c.pc==0x4fbbu || c.pc==0x4fbdu ||
        c.pc==0x4fbeu || c.pc==0x4fbfu || c.pc==0x4fc0u || c.pc==0x4fc2u ||
        c.pc==0x4fc4u || c.pc==0x4fc6u) && !us_c28a_square_stack(b,c.sp)) {
        bool inner=c.pc>=0x4fb7u && c.pc<=0x4fc6u;
        uint8_t anchor=(uint8_t)(c.sp+(inner?2u:0u));
        const uint8_t frame[]={0x8c,0xc2,0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,
            0x78,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0xc28a,(const uint8_t[]){0x20,0xf6,0x50},3) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),frame,sizeof frame) &&
             (!inner || pair_stack(b,c.sp,1,c.pc<=0x4fbfu?0x50f8u:0x50fdu)));
        TheronV1NativeSceneTileGateResult gr=theron_v1_native_scene_tile_gate_step(
            &us_cdae_gate,b,&c,&n);
        NEED(gr!=THERON_NATIVE_TILE_GATE_INVALID);
        if(gr==THERON_NATIVE_TILE_GATE_RETURN) NEED(c.pc==0xc28du);
        if(gr==THERON_NATIVE_TILE_GATE_LOOKUP) NEED(c.pc==0x50ccu);
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       (c.pc==0x4fc7u || c.pc==0x4fcbu || c.pc==0x4fcdu ||
        c.pc==0x4fcfu || c.pc==0x4fd1u ||
        (c.pc>=0x4fb7u && c.pc<=0x4fc6u))) {
        bool sub=c.pc>=0x4fb7u && c.pc<=0x4fc6u;
        uint8_t anchor=(uint8_t)(c.sp+(sub?2u:0u)+(c.pc==0x4fc7u?0u:2u));
        static const uint8_t leaf[]={0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,
            0x60,0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60};
        static const uint8_t body[]={0x20,0x40,0x45,0x03,0x44,0xea,0xb0,0x10,
            0x44,0xef,0xb0,0x0c};
        static const uint8_t frame[]={0x42,0x50,0x3a,0x50,0xa8,0xc2,0x7d,0x45,
            0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0x4fb7,leaf,sizeof leaf) && match(b,0x4fc7,body,sizeof body) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),frame,sizeof frame) &&
             (c.pc==0x4fc7u || pair_stack(b,(uint8_t)(anchor-2u),1,0x457du)) &&
             (!sub || c.pc==0x4fcbu || c.pc==0x4fcfu || (c.pc==0x4fc6u ? pair_stack(b,c.sp,1,0x4fd0u) :
                (pair_stack(b,c.sp,1,0x4fccu) || pair_stack(b,c.sp,1,0x4fd0u)))));
        switch(c.pc) {
        case 0x4fc7: NEED(call(b,&c,0x4540u)); n=7; break;
        case 0x4fcb: case 0x4fcf: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=c.pc==0x4fcbu?0x4fb7u:0x4fc0u; n=8; break; }
        case 0x4fcd: case 0x4fd1: {
            bool take=!!(c.p&1u); c.pc=take?0x4fdfu:(uint16_t)(c.pc+2u);
            n=take?4:2; break; }
        case 0x4fb7: case 0x4fc0: {
            uint8_t v=c.pc==0x4fb7u?c.x:c.y;
            c.p|=1u; nz(&c,v); c.pc+=2; n=2; break; }
        case 0x4fb9: case 0x4fbd: case 0x4fc2:
            if(c.pc==0x4fbdu) { NEED(rts(b,&c) && c.pc==0x4fcdu); n=7; }
            else { bool take=!!(c.p&0x80u); c.pc=take?0x4fbeu:(uint16_t)(c.pc+2u); n=take?4:2; }
            break;
        case 0x4fbb: case 0x4fc4: {
            uint8_t v,a=c.pc==0x4fbbu?c.x:c.y;
            NEED(rd(b,c.pc==0x4fbbu?0x202du:0x202eu,&v));
            c.p=(uint8_t)((c.p&~1u)|(a>=v)); nz(&c,(uint8_t)(a-v));
            c.pc+=2; n=4; break; }
        case 0x4fbe: c.p|=1u; ++c.pc; n=2; break;
        case 0x4fbf: { uint8_t lo,hi;
            NEED(pop(b,&c,&lo) && pop(b,&c,&hi) && hi==0x4fu && (lo==0xccu || lo==0xd0u));
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break; }
        case 0x4fc6: NEED(rts(b,&c) && c.pc==0x4fd1u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0x5039u && c.pc<=0x503fu) ||
        (c.pc>=0x5040u && c.pc<=0x506eu) ||
        (c.pc>=0x44edu && c.pc<=0x44f6u))) {
        bool mapper=c.pc>=0x44edu && c.pc<=0x44f6u;
        bool sub=mapper || c.pc>=0x5040u;
        unsigned pushed=mapper?(c.pc==0x44edu || c.pc==0x44f6u?0u:
            c.pc==0x44eeu || c.pc==0x44f5u?1u:2u):0u;
        uint8_t anchor=(uint8_t)(c.sp+(sub?2u:0u)+(mapper?2u+pushed:0u));
        static const uint8_t frame[]={0xa8,0xc2,0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,
            0x78,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        static const uint8_t code[]={0x44,0x05,0x86,0x36,0x84,0x37,0x60,
            0x20,0xc7,0x4f,0xe0,0xff,0xd0,0x09,0xc0,0xff,0xd0,0x05,0xa2,0xfe,0xa0,0xff,0x60,
            0x8a,0x0a,0xaa,0x98,0x2a,0xa8,0x8a,0x18,0x69,0x31,0x85,0x3a,
            0x98,0x69,0x70,0x85,0x3b,0xa9,0x0c,0x20,0xed,0x44,0xc2,
            0xb1,0x3a,0xaa,0xc8,0xb1,0x3a,0xa8,0x60};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0x5039,code,sizeof code) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),frame,sizeof frame) &&
             (!sub || pair_stack(b,(uint8_t)(anchor-2u),1,0x503au)) &&
             (!mapper || (pair_stack(b,c.sp,pushed+1u,0x5065u) &&
              match(b,0x44ed,us_pair_mapper,sizeof us_pair_mapper))));
        switch(c.pc) {
        case 0x5039: /* BSR 040 */
            NEED(push(b,&c,0x50) && push(b,&c,0x3a)); c.pc=0x5040; n=8; break;
        case 0x5040: NEED(call(b,&c,0x4fc7u)); n=7; break;
        case 0x5043: case 0x5047: {
            uint8_t v=c.pc==0x5043u?c.x:c.y;
            c.p=(uint8_t)((c.p&~1u)|(v>=0xffu)); nz(&c,(uint8_t)(v-0xffu));
            c.pc+=2; n=2; break; }
        case 0x5045: case 0x5049: { bool take=!(c.p&2u);
            c.pc=take?0x5050u:(uint16_t)(c.pc+2u); n=take?4:2; break; }
        case 0x504b: c.x=0xfe; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0x504d: c.y=0xff; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x504f: case 0x506e: NEED(rts(b,&c) && c.pc==0x503bu); n=7; break;
        case 0x5050: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5051: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5052: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x5053: case 0x505c: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5054: { unsigned carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
            nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x5055: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5056: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5057: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x5058: case 0x505d: adc(&c,c.pc==0x5058u?0x31u:0x70u);
            c.pc+=2; n=2; break;
        case 0x505a: case 0x505f: NEED(wr(b,c.pc==0x505au?0x203au:0x203bu,c.a));
            c.pc+=2; n=4; break;
        case 0x5061: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5063: NEED(call(b,&c,0x44edu)); n=7; break;
        case 0x44ed: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 0x44ee: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x44f0: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x44f2: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 0x44f4: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x44f5: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 0x44f6: NEED(rts(b,&c) && c.pc==0x5066u); n=7; break;
        case 0x5066: c.y=0; ++c.pc; n=2; break;
        case 0x5067: case 0x506b:
            NEED(rd(b,0x203a,&lo) && rd(b,0x203b,&hi) &&
                 rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x5069: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x506a: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x506d: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x503b: case 0x503d:
            NEED(wr(b,c.pc==0x503bu?0x2036u:0x2037u,c.pc==0x503bu?c.x:c.y));
            c.pc+=2; n=4; break;
        case 0x503f: NEED(rts(b,&c) && c.pc==0xc2a9u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0xc28du && c.pc<=0xc2b9u) ||
        (c.pc>=0x5109u && c.pc<=0x5110u))) {
        bool face=c.pc>=0x5109u && c.pc<=0x5110u;
        uint8_t anchor=(uint8_t)(c.sp+(face?2u:0u));
        const uint8_t frame[]={0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,
            0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        static const uint8_t code[]={0x29,0xe0,0x85,0xb1,0xc9,0x00,0xd0,0x05,
            0x20,0x09,0x51,0x85,0x54,0x64,0xb9,0x64,0xb8,0x64,0xb7,0x64,0xb6,
            0xa6,0xaf,0xa4,0xae,0x20,0x39,0x50,
            0xa5,0x54,0xc9,0xff,0xd0,0x42,0xa5,0x36,0xc9,0xfe,0xd0,0x04,
            0xa5,0x37,0xc9,0xff,0xf0,0x58};
        static const uint8_t facing[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),frame,sizeof frame) &&
             match(b,0xc28d,code,sizeof code) && match(b,0x5109,facing,sizeof facing) &&
             (!face || pair_stack(b,c.sp,1,0xc297u)));
        switch(c.pc) {
        case 0xc28d: c.a&=0xe0u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc28f: NEED(wr(b,0x20b1,c.a)); c.pc+=2; n=4; break;
        case 0xc291: c.p=(uint8_t)(c.p|1u); nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc293: { bool take=!(c.p&2u);
            c.pc=take?0xc29au:0xc295u; n=take?4:2; break; }
        case 0xc295: NEED(call(b,&c,0x5109u)); n=7; break;
        case 0x5109: NEED(rd(b,0x2037,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x510b: case 0x510c: case 0x510d: {
            unsigned carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
            nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x510e: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5110: NEED(rts(b,&c) && c.pc==0xc298u); n=7; break;
        case 0xc298: NEED(wr(b,0x2054,c.a)); c.pc+=2; n=4; break;
        case 0xc29a: case 0xc29c: case 0xc29e: case 0xc2a0:
            NEED(wr(b,(uint16_t)(0x2000u|code[c.pc-0xc28du+1u]),0));
            c.pc+=2; n=4; break;
        case 0xc2a2: case 0xc2a4:
            NEED(rd(b,c.pc==0xc2a2u?0x20afu:0x20aeu,c.pc==0xc2a2u?&c.x:&c.y));
            nz(&c,c.pc==0xc2a2u?c.x:c.y); c.pc+=2; n=4; break;
        case 0xc2a6: NEED(call(b,&c,0x5039u)); n=7; break;
        case 0xc2a9: case 0xc2af: case 0xc2b5:
            NEED(rd(b,c.pc==0xc2a9u?0x2054u:c.pc==0xc2afu?0x2036u:0x2037u,&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc2ab: case 0xc2b1: case 0xc2b7: {
            uint8_t v=c.pc==0xc2b1u?0xfeu:0xffu;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=2; break; }
        case 0xc2ad: case 0xc2b3: case 0xc2b9: {
            bool take=c.pc==0xc2b9u?!!(c.p&2u):!(c.p&2u);
            c.pc=take?(c.pc==0xc2adu?0xc2f1u:c.pc==0xc2b3u?0xc2b9u:0xc313u):
                (uint16_t)(c.pc+2u); n=take?4:2; break; }

        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0xc26cu && c.pc<=0xc28au) || (c.pc>=0x5bc8u && c.pc<=0x5be5u))) {
        bool query=c.pc>=0x5bc8u && c.pc<=0x5be5u;
        uint8_t anchor=(uint8_t)(c.sp+(query?2u:0u));
        const uint8_t frame[]={0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,
            0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        static const uint8_t code[]={0x20,0xc8,0x5b,0x85,0xba,0xa5,0xad,0xd0,0x0d,
            0xa5,0xbb,0xc9,0xff,0xf0,0x07,0xa6,0xaf,0xa4,0xae,0x20,0x8d,0x5d,
            0xa9,0xff,0x85,0x54,0xa6,0xaf,0xa4,0xae,0x20,0xf6,0x50};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0xc26c,code,sizeof code) && match(b,0x5bc8,us_inline_query,sizeof us_inline_query) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),frame,sizeof frame) &&
             (!query || pair_stack(b,c.sp,1,0xc26eu)));
        if(query) switch(c.pc) {
        case 0x5bc8: case 0x5bce:
            NEED(rd(b,c.pc==0x5bc8u?0x2036u:0x2037u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x5bca: case 0x5bd0:
            c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
            c.pc+=2; n=2; break;
        case 0x5bcc: { bool take=!(c.p&2u);
            c.pc=take?0x5bd2u:0x5bceu; n=take?4:2; break; }
        case 0x5bd2: { bool take=!!(c.p&2u);
            c.pc=take?0x5be3u:0x5bd4u; n=take?4:2; break; }
        case 0x5be3: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5be5: NEED(rts(b,&c) && c.pc==0xc26fu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        } else switch(c.pc) {
        case 0xc26c: NEED(call(b,&c,0x5bc8u)); n=7; break;
        case 0xc26f: NEED(wr(b,0x20ba,c.a)); c.pc+=2; n=4; break;
        case 0xc271: case 0xc275: case 0xc282:
            if(c.pc==0xc282u) { c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; }
            else { NEED(rd(b,c.pc==0xc271u?0x20adu:0x20bbu,&c.a)); nz(&c,c.a); c.pc+=2; n=4; }
            break;
        case 0xc273: { bool take=!(c.p&2u);
            c.pc=take?0xc282u:0xc275u; n=take?4:2; break; }
        case 0xc277: c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
            c.pc+=2; n=2; break;
        case 0xc279: { bool take=!!(c.p&2u);
            c.pc=take?0xc282u:0xc27bu; n=take?4:2; break; }
        case 0xc27b: case 0xc286: NEED(rd(b,0x20af,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc27d: case 0xc288: NEED(rd(b,0x20ae,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xc28a:
            NEED(match(b,0xc28a,(const uint8_t[]){0x20,0xf6,0x50},3) && call(b,&c,0x50f6u));
            n=7; break;
        case 0xc284: NEED(wr(b,0x2054,c.a)); c.pc+=2; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du && c.pc==0xc23eu) {
        const uint8_t frame[]={0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,0xc1,
            0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0xc23e,(const uint8_t[]){0x20,0x40,0x45,0x14,0x86,0xaf,0x84,0xae},8) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),frame,sizeof frame) &&
             call(b,&c,0x4540u)); n=7;
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       (c.pc==0xc162u || c.pc==0xc586u || c.pc==0x5d4cu || c.pc==0x5d8du)) {
        bool setup=c.pc==0xc162u || c.pc==0x5d4cu;
        uint8_t anchor=(uint8_t)(c.sp+((setup || c.pc==0x5d8du)?2u:0u)), bank;
        NEED(b->mpr[2]==0x68u && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             pair_stack(b,c.sp,1,setup?0xc578u:c.pc==0xc586u?0xc14du:0xc588u) &&
             pair_stack(b,anchor,1,0xc14du) && pair_stack(b,anchor,3,0x457du) &&
             pair_stack(b,anchor,5,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+7u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,8,0x5d8bu) &&
             match(b,0xc158,(const uint8_t[]){0x85,0x8c,0x64,0xa0,0xa6,0xb6,0xa4,0xb7,0x44,0xec,0x4c,0x4c,0x5d},13) &&
             match(b,0xc576,(const uint8_t[]){0x20,0x58,0xc1,0x80,0x18},5) &&
             match(b,0xc586,(const uint8_t[]){0x20,0x8d,0x5d,0x80,0x08},5) &&
             match(b,0x5d4c,(const uint8_t[]){0x20,0xe3,0x45,0x3e,0xa2,0x60},6) &&
             match(b,0x5d8d,(const uint8_t[]){0x20,0xe3,0x45,0x9a,0xca,0x60},6));
        if(c.pc==0xc162u) { c.pc=0x5d4cu; n=4; }
        else if(c.pc==0xc586u) { NEED(call(b,&c,0x5d8du)); n=7; }
        else {
            NEED(call(b,&c,s->wrapper_pc));
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       (c.pc==0xc51fu || c.pc==0xc526u || c.pc==0xc529u || c.pc==0xc52cu ||
        c.pc==0xc52eu || c.pc==0xc531u || c.pc==0xc534u || c.pc==0xc536u ||
        c.pc==0xc538u || c.pc==0xc53bu || c.pc==0xc53du || c.pc==0xc540u ||
        c.pc==0xc542u || c.pc==0xc545u || c.pc==0xc548u || c.pc==0xc54au ||
        c.pc==0xc54cu || c.pc==0xc54eu || c.pc==0xc550u || c.pc==0xc552u ||
        c.pc==0xc554u || c.pc==0xc559u || c.pc==0xc55au)) {
        uint8_t anchor=(uint8_t)(c.sp+(c.pc<=0xc559u?1u:0u)), bank;
        static const uint8_t code[]={0x73,0x2b,0x29,0x2e,0x29,0x03,0x00,
            0xee,0x8f,0x2d,0xad,0x88,0x2d,0xf0,0x06,0xad,0x8f,0x2d,0x8d,0x92,0x2d,
            0xa6,0xb2,0xa5,0xb4,0x9d,0x93,0x2d,0xa5,0xb5,0x9d,0xab,0x2d,
            0xa5,0xb0,0x9d,0xc3,0x2d,0x9e,0xdb,0x2d,0xa9,0x18,0x85,0x8a,
            0xa9,0x80,0x85,0x8b,0xa6,0xb4,0xa4,0xb5,0x20,0xe3,0x45,0x56,0xd1,
            0x68,0x85,0xb2};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             match(b,0xc51f,code,sizeof code) && pair_stack(b,anchor,1,0xc14du) &&
             pair_stack(b,anchor,3,0x457du) && pair_stack(b,anchor,5,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+7u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,8,0x5d8bu));
        switch(c.pc) {
        case 0xc51f:
            for(unsigned i=0;i<3;i++) NEED(rd(b,(uint16_t)(0x292bu+i),&v) &&
                                           wr(b,(uint16_t)(0x292eu+i),v));
            c.pc+=7; n=35; break;
        case 0xc526: NEED(rd(b,0x2d8f,&v)); ++v; NEED(wr(b,0x2d8f,v));
            nz(&c,v); c.pc+=3; n=7; break;
        case 0xc529: case 0xc52e:
            NEED(rd(b,c.pc==0xc529u?0x2d88u:0x2d8fu,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xc52c: c.pc=(c.p&2u)?0xc534u:0xc52eu; n=(c.p&2u)?4:2; break;
        case 0xc531: NEED(wr(b,0x2d92,c.a)); c.pc+=3; n=5; break;
        case 0xc534: case 0xc550:
            NEED(rd(b,c.pc==0xc534u?0x20b2u:0x20b4u,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc536: case 0xc53b: case 0xc540:
            NEED(rd(b,c.pc==0xc536u?0x20b4u:c.pc==0xc53bu?0x20b5u:0x20b0u,&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc538: case 0xc53d: case 0xc542:
            NEED(wr(b,(uint16_t)((c.pc==0xc538u?0x2d93u:c.pc==0xc53du?0x2dabu:0x2dc3u)+c.x),c.a));
            c.pc+=3; n=5; break;
        case 0xc545: NEED(wr(b,(uint16_t)(0x2ddbu+c.x),0)); c.pc+=3; n=5; break;
        case 0xc548: case 0xc54c: c.a=c.pc==0xc548u?0x18u:0x80u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc54a: case 0xc54e: NEED(wr(b,c.pc==0xc54au?0x208au:0x208bu,c.a)); c.pc+=2; n=4; break;
        case 0xc552: NEED(rd(b,0x20b5,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xc554:
            NEED(call(b,&c,s->wrapper_pc) && !f.inner);
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7; break;
        case 0xc559: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0xc55a: NEED(wr(b,0x20b2,c.a)); c.pc+=2; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       (c.pc==0xc4f6u || c.pc==0xc4f7u || c.pc==0xc4f8u ||
        c.pc==0xc4fdu || c.pc==0xc4feu || c.pc==0xc4ffu ||
        c.pc==0xc734u || c.pc==0xc736u)) {
        bool palette=c.pc==0xc734u || c.pc==0xc736u;
        bool extra=c.pc==0xc4f7u || c.pc==0xc4f8u || c.pc==0xc4fdu;
        uint8_t anchor=(uint8_t)(c.sp+(palette?2u:extra?2u:1u)), bank;
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             pair_stack(b,anchor,1,0xc14du) && pair_stack(b,anchor,3,0x457du) &&
             pair_stack(b,anchor,5,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+7u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,8,0x5d8bu));
        if(palette) {
            NEED(pair_stack(b,c.sp,1,0xc564u) &&
                 match(b,0xc734,(const uint8_t[]){0xa6,0xaf,0x4c,0x73,0x4f},5));
            if(c.pc==0xc734u) { NEED(rd(b,0x20af,&c.x)); nz(&c,c.x); c.pc+=2; n=4; }
            else { c.pc=0x4f73u; n=4; }
        } else {
            NEED(match(b,0xc4f6,(const uint8_t[]){0x48,0x62,0x20,0xe3,0x45,
                 0xf8,0xd0,0x68,0x3a,0xd0,0xf1,0x85,0xb2},13));
            switch(c.pc) {
            case 0xc4f6: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
            case 0xc4f7: c.a=0; ++c.pc; n=2; break;
            case 0xc4f8:
                NEED(!f.inner && call(b,&c,s->wrapper_pc));
                f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7; break;
            case 0xc4fd: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
            case 0xc4fe: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
            case 0xc4ff: { bool take=!(c.p&2u);
                c.pc=take?0xc4f2u:0xc501u; n=take?4:2; break; }
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       (c.pc==0xc6fcu || c.pc==0xc6feu ||
        (c.pc>=0xc4dcu && c.pc<=0xc51au) ||
        (c.pc>=0xc55cu && c.pc<=0xc581u) ||
        (c.pc>=0xc158u && c.pc<=0xc160u && pair_stack(b,c.sp,1,0xc578u)) ||
        c.pc==0xc583u || c.pc==0xc586u || c.pc==0xc589u || c.pc==0xc58bu ||
        c.pc==0xc593u || (c.pc>=0xc596u && c.pc<=0xc5a6u))) {
        /* The selected slot retains the caller of $C141 beneath the
         * optional saved A and the $C593 copy frame. */
        bool saved=c.pc>=0xc4efu && c.pc<=0xc51au;
        bool setup=c.pc>=0xc158u && c.pc<=0xc160u;
        uint8_t anchor=(uint8_t)(c.sp+(saved?1u:setup?2u:0u)), bank;
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             pair_stack(b,anchor,1,0xc14du) && pair_stack(b,anchor,3,0x457du) &&
             pair_stack(b,anchor,5,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+7u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,8,0x5d8bu));
        if(c.pc==0xc6fcu || c.pc==0xc6feu) {
            NEED(match(b,0xc6fc,(const uint8_t[]){0xa9,0x00,0x60},3));
            if(c.pc==0xc6fcu) { c.a=0; nz(&c,c.a); c.pc+=2; n=2; }
            else { NEED(rts(b,&c) && c.pc==0xc14eu); n=7; }
        } else if(c.pc==0xc51au) {
            NEED(match(b,0xc51a,(const uint8_t[]){0x20,0xe3,0x45,0x56,0xd1},5) &&
                 call(b,&c,s->wrapper_pc) && !f.inner);
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; n=7;
        } else if(c.pc==0xc562u) {
            NEED(match(b,0xc55c,(const uint8_t[]){0xa6,0xaf,0xe4,0xb0,0xf0,0x03,
                 0x20,0x34,0xc7,0xff,0xb6,0x2b},12) && call(b,&c,0xc734u));
            n=7;
        } else if((c.pc>=0xc57bu && c.pc<=0xc5a6u) || c.pc==0xc576u || c.pc==0xc579u || setup) {
            /* The selected slot's copy and geometry calls remain under
             * the original $C141 frame. Direct $C14E calls return here. */
            static const uint8_t code[]={0xa6,0xb6,0xa4,0xb7,0xa5,0xab,
                0xf0,0x08,0x20,0x4e,0xc1,0x20,0x8d,0x5d,0x80,0x08,
                0xa5,0x29,0x20,0x19,0x58,0x20,0x58,0xc1,0x20,0x4e,0xc1,
                0x7f,0xb4,0x03,0x4c,0xfc,0xc6,0xa5,0xba,0xc9,0xff,
                0xd0,0x06,0xa5,0xbb,0xc9,0xff,0xf0,0x03};
            NEED(match(b,0xc57b,code,sizeof code));
            if(setup) {
                NEED(pair_stack(b,c.sp,1,0xc578u) &&
                     match(b,0xc158,(const uint8_t[]){0x85,0x8c,0x64,0xa0,
                       0xa6,0xb6,0xa4,0xb7,0x44,0xec},10));
                switch(c.pc) {
                case 0xc158: NEED(wr(b,0x208c,c.a)); c.pc+=2; n=4; break;
                case 0xc15a: NEED(wr(b,0x20a0,0)); c.pc+=2; n=4; break;
                case 0xc15c: case 0xc15e:
                    NEED(rd(b,c.pc==0xc15cu?0x20b6u:0x20b7u,c.pc==0xc15cu?&c.x:&c.y));
                    nz(&c,c.pc==0xc15cu?c.x:c.y); c.pc+=2; n=4; break;
                case 0xc160:
                    NEED(push(b,&c,0xc1u) && push(b,&c,0x61u));
                    c.pc=0xc14eu; n=8; break;
                default: return THERON_MAIN_INIT_INVALID;
                }
            } else switch(c.pc) {
            case 0xc576:
                NEED(match(b,0xc576,(const uint8_t[]){0x20,0x58,0xc1,0x80,0x18},5) &&
                     call(b,&c,0xc158u)); n=7; break;
            case 0xc579:
                NEED(match(b,0xc579,(const uint8_t[]){0x80,0x18},2));
                c.pc=0xc593u; n=4; break;
            case 0xc57b: case 0xc57d: case 0xc57f:
                NEED(rd(b,c.pc==0xc57bu?0x20b6u:c.pc==0xc57du?0x20b7u:0x20abu,&v));
                if(c.pc==0xc57bu) c.x=v; else if(c.pc==0xc57du) c.y=v; else c.a=v;
                nz(&c,v); c.pc+=2; n=4; break;
            case 0xc581: { bool take=!!(c.p&2u);
                c.pc=take?0xc58bu:0xc583u; n=take?4:2; break; }
            case 0xc583: NEED(call(b,&c,0xc14eu)); n=7; break;
            case 0xc589: c.pc=0xc593u; n=4; break;
            case 0xc58b: NEED(rd(b,0x2029,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
            case 0xc593: NEED(call(b,&c,0xc14eu)); n=7; break;
            case 0xc596: NEED(rd(b,0x20b4,&v));
                c.pc=(v&0x80u)?0xc599u:0xc59cu; n=(v&0x80u)?6:8; break;
            case 0xc599: c.pc=0xc6fcu; n=4; break;
            case 0xc59c: case 0xc5a2:
                NEED(rd(b,c.pc==0xc59cu?0x20bau:0x20bbu,&c.a));
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 0xc59e: case 0xc5a4:
                c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
                c.pc+=2; n=2; break;
            case 0xc5a0: case 0xc5a6: {
                bool take=c.pc==0xc5a0u?!(c.p&2u):!!(c.p&2u);
                c.pc=take?(c.pc==0xc5a0u?0xc5a8u:0xc5abu):(uint16_t)(c.pc+2u);
                n=take?4:2; break; }
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else if(c.pc>=0xc55cu && c.pc<=0xc574u) {
            /* The selected slot's palette and geometry checks retain the
             * $C141 caller, unlike the post-wait command owner. */
            static const uint8_t select[]={0xa6,0xaf,0xe4,0xb0,0xf0,0x03,
                0x20,0x34,0xc7,0xff,0xb6,0x2b,0xa5,0xba,0xc9,0xff,0xd0,0x04,
                0xa5,0xbb,0xc9,0xff,0xd0,0x07,0xa5,0xa8};
            NEED(match(b,0xc55c,select,sizeof select));
            switch(c.pc) {
            case 0xc55c: NEED(rd(b,0x20af,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
            case 0xc55e: NEED(rd(b,0x20b0,&v));
                c.p=(uint8_t)((c.p&~1u)|(c.x>=v)); nz(&c,(uint8_t)(c.x-v));
                c.pc+=2; n=4; break;
            case 0xc560: { bool take=!!(c.p&2u);
                c.pc=take?0xc565u:0xc562u; n=take?4:2; break; }
            case 0xc565: { NEED(rd(b,0x20b6,&v)); bool take=!!(v&0x80u);
                c.pc=take?0xc593u:0xc568u; n=take?8:6; break; }
            case 0xc568: case 0xc56e: case 0xc574:
                NEED(rd(b,c.pc==0xc568u?0x20bau:c.pc==0xc56eu?0x20bbu:0x20a8u,&c.a));
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 0xc56a: case 0xc570:
                c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,(uint8_t)(c.a-0xffu));
                c.pc+=2; n=2; break;
            case 0xc56c: case 0xc572: { bool take=!(c.p&2u);
                c.pc=take?(c.pc==0xc56cu?0xc572u:0xc57bu):(uint16_t)(c.pc+2u);
                n=take?4:2; break; }
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            NEED(theron_v1_native_game_command_step(b,&c,false,&n));
            if(c.pc==0x45e3u) {
                f.external_resume_pc=0xc51fu;
                result=THERON_MAIN_INIT_FAR_CHILD;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       (!(c.pc>=0x5109u && c.pc<=0x5110u) || pair_stack(b,c.sp,1,0xc49fu)) &&
       pair_stack(b,(uint8_t)(c.sp+((c.pc>=0x5109u && c.pc<=0x5110u)?2u:0u)),1,0xc14du) &&
       ((c.pc>=0xc48eu && c.pc<=0xc49au) || c.pc==0xc49du || c.pc==0xc4a0u ||
        (c.pc>=0x5109u && c.pc<=0x5110u) ||
        (c.pc>=0xc4a3u && c.pc<=0xc4d9u))) {
        bool leaf=c.pc>=0x5109u && c.pc<=0x5110u;
        uint8_t anchor=(uint8_t)(c.sp+(leaf?2u:0u)), bank;
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             pair_stack(b,anchor,1,0xc14du) && pair_stack(b,anchor,3,0x457du) &&
             pair_stack(b,anchor,5,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+7u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,8,0x5d8bu) &&
             (!leaf || pair_stack(b,c.sp,1,0xc49fu)) &&
             match(b,0xc48e,(const uint8_t[]){0xa5,0xb4,0x8d,0xee,0x27,0xa5,0xb5,
                 0x8d,0xef,0x27,0xa5,0xb0,0x8d,0xf0,0x27,0x20,0x09,0x51,0x8d,0xf1,0x27},21));
        if(c.pc<0xc4a3u || leaf) {
            NEED(theron_v1_native_game_command_step(b,&c,false,&n));
        } else {
            static const uint8_t tail[]={0xa5,0xb0,0xc5,0xaf,0xd0,0x33,0xa5,0xb4,0xc5,0xb6,
                0xd0,0x2d,0xa5,0xb5,0xc5,0xb7,0xd0,0x27,0xe6,0xa8,0xa5,0xba,0xc9,0xff,
                0xd0,0x04,0xa5,0xbb,0xc9,0xff,0xd0,0x09,0xa5,0x3f,0xc5,0xb1,0xd0,0x13,
                0x4c,0xfc,0xc6,0xad,0xf1,0x27,0xc5,0xac,0xd0,0x09,0xa5,0xad,0xc9,0x0e,
                0xf0,0x03,0x4c,0xfc,0xc6};
            NEED(match(b,0xc4a3,tail,sizeof tail));
            switch(c.pc) {
            case 0xc4a3: case 0xc4a9: case 0xc4af: case 0xc4b7: case 0xc4bd:
            case 0xc4c3: case 0xc4d3:
                NEED(rd(b,(uint16_t)(0x2000u|tail[c.pc-0xc4a3u+1u]),&c.a));
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 0xc4a5: case 0xc4ab: case 0xc4b1: case 0xc4c5: case 0xc4cf: {
                NEED(rd(b,(uint16_t)(0x2000u|tail[c.pc-0xc4a3u+1u]),&v));
                c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
                c.pc+=2; n=4; break; }
            case 0xc4b9: case 0xc4bf: case 0xc4d5: {
                v=tail[c.pc-0xc4a3u+1u]; c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
                nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break; }
            case 0xc4a7: case 0xc4ad: case 0xc4b3: case 0xc4bb:
            case 0xc4c1: case 0xc4c7: case 0xc4d1: case 0xc4d7: {
                bool take=c.pc==0xc4d7u?!!(c.p&2u):!(c.p&2u);
                c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)tail[c.pc-0xc4a3u+1u]:0));
                n=take?4:2; break; }
            case 0xc4b5:
                NEED(rd(b,0x20a8,&v)); ++v; NEED(wr(b,0x20a8,v));
                nz(&c,v); c.pc+=2; n=6; break;
            case 0xc4c9: case 0xc4d9: c.pc=0xc6fcu; n=4; break;
            case 0xc4cc: NEED(rd(b,0x27f1,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner &&
       f.target==0xc141u && f.next_pc==0 && b->mpr[6]==0x6eu &&
       (c.pc==0x50f6u || c.pc==0x50f9u || c.pc==0x50fbu || c.pc==0x50feu ||
        c.pc==0x5100u || c.pc==0x5102u || c.pc==0x5103u || c.pc==0x5105u ||
        c.pc==0x5106u || c.pc==0x5108u ||
        c.pc==0x4fb7u || c.pc==0x4fb9u || c.pc==0x4fbbu || c.pc==0x4fbdu ||
        c.pc==0x4fbeu || c.pc==0x4fbfu || c.pc==0x4fc0u || c.pc==0x4fc2u ||
        c.pc==0x4fc4u || c.pc==0x4fc6u)) {
        bool inner=c.pc>=0x4fb7u && c.pc<=0x4fc6u;
        uint8_t anchor=(uint8_t)(c.sp+(inner?2u:0u)), bank;
        NEED(f.saved_mpr==0x69u && match(b,0xc23f,(const uint8_t[]){0x20,0xf6,0x50},3) &&
             (!inner || pair_stack(b,c.sp,1,c.pc<=0x4fbfu?0x50f8u:0x50fdu)) &&
             pair_stack(b,anchor,1,0xc241u) && pair_stack(b,anchor,3,0xc14du) &&
             pair_stack(b,anchor,5,0x457du) && pair_stack(b,anchor,7,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+9u)),&bank) && bank==0x69u &&
             pair_stack(b,anchor,10,0x5d8bu));
        TheronV1NativeSceneTileGateResult gr=theron_v1_native_scene_tile_gate_step(
            &us_cdae_gate,b,&c,&n);
        NEED(gr!=THERON_NATIVE_TILE_GATE_INVALID);
        if(gr==THERON_NATIVE_TILE_GATE_RETURN) NEED(c.pc==0xc242u);
        if(gr==THERON_NATIVE_TILE_GATE_LOOKUP) NEED(c.pc==0x50ccu);
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       us_scene_tile_frame(b,(uint8_t)(c.sp+
           ((c.pc>=0x4fb7u && c.pc<=0x4fc6u)?2u:0u))) &&
       (c.pc==0x50f6u || c.pc==0x50f9u || c.pc==0x50fbu || c.pc==0x50feu ||
        c.pc==0x5100u || c.pc==0x5102u || c.pc==0x5103u || c.pc==0x5105u ||
        c.pc==0x5106u || c.pc==0x5108u ||
        c.pc==0x4fb7u || c.pc==0x4fb9u || c.pc==0x4fbbu || c.pc==0x4fbdu ||
        c.pc==0x4fbeu || c.pc==0x4fbfu || c.pc==0x4fc0u || c.pc==0x4fc2u ||
        c.pc==0x4fc4u || c.pc==0x4fc6u)) {
        /* $C23F calls the tile gate with the scene frame still stacked.
         * The gate and lookup share the same source as the $CDAB caller. */
        bool inner=c.pc>=0x4fb7u && c.pc<=0x4fc6u;
        uint8_t anchor=(uint8_t)(c.sp+(inner?2u:0u)), bank;
        NEED(b->mpr[2]==0x68u && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             match(b,0xc23f,(const uint8_t[]){0x20,0xf6,0x50},3) &&
             (!inner || pair_stack(b,c.sp,1,c.pc<=0x4fbfu?0x50f8u:0x50fdu)) &&
             pair_stack(b,anchor,1,0xc241u) && pair_stack(b,anchor,3,0xc14du) &&
             pair_stack(b,anchor,5,0x457du) && pair_stack(b,anchor,7,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+9u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,10,0x5d8bu));
        TheronV1NativeSceneTileGateResult gr=theron_v1_native_scene_tile_gate_step(
            &us_cdae_gate,b,&c,&n);
        NEED(gr!=THERON_NATIVE_TILE_GATE_INVALID);
        if(gr==THERON_NATIVE_TILE_GATE_RETURN) NEED(c.pc==0xc242u);
        if(gr==THERON_NATIVE_TILE_GATE_LOOKUP) NEED(c.pc==0x50ccu);
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner && f.target==0xc141u &&
       f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       us_scene_tile_lookup_frame(b,c.sp) &&
       ((c.pc>=0x50ccu && c.pc<0x50f6u) ||
        (c.pc>=0x4facu && c.pc<=0x4fb6u) ||
        (c.pc>=0x44edu && c.pc<=0x44f6u))) {
        /* Lookup can push X, its normalization return and mapper flags.
         * Locate the source BSR return below those temporaries. */
        bool frame=false;
        for(unsigned off=1;off<=6;off++) {
            if(!pair_stack(b,c.sp,off,0x5101u)) continue;
            uint8_t anchor=(uint8_t)(c.sp+off+1u), bank;
            if(pair_stack(b,anchor,1,0xc241u) && pair_stack(b,anchor,3,0xc14du) &&
               pair_stack(b,anchor,5,0x457du) && pair_stack(b,anchor,7,0x4627u) &&
               rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+9u)),&bank) && bank==0x6du &&
               pair_stack(b,anchor,10,0x5d8bu)) frame=true;
        }
        NEED(frame && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u &&
             match(b,0x5100,(const uint8_t[]){0x44,0xca,0xc2,0xb1,0x14,0x60},6));
        TheronV1NativeSceneTileLookupResult lr=theron_v1_native_scene_tile_lookup_step(
            &us_cdae_lookup,b,&c,&n);
        NEED(lr!=THERON_NATIVE_TILE_LOOKUP_INVALID);
        if(lr==THERON_NATIVE_TILE_LOOKUP_RETURN) NEED(c.pc==0x5102u);
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0xdbe8u && f.next_pc==0xdc68u && (c.pc==0xd9f6u || c.pc==0xd9f7u ||
       c.pc==0xd9fau || c.pc==0xd9fcu || c.pc==0xd9ffu ||
       c.pc==0xda01u || c.pc==0xda04u || c.pc==0xda05u ||
       c.pc==0xda07u || c.pc==0xda09u || c.pc==0xda0bu || c.pc==0xda0du)) {
        NEED(us_extent_finish_frame(&f,b,&c,c.pc==0xd9f6u));
        switch(c.pc) {
        case 0xd9f6: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xd9f7: case 0xd9fc:
            NEED(rd(b,(uint16_t)((c.pc==0xd9f7u?0x2980u:0x2984u)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd9fa: case 0xd9ff:
            NEED(wr(b,c.pc==0xd9fau?0x2011u:0x2012u,c.a)); c.pc+=2; n=4; break;
        case 0xda01:
            NEED(call(b,&c,0x5abfu)); n=7; break;
        case 0xda04: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xda05: c.p=(uint8_t)((c.p&~1u)|(c.a>=0x1au));
            nz(&c,(uint8_t)(c.a-0x1au)); c.pc+=2; n=2; break;
        case 0xda07: c.pc=(c.p&1u)?0xda09u:0xda0bu; n=(c.p&1u)?2:4; break;
        case 0xda09: c.a=0x19u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xda0b: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xda0d: NEED(rts(b,&c) && (c.pc==0xd98cu || c.pc==0xd9a2u || c.pc==0xd9cau)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xb946u && c.pc<=0xb961u &&
       !theron_v1_startup_extent_bitmap_owns(b,&c)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4e44_rect_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbaf7u && c.pc<=0xbb07u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_baf7_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbb09u && c.pc<=0xbb35u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bb09_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbbe0u && c.pc<=0xbc00u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bbe0_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       theron_v1_startup_4f30_owns(b,&c)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4f30_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc==0xb9aau && theron_v1_startup_4e44_bitmap_owns(b,&c)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4e44_bitmap_call(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0x4f16u && c.pc<=0x4f2du) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4f16_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0x4eb9u && c.pc<=0x4ec6u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4eb9_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       (c.pc==0xbb3eu || c.pc==0xbb3fu)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bb37_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbb4bu && c.pc<=0xbb50u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bb4b_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbb52u && c.pc<=0xbb67u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bb52_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       ((c.pc>=0xb962u && c.pc<=0xb9a2u) || (c.pc>=0xb92cu && c.pc<=0xb945u) ||
        (c.pc>=0xb9c9u && c.pc<=0xb9d5u))) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4e44_row_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbb42u && c.pc<=0xbb48u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bb42_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0xbad9u && c.pc<=0xbaf4u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_bad9_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       c.pc>=0x5983u && c.pc<=0x59a2u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4e44_inline_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       (c.pc==0x4ea3u || c.pc==0x4ea5u || c.pc==0x4ea7u || c.pc==0x4ea9u ||
        c.pc==0x4f13u || c.pc==0x4f15u || c.pc==0xbacdu || c.pc==0xbad4u || c.pc==0xbad6u)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4e44_post_step(b,&c,&n));
        if(c.pc==0x4628u) {
            NEED(b->mpr[6]==0x69u && c.sp==0xe9u);
            /* The wrapper still owns the return to $D9D2. */
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.next_pc==0xdc68u && f.target==0x4e31u && f.external_resume_pc==0xd9d2u &&
       ((c.pc>=0x4e31u && c.pc<=0x4e42u) || c.pc==0x4e4eu ||
        c.pc==0x4e50u || c.pc==0x4e7au || c.pc==0x4e7cu ||
        c.pc==0x4e86u || c.pc==0x4e88u || (c.pc>=0x450bu && c.pc<=0x4514u))) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu);
        NEED(theron_v1_extent_4e31_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xdbe8u &&
       f.next_pc==0xdc68u && c.pc>=0x5abfu && c.pc<=0x5b0eu) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu);
        NEED(theron_v1_us_extent_divide_step(b,&c,&n));
        if(c.pc==0xda04u) NEED(c.sp==0xeau);
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
       f.target==0xdbe8u && c.pc>=0x59bbu && c.pc<=0x5a44u) {
        /* $D9EC calls the same product routine as the pair builder.
         * Its saved X separates the BSR return from the slot frame. */
        const uint8_t frame[]={0xee,0xd9,0,0x8b,0xd9,0x7d,0x45,0xfb,0xda,
            0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xe7u &&
             match(b,0xd9d7,us_visibility_extent_helper,sizeof us_visibility_extent_helper));
        for(unsigned i=0;i<sizeof frame;i++) {
            if(i==2u || i==13u) continue;
            NEED(rd(b,(uint16_t)(0x21e8u+i),&v) &&
                 (i==3u ? (v==0x8bu || v==0xa1u || v==0xc9u) : v==frame[i]));
        }
        NEED(pair_type_product(b,&c,&n));
        if(c.pc==0xd9efu) NEED(c.sp==0xe9u);
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc29au &&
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
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc141u && f.next_pc==0x5d8cu &&
              ((c.pc>=0x5147u && c.pc<=0x517du) ||
               (c.pc>=0x5111u && c.pc<=0x5117u && (c.sp==0xdfu || c.sp==0xdeu)) ||
               (c.pc>=0x44edu && c.pc<=0x44f6u && c.sp>=0xdcu && c.sp<=0xdfu) ||
               (c.pc>=0x59bbu && c.pc<=0x5a44u && (c.sp==0xdeu || c.sp==0xddu)))) {
        static const uint8_t builder[]={
            0x20,0x11,0x51,0xaa,0xa9,0x0c,0x20,0xed,0x44,0xda,0xbd,0xb7,0x69,
            0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,0x03,0x85,0x15,
            0x20,0xbb,0x59,0xfa,0xbd,0xc7,0x69,0x18,0x65,0x1a,0x85,0x3a,0xbd,0xd7,
            0x69,0x65,0x1b,0x85,0x3b,0xbd,0xe7,0x69,0x85,0x3c,0x20,0xed,0x44,0x60};
        bool leaf=c.pc>=0x5111u && c.pc<=0x5117u;
        bool mapper=c.pc>=0x44edu && c.pc<=0x44f6u;
        bool product=c.pc>=0x59bbu && c.pc<=0x5a44u;
        unsigned depth;
        if(leaf) depth=2;
        else if(mapper) {
            unsigned off=c.pc-0x44edu;
            depth=2u+(off==0u || off==9u?0u:off==1u || off==8u?1u:2u);
        } else if(product) depth=3;
        else {
            unsigned off=c.pc-0x5147u;
            depth=off>=10u && off<=30u?1u:0u;
        }
        uint8_t d=(uint8_t)(c.sp+depth);
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
             match(b,0x5147,builder,sizeof builder) &&
             match(b,0x5111,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7) &&
             match(b,0x44ed,(const uint8_t[]){0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60},10) &&
             (d==0xe1u || d==0xe0u) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(d+1u)),(const uint8_t[]){0xce,0x51},2) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(d+5u)),
               (const uint8_t[]){0x4a,0x53,0xf5,0xc0,0xa2,0xc1,0x4d,0xc1,0x7d,0x45,
                                 0x27,0x46,0x6d,0x8b,0x5d},15));
        uint8_t lo,hi;
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(d+20u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(d+21u)),&hi));
        unsigned off;
        if(d==0xe1u) { NEED(hi==0xceu && (lo==0x05u || lo==0xbbu)); off=22; }
        else { NEED(lo==0xfcu && hi==0xccu); off=23; }
        NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(d+off)),
            (const uint8_t[]){0x27,0x46,0x69,0x02,0x41},5));
        if(leaf || mapper || product) {
            uint16_t raw=leaf?0x5149u:product?0x5164u:0u;
            if(mapper) {
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(d-1u)),&lo) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)d),&hi));
                raw=(uint16_t)(lo|((unsigned)hi<<8));
                NEED(raw==0x514fu || raw==0x517cu);
            } else NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(d-(product?2u:1u))),
                                (const uint8_t[]){(uint8_t)raw,(uint8_t)(raw>>8)},2));
        }
        NEED(product ? pair_type_product(b,&c,&n) : pair_type_builder_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc141u && f.next_pc==0x5d8cu &&
              ((c.pc>=0x5476u && c.pc<=0x5489u) ||
               (c.pc>=0x44f7u && c.pc<=0x4500u))) {
        const uint8_t project[]={0xaa,0xa9,0x0b,0x20,0xf7,0x44,0xbd,0x28,0x94,
            0x18,0x69,0x33,0x85,0x14,0x62,0x69,0x94,0x85,0x15,0x60};
        const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
        bool map=c.pc>=0x44f7u && c.pc<=0x4500u;
        unsigned depth=2;
        if(map) {
            switch(c.pc) {
            case 0x44f7: case 0x4500: depth=4; break;
            case 0x44f8: case 0x44ff: depth=5; break;
            case 0x44f9: case 0x44fa: case 0x44fc: case 0x44fe: depth=6; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
             match(b,0x5476,project,sizeof project) && match(b,0x44f7,mapper,sizeof mapper) &&
             match(b,0x534b,(const uint8_t[]){0x20,0x76,0x54},3));
        uint8_t root_sp=(uint8_t)(c.sp+depth);
        NEED((root_sp==0xe7u || root_sp==0xe6u) &&
             (!map || match(b,(uint16_t)(0x2100u|(uint8_t)(root_sp-3u)),
                                  (const uint8_t[]){0x7b,0x54},2)) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(root_sp-1u)),
                                  (const uint8_t[]){0x4d,0x53},2) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+1u)),
                 (const uint8_t[]){0xf5,0xc0,0xa2,0xc1,0x4d,0xc1,0x7d,0x45,
                                   0x27,0x46,0x6d,0x8b,0x5d},13));
        uint8_t lo,hi;
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+14u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+15u)),&hi));
        unsigned off;
        if(root_sp==0xe7u) { NEED(hi==0xceu && (lo==0x05u || lo==0xbbu)); off=16; }
        else { NEED(lo==0xfcu && hi==0xccu); off=17; }
        NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+off)),
            (const uint8_t[]){0x27,0x46,0x69,0x02,0x41},5));
        switch(c.pc) {
        case 0x5476: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x5477: c.a=0x0b; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5479: NEED(call(b,&c,0x44f7u)); n=7; break;
        case 0x44f7: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 0x44f8: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x44f9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x44fa: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x44fc: NEED(theron_v1_scene_cold_bus_set_mpr(b,4,c.a)); c.pc+=2; n=5; break;
        case 0x44fe: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x44ff: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 0x4500: NEED(rts(b,&c) && c.pc==0x547cu); n=7; break;
        case 0x547c: NEED(rd(b,(uint16_t)(0x9428u+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x547f: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x5480: adc(&c,0x33); c.pc+=2; n=2; break;
        case 0x5482: NEED(wr(b,0x2014,c.a)); c.pc+=2; n=4; break;
        case 0x5484: c.a=0; ++c.pc; n=2; break;
        case 0x5485: adc(&c,0x94); c.pc+=2; n=2; break;
        case 0x5487: NEED(wr(b,0x2015,c.a)); c.pc+=2; n=4; break;
        case 0x5489: NEED(rts(b,&c) && c.pc==0x534eu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc141u && f.next_pc==0x5d8cu &&
              ((c.pc>=0x5346u && c.pc<=0x5357u) ||
               (c.pc>=0x51cau && c.pc<=0x51d3u))) {
        const uint8_t code[]={0xa9,0x04,0x20,0xca,0x51,0x20,0x76,0x54,0xa0,0x02,
            0xb1,0x14,0xaa,0xc8,0xb1,0x14,0xa8,0x60};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
             match(b,0x5346,code,sizeof code) && match(b,0x51ca,s->index_child,sizeof s->index_child) &&
             match(b,0xc0f3,(const uint8_t[]){0x20,0x46,0x53},3));
        unsigned depth=0;
        if(c.pc>=0x51cau && c.pc<=0x51d3u) {
            switch(c.pc) {
            case 0x51ca: case 0x51d1: case 0x51d3: depth=2; break;
            case 0x51cb: case 0x51d0: depth=3; break;
            case 0x51cc: case 0x51cf: depth=4; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
            NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth-1u)),
                (const uint8_t[]){0x4a,0x53},2));
        }
        uint8_t root_sp=(uint8_t)(c.sp+depth);
        NEED((root_sp==0xe7u || root_sp==0xe6u) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+1u)),
                 (const uint8_t[]){0xf5,0xc0,0xa2,0xc1,0x4d,0xc1,0x7d,0x45,
                                   0x27,0x46,0x6d,0x8b,0x5d},13));
        uint8_t lo,hi;
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+14u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+15u)),&hi));
        unsigned off;
        if(root_sp==0xe7u) { NEED(hi==0xceu && (lo==0x05u || lo==0xbbu)); off=16; }
        else { NEED(lo==0xfcu && hi==0xccu); off=17; }
        NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(root_sp+off)),
            (const uint8_t[]){0x27,0x46,0x69,0x02,0x41},5));
        switch(c.pc) {
        case 0x5346: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5348: NEED(call(b,&c,0x51cau)); n=7; break;
        case 0x51ca: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x51cb: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0x51cc: NEED(call(b,&c,0x5147u)); n=7; break;
        case 0x51cf: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0x51d0: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 0x51d1: case 0x5350: case 0x5354: {
            uint16_t zp=c.pc==0x51d1u?0x203au:0x2014u;
            NEED(rd(b,zp,&lo) && rd(b,(uint16_t)(zp+1u),&hi) &&
                 rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 0x51d3: case 0x5357: NEED(rts(b,&c)); n=7; break;
        case 0x534b: NEED(call(b,&c,0x5476u)); n=7; break;
        case 0x534e: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x5352: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x5353: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5356: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(!f.inner && f.target==0xc141u &&
        c.pc>=(s->wrapper_pc==0x45ddu?0x51c5u:0x51cau) &&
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
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xc23eu && f.next_pc==0x5d8cu && b->mpr[6]==0x6du &&
       ((c.pc>=0xc242u && c.pc<=0xc26cu) ||
        (c.pc>=0x5111u && c.pc<=0x5117u))) {
        bool leaf=c.pc>=0x5111u && c.pc<=0x5117u;
        uint8_t anchor=(uint8_t)(c.sp+(leaf?4u:2u));
        const uint8_t frame[]={0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,0xc1,
            0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        static const uint8_t code[]={0x86,0xaf,0x84,0xae,0x73,0x36,0x20,0xa8,0x20,0x02,0x00,
            0xa5,0x8c,0x85,0xac,0xa5,0xa0,0x85,0xad,0xa9,0xff,0x85,0xbb,0x85,0xba,
            0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0a,
            0x20,0x11,0x51,0x85,0xbb,0x20,0xc8,0x5b};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0xc242,code,sizeof code) &&
             pair_stack(b,c.sp,leaf?3u:1u,0x457du) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(anchor+1u)),frame,sizeof frame) &&
             (!leaf || (pair_stack(b,c.sp,1,0xc269u) &&
              match(b,0x5111,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7))));
        if(leaf) switch(c.pc) {
        case 0x5111: NEED(rd(b,0x2037,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x5113: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5115: case 0x5116: c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
            c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5117: NEED(rts(b,&c) && c.pc==0xc26au); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        } else switch(c.pc) {
        case 0xc242: case 0xc244: NEED(wr(b,c.pc==0xc242u?0x20afu:0x20aeu,
                                          c.pc==0xc242u?c.x:c.y)); c.pc+=2; n=4; break;
        case 0xc246:
            NEED(rd(b,0x2036,&v) && wr(b,0x20a8,v) &&
                 rd(b,0x2037,&v) && wr(b,0x20a9,v)); c.pc+=7; n=29; break;
        case 0xc24d: case 0xc251: case 0xc25b: case 0xc261:
            NEED(rd(b,c.pc==0xc24du?0x208cu:c.pc==0xc251u?0x20a0u:
                      c.pc==0xc25bu?0x2036u:0x2037u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc24f: case 0xc253: case 0xc257: case 0xc259: case 0xc26a:
            NEED(wr(b,c.pc==0xc24fu?0x20acu:c.pc==0xc253u?0x20adu:
                      c.pc==0xc259u?0x20bau:0x20bbu,c.a)); c.pc+=2; n=4; break;
        case 0xc255: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc25d: case 0xc263: c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu));
            nz(&c,(uint8_t)(c.a-0xffu)); c.pc+=2; n=2; break;
        case 0xc25f: case 0xc265: { bool take=c.pc==0xc25fu?!(c.p&2u):!!(c.p&2u);
            c.pc=take?(c.pc==0xc25fu?0xc265u:0xc271u):(uint16_t)(c.pc+2u);
            n=take?4:2; break; }
        case 0xc267: NEED(call(b,&c,0x5111u)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if((c.pc>=0xc242u && c.pc<=0xc256u) || c.pc==0xc25bu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu &&
            theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
    } else if(c.pc>=0xc203u && c.pc<=0xc23fu) {
        NEED(f.active && !f.inner && f.target==0xc141u && b->mpr[6]==0x6eu);
        uint16_t pc=c.pc;
        NEED(theron_v1_native_game_command_step(b,&c,s->wrapper_pc==0x45ddu,&n));
        if(pc==0xc22eu || (pc==0xc23fu && s->wrapper_pc!=0x45e3u)) {
            f.external_resume_pc=(uint16_t)(pc+3u);
            result=THERON_MAIN_INIT_FAR_CHILD;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc141u && f.next_pc==0x5d8cu &&
              c.pc>=0xc0ecu && c.pc<=0xc105u) {
        const uint8_t code[]={0x20,0x11,0x51,0xc9,0x04,0xd0,0x08,0x20,0x46,0x53,
            0x8a,0x29,0x20,0x80,0x0a,0xc9,0x0e,0xd0,0x04,0xa9,0x01,0x80,0x02,0xa9,0x00,0x60};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu && match(b,0xc0ec,code,sizeof code) &&
             match(b,0xc1a0,(const uint8_t[]){0x20,0xec,0xc0,0x85,0xab},5) &&
             (c.sp==0xe9u || c.sp==0xe8u) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),
                 (const uint8_t[]){0xa2,0xc1,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d},11));
        uint8_t lo,hi;
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+12u)),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+13u)),&hi));
        unsigned off;
        if(c.sp==0xe9u) { NEED(hi==0xceu && (lo==0x05u || lo==0xbbu)); off=14; }
        else { NEED(lo==0xfcu && hi==0xccu); off=15; }
        NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+off)),
            (const uint8_t[]){0x27,0x46,0x69,0x02,0x41},5));
        switch(c.pc) {
        case 0xc0ec: NEED(call(b,&c,0x5111u)); n=7; break;
        case 0xc0ef: case 0xc0fb: {
            uint8_t imm=c.pc==0xc0efu?4u:14u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=imm)); nz(&c,(uint8_t)(c.a-imm));
            c.pc+=2; n=2; break;
        }
        case 0xc0f1: case 0xc0fd:
            if(!(c.p&2u)) { c.pc=c.pc==0xc0f1u?0xc0fbu:0xc103u; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xc0f3: NEED(call(b,&c,0x5346u)); n=7; break;
        case 0xc0f6: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc0f7: c.a&=0x20u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc0f9: case 0xc101: c.pc=c.pc==0xc0f9u?0xc105u:0xc105u; n=4; break;
        case 0xc0ff: case 0xc103: c.a=c.pc==0xc0ffu?1u:0u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc105: NEED(rts(b,&c) && c.pc==0xc1a3u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xc141u && f.next_pc==0x5d8cu &&
              c.pc>=0x5109u && c.pc<=0x5117u) {
        const uint8_t leaf[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60,
                              0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu && match(b,0x5109,leaf,sizeof leaf) &&
             match(b,0xc196,(const uint8_t[]){0x20,0x11,0x51,0x85,0xad,0x20,0x09,0x51},8) &&
             match(b,0x5d87,(const uint8_t[]){0x20,0xe3,0x45,0x41,0xc1},5));
        bool low=c.pc<0x5111u;
        uint8_t sp=c.sp;
        bool nested=c.pc>=0x5111u && sp<0xe9u &&
            match(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),
                (const uint8_t[]){0xee,0xc0,0xa2,0xc1,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d},13);
        if(nested) { NEED(sp==0xe7u || sp==0xe6u); }
        else NEED((sp==0xe9u || sp==0xe8u) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),
                 low?(const uint8_t[]){0x9d,0xc1,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d}:
                     (const uint8_t[]){0x98,0xc1,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d},11));
        uint8_t lo,hi;
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+(nested?14u:12u))),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+(nested?15u:13u))),&hi));
        unsigned off;
        if(sp==0xe9u || sp==0xe7u) {
            NEED(hi==0xceu && (lo==0x05u || lo==0xbbu)); off=nested?16u:14u;
        } else {
            NEED(lo==0xfcu && hi==0xccu); off=nested?17u:15u;
        }
        NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(sp+off)),
            (const uint8_t[]){0x27,0x46,0x69,0x02,0x41},5));
        switch(c.pc) {
        case 0x5109: case 0x5111:
            NEED(rd(b,0x2037,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x510b: case 0x510c: case 0x510d: {
            uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
            c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break;
        }
        case 0x510e: case 0x5113:
            c.a&=low?3u:0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5115: case 0x5116:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
            c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5110: case 0x5117: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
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
            if (s->wrapper_pc==0x45e3u && f.target==0xc141u && f.next_pc==0x5d8cu &&
                ((off==0x55u && dest==0x5111u) || (off==0x5au && dest==0x5109u) ||
                 (off==0x5fu && dest==0xc0ecu))) {
                /* The actor's initializer owns these two local type readers. */
            } else if (dest!=0xc16bu && dest!=0xc14eu) {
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
    } else if((b->mpr[6]==0x6du &&
              ((c.pc>=s->upload_pc && c.pc<s->upload_pc+sizeof s->upload) ||
              (c.pc>=s->writer_pc && c.pc<s->writer_pc+sizeof s->writer))) ||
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
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xd763u &&
              f.target==0xd2cau && c.pc>=0xd2cau && c.pc<=0xd317u) {
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_actor_distance_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xd763u &&
              f.target==0xd2cau && c.pc>=0x59bbu && c.pc<=0x5a75u) {
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xe0u &&
             match(b,0x21e1,(const uint8_t[]){0xf9,0xd2,0x27,0x46,0x6e},5) &&
             match(b,0x21e9,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0xfa,0xdc},7) &&
             pair_type_product(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xd763u &&
              f.target==0xd2cau && c.pc>=0x5abcu && c.pc<=0x5b0eu) {
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_actor_distance_divide(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
              f.next_pc==0xdcfbu && f.target==0xd73bu &&
              f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
              ((c.pc>=0x5c02u && c.pc<=0x5c74u) ||
               (c.pc>=0x525eu && c.pc<=0x530cu) ||
               (c.pc>=0x51cau && c.pc<=0x51d3u) ||
               (c.pc>=0x5147u && c.pc<=0x517du) ||
               (c.pc>=0x5111u && c.pc<=0x5117u) ||
               (c.pc>=0x44edu && c.pc<=0x44f6u) ||
               (c.pc>=0x59bbu && c.pc<=0x5a44u) ||
               (c.pc>=0x53f1u && c.pc<=0x5460u))) {
        /* The distance routine reaches the paired slot decoder through
         * $D73B and its nested $4540 bank frame. The decoder verifies the
         * source call sites and live return chain before stepping. */
        if(c.pc>=0x5c02u && c.pc<=0x5c74u)
            NEED(pair_type_top(b,&c,&n));
        else NEED(pair_type_nested(b,&c,&n) || us_inline_pair_child_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdcfbu &&
              f.target==0xd73bu && c.pc>=0xd73bu && c.pc<0xd75eu) {
        const uint8_t frame[]={0x27,0x46,0x6e,0xfa,0xdc};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
             match(b,0xd73b,(const uint8_t[]){0x20,0x40,0x45,0x02,0x5a,0xb9,0xf8,0x29,0x64,0xbb,0x0a,0x26,0xbb,0x0a,0x26,0xbb,0x0a,0x26,0xbb,0x18,0x69,0x64,0x85,0xba,0x90,0x02,0xe6,0xbb,0x73,0xba,0x20,0x8a,0x20,0x02,0x00,0x20,0xe3,0x45,0xca,0x52},40) && c.sp==(c.pc==0xd73bu?0xeau:c.pc==0xd73fu?0xe8u:0xe7u));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21ebu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd73b: NEED(call(b,&c,0x4540u)); n=7; break;
        case 0xd73f: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 0xd740: NEED(rd(b,(uint16_t)(0x29f8u+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd743: NEED(wr(b,0x20bb,0)); c.pc+=2; n=4; break;
        case 0xd745: case 0xd748: case 0xd74b:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd746: case 0xd749: case 0xd74c: {
            NEED(rd(b,0x20bb,&v)); uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry);
            NEED(wr(b,0x20bb,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xd74e: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd74f: NEED(!(c.p&8u)); adc(&c,0x64); c.pc+=2; n=2; break;
        case 0xd751: NEED(wr(b,0x20ba,c.a)); c.pc+=2; n=4; break;
        case 0xd753: c.pc=(c.p&1u)?0xd755u:0xd757u; n=(c.p&1u)?2:4; break;
        case 0xd755: NEED(rd(b,0x20bb,&v)); ++v; NEED(wr(b,0x20bb,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xd757: {
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<2;i++) {
                NEED(rd(b,(uint16_t)(0x20bau+i),&v));
                NEED(wr(b,(uint16_t)(0x208au+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        }
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdcfbu &&
              f.target==0xd73bu && c.pc==0xd75eu) {
        NEED(f.active && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
             c.sp==0xe7u && match(b,0xd75e,(const uint8_t[]){0x20,0xe3,0x45,0xca,0x52,0x73},6) &&
             match(b,0x21eb,(const uint8_t[]){0x27,0x46,0x6e,0xfa,0xdc},5) &&
             call(b,&c,s->wrapper_pc));
        f.next_pc=0xd763u; f.inner_saved_mpr=0x6eu; n=7;
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdcfbu &&
              f.target==0xd73bu &&
              ((c.pc>=0xd763u && c.pc<=0xd7ebu) ||
               (c.pc>=0x5a76u && c.pc<=0x5abeu))) {
        const uint8_t code[]={0x73,0x8a,0x20,0xba,0x20,0x02,0x00,0xb9,0x74,0x29,0x29,0x7f,0xf0,0x24,0x73,0xba,0x20,0x8c,0x20,0x02,0x00,0x46,0x8d,0x66,0x8c,0x46,0x8d,0x66,0x8c,0x29,0x10,0xd0,0x04,0x46,0x8d,0x66,0x8c,0x38,0xa5,0xba,0xe5,0x8c,0x85,0xba,0xa5,0xbb,0xe5,0x8d,0x85,0xbb,0x98,0xaa,0xa9,0x05,0x20,0x64,0x5b,0xc9,0xfa,0xd0,0x24,0x73,0xba,0x20,0x8c,0x20,0x02,0x00,0x46,0x8d,0x66,0x8c,0x46,0x8d,0x66,0x8c,0x46,0x8d,0x66,0x8c,0x46,0x8d,0x66,0x8c,0x18,0xa5,0xba,0x65,0x8c,0x85,0xba,0xa5,0xbb,0x65,0x8d,0x85,0xbb,0x18,0xa5,0xba,0x69,0x09,0x85,0xba,0x90,0x02,0xe6,0xbb,0xa6,0xba,0xa4,0xbb,0xa9,0x0a,0x20,0x76,0x5a,0x38,0xa5,0xba,0xe5,0x0b,0x85,0xba,0xb0,0x02,0xc6,0xbb,0x7a,0x73,0xba,0x20,0x8a,0x20,0x02,0x00,0x60};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
             match(b,0xd763,code,sizeof code) &&
             match(b,0x21eb,(const uint8_t[]){0x27,0x46,0x6e,0xfa,0xdc},5));
        if(c.pc>=0x5a76u && c.pc<=0x5abeu) {
            NEED(us_actor_rectangle_divide(b,&c,&n));
        } else {
            NEED(c.sp==(c.pc>=0xd7e4u?0xe8u:0xe7u));
            switch(c.pc) {
            case 0xd763: case 0xd771: case 0xd7a0: case 0xd7e4: {
                uint16_t src=c.pc==0xd763u?0x208au:c.pc==0xd7e4u?0x20bau:0x20bau;
                uint16_t dst=c.pc==0xd763u?0x20bau:c.pc==0xd771u?0x208cu:
                    c.pc==0xd7a0u?0x208cu:0x208au;
                /* $D7A0 copies the current $BA word to $8C again. */
                NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
                for(unsigned i=0;i<2;i++) {
                    NEED(rd(b,(uint16_t)(src+i),&v)); NEED(wr(b,(uint16_t)(dst+i),v));
                }
                NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
                c.pc+=7; n=29; break;
            }
            case 0xd76a: NEED(rd(b,(uint16_t)(0x2974u+c.y),&c.a));
                nz(&c,c.a); c.pc+=3; n=5; break;
            case 0xd76d: c.a&=0x7fu; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0xd76f: c.pc=(c.p&2u)?0xd795u:0xd771u; n=(c.p&2u)?4:2; break;
            case 0xd778: case 0xd77c: case 0xd784: case 0xd7a7: case 0xd7ab:
            case 0xd7af: case 0xd7b3: {
                NEED(rd(b,0x208d,&v)); c.p=(uint8_t)((c.p&~1u)|(v&1u)); v>>=1;
                NEED(wr(b,0x208d,v)); nz(&c,v); c.pc+=2; n=6; break;
            }
            case 0xd77a: case 0xd77e: case 0xd786: case 0xd7a9: case 0xd7ad:
            case 0xd7b1: case 0xd7b5: {
                NEED(rd(b,0x208c,&v)); uint8_t carry=c.p&1u;
                c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7));
                NEED(wr(b,0x208c,v)); nz(&c,v); c.pc+=2; n=6; break;
            }
            case 0xd780: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0xd782: c.pc=(c.p&2u)?0xd784u:0xd788u; n=(c.p&2u)?2:4; break;
            case 0xd788: case 0xd7d8: c.p|=1u; ++c.pc; n=2; break;
            case 0xd789: case 0xd78f: case 0xd7b8: case 0xd7be: case 0xd7c5:
            case 0xd7d9:
                NEED(rd(b,c.pc==0xd789u || c.pc==0xd7b8u || c.pc==0xd7c5u || c.pc==0xd7d9u?
                        0x20bau:0x20bbu,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
            case 0xd78b: case 0xd791: case 0xd7ba: case 0xd7c0: case 0xd7db:
                NEED(!(c.p&8u) && rd(b,c.pc==0xd7dbu?0x200bu:
                    (c.pc==0xd78bu || c.pc==0xd7bau)?0x208cu:0x208du,&v));
                adc(&c,(c.pc==0xd78bu || c.pc==0xd791u || c.pc==0xd7dbu)?(uint8_t)~v:v);
                c.pc+=2; n=4; break;
            case 0xd78d: case 0xd793: case 0xd7bc: case 0xd7c2: case 0xd7c9: case 0xd7dd:
                NEED(wr(b,c.pc==0xd793u || c.pc==0xd7c2u?0x20bbu:0x20bau,c.a));
                c.pc+=2; n=4; break;
            case 0xd795: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
            case 0xd796: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
            case 0xd797: case 0xd7d3: c.a=c.pc==0xd797u?5u:10u;
                nz(&c,c.a); c.pc+=2; n=2; break;
            case 0xd799: case 0xd7d5:
                NEED(call(b,&c,c.pc==0xd799u?0x5b64u:0x5a76u)); n=7; break;
            case 0xd79c: c.p=(uint8_t)((c.p&~1u)|(c.a>=0xfau));
                nz(&c,(uint8_t)(c.a-0xfau)); c.pc+=2; n=2; break;
            case 0xd79e: c.pc=(c.p&2u)?0xd7a0u:0xd7c4u; n=(c.p&2u)?2:4; break;
            case 0xd7b7: case 0xd7c4: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 0xd7c7: NEED(!(c.p&8u)); adc(&c,9); c.pc+=2; n=2; break;
            case 0xd7cb: case 0xd7df: {
                bool carry=(c.p&1u)!=0; uint16_t dest=c.pc==0xd7cbu?0xd7cfu:0xd7e3u;
                c.pc=carry?dest:(uint16_t)(c.pc+2u); n=carry?4:2; break;
            }
            case 0xd7cd: case 0xd7e1:
                NEED(rd(b,0x20bb,&v)); v=(uint8_t)(v+(c.pc==0xd7cdu?1:-1));
                NEED(wr(b,0x20bb,v)); nz(&c,v); c.pc+=2; n=6; break;
            case 0xd7cf: case 0xd7d1:
                NEED(rd(b,0x20bau+(c.pc==0xd7d1u),&v));
                if(c.pc==0xd7cfu) c.x=v; else c.y=v;
                nz(&c,v); c.pc+=2; n=4; break;
            case 0xd7e3: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
            case 0xd7eb: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
              f.target==0xdcdbu && f.next_pc==0xcd9cu &&
              (c.pc==0x5ba5u || c.pc==0x5ba8u || c.pc==0x5babu)) {
        const uint8_t frame[]={0x65,0xdd,0x27,0x46,0x6d,0x9b,0xcd,0,0x7d,0x45,
                               0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du && c.sp==0xeeu &&
             b->mpr[6]==0x6eu && match(b,0x21ef,frame,sizeof frame) &&
             match(b,0x5ba5,(const uint8_t[]){0x1d,0x70,0x29,0x9d,0x70,0x29,0x60},7));
        if(c.pc==0x5ba5u) {
            NEED(rd(b,(uint16_t)(0x2970u+c.x),&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5;
        } else if(c.pc==0x5ba8u) {
            NEED(wr(b,(uint16_t)(0x2970u+c.x),c.a)); c.pc+=3; n=5;
        } else { NEED(rts(b,&c) && c.pc==0xdd66u); n=7; }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
              f.target==0xdcdbu && f.next_pc==0xcd9cu && c.pc==0xdd66u) {
        const uint8_t frame[]={0x27,0x46,0x6d,0x9b,0xcd,0,0x7d,0x45,
                               0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du && c.sp==0xf0u &&
             b->mpr[6]==0x6eu && match(b,0x21f1,frame,sizeof frame) &&
             match(b,0xdd66,(const uint8_t[]){0x60},1) && rts(b,&c) && c.pc==0x4628u);
        n=7;
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
              f.target==0xdcdbu && f.next_pc==0xcd9cu &&
              c.pc>=0xdd09u && c.pc<=0xdd63u) {
        const uint8_t frame[]={0x27,0x46,0x6d,0x9b,0xcd,0,0x7d,0x45,
                               0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        bool saved=c.pc>0xdd35u && c.pc<=0xdd44u;
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             c.sp==(saved?0xefu:0xf0u) &&
             match(b,0x21f1,frame,sizeof frame) &&
             us_visibility_clip_body(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
              f.target==0xdcdbu && f.next_pc==0xcd9cu &&
              c.pc>=0x5abcu && c.pc<=0x5b0eu) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             us_actor_distance_divide(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xcd9cu &&
              f.target==0xdcdbu &&
              ((c.pc>=0xdcdbu && c.pc<=0xdd08u) ||
               (c.pc>=0x59bbu && c.pc<=0x5a44u))) {
        /* $CD97 selects this bank-$6E rectangle helper. Its product
         * retains the saved X and the enclosing trampoline frame. */
        const uint8_t frame[]={0x27,0x46,0x6d,0x9b,0xcd};
        bool product=c.pc>=0x59bbu && c.pc<=0x5a44u;
        bool saved=c.pc!=0xdcdbu && c.pc!=0xdcf5u && c.pc!=0xdd08u;
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
             match(b,0xdcdb,(const uint8_t[]){0xda,0x85,0x16,0x64,0x17,0xbd,0xc0,0x29,0x85,0x14,0xbd,0xc4,0x29,0x85,0x15,0x20,0xbb,0x59,0x73,0x1a,0x20,0x0d,0x20,0x04,0x00,0x7a,0x5a,0x20,0xe3,0x45,0x3b,0xd7,0x73,0x8a,0x20,0x11,0x20,0x02,0x00,0x20,0xbf,0x5a},42));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        NEED(c.sp==(product?0xedu:saved?0xefu:0xf0u));
        if(product) {
            NEED(rd(b,0x21ee,&v) && v==0xecu && rd(b,0x21ef,&v) && v==0xdcu &&
                 pair_type_product(b,&c,&n));
            if(c.pc==0xdcedu) NEED(c.sp==0xefu);
        } else switch(c.pc) {
        case 0xdcdb: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xdcdc: NEED(wr(b,0x2016,c.a)); c.pc+=2; n=4; break;
        case 0xdcde: NEED(wr(b,0x2017,0)); c.pc+=2; n=4; break;
        case 0xdce0: case 0xdce5:
            NEED(rd(b,(uint16_t)((c.pc==0xdce0u?0x29c0u:0x29c4u)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdce3: case 0xdce8:
            NEED(wr(b,c.pc==0xdce3u?0x2014u:0x2015u,c.a)); c.pc+=2; n=4; break;
        case 0xdcea: NEED(call(b,&c,0x59bbu)); n=7; break;
        case 0xdced:
            /* TII $201A,$200D,$0004 saves and restores X/A/Y. */
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<4;i++) {
                NEED(rd(b,(uint16_t)(0x201au+i),&v));
                NEED(wr(b,(uint16_t)(0x200du+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=41; break;
        case 0xdcf4: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 0xdcf5: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 0xdcfb:
            NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<2;i++) {
                NEED(rd(b,(uint16_t)(0x208au+i),&v));
                NEED(wr(b,(uint16_t)(0x2011u+i),v));
            }
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=29; break;
        case 0xdcf6:
            NEED(call(b,&c,s->wrapper_pc));
            f.next_pc=0xdcfbu; f.inner_saved_mpr=0x6eu; n=7; break;
        case 0xdd02: NEED(call(b,&c,0x5abfu)); n=7; break;
        case 0xdd05: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdd06: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdd07: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xdd08: c.y=0; ++c.pc; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && !f.inner &&
              ((!f.next_pc && c.pc==0x5d87u) ||
               (f.next_pc==0x5d8cu && c.pc==0x5d8cu))) {
        const uint8_t outer[]={0x27,0x46,0x69,0x02,0x41};
        uint8_t lo,hi;
        NEED(f.active && f.saved_mpr==0x69u && b->mpr[2]==0x68u &&
             b->mpr[6]==0x6du && match(b,0x5d7d,us_refresh_code,sizeof us_refresh_code));
        if(c.sp==0xf3u) {
            NEED(rd(b,0x21f4,&lo) && rd(b,0x21f5,&hi) &&
                 lo==0xfcu && hi==0xccu);
        } else {
            NEED(c.sp==0xf4u && rd(b,0x21f5,&lo) && rd(b,0x21f6,&hi) &&
                 hi==0xceu && (lo==0x05u || lo==0xbbu));
        }
        for(unsigned i=0;i<sizeof outer;i++)
            NEED(rd(b,(uint16_t)(0x21f7u+i),&v) && v==outer[i]);
        if(c.pc==0x5d87u) {
            NEED(call(b,&c,s->wrapper_pc));
            f.next_pc=0x5d8cu; f.inner_saved_mpr=0x6du; n=7;
        } else {
            NEED(f.inner_saved_mpr==0x6du && rts(b,&c));
            f.next_pc=0; n=7;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && !f.inner &&
              !f.next_pc && us_refresh_pc(c.pc)) {
        NEED(f.active && f.saved_mpr==0x69u && us_refresh_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && !f.inner &&
              !f.next_pc && us_ce15_pc(c.pc)) {
        NEED(f.active && f.saved_mpr==0x69u && us_ce15_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && !f.inner &&
              !f.next_pc && us_cdae_pc(c.pc)) {
        NEED(f.active && f.saved_mpr==0x69u && us_cdae_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && !f.inner &&
              f.next_pc==0xcdaeu &&
              ((c.pc>=0x5983u && c.pc<=0x59bau) ||
               (c.pc>=0xb92cu && c.pc<=0xbc40u))) {
        NEED(f.active && f.saved_mpr==0x69u &&
             theron_v1_native_scene_main_us_actor_step(b,&c,&n)==THERON_NATIVE_MAIN_STEP);
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              f.next_pc==0xcdaeu &&
              ((c.pc>=0x4501u && c.pc<=0x450au) ||
               (c.pc>=0x4dabu && c.pc<=0x4dbbu))) {
        const uint8_t tail[]={0xa9,0x06,0x20,0xcd,0xba,0x0a,0x0c,0x0a,0x0c,0xff,
                              0xee,0x09,0x2e,0x68,0x53,0x08,0x60};
        const uint8_t frame[]={0xad,0xcd,0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        bool mapper=c.pc<=0x450au;
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[2]==0x68u &&
             b->mpr[6]==0x6du);
        /* The page-$20 mapper differs from the page-$40 mapper only in TAM. */
        NEED(match(b,0x4501,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60},10) &&
             match(b,0x4dab,tail,5) && match(b,0x4db4,tail+9,sizeof tail-9));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f5u+i),&v) && v==frame[i]);
        if(mapper) {
            unsigned depth=c.pc==0x4501u || c.pc==0x450au?0u:
                c.pc==0x4502u || c.pc==0x4509u?1u:2u;
            NEED(c.sp==(uint8_t)(0xf1u-depth) &&
                 rd(b,0x21f2,&v) && v==0xaau && rd(b,0x21f3,&v) && v==0x4du);
            switch(c.pc) {
            case 0x4501: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
            case 0x4502: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
            case 0x4503: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 0x4504: NEED(!(c.p&8u) && rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
            case 0x4506: NEED(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
            case 0x4508: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
            case 0x4509: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
            case 0x450a: NEED(rts(b,&c) && c.pc==0x4dabu); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            switch(c.pc) {
            case 0x4dab: NEED(c.sp==0xf3u); c.a=6; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x4dad:
                NEED(c.sp==0xf3u && call(b,&c,0xbacdu)); n=7;
                break;
            case 0x4db5: NEED(c.sp==0xf3u && rd(b,0x2e09,&v)); ++v;
                NEED(wr(b,0x2e09,v)); nz(&c,v); c.pc+=3; n=6; break;
            case 0x4db8: NEED(c.sp==0xf3u && pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
            case 0x4db9: NEED(c.sp==0xf4u && theron_v1_scene_cold_bus_set_mpr(b,3,c.a));
                c.pc+=2; n=5; break;
            case 0x4dbb: NEED(c.sp==0xf4u && rts(b,&c) && c.pc==0xcdaeu);
                f.next_pc=0; n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && f.next_pc==0xcdaeu &&
              ((c.pc>=0x4d70u && c.pc<=0x4da8u) ||
               (c.pc>=0x44edu && c.pc<=0x44f6u))) {
        /* $CDAB calls the bank-$68, self-modifying coordinate setup.
         * The mapper saves P/A and selects page 3 for the table reads. */
        const uint8_t frame[]={0xad,0xcd,0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        bool mapper=c.pc>=0x44edu && c.pc<=0x44f6u;
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
             match(b,0x4d70,(const uint8_t[]){0x43,0x08,0x48,0xa9,0x03,0x20,0xed,0x44,0xbd,0x0c,0x7a,0x85,0x07,0x8d,0xca,0x4d,0xbd,0xc4,0x79,0x8d,0xb0,0x4d,0x8d,0xd2,0x4d,0x18,0x7d,0xe8,0x79,0x8d,0xb1,0x4d,0x8d,0xd3,0x4d,0xbd,0xd6,0x79,0x8d,0xb2,0x4d,0x8d,0xd4,0x4d,0x18,0x7d,0xfa,0x79,0x8d,0xb3,0x4d,0x8d,0xd5,0x4d,0xa9,0x08,0x20,0x01,0x45},59));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f5u+i),&v) && v==frame[i]);
        if(mapper) {
            NEED(match(b,0x44ed,(const uint8_t[]){0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60},10) &&
                 rd(b,0x21f2,&v) && v==0x77u && rd(b,0x21f3,&v) && v==0x4du);
            unsigned depth=c.pc==0x44edu || c.pc==0x44f6u?0u:
                c.pc==0x44eeu || c.pc==0x44f5u?1u:2u;
            NEED(c.sp==(uint8_t)(0xf1u-depth));
            switch(c.pc) {
            case 0x44ed: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
            case 0x44ee: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
            case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 0x44f0: NEED(!(c.p&8u) && rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
            case 0x44f2: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
            case 0x44f4: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
            case 0x44f5: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
            case 0x44f6: NEED(rts(b,&c) && c.pc==0x4d78u); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        } else {
            unsigned depth=(c.pc==0x4d70u || c.pc==0x4d72u)?0u:1u;
            NEED(c.sp==(uint8_t)(0xf4u-depth));
            switch(c.pc) {
            case 0x4d70: c.a=b->mpr[3]; c.pc+=2; n=4; break;
            case 0x4d72: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
            case 0x4d73: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x4d75: NEED(call(b,&c,0x44edu)); n=7; break;
            case 0x4d78: case 0x4d80: case 0x4d93: {
                uint16_t base=c.pc==0x4d78u?0x7a0cu:c.pc==0x4d80u?0x79c4u:0x79d6u;
                NEED(rd(b,(uint16_t)(base+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
            }
            case 0x4d7b: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
            case 0x4d7d: case 0x4d83: case 0x4d86: case 0x4d8d: case 0x4d90:
            case 0x4d96: case 0x4d99: case 0x4da0: case 0x4da3: {
                unsigned off=c.pc-0x4d70u;
                const uint8_t code[]={0x43,0x08,0x48,0xa9,0x03,0x20,0xed,0x44,0xbd,0x0c,0x7a,0x85,0x07,0x8d,0xca,0x4d,0xbd,0xc4,0x79,0x8d,0xb0,0x4d,0x8d,0xd2,0x4d,0x18,0x7d,0xe8,0x79,0x8d,0xb1,0x4d,0x8d,0xd3,0x4d,0xbd,0xd6,0x79,0x8d,0xb2,0x4d,0x8d,0xd4,0x4d,0x18,0x7d,0xfa,0x79,0x8d,0xb3,0x4d,0x8d,0xd5,0x4d,0xa9,0x08,0x20,0x01,0x45};
                uint16_t dst=(uint16_t)(code[off+1u]|((unsigned)code[off+2u]<<8));
                NEED(wr(b,dst,c.a)); c.pc+=3; n=5; break;
            }
            case 0x4d89: case 0x4d9c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 0x4d8a: case 0x4d9d:
                NEED(!(c.p&8u) && rd(b,(uint16_t)((c.pc==0x4d8au?0x79e8u:0x79fau)+c.x),&v));
                adc(&c,v); c.pc+=3; n=5; break;
            case 0x4da6: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x4da8:
                NEED(call(b,&c,0x4501u)); n=7; break;
            default: return THERON_MAIN_INIT_INVALID;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              (c.pc==0xcd94u || c.pc==0xcd95u || c.pc==0xcd97u ||
               c.pc==0xcd9cu || c.pc==0xcd9du || c.pc==0xcd9eu || c.pc==0xcdabu)) {
        const uint8_t frame[]={0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        bool saved=c.pc==0xcd95u || c.pc==0xcd97u || c.pc==0xcd9cu;
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[2]==0x68u &&
             b->mpr[6]==0x6du && c.sp==(saved?0xf5u:0xf6u) &&
             match(b,0xcd8b,(const uint8_t[]){
                 0x87,0x3d,0x85,0xbb,0x82,0xe4,0xda,0xb0,0x0c,
                 0xda,0xa9,0x03,0x20,0xe3,0x45,0xdb,0xdc,0xfa,0xe8,0x80,0xf0,
                 0xa5,0xbb,0x38,0xe9,0x03,0x85,0xb8,0x18,0x69,0x02,0xaa,
                 0x20,0x70,0x4d},35));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f7u+i),&v) && v==frame[i]);
        if(c.pc==0xcd95u || c.pc==0xcd97u)
            NEED(rd(b,0x21f6u,&v) && v==0u);
        switch(c.pc) {
        case 0xcd94: NEED(c.x==0u && push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xcd95: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xcd97:
            NEED(call(b,&c,s->wrapper_pc));
            f.inner=true; f.inner_saved_mpr=0x6du; f.next_pc=0xcd9cu; n=7; break;
        case 0xcd9c: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xcd9d: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xcd9e: c.pc=0xcd90u; n=4; break;
        case 0xcdab:
            NEED(call(b,&c,0x4d70u)); n=7;
            f.next_pc=0xcdaeu; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              c.pc>=0xcd8bu && c.pc<=0xcdabu) {
        /* $CD87's inline copy returns here in bank $6D. The actor
         * caller and enclosing far return remain on the stack. */
        const uint8_t frame[]={0x7d,0x45,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             c.sp==0xf6u &&
             match(b,0xcd8b,(const uint8_t[]){
                 0x87,0x3d,0x85,0xbb,0x82,0xe4,0xda,0xb0,0x0c,
                 0xda,0xa9,0x03,0x20,0xe3,0x45,0xdb,0xdc,0xfa,0xe8,0x80,0xf0,
                 0xa5,0xbb,0x38,0xe9,0x03,0x85,0xb8,0x18,0x69,0x02,0xaa,
                 0x20,0x70,0x4d},35));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f7u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xcd8b:
            NEED(rd(b,0x203du,&v) && wr(b,0x203du,(uint8_t)(v|1u)));
            c.pc+=2; n=7; break; /* SMB0 */
        case 0xcd8d: NEED(wr(b,0x20bbu,c.a)); c.pc+=2; n=4; break;
        case 0xcd8f: c.x=0; ++c.pc; n=2; break; /* CLX preserves P */
        case 0xcd90:
            NEED(rd(b,0x20dau,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 0xcd92: {
            bool take=(c.p&1u)!=0; c.pc=take?0xcda0u:0xcd94u;
            n=take?4:2; break;
        }
        case 0xcda0: NEED(rd(b,0x20bbu,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcda2: c.p|=1u; ++c.pc; n=2; break;
        case 0xcda3: NEED(!(c.p&8u)); adc(&c,(uint8_t)~3u); c.pc+=2; n=2; break;
        case 0xcda5: NEED(wr(b,0x20b8u,c.a)); c.pc+=2; n=4; break;
        case 0xcda7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xcda8: NEED(!(c.p&8u)); adc(&c,2); c.pc+=2; n=2; break;
        case 0xcdaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->sprite_pc && c.pc<s->sprite_pc+sizeof s->sprite &&
              !(f.target==0xd342u && c.pc==0xcd87u)) {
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
    } else if(c.pc>=s->mapper_pc && c.pc<s->mapper_pc+sizeof s->mapper &&
              !(f.inner && f.target==0xdbe8u && f.next_pc==0xdc68u)) {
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
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0xd73bu &&
        f.next_pc==0xdcfbu && ((c.pc>=0x5b7eu && c.pc<=0x5b8eu) ||
        (c.pc>=0x5bc8u && c.pc<=0x5c00u) || c.pc==0x5c72u || c.pc==0x5c74u)) {
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6eu && us_inline_pair_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0xd73bu &&
        f.next_pc==0xdcfbu && ((c.pc>=0x5b64u && c.pc<=0x5b7cu) ||
        (c.pc>=0x5b8fu && c.pc<=0x5b98u))) {
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6eu && us_inline_row_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0xd73bu &&
        f.next_pc==0xdcfbu && ((c.pc>=0x53f1u && c.pc<=0x5460u) ||
        (c.pc>=0x5111u && c.pc<=0x5117u) || (c.pc>=0x44edu && c.pc<=0x44f6u))) {
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6eu && us_inline_pair_child_step(b,&c,&n));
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
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xd156u &&
       f.next_pc==0x5d8cu && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
       (c.pc==0xd156u || c.pc==0xd15au || c.pc==0xd15cu || c.pc==0xd15eu ||
        c.pc==0xd165u || c.pc==0xd168u || c.pc==0xd16au ||
        c.pc==0xd16bu || c.pc==0xd16du || c.pc==0xd16fu ||
        c.pc==0xd171u || c.pc==0xd173u || c.pc==0xd175u ||
        c.pc==0xd177u || c.pc==0xd179u || c.pc==0xd17bu || c.pc==0xd17cu ||
        c.pc==0xd17eu || c.pc==0xd17fu || c.pc==0xd181u || c.pc==0xd184u || c.pc==0xd186u ||
        c.pc==0xd188u || c.pc==0xd18bu || c.pc==0xd18du || c.pc==0xd18fu || c.pc==0xd192u ||
        c.pc==0xd194u || c.pc==0xd197u || c.pc==0xd199u ||
        c.pc==0xd19cu || c.pc==0xd19fu || c.pc==0xd1a1u || c.pc==0xd1a3u ||
        c.pc==0xd1a5u || c.pc==0xd1a6u || c.pc==0xd1a8u || c.pc==0xd1aau ||
        c.pc==0xd1acu || c.pc==0xd1aeu || c.pc==0xd1b0u || c.pc==0xd1b2u ||
        c.pc==0xd1b5u || c.pc==0xd1b7u)) {
        uint8_t bank, anchor=(uint8_t)(c.sp-(c.pc==0xd156u?2u:0u));
        static const uint8_t code[]={0x20,0x40,0x45,0x06,0x86,0xbb,0x84,0xba,
            0x73,0x8a,0x20,0xb6,0x20,0x02,0x00,0xad,0x8f,0x2d,0xf0,0x4d,
            0xa8,0xa5,0xb7,0x29,0x80,0x85,0xb9,0xa5,0xb7,0x29,0x7f,
            0x85,0xb7,0x64,0xb8,0xa2,0xff,0x88,0x30,0x39};
        static const uint8_t tail[]={0xe8,0xa5,0xbb,0xdd,0x93,0x2d,0xd0,0xf5,
            0xa5,0xba,0xdd,0xab,0x2d,0xd0,0xee,0xa5,0x29,0xdd,0xc3,0x2d,
            0xd0,0xe7,0x8f,0xb8,0x19,0x87,0xb8,0xb9,0xdb,0x2d,0x7f,0xb9,
            0x06,0xc5,0xb6,0x90,0x0d,0x80,0x09,0x18,0x65,0xb6,0xc9,0x50,
            0xb0,0x02,0xa9,0x50,0x85,0xb6,0xa5,0xb6,0x99,0xdb,0x2d,0x80,0xc4,0x60};
        NEED(match(b,0xd17e,tail,sizeof tail) && match(b,0xd156,code,sizeof code) &&
             (c.pc==0xd156u || pair_stack(b,c.sp,1,0x457du)) &&
             pair_stack(b,anchor,3,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+5u)),&bank) && bank==0x6eu &&
             (pair_stack(b,anchor,6,0xc51eu) ||
              (pair_stack(b,anchor,6,0xc558u) &&
               match(b,0xc554,(const uint8_t[]){0x20,0xe3,0x45,0x56,0xd1},5))) &&
             pair_stack(b,anchor,9,0xc14du) &&
             pair_stack(b,anchor,11,0x457du) && pair_stack(b,anchor,13,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+15u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,16,0x5d8bu));
        switch(c.pc) {
        case 0xd156: NEED(call(b,&c,0x4540u)); n=7; break;
        case 0xd15a: case 0xd15c:
            NEED(wr(b,c.pc==0xd15au?0x20bbu:0x20bau,c.pc==0xd15au?c.x:c.y));
            c.pc+=2; n=4; break;
        case 0xd15e: {
            uint8_t lo,hi;
            NEED(rd(b,0x208a,&lo) && rd(b,0x208b,&hi) &&
                 wr(b,0x20b6,lo) && wr(b,0x20b7,hi));
            c.pc+=7; n=29; break; }
        case 0xd165: NEED(rd(b,0x2d8f,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd168: c.pc=(c.p&2u)?0xd1b7u:0xd16au; n=(c.p&2u)?4:2; break;
        case 0xd16a: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xd16b: case 0xd171:
            NEED(rd(b,0x20b7,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd16d: case 0xd173:
            c.a&=c.pc==0xd16du?0x80u:0x7fu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd16f: case 0xd175:
            NEED(wr(b,c.pc==0xd16fu?0x20b9u:0x20b7u,c.a)); c.pc+=2; n=4; break;
        case 0xd177: NEED(wr(b,0x20b8,0)); c.pc+=2; n=4; break;
        case 0xd179: c.x=0xff; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd17b: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xd17c: c.pc=(c.p&0x80u)?0xd1b7u:0xd17eu; n=(c.p&0x80u)?4:2; break;
        case 0xd17e: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd17f: case 0xd186:
            NEED(rd(b,c.pc==0xd17fu?0x20bbu:0x20bau,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd18d: NEED(rd(b,0x2029,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd181: case 0xd188: case 0xd18f:
            NEED(rd(b,(uint16_t)((c.pc==0xd181u?0x2d93u:c.pc==0xd188u?0x2dabu:0x2dc3u)+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xd184: case 0xd18b: case 0xd192: {
            bool take=!(c.p&2u); c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)tail[c.pc-0xd17eu+1u]:0));
            n=take?4:2; break; }
        case 0xd194: case 0xd19c: {
            NEED(rd(b,c.pc==0xd194u?0x20b8u:0x20b9u,&v));
            bool take=c.pc==0xd194u?!!(v&1u):!(v&0x80u);
            c.pc=(uint16_t)(c.pc+3u+(take?(c.pc==0xd194u?0x19u:6u):0u));
            n=take?8:6; break; }
        case 0xd197: NEED(rd(b,0x20b8,&v) && wr(b,0x20b8,(uint8_t)(v|1u)));
            c.pc+=2; n=7; break;
        case 0xd199: NEED(rd(b,(uint16_t)(0x2ddbu+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd19f: case 0xd1a8:
            if(c.pc==0xd19fu) { NEED(rd(b,0x20b6,&v));
                c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; }
            else { c.p=(uint8_t)((c.p&~1u)|(c.a>=0x50u)); nz(&c,(uint8_t)(c.a-0x50u)); c.pc+=2; n=2; }
            break;
        case 0xd1a1: case 0xd1aa: {
            bool take=c.pc==0xd1a1u?!(c.p&1u):!!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xd1a1u?13u:2u):0u)); n=take?4:2; break; }
        case 0xd1a3: c.pc=0xd1aeu; n=4; break;
        case 0xd1a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd1a6: NEED(rd(b,0x20b6,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xd1ac: c.a=0x50; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd1ae: NEED(wr(b,0x20b6,c.a)); c.pc+=2; n=4; break;
        case 0xd1b0: NEED(rd(b,0x20b6,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd1b2: NEED(wr(b,(uint16_t)(0x2ddbu+c.y),c.a)); c.pc+=3; n=5; break;
        case 0xd1b5: c.pc=0xd17bu; n=4; break;
        case 0xd1b7: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xd0f8u &&
       f.next_pc==0x5d8cu && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
       (c.pc==0x5b34u || c.pc==0x5b37u || c.pc==0x5b3au || c.pc==0x5b41u)) {
        uint8_t bank,lo,hi,x,y;
        NEED(b->mpr[2]==0x68u &&
             (pair_stack(b,c.sp,1,0xd11au) || pair_stack(b,c.sp,1,0xd11cu) ||
              pair_stack(b,c.sp,1,0xd11eu) || pair_stack(b,c.sp,1,0xd120u)) &&
             pair_stack(b,c.sp,3,0x457du) && pair_stack(b,c.sp,5,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+7u)),&bank) && bank==0x6eu &&
             pair_stack(b,c.sp,8,0xc4fcu) && pair_stack(b,c.sp,12,0xc14du) &&
             match(b,0x5b34,(const uint8_t[]){0x8e,0x3f,0x5b,0x8c,0x40,0x5b,0x73},7));
        if(c.pc==0x5b34u || c.pc==0x5b37u) {
            NEED(wr(b,c.pc==0x5b34u?0x5b3fu:0x5b40u,c.pc==0x5b34u?c.x:c.y));
            c.pc+=3; n=5;
        } else if(c.pc==0x5b3au) {
            uint8_t sl,sh,dl,dh;
            NEED(rd(b,0x5b3b,&sl) && rd(b,0x5b3c,&sh) &&
                 rd(b,0x5b3d,&dl) && rd(b,0x5b3e,&dh) &&
                 rd(b,0x5b3f,&x) && rd(b,0x5b40,&y));
            uint16_t src=(uint16_t)(sl|((unsigned)sh<<8));
            uint16_t dst=(uint16_t)(dl|((unsigned)dh<<8));
            unsigned len=(unsigned)x|((unsigned)y<<8);
            /* This owner covers transfers into the mapped main RAM page.
             * The zero-length full-address-space case remains unowned. */
            NEED(len && x==c.x && y==c.y && b->mpr[1]==0xf8u &&
                 dst>=0x2000u && (unsigned)dst+len<0x4000u && src==dst+1u);
            for(unsigned i=0;i<len;i++) NEED(rd(b,(uint16_t)(src+i),&v));
            for(unsigned i=0;i<len;i++) {
                NEED(rd(b,(uint16_t)(src+i),&v) && wr(b,(uint16_t)(dst+i),v));
            }
            c.pc+=7; n=17u+6u*len;
        } else {
            NEED(match(b,0x5b41,(const uint8_t[]){0x60},1));
            NEED(rts(b,&c) && (c.pc==0xd11bu || c.pc==0xd11du ||
                              c.pc==0xd11fu || c.pc==0xd121u)); n=7;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xd0f8u &&
       f.next_pc==0x5d8cu && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
       c.pc>=0xd119u && c.pc<=0xd153u) {
        static const uint8_t code[]={
            0x44,0x27,0x44,0x17,0x44,0x15,0x44,0x13,
            0xa5,0xbb,0xcd,0x91,0x2d,0xb0,0x03,0xce,0x91,0x2d,
            0xcd,0x92,0x2d,0xb0,0x03,0xce,0x92,0x2d,0x60,
            0x18,0xad,0x3d,0x5b,0x69,0x18,0x8d,0x3d,0x5b,0x90,0x03,0xee,0x3e,0x5b,
            0x18,0xad,0x3d,0x5b,0x69,0x01,0x8d,0x3b,0x5b,0xad,0x3e,0x5b,
            0x69,0x00,0x8d,0x3c,0x5b,0x4c,0x34,0x5b};
        bool sub=c.pc>=0xd134u;
        uint8_t anchor=(uint8_t)(c.sp+(sub?2u:0u)), bank;
        NEED(match(b,0xd119,code,sizeof code) && pair_stack(b,anchor,1,0x457du) &&
             pair_stack(b,anchor,3,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+5u)),&bank) && bank==0x6eu &&
             pair_stack(b,anchor,6,0xc4fcu) && pair_stack(b,anchor,10,0xc14du) &&
             pair_stack(b,anchor,12,0x457du) && pair_stack(b,anchor,14,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(anchor+16u)),&bank) && bank==0x6du &&
             pair_stack(b,anchor,17,0x5d8bu) &&
             (!sub || pair_stack(b,c.sp,1,0xd11au) || pair_stack(b,c.sp,1,0xd11cu) ||
                      pair_stack(b,c.sp,1,0xd11eu) || pair_stack(b,c.sp,1,0xd120u)));
        switch(c.pc) {
        case 0xd119: case 0xd11b: case 0xd11d: case 0xd11f: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=c.pc==0xd119u?0xd142u:0xd134u; n=8; break; }
        case 0xd121: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd123: case 0xd12b:
            NEED(rd(b,c.pc==0xd123u?0x2d91u:0x2d92u,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xd126: case 0xd12e: {
            bool take=!!(c.p&1u); c.pc=(uint16_t)(c.pc+2u+(take?3u:0u));
            n=take?4:2; break; }
        case 0xd128: case 0xd130:
            NEED(rd(b,c.pc==0xd128u?0x2d91u:0x2d92u,&v)); --v;
            NEED(wr(b,c.pc==0xd128u?0x2d91u:0x2d92u,v)); nz(&c,v); c.pc+=3; n=7; break;
        case 0xd133: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        case 0xd134: case 0xd142: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd135: case 0xd143: case 0xd14b:
            NEED(rd(b,c.pc==0xd14bu?0x5b3eu:0x5b3du,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd138: case 0xd146: case 0xd14e:
            adc(&c,c.pc==0xd138u?0x18u:c.pc==0xd146u?1u:0u); c.pc+=2; n=2; break;
        case 0xd13a: case 0xd148: case 0xd150:
            NEED(wr(b,c.pc==0xd150u?0x5b3cu:c.pc==0xd148u?0x5b3bu:0x5b3du,c.a));
            c.pc+=3; n=5; break;
        case 0xd13d: c.pc=(c.p&1u)?0xd13fu:0xd142u; n=(c.p&1u)?2:4; break;
        case 0xd13f: NEED(rd(b,0x5b3e,&v)); ++v; NEED(wr(b,0x5b3e,v));
            nz(&c,v); c.pc+=3; n=7; break;
        case 0xd153: c.pc=0x5b34u; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xd0f8u &&
       f.next_pc==0x5d8cu && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
       c.pc>=0xd0fcu && c.pc<=0xd119u) {
        uint8_t bank;
        static const uint8_t code[]={0x85,0xbb,0xce,0x8f,0x2d,0xad,0x8f,0x2d,
            0x38,0xe5,0xbb,0xf0,0x18,0xaa,0xc2,0x18,0xa5,0xbb,0x69,0x93,
            0x8d,0x3d,0x5b,0x62,0x69,0x2d,0x8d,0x3e,0x5b,0x44,0x27};
        NEED(match(b,0xd0fc,code,sizeof code) && pair_stack(b,c.sp,1,0x457du) &&
             pair_stack(b,c.sp,3,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+5u)),&bank) && bank==0x6eu &&
             pair_stack(b,c.sp,6,0xc4fcu) && pair_stack(b,c.sp,10,0xc14du) &&
             pair_stack(b,c.sp,12,0x457du) && pair_stack(b,c.sp,14,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+16u)),&bank) && bank==0x6du &&
             pair_stack(b,c.sp,17,0x5d8bu));
        switch(c.pc) {
        case 0xd0fc: NEED(wr(b,0x20bb,c.a)); c.pc+=2; n=4; break;
        case 0xd0fe: NEED(rd(b,0x2d8f,&v)); --v; NEED(wr(b,0x2d8f,v));
            nz(&c,v); c.pc+=3; n=7; break;
        case 0xd101: NEED(rd(b,0x2d8f,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd104: c.p|=1u; ++c.pc; n=2; break;
        case 0xd105: NEED(rd(b,0x20bb,&v)); adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xd107: c.pc=(c.p&2u)?0xd121u:0xd109u; n=(c.p&2u)?4:2; break;
        case 0xd109: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd10a: c.x=0; ++c.pc; n=2; break; /* CLX preserves P */
        case 0xd10b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd10c: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd10e: adc(&c,0x93); c.pc+=2; n=2; break;
        case 0xd110: case 0xd116:
            NEED(wr(b,c.pc==0xd110u?0x5b3du:0x5b3eu,c.a)); c.pc+=3; n=5; break;
        case 0xd113: c.a=0; ++c.pc; n=2; break; /* CLA preserves P */
        case 0xd114: adc(&c,0x2d); c.pc+=2; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0xd0f8u &&
       f.next_pc==0x5d8cu && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
       c.pc==0xd0f8u) {
        uint8_t bank;
        NEED(match(b,0xd0f8,(const uint8_t[]){0x20,0x40,0x45,0x01,0x85,0xbb,
              0xce,0x8f,0x2d,0xad,0x8f,0x2d,0x38,0xe5,0xbb,0xf0,0x18},17) &&
             pair_stack(b,c.sp,1,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),&bank) && bank==0x6eu &&
             pair_stack(b,c.sp,4,0xc4fcu) && pair_stack(b,c.sp,8,0xc14du) &&
             pair_stack(b,c.sp,10,0x457du) && pair_stack(b,c.sp,12,0x4627u) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+14u)),&bank) && bank==0x6du &&
             pair_stack(b,c.sp,15,0x5d8bu) && call(b,&c,0x4540u));
        n=7;
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
       f.target==0xca9au && f.next_pc==0x5d8cu && b->mpr[6]==0x6eu &&
       (c.pc==0xca9au || c.pc==0xca9cu || c.pc==0xca9eu)) {
        const uint8_t frame[]={0x27,0x46,0x6e,0x91,0x5d,0x88,0xc5,0x4d,0xc1,
            0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu && b->mpr[2]==0x68u &&
             match(b,0xca9a,(const uint8_t[]){0x64,0x38,0x64,0x39,0x20,0x40,0x45,0x09},8) &&
             match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),frame,sizeof frame));
        if(c.pc==0xca9au || c.pc==0xca9cu) {
            NEED(wr(b,c.pc==0xca9au?0x2038u:0x2039u,0)); c.pc+=2; n=4;
        } else { NEED(call(b,&c,0x4540u)); n=7; }
    } else if(s->wrapper_pc==0x45e3u &&
        ((f.target==0xc29au && (c.pc==0xc29au || (c.pc>=0xc29eu && c.pc<=0xc2c5u))) ||
         ((c.pc>=0x4540u && c.pc<=0x45a4u) &&
          (f.target==0xc29au || (f.inner && f.target==0xdbe8u && f.next_pc==0xdc68u) ||
           (f.target==0xd342u && !f.inner && c.pc<=0x457du) ||
           (f.inner && f.target==0xd73bu && f.next_pc==0xdcfbu && c.pc<=0x45a4u) ||
           (f.inner && (f.target==0xd0f8u || f.target==0xd156u || f.target==0xca9au || f.target==0xc23eu) &&
            f.next_pc==0x5d8cu && c.pc<=0x45a4u))))) {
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
        bool loop=f.inner && f.target==0xdbe8u && f.next_pc==0xdc68u;
        /* $D974 is called by $DAF9 inside the visibility loop. Its
         * one-byte inline copy retains the $DAFB caller below $457D. */
        bool slot=loop && (uint8_t)(c.sp+depth)==0xeeu;
        bool draw=loop && (uint8_t)(c.sp+depth)==0xedu;
        bool alt6=f.inner && f.target==0xd156u && f.next_pc==0x5d8cu;
        bool alt6_late=alt6 && pair_stack(b,c.sp,depth+4u,0xc558u);
        bool alt=alt6 || (f.inner && f.target==0xd0f8u && f.next_pc==0x5d8cu);
        bool selected_ca=f.inner && f.target==0xca9au && f.next_pc==0x5d8cu;
        bool selected_23=f.inner && f.target==0xc23eu && f.next_pc==0x5d8cu;
        bool actor=f.target==0xd342u && !f.inner;
        bool rectangle=f.inner && f.target==0xd73bu && f.next_pc==0xdcfbu;
        bool square_23=selected_23 && pair_stack(b,c.sp,depth+1u,0x5042u) &&
            pair_stack(b,c.sp,depth+3u,0x503au) && pair_stack(b,c.sp,depth+5u,0xc2a8u);
        unsigned count=alt6?6u:alt?1u:square_23?3u:selected_23?20u:(actor||selected_ca)?9u:draw?7u:slot?1u:loop?3u:2u;
        const uint8_t draw_frame[]={0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        const uint8_t slot_frame[]={0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        const uint8_t frame[]={0x27,0x46,0x69,0xa6,0x40};
        const uint8_t loop_frame[]={0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        if(alt) {
            const uint8_t alt_frame[]={0x27,0x46,0x6e,alt6?(alt6_late?0x58:0x1e):0xfc,alt6?0xc5:0xc4,
                0,0,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
            NEED(f.active && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu &&
                 match(b,alt6?0xd156:0xd0f8,(const uint8_t[]){0x20,0x40,0x45,alt6?0x06:0x01,alt6?0x86:0x85,0xbb},6));
            for(unsigned i=0;i<sizeof alt_frame;i++)
                if(i!=5u && i!=6u)
                    NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u-(alt6 && i>=7u?1u:0u))),&v) && v==alt_frame[i]);
            if(c.pc==0x4540u || c.pc==0x4542u || c.pc==0x4544u)
                NEED(pair_stack(b,c.sp,1,alt6?0xd158u:0xd0fau));
            if(c.pc>=0x455bu && c.pc<=0x457du)
                NEED(pair_stack(b,c.sp,1,alt6?0xd159u:0xd0fbu) && pair_stack(b,c.sp,3,0x457du));
        } else if(square_23) {
            const uint8_t frame_sq[]={0x42,0x50,0x3a,0x50,0xa8,0xc2,0x7d,0x45,
                0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
            NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
                 b->mpr[6]==0x6du && match(b,0x4fc7,(const uint8_t[]){0x20,0x40,0x45,0x03,0x44,0xea},6));
            NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),frame_sq,sizeof frame_sq));
            if(c.pc==0x4540u || c.pc==0x4542u || c.pc==0x4544u)
                NEED(pair_stack(b,c.sp,1,0x4fc9u));
            if(c.pc>=0x455bu && c.pc<=0x457du)
                NEED(pair_stack(b,c.sp,1,0x4fcau) && pair_stack(b,c.sp,3,0x457du));
        } else if(selected_23) {
            const uint8_t frame_23[]={0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,0xc1,
                0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
            NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
                 b->mpr[6]==0x6du && match(b,0xc23e,
                 (const uint8_t[]){0x20,0x40,0x45,0x14,0x86,0xaf,0x84,0xae},8));
            NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),frame_23,sizeof frame_23));
            if(c.pc==0x4540u || c.pc==0x4542u || c.pc==0x4544u)
                NEED(pair_stack(b,c.sp,1,0xc240u));
            if(c.pc>=0x455bu && c.pc<=0x457du)
                NEED(pair_stack(b,c.sp,1,0xc241u) && pair_stack(b,c.sp,3,0x457du));
        } else if(selected_ca) {
            const uint8_t frame_ca[]={0x27,0x46,0x6e,0x91,0x5d,0x88,0xc5,0x4d,0xc1,
                0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
            NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
                 b->mpr[6]==0x6eu && match(b,0xca9a,
                 (const uint8_t[]){0x64,0x38,0x64,0x39,0x20,0x40,0x45,0x09},8));
            NEED(match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),frame_ca,sizeof frame_ca));
            if(c.pc==0x4540u || c.pc==0x4542u || c.pc==0x4544u)
                NEED(pair_stack(b,c.sp,1,0xcaa0u));
            if(c.pc>=0x455bu && c.pc<=0x457du)
                NEED(pair_stack(b,c.sp,1,0xcaa1u) && pair_stack(b,c.sp,3,0x457du));
        } else if(rectangle) {
            const uint8_t rectangle_frame[]={0x27,0x46,0x6e,0xfa,0xdc};
            NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
                 b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
                 match(b,0xd73b,(const uint8_t[]){0x20,0x40,0x45,0x02,0x5a},5));
            for(unsigned i=0;i<sizeof rectangle_frame;i++)
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) && v==rectangle_frame[i]);
        } else if(actor) {
            const uint8_t actor_frame[]={0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
            NEED(f.active && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
                 match(b,0xcd87,(const uint8_t[]){0x20,0x40,0x45,0x09,
                     0x87,0x3d,0x85,0xbb,0x82,0xe4,0xda,0xb0,0x0c},13));
            for(unsigned i=0;i<sizeof actor_frame;i++)
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) && v==actor_frame[i]);
        } else {
        NEED(f.active && f.saved_mpr==0x69u && b->mpr[6]==0x6au &&
             (loop ? f.inner_saved_mpr==0x6eu && match(b,0xda0e,us_visibility_loop_body,sizeof us_visibility_loop_body) &&
                     (!slot || match(b,0xd974,(const uint8_t[]){0x20,0x40,0x45,0x01,0x86,0xbb},6)) &&
                     (!draw || match(b,0xd6af,(const uint8_t[]){0x20,0x40,0x45,0x07,0x85,0xbb},6)) :
                     !f.inner && match(b,0xc29a,us_inline_caller,sizeof us_inline_caller)));
        }
        if(!actor && !rectangle && !alt && !selected_ca && !selected_23) for(unsigned i=0;i<(draw?sizeof draw_frame:slot?sizeof slot_frame:loop?sizeof loop_frame:sizeof frame);i++)
            if(!loop || (draw?(i!=2u && i!=7u):i!=(slot?6u:2u)))
                NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+i+1u)),&v) &&
                     v==(draw?draw_frame[i]:slot?slot_frame[i]:loop?loop_frame[i]:frame[i]));
        for(unsigned i=0;i<sizeof us_inline_helper;i++) {
            NEED(rd(b,(uint16_t)(0x4540u+i),&v));
            if(i!=0x35u && i!=0x37u) NEED(v==us_inline_helper[i]);
        }
        if(!actor && !rectangle && !alt && !selected_ca && !selected_23) NEED(match(b,0xc29e,us_inline_body,sizeof us_inline_body));
        for(unsigned i=0;i<sizeof us_inline_restore;i++) {
            NEED(rd(b,(uint16_t)(0x457eu+i),&v));
            if(i!=0x1cu && i!=0x20u) NEED(v==us_inline_restore[i]);
        }
        if(c.pc>=0xc29eu && c.pc<=0xc2c5u)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==0x7du &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&v) && v==0x45u);
        if(c.pc==0x4540u || c.pc==0x4542u || c.pc==0x4544u)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&v) && v==(square_23?0xc9u:selected_23?0x40u:selected_ca?0xa0u:alt6?0x58u:alt?0xfau:rectangle?0x3du:actor?0x89u:draw?0xb1u:slot?0x76u:loop?0x10u:0x9cu) &&
                 rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&v) && v==(square_23?0x4fu:selected_23?0xc2u:selected_ca?0xcau:alt6?0xd1u:alt?0xd0u:rectangle?0xd7u:actor?0xcdu:draw?0xd6u:slot?0xd9u:loop?0xdau:0xc2u));
        if(c.pc>=0x455bu && c.pc<=0x457du) {
            const uint8_t inner[]={square_23?0xcau:selected_23?0x41u:selected_ca?0xa1u:alt6?0x59u:alt?0xfbu:rectangle?0x3e:actor?0x8a:draw?0xb2:slot?0x77:loop?0x11:0x9d,square_23?0x4f:selected_23?0xc2:selected_ca?0xca:alt6?0xd1:alt?0xd0:rectangle?0xd7:actor?0xcd:draw?0xd6:slot?0xd9:loop?0xda:0xc2,0x7d,0x45};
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
            NEED(rd(b,0x20d4,&lo) && lo==(square_23?0xcau:selected_23?0x41u:selected_ca?0xa1u:alt6?0x59u:alt?0xfbu:rectangle?0x3eu:actor?0x8au:draw?0xb2u:slot?0x77u:loop?0x11u:0x9du) && rd(b,0x20d5,&hi) && hi==(square_23?0x4fu:selected_ca?0xcau:alt6?0xd1u:alt?0xd0u:rectangle?0xd7u:actor?0xcdu:draw?0xd6u:slot?0xd9u:loop?0xdau:0xc2u) &&
                 rd(b,(uint16_t)(lo|((unsigned)hi<<8)),&c.a) && c.a==count);
            nz(&c,c.a); c.pc+=2; n=7; break;
        }
        case 0x455e: NEED(wr(b,0x4577,c.a)); c.pc+=3; n=5; break;
        case 0x4561: c.p|=1u; ++c.pc; n=2; break;
        case 0x4562:
            NEED(rd(b,0x20d6,&v) && v<=(selected_23?0xecu:selected_ca?0xf5u:alt6?0xf8u:alt?0xfdu:actor?0xf5u:draw?0xf7u:slot?0xfdu:loop?0xfbu:0xfcu)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x4564: NEED(wr(b,0x20d6,c.a)); c.pc+=2; n=4; break;
        case 0x4566: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x4567: adc(&c,(uint8_t)~1u); c.pc+=2; n=2; break;
        case 0x4569: NEED(wr(b,0x4575,c.a)); c.pc+=3; n=5; break;
        case 0x456c: NEED(rd(b,0x4577,&c.a) && c.a==count);
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x456f: NEED(wr(b,(uint16_t)(0x22ffu+c.y),c.a)); c.pc+=3; n=5; break;
        case 0x4572: {
            uint8_t dest,len,offset;
            NEED(rd(b,0x4575,&dest) && rd(b,0x4577,&len) && len==count &&
                 rd(b,0x20d6,&offset) && offset==c.y && dest==(uint8_t)(offset-2u) &&
                 offset>=3u && push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<count;i++)
                NEED(rd(b,(uint16_t)(0x20bbu-i),&v) &&
                     wr(b,(uint16_t)(0x2300u+dest-i),v));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=square_23?35u:selected_23?137u:selected_ca?71u:alt6?53u:alt?23u:actor?71u:draw?59u:slot?23u:loop?35u:29u; break;
        }
        case 0x4579: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0x457b: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x457d: NEED(rts(b,&c) && c.pc==(square_23?0x4fcbu:selected_23?0xc242u:selected_ca?0xcaa2u:alt6?0xd15au:alt?0xd0fcu:rectangle?0xd73fu:actor?0xcd8bu:draw?0xd6b3u:slot?0xd978u:loop?0xda12u:0xc29eu)); n=7; break;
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
        case 0x4584: NEED(rd(b,(uint16_t)(0x22ffu+c.y),&c.a) && c.a==count);
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x4587: NEED(wr(b,0x459e,c.a)); c.pc+=3; n=5; break;
        case 0x458a: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x458b: c.p|=1u; ++c.pc; n=2; break;
        case 0x458c: adc(&c,(uint8_t)~2u); c.pc+=2; n=2; break;
        case 0x458e: NEED(wr(b,0x459a,c.a)); c.pc+=3; n=5; break;
        case 0x4591: NEED(rd(b,0x20d6,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x4593: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x4594: NEED(rd(b,0x459e,&v) && v==count);
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0x4597: NEED(wr(b,0x20d6,c.a)); c.pc+=2; n=4; break;
        case 0x4599: {
            uint8_t src,len,offset;
            NEED(rd(b,0x459a,&src) && rd(b,0x459e,&len) && len==(square_23?3u:alt6?6u:(alt || slot)?1u:loop?3u:2u) &&
                 rd(b,0x20d6,&offset) && src==(uint8_t)(offset+(square_23?2u:alt6?5u:(alt || slot)?0u:loop?2u:1u)) &&
                 offset<=(alt6?0xf7u:0xfcu) && push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
            for(unsigned i=0;i<(square_23?3u:alt6?6u:(alt || slot)?1u:loop?3u:2u);i++)
                NEED(rd(b,(uint16_t)(0x2300u+src-i),&v) &&
                     wr(b,(uint16_t)(0x20bbu-i),v));
            NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
            c.pc+=7; n=square_23?35u:alt6?53u:(alt || slot)?23u:loop?35u:29u; break;
        }
        case 0x45a0: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0x45a2: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x45a4: NEED(rts(b,&c) && c.pc==(square_23?0x5043u:rectangle?0x4628u:draw?0xdb58u:slot?0xdafcu:loop?0xdbf1u:0x4628u)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner && f.target==0x4e31u &&
        f.next_pc==0xdc68u && f.external_resume_pc==0xd9d2u &&
        (c.pc==0xba0fu || c.pc==0xba11u)) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_extent_empty_owns(b,&c));
        if(c.pc==0xba0fu) { c.a=6; nz(&c,c.a); c.pc+=2; n=2; }
        else { c.pc=0x59a5; n=4; }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0x4e31u &&
        f.next_pc==0xdc68u && f.external_resume_pc==0xd9d2u &&
        c.pc>=0xb9deu && c.pc<=0xba06u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             us_upload_post_step(b,&c,&n));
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
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0x4e31u &&
        f.next_pc==0xdc68u && f.external_resume_pc==0xd9d2u && c.pc==0xb9dcu) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_extent_bitmap_owns(b,&c) &&
             match(b,0xb9dc,(const uint8_t[]){0x44,0x46},2) &&
             upload_bsr(b,&c,0xba24u)); n=8;
    } else if(s->wrapper_pc==0x45e3u && f.target==0x4e31u && f.inner &&
        f.next_pc==0xdc68u && f.external_resume_pc==0xd9d2u &&
        c.pc>=0xba24u && c.pc<=0xbaccu) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu);
        if(c.pc<=0xba4fu) NEED(us_upload_pixel_step(b,&c,&n));
        else if(c.pc<=0xba87u) NEED(us_upload_pixel_loop_step(b,&c,&n));
        else NEED(us_upload_pixel_mask_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        c.pc>=0xba24u && c.pc<=0xbaccu) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u);
        if(c.pc<=0xba4fu) NEED(us_upload_pixel_step(b,&c,&n));
        else if(c.pc<=0xba87u) NEED(us_upload_pixel_loop_step(b,&c,&n));
        else NEED(us_upload_pixel_mask_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.target==0x4e31u &&
        f.next_pc==0xdc68u && f.external_resume_pc==0xd9d2u &&
        c.pc>=0xb9c9u && c.pc<=0xb9d5u) {
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             theron_v1_startup_4e44_row_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.target==0xdb5fu &&
        ((c.pc>=0xb9c9u && c.pc<=0xb9dcu) ||
         (c.pc>=0xb962u && c.pc<=0xb9a2u) || (c.pc>=0xb92cu && c.pc<=0xb945u))) {
        NEED(f.active && !f.inner && f.saved_mpr==0x69u &&
             us_upload_row_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && (f.target==0xdb5fu || (f.inner && f.target==0x4e31u)) &&
        ((c.pc>=0xb9adu && c.pc<=0xb9c6u) || (c.pc>=0xb946u && c.pc<=0xb961u))) {
        bool rect=c.pc>=0xb946u && c.pc<=0xb961u;
        unsigned depth=rect?6u:4u;
        const uint8_t frame[]={0x27,0x46,0x69,0xdb,0x40};
        if(f.inner) {
            NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
                 theron_v1_startup_extent_bitmap_owns(b,&c) &&
                 match(b,0xb9ad,us_upload_body,sizeof us_upload_body) &&
                 match(b,0xb946,us_upload_rect,sizeof us_upload_rect));
        } else {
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
        }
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
                if(c.p&2u) { NEED(f.inner); c.pc=0xba08u; n=4; }
                else { c.pc+=2; n=2; } break;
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
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc>=0xda0eu && c.pc<=0xda1du) {
        const uint8_t frame[]={0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==(c.pc==0xda0eu?0xf2u:0xf0u) &&
             match(b,0xda0e,us_visibility_loop_body,sizeof us_visibility_loop_body));
        unsigned pos=c.pc==0xda0eu?0x21f3u:0x21f1u;
        if(c.pc!=0xda0eu) {
            NEED(rd(b,(uint16_t)pos,&lo) && lo==0x7du && rd(b,(uint16_t)(pos+1u),&hi) && hi==0x45u);
            pos+=2u;
        }
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=2u) NEED(rd(b,(uint16_t)(pos+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xda0e: NEED(call(b,&c,0x4540u)); n=7; break;
        case 0xda12: NEED(wr(b,0x20bb,c.x)); c.pc+=2; n=4; break;
        case 0xda14: NEED(rd(b,(uint16_t)(0x2970u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xda17: NEED(wr(b,0x20b9,c.a)); c.pc+=2; n=4; break;
        case 0xda19: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xda1b: c.pc=(c.p&2u)?0xda1du:0xda1eu; n=(c.p&2u)?2:4; break;
        case 0xda1d: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0xda1eu && c.pc<=0xda27u) ||
                              (c.pc>=0x5b99u && c.pc<=0x5ba4u))) {
        bool child=c.pc>=0x5b99u && c.pc<=0x5ba4u;
        bool draw_leaf=child && c.sp==0xe9u;
        bool render=child && c.sp==0xebu;
        const uint8_t frame[]={0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && b->mpr[2]==0x68u &&
             c.sp==(draw_leaf?0xe9u:render?0xebu:child?0xeeu:0xf0u) &&
             match(b,0xda1e,us_visibility_slot_test,sizeof us_visibility_slot_test) &&
             match(b,0x5b99,us_visibility_slot_predicate,sizeof us_visibility_slot_predicate));
        if(draw_leaf) {
            NEED(match(b,0xd6c4,us_visibility_draw_result,sizeof us_visibility_draw_result) &&
                 rd(b,0x21ea,&lo) && lo==0xc6u && rd(b,0x21eb,&hi) && hi==0xd6u &&
                 rd(b,0x21ec,&lo) && lo==0x7du && rd(b,0x21ed,&hi) && hi==0x45u &&
                 rd(b,0x21ee,&lo) && lo==0x57u && rd(b,0x21ef,&hi) && hi==0xdbu);
        } else if(render) {
            NEED(match(b,0xd6a1,us_visibility_draw_predicate,sizeof us_visibility_draw_predicate) &&
                 rd(b,0x21ec,&lo) && lo==0xa4u && rd(b,0x21ed,&hi) && hi==0xd6u &&
                 rd(b,0x21ee,&v) && v==c.x &&
                 rd(b,0x21ef,&lo) && lo==0x70u && rd(b,0x21f0,&hi) && hi==0xdbu);
        } else if(child) {
            NEED(rd(b,0x21efu,&lo) && lo==0x20u && rd(b,0x21f0u,&hi) && hi==0xdau);
        }
        NEED(rd(b,0x21f1,&lo) && lo==0x7du && rd(b,0x21f2,&hi) && hi==0x45u);
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=2u) NEED(rd(b,(uint16_t)(0x21f3u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xda1e: NEED(call(b,&c,0x5b99u)); n=7; break;
        case 0x5b99: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5b9a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5b9b: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5b9c:
            NEED(rd(b,0x20db,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0x5b9e: c.pc=(c.p&2u)?0x5ba0u:0x5ba3u; n=(c.p&2u)?2:4; break;
        case 0x5ba0: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5ba3: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
        case 0x5ba2: case 0x5ba4: NEED(rts(b,&c) && c.pc==(draw_leaf?0xd6c7u:render?0xd6a5u:0xda21u)); n=7; break;
        case 0xda21: NEED(wr(b,0x20ba,c.a)); c.pc+=2; n=4; break;
        case 0xda23: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xda25: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xda27: c.pc=(c.p&2u)?0xda6eu:0xda29u; n=(c.p&2u)?4:2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0xda29u && c.pc<=0xda34u) ||
                             c.pc==0xda57u || (c.pc>=0xda6eu && c.pc<=0xda8du))) {
        const uint8_t frame[]={0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xf0u &&
             match(b,0xda29,us_visibility_slot_nonempty,sizeof us_visibility_slot_nonempty) &&
             match(b,0xda57,us_visibility_slot_empty,sizeof us_visibility_slot_empty) &&
             match(b,0xda6e,us_visibility_slot_tail,sizeof us_visibility_slot_tail));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u) NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xda29: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xda2b: case 0xda6e:
            NEED(rd(b,(uint16_t)(0x2978u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xda2e: case 0xda71:
            NEED(rd(b,(uint16_t)(0x297cu+c.x),&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xda31: c.pc=(c.p&2u)?0xda57u:0xda33u; n=(c.p&2u)?4:2; break;
        case 0xda33: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xda57: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xda74: c.pc=(c.p&2u)?0xda76u:0xda79u; n=(c.p&2u)?2:4; break;
        case 0xda76: c.pc=0xdbe2u; n=4; break;
        case 0xda79: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xda7b: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xda7d: c.pc=(c.p&2u)?0xdaf1u:0xda7fu; n=(c.p&2u)?4:2; break;
        case 0xda7f: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xda81: NEED(rd(b,0x2df4,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=3; n=5; break;
        case 0xda84: c.pc=(c.p&2u)?0xda86u:0xda8au; n=(c.p&2u)?2:4; break;
        case 0xda86: case 0xda8a:
            c.y=c.pc==0xda86u?0xb0u:0x40u; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0xda88: c.pc=0xda8cu; n=4; break;
        case 0xda8c: NEED(wr(b,0x2009,c.y)); c.pc+=2; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0xd6a1u && c.pc<=0xd6aeu) ||
                              (c.pc>=0xdb6eu && c.pc<=0xdb9du))) {
        bool local=c.pc>=0xd6a1u && c.pc<=0xd6aeu;
        bool saved=local && c.pc>=0xd6a2u && c.pc<=0xd6adu;
        const uint8_t frame[]={0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && match(b,0xd6a1,us_visibility_draw_predicate,sizeof us_visibility_draw_predicate) &&
             match(b,0xdb6e,us_visibility_draw_tail,sizeof us_visibility_draw_tail));
        if(local) {
            NEED(c.sp==(saved?0xedu:0xeeu) && rd(b,0x21ef,&lo) && lo==0x70u &&
                 rd(b,0x21f0,&hi) && hi==0xdbu);
        } else NEED(c.sp==0xf0u);
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u) NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xdb6e: NEED(call(b,&c,0xd6a1u)); n=7; break;
        case 0xd6a1: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd6a2: NEED(call(b,&c,0x5b99u)); n=7; break;
        case 0xd6a5: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xd6a6: c.pc=(c.p&2u)?0xd6adu:0xd6a8u; n=(c.p&2u)?4:2; break;
        case 0xd6ad: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xd6ae: NEED(rts(b,&c) && c.pc==0xdb71u); n=7; break;
        case 0xdb71: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdb73: c.a|=0x40u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb75: NEED(wr(b,0x20b9,c.a)); c.pc+=2; n=4; break;
        case 0xdb77: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdb79: case 0xdb89:
            NEED(rd(b,(uint16_t)((c.pc==0xdb79u?0x2948u:0x2944u)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdb7c: case 0xdb8c: c.p|=1u; ++c.pc; n=2; break;
        case 0xdb7d: case 0xdb8d:
            NEED(rd(b,0x203f,&v)); adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xdb7f: case 0xdb8f: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb81: NEED(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
        case 0xdb83: case 0xdb98: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdb85: case 0xdb9a:
            c.a&=c.pc==0xdb85u?4u:8u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb87: c.pc=(c.p&2u)?0xdb98u:0xdb89u; n=(c.p&2u)?4:2; break;
        case 0xdb91: NEED(rd(b,0x208a,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xdb9c: c.pc=(c.p&2u)?0xdbc6u:0xdb9eu; n=(c.p&2u)?4:2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0xd7a8u && c.pc<=0xd7d1u) ||
                              (c.pc>=0x43c2u && c.pc<=0x43c7u) ||
                              (c.pc>=0x44edu && c.pc<=0x44f6u &&
                               pair_eq(b,0x21ea,0xafu) && pair_eq(b,0x21eb,0xd7u)))) {
        bool status=c.pc>=0x43c2u && c.pc<=0x43c7u;
        bool mapper=c.pc>=0x44edu && c.pc<=0x44f6u;
        unsigned pushed=mapper?(c.pc==0x44eeu || c.pc==0x44f5u?1u:
                                c.pc>=0x44efu && c.pc<=0x44f4u?2u:0u):0u;
        const uint8_t frame[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,
            0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && b->mpr[2]==0x68u &&
             match(b,0xd7a8,us_visibility_draw_transfer,sizeof us_visibility_draw_transfer) &&
             match(b,0x43c2,us_visibility_draw_status,sizeof us_visibility_draw_status) &&
             match(b,0x44ed,us_pair_mapper,sizeof us_pair_mapper));
        NEED(c.sp==(status?0xe9u:mapper?(uint8_t)(0xe9u-pushed):0xebu));
        if(status || mapper) {
            uint16_t ret=status?0xd7aau:0xd7afu;
            NEED(rd(b,0x21ea,&lo) && lo==(uint8_t)ret && rd(b,0x21eb,&hi) && hi==(ret>>8));
        }
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u && i!=9u) NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd7a8: NEED(call(b,&c,0x43c2u)); n=7; break;
        case 0x43c2: NEED(rd(b,0x27a1,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x43c5: NEED(wr(b,0x2007,c.a)); c.pc+=2; n=4; break;
        case 0x43c7: NEED(rts(b,&c) && c.pc==0xd7abu); n=7; break;
        case 0xd7ab: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd7ad: NEED(call(b,&c,0x44edu)); n=7; break;
        case 0x44ed: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 0x44ee: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x44f0: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x44f2: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 0x44f4: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x44f5: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 0x44f6: NEED(rts(b,&c) && c.pc==0xd7b0u); n=7; break;
        case 0xd7b0: NEED(rd(b,0x20b7,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xd7b2: case 0xd7bf:
            NEED(rd(b,(uint16_t)((c.pc==0xd7b2u?0x772cu:0x775au)+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd7b5: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd7b6: case 0xd7bc: case 0xd7c5: case 0xd7cb: {
            uint16_t addr=c.pc==0xd7b6u?0xd7d5u:c.pc==0xd7bcu?0xd7d6u:
                          c.pc==0xd7c5u?0xd7d7u:0xd7d8u;
            NEED(wr(b,addr,c.a)); c.pc+=3; n=5; break;
        }
        case 0xd7b9: case 0xd7c8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd7ba: case 0xd7c9: adc(&c,0x11); c.pc+=2; n=2; break;
        case 0xd7c2: c.p|=1u; ++c.pc; n=2; break;
        case 0xd7c3: adc(&c,(uint8_t)~0x29u); c.pc+=2; n=2; break;
        case 0xd7ce: NEED(rd(b,0x20b5,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd7d0: c.pc=(c.p&0x80u)?0xd7dau:0xd7d2u; n=(c.p&0x80u)?4:2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0x5bc8u && c.pc<=0x5c00u) ||
                              c.pc==0x5c72u || c.pc==0x5c74u)) {
        NEED(f.active && f.saved_mpr==0x69u && us_inline_pair_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0x53f1u && c.pc<=0x5460u) ||
                              (c.pc>=0x5111u && c.pc<=0x5117u) ||
                              (c.pc>=0x44edu && c.pc<=0x44f6u))) {
        NEED(f.active && f.saved_mpr==0x69u && us_inline_pair_child_step(b,&c,&n));
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && (c.pc==0xd7deu || c.pc==0xd7e1u || c.pc==0xd7e3u)) {
        const uint8_t frame[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,
            0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        const uint8_t child[]={0x20,0x40,0x45,0x03};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && b->mpr[2]==0x68u && c.sp==0xebu &&
             match(b,0xd7da,us_visibility_draw_out,sizeof us_visibility_draw_out) &&
             match(b,0x5cce,child,sizeof child));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u && i!=9u) NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd7de:
            NEED(call(b,&c,0x5cceu)); n=7;
            f.external_resume_pc=0xd7e1u; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd7e1: NEED(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd7e3: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && (c.pc==0xd75du || (c.pc>=0xd760u && c.pc<=0xd7a6u) ||
                              (c.pc>=0xd7dau && c.pc<=0xd7dcu))) {
        const uint8_t frame[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xebu &&
             match(b,0xd75d,us_visibility_draw_follow,sizeof us_visibility_draw_follow) &&
             match(b,0xd78c,us_visibility_draw_finish,sizeof us_visibility_draw_finish) &&
             match(b,0xd7da,us_visibility_draw_out,sizeof us_visibility_draw_out));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u && i!=9u) NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd75d: NEED(call(b,&c,0x5be6u)); n=7; break;
        case 0xd760: NEED(wr(b,0x20b6,c.a)); c.pc+=2; n=4; break;
        case 0xd762: NEED(rd(b,0x20b9,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd764: c.pc=(c.p&2u)?0xd776u:0xd766u; n=(c.p&2u)?4:2; break;
        case 0xd766: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd768: c.p=(uint8_t)((c.p&~1u)|(c.x>=1u)); nz(&c,(uint8_t)(c.x-1u)); c.pc+=2; n=2; break;
        case 0xd76a: c.pc=(c.p&2u)?0xd76cu:0xd776u; n=(c.p&2u)?2:4; break;
        case 0xd76c: case 0xd770:
            v=c.pc==0xd76cu?0x3eu:0x0eu; c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=2; break;
        case 0xd76e: case 0xd772: {
            bool take=c.pc==0xd76eu?!!(c.p&2u):!(c.p&2u);
            c.pc=take?(c.pc==0xd76eu?0xd774u:0xd776u):c.pc+2u; n=take?4:2; break;
        }
        case 0xd774: NEED(rd(b,0x20b6,&v)); ++v; NEED(wr(b,0x20b6,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xd776: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd778: NEED(rd(b,0x20bb,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xd77a: c.pc=(c.p&1u)?0xd77cu:0xd78cu; n=(c.p&1u)?2:4; break;
        case 0xd77c: NEED(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd77e: NEED(rd(b,0x20bb,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xd780: NEED(rd(b,(uint16_t)(0xd7e4u+c.y),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd783: NEED(rd(b,(uint16_t)(0x2974u+c.x),&v)); c.a&=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd786: c.pc=(c.p&2u)?0xd78cu:0xd788u; n=(c.p&2u)?4:2; break;
        case 0xd788: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd78a: NEED(wr(b,0x20b5,c.a)); c.pc+=2; n=4; break;
        case 0xd78c: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd78e: c.p=(uint8_t)((c.p&~1u)|(c.a>=1u)); nz(&c,(uint8_t)(c.a-1u)); c.pc+=2; n=2; break;
        case 0xd790: c.pc=(c.p&2u)?0xd792u:0xd7a4u; n=(c.p&2u)?2:4; break;
        case 0xd792: NEED(rd(b,0x20b5,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd794: c.pc=(c.p&0x80u)?0xd796u:0xd798u; n=(c.p&0x80u)?2:4; break;
        case 0xd796: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd798: NEED(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd79a: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd79b: NEED(rd(b,0x2e1d,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=3; n=5; break;
        case 0xd79e: c.pc=(c.p&2u)?0xd7a0u:0xd7a2u; n=(c.p&2u)?2:4; break;
        case 0xd7a0: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd7a2: NEED(wr(b,0x20b5,c.a)); c.pc+=2; n=4; break;
        case 0xd7a4: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd7a6: c.pc=(c.p&2u)?0xd7dau:0xd7a8u; n=(c.p&2u)?4:2; break;
        case 0xd7da: NEED(rd(b,0x20b7,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd7dc: NEED(rd(b,0x20b6,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && (c.pc==0xd70au || (c.pc>=0x5b8fu && c.pc<=0x5b98u) ||
                              (c.pc>=0xd70du && c.pc<=0xd75bu))) {
        bool leaf=c.pc>=0x5b8fu && c.pc<=0x5b98u;
        const uint8_t frame[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && b->mpr[2]==0x68u && c.sp==(leaf?0xe9u:0xebu) &&
             match(b,0xd70a,us_visibility_draw_projection,sizeof us_visibility_draw_projection) &&
             match(b,0xd717,us_visibility_draw_bounds,sizeof us_visibility_draw_bounds) &&
             match(b,0x5b8f,us_inline_slot+(0x5b8f-0x5b62),10));
        if(leaf) NEED(rd(b,0x21ea,&lo) && lo==0x0cu && rd(b,0x21eb,&hi) && hi==0xd7u);
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u && i!=9u) NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd70a: NEED(call(b,&c,0x5b8fu)); n=7; break;
        case 0x5b8f: case 0x5b90:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5b91: NEED(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
        case 0x5b93: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5b94: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x5b95: NEED(rd(b,0x208a,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x5b97: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5b98: NEED(rts(b,&c) && c.pc==0xd70du); n=7; break;
        case 0xd70d: case 0xd712:
            NEED(rd(b,(uint16_t)((c.pc==0xd70du?0x2c0cu:0x2c84u)+c.y),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd710: case 0xd715:
            NEED(wr(b,c.pc==0xd710u?0x2036u:0x2037u,c.a)); c.pc+=2; n=4; break;
        case 0xd717: case 0xd71d:
            NEED(rd(b,c.pc==0xd717u?0x2036u:0x2037u,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd719: case 0xd71f:
            c.p=(uint8_t)((c.p&~1u)|(c.a==0xffu)); nz(&c,(uint8_t)(c.a-0xffu)); c.pc+=2; n=2; break;
        case 0xd71b: case 0xd721:
            c.pc=(c.p&2u)?(c.pc==0xd71bu?0xd71du:0xd723u):0xd75du;
            n=(c.p&2u)?2:4; break;
        case 0xd723: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd725: case 0xd745: case 0xd749: {
            unsigned imm=c.pc==0xd725u?0u:c.pc==0xd745u?10u:14u;
            NEED(c.pc==0xd725u?rd(b,0x20bb,&v):(v=(uint8_t)imm,true));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=c.pc==0xd727u?4:2; break;
        }
        case 0xd727: case 0xd747: case 0xd74b: {
            bool take=c.pc==0xd74bu?(c.p&1u)!=0:(c.p&1u)==0;
            uint16_t dest=c.pc==0xd727u?0xd743u:0xd757u;
            c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
        }
        case 0xd729: case 0xd743: NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd72b: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd72c: case 0xd750: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd72d: case 0xd751: adc(&c,c.pc==0xd72du?0x64u:0x60u); c.pc+=2; n=2; break;
        case 0xd72f: case 0xd753: case 0xd759:
            NEED(wr(b,0x20b6,c.a)); c.pc+=2; n=4; break;
        case 0xd731: NEED(rd(b,0x20bb,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xd733: NEED(rd(b,(uint16_t)(0xd7e4u+c.y),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd736: NEED(rd(b,(uint16_t)(0x2974u+c.x),&v)); c.a&=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd739: c.pc=(c.p&2u)?0xd741u:0xd73bu; n=(c.p&2u)?4:2; break;
        case 0xd73b: NEED(rd(b,0x20b6,&v)); ++v; NEED(wr(b,0x20b6,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xd73d: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd73f: NEED(wr(b,0x20b5,c.a)); c.pc+=2; n=4; break;
        case 0xd741: c.pc=0xd75bu; n=4; break;
        case 0xd74d: c.p|=1u; ++c.pc; n=2; break;
        case 0xd74e: adc(&c,(uint8_t)~0x0au); c.pc+=2; n=2; break;
        case 0xd755: case 0xd75b: c.pc=c.pc==0xd755u?0xd75bu:0xd78cu; n=4; break;
        case 0xd757: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc>=0xd6deu && c.pc<=0xd709u) {
        const uint8_t frame[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xebu &&
             match(b,0xd6de,us_visibility_draw_extent,sizeof us_visibility_draw_extent));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u && i!=9u) NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd6de: NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd6e0: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd6e1: case 0xd6e8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd6e2: NEED(rd(b,0x20bb,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xd6e4: c.pc=0xd6ebu; n=4; break;
        case 0xd6e6: case 0xd6ed: case 0xd6f3: case 0xd708:
            NEED(rd(b,0x20bb,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd6e9: adc(&c,8u); c.pc+=2; n=2; break;
        case 0xd6eb: NEED(wr(b,0x20b7,c.a)); c.pc+=2; n=4; break;
        case 0xd6ef: c.p=(uint8_t)((c.p&~1u)|(c.a>=0x1eu));
            nz(&c,(uint8_t)(c.a-0x1eu)); c.pc+=2; n=2; break;
        case 0xd6f1: c.pc=(c.p&1u)?0xd6f3u:0xd706u; n=(c.p&1u)?2:4; break;
        case 0xd6f5: c.p|=1u; ++c.pc; n=2; break;
        case 0xd6f6: adc(&c,(uint8_t)~0x1eu); c.pc+=2; n=2; break;
        case 0xd6f8: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd6f9: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd6fa: case 0xd6ff:
            NEED(rd(b,(uint16_t)((c.pc==0xd6fau?0x2e0bu:0x2e0cu)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd6fd: case 0xd702:
            NEED(wr(b,c.pc==0xd6fdu?0x2036u:0x2037u,c.a)); c.pc+=2; n=4; break;
        case 0xd704: c.pc=0xd717u; n=4; break;
        case 0xd706: NEED(rd(b,0x20ba,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc>=0xd6c4u && c.pc<=0xd6ddu) {
        const uint8_t frame[]={0x7d,0x45,0x57,0xdb,0,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xebu &&
             match(b,0xd6c4,us_visibility_draw_result,sizeof us_visibility_draw_result));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u && i!=9u) NEED(rd(b,(uint16_t)(0x21ecu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd6c4: NEED(call(b,&c,0x5b99u)); n=7; break;
        case 0xd6c7: NEED(wr(b,0x20b8,c.y)); c.pc+=2; n=4; break;
        case 0xd6c9: NEED(wr(b,0x20b9,c.a)); c.pc+=2; n=4; break;
        case 0xd6cb: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd6cd: c.pc=(c.p&2u)?0xd6cfu:0xd6e6u; n=(c.p&2u)?2:4; break;
        case 0xd6cf: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd6d1:
            NEED(rd(b,0x20bb,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xd6d3: c.pc=(c.p&1u)?0xd6d6u:0xd6d5u; n=(c.p&1u)?4:2; break;
        case 0xd6d6: NEED(rd(b,0x2dfa,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd6d9:
            NEED(rd(b,0x20b8,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xd6db: c.pc=(c.p&2u)?0xd6ddu:0xd6deu; n=(c.p&2u)?2:4; break;
        case 0xd6d5: case 0xd6dd: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && (c.pc==0xd6afu || (c.pc>=0xd6b3u && c.pc<=0xd6c3u) ||
                              (c.pc>=0xdb55u && c.pc<=0xdb66u))) {
        bool local=c.pc>=0xd6afu && c.pc<=0xd6c3u;
        const uint8_t frame[]={0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && match(b,0xd6af,us_visibility_draw_copy,sizeof us_visibility_draw_copy) &&
             match(b,0xdb55,us_visibility_draw_counter,sizeof us_visibility_draw_counter));
        if(local) {
            NEED(c.sp==(c.pc==0xd6afu?0xedu:0xebu) &&
                 (c.pc==0xd6afu || (rd(b,0x21ec,&lo) && lo==0x7du && rd(b,0x21ed,&hi) && hi==0x45u)) &&
                 rd(b,0x21ee,&lo) && lo==0x57u && rd(b,0x21ef,&hi) && hi==0xdbu &&
                 rd(b,0x21f0,&v));
        } else NEED(c.sp==((c.pc==0xdb55u || c.pc==0xdb58u)?0xefu:0xf0u));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u) NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd6af: NEED(call(b,&c,0x4540u)); n=7; break;
        case 0xd6b3: NEED(wr(b,0x20bb,c.a)); c.pc+=2; n=4; break;
        case 0xd6b5: NEED(wr(b,0x20ba,c.x)); c.pc+=2; n=4; break;
        case 0xd6b7: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd6b9: NEED(wr(b,0x20b5,c.a)); c.pc+=2; n=4; break;
        case 0xd6bb: NEED(rd(b,(uint16_t)(0x2978u+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd6be: NEED(rd(b,(uint16_t)(0x297cu+c.x),&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd6c1: c.pc=(c.p&2u)?0xd6c3u:0xd6c4u; n=(c.p&2u)?2:4; break;
        case 0xd6c3: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        case 0xdb55: NEED(call(b,&c,0xd6afu)); n=7; break;
        case 0xdb58: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0xdb59: c.p|=1u; ++c.pc; n=2; break;
        case 0xdb5a: adc(&c,(uint8_t)~1u); c.pc+=2; n=2; break;
        case 0xdb5c: c.pc=(c.p&1u)?0xdb52u:0xdb5eu; n=(c.p&1u)?4:2; break;
        case 0xdb5e: NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdb60: c.pc=(c.p&2u)?0xdb68u:0xdb62u; n=(c.p&2u)?4:2; break;
        case 0xdb62: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdb64: c.a|=0x40u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb66: NEED(wr(b,0x20b9,c.a)); c.pc+=2; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && ((c.pc>=0xd9d7u && c.pc<=0xd9ecu))) {
        bool saved=c.pc>=0xd9e6u;
        const uint8_t frame[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,
            0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==(saved?0xe9u:0xeau) &&
             match(b,0xd9d7,us_visibility_extent_helper,sizeof us_visibility_extent_helper) &&
             match(b,0xd978,us_visibility_slot_extent,sizeof us_visibility_slot_extent));
        unsigned pos=(unsigned)c.sp+(saved?2u:1u);
        NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)pos),&lo) &&
             rd(b,(uint16_t)(0x2100u|(uint8_t)(pos+1u)),&hi) && hi==0xd9u &&
             (lo==0x8bu || lo==0xa1u || lo==0xc9u));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=8u) NEED(rd(b,(uint16_t)(0x21edu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd9d7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd9d8: NEED(rd(b,0x20bb,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xd9da: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd9db: case 0xd9e0:
            NEED(rd(b,(uint16_t)((c.pc==0xd9dbu?0x2978u:0x297cu)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd9de: case 0xd9e3:
            NEED(wr(b,c.pc==0xd9deu?0x2014u:0x2015u,c.a)); c.pc+=2; n=4; break;
        case 0xd9e5: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd9e6: c.a=0x19u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd9e8: NEED(wr(b,0x2016,c.a)); c.pc+=2; n=4; break;
        case 0xd9ea: NEED(wr(b,0x2017,0)); c.pc+=2; n=4; break;
        case 0xd9ec:
            NEED(call(b,&c,0x59bbu)); n=7;
            f.external_resume_pc=0xd9efu; result=THERON_MAIN_INIT_FAR_CHILD; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc>=0xd978u && c.pc<=0xd9a7u) {
        const uint8_t frame[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xecu &&
             match(b,0xd978,us_visibility_slot_extent,sizeof us_visibility_slot_extent));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=8u) NEED(rd(b,(uint16_t)(0x21edu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd978: NEED(wr(b,0x20bb,c.x)); c.pc+=2; n=4; break;
        case 0xd97a: case 0xd98f: case 0xd9a5:
            NEED(wr(b,c.pc==0xd97au?0x28b4u:c.pc==0xd98fu?0x28b5u:0x28b6u,0));
            c.pc+=3; n=5; break;
        case 0xd97d: case 0xd982: case 0xd992: case 0xd997:
            c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd97f: case 0xd994:
            NEED(rd(b,(uint16_t)((c.pc==0xd97fu?0x2978u:0x2988u)+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xd984: case 0xd999:
            NEED(rd(b,(uint16_t)((c.pc==0xd984u?0x297cu:0x298cu)+c.x),&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xd987: case 0xd99c:
            if(c.p&1u) { c.pc=c.pc==0xd987u?0xd98fu:0xd9a5u; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd989: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
        case 0xd98a: case 0xd9a0: {
            uint16_t ret=(uint16_t)(c.pc+1u);
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0xd9d7u; n=8; break;
        }
        case 0xd98c: case 0xd9a2:
            NEED(wr(b,c.pc==0xd98cu?0x28b4u:0x28b5u,c.a)); c.pc+=3; n=5; break;
        case 0xd99e: c.a=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc>=0xd9a8u && c.pc<=0xd9d6u) {
        static const uint8_t third[]={0xa9,0x00,0xdd,0x98,0x29,0xa9,0x00,
            0xfd,0x9c,0x29,0xb0,0x19,0xbd,0xa0,0x29,0xdd,0x98,0x29,
            0xbd,0xa4,0x29,0xfd,0x9c,0x29,0xb0,0x04,0xa9,0x19,0x80,
            0x04,0xa9,0x20,0x44,0x0d,0x8d,0xb6,0x28,0xa9,0x04,
            0x20,0xe3,0x45,0x31,0x0e,0xa6,0xbb,0x60};
        const uint8_t frame[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,
            0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
            b->mpr[6]==0x6au && c.sp==0xec && match(b,0xd9a8,third,sizeof third));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=8u) NEED(rd(b,(uint16_t)(0x21edu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd9a8: case 0xd9ad: c.a=0; nz(&c,0); c.pc+=2; n=2; break;
        case 0xd9aa: case 0xd9af: case 0xd9b7: case 0xd9bd: {
            uint16_t addr=c.pc==0xd9aa?0x2998u:0x299cu;
            NEED(rd(b,(uint16_t)(addr+c.x),&v));
            if(c.pc==0xd9af || c.pc==0xd9bd) {
                unsigned borrow=(c.p&1u)?0u:1u;
                uint8_t old=c.a, res=(uint8_t)(old-v-borrow);
                c.p=(uint8_t)((c.p&~0x41u)|((unsigned)old>=(unsigned)v+borrow?1u:0u)|
                    (((old^v)&(old^res)&0x80u)?0x40u:0u)); c.a=res;
            } else {
                c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            }
            nz(&c,c.pc==0xd9aa || c.pc==0xd9b7?(uint8_t)(c.a-v):c.a);
            c.pc+=3; n=5; break;
        }
        case 0xd9b2: c.pc=(c.p&1u)?0xd9cdu:0xd9b4u; n=(c.p&1u)?4:2; break;
        case 0xd9b4: case 0xd9ba:
            NEED(rd(b,(uint16_t)((c.pc==0xd9b4u?0x29a0u:0x29a4u)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd9c0: c.pc=(c.p&1u)?0xd9c6u:0xd9c2u; n=(c.p&1u)?4:2; break;
        case 0xd9c2: case 0xd9c6:
            c.a=c.pc==0xd9c2u?0x19u:0x20u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd9c4: c.pc=0xd9cau; n=4; break;
        case 0xd9c8: {
            uint16_t ret=0xd9c9u;
            NEED(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
            c.pc=0xd9d7u; n=8; break;
        }
        case 0xd9ca: NEED(wr(b,0x28b6,c.a)); c.pc+=3; n=5; break;
        case 0xd9cd: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd9d4: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd9d6: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        case 0xd9cf:
            NEED(f.external_resume_pc!=0xd9d2u && call(b,&c,0x45e3u));
            /* Preserve the enclosing $DBE8 frame across the far call. */
            f.external_resume_pc=0xd9d2u; n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc==0xd974u) {
        const uint8_t frame[]={0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xeeu &&
             match(b,0xd974,(const uint8_t[]){0x20,0x40,0x45,0x01,0x86,0xbb},6));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=6u) NEED(rd(b,(uint16_t)(0x21efu+i),&v) && v==frame[i]);
        NEED(call(b,&c,0x4540u)); n=7;
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && (c.pc==0xda8eu ||
         (c.pc>=0xdaf1u && c.pc<=0xdaf9u) ||
         (c.pc>=0xdb44u && c.pc<=0xdb54u) ||
         (c.pc>=0xdb68u && c.pc<=0xdb6cu) ||
         (c.pc>=0xdbe2u && c.pc<=0xdbe7u))) {
        const uint8_t frame[]={0x7d,0x45,0xf0,0xdb,0,0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xf0u &&
             match(b,0xda8e,us_visibility_slot_draw,sizeof us_visibility_slot_draw) &&
             match(b,0xdaf1,us_visibility_slot_flags,sizeof us_visibility_slot_flags) &&
             match(b,0xdb44,us_visibility_slot_draw_flags,sizeof us_visibility_slot_draw_flags) &&
             match(b,0xdbe2,us_visibility_slot_clear,sizeof us_visibility_slot_clear) &&
             match(b,0xdb68,us_visibility_slot_flags_tail,sizeof us_visibility_slot_flags_tail));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u) NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xda8e: NEED(call(b,&c,0x5d99u)); n=7; break;
        case 0xdaf1: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdaf3: c.a&=2u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdaf5: c.pc=(c.p&2u)?0xdb44u:0xdaf7u; n=(c.p&2u)?4:2; break;
        case 0xdaf7: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdaf9: NEED(call(b,&c,0xd974u)); n=7; break;
        case 0xdb44: NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdb46: c.a&=0x20u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb48: c.pc=(c.p&2u)?0xdb68u:0xdb4au; n=(c.p&2u)?4:2; break;
        case 0xdb4a: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb4c: NEED(rd(b,0x20ba,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xdb4e: c.pc=(c.p&2u)?0xdb52u:0xdb50u; n=(c.p&2u)?4:2; break;
        case 0xdb50: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb52: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdb54: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0xdb68: NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdb6a: c.pc=(c.p&2u)?0xdb77u:0xdb6cu; n=(c.p&2u)?4:2; break;
        case 0xdb6c: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdbe2: NEED(rd(b,0x20bb,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdbe4: NEED(wr(b,(uint16_t)(0x2970u+c.x),0)); c.pc+=3; n=5; break;
        case 0xdbe7: NEED(rts(b,&c) && c.pc==0x457eu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
        f.target==0xdbe8u && f.next_pc==0xdc68u &&
        (c.pc==0xdafcu || c.pc==0xdafeu)) {
        const uint8_t frame[]={0x7d,0x45,0xf0,0xdb,0,0x27,0x46,
            0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xf0u &&
             match(b,0xdafc,(const uint8_t[]){0xa5,0xba,0xf0,0x44,0xa0,0x01},6));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u) NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        if(c.pc==0xdafcu) {
            NEED(rd(b,0x20ba,&c.a)); nz(&c,c.a); c.pc+=2; n=4;
        } else {
            c.pc=(c.p&2u)?0xdb44u:0xdb00u; n=(c.p&2u)?4:2;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && f.inner &&
        f.target==0xdbe8u && f.next_pc==0xdc68u &&
        (c.pc==0xdbc6u || c.pc==0xdbc8u || c.pc==0xdbcau)) {
        const uint8_t frame[]={0x7d,0x45,0xf0,0xdb,0,0x27,0x46,
            0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && c.sp==0xf0u &&
             match(b,0xdbc6,(const uint8_t[]){0xa5,0xb9,0x29,0x80,0xf0,0x16},6));
        for(unsigned i=0;i<sizeof frame;i++)
            if(i!=4u) NEED(rd(b,(uint16_t)(0x21f1u+i),&v) && v==frame[i]);
        if(c.pc==0xdbc6u) {
            NEED(rd(b,0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4;
        } else if(c.pc==0xdbc8u) {
            c.a&=0x80u; nz(&c,c.a); c.pc+=2; n=2;
        } else { c.pc=(c.p&2u)?0xdbe2u:0xdbccu; n=(c.p&2u)?4:2; }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc68u &&
        f.target==0xdbe8u && c.pc>=0xdbe8u && c.pc<=0xdbf5u) {
        const uint8_t frame[]={0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
        bool saved=c.pc>=0xdbeeu && c.pc<=0xdbf1u;
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && match(b,0xdbe8,us_visibility_loop,sizeof us_visibility_loop));
        if(saved) {
            uint8_t index;
            NEED(c.sp==0xf4u && rd(b,0x21f5,&index) &&
                 (c.pc!=0xdbeeu || index==c.x));
        } else NEED(c.sp==0xf5u);
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xdbe8: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 0xdbe9: NEED(rd(b,0x20da,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 0xdbeb: c.pc=(c.p&1u)?0xdbf5u:0xdbedu; n=(c.p&1u)?4:2; break;
        case 0xdbed: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xdbee: NEED(call(b,&c,0xda0eu)); n=7; break;
        case 0xdbf1: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xdbf2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdbf3: c.pc=0xdbe9u; n=4; break;
        case 0xdbf5: NEED(rts(b,&c) && c.pc==0x4628u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.inner && f.next_pc==0xdc1bu &&
        f.target==0xd27eu && c.pc>=0xd27eu && c.pc<=0xd29cu) {
        const uint8_t frame[]={0x27,0x46,0x6e,0x1a,0xdc,0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6au && match(b,0xd27e,us_visibility_difference,sizeof us_visibility_difference));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd27e: case 0xd287: case 0xd28f:
            NEED(rd(b,c.pc==0xd27eu?0x292bu:c.pc==0xd287u?0x292cu:0x292du,&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd281: c.p|=1u; ++c.pc; n=2; break;
        case 0xd282: case 0xd28a: case 0xd292:
            NEED(rd(b,c.pc==0xd282u?0x27ebu:c.pc==0xd28au?0x27ecu:0x27edu,&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xd285: NEED(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
        case 0xd28d: case 0xd295:
            if(c.p&2u) { c.pc+=2; n=2; } else { c.pc=0xd29a; n=4; } break;
        case 0xd297: NEED(rd(b,0x208a,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd29a: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd299: case 0xd29c: NEED(rts(b,&c) && c.pc==0x4628u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd8efu &&
        c.pc>=0x5b8fu && c.pc<=0x5b98u) {
        const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6eu &&
             c.sp==0xf7u && match(b,0x5b8f,us_inline_slot+(0x5b8f-0x5b62),10));
        NEED(rd(b,0x21f8,&lo) && lo==0xfdu && rd(b,0x21f9,&hi) && hi==0xdbu &&
             rd(b,0x21fa,&v) && v<7u);
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21fbu+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0x5b8f: case 0x5b90:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5b91: NEED(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
        case 0x5b93: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0x5b94: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x5b95: NEED(rd(b,0x208a,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0x5b97: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x5b98: NEED(rts(b,&c) && c.pc==0xdbfeu); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.active && !f.inner &&
        f.target==0xd8efu && !f.next_pc && c.pc==0xdc68u) {
        const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
        NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6eu &&
             b->mpr[6]==0x6eu && c.sp==0xfau &&
             match(b,0xdc63,(const uint8_t[]){0x20,0xe3,0x45,0xe8,0x5b,0x60},6) &&
             match(b,0x21fb,frame,sizeof frame));
        NEED(rts(b,&c) && c.pc==0x4628u); n=7;
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd8efu &&
              ((c.pc>=0xd8efu && c.pc<=0xd928u) ||
               (c.pc>=0xd931u && c.pc<=0xd977u) ||
               (c.pc>=0xd9eau && c.pc<=0xdc63u) ||
               (c.pc>=0xdc69u && c.pc<=0xdc79u) ||
               (c.pc>=0xdd09u && c.pc<=0xdd66u) ||
               (c.pc>=0x5ba5u && c.pc<=0x5babu))) {
        const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6eu);
        /* Authenticate the executing block. The complete set is checked
         * against the original media when the source is opened. */
        if(c.pc>=0xd8efu && c.pc<=0xd928u)
            NEED(match(b,0xd8ef,us_loop_visibility_gate,sizeof us_loop_visibility_gate));
        /* $D91E has saved X for the next far call. All other owned
         * instructions retain the original outer far frame. */
        bool offset_call=c.pc>=0xdc69u && c.pc<=0xdc79u;
        bool clip_call=c.pc>=0xdd09u && c.pc<=0xdd66u;
        bool clip_bit=c.pc>=0x5ba5u && c.pc<=0x5babu;
        bool direct_bit=clip_bit && c.sp==0xf8u;
        bool clip_saved=clip_call && c.pc>=0xdd36u && c.pc<=0xdd3fu;
        bool mask_saved=c.pc==0xdbfbu || (c.pc>=0xdbfeu && c.pc<=0xdc10u);
        unsigned depth=direct_bit?3u:clip_bit?5u:clip_saved?4u:(offset_call || clip_call)?3u:
            (c.pc==0xd91eu || mask_saved)?2u:1u;
        if(mask_saved)
            NEED(c.sp==0xf9u && rd(b,0x21fa,&v) && v<7u);
        if(clip_call || clip_bit) {
            uint8_t lo,hi;
            unsigned pos=0x21f9u;
            if(direct_bit) {
                NEED(b->mpr[2]==0x68u && match(b,0xdc1b,us_visibility_post,sizeof us_visibility_post) &&
                     rd(b,0x21f9,&lo) && rd(b,0x21fa,&hi));
                uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
                NEED(ret==0xdc37u || ret==0xdc3cu || ret==0xdc58u);
            } else {
                NEED(c.sp==(clip_bit?0xf6u:clip_saved?0xf7u:0xf8u) && b->mpr[2]==0x68u &&
                     (clip_bit || match(b,0xdd09,us_visibility_clip,sizeof us_visibility_clip)) &&
                     rd(b,(uint16_t)pos,&lo) && rd(b,(uint16_t)(pos+1u),&hi) &&
                     lo==0x43u && hi==0xdbu);
            }
            if(clip_bit) {
                NEED(match(b,0x5ba5,(const uint8_t[]){0x1d,0x70,0x29,0x9d,0x70,0x29,0x60},7));
                if(!direct_bit) NEED(rd(b,0x21f7,&lo) && rd(b,0x21f8,&hi) && lo==0x65u && hi==0xddu);
            }
        }
        if(offset_call) {
            uint8_t low,high;
            NEED(c.sp==0xf8u && match(b,0xdc69,us_visibility_offset,sizeof us_visibility_offset) &&
                 rd(b,0x21f9,&low) && rd(b,0x21fa,&high));
            uint16_t ret=(uint16_t)(low|((unsigned)high<<8));
            NEED(ret==0xdaacu || ret==0xdab7u || ret==0xdaeau || ret==0xdaf5u);
        }
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+depth)),&v) && v==frame[i]);
        if(c.pc>=0xd931u && c.pc<=0xd966u)
            NEED(match(b,0xd92a,us_visibility_coordinates,sizeof us_visibility_coordinates));
        if(c.pc>=0xd969u && c.pc<=0xda24u)
            NEED(match(b,0xd969,us_visibility_bounds,sizeof us_visibility_bounds));
        if(c.pc>=0xda26u && c.pc<=0xdaaau)
            NEED(match(b,0xda26,us_visibility_scale,sizeof us_visibility_scale));
        if(c.pc>=0xdaaau && c.pc<=0xdb41u)
            NEED(match(b,0xdaaa,us_visibility_geometry,sizeof us_visibility_geometry));
        if(c.pc>=0xdb44u && c.pc<=0xdb69u)
            NEED(match(b,0xdb44,us_visibility_clamp,sizeof us_visibility_clamp));
        if(c.pc>=0xdb6au && c.pc<=0xdb91u)
            NEED(match(b,0xdb6a,us_visibility_projection,sizeof us_visibility_projection));
        if(c.pc>=0xdb93u && c.pc<=0xdbb1u)
            NEED(match(b,0xdb93,us_visibility_index,sizeof us_visibility_index));
        if(c.pc>=0xdbeau && c.pc<=0xdc15u)
            NEED(match(b,0xdbea,us_visibility_mask,sizeof us_visibility_mask));
        if(c.pc==0xdc16u) NEED(match(b,0xdc16,us_visibility_call,sizeof us_visibility_call));
        if(c.pc>=0xdc1bu && c.pc<=0xdc62u)
            NEED(match(b,0xdc1b,us_visibility_post,sizeof us_visibility_post));
        if(clip_call && c.pc<=0xdd3du) {
            NEED(us_visibility_clip_body(b,&c,&n));
        } else switch(c.pc) {
        case 0xdc63:
            NEED(!f.inner && !f.next_pc && match(b,0xdc63,us_visibility_loop_call,sizeof us_visibility_loop_call) &&
                 call(b,&c,s->wrapper_pc));
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; f.next_pc=0xdc68; n=7; break;
        case 0xdc1b: case 0xdc46: {
            uint8_t imm=c.pc==0xdc1bu?0x3cu:0;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=imm)); nz(&c,(uint8_t)(c.a-imm));
            c.pc+=2; n=2; break;
        }
        case 0xdc1d: c.pc=(c.p&1u)?0xdc38u:0xdc1fu; n=(c.p&1u)?4:2; break;
        case 0xdc1f: case 0xdc43: case 0xdc4c: case 0xdc4f:
            NEED(rd(b,c.pc==0xdc1fu?0x2dfbu:c.pc==0xdc43u?0x2e0au:
                      c.pc==0xdc4cu?0x2e05u:0x2e03u,&v));
            if(c.pc==0xdc4fu) c.a|=v; else c.a=v;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdc22: case 0xdc29: case 0xdc41: case 0xdc48: case 0xdc52: {
            bool take=c.pc==0xdc29u || c.pc==0xdc52u ? !!(c.p&2u) : !(c.p&2u);
            unsigned off=c.pc-0xdc1bu;
            int8_t delta=(int8_t)us_visibility_post[off+1u];
            c.pc=(uint16_t)(c.pc+2+(take?delta:0)); n=take?4:2; break;
        }
        case 0xdc24: NEED(rd(b,(uint16_t)(0x2944u+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdc27: case 0xdc3f: {
            NEED(rd(b,c.pc==0xdc27u?0x203fu:0x20dbu,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=4; break;
        }
        case 0xdc2b: NEED(rd(b,0x203f,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdc2d: NEED(wr(b,(uint16_t)(0x2944u+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xdc30: NEED(wr(b,(uint16_t)(0x2960u+c.x),0)); c.pc+=3; n=5; break;
        case 0xdc33: case 0xdc38: case 0xdc54:
            c.a=c.pc==0xdc33u?4u:c.pc==0xdc38u?2u:8u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdc35: case 0xdc3a: case 0xdc56: NEED(call(b,&c,0x5ba5u)); n=7; break;
        case 0xdc3d: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc3e: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc4a: c.pc=0xdc54u; n=4; break;
        case 0xdc59: NEED(rd(b,0x20b7,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc5b: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc5c: NEED(rd(b,0x20da,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 0xdc5e: c.pc=(c.p&1u)?0xdc63u:0xdc60u; n=(c.p&1u)?4:2; break;
        case 0xdc60: c.pc=0xd952u; n=4; break;
        case 0xdc16:
            NEED(!f.inner && call(b,&c,s->wrapper_pc));
            f.inner=true; f.inner_saved_mpr=b->mpr[6]; f.next_pc=0xdc1b; n=7; break;
        case 0xdbea: c.a=0x3fu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdbec: NEED(rd(b,0x2dfb,&c.y)); nz(&c,c.y); c.pc+=3; n=5; break;
        case 0xdbef: c.pc=(c.p&2u)?0xdbf1u:0xdbf3u; n=(c.p&2u)?2:4; break;
        case 0xdbf1: c.a=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdbf3: NEED(rd(b,0x292b,&v)); c.a&=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdbf6: c.pc=(c.p&2u)?0xdbf8u:0xdc16u; n=(c.p&2u)?2:4; break;
        case 0xdbf8: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdbfa: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0xdbfb: NEED(call(b,&c,0x5b8fu)); n=7; break;
        case 0xdbfe: case 0xdc0f: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
        case 0xdbff: NEED(rd(b,(uint16_t)(0x29f4u+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdc02: NEED(rd(b,(uint16_t)(0x2a10u+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xdc05: c.pc=(c.p&2u)?0xdc0fu:0xdc07u; n=(c.p&2u)?4:2; break;
        case 0xdc07: c.pc=(c.p&1u)?0xdc0bu:0xdc09u; n=(c.p&1u)?4:2; break;
        case 0xdc09: case 0xdc0a: case 0xdc11: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc0b: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc0c: NEED(wr(b,(uint16_t)(0x29f4u+c.x),c.a)); c.pc+=3; n=5; break;
        case 0xdc10: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0xdc12: c.p=(uint8_t)((c.p&~1u)|(c.a>=7u)); nz(&c,(uint8_t)(c.a-7u));
            c.pc+=2; n=2; break;
        case 0xdc14: c.pc=(c.p&1u)?0xdc16u:0xdbfau; n=(c.p&1u)?2:4; break;
        case 0xdb93: case 0xdb9f: case 0xdba3: case 0xdbaa: {
            unsigned off=c.pc-0xdb93u;
            uint16_t addr=(uint16_t)(us_visibility_index[off+1u] |
                                    ((unsigned)us_visibility_index[off+2u]<<8));
            NEED(rd(b,(uint16_t)(addr+((c.pc==0xdbaa)?0u:c.x)),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xdb96: c.p|=1u; ++c.pc; n=2; break;
        case 0xdb97: adc(&c,0x0cu); c.pc+=2; n=2; break;
        case 0xdb99:
            NEED(rd(b,0x20b5,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xdb9b: case 0xdb9d: {
            bool take=c.pc==0xdb9bu ? !!(c.p&2u) : !(c.p&1u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xdb9bu?0x4du:0x4bu):0u));
            n=take?4:2; break;
        }
        case 0xdba2:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0xdba6: {
            uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
            nz(&c,c.a); ++c.pc; n=2; break;
        }
        case 0xdba7: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdba8: NEED(wr(b,0x20b9,c.a)); c.pc+=2; n=4; break;
        case 0xdbad: c.pc=(c.p&2u)?0xdbb1u:0xdbafu; n=(c.p&2u)?4:2; break;
        case 0xdbaf: {
            NEED(rd(b,0x20b9,&v)); c.p=(uint8_t)((c.p&~1u)|(v>>7)); v<<=1;
            NEED(wr(b,0x20b9,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xdbb1: c.a=0x0au; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb6a: case 0xdb70: case 0xdb78: case 0xdb7e:
        case 0xdb87: case 0xdb8c: {
            unsigned off=c.pc-0xdb6au;
            uint16_t addr=(uint16_t)(us_visibility_projection[off+1u] |
                                    ((unsigned)us_visibility_projection[off+2u]<<8));
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xdb6d:
            NEED(rd(b,(uint16_t)(0x2980u+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xdb73:
            NEED(rd(b,(uint16_t)(0x2984u+c.x),&v)); adc(&c,(uint8_t)~v);
            c.pc+=3; n=5; break;
        case 0xdb76: case 0xdb91: {
            bool take=c.pc==0xdb76u ? !!(c.p&1u) : !(c.p&1u);
            int8_t delta=c.pc==0xdb76u ? 0x72 : 0x57;
            c.pc=(uint16_t)(c.pc+2+(take?delta:0)); n=take?4:2; break;
        }
        case 0xdb7b:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0xdb7c: case 0xdb85:
            NEED(wr(b,c.pc==0xdb7cu?0x208bu:0x208au,c.a)); c.pc+=2; n=4; break;
        case 0xdb81: case 0xdb84: {
            uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a=(uint8_t)((c.a>>1)|(carry<<7));
            nz(&c,c.a); ++c.pc; n=2; break;
        }
        case 0xdb82: {
            NEED(rd(b,0x208b,&v)); uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7));
            NEED(wr(b,0x208b,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xdb8a:
            NEED(rd(b,0x208a,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xdb8f:
            NEED(rd(b,0x208b,&v)); adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xdb44: case 0xdb57:
            NEED(rd(b,(uint16_t)((c.pc==0xdb44u?0x29b4u:0x29bcu)+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdb47: case 0xdb5a:
            c.pc=(uint16_t)(c.pc+2u+((c.p&0x80u)?0u:0x0eu)); n=(c.p&0x80u)?2:4; break;
        case 0xdb49: case 0xdb5c:
            c.p=(uint8_t)((c.p&~1u)|(c.a>=0xfcu)); nz(&c,(uint8_t)(c.a-0xfcu));
            c.pc+=2; n=2; break;
        case 0xdb4b: case 0xdb5e:
            c.pc=(uint16_t)(c.pc+2u+((c.p&1u)?0x0au:0u)); n=(c.p&1u)?4:2; break;
        case 0xdb4d: case 0xdb60:
            c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdb4f: case 0xdb54: case 0xdb62: case 0xdb67: {
            unsigned off=c.pc-0xdb44u;
            uint16_t addr=(uint16_t)(us_visibility_clamp[off+1u] |
                                    ((unsigned)us_visibility_clamp[off+2u]<<8));
            NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        }
        case 0xdb52: case 0xdb65:
            c.a=0xfcu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdd09: c.p=(uint8_t)((c.p&~1u)|(c.x>=0xffu));
            nz(&c,(uint8_t)(c.x-0xffu)); c.pc+=2; n=2; break;
        case 0xdd0b: c.pc=(c.p&2u)?0xdd66u:0xdd0du; n=(c.p&2u)?4:2; break;
        case 0xdd0d: case 0xdd0f:
            NEED(wr(b,c.pc==0xdd0du?0x208au:0x208bu,c.pc==0xdd0du?c.a:c.y));
            c.pc+=2; n=4; break;
        case 0xdd11: case 0xdd1a: case 0xdd47: case 0xdd4d: case 0xdd55: case 0xdd5b: {
            unsigned off=c.pc-0xdd09u;
            uint16_t addr=(uint16_t)(us_visibility_clip[off+1u] |
                                    ((unsigned)us_visibility_clip[off+2u]<<8));
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xdd14: c.p|=1u; ++c.pc; n=2; break;
        case 0xdd15: case 0xdd1d:
            NEED(rd(b,c.pc==0xdd15u?0x208au:0x208bu,&v));
            adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xdd17: case 0xdd1f: case 0xdd58: case 0xdd5e: {
            unsigned off=c.pc-0xdd09u;
            uint16_t addr=(uint16_t)(us_visibility_clip[off+1u] |
                                    ((unsigned)us_visibility_clip[off+2u]<<8));
            NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; break;
        }
        case 0xdd22: c.pc=(c.p&0x80u)?0xdd24u:0xdd47u; n=(c.p&0x80u)?2:4; break;
        case 0xdd24: case 0xdd2b: c.a=0; ++c.pc; n=2; break;
        case 0xdd25: c.p|=1u; ++c.pc; n=2; break;
        case 0xdd26: case 0xdd2c: case 0xdd50:
            NEED(rd(b,(uint16_t)((c.pc==0xdd26u?0x2988u:0x298cu)+c.x),&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xdd29: case 0xdd30:
            NEED(wr(b,c.pc==0xdd29u?0x208au:0x208bu,c.a)); c.pc+=2; n=4; break;
        case 0xdd2f: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0xdd32: NEED(rd(b,0x208a,&v)); {
            uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(v&1u)); v=(uint8_t)((v>>1)|(carry<<7));
            NEED(wr(b,0x208a,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xdd34: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdd35: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xdd36: case 0xdd39: {
            uint16_t addr=c.pc==0xdd36u?0x2988u:0x298cu;
            NEED(wr(b,(uint16_t)(addr+c.x),0)); c.pc+=3; n=5; break;
        }
        case 0xdd3c: c.x=0; ++c.pc; n=2; break;
        case 0xdd3d: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
        /* $DD3F is a separate far call. */
        case 0xdd4a: NEED(rd(b,(uint16_t)(0x2988u+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xdd53: c.pc=(c.p&1u)?0xdd61u:0xdd55u; n=(c.p&1u)?4:2; break;
        case 0xdd61: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdd63: NEED(call(b,&c,0x5ba5u)); n=7; break;
        case 0xdd66: NEED(rts(b,&c) && c.pc==0xdb44u); n=7; break;
        case 0x5ba5: NEED(rd(b,(uint16_t)(0x2970u+c.x),&v));
            c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0x5ba8: NEED(wr(b,(uint16_t)(0x2970u+c.x),c.a)); c.pc+=3; n=5; break;
        case 0x5bab:
            NEED(rts(b,&c) && (direct_bit ?
                (c.pc==0xdc38u || c.pc==0xdc3du || c.pc==0xdc59u) : c.pc==0xdd66u));
            n=7; break;
        case 0xdaaa: case 0xdab5: case 0xdae8: case 0xdaf3:
            NEED(c.sp==0xfau && call(b,&c,0xdc69u)); n=7; break;
        case 0xdaad: case 0xdaaf: case 0xdac2: case 0xdac4: case 0xdaeb:
        case 0xdaed: case 0xdb05: {
            int8_t delta=(int8_t)us_visibility_geometry[c.pc-0xdaaau+1u];
            c.pc=(uint16_t)(c.pc+2+delta); n=4; break;
        }
        case 0xdab1: case 0xdaf0-1u: c.a=0; ++c.pc; n=2; break; /* CLA */
        case 0xdab2: case 0xdabf: case 0xdace: case 0xdaf0: case 0xdb10:
        case 0xdb1f: c.p|=1u; ++c.pc; n=2; break;
        case 0xdab3: case 0xdacf: case 0xdaf1: case 0xdb11: case 0xdb23:
        case 0xdb2a: {
            uint8_t zp=c.pc==0xdacf || c.pc==0xdb11u?0x8au:
                c.pc==0xdb23u?0xb1u:c.pc==0xdb2au?0xb2u:0xb9u;
            NEED(rd(b,(uint16_t)(0x2000u|zp),&v)); adc(&c,(uint8_t)~v);
            c.pc+=2; n=4; break;
        }
        case 0xdab8: case 0xdac6: case 0xdad9: case 0xdae2: case 0xdae6:
        case 0xdaf6: case 0xdb07: case 0xdb2e: case 0xdb33: case 0xdb3d: {
            uint8_t zp=c.pc==0xdab8u || c.pc==0xdae2u || c.pc==0xdaf6u?0xbau:
                c.pc==0xdac6u || c.pc==0xdb07u?0xb3u:c.pc==0xdad9u?0u:
                c.pc==0xdae6u?0xb9u:c.pc==0xdb2eu?0x8au:c.pc==0xdb33u?0x8bu:0xb1u;
            if(c.pc==0xdad9u) {
                NEED(rd(b,(uint16_t)(0x29bcu+c.x),&c.a)); c.pc+=3; n=5;
            } else {
                NEED(rd(b,(uint16_t)(0x2000u|zp),&c.a)); c.pc+=2; n=4;
            }
            nz(&c,c.a); break;
        }
        case 0xdaba: case 0xdae4: case 0xdaf8: {
            int8_t delta=(int8_t)us_visibility_geometry[c.pc-0xdaaau+1u];
            bool take=!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2+(take?delta:0)); n=take?4:2; break;
        }
        case 0xdabc: case 0xdacb: case 0xdad1: case 0xdad6:
        case 0xdafa: case 0xdaff: case 0xdb02: case 0xdb0d:
        case 0xdb13: case 0xdb18: case 0xdb20: case 0xdb27: {
            unsigned off=c.pc-0xdaaau;
            uint16_t addr=(uint16_t)(us_visibility_geometry[off+1u] |
                                    ((unsigned)us_visibility_geometry[off+2u]<<8));
            bool store=c.pc==0xdad1u || c.pc==0xdb13u;
            bool dec=c.pc==0xdad6u || c.pc==0xdaffu || c.pc==0xdb02u || c.pc==0xdb18u;
            if(store) { NEED(wr(b,(uint16_t)(addr+c.x),c.a)); c.pc+=3; n=5; }
            else if(dec) { NEED(rd(b,(uint16_t)(addr+c.x),&v)); --v;
                NEED(wr(b,(uint16_t)(addr+c.x),v)); nz(&c,v); c.pc+=3; n=7; }
            else { NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; }
            break;
        }
        case 0xdac0: adc(&c,0xfdu); c.pc+=2; n=2; break;
        case 0xdac8: case 0xdb09: case 0xdb0a:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdac9: case 0xdb0b: case 0xdb25: case 0xdb2c:
            NEED(wr(b,(uint16_t)(0x2000u|us_visibility_geometry[c.pc-0xdaaau+1u]),c.a));
            c.pc+=2; n=4; break;
        case 0xdad4: case 0xdb16: case 0xdb38: {
            int8_t delta=(int8_t)us_visibility_geometry[c.pc-0xdaaau+1u];
            bool take=!!(c.p&1u);
            c.pc=(uint16_t)(c.pc+2+(take?delta:0)); n=take?4:2; break;
        }
        case 0xdadc: case 0xdae0: case 0xdafd: {
            bool take=c.pc==0xdadcu?!(c.p&0x80u):
                c.pc==0xdafdu?!(c.p&2u):!!(c.p&1u);
            int8_t delta=(int8_t)us_visibility_geometry[c.pc-0xdaaau+1u];
            c.pc=(uint16_t)(c.pc+2+(take?delta:0)); n=take?4:2; break;
        }
        case 0xdade: c.p=(uint8_t)((c.p&~1u)|(c.a>=0xfeu));
            nz(&c,(uint8_t)(c.a-0xfeu)); c.pc+=2; n=2; break;
        case 0xdb1b: NEED(rd(b,0x20b3,&v)); --v; NEED(wr(b,0x20b3,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xdb1d: c.pc=(c.p&2u)?0xdb3du:0xdb1fu; n=(c.p&2u)?4:2; break;
        case 0xdb30: NEED(rd(b,(uint16_t)(0x2990u+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        case 0xdb35: NEED(rd(b,(uint16_t)(0x2994u+c.x),&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xdb3a: c.pc=0xda91; n=4; break;
        case 0xdb3f: NEED(rd(b,0x20b2,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xdb41: NEED(c.sp==0xfau && call(b,&c,0xdd09u)); n=7; break;
        case 0xdc69: c.y=0; ++c.pc; n=2; break; /* CLY */
        case 0xdc6a: c.p=(uint8_t)((c.p&~1u)|(c.a>=0x80u));
            nz(&c,(uint8_t)(c.a-0x80u)); c.pc+=2; n=2; break;
        case 0xdc6c: c.pc=(c.p&1u)?0xdc6eu:0xdc6fu; n=(c.p&1u)?2:4; break;
        case 0xdc6e: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xdc6f: c.p&=~1u; ++c.pc; n=2; break;
        case 0xdc70: case 0xdc75:
            NEED(rd(b,c.pc==0xdc70u?0x20b1u:0x20b2u,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xdc72: case 0xdc77:
            NEED(wr(b,c.pc==0xdc72u?0x20b1u:0x20b2u,c.a)); c.pc+=2; n=4; break;
        case 0xdc74: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc79: NEED(rts(b,&c)); n=7; break;
        case 0xda26: NEED(rd(b,0x20b7,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xda28: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xda2a: case 0xda2f: case 0xda34: case 0xda5f: case 0xda6f:
        case 0xda77:
            NEED(wr(b,(uint16_t)(0x2000u|us_visibility_scale[c.pc-0xda26u+1u]),c.a));
            c.pc+=2; n=4; break;
        case 0xda2c: case 0xda31: case 0xda3a: case 0xda3f: case 0xda50:
        case 0xda9b: {
            unsigned off=c.pc-0xda26u;
            uint16_t addr=(uint16_t)(us_visibility_scale[off+1u] |
                                    ((unsigned)us_visibility_scale[off+2u]<<8));
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xda36: case 0xda38: {
            uint16_t addr=c.pc==0xda36u?0x20b2u:0x20b1u;
            NEED(rd(b,addr,&v));
            uint8_t carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(v&1u));
            v=(uint8_t)((v>>1)|(c.pc==0xda38u?carry<<7:0u));
            NEED(wr(b,addr,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xda3d:
            NEED(rd(b,0x20b1,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xda42: NEED(rd(b,0x20b2,&v)); adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
        case 0xda44: c.pc=(c.p&1u)?0xda4cu:0xda46u; n=(c.p&1u)?4u:2u; break;
        case 0xda46: case 0xda48: case 0xda89: case 0xda8f:
        case 0xda99: {
            uint16_t addr=(uint16_t)(0x2000u|us_visibility_scale[c.pc-0xda26u+1u]);
            NEED(rd(b,addr,&v)); ++v; NEED(wr(b,addr,v)); nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0xda66:
            NEED(rd(b,0x20b9,&v)); c.p=(uint8_t)((c.p&~1u)|(v>>7));
            v<<=1; NEED(wr(b,0x20b9,v)); nz(&c,v); c.pc+=2; n=6; break;
        case 0xda95:
            NEED(rd(b,0x20b3,&v)); c.p=(uint8_t)((c.p&~1u)|(c.a>=v));
            nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
        case 0xda4a: case 0xda5c: {
            int8_t delta=(int8_t)us_visibility_scale[c.pc-0xda26u+1u];
            c.pc=(uint16_t)(c.pc+2+delta); n=4; break;
        }
        case 0xda4c: case 0xda4e: case 0xda91:
            NEED(wr(b,(uint16_t)(0x2000u|us_visibility_scale[c.pc-0xda26u+1u]),0));
            c.pc+=2; n=4; break;
        case 0xda53: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xda54: case 0xda64: case 0xda81: case 0xda8d: case 0xdaa6: {
            bool beq=c.pc==0xda54u || c.pc==0xda64u || c.pc==0xda8du || c.pc==0xdaa6u;
            bool take=beq?!!(c.p&2u):!(c.p&2u);
            int8_t delta=(int8_t)us_visibility_scale[c.pc-0xda26u+1u];
            c.pc=(uint16_t)(c.pc+2+(take?delta:0)); n=take?4:2; break;
        }
        case 0xda56: case 0xda85: case 0xdaa0: {
            uint8_t val=c.pc==0xda56u?6u:c.pc==0xda85u?0x50u:
                        0xfeu;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=val)); nz(&c,(uint8_t)(c.a-val));
            c.pc+=2; n=2; break;
        }
        case 0xda58: case 0xda87: case 0xda97:
            if(!(c.p&1u)) {
                int8_t delta=(int8_t)us_visibility_scale[c.pc-0xda26u+1u];
                c.pc=(uint16_t)(c.pc+2+delta); n=4;
            } else { c.pc+=2; n=2; } break;
        case 0xda5a: case 0xda93:
            c.a=c.pc==0xda5au?6u:4u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xda5e: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xda61: case 0xda68: case 0xda71: case 0xda79:
            NEED(rd(b,c.pc==0xda61u?0x2dfbu:c.pc==0xda68u?0x292bu:
                c.pc==0xda71u?0x292cu:0x292du,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xda6b: c.p|=1u; ++c.pc; n=2; break;
        case 0xda6c: case 0xda74: case 0xda7c:
            NEED(rd(b,c.pc==0xda6cu?0x292eu:c.pc==0xda74u?0x292fu:0x2930u,&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xda7f: NEED(rd(b,0x208b,&v)); c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xda83: case 0xda8b: case 0xdaa4: case 0xdaa8:
            NEED(rd(b,(uint16_t)(0x2000u|us_visibility_scale[c.pc-0xda26u+1u]),&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xda9e: c.pc=(c.p&0x80u)?c.pc+2u:0xdab1u; n=(c.p&0x80u)?2u:4u; break;
        case 0xdaa2: c.pc=(c.p&1u)?0xdab8u:0xdaa4u; n=(c.p&1u)?4u:2u; break;
        case 0xd969: case 0xd96f: case 0xd9ea: case 0xd9d0: case 0xd9d6:
        case 0xd9f3: case 0xd9fb: {
            uint16_t base=c.pc==0xd969u || c.pc==0xd9f3u?0x2998u:
                c.pc==0xd96fu || c.pc==0xd9fbu?0x299cu:
                c.pc==0xd9d6u?0x29a4u:0x29a0u;
            NEED(rd(b,(uint16_t)(base+c.x),&c.a)); nz(&c,c.a);
            c.pc+=3; n=5; break;
        }
        case 0xd96c: case 0xd9d3: case 0xd9ed: {
            uint16_t base=c.pc==0xd96cu?0x29a0u:0x2998u;
            NEED(rd(b,(uint16_t)(base+c.x),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        }
        case 0xd972: case 0xd9d9:
            NEED(rd(b,(uint16_t)(0x299cu+c.x),&v));
            adc(&c,(uint8_t)~v); c.pc+=3; n=5; break;
        case 0xd975: c.pc=(c.p&1u)?0xd9eau:0xd977u; n=(c.p&1u)?4u:2u; break;
        case 0xd977: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd9f0: c.pc=(c.p&1u)?0xda03u:0xd9f2u; n=(c.p&1u)?4u:2u; break;
        case 0xd9f2: c.p|=1u; ++c.pc; n=2; break;
        case 0xd9f6: case 0xd9fe:
            adc(&c,c.pc==0xd9f6u?0xfeu:0xffu); c.pc+=2; n=2; break;
        case 0xd9f8: case 0xda00:
            NEED(wr(b,(uint16_t)((c.pc==0xd9f8u?0x2998u:0x299cu)+c.x),c.a));
            c.pc+=3; n=5; break;
        case 0xda03: NEED(rd(b,0x20b7,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xda05: case 0xda0e: case 0xda16:
            NEED(rd(b,c.pc==0xda16u?0x2a7cu:0x2a2cu,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xda08:
            NEED(rd(b,0x2a7c,&v)); c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xda0b: c.pc=(c.p&2u)?0xda1eu:0xda0du; n=(c.p&2u)?4u:2u; break;
        case 0xda0d: c.p|=1u; ++c.pc; n=2; break;
        case 0xda11: case 0xda19:
            adc(&c,c.pc==0xda11u?0xfeu:0xffu); c.pc+=2; n=2; break;
        case 0xda13: case 0xda1b:
            NEED(wr(b,c.pc==0xda13u?0x2a2cu:0x2a7cu,c.a)); c.pc+=3; n=5; break;
        case 0xda1e: case 0xda1f: case 0xda20: case 0xda21:
            ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xda22:
            c.p=(uint8_t)((c.p&~1u)|(c.y>=0x50u)); nz(&c,(uint8_t)(c.y-0x50u));
            c.pc+=2; n=2; break;
        case 0xda24: c.pc=(c.p&1u)?0xda26u:0xda05u; n=(c.p&1u)?2u:4u; break;
        case 0xd931: NEED(rd(b,0x20b7,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd933: c.a&=0x80u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd935: NEED(wr(b,0x20b5,c.a)); c.pc+=2; n=4; break;
        case 0xd937: NEED(rd(b,0x20b8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd939: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd93b: c.pc+=(c.p&2u)?4u:2u; n=(c.p&2u)?4u:2u; break;
        case 0xd93d: c.a=0x40; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd93f: c.p&=~1u; ++c.pc; n=2; break;
        case 0xd940: case 0xd94b:
            NEED(rd(b,0x20b5,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 0xd942: case 0xd943:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd944: case 0xd94d: NEED(wr(b,0x20b5,c.a)); c.pc+=2; n=4; break;
        case 0xd946: NEED(rd(b,0x20b7,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd948: c.a&=0x40u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd94a: c.p&=~1u; ++c.pc; n=2; break;
        case 0xd94f: NEED(wr(b,0x20b6,0)); c.pc+=2; n=4; break;
        case 0xd951: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 0xd952: NEED(wr(b,0x20b7,c.x)); c.pc+=2; n=4; break;
        case 0xd954: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd955:
            NEED(rd(b,0x2dfa,&v)); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=3; n=5; break;
        case 0xd958: c.pc+=(c.p&2u)?2u:5u; n=(c.p&2u)?2u:4u; break;
        case 0xd95a: case 0xd966: c.pc=0xdc59; n=4; break;
        case 0xd95d: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd95e: NEED(rd(b,(uint16_t)(0x2978u+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd961: NEED(rd(b,(uint16_t)(0x297cu+c.x),&v));
            c.a|=v; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd964: c.pc+=(c.p&2u)?2u:5u; n=(c.p&2u)?2u:4u; break;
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
              ((c.pc>=0xd1f0u && c.pc<=0xd1f6u) || c.pc==0xd2b4u)) {
        const uint8_t frame[]={0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        static const uint8_t code[]={0x68,0x1a,0xc9,0x06,0x90,0xdb,0x4c,0xb4,0xd2};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xd1f0,code,sizeof code) && match(b,0xd2b4,(const uint8_t[]){0x60},1));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x21f9u+i),&v) && v==frame[i]);
        NEED(c.sp==(c.pc==0xd1f0u?0xf7u:0xf8u));
        switch(c.pc) {
        case 0xd1f0:
            NEED(rd(b,0x21f8u,&v) && v<6u && pop(b,&c,&c.a));
            nz(&c,c.a); ++c.pc; n=4; break;
        case 0xd1f1: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd1f2:
            c.p=(uint8_t)((c.p&~1u)|(c.a>=6u));
            nz(&c,(uint8_t)(c.a-6u)); c.pc+=2; n=2; break;
        case 0xd1f4: if(!(c.p&1u)) { c.pc=0xd1d1; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd1f6: c.pc=0xd2b4; n=4; break;
        case 0xd2b4: NEED(rts(b,&c) && c.pc==0xd398u); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              c.pc>=0xd123u && c.pc<=0xd164u) {
        static const uint8_t code[]={0x48,0x86,0x8c,0x98,0x38,0xe9,0x28,0x85,0x8d,0x68,0x0a,0x0a,0xa8,0xa2,0x06,0x5a,0x44,0x11,0x7a,0xc9,0x00,0xd0,0x0b,0xe6,0x8c,0xe6,0x8d,0xe6,0x8d,0xca,0xd0,0xef,0xa9,0x00,0x60,0xa5,0x8c,0x0a,0xd1,0x8a,0x90,0x16,0x1a,0xc8,0xd1,0x8a,0xb0,0x10,0xa5,0x8d,0xc8,0xd1,0x8a,0x90,0x09,0x1a,0xc8,0xd1,0x8a,0xb0,0x03,0xa9,0x01,0x60,0x62,0x60};
        const uint8_t frame[]={0xda,0xd1,0x00,0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             c.sp>=0xf2u && c.sp<=0xf5u && match(b,0xd123,code,sizeof code));
        for(unsigned i=0;i<sizeof frame;i++) {
            NEED(rd(b,(uint16_t)(0x21f6u+i),&v));
            NEED(i==2u ? v<6u : v==frame[i]);
        }
        switch(c.pc) {
        case 0xd123: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0xd124: NEED(wr(b,0x208c,c.x)); c.pc+=2; n=4; break;
        case 0xd126: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd127: c.p|=1u; ++c.pc; n=2; break;
        case 0xd128: adc(&c,(uint8_t)~0x28u); c.pc+=2; n=2; break;
        case 0xd12a: NEED(wr(b,0x208d,c.a)); c.pc+=2; n=4; break;
        case 0xd12c: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0xd12d: case 0xd12e: case 0xd148:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd12f: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xd130: c.x=6; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd132: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd133:
            NEED(push(b,&c,0xd1u) && push(b,&c,0x34u)); c.pc=0xd146; n=8; break;
        case 0xd135: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xd136:
            c.p=(uint8_t)((c.p&~1u)|1u); nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd138: case 0xd141: case 0xd14b: case 0xd151: case 0xd158: case 0xd15e: {
            bool take=c.pc==0xd138u || c.pc==0xd141u ? !(c.p&2u) :
                c.pc==0xd14bu || c.pc==0xd158u ? !(c.p&1u) : !!(c.p&1u);
            uint8_t arg=code[c.pc-0xd123u+1u];
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2; break;
        }
        case 0xd13a: case 0xd13c: case 0xd13e:
            NEED(rd(b,c.pc==0xd13au?0x208cu:0x208du,&v));
            ++v; NEED(wr(b,c.pc==0xd13au?0x208cu:0x208du,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xd140: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd143: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd145:
            NEED(c.sp==0xf5u && rd(b,0x21f6u,&v) && v==0xdau &&
                 rd(b,0x21f7u,&v) && v==0xd1u && rts(b,&c) && c.pc==0xd1dbu);
            n=7; break;
        case 0xd146: case 0xd153:
            NEED(rd(b,c.pc==0xd146u?0x208cu:0x208du,&c.a));
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd149: case 0xd14f: case 0xd156: case 0xd15c: {
            uint8_t lo,hi;
            NEED(rd(b,0x208a,&lo) && rd(b,0x208b,&hi) &&
                 rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=2; n=7; break;
        }
        case 0xd14d: case 0xd15a: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd14e: case 0xd155: case 0xd15b: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xd160: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd162: case 0xd164:
            NEED(c.sp==0xf2u && rd(b,0x21f3u,&v) && v==0x34u &&
                 rd(b,0x21f4u,&v) && v==0xd1u && rts(b,&c) && c.pc==0xd135u);
            n=7; break;
        case 0xd163: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              c.pc>=0xd1c8u && c.pc<=0xd1dbu) {
        static const uint8_t code[]={0xa9,0x7f,0x85,0x8a,0xa9,0x28,0x85,0x8b,
            0x62,0x48,0xae,0x0a,0x29,0xac,0x0b,0x29,0x20,0x23,0xd1,0xf0,0x13};
        const uint8_t frame[]={0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xd1c8,code,sizeof code));
        bool pushed=c.pc>=0xd1d2u;
        uint8_t anchor=0xf9u;
        NEED(c.sp==(pushed?0xf7u:0xf8u));
        if(pushed) NEED(rd(b,0x21f8u,&v) && v<6u);
        if(c.pc==0xd1dbu) {
            NEED(c.sp==0xf7u && rd(b,0x21f8u,&v) && v<6u);
        }
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u+anchor+i),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd1c8: case 0xd1cc:
            c.a=c.pc==0xd1c8u?0x7fu:0x28u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd1ca: case 0xd1ce:
            NEED(wr(b,c.pc==0xd1cau?0x208au:0x208bu,c.a)); c.pc+=2; n=4; break;
        case 0xd1d0: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
        case 0xd1d1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 0xd1d2: case 0xd1d5:
            NEED(rd(b,c.pc==0xd1d2u?0x290au:0x290bu,&v));
            if(c.pc==0xd1d2u) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=3; n=5; break;
        case 0xd1d8: NEED(call(b,&c,0xd123u)); n=7; break;
        case 0xd1db: {
            bool take=!!(c.p&2u);
            c.pc=take?0xd1f0u:0xd1ddu; n=take?4:2; break;
        }
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              (c.pc==0xd551u || (c.pc>=0xd165u && c.pc<=0xd1c5u))) {
        const uint8_t frame[]={0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        static const uint8_t code[]={0xad,0x3f,0x29,0xc9,0xf1,0xd0,0x54,
            0xad,0xf4,0x2d,0xc9,0xff,0xd0,0x01,0x60};
        static const uint8_t next[]={0xad,0xf8,0x2d,0xd0,0x03,0x4c,0xf9,0xd1};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xd551,(const uint8_t[]){0x4c,0x65,0xd1},3) &&
             match(b,0xd165,code,sizeof code) && match(b,0xd1c0,next,sizeof next));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        switch(c.pc) {
        case 0xd551: c.pc=0xd165; n=4; break;
        case 0xd165: case 0xd16c: case 0xd1c0:
            NEED(rd(b,c.pc==0xd165u?0x293fu:c.pc==0xd16cu?0x2df4u:0x2df8u,&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd168: case 0xd16f: {
            uint8_t imm=c.pc==0xd168u?0xf1u:0xffu;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=imm));
            nz(&c,(uint8_t)(c.a-imm)); c.pc+=2; n=2; break;
        }
        case 0xd16a: case 0xd171: case 0xd1c3: {
            bool take=!(c.p&2u);
            uint16_t dest=c.pc==0xd16au?0xd1c0u:c.pc==0xd171u?0xd174u:0xd1c8u;
            c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
        }
        case 0xd173: NEED(rts(b,&c) && c.pc==0xd398u); n=7; break;
        case 0xd1c5: c.pc=0xd1f9; n=4; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              ((c.pc==0xd3afu && match(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),
                                       (const uint8_t[]){0x97,0xd3},2)) ||
               c.pc==0xd3c7u || c.pc==0xd3c9u ||
               c.pc==0xd3cbu || (c.pc>=0xd3b0u && c.pc<=0xd554u))) {

        const uint8_t frame[]={0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du);
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        if(c.pc==0xd3afu) {
            NEED(match(b,0xd3af,(const uint8_t[]){0x60},1));
            NEED(rts(b,&c) && c.pc==0xd398u); n=7;
        } else if(c.pc==0xd3c7u || c.pc==0xd3c9u || c.pc==0xd3cbu) {
            /* The $D3C5 fallthrough loads the live actor flag. A nonzero
             * flag returns through $D3AF; zero tail-jumps to $CD87. */
            NEED(match(b,0xd3c7,(const uint8_t[]){0xa6,0xdb,0xd0,0xe4,0x4c,0x87,0xcd},7));
            if(c.pc==0xd3c7u) {
                NEED(rd(b,0x20dbu,&c.x)); nz(&c,c.x); c.pc+=2; n=4;
            } else if(c.pc==0xd3c9u) {
                c.pc=(c.p&2u)?0xd3cbu:0xd3afu; n=(c.p&2u)?2:4;
            } else {
                c.pc=0xcd87u; n=4; /* Separate tail target. */
            }
        } else if(c.pc==0xd551u) {
            NEED(match(b,0xd551,(const uint8_t[]){0x4c,0x65,0xd1},3));
            c.pc=0xd165u; n=4;
        } else if(c.pc==0xd545u) {
            NEED(match(b,0xd545,(const uint8_t[]){0xad,0xfb,0x2d},3));
            NEED(rd(b,0x2dfbu,&c.a)); nz(&c,c.a); c.pc+=3; n=5;
        } else {
            unsigned i=0;
            while(i<sizeof us_actor_dispatch/sizeof us_actor_dispatch[0] &&
                  us_actor_dispatch[i].pc!=c.pc) ++i;
            NEED(i<sizeof us_actor_dispatch/sizeof us_actor_dispatch[0]);
            uint8_t op=us_actor_dispatch[i].op,arg=us_actor_dispatch[i].arg;
            NEED(match(b,c.pc,(const uint8_t[]){op,arg},2));
            if(op==0xc9u) {
                c.p=(uint8_t)((c.p&~1u)|(c.a>=arg));
                nz(&c,(uint8_t)(c.a-arg)); c.pc+=2; n=2;
            } else {
                bool take=op==0x90u?!(c.p&1u):op==0xb0u?!!(c.p&1u):
                    op==0xd0u?!(c.p&2u):op==0xf0u?!!(c.p&2u):false;
                NEED(op==0x90u || op==0xb0u || op==0xd0u || op==0xf0u);
                c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)arg:0)); n=take?4:2;
            }
        }
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u && c.pc==0xcd87u) {
        const uint8_t frame[]={0x97,0xd3,0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xcd87,(const uint8_t[]){0x20,0x40,0x45,0x09,
                 0x87,0x3d,0x85,0xbb,0x82,0xe4,0xda,0xb0,0x0c},13));
        for(unsigned i=0;i<sizeof frame;i++)
            NEED(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+i+1u)),&v) && v==frame[i]);
        NEED(call(b,&c,0x4540u)); n=7;
    } else if(s->wrapper_pc==0x45e3u && f.target==0xd342u &&
              c.pc>=0xd342u && c.pc<=0xd3afu) {
        const uint8_t frame[]={0x27,0x46,0x69,0x02,0x41};
        NEED(f.active && !f.inner && f.saved_mpr==0x69u && b->mpr[6]==0x6du &&
             match(b,0xd342,us_actor_40fe,sizeof us_actor_40fe));
        if(c.pc>=0xd363u)
            NEED(match(b,0xd363,us_actor_40fe_next,sizeof us_actor_40fe_next));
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
        case 0xd34f:
            if(!(c.p&2u)) {
                NEED(match(b,0xd363,us_actor_40fe_next,sizeof us_actor_40fe_next));
                c.pc=0xd363; n=4;
            } else { c.pc+=2; n=2; }
            break;
        case 0xd363: case 0xd367: {
            NEED(match(b,0xd363,us_actor_40fe_next,sizeof us_actor_40fe_next));
            uint8_t imm=c.pc==0xd363u?3u:7u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>=imm));
            nz(&c,(uint8_t)(c.a-imm)); c.pc+=2; n=2; break;
        }
        case 0xd365: case 0xd369: {
            bool take=c.pc==0xd365u?!(c.p&1u):!!(c.p&1u);
            c.pc=take?0xd383u:(uint16_t)(c.pc+2u); n=take?4:2; break;
        }

        case 0xd36b: case 0xd370:
            NEED(match(b,0xd363,us_actor_40fe_next,sizeof us_actor_40fe_next));
            NEED(rd(b,c.pc==0xd36bu?0x2e00u:0x2e01u,&c.x));
            nz(&c,c.x); c.pc+=3; n=5; break;
        case 0xd36e: case 0xd373: case 0xd380: {
            bool take=c.pc==0xd36eu?!(c.p&2u):!!(c.p&2u);
            uint16_t dest=c.pc==0xd36eu?0xd382u:c.pc==0xd373u?0xd383u:0xd383u;
            c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
        }
        case 0xd375: case 0xd378:
            c.p=(uint8_t)((c.p&~1u)|(c.pc==0xd375u));
            ++c.pc; n=2; break;
        case 0xd376: {
            uint8_t old=c.a; c.a=(uint8_t)(old-3u-(1u-(c.p&1u)));
            c.p=(uint8_t)((c.p&~1u)|(old>=3u+(1u-(c.p&1u))));
            nz(&c,c.a); c.pc+=2; n=2; break;
        }
        case 0xd379: {
            uint8_t v; NEED(rd(b,0x203fu,&v));
            adc(&c,v); c.pc+=2; n=4; break;
        }
        case 0xd37b: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd37d: {
            uint8_t v; NEED(rd(b,0x2e02u,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
            c.pc+=3; n=5; break;
        }
        case 0xd382: NEED(rts(b,&c)); n=7; break;
        case 0xd383: case 0xd398: {
            NEED(rd(b,0x2908u,&c.x)); nz(&c,c.x); c.pc+=3; n=5; break;
        }
        case 0xd386: case 0xd38c: case 0xd392: {
            uint16_t base=c.pc==0xd386u?0x28fcu:c.pc==0xd38cu?0x2900u:0x2904u;
            NEED(rd(b,(uint16_t)(base+c.x),&c.a));
            nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 0xd389: case 0xd38f:
            NEED(wr(b,c.pc==0xd389u?0x290au:0x290bu,c.a)); c.pc+=3; n=5; break;
        case 0xd395:
            NEED(match(b,0xd363,us_actor_40fe_next,sizeof us_actor_40fe_next));
            NEED(call(b,&c,0xd3b0u)); n=7;
            /* The source-qualified $D3B0 dispatcher retains this JSR frame. */
            break;
        case 0xd39b: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd39d: NEED(wr(b,(uint16_t)(0x2904u+c.x),0)); c.pc+=3; n=5; break;
        case 0xd3a0: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd3a1:
            c.p=(uint8_t)((c.p&~1u)|(c.x>=4u)); nz(&c,(uint8_t)(c.x-4u));
            c.pc+=2; n=2; break;
        case 0xd3a3: if(!(c.p&1u)) { c.pc=0xd3a7u; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd3a5: c.x=0; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd3a7: {
            uint8_t v; NEED(rd(b,0x2909u,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v)); nz(&c,(uint8_t)(c.x-v));
            c.pc+=3; n=5; break;
        }
        case 0xd3aa: if(c.p&2u) { c.pc=0xd3afu; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd3ac: NEED(wr(b,0x2908u,c.x)); c.pc+=3; n=5; break;
        case 0xd3af: NEED(rts(b,&c)); n=7; break;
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
            if (f.external_resume_pc==0xd9d2u) {
                NEED(f.inner && f.next_pc==0xdc68u && f.target==0x4e31u &&
                     b->mpr[2]==0x68u && b->mpr[6]==0x6au);
            } else if (f.startup) {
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
            } else if(f.inner && f.next_pc==0xcd9cu) {
                NEED(f.target==0xdcdbu && f.inner_saved_mpr==0x6du && b->mpr[6]==0x6eu);
                /* The bank-$6E rectangle helper remains under main init. */
            } else if(f.inner && f.next_pc==0xdcfbu) {
                NEED(f.target==0xd73bu && f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu);
                /* The bank-$6E rectangle callee remains under main init. */
            } else if(f.inner && f.next_pc==0xdc68u && f.target==0xdbe8u &&
                      b->mpr[6]==0x6au && f.inner_saved_mpr==0x6eu) {
                /* $DC63 selects the bank-$6A index loop. */
            } else if(f.inner && f.next_pc==0xdc1bu && f.target==0xd27eu &&
                      b->mpr[6]==0x6au && f.inner_saved_mpr==0x6eu) {
                /* $DC16 selects the bank-$6A difference helper. */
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
                if(f.next_pc==0x5d8cu)
                    NEED(f.saved_mpr==0x69u && f.inner_saved_mpr==0x6du);
            } else if(f.inner && f.target==0xd156u && f.next_pc==0x5d8cu &&
                      f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu) {
                /* $C51A selects the bank-$6E coordinate upload. */
            } else if(f.inner && f.target==0xd0f8u && f.next_pc==0x5d8cu &&
                      f.inner_saved_mpr==0x6eu && b->mpr[6]==0x6eu) {
                /* $C4F8 selects the bank-$6E inline slot caller. */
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
        case 72: NEED(c.a==(f.external_resume_pc==0xd9d2u ? 0x6au :
            f.next_pc==0xd21cu ? 0x6bu : f.next_pc==0x5d8cu ? f.inner_saved_mpr :
            f.inner ? f.inner_saved_mpr : f.saved_mpr) &&
            theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 74: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 76: NEED(rts(b,&c));
            if(f.external_resume_pc==0xd9d2u) {
                NEED(f.inner && f.next_pc==0xdc68u && f.target==0x4e31u &&
                     c.pc==0xd9d4u && b->mpr[6]==0x6au);
                f.target=0xdbe8u; f.external_resume_pc=0;
            } else if(!f.inner && f.next_pc==0x5d8cu && f.target==0xc141u) {
                NEED(c.pc==0x5d8cu && b->mpr[6]==0x6du && f.inner_saved_mpr==0x6du);
                f.target=0xd342u;
            } else if(f.inner && f.next_pc==0xd763u) {
                NEED(c.pc==0xd763u && b->mpr[6]==0x6eu && f.inner_saved_mpr==0x6eu);
                f.next_pc=0xdcfbu; f.target=0xd73bu;
            } else if(f.inner && f.next_pc==0xdcfbu) {
                NEED(c.pc==0xdcfbu && b->mpr[6]==0x6eu && f.inner_saved_mpr==0x6eu);
                f.next_pc=0xcd9cu; f.inner_saved_mpr=0x6du; f.target=0xdcdbu;
            } else if(f.inner && f.next_pc==0xcd9cu) {
                NEED(c.pc==0xcd9cu && b->mpr[6]==0x6du && f.inner_saved_mpr==0x6du);
                f.next_pc=0; f.inner=false; f.target=0xd342u;
            } else if(f.inner && f.next_pc==0xdc68u && f.target==0xdbe8u) {
                NEED(c.pc==0xdc68u && b->mpr[6]==0x6eu);
                f.next_pc=0; f.inner=false; f.target=0xd8efu;
            } else if(f.inner && f.next_pc==0xdc1bu && f.target==0xd27eu) {
                NEED(c.pc==0xdc1bu && b->mpr[6]==0x6eu);
                f.next_pc=0; f.inner=false; f.target=0xd8efu;
            } else if(f.inner && f.next_pc==0x46c2u && f.target==0xd70cu) {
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
            } else if(f.inner && f.target==0xd156u && f.next_pc==0x5d8cu) {
                NEED((c.pc==0xc51fu || c.pc==0xc559u) && b->mpr[6]==0x6eu && f.inner_saved_mpr==0x6eu &&
                     pair_stack(b,c.sp,2,0xc14du) && pair_stack(b,c.sp,4,0x457du) &&
                     pair_stack(b,c.sp,6,0x4627u) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+8u)),&v) && v==0x6du &&
                     pair_stack(b,c.sp,9,0x5d8bu));
                f.inner=false; f.target=0xc141u; f.inner_saved_mpr=0x6du;
            } else if(f.inner && f.target==0xd0f8u && f.next_pc==0x5d8cu) {
                NEED(c.pc==0xc4fdu && b->mpr[6]==0x6eu && f.inner_saved_mpr==0x6eu &&
                     pair_stack(b,c.sp,3,0xc14du) && pair_stack(b,c.sp,5,0x457du) &&
                     pair_stack(b,c.sp,7,0x4627u) &&
                     rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+9u)),&v) && v==0x6du &&
                     pair_stack(b,c.sp,10,0x5d8bu));
                f.inner=false; f.target=0xc141u; f.inner_saved_mpr=0x6du;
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
