# System Card BM_WRITE boundary

System Card 3 vector $E051 jumps to $F955. This bounded projection
supports an existing, checksum-valid named entry and a nonempty write
whose offset plus length equals the existing payload length. Creation,
resizing, malformed directories and unsupported source mappings are
left to the caller. An unformatted signature takes the same wait
handoff, then unwinds through $FC44 and loads $FF. The handoff
records both the saved A byte and the eventual return value.

$F955 calls $FC32 and $FB96. $FC49 saves MPRs at $22B5-$22BC,
maps bank $F7 at page 4 and enables backup RAM through $1807.
$FB46 computes the requested end and the record size delta. For
the admitted equal-size case the delta is zero. $FD2C copies the
source bytes and $FBFC computes the negative byte sum over the
record starting at byte 4. $FA03 stores the checksum at bytes 2-3.
$FC7F restores the MPRs, reads $1803 to disable backup RAM, and
switches to high CPU speed. It saves A and reaches $FCAC.
The caller owns the VDC wait at $FCAC-$FCD2 and CPU return. The
routine restores A and enables interrupts at $FCD0-$FCD1. This
projection does not execute the wait or claim CPU cycle accuracy.

The live cold bus must be composed with the physical video I/O
adapter and a CD read owner for $1803. The projection preserves
the restored MPRs and uses the existing backup latch. Failure
after mapping can leave partial effects. The caller must recover.

The optional verifier checks the original System Card 3 firmware
identity and instruction spans. The test can load private authentic
BRAM images through `FIRESTAFF_THERON_BRAM_JP` and
`FIRESTAFF_THERON_BRAM_US`. It modifies copies only.
