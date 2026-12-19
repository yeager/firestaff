#include "nexus_v1_title_host_binding.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    Nexus_TitleScreen title = {0};
    Nexus_V1_TitleHostBinding binding = {0};
    uint8_t rgba[8], before[8];
    memset(rgba, 0x5a, sizeof(rgba));
    memcpy(before, rgba, sizeof(before));
    assert(!nexus_v1_title_host_bind(NULL, &binding));
    assert(!nexus_v1_title_host_bind(&title, &binding));
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    title.scene_binding = &binding;
    assert(!nexus_v1_title_host_bind(&title, &binding));
    assert(title.scene_binding == &binding);
    assert(!nexus_v1_title_host_render(&title, NEXUS_V1_TITLE_PRESENTATION_MENU,
        rgba, sizeof(rgba)));
    assert(!memcmp(rgba, before, sizeof(rgba)));
    assert(nexus_v1_title_host_bind(&title, NULL));
    assert(!title.scene_binding);
    return 0;
}
