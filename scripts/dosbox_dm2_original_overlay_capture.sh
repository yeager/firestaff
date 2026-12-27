#!/usr/bin/env bash
# Pass H2313 — DM2 original-overlay reference capture scaffold.
#
# Honest scope:
#   This script is the bounded source/runtime scaffold for future original-vs-
#   Firestaff DM2 overlay evidence. It stages the DM2 PC 1.0 EN canonical
#   archive (Dungeon-Master-II-Skullkeep_DOS_EN.zip) into a scratch tree,
#   generates a deterministic DOSBox config (DOS4GW/4DOS, fixed cycles, no
#   dynamic core), wires an explicit route-injection helper (Swift on macOS,
#   xdotool on X11/Linux), and normalizes 320x200 raw screenshots into
#   224x136 DM2 viewport crops plus 320x200 full-frame receipts.
#
#   It deliberately refuses to inject an unverified DM2 route: the script
#   only emits shots/keystrokes that the operator has explicitly validated.
#   The pass80-style classifier, the semantic route audit, and the source-lock
#   verifier gate are layered on top, not duplicated here.
#
# Why this is a scaffold and not a claim:
#   - DM2's DOS binary is a DOS4GW protected-mode executable (skull.exe +
#     dos4gw.exe), so the DOSBox config must reserve enough base memory and
#     keep the cycles deterministic.
#   - DM2's PC 1.0 EN first launch enters the Interplay splash, the press-any-
#     key intro, and then the main menu. A local original-executable New Game
#     route through map 0 (2,4,N) is recorded in TODO-dm2.md. This script
#     still requires explicit route events and writes labeled shots and honest
#     rawshot health + classifier input without inventing routes.
#   - The status remains OPEN-BOUNDED in FIRESTAFF_GAP_LIST.md until paired
#     dungeon_gameplay viewport rows from both original and Firestaff are
#     promoted with hashes that match the documented route.
#
# DM2_BLIT_SPECIALEFFECTS_HONEST_BOUNDARY
#   This script preserves the SKULLWIN c_gui_vp.cpp DM2_QUERY_BLIT_RECT and
#   DM2_blit_specialeffects region semantics by keeping the 224x136 viewport
#   crop coordinates (x=0..223, y=40..175) and the original 320x200 frame
#   receipt. It does NOT claim overlay parity with Firestaff: see
#   docs/FIRESTAFF_GAP_LIST.md (DM2 original-overlay evidence is OPEN-BOUNDED).
#
# Reference materials the verifier ties this script to:
#   - docs/dm2/dm2_viewport.md (RG1R/RG2R/RG3R region queries, 320x136 viewport,
#     224x136 backbuffer).
#   - docs/dm2/dm2_hud.md (right-panel system, three-stat panel, portrait classes).
#   - docs/dm2/dm2_input.md (SDL mouse + keyboard path; original SKULLWIN routes
#     use c_Tmouse + IBMIO_USER_INPUT_CHECK).
#   - docs/dm2/dm2_source_lock.md (archive/member identities for the DM2 PC EN
#     canonical assets).
#   - tools/verify_dm2_v1_original_overlay_capture_source_lock.py
#     (source-lock verifier; this script satisfies the route_tool_* rows).
#
# Usage:
#   scripts/dosbox_dm2_original_overlay_capture.sh --prepare      # write helpers
#   scripts/dosbox_dm2_original_overlay_capture.sh --dry-run       # show plan
#   scripts/dosbox_dm2_original_overlay_capture.sh --preflight-route
#                                                            # validate route shape
#   scripts/dosbox_dm2_original_overlay_capture.sh --run          # launch + capture
#   scripts/dosbox_dm2_original_overlay_capture.sh --normalize-only
#                                                            # crop existing rawshots
#   scripts/dosbox_dm2_original_overlay_capture.sh --print-route-template
#                                                            # emit a route skeleton
#
# Environment overrides:
#   DM2_ORIGINAL_STAGE_DIR=/path/to/staged/Skullkeep
#        override the default stage derived from
#        ~/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip
#   DM2_ORIGINAL_ARCHIVE=/path/to/Skullkeep.zip
#        override the canonical archive path.
#   DM2_ORIGINAL_PROGRAM='DM2.BAT'
#        override the DOSBox autoexec launch command.
#   DM2_ORIGINAL_ROUTE_EVENTS='wait:9000 enter wait:1500 shot:title ...'
#        operator-validated DM2 keystroke route. Required for --run.
#   DM2_ORIGINAL_EXPECTED_SHOTS=6
#        required rawshot count (default 6).
#   DOSBOX=/path/to/dosbox-x
#        override the DOSBox-X binary path.  DOSBox-X is the required
#        reference runner; this harness deliberately does not fall back to
#        another DOSBox implementation.
#   WAIT_BEFORE_INPUT_MS=3000  DOSBox warm-up before route injection.
#   NEW_FILE_TIMEOUT_MS=2500    how long to wait for new raw screenshots.
#   DM2_DOSBOX_CAPTURE_BACKEND=host
#        verification-only fallback when DOSBox's Ctrl+F5 binding does not
#        write captures on the current X11 host.  Captures the DOSBox window
#        through ImageMagick's X11 server-image path (XGetImage), which does
#        not composite the host pointer.  It crops the trailing 4:3 game
#        canvas and nearest-neighbour normalizes it to 320x200.  Requires
#        ImageMagick's `import`; never used by Firestaff at runtime.  The
#        legacy screen-compositor/scrot path is intentionally not accepted as
#        original-capture evidence because it can include the host cursor.

set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ARCHIVE_DEFAULT="${HOME}/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"
ARCHIVE="${DM2_ORIGINAL_ARCHIVE:-${ARCHIVE_DEFAULT}}"
# Capture staging is tooling-only and never a runtime input.  Keep it out of
# the source tree and require the explicitly documented local archive above;
# a hidden historical workspace must not silently substitute a different
# revision of the game.
STAGE_DEFAULT="${DM2_ORIGINAL_STAGE_DIR:-${REPO}/.codex-scratch/dm2-pc10-original-stage}"
OUT_DIR="${OUT_DIR:-${REPO}/.codex-scratch/dm2-original-overlay-capture}"
DOSBOX="${DOSBOX:-$(command -v dosbox-x 2>/dev/null || true)}"
DOSBOX_OUTPUT="${DM2_DOSBOX_OUTPUT:-opengl}"
# Keep the historical 3000-cycle capture profile as the default, but let a
# reference run select a faster *fixed* CPU rate when the retail DOS4GW
# loader needs longer than the bounded capture window.  This is an external
# evidence-tool setting only; Firestaff never reads it at runtime.
DOSBOX_CYCLES="${DM2_DOSBOX_CYCLES:-3000}"
WAIT_BEFORE_INPUT_MS="${WAIT_BEFORE_INPUT_MS:-3000}"
NEW_FILE_TIMEOUT_MS="${NEW_FILE_TIMEOUT_MS:-2500}"
ROUTE_EVENTS="${DM2_ORIGINAL_ROUTE_EVENTS:-}"
EXPECTED_SHOTS="${DM2_ORIGINAL_EXPECTED_SHOTS:-6}"
case "${EXPECTED_SHOTS}" in
    ''|*[!0-9]*) echo "ERROR: DM2_ORIGINAL_EXPECTED_SHOTS must be a positive integer" >&2; exit 2 ;;
    *) EXPECTED_SHOTS_COUNT="${EXPECTED_SHOTS}"
       if [[ "${EXPECTED_SHOTS_COUNT}" -le 0 ]]; then
           echo "ERROR: DM2_ORIGINAL_EXPECTED_SHOTS must be positive" >&2
           exit 2
       fi
       ;;
esac
case "${DOSBOX_CYCLES}" in
    ''|*[!0-9]*) echo "ERROR: DM2_DOSBOX_CYCLES must be a positive integer" >&2; exit 2 ;;
    *) if [[ "${DOSBOX_CYCLES}" -le 0 ]]; then
           echo "ERROR: DM2_DOSBOX_CYCLES must be a positive integer" >&2
           exit 2
       fi ;;
