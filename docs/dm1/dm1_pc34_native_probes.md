# DM1 PC 3.4 native probes

Two test runs on original media. They check the event list that the menu
starts, not a full game.

## Native I34E startup probe

This opt-in test uses the existing campaign executable but exits after genuine
Hall recruitment, first-map admission and eight real ticks. It authenticates
the original English DOS 3.4 owners, selects native capacity 467 before event
production, and checks physical/raw/ACTIVE/event ownership. It does not run
combat or END. Default startup remains unchanged; custom data, capacity 2916
and other editions are outside this result.

```sh
python3 tools/run_assisted_campaign.py \
  --binary build/test_m11_dm1_pc34_campaign_first_key_real \
  --profile tests/profiles/dm1_pc34_native_first_map_probe.json \
  --archive "$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip" \
  --workdir .codex-scratch/native-first-map --timeout 120
```

The runner supplies both explicit profile flags after removing inherited
Firestaff flags, uses dummy SDL drivers, and reaps its child. Missing original
media skips with 77. The recorded Linux run passes in 6.364 s; the C37 count
stays at 15 through all eight ticks. Event identity and AI dispatch were not tracked.

## Native I34E first-Gold probe

This separate profile runs real Hall recruitment, action-menu Mummy combat,
original key/lock interaction and first Gold gate passage with normal resources.
The recorded run ends at tick 699, map1 `(1,3,S)`, with two living champions,
fourteen physical/raw/ACTIVE owners, fourteen validated C37 rows, capacity
467 and no native fault.

```sh
python3 tools/run_assisted_campaign.py \
  --binary build/test_m11_dm1_pc34_campaign_first_key_real \
  --profile tests/profiles/dm1_pc34_native_first_key_probe.json \
  --archive "$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip" \
  --workdir .codex-scratch/native-first-gold --timeout 120
```

The four-key profile disables resource assistance. The runner clears inherited
Firestaff flags, uses dummy SDL and reaps its child; missing original media
skips with 77. The recorded run exits 0 in 17.15926949 seconds using retained
runtime archives. This does not establish a full native campaign, normal-resource
game completion, a full rebuild or physical display/audio behavior. Later full-route
readers still need native slot/union adaptation. [Scope and remaining work](../../TODO-dm1.md).
