#include "nexus_v1_scene_resources.h"
#include "nexus_v1_engine.h"

#include <stdlib.h>

const uint8_t *nexus_v1_engine_scene_dm(Nexus_V1_Engine *engine, size_t *size)
{
    if (size) *size = 0;
    if (!engine || !size) return NULL;
    if (!engine->saturn_motion_dm_checked) {
        int length = 0;
        uint8_t *bytes = nexus_v1_read_file(engine, "DM.BIN", &length);
        const char *md5 = nexus_v1_known_file_md5("DM.BIN");
        if (bytes && length > 0 &&
            nexus_v1_dgn_bytes_match_canonical_md5(bytes, length, md5)) {
            engine->saturn_motion_dm = bytes;
            engine->saturn_motion_dm_size = length;
        } else {
            free(bytes);
        }
        engine->saturn_motion_dm_checked = 1;
    }
    if (!engine->saturn_motion_dm || engine->saturn_motion_dm_size <= 0)
        return NULL;
    *size = (size_t)engine->saturn_motion_dm_size;
    return engine->saturn_motion_dm;
}
