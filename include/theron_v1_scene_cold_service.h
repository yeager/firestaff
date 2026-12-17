#ifndef THERON_V1_SCENE_COLD_SERVICE_H
#define THERON_V1_SCENE_COLD_SERVICE_H
#include "theron_v1_scene_cold_host.h"

/* CSL/CSH are owned by the caller's clock. False stops the transaction. */
typedef bool (*TheronColdServiceSpeed)(void *context, bool high);
typedef enum {
    THERON_COLD_SERVICE_ERROR=-1,
    THERON_COLD_SERVICE_UNSUPPORTED,
    THERON_COLD_SERVICE_HIGH,
    THERON_COLD_SERVICE_LOW,
    THERON_COLD_SERVICE_RETURNED
} TheronColdServiceResult;

typedef struct {
    TheronV1SceneColdHost *host;
    TheronColdServiceSpeed speed;
    void *context;
    TheronColdServiceResult phase;
    bool bm_signature_unwind;
} TheronV1ColdService;

/* Zero-initialize before use. Supports bounded BM_WRITE and BM_FILES/BM_FREE on a
 * valid empty HUBM directory respectively. No BIOS is mapped. The live bus,
 * VDC status, clock speed and CPU arbitration remain caller owned.
 * A failed I/O can have side effects. Discard the transaction on ERROR.
 * UNSUPPORTED is a preflight rejection and leaves the host untouched. */
TheronColdServiceResult theron_v1_cold_service_begin(TheronV1ColdService *service,
    TheronV1SceneColdHost *host, TheronColdServiceSpeed speed, void *context);

/* One live VDC status read per call. Caller advances hardware between polls
 * and must not run the waiting host concurrently. No timeout or cycle
 * estimate is imposed. RETURNED has already resumed the host. */
TheronColdServiceResult theron_v1_cold_service_poll(TheronV1ColdService *service);
/* Execute one source instruction in the live $FCB8..$FCD2 wait/return.
 * The caller owns clock advancement and delayed IRQ arbitration. The
 * service has already selected high speed and set I before entry. */
TheronColdServiceResult theron_v1_cold_service_wait_step(TheronV1ColdService *,
    unsigned *cycles);
#endif
