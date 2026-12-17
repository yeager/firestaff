# Direction flow execution

The opt-in adapter executes a single authenticated $D4EC/$D4FA check
or a single check within a requested $D479/$D487 search. It uses
the existing coordinate and search projections. The default $D4FE
path uses the live $DB and $D588/$D596 inputs. The supported check
exits set N/Z from their final LDA. The adapter derives those flags
from the returned A only for these source-proven exits.

The caller supplies the current mapped MPR3 bank, special table,
visibility, entry Y and the $C6 shadow. $C5 is owned by the IRQ pad.
The pointer is written only on the $D515 route. Search scratch remains
caller-owned across steps. A MORE result requires another step with
current mappings. Mode >= $0D with nonzero $DB remains unsupported.

The $D435/$D443 idle path calls $D588/$D596 with X=$18. Its indexed
reads extend beyond the 14-byte special table into 12 adjacent code
bytes. The reader authenticates all 26 bytes, and the caller supplies
the current mapped window. The adapter rejects changes to that window.
For sprite X=$FF the routine returns A=$FF immediately. Otherwise it
decrements the index by two until the threshold exceeds sprite X.
The verified threshold at index $0F is $FF, so the loop terminates
at or above index $0E. The selected bytes are $0D–$12 and the
visibility branch is unreachable on this entry. The routine leaves Y
unchanged. The caller resumes the idle path with the returned A.
The adapter never schedules IRQs.

The test uses original JP/US BIN/ISO source banks and controlled IRQ
inputs. It checks the flow handoffs and search progression without
asserting a live game reaches those controlled states.
