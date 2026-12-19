# Regional file-manager blank creation

The authenticated JP and US Track 02 file-manager overlays occupy
user-data sectors 971–974. The JP overlay FNV-1a is c5a76147 and
the US overlay FNV-1a is 337de858. The US overlay MD5 is
9aa38417c25bd6d1717081d545fdcfa0.

At $413D–$4172 the file manager asks BM_READ for DMS-SG.001
with offset zero, using $0193 bytes in JP and $0199 in US. At
$4173 it checks available space. The creation path $4178/$417B
uses STZ and forward overlapping TII to clear the entire regional
write buffer. The $41A2 BM_WRITE uses the same regional length.
The result is a blank placeholder, not a populated dungeon save.

The System Card creates a $01A3-byte HUBM record for the JP request.
The instruction-level test reads it with both $0193 and $0199
requests. Both return A=$00; the latter leaves the final six destination
bytes unchanged. The established Stage 2 $0199-byte reader therefore
cannot obtain the missing tail from this record. An existing $01A9-byte
record retains its size and tail when a JP-sized write updates it.

This observation does not establish a gameplay-valid blank record or
authorize accepting arbitrary short payloads. Runtime validation is
unchanged. The regression uses an authentic save only as the source
of the name and header and derives the zero fill from the original
file-manager instructions. The input file is never written.


The original ISO identities, overlay fingerprints and instruction operands
can be checked with `scripts/verify_theron_regional_blank_create.py`.
Supply `--jp-iso` or `--us-iso` with the corresponding Track 02 ISO.
