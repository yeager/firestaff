#include "theron_v1_scene_intervening_blit.h"
#include "theron_v1_rect_vdc.h"
#include <string.h>

bool theron_v1_scene_intervening_blit_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneInterveningCommand *command,
    const uint8_t (*surfaces)[8], size_t surface_count)
{
    static const uint8_t inline_bytes[5] = {0, 0x0a, 0x16, 0x45, 0x09};
    TheronV1RectSurface surface;
    if (!device || !command || !surfaces || surface_count <= 8u ||
        command->kind != THERON_SCENE_COMMAND_B920 || command->length != 5u ||
        memcmp(command->inline_bytes, inline_bytes, sizeof inline_bytes) ||
        !theron_v1_rect_surface_decode(surfaces[8], &surface))
        return false;
    /* $B920 reads X/Y from the first two inline bytes and the remaining
     * three from the caller stream. $B8C3/$B8DF select $4842+8*8. */
    return theron_v1_rect_draw_to_vdc(device, &surface, command->inline_bytes);
}
