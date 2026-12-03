# Theron JP frame-3800 main-RAM consumer trace (run 11)

## Scope and media identity

This cold PCE Fast replay used authentic Japanese Rev. 1 Track 02 media and
System Card v3.0. No save state was loaded. The wrapper verified the raw
Track 02 BIN against its MODE1/2048 ISO projection.

| Input | Identity |
| --- | --- |
| Raw Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Normalized Track 02 ISO | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card v3.0 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Instrumented Mednafen binary | SHA-256 `f4f77a73bd70e2beef183293ebc38383c53ebb76c66aeb2ee5e49879c20c5733` |

Capture ID: `8e33deef887546e487b7b8315729ccd9`. The capture ran the instrumented
`pce_fast` module for 300 seconds with the same 24-event cold-input plan used
by the preceding frame captures. Its wrapper ended with timeout exit 124 and
`transition=missing`.

## Frame-aligned observation

The one-shot snapshot was written immediately after `VDC_RunFrame`:

| Receipt field | Value |
| --- | --- |
| Rendered frame | 3800 |
| Scripted-input frame | 3800 |
| Shared event sequence | 4918365 |
| CPU timestamp | 119664 |
| Surface | 512×242 pixels, 4 bytes per pixel |
| PCE display rectangle | `0,4,341,232` |

The snapshot receipt SHA-256 is
`156a2468e0c93a8e1f16b84a9e9a0c2f5bf0bb703a22bb946aa76be93f51941c`. The
surface hash is `2457ac29f017f16ce78c9d0dd5e05b10ba863e96dc2d5b90b49ced0580c89abb`;
VRAM `33c7fc87e27cd0fa29f9f08878c840ce2fda86b4e9dbe236e542e8701c174a93`;
SAT `fed997c3a2d1f2437f87c2d020db68769ed1fdfa25680f45d86fb89d28d6432a`;
VCE `ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875`;
and VDC state
`ffd2a0bbc6610c3ba837fd095b1ba3ca64ae4b4c88d61710a465aa2853147dc3`.
Those payload hashes match the earlier frame-3800 capture in the [run 1
report](theron-jp-pce-fast-frame3800-cold-capture-run1-20261203.md). The earlier
report describes the visible display rectangle; repeating the same pixels
does not supply gameplay provenance.

## Authentic source reads and scripted input

The CD data-port sidecar retained 300,000 bytes. Five verification loops
matched all observed bytes to authentic JP Track 02; the trace spans LBAs
3738–5407 with 145 unique LBAs. The verifier reported observed-byte SHA-256
`dee5ccc67cd7b9c44c39d9eb30f00e0ed1e29d7c6b4f34dcc625b13f6ba5d651` and
reader PC `$EA99` / physical `$000A99`. The retained sidecar's SHA-256 is
`49d75bb673d5c64a8bf895a2c82d708309c81d600c32c22d36d30dbc62235952`.
This authenticates the observed CD bytes, not a transfer of those bytes into
the code or data consumed for this frame.

The scripted-input verifier passed all 24 events: each event frame had a
following controller read and scripted-mask read. Nineteen witnesses were
System Card polls and five were non-System-Card reads. The final verifier
boundary was event `1037477`, reader PC `$44C1`. This establishes delivery and
polling in this replay, not causality or a gameplay response.

## `$20C9` read window and source candidates

The main-RAM consumer sidecar retained 1,387,859 reads and continues to event
4925626, past the exact-frame event. Its broad per-offset sample cap was hit
for offset `$0241` at 16 reads. The `$20C9` stream itself has 13 rows and no
reported cap for that address. It records reads of logical `$20C9` / physical
`$1F00C9` by PCs `$CCE0` and `$D365`. The last captured `$20C9` read was at
event 4918280, 85 shared-event numbers before the frame; no later `$20C9` read
appears through the sidecar end. This is bounded negative evidence for this
address in this capture, not proof that the value is unused elsewhere.

At `$D365`, the consumer rows carry code bytes `A5 C9 C9 FF F0 51 C9 00`.
Five repeated scans of the authentic raw BIN found this eight-byte window at
seven raw offsets: `0x9CFA5`, `0xE67A5`, `0x12FFA5`, `0x1797A5`, `0x1C2FA5`,
`0x20C7A5`, and `0x255FA5`. Static decoding of those bytes gives `LDA $C9`,
`CMP #$FF`, `BEQ $D3BC`, followed by `CMP #$00`. The runtime rows and static
matches do not prove which Track 02 copy was loaded, the branch outcome, or
the meaning of `$C9`.

The reference-only CD-RAM writer-PC sidecar retained 327,680 writes and has no
sample-cap marker; its last row is event 4907912 at writer PC `$EA9C`. It does
not cover every possible writer, nor does it join a unique source read to the
`$20C9` consumer. Sidecar SHA-256 values are:

| Sidecar | SHA-256 |
| --- | --- |
| Main-RAM consumer | `070913f7a7880877064d19847741ca2babe0d613c1a3f2201ba37c7c48c8e35d` |
| CD-RAM writer PC | `d90158f6d326a71edccf3355fe81143a3acd392f63fdaf5fd784cdf00670bb5f` |
| Scripted input | `3480adbaca02d3f9a2d6dcae2b4b6c906b9f912e7ff9632b581ae6859cf93962` |
| Transition receipt | `3c934ca20c76f7267860626550903c86917ffa605f888a1d4e57ce51070a4a5a` |

## Rejection and next source join

The wrapper observed no BIOS `$E11D` carry branch and no CD IRQ. Only 256
authenticated dynamic CD-to-RAM receipts were available, so it rejected the
game handoff and recorded `transition=missing`. The frame must not be treated
as verified retail gameplay, a validated active map/pose, or native Firestaff
parity.

Cold run 14 later followed the `$D365` comparison in a separate session and
joined `$20C9=$02` to the not-taken `$D36B` successor; see the [run 14 report](theron-jp-d365-follow-cold-run14-20261203.md).
The next step is to bind `$C9` to a unique Track 02 LBA-to-RAM occurrence and
an independently source-bound active-map/pose consumer before using it for
rendering or movement. See the [run 8 D334 result](theron-jp-d334-cold-up-run8-20261203.md),
[exact-frame snapshot guide](../../theron/THERON_EXACT_FRAME_SNAPSHOT.md),
[capture runbook](../../theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md), and
[capture readiness record](../../theron/THERON_CAPTURE_READINESS.md).
