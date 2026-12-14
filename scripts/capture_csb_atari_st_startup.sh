#!/usr/bin/env bash
# Capture original CSB Atari ST startup frames with Hatari.
#
# This is development-time reference tooling only.  Firestaff never invokes
# Hatari or requires a TOS ROM at runtime.  The caller supplies both the TOS
# ROM and a hash-verified CSB STX image; neither is copied into this repository.

set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mode="prepare"

usage() {
    cat <<'EOF'
Usage: capture_csb_atari_st_startup.sh [--prepare|--run]

Required for --run:
  CSB_ATARI_TOS=/path/to/tos162se.img
  CSB_ATARI_STX=/path/to/Chaos-Strikes-Back.stx

Optional:
  CSB_ATARI_CAPTURE_OUT=/path/to/output       (default: .codex-scratch)
  CSB_ATARI_DISK_B=/path/to/save-disk.st      optional read-only B: floppy image
  CSB_ATARI_CAPTURE_SECONDS='18 36'           seconds after boot to capture
  CSB_ATARI_POINTER_CLICKS='70:260,50@1500'   timed emulator-relative clicks,
                                               optionally held in ms
  CSB_ATARI_KEYSTROKES='70:Return@1500'        timed key presses, optionally held in ms (exclusive with clicks)
  CSB_ATARI_XVFB_DISPLAY=103                  dedicated X display number
  CSB_ATARI_DISPLAY=:0                        caller-owned existing X display; no Xvfb
  CSB_ATARI_SOUND_HZ=44100                    original-session audio frequency
  CSB_ATARI_SOUND_BUFFER_MS=100               host audio buffer (10-100 ms)
  CSB_ATARI_SOUND_SYNC=on|off                  Hatari emulation/audio synchronisation (default: on)
  CSB_ATARI_CAPTURE_AUDIO=0|1                 record original WAV with Hatari (default: 0)
  CSB_ATARI_SDL_AUDIO_DRIVER=name              host SDL backend for audio capture
                                               (default: dummy when recording; unset otherwise)
  HATARI=/path/to/hatari                       (default: hatari)

The script runs a write-protected STE session on a dedicated Xvfb display by
default. Set CSB_ATARI_DISPLAY to use a caller-owned display instead; that
display is neither created nor terminated by this script. It writes only
capture images and a SHA-256 receipt to the chosen output folder, then
terminates only the Hatari/Xvfb processes it started. Frames are written
by Hatari's own screenshot facility, rather than by a host desktop grab, so
they exclude emulator chrome and status overlays. A produced image is an
original emulator capture, not a Firestaff pixel-parity claim.
EOF
}

case "${1:---prepare}" in
    --prepare) mode="prepare" ;;
    --run) mode="run" ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
esac

tos="${CSB_ATARI_TOS:-}"
stx="${CSB_ATARI_STX:-}"
disk_b="${CSB_ATARI_DISK_B:-}"
out="${CSB_ATARI_CAPTURE_OUT:-$repo/.codex-scratch/csb-atari-startup-capture}"
hatari="${HATARI:-hatari}"
capture_seconds="${CSB_ATARI_CAPTURE_SECONDS:-18 36}"
pointer_clicks="${CSB_ATARI_POINTER_CLICKS:-}"
keystrokes="${CSB_ATARI_KEYSTROKES:-}"
sound_hz="${CSB_ATARI_SOUND_HZ:-44100}"
sound_buffer_ms="${CSB_ATARI_SOUND_BUFFER_MS:-100}"
sound_sync="${CSB_ATARI_SOUND_SYNC:-on}"
capture_audio="${CSB_ATARI_CAPTURE_AUDIO:-0}"
sdl_audio_driver="${CSB_ATARI_SDL_AUDIO_DRIVER:-}"
caller_display="${CSB_ATARI_DISPLAY:-}"

if [[ "$mode" == "prepare" ]]; then
    usage
    exit 0
fi

for required in "$tos" "$stx"; do
    if [[ -z "$required" || ! -f "$required" ]]; then
        echo "ERROR: CSB_ATARI_TOS and CSB_ATARI_STX must name readable caller-supplied files" >&2
        exit 3
    fi
done
if [[ -n "$disk_b" && ! -f "$disk_b" ]]; then
    echo "ERROR: CSB_ATARI_DISK_B must name a readable disk image" >&2
    exit 3
fi
required_tools=("$hatari" xdotool sha256sum)
if [[ -z "$caller_display" ]]; then
    required_tools+=(Xvfb)
