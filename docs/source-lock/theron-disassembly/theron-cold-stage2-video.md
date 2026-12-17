# Stage-two startup video and version handoff

The JP/US bootstrap source at $401B–$404F masks interrupts, clears
direct-page $F5, briefly enables interrupts and masks them again.
It clears the upper two bits of the $F3 VDC control shadow, selects
VDC register 5, and writes the two live control-shadow bytes.
After CLI it sets X=0 and Y=2. The first two STZ instructions write
$0402/$0403. The nested decrement loops write zero to $0404/$0405
512 times each, in source order. The mapped device owner supplies
VCE addressing and side effects.

At $4046 the source calls $E05A (EX_GETVER). The reference System
Card 3 image, MD5 ff1a674273fe3540ccef576376407d1d, jumps to
$F02D, which loads X/Y from $FEC2/$FEC3 (03/00) and returns.
$4049 compares X with 3. The source branch falls through to JSR
$40E3, leaving the return address on the live stack.

The authentic JP cold trace observed $4049/$404B/$404D and
$40E3 with X=03, Y=00 and MPR2=80. The $40E3 branch continues
into $4143. This evidence does not establish a $40FA handoff.
The bounded adapter stops before executing $40E3. Its caller owns
clock advancement, interrupt sampling, device I/O and live state.
No BIOS is required at runtime. Base instruction cycles do not
establish subcycle device ordering.

The regional test authenticates game media and checks the ordered
device writes and source stack, using explicit test-owned hardware
state. It covers failed I/O and a damaged return frame.
