#!/usr/bin/env python3
"""Theron 24h readiness roll-up.

This is a local orchestration gate for the Theron's Quest 24-hour readiness
push. It gathers the strongest bounded checks that are already wired into
CTest without claiming that Theron is finished:

- Theron JP/US Track 02 coverage is READY in coverage_by_game.py.
- The Tier 1 strict boot probe includes the Theron JP canonical, JP extras,
  and US extras launch milestones and skips paths whose local data is absent.
- Theron V1 source-locked slices cover availability, progression, mechanics,
  save/load, rendering, direct-launch, M11 handoff, launcher scan reuse, and
  the Track 02 bank boundary.
- Theron V2 rows are treated as compatibility-boundary and presentation-slice
  checks only; they do not turn the README Custom/V2 status into a finished
  runtime claim.
- Scene checks report skipped evidence. Use --require-scene-evidence to
  require execution of every scene check with the private inputs staged.

The script writes a manifest/report so the roll-up can be cited while keeping
the remaining blockers explicit: semantic Track 02 dungeon-table decoding, full
dungeon-loader parity, real Track 02 .srm import/export evidence, broader
real-route runtime traces, original pixel/capture parity, and README-eligible
screenshots.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
PASS = "theron_24h_readiness"
VERIFY_DIR = ROOT / "parity-evidence" / "verification" / PASS
MANIFEST = VERIFY_DIR / "manifest.json"
REPORT = ROOT / "parity-evidence" / f"{PASS}.md"

SCENE_EVIDENCE_TESTS = (
    "theron_v1_scene_bitmap_loop",
    "theron_v1_scene_bitmap_loop_trace",
    "theron_v1_scene_direct",
    "theron_v1_scene_plane",
    "theron_v1_scene_row_prefix",
    "theron_v1_scene_row_staging",
    "theron_v1_bitmap_advance_bus",
    "theron_v1_host_pad_irq",
    "theron_v1_host_irq_tail",
    "theron_v1_host_live_pad",
    "theron_v1_scene_initial_slots_jp",
    "theron_v1_scene_initial_slots_trace",
    "theron_v1_scene_cold_camera_trace",
    "theron_v1_scene_live_pose_trace",
    "theron_v1_scene_record_pose",
    "theron_v1_scene_a000_return_trace",
    "theron_v1_scene_palette_post_trace",
    "theron_v1_scene_cold_composition_jp",
    "theron_v1_boot_scene_present_jp",
    "theron_v1_scene_direction_coordinates",
    "theron_v1_scene_direction_dispatch",
    "theron_v1_scene_direction_check",
    "theron_v1_scene_direction_return",
    "theron_v1_scene_cc4d_return",
    "theron_v1_scene_cc80_return",
    "theron_v1_scene_cc88_return",
    "theron_v1_scene_cc9e_return",
    "theron_v1_scene_queue_dispatch",
    "theron_v1_scene_tile_setup",
    "theron_v1_scene_ccbe_return",
    "theron_v1_scene_pose_postcopy",
    "theron_v1_scene_pose_dispatch",
    "theron_v1_scene_pose_return_world",
    "theron_v1_scene_direction_queue",
    "theron_v1_scene_direction_special",
    "theron_v1_scene_direction_special_compose",
    "theron_v1_scene_direction_special_wrappers",
    "theron_v1_scene_input_dispatch",
    "theron_v1_scene_idle_dispatch",
    "theron_v1_scene_input_current",
    "theron_v1_scene_input_idle",
    "theron_v1_scene_input_search",
    "theron_v1_scene_post_search",
    "theron_v1_scene_a097_calls",
    "theron_v1_scene_a097_late",
    "theron_v1_scene_a000_world",
    "theron_v1_scene_post_idle",
    "theron_v1_scene_pose_owner",
    "theron_v1_scene_pose_continue",
    "theron_v1_scene_pose_loop",
    "theron_v1_scene_pose_lookup",
    "theron_v1_scene_pose_lookup_world",
    "theron_v1_scene_pose_world_trace",
    "theron_v1_scene_ground_scan",
    "theron_v1_scene_ground_projection",
    "theron_v1_scene_ground_dispatch",
    "theron_v1_scanout_reference",
    "theron_v1_host_scanout",
    "theron_v1_host_scanout_reference",
    "theron_v1_scene_ground_return",
    "theron_v1_scene_ground_owner",
    "theron_v1_scene_draw_gates",
    "theron_v1_scene_draw_cache_clear",
    "theron_v1_scene_draw_record",
    "theron_v1_scene_cold_schedule_us",
    "theron_v1_boot_scene_initializing_us",
    "theron_v1_boot_scene_runtime_media",
    "theron_v1_scene_draw_us",
    "theron_v1_scene_jp_bios_glyph",
    "theron_v1_jp_bios_glyph_vdc",
    "theron_v1_scene_draw_jp",
    "theron_v1_scene_object_call",
    "theron_v1_scene_direction_zero",
    "theron_v1_scene_clip_prefix",
    "theron_v1_scene_clip_prefix_trace",
    "theron_v1_scene_clip_finish",
    "theron_v1_scene_clip_finish_trace",
    "theron_v1_scene_clip_pipeline",
    "theron_v1_scene_clip_pipeline_trace",
    "theron_v1_scene_descriptor",
    "theron_v1_scene_descriptor_trace",
    "theron_v1_scene_object_draw",
    "theron_v1_scene_object_pipeline",
    "theron_v1_scene_object_pipeline_trace",
    "theron_v1_scene_object_render_trace",
    "theron_v1_scene_bitmap",
    "theron_v1_scene_bitmap_trace",
    "theron_v1_scene_row_callback",
    "theron_v1_scene_row_callback_trace",
    "theron_v1_scene_activation_refresh",
    "theron_v1_scene_visibility",
    "theron_v1_scene_visibility_trace",
    "theron_v1_scene_object_entry",
    "theron_v1_scene_object_entry_trace",
    "theron_v1_scene_visibility_sample",
    "theron_v1_scene_visibility_sample_trace",
    "theron_v1_scene_visibility_follow",
    "theron_v1_scene_ground_candidate_us",
    "theron_v1_scene_gate_owner",
    "theron_v1_scene_gate_owner_trace",
    "theron_v1_scene_visibility_descriptor",
    "theron_v1_scene_visibility_walk",
    "theron_v1_scene_visibility_adjacent",
    "theron_v1_scene_visibility_adjacent_bridge",
    "theron_v1_boot_scene_cold_shadows_us",
    "theron_v1_boot_scene_present_us",
    "theron_v1_boot_scene_draw_gate",
    "theron_v1_host_scene_scan_jp",
    "theron_v1_host_scene_scan_us",
    "theron_v1_scene_ground_bridge",
    "theron_v1_scene_ground_handler",
    "theron_v1_stage2_return",
    "theron_v1_stage2_indexed_store",
    "theron_v1_stage2_poll",
    "theron_v1_stage2_dispatch",
    "theron_v1_host_cpu_irq",
    "theron_v1_host_vdc_bus",
    "theron_v1_host_cpu_irq_source",
    "theron_v1_system_irq1_dispatch",
    "theron_v1_system_irq1_trace",
    "theron_v1_system_irq1_dispatch_source",
    "theron_v1_stage3_brk",
    "theron_v1_irq2_prefix",
    "theron_v1_irq2_prefix_source",
    "theron_v1_irq2_restore",
    "theron_v1_irq2_restore_source",
    "theron_v1_scene_ground_commands",
    "theron_v1_scene_post_commands",
    "theron_v1_scene_post_clip",
    "theron_v1_irq2_rts",
    "theron_v1_irq2_rts_source",
    "theron_v1_irq2_clear",
    "theron_v1_irq2_clear_source",
    "theron_v1_scene_lookup_traversal",
    "theron_v1_scene_lookup_finish",
    "theron_v1_scene_ground_lookup_bridge",
    "theron_v1_scene_project_arithmetic",
    "theron_v1_scene_selector_world",
    "theron_v1_scene_open_scan",
    "theron_v1_scene_open_scan_step",
    "theron_v1_scene_open_project",
    "theron_v1_scene_square_dispatch",
    "theron_v1_scene_square_scan",
    "theron_v1_scene_visibility_target",
    "theron_v1_scene_direction_zero_queue",
    "theron_v1_scene_direction_display",
    "theron_v1_scene_direction_sub312",
    "theron_v1_scene_direction_flow",
    "theron_v1_scene_cold_bank87",
    "theron_v1_scene_collision_continuation",
    "theron_v1_scene_collision_probe",
    "theron_v1_startup_bat_call",
    "theron_v1_startup_bat_return",
    "theron_v1_startup_after_bat",
    "theron_v1_cold_cd_ram",
    "theron_v1_cold_mapped_bus",
    "theron_v1_host_mapped_bus",
    "theron_v1_scene_collision_flag_prefix",
    "theron_v1_startup_far_entry",
    "theron_v1_startup_clear",
    "theron_v1_startup_mapper",
    "theron_v1_startup_palette_entry",
    "theron_v1_startup_wait",
    "theron_v1_startup_palette_next",
    "theron_v1_startup_sequence",
    "theron_v1_scene_collision_wait",
    "theron_v1_syscard_ad_play",
    "theron_v1_startup_far_return",
    "theron_v1_adpcm_device",
    "theron_v1_adpcm_media_sector",
    "theron_v1_adpcm_media",
    "theron_v1_boot_startup_sequence_source",
    "theron_v1_startup_timing",
    "theron_v1_scene_cold_bios_guard",
    "theron_v1_scene_cold_mapped_bus",
    "theron_v1_scene_cold_host",
    "theron_v1_host_system_irq1",
    "theron_v1_master_scan_clock",
    "theron_v1_host_line_clock",
    "theron_v1_cold_line_bridge",
    "theron_v1_cold_service",
    "theron_v1_cold_audio_execution",
    "theron_v1_host_audio_clock_bridge",
    "theron_v1_host_vce_bus",
    "theron_v1_incremental_scanout",
    "theron_v1_cold_stage2_prefix",
    "theron_v1_cold_stage2_fade",
    "theron_v1_cold_stage2_psg",
    "theron_v1_cold_stage2_psg_return",
    "theron_v1_cold_stage2_dispatch",
    "theron_v1_cold_stage2_video",
    "theron_v1_cold_stage2_entry",
    "theron_v1_cold_startup_tiles",
    "theron_v1_cold_startup_colors",
    "theron_v1_cold_startup_boot",
    "theron_v1_cold_startup_call",
    "theron_syscard_cd_handshake",
    "theron_syscard_cd_handshake_bios",
    "theron_syscard_cd_input",
    "theron_syscard_cd_input_bios",
    "theron_syscard_cd_finish",
    "theron_syscard_cd_finish_bios",
    "theron_syscard_cd_recovery",
    "theron_syscard_cd_recovery_bios",
    "theron_v1_native_cold_cd",
    "theron_v1_native_launch",
    "theron_v1_native_launch_us",
    "theron_v1_native_reset",
    "theron_v1_native_reset_source",
    "theron_v1_native_stage2_handoff",
    "theron_v1_native_stage2_handoff_us",
    "theron_v1_native_reset_timed",
    "theron_v1_native_runtime_pad",
    "theron_v1_cd_toc",
    "theron_v1_cd_toc_us",
    "theron_v1_cd_drive",
    "theron_syscard_cd_init",
    "theron_syscard_cd_init_bios",
    "theron_v1_syscard_vblank_wait",
    "theron_v1_syscard_vblank_wait_bios",
    "theron_syscard_cd_select",
    "theron_syscard_cd_select_bios",
    "theron_v1_cold_stage2_bank",
    "theron_v1_cold_stage2_timed",
    "theron_syscard_cd_command",
    "theron_syscard_cd_hw_prefix",
    "theron_syscard_cd_hw_prefix_bios",
    "theron_syscard_cd_command_bios",
    "theron_v1_native_pad_irq",
    "theron_v1_native_irq_tail",
    "theron_v1_native_irq_restore",
    "theron_v1_native_joypad_prefix",
    "theron_cold_cd_exec",
    "theron_v1_host_physical_pad",
    "theron_v1_native_cold_runtime",
    "theron_v1_scene_physical_pad",
    "theron_v1_syscard_bm_write",
    "theron_v1_syscard_bm_write_bios",
    "theron_v1_syscard_bm_read_empty",
    "theron_v1_syscard_bm_read_empty_bios",
    "theron_v1_cold_start_controller",
    "theron_v1_scene_physical_video_io",
    "theron_v1_adpcm_schedule",
    "theron_v1_syscard_adpcm_dispatch",
    "theron_v1_syscard_adpcm_dispatch_bios",
    "theron_v1_host_startup_wait_irq",
    "theron_v1_adpcm_host",
    "theron_v1_scene_start_prefix",
    "theron_v1_scene_seed_entry",
    "theron_v1_seed_schedule_irq",
    "theron_v1_scene_collision_gate",
    "theron_v1_scene_command_target",
    "theron_v1_scene_direction_flow_execute",
    "theron_v1_scene_direction_flow_bridge",
    "theron_v1_scene_direction_bridge",
    "theron_v1_scene_direction_follow",
    "theron_v1_scene_post_search_default",
    "theron_v1_scene_ground_draw_step",
    "theron_v1_scene_motion_commit",
    "theron_v1_bitmap_lookup_cold_trace",
    "theron_v1_boot_scene_draw_jp",
    "theron_v1_scene_ground_plain",
    "theron_v1_scene_ground_plain_trace",
    "theron_v1_scene_ground_stride",
    "theron_v1_scene_ground_stride_trace",
    "theron_v1_scene_palette_selector",
    "theron_v1_scene_palette_schedule",
    "theron_v1_scene_palette_publication",
    "theron_v1_scene_palette_publication_trace",
    "theron_v1_host_irq_queue",
    "theron_v1_host_scan_frame",
    "theron_v1_host_scan_irq",
    "theron_v1_host_motion_pad",
    "theron_v1_host_motion_observation",
    "m11_theron_host_motion",
    "m11_theron_host_physical_pad",
    "theron_v1_host_held_direction",
    "theron_jp_native_motion_route",
    "theron_v1_gameplay_iiup_jp",
    "theron_v1_gameplay_teleport_jp",
    "theron_v1_activation_jp",
    "theron_v1_activation_queue_jp",
)

CTEST_REQUIRED_TESTS = (
    "tier1_strict_boot_probe",
    "theron_v1_availability",
    "theron_v1_dungeon_progression",
    "theron_v1_dungeon_progression_determinism_probe",
    "theron_v1_mechanics_champions_probe",
    "theron_v1_mechanics_hardening",
    "theron_v1_cross_route_mechanics",
    "theron_v1_teleporter_chain",
    "theron_v1_viewport_renderer",
    "theron_v1_rendering",
    "theron_v1_save_load",
    "theron_v1_save_header_rejection",
    "theron_v1_srm_classifier",
    "theron_v1_srm_classifier_probe",
    "theron_v1_shop_price_table",
    "theron_v1_world_serialize_purchase_state",
    "theron_v1_direct_launch",
    "m11_direct_launch_prepare_all_games",
    "theron_v1_launcher_scan_reuse",
    "theron_v1_track02_bank",
    "theron_v2_phase_gate_pc34",
    "theron_v2_phase0_v1_compatibility_lock",
    "theron_v2_phase1_launch_profile_separation",
    "theron_v2_settings_pc34",
    "theron_v2_filter_config_pc34",
    "theron_v2_presentation_mode_pc34",
    "theron_v2_texture_upscale_pc34",
    "theron_v22_shapes_pc34",
    "theron_v22_inplace_draw_pc34",
    "theron_v22_modern_assets_pc34",
    "theron_v2_smooth_movement_pc34",
) + SCENE_EVIDENCE_TESTS

V1_TESTS = frozenset(
    name for name in CTEST_REQUIRED_TESTS
    if name in {"tier1_strict_boot_probe", "m11_direct_launch_prepare_all_games"} or name.startswith("theron_v1_")
)
V2_TESTS = frozenset(name for name in CTEST_REQUIRED_TESTS if name.startswith("theron_v2_") or name.startswith("theron_v22_"))


def ctest_required_regex() -> str:
    return "^(" + "|".join(re.escape(name) for name in CTEST_REQUIRED_TESTS) + ")$"


def run(cmd: list[str], *, timeout: int = 120, env: dict[str, str] | None = None) -> dict[str, Any]:
    proc = subprocess.run(
        cmd,
        cwd=ROOT,
        env=env,
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    return {
        "cmd": cmd,
        "returncode": proc.returncode,
        "stdout": proc.stdout.strip(),
        "stderr": proc.stderr.strip(),
        "ok": proc.returncode == 0,
    }


def _redact_string(value: str, replacements: dict[str, str]) -> str:
    out = value
    for raw, token in sorted(replacements.items(), key=lambda item: len(item[0]), reverse=True):
        if raw:
            out = out.replace(raw, token)
    return out


def redact_paths(value: Any, *, data_dir: Path, build_dir: Path) -> Any:
    replacements = {
        str(ROOT): "<repo>",
        str(ROOT.resolve()): "<repo>",
        str(data_dir): "<data-dir>",
    }
    try:
        replacements[str(data_dir.resolve())] = "<data-dir>"
    except OSError:
        pass
    try:
        replacements[str(build_dir.resolve())] = "<build-dir>"
    except OSError:
        pass

    if isinstance(value, str):
        return _redact_string(value, replacements)
    if isinstance(value, list):
        return [redact_paths(item, data_dir=data_dir, build_dir=build_dir) for item in value]
    if isinstance(value, dict):
        return {
            str(key): redact_paths(item, data_dir=data_dir, build_dir=build_dir)
            for key, item in value.items()
        }
    return value


def coverage_check(data_dir: Path) -> dict[str, Any]:
    proc = run(
        [
            sys.executable,
            str(ROOT / "tools/asset-validate/coverage_by_game.py"),
            "--data-dir",
            str(data_dir),
            "--json",
        ],
        timeout=60,
    )
    out: dict[str, Any] = {"ok": False, "command": proc}
    if not proc["ok"]:
        return out
    try:
        data = json.loads(proc["stdout"])
    except json.JSONDecodeError as exc:
        out["reason"] = f"failed to parse coverage JSON: {exc}"
        return out

    theron = data.get("summary", {}).get("theron", {})
    rows = [r for r in data.get("rows", []) if r.get("game") == "theron"]
    not_ready = [r for r in rows if r.get("status") != "READY"]
    missing_variants = sorted({"JP Track 02", "US Track 02"} -
                              {r.get("variant") for r in rows})
    out.update(
        {
            "ok": (isinstance(theron.get("total"), int) and
                   theron["total"] > 0 and theron["total"] == len(rows) and
                   theron["total"] == theron.get("ready") and
                   not not_ready and not missing_variants),
            "summary": theron,
            "rows": rows,
            "missing_or_not_ready": not_ready,
            "missing_variants": missing_variants,
        }
    )
    return out


def _ctest_inventory(build_dir: Path, regex: str) -> dict[str, Any]:
    inventory_proc = run(
        [
            "ctest",
            "--test-dir",
            str(build_dir),
            "--show-only=json-v1",
        ],
        timeout=60,
    )
    inventory: dict[str, Any] = {
        "ok": False,
        "command": inventory_proc,
        "required": list(CTEST_REQUIRED_TESTS),
        "missing": list(CTEST_REQUIRED_TESTS),
        "matched": [],
        "groups": {
            "v1": sorted(V1_TESTS),
            "v2_boundary": sorted(V2_TESTS),
            "scene_evidence": list(SCENE_EVIDENCE_TESTS),
        },
        "label_summary": {},
    }
    if not inventory_proc["ok"]:
        return inventory
    try:
        data = json.loads(inventory_proc["stdout"])
    except json.JSONDecodeError as exc:
        inventory["reason"] = f"failed to parse ctest JSON inventory: {exc}"
        return inventory

    tests = data.get("tests", [])
    inventory_proc_summary = dict(inventory_proc)
    inventory_proc_summary["stdout"] = f"<ctest json inventory: {len(tests)} tests>"
    inventory["command"] = inventory_proc_summary

    available: dict[str, dict[str, Any]] = {}
    for test in tests:
        name = str(test.get("name", ""))
        properties = test.get("properties", [])
        labels: list[str] = []
        for prop in properties:
            if prop.get("name") != "LABELS":
                continue
            value = prop.get("value", [])
            if isinstance(value, str):
                labels = [value]
            elif isinstance(value, list):
                labels = [str(v) for v in value]
        if name:
            available[name] = {"labels": labels}

    missing = [name for name in CTEST_REQUIRED_TESTS if name not in available]
    matched = sorted(name for name in available if re.search(regex, name))
    inventory.update(
        {
            "ok": not missing,
            "missing": missing,
            "matched": matched,
            "label_summary": {
                name: available.get(name, {}).get("labels", [])
                for name in CTEST_REQUIRED_TESTS
            },
        }
    )
    return inventory


def unexecuted_tests(output: str) -> list[str]:
    """Read CTest's final list of skipped or disabled tests."""
    return re.findall(r"^\s*\d+ - (\S+) \((?:Skipped|Disabled)\)\s*$", output, re.MULTILINE)