fi
for required in "${required_tools[@]}"; do
    command -v "$required" >/dev/null 2>&1 || {
        echo "ERROR: required capture tool is unavailable: $required" >&2
        exit 4
    }
done

# Hatari 2.5+ accepts an explicit screenshot format while 2.4 uses PNG for
# the documented screenshot shortcut but rejects that option entirely.  Keep
# the capture tool usable with both releases; the post-capture filename gate
# below still admits PNG frames only.
screenshot_format_args=()
if "$hatari" --help 2>&1 | grep -q -- '--screenshot-format'; then
    screenshot_format_args=(--screenshot-format png)
fi
floppy_args=(--disk-a "$stx")
if [[ -n "$disk_b" ]]; then
    floppy_args+=(--disk-b "$disk_b")
fi
if [[ ! "$capture_seconds" =~ ^[0-9]+(\ [0-9]+)*$ ]]; then
    echo "ERROR: CSB_ATARI_CAPTURE_SECONDS must be space-separated non-negative seconds" >&2
    exit 5
fi
if [[ ! "$sound_hz" =~ ^[0-9]+$ ]] || (( sound_hz < 6000 || sound_hz > 50066 )); then
    echo "ERROR: CSB_ATARI_SOUND_HZ must be a Hatari sound frequency from 6000 to 50066" >&2
    exit 5
fi
if [[ ! "$sound_buffer_ms" =~ ^[0-9]+$ ]] || (( sound_buffer_ms < 10 || sound_buffer_ms > 100 )); then
    echo "ERROR: CSB_ATARI_SOUND_BUFFER_MS must be a Hatari host buffer from 10 to 100 ms" >&2
    exit 5
fi
if [[ "$sound_sync" != "on" && "$sound_sync" != "off" ]]; then
    echo "ERROR: CSB_ATARI_SOUND_SYNC must be on or off" >&2
    exit 5
fi
if [[ "$capture_audio" != "0" && "$capture_audio" != "1" ]]; then
    echo "ERROR: CSB_ATARI_CAPTURE_AUDIO must be 0 or 1" >&2
    exit 5
fi
# Hatari records the emulated stream itself before handing it to SDL.  A
# headless capture host normally has no physical ALSA device, so make the
# portable dummy sink explicit for a recording session.  This never affects
# Firestaff, game media, or ordinary non-recording emulator sessions.  A
# caller can still select a real host backend for troubleshooting.
if [[ "$capture_audio" == "1" && -z "$sdl_audio_driver" ]]; then
    sdl_audio_driver="dummy"
fi
if [[ -n "$pointer_clicks" ]] && ! [[ "$pointer_clicks" =~ ^[0-9]+:[0-9]+,[0-9]+(@[0-9]+)?(\ [0-9]+:[0-9]+,[0-9]+(@[0-9]+)?)*$ ]]; then
    echo "ERROR: CSB_ATARI_POINTER_CLICKS must use seconds:x,y or seconds:x,y@milliseconds entries separated by spaces" >&2
    exit 5
fi
if [[ -n "$keystrokes" ]] && ! [[ "$keystrokes" =~ ^[0-9]+:[A-Za-z0-9_+]+(@[0-9]+)?(\ [0-9]+:[A-Za-z0-9_+]+(@[0-9]+)?)*$ ]]; then
    echo "ERROR: CSB_ATARI_KEYSTROKES must use seconds:key or seconds:key@milliseconds entries separated by spaces" >&2
    exit 5
fi
if [[ -n "$pointer_clicks" && -n "$keystrokes" ]]; then
    echo "ERROR: use either CSB_ATARI_POINTER_CLICKS or CSB_ATARI_KEYSTROKES per capture run" >&2
    exit 5
fi

mkdir -p "$out"
out="$(cd "$out" && pwd)"
xvfb_pid=""
if [[ -n "$caller_display" ]]; then
    if [[ ! "$caller_display" =~ ^:[0-9]+(\.[0-9]+)?$ ]]; then
        echo "ERROR: CSB_ATARI_DISPLAY must be an X display such as :0" >&2
        exit 5
    fi
    display="$caller_display"
else
    display_num="${CSB_ATARI_XVFB_DISPLAY:-103}"
    if [[ ! "$display_num" =~ ^[0-9]+$ ]]; then
        echo "ERROR: CSB_ATARI_XVFB_DISPLAY must be a numeric display number" >&2
        exit 5
    fi
    display=":$display_num"
    Xvfb "$display" -screen 0 1024x768x24 >"$out/xvfb.log" 2>&1 &
    xvfb_pid=$!
