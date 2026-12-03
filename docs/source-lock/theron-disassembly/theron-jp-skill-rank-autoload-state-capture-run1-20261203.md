# Theron JP skill-rank autoload state capture (2026-12-03)

## Scope

Three bounded PCE Fast reference-emulator sessions replayed the authentic JP
Akutuba F5 save state `TQJP.4a509a41466c7f2e7fda15da41054aa3.mc0`. The state
SHA-256 is
`b4f2a06788e4723110b19892f93e8ac4aef1b5c18c6358a9fe36f1baf747b068`.
The original state and private trace bundle remain outside the repository.
The autoload receipt marks the state load verified and the capture as
state-trace-only. The guest trace records execution in active mapped
Theron/Stage-2 runtime code after load. This is not a cold-start run; the
receipt does not bind the loaded code to a same-run disc source occurrence or
identify the stage-3 Track 02 record.

The isolated Mednafen 1.32.1 PCE Fast build used authentic JP CUE/Track 02
and System Card media. It did not include a paired raw BIN for same-run
source-occurrence binding. The capture wrapper accepted the bounded state-only
trace and autoload receipt, but reported `transition=missing`, zero CD IRQ
callbacks, zero authenticated CD-to-RAM receipts, and no cold BIOS `$E11D`
handoff.

## Repeated loops

| Loop | Host input | Capture ID | Rank windows | Result |
|---|---|---|---:|---|
| 1 | None | `fdd1607b18594f3cbcc218d876487956` | 0 | Autoloaded state remained in the repeated selector path |
| 2 | `i@120:240` | `81382272ceb142088788659be5764deb` | 0 | One scheduled input was applied; no handoff or rank entry |
| 3 | `left@120:120,up@300:120,i@480:1` | `efab8fe0a59c4962a8ef3e5b27d3a6aa` | 0 | All three scheduled events were applied; no handoff or rank entry |

The skill-rank trace files contain only their headers. The verifier therefore
has no complete candidate window to validate. Run 1's bounded guest trace
contains 1,851 sampled Stage-2 selector-PC rows: `$50CA` (1,194), `$5025`
(192), `$5800` (193), and `$51CE` (272), with MPR1 `$F8` and MPR2 `$68`.
Static disassembly identifies `$5800` as selector dispatch through
`JMP ($5810,X)`; the sampled accumulator is from instruction entry and does not
prove the selector result. `$51CE` is an ambiguous runtime overlay at MPR2
`$68`, with no loader/source-occurrence join. These rows establish execution
in the loaded Stage-2 selector path, not skill evaluation or a specific UI
selection.

Run 1 had no scheduled host input. Runs 2 and 3 record repeated `$44C1/$44D2`
controller polls (473/559 reads per sidecar); all three events in run 3 were
seen at polls. These observations establish polling and event delivery only,
with no join to rank code or a rank consumer. The captures do not establish a
dungeon status-panel action or display behavior.

## Evidence and limits

The retained external bundle is
`/Volumes/Extern-disk/.codex-scratch/theron-skill-rank-state-only-20261203/`.
SHA-256 values:

| Artifact | SHA-256 |
|---|---|
| Run 1 skill-rank trace | `584f1e6fcab4be8b27eeee8b469407f7b479bfd25e15c832a68e2d84769ed310` |
| Run 1 guest trace | `c8e71a0b5724117231c0d632f379b5cac787fcfe6ecb4b151c73526024c4a07f` |
| Run 1 transition receipt | `53bade5c2276fd203cace7fb9fa5c5648cb79df23a04c29e74f94cbf7a96834d` |
| Run 2 skill-rank trace | `1feccb8dda670fffd9de8c2fd87a1b71b123e318384c61f667d764dad698f348` |
| Run 2 transition receipt | `48c4d7d07b6afce64ff6bc4b76e2a3e69b302c4f9920354670e40228124b508a` |
| Run 3 skill-rank trace | `fab4b8b87cd963944eaa8a58d2466ab7c7b5a3bc965d18b4df85150cd4d5e158` |
| Run 3 guest trace | `fd2a567bd0f2dac2cb28aa216c5acf38a3676222947dd79e9100b6de2e89cd9a` |
| Run 3 transition receipt | `05d15fc90265db4549112df806b5ca9eaf276a6c3ab2693620c0a2bcdadf6f11` |

These are negative, bounded results for this save state and these inputs; they
do not rule out evaluator execution after selecting the in-game status/skill
display. A next diagnostic can reuse the immutable autoload state with a fresh
isolated output/profile, exercise that display, and require a complete
candidate window joined to helper returns and the displayed-rank consumer.
The XP-to-rank formula still requires authentic nonzero experience and a
confirmed runtime return contract; do not infer it from these captures or
static candidates alone. Cold media provenance and gameplay parity remain
separate gates. No game media or firmware was added to Git.
