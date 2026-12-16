# Theron scene pose direction dispatch

This adapter composes the authenticated $C2A3–$C2C5 post-copy
projection with the existing $C2C4 direction projection. The source
reader verifies both against the same Track 02 identity. The JP and US
direction targets are $6A:$DBFA and $6A:$DC0D respectively.

Enter after $C72F/$539D with the live copy gate, pose bytes, $AE and
$A5. A failed gate returns the $C2DC branch. A successful gate returns
the $2040/$2041 bytes and MPR3 mapping. If $A5 is zero, the adapter
reads ($3A),3 through the newly mapped bank and projects the direction
state and far-call target. If $A5 is nonzero, it returns the $C70C
request with A=$11. Apply the copy and mapping, execute the external
call, then resume with the actual $3A, MPR3, $DA and direction state.
The external call may change those values.

The bank callback exposes caller-owned live memory. The adapter
supports a $3A pointer whose fourth byte is in page 3, $00=$68,
binary arithmetic and at most four direction entries. The caller
owns memory writes, mapping, the external call and the far draw call.
The projection does not establish that the source path was entered.
On invalid input, the output is unchanged. Resume writes only the
direction and draw-target fields.

The test uses authentic JP/US BIN and ISO bank bytes. It compares
the composed direction projection for every supported page-3 byte
position against the existing direction helper, exercises the
external-call boundary with a changed bank and pointer, and checks
rejection and skipped-copy paths. CPU state in the test is supplied
explicitly.