fi
hatari_pid=""
window=""
audio_capture_active=0
control_fifo="$out/hatari-control.fifo"

stop_owned_process() {
    local pid="$1"
    [[ -n "$pid" ]] || return 0
    kill "$pid" 2>/dev/null || true
    for _ in 1 2 3 4 5; do
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.1
    done
    if kill -0 "$pid" 2>/dev/null; then
        kill -9 "$pid" 2>/dev/null || true
    fi
    wait "$pid" 2>/dev/null || true
}

cleanup() {
    # Hatari writes the WAV header length when recording is toggled off.  Do
    # that before process termination whenever a native capture is active.
    if [[ "$audio_capture_active" == "1" && -n "$window" ]]; then
        DISPLAY="$display" xdotool key --window "$window" ISO_Level3_Shift+y \
            >/dev/null 2>&1 || true
        audio_capture_active=0
    fi
    stop_owned_process "$hatari_pid"
    if [[ -n "$xvfb_pid" ]]; then kill "$xvfb_pid" 2>/dev/null || true; fi
    # Some Xvfb versions keep serving an open SDL connection briefly after
    # Hatari exits.  Bound the teardown so a reference capture never leaves
    # a display server behind on the build host.
    for _ in 1 2 3 4 5; do
        [[ -n "$xvfb_pid" ]] || break
        kill -0 "$xvfb_pid" 2>/dev/null || break
        sleep 0.1
    done
    if [[ -n "$xvfb_pid" ]] && kill -0 "$xvfb_pid" 2>/dev/null; then
        kill -9 "$xvfb_pid" 2>/dev/null || true
    fi
    if [[ -n "$xvfb_pid" ]]; then wait "$xvfb_pid" 2>/dev/null || true; fi
}
trap cleanup EXIT INT TERM

# This helper owns an Xvfb display by default. SDL may otherwise prefer the
# caller's inherited Wayland socket, leaving Hatari's window outside the
# private display where xdotool and the native capture controller look for it.
hatari_environment=(env DISPLAY="$display" SDL_VIDEODRIVER=x11)
if [[ -n "$sdl_audio_driver" ]]; then
    hatari_environment+=(SDL_AUDIODRIVER="$sdl_audio_driver")
fi
( cd "$out" && exec "${hatari_environment[@]}" "$hatari" \
    --confirm-quit no --machine ste --tos "$tos" \
    "${floppy_args[@]}" --protect-floppy on --sound "$sound_hz" --sound-buffer-size "$sound_buffer_ms" --sound-sync "$sound_sync" --fastfdc off \
    --statusbar false --drive-led false --borders false --crop true \
    --screenshot-dir "$out" --cmd-fifo "$control_fifo" "${screenshot_format_args[@]}" ) \
    >"$out/hatari.log" 2>&1 &
hatari_pid=$!

find_hatari_window() {
    local attempt window
    for attempt in $(seq 1 50); do
        window="$(DISPLAY="$display" xdotool search --name '^Hatari' 2>/dev/null | head -n 1 || true)"
        if [[ -n "$window" ]]; then
            printf '%s\n' "$window"
            return 0
        fi
        sleep 0.1
    done
    return 1
}

window="$(find_hatari_window || true)"
if [[ -z "$window" ]]; then
    echo "ERROR: could not find the Hatari window for native screenshots" >&2
    exit 6
fi

request_native_screenshot() {
    local attempt
    # The command FIFO is Hatari's supported host-control channel. It avoids
    # relying on an XTest-modifier mapping (which varies between desktop
    # sessions) while still asking Hatari itself to write the framebuffer.
    for attempt in $(seq 1 50); do
        if [[ -p "$control_fifo" ]] && \
            timeout 2 bash -c 'printf "%s\\n" "hatari-shortcut screenshot" > "$1"' _ "$control_fifo"; then
            return 0
        fi
        sleep 0.1
    done
    echo "ERROR: Hatari command FIFO did not accept a native screenshot request" >&2
    return 1
}

if [[ "$capture_audio" == "1" ]]; then
    # Hatari's documented AltGr+Y recorder writes ./hatari.wav.  The process
    # runs in the caller-selected capture folder, so this can neither escape
    # to a user configuration directory nor become a Firestaff runtime asset.
    if [[ -e "$out/hatari.wav" || -e "$out/startup-audio.wav" ]]; then
        echo "ERROR: audio capture output already exists; use a fresh capture directory" >&2
        exit 5
    fi
    DISPLAY="$display" xdotool key --window "$window" ISO_Level3_Shift+y
    audio_capture_active=1
