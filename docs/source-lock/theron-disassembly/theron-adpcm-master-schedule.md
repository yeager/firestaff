# Master-clock ADPCM scheduling

The NTSC PC Engine master clock is six times the NTSC color burst,
315/88 MHz, giving exactly 236250000/11 ticks per second in this
nominal model. See [PCEdev timing](https://pce.nesdev.org/wiki/Timing).
This rational is a clock convention, not a measurement of a particular
console crystal.

The scheduler converts elapsed master ticks to host stereo frame debt
with a carried integer remainder. It never consults SDL time. The
caller splits elapsed intervals at dispatch boundaries and drains
pending frames before PLAY or STOP. A full queue rejects the entire
advance without changing state. The caller must retry with smaller
intervals or drain first. The queue holds frame counts, not PCM.
Mixing advances the existing ADPCM host resampler and adds to the
caller's stereo buffer. It consumes idle frames as well. A maximum
of 256 frames is mixed per call.

The existing decoder uses a nominal 32000/(16-rate) sample clock.
Physical ADPCM oscillator variation, hardware start latency, DMA,
interrupts, exact register timing and DAC filtering are not modeled.
Dispatch requires live caller-owned arguments and status reads.
Playback changes are quantized to the next host frame boundary;
this adapter does not establish a native gameplay audio trigger.
The caller owns master tick generation, device lifetime and output
buffer delivery. No automatic catch-up occurs after a rejected advance.

The test checks integer accumulation over 11 nominal seconds, queue
backpressure and atomic overflow rejection. With authenticated Track
02 media it compares decoded output under split elapsed intervals.
