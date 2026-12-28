# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""The installer inside the release zip. build(files) returns the content of the zip, check(content) tries every
combination of choices on it, the way a mod manager would."""
import itertools, re
import xml.etree.ElementTree as ET
from pathlib import Path
from xml.sax.saxutils import escape

SETTINGS = "MCM/Config/SkyVATS/settings.ini"
CUTTING = ("Dismembering Framework.esm", "DF - Official Humanoid Pack.esp")
MENU = ("SkyUI_SE.esp", "MCMHelper.esp")
# Mods that change how much damage fights do. A mod manager can only see plugins (.esp and .esm); mods that are
# only a DLL, such as Precision Locational Damage, are found by SkyVATS when the game starts.
COMBAT = ("Wildcat - Combat of Skyrim.esp", "Smilodon - Combat of Skyrim.esp", "BladeAndBlunt.esp",
          "Vigor - Combat and Injuries (SE).esp", "UltimateCombat.esp", "DeadlyCombat.esp", "Requiem.esp")
KILLS = ("VioLens SE.esp",)

CUT_NEEDS = "Requires:\n- Dismembering Framework\n- DF - Official Humanoid Asset Pack"

# step, flag, options: value, name, text, picture, what it changes in settings.ini, plugins that make it the advice.
# The first option is the advice when none of those plugins is there.
STEPS = [
    ("Edition", "edition", [
        ("full", "Full", "The complete experience. Recommended for most players.\n\n"
         "- Increased damage to the head\n- Armor protection for each limb\n- Armor-piercing blunt weapons\n- Limb damage in all combat", "full.jpg", {}, ()),
        ("lite", "Lite", "All VATS features, with the extra damage rules turned off. Recommended with combat overhauls such as Wildcat or Requiem.\n\n"
         "Combat outside VATS is left unchanged.", "lite.jpg",
         {"bDamageMultipliers": "0", "bLimbArmor": "0", "fBluntPierce": "0", "bNormalHits": "0", "bFinisher": "0"}, COMBAT)]),
    ("Time Control", "time", [
        ("slow", "Slow Motion", "Time slows to 10% while you select your targets, similar to Fallout 4.", "slow.jpg", {}, ()),
        ("stop", "Full Stop", "Time stops completely while you select your targets, as in Fallout 3.", "stop.jpg", {"bStopTime": "1"}, ())]),
    ("Dismemberment", "cutting", [
        ("normal", "Standard", "Blades, claws, arrows and bolts can sever limbs.\n\n" + CUT_NEEDS,
         "cutting.jpg", {}, ()),
        ("real", "Realistic", "Only swords, axes and beast claws can sever limbs.\n\n" + CUT_NEEDS, "realistic.jpg", {"bRealisticCuts": "1"}, ()),
        ("none", "Disabled", "Limbs can be crippled but never severed. Also disables the Finisher Moment. You can turn it on later in the settings menu.", "nocut.jpg", {"bSlicing": "0"}, ())]),
    ("Combat Outside VATS", "finisher", [
        ("on", "Finisher Moment", "Time slows just before you kill the last enemy, letting you choose which limb to strike. Replaces the standard killmoves.", "finisher.jpg", {}, ()),
        ("off", "Standard Killmoves", "Keeps the standard killmoves outside VATS. Recommended with VioLens.", "leave.jpg", {"bFinisher": "0"}, KILLS)]),
    ("Interface Color", "color", [
        ("silver", "Silver", "Designed to match Skyrim's own interface.", "silver.jpg", {}, ()),
        ("green", "Fallout 4 Green", "The classic look of Fallout 4.", "green.jpg", {"iColor": "1"}, ()),
        ("amber", "Amber", "A warm amber interface.", "amber.jpg", {"iColor": "2"}, ()),
        ("ice", "Ice Blue", "A cool blue interface.", "ice.jpg", {"iColor": "3"}, ())]),
]
# The first page: a locked checkmark for every mod that is there and turned on, a locked empty box for the others.
NEEDS = [
    ("Required for Dismemberment", ((CUTTING[0], "Dismembering Framework", "Does the severing. Without it, Dismemberment can only be Disabled."),
                                    (CUTTING[1], "DF - Official Humanoid Asset Pack", "Adds the severed limbs for people. Without it, Dismemberment can only be Disabled."))),
    ("Required for the Settings Menu", ((MENU[0], "SkyUI", "Adds the mod settings menu to the pause menu."),
                                        (MENU[1], "MCM Helper", "Shows and saves the SkyVATS settings."))),
]
HOW = ("\n\nChecked: found. Empty: missing or turned off, so add it and install again.\n"
       "SKSE64 and Address Library are always required.")


def combinations():
    """Every different outcome. Without dismemberment, and in Lite, there is no page about combat outside VATS."""
    for picks in itertools.product(*(options for _, _, options in STEPS)):
        flags = {flag: option[0] for (_, flag, _), option in zip(STEPS, picks)}
        if flags["edition"] == "lite" or flags["cutting"] == "none":
            if flags["finisher"] != "on":
                continue
            del flags["finisher"]
        yield flags, {k: v for option in picks for k, v in option[4].items()}


def change(ini, changes):
    for key, value in changes.items():
        ini, count = re.subn(rf"^{key} = .*$", f"{key} = {value}", ini, flags=re.M)
        assert count == 1, key
    return ini


def build(files, version, images):
    core = {"Core/" + path: data for path, data in files.items() if path != SETTINGS}
    ini = files[SETTINGS].decode("utf-8")
    e = lambda text: escape(text, {'"': "&quot;"})
    x = ['<?xml version="1.0" encoding="UTF-8"?>',
         '<config xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="http://qconsulting.ca/fo3/ModConfig5.0.xsd">',
         "<moduleName>SkyVATS</moduleName>", '<moduleImage path="fomod\\images\\banner.png"/>',
         '<requiredInstallFiles><folder source="Core" destination=""/></requiredInstallFiles>', '<installSteps order="Explicit">']

    def plugin(name, text, picture, flag, value, kind):
        x.append(f'<plugin name="{e(name)}"><description>{e(text)}</description><image path="fomod\\images\\{picture}"/>'
                 f'<conditionFlags><flag name="{flag}">{value}</flag></conditionFlags><typeDescriptor>{kind}</typeDescriptor></plugin>')

    def step(name, visible, kind):
        x.append(f'<installStep name="{e(name)}">{visible}<optionalFileGroups order="Explicit"><group name="{e(name)}" type="{kind}"><plugins order="Explicit">')

    def close():
        x.append("</plugins></group></optionalFileGroups></installStep>")

    x.append('<installStep name="Required Mods"><optionalFileGroups order="Explicit">')
    for name, mods in NEEDS:
        x.append(f'<group name="{e(name)}" type="SelectAny"><plugins order="Explicit">')
        for file, title, text in mods:
            plugin(title, text + HOW, "banner.png", "seen", "yes", '<dependencyType><defaultType name="NotUsable"/><patterns><pattern><dependencies operator="And">'
                   f'<fileDependency file="{e(file)}" state="Active"/></dependencies><type name="Required"/></pattern></patterns></dependencyType>')
        x.append("</plugins></group>")
    x.append("</optionalFileGroups></installStep>")
    for name, flag, options in STEPS:
        step(name, '<visible operator="And"><flagDependency flag="edition" value="full"/><dependencies operator="Or"><flagDependency flag="cutting" value="normal"/><flagDependency flag="cutting" value="real"/></dependencies></visible>' if flag == "finisher" else "", "SelectExactlyOne")
        causes = [p for option in options for p in option[5]]
        found = "".join(f'<fileDependency file="{e(p)}" state="Active"/>' for p in causes)
        for at, (value, title, text, picture, _, mine) in enumerate(options):
            normal, other = ("Recommended", "Optional") if at == 0 else ("Optional", "Recommended" if mine else "Optional")
            kind = f'<type name="{normal}"/>' if not causes else (
                f'<dependencyType><defaultType name="{normal}"/><patterns><pattern><dependencies operator="Or">{found}</dependencies>'
                f'<type name="{other}"/></pattern></patterns></dependencyType>')
            if flag == "cutting":  # nothing can be severed without both mods, so the choice is locked
                have = "".join(f'<fileDependency file="{e(p)}" state="Active"/>' for p in CUTTING)
                without, with_ = ("Recommended", "Optional") if value == "none" else ("NotUsable", normal)
                kind = (f'<dependencyType><defaultType name="{without}"/><patterns><pattern><dependencies operator="And">{have}</dependencies>'
                        f'<type name="{with_}"/></pattern></patterns></dependencyType>')
            plugin(title, text, picture, flag, value, kind)
        close()
    x += ["</installSteps>", "<conditionalFileInstalls><patterns>"]
    for flags, changes in combinations():
        name = "Settings/" + "-".join(flags.values()) + ".ini"
        core[name] = change(ini, changes).encode("utf-8")
        needs = "".join(f'<flagDependency flag="{k}" value="{v}"/>' for k, v in flags.items())
        x.append(f'<pattern><dependencies operator="And">{needs}</dependencies><files><file source="{name}" destination="{SETTINGS}"/></files></pattern>'.replace("/settings", "\\settings").replace("Settings/", "Settings\\").replace("MCM/Config/SkyVATS", "MCM\\Config\\SkyVATS"))
    x += ["</patterns></conditionalFileInstalls>", "</config>"]
    core["fomod/ModuleConfig.xml"] = "\n".join(x).encode("utf-8")
    core["fomod/info.xml"] = (f'<?xml version="1.0" encoding="UTF-8"?>\n<fomod>\n<Name>SkyVATS</Name>\n<Author>RetchERezzed</Author>\n<Version>{version}</Version>\n'
                              "<Description>Tactical Combat Mod for Skyrim: AE. Requires SKSE64 and Address Library for SKSE Plugins.</Description>\n</fomod>\n").encode("utf-8")
    for picture in sorted(Path(images).iterdir()):
        core["fomod/images/" + picture.name] = picture.read_bytes()
    return core


def check(content, files):
    """Reads only the finished installer, so that a mistake in build() shows."""
    root = ET.fromstring(content["fomod/ModuleConfig.xml"])
    low = {n.lower(): n for n in content}
    real = lambda path: low[path.replace("\\", "/").lower()]
    for text in root.iter("description"):  # Mod Organizer's text box is small; nobody should have to scroll
        assert len(text.text) <= 230 and text.text.count("\n") <= 5, text.text
    for picture in root.iter("image"):
        real(picture.get("path"))
    real(root.find("moduleImage").get("path"))

    def true(node, active, flags):
        out = []
        for d in node:
            if d.tag == "fileDependency":
                out.append((d.get("state") == "Active") == (d.get("file") in active))
            elif d.tag == "flagDependency":
                out.append(flags.get(d.get("flag")) == d.get("value"))
            else:
                out.append(true(d, active, flags))
        return any(out) if node.get("operator") == "Or" else all(out)

    def advice(plugin, active, flags):
        kind = plugin.find("typeDescriptor/dependencyType")
        if kind is None:
            return plugin.find("typeDescriptor/type").get("name")
        for pattern in kind.find("patterns"):
            if true(pattern.find("dependencies"), active, flags):
                return pattern.find("type").get("name")
        return kind.find("defaultType").get("name")

    def install(flags, active):
        out = {}
        for folder in root.find("requiredInstallFiles"):
            start = folder.get("source") + "/"
            out |= {n[len(start):]: content[n] for n in content if n.startswith(start)}
        chosen = [p for p in root.find("conditionalFileInstalls/patterns") if true(p.find("dependencies"), active, flags)]
        assert len(chosen) == 1, (flags, len(chosen))
        file = chosen[0].find("files/file")
        out[file.get("destination").replace("\\", "/")] = content[real(file.get("source"))]
        assert set(out) == set(files), set(out) ^ set(files)
        return out

    def walk(active, pick):
        """All ways through the pages; pick(None) follows the advice. Gives (pages, flags)."""
        ways = [((), {})]
        for page in root.find("installSteps"):
            groups = page.findall("optionalFileGroups/group")
            if groups[0].get("type") == "SelectAny":  # only locked boxes, nothing to choose
                assert all(advice(p, active, {}) in ("Required", "NotUsable") for g in groups for p in g.find("plugins"))
                ways = [(pages + (page.get("name"),), flags) for pages, flags in ways]
                continue
            (group,) = groups
            plugins = list(group.find("plugins"))
            new = []
            for pages, flags in ways:
                visible = page.find("visible")
                if visible is not None and not true(visible, active, flags):
                    new.append((pages, flags))
                    continue
                kinds = [advice(p, active, flags) for p in plugins]
                if group.get("type") == "SelectExactlyOne":
                    assert kinds.count("Recommended") == 1, (page.get("name"), kinds)
                for plugin, kind in zip(plugins, kinds):
                    if kind != "NotUsable" and (pick or kind == "Recommended"):
                        new.append((pages + (page.get("name"),), flags | {f.get("name"): f.text for f in plugin.iter("flag")}))
            ways = new
        return ways

    values = lambda out: dict(re.findall(r"^(\w+) = (\S+)", out[SETTINGS].decode("utf-8"), re.M))
    base = values(files)
    needed = set(CUTTING + MENU)
    tried = 0
    for active in (set(), needed, needed | {COMBAT[0]}, needed | set(KILLS), needed | set(COMBAT + KILLS)):
        for pages, flags in walk(active, True):
            got = values(install(flags, active))
            wanted = dict(base)
            for _, flag, options in STEPS:
                for option in options:
                    if flags.get(flag) == option[0]:
                        wanted |= option[4]
            assert got == wanted, (flags, got, wanted)
            tried += 1

    def advised(active):
        ways = walk(active, False)
        assert len(ways) == 1
        return ways[0][0], ways[0][1], install(ways[0][1], active)

    pages, _, out = advised(needed)
    assert out == files and len(pages) == 6 and pages[0] == "Required Mods", "the advice for a normal game must be exactly our defaults"
    first = root.find("installSteps")[0]
    boxes = {p.get("name"): p for p in first.iter("plugin")}
    assert len(boxes) == 4 and first.find("visible") is None
    for count in range(5):
        for gone in itertools.combinations(sorted(needed), count):
            active = needed - set(gone)
            for _, mods in NEEDS:
                for file, name, _ in mods:
                    assert advice(boxes[name], active, {}) == ("Required" if file in active else "NotUsable"), (gone, name)
            cuts = {flags["cutting"] for _, flags in walk(active, True)}
            assert cuts == ({"normal", "real", "none"} if set(CUTTING) <= active else {"none"}), (gone, cuts)
            assert advised(active)[1]["cutting"] == ("normal" if set(CUTTING) <= active else "none")
    for flags, _ in combinations():  # nobody is asked about something that has no effect
        assert ("finisher" in flags) == (flags["edition"] == "full" and flags["cutting"] != "none")
    for plugin in COMBAT:
        assert advised(needed | {plugin})[1]["edition"] == "lite", plugin
    for plugin in KILLS:
        pages, flags, out = advised(needed | {plugin})
        assert flags["edition"] == "full" and values(out)["bFinisher"] == "0", plugin
    print("installer:", tried, "ways through it tried, all right")
