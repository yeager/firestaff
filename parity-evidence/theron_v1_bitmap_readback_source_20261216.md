# Theron bitmap readback

At JP $B9B9 and the equivalent US location, SEI precedes ST0 #1,
which selects MARR. TII copies the two bytes at $20B4/$20B5 to
the VDC data ports. ST0 #2 selects VRR. TAI $0002,$2062,32
alternates the VDC low and high data ports while advancing the
destination through $2081. CLI follows the transfer.

The adapter accepts the live destination word from the destination
producer and uses the existing native VDC's buffered VRR behavior.
The bus receives 32 ordered writes. The initial MARR must be below
$8000. Invalid inputs leave the device and bus untouched. The caller
owns CPU interrupt timing, memory mapping and subsequent buffer mutation.
The VDC's current control register determines the read increment.

The source check authenticates regional Track 02 media and checks the
instruction bytes. An isolated cold JP Mednafen probe recorded five
complete readbacks at frame 4233. The trace reader checks port order,
destination order, selected register, MARR progression, read buffer
and values against a native VDC replay seeded from the observed words.
All 160 observed bytes were zero. Nonzero words, all four increments
and address wrapping are covered by the standalone C test. The private
trace is not distributed. This cold capture does not establish US
runtime behavior or CPU/VDC timing.

Link `src/theron/theron_v1_bitmap_readback.c` and either
`tests/test_theron_v1_bitmap_readback.c` or
`tests/test_theron_v1_bitmap_readback_trace.c` with the native VDC
device, write transport, DMA, SAT DMA, VRR, background and sprite
sources. Pass the private readback TSV to the trace executable.
The source check accepts `FIRESTAFF_THERON_TRACK02_JP_RAW`,
`FIRESTAFF_THERON_TRACK02_RAW`, and the regional
`FIRESTAFF_THERON_TRACK02_{JP,US}_ISO` variables for authenticated
normalized ISOs.
