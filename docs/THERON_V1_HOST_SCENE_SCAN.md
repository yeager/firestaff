# Theron host scene scan

The host scan adapter publishes a pending JP or US scene at the first
qualifying active display line, before forwarding the line-start event
to the caller. Other scan events retain their source order. A stale
world pose rejects publication before the line-start callback.

The caller supplies the device, VCE state, pending presentation and
framebuffer. It owns CPU execution, IRQ delivery and source draw state.
A failed scan may have advanced the clock or consumed a draw, so the
caller must recover or discard that clock.

The regional tests use authenticated JP and US BIN/ISO media. They
exercise pending draws, stale pose rejection, event order and repeated
frames. The adapter is available to a host loop with a source-owned
scene producer. SDL runtime integration remains open.