def ctest_check(build_dir: Path, *, list_only: bool,
                require_scene_evidence: bool = False) -> dict[str, Any]:
    if not build_dir.exists():
        return {
            "ok": False,
            "skipped": True,
            "reason": f"build dir missing: {build_dir}",
        }
    regex = ctest_required_regex()
    inventory = _ctest_inventory(build_dir, regex)
    if not inventory["ok"]:
        return {"ok": False, "regex": regex, "inventory": inventory}
    if list_only:
        return {
            "ok": True,
            "skipped": True,
            "reason": "--list-only",
            "regex": regex,
            "inventory": inventory,
        }

    env = os.environ.copy()
    env.setdefault("SDL_VIDEODRIVER", "dummy")
    proc = run(
        [
            "ctest",
            "--test-dir",
            str(build_dir),
            "-R",
            regex,
            "--output-on-failure",
            "--no-tests=error",
        ],
        timeout=360,
        env=env,
    )
    no_tests = "No tests were found" in proc["stdout"] or "Total Tests: 0" in proc["stdout"]
    unexecuted = unexecuted_tests(proc["stdout"])
    scene_unexecuted = sorted(set(unexecuted).intersection(SCENE_EVIDENCE_TESTS))
    result = {
        "ok": proc["ok"] and not no_tests and not (require_scene_evidence and scene_unexecuted),
        "regex": regex,
        "inventory": inventory,
        "command": proc,
        "unexecuted": unexecuted,
        "scene_evidence_unexecuted": scene_unexecuted,
    }
    if require_scene_evidence and scene_unexecuted:
        result["reason"] = "Required scene evidence was skipped or disabled"
    if no_tests:
        result["reason"] = "ctest selected zero tests"
    return result


