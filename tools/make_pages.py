"""Writes README.md and the Nexus page in docs/release from one set of facts: python tools/make_pages.py"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/release"
N = "https://www.nexusmods.com/skyrimspecialedition/mods/"
VERSION = "1.0.0"
SILVER, WHITE, GREEN, BLUE, AMBER, RED, GREY = "#BEC5CE", "#FFFFFF", "#5FD38D", "#7FB8E6", "#F2B84B", "#E8695E", "#8A929C"

REQUIRED = [
    ("SKSE64", N + "30379", "2.3.1", "runs the mod, always start the game through it"),
    ("Address Library for SKSE Plugins", N + "32444", "13", "lets the mod find its way in your game version"),
]
CUTTING = [
    ("Dismembering Framework", N + "126203", "1.2.3", "does the actual cutting"),
    ("DF - Official Humanoid Asset Pack", N + "126327", "1.0.1", "the cut limbs for people"),
]
MENU = [
    ("SkyUI", N + "12604", "", "adds the mod settings menu to the pause menu"),
    ("MCM Helper", N + "53000", "1.6.3", "shows and saves the SkyVATS settings"),
]
GOOD = [
    ("Precision", N + "72347", "2.0.6", "more accurate melee hits"),
    ("Next-Gen Decapitations", N + "135254", "1.4.4", "better looking severed heads"),
    ("Mysticism", N + "27839", "2.5.0", "magic overhaul, its aimable spells work in VATS"),
    ("Apocalypse", N + "1090", "10.3.0", "new spells, the aimable ones work in VATS"),
    ("SSE Engine Fixes", N + "17230", "7.0.21", "fewer crashes in general"),
    ("Crash Logger", N + "59818", "1.27.0", "makes a crash report you can send"),
]
TESTED, BUILTIN, EXPECTED, UNTESTED, NO = ("TESTED", GREEN), ("BUILT IN", BLUE), ("SHOULD WORK", SILVER), ("UNTESTED", AMBER), ("NOT COMPATIBLE", RED)
LEGEND = [
    (TESTED, "installed during the SkyVATS test runs"),
    (BUILTIN, "SkyVATS finds it and adjusts, not yet tried in game"),
    (EXPECTED, "files checked, no clash found, not yet tried in game"),
    (UNTESTED, "could go either way, try it on a spare save"),
    (NO, "do not use it together with SkyVATS"),
]
TABLE = [
    ("Combat", [
        ("Precision", N + "72347", "2.0.6", TESTED, "Recommended"),
        ("True Directional Movement", N + "51614", "2.3.1", BUILTIN, "Asked to let go while VATS is open"),
        ("Blade and Blunt", N + "34549", "4.0.6", EXPECTED, "Strikes may cost extra stamina"),
        ("Wildcat", N + "1368", "7.1.0", EXPECTED, "Strikes may cost extra stamina"),
        ("TK Dodge AE", N + "15309", "3.2", EXPECTED, "Dodge before or after VATS"),
        ("Attack - MCO|DXP", N + "175044", "1.6.0.6", UNTESTED, "Replaces the attacks VATS uses"),
        ("Valhalla Combat", N + "64741", "1.3.3", NO, "Plays its own executions, old file"),
    ]),
    ("Kill animations", [
        ("Next-Gen Decapitations", N + "135254", "1.4.4", TESTED, "Recommended"),
        ("VioLens", N + "668", "2.30", UNTESTED, "Changes rules of 27 kill animations"),
        ("Kaputt", N + "78063", "1.3.1", NO, "Takes over the killing blow"),
    ]),
    ("Animation and camera", [
        ("Open Animation Replacer", N + "92109", "3.2.1", EXPECTED, ""),
        ("Animation Queue Fix", N + "82395", "1.0.2", EXPECTED, ""),
        ("Paired Animation Improvements", N + "99621", "1.0.3", UNTESTED, "Touches the same kill animations"),
        ("Improved Camera SE", N + "93962", "", UNTESTED, "Both use the camera"),
        ("SmoothCam", N + "41252", "1.7", NO, "Fights over the strike camera"),
    ]),
    ("Perks and magic", [
        ("Mysticism", N + "27839", "2.5.0", TESTED, ""),
        ("Apocalypse", N + "1090", "10.3.0", TESTED, ""),
        ("Ordinator", N + "1137", "9.35.0", EXPECTED, ""),
        ("Adamant", N + "30191", "6.0.9", EXPECTED, ""),
    ]),
    ("Screen", [
        ("SkyUI", N + "12604", "", TESTED, "Needed for the settings menu"),
        ("moreHUD SE", N + "12688", "5.4.9", TESTED, ""),
        ("QuickLoot IE", N + "120075", "4.1.3", TESTED, ""),
        ("TrueHUD", N + "62775", "1.1.10", EXPECTED, "Its bars may show behind the boxes"),
    ]),
    ("Limb damage", [
        ("Dismembering Framework", N + "126203", "1.2.3", TESTED, "Needed for cutting"),
        ("Precision Locational Damage", N + "111351", "", UNTESTED, "Use one limb damage system only"),
    ]),
]
CONTROLS = [
    ("Open VATS, weapon drawn", "V", "Hold D-pad down"),
    ("Choose a limb", "Mouse, or W / S", "Left stick"),
    ("Switch enemy", "A / D", "Right stick"),
    ("Add a strike", "Left click or V", "Right trigger"),
    ("Undo the last strike", "Right click", "Left trigger"),
    ("Use a critical", "Space", "X"),
    ("Switch hand", "Q", "Y"),
    ("Strike", "E", "A"),
    ("Leave or stop", "Tab or Esc", "B"),
]
FEATURES = [
    ("Aim at limbs", "head, torso, arms and legs, each with its own hit chance, armor and limb health"),
    ("Slow or stopped time", "very slow by default like Fallout 4, or a full stop like Fallout 3"),
    ("Queue up to five strikes", "paid with stamina, on different limbs and different enemies"),
    ("Almost any weapon", "melee weapons, bows, crossbows, staffs, scrolls, fists and beast claws, in either hand"),
    ("Aimable spells", "every spell you can aim at an enemy, also from other mods, paid with magicka as always"),
    ("Cripple limbs", "a bad leg slows, a bad right arm hits weaker, a bad left arm cannot block"),
    ("Cut limbs off", "aim the killing blow at a limb, or land a critical on a crippled one"),
    ("Kill animations", "a killing melee strike can become one of Skyrim's own kill animations"),
    ("Finisher moment", "time slows as your blade is about to kill the last enemy, and you choose what comes off"),
    ("Critical meter", "fills as you hit, criticals never miss"),
    ("Grows with your skill", "a beginner manages two to four strikes, a master fills the queue"),
    ("Damage before you strike", "the light part of a bar is what is left after your chosen strikes, the black part is gone"),
    ("Resistances", "one short line tells you if the enemy is weak to, resists or is immune to your spell"),
    ("Your colors", "silver, Fallout 4 green, amber, ice blue or your own"),
    ("Keyboard and gamepad", "both work at the same time, and every button can be changed"),
]
SETUPS = [
    ("Close to vanilla", "Install the required mods, the cutting mods and the menu mods, and you are done"),
    ("First person fighter", "The same, plus Precision and Next-Gen Decapitations"),
    ("Third person with target lock", "The same, plus True Directional Movement and TrueHUD"),
    ("Perk overhaul", "Pick one, Ordinator or Adamant, not both"),
    ("Combat overhaul", "Pick one, Wildcat or Blade and Blunt, not both, and lower Stamina Cost in the SkyVATS menu if strikes feel too expensive"),
    ("Already using limb damage", "Turn off Limb Damage Multipliers and Limb Damage Outside VATS in the SkyVATS menu"),
]
NOTNEEDED = ["Nemesis, Pandora or FNIS, SkyVATS adds no animations", "The paid Anniversary Upgrade", "A new game", "A patch for any mod in the table"]
STEPS = [
    "Make sure Skyrim is version 1.7.104 and starts through SKSE",
    "Install Address Library",
    "Install Dismembering Framework, then its Official Humanoid Asset Pack",
    "Install SkyUI, then MCM Helper",
    "Install SkyVATS and turn on SkyVATS.esp",
    "Start the game through SKSE, load a save and draw your weapon",
    "Look at an enemy and press V, or hold D-pad down",
]
ORDER = ["Dismembering Framework.esm", "DF - Official Humanoid Pack.esp", "SkyVATS.esp"]
SETTINGS = [
    ("Fighting", "speed, hit chance, stamina cost, damage, limb health, who can be picked"),
    ("Screen", "color, text size, camera, expected damage, sound (off by default)"),
    ("Limbs and Kills", "cutting, realistic cutting, finisher moment, kill animations and how often they play"),
    ("Controls", "every key and gamepad button"),
]
LIMITS = [
    "Only people can lose limbs, creatures can be targeted and crippled but not cut",
    "With the shoulder and hip setting the whole limb disappears, but the piece that falls is the forearm or calf",
    "Shouts, runes, summons, healing yourself, power attacks, bashes and horseback are outside VATS",
    "Bosses take heavy damage from a critical on a crippled limb instead of dying at once",
    "Skyrim VR is not supported",
    "Other Skyrim versions than 1.7.104 have not been tested",
]
HELP = [
    ("VATS does not open", "Draw your weapon first and look at an enemy, and check that you started through SKSE"),
    ("No settings menu", "Install SkyUI and MCM Helper, then wait a moment after loading a save"),
    ("Nothing gets cut off", "Install Dismembering Framework and its Humanoid Asset Pack, and leave Cut Limbs Off on"),
    ("People who are not enemies", "Turn off Enemies Only to pick anyone except followers and children"),
    ("Strikes cost too much stamina", "Another combat mod may charge for the same swing, so lower Stamina Cost"),
    ("Something else", "Send the log file with your report, it lists the combat mods SkyVATS found"),
]
LOG = r"Documents\My Games\Skyrim Special Edition\SKSE\SkyVATS.log"
CREDITS = [
    ("Seb263", N + "126203", "Dismembering Framework and its interface"),
    ("alandtse and contributors", "https://github.com/alandtse/CommonLibSSE-NG", "CommonLibSSE-NG"),
    ("Ershin", N + "51614", "True Directional Movement and its interface"),
    ("The SKSE team", "https://skse.silverlock.org/", "SKSE64"),
]
INTRO = ("Slow time, pick a limb, queue your strikes and watch them play out. SkyVATS brings the targeting of Fallout 4 to Skyrim "
         "and is balanced around Skyrim's own stamina, armor and skills.")


# ---- Nexus ----
def c(color, text): return f"[color={color}]{text}[/color]"
def b(text): return f"[b]{text}[/b]"
def head(text): return f"\n[size=5]{c(SILVER, b(text))}[/size]\n[line]\n"
def sub(text, color): return f"[size=4]{c(color, b(text))}[/size]\n"
def items(rows, kind=""): return f"[list{kind}]\n" + "".join(f"[*]{r}\n" for r in rows) + "[/list]\n"
def mods(rows): return items(f"[url={u}]{b(n)}[/url]{' ' + v if v else ''}, {w}" for n, u, v, w in rows)


def table():
    """Fixed-width text with hard spaces: lines up without a table tag and keeps links and colors."""
    wide = (30, 9, 15, 36)
    pad = lambda text, size: "\u00a0" * (size - len(text))
    hard = lambda text: text.replace(" ", "\u00a0")
    rule = c("#4A525C", "\u2500" * sum(wide))
    row = [rule, c(WHITE, b("".join(hard(t) + pad(t, w) for t, w in zip(("Mod", "Version", "Status", "Good to know"), wide))))]
    for group, rows in TABLE:
        row += [rule, c(AMBER if group == "" else SILVER, b(hard(group.upper())))]
        for name, url, version, (status, color), note in rows:
            assert len(name) < wide[0] and len(version) < wide[1] and len(note) <= wide[3], (name, note)
            row.append(f"[url={url}]{hard(name)}[/url]{pad(name, wide[0])}{hard(version) + pad(version, wide[1])}{c(color, b(hard(status)))}{pad(status, wide[2])}{c(GREY, hard(note)) if note else ''}")
    row.append(rule)
    return "[font=Courier New][size=2]" + "\n".join(row) + "[/size][/font]\n"


def legend(): return items(f"{c(color, b(name))}: {text}" for (name, color), text in LEGEND)


def nexus():
    t = f"[center][size=6]{c(SILVER, b('SKY'))}{c(GREEN, b('VATS'))}[/size]\n[size=4]{c(WHITE, b('Aim at limbs in slow motion, like V.A.T.S. in Fallout 4'))}[/size]\n"
    t += f"[size=3]By RetchERezzed*[/size]\n[size=3]{c(GREY, f'Version {VERSION} for Skyrim 1.7.104')}[/size][/center]\n\n[size=3]{INTRO}[/size]\n"
    t += head("FEATURES") + "[size=3]" + items(f"{c(WHITE, b(n))}: {w}" for n, w in FEATURES) + "[/size]"
    t += head("WHAT TO INSTALL") + "[size=3]"
    t += sub("Required", GREEN) + "SkyVATS does not run without these two.\n" + mods(REQUIRED)
    t += sub("Needed for cutting limbs off", BLUE) + "Without them you can still aim at limbs and cripple them.\n" + mods(CUTTING)
    t += sub("Needed for the settings menu", BLUE) + "Without them SkyVATS uses its default settings.\n" + mods(MENU)
    t += sub("Optional, good together", AMBER) + mods(GOOD)
    t += sub("Not needed", GREY) + items(NOTNEEDED) + "[/size]"
    t += head("WHICH SETUP IS YOURS?") + "[size=3]" + items(f"{c(WHITE, b(n))}: {w}" for n, w in SETUPS) + "[/size]"
    t += head("INSTALLATION") + "[size=3]Use a mod manager such as Mod Organizer 2 or Vortex, and back up your save first.\n" + items(STEPS, "=1")
    t += "Load order:\n[code]" + "\n".join(ORDER) + "[/code]\nThere is no installer with options, because there is only one version. SkyVATS checks which combat mods are running each time the game starts.[/size]\n"
    t += head("CONTROLS") + "[size=3]" + items(f"{c(WHITE, b(a))}: {k}, or {c(GREEN, g)} on a gamepad" for a, k, g in CONTROLS) + "A short press on D-pad down still opens Favorites.[/size]\n"
    t += head("COMPATIBILITY") + table() + "[size=3]" + legend() + "Mods that only add armor, weapons, followers, quests, textures or weather should be fine.[/size]\n"
    t += head("SETTINGS") + "[size=3]Pause menu > Mod Configuration > SkyVATS\n" + items(f"{c(WHITE, b(n))}: {w}" for n, w in SETTINGS) + "[/size]"
    t += head("KNOWN LIMITS") + "[size=3]" + items(LIMITS) + "[/size]"
    t += head("HELP") + "[size=3]" + items(f"{c(WHITE, b(n))}: {w}" for n, w in HELP) + f"The log file:\n[code]{LOG}[/code][/size]\n"
    t += head("CREDITS") + "[size=3]" + items(f"[url={u}]{n}[/url] for {w}" for n, u, w in CREDITS)
    t += "SkyVATS is free software under GPL-3.0 with a modding exception. It is a fan project and is not connected to Bethesda Softworks.\n\n*AI-Directed by Retch[/size]\n"
    return t


# ---- README ----
def grid(top, rows): return "| " + " | ".join(top) + " |\n|" + " --- |" * len(top) + "\n" + "".join("| " + " | ".join(str(x).replace("|", "\\|") for x in r) + " |\n" for r in rows) + "\n"
def linked(rows): return grid(("Mod", "Version used", "What it does"), [(f"[{n}]({u})", v or "newest", w[0].upper() + w[1:]) for n, u, v, w in rows])
def bullets(rows): return "".join(f"- {r}\n" for r in rows) + "\n"


def readme():
    dot = {TESTED[0]: "\U0001F7E2", BUILTIN[0]: "\U0001F535", EXPECTED[0]: "\u26AA", UNTESTED[0]: "\U0001F7E1", NO[0]: "\U0001F534"}
    word = lambda s: f"{dot[s[0]]} {s[0].capitalize()}"
    t = f"![SkyVATS: aim at limbs in slow motion](docs/release/banner.png)\n\n# SkyVATS\n\n**Aim at limbs in slow motion, like V.A.T.S. in Fallout 4.** Version {VERSION} for Skyrim Special Edition 1.7.104.\n\n"
    t += "> **Status:** candidate for 1.0, not released yet.\n\n" + INTRO + "\n\n"
    parts = ["Features", "What to install", "Which setup is yours", "Installation", "Controls", "Compatibility", "Settings", "Known limits", "Help", "Building it yourself", "Credits and license"]
    t += " · ".join(f"[{p}](#{p.lower().replace(' ', '-')})" for p in parts) + "\n\n"
    t += "## Features\n\n" + bullets(f"**{n}:** {w}" for n, w in FEATURES)
    t += "## What to install\n\n### \U0001F7E2 Required\n\nSkyVATS does not run without these two.\n\n" + linked(REQUIRED)
    t += "### \U0001F535 Needed for cutting limbs off\n\nWithout them you can still aim at limbs and cripple them.\n\n" + linked(CUTTING)
    t += "### \U0001F535 Needed for the settings menu\n\nWithout them SkyVATS uses its default settings.\n\n" + linked(MENU)
    t += "### \U0001F7E1 Optional, good together\n\n" + linked(GOOD) + "### Not needed\n\n" + bullets(NOTNEEDED)
    t += "## Which setup is yours\n\n" + grid(("You play with", "Do this"), [(f"**{n}**", w) for n, w in SETUPS])
    t += "## Installation\n\nUse a mod manager such as Mod Organizer 2 or Vortex, and back up your save first.\n\n" + "".join(f"{i}. {s}\n" for i, s in enumerate(STEPS, 1))
    t += "\nLoad order:\n\n```\n" + "\n".join(ORDER) + "\n```\n\nThere is no installer with options, because there is only one version. SkyVATS checks which combat mods are running each time the game starts.\n\n"
    t += "## Controls\n\n" + grid(("Action", "Keyboard and mouse", "Gamepad"), CONTROLS) + "A short press on D-pad down still opens Favorites. Every button can be changed in the menu.\n\n"
    t += "## Compatibility\n\n" + grid(("Status", "Meaning"), [(word(s), w[0].upper() + w[1:]) for s, w in LEGEND])
    for group, rows in TABLE:
        t += f"### {group}\n\n" + grid(("Mod", "Version checked", "Status", "Good to know"), [(f"[{n}]({u})", v or "-", word(s), note) for n, u, v, s, note in rows])
    t += "Mods that only add armor, weapons, followers, quests, textures or weather should be fine.\n\n"
    t += "## Settings\n\nPause menu > Mod Configuration > SkyVATS\n\n" + grid(("Page", "What you can change"), SETTINGS)
    t += "## Known limits\n\n" + bullets(LIMITS) + "## Help\n\n" + grid(("Problem", "Try this"), HELP) + f"The log file is `{LOG}`.\n\n"
    t += "## Building it yourself\n\nYou need Visual Studio 2022 with C++ and [xmake](https://xmake.io/).\n\n```\ngit submodule update --init --recursive\nxmake build SkyVATS\npython tools/package.py\n```\n\nThe zips appear in `build/release`. This page and the Nexus page are written by `python tools/make_pages.py`.\n\n"
    t += "## Credits and license\n\n" + bullets(f"[{n}]({u}) for {w}" for n, u, w in CREDITS)
    t += "GPL-3.0 with the modding exception in `EXCEPTIONS`. SkyVATS is a fan project and is not connected to Bethesda Softworks.\n"
    return t


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    pages = {ROOT / "README.md": readme(), OUT / "NEXUS_DESCRIPTION.bbcode": nexus(),
             OUT / "NEXUS_COMPATIBILITY_TABLE.bbcode": f"[size=5]{c(SILVER, b('COMPATIBILITY'))}[/size]\n[line]\n" + table() + "[size=3]" + legend() + "[/size]"}
    for path, text in pages.items():
        assert "\u2014" not in text and "\u2013" not in text, path
        for line in text.splitlines():
            if line.startswith(("[*]", "- ")):
                assert not line.rstrip().endswith((".", ";")) and "; " not in line, line
        for tag in ("b", "size", "color", "list", "url", "font", "center", "code"):
            if path.suffix == ".bbcode":
                assert text.count(f"[{tag}]") + text.count(f"[{tag}=") == text.count(f"[/{tag}]"), (path, tag)
        path.write_text(text, encoding="utf-8", newline="\n")
        print(path.relative_to(ROOT), len(text), "characters")
