# Theron base palette map and live selector read

At $6A:C1D1 the code saves X, loads A=$0C and calls the regional
$44E7/$44ED mapper. After restoring X, $C1D7 loads X from $29 and
$C1D9 reads the mapped regional table. The direction prefix at
$68:4F6E JP / $68:4F73 US stores its incoming changed index in $29.
The index is source selector state and need not equal party facing.

The split schedule projects the mapper's MPR3 result first. The caller
may service IRQs before the read, then supplies the live $29 and live
bank view. A changed MPR3 is rejected until the caller supplies the
correct mapping. The existing base-zero helper performs the bounded
branch and copy. The far-call stack, IRQ delivery, bank lifetime and
the producer of the incoming direction index remain caller-owned.

A private US cold replay at frame 2952 reached $C1D1 with MPR3=$74
after mapping, read index zero, and took the zero-record return through
$C1DC..$C1E1. That observation does not exercise $C1E4. The focused
schedule test authenticates regional media and separately changes the
live selector and mapping at the split boundary. Its injected changes
are test inputs and do not establish an IRQ writer for $29.
