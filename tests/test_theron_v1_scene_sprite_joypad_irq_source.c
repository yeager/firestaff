#include "theron_v1_scene_joypad_irq_source.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice vdc, before;
static uint16_t words[256];
static unsigned count;

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(count < 256 && address == 0x7f00u + count);
    words[count++] = word;
}

static void check_sprites(void)
{
    TheronV1SceneSpriteIrq s = {0};
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vdc_device_set_vwr_observer(&vdc, observe, NULL);
    count = 0;
    assert(theron_v1_scene_sprite_irq_source(&s, &vdc, false) && !count);
    s.partial_2927 = 1;
    s.gate_2924 = 1;
    s.flags[0] = 3; s.flags[1] = 2;
    s.x_low[0] = 0xff; s.y_low[0] = 0x40;
    before = vdc;
    TheronV1SceneSpriteIrq saved = s;
    assert(!theron_v1_scene_sprite_irq_source(&s, &vdc, true));
    assert(!memcmp(&s, &saved, sizeof s) && !memcmp(&vdc, &before, sizeof vdc));
    vdc.dma.running = true;
    before = vdc;
    assert(!theron_v1_scene_sprite_irq_source(&s, &vdc, false));
    assert(!memcmp(&s, &saved, sizeof s) && !memcmp(&vdc, &before, sizeof vdc));
    vdc.dma.running = false;
    assert(theron_v1_scene_sprite_irq_source(&s, &vdc, false));
    assert(count == 8 && !s.partial_2927 && !s.dirty_2926);
    assert(s.x_low[0] == 1 && s.flags[0] == 3 && s.y_low[0] == 0x42);
    assert(s.x_low[1] == 3 && s.flags[1] == 3 && s.y_low[1] == 0x44);
    const uint16_t expected[] = {0x41,0x162,0x378,0x82,0x43,0x164,0x37a,0x82};
    assert(!memcmp(words, expected, sizeof expected));
    s.dirty_2926 = 1; s.partial_2927 = 7; s.gate_2922 = 1;
    count = 0;
    assert(theron_v1_scene_sprite_irq_source(&s, &vdc, false));
    assert(count == 256 && !s.dirty_2926 && !s.partial_2927);
    assert(words[0] == 0x13f && words[2] == 0x378 && words[3] == 0x82);
    assert(words[254] == 0x3f6 && words[255] == 0x80);
}

/* Original JP dungeon state and isolated one-second direction replays.
 * Values are BaseRAM $2E7A/$2E3A and corresponding VDC SAT[0] words.
 * The private reference states and images are not distributed. */
static void check_reference_axes(void)
{
    static const struct {
        uint8_t source_2e7a, source_2e3a;
        uint16_t sat_y, sat_x;
    } cases[] = {
        {0x78,0x78,0x0b8,0x098},
        {0xb6,0x78,0x0f6,0x098},
        {0x62,0xf2,0x0a2,0x112},
        {0x04,0x14,0x044,0x034},
        {0x78,0x00,0x0b8,0x020}
    };
    for (unsigned i=0;i<sizeof cases/sizeof cases[0];++i) {
        TheronV1SceneSpriteIrq s={0};
        s.partial_2927=1;
        s.x_low[0]=cases[i].source_2e7a;
        s.y_low[0]=cases[i].source_2e3a;
        theron_v1_vdc_device_init(&vdc);
        theron_v1_vdc_device_set_vwr_observer(&vdc,observe,NULL);
        count=0;
        assert(theron_v1_scene_sprite_irq_source(&s,&vdc,false));
        assert(count==8 && words[0]==cases[i].sat_y && words[1]==cases[i].sat_x);
    }
}

static void check_joypad(void)
{
    TheronV1SceneSpriteIrq sprites = {0};
    TheronV1SceneJoypadIrq s = {0};
    for (unsigned first = 0; first < 256; ++first)
        for (unsigned second = 0; second < 256; ++second) {
            uint8_t expected = (uint8_t)~(((first & 15u) << 4u) | (second & 15u));
            TheronV1ScenePadResult result = theron_v1_scene_pad_latch(&s, first, second);
            assert(s.input_28b8 == expected);
            assert(result == (expected == 15 ? THERON_PAD_RESET_E000 : THERON_PAD_RETURN));
        }
    sprites.gate_2922 = 1;
    sprites.partial_2927 = 255;
    assert(theron_v1_scene_joypad_begin(&s, &sprites) == THERON_JOYPAD_DONE);
    assert(sprites.partial_2927 == 0);
    sprites.gate_2922 = 0;
    s.input_28b8 = 0;
    assert(theron_v1_scene_joypad_begin(&s, &sprites) == THERON_JOYPAD_CALL_D26B);
    s.input_28b8 = 1; s.byte_2920 = s.byte_2921 = 7;
    assert(theron_v1_scene_joypad_begin(&s, &sprites) == THERON_JOYPAD_POST_READY);
    assert(!s.byte_2920 && !s.byte_2921);
    for (unsigned input = 0; input < 256; ++input)
        for (unsigned repeat = 0; repeat < 2; ++repeat)
            for (unsigned gate = 0; gate < 2; ++gate) {
                s = (TheronV1SceneJoypadIrq){0};
                s.input_28b8 = input; s.repeat_290c = repeat;
                s.last_291d = 1; s.gate_2e06 = gate;
                sprites.flags[0] = 1; sprites.x_low[0] = 0xa5;
                sprites.y_low[0] = 0x67;
                bool special = (input & 2u) && (input & 0xf0u);
                bool call = special ? !repeat : (gate || (input & 0x0du) != 1u);
                TheronV1SceneJoypadRoute route = theron_v1_scene_joypad_post(&s, &sprites);
                assert(route == (call ? THERON_JOYPAD_CALL_CC4D : THERON_JOYPAD_DONE));
                if (call) {
                    assert(s.zp_c7 == 0xd2 && s.zp_c9 == 0x67);
                    assert(s.zp_cb == (special ? 0 : (input & 0x0du)));
                    /* The external call can change the input byte. */
                    s.input_28b8 = 0x0c;
                    assert(theron_v1_scene_joypad_finish(&s) && s.last_291d == 0x0c);
                } else assert(s.last_291d == (input & 0x0du));
            }
}

int main(void)
{
    check_sprites();
    check_reference_axes();
    check_joypad();
    puts("PASS: source sprite IRQ and joypad call boundaries");
    return 0;
}
