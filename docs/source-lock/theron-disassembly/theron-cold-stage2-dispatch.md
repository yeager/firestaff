# Stage-two source dispatch

The dispatcher composes the source-locked prefix, CD fade and PSG
dispatcher/return and video initialization projections. It executes one instruction per call,
using the live mapped bus and CPU. The caller advances the clock using
the reported base cycles and owns interrupt arbitration.

The initialized PSG path continues through video initialization and reaches the $E04E save-read boundary through $40E3.
The caller supplies the actual service return using the entry resume API.
The successful read path returns to $4050 and continues through bank
setup to the $E009 CD_READ boundary. The delete call at $4172 remains
an external service boundary. The uninitialized path
stops at $C01D. Neither boundary implies that the rest of startup has
completed. The regional test runs the composed path with authentic
Track 02 data and explicit initial CPU and RAM state.
