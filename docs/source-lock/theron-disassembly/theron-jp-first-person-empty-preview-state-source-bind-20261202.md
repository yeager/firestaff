# Theron JP first-person state with an empty preview: diagnostic source bind (2026-12-02)

## Result

A cold Mednafen 1.32.1 PCE Fast run on authentic Japanese Rev. 1 media reached
the first-person Akutuba dungeon screen. The same run saved a 230,518-byte
`.mca` state. Its screenshot shows the dungeon HUD, but its state header has
preview dimensions `0x0`, so the normal Firestaff state inspector correctly
rejects it as a save-state input.

The inspector now has an explicit `--diagnostic-empty-preview` mode. It parses
the complete named sections for source analysis while continuing to label the
state rejected for Firestaff admission. Against the authentic JP Track 02 BIN,
the diagnostic reports one exact Akutuba descriptor/map span in HuC CD RAM at
relative offset `$1891D`, physical address `$0E891D`. The current MPR table maps
physical page `$74` in slot 3. No contiguous map copy was found in BaseRAM.
This establishes source-byte presence in the state and a current MPR mapping;
it does not establish a CD-to-RAM writer join, selected active map, party-pose
consumer, movement effect, renderer ownership, or native parity.

The capture input plan contained 23 events: a four-second RUN hold, two
four-second Button I holds, and twenty one-frame Button I presses. The bounded
input trace reached its 1,048,576-read cap before it recorded a controller
read for event frame 3300. The independent verifier therefore rejected the
input-consumption package. The screenshot confirms a visible first-person
screen in the reference emulator; it does not upgrade the incomplete input
trace or the state into accepted gameplay evidence.

## Authentic inputs and retained identities

- JP Rev. 1 raw Track 02 MD5: `b7afb338ad31be1025b53f9aff12d73a`.
- JP Track 02 MODE1/2048 projection MD5: `62a39bbf43415c9739c41c2481080a49`.
- CUE SHA-256: `0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77`.
- System Card 3.0 MD5: `ff1a674273fe3540ccef576376407d1d`.
- State MD5: `e2bc2706c6a4e034a126898727d83aae`.
- State SHA-256: `6e90596ca720daf83ce8837279f1387d148550c20e0221b0d584edbc16c5ad58`.
- Reference screenshot SHA-256: `518dcf3676ff3dff0f8fc207ac6593344b85b43f8f8ec62fe4fa4bb8318a1976`.
- Rejected input trace SHA-256: `0a48a440f1f4a978d06b9c2f12d9b57c0173fd8b65e690a7a480cb9c41f49c1a`.

The media, state, screenshot, and raw input trace remain outside Git. The
state-only diagnostic used a temporary in-memory preview-header adjustment
solely to reuse the existing section/source verifier; no modified state was
written. The default CLI path and Firestaff save admission continue to reject
zero-preview states.

## Next evidence step

Repeat the cold route with the configured input-trace limit increased above
1,048,576, then bind the in-game controller read to its executing code and
join the Akutuba source read to its RAM writer. Keep the source, preview, and
gameplay-admission checks separate. Do not infer the active map from the MPR
mapping alone.
