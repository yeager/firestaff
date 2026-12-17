# Theron post-command display clipping

After display_begin yields $C39E, pass its result to
theron_v1_scene_post_commands_display_clip with the live bus, MPR mapping
callback and work RAM. The source order is $C39E's TAI, $C200 descriptor
decode, then the existing $C39E clipping pipeline. The descriptor decode
changes MPR3 and MPR4 immediately. Binary arithmetic and the source
MPR5=$70, MPR6=$69 mappings are required.

A DRAW result stops at $C19C, the direct VDC renderer specific to $C188.
The caller owns that renderer and its subsequent cleanup. A RETURN result
has executed the $C1D6 cleanup and $59A3 pointer restoration, and reports
the resulting source PC. The caller retains CPU stack, flags, interrupts,
and timing ownership. Failed execution after entry may have changed live
scratch or mappings.

The tests load authentic regional BIN/ISO source bytes and exercise both
clip outcomes with controlled geometry in the mapped descriptor bank.
They verify the composition and pointer/mapping effects. They do not
establish complete live scene timing or the $C19C VDC write sequence.
