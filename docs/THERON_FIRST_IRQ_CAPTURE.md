# Theron first IRQ capture

The reference direct boot capture can continue through the first System Card
IRQ1 return at $E8E2. Follow the disposable upstream build instructions in
[the RAM capture guide](THERON_DIRECT_BOOT_CAPTURE.md), adding
`--through-first-irq` to the instrumenter invocation alongside
`--replay-input`. Run with a fresh `THERON_BOOT_RBW_PREFIX` and wait for
`.done` before verifying.

```sh
python3 tools/theron/verify_direct_boot_first_irq_rbw.py --region US \
  --trace "$CAPTURE_PREFIX.trace" --entry-ram "$CAPTURE_PREFIX.ram" \
  --done "$CAPTURE_PREFIX.done"
```

Choose JP for the Japanese disc. The verifier checks 132 observed offsets
against the entry RAM and pinned reference values. The first 119 offsets
also pass the $4002..$4511 verifier. The additional observations cover the
System Card work and controller scan before the first IRQ return.

The source reset TII clears $2200..$3FFF and $CBB7/$CBB9 writes $1F to
$2227. The source IRQ increments $2241 at $E88A and $2249 at $E8A5.
Their entry values depend on elapsed VBlanks during the omitted firmware
startup. The reference captures report $58 for US and $57 for JP. The
$2228 value of $08 reflects RUN held in the reference input plan. Controller
values and the $2232 previous-sample shadow depend on actual input. The
capture verifies one reference execution and cannot establish arbitrary
input or timing. Preserve unknown RAM until a source operation establishes
it, and keep physical controller state owned by the live input device.

Keep captures, game media and firmware outside the repository. The native
runtime does not require the offline emulator or firmware.
