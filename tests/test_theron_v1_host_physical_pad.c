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
    /* Only the shared default Start/Back bindings become native switches.
     * Remapping or unbinding either button must not produce an extra bit. */
    for (unsigned h=0;h<256;++h) {
        assert(theron_v1_host_native_system_pad(THERON_HOST_SYSTEM_START,
            M12_MENU_INPUT_INVENTORY_TOGGLE,(uint8_t)h,&out));
        assert(out==(uint8_t)(h|THERON_PAD_RUN));
        assert(theron_v1_host_native_system_pad(THERON_HOST_SYSTEM_BACK,
            M12_MENU_INPUT_REST_TOGGLE,(uint8_t)h,&out));
        assert(out==(uint8_t)(h|THERON_PAD_SELECT));
        out=(uint8_t)h;
        assert(!theron_v1_host_native_system_pad(THERON_HOST_SYSTEM_START,
            M12_MENU_INPUT_ACCEPT,(uint8_t)h,&out) && out==h);
        assert(!theron_v1_host_native_system_pad(THERON_HOST_SYSTEM_BACK,
            M12_MENU_INPUT_NONE,(uint8_t)h,&out) && out==h);
        assert(!theron_v1_host_native_system_pad((TheronV1HostSystemButton)99,
            M12_MENU_INPUT_REST_TOGGLE,(uint8_t)h,&out) && out==h);
    }
    assert(!theron_v1_host_native_system_pad(THERON_HOST_SYSTEM_START,
        M12_MENU_INPUT_INVENTORY_TOGGLE,0,NULL));
    /* Native keyboard and gamepad Accept share the same standard-pad
     * translation. Preserve Run at title and merge I with held motion. */
    assert(theron_v1_host_native_pad_add(THERON_HOST_PAD_TITLE_RUN,
        M12_MENU_INPUT_ACCEPT,0,&out) && out==THERON_PAD_RUN);
    assert(theron_v1_host_native_pad_add(THERON_HOST_PAD_STARTUP_SELECT,
        M12_MENU_INPUT_ACCEPT,0,&out) && out==THERON_PAD_I);
    assert(theron_v1_host_native_pad_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_ACCEPT,THERON_PAD_LEFT,&out) &&
        out==(THERON_PAD_LEFT|THERON_PAD_I));
    assert(!theron_v1_host_native_pad_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_NONE,out,&out) && out==(THERON_PAD_LEFT|THERON_PAD_I));
    assert(theron_v1_host_native_mouse_button_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_ACCEPT,0,&out) && out==THERON_PAD_I);
    assert(theron_v1_host_native_mouse_button_add(THERON_HOST_PAD_TITLE_RUN,
        M12_MENU_INPUT_ACCEPT,0,&out) && out==THERON_PAD_RUN);
    assert(!theron_v1_host_native_mouse_button_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_LEFT,out,&out) && out==THERON_PAD_RUN);
    assert(!theron_v1_host_mouse_button_add(THERON_HOST_PAD_DUNGEON,
        M12_MENU_INPUT_ACCEPT,out,&out) && out==THERON_PAD_RUN);
    out=THERON_PAD_I;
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
            ((held&15u)|((buttons&1u)?2u:0u)|((buttons&2u)?1u:0u)));
    /* Standard-pad mouse buttons must coexist with keyboard movement.
     * A selected panel chord is also merged, never substituted. */
    for (unsigned held=0;held<256;held++) for (unsigned buttons=0;buttons<4;buttons++) {
        uint8_t result=theron_v1_host_native_mouse_pad(THERON_HOST_PAD_DUNGEON,
            (uint8_t)held,THERON_PAD_LEFT|THERON_PAD_II,buttons&1u,buttons&2u,true);
        assert(result==(held|((buttons&1u)?(THERON_PAD_LEFT|THERON_PAD_II):0u)|
            ((buttons&2u)?THERON_PAD_II:0u)));
        assert(theron_v1_host_native_mouse_pad(THERON_HOST_PAD_DUNGEON,
            (uint8_t)held,THERON_PAD_UP,buttons&1u,buttons&2u,false)==held);
    }
    assert(theron_v1_host_native_mouse_pad(THERON_HOST_PAD_TITLE_RUN,
        THERON_PAD_UP,0,true,false,true)==(THERON_PAD_UP|THERON_PAD_RUN));
    assert(theron_v1_host_native_mouse_pad(THERON_HOST_PAD_DUNGEON,
        THERON_PAD_UP,0,true,true,true)==(THERON_PAD_UP|THERON_PAD_I|THERON_PAD_II));
    /* Without a direction, mouse buttons belong to pointer steering.
     * With a direction, both buttons remain available at the same poll. */
    for (unsigned held=0;held<256;held++) for (unsigned buttons=0;buttons<4;buttons++) {
        unsigned extra=(held&0xf0u) ? buttons : 0u;
        assert(theron_v1_host_native_direction_chord((uint8_t)held,
            (buttons&1u)!=0,(buttons&2u)!=0,true)==(held|extra));
        assert(theron_v1_host_native_direction_chord((uint8_t)held,
            (buttons&1u)!=0,(buttons&2u)!=0,false)==held);
    }
    assert(theron_v1_host_native_direction_chord(THERON_PAD_LEFT,true,true,true)==
        (THERON_PAD_LEFT|THERON_PAD_I|THERON_PAD_II));
    assert(theron_v1_host_native_direction_chord(THERON_PAD_UP,true,false,true)==
        (THERON_PAD_UP|THERON_PAD_I));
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