esac
SKIP_INTRO_SELECTOR="${DM2_ROUTE_SKIP_INTRO:-0}"
# The retail DOS archive starts through DM2.BAT (EREGCARD -> IBMIOP ->
# SKULL.EXE).  Invoking the protected-mode executable directly skips that
# source-owned setup chain and faults under DOSBox 0.74.
ORIGINAL_PROGRAM="${DM2_ORIGINAL_PROGRAM:-DM2.BAT}"
CONF="${OUT_DIR}/dosbox-dm2-original.conf"
LOG="${OUT_DIR}/dosbox-dm2-original.log"
PID_FILE="${OUT_DIR}/dosbox.pid"
KEY_HELPER="${OUT_DIR}/dm2_original_overlay_route_keys.swift"
KEY_HELPER_XDOTOOL="${OUT_DIR}/dm2_original_overlay_route_keys_xdotool.sh"
KEY_LOG="${OUT_DIR}/dm2-overlay-route-keys.log"
SHOT_LABEL_MANIFEST="${OUT_DIR}/dm2_original_overlay_shot_labels.tsv"
RAW_MANIFEST="${OUT_DIR}/dm2_raw_manifest.tsv"
RAW_HEALTH_MANIFEST="${OUT_DIR}/dm2_raw_frame_health.json"
CAPTURE_PROVENANCE_MANIFEST="${OUT_DIR}/dm2_capture_backend.json"
CROP_MANIFEST="${OUT_DIR}/dm2_viewport_224x136_manifest.tsv"
CROP_DIR="${OUT_DIR}/viewport_224x136"
SCREENSHOT_DIR="${OUT_DIR}/screenshots_320x200"
SIZE_LOG="${OUT_DIR}/dm2_artifact_sizes.txt"
STAGE_LOCK="${OUT_DIR}/stage.sha256"

usage() {
    sed -n '2,80p' "$0"
}

mode="prepare"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --prepare) mode="prepare"; shift ;;
        --dry-run) mode="dry-run"; shift ;;
        --preflight-route) mode="preflight-route"; shift ;;
        --run) mode="run"; shift ;;
        --normalize-only) mode="normalize-only"; shift ;;
        --print-route-template) mode="route-template"; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "unknown arg: $1" >&2; usage >&2; exit 2 ;;
    esac
done

print_route_template() {
    cat <<'EOF'
# Pass H2313 — DM2 original-overlay route template.
#
# DM2 PC 1.0 EN first-launch sequence (operator-validated only; not promised
# by this scaffold):
#   1. Interplay splash screen
#   2. Press-any-key intro
#   3. Main menu (PRESS FIRE TO START or SELECT AN OPTION)
#   4. Optional save slot selection
#   5. Dungeon gameplay (viewport 224x136 at y=40..175 on 320x200 screen)
#
# Operator-validated routes MUST replace the example tokens below before
# --run. The scaffold refuses to inject unvalidated routes.
#
# Example template (NOT validated; do not commit as evidence):
#   DM2_ORIGINAL_ROUTE_EVENTS='
#       wait:7000 shot:interplay_splash
#       enter wait:2500 shot:press_any_key
#       enter wait:2500 shot:main_menu
#       enter wait:4000 shot:dungeon_entry
#       kp5 wait:1500 shot:dungeon_forward_1
#       kp5 wait:1500 shot:dungeon_forward_2
#   '
#
# Supported route tokens (mirroring scripts/dosbox_dm1_original_viewport_reference_capture.sh):
#   shot, shot:<label>, wait:<ms>, click:<x>,<y>, rclick:<x>,<y>,
#   press:<x>,<y>, release,
#   enter, return, esc, escape, space, up, down, left, right,
#   one, two, three, four, five, six, f1-f4,
#   kp0-kp9, kpenter, a-z, 0-9
#
# shot labels: lowercase route semantics such as shot:interplay_splash,
# shot:press_any_key, shot:main_menu, shot:dungeon_entry,
# shot:dungeon_forward_1, shot:dungeon_forward_2.
EOF
}

need_archive() {
    if [[ ! -f "${ARCHIVE}" ]]; then
        echo "ERROR: DM2 canonical archive not found: ${ARCHIVE}" >&2
        echo "       Set DM2_ORIGINAL_ARCHIVE to override, or extract the" >&2
        echo "       Dungeon-Master-II-Skullkeep_DOS_EN.zip from the local" >&2
        echo "       firestaff-original-games cache." >&2
        exit 3
    fi
}

stage_archive() {
    local skull_path
    skull_path="$(find "${STAGE_DEFAULT}" -maxdepth 2 -type f -iname 'skull.exe' -print -quit 2>/dev/null || true)"
    if [[ ! -d "${STAGE_DEFAULT}" || -z "${skull_path}" ]]; then
        echo "[pass-H2313] staging ${ARCHIVE} -> ${STAGE_DEFAULT}"
        mkdir -p "${STAGE_DEFAULT}"
        # 7zz is the macOS Homebrew 7-Zip CLI; fall back to unzip if missing.
        if command -v 7zz >/dev/null 2>&1; then
            7zz x -y -o"${STAGE_DEFAULT}" "${ARCHIVE}" >/dev/null
        elif command -v unzip >/dev/null 2>&1; then
            unzip -q -o "${ARCHIVE}" -d "${STAGE_DEFAULT}"
        else
            echo "ERROR: neither 7zz nor unzip is available; cannot stage archive" >&2
            exit 4
        fi
    fi
    # ZIP preservation archives commonly retain the original lower-case DOS
    # filename. DOSBox is case-insensitive, but the host preflight must be
    # too; otherwise the genuine supplied archive is rejected before capture.
    skull_path="$(find "${STAGE_DEFAULT}" -maxdepth 2 -type f -iname 'skull.exe' -print -quit 2>/dev/null || true)"
    if [[ -z "${skull_path}" ]]; then
        echo "ERROR: stage tree missing SKULL.EXE after extraction: ${STAGE_DEFAULT}" >&2
        exit 5
    fi
    # Record a stage lock next to the staged bytes so downstream verifiers can
    # prove the staged bytes came from the canonical archive rather than an
    # arbitrary local copy. The lock lives in the stage tree, not the OUT_DIR.
    if command -v shasum >/dev/null 2>&1; then
        local stage_lock="${STAGE_DEFAULT}/stage.sha256"
        local skull_relative="${skull_path#${STAGE_DEFAULT}/}"
        ( cd "${STAGE_DEFAULT}" && shasum -a 256 "${skull_relative}" skull.cfg data/dungeon.dat data/graphics.dat data/songlist.dat 2>/dev/null ) > "${stage_lock}" || true
    fi
}

need_image_tool() {
    if python3 - <<PY >/dev/null 2>&1
from PIL import Image
PY
    then
        echo pillow
    elif command -v magick >/dev/null 2>&1; then
        echo magick
    elif command -v convert >/dev/null 2>&1; then
        echo convert
    else
        echo "ERROR: ImageMagick (magick/convert) or Python Pillow is required for PNG->PPM viewport crop normalization." >&2
        exit 6
    fi
}

