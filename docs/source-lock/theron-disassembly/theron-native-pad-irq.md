# Native physical pad IRQ fragment

The source-authenticated game IRQ calls the pad routine at JP $44B0 or US
$44B6. The native bridge requires the live CPU at that entry with IRQ masked,
the source JSR frame on the live stack, and the physical video-I/O fallback
already connected to the same `TheronV1ScenePhysicalPad`. The existing source
routine verifies the instruction bytes and return frame before executing its
ordered pad writes and reads. It returns to the live caller or takes the
source's reset path. The runtime CPU, mapped bus, line and audio clocks are
shared throughout.

The caller supplies CPU speed and the actual last-cycle interrupt sampling
latch. The bridge advances the shared clocks by each source instruction's
cycles, including its final cycle. The longest supported path takes 92 CPU
cycles. The whole fragment is conservatively preflighted for audio capacity,
line budget and physical frame wrap. A blocked or backpressured call has no
side effects. A callback or device failure after progress faults the clocks;
discard or reconstruct the machine. The fragment cannot cross a frame handoff.

The caller owns interrupt acceptance, the preceding IRQ handler, the live
CPU handoff, the last-cycle latch and the subsequent handler work. The SDL
sampler publishes held bits independently. Neither this bridge nor the SDL
sample schedules an IRQ or derives CPU timing from host time. The ordinary
launcher does not yet execute this bridge.

The media-gated test loads authenticated JP/US BIN/ISO source banks and tests
both source returns, exact fragment cycles, physical pad reads, conservative
preflight and fault handling. Its IRQ entry CPU and stack are controlled
fixtures. It returns 77 when no media paths are supplied.