def _status(check: dict[str, Any]) -> str:
    if check.get("ok"):
        return "PASS"
    if check.get("skipped"):
        return "SKIP"
    return "FAIL"


def write_outputs(result: dict[str, Any]) -> None:
    VERIFY_DIR.mkdir(parents=True, exist_ok=True)
    MANIFEST.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    checks = result["checks"]
    lines = [
        "# Theron 24h readiness roll-up",
        "",
        f"Status: `{result['status']}`",
        "",
        "This is an orchestration gate for the active Theron's Quest readiness",
        "push. It keeps the current Track 02 coverage, boot, V1 slice, and V2",
        "compatibility-boundary checks visible in one place without claiming",
        "finished runtime playability or original pixel parity.",
        "",
        "## Checks",
        "",
        "| Check | Status | Notes |",
        "|---|---|---|",
    ]
    for name, check in checks.items():
        status = _status(check)
        note = check.get("reason", "")
        if name == "coverage" and check.get("summary"):
            theron = check["summary"]
            note = f"Theron ready {theron.get('ready')}/{theron.get('total')}"
            rows = check.get("rows") or []
            variants = ", ".join(
                f"{r.get('platform')} {r.get('variant')}" for r in rows
            )
            if variants:
                note += f" ({variants})"
        elif name == "ctest" and check.get("regex"):
            inventory = check.get("inventory", {})
            if inventory.get("missing"):
                note = "missing " + ", ".join(f"`{n}`" for n in inventory["missing"])
            else:
                v1_count = len([n for n in inventory.get("matched", []) if n in V1_TESTS])
                v2_count = len([n for n in inventory.get("matched", []) if n in V2_TESTS])
                note = (
                    f"{len(inventory.get('matched', []))} required tests "
                    f"({v1_count} V1/boot, {v2_count} V2-boundary); regex `{check['regex']}`"
                )
                if check.get("scene_evidence_unexecuted"):
                    note += ". Scene evidence not executed: " + ", ".join(
                        f"`{n}`" for n in check["scene_evidence_unexecuted"]
                    )
                if check.get("skipped"):
                    note = f"{check.get('reason')}; " + note
        lines.append(f"| `{name}` | `{status}` | {note} |")

    lines += [
        "",
        "## Non-claims",
        "",
        "- This is not semantic Track 02 dungeon-table/full-loader parity.",
        "- This is not full Theron dungeon-loader parity.",
        "- This is not a real `.srm` / Track 02 save import/export artifact pass.",
        "- This is not a broader real-route gameplay trace or playability claim.",
        "- This is not original pixel/capture parity or a README-eligible screenshot gate.",
        "- This is not a claim that Theron Custom/V2 is finished beyond compatibility-boundary and presentation-slice coverage.",
        "- This is not a release gate; it is a local Theron 24h readiness roll-up.",
        "",
        f"Manifest: `{MANIFEST.relative_to(ROOT)}`",
        "",
    ]
    REPORT.write_text("\n".join(lines), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--data-dir",
        type=Path,
        default=Path(os.environ.get("FIRESTAFF_DATA", Path.home() / ".firestaff" / "data")),
        help="Firestaff data root, default: ~/.firestaff/data or FIRESTAFF_DATA",
    )
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=ROOT / "build",
        help="CMake build directory for ctest roll-up",
    )
    parser.add_argument(
        "--skip-ctest",
        action="store_true",
        help="Only run coverage; do not invoke ctest",
    )
    parser.add_argument(
        "--list-only",
        action="store_true",
        help="Inventory required CTest rows but do not run them",
    )
    parser.add_argument(
        "--require-scene-evidence",
        action="store_true",
        help="Fail if any scene evidence test is skipped or disabled",
    )
    args = parser.parse_args()
    if args.require_scene_evidence and (args.list_only or args.skip_ctest):
        parser.error("--require-scene-evidence requires test execution")

    checks: dict[str, Any] = {"coverage": coverage_check(args.data_dir)}
    if args.skip_ctest:
        checks["ctest"] = {"ok": True, "skipped": True, "reason": "--skip-ctest"}
    else:
        checks["ctest"] = ctest_check(
            args.build_dir, list_only=args.list_only,
            require_scene_evidence=args.require_scene_evidence,
        )

    ok = all(check.get("ok") for check in checks.values())
    result: dict[str, Any] = {
        "schema": "firestaff.parity.theron_24h_readiness.v1",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "status": "PASS" if ok else "FAIL",
        "data_dir": str(args.data_dir),
        "build_dir": str(args.build_dir),
        "checks": checks,
    }
    public_result = redact_paths(result, data_dir=args.data_dir, build_dir=args.build_dir)
    write_outputs(public_result)
    if ok:
        print(f"PASS {PASS}")
        return 0
    print(f"FAIL {PASS}", file=sys.stderr)
    print(json.dumps(public_result, indent=2)[:6000], file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
