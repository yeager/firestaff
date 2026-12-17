# Cold System Card BM_READ, empty directory

The stage-two startup calls $E04E with the name pointer $41AC and
destination $505E (JP) or $5319 (US), length $0199 and offset $0000. The JP/US source argument setup
is checked by the existing stage-two entry projection. The new
projection admits only a formatted HUBM directory whose first
size word is zero. Nonempty directories, unformatted RAM and other
call sites remain external boundaries.

System Card 3 $E04E jumps to $F8E3. $FC32 validates HUBM and
$FB96 maps the name pointer via $FD7B, sets $F0/$F1 to $8010,
and tests the zero size. Its SEC reaches $F94B, which loads $01
and jumps to $FC7F. This restores MPRs, disables backup RAM and
enters the VDC wait. $FCB8 waits while status bit 5 is set and
$FCBF waits while it is clear. The return restores A, executes
CLI and RTS to $4166. The game then takes its nonzero branch.

The caller supplies live memory, speed changes, clock progression
and IRQ arbitration. One status read is performed per poll. This
projection has no instruction-cycle estimate and does not implement
general BM_READ or any save creation. A failed I/O can leave partial
effects. Tests use authentic game media, a controlled empty HUBM
fixture and optional real saved BRAM to verify rejection.

The $E054 delete projection uses the same empty-directory boundary and
wait. $FA1A calls $FC32 and $FB96; the missing record takes $FA6D
and returns $01 without modifying backup RAM. The stage-two call
returns to $4175. The shared state records the expected return frame.
