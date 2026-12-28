#ifndef NEXUS_V1_TITLE_CAPTURE_SOURCE_H
#define NEXUS_V1_TITLE_CAPTURE_SOURCE_H

#include "nexus_v1_title.h"
#include "nexus_v1_engine.h"

/* Install the pinned Japanese title scene for debug runs. The directory
 * contains wram-hi.bin and vdp1-vram.bin. Failure preserves the title. */
int nexus_v1_title_capture_install(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, const char *directory);

/* Build the title scene from the verified retail platform bootstrap. */
int nexus_v1_title_bootstrap_install(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine);

#endif
