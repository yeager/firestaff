# Theron scene object rendering

The object renderer connects the source-qualified object pipeline to the
$C515 bitmap executor. Begin returns either a continuation or a tile action.
Each tile may yield the $C529 row callback. Execute that callback with its live
memory and VDC effects before resuming the row. The final row restores MPR5
and returns the continuation PC.

The caller supplies the mapped source, writable operands, live VDC and
mapping callbacks. CPU timing and IRQ ownership remain with the caller.
The integration fixture exercises an instruction-derived empty tile and row
return. The separate hash-checked bitmap and object tests compare authentic
cold JP captures.

The row callback entry can execute the supported source trampoline and VDC
callback before resuming the row. Supply the live $C529 A/Y and MPR6 values.
Unsupported targets leave the row pending. The callback's source and port
effects are checked separately against 55 captured cold JP calls.

The joined render trace compares 11 cold JP object setups, 480 tiles and
40 row callbacks from $C200 onward. The capture ends during the last object.
It restores the captured inline bytes, descriptor and live operand values
into the authenticated bank image. At each row callback it restores the
captured external stage state. The test checks the zero page, bounds,
selected mappings and eight patched operands. Five private trace files are
hash-checked before comparison. The joined test does not compare VRAM.
