"""DM1 Modern rest-space joints and skin weights for the editable GLB export.

Heads use the native mesh's normalized Y-up coordinates. Named part ranges
are half-open and refer to the assembled Bob rest pose, not source GLB IDs.
"""
from math import dist


class Rig:
    def __init__(self, mesh):
        self.kind = mesh["type"]
        self.points = [p[:3] for p in mesh["vertices"]]
        self.joints = []
        self.weights = [None] * len(self.points)
        self.root = self.add("Root", -1, (0, 0, 0))

    def add(self, name, parent, head):
        self.joints.append(dict(name=name, parent=parent, head=list(head)))
        return len(self.joints)-1

    def center(self, start, end):
        return [sum(c)/(end-start) for c in zip(*self.points[start:end])]

    def bind(self, start, end, bone):
        for i in range(start, end):
            self.weights[i] = [[bone, 1.0]]

    def blend(self, i, a, b, t):
        t = min(1.0, max(0.0, t))
        self.weights[i] = [[j, w] for j, w in ((a, 1-t), (b, t)) if w > 0]

    def chain(self, name, parent, heads):
        result = []
        for i, head in enumerate(heads):
            parent = self.add(f"{name}.{i+1:02d}", parent, head)
            result.append(parent)
        return result

    def limb(self, i, bones):
        """Blend around successive joint pivots along their local axis."""
        p = self.points[i]
        for a, b in zip(bones, bones[1:]):
            h, k = self.joints[a]["head"], self.joints[b]["head"]
            t = sum((x-y)*(z-y) for x, y, z in zip(p, h, k)) / dist(h, k)**2
            if t < 1.18:
                self.blend(i, a, b, (t-0.82)/0.36)
                return
        self.bind(i, i+1, bones[-1])