validate_route_shape() {
    if [[ -z "${ROUTE_EVENTS}" ]]; then
        return 0
    fi
    python3 - "${ROUTE_EVENTS}" "${EXPECTED_SHOTS}" <<'PY'
import re
import sys

route = sys.argv[1].split()
expected = int(sys.argv[2])
if expected <= 0:
    raise SystemExit("ERROR: DM2_ORIGINAL_EXPECTED_SHOTS must be positive")

allowed = set("""
shot capture screenshot enter return esc escape space up down left right
one two three four five six zero ctrl-s
""".split())
allowed |= set("abcdefghijklmnopqrstuvwxyz")
allowed |= set("0123456789")
allowed |= {f"kp{i}" for i in range(10)}
allowed |= {f"f{i}" for i in range(1, 5)}
allowed |= {"kpenter"}

shots = 0
labels = []
for token in route:
    low = token.lower()
    if low in {"shot", "capture", "screenshot"}:
        shots += 1
        labels.append("")
        continue
    if low.startswith("shot:"):
        label = low.split(":", 1)[1]
        if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", label):
            raise SystemExit(f"ERROR: invalid shot label: {token}")
        shots += 1
        labels.append(label)
        continue
    if low.startswith("wait:"):
        if not re.fullmatch(r"wait:[0-9]+", low):
            raise SystemExit(f"ERROR: invalid wait token: {token}")
        continue
    if low.startswith("click:") or low.startswith("rclick:") or low.startswith("press:"):
        m2 = re.match(r"^(?:r?click|press):([0-9]{1,3}),([0-9]{1,3})$", low)
        if not m2:
            raise SystemExit(f"ERROR: invalid click token: {token}")
        x = int(m2.group(1)); y = int(m2.group(2))
        if not (0 <= x < 320 and 0 <= y < 200):
            raise SystemExit(f"ERROR: click token outside original 320x200 frame: {token}")
        continue
    if low == "release":
        continue
    if low not in allowed:
        raise SystemExit(f"ERROR: unknown route token: {token}")

if shots != expected:
    raise SystemExit(
        f"ERROR: DM2_ORIGINAL_ROUTE_EVENTS must contain exactly {expected} shot or shot:<label> tokens, found {shots}"
    )
pretty = ", ".join(f"{idx + 1:02d}:{label or '(unlabeled)'}" for idx, label in enumerate(labels))
print(f"[pass-H2313] route shape OK: {len(route)} tokens, {shots} shots")
print(f"[pass-H2313] shot label plan: {pretty}")
PY
}

select_route_injector() {
    local uname_s
    local swift_path
    uname_s="$(uname -s 2>/dev/null || true)"
    swift_path="$(command -v swift 2>/dev/null || true)"
    if [[ "${uname_s}" == "Darwin" && -n "${swift_path}" && -x "${swift_path}" ]]; then
        echo "swift"
        return 0
    fi
    if command -v xdotool >/dev/null 2>&1; then
        echo "xdotool"
        return 0
    fi
    return 1
}

preflight_route() {
    if [[ -z "${ROUTE_EVENTS}" ]]; then
        echo "ERROR: DM2_ORIGINAL_ROUTE_EVENTS is required for --preflight-route" >&2
        return 5
    fi
    write_helpers
    validate_route_shape
    local injector
    if ! injector="$(select_route_injector)"; then
        echo "ERROR: no supported route injector found; install Swift on macOS or xdotool on X11/Linux" >&2
        return 7
    fi
    if [[ "${injector}" == "xdotool" && -z "${DISPLAY:-}" ]]; then
        echo "ERROR: xdotool route injector selected but DISPLAY is not set; run under Xvfb or an X server" >&2
        return 7
    fi
    if [[ "${injector}" == "xdotool" ]] && ! command -v xwininfo >/dev/null 2>&1; then
        echo "ERROR: xdotool route injector requires xwininfo (install the x11-utils package)" >&2
        return 7
    fi
    echo "[pass-H2313] selected route injector: ${injector}"
    echo "[pass-H2313] route preflight OK"
}

