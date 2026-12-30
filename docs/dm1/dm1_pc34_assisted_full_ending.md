# DOS PC34 assisted full-ending replay

The full-ending test uses the existing Hall-of-Champions campaign executable
and a checked-in, explicit assistance profile. It recruits the original party
through mirror input, follows the dungeon through the Tomb and Amalgam, then
uses native Fluxcage/Fuse and authenticated END playback.

## Verified replay, 2026-12-30

The profile now sets `FIRESTAFF_TEST_DM1_NATIVE_BOOT`, so the run uses the
467-slot event list of a game started from the menu. One uninterrupted run
from New Game took about 8 minutes: END reported phase 4 at tick 50987, 900
frames, 43 sounds, completed 1 and interrupted 0. HP, stamina and mana are
still topped up. In four places the assisted route now waits for or fights a
creature in its way instead of stopping.

## Verified replay, 2026-12-12

This older run used the compact event list.


A fresh local run of these test sources completed in 404.152 seconds with
exit 0 and a reaped child. Native END reported phase4 at tick69396, 900 frames,
43 sounds/43 queued, completed1 and interrupted0. No FAIL or zero-HP assist
diagnostic occurred. The raw log matches the preceding assisted run exactly.

The single test TU has 60 test/434 total compiler dependencies, checked
against the published source variant and public non-test headers. It links
15 unchanged public archives with World/Runtime/View layouts
147112/48/1873280. The retained production census is an earlier baseline plus
the public core override, not a full current-main rebuild. Actual CMake/CTest
registration and synthetic runner cleanup checks pass.

| Evidence | SHA256 |
|---|---|
| Executable | `e2f4738cef9b8d85927e772ac7e9a4699572860c35d6ba07ca38e907deee0c37` |
| Test source pins | `c983b70114a88b37d80a298aa8e4b86b5243c5bdaac563ab9b9ef6651c982285` |
| Profile | `b31a5fb3f2123db4680be31d35d5bd562b9d36d14ee906edaee4f1a5b7d2c96b` |
| Original DOS EN34 archive (unchanged) | `6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33` |
| Raw local log | `c6d4c02e6e013da73f8270dd4ae422827f479eab0214721967ee344e23ea0b33` |

## Run the test

Configure with `-DFIRESTAFF_ENABLE_ASSISTED_ENDING_TEST=ON` and build only
`test_m11_dm1_pc34_campaign_first_key_real`, using `-j1`. Set the CMake cache
variable `FIRESTAFF_DM1_PC34_ARCHIVE` to the local original ZIP, or use the
existing workspace data directory. Keep original media on its owning machine.

```bash
ctest --test-dir build -R '^m11_dm1_pc34_assisted_full_ending_real$' \
  --output-on-failure -j1
```

For a transferred executable on the machine that owns the media:

```bash
python3 tools/run_assisted_campaign.py \
  --binary build/test_m11_dm1_pc34_campaign_first_key_real \
  --profile tests/profiles/dm1_pc34_assisted_full_ending.json \
  --archive /path/to/original-pc34.zip \
  --workdir build/test-runtime/assisted-full-ending --timeout 1800
```

The optional test is off by default. It runs serially, skips with 77 when media
is missing and has an 1800-second timeout. The POSIX runner clears inherited
`FIRESTAFF_*` flags before applying the profile, uses dummy SDL drivers and
records input hashes, raw output and exit status under its owned build
directory. It terminates its process group and reaps its child on timeout,
signal or error. Grandchildren are reaped by their parent/init; escaped sessions
and uncatchable wrapper termination are outside that guarantee. Windows/macOS
execution is not verified; unsupported hosts skip.
The executable retains the requested endpoint checks; the wrapper does not
turn a prefix PASS into campaign success. Local result files contain personal
paths and should stay private. Read raw logs as bytes or decode with
`errors="replace"`; original output can contain non-UTF8 characters.

## Assistance and limits

The profile enables current HP/mana refills, early/late HP maximum assistance,
prisoner stamina recovery, one mana recovery boundary and Zoooom stamina
recovery. The late bridge enables continued stamina refills. These are test
assists, not normal-resource game balance. New helpers validate living heroes;
the legacy refill checks presence only. Read-only zero-HP diagnostics observe
that limitation without changing its behavior.

Two existing planning operations temporarily change a saved live party context
and mask a floor tile as a wall, restoring both before input or time advances.
They do not supply a persistent teleport or open a passage. The selected-mode
source audit found no direct NPC health/count/link, original-key, XP/skill,
wound, timeline tick or RNG injection. This is source review, not a dynamic
store proof or a no-revival history claim.

Dummy-driver playback checks source receipts and transport, not physical
display/speakers or original-binary timing parity. Normal-resource play, manual
UI coverage and remaining editions/platforms are open. See the
[campaign procedure](../testing/campaign_parity_procedure.md) for the workflow
to carry forward to CSB and DM2 after DM1.