def dragon(r):
    # G665–668. Keep the two runtime pitch pivots in the normalized pose.
    torso = r.add("Thorax", r.root, (0, .85, -.2))
    neck = r.add("Neck", torso, (0, 1.03, 1.01))
    jaw = r.add("Mandible", neck, (0, .72, 1.37))
    r.bind(0, 90, jaw)
    r.bind(90, 1210, torso)
    r.bind(1210, 2634, neck)
    r.bind(2276, 2562, jaw)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        hip = r.add("Haunch"+suffix, torso, (sign*.69, .94, -.88))
        hock = r.add("Hock"+suffix, hip, (sign*1.1, .47, -1.05))
        for i in range(477, 1057):
            x, y, z = r.points[i]
            if (x >= 0) == side:
                r.blend(i, hip, hock, (.58-y)/.25)
        arm = r.add("Shoulder"+suffix, torso, (sign*.72, 1.05, .34))
        elbow = r.add("Elbow"+suffix, arm, (sign*1.4, .72, .46))
        wrist = r.add("Wrist"+suffix, elbow, (sign*1.35, .22, .88))
        for i in range(2634+193*side, 2827+193*side):
            r.blend(i, arm, elbow, (.83-r.points[i][1])/.25)
        for start, n, joint in ((3020, 106, arm), (3232, 91, elbow),
                                (3414, 102, wrist), (3618, 72, wrist)):
            r.bind(start+side*n, start+(side+1)*n, joint)
    # The 23 twelve-point tail rings double back over the shoulders.
    sections = [r.center(i, i+12) for i in range(3762, 4038, 12)]
    tail = r.chain("Tail", torso, sections[::4])
    for ring in range(23):
        j = min(ring//4, len(tail)-2)
        for i in range(3762+12*ring, 3774+12*ring):
            r.blend(i, tail[j], tail[j+1], ring/4-j)


def skeleton(r):
    # G619–622. The left foot crosses X=0. Use the actual bone groups.
    pelvis = r.add("Pelvis", r.root, (.13, .89, -.02))
    spine = r.add("Spine", pelvis, (.13, 1.02, -.03))
    neck = r.add("Neck", spine, (.13, 1.48, .01))
    jaw = r.add("Mandible", neck, (.13, 1.56, .055))
    r.bind(0, 859, neck)
    r.bind(465, 557, jaw)
    r.bind(859, 1582, spine)
    r.bind(1582, 1713, pelvis)
    for side, suffix in enumerate((".L", ".R")):
        hip = r.add("Hip"+suffix, pelvis, ((0, .26)[side], .88, 0))
        knee = r.add("Knee"+suffix, hip, r.center(1825+86*side, 1911+86*side))
        ankle = r.add("Ankle"+suffix, knee, r.center(2213+42*side, 2255+42*side))
        shoulder = r.add("Shoulder"+suffix, spine, ((-.09, .35)[side], 1.41, .02))
        elbow = r.add("Elbow"+suffix, shoulder, [(-.19, 1.16, .08), (.44, 1.11, .08)][side])
        wrist = r.add("Wrist"+suffix, elbow, r.center(2829+42*side, 2871+42*side))
        for start, n, joint in ((1713, 56, hip), (1825, 86, hip), (1997, 42, knee),
                                (2081, 42, knee), (2165, 24, knee), (2213, 42, ankle),
                                (2297, 150, ankle), (2597, 56, shoulder), (2709, 30, elbow),
                                (2769, 30, elbow), (2829, 42, wrist), (2913, 138, wrist)):
            r.bind(start+side*n, start+(side+1)*n, joint)
        if side:
            r.bind(3340, 4018, wrist)
        else:
            r.bind(3189, 3340, wrist)


def paired(r, side, groups):
    """Consecutive L/R groups, with the right part starting at the midpoint."""
    for start, mid, end, bone in groups:
        r.bind(mid if side else start, end if side else mid, bone)


def biped(r):
    # Hip, shoulder, elbow and wrist anchors for each source guard pose.
    # Imported Giggler and Mummy need regional weights. The others have
    # separate Bob groups, including weapons that travel with the grip.
    k = r.kind
    hip_y, chest_y, neck_y, shoulder, elbows, wrists = {
        2: (.61, .83, 1.07, .42, [(-.53, 1.03, .44), (.53, 1.03, -.44)],
            [(-.62, .84, .72), (.62, .84, -.68)]),
        9: (.87, 1.03, 1.43, .39, [(-.47, 1.12, .23), (.48, 1.12, .27)],
            [(-.1, 1.28, .53), (.05, 1.3, .54)]),
        10: (.88, 1.08, 1.47, .212, [(-.24, 1.125, .068), (.24, 1.125, .068)],
             [(-.226, 1.163, .357), (.226, 1.004, .357)]),
        16: (.78, .96, 1.17, .31, [(-.49, .96, .01), (.37, 1.05, .08)],
             [(-.55, .81, .16), (.41, 1.30, .41)]),
        18: (.9, 1.04, 1.43, .405, [(-.64, 1.04, .08), (.51, 1.05, .13)],
             [(-.50, .91, .37), (.70, 1.4, .26)]),
        22: (.82, 1.05, 1.37, .39, [(-.5, 1.0, .14), (.5, 1.0, .14)],
             [(-.29, 1.09, .47), (.29, 1.09, .47)]),
    }[k]
    pelvis = r.add("Pelvis", 0, (0, hip_y, 0))
    spine = r.add("Spine", pelvis, (0, chest_y, 0))
    neck = r.add("Neck", spine, (0, neck_y, .07))
    for i, (x, y, z) in enumerate(r.points):
        if y > neck_y-.07:
            r.blend(i, spine, neck, (y-neck_y+.07)/.12)
        else:
            r.blend(i, pelvis, spine, (y-hip_y)/.18)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        x = sign*shoulder
        arm = r.add("Shoulder"+suffix, spine, (x, 1.345 if k == 10 else neck_y-.06, -.035))
        elbow = r.add("Elbow"+suffix, arm, elbows[side])
        hand = r.add("Wrist"+suffix, elbow, wrists[side])
        leg = r.add("Hip"+suffix, pelvis, (.51*x, hip_y, 0))
        knee = r.add("Knee"+suffix, leg, (.7*x, hip_y*.55, .07))
        foot = r.add("Ankle"+suffix, knee, (.8*x, .12, -.076*sign if k == 10 else 0))
        if k in (2, 10):
            for i, (vx, y, z) in enumerate(r.points):
                if (vx >= 0) != side:
                    continue
                if k == 10:
                    # G613 projects both hands forward, the high one on screen left.
                    is_arm = .82 < y < 1.43 and (abs(vx) > .188 or z > .255)
                else:
                    is_arm = .38 < y < 1.23 and abs(vx) > .4
                if is_arm:
                    r.limb(i, (arm, elbow, hand))
                elif y < hip_y:
                    r.limb(i, (leg, knee, foot))
        elif k == 9:
            paired(r, side, [(952,1045,1139,leg), (1139,1278,1417,knee),
                             (1417,1520,1625,foot), (2705,3100,3383,hand)])
            for i in range(2540 if side else 2375, 2705 if side else 2540):
                r.limb(i, (arm, elbow, hand))
            r.bind(1625, 2375, neck)
        elif k == 16:
            for i in range(1490+308*(1-side), 1798+308*(1-side)):
                r.limb(i, (leg, knee, foot))
            paired(r, 1-side, [(2106,2258,2410,foot), (2410,2530,2650,foot)])
            r.bind(0, 720, neck)
            if side:
                r.bind(3013, 3125, arm)
                r.bind(3125, 3223, elbow)
                r.bind(3223, 3481, hand)
            else:
                for i in range(2650, 2815):
                    r.limb(i, (arm, elbow, hand))
                r.bind(2815, 3013, hand)
        elif k == 18:
            r.bind(577, 1243, neck)
            paired(r, 1-side, [(1243,1413,1582,arm), (1582,1642,1702,arm),
                               (1702,1814,1926,elbow), (1926,1974,2022,elbow),
                               (2022,2070,2118,elbow), (2118,2166,2214,elbow),
                               (2214,2315,2416,elbow), (2416,2526,2636,hand),
                               (2636,2709,2782,hand), (2782,2845,2908,hand),
                               (2908,2968,3028,hand), (3028,3196,3364,leg),
                               (3364,3533,3703,knee), (3703,3819,3935,foot)])
        else:
            r.bind(122, 284, neck)
            r.bind(838, 1349, neck)
            paired(r, 1-side, [(1349,1391,1433,arm), (1433,1604,1775,elbow),
                               (1775,1855,1935,hand), (1935,1985,2035,leg),
                               (2035,2075,2115,knee), (2115,2139,2163,foot),
                               (2163,2187,2211,foot), (2211,2253,2295,knee),
                               (2295,2337,2379,knee), (2379,2421,2463,foot),
                               (2463,2625,2787,leg)])


def robes(r):
    k = r.kind
    robe = r.add("Robe", 0, (0, .15, 0))
    chest = r.add("Chest", robe, (0, .82, 0))
    neck = r.add("Neck", chest, (0, 1.21 if k == 14 else 1.37, 0))
    for i, (_, y, _) in enumerate(r.points):
        if y > 1.24:
            r.blend(i, chest, neck, (y-1.24)/.16)
        else:
            r.blend(i, robe, chest, (y-.65)/.35)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        arm = r.add("Shoulder"+suffix, chest, (sign*.25, 1.24, .01))
        elbow = r.add("Elbow"+suffix, arm, (sign*.32, .89, .09))
        hand = r.add("Wrist"+suffix, elbow, (sign*.26, {14:.73,23:.7,25:.95,26:.94}[k], .23))
        if k == 14:
            r.bind(0, 1622, neck)
            paired(r, 1-side, [(2335,2455,2575,arm), (2575,2635,2695,elbow),
                               (2695,2737,2779,elbow), (2779,3122,3465,hand),
                               (3465,3505,3545,elbow), (3723,3793,3863,arm)])
            r.bind(3545, 3723, neck)
            r.bind(3863, 4055, chest)
        elif k == 23:
            paired(r, side, [(1604,1734,1864,arm), (1864,1898,1932,elbow)])
            if not side:
                r.bind(1932, 2102, hand)
            else:
                r.bind(1898, 1932, hand)
                r.bind(1780, 1864, elbow)
            r.bind(2396, 2782, neck)
        else:
            hands, sleeves, cuffs = ((1435,3537,3709) if k == 25 else (1778,2767,2939))
            r.bind(0, 1092, neck)
            r.bind(hands, 1643 if k == 25 else 2365, neck)
            for i in range(sleeves, cuffs):
                x, y, z = r.points[i]
                if (x >= 0) == side:
                    r.blend(i, arm, elbow, (1.17-y)/.2)
            for i in range(cuffs, 4045 if k == 25 else 3027):
                if (r.points[i][0] >= 0) == side:
                    r.bind(i, i+1, hand)
            for i in range(1092, hands):
                if (r.points[i][0] >= 0) == side:
                    r.bind(i, i+1, hand)


def scorpion(r):
    shell = r.add("Carapace", 0, (0, .45, .05))
    r.bind(0, 947, shell)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        jaw = r.add("Mandible"+suffix, shell, (sign*.1, .41, .61))
        odd = r.add("LegsOdd"+suffix, shell, (sign*.35, .43, .04))
        even = r.add("LegsEven"+suffix, shell, (sign*.35, .43, -.31))
        arm = r.add("Arm"+suffix, shell, (sign*.32, .39, .25))
        claw = r.add("Pincer"+suffix, arm, (sign*.71, .47, .64))
        thumb = r.add("Thumb"+suffix, claw, (sign*.83, .55, .82))
        r.bind(947+371*side, 1132+371*side, odd)
        r.bind(1132+371*side, 1318+371*side, even)
        paired(r, side, [(857,902,947,jaw), (1689,1781,1873,arm),
                         (1873,2026,2179,claw), (2179,2254,2329,thumb)])
    tail = r.chain("Tail", shell, [(0,.53,-.72), (0,.81,-1), (0,1.14,-1),
                                    (0,1.47,-.81), (0,1.64,-.45), (0,1.67,-.07),
                                    (0,1.58,.29), (0,1.28,.6)])
    for i, start in enumerate(range(2329, 2725, 66)):
        r.bind(start, start+66, tail[i])
    r.bind(2725, 2813, tail[-2])
    r.bind(2813, 2860, tail[-1])


def wasp(r):
    thorax = r.add("Thorax", 0, (0, .69, .02))
    head = r.add("Head", thorax, (0, .72, .29))
    abdomen = r.add("Petiole", thorax, (0, .63, -.25))
    stinger = r.add("Stinger", abdomen, (0, .23, -1.15))
    r.bind(0, 464, abdomen)
    r.bind(464, 504, stinger)
    r.bind(504, 1229, head)
    r.bind(1229, 1464, thorax)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        jaw = r.add("Mandible"+suffix, head, (sign*.11, .57, .58))
        antenna = r.add("Antenna"+suffix, head, (sign*.13, .85, .61))
        arm = r.add("Foreleg"+suffix, thorax, (sign*.2, .53, .2))
        wrist = r.add("Carpus"+suffix, arm, (sign*.54, .72, .44))
        mid = r.add("Midleg"+suffix, thorax, (sign*.26, .57, .02))
        rear = r.add("Hindleg"+suffix, thorax, (sign*.2, .54, -.12))
        wing = r.add("Wing"+suffix, thorax, (sign*.23, .79, .062))
        paired(r, side, [(504,564,624,jaw), (624,671,718,antenna),
                         (1464,1503,1542,arm), (1542,1624,1706,wrist),
                         (1706,1820,1934,mid), (1934,2055,2176,rear),
                         (2176,2188,2200,wrist), (2200,2212,2224,mid), (2224,2236,2248,rear)])
        for i in range(2248, 2872):
            if (r.points[i][0] >= 0) == side:
                r.bind(i, i+1, wing)


def oitu(r):
    shell = r.add("Carapace", 0, (0, 1, 0))
    r.bind(0, 2710, shell)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        hip = r.add("Hip"+suffix, shell, (sign*.31, 1.24, sign*.09))
        knee = r.add("Knee"+suffix, hip, r.center(2182+42*side, 2224+42*side))
        ankle = r.add("Ankle"+suffix, knee, r.center(1378+24*side, 1402+24*side))
        rear = r.add("Hindleg"+suffix, shell, (sign*.39, 1.08, -sign*.14))
        jaw = r.add("Mandible"+suffix, shell, (sign*.25, .8, -.12))
        fang = r.add("Fang"+suffix, jaw, (sign*.47, .57, .42))
        paired(r, side, [(898,948,998,hip), (998,1022,1046,hip), (1046,1070,1094,hip),
                         (1094,1164,1234,knee), (1234,1306,1378,knee), (1378,1402,1426,ankle),
                         (1426,1490,1554,ankle), (1554,1617,1680,rear), (1680,1720,1760,rear),
                         (1760,1830,1900,jaw), (1900,1940,1980,fang), (1980,2012,2044,fang),
                         (2044,2068,2092,fang), (2182,2224,2266,knee), (2266,2298,2330,knee),
                         (2330,2354,2378,jaw), (2378,2410,2442,jaw), (2442,2484,2526,fang)])


def serpent(r):
    # The Bob spline runs from tip to throat. Bind by ring rather than
    # proximity so adjacent loops can be posed separately.
    worm = r.kind == 15
    count = 73 if worm else 65
    centers = [r.center(i, i+16) for i in range(0, 16*count, 16)]
    body = r.chain("Spine", 0, centers[::8])
    for ring in range(count):
        j = min(ring//8, len(body)-2)
        for i in range(16*ring, 16*ring+16):
            r.blend(i, body[j], body[j+1], ring/8-j)
    if worm:
        r.bind(1168, 1200, body[0])
        mouth = r.add("Mouth", body[-1], (0, .43, .86))
        r.bind(1200, 2638, mouth)
        for side, sign in enumerate((-1, 1)):
            hook = r.add("Hook"+(".L" if sign < 0 else ".R"), mouth, (sign*.47, .34, 1.18))
            r.bind(2638+side*88, 2726+side*88, hook)
    else:
        skull = r.add("Skull", body[-1], (.05, 1, .36))
        jaw = r.add("Mandible", skull, (.05, .97, .44))
        r.bind(1040, 2183, skull)
        for a,b in [(1040,1127), (1307,1339), (1895,2057), (2141,2183)]:
            r.bind(a, b, jaw)
        r.bind(2623, 2674, body[3])
        r.bind(2674, 2782, skull)
        for side, sign in enumerate((-1, 1)):
            wing = r.add("Wing"+(".L" if sign < 0 else ".R"), body[-2], (sign*.08, .89, .14))
            paired(r, side, [(2183,2243,2303,wing), (2303,2343,2383,wing), (2383,2503,2623,wing)])
            for i in range(2782, 3258):
                if (r.points[i][0] >= 0) == side:
                    r.bind(i, i+1, wing)


def slime(r):
    mantle = r.add("Mantle", 0, (0, .39, 0))
    hood = r.add("Hood", mantle, (0, 1.22, .31))
    for i, (_, y, _) in enumerate(r.points):
        r.blend(i, mantle, hood, (y-.88)/.48)
    # G588 has five seven-sided tubes on the imported mantle.
    for n, start in enumerate(range(1501, 2166, 133)):
        bones = r.chain(f"Siphon{n+1}", hood, [r.center(i, i+7) for i in
                                              (start, start+42, start+84)])
        for i in range(133):
            t = (i//7)/6
            j = min(1, int(t))
            r.blend(start+i, bones[j], bones[j+1], t-j)


def eye(r):
    orb = r.add("Orb", 0, (0, .65, 0))
    r.bind(0, 2786, orb)
    # Five pairs of eight-segment stalks. Lenses and pupils share a pivot.
    for n, start in enumerate(range(1652, 2732, 216)):
        for side in range(2):
            stem = start+54*side
            name = f"Stalk{n+1}." + ("R" if side else "L")
            joint = r.add(name, orb, r.center(stem, stem+6))
            lens = r.add(name+".Eye", joint, r.center(stem+48, stem+54))
            for i in range(54):
                r.blend(stem+i, joint, lens, (i//6-5)/3)
            paired(r, side, [(start+108,start+150,start+192,lens),
                             (start+192,start+204,start+216,lens)])


def rat(r):
    body = r.add("Thorax", 0, (0, .8, -.2))
    neck = r.add("Neck", body, (0, .75, .87))
    jaw = r.add("Mandible", neck, (0, .54, 1.16))
    tail = r.add("Tail", body, (0, .64, -1.08))
    for sign, suffix in [(-1, ".L"), (1, ".R")]:
        fore = r.add("Foreleg"+suffix, body, (.32*sign, .62, .55))
        back = r.add("Haunch"+suffix, body, (.41*sign, .65, -.63))
        for i, (x, y, z) in enumerate(r.points):
            if (x >= 0) != (sign > 0):
                continue
            if z > .89:
                r.blend(i, neck, jaw, (.57-y)/.14)
            elif z < -1.1:
                r.blend(i, body, tail, (-z-1.1)/.33)
            else:
                r.blend(i, body, fore if z > 0 else back, (.59-y)/.32)


def ruster(r):
    shell = r.add("Shell", 0, (0, .78, 0))
    head = r.add("Head", shell, (0, .64, .69))
    r.bind(0, len(r.points), shell)
    for sign, suffix in [(-1, ".L"), (1, ".R")]:
        antenna = r.add("Feeler"+suffix, head, (sign*.22, .89, 1.05))
        legs = [r.add(name+suffix, shell, (sign*.345, .52, z))
                for name, z in (("Foreleg", .499), ("Midleg", 0), ("Hindleg", -.502))]
        for i, (x, y, z) in enumerate(r.points):
            if (x >= 0) != (sign > 0):
                continue
            if z > .81:
                r.blend(i, head, antenna, (y-.85)/.38)
            elif abs(x) > .43 and y < 1:
                j = 0 if z > .25 else 1 if z > -.25 else 2
                r.blend(i, shell, legs[j], (abs(x)-.43)/.23)


def ghost(r):
    hood = r.add("Hood", 0, (0, 1.51, 0))
    r.bind(0, 1509, hood)
    for side, sign in enumerate((-1, 1)):
        suffix = ".L" if sign < 0 else ".R"
        arm = r.add("Shoulder"+suffix, hood, (sign*.23, 1.54, 0))
        hand = r.add("Hand"+suffix, arm, (sign*.44, 1.15, -.05))
        veil = r.add("Wisp"+suffix, hood, (sign*.15, 1.21, 0))
        paired(r, side, [(305,377,449,arm), (961,1065,1169,veil), (1373,1405,1437,hand)])
        for a in range(449, 961, 128):
            claw = r.add(f"Claw{(a-449)//128+1}"+suffix, hand, r.center(a+64*side, a+64*side+8))
            r.bind(a+64*side, a+64*side+64, claw)
        if side:
            r.bind(1461, 1509, veil)
        else:
            r.bind(1437, 1461, arm)
    r.bind(1331, 1373, r.root)


def coils(r):
    core = r.add("Core", 0, (0, 1.6, 0))
    r.bind(0, 162, core)
    for n, (a, b, sparks, end, extra, stop) in enumerate([
            (162,346,1628,1904,1058,1196), (346,538,1904,2192,1196,1340),
            (538,738,2192,2492,1484,1550), (738,930,2492,2780,1340,1484),
            (930,1058,2780,2972,1550,1628)]):
        coil = r.add(f"Coil{n+1}", core, r.center(a, a+8))
        trail = r.add(f"Trail{n+1}", coil, r.center(a+(b-a)//16*8, a+(b-a)//16*8+8))
        for i in range(a, b):
            r.blend(i, coil, trail, ((i-a)//8*8/(b-a)-.39)/.22)
        for i in range(sparks, end):
            r.blend(i, coil, trail, ((i-sparks)//12*12/(end-sparks)-.39)/.22)
        for i in range(extra, stop):
            r.blend(i, coil, trail, (1.1-r.points[i][1])/.5)


def water(r):
    pool = r.add("Pool", 0, (0, .25, 0))
    crest = r.add("Crest", pool, (0, .78, 0))
    r.bind(0, 649, pool)
    r.bind(649, 2809, crest)
    for n, start in enumerate(range(1513, 1813, 60)):
        spout = r.add(f"Spout{n+1}", crest, r.center(start, start+6))
        r.bind(start, start+60, spout)
        if not n:
            r.bind(2191, 2233, spout)
    for n, start in enumerate(range(1813, 2191, 42)):
        drop = r.add(f"Drop{n+1}", crest, r.center(start, start+42))
        r.bind(start, start+42, drop)


def vertical(r):
    # These forms deform in courses. Keep the floor fixed and give the
    # upper sections separate controls instead of invented limbs.
    names, heights = {
        6: (("Roots", "Trunk", "Stalks", "Crown"), (.1, .49, .88, 1.32)),
        7: (("Foundation", "Stones", "Cap"), (.1, .55, 1.14)),
        11: (("Coals", "Flame", "Forks", "Tips"), (.08, .42, .83, 1.35)),
    }[r.kind]
    bones = []
    for name, height in zip(names, heights):
        bones.append(r.add(name, bones[-1] if bones else 0, (0, height, 0)))
    for i in range(len(r.points)):
        r.limb(i, bones)


RECIPES = {1: slime, 3: eye, 4: rat, 5: ruster, 6: vertical, 7: vertical, 8: ghost,
           11: vertical, 19: coils, 20: water, 0: scorpion, 13: serpent, 15: serpent, 17: wasp, 21: oitu, 12: skeleton, 24: dragon, **dict.fromkeys((2,9,10,16,18,22), biped),
           **dict.fromkeys((14,23,25,26), robes)}


def build_bindings(mesh):
    creature = mesh["type"]
    # Do not silently transfer hand-reviewed ranges to a different LOD.
    counts = (2860,2793,2667,2786,2776,3814,2987,2704,1509,3583,2738,2804,
              4018,3258,4055,2814,3811,2872,3935,2972,2809,2710,2787,2782,
              4038,4045,3931)
    if creature not in RECIPES or len(mesh["vertices"]) != counts[creature]:
        raise ValueError(f"{creature}: review rest topology before binding")
    rig = Rig(mesh)
    RECIPES[creature](rig)
    for i, influences in enumerate(rig.weights):
        if not influences:
            raise ValueError(f"{creature}: vertex {i} has no skin binding")
    return dict(type=creature, joints=rig.joints, weights=rig.weights)