write_helpers() {
    mkdir -p "${OUT_DIR}" "${CROP_DIR}" "${SCREENSHOT_DIR}"
    # ── DOSBox config ──────────────────────────────────────────────
    # DM2 PC 1.0 EN uses DOS4GW protected mode; reserve enough base memory
    # and pin cycles so screenshots stay deterministic across runs.
    cat > "${CONF}" <<EOF
[sdl]
fullscreen=false
# Xvfb has no usable OpenGL drawable on some CI/capture hosts.  Permit the
# source runner to select DOSBox-X's software surface output explicitly;
# this affects only the capture tool, never Firestaff runtime rendering.
output=${DOSBOX_OUTPUT}

[dosbox]
# Capture sessions are terminated by this tooling.  This is a [dosbox]
# setting in current DOSBox-X and avoids stale host-side exit dialogs.
quit warning=false
machine=svga_paradise
memsize=63
captures=${OUT_DIR}

[cpu]
core=normal
cputype=386
# DOSBox-X consumes cycles, not the legacy cpu_cycles spelling.  Leaving
# this unset silently selects cycles=auto (maximum speed), which races past
# the title/menu route and invalidates timing captures.
cycles=fixed ${DOSBOX_CYCLES}
cycleup=500
cycledown=500

[render]
aspect=false
integer_scaling=false

[mixer]
nosound=true

[speaker]
pcspeaker=false
tandy=off

[capture]
capture_dir=${OUT_DIR}
default_image_capture_formats=raw

[autoexec]
mount c "${STAGE_DEFAULT}"
c:
${ORIGINAL_PROGRAM}
EOF

    # ── Swift route injector (macOS) ────────────────────────────────
    cat > "${KEY_HELPER}" <<'SWIFT'
import Foundation
import CoreGraphics
import ApplicationServices

if CommandLine.arguments.count != 4 {
    fputs("usage: dm2_original_overlay_route_keys.swift PID ROUTE_EVENTS SKIP_INTRO\n", stderr)
    exit(2)
}

guard let pid = pid_t(CommandLine.arguments[1]) else {
    fputs("invalid pid\n", stderr)
    exit(2)
}
let route = CommandLine.arguments[2].split(separator: " ").map(String.init)
let skipIntro = CommandLine.arguments[3] == "1"
let source = CGEventSource(stateID: .hidSystemState)
var heldMouse: (button: CGMouseButton, upType: CGEventType, point: CGPoint)?

let keycodes: [String: CGKeyCode] = [
    "a": 0, "s": 1, "d": 2, "f": 3, "h": 4, "g": 5, "z": 6, "x": 7, "c": 8, "v": 9,
    "b": 11, "q": 12, "w": 13, "e": 14, "r": 15, "y": 16, "t": 17,
    "one": 18, "1": 18, "two": 19, "2": 19, "three": 20, "3": 20, "four": 21, "4": 21,
    "six": 22, "6": 22, "five": 23, "5": 23, "zero": 29, "0": 29,
    "o": 31, "u": 32, "i": 34, "p": 35, "l": 37, "j": 38, "k": 40,
    "n": 45, "m": 46,
    "enter": 36, "return": 36, "space": 49, "esc": 53, "escape": 53,
    "f1": 122, "f2": 120, "f3": 99, "f4": 118,
    "left": 123, "right": 124, "down": 125, "up": 126,
    "kp1": 83, "kp2": 84, "kp3": 85, "kp4": 86, "kp5": 87, "kp6": 88,
    "kp7": 89, "kp8": 91, "kp9": 92, "kp0": 82, "kpenter": 76
]

func post(_ key: CGKeyCode, _ down: Bool, flags: CGEventFlags = []) {
    guard let event = CGEvent(keyboardEventSource: source, virtualKey: key, keyDown: down) else { return }
    event.flags = flags
    event.postToPid(pid)
}
func tap(_ key: CGKeyCode, _ delayUs: useconds_t = 120_000) {
    post(key, true)
    usleep(20_000)
    post(key, false)
    usleep(delayUs)
}
func ctrlS() {
    post(59, true, flags: .maskControl) // Control
    usleep(20_000)
    post(1, true, flags: .maskControl)  // S
    usleep(20_000)
    post(1, false, flags: .maskControl)
    usleep(20_000)
    post(59, false)
    usleep(120_000)
}
func cmdF5() {
    post(55, true, flags: .maskCommand)
    usleep(20_000)
    post(96, true, flags: .maskCommand)
    usleep(20_000)
    post(96, false, flags: .maskCommand)
    usleep(20_000)
    post(55, false)
    usleep(180_000)
}

func dosboxWindowBounds() -> CGRect? {
    let opts: CGWindowListOption = [.optionOnScreenOnly, .excludeDesktopElements]
    guard let windows = CGWindowListCopyWindowInfo(opts, kCGNullWindowID) as? [[String: Any]] else { return nil }
    for window in windows {
        guard let ownerPid = window[kCGWindowOwnerPID as String] as? pid_t, ownerPid == pid else { continue }
        guard let boundsDict = window[kCGWindowBounds as String] as? [String: Any] else { continue }
        guard
            let x = boundsDict["X"] as? CGFloat,
            let y = boundsDict["Y"] as? CGFloat,
            let w = boundsDict["Width"] as? CGFloat,
            let h = boundsDict["Height"] as? CGFloat,
            w > 0, h > 0
        else { continue }
        return CGRect(x: x, y: y, width: w, height: h)
    }
    return nil
}

func originalFramePoint(x: Int, y: Int) -> CGPoint? {
    guard let bounds = dosboxWindowBounds() else {
        fputs("could not find DOSBox window bounds for click:\(x),\(y)\n", stderr)
        return nil
    }
    let contentAspect = 320.0 / 200.0
    var contentW = Double(bounds.width)
    var contentH = contentW / contentAspect
    if contentH > Double(bounds.height) {
        contentH = Double(bounds.height)
        contentW = contentH * contentAspect
    }
    let left = Double(bounds.minX) + (Double(bounds.width) - contentW) / 2.0
    let top = Double(bounds.minY) + (Double(bounds.height) - contentH) / 2.0
    let px = left + ((Double(x) + 0.5) / 320.0) * contentW
    let py = top + ((Double(y) + 0.5) / 200.0) * contentH
    return CGPoint(x: px, y: py)
}

func clickOriginalFrame(x: Int, y: Int, button: String = "left") {
    guard let point = originalFramePoint(x: x, y: y) else { exit(3) }
    let cgButton: CGMouseButton = (button == "right") ? .right : .left
    let downType: CGEventType = (button == "right") ? .rightMouseDown : .leftMouseDown
    let upType: CGEventType = (button == "right") ? .rightMouseUp : .leftMouseUp
    guard let down = CGEvent(mouseEventSource: source, mouseType: downType, mouseCursorPosition: point, mouseButton: cgButton),
          let up = CGEvent(mouseEventSource: source, mouseType: upType, mouseCursorPosition: point, mouseButton: cgButton) else { return }
    down.postToPid(pid)
    usleep(45_000)
    up.postToPid(pid)
    print("\(button)-click-mapped \(x),\(y)")
    usleep(180_000)
}

func pressOriginalFrame(x: Int, y: Int) {
    guard heldMouse == nil else {
        fputs("mouse press requested while another button is held\n", stderr)
        exit(2)
    }
    guard let point = originalFramePoint(x: x, y: y),
          let down = CGEvent(mouseEventSource: source, mouseType: .leftMouseDown, mouseCursorPosition: point, mouseButton: .left)
    else { exit(3) }
    down.postToPid(pid)
    heldMouse = (.left, .leftMouseUp, point)
    print("mouse-press-mapped \(x),\(y)")
    usleep(45_000)
}

func releaseOriginalFrame() {
    guard let held = heldMouse else {
        fputs("mouse release requested without a held button\n", stderr)
        exit(2)
    }
    guard let up = CGEvent(mouseEventSource: source, mouseType: held.upType, mouseCursorPosition: held.point, mouseButton: held.button) else { exit(3) }
    up.postToPid(pid)
    heldMouse = nil
    print("mouse-release")
    usleep(180_000)
}

// DM2's startup does not expose a numbered selector like DM1's; the Interplay
// splash and press-any-key intro absorb the first 1-3 Enter presses depending
// on whether the operator has bound SKIP_INTRO=1 via DM2_ROUTE_SKIP_INTRO.
if !skipIntro {
    // Best-effort intro advance; harmless if intro is already past.
    tap(36) // Enter
}

for token in route {
    let lowerToken = token.lowercased()
    print("route-token \(token)")
    if lowerToken == "shot" || lowerToken == "capture" || lowerToken == "screenshot" || lowerToken.hasPrefix("shot:") {
        cmdF5()
    } else if lowerToken.hasPrefix("wait:") {
        let msText = String(lowerToken.dropFirst("wait:".count))
        guard let ms = UInt32(msText) else {
            fputs("invalid wait token: \(token)\n", stderr)
            exit(2)
        }
        usleep(ms * 1000)
    } else if lowerToken.hasPrefix("click:") || lowerToken.hasPrefix("rclick:") {
        let isRightClick = lowerToken.hasPrefix("rclick:")
        let prefix = isRightClick ? "rclick:" : "click:"
        let coords = lowerToken.dropFirst(prefix.count).split(separator: ",")
        guard coords.count == 2, let x = Int(coords[0]), let y = Int(coords[1]), x >= 0, x < 320, y >= 0, y < 200 else {
            fputs("invalid click token: \(token)\n", stderr)
            exit(2)
        }
        clickOriginalFrame(x: x, y: y, button: isRightClick ? "right" : "left")
    } else if lowerToken.hasPrefix("press:") {
        let coords = lowerToken.dropFirst("press:".count).split(separator: ",")
        guard coords.count == 2, let x = Int(coords[0]), let y = Int(coords[1]), x >= 0, x < 320, y >= 0, y < 200 else {
            fputs("invalid press token: \(token)\n", stderr)
            exit(2)
        }
        pressOriginalFrame(x: x, y: y)
    } else if lowerToken == "release" {
        releaseOriginalFrame()
    } else if lowerToken == "ctrl-s" {
        ctrlS()
    } else if let key = keycodes[lowerToken] {
        tap(key)
    } else {
        fputs("unknown route token: \(token)\n", stderr)
        exit(2)
    }
}
SWIFT

    # ── xdotool route injector (X11/Linux) ──────────────────────────
    cat > "${KEY_HELPER_XDOTOOL}" <<'SH'
#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 3 ]]; then
    echo "usage: dm2_original_overlay_route_keys_xdotool.sh PID ROUTE_EVENTS SKIP_INTRO" >&2
    exit 2
fi

pid="$1"
route_events="$2"
skip_intro="$3"
capture_backend="${DM2_DOSBOX_CAPTURE_BACKEND:-emulator}"
capture_dir="${DM2_DOSBOX_CAPTURE_OUT_DIR:-.}"
host_capture_index=0

if [[ -z "${DISPLAY:-}" ]]; then
    echo "ERROR: DISPLAY is not set; run DOSBox under an X server, e.g. xvfb-run -a ... --run" >&2
    exit 6
fi

find_dosbox_window() {
    local attempt candidates
    # `xdotool search --sync` can wait forever when DOSBox-X recreates its
    # SDL window during startup.  Keep discovery tied to this exact process
    # and bounded so an absent window is an honest capture failure, never an
    # orphaned emulator session.
    for attempt in $(seq 1 80); do
        candidates="$(xdotool search --pid "$pid" 2>/dev/null || true)"
        if [[ -n "$candidates" ]]; then
            # The PID-owned SDL drawable is nested inside the window-manager
            # frame, which has a different PID. Return the drawable; resolve
            # its parent explicitly below for screen-coordinate input.
            printf '%s\n' "$candidates" | python3 -c '
import subprocess, sys
windows = []
for wid in sys.stdin.read().split():
    try:
        raw = subprocess.check_output(["xdotool", "getwindowgeometry", "--shell", wid], text=True, stderr=subprocess.DEVNULL)
        fields = dict(line.split("=", 1) for line in raw.splitlines() if "=" in line)
        width, height = int(fields["WIDTH"]), int(fields["HEIGHT"])
        x, y = int(fields["X"]), int(fields["Y"])
        windows.append((width * height, wid, width, height, x, y))
    except (subprocess.CalledProcessError, KeyError, ValueError):
        pass
if windows:
    _, wid, width, height, x, y = max(windows)
    print(wid)
    print(f"DOSBox SDL XID={wid} geometry={width}x{height}+{x}+{y}", file=sys.stderr)
' && return 0
        fi
        sleep 0.1
    done
    return 1
}

window=""
capture_window=""
input_window=""
refresh_dosbox_windows() {
    local child parent
    child="$(find_dosbox_window || true)"
    if [[ -z "$child" ]]; then
        echo "ERROR: could not find DOSBox X window for pid $pid" >&2
        return 1
    fi
    parent="$(printf '%s\n' "$(xdotool search --onlyvisible --name 'DOSBox-X' 2>/dev/null || true)" | python3 -c '
import subprocess, sys
child = sys.argv[1]
def geom(wid):
    raw = subprocess.check_output(["xwininfo", "-id", wid], text=True, stderr=subprocess.DEVNULL)
    def value(label):
        return int(next(line.split(":",1)[1].strip().split()[0] for line in raw.splitlines() if line.strip().startswith(label)))
    return {"X":value("Absolute upper-left X"), "Y":value("Absolute upper-left Y"), "WIDTH":value("Width"), "HEIGHT":value("Height")}
c = geom(child)
matches=[]
for wid in sys.stdin.read().split():
    try:
        g=geom(wid)
        if g["X"] <= c["X"] and g["Y"] <= c["Y"] and g["X"]+g["WIDTH"] >= c["X"]+c["WIDTH"] and g["Y"]+g["HEIGHT"] >= c["Y"]+c["HEIGHT"]:
            matches.append((g["WIDTH"]*g["HEIGHT"],wid,g))
    except (subprocess.CalledProcessError, KeyError, ValueError):
        pass
if matches:
    _, wid, g = max(matches)
    print(wid)
' "$child")"
    window="$child"
    capture_window="$child"
    input_window="${parent:-$child}"
}
refresh_dosbox_windows || exit 3
echo "input-window=${input_window} capture-window=${capture_window} input-geometry=$(xdotool getwindowgeometry --shell "$input_window" | tr '\n' ' ')"
# A window-targeted XTEST key does not need focus.  Avoid EWMH activate/focus
# requests entirely: on some remote X servers they consume the first injected
# input or never acknowledge, while `xdotool key --window` reaches DOSBox.

tap_key() {
    local key="$1"
    refresh_dosbox_windows || return 1
    xdotool key --window "$window" "$key"
    sleep 0.12
}

source_to_screen() {
    python3 - "$capture_window" "$1" "$2" <<'PY'
import subprocess, sys
wid, x, y = sys.argv[1], *map(float, sys.argv[2:])
raw = subprocess.check_output(["xwininfo", "-id", wid], text=True)
def value(label):
    return int(next(line.split(":", 1)[1].strip().split()[0]
                    for line in raw.splitlines()
                    if line.strip().startswith(label)))
gx = value("Absolute upper-left X")
gy = value("Absolute upper-left Y")
gw = value("Width")
gh = value("Height")
content_w = float(gw)
content_h = content_w * 200.0 / 320.0
if content_h > gh:
    content_h = float(gh)
    content_w = content_h * 320.0 / 200.0
left = (gw - content_w) / 2.0
top = gh - content_h
px = gx + left + ((x + 0.5) / 320.0) * content_w
py = gy + top + ((y + 0.5) / 200.0) * content_h
print(int(round(px)), int(round(py)))
PY
}

shot() {
    refresh_dosbox_windows || return 1
    if [[ "$capture_backend" == "host" ]]; then
        local raw out
        host_capture_index=$((host_capture_index + 1))
        raw="${capture_dir}/host-window-${host_capture_index}.png"
        out="${capture_dir}/host-${host_capture_index}.png"
        # An X11 server may composite its cursor into an XGetImage window
        # readback.  Move it outside the complete DOSBox window first.  If the
        # window covers the whole root, host capture cannot prove that pointer
        # pixels are absent and must fail instead of creating false evidence.
        # This does not inject a game click.  Do not replace it with a root
        # compositor capture, which has the same pointer contamination risk.
        eval "$(xdotool getwindowgeometry --shell "$input_window")"
        read -r display_width display_height < <(xdotool getdisplaygeometry)
        pointer_x=$((display_width - 1))
        pointer_y=$((display_height - 1))
        if (( pointer_x >= X && pointer_x < X + WIDTH && pointer_y >= Y && pointer_y < Y + HEIGHT )); then
            pointer_x=0
            pointer_y=0
        fi
        if (( pointer_x >= X && pointer_x < X + WIDTH && pointer_y >= Y && pointer_y < Y + HEIGHT )); then
            echo "ERROR: no cursor-safe root position outside DOSBox window for host capture" >&2
            exit 9
        fi
        xdotool mousemove "$pointer_x" "$pointer_y"
        sleep 0.05
        import -silent -window "$capture_window" "$raw"
        [[ -s "$raw" ]] || {
            echo "ERROR: X11 server-image capture produced no frame: $raw" >&2
            exit 9
        }
        python3 - "$raw" "$out" <<'PY'
from pathlib import Path
from PIL import Image
import sys

src, dst = map(Path, sys.argv[1:])
image = Image.open(src).convert("RGB")
width, height = image.size
content_width = width
content_height = round(content_width * 200 / 320)
if content_height > height:
    content_height = height
    content_width = round(content_height * 320 / 200)
left = (width - content_width) // 2
# A DOSBox-X menu (when present) is above the emulated canvas.  Take the
# trailing aspect-fit rectangle so the host UI never enters a source frame.
top = height - content_height
resample = getattr(getattr(Image, "Resampling", Image), "NEAREST")
image.crop((left, top, left + content_width, top + content_height)).resize(
    (320, 200), resample).save(dst)
src.unlink()
PY
        return
    fi
    xdotool key --window "$window" ctrl+F5
    sleep 0.18
}

click_original_frame() {
    local x="$1" y="$2" button="${3:-1}"
    local px py
    refresh_dosbox_windows || return 1
    # DOSBox-X can drop a button transition unless its window has focus.
    # Under a bare Xvfb server windowfocus may wait forever for a window
    # manager acknowledgement.  It is an assist, not a precondition: keep
    # the event injection live if the acknowledgement never arrives.
    timeout 1 xdotool windowfocus "$input_window" >/dev/null 2>&1 || true
    read -r px py < <(source_to_screen "$x" "$y")
    # DOSBox-X's SDL event pump can miss xdotool's one-command synthetic
    # click.  Send a short, explicit press/release pair so the original game
    # observes both button edges, as it would from a physical mouse.
    xdotool mousemove "$px" "$py"
    xdotool mousedown "$button"
    sleep 0.08
    xdotool mouseup "$button"
    local button_name=left
    if [[ "$button" == "3" ]]; then button_name=right; fi
    echo "${button_name}-click-mapped ${x},${y} -> screen=${px},${py} drawable=${capture_window} event-window=${input_window}"
    sleep 0.18
}

# Some original protected-mode menu paths sample the SDL button state on a
# later event-loop pass.  A short XTest click can therefore be observed only
# as a cursor move.  Keep an explicit held-button route for capture work; it
# is deliberately tooling-only and is never part of Firestaff runtime input.
held_button=0

press_original_frame() {
    local x="$1" y="$2" button="${3:-1}"
    local px py
    refresh_dosbox_windows || return 1
    timeout 1 xdotool windowfocus "$input_window" >/dev/null 2>&1 || true
    read -r px py < <(source_to_screen "$x" "$y")
    xdotool mousemove "$px" "$py"
    xdotool mousedown "$button"
    held_button="$button"
    echo "mouse-press-mapped ${x},${y} -> screen=${px},${py} drawable=${capture_window}"
}

release_original_frame() {
    if [[ "$held_button" -ne 0 ]]; then
        xdotool mouseup "$held_button"
        echo "mouse-release button=${held_button}"
        held_button=0
        sleep 0.18
    fi
}

key_for_token() {
    case "$1" in
        enter|return) echo Return ;;
        esc|escape) echo Escape ;;
        space) echo space ;;
        up) echo Up ;;
        down) echo Down ;;
        left) echo Left ;;
        right) echo Right ;;
        one|1) echo 1 ;;
        two|2) echo 2 ;;
        three|3) echo 3 ;;
        four|4) echo 4 ;;
        five|5) echo 5 ;;
        six|6) echo 6 ;;
        zero|0) echo 0 ;;
        f1) echo F1 ;;
        f2) echo F2 ;;
        f3) echo F3 ;;
        f4) echo F4 ;;
        kp0) echo KP_Insert ;;
        kp1) echo KP_End ;;
        kp2) echo KP_Down ;;
        kp3) echo KP_Next ;;
        kp4) echo KP_Left ;;
        kp5) echo KP_Begin ;;
        kp6) echo KP_Right ;;
        kp7) echo KP_Home ;;
        kp8) echo KP_Up ;;
        kp9) echo KP_Prior ;;
        kpenter) echo KP_Enter ;;
        ctrl-s) echo ctrl+s ;;
        [a-z]) echo "$1" ;;
        *) return 1 ;;
    esac
}

