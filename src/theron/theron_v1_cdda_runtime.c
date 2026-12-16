#include "theron_v1_cdda_runtime.h"

#include <stddef.h>

static Theron_V1_CddaRuntimeResult apply(
    Theron_V1_CddaRuntime *runtime, const Theron_V1_CddaSequence *next,
    const Theron_V1_CddaCommands *commands, const char *cue, const char *md5,
    unsigned *completed)
{
    for (unsigned i = 0; i < commands->count; ++i) {
        const Theron_V1_CddaCommand *command = &commands->commands[i];
        bool ok = command->command == THERON_V1_AUDIO_CD_PLAY ?
            theron_v1_cdda_transport_play(&runtime->transport, command, cue, md5) :
            theron_v1_cdda_transport_control(&runtime->transport, command);
        if (!ok) return THERON_V1_CDDA_RUNTIME_TRANSPORT_ERROR;
        if (completed) *completed = i + 1u;
    }
    runtime->sequence = *next;
    return THERON_V1_CDDA_RUNTIME_OK;
}

Theron_V1_CddaRuntimeResult theron_v1_cdda_runtime_request(
    Theron_V1_CddaRuntime *runtime, const char *cue, const char *md5,
    unsigned *completed)
{
    Theron_V1_CddaSequence next;
    Theron_V1_CddaCommands commands;
    if (completed) *completed = 0;
    if (!runtime) return THERON_V1_CDDA_RUNTIME_INVALID;
    next = runtime->sequence;
    if (!theron_v1_source_cdda_request(&next, &commands))
        return THERON_V1_CDDA_RUNTIME_INVALID;
    return apply(runtime, &next, &commands, cue, md5, completed);
}

Theron_V1_CddaRuntimeResult theron_v1_cdda_runtime_service(
    Theron_V1_CddaRuntime *runtime, uint8_t zp3d, const char *cue,
    const char *md5, unsigned *completed)
{
    Theron_V1_CddaSequence next;
    Theron_V1_CddaCommands commands;
    Theron_V1_CddaSubq subq, *status = NULL;
    Theron_V1_CddaServiceResult result;
    if (completed) *completed = 0;
    if (!runtime) return THERON_V1_CDDA_RUNTIME_INVALID;
    next = runtime->sequence;
    if (theron_v1_source_cdda_main_eligible(zp3d) &&
        theron_v1_source_cdda_needs_subq(&next)) {
        if (!theron_v1_cdda_transport_subq(&runtime->transport, &subq))
            return THERON_V1_CDDA_RUNTIME_TRANSPORT_ERROR;
        status = &subq;
    }
    result = theron_v1_source_cdda_service(&next, zp3d, status, &commands);
    if (result == THERON_V1_CDDA_SERVICE_SKIPPED)
        return THERON_V1_CDDA_RUNTIME_SKIPPED;
    if (result != THERON_V1_CDDA_SERVICE_POLLED)
        return THERON_V1_CDDA_RUNTIME_INVALID;
    return apply(runtime, &next, &commands, cue, md5, completed);
}

bool theron_v1_cdda_runtime_irq(Theron_V1_CddaRuntime *runtime,
                                  uint8_t vdc_status)
{
    return runtime && theron_v1_source_cdda_irq(&runtime->sequence, vdc_status);
}

Theron_V1_CddaTransportStatus theron_v1_cdda_runtime_pump(
    Theron_V1_CddaRuntime *runtime)
{
    return theron_v1_cdda_transport_pump(runtime ? &runtime->transport : NULL);
}

void theron_v1_cdda_runtime_stop(Theron_V1_CddaRuntime *runtime)
{
    if (!runtime) return;
    theron_v1_cdda_transport_stop(&runtime->transport);
    runtime->sequence = (Theron_V1_CddaSequence){0};
}
