# Ground scan and draw ownership

The bounded owner begins after $5034 or the $5678 bridge with live
$36/$37, $00 and MPR3. It projects one $568D/$568F iteration per
step, mirroring the handle and optional $4D store. It issues the
source MPR3 table/record mappings, including the repeated lookup
on type 3. On completion it composes $5705/$5707, the outer
$5527/$5529 scratch restore and the patched ground draw entry.
The caller supplies the six bytes saved before $5527 and live X/Y
at the return boundary. The live bus and bank views must agree.

For nonzero $47, $AC24/$AC32 uses $29 to select the descriptor.
When $4D is nonzero the owner patches the four inline bytes, maps
$00+1 into MPR4 and yields $C1DF. The caller executes $C1DF with
the supplied registers, stack and inline address, then resumes
with live $47/$48 to select ordered handlers. A zero $4D skips
the descriptor call. A zero $47 yields the distinct direct
$C1DF path, which remains caller-owned.

Only the stated RAM, mapping and inline-code effects are applied.
The caller owns CPU flags, stack, other scratch, timing, interrupts,
$C1DF and actual drawing. Callbacks must be stable and non-failing.
The test uses authenticated JP/US BIN/ISO source with a controlled
type-3 record and sentinel, verifies ordered mappings and the
descriptor/return handoff, and changes live state across $C1DF.
It does not establish a captured live execution of this whole path.
The test returns 77 without configured private Track 02 media.
