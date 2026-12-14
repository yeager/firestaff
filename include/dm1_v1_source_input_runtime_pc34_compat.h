#ifndef DM1_V1_SOURCE_INPUT_RUNTIME_PC34_COMPAT_H
#define DM1_V1_SOURCE_INPUT_RUNTIME_PC34_COMPAT_H
struct GameWorld_Compat;
enum DM1SourceInputDiscardReasonPc34_Compat {
    DM1_SOURCE_INPUT_F0314_WAKE_PC34 = 1,
    DM1_SOURCE_INPUT_MAP_ENTRY_PC34 = 2
};
/* Borrowed synchronous source owner, separate from sound/inventory. admit
 * is read-only and runs BEFORE native effects. Once admitted, the binding
 * must remain stable for the call and discard cannot fail: it restores only
 * frontend rest/list mirrors and performs raw-ring + accepted FIFO F0357.
 * No World/timeline/hash/RNG/gameplay/target sampling belongs to callbacks. */
typedef struct DM1SourceInputRuntimePc34_Compat {
    void *user;
    int (*admit)(void *user, const struct GameWorld_Compat *world);
    void (*discard)(void *user, struct GameWorld_Compat *world,
                    enum DM1SourceInputDiscardReasonPc34_Compat reason);
} DM1SourceInputRuntimePc34_Compat;
#endif
