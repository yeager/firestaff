# Theron boot scene publication

The boot scene adapter retains the regional text RAM projection and the
bounded initial scene owner. It resolves the party pose from the authenticated
world and checks the profile's track identity before preparing the first
allocation. The selected record supplies the text copied into the regional
stage RAM.

At the source draw boundary, the adapter composes the initial scene into the
caller-owned VDC and publishes a stable display start into the ordinary boot
viewport. The boot render path can then present that viewport. A changed
world pose invalidates the prepared scene. Initialization failures leave the
adapter and receipt unchanged. A publication failure can leave completed VDC
writes and draw shadows in place.

The clock adapter accepts the source clock after its wait and timer clear.
It checks that the live RNG still matches the two seed reads, then uses
those values at the first allocation gate. An in-progress IRQ or an
intervening RNG advance is outside this bounded route.

The cold adapter uses the authenticated initializer pose before the first
teleport. The current native startup stages the teleport result immediately,
so the adapter retains the staged world pose separately and verifies that it
has not changed when publishing. The cold JP trace places the first scene
gate before the teleport. The caller must establish that gate. The adapter
does not schedule it in the production game loop.

The caller supplies the live gate samples, initial owner state, stage,
neighbor flags, scratch rows and display registers. This adapter does not
schedule the gate or model subsequent live mutations. It supports the bounded
text records documented for each region. It does not establish a complete
playable scene.

The optional media test exercises the public launch, authenticated world load,
source clock and display initialization, BAT DMA, scene preparation, VDC
publication and ordinary boot rendering for available JP and US BIN/ISO media.
It compares every published pixel's source index with the native VDC output.
