# Theron cold scene composition

The optional JP integration test combines the nested startup schedule,
initializer, reconstructed direction-zero scan slots, live bank detachment, ground lookup
and first $C807 draw. It compares 3,392 ordered VWR commits and the resulting
VDC state against the direct native draw. Both JP BIN and ISO are supported.

The test reconstructs direction-zero slots from authenticated media and
compares them with the private run30 RAM capture. Other window bytes and
the camera selector are still supplied by the capture at handler returns.
The test initializes banks from authenticated Track 02 and applies the
modeled detach mutations to those banks. BIOS display shadows and IRQ
delivery are explicit inputs. The test does not execute the full CPU or
prove that the native host schedules the same interrupts.

Set `FIRESTAFF_THERON_COLD_CAPTURE_PREFIX` to the private capture prefix
whose `.before.ram` file matches the recorded identity. Set
`FIRESTAFF_THERON_TRACK02_JP_RAW` or
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the authentic media. Missing inputs
skip the test. No capture or game media is distributed.

The JP and US presentation bridges can bind a successful cold draw to the
production render adapter and publish at a caller-supplied stable display boundary. It
checks the world pose before publication and consumes the draw on publication.
The caller still owns timing, IRQ delivery and display stability. The host scan can publish only the viewport snapshot, allowing the ordinary
M11 draw path to supply its framebuffer later. M11 does not yet schedule
the source draw and scan.

The host scan interface also supports advancing a single physical line after
frame begin. The caller owns CPU work, DMA and IRQ delivery through callbacks.
The full-frame helper uses the same step operation and retains its bounded
wrap limit. Partial failure requires caller recovery.

The US initial-draw adapter resolves the name from the US stage RAM and
validates its regional pointers and termination before composing the ordered
VDC writes. The media test compares this route with the explicit text route
for all four stages using names decoded from authentic US records. This does
not establish US cold scheduling or a captured US screen.

The JP composition now derives the camera scratch and selected stage
bounds from the existing source projections. It compares these values,
the active count and previous stage independently against the private
RAM capture. The remaining $2DF3 and prior $292B/$292E shadows are still
supplied by the capture pending their source ownership.
