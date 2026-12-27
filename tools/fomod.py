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

LATER = "\n\nYou can change this later in the game: Mod Configuration > SkyVATS."
# step, flag, options: value, name, text, picture, what it changes in settings.ini, plugins that make it the advice.
# The first option is the advice when none of those plugins is there.
STEPS = [
    ("Choose Your Edition", "edition", [
        ("full", "Full", "The complete SkyVATS, balanced for vanilla Skyrim and its perks.\n\n"
         "- Head strikes do more damage\n- Helmets, gauntlets, boots and shields protect the limb they cover\n"
         "- Maces and warhammers ignore 25% of the armor in VATS, and armor perks still count\n"
         "- Normal hits outside VATS wear limbs down too\n\n"
         "Also fine with perk mods such as Ordinator and Adamant.", "full.jpg", {}, ()),
        ("lite", "Lite", "For a game where another mod already decides how much damage fights do.\n\n"
         "The VATS screen, slow motion, hit chances, criticals, crippled limbs, cutting and kill animations all stay.\n\n"
         "These are off:\n- Extra damage to the head\n- Armor for each limb\n- Blunt weapons ignoring armor\n"
         "- Limb damage outside VATS\n- The Finisher Moment in normal fights\n\n"
         "Chosen for you when Wildcat, Smilodon, Blade and Blunt, Vigor, Ultimate Combat, Deadly Combat or Requiem is turned on.", "lite.jpg",
         {"bDamageMultipliers": "0", "bLimbArmor": "0", "fBluntPierce": "0", "bNormalHits": "0", "bFinisher": "0"}, COMBAT)]),
    ("Normal Fights", "finisher", [
        ("on", "Finisher Moment", "When your blade is about to kill outside VATS, time slows and you choose the limb. "
         "This replaces the game's own killmoves.", "finisher.jpg", {}, ()),
        ("off", "Leave Normal Fights Alone", "SkyVATS adds no Finisher Moment to normal fights. Kill animations still play in VATS.\n\n"
         "Chosen for you when VioLens is turned on.", "leave.jpg", {"bFinisher": "0"}, KILLS)]),
    ("While You Choose a Limb", "time", [
        ("slow", "Slow Motion", "Time slows to 10%, as in Fallout 4.", "slow.jpg", {}, ()),
        ("stop", "Full Stop", "Time stands still, as in Fallout 3.", "stop.jpg", {"bStopTime": "1"}, ())]),
    ("Cutting Limbs Off", "cutting", [
        ("normal", "Every Blade and Arrow", "Swords, axes, daggers, claws, arrows and bolts can take a limb off. Maces, warhammers and spells never do.",
         "cutting.jpg", {}, ()),
        ("real", "Realistic", "Only swords, axes and beast claws take limbs off. Daggers, arrows and bolts do not.", "realistic.jpg", {"bRealisticCuts": "1"}, ()),
        ("none", "No Cutting", "SkyVATS takes no limbs off. They can still be crippled. This also turns off the Finisher Moment.", "nocut.jpg", {"bSlicing": "0"}, ())]),
    ("Screen Color", "color", [
        ("silver", "Silver", "Matches Skyrim's own menus.", "silver.jpg", {}, ()),
        ("green", "Fallout 4 Green", "The green of Fallout 4.", "green.jpg", {"iColor": "1"}, ()),
        ("amber", "Amber", "A warm amber. The picture only shows the color.", "amber.png", {"iColor": "2"}, ()),
        ("ice", "Ice Blue", "A cold blue. The picture only shows the color.", "ice.png", {"iColor": "3"}, ())]),
]
WARNINGS = [
    ("Limb Cutting Mods Not Found", CUTTING, "Without them limbs cannot be cut off. Everything else works.\n\nNot found, or not turned on:\n"
     "- Dismembering Framework\n- DF - Official Humanoid Asset Pack\n\nYou also see this page when only one of them is missing. You can install them later; SkyVATS finds them by itself."),
    ("Settings Menu Mods Not Found", MENU, "Without them there is no settings menu in the game. What you choose here still counts.\n\nNot found, or not turned on:\n"
     "- SkyUI\n- MCM Helper\n\nYou also see this page when only one of them is missing. You can install them later."),
]


def combinations():
    """Every different outcome. Lite has no page about normal fights."""
    for picks in itertools.product(*(options for _, _, options in STEPS)):
        flags = {flag: option[0] for (_, flag, _), option in zip(STEPS, picks)}
        if flags["edition"] == "lite":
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

    for number, (name, plugins, text) in enumerate(WARNINGS):
        missing = "".join(f'<fileDependency file="{e(p)}" state="Missing"/><fileDependency file="{e(p)}" state="Inactive"/>' for p in plugins)
        step(name, f'<visible operator="Or">{missing}</visible>', "SelectAll")
        plugin("Continue", text, "banner.png", f"seen{number}", "yes", '<type name="Required"/>')
        close()
    for name, flag, options in STEPS:
        step(name, '<visible><flagDependency flag="edition" value="full"/></visible>' if flag == "finisher" else "", "SelectExactlyOne")
        causes = [p for option in options for p in option[5]]
        found = "".join(f'<fileDependency file="{e(p)}" state="Active"/>' for p in causes)
        for at, (value, title, text, picture, _, mine) in enumerate(options):
            normal, other = ("Recommended", "Optional") if at == 0 else ("Optional", "Recommended" if mine else "Optional")
            kind = f'<type name="{normal}"/>' if not causes else (
                f'<dependencyType><defaultType name="{normal}"/><patterns><pattern><dependencies operator="Or">{found}</dependencies>'
                f'<type name="{other}"/></pattern></patterns></dependencyType>')
            plugin(title, text + LATER, picture, flag, value, kind)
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
                              "<Description>Tactical Combat Mod for Skyrim: AE</Description>\n</fomod>\n").encode("utf-8")
    for picture in sorted(Path(images).iterdir()):
        core["fomod/images/" + picture.name] = picture.read_bytes()
    return core


def check(content, files):
    """Reads only the finished installer, so that a mistake in build() shows."""
    root = ET.fromstring(content["fomod/ModuleConfig.xml"])
    low = {n.lower(): n for n in content}
    real = lambda path: low[path.replace("\\", "/").lower()]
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
            group = page.find("optionalFileGroups/group")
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
                    if pick or kind in ("Recommended", "Required"):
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
    assert out == files and len(pages) == 5, "the advice for a normal game must be exactly our defaults"
    assert advised(set())[0][:2] == tuple(w[0] for w in WARNINGS)
    for missing in needed:
        assert len([p for p in advised(needed - {missing})[0] if "Not Found" in p]) == 1, missing
    for plugin in COMBAT:
        assert advised(needed | {plugin})[1]["edition"] == "lite", plugin
    for plugin in KILLS:
        pages, flags, out = advised(needed | {plugin})
        assert flags["edition"] == "full" and values(out)["bFinisher"] == "0", plugin
    print("installer:", tried, "ways through it tried, all right")
