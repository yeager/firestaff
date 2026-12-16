# JP VRAM read/modify/write trace

The bounded cold JP capture at frame 3796 provides a VRR-to-RAM-to-VWR
join for the code at `$B9C5/$BA21/$BA2C/$BA37/$BA42`. The offline
verifier requires the upstream, VDC read, causal TIA and VWR commit sidecars
from the same instrumented PCE Fast run. Run it with

```sh
python3 scripts/verify_theron_pce_fast_vram_rmw.py \
  --upstream "$UPSTREAM" --vrr "$VDC_READ" --tia "$CAUSAL_TIA" --vwr "$VWR"
```

Add `--observations` to emit verified store observations as JSON lines on
stdout, with the pass summary on stderr. Numeric fields are integers.
`plane` is 0 through 3, `old` is the input byte, `mask` is the lookup
byte, `control` is the byte at `$B7`, and `output` is the stored byte.
The remaining fields identify the frame, store PC, shared event and RAM
address. No observations are printed before the complete join succeeds.

Add `--native-helper "$PLANE_MASK_TEST"` to compare complete four-plane
groups with the built `test_theron_v1_source_plane_mask` executable.

At `$B9CF`, the code loads the lookup byte, stores it at `$A9`, and
stores its complement at `$A8`. The four store paths use `AND $A8` and
`BBR0/1/2/3 $B7` to conditionally OR `$A9`. For plane `i` the byte
operation is `(old & ~mask) | ((control & (1 << i)) ? mask : 0)`,
with the complement restricted to eight bits. The authenticated JP Track
02 SHA-256 is `d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The MODE1 payloads at projected offsets `0x93218` and `0x9331c`
contain the repeated store loop. The raw media and private traces remain
outside Git.

Four isolated captures, run6 through run9, each joined 128 stores, 2,560
TIA bytes and 1,280 VWR words. The verifier checks the shared event order,
operand writer provenance, lookup and mask complement, the VRR bytes and
RAM writes, and the TIA/VWR value and destination address. It expects this
specific bounded capture profile and rejects missing rows, trace caps,
unexpected code or unmatched events.

All sampled input bytes and control bytes were zero, and all lookup masks
were `$FF`. The nonzero cases are supported by the instruction decode and
format-only unit tests, with no nonzero runtime example in these captures.
The verifier does not authenticate the trace files or establish the map,
pose or meaning of the lookup selector. It does not prove a native viewport,
gameplay parity, or a full causal link from a map cell to the rendered
pixels. Authenticate media and capture provenance independently.
