#!/usr/bin/env python3
"""Measure DM1 Modern object imports, keeping unreviewed visual criteria open."""
import argparse
from collections import defaultdict
import math
import json
from pathlib import Path
import subprocess

OUTPUT = Path(__file__).resolve().parents[1] / "docs/dm1/modern-object-quality.json"

REVIEWS = OUTPUT.with_name("modern-object-visual-review.json")
VISUAL_LIMITS = {"detail": 20, "reference": 15, "photorealism": 15}


# One representative (Thing type, subtype, role) per distinct native import.
# Expected floor graphics follow the PC34 G0237 and G0209 object tables.
# A display model can have a different inventory icon from its floor aspect.
MANIFEST = """\
5 0 floor 537 Eye of Time
5 2 floor 534 Torch
5 3 floor 536 Flamitt
5 4 floor 510 Staff
5 5 floor 511 Sword
5 7 floor 538 Firestaff
5 8 floor 516 Dagger
5 16 floor 541 Vorpal Blade
5 18 floor 512 Axe
5 20 floor 520 Mace
5 22 floor 532 Morning Star
5 23 floor 542 Club
5 24 floor 543 Stone Club
5 25 floor 513 Bow
5 26 floor 544 Crossbow
5 27 floor 515 Arrow
5 28 floor 545 Slayer
5 30 floor 546 Rock
5 31 floor 547 Poison Dart
5 32 floor 548 Throwing Star
5 33 floor 549 Stick
5 35 floor 530 Wand
5 40 floor 550 The Conduit
5 41 floor 531 Dragon Spit
5 42 floor 529 Sceptre of Lyf
5 43 floor 564 Horn of Fear
5 45 floor 581 Complete Firestaff
6 1 floor 522 Folded hide
6 3 display 554 Sandals, display
6 3 floor 554 Sandals, splayed
6 4 display 507 Leather boots
6 4 floor 507 Leather boots, floor
6 5 display 523 Robe
6 6 floor 523 Folded robe skirt
6 7 display 523 Fine robe
6 9 floor 568 Folded blue garment
6 13 floor 506 Elven garment
6 15 display 556 Elven boots
6 15 floor 556 Elven boots, floor
6 16 display 522 Leather jerkin
6 18 display 528 Suede boots
6 18 floor 528 Suede boots, floor
6 23 display 552 Jeweled crown
6 23 floor 552 Crown of Nerra, floor
6 25 display 508 Open helmet
6 25 floor 508 Bezerker Helm, floor
6 28 display 553 Round shield
6 28 floor 553 Small shield, floor
6 30 display 509 Wide shield
6 30 floor 509 Large shield, floor
6 32 display 518 Mail aketon
6 33 floor 518 Mail leggings
6 34 display 518 Mithral aketon
6 35 floor 518 Mithral leggings
6 38 display 551 Closed helmet
6 38 floor 551 Closed helmet, floor
6 39 display 519 Torso plate
6 39 floor 519 Torso plate, floor
6 40 floor 521 Leg plate
6 41 display 555 Foot plate, display
6 41 floor 555 Foot plate
6 44 display 519 Lyte cuirass
6 44 floor 519 Lyte cuirass, floor
6 45 floor 521 Lyte poleyn, floor
6 46 display 555 Lyte greaves, display
6 46 floor 555 Lyte greaves, floor
6 47 floor 509 Lyte shield, floor
6 49 display 519 Darc cuirass
6 49 floor 519 Darc cuirass, floor
6 50 floor 521 Darc poleyn, floor
6 51 display 555 Darc greaves, display
6 51 floor 555 Darc greaves, floor
6 52 floor 509 Darc shield, floor
6 56 display 580 Boots of Speed
6 56 floor 580 Boots of Speed, floor
6 57 display 583 Golden halter
6 57 floor 583 Halter, floor
7 0 display 500 Scroll
7 0 floor 500 Scroll, floor
8 0 display 566 Green potion
8 0 floor 566 Green potion, floor
8 6 display 501 Blue flask
8 6 floor 501 Blue flask, floor
8 16 display 567 Red potion
8 16 floor 567 Red potion, floor
8 20 display 579 Empty flask
8 20 floor 579 Empty flask, floor
9 0 display 498 Chest
9 0 floor 498 Chest, floor
10 0 display 533 Compass
10 0 floor 533 Compass, floor
10 1 display 505 Waterskin
10 1 floor 505 Waterskin, floor
10 2 display 514 Amulet
10 2 floor 514 Gold necklace, floor
10 4 floor 539 Ashes
10 5 floor 540 Bones
10 6 display 503 SAR coin
10 6 floor 503 SAR coin, floor
10 7 display 582 Silver coin
10 7 floor 582 Silver coin, floor
10 8 display 503 Gold coin
10 8 floor 503 Gold coin, floor
10 9 floor 517 Pale key
10 17 floor 561 Gold key
10 25 display 575 Boulder
10 25 floor 575 Boulder, floor
10 26 display 502 Blue gem
10 26 floor 502 Blue gem, floor
10 27 display 559 Orange gem
10 27 floor 559 Orange gem, floor
10 28 display 560 Green gem
10 28 floor 560 Green gem, floor
10 29 display 526 Apple
10 29 floor 526 Apple, floor
10 30 display 527 Corn
10 30 floor 527 Corn, floor
10 31 display 524 Bread
10 31 floor 524 Bread, floor
10 32 display 525 Cheese
10 32 floor 525 Cheese, floor
10 33 display 570 Screamer slice
10 33 floor 570 Screamer Slice, floor
10 34 display 569 Worm round
10 34 floor 569 Worm Round, floor
10 35 display 504 Drumstick
10 35 floor 504 Drumstick, floor
10 36 display 565 Dragon steak
10 36 floor 565 Dragon Steak, floor
10 39 display 557 Moonstone, display
10 39 floor 557 Moonstone, folded
10 40 display 558 Hellion
10 40 floor 558 Red pendant
10 41 display 558 Pendant Feral
10 42 display 578 Blue magic box, display
10 42 floor 578 Blue magic box
10 43 display 562 Green magic box, display
10 43 floor 562 Green magic box, floor
10 44 display 563 Mirror of Dawn, face
10 44 floor 563 Mirror of Dawn, back
10 45 display 571 Rope, display
10 45 floor 571 Rope, floor
10 46 display 572 Rabbit's foot
10 46 floor 572 Rabbit's foot, floor
10 47 display 573 Corbamite
10 47 floor 573 Corbamite, floor
10 48 display 574 Choker
10 48 floor 574 Choker, floor
10 49 floor 576 Lock Picks
10 50 floor 577 Magnifier
0 0 wall 272 Wall ring
"""


