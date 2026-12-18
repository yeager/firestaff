# Theron System Card audio calls

The PC Engine System Card vector map identifies $E012 as CD_PLAY,
$E018 as CD_PAUSE, $E01B as CD_STAT, $E01E as CD_SUBQ and $E02D
as CD_FADE. AD_RESET is $E030, AD_TRANS $E033, AD_READ $E036,
AD_WRITE $E039, AD_PLAY $E03C, AD_CPLAY $E03F, AD_STOP $E042
and AD_STAT $E045. The published references are
[System Card function reference](https://www.zeograd.com/download/pce_bios.html)
and [BIOS method offsets](https://stum.de/2025/pcenginebiosoffsets/).

In the original JP code $43F7–$440D, or US $43FA–$4411, the
caller sets BH=$80, AL=$13 and calls $E012. The alternate path at
JP $443D / US $4441 sets X=$17 and branches into the shared
setup. These are BCD track numbers 13 and 17. The source also
supplies CL=$14 or $18 and DH=$83. The decoder only claims the
track number for the observed track-mode request. It does not
interpret other registers or authorize playback.

The surrounding state machine at JP $43D8/$4411 (US $43DA/$4415)
uses CD_SUBQ and state/timer checks. A track request alone does not
establish a gameplay event, loop policy, or CDDA availability.
$E030/$E033 calls elsewhere are ADPCM reset/transfer operations,
not evidence of an ADPCM sample being played.

The optional verifier checks the original JP/US Track 02 setup
bytes using FIRESTAFF_THERON_TRACK02_JP_RAW and
FIRESTAFF_THERON_TRACK02_RAW. It exits 77 when neither is staged.

## Catalog correction

The System Card jump table starts at $E000. The catalog now identifies
$E012 as CD_PLAY and $E03F as AD_CPLAY. The source-bound startup
setup stores $80 in BH. Other matching byte sequences remain
unclassified until their execution is established.

## Native AD_READ VDC path

The source-bound native owner supports the observed $E036 call from
$3861 with $20FF=$FF. System Card 3 jumps directly to $F407. The
readiness check at $F6DB, address latch at $F729, handshake at $F6FF
and byte reader at $F3FE use live hardware ports. The $F43D branch
sets the VDC write address through $F6F5/$F337, selects VWR, and
alternates writes to its low and high ports until the 16-bit count
expires. $F469 is HuC6280 CLA and preserves flags. Other destination
modes and caller layouts remain explicit unsupported boundaries.

The optional `theron_v1_syscard_ad_read_bios` test authenticates
`FIRESTAFF_THERON_SYSCARD3_RAW` and checks source span hashes,
call and branch targets, and the LDA/CLA distinction. It exits 77
when the private reference is unavailable. The native runtime does
not require or load System Card firmware.

## ADPCM bus timing references

The timed RAM bus uses the pinned Ares estimate of 20 PCD clocks for
both reads and writes. PCE Fast uses different read and write delays.
The command-reset behavior follows PCE Fast, which retains pending RAM
operations and the read buffer. Ares clears its bus structures on reset.
These reference differences remain a hardware-timing uncertainty.
