# Cold CD bank storage

The bounded bank store retains mutable bytes for physical banks $68–$87.
Begin a sequence with the authenticated Track 02 identity, then apply each
regional transfer receipt when its source-owned CD transfer completes.
Banks without a receipt reject reads and writes. A later receipt can replace
a bank's contents, and ordinary writes remain visible until such a transfer.

The caller owns transfer order, intervening writes, and the rest of the
physical address space. The receipts describe individual transfers. Their
combined contents do not establish a simultaneous machine snapshot.
The store does not run the BIOS, schedule CD commands, or initialize CPU RAM.

The mapped host bus and bitmap adapter can share the caller's live MPR array.
The host supplies physical device access, non-mutating peeks, cycle advancement
and interrupt sampling. The bank store can be used by that physical memory
owner for supported banks. The cold mapped bus routes these banks to the
store and delegates other banks to the supplied physical bus. Access to an
uninitialized page latches a fault that the caller must handle before resuming.

The tests compare every retained byte against authenticated JP and US
BIN and ISO transfers, check rejection of mismatched identities and verify
that live writes remain visible through the store. A separate mapping test
checks all logical addresses and shared MPR changes.
