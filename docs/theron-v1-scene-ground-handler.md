# Source ground handlers

The regional source reader checks the original Track 02 bytes for the
straight, conditional and clear handlers. The handler adapter enters the
existing object renderer for each selected call and resumes at its expected
source continuation. The clear handler writes zero to $2047. Conditional
calls preserve the order of the source instructions.

The caller supplies the live bus, MPR mapping and binary arithmetic mode,
executes tile and row continuations, and owns the CPU stack and timing.
Other ground handlers remain unsupported. The focused test exercises JP and
US BIN/ISO source bytes and observes VDC writes using controlled bounds.
