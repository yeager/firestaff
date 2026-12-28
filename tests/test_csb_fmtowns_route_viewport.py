#!/usr/bin/env python3
"""Compare bounded runtime commands with F31E and F31J Tsugaru captures."""

import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    probe, work_dir = sys.argv[1:]
    data = os.environ.get("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR")
    if not data or not Path(data).exists():
        return 77
    # Ten forward clicks reach the wall. The following turns and eastward
    # step were captured in Tsugaru with the paused RAM pose checked.
    cases = (
        ("R", (9, 10, 3), "666d3a2c14f142a1c5bdc07d72c813e1a7686d67d3097e9bd64e0b480ebcaee0"),
        ("RL", (9, 10, 2), "ae60d8b691e2b69234387cee81684fb48ba47d6469e79d9f02413797992d46a5"),
        ("RLL", (9, 10, 1), "b16e65a12ad72979931dc68345ee0c7f3d1963b33a1cd505047b3589988719b5"),
        ("RLLF", (10, 10, 1), "0886e4edbcb78786fc7904b8109fe710d0abdab2a95e03bba14d90628c5142dd"),
        ("RLLFB", (9, 10, 1), "b16e65a12ad72979931dc68345ee0c7f3d1963b33a1cd505047b3589988719b5"),
        ("RLLFBl", (9, 9, 1), "de2f094875984069f7e43775b1f2be03e0a09dcf732b344b4415712d8627ce91"),
        ("RLLFBlr", (9, 10, 1), "b16e65a12ad72979931dc68345ee0c7f3d1963b33a1cd505047b3589988719b5"),
    )
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        for i, (suffix, (x, y, direction), digest) in enumerate(cases):
            output = Path(directory) / f"route-{i}.raw"
            command = [probe, "en", data, "--route", str(output), "F" * 10 + suffix]
            run = subprocess.run(command, capture_output=True, text=True, check=True)
            if run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}":
                raise AssertionError(f"Unexpected route pose: {run.stdout!r}")
            raster = output.read_bytes()
            if len(raster) != 224 * 136 or hashlib.sha256(raster).hexdigest() != digest:
                raise AssertionError(f"F31E route {suffix} raster changed")
        # F31J was independently driven through these moves in Tsugaru.
        # Paused RAM confirmed the poses and LIGHT0 capture comparison
        # matched every native viewport pixel. Unlike camera overrides,
        # these commands also exercise the runtime movement and turns.
        japanese_routes = (
            ("F", (9, 1, 2), "9f3035ee69a923180c7f6a500680d09c66cd1fcb420410f08fd223998f55a429"),
            ("FF", (9, 2, 2), "f924fcd108e00c88bf31a7089695e23fc6a719650a26962937ef427642bd1364"),
            ("FFR", (9, 2, 3), "cdcf2eca1a2db0ba98fded3ea1533972d43894a81968517cd030248f884853c4"),
            ("FFRF", (8, 2, 3), "a9f1468daf8b1e71d6b82134d5f3d69b596163ea0e4682ee8377f8374ea00f7b"),
            ("FFRFR", (8, 2, 0), "4fe625e9ef86a9de8ae651e700547e9ac05a943db15cb2a7f904fd4fa0edf68e"),
        )
        for i, (commands, (x, y, direction), digest) in enumerate(japanese_routes):
            output = Path(directory) / f"japanese-route-{i}.raw"
            run = subprocess.run([probe, "ja", data, "--route", str(output), commands],
                                 capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J route {commands} raster changed")
        # Both editions were independently captured along this longer route
        # across the prison and back through the western corridor. Their
        # representative indexed viewports match despite different layouts.
        extended_route = "FFFFFFLFFFRFLFFRFFFFRFLFFFRFF"
        later_frames = (
            (8, (10, 6, 1), "032c8da18720454a5ea909d097e5b19f4ee0bbf1a11e95208d4f0ab50735a804"),
            (10, (12, 6, 1), "d0f16c11d200b6f3f768547cf1adfc5fcca6eec71d6a6a90b6a9fb9611c18da8"),
            (13, (12, 7, 1), "e1c133e811386e6c453a8aa609cdac8637047c90fb50fb2357800bc4c1ff54c6"),
            (15, (14, 7, 1), "d26ee45af29a030cb0d3fc131b1bb93aaa8bd2c418516182bc9306982a328169"),
            (16, (14, 7, 2), "f70ce2d46404f87f81ee35aec732c7b5d458f8da02ff062910e40a52eadd9956"),
            (19, (14, 10, 2), "caa1fa8440901f1f56addaa0b3c5ca80d9e8184d235a2a9f64a45a0301cf2582"),
            (21, (14, 11, 3), "71fef43011adf67acc70efd7af5127ce70abc922eec8c570a47f7478b4f4276f"),
            (24, (13, 12, 2), "1ce7b5ffef1593d367fe321a27ce47306950fddaf294b6869fbe44bfa0a0a9fa"),
            (27, (13, 14, 3), "8157248d876c5f92033518aeb6c39396f5c939c98befa80757e7e3559af59cbf"),
            (29, (11, 14, 3), "13b3a198e7db339b0b96b82392f8abe14b828781e6c88666fb3a341f95932f58"),
        )
        for language in ("en", "ja"):
            for step, (x, y, direction), digest in later_frames:
                output = Path(directory) / f"{language}-later-{step}.raw"
                run = subprocess.run(
                    [probe, language, data, "--route", str(output), extended_route[:step]],
                    capture_output=True, text=True, check=True)
                raster = output.read_bytes()
                if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                        len(raster) != 224 * 136 or max(raster) > 15 or
                        hashlib.sha256(raster).hexdigest() != digest):
                    raise AssertionError(f"{language} extended route step {step} changed")
        # A separate F31J Tsugaru run turned toward the closed fakewall
        # after reaching the eastern corridor. RAM confirmed each pose.
        for suffix, (x, y, direction), digest in (
            ("L", (14, 7, 0), "ead5092fd385437720997542d2272c6fe539c051ab0bba05fca54a1b7ca797ef"),
            ("LF", (14, 6, 0), "920ecbcc71cafec9c1a1fae5fbed0b63a8eaf49c6beb147c509f8fa82ccd5724"),
            ("LFR", (14, 6, 1), "3e2dfbbbf2d60f5ecd6e0251eb2685cf83ce4a1630e34b0e6a32437aa8355e66"),
        ):
            output = Path(directory) / f"japanese-fakewall-{suffix}.raw"
            commands = "FFFFFFLFFFRFLFF" + suffix
            run = subprocess.run([probe, "ja", data, "--route", str(output), commands],
                                 capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J fakewall route {suffix} changed")
        # CLIKMENU.C F0366:287-290 permits an IMAGINARY fakewall
        # even while its OPEN bit is clear. Both Tsugaru editions crossed
        # the visually closed wall at (15,6), facing east.
        for language in ("en", "ja"):
            output = Path(directory) / f"{language}-imaginary-wall.raw"
            run = subprocess.run(
                [probe, language, data, "--route", str(output), "FFFFFFLFFFRFLFFLFRF"],
                capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != "level=0 x=15 y=6 direction=1" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() !=
                    "d8cee0bf3abf9535af2cee160af7bb63f07b59d2c5b5a997aa9a6d93f2172674"):
                raise AssertionError(f"{language} imaginary fakewall traversal changed")
        # F31J continues through the imaginary wall into the eastern
        # corridor. A turn south faces a solid wall at (16,7). Tsugaru
        # retained (16,6,S) after the blocked forward input.
        traversal = "FFFFFFLFFFRFLFFLFRFFR"
        for step, pose, digest in (
            (20, (16, 6, 1), "bec9374fcc868c72ad7a53d1a73e5f2da2f21aafa22f9b5a7e208548aad5afa6"),
            (21, (16, 6, 2), "653d2d4afe6979be03db579b09940f395ac3d4c51a1f4a69849d0d189a7f19d5"),
        ):
            output = Path(directory) / f"japanese-traverse-{step}.raw"
            run = subprocess.run(
                [probe, "ja", data, "--route", str(output), traversal[:step]],
                capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            x, y, direction = pose
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J eastern corridor step {step} changed")
        blocked = Path(directory) / "japanese-solid-wall.raw"
        run = subprocess.run([probe, "ja", data, "--route", str(blocked), traversal + "F"],
                             capture_output=True)
        if run.returncode == 0 or blocked.exists():
            raise AssertionError("F31J solid wall accepted forward traversal")
        # F31J Tsugaru reaches the portcullis at (18,6) after crossing
        # the imaginary wall. The next forward input leaves the party
        # at (17,6,E), consistent with F0366's closed-door gate.
        door_route = "FFFFFFLFFFRFLFFLFRFFF"
        door = Path(directory) / "japanese-door-approach.raw"
        run = subprocess.run([probe, "ja", data, "--route", str(door), door_route],
                             capture_output=True, text=True, check=True)
        raster = door.read_bytes()
        if (run.stdout.strip() != "level=0 x=17 y=6 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "b913ddbf611fc0a82553be55316138a56147ec83e2871054eea24d1f341cf354"):
            raise AssertionError("F31J portcullis approach changed")
        blocked = Path(directory) / "japanese-closed-door.raw"
        run = subprocess.run([probe, "ja", data, "--route", str(blocked), door_route + "F"],
                             capture_output=True)
        if run.returncode == 0 or blocked.exists():
            raise AssertionError("F31J closed portcullis accepted forward traversal")
        # A separate F31J Tsugaru walk turns north at (11,6), then
        # approaches the upper stair corridor from the west. Each command
        # prefix below matches a paused RAM pose and full LIGHT0 viewport.
        upper_route = "FFFFFFLFFLFFFRFFFFF"
        for step, (x, y, direction), digest in (
            (14, (11, 3, 1), "0257cd6c0f382b872bc973827687b55039765125c90ef3069631b65c55e89361"),
            (15, (12, 3, 1), "727cd44753c2a5e244fdc83e02cac29d9285a57fbc2264940cdfa796fd8366d7"),
            (16, (13, 3, 1), "82278c18b51235052ad859034b48f10e5e2ba37339609fed7cdbd1cdca83c909"),
            (17, (14, 3, 1), "578f06742493f6bc033da99845c2f3c867474a0e97a0c21990e2ed53d4473ccc"),
            (18, (15, 3, 1), "0886e4edbcb78786fc7904b8109fe710d0abdab2a95e03bba14d90628c5142dd"),
            (19, (16, 3, 1), "653d2d4afe6979be03db579b09940f395ac3d4c51a1f4a69849d0d189a7f19d5"),
        ):
            output = Path(directory) / f"japanese-upper-{step}.raw"
            run = subprocess.run(
                [probe, "ja", data, "--route", str(output), upper_route[:step]],
                capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J upper corridor route step {step} changed")
        # A separate F31J walk continues north through the upper corridor
        # and turns east. Check the actual movement prefixes against the
        # paused Tsugaru poses and LIGHT0 viewport captures.
        north_route = "FFFFFFLFFLFFFRFFFLFFRFF"
        for step, (x, y, direction), digest in (
            (19, (14, 2, 0), "ac52a863398964f6c068c9d8660078b5b630b65f8baf035159d7c240c0137561"),
            (20, (14, 1, 0), "4d4b5ade3209c12bf92308b410f4c9d9b5a0d9539e82f16d93baddd48420c960"),
            (21, (14, 1, 1), "80cccfb9e73f7c9117a5c7d1b6fd3a2cab39761c0a959c772fae0f212bcf0060"),
            (22, (15, 1, 1), "b5587e0beea50f9d39d17e1c3c01f525a6e2db4f7615fe6e30d26859c642db89"),
            (23, (16, 1, 1), "666d3a2c14f142a1c5bdc07d72c813e1a7686d67d3097e9bd64e0b480ebcaee0"),
        ):
            output = Path(directory) / f"japanese-north-route-{step}.raw"
            run = subprocess.run(
                [probe, "ja", data, "--route", str(output), north_route[:step]],
                capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J north corridor route step {step} changed")
        # Both editions were captured in Tsugaru during lateral and
        # backward movement from the open corridor. These commands
        # exercise different runtime branches with an east-facing camera.
        strafe_frames = (
            ("r", (12, 7, 1), "e1c133e811386e6c453a8aa609cdac8637047c90fb50fb2357800bc4c1ff54c6"),
            ("rl", (12, 6, 1), "d0f16c11d200b6f3f768547cf1adfc5fcca6eec71d6a6a90b6a9fb9611c18da8"),
            ("rlB", (11, 6, 1), "5f949207ffa5e8227ae6855069ba671aeceb66ce7d78d373e6252624dc10263d"),
            ("rlBF", (12, 6, 1), "d0f16c11d200b6f3f768547cf1adfc5fcca6eec71d6a6a90b6a9fb9611c18da8"),
        )
        for language in ("en", "ja"):
            for suffix, (x, y, direction), digest in strafe_frames:
                output = Path(directory) / f"{language}-strafe-{suffix}.raw"
                commands = "FFFFFFLFFF" + suffix
                run = subprocess.run([probe, language, data, "--route", str(output), commands],
                                     capture_output=True, text=True, check=True)
                raster = output.read_bytes()
                if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                        len(raster) != 224 * 136 or max(raster) > 15 or
                        hashlib.sha256(raster).hexdigest() != digest):
                    raise AssertionError(f"{language} lateral/backward route {suffix} changed")
        # A separate F31J saved-game Tsugaru route exposes stair and wall
        # views on map 0. Its viewport matches the original new-game map at
        # these poses with the live page-1 palette. These camera overrides
        # verify static raster composition only, not saved-game simulation.
        japanese_stair_poses = (
            ((13, 13, 1), "e4d33709909de6cb5be9ba1bf87ed70a65cffad38a35d3453d63335beba12615"),
            ((13, 12, 3), "88ebf632da8dcd8ba8623ca17d32950c8514d1063db704e402a9a2b26151a401"),
            ((11, 12, 2), "f55462837ccd7afc88cf5fd2f7c434159962e1e2aa3d1d561e9a8ec1ab007105"),
            ((11, 13, 2), "060fa2af36473c85aa61b57bbf83a6698ed265dc336663a1eb1e0779b0e3625a"),
            ((10, 13, 3), "b2010eb10e2919fc1dbbba2f7de9c9cf47741fec263088cf7a40ccd87cda4c7a"),
            ((9, 13, 0), "45d9c7321f378c15395e916755f94eb5367c62a4612f985889e89ad9c78a44be"),
            ((8, 13, 3), "666d3a2c14f142a1c5bdc07d72c813e1a7686d67d3097e9bd64e0b480ebcaee0"),
        )
        for i, ((x, y, direction), digest) in enumerate(japanese_stair_poses):
            output = Path(directory) / f"japanese-stair-{i}.raw"
            run = subprocess.run(
                [probe, "ja", data, "--new-game", str(output),
                 str(x), str(y), str(direction)], capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J stair pose {(x, y, direction)} changed")
        # Separate saved-game captures follow the northern corridor,
        # southern turn and ornament wall. At these poses the original new-game map
        # matches the captures with the live page-1 palette. This checks
        # static viewport composition without claiming saved-state replay.
        japanese_saved_poses = (
            ((13, 11, 0), "13b3a198e7db339b0b96b82392f8abe14b828781e6c88666fb3a341f95932f58"),
            ((14, 11, 0), "b02c106f25cf30e834d67200978b7d188d1b46d0a3483f29585314ddcff774c0"),
            ((14, 9, 0), "74f088debfeb6915efb793a65a244064d9146206b6f763b050c8665e78bbf6a3"),
            ((14, 7, 0), "ead5092fd385437720997542d2272c6fe539c051ab0bba05fca54a1b7ca797ef"),
            ((14, 5, 0), "270a95887012f59395e87003b12d4c7f7a7d64c2147afd33b78f0f59a77d5fa0"),
            ((14, 3, 0), "80c4635b3c13303cf9d50197b5ebc3c92fb99c1d0d1d0846bf92e1ebe662dafa"),
            ((14, 1, 1), "80cccfb9e73f7c9117a5c7d1b6fd3a2cab39761c0a959c772fae0f212bcf0060"),
            ((15, 1, 0), "5aef71518ba6742b96cdecdcb723dc0f2f50830c4c7e651dc18c91ae33cd4d0e"),
            ((13, 13, 2), "a5b37028236b7c5767e1543abc8f5cfd9150cbf499d986b17db1a517eb3a9e73"),
            ((13, 14, 2), "4d4b5ade3209c12bf92308b410f4c9d9b5a0d9539e82f16d93baddd48420c960"),
            ((12, 14, 2), "a915d288b86916ef5af69d89ec39d456cdffd6653ccf57a49ac8bc2afbebe160"),
            ((15, 13, 0), "9be797029e90b101569544bb42ae8a3e56f3b7a8abefad3528a0860caae57759"),
            ((15, 12, 0), "daa32eeee013ac5c7e8d0def0415c51e5c8531c8faa4647e6ec5a499f96e2efa"),
            ((15, 12, 1), "acde088261bc20f7c44013e5b96978c5982ee440ab8df54ceee2785640c927ac"),
        )
        for i, ((x, y, direction), digest) in enumerate(japanese_saved_poses):
            output = Path(directory) / f"japanese-saved-{i}.raw"
            run = subprocess.run(
                [probe, "ja", data, "--new-game", str(output),
                 str(x), str(y), str(direction)], capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31J saved capture pose {(x, y, direction)} changed")
        # F31E Tsugaru captures cover closed fakewalls at different depths
        # and a stair-facing view. RAM confirmed each camera pose; LIGHT0
        # comparison matched all 30,464 pixels in each capture.
        english_fakewall_poses = (
            ((16, 3, 0), "cd6af0322430148c3515baddcf588156240be9708b83fbb6408584d10c61f81b"),
            ((14, 4, 0), "eaaf66bf028ea31e52146c0cb1fd761d7bfc59e4d298895e5c59fda32a23ca23"),
            ((14, 6, 0), "920ecbcc71cafec9c1a1fae5fbed0b63a8eaf49c6beb147c509f8fa82ccd5724"),
            ((15, 6, 0), "8482f24c52c19667d294891580b4dcc80adc26824f498cbf5a68fea347c7830b"),
            ((16, 3, 1), "653d2d4afe6979be03db579b09940f395ac3d4c51a1f4a69849d0d189a7f19d5"),
        )
        for i, ((x, y, direction), digest) in enumerate(english_fakewall_poses):
            output = Path(directory) / f"english-fakewall-{i}.raw"
            run = subprocess.run(
                [probe, "en", data, "--new-game", str(output),
                 str(x), str(y), str(direction)], capture_output=True, text=True, check=True)
            raster = output.read_bytes()
            if (run.stdout.strip() != f"level=0 x={x} y={y} direction={direction}" or
                    len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31E fakewall capture pose {(x, y, direction)} changed")
        # Tsugaru reached (17,6) east via normal movement. Its complete
        # viewport matched this canonical raster, including the door button
        # whose native framebuffer uses palette registers 0x10..0x1f.
        door = Path(directory) / "door.raw"
        subprocess.run([probe, "en", data, "--new-game", str(door),
                        "17", "6", "1"], capture_output=True, check=True)
        raster = door.read_bytes()
        if (len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "b913ddbf611fc0a82553be55316138a56147ec83e2871054eea24d1f341cf354"):
            raise AssertionError("F31E natural door viewport changed")
        # These poses were reached with normal F31E movement in Tsugaru.
        # Each indexed raster matched all 30,464 native pixels in its capture.
        # Camera overrides reproduce the poses without replaying input timing.
        captured_poses = (
            ((12, 6, 1), "d0f16c11d200b6f3f768547cf1adfc5fcca6eec71d6a6a90b6a9fb9611c18da8"),
            ((12, 7, 2), "ae60d8b691e2b69234387cee81684fb48ba47d6469e79d9f02413797992d46a5"),
            ((14, 7, 1), "d26ee45af29a030cb0d3fc131b1bb93aaa8bd2c418516182bc9306982a328169"),
            ((14, 8, 2), "2400511959dac008b307345e58f469936bda3a876e0be757d8880bcc82798fd0"),
            ((14, 9, 2), "65f5b0e6e24d97b2c165738e4bbca2511efd0be6e4ce2038342b806e131cc842"),
        )
        for i, (pose, digest) in enumerate(captured_poses):
            output = Path(directory) / f"captured-{i}.raw"
            subprocess.run([probe, "en", data, "--new-game", str(output),
                            *map(str, pose)], capture_output=True, check=True)
            raster = output.read_bytes()
            if (len(raster) != 224 * 136 or max(raster) > 15 or
                    hashlib.sha256(raster).hexdigest() != digest):
                raise AssertionError(f"F31E captured pose {pose} changed")
        # F31E Tsugaru at (19,2,E), reached by a controlled position edit
        # and turn. The full viewport matches the LIGHT0 capture, including
        # the right-edge wall pixels and the near G86 track.
        edge = Path(directory) / "edge.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(edge),
                              "19", "2", "1"], capture_output=True,
                             text=True, check=True)
        raster = edge.read_bytes()
        if (run.stdout.strip() != "level=0 x=19 y=2 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "f39310a55424ce088915d2c2ae948d66e7293935879e11177dd0c2f4dab6e990"):
            raise AssertionError("F31E controlled edge viewport changed")
        # A controlled F31E turn at (19,6,S) exposes the front stair at
        # (19,7). The private Tsugaru LIGHT0 capture matches every pixel.
        stair = Path(directory) / "stair.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair),
                              "19", "6", "2"], capture_output=True,
                             text=True, check=True)
        raster = stair.read_bytes()
        if (run.stdout.strip() != "level=0 x=19 y=6 direction=2" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "948d2613ecc46a8386e3f3a010f80821045ea2350526b0bc870e76b2bcdabf6c"):
            raise AssertionError("F31E visible front stair viewport changed")
        # On map 1, the D3L front stair at (18,0) is visible from
        # (15,1,E). The private Tsugaru VRAM capture matched all indices.
        # This camera override does not replay the stair transition.
        stair = Path(directory) / "d3-stair.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair),
                              "15", "1", "1", "1"], capture_output=True,
                             text=True, check=True)
        raster = stair.read_bytes()
        if (run.stdout.strip() != "level=1 x=15 y=1 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "ea517d623125bf486379be4ea2107a658f97d2cb576eabeddd4889f892d7f0de"):
            raise AssertionError("F31E visible D3 stair viewport changed")
        # Map 1 exposes the D3C stair at (18,4) without foreground groups.
        # The F31E Tsugaru VRAM and native indexed rasters agree in full.
        stair = Path(directory) / "d3-center.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair),
                              "18", "1", "2", "1"], capture_output=True,
                             text=True, check=True)
        raster = stair.read_bytes()
        if (run.stdout.strip() != "level=1 x=18 y=1 direction=2" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "4d4b5ade3209c12bf92308b410f4c9d9b5a0d9539e82f16d93baddd48420c960"):
            raise AssertionError("F31E visible D3 center stair viewport changed")
        # A closed D2L fakewall at (15,6) is visible from (13,7,E).
        wall = Path(directory) / "fakewall.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(wall),
                              "13", "7", "1"], capture_output=True,
                             text=True, check=True)
        raster = wall.read_bytes()
        if (run.stdout.strip() != "level=0 x=13 y=7 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "f281625d35865d6721f457c2b551bfe9b2564a5ea309dee8a8dec431ce0e5d6c"):
            raise AssertionError("F31E closed fakewall viewport changed")
        # A framed wall portrait is visible at D1C in this map-0 pose.
        # All indexed pixels match the paused F31E Tsugaru viewport.
        portrait = Path(directory) / "wall-portrait.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(portrait),
                              "19", "1", "0"], capture_output=True,
                             text=True, check=True)
        raster = portrait.read_bytes()
        if (run.stdout.strip() != "level=0 x=19 y=1 direction=0" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "a42cf8f082f41ec13a91e14cb347c80e12aef1feda267ca279d491a3f2b22bf3"):
            raise AssertionError("F31E front wall portrait viewport changed")
        # The same wall portrait is visible at D2C from this pose.
        portrait_d2 = Path(directory) / "wall-portrait-d2.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(portrait_d2),
                              "15", "8", "1"], capture_output=True,
                             text=True, check=True)
        raster = portrait_d2.read_bytes()
        if (run.stdout.strip() != "level=0 x=15 y=8 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "f73fff472af58eacc3e1a7972bf626c92afaa0e1ec3263527984edba5e5ab625"):
            raise AssertionError("F31E D2 center wall portrait viewport changed")
        # The open D1C door at (19,2) exposes the threshold from the north.
        # This checks the source's open-door composition and adjacent walls.
        doorway = Path(directory) / "d1-open-door.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(doorway),
                              "19", "1", "2"], capture_output=True,
                             text=True, check=True)
        raster = doorway.read_bytes()
        if (run.stdout.strip() != "level=0 x=19 y=1 direction=2" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "64b39343d78de81a5cdf514f00c9441d0b158ae101daa9411a608ba688a601be"):
            raise AssertionError("F31E open D1 center door viewport changed")
        # On map 1, the D2L stair at (18,0) is visible beside the
        # corridor from (16,1,E), before any stair transition.
        stair_d2l = Path(directory) / "d2l-stair.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair_d2l),
                              "16", "1", "1", "1"], capture_output=True,
                             text=True, check=True)
        raster = stair_d2l.read_bytes()
        if (run.stdout.strip() != "level=1 x=16 y=1 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "b72961e1fbc1cf2f7ac46c7cc236968f96b895ece9f1fd94dd75f48c7267a125"):
            raise AssertionError("F31E visible D2 left stair viewport changed")
        # The map-1 D1C stair at (18,4) faces the camera from (18,5,N).
        stair_d1 = Path(directory) / "d1-map1-stair.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair_d1),
                              "18", "5", "0", "1"], capture_output=True,
                             text=True, check=True)
        raster = stair_d1.read_bytes()
        if (run.stdout.strip() != "level=1 x=18 y=5 direction=0" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "154f56c4ec41803a0544a5526b718fa922f4cc69e772d73ebc2101cd7564119d"):
            raise AssertionError("F31E map-1 D1 center stair viewport changed")
        # The map-1 stair at (18,0) appears at D1R from (17,1,N).
        stair_d1r = Path(directory) / "d1r-map1-stair.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair_d1r),
                              "17", "1", "0", "1"], capture_output=True,
                             text=True, check=True)
        raster = stair_d1r.read_bytes()
        if (run.stdout.strip() != "level=1 x=17 y=1 direction=0" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "11b192bcf017f463183ad8da8ba35b7de61fdf6a47ae349ef0ff57f0c809fb55"):
            raise AssertionError("F31E map-1 D1 right stair viewport changed")
        # The map-1 stair at (18,0) appears at D1L from (17,1,E).
        stair_d1l = Path(directory) / "d1l-map1-stair.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(stair_d1l),
                              "17", "1", "1", "1"], capture_output=True,
                             text=True, check=True)
        raster = stair_d1l.read_bytes()
        if (run.stdout.strip() != "level=1 x=17 y=1 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "c0c4bdd4668e7918c13207554678d20e898b792ff1836d09338bd0e04a38f5d3"):
            raise AssertionError("F31E map-1 D1 left stair viewport changed")
        # A closed fakewall at (15,6) fills D1C from (14,6,E).
        wall_d1 = Path(directory) / "d1c-fakewall.raw"
        run = subprocess.run([probe, "en", data, "--new-game", str(wall_d1),
                              "14", "6", "1"], capture_output=True,
                             text=True, check=True)
        raster = wall_d1.read_bytes()
        if (run.stdout.strip() != "level=0 x=14 y=6 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "3e2dfbbbf2d60f5ecd6e0251eb2685cf83ce4a1630e34b0e6a32437aa8355e66"):
            raise AssertionError("F31E closed D1 center fakewall viewport changed")
        # F31J uses a different viewport origin and framebuffer offset.
        # Its D2C portcullis matches the independently captured native indices.
        ja_door = Path(directory) / "ja-d2-center-portcullis.raw"
        run = subprocess.run([probe, "ja", data, "--new-game", str(ja_door),
                              "16", "6", "1"], capture_output=True,
                             text=True, check=True)
        raster = ja_door.read_bytes()
        if (run.stdout.strip() != "level=0 x=16 y=6 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "bec9374fcc868c72ad7a53d1a73e5f2da2f21aafa22f9b5a7e208548aad5afa6"):
            raise AssertionError("F31J D2 center portcullis viewport changed")
        # F31J's framed D1C portrait is independently captured in Tsugaru.
        ja_portrait = Path(directory) / "ja-wall-portrait.raw"
        run = subprocess.run([probe, "ja", data, "--new-game", str(ja_portrait),
                              "19", "1", "0"], capture_output=True,
                             text=True, check=True)
        raster = ja_portrait.read_bytes()
        if (run.stdout.strip() != "level=0 x=19 y=1 direction=0" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "a42cf8f082f41ec13a91e14cb347c80e12aef1feda267ca279d491a3f2b22bf3"):
            raise AssertionError("F31J front wall portrait viewport changed")
        # F31J's closed D1C fakewall is independently captured in Tsugaru.
        ja_wall = Path(directory) / "ja-d1c-fakewall.raw"
        run = subprocess.run([probe, "ja", data, "--new-game", str(ja_wall),
                              "14", "6", "1"], capture_output=True,
                             text=True, check=True)
        raster = ja_wall.read_bytes()
        if (run.stdout.strip() != "level=0 x=14 y=6 direction=1" or
                len(raster) != 224 * 136 or max(raster) > 15 or
                hashlib.sha256(raster).hexdigest() !=
                "3e2dfbbbf2d60f5ecd6e0251eb2685cf83ce4a1630e34b0e6a32437aa8355e66"):
            raise AssertionError("F31J closed D1 center fakewall viewport changed")
        for level in ("-1", "999", "invalid"):
            invalid_level = Path(directory) / "invalid-level.raw"
            run = subprocess.run([probe, "en", data, "--new-game", str(invalid_level),
                                  "15", "1", "1", level], capture_output=True)
            if run.returncode == 0 or invalid_level.exists():
                raise AssertionError("Invalid camera level was accepted")
        output = Path(directory) / "invalid.raw"
        for route in ("F" * 11, "F" * 33, "X"):
            run = subprocess.run([probe, "en", data, "--route", str(output), route],
                                 capture_output=True)
            if run.returncode == 0 or output.exists():
                raise AssertionError("Invalid or blocked route was accepted")
    print("F31E mixed commands and F31J movement routes match Tsugaru viewports")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
