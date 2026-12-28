# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""Shows which limbs every skeleton in the game gets from src/Bodies.h.

usage: check_bodies.py bones.txt    (one skeleton a line: path, then its names, separated by tabs)
"""
import re
import sys

parts = re.findall(r"\{ Limb::k(\w+), Body::k(\w+), \{ ([^{}]*) \} \}", open("src/Bodies.h").read())
used, bad = set(), 0
for line in open(sys.argv[1], encoding="utf-8"):
    path, *names = line.rstrip("\n").split("\t")
    names = {n.lower() for n in names}
    found, body = {}, "Other"
    for limb, kind, bones in parts:
        bones = re.findall(r'"([^"]+)"', bones)
        if limb in found or bones[0].lower() not in names:
            continue
        found[limb] = bones[0]
        used.add(bones[0])
        body = kind if body == "Other" else body
        for bone in bones[1:]:
            if bone.lower() not in names:
                print("  %s: no bone %r beside %r" % (path, bone, bones[0]))
    missing = [x for x in ("Head", "Torso", "RightArm", "LeftArm", "RightLeg", "LeftLeg") if x not in found]
    print("%d %-7s %s %s" % (len(found), body, path.replace("character assets\\", ""), "missing " + ", ".join(missing) if missing else ""))
for limb, kind, bones in parts:
    first = re.findall(r'"([^"]+)"', bones)[0]
    if first not in used:
        bad += 1
        print("NEVER USED:", limb, first)
sys.exit(bad > 0)
