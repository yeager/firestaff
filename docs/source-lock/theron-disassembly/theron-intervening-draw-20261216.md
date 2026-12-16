# Bounded intervening scene drawing

The JP $C811..$C81D path loads $2E39 and $2957,X, calls $C81E,
then $C85D. The command planner models the six $5E3A calls followed
by $B920. $C87E stops immediately when $2CFB,X is zero. The bridge
executes only that branch. It leaves the later dispatcher, other rows,
CPU scratch state and frame publication with the caller.

The native bridge selects JP/US command addresses from the authenticated
scene asset identity. The caller must supply the live stage, direction and
row table and a compact font from the same image. This is a bounded pixel
transaction, with a private trial before any live VWR notification.

A private cold JP PCE Fast run at frames 4234–4235 supplied the
$C81E and $B920 windows. Their adjoining VRAM snapshots match. The
test compares all 352 glyph and 288 rectangle VWR commits in order,
and all 65536 final VRAM bytes. JP BIN/ISO and US BIN also exercise
authenticated loading and rejection. Captures and media remain private.

The preceding $C710 path contains an additional $C75C..$C76B
$5E3A call. This bridge does not execute it. The cold trace enters
with A=$00, X=$08 before $5DE1, and $5D97 produces $208A/$208B
bytes $14/$2D. The resulting inline command is $0B,$35,$14,$2D.
Its live descriptor and rendering path still require a separate bridge.
