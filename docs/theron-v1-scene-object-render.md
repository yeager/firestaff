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
