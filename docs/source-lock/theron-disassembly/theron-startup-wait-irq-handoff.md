# Startup wait and IRQ entry handoff

The source startup sequence enters the regional wait at $4526 (JP)
or $452C (US). Its CMP/BEQ loop uses the live timer at $28B7.
The existing timed wait projects the instruction and samples the
CPU interrupt latches at its last cycle. When IRQ1 wins, it reserves
the live VDC interrupt without reading the status register.

The host handoff executes one such instruction and, for a reserved
IRQ1, immediately calls the existing CPU interrupt-entry path on the
same bus. The stack and vector are read or written through the live
mapping. The System Card handler and RTI remain caller-owned. Other
interrupt vectors are reported for the caller to handle. Ordinary
startup instructions remain outside this handoff.

The bus callbacks own device advancement and IRQ sampling. They must
share the same live hardware state and must not run a CPU handler
inside the callback. The entry sample is meaningful only on
IRQ_ENTERED. No host wall-clock rate or device interrupt is invented.

The test authenticates JP/US Track 02 source and exercises the wait
with a test-owned mapped bus, VDC line and vector. It covers normal
progress, invalid callbacks, IRQ1 entry and a higher-priority timer
IRQ. It does not claim a complete boot or live System Card execution.
Set FIRESTAFF_THERON_TRACK02_JP_RAW and/or
FIRESTAFF_THERON_TRACK02_RAW. The test returns 77 without either image.
