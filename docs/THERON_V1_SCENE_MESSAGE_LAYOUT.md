# Theron scene message layout

The JP $6A:C3AC type-7 branch calls $CAAC and then $C2DC. The
$C2DC path resolves a descriptor, calls the $82 text decoder, and
splits the decoded scratch text at newlines. This is separate from
the $6C:D55F stage name and bounds copy.

At $C300..C312 the source replaces newline bytes with zero and
increments $BB. The decoder's $2876 count selects the initial
vertical coordinate at $C372 (JP) or $C369 (US). For each row,
$C32A scans the next NUL-terminated field and updates the inline
text pointer. The JP loop counts a high-bit byte and its following
byte as one glyph. The US loop counts bytes. The glyph count indexes
the horizontal coordinate table at $C376 (JP) or $C371 (US).
$C352 calls $5E93 in JP, and $C34C calls $5E60 in US, using the
inline coordinates and pointer. The next row advances by $12 in JP
and $07 in US.

The planner retains the identified coordinate tables and models the
split and inline command values. It admits only coordinates within
the bounded table spans. The source does not check these limits.
The caller must establish the live selection of $C2DC and the
appropriate decoded stream. A type-2 text entry fitting this layout
does not establish that the game selects it through this path.
The planner does not render glyphs, reproduce CPU state or model
the source's self-modifying instructions.

Authenticated JP and US BIN/ISO tests each admit six of the seventeen
retained streams by these table limits. The remaining streams include
stage metadata or lines outside the bounded coordinate tables.
The private cold run reached the stage $CBE4/$D55F path and did not
exercise $C2DC. No visible message capture has been established.
