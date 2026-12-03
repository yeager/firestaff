# Theron JP D349 UP Cold Capture — Run 1 Rejected (2026-12-02)

## Capture identity

This was a cold Mednafen PCE Fast replay on TRV2 using the authenticated JP
Rev. 1 Track 02 and canonical System Card. No save state was loaded. The
scheduled replay contained 24 events: the initial `run@120:240`,
`i@420:240`, and `i@780:240`, twenty 100-frame Button I events from frame
1140 through 3420, then `up@3660:120`.

| Input | Receipt identity |
|---|---|
| JP Rev. 1 raw Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Verified MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49`; raw/ISO binding passed |
| Canonical JP System Card image | raw MD5 `ff1a674273fe3540ccef576376407d1d`; runtime body MD5 `38179df8f4ac870017db21ebcbf53114` |
| Instrumented Mednafen binary | MD5 `f4214c713d8303a47cbcddbb25fc8de5`; SHA-256 `8a9654b3653a51688352a4fd82c34f64a1783e17ed96994aeaa1b3c00f011f99` |
| Capture ID | `812150f62f5f4ca5b4fdaf0314e40874` |

## Result

The capture wrapper rejected the run. Its System Card bootstrap trace did not
observe the `$E11D` BIOS carry branch to `$4000`, the receipt reports
`transition=missing`, and only 4 of the 24 scheduled inputs were emitted.
The final UP event was not reached. The `$D349` sidecar has only its two
provenance header lines: status is `not_observed`, with no trigger or
instruction rows. Its SHA-256 is
`2dd617fbf79a10364d46d9c65ca158fe8e3b2f8eb151cf5dfd3c019dfaafb739`.

The narrow System Card status, callback-state, I/O/RAM, and decision checks
passed, but they do not repair the missing game handoff. This capture is not
a valid UP/control pair, does not source-map executing game code, and provides
no movement, coordinate, gameplay, or native-parity evidence. Raw traces are
retained outside Git under
`/home/trv2/.cache/firestaff-theron-d349-hook-20261202/captures/d349-up-01/`.

Fix the cold launch route before repeating the authentic UP capture and its
matched neutral control. See the [tool contract](theron-jp-d349-follow-trace-tool-20261202.md)
and [current Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
