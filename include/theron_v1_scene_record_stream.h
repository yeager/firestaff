#ifndef THERON_V1_SCENE_RECORD_STREAM_H
#define THERON_V1_SCENE_RECORD_STREAM_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Decoded source bytes followed by the two source terminator bytes.
 * This is a text stream, not a stage record or a rendered string. */
typedef struct {
    uint16_t packed[17], length[17];
    uint8_t bytes[17][256], valid[17], newlines[17], first_three_fit[17];
    bool ready;
} TheronV1SceneRecordStreams;

/* Authenticate the complete image and retain the bounded $82-mode output
 * of the seventeen type-2 table entries. Failure leaves output unchanged.
 * The caller owns selection and must establish the record's use. */
bool theron_v1_scene_record_streams_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordStreams *out);
bool theron_v1_scene_record_streams_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRecordStreams *out);
#endif