fi

previous=0
index=0
click_index=0
key_index=0
click_entries=()
key_entries=()
if [[ -n "$pointer_clicks" ]]; then
    read -r -a click_entries <<<"$pointer_clicks"
fi
if [[ -n "$keystrokes" ]]; then
    read -r -a key_entries <<<"$keystrokes"
fi

run_clicks_through() {
    local target="$1" entry timestamp point x y px py geom gx gy gw gh held_ms hold_seconds
    while [[ "$click_index" -lt "${#click_entries[@]}" ]]; do
        entry="${click_entries[$click_index]}"
        timestamp="${entry%%:*}"
        point="${entry#*:}"
        held_ms=0
        if [[ "$point" == *@* ]]; then
            held_ms="${point##*@}"
            point="${point%@*}"
        fi
        if (( timestamp > target )); then
            break
        fi
        if (( timestamp < previous )); then
            echo "ERROR: pointer-click timestamps must be nondecreasing and cannot precede an emitted capture" >&2
            exit 5
        fi
        sleep "$((timestamp - previous))"
        x="${point%,*}"
        y="${point#*,}"
        # Hatari can recreate its SDL window when the original switches from
        # the 50 Hz title animation to the gameplay/menu resolution.  Refresh
        # the XID at the input boundary instead of addressing a stale window.
        window="$(find_hatari_window || true)"
        if [[ -z "$window" ]]; then
            echo "ERROR: could not find the Hatari window for click ${x:-?},${y:-?}" >&2
            exit 6
        fi
        # The caller supplies original 320x200 framebuffer coordinates.  A
        # Hatari window is commonly larger (and can be letterboxed), so using
        # these values as raw X11 window pixels sends a supposedly centred
        # click into the upper-left quadrant.  Map through the centred 4:3
        # content rectangle before injecting input.
        geom="$(DISPLAY="$display" xdotool getwindowgeometry --shell "$window")" || {
            echo "ERROR: could not read Hatari window geometry for click ${x},${y}" >&2
            exit 6
        }
        eval "$geom"
        gx="$X"; gy="$Y"; gw="$WIDTH"; gh="$HEIGHT"
        read -r px py < <(python3 - "$gw" "$gh" "$x" "$y" <<'PY'
import sys
width, height, x, y = map(float, sys.argv[1:])
content_width = width
content_height = content_width * 200.0 / 320.0
if content_height > height:
    content_height = height
    content_width = content_height * 320.0 / 200.0
left = (width - content_width) / 2.0
top = (height - content_height) / 2.0
print(int(round(left + ((x + 0.5) / 320.0) * content_width)),
      int(round(top + ((y + 0.5) / 200.0) * content_height)))
PY
)
        # Hatari's SDL input path can ignore synthetic --window events after
        # its title page takes focus.  Focus the exact emulator window and
        # emit root-device input at its absolute position instead; this is
        # still confined to the selected capture display and targets only the
        # Hatari window.
        DISPLAY="$display" xdotool windowfocus --sync "$window"
        DISPLAY="$display" xdotool mousemove "$((gx + px))" "$((gy + py))"
        if (( held_ms > 0 )); then
            hold_seconds="$(awk -v milliseconds="$held_ms" 'BEGIN { printf "%.3f", milliseconds / 1000 }')"
            DISPLAY="$display" xdotool mousedown 1
            sleep "$hold_seconds"
            DISPLAY="$display" xdotool mouseup 1
        else
            DISPLAY="$display" xdotool click 1
        fi
        previous="$timestamp"
        click_index=$((click_index + 1))
    done
}

run_keys_through() {
    local target="$1" entry timestamp key held_ms hold_seconds
    while [[ "$key_index" -lt "${#key_entries[@]}" ]]; do
        entry="${key_entries[$key_index]}"
        timestamp="${entry%%:*}"
        key="${entry#*:}"
        held_ms=0
        if [[ "$key" == *@* ]]; then
            held_ms="${key##*@}"
            key="${key%@*}"
        fi
        if (( timestamp > target )); then
            break
        fi
        if (( timestamp < previous )); then
            echo "ERROR: key timestamps must be nondecreasing and cannot precede an emitted capture" >&2
            exit 5
        fi
        sleep "$((timestamp - previous))"
        window="$(find_hatari_window || true)"
        if [[ -z "$window" ]]; then
            echo "ERROR: could not find the Hatari window for key ${key}" >&2
            exit 6
        fi
        DISPLAY="$display" xdotool windowfocus --sync "$window"
        if (( held_ms > 0 )); then
            hold_seconds="$(awk -v milliseconds="$held_ms" 'BEGIN { printf "%.3f", milliseconds / 1000 }')"
            DISPLAY="$display" xdotool keydown "$key"
            sleep "$hold_seconds"
            DISPLAY="$display" xdotool keyup "$key"
        else
            DISPLAY="$display" xdotool key "$key"
        fi
        previous="$timestamp"
        key_index=$((key_index + 1))
    done
}

