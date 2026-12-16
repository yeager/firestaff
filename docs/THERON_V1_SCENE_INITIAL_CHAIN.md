# Theron initial scene object chains

The source $68:5034 reads the ground directory for the requested square
through $4FC2/$503B. The $68:56ED loop skips leading types below 4 through
$5179, which reads the next handle from bytes 0 and 1 of the current
record. The helper joins the retained initial ground directory to the
source object records. Its index counts links from the first type at
least 4. It admits only a selected type 6, and fails on missing,
inconsistent, duplicate, cyclic, or unsupported records. The traversal
is limited to 100 records.

In the private cold JP capture at frame 4232, $5034 received X=1, Y=0,
and $5179 followed $CC02 -> $D806 -> $D807 -> $D808. The retained
initial records have bytes 06 D8 7F 00 C0 10 10 00, 07 D8 84 00,
08 D8 96 00 and FE FF 90 00. The scene later consumed the three
type-6 handles with origin 1,0. Their live byte-2 reads were $84,
$96 and $90. The capture is evidence for this initial chain and
its observed use, not proof of arbitrary runtime mutations or
all possible drawing orders.

The returned byte may be passed to the bounded scene object selector
for the ordinary type-6 path. The helper uses source provenance
retained in the world and does not model moves, runtime edits,
special selector branches or a complete rendered frame.
The caller must supply a world loaded from authenticated media.

The standalone test loads an authentic JP BIN or ISO and checks the
observed chain, termination, bounds and inconsistent record rejection.
