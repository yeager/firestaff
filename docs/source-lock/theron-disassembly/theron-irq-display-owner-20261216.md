# Theron IRQ display work

The accepted display IRQ calls $4359 (US $435C) before $D6ED.
The palette routine loads X from $D3 and returns if zero. Otherwise it
clears $D3, writes $D1/$D2 to VCE address ports, then reads pairs through
($CF),Y and writes $0404/$0405. Y wraps at 256. The $4398 routine
(US $439B) initializes the pointer to $28BC, the destination to zero,
and the count to 16. The bounded flush accepts that source pointer
and caller-owned live RAM. It does not prepare the palette bytes.

After $D6ED returns, JP $42F1 (US $42F4) tests $05. Nonzero selects
VRAM word $3140 or $1380 according to bit 0 of $06. The code writes
two zero words, sets SOUR to that address, DESR to address plus two,
and LENR to $06FD. It clears $05, then writes BYR as zero or $00C8.
Both branches select VWR at $4344 (US $4347). The transfer runs over
1,790 words. Its read/write cycles and any completion interrupt remain
device events supplied by the caller. An in-progress DMA is outside
this projection.

The caller supplies actual IRQ delivery and source shadows, calls the
palette flush before the external $D6ED work, and invokes VDC work
after that call. The combined helper preserves this order with a caller
callback for $D6ED. The caller also owns SAT DMA, scanlines, other IRQ
writers and frame publication. No automatic host frame timing is
assumed.

The optional verifier checks the original JP/US BIN identities and
instruction spans. Set FIRESTAFF_THERON_TRACK02_JP_RAW and/or
FIRESTAFF_THERON_TRACK02_RAW to private original BINs. Pass the focused
C test executable as an optional argument to exercise the queue with
original source bytes. The verifier returns 77 if no media is staged.
