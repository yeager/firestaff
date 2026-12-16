# Stage text pointer and cursor

JP $C750 reads $C7C2,X and patches $C76E. The four source
bytes are $0B,$19,$27,$35. $C75C sets surface 8 and color $08.
$C75F loads the stage and calls $5D97. The $45DD far call
maps bank $6E and enters $DDB3. It doubles the stage and
loads the two words at $DDF1 and $DDF9 into $208A/$208B
and $208C/$208D. $C764 copies $208A/$208B into the
inline pointer consumed by $C76B. The US path uses the same
bank $6E tables with region-specific RAM addresses.

The inline header is the patched X byte followed by $02.
At $A47D the source stores the parsed X/Y in $9D/$9E.
$A421 reads the selected surface base, adds (X & $F8)*2
and advances by Y/8 rows using the surface stride. It
keeps the low three bits as pixel offsets. $A474 sets
advance 6 and clears $A3. The native cursor projects these
operations for surface 8 and stages 0..3.

The cold JP $A2B6 entry for stage 0 confirms pointer $2D14,
tile word $5210, stride $00C0, offsets (3,2), color $08
and advance 6. The pointed-to RAM contains the live text.
The bridge leaves RAM ownership and the auxiliary pointer's
subsequent use with the caller. It does not initialize names
or simulate $5D97's text scanning and scratch writes.

The draw bridge passes this cursor to the bounded compact-text renderer.
The caller supplies the live text and retains ownership of RAM.
