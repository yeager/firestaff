# Cold empty backup-memory services

The bounded adapter projects System Card 3 BM_FILES ($E057 → $FA72)
and BM_FREE ($E04B → $F8B8). The reference is the headered
syscard3.pce image with MD5 ff1a674273fe3540ccef576376407d1d.
Its 256 KiB body has MD5 38179df8f4ac870017db21ebcbf53114.
Addresses below are System Card logical addresses.

Both services call $FC32. Its $FC49 helper saves the eight MPRs at
$22B5–$22BC, maps bank $F7 into page 4, selects low CPU speed,
masks interrupts and enables backup RAM through $1807. The signature
check compares the four bytes at $8000 against HUBM. The adapter accepts
only this signature, first-entry offset $8010, an empty first entry,
and a valid end address $8022–$8800. It rejects other cases before
changing the bus. The caller supplies live backup storage.

For the empty first entry, $FA72–$FADD sets $F0/$F1 to $8010,
copies $F8 to $22B3, clears $F8, sets Y to 1 and returns A=1
through $FC7F. $F8B8–$F8E0 computes the 16-bit difference between
$8004 and $8006, subtracts $12, writes $FC/$FD and returns A=0.
The supported range avoids its negative/clamping branch.

At $FC7F the result is pushed and the saved MPRs are restored.
Reading $1803 locks backup RAM. $FCAB selects high speed. $FCAC–$FCB7
selects VDC register 5 and writes the low control shadow OR $08.
$FCB8–$FCBE polls while VDC status bit 5 is set; $FCBF–$FCC5
polls while it is clear. $FCC6–$FCD2 restores the control shadow and
register selection, pulls the result, enables interrupts and returns.
The mapped bus performs the real status reads and the clock owner
receives the speed changes. One poll represents a completed status
test, with no cycle or interrupt arbitration guarantee. The caller
must advance devices and avoid concurrent CPU execution. This is a
bounded service projection, not a general System Card implementation.
The separate [bounded BM_WRITE projection](theron-cold-bm-write-service.md)
supports an existing-record suffix. Save creation, formatting and general
nonempty directory operations remain unsupported.

The regional test authenticates game media and runs the existing cold
host to both service calls, using test-owned empty hardware state and
a controlled status sequence. It checks stack return, mapper restoration,
I/O order, speed, result and rejection. It does not establish a
power-on backup image or hardware timing.
