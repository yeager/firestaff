# Native JP SDL item transaction on authentic Track 02

## Evidence identity

The route ran through Firestaff's native macOS SDL application with the
hash-verified Japanese Rev. 1 raw Track 02 at
`~/.firestaff/data/theron/TQJP02.bin` (MD5
`b7afb338ad31be1025b53f9aff12d73a`). The application was launched with
`--theron-native jp --debug` and SDL dummy video/audio. No emulator or
emulator state supplied runtime behavior or item data.

A native JP fresh-start probe loaded Ak-Tu-Ba dungeon 1, level 0. Enumerating
that loaded world found a source-origin-valid, property-verified carryable
object at `(4,0)`: category 5, item type 40, source ref 54287, source index 15,
and raw record bytes `1fd8a83c`. The authenticated JP name lookup reports
`ウッドシールド` (wooden shield).

This test verifies the loaded world's source-backed item and SDL transaction.
The later start-pose audit classifies the JP first-floor start candidate as
`FIRST_FLOOR_FALLBACK`; therefore this probe does not establish a currently
admitted, source-bound JP fresh-start route. See the [start-pose audit](theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md)
and [current capture readiness](../theron/THERON_CAPTURE_READINESS.md).

## SDL route

The regression starts at `(1,0)`, follows the open Track 02 corridor via
`(1,1) → (2,1) → (3,1) → (3,0)`, turns east, then sends the normal keyboard
pickup, inventory-toggle, and drop commands. Its scripted inputs are:

```text
key:s, key:d, key:d, key:w, key:e, key:g, key:i, key:p
```

The runtime debug log records `ITEM PICKED UP`, the source-decoded name
`ウッドシールド` when the selected inventory slot is reported, and
`ITEM DROPPED`. The final pose remains `(3,0)` facing east. The test checks the
real-media boot hash, loaded dungeon, expected pose, and all three action
receipts; an absent or invalid source item fails the test.

The CTest case `theron_v1_jp_sdl_input_events` passed three consecutive loops
on this authentic JP media. The US `theron_v1_sdl_input_events` regression
passed three consecutive loops as a regional control. The separate
`theron_v1_m11_real_bram_continue` regression also passed three loops against
the authenticated US Track 02 and Akutuba-complete BRAM; it verifies stage
transition preservation and confirms the source BRAM remains unchanged.

## Scope

This establishes a bounded native JP pickup/select/drop input route for one
source-bound floor object, alongside the existing US sandals route. It does
not establish that every item category or placement follows original retail
semantics, nor complete inventory/equipment/use, visual, save, campaign,
combat, audio, or overall Theron parity. See [Theron input controls](../theron/theron_input.md), [capture readiness](../theron/THERON_CAPTURE_READINESS.md), and the [real-data inventory](../theron/THERON_REALDATA_INVENTORY.md).
