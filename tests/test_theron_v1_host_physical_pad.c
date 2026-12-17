#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint8_t held=0,out=0;
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_TITLE_RUN,M12_MENU_INPUT_ACCEPT,held,&out));
    assert(out==THERON_PAD_RUN); held=out;
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_TITLE_RUN,M12_MENU_INPUT_ACTION,held,&out));
    assert(out==(THERON_PAD_RUN|THERON_PAD_I));
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_STARTUP_SELECT,M12_MENU_INPUT_ACCEPT,0,&out));
    assert(out==THERON_PAD_I);
    assert(!theron_v1_host_physical_pad_add(THERON_HOST_PAD_DUNGEON,M12_MENU_INPUT_ACCEPT,out,&out));
    assert(out==THERON_PAD_I);
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_DUNGEON,M12_MENU_INPUT_TURN_LEFT,out,&out));
    assert(out==(THERON_PAD_I|THERON_PAD_II|THERON_PAD_LEFT));
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_DUNGEON,M12_MENU_INPUT_STRAFE_RIGHT,out,&out));
    assert(out==(THERON_PAD_I|THERON_PAD_II|THERON_PAD_LEFT|THERON_PAD_RIGHT));
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_STARTUP_SELECT,M12_MENU_INPUT_TURN_LEFT,0,&out));
    assert(out==THERON_PAD_LEFT);
    assert(theron_v1_host_physical_pad_add(THERON_HOST_PAD_DUNGEON,M12_MENU_INPUT_BACK,out,&out));
    assert(out==(THERON_PAD_LEFT|THERON_PAD_II));
    assert(!theron_v1_host_physical_pad_add((TheronV1HostPadMode)99,M12_MENU_INPUT_UP,0,&out));
    out=0;
    assert(theron_v1_host_mouse_button_add(THERON_HOST_PAD_TITLE_RUN,
        M12_MENU_INPUT_ACCEPT,0,&out) && out==THERON_PAD_RUN);
    assert(theron_v1_host_mouse_button_add(THERON_HOST_PAD_TITLE_RUN,
        M12_MENU_INPUT_ACTION,out,&out) && out==(THERON_PAD_RUN|THERON_PAD_I));
    assert(!theron_v1_host_mouse_button_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_TURN_LEFT,out,&out));
    assert(!theron_v1_host_mouse_button_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_ACCEPT,out,&out));
    for (unsigned held=0;held<256;held++) for (unsigned buttons=0;buttons<4;buttons++)
        assert(theron_v1_host_mouse_buttons((uint8_t)held,buttons&1u,buttons&2u)==
            ((held&15u)|buttons));
    out=(uint8_t)(THERON_PAD_LEFT|THERON_PAD_II);
    TheronV1ScenePhysicalPad pad={.select=3};
    assert(theron_v1_host_physical_pad_publish(&pad,out,true));
    uint8_t v=0;
    assert(theron_v1_scene_physical_pad_read(&pad,0x1ff000,&v) && v==0x37);
    assert(pad.select==3 && pad.held==out);
    assert(theron_v1_host_physical_pad_publish(&pad,out,false));
    assert(pad.select==3 && !pad.held);
    puts("PASS: held desktop to physical Theron pad");
    return 0;
}
