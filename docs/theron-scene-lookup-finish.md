# Scene lookup finish

The $A686 path is supported when $57/$58, $27B1, $27B2 and $27B3
are zero and $27AF/$27B0 are $FFFF. Under those conditions $A48F
returns immediately and $A6DC reaches $59A3 with a four-byte
advance. The adapter applies $27C3 and the return pointer stores.
The caller supplies the original stacked $01/$02 and owns the stack,
CPU flags and timing.

The optional test authenticates regional instruction spans and checks
the four $53/$27C4 branch combinations, a pointer carry and rejected
inputs. It uses controlled RAM and does not establish live reachability.
Set the standard private Track 02 media environment variables.
The test returns 77 without configured media.
