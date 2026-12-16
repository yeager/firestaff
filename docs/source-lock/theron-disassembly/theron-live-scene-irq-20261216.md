# Theron live scene IRQ projection

The bounded projection composes the existing scene clock, IRQ display,
sprite staging and joypad helpers. It does not schedule an IRQ or execute
the external gameplay subroutines.

The JP IRQ tail at $4346 is `JSR $44B0; INC $28B7; JSR $4701`.
The US tail at $4349 is `JSR $44B6; INC $28B7; JSR $4707`.
The display branch calls $4359 and $D6ED before the VDC work at
JP $42F1 (US $42F4). The busy branch bypasses that display work and
still reaches the physical pad call. A raster status with bit 2 set
skips the IRQ work. The source verifier
`test_theron_v1_scene_sprite_joypad_disassembly.py` checks the original
IRQ tail, sprite routine, pad routine and gameplay consumer in both
editions. The existing display and clock verifiers cover their respective
source spans.

The physical pad routine may jump to $E000 when the sampled latch equals
$0F. The timer increment and gameplay consumer are then not executed.
The caller owns the reset and must discard the invocation and restore
machine state. Otherwise the timer increments before the gameplay
consumer. The consumer may call $D26B (US $D279) and the banked $CC4D
path. The caller executes these and updates the live shadows before
resuming the projection.

Only binary CPU mode and an idle VDC DMA device are supported for display
work. Unsupported work may have already applied earlier IRQ effects.
The caller owns hardware port samples, VBlank/SAT DMA and VRAM DMA cycles,
IRQ acknowledgement, and the external subroutines. The projection does not
supply initial shadows or infer input or timing.