def criterion(score, evidence):
    return dict(score=score, evidence=evidence)


def assess(asset, aliases, graphic):
    # Reserve points requiring art review, authoring provenance or live evidence.
    geometry = 4 * bool(asset["extent"] and not asset["unused"])
    geometry += 4 * (asset["collapsed"] == 0) + 4 * (asset["bad_normals"] == 0)
    materials = 3 * (asset["colors"] + asset["response"])
    materials += asset["tint_changes"] + 2 * asset["finish_changes"]
    resolved = sum(a["resolved"] for a in aliases)
    stable = sum(a["stable"] for a in aliases)
    n = len(aliases)
    motion = 4 * (resolved == n) + 4 * (stable == n)
    matches = all(a["graphic"] == graphic for a in aliases)
    trace = ", ".join(f"{a['type']}/{a['subtype']} {a['role']}" for a in aliases)
    if aliases[0]["role"] == "wall":
        source = "G272 wall ring in dm1_modern_scene.h. Material 12 required the visibility mask."
    else:
        status = "matches" if matches else "differs from"
        source = f"PC34 G0237/G0209 {status} G{graphic} for Thing bindings {trace}."
    span = "all three axes" if asset["extent"] else "fewer than three axes"
    color = "within" if asset["colors"] else "outside"
    response = "within" if asset["response"] else "outside"
    tint = "varies" if asset["tint_changes"] else "is uniform"
    finish = "varies" if asset["finish_changes"] else "is uniform"
    compass = ""
    if graphic == 533 and stable == n:
        compass = " Only the displayed needle moved on a direction change."
    return dict(
        geometry=criterion(geometry, f"{asset['faces']} indexed triangles span {span}. "
            f"{asset['unused']} unused vertices, {asset['collapsed']} zero-area faces, "
            f"{asset['bad_normals']} invalid corner normals. Visible completeness untested."),
        materials=criterion(materials,
            f"RGB {color} 0–1, roughness and metallic {response} 0–1. "
            f"Color {tint}, finish {finish}. Lighting response untested."),
        motion=criterion(motion,
            f"{resolved}/{n} pose lookups matched. {stable}/{n} static transforms unchanged "
            f"by creature gait and attack at four headings.{compass} Live placement untested."),
        source=criterion(4 + 4*matches, source+" Authoring inputs were not rebuilt."),
        detail=criterion(None, "No rendered close-up review of small features or seams."),
        reference=criterion(None, f"No visual comparison to the PC34 G{graphic} object or its inventory art."),
        photorealism=criterion(None, "Lighting and material realism have no visual review."))


