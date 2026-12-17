# Bounded Theron ADPCM device

The logical device owns 64 KiB of ADPCM RAM, tracks which bytes have
been supplied, and decodes high then low nibbles on explicit caller
clocks. Writes can supply bytes received from an authenticated CD
transfer. The caller owns transfer timing, device clock generation,
resampling and host mixing. A request can reuse the previous start,
length and rate after a successful play. Stop preserves those parameters.
The predictor persists across play and stop and is cleared by initialization.

The [System Card reference](https://www.zeograd.com/download/pce_bios.html)
documents AD_PLAY, AD_STOP and AD_STAT. The [OKI MSM5205 data book](https://bitsavers.trailing-edge.com/components/oki/_dataBooks/1994_OKI_Voice_Synthesis_ICs.pdf#page=48)
describes the 4-bit codec. The [ares PC Engine CD ADPCM implementation](https://github.com/ares-emulator/ares/blob/43af5c298b70815aa23b165f344c38a8f37b7d97/ares/pce/pcd/adpcm.cpp)
is a reference for nibble order, and its [MSM5205 implementation](https://github.com/ares-emulator/ares/blob/7656765f307fbb7b572c2ff566b6641c945be560/ares/component/audio/msm5205/msm5205.cpp)
is a reference for the predictor and step calculation. Ares is ISC
licensed. Its notice is reproduced below.

This model rejects wrapping and empty playback ranges and refuses to
play unwritten bytes. It returns logical status and signed 12-bit
predictor values. It does not emulate register latency, DMA, IRQs,
BIOS status bytes, DAC quantization, filtering or mixing. The clock
is not bound to a host timer. The documented nominal rate is
32000 / (16 - rate) samples per second. Exact hardware clock and
boundary behavior require separate verification.

## Ares ISC notice

Copyright (c) 2004-2025 ares team, Near et al.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

## Native control register boundary

The native power-on bus owns $180B and the supported idle, stop and reset
operations of $180D. The System Card 3 bytes at $F37F and $E84E exercise
these registers. The pinned [ares PCE I/O implementation](https://github.com/ares-emulator/ares/blob/43af5c298b70815aa23b165f344c38a8f37b7d97/ares/pce/pcd/io.cpp)
defines the register readback and DMA latch, and [the control implementation](https://github.com/ares-emulator/ares/blob/43af5c298b70815aa23b165f344c38a8f37b7d97/ares/pce/pcd/adpcm.cpp)
defines reset and control edges. The native power-on owner holds the
logical decoder and exposes it for audio scheduling.

The native bus implements address and length latch edges, timed RAM
reads and writes, and CD-to-RAM DMA. Ares estimates 20 PCD clocks for RAM
and SCSI ACK latency. Its 9,216,900 Hz PCD clock is mapped to the project
master clock using a rational phase. The clock splits at CD and RAM events,
settles ACK before committing the write, and then accepts the next byte.
Unwritten RAM reads fail closed. Register playback uses the same predictor,
with the $180E divider and the PCD base sample clock. The reference advances
the read address after each high nibble and signals end when the length
reaches zero. With no-repeat clear, playback continues from the next RAM
address. It does not jump back to the initial address. The half-reached
interrupt follows the reference's RAM operations.

The native clock queues timestamped predictor changes for the host mixer.
Events falling in the same host frame are coalesced. The existing logical
BIOS playback adapter retains its host-driven clock and cannot start while
the register player owns the decoder. The native $180F fader follows the pinned [ares I/O register](https://github.com/ares-emulator/ares/blob/43af5c298b70815aa23b165f344c38a8f37b7d97/ares/pce/pcd/io.cpp)
and [fader clock](https://github.com/ares-emulator/ares/blob/43af5c298b70815aa23b165f344c38a8f37b7d97/ares/pce/pcd/fader.cpp).
It steps every 9217 PCD clocks, with 1/6000 or 1/2500 volume steps.
The ADPCM mixer applies the gain at each host frame. The shared CD-DA
target gain is available to a CD-DA owner at the current clock boundary.
The reference provides no analog filter response, so analog filtering
remains unmodeled.
