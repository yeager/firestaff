#!/usr/bin/env python3
"""Compare a native Atari Entrance frame with an original Hatari capture."""

import glob
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from typing import Optional


EXPECTED_CLOSED_SHA256 = "efbfd38e2b13a92750c5e76ce2c6d3b7c4edccba3f0a3030d4099262599b81ab"
EXPECTED_OPEN_STEP_1_SHA256 = "6350a646f3863ab3fd7b9fa55adcbb9e3283b7f0f0626e8627a89f10bc6a72d3"
EXPECTED_OPEN_STEP_13_SHA256 = "f65609de9312998fc629291e9a6ac9ad4cb0e4476fd4295a47cff061eacf4302"
EXPECTED_OPEN_STEP_31_SHA256 = "d17146d17bceb17f5f0edb71c7c0f8e73e6688d0f17ad216b5522e69a1f430c6"
EXPECTED_FIRST_DUNGEON_SHA256 = "0ab944da87fea900de5cc43185ae8a9616f88b6fe7d9b0964f1d8bacdc7e3b5a"
EXPECTED_FIRST_MOVE_SHA256 = "155cfc575db6a4aa81e441da1da24adeb637253aba9792ccc625751046f58a55"
EXPECTED_ENTRANCE_TEXT_SCROLL_STAGE_SHA256 = "11c9706126436a89c9963b1345f019411fa9d4b0efe8971e970174ac81fb8e91"
EXPECTED_ENTRANCE_TEXT_CLEARED_SHA256 = "010928b46bb6bf8bb3cee61ac400e2d808ef5064a1eb9e6a83ceb008d68b80a7"
EXPECTED_MIRROR_D3_SHA256 = "6a8fd20a27f6b1388ba88db78195bb363b9e8d3b3b86e7add420b1bb2ad61f63"
EXPECTED_MIRROR_D2_SHA256 = "ed861135ddd33d24e964daa82079a29ee86b1f4994b52cd2b014e63cac300805"
EXPECTED_MIRROR_D1_SHA256 = "c2177960d5325f0e1de164d7cd3849bcae6f9baefe1a9d3bdfe7940ba3c16074"
EXPECTED_MIRROR_D1_STRAFE_LEFT_SHA256 = "0c36ef0a26e1ba9c1f94c441a24f3ecb19baeb76b5248f8bf15a5d587b63cd3b"
EXPECTED_MIRROR_D1_LEFT_TURN_SHA256 = "27436915acd0f019bdb57afb789aaea425c9f49a31ec8230cd62b5888eab7051"
EXPECTED_MIRROR_LEFT_FORWARD_SHA256 = "9bd9793eb3ce1d66d13f1ed57a2f040c8714591f4339f4b5cfd1fa6db264fe89"
EXPECTED_MIRROR_FRONT_SHA256 = "648cd1136e4a8d2b3c79f595db0926531c812b384a01f9241b5c74c8ff46bd8a"
EXPECTED_CANDIDATE_C040_CENTER_SHA256 = "db2e027afc256c92b435ad84e04d5ff7bbd83eb76768946229f6f0ff1d3ef172"
EXPECTED_CANDIDATE_SPELL_SHA256 = "73aa3708808ee4b9fb9c7f1fe2b24e6bf654494303354eb6605f4080341cd52f"
EXPECTED_CANDIDATE_ARROWS_SHA256 = "962ce9cae28ac0777aefb8b1f13ed4515f69358a2c510e927f80adb70c7d3fd7"
EXPECTED_CANDIDATE_ACTION_ICON_SHA256 = "591b148893e1f68859fdc971e435fe5c669d9322e24ff43ecd027ab6e1357182"
EXPECTED_CANDIDATE_EYE_MOUTH_SHA256 = "df9e47c4d0d6e1b6060d92f77bebd4b2393d48cc5ec4517c8dc1a1f3e591b264"
EXPECTED_CANDIDATE_FULL_SHA256 = "d59472e49205e5c4aebe365a4971bc86fe8c853d0d8c99cab11701266beafa7f"
EXPECTED_CANDIDATE_FROZEN_SHA256 = "019ead4900a22063c62af63b60c6c17e7a7adca679a90c5bda4e10488b89e89d"
EXPECTED_CANDIDATE_UNFROZEN_SHA256 = "0b7901b5b00824ec091fdd0a3fb7a5d256480f99f21c6228c37200d7acf5be6f"
EXPECTED_RESURRECT_SHA256 = "e4d7a453bcf8c8ba2861cb3ba79199e1f2a4ca7322c07be50bf0d5acdda930a4"
EXPECTED_RESURRECT_FROZEN_SHA256 = "3d7d8d66b24e5e02789d245b968749d40b44bfec21ca75564e2b8171da2b7494"
EXPECTED_RESURRECT_INVENTORY_FROZEN_SHA256 = "56123e526ea68b679f8e44b1864a892c5b19d3e7f28fdbf0af7abaa5b053a587"
EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256 = "b4ca2604edee2bba054b591210517edb32001f64a80cd601b490b26d9ad598cb"
EXPECTED_RESURRECT_RIGHT_TURN_SHA256 = "811a6ef62a63e13eaf6e1c39577caa8ce607e2f483099d351ac65ae9f7198b55"
EXPECTED_RESURRECT_LEFT_TURN_SHA256 = "a73e482bc5f061adf1bf9d86b9cfeee77f7d7827f54d2a39aa9ab749d0b9e709"
EXPECTED_RESURRECT_LEFT_FORWARD_SHA256 = "acb41bc6442ca3a1302539de1c330ccf5869df90b11c14c7bb7fcbb92a4bd9cc"
EXPECTED_RESURRECT_CORRIDOR_SHA256 = "7e98349a570230773ad2faf9db82a4977a8774ac7f03698c4540dff8723926b9"
EXPECTED_RESURRECT_CORRIDOR_STEP_5_SHA256 = "5988e0716f6945e2a53ed86a4230c82d2a2d0f401237de0c9aaf6660b509a593"
EXPECTED_CANDIDATE_CANCEL_SHA256 = "2d18c161bb6b3d4f831ab078173b8516762153acd1b8d58283b671f9de20742c"
EXPECTED_CANCEL_RIGHT_TURN_SHA256 = "be590d23d629b5e8b0f26f93e7a9d866faa2f0c57c5be41eae681f9fe02846a2"
EXPECTED_CANCEL_CORRIDOR_SHA256 = "bdb88b4f89ed30d27fabfe952087dfb14aedca150137fa803d56a1caff2ff137"
EXPECTED_CANCEL_CORRIDOR_END_TURN_SHA256 = "37611bfbc254b4cb725a6a18be9ce7f1427bec66d6ba6b3c48d385e168717fe6"
EXPECTED_CANCEL_SIDE_CORRIDOR_SHA256 = "d460922599c52f04aed2d2b45a7dc1f4f72c86ef5a2f2a86c829a5526507011d"
EXPECTED_CANCEL_EAST_WING_STEP_1_SHA256 = "039797376b0d668becf219501010a980d73be8ba65a2c49afe2ab10ba5bfd0a6"
EXPECTED_CANCEL_EAST_WING_STEP_2_SHA256 = "5399eb7bfe5be8b249fbf7437c3b85aff151930961d1b8beaf4795452b4e6a6d"
EXPECTED_CANCEL_EAST_WING_SOUTH_SHA256 = "512deeea4da75536a8457402d7ffcd80c99fa043be632110642ff672f3d3fec7"
EXPECTED_CANCEL_EAST_WING_SOUTHWEST_SHA256 = "82ecb7aa575380fce01cf484b19141c6b8c3e847f578966247548fcc6bab21e9"
EXPECTED_CANCEL_EAST_WING_SOUTH_END_SHA256 = "0bec69affbe4180a693b930e5510bdbee5f8fb9d55237b354436f89f58047e43"
EXPECTED_CANCEL_SOUTH_WEST_END_SHA256 = "4333120cba0ef4821a896b4d82feb2e31e859a3107d5db1c6152811c3d1ddfdf"
EXPECTED_CANCEL_WEST_NORTH_STEP_SHA256 = "bf6ac8f601affe0d53681b26e59d9f0cf1d4ea8a4fce73f0437885006d1718e4"
EXPECTED_CANCEL_WEST_TURN_SHA256 = "224b144dee3119006685281452da366b4b9f6757ce4f0bdfc8aab19f8d18795c"
EXPECTED_CANCEL_WEST_CORRIDOR_END_SHA256 = "af4f26eae03e25e90392f497d54635bbcd5e3049b36b0eed4a3de03b006495af"
EXPECTED_CANCEL_IMAGINARY_WALL_SHA256 = "bb405c055b655c64280e5fe973dabfdb6262f7125b5218c3c09b138912e37e03"
EXPECTED_CANCEL_AFTER_IMAGINARY_WALL_SHA256 = "0bec69affbe4180a693b930e5510bdbee5f8fb9d55237b354436f89f58047e43"
EXPECTED_RESURRECT_WEST_APPROACH_SHA256 = "7ccbac48e9c01791f4e3d282673bbe6498abd8098c5acffb0b7517394dee9a4c"
EXPECTED_RESURRECT_WEST_BUTTON_CLOSED_SHA256 = "b98b5c61bb48de89885d54738df3ab950a04eca1b1af4788d669272a0e70997a"
EXPECTED_RESURRECT_WEST_BUTTON_HOVER_SHA256 = "ed59a61682498974fcefbd29077c6c08489fdc1e857c620bcd3a5b138c48a5b0"
EXPECTED_RESURRECT_WEST_BUTTON_OPEN_SHA256 = "a6795a350d29c9037b6251a6bbcce9e67fb0206d23c8b1d76749d7386eef98a7"
EXPECTED_RESURRECT_WEST_BUTTON_FORWARD_SHA256 = "54135cd1daddd141ad630fc7ae874a6fbc4a1fd5208b043d67abc2240fec2ccf"
EXPECTED_CANCEL_BUTTON_DOOR_SHA256 = "b0f907e7329130125dffcbb93565b2517ea66979cb874dc301cf376736d4cac9"
EXPECTED_CANCEL_BUTTON_REJECTED_SHA256 = "d5c2d0be83d9799b77b9c7bc418a6460d30d3ccae599e42caee9c794c4ecb01d"
EXPECTED_RESURRECT_BUTTON_OPEN_SHA256 = "48f45b038294ed8b2a88586a283ef1e49a4c1491af3cb0f933be53a8ed33c05c"
EXPECTED_RESURRECT_BUTTON_FORWARD_SHA256 = "44370ba59909ab8ea11199daa78ad7563334cd37c8b3b84ca0049bc4fbfab938"
EXPECTED_RESURRECT_REST_SHA256 = "669ecaa37d64efbbb36d39f35f4bd17dfde5e95b18830108fa61e57bd57acb66"
EXPECTED_RESURRECT_WAKE_SHA256 = "b1ba24271beb9b293baf24590e55e2d6548ed93bebfc2dd66e7dba08170283e6"
EXPECTED_REINCARNATE_RENAME_FULL_SHA256 = "0415a4956cc01ffb305665a142c88f83c2ea3bb6b6142151ecf7ab07008adee4"
EXPECTED_RENAME_ESCAPE_IGNORED_FULL_SHA256 = "7dced01090e86c8d3e663cdf4d1d2853b68889beec0b82491e915deefdeaabc7"
EXPECTED_RENAME_EMPTY_OK_FULL_SHA256 = "4d7eadecb0b8aa720382905a33a184c51c1c9ccf728a08dac7e97929e973ac8c"
EXPECTED_RENAME_A_FULL_SHA256 = "7683c5983328e901cddab588dac0b713a7b1de4007e6b096506773faccdeed23"
EXPECTED_RENAME_SEVEN_A_FULL_SHA256 = "539163e53abcd0c4aa0b197926b493f11aec993afaefc7920a1a7b4c678f6b14"
EXPECTED_RENAME_TITLE_FIRST_A_FULL_SHA256 = "be9a09945ab1a9f5b75dc8bdd9b661595cef4c72f26a064caba3cdeb1e5f0e11"
EXPECTED_RENAME_TITLE_FULL_SHA256 = "11bda0c89f67d7e04ea35e5c075132a2922753f09f41799e191a561f1fc03509"
EXPECTED_RENAME_AT_MASKED_SHA256 = "0a95e44a0adb6f4bf82ca9d236c4845b597e42048699ea2c2f471213247f0c67"
EXPECTED_RENAME_BACKSPACE_MASKED_SHA256 = "b9526cd82a448439ad68106dd91936e6fefcd13a1a75287bd4810771859ebcff"
EXPECTED_RENAME_OK_MASKED_SHA256 = "92f88c98558be47ec620056d2d908b4b1914e1ab22985ad26a730535749bf55a"
EXPECTED_RENAME_TITLE_T_FULL_SHA256 = "59009a28b3ce5057470a370d4ce3620a1ac6ace2b4ecba3e7b9fd314173f6a51"
EXPECTED_RENAME_TITLE_ERASED_FULL_SHA256 = "10eba7d6cbb29b7c454691ed6c8a4c5194b94baa890d49d6511700beb9bd96d0"
EXPECTED_RENAME_NAME_ERASED_FULL_SHA256 = "0415a4956cc01ffb305665a142c88f83c2ea3bb6b6142151ecf7ab07008adee4"