if [[ "$skip_intro" != "1" ]]; then
    tap_key Return
fi

for token in $route_events; do
    low="${token,,}"
    echo "route-token $token"
    case "$low" in
        shot|capture|screenshot|shot:*) shot ;;
        wait:*) sleep "$(python3 - "$low" <<'PY'
import sys
t = sys.argv[1]
print(int(t.split(':', 1)[1]) / 1000.0)
PY
)" ;;
        click:*|rclick:*)
            if [[ "$low" == rclick:* ]]; then
                coords="${low#rclick:}"
                click_original_frame "${coords%,*}" "${coords#*,}" 3
            else
                coords="${low#click:}"
                click_original_frame "${coords%,*}" "${coords#*,}" 1
            fi
            ;;
        press:*)
            coords="${low#press:}"
            press_original_frame "${coords%,*}" "${coords#*,}" 1
            ;;
        release)
            release_original_frame
            ;;
        *)
            key="$(key_for_token "$low")" || { echo "unknown route token: $token" >&2; exit 2; }
            tap_key "$key"
            ;;
    esac
done
SH
    chmod +x "${KEY_HELPER_XDOTOOL}"
    echo "[pass-H2313] wrote ${CONF}"
    echo "[pass-H2313] wrote ${KEY_HELPER}"
    echo "[pass-H2313] wrote ${KEY_HELPER_XDOTOOL}"
}

