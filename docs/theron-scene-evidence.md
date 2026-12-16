# Theron scene evidence

The 24h readiness tool inventories the bounded scene checks alongside the
existing V1 and V2 checks. CTest may skip tests when private media or trace
inputs are absent. The report lists scene tests that did not execute.

Use the following command to fail when any scene evidence test is skipped
or disabled.

```sh
python3 tools/theron_24h_readiness.py --build-dir "$BUILD" --data-dir "$DATA" --require-scene-evidence
```

Build the selected tests first and set the media and trace
variables documented by each test. The tool writes its report and manifest
under `parity-evidence`.

Passing these checks establishes their bounded source and capture
comparisons. It does not establish a fully playable native scene or
complete platform parity.
