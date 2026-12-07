# PC34 I34E END control and resource component

`dm1_v1_i34e_end_anim_pc34.h/.c` provide a bounded script-control parser and
borrowed GRAPHICS.DAT sound-resource views. They do not connect FUSE to an
ending player. Actual rendering, sound output, PIT waits, input interruption,
resource lifetime and final handoff remain caller-owned integration work.

The selected control policy is ReDMCSB ANIM.C main:1970–2135,
MEDIA707_I34E_I34M. Original-data verification currently covers the known
I34E END and GRAPHICS.DAT. The API does not authenticate editions or assume
that A36, every DM1 edition or arbitrary AN files share this policy.

## Control API and ownership

`dm1_v1_i34e_end_anim_pc34_init` retains a borrowed immutable script view.
It checks AN 320×200×4, the complete physical record boundaries and a 1 MiB
limit. Its caller chooses a transition budget of 1–1000000. The state has a
16-row loop stack, 32-row resource registry and fixed event queue, with no
heap allocation. State fields belong to the single-writer API; caller edits
or replacing retained input bytes invalidate its lifetime contract.

`dm1_v1_i34e_end_anim_pc34_next` returns one event, 0 after completion, or -1
for malformed data or exhausted budget. A consumer completes each operation
before requesting the next event. A parser return does not prove a frame was
presented or a sound was played. Errors/completion leave the output event
untouched. Each record is staged before its state/events are published.

The operations preserve these source boundaries:

- FO stores the position after the immediately following record. NE's
 16-bit decrement schedules a jump only when the remaining count is 1–9,
 and the jump applies after the following frame. The final iteration skips
 exactly the immediately following record, including non-frame records.
 ANIM.C:2095–2112 controls this behavior. Unresolved stack/jump state at EOF
 is rejected; zero/large count behavior is retained rather than normalized.
- DO, BN and other unknown tags use the original switch's default skip.
 They are not EOF opcodes. BR reports break policy; key polling/cancellation
 and optional-ab looping/-ad wait bypass are not implemented.
- FRAME carries the source counter assignment before decode/presentation,
 followed by visible CURTAIN and WAIT_COUNTER for that same counter.
 WA 1 requests a wait for sound completion. ANIM.C:1998–2009,2043–2063.
- PL emits raw 64-byte index/R/G/B nibble commands only when original
 G8212 cache contents change. P8 exposes F8294 commands, a no-op on the
 selected VGA driver. DAC conversion and display publication are separate.
 ANIM.C:2064–2093 and 1757.
- Start/end erasure and hold flags represent -as/-ae/-ah. END's normal
 command is `anim end -as -ae`; IBMIO.C G8102:2411–2418. Erasure is an event,
 not a generated image or an already completed presentation.

## Sound resources

`dm1_v1_i34e_end_resources_pc34_init` validates an immutable PC34
GRAPHICS.DAT view: LE 8001 signature, four directory tables, every accumulated
stored range and exact file end, bounded to 4 MiB and 4096 entries.
`dm1_v1_i34e_end_resources_pc34_pcm` revalidates that directory and reads a
BE16 sample count from the selected stored entry. ANIM.C F8304:1710–1752
and F8306:1774–1807 use stored bytes directly; this path never LZW-decodes.

TD events register GRAPHICS entry references. SD events validate the BE16
length and expose original signed sample bytes as a constant view. A backend
must convert SD by adding 128 into separate output, preserving script input.
SO identifies the registered resource and requests rate 5000/volume 3;
ANIM.C:2014–2033. TD PCM is unsigned and must not be passed unchanged to a
backend expecting signed samples.

Rate 5000 is the source request. IBMIO.C F8120:1966 truncates 1193180/5000
to PIT divisor 238. The source calculation constant is not a measurement of
the physical PIT clock. The API reports both requested rate and divisor
without claiming exact 5000 Hz output,
waveform/device parity or playback completion. Returned sample pointers
borrow the original GRAPHICS view; this component neither extracts files
nor owns an audio device.

## Permanent checks and evidence limits

`test_dm1_v1_i34e_end_anim_pc34` requires no original data or Python. Its
assertions stay active under NDEBUG/Release. Synthetic controls cover loop
counts 0–11, nesting, deferred jumps across non-frame records, final-record
skip, mid-stream DO/BN, constant SD, TD/SO mapping, WA, palette suppression,
event order, curtains/erasure, malformed operands, resource/stack overflow,
truncation and transition budgets. Resource controls distinguish stored and
expanded lengths, exact PCM pointers/counts and source divisor 238.

`test_dm1_v1_i34e_end_anim_original_pc34` is a separate optional C test.
CTest selects the English PC 3.4 archive from
`FIRESTAFF_DM1_WORKSPACE_DATA_DIR` when present at configure time. For a direct
run, set `FIRESTAFF_DM1_I34E_END` and `FIRESTAFF_DM1_I34E_GRAPHICS` to original
loose-file or `archive::member` paths. It uses the existing bounded in-memory
asset reader with no extraction, and authenticates the exact retained bytes:

| Input | Identity |
|---|---|
| END, 364196 bytes | SHA256 b08c847af22f09617000f45f3699ac7b3e9090c8b4344eb3a3e4984aa44b90d3 |
| GRAPHICS.DAT, 363417 bytes | MD5 fa6b1aa29e191418713bf2cda93d962e |

Unselected media returns 77. Configured unreadable or wrong-identity input
fails. No missing-media skip is evidence that an ending works.

The original oracle requires 900 expanded frames, 977 executed records, 7 TD,
43 SO and this exact frame-offset/attribute SHA256:
`d8b25f7f1f6da74c93350867396d156883c87a05738280234cd4edd136a9b427`.
Every SO resolves again and matches its cached borrowed sample pointer,
count, requested rate 5000, divisor 238 and volume 3. All 900 frames decode into
one continuous 320×200 surface through the existing shared F8288 decoder,
with indices below 16. Retained script/graphics identities are checked again
after execution. This is data/control/resource evidence using a shared
decoder, not independent original-binary image or audio parity.

No M11 FUSE, World/save layout, scheduler, normal gameplay tick or final
handoff is changed by this component. A complete ending still requires its
source-ordered 43 F0445 updates, authentic Timeline/native ownership, actual
Draw/Sound/PIT acknowledgements and END presentation/audio integration.