normalize_existing() {
    local image_tool
    image_tool="$(need_image_tool)"
    mkdir -p "${CROP_DIR}" "${SCREENSHOT_DIR}"
    rm -f "${CROP_DIR}"/*.ppm "${CROP_DIR}"/*.png "${SCREENSHOT_DIR}"/*.png \
          "${RAW_MANIFEST}" "${RAW_HEALTH_MANIFEST}" "${CROP_MANIFEST}" \
          "${SHOT_LABEL_MANIFEST}"

    python3 - "${OUT_DIR}" "${RAW_MANIFEST}" "${EXPECTED_SHOTS}" "${SCREENSHOT_DIR}" <<'PY'
from __future__ import annotations
from pathlib import Path
from datetime import datetime, timezone
import hashlib
import struct
import sys

out = Path(sys.argv[1])
manifest = Path(sys.argv[2])
expected = int(sys.argv[3])
shot_dir = Path(sys.argv[4])
if expected <= 0:
    raise SystemExit("ERROR: DM2_ORIGINAL_EXPECTED_SHOTS must be positive")
# DOSBox 0.74 derives the screenshot prefix from the active DOS program
# (`splash_*.png`, `ftl_*.png`, `intro_*.png`); staging builds may use a
# generic prefix.  The run clears root PNGs before launch, so every root PNG
# here is an authentic screenshot from this capture transaction.
paths = sorted(out.glob("*.png"), key=lambda path: path.stat().st_mtime_ns)
if not paths:
    # DOSBox 0.74 / Staging may name screenshots after the active program
    # (skull_NNN.png) instead of imageNNNN.png. Normalize those into stable
    # image000N-raw.png names expected by the downstream DM2 verifier.
    candidates = sorted(
        [p for p in out.glob("*.png") if p.parent == out and not p.name.startswith("image")],
        key=lambda p: (p.stat().st_mtime_ns, p.name),
    )
    if len(candidates) == expected:
        normalized = []
        for idx, src in enumerate(candidates, 1):
            dst = out / f"image{idx:04d}-raw.png"
            dst.write_bytes(src.read_bytes())
            normalized.append(dst)
        paths = normalized
if not paths:
    raise SystemExit(f"ERROR: no DOSBox raw screenshots found under {out}")
if len(paths) != expected:
    raise SystemExit(
        f"ERROR: expected exactly {expected} DOSBox raw screenshots under {out}, found {len(paths)}"
    )
shot_dir.mkdir(parents=True, exist_ok=True)
with manifest.open("w") as f:
    f.write("index\tpath\tmtime_epoch_ns\tmtime_iso\tsha256\tsize_bytes\twidth\theight\n")
    for i, path in enumerate(paths):
        data = path.read_bytes()
        if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
            raise SystemExit(f"ERROR: not a PNG with IHDR: {path}")
        w, h = struct.unpack(">II", data[16:24])
        if (w, h) == (640, 400):
            try:
                from PIL import Image
            except Exception as exc:
                raise SystemExit(
                    f"ERROR: {path} is a 640x400 DOSBox 2x capture; Python Pillow is required to normalize: {exc}"
                )
            im = Image.open(path).convert("RGB")
            resample = getattr(getattr(Image, "Resampling", Image), "NEAREST")
            im.resize((320, 200), resample).save(path)
            data = path.read_bytes()
            if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
                raise SystemExit(f"ERROR: normalized 2x capture is not a PNG with IHDR: {path}")
            w, h = struct.unpack(">II", data[16:24])
        if (w, h) != (320, 200):
            raise SystemExit(f"ERROR: expected raw screenshot 320x200, got {w}x{h} for {path}")
        st = path.stat()
        iso = datetime.fromtimestamp(st.st_mtime_ns / 1_000_000_000, timezone.utc).isoformat(timespec="microseconds").replace("+00:00", "Z")
        f.write(f"{i:02d}\t{path}\t{st.st_mtime_ns}\t{iso}\t{hashlib.sha256(data).hexdigest()}\t{st.st_size}\t{w}\t{h}\n")
        # Mirror to screenshots_320x200 for stable downstream consumption.
        (shot_dir / path.name).write_bytes(data)
PY

    python3 - "${OUT_DIR}" "${RAW_HEALTH_MANIFEST}" "${image_tool}" "${EXPECTED_SHOTS}" <<'PY'
from __future__ import annotations
from pathlib import Path
import hashlib
import json
import subprocess
import sys

out = Path(sys.argv[1])
manifest = Path(sys.argv[2])
image_tool = sys.argv[3]
expected = int(sys.argv[4])
if expected <= 0:
    raise SystemExit("ERROR: DM2_ORIGINAL_EXPECTED_SHOTS must be positive")

def ppm_pixels(data: bytes, path: Path) -> tuple[tuple[int, int], list[tuple[int, int, int]]]:
    tokens: list[bytes] = []
    i = 0
    n = len(data)
    while len(tokens) < 4 and i < n:
        while i < n and data[i] in b" \t\r\n":
            i += 1
        if i < n and data[i] == ord("#"):
            while i < n and data[i] not in b"\r\n":
                i += 1
            continue
        start = i
        while i < n and data[i] not in b" \t\r\n":
            i += 1
        if start < i:
            tokens.append(data[start:i])
    if len(tokens) < 4 or tokens[0] != b"P6" or tokens[3] != b"255":
        raise SystemExit(f"ERROR: ImageMagick did not produce binary PPM for {path}")
    while i < n and data[i] in b" \t\r\n":
        i += 1
    width = int(tokens[1])
    height = int(tokens[2])
    raw = data[i:]
    if len(raw) != width * height * 3:
        raise SystemExit(f"ERROR: PPM pixel payload size mismatch for {path}")
    pixels = [(raw[j], raw[j + 1], raw[j + 2]) for j in range(0, len(raw), 3)]
    return (width, height), pixels

def load_pixels(path: Path) -> tuple[tuple[int, int], list[tuple[int, int, int]]]:
    if image_tool == "pillow":
        from PIL import Image
        im = Image.open(path).convert("RGB")
        return im.size, list(im.getdata())
    data = subprocess.check_output([image_tool, str(path), "ppm:-"])
    return ppm_pixels(data, path)

paths = sorted(out.glob("*.png"), key=lambda path: path.stat().st_mtime_ns)
rows = []
problems = []
seen_sha256: dict[str, str] = {}
for idx, path in enumerate(paths, 1):
    dims, pixels = load_pixels(path)
    total = len(pixels)
    nonblack = sum(1 for rgb in pixels if rgb != (0, 0, 0))
    unique = len(set(pixels))
    data = path.read_bytes()
    row = {
        "index": idx,
        "path": str(path),
        "width": dims[0],
        "height": dims[1],
        "sizeBytes": path.stat().st_size,
        "sha256": hashlib.sha256(data).hexdigest(),
        "nonblackRatio": round(nonblack / total, 6),
        "uniqueColors": unique,
    }
    if dims != (320, 200):
        problems.append(f"{path.name}: rawshot dimensions are {dims[0]}x{dims[1]}, expected 320x200")
    if row["nonblackRatio"] <= 0.005 or unique <= 1:
        problems.append(f"{path.name}: black/blank rawshot candidate nonblack={row['nonblackRatio']} uniqueColors={unique}")
    # A healthy PNG can still be a stale framebuffer.  DM2 routes intentionally
    # request several distinct source states; accepting byte-identical frames
    # would turn a failed input route into misleading capture evidence.  This
    # mirrors the corresponding DM1 original-capture gate and is deliberately
    # scoped to multi-frame attempts: a one-frame diagnostic has no peer to
    # compare against.
    previous = seen_sha256.get(row["sha256"])
    if expected > 1 and previous is not None:
        problems.append(
            f"{path.name}: duplicate raw framebuffer of {previous}; "
            "a multi-frame route cannot establish distinct original states"
        )
    else:
        seen_sha256[row["sha256"]] = path.name
    rows.append(row)
payload = {
    "schema": "dm2_original_raw_frame_health.v1",
    "attemptDir": str(out),
    "expectedCaptureCount": expected,
    "captureCount": len(rows),
    "honesty": "Rawshot health gate only. Passing this gate does not claim route semantics or pixel parity.",
    "captures": rows,
    "problems": problems,
    "pass": len(rows) == expected and not problems,
}
manifest.write_text(json.dumps(payload, indent=2, sort_keys=True) + "\n")
if not payload["pass"]:
    print(f"ERROR: raw screenshot health gate failed; see {manifest}", file=sys.stderr)
    for problem in problems:
        print(f"ERROR: {problem}", file=sys.stderr)
    raise SystemExit(9)
print(f"[pass-H2313] raw screenshot health OK: {manifest}")
PY

    local route_shot_labels=()
    if [[ -n "${ROUTE_EVENTS}" ]]; then
        local route_labels_tmp
        route_labels_tmp="$(mktemp "${OUT_DIR}/dm2-route-shot-labels.XXXXXX")"
        python3 - "${ROUTE_EVENTS}" > "${route_labels_tmp}" <<'PY'
import sys
for token in sys.argv[1].split():
    low = token.lower()
    if low in {"shot", "capture", "screenshot"}:
        print("")
    elif low.startswith("shot:"):
        print(low.split(":", 1)[1])
PY
        while IFS= read -r route_label || [[ -n "$route_label" ]]; do
            route_shot_labels+=("$route_label")
        done < "${route_labels_tmp}"
        rm -f "${route_labels_tmp}"
        if [[ ${#route_shot_labels[@]} -ne ${EXPECTED_SHOTS_COUNT} ]]; then
            echo "ERROR: expected exactly ${EXPECTED_SHOTS_COUNT} route shot labels, found ${#route_shot_labels[@]}" >&2
            exit 8
        fi
    fi
    printf 'index\tfilename\troute_label\troute_token\n' > "${SHOT_LABEL_MANIFEST}"
    local i=0 src route_label route_token label ppm png
    while IFS= read -r src; do
        route_label="${route_shot_labels[$i]:-}"
        if [[ -n "$route_label" ]]; then
            route_token="shot:${route_label}"
            label="$(python3 - "$((i + 1))" "$route_label" <<'PY'
import re
import sys
idx = int(sys.argv[1])
route_label = sys.argv[2]
stem = re.sub(r"[^a-z0-9_-]+", "_", route_label.lower()).strip("_")
if not stem:
    raise SystemExit("ERROR: empty normalized route label")
print(f"{idx:02d}_{stem}_dm2_original_viewport_224x136")
PY
)"
        else
            route_token="shot"
            label="$(printf '%02d_unlabeled_dm2_original_viewport_224x136' "$((i + 1))")"
        fi
        ppm="${CROP_DIR}/${label}.ppm"
        png="${CROP_DIR}/${label}.png"
        if [[ "${image_tool}" == "pillow" ]]; then
            python3 - "$src" "$ppm" "$png" <<'PY'
from pathlib import Path
from PIL import Image
import sys
src, ppm, png = map(Path, sys.argv[1:4])
im = Image.open(src).convert("RGB")
if im.size != (320, 200):
    raise SystemExit(f"ERROR: expected raw screenshot 320x200, got {im.size[0]}x{im.size[1]} for {src}")
# DM2_QUERY_EXPANDED_RECT(7) resolves the retail PC RAW4 aperture to
# x=0..223, y=40..175 (224x136). DM1's y=33 viewport origin is not valid
# for DM2: it includes seven interface rows above gfxsys.bitmapptr.
crop = im.crop((0, 40, 224, 176))
crop.save(ppm)
crop.save(png)
PY
        else
            "${image_tool}" "$src" -crop 224x136+0+40 +repage "$ppm"
            "${image_tool}" "$ppm" "$png" 2>/dev/null || true
        fi
        printf '%02d\t%s\t%s\t%s\n' "$((i + 1))" "${label}.ppm" "$route_label" "$route_token" >> "${SHOT_LABEL_MANIFEST}"
        i=$((i + 1))
    done < <(python3 - "${OUT_DIR}" <<'PY'
from pathlib import Path
import sys

root = Path(sys.argv[1])
for path in sorted(root.glob("*.png"), key=lambda item: item.stat().st_mtime_ns):
    print(path)
PY
)

    python3 - "${CROP_DIR}" "${CROP_MANIFEST}" "${EXPECTED_SHOTS}" <<'PY'
from __future__ import annotations
from pathlib import Path
import hashlib
import sys

def ppm_dims(data: bytes, path: Path) -> tuple[int, int]:
    tokens: list[bytes] = []
    i = 0
    n = len(data)
    while len(tokens) < 4 and i < n:
        while i < n and data[i] in b" \t\r\n":
            i += 1
        if i < n and data[i] == ord('#'):
            while i < n and data[i] not in b"\r\n":
                i += 1
            continue
        start = i
        while i < n and data[i] not in b" \t\r\n":
            i += 1
        if start < i:
            tokens.append(data[start:i])
    if len(tokens) < 4 or tokens[0] != b"P6" or tokens[3] != b"255":
        raise SystemExit(f"ERROR: not a binary PPM with maxval 255: {path}")
    return int(tokens[1]), int(tokens[2])

crop_dir = Path(sys.argv[1])
manifest = Path(sys.argv[2])
expected = int(sys.argv[3])
if expected <= 0:
    raise SystemExit("ERROR: DM2_ORIGINAL_EXPECTED_SHOTS must be positive")
paths = sorted(crop_dir.glob("*.ppm"))
if len(paths) != expected:
    raise SystemExit(
        f"ERROR: expected exactly {expected} normalized viewport PPM crops, found {len(paths)} in {crop_dir}"
    )
with manifest.open("w") as f:
    f.write("kind\tfilename\twidth\theight\tcrop_x\tcrop_y\tbytes\tsha256\n")
    for path in paths:
        data = path.read_bytes()
        width, height = ppm_dims(data, path)
        if (width, height) != (224, 136):
            raise SystemExit(f"ERROR: wrong crop geometry for {path}: {width}x{height}")
        f.write(f"dm2_original_viewport_224x136\t{path.name}\t{width}\t{height}\t0\t40\t{len(data)}\t{hashlib.sha256(data).hexdigest()}\n")
PY
    ls -lh "${RAW_MANIFEST}" "${RAW_HEALTH_MANIFEST}" "${CROP_MANIFEST}" "${SHOT_LABEL_MANIFEST}" "${SCREENSHOT_DIR}"/* "${CROP_DIR}"/* 2>/dev/null | tee "${SIZE_LOG}" || true
    echo "[pass-H2313] normalized DM2 viewport crops: ${CROP_MANIFEST}"
}

write_capture_provenance() {
    local backend="$1"
    python3 - "${CAPTURE_PROVENANCE_MANIFEST}" "$backend" <<'PY'
from datetime import datetime, timezone
import json
from pathlib import Path
import sys

path = Path(sys.argv[1])
backend = sys.argv[2]
if backend == "host":
    capture = {
        "kind": "x11-server-image",
        "tool": "ImageMagick import -window",
        "cursorPolicy": "host cursor excluded by XGetImage server drawable readback",
        "promotionRule": "Use only with the route, source-lock, health and same-state pair gates.",
    }
else:
    capture = {
        "kind": "dosbox-internal-screenshot",
        "tool": "DOSBox Ctrl+F5",
        "cursorPolicy": "host cursor is outside DOSBox's internal framebuffer",
        "promotionRule": "Use only with the route, source-lock, health and same-state pair gates.",
    }
payload = {
    "schema": "dm2_original_capture_backend.v1",
    "backend": backend,
    "capturedAt": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"),
    "capture": capture,
    "honesty": "Backend provenance only; it does not establish route semantics or pixel parity.",
}
path.write_text(json.dumps(payload, indent=2, sort_keys=True) + "\n")
PY
}

case "${mode}" in
    route-template)
        print_route_template
        exit 0
        ;;
    prepare)
        mkdir -p "${OUT_DIR}"
        need_archive
        stage_archive
        write_helpers
        exit 0
        ;;
    dry-run)
        mkdir -p "${OUT_DIR}"
        need_archive
        stage_archive
        write_helpers
        if [[ -z "${ROUTE_EVENTS}" ]]; then
            echo "[blocked] DM2_ORIGINAL_ROUTE_EVENTS is not set. Do not guess the DM2 route; validate before --run."
            echo "          Use --print-route-template for a labelled skeleton."
        else
            echo "[pass-H2313] route events: ${ROUTE_EVENTS}"
            validate_route_shape
        fi
        echo "[pass-H2313] normalize command after raw screenshots exist: scripts/dosbox_dm2_original_overlay_capture.sh --normalize-only"
        exit 0
        ;;
    preflight-route)
        preflight_route
        exit $?
        ;;
    normalize-only)
        normalize_existing
        exit 0
        ;;
    run)
        mkdir -p "${OUT_DIR}"
        need_archive
        stage_archive
        if [[ -z "${ROUTE_EVENTS}" ]]; then
            echo "ERROR: DM2_ORIGINAL_ROUTE_EVENTS is required for --run; refusing to guess the DM2 route." >&2
            echo "        Use --print-route-template for a labelled skeleton and validate against the SKULLWIN source." >&2
            exit 5
        fi
        validate_route_shape
        if [[ ! -x "${DOSBOX}" ]]; then
            echo "ERROR: DOSBox binary not executable: ${DOSBOX}" >&2
            exit 7
        fi
        write_helpers
        case "${DM2_DOSBOX_CAPTURE_BACKEND:-emulator}" in
            emulator) ;;
            host)
                if ! command -v import >/dev/null 2>&1; then
                    echo "ERROR: DM2_DOSBOX_CAPTURE_BACKEND=host requires ImageMagick import for cursor-free X11 capture" >&2
                    exit 7
                fi
                export DM2_DOSBOX_CAPTURE_OUT_DIR="${OUT_DIR}"
                ;;
            *)
                echo "ERROR: unsupported DM2_DOSBOX_CAPTURE_BACKEND=${DM2_DOSBOX_CAPTURE_BACKEND}" >&2
                exit 7
                ;;
        esac
        injector="$(select_route_injector || true)"
        if [[ "${injector}" == "swift" ]]; then
            route_injector=(swift "${KEY_HELPER}")
        elif [[ "${injector}" == "xdotool" ]]; then
            if [[ -z "${DISPLAY:-}" ]]; then
                echo "ERROR: xdotool route injector selected but DISPLAY is not set; run under Xvfb" >&2
                exit 6
            fi
            if ! command -v xwininfo >/dev/null 2>&1; then
                echo "ERROR: xdotool route injector requires xwininfo (install the x11-utils package)" >&2
                exit 7
            fi
            route_injector=("${KEY_HELPER_XDOTOOL}")
        else
            echo "ERROR: no supported route injector found; install Swift on macOS or xdotool on X11/Linux" >&2
            exit 6
        fi
        rm -f "${LOG}" "${PID_FILE}" "${KEY_LOG}" "${RAW_MANIFEST}" "${RAW_HEALTH_MANIFEST}" \
              "${CROP_MANIFEST}" "${SIZE_LOG}" "${CAPTURE_PROVENANCE_MANIFEST}"
        rm -f "${OUT_DIR}"/*.png "${CROP_DIR}"/*.ppm "${CROP_DIR}"/*.png
        write_capture_provenance "${DM2_DOSBOX_CAPTURE_BACKEND:-emulator}"
        # -exit handles guest termination; the explicit [dosbox] override
        # disables the host confirmation dialog on manual harness shutdown.
        "${DOSBOX}" -exit -set "dosbox quit warning=false" -conf "${CONF}" >"${LOG}" 2>&1 &
        pid=$!
        echo "${pid}" > "${PID_FILE}"
        cleanup() {
            osascript -e 'tell application "DOSBox Staging" to quit' >/dev/null 2>&1 || true
            kill "${pid}" >/dev/null 2>&1 || true
        }
        trap cleanup EXIT
        sleep "$(python3 - <<PY
print(${WAIT_BEFORE_INPUT_MS}/1000)
PY
)"
        "${route_injector[@]}" "${pid}" "${ROUTE_EVENTS}" "${SKIP_INTRO_SELECTOR}" >"${KEY_LOG}" 2>&1
        python3 - "${OUT_DIR}" "${NEW_FILE_TIMEOUT_MS}" "${EXPECTED_SHOTS_COUNT}" <<'PY'
from pathlib import Path
import sys
import time
out = Path(sys.argv[1])
timeout = int(sys.argv[2]) / 1000.0
expected = int(sys.argv[3])
start = time.monotonic()
while time.monotonic() - start < timeout:
    if len(list(out.glob("*.png"))) >= expected:
        break
    time.sleep(0.025)
PY
        capture_count="$(find "${OUT_DIR}" -maxdepth 1 -type f -name '*.png' | wc -l | tr -d ' ')"
        if [[ "${capture_count}" -lt "${EXPECTED_SHOTS_COUNT}" ]]; then
            echo "ERROR: DOSBox input route completed but produced ${capture_count}/${EXPECTED_SHOTS_COUNT} raw screenshots." >&2
            echo "       No capture evidence was promoted. Check the host DOSBox capture hotkey/output support before retrying." >&2
            exit 8
        fi
        normalize_existing
        ;;
esac
