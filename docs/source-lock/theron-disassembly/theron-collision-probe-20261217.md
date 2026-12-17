# Theron collision list probe

The $5D5C/$5D5E stub calls $45DD with descriptor $EACC.
With $00=$68 the descriptor selects bank $6F, mapped at $CACC.
That code calls $5034/$5039, checks $36/$37 for $FFFE, then
calls $510C/$5111. Type four returns A=1. The sentinel returns
A=0. Other types call $5179/$517E and loop.

$5179 uses $5142 to map the current handle and read the next word
through $3A/$3B. The regional stride, start and bank tables are
read from live bank $74. The projection preserves the initial pointer
and mapping when no link is followed. The caller supplies the real
$5034 result and live bank views. The returned state covers $36/$37,
$3A/$3B and MPR3. Other scratch effects and CPU state remain owned
by the caller.

The reader checks the full JP/US BIN or ISO identity and instruction
spans. The bounded walk rejects cycles, missing views, records
crossing the supported page boundary and chains over 64 links.
Its A result can resume the $CE83 caller after the $5D5C call.
This does not establish a full collision decision or world movement.
