#include "nexus_v1_title_presentation.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    static uint8_t rgba[NEXUS_FB_W * NEXUS_FB_H * 4U];
    static uint8_t saved[sizeof(rgba)];
    Nexus_V1_SceneCamera camera, original_camera;
    Nexus_V1_SceneWindow window, original_window;
    Nexus_V1_TitleSceneMenuInput menu = {0};
    Nexus_V1_RetailTitleMenuState configuration = {0};

    memset(rgba, 0x5a, sizeof(rgba));
    memcpy(saved, rgba, sizeof(rgba));
    memset(&camera, 0x3c, sizeof(camera));
    memset(&window, 0x3c, sizeof(window));
    memcpy(&original_camera, &camera, sizeof(camera));
    memcpy(&original_window, &window, sizeof(window));

    /* Missing scene state cannot publish a frame in any mode. */
    assert(!nexus_v1_title_present_rgba(NEXUS_V1_TITLE_PRESENTATION_SCENE, NULL,
        NULL, NULL, NULL, NULL, NULL, 0, 0, NULL, 0, NULL, NULL, NULL, 0,
        &camera, &window, NULL, rgba, sizeof(rgba)));
    assert(!nexus_v1_title_present_rgba(NEXUS_V1_TITLE_PRESENTATION_PROMPT, NULL,
        NULL, NULL, NULL, NULL, NULL, 0, 0, NULL, 0, NULL, NULL, NULL, 0,
        &camera, &window, NULL, rgba, sizeof(rgba)));
    assert(!nexus_v1_title_present_rgba(NEXUS_V1_TITLE_PRESENTATION_MENU, NULL,
        NULL, NULL, NULL, NULL, NULL, 0, 0, NULL, 0, NULL, NULL, NULL, 0,
        &camera, &window, &menu, rgba, sizeof(rgba)));
    assert(!nexus_v1_title_present_rgba(NEXUS_V1_TITLE_PRESENTATION_SCENE, NULL,
        NULL, NULL, NULL, NULL, NULL, 0, 0, NULL, 0, NULL, NULL, NULL, 0,
        &camera, &window, NULL, rgba, sizeof(rgba) - 1U));
    configuration.menu_active = configuration.configuration_active = 1;
    assert(!nexus_v1_title_present_configuration_rgba(NULL, &configuration,
        NULL, NULL, NULL, NULL, NULL, 0, 0, NULL, 0, NULL, NULL, NULL, 0,
        &camera, &window, NULL, 0, NULL, rgba, sizeof(rgba)));
    assert(!memcmp(rgba, saved, sizeof(rgba)));
    assert(!memcmp(&camera, &original_camera, sizeof(camera)));
    assert(!memcmp(&window, &original_window, sizeof(window)));
    return 0;
}
