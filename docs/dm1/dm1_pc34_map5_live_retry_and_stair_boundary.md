# PC34 map5 living retry and stair command boundary

The two campaign-test corrections preserve ordinary game input and all
existing ending requirements. They change no gameplay implementation or
resource defaults.

## Observed failures and corrections

The northern-grave return requested map5 `(17,17,W)` while the original living
Skeleton44 occupied that square. The strict route planner correctly found no
path. The return now rechecks actual raw/typed health, count and ownership on
each decision. It takes one ordinary movement edge when a current path exists,
or one actual AI-active idle otherwise, within 256 decisions. The original
Door73 button, passage and outside-closure sequence remains mandatory.

The descent to map6 captured its command tick before waiting for a real
movement gate. That included the wait in an assertion intended to cover only
one input. The test now finishes the gate wait first, refreshes the stair and
formation previews, and then requires exactly one command tick. Destination,
map-state, champion rotation and creature-owner assertions are unchanged.

## Original-data assisted witnesses

The local English DOS PC3.4 replay used archive SHA256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
It read the archive locally without extraction. The replay used a separate
unpublished controller prefix and explicit test resource assistance.

- Four real idle ticks let Skeleton44 move from `(17,17)` to `(18,17)`.
  HP remained `44/43/43/45`, with one physical and one observed AI owner.
  Fresh ordinary commands reached the reverse approach and completed the
  unchanged door passage and closure.
- The final movement gate advanced T31523->31524, from 1 to 0. The ordinary
  stair command then advanced T31524->31525. Actual and predicted destinations
  were map6 `(25,25,N)`, `partyMapIndex=6`, `newPartyMapIndex=-1`. Rotation and
  the owner census of five living map6 groups passed.
- That replay continued through map7 into map8 and exited 1 at T40781 in the
  NW Vexirk key-drop guard. It was not an END pass. A later replay
  [observed that original key drop](dm1_pc34_nw_pursuit_key_drop.md).

The assisted replay executable SHA256 was
`87ae633c19644077b127cc394575bd40350111b655968da40520c66dda62e845`.
Its two header bodies and all their relevant helper bodies match the public
changes; the surrounding assisted controller is not part of this batch.

## Independent public integration check

The unchanged campaign entry and 57 other test files came from public
`aa581426faa752f0dc8b71f461c08a844336787d`; only the two headers below were
overridden. One translation unit compiled and linked with the genuine
recorded GNU11, `-g`, `-UNDEBUG` target flags and unchanged public runtime
libraries. All 60 actual test dependencies and 433 total dependencies were
checked. Non-test headers matched public Git objects; all 15 runtime archives
and the generated include remained unchanged. Object/member layouts matched
the public runtime. No game or original media ran on the build host.

| Artifact | SHA256 |
|---|---|
| `dm1_pc34_map5_south_grave_return_real.h` | `5d7c8594970e84afb6dca1d98d0f8d5bc48559598c96b809ddc5acc215c86d14` |
| `dm1_pc34_map5_descend_real.h` | `b94444967c3a217996bc254061e89485f2f147bbe7e7a49fdc477e317ff4dbcb` |
| Public-entry integration executable | `09e3db2cc1fd5cdeb044a3886c3e7734e0b1f617c9076f9b2afb78e4246df506` |

The compile/link check is distinct from the original-data assisted suffix
execution. It does not claim that the public entry completes the unpublished
prefix, that all retry branches were exercised, or that normal-resource,
presentation or complete campaign parity is established. The full ending
oracle remains intact. Continue the open work in [TODO-dm1](../../TODO-dm1.md).
