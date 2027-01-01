# Edition notes

Details about single editions that go beyond the [README](../README.md).

## Chaos Strikes Back

### From the prison to the main dungeon

New Game starts in the prison, where you recruit the party. Save there, then
take the party to the main dungeon.

- **Atari ST and Amiga:** choose the save in the launcher's save list and press
  Action, or run `firestaff --csb-new-adventure <save> --data-dir <path>`. This
  does not change the prison save, but your next quicksave replaces it.
- **FM Towns:** use **Make New Adventure** on its Utility Disk.

### FM Towns

`--csb-fmtowns-ja` selects the Japanese package. It fails if that package is
missing and never substitutes the English one.

`--csb-utility-disk` opens the FM Towns Utility Disk. It implies `--game csb
--platform fm-towns`. The start menu has its own entry, **CSB Utility Disk (FM
Towns)**.

The original Japanese edition draws its letters with the computer's font ROM.
Firestaff needs no ROM: it uses the public domain Shinonome font of the same
size, so the shapes differ in detail. To see the original shapes, set
`FIRESTAFF_FMTOWNS_FONT_ROM` to your own 256 KiB `FMT_FNT.ROM` before launch.
Firestaff reads it in place and never copies it.

### Atari ST hints

`--csb-hint-oracle` opens the Hint Oracle of the Atari ST Utility Disk. It needs
`--data-dir` with the verified R1 files `HCSB.HTC`, `HCSB.DAT` and `MINI.DAT`,
loose or in a supported archive. `--save <MINI.DAT>` picks another original
save. It cannot be combined with the FM Towns Utility Disk.

### CSBWin saves

A complete CSBWin slot with its original name can be resumed with the matching
Atari ST 2.0 or 2.1 `GRAPHICS.DAT` and `DUNGEON.DAT`:

```bash
firestaff --game csb --data-dir /path/to/CSB --save /path/to/CSBGAME2.DAT
```

The whole save is checked before the game starts. Renamed copies, rosters and
`DMSAVE.*` files are refused, and so are saves with Extended Features (DSA).

## Dungeon Master

`--dm1-fmtowns-ja` selects the Japanese FM Towns edition and fails if its files
are missing. FM Towns otherwise starts in English.

## Dungeon Master II

The Japanese FM Towns edition uses only its own disc. Firestaff matches the
disc's text records to its translation catalogs, so no English PC files are
needed and the chosen interface language applies. See
[translation status](../po/README.md) and the
[FM Towns guide](wiki/DM2-FMTowns-Guide.md).

## Dungeon Master Nexus

Nexus needs only the disc image (CUE with its tracks, BIN, ISO or ZIP), no
Saturn BIOS. Music plays when the image includes the sound tracks. Games are
saved on the original's own screens, in five places.

## Theron's Quest

Choose the region with `--theron-native us` or `--theron-native jp`. No System
Card is needed. A CUE sheet keeps its own audio tracks, and the American
edition also accepts a CloneCD image or a ZIP. A loose Track 02 plays without CD
music. The Japanese letters come from a built-in public domain font, since the
original borrows them from the console.
