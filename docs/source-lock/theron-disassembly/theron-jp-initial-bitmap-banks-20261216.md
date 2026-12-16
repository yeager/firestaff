# Initial JP bitmap source banks

The cold JP CD-RAM join establishes the initial contents of banks
$72–$78 at the time of the System Card writes. Each bank consists of
four consecutive 2,048-byte CD user-data sectors. The first bank
begins at extracted ISO sector 75 and raw BIN user-data offset
$95800. The raw BIN has a 224-sector prefix relative to the JP ISO.
See the cold CD-RAM join source note for the trace and limitations.

The loader authenticates the complete JP BIN or ISO and retains
57,344 initial bytes in caller-owned storage. It records the source
MD5. The source object does not represent live CD RAM. Callers must
explicitly copy any bank into mutable storage and own subsequent
writes. The loader does not establish an equivalent US CD load.

The mapped bus translates each CPU access through the caller's
current eight MPR values. It delegates every physical read and write
to caller-owned memory and updates the caller's MPR5 on a bank
switch. Multiple CPU windows can therefore alias the same live bank.
The bitmap transfer adapter preserves ordered TII accesses. The
mapping adapter supplies no implicit banks or fallback data.

The focused media test checks every retained byte against each
provided original JP container. It composes a packed bitmap transfer
with a caller-owned live bank and checks overlapping writes through
two CPU windows. Set `FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_JP_ISO` to run it. With neither input it
returns 77.
