"""Guard both SDL routes for native Start/Back with the mouse selected.

The executable pad mapping and mouse nibble behavior are covered by
theron_v1_host_physical_pad and theron_v1_scene_physical_pad.
"""
from pathlib import Path

source = (Path(__file__).resolve().parents[1] / "src/engine/main_loop_m11.c").read_text()
sample = source.split("bool M11_TheronSamplePhysicalPad(", 1)[1].split(
    "bool M11_TheronSetNativeMouse(", 1)[0]
event = source.split("static bool m11_theron_native_gamepad_edge(", 1)[1].split(
    "/* Observe held host controls.", 1)[0]

system_sample = sample.split("/* Publish Run/Select", 1)[1].split(
    "static const SDL_GamepadAxis", 1)[0]
assert "if (view->theronNativeFrontend) {" in system_sample
assert "theron_v1_host_native_system_pad(" in system_sample
assert "!port->mouse_clock" not in system_sample
system_event = event.split("bool mapped=false;", 1)[1].split(
    "return mapped &&", 1)[0]
assert "if (button==SDL_GAMEPAD_BUTTON_START || button==SDL_GAMEPAD_BUTTON_BACK)" in system_event
assert "theron_v1_host_native_system_pad(" in system_event
assert "!port->mouse_clock" not in system_event
assert "theron_v1_native_frontend_key_make(native,key,bits)" in event
