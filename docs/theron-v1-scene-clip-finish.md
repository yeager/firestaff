# Theron scene object clipping completion

After the first clipping prefix, $C39E continues at $C3F8. This helper
projects $C2D2, $C2EB, $C321 and the remaining $C3F8..$C4AA path, including
the $5B0D multiplication and $C364 destination setup. A rejected path returns
the source A=0 result. The accepted path returns A=1 and leaves the prepared
$21/$22, $94/$95 and $96 in live scratch. The caller must then perform
$C1DF's transfer and execute the $C515 drawing routine.

The helper requires binary arithmetic, live mapped source tables and ordinary
non-failing bus memory. It does not execute $C515 or the subsequent $C4AB
self-modifying lookup setup. The caller owns CPU flags, stack and IRQ timing.
JP and US BIN and ISO are authenticated and the regional instruction ranges
and multiplication routine are checked.

The optional FIRESTAFF_THERON_CLIP_FINISH_TRACE test compares 12 cold JP
$C3F8/$C4A8/$C1E5 observations. The private trace SHA-256 is
df79c45816ef580d3397da6fe4028bd68bd0b9cab82774f7a91b4b2487669b9c.
It compares the complete captured zero-page and bound bytes and the observed
unchanged $C4AB patch destinations. The $4844 table input is loaded from
authenticated JP media under the observed MPR2=$68 mapping, which is preserved
from $C200 through this path. All captured cases accept. Rejection branches
have instruction-derived synthetic tests.

The scene clip pipeline connects the $C3A8 prefix to this completion and
returns the $C1E5 accumulator result. The caller supplies the initial Y and
owns subsequent drawing. Its cold JP test pairs the independently captured
prefix and completion records by frame and verifies both trace hashes.
