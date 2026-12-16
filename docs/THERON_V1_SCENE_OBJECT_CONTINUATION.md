# Theron object slot continuation

After $6A:D7D7 stores the object handle, $D819 calls $D663 and
then $68:5BE4. $D663 calls $68:5D9D, which reaches $6C:D3FD through
the bank trampoline. For type 6, $D3FD uses $68:54AB to index
three-byte records in $73:99B1 by the current record's byte 2
masked with $7F. The first byte is returned with a zero high byte.
This table is distinct from the $75 descriptor table used by $5BE4.

$D663 adds the returned word to $29BF,X/$29C3,X, with X supplied
by $BA. $68:5B97 compares X+1 with $DB. A match calls an additional
routine through $6C:D2ED. The helper rejects that path before modifying
the pointer. In the admitted path, $D821 stores the ordinary $5BE4
selector at $B9 and $8A, clears $B8, and sets $8B to 1 before the
$D82D far call to $6E:CF91. The result reports the selector for that
boundary. The caller retains ownership of those RAM stores.

The helper validates JP BIN or ISO identity and instruction windows.
It updates only the selected low/high pointer bytes and returns their
before/after values and the selector. It does not execute $CF91,
render pixels, model the $D2ED branch or support special selector cases.
The caller supplies current object bytes and pointer state.

The cold JP trace at frames 4232–4233 observed $D663/$D68E update
the direction-zero pointer from $0000 to $0010, then $0015 and $001B.
$D821 returned selectors $35/$2A/$1F for handles
$D806/$D807/$D808. The corresponding independent $73 table values
are $10/$05/$06. The test reads the authentic records and checks
the values and pointer arithmetic, including carry and wrap using
controlled pointer inputs. It also checks special-branch rejection
and source authentication. Run the test with `bin <JP raw track>` or
`iso <JP normalized ISO>`.
