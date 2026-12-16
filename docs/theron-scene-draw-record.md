# Theron scene draw record preparation

After the first $5CBA clear, $5C76 (US $5C78) calls $5BE4 again.
The selector may differ from the value that triggered the clear.
Selector $40 takes the $52FC/$5D97 path. The ordinary path maps
bank $73 into MPR2, reads the split pointer tables through page 4,
and calls the bounded $C57A (US $C55C) copier via the far trampoline.
It writes the NUL-terminated record to $27F3. The subsequent stores
set the $5CB7/$5CB8 operand to $27F3, then $5DE1 (US $5DE3) sets
$07=$0C and $09=$80 before $5E93 (US $5E60).

The adapter authenticates the regional code and existing dispatch
source. It accepts the live selector and page-4 window, checks the
selected pointer and record against the retained initial data, and
copies the record to caller-owned scratch. It reports the projected
mapping, operand, surface, color and renderer address. The caller
owns the remaining stores and the renderer call. The $40 route leaves
outputs unchanged and requires the caller to handle its separate path.

The live page-4 window must be stable during the call. Changed source
records are rejected. The adapter does not infer a selector from
the prior clear, execute $5BE4, perform the special route, draw glyphs,
or establish live CPU timing. Invalid input leaves scratch and output
unchanged.

The test authenticates JP/US BIN and ISO, checks every ordinary
selector against the retained source record, and exercises the
special selector, insufficient scratch and changed live data.
