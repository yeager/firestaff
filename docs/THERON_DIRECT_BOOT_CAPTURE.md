# Theron direct boot RAM capture

The native direct entry tracks unknown RAM until a live write establishes it.
The offline verifier checks the bounded read-before-write set from $4002 to
$4511 against authentic US or JP captures. The digest covers sorted pairs of
little-endian RAM offset and byte. Addresses outside the observed set remain
unknown. This evidence does not establish all later interrupt paths.

## Reproduce the reference capture

Use a disposable copy of upstream Mednafen 1.32.1 and locally owned game
media and System Card firmware. The instrumenter checks the original CPU
source hash and optionally checks the input source hash before changing them.
The emulator is an offline reference tool. The native runtime does not use it.

```sh
python3 tools/theron/instrument_theron_boot_rbw.py \
  --source-root "$MEDNAFEN_SOURCE" --replay-input
cd "$MEDNAFEN_SOURCE"
./configure --disable-apple2 --disable-gb --disable-gba --disable-lynx \
  --disable-md --disable-nes --disable-ngp --enable-pce-fast --disable-pcfx \
  --disable-psx --disable-sasplay --disable-sms --disable-snes \
  --disable-snes-faust --disable-ss --disable-ssfplay --disable-vb \
  --disable-wswan --without-libflac CXXFLAGS=-O2
make -j2
```

With a fresh output prefix, run the instrumented executable. On a headless
Linux host, use `xvfb-run -a` before the executable. The reference replay
holds I at frames 600 and 1200, then RUN at frame 1800, for 300 frames each.

```sh
THERON_BOOT_RBW_PREFIX="$CAPTURE_PREFIX" "$MEDNAFEN_SOURCE/src/mednafen" \
  -force_module pce_fast -sound 0 -video.driver softfb \
  -pce.input.multitap 0 -pce_fast.arcadecard 0 \
  -pce_fast.cdbios "$SYSTEM_CARD" "$GAME_CUE"
```

After the .done file appears, stop the reference process and run the
verifier from the Firestaff checkout.

```sh
python3 tools/theron/verify_direct_boot_ram_rbw.py --region US \
  --trace "$CAPTURE_PREFIX.trace" --entry-ram "$CAPTURE_PREFIX.ram"
```

Use JP for the Japanese disc. Keep raw RAM, traces, game media and firmware
outside the repository. A capture from a different input sequence or
reference configuration may differ and should be investigated before changing
the pinned evidence.
