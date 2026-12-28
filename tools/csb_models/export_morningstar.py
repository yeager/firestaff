#!/usr/bin/env python3
"""Export authored Bob weapons as native-pixel triangles for CSB."""
import argparse
import math
import pathlib
import subprocess


def wood_club_band(station, edge, triangle):
    """G542. The top eleven bark strips share their layout through C14."""
    # The grain opens around the knot. A smaller dark split crosses
    # the pale lower rim between the shoulder and the flared head.
    if (22 <= station <= 26 and edge == 3) or (station, edge) == (18, 7):
        return 3
    if ((station <= 4 and edge >= 8) or
            (station <= 3 and edge == 7) or
            (6 <= station <= 8 and edge >= 9) or
            (station == 7 and edge in (7, 8)) or
            (station == 8 and edge in (6, 8)) or
            (11 <= station <= 19 and edge >= 9) or
            (station, edge) in ((18, 8), (27, 10))):
        return 2

    # Individual ridges run along the grip, fork at the shoulder and
    # taper across the diagonal of a loft quad where the fibres end.
    ridges = ((), (), (5,), (6,), (3,), (4, 6, 7), (3, 7), (5,),
              (4,), (3, 6, 9), (3, 4, 6), (3, 4, 7), (2, 5, 6, 8),
              (4, 7), (4, 6), (4, 6, 7), (2, 5), (2, 4), (3, 5),
              (4, 6), (3, 4, 5), (5, 7), (2, 6), (5, 6), (2, 5, 6),
              (2, 5), (5, 6), (2, 5, 8), (5, 7), (3, 4, 5, 6),
              (3, 6), (), ())
    tips = ((4, 4, 1), (4, 7, 2), (7, 4, 2), (17, 5, 2), (17, 6, 1),
            (18, 4, 2), (19, 2, 1), (19, 3, 1), (21, 2, 2), (21, 3, 1),
            (22, 4, 1), (27, 4, 2), (28, 3, 1), (30, 4, 1))
    return 0 if edge in ridges[station] or (station, edge, triangle) in tips else 1


def stone_club_band(station, edge):
    """G543. Follow the chipped rim and shoulders of the descending haft."""
    # The light grey lip runs around the striking face and reappears
    # in short segments where the haft catches the light underneath.
    if station == 0:
        return 1
    if station == 23:
        return 1 if edge >= 8 else 3
    if ((edge >= 10 and station not in (8, 12, 13, 16, 19)) or
            (edge <= 1 and station in (1, 2, 7, 14, 20)) or
            (station, edge) in ((1, 2), (1, 8), (3, 9), (18, 9))):
        return 1

    # Short pale breaks between raised flakes. Each pair identifies
    # the first and last facet of a fracture around a Bob section.
    breaks = {2: (5, 6), 3: (5, 6), 4: (5, 7), 5: (4, 4), 6: (2, 3),
              8: (8, 9), 9: (2, 3), 11: (3, 8), 12: (3, 4),
              14: (4, 6), 15: (4, 6), 16: (5, 6), 18: (5, 6),
              19: (5, 6), 20: (6, 7)}
    if (station, edge) in ((8, 4), (9, 6), (13, 3)):
        return 0
    if station in breaks:
        first, last = breaks[station]
        if first <= edge <= last:
            return 0

    # The darker bands flank the broad grey face from head to grip.
    shoulders = ((5, 7), (4, 8), (0, 7), (2, 6), (2, 6), (4, 7),
                 (3, 6), (3, 7), (2, 9), (6, 9), (2, 9), (2, 8),
                 (6, 7), (3, 8), (3, 8), (4, 8), (6, 8), (3, 8),
                 (4, 8), (6, 8), (4, 8), (4, 8))
    first, last = shoulders[station-1]
    return 2 if first <= edge <= last else 3


def corbum_band(station, edge, triangle):
    """G573. Both cuts keep the same eight upper edges on every section."""
    # The black crust wraps the narrow end. The brown rim follows
    # the underside and breaks into the red core at the two shoulders.
    if station >= 13 or (station == 12 and edge in (0, 7)):
        return 3
    if edge >= 7 or (station == 0 and not 2 <= edge <= 4):
        return 2
    if station >= 11:
        return 1 if edge in (3, 5) else 2
    if edge == 6 and (station in (3, 6, 7, 10) or (station == 9 and triangle == 1)):
        return 2
    if (station, edge) in ((4, 5), (10, 4)):
        return 2

    # Gold veins cross the red facets. Taper their ends along the
    # triangulation diagonal where only half of a facet is bright.
    veins = ((), (2, 3, 4), (2, 3), (0, 2, 3, 5), (0,), (1, 4, 6),
             (1, 3), (0,), (0, 3, 5), (3,), (2,))
    tips = ((4, 2, 2), (6, 2, 2), (6, 5, 1), (7, 3, 2), (7, 5, 2),
            (8, 1, 1), (8, 6, 1), (9, 1, 2), (9, 4, 1), (9, 6, 2))
    return int(edge in veins[station] or (station, edge, triangle) in tips)


def horn_band(material, distant, start, p, end):
    """G564. Follow the Bob loft faces around the body and rolled rim."""
    if material == 0:
        edge = start % (10 if distant else 14)
        x = 15.5 + (p[0]+end[0])/2
        # The elbow catches light on two long ridges. Short curved
        # ribs take over towards the mouthpiece, with a tighter pitch.
        if x < 8:
            ridge = 0 if x < 3 else 1 if x < 6 else 2
            return int(x > 0.1 and (edge == ridge or (x > 1 and edge == 4)))
        if x >= 18.7:
            shoulder = 0 if x < 20.5 else 6
            return int((round(x) % 2 == 1) != (edge == shoulder))
        if edge == 0:
            return int(10.94 < x < 11.58 or 13.5 < x < 14.6 or x > 16.72)
        if edge == 1:
            return int(x < 10.94 or 11.58 < x < 13.5 or x > 14.6)
        if edge in (2, 3):
            return int(10.94 < x < 11.58 or 13.5 < x < 14.6 or
                       15.8 < x < 16.72 or x > 18)
        if x > 17:
            return int(edge == 6 and x > 18)
        if x < 11.58:
            return int(edge == 6 or x < 9.53 or (edge == 5 and x < 10.94))
        return int(round(x) % 2 == 0 or (edge == 6 and 14.6 < x < 15.8))

    # Undo the tilt of the bell. The brightest part of the rolled
    # edge is wider at the top and the lower return is in shadow.
    edge = start % 24
    height = p[1]-0.12*(p[2]-2.01)
    outer = end[1]-0.12*(end[2]-2.01) > height
    if outer:
        if height < 5.6:
            return 2
        shaded = 10 <= edge <= 12 if height < 6 else 14 <= edge <= 22
        return 2 if shaded else 1
    if height > 6:
        return 1 if 3 <= edge <= 13 else 2
    # Broken reflected glints along the inner spiral of the throat.
    glint = (3.8 < height < 4 and edge <= 2 or
             3.6 < height < 3.8 and (5 <= edge <= 6 or 16 <= edge <= 21) or
             height < 3.6 and 9 <= edge <= 10)
    return 2 if glint else 3


