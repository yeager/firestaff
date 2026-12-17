# Cold startup controller

The controller composes the bounded native cold/audio execution owner
with the empty-HUBM System Card service projection. The caller supplies
the initial CPU speed and a callback for source CSL/CSH transitions.
Service entry and polling do not infer elapsed time. The caller supplies
elapsed master ticks through service_advance, retains any unconsumed
remainder at a frame boundary, and begins the next frame before retrying.

Service begin performs the supported source effects up to the wait.
Each poll observes one live VDC status. A returned service has resumed
the native CPU. Unsupported services, including $E051, remain external.
The caller owns IRQ acceptance, subline scheduling, speed callback
effects and audio mixing. A failed service can have partial effects
and requires reconstruction from a known state.
