#ifndef NEXUS_V1_GAMEPLAY_CAPTURE_SOURCE_H
#define NEXUS_V1_GAMEPLAY_CAPTURE_SOURCE_H

#include "nexus_v1_gameplay_session.h"

typedef struct Nexus_V1_GameplayCaptureSource Nexus_V1_GameplayCaptureSource;

/* Load the pinned Japanese New Game capture from an external directory.
 * The source owns all returned spans until destruction. No files are modified. */
Nexus_V1_GameplayCaptureSource *nexus_v1_gameplay_capture_source_open(const char *directory);
void nexus_v1_gameplay_capture_source_close(Nexus_V1_GameplayCaptureSource *source);
/* Synchronous launcher provider. Only the authenticated LEV01 start is admitted.
 * The caller installs and validates the texture bank against the active DGN. */
int nexus_v1_gameplay_capture_source_provide(Nexus_V1_Engine *engine, void *source,
    Nexus_V1_GameplayCaptureProfile *profile, Nexus_V1_GameplaySessionSeed *seed,
    const uint8_t **work_ram_high, size_t *size);

#endif
