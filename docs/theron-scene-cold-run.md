# JP cold scene scan

The cold scan owner composes the supported slot scan, type-6 detach and
ground continuation through $C807. It reads each square through a caller
provided live view and uses the caller's physical bank views. The source
and world media identities must agree. The caller supplies the live $32,
slot window, post-ground shadows and MPR3.

The operation stops before drawing. Interrupts, timing and other handler
types remain caller-owned. A failure after a handler may leave bank
mutations in place. The original-media cold composition test compares the
combined path with the individual operations, using initial map columns
as an explicit cold fixture.