for second in $capture_seconds; do
    if [[ "${#key_entries[@]}" -gt 0 ]]; then
        run_keys_through "$second"
    else
        run_clicks_through "$second"
    fi
    sleep "$((second - previous))"
    index=$((index + 1))
    before_count="$(find "$out" -maxdepth 1 -type f -name 'grab*.png' | wc -l | tr -d ' ')"
    # This asks Hatari's own control channel for the screenshot; no host
    # desktop grab or emulated keyboard event is used.
    request_native_screenshot
    for attempt in $(seq 1 50); do
        latest="$(find "$out" -maxdepth 1 -type f -name 'grab*.png' -printf '%T@ %p\n' | sort -n | tail -n 1 | cut -d' ' -f2-)"
        after_count="$(find "$out" -maxdepth 1 -type f -name 'grab*.png' | wc -l | tr -d ' ')"
        if [[ "$after_count" -gt "$before_count" && -n "$latest" ]]; then
            mv "$latest" "$out/startup-${index}-${second}s.png"
            break
        fi
        sleep 0.1
    done
    if [[ ! -f "$out/startup-${index}-${second}s.png" ]]; then
        echo "ERROR: Hatari did not produce screenshot $index at ${second}s" >&2
        exit 7
    fi
    previous=$second
done

action_count="${#click_entries[@]}"
if [[ "${#key_entries[@]}" -gt 0 ]]; then action_count="${#key_entries[@]}"; fi
action_index="$click_index"
if [[ "${#key_entries[@]}" -gt 0 ]]; then action_index="$key_index"; fi
if [[ "$action_index" -ne "$action_count" ]]; then
    echo "ERROR: input-action timestamp exceeds the capture timeline" >&2
    exit 5
fi

if [[ "$audio_capture_active" == "1" ]]; then
    DISPLAY="$display" xdotool key --window "$window" ISO_Level3_Shift+y
    audio_capture_active=0
    # Hatari acknowledges AltGr+Y before its recorder has necessarily
    # flushed the final data chunk and RIFF length.  Parsing immediately can
    # therefore reject a real recording as an invalid WAV.  Wait for two
    # consecutive identical non-zero sizes before validating or renaming it.
    wav_last_size=-1
    wav_stable_count=0
    for _ in $(seq 1 30); do
        if [[ -s "$out/hatari.wav" ]]; then
            wav_size="$(wc -c < "$out/hatari.wav" | tr -d ' ')"
            if [[ "$wav_size" == "$wav_last_size" ]]; then
                wav_stable_count=$((wav_stable_count + 1))
                if [[ "$wav_stable_count" -ge 2 ]]; then
                    break
                fi
            else
                wav_last_size="$wav_size"
                wav_stable_count=0
            fi
        fi
        sleep 0.1
    done
    if [[ ! -s "$out/hatari.wav" ]]; then
        echo "ERROR: Hatari did not produce the requested WAV capture" >&2
        exit 7
    fi
    mv "$out/hatari.wav" "$out/startup-audio.wav"
fi

audio_emulation_warning_count="$(grep -c 'sound samples were not correctly emulated' "$out/hatari.log" || true)"
# A clean emulation-warning count does not prove that Hatari ever opened an
# audio device.  In headless sessions SDL/ALSA can reject the host device
# before emulation starts; treating that as audio parity would turn a missing
# signal into a false positive.
audio_backend_unavailable=0
if grep -Eq "Can't use audio:|Couldn't open audio device|Failed to open audio" "$out/hatari.log"; then
    audio_backend_unavailable=1
fi

