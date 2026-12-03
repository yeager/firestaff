#include "menu_startup_m12.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    M12_AssetScanProgress progress;
    uint64_t tickMs;
} M12_DebugScanEvent;

typedef struct {
    const void* owner;
    int enabled;
    int languageIndex;
    uint64_t startedMs;
    uint64_t lastLogMs;
    M12_DebugScanEvent* events;
    size_t count;
    size_t capacity;
    size_t read;
    size_t dropped;
    int hasLast;
    M12_AssetScanProgress last;
} M12_DebugScanTrace;

static SDL_Mutex* g_debugScanMutex;
static M12_DebugScanTrace g_debugScanTrace;

static int progress_changed(const M12_AssetScanProgress* a,
                            const M12_AssetScanProgress* b) {
    return a->active != b->active ||
           a->cancelRequested != b->cancelRequested ||
           a->cancelled != b->cancelled || a->complete != b->complete ||
           a->totalSteps != b->totalSteps ||
           a->completedSteps != b->completedSteps ||
           a->currentStepPercent != b->currentStepPercent ||
           strcmp(a->currentGameId, b->currentGameId) != 0 ||
           strcmp(a->currentTask, b->currentTask) != 0 ||
           strcmp(a->currentPath, b->currentPath) != 0;
}

static SDL_Mutex* debug_scan_mutex(void) {
    if (!g_debugScanMutex) g_debugScanMutex = SDL_CreateMutex();
    return g_debugScanMutex;
}

void M12_StartupMenu_DebugScanTraceBegin(const void* owner, int enabled,
                                         int languageIndex,
                                         uint64_t startedMs) {
    SDL_Mutex* mutex = debug_scan_mutex();
    if (mutex) SDL_LockMutex(mutex);
    free(g_debugScanTrace.events);
    memset(&g_debugScanTrace, 0, sizeof(g_debugScanTrace));
    g_debugScanTrace.owner = owner;
    g_debugScanTrace.enabled = enabled ? 1 : 0;
    g_debugScanTrace.languageIndex = languageIndex;
    g_debugScanTrace.startedMs = startedMs;
    if (mutex) SDL_UnlockMutex(mutex);
}

void M12_StartupMenu_DebugScanTraceRecord(
    const void* owner, const M12_AssetScanProgress* progress) {
    SDL_Mutex* mutex;
    M12_DebugScanTrace* trace = &g_debugScanTrace;
    if (!owner || !progress) return;
    mutex = debug_scan_mutex();
    if (mutex) SDL_LockMutex(mutex);
    if (trace->owner != owner || !trace->enabled ||
        (trace->hasLast && !progress_changed(progress, &trace->last))) {
        if (mutex) SDL_UnlockMutex(mutex);
        return;
    }
    if (trace->read > 0U) {
        size_t pending = trace->count - trace->read;
        if (pending > 0U) {
            memmove(trace->events, trace->events + trace->read,
                    pending * sizeof(*trace->events));
        }
        trace->count = pending;
        trace->read = 0U;
    }
    if (trace->count == trace->capacity) {
        size_t nextCapacity = trace->capacity ? trace->capacity * 2U : 64U;
        M12_DebugScanEvent* nextEvents =
            nextCapacity > trace->capacity &&
            nextCapacity <= SIZE_MAX / sizeof(*nextEvents)
                ? (M12_DebugScanEvent*)realloc(
                      trace->events, nextCapacity * sizeof(*nextEvents))
                : NULL;
        if (nextEvents) {
            trace->events = nextEvents;
            trace->capacity = nextCapacity;
        }
    }
    if (trace->count < trace->capacity) {
        M12_DebugScanEvent* event = &trace->events[trace->count++];
        event->progress = *progress;
        event->tickMs = SDL_GetTicks();
        trace->last = *progress;
        trace->hasLast = 1;
    } else {
        ++trace->dropped;
    }
    if (mutex) SDL_UnlockMutex(mutex);
}

void M12_StartupMenu_DebugScanTraceDrain(const void* owner) {
    M12_DebugScanTrace* trace = &g_debugScanTrace;
    SDL_Mutex* mutex = debug_scan_mutex();
    if (!owner || !mutex) return;
    for (;;) {
        M12_DebugScanEvent event;
        size_t dropped = 0U;
        int hasEvent = 0;
        int languageIndex;
        uint64_t startedMs;
        uint64_t lastLogMs;
        if (mutex) SDL_LockMutex(mutex);
        if (trace->owner == owner && trace->read < trace->count) {
            event = trace->events[trace->read++];
            languageIndex = trace->languageIndex;
            startedMs = trace->startedMs;
            lastLogMs = trace->lastLogMs;
            hasEvent = 1;
        } else if (trace->owner == owner && trace->dropped > 0U) {
            dropped = trace->dropped;
            trace->dropped = 0U;
            languageIndex = trace->languageIndex;
            startedMs = trace->startedMs;
            lastLogMs = trace->lastLogMs;
        } else {
            languageIndex = 0;
            startedMs = 0U;
            lastLogMs = 0U;
        }
        if (trace->owner == owner && trace->read == trace->count) {
            trace->read = 0U;
            trace->count = 0U;
        }
        if (mutex) SDL_UnlockMutex(mutex);
        if (!hasEvent) {
            if (dropped > 0U) {
                fprintf(stderr,
                        "firestaff: scan debug events dropped=%zu (memory allocation failed)\n",
                        dropped);
            }
            break;
        }
        {
            uint64_t elapsedMs = event.tickMs >= startedMs
                ? event.tickMs - startedMs : 0U;
            uint64_t deltaMs = lastLogMs > 0U && elapsedMs >= lastLogMs
                ? elapsedMs - lastLogMs : 0U;
            const char* gameLabel = event.progress.currentGameId[0]
                ? M12_StartupMenu_GameDisplayTitleForLocale(
                      languageIndex, event.progress.currentGameId)
                : "";
            const char* taskLabel = M12_StartupMenu_ScanTaskDisplayForLocale(
                languageIndex, event.progress.currentTask);
            fprintf(stderr,
                    "firestaff: scan elapsed-ms=%llu delta-ms=%llu progress=%zu%% game=%s game-label=\"%s\" task=%s task-label=\"%s\" path=%s\n",
                    (unsigned long long)elapsedMs,
                    (unsigned long long)deltaMs,
                    event.progress.totalSteps > 0U
                        ? (event.progress.completedSteps * 100U +
                           event.progress.currentStepPercent) /
                              event.progress.totalSteps
                        : 0U,
                    event.progress.currentGameId[0]
                        ? event.progress.currentGameId : "all",
                    gameLabel ? gameLabel : "",
                    event.progress.currentTask,
                    taskLabel ? taskLabel : "",
                    event.progress.currentPath[0]
                        ? event.progress.currentPath : "(none)");
            if (mutex) SDL_LockMutex(mutex);
            if (trace->owner == owner) trace->lastLogMs = elapsedMs;
            if (mutex) SDL_UnlockMutex(mutex);
        }
    }
}

void M12_StartupMenu_DebugScanTraceDestroy(const void* owner) {
    /* A cancelled scan may still have queued events. Destruction happens
     * after the worker joins, so flush them from the caller/UI thread. */
    M12_StartupMenu_DebugScanTraceDrain(owner);
    SDL_Mutex* mutex = debug_scan_mutex();
    if (mutex) SDL_LockMutex(mutex);
    if (g_debugScanTrace.owner == owner) {
        free(g_debugScanTrace.events);
        memset(&g_debugScanTrace, 0, sizeof(g_debugScanTrace));
    }
    if (mutex) SDL_UnlockMutex(mutex);
}
