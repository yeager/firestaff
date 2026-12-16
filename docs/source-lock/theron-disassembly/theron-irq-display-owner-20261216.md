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

## Cold VDC port replay

The optional VDC trace test replays the observed port writes from four
complete JP IRQ work calls and compares the resulting port, DMA and VRAM
state with the source projection. Both $06 branches occur. The private
trace SHA-256 is `ee8e78fab5b64d6ce3ed3f939bbcc39b739b1a7980162c00b9a833ff928fb439`.
Set `FIRESTAFF_THERON_V1_SCENE_IRQ_VDC_TRACE` to the private VDC I/O trace
to run the check. The trace is not distributed. DMA cycles are outside
this comparison.

The optional `FIRESTAFF_THERON_V1_SCENE_IRQ_DMA_TRACE` adds the paired
cold DMA trace. The replay compares all 7,160 writes against the device's
read/write cycles and checks completion after each transfer. The private
DMA trace SHA-256 is `449cfda880bcce1e8b4532f27ed9cec0712dec4f815884c7757c0abcdcc084df`.
