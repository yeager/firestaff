# Cold stage-two prefix

The bounded native prefix starts from caller-owned CPU and mapped RAM at
$4002, with MPR0/1/2 = $FF/$F8/$80. The JP/US Track 02 bootstrap
contains the same instructions at $4002–$4013. The first TII copies
$2000 to $2001 for 15 bytes in forward order, propagating the first
byte. The second copies $2000 to $2700 for 128 bytes. Both preserve
A/X/Y and flags and write the temporary Y/A/X stack slots. CLA at
$4010 clears A without changing flags. The next JSR $E02D is a boundary.

Base cycles are 17 + 6 × length for TII and 2 for CLA. The caller
owns clock advancement, interrupt sampling, bus stalls and entry
state. No timing is inferred from host time. This does not execute
$E02D or establish the later branch.

A private authentic JP PCE Fast replay observed $4049/$404B/$404D and
$40E3 at frame 200, with MPR FF F8 80 81 82 83 84 00. At $40E3
A=00 X=03 Y=00 SP=FD. Later visits to $404D used other mappings.
The capture's lazy N/Z representation is unsuitable for an exact
architectural P snapshot. No live $40FA entry was observed in the
bounded run. The tests supply explicit hardware fixtures and verify
the source prefix against authenticated regional media.