# A syntactically valid WAV header is not enough: an unavailable or miswired
# host sink can otherwise leave a silent recording that looks like source
# evidence.  Inspect the recorded PCM directly and retain the result in the
# receipt, without materialising any game data.
audio_signal_valid="not-evaluated"
audio_signal_reason="capture-not-requested"
if [[ "$capture_audio" == "1" && -f "$out/startup-audio.wav" ]]; then
    read -r audio_signal_valid audio_signal_reason < <(python3 - "$out/startup-audio.wav" <<'PY'
import struct
import sys
import wave

path = sys.argv[1]
try:
    with wave.open(path, "rb") as wav:
        channels = wav.getnchannels()
        width = wav.getsampwidth()
        rate = wav.getframerate()
        frames = wav.getnframes()
        payload = wav.readframes(frames)
except (OSError, wave.Error):
    print("no invalid-wav")
    raise SystemExit

if channels != 2 or width != 2 or rate <= 0 or frames <= 0:
    print("no invalid-pcm-geometry")
    raise SystemExit
samples = struct.unpack("<%dh" % (len(payload) // 2), payload)
peak = max((abs(sample) for sample in samples), default=0)
print("yes non-silent" if peak else "no silent-pcm")
PY
)
fi

{
    printf 'schema=firestaff.csb.atari.startup.capture.v1\n'
    printf 'scope=original Hatari startup capture; no Firestaff parity claim\n'
    printf 'audio_requested_hz=%s\n' "$sound_hz"
    printf 'audio_sync=%s\n' "$sound_sync"
    printf 'audio_host_buffer_ms=%s\n' "$sound_buffer_ms"
    printf 'audio_host_backend=%s\n' "${sdl_audio_driver:-system-default}"
    if [[ -f "$out/startup-audio.wav" ]]; then
        printf 'audio_capture=hatari-wav\n'
        printf 'audio_sha256=%s\n' "$(sha256sum "$out/startup-audio.wav" | awk '{print $1}')"
        printf 'audio_bytes=%s\n' "$(wc -c < "$out/startup-audio.wav" | tr -d ' ')"
    else
        printf 'audio_capture=not-recorded\n'
    fi
    printf 'audio_emulation_warning_count=%s\n' "$audio_emulation_warning_count"
    printf 'audio_signal_valid=%s\n' "$audio_signal_valid"
    printf 'audio_signal_reason=%s\n' "$audio_signal_reason"
    printf 'audio_backend_available=%s\n' "$([[ "$audio_backend_unavailable" == "0" ]] && printf yes || printf no)"
    if [[ "$capture_audio" != "1" ]]; then
        printf 'audio_parity_valid=not-evaluated\n'
        printf 'audio_parity_reason=capture-not-requested\n'
    elif [[ "$audio_backend_unavailable" != "0" ]]; then
        printf 'audio_parity_valid=no\n'
        printf 'audio_parity_reason=audio-backend-unavailable\n'
    elif [[ "$audio_emulation_warning_count" != "0" ]]; then
        printf 'audio_parity_valid=no\n'
        printf 'audio_parity_reason=dropped-emulated-samples\n'
    elif [[ "$audio_signal_valid" != "yes" ]]; then
        printf 'audio_parity_valid=no\n'
        printf 'audio_parity_reason=%s\n' "$audio_signal_reason"
    else
        printf 'audio_parity_valid=yes\n'
    fi
    printf 'tos_sha256=%s\n' "$(sha256sum "$tos" | awk '{print $1}')"
    printf 'stx_sha256=%s\n' "$(sha256sum "$stx" | awk '{print $1}')"
    if [[ -n "$disk_b" ]]; then
        printf 'disk_b_sha256=%s\n' "$(sha256sum "$disk_b" | awk '{print $1}')"
    fi
    for image in "$out"/startup-*.png; do
        printf 'frame_sha256=%s\n' "$(sha256sum "$image" | awk '{print $1}')"
    done
} >"$out/receipt.txt"

if [[ "$capture_audio" == "1" ]]; then
    if [[ "$audio_backend_unavailable" != "0" ]]; then
        echo "ERROR: Hatari could not open an audio backend; reject this WAV as non-parity evidence" >&2
        exit 7
    fi
    if [[ "$audio_emulation_warning_count" != "0" ]]; then
        echo "ERROR: Hatari reported dropped sound samples; reject this WAV as non-parity evidence" >&2
        exit 7
    fi
    if [[ "$audio_signal_valid" != "yes" ]]; then
        echo "ERROR: Hatari WAV has no valid audible PCM signal; reject it as non-parity evidence" >&2
        exit 7
    fi
fi

echo "PASS: wrote $(find "$out" -maxdepth 1 -name 'startup-*.png' -type f | wc -l | tr -d ' ') original CSB Atari startup frame(s)"
