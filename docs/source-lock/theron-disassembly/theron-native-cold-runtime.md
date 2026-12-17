# Native cold runtime entry

The ordinary launch retains the verified bootstrap in its boot profile.
The debug event stream reports whether that bootstrap is available.
The ordinary launcher does not yet own the live machine state required
to bind this controller, so the diagnostic explicitly says machine-unbound.

The native entry binds the cold CPU, physical video I/O, line clock, audio
clock and startup controller at a caller-supplied $40FA boundary.
This is the alternate branch, reached after the
nonzero BM_READ path and its deletion call. The normal zero-result
path returns to $4050 and requires separate continuation. The caller
supplies live CPU/MPR state, horizontal phase,
memory, backup storage, CD I/O, display, palette, audio schedule and
speed callback. The entry verifies the live $40FA code window against
the authenticated bootstrap and preserves CD RAM. It does not initialize
CD loads or manufacture BIOS services, IRQ timing, a scene or playable
state. The runtime must remain
at a stable address while bound.

The runtime can begin incremental scanout at a frame origin using the
same VCE, display and line owner as the CPU. The scanout forwards the
original line callback. Finish publishes the completed frame before
starting the next one. Abort discards staging and restores the callback;
it does not rewind device time. The caller supplies live background Y
and staging storage.
