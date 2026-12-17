# System Card AD_PLAY request

The [System Card function reference](https://www.zeograd.com/download/pce_bios.html)
documents AD_PLAY at $E03C. System Card RAM $20F8..$20FF holds
AL, AH, BL, BH, CL, CH, DL and DH respectively. The request uses
BX as the ADPCM start address, AX as the byte length and DH as the
rate (0 through 14). DL bit 0 requests the previous parameters and
bit 7 requests repeat. The documented sample rate is 32000 / (16 - DH)
Hz. The [BIOS method index](https://stum.de/2025/pcenginebiosoffsets/)
explains the stable jump-table interface.

The decoder admits only documented mode bits and rates. In reuse mode
it leaves parameter resolution to the caller. It does not execute the
BIOS, change device state, fabricate a status or play audio.

The optional test checks original JP and US Track 02 identities, the
wait-path jump and the mapping of one table entry to System Card RAM.
It makes no claim that index zero was selected during a live run.
Set FIRESTAFF_THERON_TRACK02_JP_RAW and/or FIRESTAFF_THERON_TRACK02_RAW
to the corresponding raw Track 02 file. With neither present the test
returns 77.

## Device boundary

Playback additionally requires authenticated ADPCM RAM contents,
transfer and playback timing, decoder state and output mixing.
The PC Engine CD uses a mono MSM5205-family decoder. The
[hardware notes](https://consolemods.org/wiki/images/0/09/Pc_engine_duo_schematics.pdf)
and [Mednafen documentation](https://sources.debian.org/data/main/m/mednafen/1.32.1%2Bdfsg-2/Documentation/pce.html)
describe the hardware and predictor precision. The existing host
file playback API does not provide this device state. No playback
or status semantics are inferred by this request decoder.
