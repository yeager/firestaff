#include "theron_v1_host_held_direction.h"
#include "theron_v1_host_pad_adapter.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>

int main(void)
{
    static const struct { M12_MenuInput input; uint8_t bits; } cases[]={
        {M12_MENU_INPUT_UP,THERON_PAD_UP},
        {M12_MENU_INPUT_DOWN,THERON_PAD_DOWN},
        {M12_MENU_INPUT_STRAFE_LEFT,THERON_PAD_LEFT},
        {M12_MENU_INPUT_STRAFE_RIGHT,THERON_PAD_RIGHT},
        {M12_MENU_INPUT_TURN_LEFT,THERON_PAD_LEFT|THERON_PAD_II},
        {M12_MENU_INPUT_TURN_RIGHT,THERON_PAD_RIGHT|THERON_PAD_II}
    };
    for (unsigned held=0;held<256;held++) {
        for (unsigned i=0;i<sizeof cases/sizeof cases[0];i++) {
            uint8_t out=0;
            assert(theron_v1_host_held_direction_add(cases[i].input,held,&out));
            assert(out==(held|cases[i].bits));
            TheronV1PadReads reads=theron_v1_host_pad_reads(out);
            assert((uint8_t)~((reads.first<<4)|reads.second)==out);
        }
        uint8_t out=0x5a;
        assert(!theron_v1_host_held_direction_add(M12_MENU_INPUT_ACTION,held,&out));
        assert(out==0x5a);
        assert(theron_v1_host_held_button_add(M12_MENU_INPUT_ACTION,
            (uint8_t)held,&out));
        assert(out==(held|THERON_PAD_I));
        TheronV1PadReads button_reads=theron_v1_host_pad_reads(out);
        assert((uint8_t)~((button_reads.first<<4)|button_reads.second)==out);
        out=0x5a;
        assert(!theron_v1_host_held_button_add(M12_MENU_INPUT_ACCEPT,held,&out));
        assert(out==0x5a);
    }
    uint8_t held=0;
    assert(theron_v1_host_held_direction_add(M12_MENU_INPUT_STRAFE_LEFT,held,&held));
    assert(held==THERON_PAD_LEFT);
    assert(theron_v1_host_held_direction_add(M12_MENU_INPUT_UP,held,&held));
    assert(held==(THERON_PAD_LEFT|THERON_PAD_UP));
    assert(theron_v1_host_held_direction_add(M12_MENU_INPUT_TURN_RIGHT,held,&held));
    assert(held==(THERON_PAD_LEFT|THERON_PAD_UP|THERON_PAD_RIGHT|THERON_PAD_II));
    assert(!theron_v1_host_held_direction_add(M12_MENU_INPUT_UP,0,NULL));
    assert(!theron_v1_host_held_button_add(M12_MENU_INPUT_ACTION,0,NULL));
    puts("PASS: Theron held direction and button pad");
    return 0;
}