def build(lines):
    assets, by_binding = {}, {}
    aliases = defaultdict(list)
    missing = set()
    for line in lines:
        row = json.loads(line)
        if "missing" in row:
            t, sub, _ = row["missing"]
            missing.add((t, sub))
        elif "binding" in row:
            key = row["type"], row["subtype"], row["role"]
            if key in by_binding:
                raise ValueError(f"Duplicate binding {key}")
            by_binding[key] = row["binding"]
            aliases[row["binding"]].append(row)
        else:
            if row["asset"] in assets:
                raise ValueError("Duplicate import")
            assets[row["asset"]] = row
    expected_missing = set()
    covered = {(t, sub) for t, sub, role in by_binding if role != "wall"}
    if (missing != expected_missing or len(covered) != 180 or missing & covered or
            len(by_binding) != 267 or len({a["geometry"] for a in assets.values()}) != 133):
        raise ValueError("Object coverage changed. Review the manifest and coverage notes.")
    records = []
    ids = {}
    for line in MANIFEST.splitlines():
        t, sub, role, graphic, name = line.split(maxsplit=4)
        number = by_binding[int(t), int(sub), role]
        if number in ids:
            raise ValueError(f"{name} unexpectedly aliases {ids[number]}")
        ids[number] = f"object-{int(t):02}-{int(sub):02}-{role}"
        criteria = assess(assets[number], aliases[number], int(graphic))
        records.append(dict(id=ids[number], name=name, kind="object", criteria=criteria))
    if set(ids) != set(assets) or set(ids) != set(aliases):
        raise ValueError("Unassessed object import")
    for record, number in zip(records, ids):
        record["geometry_owner"] = ids[assets[number]["geometry"]]
    return records


def apply_reviews(records, reviews):
    by_id = {r["id"]: r for r in records}
    for model, criteria in reviews.items():
        if model not in by_id or not isinstance(criteria, dict):
            raise ValueError(f"Unknown or invalid review {model}")
        for key, result in criteria.items():
            if key not in VISUAL_LIMITS or not isinstance(result, dict):
                raise ValueError(f"Invalid visual criterion {model} {key}")
            score = result["score"]
            evidence = result["evidence"]
            if not isinstance(evidence, str) or not evidence.strip():
                raise ValueError(f"Missing review evidence {model} {key}")
            if score is not None and (type(score) not in (int, float)
                                      or not math.isfinite(score)
                                      or not 0 <= score <= VISUAL_LIMITS[key]):
                raise ValueError(f"Invalid visual score {model} {key}")
            by_id[model]["criteria"][key] = criterion(score, evidence)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("--output", type=Path, default=OUTPUT)
    parser.add_argument("--reviews", type=Path, default=REVIEWS)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    lines = subprocess.check_output([args.probe.resolve()], text=True).splitlines()
    records = build(lines)
    if args.reviews.is_file() or args.reviews != REVIEWS:
        apply_reviews(records, json.loads(args.reviews.read_text(encoding="utf-8")))
    text = json.dumps(records, indent=2, ensure_ascii=False)+"\n"
    if args.check:
        if not args.output.is_file() or args.output.read_text(encoding="utf-8") != text:
            raise SystemExit(f"Stale object assessment {args.output}")
    else:
        args.output.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
