# Mapped VCE CPU bus

The adapter borrows the live MPR array, palette ports and control byte.
Pass the control byte to the host line clock as its vce_control pointer.
The underlying CPU IRQ bus owns all other accesses, cycle advancement
and interrupt sampling. It may itself wrap the VDC bus.

The [Mednafen PCE I/O routing](https://github.com/libretro-mirrors/mednafen-git/blob/master/src/pce/pce.cpp)
routes I/O offsets $0400-$07FF to the VCE. The
[VCE register implementation](https://github.com/libretro-mirrors/mednafen-git/blob/master/src/pce/vce.cpp)
uses the low three address bits. This adapter admits only the first
$0400-$0407 window in physical bank $FF. Writes to 0 update the raw
control byte, and writes to 2-5 update the palette address/data.
Reads from 4 and 5 access palette data. High reads increment the
9-bit address. Peeks return the same data without incrementing it.
Unsupported operations and other addresses are delegated.

The control byte is the live value written to the register. Its bit 2
is available to the line clock at its existing sampling boundary.
This adapter does not model dot-clock transitions, register latching,
CPU I/O wait states, bus stealing, or subline synchronization.
The caller owns those timing effects. No hardware reset values are
invented here.

The test covers live MPR changes, all logical aliases, nonmutating
peeks, wraparound, delegation and clock forwarding. Optional original
JP/US Track 02 input checks the authenticated stage-2 palette payload
through the mapped writes. These bytes establish a source transfer,
not the live dispatch or screen ownership.
