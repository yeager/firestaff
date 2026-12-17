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
