# Theron map chain step

The candidate JP $568D routine stops on $FFFE or a type of four or
greater. For types 0–3, $5142 selects stride, base and bank entries
from $69E3/$69F3/$6A03/$6A13. The ten-bit index is multiplied by
the stride and added to the base. $44E7 maps the resulting bank.
$5179 reads the next handle from offsets 0 and 1. Type 3 first reads
the attribute byte at offset 5 through $51A2.

The helper plans one iteration using caller-supplied table values.
It assumes binary arithmetic. The caller owns memory mapping, reads,
cycle detection and traversal limits. It does not publish pixels.

The JP cold trace observed handle $0401, followed by $0C05 and
$FFFE. The source verifier checks code, table entries and those
record examples against authentic JP Track 02. Runtime bank
ownership and the final handle's rendering consumer remain open.
