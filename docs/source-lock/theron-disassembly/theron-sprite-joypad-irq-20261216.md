# Theron sprite and joypad IRQ work

At $6D:D6ED, both editions read $2926 and $2927. With both zero
there is no VDC work. Nonzero $2926 clears both and writes all 64
entries; otherwise $2927 is cleared and entries zero and one are
written. $D64D selects VWR at word address $7F00. $D65F can update
the live source arrays before writing each four-word SAT entry.
The array bases $2E3A/$2E7A/$2EBA in JP are one byte higher in US.
The projection uses the live arrays and binary arithmetic. SAT DMA
still occurs at a separate caller-owned VBlank boundary.

The IRQ calls the physical poll at JP $44B0 / US $44B6. It writes
$01,$03,$01 to $1000, reads the first nibble into the high half, writes $00 and reads
the low nibble. The complemented result is stored at $28B8. A result
of $0F jumps to $E000. A returning poll is followed by the $28B7
increment, then the gameplay consumer at JP $4701 / US $4707.

The consumer can increment $2927 and return when $2922 is nonzero.
Otherwise it can call $D26B (US $D279), and later $CC4D under a
bank mapping. The caller executes these external routines and resumes
with live source bytes. The last $291D write samples $28B8 again
after the banked call. These projections do not implement those
routines, hardware input, or a reset.

The optional verifier checks the original JP/US BIN identities and
instruction spans. Set FIRESTAFF_THERON_TRACK02_JP_RAW and/or
FIRESTAFF_THERON_TRACK02_RAW. It returns 77 when neither is staged.
