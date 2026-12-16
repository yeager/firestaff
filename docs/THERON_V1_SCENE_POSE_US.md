# Theron US scene pose projection

The US source has the stage-0 coordinate load at $6A:CBD7 and
stage-1 projection at $6A:CC30. The latter computes $B8 as
($3F + 2) & 3, then calls $68:50B4 and $5039. The byte offsets at
$5089/$508D match the JP direction table. The US initializer writes
1/0/0 to $3F/$40/$41, and $6E:C2AF copies the selected teleport
destination to $2040/$2041.

The adapter projects the current native party pose for caller-selected
stage 0 or 1. Its caller must bind the world to the authenticated US
media identity. It returns initial ground references and does not
resolve scene chains or choose drawing commands or palettes.

The verifier checks full US BIN or ISO identity and instruction spans.
The C test loads the authentic Akutuba startup and checks both stages
for every coordinate and direction. The US projection is statically
source-verified. A live US execution trace has not been established.
