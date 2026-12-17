# Theron direction dispatch

The authenticated regional $D54C path consumes the coordinate reader's
control byte and the live $290E value. It advances through three-byte
records, including $FF coordinate records, until the source returns.
The $D550–$D580 path also updates the sprite shadows. The zero and
negative return paths leave those shadows unchanged.

The media test covers JP and US BIN and ISO, including a multi-record
skip and regional sprite-X differences. It supplies the live bank window,
X and initial shadows. The bounded projection does not establish that the
scene selected this bank or that collision and party movement succeeded.

The direct $D4EC/$D4FA check composes the pointer setup, coordinate
dispatch and existing search or turn continuation for modes 1 through 12.
The authenticated table test drives the search to its return and checks
the turn continuation in both regions. The caller supplies live MPR3 and
sprite state.

The separate $D588/$D596 helper projects the $FE setup from live sprite X,
visibility and the authenticated 14-byte table. Tests cover every sprite X
and four visibility values in both regions. The helper leaves RAM writes
and subsequent coordinate dispatch to its caller. The opt-in direct check
can now use it with matching live inputs. The original check and its
search and turn wrappers still reject $FE. The composition test redirects
a private bank-directory copy to an authentic $FE record. It does not
establish that a live scene selects that record.

## Special direction checks in search and turn

The opt-in search and turn wrappers accept the current special-direction context and commit state only after the continuation succeeds. Legacy wrappers continue to reject special records without that context. The regression test redirects a private directory entry to an authentic mode-7 record to exercise the branch. This does not establish that the original directory selects that record at entry.


## Bounded execution and target projection

The opt-in execution adapter composes the authenticated direct check,
search and special paths. The caller supplies live bank windows and
IRQ-owned state. The adapter does not schedule those interrupts or establish
that the native loop reaches these paths. The $D588/$D596 X=$18 route
checks the adjacent code bytes used by its indexed reads.

Queued movement now projects the source $CDA0 target using the live map
reader. The ordinary floor handoff requires the projected coordinates to
match the staged pose and rejects special tiles and occupied destinations.
It does not execute the later collision dispatch. See
[the command target evidence](source-lock/theron-disassembly/theron-command-target-20261217.md)
and [the execution boundary](source-lock/theron-disassembly/scene-direction-flow-execute.md).
