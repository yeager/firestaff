# Cold host CD routing

After binding the native cold runtime or stage-two owner, attach a bound
`TheronV1CdDrive` with `theron_v1_native_cold_runtime_attach_cd`. The drive
must share the line clock's master epoch and outlive the runtime, as must its
authenticated media. The drive is borrowed and must not be advanced separately.
A second attachment is rejected. No hardware reset or transfer is performed.

The existing physical video bus forwards CD ports to the drive. Other I/O
continues to the original fallback. Reading $1803 requires that fallback to
provide the independently owned ADPCM/CDDA/subchannel status; the CD owner
supplies its transfer bits and the alternating channel bit. The video bus
updates the backup-RAM latch. A missing status owner fails the read.

The host line clock advances the drive before each scan callback and for
remaining master ticks, including across frame boundaries. Existing CPU
instruction-level timing remains in force. At the actual CPU interrupt sample,
use `theron_v1_native_cold_runtime_cd_irq_sample` to add the CD IRQ2 level to
the live sample, then use the existing CPU vector arbitration and IRQ2
continuation. This adapter does not enter the interrupt handler or supply its
stack state. Other IRQ2 sources remain independently owned.

The standalone test accepts the authenticated Track 02 file, MD5, and actual
resolved TOC as described in theron-native-cd-drive.md. It checks mapped I/O,
fallback status, backup latch, exact scan-boundary delivery, IRQ2 priority,
and frame rollover on authentic JP BIN and ISO. It uses a test fallback for
the independently owned status bits. The test does not run a complete boot.
