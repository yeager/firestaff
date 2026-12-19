#include "nexus_v1_title.h"
#include "nexus_v1_title_cg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *root = argc == 2 ? argv[1] : getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_DATA_DIR");
    Nexus_V1_Engine *engine;
    Nexus_TitleScreen first = {0}, cached = {0};
    int result = 1;
    if (!root || !*root) return 77;
    engine = calloc(1, sizeof(*engine));
    if (!engine) return 2;
    if (snprintf(engine->data_dir, sizeof(engine->data_dir), "%s", root) >=
        (int)sizeof(engine->data_dir)) goto done;
    engine->source = NEXUS_SRC_EXTRACTED;
    if (nexus_title_load(&first, engine) ||
        first.retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE ||
        !nexus_v1_title_cg_is_retail(first.retail_title_cg, first.retail_title_cg_size) ||
        !first.pixels || first.width <= 0 || first.height <= 0) goto done;
    /* Exercise the cached title path using the decoded retail surface. */
    engine->ui.surfaces[NEXUS_SURFACE_TITLE].data = first.pixels;
    engine->ui.surfaces[NEXUS_SURFACE_TITLE].w = first.width;
    engine->ui.surfaces[NEXUS_SURFACE_TITLE].h = first.height;
    if (nexus_title_load(&cached, engine) ||
        !nexus_v1_title_cg_is_retail(cached.retail_title_cg, cached.retail_title_cg_size) ||
        cached.retail_title_cg == first.retail_title_cg ||
        memcmp(cached.retail_title_cg, first.retail_title_cg, first.retail_title_cg_size))
        goto done;
    result = 0;
done:
    nexus_title_free(&cached);
    nexus_title_free(&first);
    free(engine);
    if (!result) puts("PASS: both title load paths retain authenticated retail TITLE.CG");
    return result;
}