def serpent_band(material, distant, start, p, end):
    """G550. The front faces of each Bob section are shared at C21 and C14."""
    x = 30.5 + (p[0]+end[0])/2
    if material == 1:
        # Dark jaw below the eye, tapering to the narrow snout.
        edge = start % (8 if distant else 12)
        jaw = 4 if x < 55.29 else 3 if x < 57.69 else 2
        return 3 if edge >= jaw else 0

    edge = start % (7 if distant else 10)
    if material == 0:
        # The tail rolls from its dark underside over the shaft. Its
        # next turn passes underneath, exposing the pale lower flank.
        if x < 5.66:
            return 1
        if x < 6.32:
            return int(edge >= 3)
        if 17.51 < x < 20.36:
            return int(edge < 2 or x > 19.39)
        if x < 26.3:
            return 0
        # Dark scales break the long reflection at the lower bend.
        narrow = (x < 31.46 or 37.56 < x < 38.56 or
                  40.56 < x < 41.51 or 43.48 < x < 44.52)
        return int(edge >= (2 if narrow else 3))

    # Polished upper bevel, dark reflected stripe and grey shaft.
    if x < 21.58:
        if x < 0.5:
            return 4
        if 8.64 < x < 11.52 and edge == 3:
            return 3
        if 14.63 < x < 17.58 and edge == (1 if x < 15.53 else 2):
            return 3
        return 2 if edge < 2 else 4
    if x < 32.55:
        dark = edge < 2 or (edge == 2 and (x < 22.55 or 24.12 < x < 27.5))
        return 3 if dark else 4
    if x < 33.55:
        return 3
    if x < 47.03:
        if edge < 2:
            return 2
        if edge == 2 and x > 43.38:
            return 3
    return 3 if x > 57.36 and edge < 3 else 4


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=pathlib.Path)
    parser.add_argument("--output", required=True, type=pathlib.Path)
    parser.add_argument("--model", default="morningstar",
                        choices=("morningstar", "axe_far", "stone_club", "stone_club_far", "rock", "rock_far", "wood_club", "wood_club_far",
                                 "stick", "stick_far", "throwing_star", "throwing_star_far",
                                 "dart", "dart_far", "flamitt", "flamitt_far", "crossbow", "crossbow_far",
                                 "bow", "bow_far", "dagger", "dagger_far", "axe", "slayer", "slayer_far",
                                 "arrow", "arrow_far", "staff", "staff_far", "sword", "sword_far", "mace",
                                 "vorpal_blade", "vorpal_blade_far", "serpent_staff", "serpent_staff_far", "sceptre", "sceptre_far",
                                 "dragon_spit", "dragon_spit_far", "horn", "horn_far", "wand", "ring",
                                 "complete_staff", "magnifier", "lock_picks", "lock_picks_far", "choker", "choker_far",
                                 "rabbit_foot", "rope", "rope_far", "dawn_mirror", "dawn_mirror_far", "moonstone", "moonstone_far", "pendant", "pendant_far",
                                 "magical_box", "ashes", "ashes_far", "bones", "bones_far", "corbum", "corbum_far", "amulet", "key",
                                 "coin_stamp", "waterskin_far", "waterskin_strap", "flask_stop", "corn_husk", "corn_far",
                                 "cheese_wax", "cheese_far", "apple_stem", "apple_far", "bread", "bread_far", "worm_round", "worm_round_far", "screamer_slice",
                                 "screamer_slice_far", "shank_bone", "shank_far", "dragon_steak",
                                 "dragon_steak_far", "chest_far", "gem", "round_potion", "round_potion_far"))
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    model = args.model
    steak = model in ("dragon_steak", "dragon_steak_far")
    slice_sides = {"screamer_slice": 64, "screamer_slice_far": 16}.get(model)
    obj = args.work_dir / (model + ".obj")
    bread = model in ("bread", "bread_far")
    round_bottle = model in ("round_potion", "round_potion_far")
    script, settings = {
        "horn_far": ("horn", ["--set", "_distant=1"]),
        "dragon_spit_far": ("dragon_spit", ["--set", "_distant=1"]),
        "sceptre_far": ("sceptre", ["--set", "_distant=1"]),
        "ashes_far": ("ashes", ["--set", "_distant=1"]),
        "corbum_far": ("corbum", ["--set", "_distant=1"]),
        "pendant_far": ("pendant", ["--set", "_distant=1"]),
        "moonstone_far": ("moonstone", ["--set", "_distant=1"]),
        "choker_far": ("choker", ["--set", "_distant=1"]),
        "lock_picks_far": ("lock_picks", ["--set", "_distant=1"]),
        "dawn_mirror_far": ("dawn_mirror", ["--set", "_distant=1"]),
        "vorpal_blade_far": ("vorpal_blade", ["--set", "_distant=1"]),
        "serpent_staff_far": ("serpent_staff", ["--set", "_distant=1"]),
        "staff_far": ("staff", ["--set", "_distant=1"]),
        "rope_far": ("rope", ["--set", "_distant=1"]),
        "crossbow_far": ("crossbow", ["--set", "_distant=1"]),
        "bow_far": ("bow", ["--set", "_distant=1"]),
        "dagger_far": ("dagger", ["--set", "_distant=1"]),
        "axe_far": ("axe", ["--set", "_distant=1"]),
        "sword_far": ("sword", ["--set", "_distant=1"]),
        "slayer_far": ("slayer", ["--set", "_distant=1"]),
        "arrow_far": ("arrow", ["--set", "_distant=1"]),
        "dart_far": ("dart", ["--set", "_distant=1"]),
        "throwing_star_far": ("throwing_star", ["--set", "_distant=1"]),
        "flamitt_far": ("flamitt", ["--set", "_distant=1"]),
        "rock_far": ("rock", ["--set", "_distant=1"]),
        "stone_club_far": ("stone_club", ["--set", "_distant=1"]),
        "wood_club_far": ("wood_club", ["--set", "_distant=1"]),
        "bones_far": ("bones", ["--set", "_distant=1"]),
        "stick_far": ("stick", ["--set", "_distant=1"]),
        "bread_far": ("bread", ["--set", "_distant=1"]),
        "round_potion_far": ("round_potion", ["--set", "_sides=12"]),
    }.get(model, (model, []))
    source = pathlib.Path(__file__).with_name(script + ".pipe")
    subprocess.run([args.bob, "eval", "-q", "--scene", *settings, "--out", str(obj),
                    str(source)], check=True)
    vertices, triangles = [], []
    # Cap centres are export-only vertices. A later OBJ object continues
    # numbering its own vertices without counting those generated points.
    source_indices = []
    material = None
    materials = {"wood": 0, "iron": 1, "head": 2}
    if model in ("stone_club", "stone_club_far", "rock", "rock_far"):
        materials = {"stone": 2, "pale": 0}
    elif model in ("throwing_star", "throwing_star_far"):
        materials = {"steel": 1, "boss": 2}
    elif model in ("dart", "dart_far"):
        # Eight half-bands, including the two projectile colours.
        materials = {"shaft": 0, "tip": 2, "vanes": 4, "needle": 5, "collars": 6}
    elif model in ("flamitt", "flamitt_far"):
        materials = {"embers": 0, "hide": 1, "trim": 2, "welt": 3}
    elif model in ("crossbow", "crossbow_far"):
        materials = {"wood": 0, "iron": 2, "bindings": 3, "cord": 6}
    elif model in ("bow", "bow_far"):
        materials = {"limb": 0, "grip": 4, "cord": 6, "binding": 3}
    elif model in ("dagger", "dagger_far"):
        materials = {"blade": 0, "wraps": 1, "guard": 2, "grip": 3}
    elif model in ("axe", "axe_far"):
        materials = {"bits": 0, "socket": 4, "ash": 6}
    elif model in ("slayer", "slayer_far"):
        materials = {"shaft": 0, "socket": 1, "head": 2, "vanes": 4, "nock": 6}
    elif model in ("arrow", "arrow_far"):
        materials = {"shaft": 0, "socket": 3, "head": 2, "vanes": 4, "nock": 6}
    elif model in ("staff", "staff_far"):
        materials = {"shaft": 0, "ferrule": 2}
    elif model in ("sword", "sword_far"):
        materials = {"blade": 0, "guard": 2, "pommel": 4, "grip": 6}
    elif model == "mace":
        materials = {"haft": 0, "head": 2, "glint": 3, "rib": 4}
    elif model in ("vorpal_blade", "vorpal_blade_far"):
        materials = {"grip": 0, "blade": 2, "guard": 4, "band": 6}
    elif model in ("serpent_staff", "serpent_staff_far"):
        materials = {"coil": 0, "head": 1, "rod": 2, "eye": 6}
    elif model in ("sceptre", "sceptre_far"):
        materials = {"stem": 1, "arch": 0, "crest": 0, "spur": 0, "clasp": 0,
                     "upper": 0, "lower": 0, "stone": 2}
    elif model in ("dragon_spit", "dragon_spit_far"):
        materials = {"rod": 0, "socket": 1, "lip": 1, "rim": 1, "tip": 2}
    elif model in ("horn", "horn_far"):
        materials = {"body": 0, "bell": 2}
    elif model == "wand":
        materials = {"wand": 0}
    elif model == "ring":
        materials = {"band": 0, "seat": 1, "stone": 2}
    elif model == "complete_staff":
        materials = {"shaft": 0, "wings": 1, "fork": 3,
                     "fire": 4, "sparks": 4, "core": 6}
    elif model == "magnifier":
        materials = {"handle": 0, "rim": 2, "lens": 4}
    elif model in ("lock_picks", "lock_picks_far"):
        materials = {"casebody": 0, "strap": 3, "stud": 4}
    elif model in ("choker", "choker_far"):
        materials = {"back": 0, "front": 1, "stone": 2, "bars": 4}
    elif model == "rabbit_foot":
        materials = {"paw": 0, "cap": 4, "loop": 5}
    elif model in ("rope", "rope_far"):
        materials = {"coil": 0}
    elif model in ("dawn_mirror", "dawn_mirror_far"):
        materials = {"frame": 0, "handle": 2}
    elif model in ("moonstone", "moonstone_far"):
        materials = {"chain": 0, "bezel": 2, "stone": 4}
    elif model in ("pendant", "pendant_far"):
        materials = {"cord": 0, "mount": 2, "stone": 4}
    elif model == "chest_far":
        materials = {"oak": 0, "joint": 1, "iron": 2, "brass": 3}
    elif model == "magical_box":
        materials = {"casebody": 0, "lid": 0, "joint": 2, "handle": 3,
                     "green": 4, "blue": 6}
    elif model in ("ashes", "ashes_far"):
        materials = {"pile": 0, "scattered": 1}
    elif model in ("bones", "bones_far"):
        materials = {"ribs": 0, "spine": 0, "pelvis": 0, "limbs": 0,
                     "skull": 1, "jaw": 2}
    elif model == "gem":
        materials = {"gem_cut": 0}
    elif model in ("corbum", "corbum_far"):
        materials = {"core": 0, "rays": 4}
    elif model == "key":
        materials = {"blade": 0}
    elif steak:
        materials = {"steak_body": 0}
    elif model in ("shank_bone", "shank_far"):
        materials = {"bone": 2, "cut": 3, "roast": 0}
    elif slice_sides:
        materials = {"slice_body": 0}
    elif model in ("worm_round", "worm_round_far"):
        materials = {"rounds": 0}
    elif bread:
        materials = {"loaf": 0}
    elif model in ("apple_stem", "apple_far"):
        materials = {"skin": 0, "stem": 2, "leaves": 3}
    elif model == "cheese_far":
        materials = {"wheel": 0, "wax": 2}
    elif model == "cheese_wax":
        materials = {"wax": 2}
    elif model == "corn_far":
        materials = {"cob": 0, "husk": 1}
    elif model == "corn_husk":
        materials = {"husk": 1}
    elif round_bottle:
        materials = {"bottle": 0, "lip": 5, "stopper": 4}
    elif model == "flask_stop":
        materials = {"plug": 1, "lip": 3}
    elif model == "waterskin_far":
        materials = {"leather": 0, "closure": 2}
    elif model == "waterskin_strap":
        materials = {"strap": 3}
    elif model == "coin_stamp":
        materials = {"sar": 0, "silver": 1, "pit": 1, "gor": 2}
    elif model == "amulet":
        materials = {"chain": 0, "bezel": 1}
    for line in obj.read_text().splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "o":
            material = materials[fields[1]]
            part_start = len(vertices)
        elif fields[0] == "v":
            x, y, z = map(float, fields[1:4])
            if not all(map(math.isfinite, (x, y, z))):
                raise ValueError("Nonfinite vertex")
            source_indices.append(len(vertices))
            vertices.append((x, z, -y))
        elif fields[0] == "f":
            if material is None:
                raise ValueError("Missing material")
            indices = [int(f.split("/")[0])-1 for f in fields[1:]]
            if len(indices) < 3 or min(indices) < 0 or max(indices) >= len(source_indices):
                raise ValueError("Invalid face")
            indices = [source_indices[j] for j in indices]
            star_cap = (model in ("throwing_star", "throwing_star_far") and
                        material == 1 and len(indices) > 4)
            if star_cap and model == "throwing_star":
                # The blade fuller makes the end rings concave. Fan both
                # caps from the leading edge, keeping Bob's winding.
                lead = indices.index(min(indices))
                indices = indices[lead:] + indices[:lead]
            cap = len(indices) > 4 and (slice_sides or steak or bread or round_bottle or model in (
                "gem", "rock", "rock_far", "slayer_far", "arrow_far", "dart_far", "throwing_star_far", "stone_club_far", "wood_club_far",
                "crossbow_far", "bow_far", "stick_far", "sword_far", "dagger_far", "corn_far", "cheese_far", "chest_far",
                "horn_far", "dragon_spit_far", "sceptre_far", "ashes_far", "corbum_far", "pendant_far", "moonstone_far", "choker_far", "lock_picks_far", "dawn_mirror_far", "vorpal_blade_far",
                "serpent_staff_far", "staff_far", "shank_far", "apple_far", "waterskin_far"))
            if cap:
                # Fan out from an interior point and verify the winding
                # even where the food profile is concave.
                centre = tuple(sum(vertices[j][k] for j in indices)/len(indices)
                               for k in range(3))
                indices = [len(vertices), *indices, indices[0]]
                vertices.append(centre)
            for i in range(1, len(indices)-1):
                a, b, c = indices[0], indices[i], indices[i+1]
                p, q, r = vertices[a], vertices[b], vertices[c]
                u = [q[k]-p[k] for k in range(3)]
                v = [r[k]-p[k] for k in range(3)]
                cross = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2],
                         u[0]*v[1]-u[1]*v[0])
                if star_cap:
                    if i == 1:
                        cap_normal = cross
                    if sum(x*y for x, y in zip(cap_normal, cross)) <= 0:
                        raise ValueError(f"Folded {model} cap")
                if cap and (steak or model in ("rock", "rock_far")) and cross[0]*p[0] <= 0:
                    raise ValueError(f"Reversed {model} cap")
                if cap and (bread or model == "gem") and cross[2]*p[2] <= 0:
                    raise ValueError(f"Reversed {model} cap")
                if cap and slice_sides and cross[1]*(p[1]-11.5) <= 0:
                    raise ValueError("Reversed slice cap")
                if sum(t*t for t in cross) > 1e-12:
                    band = material
                    if model == "waterskin_far" and material == 0:
                        h = (p[1]+q[1]+r[1])/3
                        band = int(3.1 < h < 4 and abs(cross[0]) < abs(cross[2]))
                    elif round_bottle:
                        # G566 and G567 share the double rim and the curved
                        # reflection from the narrow neck to the lower left.
                        x = (p[0]+q[0]+r[0])/3
                        h = (p[1]+q[1]+r[1])/3
                        z = (p[2]+q[2]+r[2])/3
                        if material == 0:
                            stripe = min(-0.49, max(-3.23, 0.73*h-7.56))
                            width = 0.45 if h < 3 else 0.79 if h < 8 else 0.53
                            if h > 12:
                                band = 4 if abs(x) > 1.1 else 5
                            elif h < 0.81:
                                band = 3 if x < -3 else 2 if abs(x+0.54) > 1.42 else 0
                            elif abs(x-stripe) < width and h > 1.86:
                                band = 1
                            elif x > 0 and h < 9.91 and z < (2.12 if h > 7 else 3.18):
                                band = 3 if h < 1.9 or (x > 5 and z < 1.89) else 2
                            elif ((h < 1.9 and (x < -3.76 or x > 2.75)) or
                                  (x < -5.3 and z < 1.61 and abs(h-4.3) > 1.4) or
                                  (h < 2.85 and x > 4)):
                                band = 2
                        elif material == 5:
                            if h < 13.91 and x < -0.61:
                                band = 7
                            elif (h < 14.15 and x < 2.1) or x < -1.72:
                                band = 6
                        elif abs(x) > 2.03:
                            band = 5
                    elif model == "cheese_far" and material == 0:
                        # Keep the darker heel and right-hand side of G525.
                        h = (p[1]+q[1]+r[1])/3
                        if h < 0.87 or cross[0] > 0.79*math.sqrt(sum(t*t for t in cross)):
                            band = 1
                    elif model == "corn_far":
                        if material == 1:
                            band = 3 if cross[2] < 0 else 1
                        elif not cap:
                            # Narrow brown clefts between the golden ridges.
                            x = (p[0]+q[0]+r[0])/3
                            angle = (indices[0] % 12 + 0.5)*math.pi/6
                            if math.cos(2.1*x+3*angle) < -0.75:
                                band = 2
                    elif model == "gem":
                        # Offset table, reflected ridge, pavilion and lower rim.
                        x = (p[0]+q[0]+r[0])/3+5
                        y = 7.5-(p[1]+q[1]+r[1])/3
                        if cross[2] <= 0 or y > 6.55 or x+2*y > 17.64 or (x < 0.8 and y > 5):
                            band = 3
                        elif (x < 0.64 or (y > 3.53 and x > 5.57) or
                              (y > 4.55 and (x < 1.33 or (y < 5 and abs(x-4.12) < 0.33)))
                              or (y > 5.45 and abs(x-4) > 0.41)):
                            band = 2
                        elif ((4.44 < x < 6.31 and 2.01 < y < 4.56) or
                              (x < 1 and y < 1.6) or (3.15 < x < 4.61 and
                              (y < 0.48 or 1.03 < y < 1.47)) or
                              (y > 4.44 and x < 3.56)):
                            band = 1
                    elif steak:
                        # G565 has two red lobes, a recessed seam, pale
                        # lower rim and a dark pit near the high shoulder.
                        x = (p[0]+q[0]+r[0])/3+12
                        y = 9.5-(p[1]+q[1]+r[1])/3
                        seam = max(3.02, 6.01-0.61*x, min(0.39*x-1.11, 0.22*x+1.04))
                        edge = min(7.46, 5.95+0.19*x, 11.02-0.29*x)
                        if (x-6.46)**2+1.6*(y-2)**2 < 0.89:
                            band = 3
                        elif x < 0.72 or (x < 5.32 and y < 5.9-0.43*x):
                            band = 1
                        elif x > 20.48:
                            band = 1 if (x-21.99)**2+(y-8.06)**2 < 0.42 else 2
                        elif x > 19.55:
                            band = 1 if y > 5.57 else 2
                        elif (x > 17.5 and 4.77 < y < 6.46) or abs(y-seam) < 0.57:
                            band = 1
                        elif y > edge or x < 1.49 or any(
                                (x-h)**2+(y-k)**2 < 0.23 for h,k in
                                ((7,5),(11,6),(12,1),(14,3))):
                            band = 2
                        elif y < 0.62 or (x < 8.45 and y < 3.2 and
                                         (x > 7.59 or y < 1.53 or x < 5.36)):
                            band = 1
                    elif slice_sides:
                        # G570 has a pale cut face, a blue boundary and
                        # irregular green skin with four dark depressions.
                        t = (indices[0] % slice_sides + 0.5)*math.pi/(slice_sides/2)
                        x = (p[0]+q[0]+r[0])/3+10
                        y = 23.5-(p[1]+q[1]+r[1])/3
                        if cap:
                            band = 1
                        elif math.cos(t) < 0:
                            seam = 0.31+0.12*math.cos(1.63*y+0.65*x)
                            band = int(-math.cos(t) < seam or y > 21.8 or y < 1.65)
                        else:
                            dist = min((x-a0)**2+(y-b0)**2 for a0,b0 in
                                       ((8,4),(12,9),(13,16),(18.42,13)))
                            fleck = math.sin(2.74*x+0.73*y)*math.cos(2.61*y-0.42*x)
                            if dist < (0.53 if x > 17 else 0.31):
                                band = 5
                            else:
                                band = 4 if fleck < -0.61 else 3 if fleck > 0.17 else 2
                    elif model in ("worm_round", "worm_round_far"):
                        # The C14 profile retains these rows of the full
                        # cut so the bore, lip, folds and wall keep their bands.
                        if model == "worm_round_far":
                            rows = (0,5,7,9,12,16,18,21,25,26,29,32,36,38,41,45)
                            sector, slot = divmod(indices[0], len(rows))
                            row = rows[slot]
                            angle = (sector+0.5)*math.pi/12
                        else:
                            row = indices[0] % 46
                            angle = (indices[0] // 46 + 0.5)*math.pi/32
                        if row < 5 or row == 45:
                            band = 7
                        elif row < 9:
                            band = 6
                        elif row < 26:
                            fleck = math.cos(8*angle+0.28*row)
                            band = 5 if fleck > 0.92 and 11 <= row <= 21 else (
                                4 if row in (9, 14, 18, 22, 25) else 3)
                        else:
                            side = abs(math.cos(angle))
                            band = 2 if side > 0.95 or row >= 38 else (
                                1 if side > 0.79 or row in (26, 37) else 0)
                    elif bread:
                        # G524 has a raised lip and a darker lower crust.
                        # Retain the three scores from the DM1 bread study.
                        # C170 shows the cut crumb face.
                        if cap:
                            band = 2 if p[2] > 0 else 0
                        else:
                            edge = min(j % 36 for j in (a, b, c))
                            t = 0.5-(p[2]+q[2]+r[2])/(3*11.6)
                            if 18 <= edge <= 21:
                                band = 3 if edge == 21 else 1
                            elif 8 <= edge <= 15:
                                x = (p[0]+q[0]+r[0])/3+12-15*t
                                d = min(abs(t-c0+0.013*(x-6)) for c0 in (0.24, 0.52, 0.79))
                                band = 2 if d < 0.023 else 1 if d < 0.055 else 0
                    elif model in ("stone_club", "stone_club_far", "rock", "rock_far") and material == 2:
                        # Darker fractured rock below the shoulders (F31 G543 and G546).
                        ny = cross[1] / math.sqrt(sum(t*t for t in cross))
                        band = 1 if ny < -0.65 else 3 if ny < 0.05 else 2
                        if model in ("stone_club", "stone_club_far") and len(indices) == 4:
                            sides = 16 if model == "stone_club_far" else 24
                            station, edge = divmod(a-part_start, sides)
                            if edge < 12:
                                band = stone_club_band(station, edge)
                        if model in ("rock", "rock_far") and ny > 0:
                            # G546: a dark seam runs out to the point. The
                            # lower lip has two split, pale fracture edges.
                            x = (p[0]+q[0]+r[0])/3 + 6
                            row = (p[2]+q[2]+r[2])/3 + 3
                            if row < 2.4:
                                seam = x > 6.5 and row > min(1.45, 0.9 + 0.55*(x-7))
                                band = 3 if seam else 2
                            elif row < 3.42:
                                lip = x > 7.5 or abs(x-2) < 0.55 or abs(x-5) < 0.55
                                band = 1 if lip else 3 if 2.55 < x < 4.45 else 2
                            elif x > 0.65:
                                lip = row > 4.55 or x > 6.55 or abs(x-1) < 0.55 or abs(x-3) < 0.55
                                band = 1 if lip else 3
                    elif model in ("throwing_star", "throwing_star_far"):
                        # F31 G481. Both faces have a polished leading edge
                        # and a dark trailing bevel, with a bright hooked tip.
                        band = 1
                        if material == 1 and len(indices) == 4:
                            sides = 8 if model == "throwing_star_far" else 16
                            ring, edge = divmod(a-part_start, sides)
                            blade, station = divmod(ring, 12)
                            edge = min(edge, sides-1-edge)
                            if station >= 9 or (station >= 3 and edge == 0):
                                band = 0
                            elif edge == sides//2-1:
                                # The staggered shoulders have shorter dark
                                # bevels where the four arms meet the hub.
                                if not ((blade%2 and station in (1, 3)) or
                                        (blade%2 == 0 and station == 0)):
                                    band = 2
                    elif model in ("dart", "dart_far") and material == 6:
                        band = 7 if cross[1] > 0.65*math.sqrt(sum(t*t for t in cross)) else 6
                    elif model in ("sword", "sword_far"):
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if material == 0:
                            # Dark ridge on the broadside, light cutting edges.
                            band = int(abs(z) < 0.39)
                        elif material == 2:
                            band = 3 if cross[1] < 0 or x < -22 else 2
                        elif material == 4:
                            band = 5 if abs(z) < 1 and y > 2.4 else 4
                        else:
                            # G479 shows a dark wrap every three pixels.
                            band = 7 if (x + 0.30*z + 37.28) % 3 < 1.23 else 6
                    elif model == "complete_staff":
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if material == 0:
                            band = 2 if z > 2.45 else 3 if x > 3 else int(z > 1.5)
                        elif material == 1:
                            band = 5 if x < 2 else int(abs(z-2) > 2.6)
                            if x > 2.5 and abs(z-2) > 0.53*(x-2)+2:
                                band = 8
                        elif material == 4:
                            band = 5 if y > 4.95 and z > 0.9 else 4
                        elif material == 6:
                            band = 7 if y > 5.52 and abs(z-2) < 1.5 else 6
                    elif model == "magnifier":
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if material == 0:
                            band = 0 if x < -7.7 else 2 if z+0.5*x < -0.39 else 1
                        elif material == 2:
                            band = 3 if z > 0.9 else 2 if abs(x-3.24) < 1.7 else 1 if y > 1.56 else 0
                        elif z > -0.46:
                            band = 2 if 1.6 < x < 3.8 else 1
                        elif y > 1.9 and ((x-4.75)/1.21)**2 + ((z+1.6)/0.77)**2 < 1:
                            band = 5
                    elif model in ("lock_picks", "lock_picks_far") and material != 4:
                        # The two folds meet at the central binding of G576.
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if material == 3:
                            band = 3 if z < 2 else 2
                        elif x < -6.68 or x > 5.59 or z < (-2 if x < -0.5 else -0.97):
                            band = 1
                        elif y < 1.6 or z > min(1.76, max(0.72, 2.1+0.32*x), 3.08-0.35*x):
                            band = 1
                        elif (1 < x < 2.52 and z < 0) or (x < -5.8 and z > 0):
                            band = 1
                        elif x > 1:
                            band = 2
                    elif model in ("choker", "choker_far") and material == 2:
                        # G574 has a cyan glint on the upper left facet.
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if x < -2.35 and z < 2.45 and y > 2.8:
                            band = 3
                    elif model == "rabbit_foot":
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        # Dark upper edge and pale grey folds on white fur.
                        side = z+0.5*x
                        if side < -2.45 or (1 < x < 1.94 and z < -2.67):
                            band = 2
                        elif x > -0.94 and z < -1.55 and material == 0:
                            band = 4
                        elif material == 0:
                            band = int(side < -2.29 or side > 0.81 or
                                       (y < 2.8 and z < 1.4) or x > -0.02)
                        elif material == 4 and x < 1 and z > -1.42:
                            band = 1
                    elif model in ("corbum", "corbum_far") and material == 0:
                        if len(indices) == 4:
                            sides = 12 if model == "corbum_far" else 16
                            station, edge = divmod(a-part_start, sides)
                            band = corbum_band(station, edge, i)
                        else:
                            band = 3 if p[0] > 0 else 2
                    elif model in ("bones", "bones_far"):
                        # G540 has paired dark sockets and a shaded nasal cavity.
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        ny = cross[1] / math.sqrt(sum(t*t for t in cross))
                        band = 0 if ny > 0.45 else 1 if ny > 0.15 else 2 if ny > -0.5 else 3
                        if material == 1 and y > 5:
                            if ((x-25.43)/2.65)**2 + ((abs(z+0.83)-3.5)/1.82)**2 < 1:
                                band = 4
                            elif x < 23 and abs(z) < 1.65:
                                band = 3
                    elif model in ("ashes", "ashes_far"):
                        # G539 has a dark rear slope and pale ridges.
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        grain = math.sin(2.6*x + 1.7*z) + math.sin(1.9*y - 2.8*z)
                        if z < -3.4 or material:
                            band = 3 if grain > 1.02 else 2 if grain > -0.8 else 1
                        elif y > 1.62 and grain < 0.87:
                            band = 0
                        else:
                            band = 2 if grain > 1.32 else 1
                    elif model == "magical_box":
                        # Frontal colour continues over the right lid edge.
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if material == 0:
                            band = int(abs(cross[2]) < max(abs(cross[0]), abs(cross[1]))
                                       and not (y > 9.93 and x > 4.65))
                        elif material == 4 and (y < 5.84 or (x < -0.62 and y > 8.6)):
                            band = 5
                    elif model in ("pendant", "pendant_far"):
                        # Black G558 cord and mount surround the red stone.
                        y = (p[1]+q[1]+r[1])/3
                        if material == 4:
                            band = 5 if y < 1.33 else 4
                        elif material == 2:
                            band = 3 if y < 0.81 else 2
                        else:
                            band = int(cross[1] < 0.14*math.sqrt(sum(t*t for t in cross)))
                    elif model in ("moonstone", "moonstone_far"):
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        # G557 shows a pale upper left on the inset stone.
                        if material == 4:
                            band = 5 if x+1.9*z < 1.0 and y > 1.96 else 4
                        elif material == 2:
                            band = 3 if y < 1.45 else 2
                        else:
                            band = int(cross[1] < 0.26*math.sqrt(sum(t*t for t in cross)))
                    elif model in ("dawn_mirror", "dawn_mirror_far"):
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        # G563 has dark trim inside the rim and along the grip.
                        if material == 0:
                            radius = ((x+6.65)/8.46)**2 + ((z+2.52-0.044*(x+6.65))/4.08)**2
                            if y > 2 and radius < 0.65:
                                band = 5 if abs(x+5.5+z+2.5) < 0.64 else 4
                            elif x > 1 and z < -1.5:
                                band = 3
                            elif z > -2.5 and 0.65 < radius < 0.91:
                                band = 1
                        elif x > 13 and z < 5.37:
                            band = 3
                        elif x > 7 and abs(z-0.46*x+1.47) < 0.51:
                            band = 1
                    elif model in ("rope", "rope_far"):
                        # G571 has lit ridges and dark seams between turns.
                        length = math.sqrt(sum(t*t for t in cross))
                        band = 2 if cross[1] < 0.13*length else int(cross[2] > 0.04*length)
                    elif model == "wand":
                        # Black tips, dark wood and the two bright G530 collars.
                        column = 10.5+(p[0]+q[0]+r[0])/3
                        if 5.5 < column < 6.5 or 10.5 < column < 13.5:
                            band = 2
                        elif 2.5 < column < 18.5:
                            band = 1
                    elif model in ("horn", "horn_far"):
                        if len(indices) == 4:
                            band = horn_band(material, model == "horn_far",
                                             a-part_start, p, vertices[indices[-1]])
                        elif material == 2:
                            band = 3 if p[1] > 3 else 2
                    elif model in ("dragon_spit", "dragon_spit_far") and material == 2:
                        # G531. The sloped shoulder in dragon_spit.pipe
                        # crosses row 1 (z=-0.5) at column 45.56.
                        x, z = ((p[k]+q[k]+r[k])/3 for k in (0, 2))
                        band = 3 if z > 0.06 or x + 0.625*(z+0.5) > 21.56 else 2
                    elif model in ("sceptre", "sceptre_far"):
                        # G529. Keep the red inlay on the lower stem and
                        # stagger its two cuts at the neck of the fork.
                        x = 36 + (p[0]+vertices[indices[-1]][0])/2
                        if material == 1:
                            z = (p[2]+q[2]+r[2])/3
                            band = int(9 < x < 55.51 and z > 0.53)
                            if 57.43 < x < 58.49:
                                band = int(0 < z < 0.47 or z > 1.1)
                            elif 58.49 < x < 59.38:
                                band = int(z > 0.47)
                        elif material == 2 and len(indices) == 4:
                            # Follow the facets of the octagonal stone.
                            edge = (a-part_start) % 8
                            if x < 68.39:
                                bright = (edge == 1 and x > 61.73) or (edge == 2 and 62.49 < x < 63.13)
                            else:
                                bright = x < 69.12 and edge in (0, 2)
                            band = 3 if bright else 2
                    elif model in ("serpent_staff", "serpent_staff_far"):
                        if len(indices) == 4:
                            band = serpent_band(material, model == "serpent_staff_far",
                                                a-part_start, p, vertices[indices[-1]])
                        elif material == 2:
                            band = 4
                        elif material == 1:
                            band = 3
                    elif model in ("vorpal_blade", "vorpal_blade_far"):
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        if material == 0:
                            # G541 has a black pommel, then two brown tones.
                            sides = 10 if model == "vorpal_blade_far" else 14
                            station = (a-part_start)//sides
                            band = 4 if station < 5 or station >= 12 else int(abs(z+0.5) > 1)
                        elif material == 2:
                            # The raised ridge is polished on both faces.
                            # Leave a gap at station 30 before the last glint.
                            sides = 8 if model == "vorpal_blade_far" else 12
                            station = (a-part_start)//sides
                            section = {(index-part_start) % sides for index in (a, b, c)}
                            if ((station < 30 or station == 31) and len(section) == 2 and
                                    section & {sides//4, 3*sides//4}):
                                band = 3
                        elif material == 4:
                            # Polished facets on the two hooks and along the
                            # diagonal guard. Both cuts keep the six upper edges.
                            sides = 10 if model == "vorpal_blade_far" else 12
                            station, edge = divmod(a-part_start, sides)
                            if len(indices) == 4 and (
                                    (station == 2 and edge < 2) or (station == 3 and edge < 3) or
                                    (station in (6, 10) and edge in (3, 4)) or
                                    (station == 7 and edge == 2 and z > 2.3) or
                                    (station in (8, 9) and edge == 3) or
                                    (station == 9 and edge == 4 and z < -0.5) or
                                    (station == 16 and edge == 1)):
                                band = 3
                        else:
                            # Silver wrap, dark return and flared right edge.
                            band = 4 if z > 1.35 else 5 if z > 0.6 else 7 if x > -26.8 else 6
                    elif model == "mace":
                        # G520. The Bob profile separates polished bevels
                        # and the inlaid rib from the dark iron cheeks.
                        x = (p[0]+q[0]+r[0])/3 + 31.5
                        z = (p[2]+q[2]+r[2])/3
                        if material == 0:
                            edge = (indices[0]-part_start) % 12
                            # Interrupted wood grain with a broad highlight
                            # on the pommel and flared collar.
                            worn = (x < 0.47 or 9.5 < x < 10.5 or 11.5 < x < 12.48 or
                                    17.5 < x < 18.5 or 23.5 < x < 26.5 or
                                    32.5 < x < 33.5 or 35.5 < x < 38.5)
                            if x < 2.47:
                                lit = edge == 2 or (x > 1.55 and edge in (0, 1))
                            elif 12.48 < x < 14.59:
                                lit = edge == 2 or (x > 13.55 and edge in (1, 3))
                            elif 14.59 < x < 15.58 or 27.5 < x < 29.66 or x > 41.5:
                                lit = edge in (0, 1) or (27.5 < x < 28.5 and edge == 2)
                            else:
                                lit = edge == 1
                            band = int(worn or not lit or len(indices) != 4)
                        elif material == 2:
                            edge = (indices[0]-part_start) % 16
                            band = 2 if edge in (2, 3, 9, 10, 11, 12) and len(indices) == 4 else 3
                        elif material == 4:
                            band = 5 if z > 1 or (x > 61.5 and z > 0) else 4
                    elif model in ("staff", "staff_far"):
                        # G510 highlights the upper left quadrant in row 1.
                        # The wooden end from column 60 is uniformly dark.
                        x, y, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        bright = -1 < z < 0 and y > 3
                        if material == 0:
                            band = 0 if bright and x < 28 else 1
                        elif z > 1:
                            band = 4
                        elif bright and x > -31:
                            band = 3
                    elif model in ("arrow", "arrow_far"):
                        if material == 0:
                            band = 1 if cross[1] < 0 else 0
                        elif material == 2:
                            # G456 has a shaded leading bevel.
                            if cross[0] > 0.21*math.sqrt(sum(t*t for t in cross)):
                                band = 3
                        elif material == 4:
                            # G515 has seven alternating 8/11 stripes.
                            # Undo the one-pixel sweep on both feathers.
                            x = (p[0]+q[0]+r[0])/3
                            z = abs(p[2]+q[2]+r[2])/3
                            taper = max(0, z-1.5)
                            t = (x+21+z-taper)/(1-taper/7)
                            band = 4 + min(6, max(0, math.floor(t))) % 2
                    elif model in ("slayer", "slayer_far"):
                        if material == 2:
                            # G467 shows a shaded leading bevel.
                            if cross[0] < -0.19*math.sqrt(sum(t*t for t in cross)):
                                band = 3
                        elif material == 4:
                            # G545 and G467 show two lighter diagonal barbs.
                            x = (p[0]+q[0]+r[0])/3
                            z = abs(p[2]+q[2]+r[2])/3
                            if min(abs(x-z-14), abs(x-z-18)) < 0.45:
                                band = 5
                    elif model in ("axe", "axe_far"):
                        ny = cross[1] / math.sqrt(sum(t*t for t in cross))
                        if material == 0:
                            # The lip is halfway around either symmetric
                            # section. Retain the bevel and cheek bands
                            # immediately beside it on both faces.
                            width = 10 if model == "axe_far" else 16
                            section = {index % width for index in (a, b, c)}
                            if len(section) == 2:
                                distance = min(abs(j - width//2) for j in section)
                                if distance < 3:
                                    band = (2, 3, 1)[distance]
                        elif material == 4:
                            band = 3 if ny > 0.96 else 4 if cross[2] < 0 else 5
                        else:
                            band = 6 if ny > 0.55 and cross[2] < 0 else 7
                    elif model in ("dagger", "dagger_far") and material == 0:
                        # G459 has a continuous darker longitudinal ridge.
                        if abs(p[2]+q[2]+r[2]) < 1.15:
                            band = 1
                    elif model in ("bow", "bow_far") and material == 0:
                        # G513 has a dark grip core and pale limb edges.
                        x = (p[0]+q[0]+r[0])/3
                        ny = cross[1] / math.sqrt(sum(t*t for t in cross))
                        if -4.4 <= x <= 4.4:
                            band = 5
                        elif ny < 0.4:
                            band = 1
                        elif x < -10 and ny < 0.8:
                            band = 2
                    elif model in ("crossbow", "crossbow_far"):
                        ny = cross[1] / math.sqrt(sum(t*t for t in cross))
                        if material == 0:
                            band = 1 if abs(ny) > 0.6 else 0
                        elif material == 2:
                            band = 4 if ny > 0.5 else 3 if ny < -0.5 else 2
                    elif model in ("stick", "stick_far"):
                        # Only palette 3 and 5 occur above the G549 shadow.
                        ny = cross[1] / math.sqrt(sum(t*t for t in cross))
                        x, _, z = ((p[k]+q[k]+r[k])/3 for k in range(3))
                        band = int(ny < 0.6 or math.sin(4*z+math.sin(0.55*x)) < 0.2)
                    elif model in ("wood_club", "wood_club_far"):
                        sides = 16 if model == "wood_club_far" else 30
                        station, edge = divmod(a-part_start, sides)
                        if len(indices) == 4 and edge < 11:
                            band = wood_club_band(station, edge, i)
                        else:
                            # Carry the shaded rim under the wood and
                            # leave both end-grain caps the bark colour.
                            rim_end = 13 if model == "wood_club_far" else 19
                            band = 2 if len(indices) == 4 and edge < rim_end else 1
                    triangles.append((a, b, c, band))
    if len(vertices) != len(source_indices):
        # Capped lofts must use every source and centre vertex, with
        # exactly one oppositely wound neighbour across each edge.
        edges = {(u, v) for a,b,c,_ in triangles for u,v in ((a,b),(b,c),(c,a))}
        if len({u for u,_ in edges}) != len(vertices):
            raise ValueError(f"{model} has unused vertices in a capped loft")
        if len(edges) != 3*len(triangles) or any((v,u) not in edges for u,v in edges):
            raise ValueError(f"{model} has an open or reversed edge in a capped loft")
    food_heights = {"apple_far": 13, "shank_far": 11,
                    "cheese_far": 15, "corn_far": 10, "bread": 16, "bread_far": 16, "worm_round": 23, "worm_round_far": 23,
                    "screamer_slice": 23,
                    "screamer_slice_far": 23, "dragon_steak": 10, "dragon_steak_far": 10}
    if model in food_heights and vertices:
        # G570 has 24 rows but its uppermost row contains only shadow.
        low, high = min(p[1] for p in vertices), max(p[1] for p in vertices)
        if high <= low:
            raise ValueError("Flat food geometry")
        height = food_heights[model]
        vertices = [(x, (y-low)*height/(high-low), z) for x, y, z in vertices]
    # Food uses the extended actor packet.
    budget = 24300 if model in food_heights else 6144
    if not vertices or not triangles or len(vertices) > 65535 or len(triangles)*3 > budget:
        raise ValueError("Model exceeds runtime budget")
    item_models = ("chest_far", "corbum", "corbum_far", "amulet", "key", "coin_stamp", "waterskin_far", "waterskin_strap",
                   "flask_stop", "corn_husk", "cheese_wax", "apple_stem", "shank_bone", "gem", "round_potion", "round_potion_far", *food_heights)
    point_type = "Point" if model in item_models else "SwordPoint"
    lines = ["/* Generated by tools/csb_models/export_morningstar.py. */",
             f"static const {point_type} {model}_points[] = {{"]
    lines += ["    {%0.7ff,%0.7ff,%0.7ff}," % p for p in vertices]
    face_type = ("FoodFace" if model in food_heights else
                 "struct { unsigned short a,b,c; unsigned char material; }")
    lines += ["};", f"static const {face_type}",
              f"{model}_faces[] = {{"]
    lines += ["    {%d,%d,%d,%d}," % face for face in triangles]
    lines += ["};"]
    args.output.write_text("\n".join(lines)+"\n")
    print(f"{model}: {len(vertices)} vertices, {len(triangles)} triangles")


if __name__ == "__main__":
    main()
