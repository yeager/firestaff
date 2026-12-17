# System Card IRQ1 dispatch boundaries

System Card $E870 tests $F5 bit 1. The clear path saves A/X/Y
and reaches $E876 for system work. The set path reaches $E86D
and its separate $2202 vector. The helper stops at both boundaries.

After the caller executes the actual system work, $E8B4 tests
$F5 bit 4. The clear path reaches $E8B9. The set path calls
through $E86A and the live $2208 pointer, saving $E8B8 on the
stack. The authenticated game entry is $42BC JP / $42BF US.
Its PHA/PHY/PHX leave PC at the status read $42BF/$42C2.

The caller supplies stable mapped source code and RAM, the live
CPU registers and stack, and hardware cycle callbacks. The helpers
project instruction boundaries and cycle totals. They do not model
individual bus subcycles, run System Card CD work, or assert that
the $2208 pointer has been installed. The existing host status
dispatch performs the later VDC acknowledgement. The original
System Card ROM is needed only for the optional source test.

At $E876 the source loads the live mapped $0000 byte, stores it at
zero-page $F6, then BBR5 tests it. Clear branches to $E8B9; set
falls through to $E87E for additional system work. The helper uses
the caller's bus read and write, including any mapped I/O effects.
It does not assume $0000 is ordinary RAM or a particular device.
The three instructions consume 17 cycles on the clear branch and
15 on the set branch. Hardware callbacks retain ownership of timing.

With MPR0=$FF, the host VDC bus adapter routes $0000 reads to the live
status clock. A System Card read acknowledges the VDC while preserving
the CPU's reserved IRQ entry. The later game read observes current
status, including any intervening events. The saved $F6 is not replayed.

## Observed direct path

The private JP cold replay at frames 4230–4242 records
$E870 → $E86D → $42BC → $42BF → $42C2. MPR0=$FF,
MPR1=$F8 and MPR2=$68, $F5=$02, $2202=$42BC and
$2208=$E8E2. The game status read returned $20. The direct branch
therefore bypassed $E876 and the $2208 call in these samples.
The direct helper checks the live $2202 pointer and regional game
prologue, then executes JMP and only the game's A/Y/X pushes.

The optional verifier accepts the private instruction-boundary trace
through THERON_SYSTEM_IRQ1_TRACE. It pins the capture digest and checks
the observed ordering, mappings and pointer values. The trace was made
with instrumented Mednafen 1.32.1 PCE Fast using the original JP CUE,
System Card 3.0 and the documented cold replay input script in
theron-v1-scene-scheduler-trace.md. No capture is distributed. This
observation covers the specified replay only.

The game-status bridge executes the mapped status load, AND and branch,
then dispatches that captured status to the live IRQ owner. It reads
the VDC once. The caller owns subsequent IRQ work and register pulls.
