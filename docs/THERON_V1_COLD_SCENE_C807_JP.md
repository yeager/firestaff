# Cold JP scene draw ownership

The first JP $6B:C807 runs inside the $6A:CB9A allocator called
at $68:4200. $68:41FC increments $2EFB before this call and
$68:4205 clears it after the allocator returns. The allocator's
$6A:CC9A mode branch calls $CD3F with A=$A0. The bounded
$CD3F path reaches $6A:CE07 and the banked $6B:C7C6 entry.
The first $C807 commits $BB to $2E39 and calls $C710.
The $6A:CE55 flag update occurs later.

A private cold trace observed $C807 at frame 4234 with mode $01,
$DA=$01, $2E39=$FF, stage flag $04, bounds $00AF, $2957=$00
and zero $2CFB rows. The live IRQ-enabled timer advanced across
the allocator. The observed $DA01 later had stage flag $5F.
The trace is private and does not establish a fixed host schedule.

The JP adapter joins the initialized runtime to the existing
source-ordered VDC draw at $C807. The caller must establish
the source boundary and supply live $2EFB, $BB, $2957,
$2CFB, previous-stage and neighbor shadows. It admits the
first-stage cold path only. It does not execute the intervening
map scan, advance IRQs, or publish a display frame. The VDC
draw and display-start publication must be scheduled separately.

The unit test uses a stub draw boundary to check ownership and
rejection. Existing source and draw tests cover the underlying
authenticated assets and ordered VDC operations.