def region_sha256(rgb: bytes, left: int, top: int, right: int, bottom: int) -> str:
    region = b"".join(rgb[(y * 320 + left) * 3:(y * 320 + right) * 3]
                      for y in range(top, bottom))
    return hashlib.sha256(region).hexdigest()


def masked_regions_sha256(rgb: bytes, *boxes: tuple[int, int, int, int]) -> str:
    masked = bytearray(rgb)
    for left, top, right, bottom in boxes:
        for y in range(top, bottom):
            masked[(y * 320 + left) * 3:(y * 320 + right) * 3] = \
                b"\x00" * ((right - left) * 3)
    return hashlib.sha256(masked).hexdigest()


def capture_rgb(executable: Path, media: Path, scratch: Path,
                frames: int, script: Optional[str], phase: str,
                expected_party: Optional[str] = None,
                expected_map: Optional[int] = None) -> bytes:
    with tempfile.TemporaryDirectory(prefix="csb-atari-entrance-", dir=scratch) as capture:
        # Host window settings change pointer-to-source hit testing. Keep
        # the 3x original raster and windowed mode used by these captures.
        config = Path(capture) / "config.ini"
        config.write_text(
            "window_mode_index = 0\nwindow_width = 960\nwindow_height = 600\n",
            encoding="utf-8",
        )
        env = os.environ.copy()
        env.update({
            "SDL_VIDEODRIVER": "dummy",
            "SDL_AUDIODRIVER": "dummy",
            "FIRESTAFF_AUTOTEST_SCREENSHOT_DIR": capture,
            "FIRESTAFF_CONFIG_PATH": str(config),
        })
        env.pop("FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS", None)
        command = [
            str(executable), "--game", "csb", "--platform", "atari-st",
            "--data-dir", str(media), "--boot-probe", "--boot-probe-frames", str(frames),
            "--duration", "0", "--no-music",
        ]
        if script is not None:
            command.extend(("--script", script))
        result = subprocess.run(command, env=env, text=True, capture_output=True,
                                timeout=60, check=False)
        output = result.stdout + result.stderr
        if result.returncode or f"phase={phase} " not in output:
            raise AssertionError(f"native original-STX Entrance boot failed:\n{output}")
        if expected_party and f"party={expected_party} " not in output:
            raise AssertionError(
                f"native original-STX party != {expected_party}:\n{output}")
        if expected_map is not None and f"map={expected_map} " not in output:
            raise AssertionError(
                f"native original-STX map != {expected_map}:\n{output}")
        screenshots = glob.glob(os.path.join(capture, "*.bmp"))
        if len(screenshots) != 1:
            raise AssertionError(f"expected one native Entrance BMP, found {len(screenshots)}")
        data = Path(screenshots[0]).read_bytes()

    if len(data) < 54 or data[:2] != b"BM":
        raise AssertionError("native Entrance screenshot is not a BMP")
    offset = struct.unpack_from("<I", data, 10)[0]
    width, signed_height = struct.unpack_from("<ii", data, 18)
    bits = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    if (width, abs(signed_height), bits, compression) != (320, 200, 24, 0):
        raise AssertionError("native Entrance screenshot has an unexpected layout")
    stride = (width * 3 + 3) & ~3
    if len(data) < offset + stride * 200:
        raise AssertionError("native Entrance screenshot is truncated")

    rgb = bytearray()
    for y in range(200):
        row = 199 - y if signed_height > 0 else y
        for x in range(320):
            start = offset + row * stride + x * 3
            blue, green, red = data[start:start + 3]
            rgb.extend((red, green, blue))
    return bytes(rgb)


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: test_csb_atari_entrance_original_frame.py FIRESTAFF")
    executable = Path(sys.argv[1])
    media = Path(os.environ.get(
        "FIRESTAFF_CSB_ATARI_STX",
        str(Path.home() / ".firestaff/data/csb/Chaos Strikes Back.stx"),
    ))
    if not executable.is_file() or not media.exists():
        print("SKIP: Firestaff executable or original Atari STX media unavailable")
        return 77

    scratch = Path(os.environ.get(
        "FIRESTAFF_TEST_SCRATCH", str(Path.home() / ".codex-scratch"),
    ))
    scratch.mkdir(parents=True, exist_ok=True)
    cases = (
        (180, None, "csb-entrance-4", EXPECTED_CLOSED_SHA256),
        (0, "wait180,click:813:156,wait20", "csb-entrance-opening-1",
         EXPECTED_OPEN_STEP_1_SHA256),
        (0, "wait180,click:813:156,wait32", "csb-entrance-opening-13",
         EXPECTED_OPEN_STEP_13_SHA256),
        (0, "wait180,click:813:156,wait50", "csb-entrance-opening-31",
         EXPECTED_OPEN_STEP_31_SHA256),
    )
    for frames, script, phase, expected in cases:
        digest = hashlib.sha256(capture_rgb(
            executable, media, scratch, frames, script, phase)).hexdigest()
        if digest != expected:
            raise AssertionError(f"{phase} RGB hash {digest} != Hatari {expected}")
    # STARTUP2.C returns from F0441 and admits the live F0435 dungeon here.
    # Hatari's stable first dungeon frame has the pointer at source (251, 51).
    runtime = capture_rgb(executable, media, scratch, 0,
                          "wait180,click:753:153,wait52", "inactive")
    digest = hashlib.sha256(runtime).hexdigest()
    if digest != EXPECTED_FIRST_DUNGEON_SHA256:
        raise AssertionError(
            f"first live Atari dungeon RGB hash {digest} != Hatari "
            f"{EXPECTED_FIRST_DUNGEON_SHA256}")
    # CLIKMENU.C F0366 moves the party one square forward from the entrance.
    moved = capture_rgb(executable, media, scratch, 0,
                        "wait180,click:753:153,wait52,up,wait20", "inactive")
    digest = hashlib.sha256(moved).hexdigest()
    if digest != EXPECTED_FIRST_MOVE_SHA256:
        raise AssertionError(
            f"first Atari forward step RGB hash {digest} != Hatari "
            f"{EXPECTED_FIRST_MOVE_SHA256}")
    # TEXT.C F0045 scrolls the C015 instruction after the second step.
    # This original Hatari intermediate stage compares the complete 320x28
    # message surface; capture clocks are not asserted to share a VBlank.
    scrolling = capture_rgb(executable, media, scratch, 0,
                            "wait180,click:753:153,wait52,up,wait20,up,wait1",
                            "inactive")
    digest = region_sha256(scrolling, 0, 172, 320, 200)
    if digest != EXPECTED_ENTRANCE_TEXT_SCROLL_STAGE_SHA256:
        raise AssertionError(
            f"Atari C015 intermediate RGB hash {digest} != Hatari "
            f"{EXPECTED_ENTRANCE_TEXT_SCROLL_STAGE_SHA256}")
    # TEXT.C F0044 clears the original instruction at its row expiry. The
    # boot-probe transition is bounded by these two scripted wait counts;
    # Hatari's settled cleared C015 surface supplies the second reference.
    for frames, expected in ((69, EXPECTED_ENTRANCE_TEXT_SCROLL_STAGE_SHA256),
                             (70, EXPECTED_ENTRANCE_TEXT_CLEARED_SHA256)):
        text_frame = capture_rgb(executable, media, scratch, 0,
                                 "wait180,click:753:153,wait52,up,wait20,up,wait" +
                                 str(frames), "inactive")
        digest = region_sha256(text_frame, 0, 172, 320, 200)
        if digest != expected:
            raise AssertionError(
                f"Atari C015 wait{frames} RGB hash {digest} != Hatari {expected}")
    # DEFS.H M615=121 for ST20/ST21; the Champion Mirror side bitmap
    # becomes visible at D3, D2 and D1 during forward movement. The D2
    # checkpoint locks G0205 set 5/view 6's Atari X1=147: substituting
    # MEDIA353's X1=148 changes 39 pixels against original STX Hatari.
    for steps, expected in ((6, EXPECTED_MIRROR_D3_SHA256),
                            (7, EXPECTED_MIRROR_D2_SHA256),
                            (8, EXPECTED_MIRROR_D1_SHA256)):
        script = "wait180,click:753:153,wait52" + ",up,wait20" * steps
        digest = hashlib.sha256(capture_rgb(
            executable, media, scratch, 0, script, "inactive")).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari Champion Mirror step {steps} RGB hash {digest} "
                f"!= Hatari {expected}")
    # Atari cursor-left is a sidestep; the native script spells that out
    # because its historical `left` token means a turn.
    sidestep = "wait180,click:753:153,wait52" + ",up,wait20" * 8 + \
        ",strafe-left,wait20"
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, sidestep, "inactive")).hexdigest()
    if digest != EXPECTED_MIRROR_D1_STRAFE_LEFT_SHA256:
        raise AssertionError(
            f"Atari D1 Mirror left sidestep RGB hash {digest} != Hatari "
            f"{EXPECTED_MIRROR_D1_STRAFE_LEFT_SHA256}")
    # COMMAND.C G0459 maps ST numeric pad 4 (scancode 0x52) to turn-left.
    left_turn = "wait180,click:753:153,wait52" + ",up,wait20" * 8 + \
        ",turn-left,wait20"
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, left_turn, "inactive")).hexdigest()
    if digest != EXPECTED_MIRROR_D1_LEFT_TURN_SHA256:
        raise AssertionError(
            f"Atari D1 Mirror left turn RGB hash {digest} != Hatari "
            f"{EXPECTED_MIRROR_D1_LEFT_TURN_SHA256}")
    # The next forward command leaves the mirror side view and advances
    # one square; this also checks the following wall projection.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, left_turn + ",up,wait20",
        "inactive")).hexdigest()
    if digest != EXPECTED_MIRROR_LEFT_FORWARD_SHA256:
        raise AssertionError(
            f"Atari post-mirror forward RGB hash {digest} != Hatari "
            f"{EXPECTED_MIRROR_LEFT_FORWARD_SHA256}")
    # F0107 draws the next square's front mirror from its native bitmap.
    front_mirror = "wait180,click:753:153,wait52" + ",up,wait20" * 9 + \
        ",turn-right,wait20"
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, front_mirror, "inactive")).hexdigest()
    if digest != EXPECTED_MIRROR_FRONT_SHA256:
        raise AssertionError(
            f"Atari Champion Mirror front RGB hash {digest} != Hatari "
            f"{EXPECTED_MIRROR_FRONT_SHA256}")
    # REVIVE.C F0280 opens C017 and PANEL.C F0346 overlays C040 after
    # STARTUP2.C F0456 disables the spell and movement controls. These
    # regions match the stable original Hatari candidate frame exactly.
    candidate = capture_rgb(executable, media, scratch, 0,
                            front_mirror + ",click:336:240,wait20", "inactive")
    for label, box, expected in (
            ("C040 center", (100, 100, 210, 140), EXPECTED_CANDIDATE_C040_CENTER_SHA256),
            ("eye and mouth frames", (11, 45, 73, 63), EXPECTED_CANDIDATE_EYE_MOUTH_SHA256),
            ("disabled spell", (224, 42, 320, 75), EXPECTED_CANDIDATE_SPELL_SHA256),
            ("disabled action icon", (233, 86, 253, 121), EXPECTED_CANDIDATE_ACTION_ICON_SHA256),
            ("disabled arrows", (224, 124, 320, 169), EXPECTED_CANDIDATE_ARROWS_SHA256)):
        actual = region_sha256(candidate, *box)
        if actual != expected:
            raise AssertionError(f"Atari candidate {label} RGB hash {actual} != Hatari {expected}")
    digest = hashlib.sha256(candidate).hexdigest()
    if digest != EXPECTED_CANDIDATE_FULL_SHA256:
        raise AssertionError(
            f"Atari candidate full RGB hash {digest} != Hatari {EXPECTED_CANDIDATE_FULL_SHA256}")
    # STARTUP2.C F0456 forces an arrow while disabling the candidate
    # menus. F0457 calls F0069 after unfreeze, selecting the hand here.
    for label, suffix, expected in (
            ("frozen", ",key:escape,wait20", EXPECTED_CANDIDATE_FROZEN_SHA256),
            ("unfrozen", ",key:escape,wait20,key:escape,wait20",
             EXPECTED_CANDIDATE_UNFROZEN_SHA256)):
        frame = capture_rgb(executable, media, scratch, 0,
                            front_mirror + ",click:336:240,wait20" + suffix,
                            "inactive")
        digest = hashlib.sha256(frame).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari candidate {label} RGB hash {digest} != Hatari {expected}")
    # REVIVE.C F0282:745-766 routes C162 Cancel, removes the temporary
    # champion and restores the dungeon. Align the hand pointer with the
    # stable original Hatari result before comparing the complete frame.
    canceled = capture_rgb(executable, media, scratch, 0,
                           front_mirror + ",click:336:240,wait20,click:480:450,wait20,move:453:456,wait20",
                           "inactive")
    digest = hashlib.sha256(canceled).hexdigest()
    if digest != EXPECTED_CANDIDATE_CANCEL_SHA256:
        raise AssertionError(
            f"Atari candidate Cancel full RGB hash {digest} != Hatari "
            f"{EXPECTED_CANDIDATE_CANCEL_SHA256}")
    # F0282 C162 restores the empty-party dungeon controls. Forward is
    # blocked by the mirror; a right turn and forward step reach the
    # corridor with the original Atari pointer still at the Cancel click.
    cancel_route = front_mirror + ",click:336:240,wait20,click:480:450,wait20,move:453:456,wait20"
    for label, suffix, expected in (
            ("blocked forward", ",up,wait20", EXPECTED_CANDIDATE_CANCEL_SHA256),
            ("right turn", ",up,wait20,turn-right,wait20",
             EXPECTED_CANCEL_RIGHT_TURN_SHA256),
            ("corridor", ",up,wait20,turn-right,wait20,up,wait20",
             EXPECTED_CANCEL_CORRIDOR_SHA256)):
        moved_after_cancel = capture_rgb(executable, media, scratch, 0,
                                         cancel_route + suffix, "inactive")
        digest = hashlib.sha256(moved_after_cancel).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari Cancel {label} full RGB hash {digest} != Hatari {expected}")
    # CLIKMENU.C F0366 permits movement with no champion. The four further
    # corridor steps and the right turn at its end matched Hatari; retain
    # the final different wall pose as the regression checkpoint.
    end_turn = capture_rgb(executable, media, scratch, 0,
                           cancel_route + ",up,wait20,turn-right,wait20" +
                           ",up,wait20" * 5 + ",turn-right,wait20", "inactive")
    digest = hashlib.sha256(end_turn).hexdigest()
    if digest != EXPECTED_CANCEL_CORRIDOR_END_TURN_SHA256:
        raise AssertionError(
            f"Atari Cancel corridor end turn full RGB hash {digest} != Hatari "
            f"{EXPECTED_CANCEL_CORRIDOR_END_TURN_SHA256}")
    # CLIKMENU.C F0366 admits the east side passage after the third
    # northbound corridor step. The empty party reaches (10,6) after
    # C162 Cancel, matching the original STX viewport and HUD exactly.
    side_corridor = capture_rgb(executable, media, scratch, 0,
                                cancel_route + ",up,wait20,turn-right,wait20" +
                                ",up,wait20" * 3 + ",turn-right,wait20,up,wait20",
                                "inactive")
    digest = hashlib.sha256(side_corridor).hexdigest()
    if digest != EXPECTED_CANCEL_SIDE_CORRIDOR_SHA256:
        raise AssertionError(
            f"Atari Cancel side corridor full RGB hash {digest} != Hatari "
            f"{EXPECTED_CANCEL_SIDE_CORRIDOR_SHA256}")
    # CLIKMENU.C F0366 continues through the east passage and turns south
    # before the party enters the east wing. The original STX frame at
    # (13,7) is the last verified full-frame match on this route.
    east_wing = cancel_route + ",up,wait20,turn-right,wait20" + \
        ",up,wait20" * 3 + ",turn-right,wait20,up,wait20" + \
        ",up,wait20" * 2 + ",turn-right,wait20,up,wait20" + \
        ",turn-left,wait20,up,wait20"
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, east_wing, "inactive")).hexdigest()
    if digest != EXPECTED_CANCEL_EAST_WING_STEP_1_SHA256:
        raise AssertionError(
            f"Atari Cancel east wing (13,7) full RGB hash {digest} != Hatari "
            f"{EXPECTED_CANCEL_EAST_WING_STEP_1_SHA256}")
    # DUNVIEW.C G0198 maps graphic 208's D3 ornament color 15 to index 2.
    # The next source step reaches (14,7), where the earlier wrong index 13
    # left 18 light-gray pixels in the right-hand cyan wall detail.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, east_wing + ",up,wait20",
        "inactive")).hexdigest()
    if digest != EXPECTED_CANCEL_EAST_WING_STEP_2_SHA256:
        raise AssertionError(
            f"Atari Cancel east wing (14,7) full RGB hash {digest} != Hatari "
            f"{EXPECTED_CANCEL_EAST_WING_STEP_2_SHA256}")
    # From (14,7), the empty party turns north, takes one step, then turns
    # east and crosses the illusion at (15,6). The authentic map-0 C05 door
    # at (18,6) has a button but ornament ordinal zero; this full-frame
    # checkpoint verifies its panel and switch, not a G0196 overlay.
    button_door = east_wing + ",up,wait20,turn-left,wait20,up,wait20" + \
        ",turn-right,wait20" + ",up,wait20" * 3
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, button_door,
        "inactive", "17,6,1")).hexdigest()
    if digest != EXPECTED_CANCEL_BUTTON_DOOR_SHA256:
        raise AssertionError(
            f"Atari Cancel button door (17,6) full RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_BUTTON_DOOR_SHA256}")
    # ReDMCSB CLIKVIEW.C F0377 returns from the front-door button branch
    # when G0411 LeaderIndex is -1. The empty party's click and blocked
    # forward command leave the door shut. Match the captured pointer at
    # source (167,82) after the click as well as the complete door raster.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0,
        button_door + ",click:501:246,wait64,up,wait20",
        "inactive", "17,6,1")).hexdigest()
    if digest != EXPECTED_CANCEL_BUTTON_REJECTED_SHA256:
        raise AssertionError(
            f"Atari empty-party door-button rejection RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_BUTTON_REJECTED_SHA256}")
    # With a leader, F0377 admits C05 and schedules F0268's door toggle.
    # Replay the same route after Mirror Resurrect. The stable open-door
    # frame and first step through the source door both match Hatari with
    # the pointer on its original button hotspot.
    resurrect_door = front_mirror + \
        ",click:336:240,wait20,click:360:345,wait20,move:453:456,wait20" + \
        button_door[len(cancel_route):]
    for label, script, party, expected in (
            ("open", resurrect_door + ",click:504:243,wait64",
             "17,6,1", EXPECTED_RESURRECT_BUTTON_OPEN_SHA256),
            ("forward", resurrect_door + ",click:504:243,wait64,up,wait20",
             "18,6,1", EXPECTED_RESURRECT_BUTTON_FORWARD_SHA256)):
        digest = hashlib.sha256(capture_rgb(
            executable, media, scratch, 0, script,
            "inactive", party)).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari Mirror Resurrect button door {label} RGB hash "
                f"{digest} != Hatari {expected}")
    # CLIKMENU.C F0366 admits a right turn and three southbound empty-party
    # steps. The original STX frame at (14,10) includes the complete HUD.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0,
        east_wing + ",up,wait20,turn-right,wait20" + ",up,wait20" * 3,
        "inactive")).hexdigest()
    if digest != EXPECTED_CANCEL_EAST_WING_SOUTH_SHA256:
        raise AssertionError(
            f"Atari Cancel south passage (14,10) full RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_EAST_WING_SOUTH_SHA256}")
    # CLIKMENU.C F0366:180 admits one further south step, a west turn and
    # step, then a south turn and step to (13,12) with an empty party.
    southwest = east_wing + ",up,wait20,turn-right,wait20" + \
        ",up,wait20" * 4 + ",turn-right,wait20,up,wait20" + \
        ",turn-left,wait20,up,wait20"
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, southwest, "inactive")).hexdigest()
    if digest != EXPECTED_CANCEL_EAST_WING_SOUTHWEST_SHA256:
        raise AssertionError(
            f"Atari Cancel southwest passage (13,12) full RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_EAST_WING_SOUTHWEST_SHA256}")
    # F0366:180 admits two more south steps to (13,14), then blocks forward
    # movement at the wall. The original STX frame is stable after both.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, southwest + ",up,wait20" * 4,
        "inactive")).hexdigest()
    if digest != EXPECTED_CANCEL_EAST_WING_SOUTH_END_SHA256:
        raise AssertionError(
            f"Atari Cancel south end (13,14) full RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_EAST_WING_SOUTH_END_SHA256}")
    # F0366:180 admits two west steps from (13,14) and blocks the third
    # at (11,14), preserving the same original STX wall frame.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0,
        southwest + ",up,wait20" * 2 + ",turn-right,wait20" +
        ",up,wait20" * 3, "inactive")).hexdigest()
    if digest != EXPECTED_CANCEL_SOUTH_WEST_END_SHA256:
        raise AssertionError(
            f"Atari Cancel west end (11,14) full RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_SOUTH_WEST_END_SHA256}")
    # Hatari RAM confirms each party pose below. CLIKMENU.C F0366:286-287
    # admits the fake wall at (8,14) because its imaginary bit is set.
    west_end = southwest + ",up,wait20" * 2 + ",turn-right,wait20" + \
        ",up,wait20" * 2
    north = west_end + ",turn-right,wait20,up,wait20"
    west = north + ",turn-left,wait20"
    west_corridor = west + ",up,wait20" * 3
    imaginary = west_corridor + ",turn-left,wait20,up,wait20"
    for label, script, party, expected in (
            ("north step", north, "11,13,0",
             EXPECTED_CANCEL_WEST_NORTH_STEP_SHA256),
            ("west turn", west, "11,13,3",
             EXPECTED_CANCEL_WEST_TURN_SHA256),
            ("west corridor", west_corridor, "8,13,3",
             EXPECTED_CANCEL_WEST_CORRIDOR_END_SHA256),
            ("imaginary wall", imaginary, "8,14,2",
             EXPECTED_CANCEL_IMAGINARY_WALL_SHA256),
            ("after imaginary wall", imaginary + ",up,wait20", "8,15,2",
             EXPECTED_CANCEL_AFTER_IMAGINARY_WALL_SHA256)):
        digest = hashlib.sha256(capture_rgb(
            executable, media, scratch, 0, script,
            "inactive", party)).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari Cancel {label} RGB hash {digest} "
                f"!= Hatari {expected}")
    # ReDMCSB CLIKMENU.C F0366 admits the same route with a recruited
    # champion. Original-STX Hatari RAM fixes both poses; the first frame
    # faces south at (8,15), and the right turn faces the C05 button door
    # at (7,15). ReDMCSB CLIKVIEW.C F0377:385 queues F0268's C10 door
    # toggle after the leader clicks its switch. Hatari's aligned pointer,
    # stable open-door frame and first step through also match completely.
    resurrect_west = front_mirror + \
        ",click:336:240,wait20,click:360:345,wait20,move:456:453,wait20" + \
        (imaginary + ",up,wait20")[len(cancel_route):]
    for label, script, party, expected in (
            ("approach", resurrect_west, "8,15,2",
             EXPECTED_RESURRECT_WEST_APPROACH_SHA256),
            ("closed button door", resurrect_west + ",turn-right,wait20",
             "8,15,3", EXPECTED_RESURRECT_WEST_BUTTON_CLOSED_SHA256),
            ("button hover", resurrect_west +
             ",turn-right,wait20,move:504:243,wait20", "8,15,3",
             EXPECTED_RESURRECT_WEST_BUTTON_HOVER_SHA256),
            ("open button door", resurrect_west +
             ",turn-right,wait20,click:504:243,wait64", "8,15,3",
             EXPECTED_RESURRECT_WEST_BUTTON_OPEN_SHA256),
            ("through button door", resurrect_west +
             ",turn-right,wait20,click:504:243,wait64,up,wait20", "7,15,3",
             EXPECTED_RESURRECT_WEST_BUTTON_FORWARD_SHA256)):
        digest = hashlib.sha256(capture_rgb(
            executable, media, scratch, 0, script,
            "inactive", party)).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari Resurrect west {label} RGB hash {digest} "
                f"!= Hatari {expected}")
    # ReDMCSB CLIKMENU.C F0364 enters the stair at (6,15), and
    # DUNGEON.C F0154/F0155 resolves its map-relative destination.
    # Hatari RAM confirms direction=3, x=5, y=12 after this step.
    # Map 1 has moving groups near the arrival, so its frame is not a
    # deterministic image checkpoint across independent game boots.
    capture_rgb(
        executable, media, scratch, 0,
        resurrect_west +
        ",turn-right,wait20,click:504:243,wait64,up,wait20,up,wait20",
        "inactive", "5,12,3", expected_map=1)
    # A second original portrait sensor is on the north wall at (10,7).
    # ReDMCSB CLIKMENU.C F0366 handles these turns and steps. Hatari RAM
    # confirms (10,8) facing north after recruiting the first champion;
    # the complete original-STX frame, including the second portrait and
    # pointer, is stable across independent boots.
    second_mirror = front_mirror + \
        ",click:336:240,wait20,click:360:345,wait20,move:456:453,wait20" + \
        ",turn-right,wait20,up,wait20,turn-right,wait20,up,wait20" + \
        ",turn-left,wait20"
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0, second_mirror,
        "inactive", "10,8,0")).hexdigest()
    if digest != "f070a8a4161978f80e9176e3232364d751336394e18cfbadb54d6d0f45eeb65d":
        raise AssertionError(
            f"Atari second Mirror approach RGB hash {digest} != Hatari frame")
    # F0280 admits Dema as candidate while F0456 hatches Toadrot's
    # existing spell controls. Only the independent cursor pose differs.
    second_candidate = capture_rgb(
        executable, media, scratch, 0,
        second_mirror + ",move:336:240,wait20,click:336:240,wait20",
        "inactive", "10,8,0")
    digest = masked_regions_sha256(second_candidate, (111, 81, 121, 102))
    if digest != "2ef7ab955e5e81ee1981cbe685840fc1c7868620aae553501426ded1406aaa75":
        raise AssertionError(
            f"Atari second Mirror candidate masked RGB hash {digest} "
            "!= Hatari frame")
    # F0282 C160 admits Dema and restores the live dungeon. Independent
    # pointer poses differ, while both complete game rasters match.
    second_resurrect = capture_rgb(
        executable, media, scratch, 0,
        second_mirror + ",move:336:240,wait20,click:336:240,wait20" +
        ",click:360:345,wait20", "inactive", "10,8,0")
    digest = masked_regions_sha256(second_resurrect, (119, 116, 135, 138))
    if digest != "b7530ef28c639ab813cba3483ca7d99e55b9e455fc22f21c5b08019b4b7996cd":
        raise AssertionError(
            f"Atari second Mirror Resurrect masked RGB hash {digest} "
            "!= Hatari frame")
    # CLIKMENU.C F0366 moves the two-champion party through the east
    # passage, then F0364 enters the west stair at (6,15). Hatari RAM
    # confirms each intermediate pose and the map-1 arrival (5,12) west.
    # Moving groups make this arrival raster time dependent, so check the
    # map and party pose rather than an independent-session image hash.
    second_to_stair = (
        ",turn-left,wait20,up,wait20,turn-right,wait20,up,wait20,up,wait20,turn-right,wait20"
        ",up,wait20,up,wait20,up,wait20,turn-right,wait20,up,wait20,turn-left,wait20"
        ",up,wait20,up,wait20,turn-right,wait20,up,wait20,up,wait20,up,wait20"
        ",up,wait20,turn-right,wait20,up,wait20,turn-left,wait20,up,wait20,up,wait20"
        ",up,wait20,turn-right,wait20,up,wait20,up,wait20,turn-right,wait20,up,wait20"
        ",turn-left,wait20,up,wait20,up,wait20,up,wait20,turn-left,wait20,up,wait20"
        ",up,wait20,turn-right,wait20"
        ",click:504:243,wait64,up,wait20,up,wait20")
    capture_rgb(executable, media, scratch, 0,
                second_mirror + ",move:336:240,wait20,click:336:240,wait20" +
                ",click:360:345,wait20" + second_to_stair,
                "inactive", "5,12,3", expected_map=1)
    # CLIKMENU.C F0366:312-317 rejects a forward step into a creature
    # group and schedules its adjacent-party reaction. Hatari RAM still
    # reads (5,12) west after the first command on map 1. This checks the
    # blocked position, while combat timing and damage remain open.
    capture_rgb(executable, media, scratch, 0,
                second_mirror + ",move:336:240,wait20,click:336:240,wait20" +
                ",click:360:345,wait20" + second_to_stair + ",up,wait20",
                "inactive", "5,12,3", expected_map=1)
    # F0366:180 admits a north turn and two steps to (11,12). The
    # boot-probe state distinguishes this from the same-looking south hall.
    digest = hashlib.sha256(capture_rgb(
        executable, media, scratch, 0,
        southwest + ",up,wait20" * 2 + ",turn-right,wait20" +
        ",up,wait20" * 3 + ",turn-right,wait20" +
        ",up,wait20" * 2, "inactive", "11,12,0")).hexdigest()
    if digest != EXPECTED_CANCEL_EAST_WING_SOUTH_END_SHA256:
        raise AssertionError(
            f"Atari Cancel north passage (11,12) full RGB hash {digest} "
            f"!= Hatari {EXPECTED_CANCEL_EAST_WING_SOUTH_END_SHA256}")
    # F0282 C162 resets the candidate ordinal, so clicking the mirror again
    # must restore the same C040 panel and disabled HUD, with no stale party.
    reopened = capture_rgb(executable, media, scratch, 0,
                           front_mirror + ",click:336:240,wait20,click:480:450,wait20,click:336:240,wait20",
                           "inactive")
    digest = hashlib.sha256(reopened).hexdigest()
    if digest != EXPECTED_CANDIDATE_FULL_SHA256:
        raise AssertionError(
            f"Atari candidate after Cancel full RGB hash {digest} != Hatari "
            f"{EXPECTED_CANDIDATE_FULL_SHA256}")
    # COMMAND.C C160 accepts the left panel choice. The original Hatari
    # capture waits for mouse-button release before the next click.
    resurrect_script = front_mirror + ",click:336:240,wait20,click:360:345,wait20"
    resurrected = capture_rgb(executable, media, scratch, 0,
                              resurrect_script, "inactive")
    digest = hashlib.sha256(resurrected).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"Atari resurrected RGB hash {digest} != Hatari {EXPECTED_RESURRECT_SHA256}")
    # COMMAND.C G0459 maps ST numeric pad 4 to a left turn. The first
    # forward step opens the adjacent wall view; the next four are blocked.
    left = capture_rgb(executable, media, scratch, 0,
                       resurrect_script + ",turn-left,wait20", "inactive")
    digest = hashlib.sha256(left).hexdigest()
    if digest != EXPECTED_RESURRECT_LEFT_TURN_SHA256:
        raise AssertionError(
            f"Atari resurrected left turn {digest} != Hatari "
            f"{EXPECTED_RESURRECT_LEFT_TURN_SHA256}")
    left_blocked = capture_rgb(
        executable, media, scratch, 0,
        resurrect_script + ",turn-left,wait20" + ",up,wait20" * 5,
        "inactive")
    digest = hashlib.sha256(left_blocked).hexdigest()
    if digest != EXPECTED_RESURRECT_LEFT_FORWARD_SHA256:
        raise AssertionError(
            f"Atari resurrected left corridor {digest} != Hatari "
            f"{EXPECTED_RESURRECT_LEFT_FORWARD_SHA256}")
    # COMMAND.C F0380 C147/C148 selects the frozen input list and restores
    # the normal one on a second Escape. Hatari uses the arrow while frozen.
    frozen = capture_rgb(executable, media, scratch, 0,
                         resurrect_script + ",key:escape,wait20", "inactive")
    digest = hashlib.sha256(frozen).hexdigest()
    if digest != EXPECTED_RESURRECT_FROZEN_SHA256:
        raise AssertionError(
            f"Atari frozen RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_FROZEN_SHA256}")
    unfrozen = capture_rgb(
        executable, media, scratch, 0,
        resurrect_script + ",key:escape,wait20,key:escape,wait20", "inactive")
    digest = hashlib.sha256(unfrozen).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"Atari unfrozen RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_SHA256}")
    # COMMAND.C F0380 rejects F2 when only champion 0 is in the party.
    # Hatari leaves this closed dungeon frame unchanged.
    absent_champion = capture_rgb(executable, media, scratch, 0,
                                  resurrect_script + ",key:f2,wait20", "inactive")
    digest = hashlib.sha256(absent_champion).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"Atari absent-champion F2 full RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_SHA256}")
    # CHAMDRAW.C F0292 clears the selected C151 status box before F0354
    # restores its portrait. Hatari's inventory differs from this native
    # capture only at the two Food/Water bar tips because the sessions do
    # not share a proved RNG state. Mask those 10x32 pixels, not the HUD.
    inventory = capture_rgb(executable, media, scratch, 0,
                            resurrect_script + ",key:f1,wait20", "inactive")
    digest = masked_regions_sha256(inventory, (192, 102, 202, 134))
    if digest != EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256:
        raise AssertionError(
            f"Atari inventory outside Food/Water bar tips {digest} != Hatari "
            f"{EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256}")
    # COMMAND.C C147 preserves the chosen inventory panel while freezing.
    # With bars covered by the frozen viewport, Hatari's full frame matches.
    inventory_frozen = capture_rgb(
        executable, media, scratch, 0,
        resurrect_script + ",key:f1,wait20,key:escape,wait20", "inactive")
    digest = hashlib.sha256(inventory_frozen).hexdigest()
    if digest != EXPECTED_RESURRECT_INVENTORY_FROZEN_SHA256:
        raise AssertionError(
            f"Atari frozen inventory RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_INVENTORY_FROZEN_SHA256}")
    inventory_unfrozen = capture_rgb(
        executable, media, scratch, 0,
        resurrect_script + ",key:f1,wait20,key:escape,wait20,key:escape,wait20",
        "inactive")
    digest = masked_regions_sha256(inventory_unfrozen, (192, 102, 202, 134))
    if digest != EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256:
        raise AssertionError(
            f"Atari unfrozen inventory outside bar tips {digest} != Hatari "
            f"{EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256}")
    # F2 also leaves champion 0's open inventory selected. Hatari's bar
    # tip advances between captures; compare the established bounded area.
    absent_champion_open = capture_rgb(
        executable, media, scratch, 0,
        resurrect_script + ",key:f1,wait20,key:f2,wait20", "inactive")
    digest = masked_regions_sha256(absent_champion_open, (192, 102, 202, 134))
    if digest != EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256:
        raise AssertionError(
            f"Atari absent-champion F2 inventory hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_INVENTORY_MASKED_SHA256}")
    # A second F1 closes the inventory. Hatari returns to the exact first
    # Resurrect frame, including the dungeon viewport and status box.
    inventory_closed = capture_rgb(executable, media, scratch, 0,
                                   resurrect_script + ",key:f1,wait20,key:f1,wait20",
                                   "inactive")
    digest = hashlib.sha256(inventory_closed).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"Atari inventory close full RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_SHA256}")
    # COMMAND.C F0380:2344-2352 closes inventory and switches to the C146
    # wake input list. The original resting frame uses the arrow pointer.
    rest = capture_rgb(executable, media, scratch, 0,
                       resurrect_script + ",key:f1,wait20,click:588:120,wait20,move:585:120,wait20",
                       "inactive")
    digest = hashlib.sha256(rest).hexdigest()
    if digest != EXPECTED_RESURRECT_REST_SHA256:
        raise AssertionError(
            f"Atari resting full RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_REST_SHA256}")
    # COMMAND.C G0450 C146 wakes on a viewport click and restores the
    # dungeon hand pointer at this original Atari hotspot.
    awake = capture_rgb(executable, media, scratch, 0,
                        resurrect_script + ",key:f1,wait20,click:588:120,wait20,move:585:120,wait20,click:588:120,wait20,move:585:120,wait20",
                        "inactive")
    digest = hashlib.sha256(awake).hexdigest()
    if digest != EXPECTED_RESURRECT_WAKE_SHA256:
        raise AssertionError(
            f"Atari wake full RGB hash {digest} != Hatari "
            f"{EXPECTED_RESURRECT_WAKE_SHA256}")
    # The front mirror blocks F0366's forward move. G0459's right turn
    # then changes the live dungeon view with the new champion present.
    blocked = capture_rgb(executable, media, scratch, 0,
                          resurrect_script + ",up,wait20", "inactive")
    digest = hashlib.sha256(blocked).hexdigest()
    if digest != EXPECTED_RESURRECT_SHA256:
        raise AssertionError(
            f"Atari blocked post-resurrection move {digest} != Hatari {EXPECTED_RESURRECT_SHA256}")
    turned = capture_rgb(executable, media, scratch, 0,
                         resurrect_script + ",up,wait20,turn-right,wait20", "inactive")
    digest = hashlib.sha256(turned).hexdigest()
    if digest != EXPECTED_RESURRECT_RIGHT_TURN_SHA256:
        raise AssertionError(
            f"Atari post-resurrection right turn {digest} != Hatari "
            f"{EXPECTED_RESURRECT_RIGHT_TURN_SHA256}")
    corridor = capture_rgb(executable, media, scratch, 0,
                           resurrect_script + ",up,wait20,turn-right,wait20,up,wait20",
                           "inactive")
    digest = hashlib.sha256(corridor).hexdigest()
    if digest != EXPECTED_RESURRECT_CORRIDOR_SHA256:
        raise AssertionError(
            f"Atari post-resurrection corridor step {digest} != Hatari "
            f"{EXPECTED_RESURRECT_CORRIDOR_SHA256}")
    # COMMAND.C G0459 dispatches each forward input through F0366. Four
    # further original Hatari corridor steps match the native frames; keep
    # the farthest one as a regression for the later wall composition.
    farther = capture_rgb(executable, media, scratch, 0,
                          resurrect_script + ",up,wait20,turn-right,wait20" +
                          ",up,wait20" * 5, "inactive")
    digest = hashlib.sha256(farther).hexdigest()
    if digest != EXPECTED_RESURRECT_CORRIDOR_STEP_5_SHA256:
        raise AssertionError(
            f"Atari post-resurrection corridor step 5 {digest} != Hatari "
            f"{EXPECTED_RESURRECT_CORRIDOR_STEP_5_SHA256}")
    # REVIVE.C F0281 presents C027 and clears the old name/title. The
    # Move the native pointer to the original Atari hotspot before checking
    # the complete stable frame, including the C027 cursor and hand pointer.
    rename = capture_rgb(executable, media, scratch, 0,
                         front_mirror + ",click:336:240,wait20,click:570:345,wait100,move:570:333,wait20",
                         "inactive")
    digest = hashlib.sha256(rename).hexdigest()
    if digest != EXPECTED_REINCARNATE_RENAME_FULL_SHA256:
        raise AssertionError(
            f"Atari rename full RGB hash {digest} != Hatari "
            f"{EXPECTED_REINCARNATE_RENAME_FULL_SHA256}")
    # F0281 accepts A from either the original Atari keyboard or the
    # on-screen C027 key. Restore the original pointer hotspot after that
    # click to compare its glyph and cursor cell in the full frame.
    renamed = capture_rgb(executable, media, scratch, 0,
                          front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,move:570:333,wait20",
                          "inactive")
    digest = hashlib.sha256(renamed).hexdigest()
    if digest != EXPECTED_RENAME_A_FULL_SHA256:
        raise AssertionError(
            f"Atari rename A full RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_A_FULL_SHA256}")
    # Hatari's ST scancode 30 produces A in C027. A physical SDL key also
    # emits text input; Phase A replays both events through the C027 host
    # consumers rather than treating keydown itself as a printable glyph.
    typed_a = capture_rgb(executable, media, scratch, 0,
                          front_mirror + ",click:336:240,wait20,click:570:345,wait100,key:a,text:A,wait20,move:570:333,wait20",
                          "inactive")
    digest = hashlib.sha256(typed_a).hexdigest()
    if digest != EXPECTED_RENAME_A_FULL_SHA256:
        raise AssertionError(
            f"Atari typed A full RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_A_FULL_SHA256}")
    # REVIVE.C F0281:529-530 moves to title immediately after the seventh
    # name character. The stable original capture includes that new cursor.
    full_name = capture_rgb(executable, media, scratch, 0,
                            front_mirror + ",click:336:240,wait20,click:570:345,wait100" +
                            ",click:321:348,wait20" * 7 +
                            ",move:570:333,wait20", "inactive")
    digest = hashlib.sha256(full_name).hexdigest()
    if digest != EXPECTED_RENAME_SEVEN_A_FULL_SHA256:
        raise AssertionError(
            f"Atari seven-character name full RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_SEVEN_A_FULL_SHA256}")
    # REVIVE.C F0281:427,521 limits the title to 19 characters. The
    # eighth overall A starts that field; the 27th overall A is rejected.
    for count, expected in (
            (8, EXPECTED_RENAME_TITLE_FIRST_A_FULL_SHA256),
            (26, EXPECTED_RENAME_TITLE_FULL_SHA256),
            (27, EXPECTED_RENAME_TITLE_FULL_SHA256)):
        titled_name = capture_rgb(executable, media, scratch, 0,
                                  front_mirror + ",click:336:240,wait20,click:570:345,wait100" +
                                  ",click:321:348,wait20" * count +
                                  ",move:570:333,wait20", "inactive")
        digest = hashlib.sha256(titled_name).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari name/title character {count} full RGB hash "
                f"{digest} != Hatari {expected}")
    # F0281 Return advances from a nonempty name to the empty title field.
    title_started = capture_rgb(executable, media, scratch, 0,
                                front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,key:return,wait20,move:570:333,wait20",
                                "inactive")
    digest = hashlib.sha256(title_started).hexdigest()
    if digest != EXPECTED_RENAME_TITLE_ERASED_FULL_SHA256:
        raise AssertionError(
            f"Atari empty title full RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_TITLE_ERASED_FULL_SHA256}")
    # F0281 advances the name cursor for T, then Backspace erases it.
    # Original Hatari used ST scancodes 20 and 14; the native surface
    # exercises the corresponding on-screen C027 controls.
    rename_at_script = front_mirror + \
        ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,click:570:390,wait20"
    rename_at = capture_rgb(executable, media, scratch, 0,
                            rename_at_script, "inactive")
    digest = masked_regions_sha256(rename_at, (184, 107, 206, 149))
    if digest != EXPECTED_RENAME_AT_MASKED_SHA256:
        raise AssertionError(
            f"Atari rename AT RGB hash outside pointers {digest} != Hatari "
            f"{EXPECTED_RENAME_AT_MASKED_SHA256}")
    erased = capture_rgb(executable, media, scratch, 0,
                         rename_at_script + ",click:390:450,wait20", "inactive")
    digest = masked_regions_sha256(erased, (184, 107, 206, 149),
                                   (125, 145, 145, 169))
    if digest != EXPECTED_RENAME_BACKSPACE_MASKED_SHA256:
        raise AssertionError(
            f"Atari rename Backspace RGB hash outside pointers {digest} != Hatari "
            f"{EXPECTED_RENAME_BACKSPACE_MASKED_SHA256}")
    # F0281 accepts a physical Backspace as well as C027's on-screen
    # Backspace. Both routes erase T and reproduce the Hatari surface.
    keyed_erased = capture_rgb(executable, media, scratch, 0,
                               rename_at_script + ",key:backspace,wait20", "inactive")
    digest = masked_regions_sha256(keyed_erased, (184, 107, 206, 149),
                                   (125, 145, 145, 169))
    if digest != EXPECTED_RENAME_BACKSPACE_MASKED_SHA256:
        raise AssertionError(
            f"Atari keyed Backspace RGB hash outside pointers {digest} != Hatari "
            f"{EXPECTED_RENAME_BACKSPACE_MASKED_SHA256}")
    # REVIVE.C F0281:622-624 rejects OK while the name is empty. Hatari's
    # pointer is over the OK button, and the complete C027 frame remains.
    # COMMAND.C G2046 replaces the normal key list during F0281, so Escape
    # has no C147 freeze binding until the editor closes.
    rename_escape = capture_rgb(
        executable, media, scratch, 0,
        front_mirror + ",click:336:240,wait20,click:570:345,wait100,key:escape,wait20",
        "inactive")
    digest = hashlib.sha256(rename_escape).hexdigest()
    if digest != EXPECTED_RENAME_ESCAPE_IGNORED_FULL_SHA256:
        raise AssertionError(
            f"Atari C027 Escape RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_ESCAPE_IGNORED_FULL_SHA256}")
    empty_ok = capture_rgb(executable, media, scratch, 0,
                           front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:630:450,wait20",
                           "inactive")
    digest = hashlib.sha256(empty_ok).hexdigest()
    if digest != EXPECTED_RENAME_EMPTY_OK_FULL_SHA256:
        raise AssertionError(
            f"Atari empty-name OK RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_EMPTY_OK_FULL_SHA256}")
    # REVIVE.C F0281 accepts OK once the name is nonempty. The original
    # Atari and native hand pointers land a few pixels apart after the
    # panel closes; the remaining dungeon and champion HUD must match.
    accepted = capture_rgb(executable, media, scratch, 0,
                           front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,click:615:450,wait50",
                           "inactive")
    digest = masked_regions_sha256(accepted, (200, 145, 223, 169))
    if digest != EXPECTED_RENAME_OK_MASKED_SHA256:
        raise AssertionError(
            f"Atari rename OK RGB hash outside pointer {digest} != Hatari "
            f"{EXPECTED_RENAME_OK_MASKED_SHA256}")
    # F0281 moves from name to title on Return. The original captured
    # Atari Return and T scancodes; the native path clicks the matching
    # C027 title control and T key. Move the native pointer to the
    # captured Atari hotspot for an exact full-frame comparison.
    titled = capture_rgb(executable, media, scratch, 0,
                         front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,click:630:390,wait20,click:570:390,wait20,move:570:333,wait20",
                         "inactive")
    digest = hashlib.sha256(titled).hexdigest()
    if digest != EXPECTED_RENAME_TITLE_T_FULL_SHA256:
        raise AssertionError(
            f"Atari rename title full RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_TITLE_T_FULL_SHA256}")
    # The boot-probe Return token must follow the same F0281 name-to-title
    # transition as live SDL keydown and the C027 on-screen Return button.
    keyed_title = capture_rgb(executable, media, scratch, 0,
                              front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,key:return,wait20,click:570:390,wait20,move:570:333,wait20",
                              "inactive")
    digest = hashlib.sha256(keyed_title).hexdigest()
    if digest != EXPECTED_RENAME_TITLE_T_FULL_SHA256:
        raise AssertionError(
            f"Atari keyed rename title full RGB hash {digest} != Hatari "
            f"{EXPECTED_RENAME_TITLE_T_FULL_SHA256}")
    # REVIVE.C F0281:535-545 ignores Return while editing the title.
    # Stable Hatari frames before and after that press matched all 64,000
    # pixels, so the original-media frame must remain unchanged here.
    title_return = capture_rgb(executable, media, scratch, 0,
                               front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,key:return,wait20,click:570:390,wait20,key:return,wait20,move:570:333,wait20",
                               "inactive")
    digest = hashlib.sha256(title_return).hexdigest()
    if digest != EXPECTED_RENAME_TITLE_T_FULL_SHA256:
        raise AssertionError(
            f"Atari title Return changed the C027 frame {digest} != Hatari "
            f"{EXPECTED_RENAME_TITLE_T_FULL_SHA256}")
    # REVIVE.C F0281:549-567 erases the title's T, then a second
    # Backspace returns to the name and erases its final A. Stable Hatari
    # frames match both states with the pointer at the captured hotspot.
    for count, expected in (
            (1, EXPECTED_RENAME_TITLE_ERASED_FULL_SHA256),
            (2, EXPECTED_RENAME_NAME_ERASED_FULL_SHA256)):
        erased = capture_rgb(executable, media, scratch, 0,
                             front_mirror + ",click:336:240,wait20,click:570:345,wait100,click:321:348,wait20,key:return,wait20,click:570:390,wait20" +
                             ",key:backspace,wait20" * count +
                             ",move:570:333,wait20", "inactive")
        digest = hashlib.sha256(erased).hexdigest()
        if digest != expected:
            raise AssertionError(
                f"Atari title Backspace {count} full RGB hash "
                f"{digest} != Hatari {expected}")
    print("Atari Entrance and Mirror choice frames match Hatari")
    return 0


if __name__ == "__main__":
    sys.exit(main())
