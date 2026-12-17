# Nonraster IRQ tail

JP $4349 / US $434C is INC $28B7 followed by JSR $4701 / $4707.
The target begins LDA $2922, BEQ to the next joypad stage, otherwise
INC $2927 and RTS. The source reader checks both windows against
authenticated BIN/ISO media.

The bounded host adapter executes those instructions with live mapped
RAM and stack callbacks. It synchronizes the clock's timer and sprite
partial counter with the corresponding RAM bytes. Mismatched shadows,
unsupported CPU flags and mismatched code are rejected before writes.
The JSR return address is pushed in source order. The zero gate stops
at $470A / $4710 with the return frame on the stack. The nonzero gate
returns to $434F / $4352. The caller owns the subsequent joypad work,
bank restoration, IRQ frame and RTI.

Instruction cycle totals follow the HuC6280 reference table. Bus
subcycles and interrupt acceptance are outside this adapter. The
older scene_live_irq_pad path already increments the clock, so it
must not be called for the same invocation. The host must own the
handoff from the physical pad RTS and keep mapped RAM and the clock
shadows coherent.

Tests cover both gate branches and all counter values on JP/US BIN/ISO
with explicit synthetic CPU and bus state. They verify the JSR stack
frame, wraparound, cycle totals and rejection of mismatched timer state.
