#ifndef THERON_V1_HOST_PHYSICAL_PAD_H
#define THERON_V1_HOST_PHYSICAL_PAD_H
#include "theron_v1_scene_physical_pad.h"
#include "menu_input_m12.h"

typedef enum {
    THERON_HOST_PAD_TITLE_RUN,
    THERON_HOST_PAD_STARTUP_SELECT,
    THERON_HOST_PAD_DUNGEON
} TheronV1HostPadMode;
/* Translate one held desktop token into physical bits. The caller selects
 * the live source context and owns sampling time. Unsupported input leaves
 * out unchanged. */
bool theron_v1_host_physical_pad_add(TheronV1HostPadMode,M12_MenuInput,
    uint8_t held,uint8_t *out);
/* Native standard-pad bindings treat desktop Accept as physical I in the
 * dungeon. Keep the legacy semantic Accept behavior in the generic adapter. */
bool theron_v1_host_native_pad_add(TheronV1HostPadMode,M12_MenuInput,
    uint8_t held,uint8_t *out);
/* SDL Start/Back have default M12 inventory/rest bindings. Those commands
 * have no native pad translation. Preserve explicitly remapped actions and
 * translate only the default bindings to the physical Run/Select switches. */
typedef enum {
    THERON_HOST_SYSTEM_START,
    THERON_HOST_SYSTEM_BACK
} TheronV1HostSystemButton;
bool theron_v1_host_native_system_pad(TheronV1HostSystemButton,
    M12_MenuInput mapped,uint8_t held,uint8_t *out);
/* Mouse port buttons use the same low nibble as the source pad. Only
 * explicit button tokens are accepted; directional tokens remain motion.
 * In title mode ACCEPT supplies the physical Run bit. */
bool theron_v1_host_mouse_button_add(TheronV1HostPadMode,M12_MenuInput,
    uint8_t held,uint8_t *out);
/* Native mouse-port keyboard/gamepad buttons use the same Accept
 * translation while leaving direction tokens to the mouse device. */
bool theron_v1_host_native_mouse_button_add(TheronV1HostPadMode,M12_MenuInput,
    uint8_t held,uint8_t *out);
uint8_t theron_v1_host_mouse_buttons(uint8_t held,bool left,bool right);
/* Merge desktop mouse controls into a standard pad without losing held
 * keyboard/gamepad directions. A nonzero panel value is an explicit host
 * control chord. The title's primary button supplies Run. */
uint8_t theron_v1_host_native_mouse_pad(TheronV1HostPadMode,uint8_t held,
    uint8_t panel,bool left,bool right,bool focused);
/* Native pointer steering owns clicks when no direction is held. When
 * keyboard or gamepad directions are held, the mouse buttons supply the
 * corresponding physical buttons alongside movement. */
uint8_t theron_v1_host_native_direction_chord(uint8_t held,bool left,bool right,
    bool focused);
/* Publish only the held bits. Preserve the physical port's select latch and
 * fallback owners. An unfocused sample releases all buttons. */
bool theron_v1_host_physical_pad_publish(TheronV1ScenePhysicalPad *,
    uint8_t held,bool focused);
#endif
