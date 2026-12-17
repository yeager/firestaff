#ifndef THERON_V1_SCENE_PROJECT_ARITHMETIC_H
#define THERON_V1_SCENE_PROJECT_ARITHMETIC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { bool jp; uint32_t tag; } TheronV1SceneProjectArithmeticSource;
typedef struct { uint8_t a,x,y; } TheronV1SceneProjectArithmeticResult;

/* Authenticate the regional $570D/$570F, $59B9/$59BB and $5A74/$5A76
 * instructions through the existing scene projection source reader. */
bool theron_v1_scene_project_arithmetic_read(const uint8_t *,size_t,const char *,
    TheronV1SceneProjectArithmeticSource *);

/* Execute $570D/$570F through its RTS. RAM is the physical MPR1 work bank.
 * The routine owns its arithmetic scratch ($0B/$0D/$11/$13/$14-$1F).
 * The caller owns the CPU stack, flags, mappings and timing. Binary mode
 * only. Entry A/X/Y do not affect the result. Failure leaves RAM unchanged. */
bool theron_v1_scene_project_arithmetic(const TheronV1SceneProjectArithmeticSource *,
    uint8_t *ram,size_t,bool decimal,TheronV1SceneProjectArithmeticResult *);
#endif
