# System Card ADPCM dispatch boundary

The adapter accepts explicit System Card vectors and caller-owned logical
ADPCM device and host resampler. PLAY decodes the existing bounded parameter
contract and starts the host only after a successful device play. STOP stops
the device and resets the host. The logical result enum describes adapter
outcomes and does not claim BIOS error register values. Neither operation
schedules hardware, transfers data, or advances playback.

System Card 3 (headered MD5 ff1a674273fe3540ccef576376407d1d)
has vectors $E03C, $E042 and $E045 for play, stop and status.
The $F5C6 play entry checks $F6DB before configuring playback. $F6C1
clears the ADPCM control and work shadows. $F6DB reads $180C bit 0,
conditionally $1803 bit 2, then $180D bit 5 and conditionally $180C
bit 3. X is 1 or the masked IRQ bit, and A is $20 or the masked
status bit. The caller supplies the actual values for each read in order.
A stable snapshot is sufficient only if the registers remain stable
through the BIOS reads. The logical decoder cannot supply these hardware
latches by itself. STAT does not mutate the host or device.

This is a bounded host adapter, not a CPU, register-timing or System Card
emulator. Host rate, sound data loading, interrupt timing and playback
clock ownership remain external. Only documented supported PLAY modes are
accepted. The device rejects unloaded and wrapping ranges.

The optional BIOS verifier checks the original firmware identity and
instruction spans with `FIRESTAFF_THERON_SYSCARD3_RAW`. The C test uses
authenticated original Track 02 via `FIRESTAFF_THERON_TRACK02_JP_RAW`
and `FIRESTAFF_THERON_TRACK02_RAW`. The status arithmetic test uses
controlled register observations, not fabricated game audio.
