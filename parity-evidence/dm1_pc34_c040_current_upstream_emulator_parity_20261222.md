# DM1 PC 3.4 first mirror C040 parity (2026-12-22)

## Source and capture identity

- Original: DOSBox-X running the installed English DOS 3.4 media. The
  640×400 screenshot is the first CHANI mirror C040 frame after selecting
  the portrait: `~/.firestaff/dm1-emulator-local/capture/fires_011.png`,
  SHA-256 `3b93300ebd602220ebf6bac6d486813ee091b087aa5188d8d1b1a6a42d982bc8`.
- Firestaff: the current upstream `build-picst-current/firestaff` executable,
  SHA-256 `1659c78c88850b7262c374ca05aee426d24970e6c746b329d9bc635f0a004fa5`.
  The executable was built from upstream `5e30b09534` before subsequent
  documentation and unrelated commits. Presented capture:
  `~/.firestaff/dm1-upstream-c040-audit/capture/firestaff-presented-20261222-172019.bmp`,
  SHA-256 `7541a2fe388fc3d396aad26fa21453fdd8296747e9c49985b5f7c03c78775593`.
- Media archive: `~/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip`,
  SHA-256 `6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
  Firestaff reported source ID `dm1`, PC asset MD5
  `fa6b1aa29e191418713bf2cda93d962e`, one champion, and C040 active.

## Same-state route and result

The native CLI route began with `wait:720`, followed by the Hall route from
`tests/test_dm1_v1_pc34_native_cli_boot.sh`. It inserted `wait:30` after each
key input, ended at `click:112:83,wait5`, and used `--boot-probe-frames 0`
so frames were not added after every input. Presentation was V1 at 320×200.
The emulator screenshot was reduced to 320×200 by taking the top-left pixel
of each 2×2 block, then compared with the presented Firestaff RGB frame.

There are **87 differing pixels out of 64,000**. They form one connected
component within x=111–121, y=74–89, at the original emulator mouse cursor.
Every game pixel outside that cursor region matches. The top champion row,
portrait, inventory body, health/stamina/mana and load text, resurrection
panel, right controls, and bottom area all match outside the cursor.

ReDMCSB `REVIVE.C` F0280:275–283 increments party count and calls
`F0368_COMMAND_SetLeader` for the first candidate **before** its
F0355 inventory call at line 353. That ordering explains why upstream's
leader assignment is correct in this first-candidate frame. This evidence
establishes C040 visual parity for this same-state PC 3.4 route; it does not
establish other mirror candidates or editions.
