# Theron JP native motion route

The authentic JP Rev. 1 raw Track 02 (MD5
`b7afb338ad31be1025b53f9aff12d73a`) contains the projected
`$C1FC` instruction at raw offset `$A2A1C`. It copies two staged
coordinate bytes from `$20B4` to `$2040`. The following
`$C203–$C205` stores the party mask `$02`, and `$C212–$C214`
reads the facing at `$3F` into `$B1`. The instructions shown here
do not modify `$3F`.

The [JP TII observer](theron-pce-fast-tii-position-observer-20261029.md)
records the UP stimulus and two coordinate commits in one save-state
replay. That replay does not establish the active map or prove that every
execution of the shared copy is a player movement.

The standalone native test loads the authentic JP Akutuba map and binds
the authentic startup roster. It selects clear floor edges from that
map, then exercises the boot input facade in all four facings for forward,
backward and both lateral commands. It checks the resulting coordinates,
unchanged facing, receipt and world tick. It also checks left/right turns
in place. The selected positions are test positions on the source map,
not asserted original startup poses.

Run the compiled `tests/test_theron_jp_native_motion_route.c` with the
source gate below.

```sh
python3 scripts/verify_theron_jp_native_motion_route.py /path/to/TQJP02.bin /path/to/test
```

This checks native input-to-world integration on ordinary source floor
cells. The general route does not establish original input cadence, collision
on special tiles, every pose-to-map join, or rendered parity.

A separate cold JP capture observed II+UP at frame 4400 and the `$C1FC`
coordinate copy from `(2,3)` to `(3,3)` at frame 4408, with facing 1.
The native test now checks the same pose and forward command against the
decoded Akutuba map. The origin is a closed teleporter square and the
destination is ordinary floor. The descriptor checks use level 1, which
contains source doors; level 0 contains none. The test does not reproduce
the captured IRQ cadence or establish every collision path.
The [capture verifier](../../theron-gameplay-reference-iiup.md) checks the
private input, writer and pose evidence with pinned identities.
