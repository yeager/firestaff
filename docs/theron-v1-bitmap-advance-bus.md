# Theron bitmap advance bus

The bounded bus continuation supports two entry points. $C71A calls
$CA98 when $92 is nonzero, then falls through to $C721. Direct $C721
entry skips that call even when $92 is nonzero. This is the entry yielded
by an empty $CD0A row. The existing partial VDC helper handles the
$CA98 transfer, including $99/$9A and the masked or plain data ports.
The existing bitmap advance arithmetic handles the $20 cursor rollover
at $C8, $A0/$A1 source base and signed $96 addition to $21/$22.

The caller supplies stable ordinary bus memory, the live MPR6 value and
a VDC device for $C71A. It owns CPU registers, flags, stack and IRQ timing.
The masked partial path requires a mapped MARR address. A downstream
device failure may leave partial effects. Invalid initial bounds, mapping,
decimal mode or source code are rejected before writes.

The source reader checks the full regional BIN/ISO identity and compares
$C71A..$C747 and $CA98..$CB55 with identical JP/US instruction bytes.
The live entry checks the same code in the current mapping. Tests cover
cursor and signed-step boundaries, direct $C721 with nonzero $92, and
$C71A with all $92 values 0..8 and both mask states. The VWR observer
checks partial-transfer write counts and addresses. These are controlled
bus/device tests using authenticated source bytes. They do not establish
a live CPU trace or reproduce interrupt timing.
