# Theron native launch ownership

The native reset prefix executes the source-derived System Card reset instructions through the first JSR to $CB0F. It preserves caller-owned RAM and registers until the instructions change them. The caller advances hardware clocks for each returned cycle count and switches to high speed on the last CSH cycle. The source verifier checks the pinned System Card image offline. Runtime execution does not load the BIOS.

The native launch handoff accepts an already completed $40FA bootstrap and live CPU, MPR, memory, display, palette, audio and clock state. It authenticates and owns the supplied Track 02 and optional Track 19, binds the CD drive using the caller's resolved original TOC, and attaches the drive to the live runtime. Keep borrowed hardware and callback contexts alive until the launch owner is closed. Advance CD through the runtime clock only. The caller owns IRQ2 acceptance and must combine the CD interrupt sample with other interrupt sources.

This handoff does not yet execute the reset-to-bootstrap services. The reset prefix stops before $CB0F and cannot be used to claim a complete native boot. Unsupported CD operations stop the drive.
