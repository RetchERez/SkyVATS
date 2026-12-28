# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""Writes README.md and the Nexus page in docs/release from one set of facts: python tools/make_pages.py"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "docs/release"
N = "https://www.nexusmods.com/skyrimspecialedition/mods/"
TRAILER = "hW9bc52fRMw"  # on YouTube
VERSION = "1.1"
LOCALIZED = "( LOCALIZED · LOCALISÉ · LOKALISIERT · LOCALIZZATO · LOCALIZADO · ZLOKALIZOWANY · ЛОКАЛИЗОВАНО · ローカライズ済み · 已本地化 )"
LANGUAGES = "English, French, German, Italian, Spanish, Polish, Russian, Japanese and Traditional Chinese"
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
    (NO, "do not use it together with SkyVATS"),
]
TABLE = [
    ("Combat", [
        ("Precision", N + "72347", "2.0.6", TESTED, "Recommended"),
        ("True Directional Movement", N + "51614", "2.3.1", BUILTIN, "Asked to let go while VATS is open"),
        ("Blade and Blunt", N + "34549", "4.0.6", EXPECTED, "Strikes may cost extra stamina"),
        ("Wildcat", N + "1368", "7.1.0", EXPECTED, "Strikes may cost extra stamina"),
        ("TK Dodge AE", N + "15309", "3.2", EXPECTED, "Dodge before or after VATS"),
        ("Attack - MCO|DXP", N + "175044", "1.6.0.6", EXPECTED, "Check that its own mods fit 1.7.104"),
        ("Chocolate Poise - Reforged", N + "181084", "5.31", EXPECTED, "A stagger can break off a strike"),
        ("POISE", N + "72653", "1.0.2", NO, "Made for old Skyrim versions"),
        ("SCAR", N + "72014", "1.06b", NO, "This file is older than Skyrim 1.7"),
        ("Valhalla Combat", N + "64741", "1.3.3", NO, "Plays its own executions, old file"),
    ]),
    ("Kill animations", [
        ("Next-Gen Decapitations", N + "135254", "1.4.4", TESTED, "Recommended"),
        ("VioLens", N + "668", "2.30", BUILTIN, "VATS picks its own kill animations"),
        ("Kaputt", N + "78063", "1.3.1", NO, "Takes over the killing blow"),
    ]),
    ("Animation and camera", [
        ("Open Animation Replacer", N + "92109", "3.2.1", EXPECTED, ""),
        ("Animation Queue Fix", N + "82395", "1.0.2", EXPECTED, ""),
        ("Paired Animation Improvements", N + "99621", "1.0.3", EXPECTED, ""),
        ("Improved Camera SE", N + "93962", "1.1.2", BUILTIN, "Needs 1.7.104 update, no strike cam"),
        ("SmoothCam", N + "41252", "1.8.1", BUILTIN, "Hands over the camera during strikes"),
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
        ("Skyrim Souls RE", N + "27859", "3.2.0", BUILTIN, "Opening a menu ends VATS"),
        ("TrueHUD", N + "62775", "1.1.10", EXPECTED, "Its bars may show behind the boxes"),
    ]),
    ("Limb damage", [
        ("Dismembering Framework", N + "126203", "1.2.3", TESTED, "Needed for cutting"),
        ("Precision Locational Damage", N + "111351", "3.2.1", BUILTIN, "Our limb damage switches off"),
        ("Archery Locational Damage", N + "63863", "2.1.7", BUILTIN, "Our limb damage switches off"),
        ("Locational Damage", N + "46932", "1.0.0", NO, "Made for old Skyrim versions"),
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
    ("Sever limbs", "kill with a blow to a limb that is already hurt, or land a critical on a crippled one, a head can always come off"),
    ("Armor matters", "each piece protects the limb it covers, and the arm that holds a shield is the best protected one"),
    ("Blunt weapons count", "maces and warhammers ignore 25% of the armor in VATS, and armor perks work on what is left"),
    ("Kill animations", "a killing melee strike can become one of Skyrim's own kill animations"),
    ("Finisher moment", "time slows as your blade is about to kill the last enemy, and you choose what comes off"),
    ("Critical meter", "fills as you hit, criticals never miss"),
    ("Grows with your skill", "a beginner manages two to four strikes, a master fills the queue"),
    ("Damage before you strike", "the red part of a bar is what your chosen strikes should take, the black part is already gone, and a crippled limb gets a red box"),
    ("Resistances", "one short line tells you if the enemy is weak to, resists or is immune to your spell"),
    ("Full or Lite", "the installer looks at your other mods and picks the best options for you"),
    ("Your colors", "silver, Fallout 4 green, amber, ice blue or your own"),
    ("Keyboard and gamepad", "both work at the same time, and every button can be changed"),
    ("In your language", f"{LANGUAGES}, picked from the language of your game"),
]
SETUPS = [
    ("Close to vanilla", "Install the required mods, the cutting mods and the menu mods, and you are done"),
    ("First person fighter", "The same, plus Precision and Next-Gen Decapitations"),
    ("Third person with target lock", "The same, plus True Directional Movement and TrueHUD"),
    ("Perk overhaul", "Pick one, Ordinator or Adamant, not both"),
    ("Combat overhaul", "Pick one, Wildcat or Blade and Blunt, not both, let the installer pick Lite, and lower Stamina Cost in the SkyVATS menu if strikes feel too expensive"),
    ("Already using limb damage", "SkyVATS finds the known limb damage mods and switches off its own, for any other one choose Lite"),
]
NOTNEEDED = ["Nemesis, Pandora or FNIS, SkyVATS adds no animations", "The paid Anniversary Upgrade", "A new game", "A patch for any mod in the table"]
STEPS = [
    "Make sure Skyrim is version 1.7.104 and starts through SKSE",
    "Install Address Library",
    "Install Dismembering Framework, then its Official Humanoid Asset Pack",
    "Install SkyUI, then MCM Helper",
    "Install SkyVATS, follow the installer and turn on SkyVATS.esp",
    "Start the game through SKSE, load a save and draw your weapon",
    "Look at an enemy and press V, or hold D-pad down",
]
INSTALLER = [
    ("Edition", "Full, or Lite when Wildcat, Smilodon, Blade and Blunt, Vigor, Ultimate Combat, Deadly Combat or Requiem is turned on"),
    ("Dismemberment", "Standard, Realistic or Disabled, the first two only with Dismembering Framework and its Humanoid Asset Pack"),
    ("Combat Outside VATS", "Finisher Moment, or Standard Killmoves when VioLens is turned on"),
    ("Time Control", "Slow Motion or Full Stop"),
    ("Interface Color", "Silver, Fallout 4 Green, Amber or Ice Blue"),
]
LITE = ["The head damage bonus", "Armor for each limb", "Blunt weapons ignoring armor", "Limb damage outside VATS", "The Finisher Moment"]
INSTALLER_TOP = "The installer looks at the mods you have turned on and picks the best options, so you can just press Next. Its first page shows with checkmarks which required mods it found."
LITE_TOP = "Lite keeps every VATS feature and turns off the extra damage rules, for games where another mod balances combat. Off in Lite:"
INSTALLER_END = "An installer can only see mods with an .esp or .esm file. It cannot check SKSE64 or Address Library, so make sure you have both. Everything can be changed later in the SkyVATS menu, and what you changed there stays when you install again."
ORDER = ["Dismembering Framework.esm", "DF - Official Humanoid Pack.esp", "SkyVATS.esp"]
SETTINGS = [
    ("Fighting", "time, hit chance, stamina cost, criticals, damage, armor, limb health, who can be picked"),
    ("Screen", "color, text size, camera, expected damage, sound (off by default)"),
    ("Limbs and Kills", "dismemberment, whether unhurt limbs stay on, finisher moment, kill animations and how often they play"),
    ("Controls", "every key and gamepad button"),
]
LIMITS = [
    "The installer is in English, the mod itself speaks every language of the game",
    "Only people can lose limbs, creatures can be targeted and crippled but not cut",
    "With the shoulder and hip setting the whole limb disappears, but the piece that falls is the forearm or calf",
    "Shouts, runes, summons, healing yourself, power attacks, bashes and horseback are outside VATS",
    "Bosses take heavy damage from a critical on a crippled limb instead of dying at once",
    "Spriggans and enemies on their knees die from an ordinary strike, the game refuses kill animations on them",
    "Skyrim VR is not supported",
    "Other Skyrim versions than 1.7.104 have not been tested",
]
HELP = [
    ("VATS does not open", "Draw your weapon first and look at an enemy, and check that you started through SKSE"),
    ("No settings menu", "Install SkyUI and MCM Helper, then wait a moment after loading a save"),
    ("No limbs come off", "Install Dismembering Framework and its Humanoid Asset Pack, and leave Dismemberment on"),
    ("People who are not enemies", "Turn off Enemies Only to pick anyone except followers and children"),
    ("Strikes cost too much stamina", "Another combat mod may charge for the same swing, so lower Stamina Cost"),
    ("Too much slow motion", "Raise the speeds under Time Control in the menu, or press Tab to stop the strikes"),
    ("Something else", "Send the log file with your report, it lists the combat mods SkyVATS found"),
]
SOURCE = "https://github.com/RetchERez/skyrim-vats"
LOG = r"Documents\My Games\Skyrim Special Edition\SKSE\SkyVATS.log"
TRAILER = "https://youtu.be/hW9bc52fRMw"
SHOTS = [
    ("01-choose-a-limb", "Choose a limb"), ("02-critical-on-a-crippled-arm", "Critical on a crippled arm"),
    ("03-arm-severed", "Arm severed"), ("09-right-arm-crippled", "Arm crippled"),
    ("04-sabre-cat-limbs", "Creatures have their own limbs"), ("05-sabre-cat-strike", "Strike on a sabre cat"),
    ("07-dragon", "Bow against a dragon"), ("06-firebolt", "Firebolt"),
    ("08-bow-two-shots", "Two shots queued"), ("11-battleaxe-kill-animation", "Kill animation"),
    ("10-fallout-green", "Fallout green"), ("12-amber", "Amber"),
    ("13-ice-blue", "Ice blue"), ("14-installer", "The installer"),
]
MADE = [
    ("Made from scratch", "the mod was written in two days, 26 and 27 December 2026, by Claude, an AI from Anthropic, directed and tested by RetchERezzed"),
    ("No game code or files", "the mod contains no code, models, animations or sounds from Fallout 4 or Skyrim, the kill animations it plays are the ones already in your game"),
    ("Not a port", "V.A.T.S. in Fallout 4 was the model for the controls and for some balance numbers, the code behind it is new and written for Skyrim"),
    ("December 26", "design, first build, the targeting screen, spells, creature limbs and the first kill animations"),
    ("December 27", "all other kill animations, compatibility with other mods, the installer, nine languages, version 1.0 and the trailer"),
    ("December 28", "version 1.1 with the license files and the public source code"),
    ("In numbers", "about 10,000 lines of C++, more than 80 saved steps in the project history, 141 of the game's kill animations, nine languages"),
    ("Tested in the game", "49 automatic fights and checks in Skyrim itself, each passed at least once during development, the log and screenshots were read after every run"),
    ("Real footage", "every screenshot and the trailer were recorded in the game with the mod running"),
    ("Built with", "the open source library CommonLibSSE-NG and the public plugin interfaces of Dismembering Framework, True Directional Movement and SmoothCam, see the credits"),
]
GPL = "https://www.gnu.org/licenses/gpl-3.0.html"
LEGAL = [
    ("Full license text", f"in LICENSE.txt in the download, on [url={SOURCE}/blob/main/LICENSE]GitHub[/url] and on the [url={GPL}]official GNU page[/url]"),
    ("Full source code", f"public on [url={SOURCE}]GitHub[/url], the source of this exact version is under [url={SOURCE}/tree/v1.1]v1.1[/url] and in the source file in the Files tab"),
    ("What you may do", "use, study, change, convert, share and re-upload SkyVATS, on any site, also for money, without asking first"),
    ("What the license asks of you", "keep the copyright and license notices, say what you changed, and pass on your version under GPL-3.0 with its source code"),
    ("Page permissions", "if anything in the permissions of this page reads narrower than GPL-3.0, GPL-3.0 applies"),
    ("CommonLibSSE-NG", "SkyVATS is built with [url=https://github.com/alandtse/CommonLibSSE-NG]CommonLibSSE-NG[/url] by alandtse and contributors, licensed under GPL-3.0-or-later with a modding exception and a linking exception"),
    ("Other libraries", "their copyright and license notices are in THIRD_PARTY.txt in the download"),
    ("Where every part comes from", f"in ORIGIN.txt in the download and on [url={SOURCE}/blob/main/ORIGIN.md]GitHub[/url]"),
    ("Game content", "the mod contains no files from any game, what you see of Skyrim in the pictures and the trailer belongs to its owners and is not covered by this license"),
    ("Names", "Skyrim, The Elder Scrolls, Fallout and V.A.T.S. belong to their owners, SkyVATS is an unofficial fan project and is not connected to or endorsed by Bethesda Softworks"),
]
CREDITS = [
    ("Seb263", N + "126203", "Dismembering Framework and its interface"),
    ("alandtse and contributors", "https://github.com/alandtse/CommonLibSSE-NG", "CommonLibSSE-NG"),
    ("Ershin", N + "51614", "True Directional Movement and its interface"),
    ("mwilsnd", N + "41252", "SmoothCam and its interface"),
    ("The SKSE team", "https://skse.silverlock.org/", "SKSE64"),
]
INTRO = ("Slow time, pick a limb, queue your strikes and watch them play out. SkyVATS brings the targeting of Fallout 4 to Skyrim "
         "and is balanced around Skyrim's own stamina, armor and skills.")

TECH = [
    ("Type", "a native SKSE plugin for Skyrim 1.7.104 that finds its places in the game through Address Library"),
    ("Plugin file", "SkyVATS.esp is a light plugin with one quest for the settings menu, it changes none of the game's records, so it cannot conflict in the load order and needs no conflict patch"),
    ("Animations", "none are added or replaced, strikes use whatever attack animations you have installed, kill animations are the game's own"),
    ("Hits", "the game itself makes each hit, SkyVATS takes it at one place in the hit code and adds the limb, limb damage and criticals"),
    ("Kill animations", "SkyVATS knows 141 of the game's paired animations and starts a fitting one when a melee strike will kill"),
    ("Camera", "SkyVATS moves the third person camera only while strikes play, SmoothCam is asked to stand aside, other mods that move the same camera at that moment clash"),
    ("Time", "it sets the game's global speed while VATS is open and gives it back after, if another mod changes the speed meanwhile SkyVATS lets go"),
    ("Buttons", "while VATS is open the buttons go to VATS, so hotkeys of other mods wait until you leave"),
    ("Checks at start", "the log lists the combat mods that were found, and settings that would double up or clash are switched off"),
]
WHY = [
    ("Why these work", GREEN, [
        ("Precision", "it finds melee hits with its own collision and passes them to the game's normal hit code, which is where SkyVATS takes over"),
        ("Next-Gen Decapitations", "it only changes how a severed head looks, SkyVATS decides when one comes off"),
        ("Dismembering Framework", "SkyVATS calls its public interface to cut, without it cutting is off and everything else works"),
        ("True Directional Movement", "SkyVATS uses its public interface to switch off directional movement and target lock while VATS is open, and gives both back when you leave"),
        ("TrueHUD", "it draws its own health bars and touches no combat, so the worst case is a bar behind a VATS box"),
        ("VioLens", "it is a plugin without code that overrides 41 of the 141 kill animations SkyVATS uses and changes the conditions of 39, if one of those refuses to start SkyVATS plays it without the conditions"),
        ("Wildcat", "it has no code of its own and changes none of the kill animations SkyVATS uses, but it charges stamina for attacks, and that can come on top of the VATS cost"),
        ("Blade and Blunt", "its code is made for the 1.7 address files, it changes only the general conditions for kill animations, which SkyVATS does not use, and its stamina costs can come on top, it also needs Actor Value Generator"),
        ("TK Dodge AE", "its code is made for the 1.7 address files, and a dodge and a VATS strike never run at the same time"),
        ("Attack - MCO|DXP", "its attacks send the same start, hit and stop events that SkyVATS waits for, it needs Nemesis and Animation Motion Revolution, whose original file is older than 1.7.104, an unofficial 1.7.104 update exists"),
        ("SmoothCam", "SkyVATS uses its public interface to borrow the camera while strikes play and gives it back after"),
        ("Improved Camera SE", "it turns every switch to third person into its own first person view, so SkyVATS leaves its strike camera off when it finds this mod, use the unofficial 1.7.104 update because the original file is from 2024"),
        ("Precision Locational Damage", "it multiplies melee damage by body part, so SkyVATS switches off its own limb damage when it finds this mod, its effects follow the place the blade touched and not always the limb you picked"),
        ("Archery Locational Damage", "it does the same for arrows, and SkyVATS switches off its own limb damage here too, for melee as well"),
        ("Skyrim Souls RE", "it keeps the game running in menus, VATS cannot open on top of a menu and ends when one opens"),
        ("Chocolate Poise - Reforged", "it builds up staggers from hits and leaves the kill animations alone, but being staggered can break off your own strike"),
        ("Open Animation Replacer", "it swaps animation files, the events stay the same"),
        ("Paired Animation Improvements", "it repairs events inside paired animations and does not start or stop any"),
        ("Animation Queue Fix", "it only changes how animation files are loaded"),
        ("Ordinator", "it has no code of its own, perks count because the game calculates the damage, and none of the kill animations are touched"),
        ("Adamant", "it has no code of its own and only changes perks and skill damage, it needs powerofthree's Tweaks, Spell Perk Item Distributor and Keyword Item Distributor, which have files for 1.7, and Scrambled Bugs, whose checked file is from March 2023 and may not load on 1.7.104"),
        ("Mysticism and Apocalypse", "spells are recognized by how they are cast and not by name, so every spell that flies or sprays at an enemy works"),
        ("SkyUI, moreHUD SE and QuickLoot IE", "they are screen mods, and VATS draws its own boxes"),
    ]),
    ("Why these do not work", RED, [
        ("Valhalla Combat", "the checked file 1.3.3 was built in December 2022, long before Skyrim 1.7, and it starts its own executions and stamina rules on the same hits, unofficial 1.7.104 updates exist but were not tested with SkyVATS"),
        ("Kaputt", "the checked file 1.3.1 was built before the 1.7 address files, and it takes over the killing blow and switches off the game's own kill animations, which SkyVATS needs"),
        ("POISE", "the checked file 1.0.2 was built in August 2022 and does not carry the version information newer Skyrim versions ask for, its separate NG version was not checked"),
        ("SCAR", "the checked file 1.06b was built in October 2022, before the 1.7 address files, newer unofficial builds were not checked"),
        ("Locational Damage", "the checked file 1.0.0 was built in March 2021 and does not carry the version information newer Skyrim versions ask for"),
    ]),
]
AVOID = [
    "Another mod that slows time on its own during combat, both would set the same game speed",
    "Another mod that changes damage by body part, use one or the other",
    "Another mod that plays its own executions or finishers on the killing blow",
    "Any other camera mod that takes over the third person camera during attacks",
]

# Every other mod that is mentioned in a text becomes a link.
LINKS = {n: u for _, rows in TABLE for n, u, *_ in rows} | {n: u for rows in (REQUIRED, CUTTING, MENU, GOOD) for n, u, *_ in rows} | {
    "SKSE": N + "30379",  "Address Library": N + "32444", "Humanoid Asset Pack": N + "126327", "Official Humanoid Asset Pack": N + "126327",
    "Nemesis": N + "60033", "Pandora": N + "133232", "FNIS": N + "3038", "Animation Motion Revolution": N + "50258",
    "Actor Value Generator": N + "84743", "Scrambled Bugs": N + "43532", "powerofthree's Tweaks": N + "51073",
    "Spell Perk Item Distributor": N + "36869", "Keyword Item Distributor": N + "55728",
    "Mod Organizer 2": N + "6194", "Vortex": "https://www.nexusmods.com/site/mods/1",
}
NAMES = re.compile(r"(?<![\w/\[])(" + "|".join(re.escape(n) for n in sorted(LINKS, key=len, reverse=True)) + r")(?!\w)")


def bb(text): return NAMES.sub(lambda m: f"[url={LINKS[m[1]]}]{m[1]}[/url]", text)
def md(text): return NAMES.sub(lambda m: f"[{m[1]}]({LINKS[m[1]]})", text)


# ---- Nexus ----
def c(color, text): return f"[color={color}]{text}[/color]"
def b(text): return f"[b]{text}[/b]"
def head(text): return f"\n[size=5]{c(SILVER, b(text))}[/size]\n[line]\n"
def sub(text, color): return f"[size=4]{c(color, b(text))}[/size]\n"
def items(rows, kind=""): return f"[list{kind}]\n" + "".join(f"[*]{r}\n" for r in rows) + "[/list]\n"
def mods(rows): return items(f"[url={u}]{b(n)}[/url]{' ' + v if v else ''}, {bb(w)}" for n, u, v, w in rows)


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

def technical():
    t = sub("How SkyVATS works", SILVER) + items(f"{c(WHITE, b(n))}: {bb(w)}" for n, w in TECH)
    for title, color, rows in WHY:
        t += sub(title, color) + items(f"{b(bb(n))}: {bb(w)}" for n, w in rows)
    return t + sub("Not in the list?", AMBER) + "Most mods are fine. These kinds are likely to clash:\n" + items(AVOID)


def nexus():
    t = f"[center][size=6]{c(SILVER, b('SKY'))}{c(GREEN, b('VATS'))}[/size]\n[size=4]{c(WHITE, b('Aim at limbs in slow motion, like V.A.T.S. in Fallout 4'))}[/size]\n"
    t += f"[size=3]By RetchERezzed*[/size]\n[size=3]{c(GREY, f'v{VERSION} for Skyrim 1.7.104')}[/size]\n\n[size=3]{c(WHITE, b(LOCALIZED))}[/size]\n\n[youtube]{TRAILER.rsplit('/', 1)[-1]}[/youtube][/center]\n\n[size=3]{INTRO}[/size]\n\n[size=3]{c(GREY, 'Free and open source under the')} [url={GPL}]GNU GPL v3.0[/url]{c(GREY, ', source code on')} [url={SOURCE}]GitHub[/url][/size]\n"
    t += head("FEATURES") + "[size=3]" + items(f"{c(WHITE, b(n))}: {w}" for n, w in FEATURES) + "[/size]"
    t += head("WHAT TO INSTALL") + "[size=3]"
    t += sub("Required", GREEN) + "SkyVATS does not run without these two.\n" + mods(REQUIRED)
    t += sub("Needed for severing limbs", BLUE) + "Without them you can still aim at limbs and cripple them.\n" + mods(CUTTING)
    t += sub("Needed for the settings menu", BLUE) + "Without them SkyVATS uses its default settings.\n" + mods(MENU)
    t += sub("Optional, good together", AMBER) + mods(GOOD)
    t += sub("Not needed", GREY) + items(map(bb, NOTNEEDED)) + "[/size]"
    t += head("WHICH SETUP IS YOURS?") + "[size=3]" + items(f"{c(WHITE, b(n))}: {bb(w)}" for n, w in SETUPS) + "[/size]"
    t += head("INSTALLATION") + "[size=3]" + bb("Use a mod manager such as Mod Organizer 2 or Vortex, and back up your save first.\n") + items(map(bb, STEPS), "=1")
    t += "Load order:\n[code]" + "\n".join(ORDER) + "[/code]\n" + bb(INSTALLER_TOP) + "\n" + items(f"{c(WHITE, b(n))}: {bb(w)}" for n, w in INSTALLER) + LITE_TOP + "\n" + items(LITE) + bb(INSTALLER_END) + "[/size]\n"
    t += head("CONTROLS") + "[size=3]" + items(f"{c(WHITE, b(a))}: {k}, or {c(GREEN, g)} on a gamepad" for a, k, g in CONTROLS) + "A short press on D-pad down still opens Favorites.[/size]\n"
    t += head("COMPATIBILITY") + table() + "[size=3]" + legend() + "Mods that only add armor, weapons, followers, quests, textures or weather should be fine.[/size]\n"
    t += head("TECHNICAL DETAILS") + "[size=3]" + technical() + "[/size]"
    t += head("SETTINGS") + "[size=3]Pause menu > Mod Configuration > SkyVATS\n" + items(f"{c(WHITE, b(n))}: {w}" for n, w in SETTINGS) + "[/size]"
    t += head("KNOWN LIMITS") + "[size=3]" + items(map(bb, LIMITS)) + "[/size]"
    t += head("HELP") + "[size=3]" + items(f"{c(WHITE, b(n))}: {bb(w)}" for n, w in HELP) + f"The log file:\n[code]{LOG}[/code][/size]\n"
    t += head("HOW IT WAS MADE") + "[size=3]" + items(f"{c(WHITE, b(n))}: {bb(w)}" for n, w in MADE) + f"The full record is on [url={SOURCE}/blob/main/ORIGIN.md]GitHub[/url].\n[/size]"
    t += head("CREDITS") + "[size=3]" + items(f"[url={u}]{n}[/url] for {bb(w)}" for n, u, w in CREDITS)
    t += "[/size]" + head("LICENSE AND SOURCE CODE") + "[size=3]" + b("SkyVATS, Copyright (C) 2026 RetchERezzed") + "\n\n"
    t += f"This program is free software: you can redistribute it and/or modify it under the terms of the [url={GPL}]GNU General Public License, version 3[/url], as published by the Free Software Foundation, with the additional permissions in the file EXCEPTIONS.txt.\n\n"
    t += "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY, without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.\n\n"
    t += items(f"{c(WHITE, b(n))}: {w}" for n, w in LEGAL) + "\n*AI-Directed by Retch[/size]\n"
    return t


# ---- README ----
def grid(top, rows): return "| " + " | ".join(top) + " |\n|" + " --- |" * len(top) + "\n" + "".join("| " + " | ".join(str(x).replace("|", "\\|") for x in r) + " |\n" for r in rows) + "\n"
def linked(rows): return grid(("Mod", "Version used", "What it does"), [(f"[{n}]({u})", v or "newest", md(w[0].upper() + w[1:])) for n, u, v, w in rows])
def bullets(rows): return "".join(f"- {r}\n" for r in rows) + "\n"


def readme():
    dot = {TESTED[0]: "\U0001F7E2", BUILTIN[0]: "\U0001F535", EXPECTED[0]: "\u26AA", UNTESTED[0]: "\U0001F7E1", NO[0]: "\U0001F534"}
    word = lambda s: f"{dot[s[0]]} {s[0].capitalize()}"
    t = f"[![Watch the SkyVATS trailer](docs/release/screenshots/00-title.jpg)]({TRAILER})\n\n# SkyVATS\n\n**Aim at limbs in slow motion, like V.A.T.S. in Fallout 4.** v{VERSION} for Skyrim Special Edition 1.7.104.\n\n{LOCALIZED}\n\n"
    t += INTRO + f"\n\n**[Watch the trailer]({TRAILER})** · **[Download the latest version]({SOURCE}/releases/latest)** · **[Changelog](CHANGELOG.md)**\n\n"
    parts = ["Screenshots", "Features", "What to install", "Which setup is yours", "Installation", "Controls", "Compatibility", "Technical details", "Settings", "Known limits", "Help", "Building it yourself", "How it was made", "Credits and license"]
    t += " · ".join(f"[{p}](#{p.lower().replace(' ', '-')})" for p in parts) + "\n\n"
    cell = lambda f, w: f"![{w}](docs/release/screenshots/{f}{'.png' if f.startswith('14') else '.jpg'})<br>{w}"
    t += "## Screenshots\n\n| | |\n| --- | --- |\n" + "".join(f"| {cell(*SHOTS[i])} | {cell(*SHOTS[i + 1])} |\n" for i in range(0, len(SHOTS), 2)) + "\n"
    t += "## Features\n\n" + bullets(f"**{n}:** {w}" for n, w in FEATURES)
    t += "## What to install\n\n### \U0001F7E2 Required\n\nSkyVATS does not run without these two.\n\n" + linked(REQUIRED)
    t += "### \U0001F535 Needed for severing limbs\n\nWithout them you can still aim at limbs and cripple them.\n\n" + linked(CUTTING)
    t += "### \U0001F535 Needed for the settings menu\n\nWithout them SkyVATS uses its default settings.\n\n" + linked(MENU)
    t += "### \U0001F7E1 Optional, good together\n\n" + linked(GOOD) + "### Not needed\n\n" + bullets(map(md, NOTNEEDED))
    t += "## Which setup is yours\n\n" + grid(("You play with", "Do this"), [(f"**{n}**", md(w)) for n, w in SETUPS])
    t += "## Installation\n\n" + md("Use a mod manager such as Mod Organizer 2 or Vortex, and back up your save first.\n\n") + "".join(f"{i}. {md(s)}\n" for i, s in enumerate(STEPS, 1))
    t += "\nLoad order:\n\n```\n" + "\n".join(ORDER) + "\n```\n\n" + md(INSTALLER_TOP) + "\n\n" + grid(("Page", "Options"), [(f"**{n}**", md(w)) for n, w in INSTALLER]) + LITE_TOP + "\n\n" + bullets(LITE) + md(INSTALLER_END) + "\n\n"
    t += "## Controls\n\n" + grid(("Action", "Keyboard and mouse", "Gamepad"), CONTROLS) + "A short press on D-pad down still opens Favorites. Every button can be changed in the menu.\n\n"
    t += "## Compatibility\n\n" + grid(("Status", "Meaning"), [(word(s), w[0].upper() + w[1:]) for s, w in LEGEND])
    for group, rows in TABLE:
        t += f"### {group}\n\n" + grid(("Mod", "Version checked", "Status", "Good to know"), [(f"[{n}]({u})", v or "-", word(s), note) for n, u, v, s, note in rows])
    t += "Mods that only add armor, weapons, followers, quests, textures or weather should be fine.\n\n"
    t += "## Technical details\n\n### How SkyVATS works\n\n" + bullets(f"**{n}:** {md(w)}" for n, w in TECH)
    for title, _, rows in WHY:
        t += f"### {title}\n\n" + grid(("Mod", "Reason"), [(md(n), w[0].upper() + md(w)[1:] if md(w)[0] != "[" else md(w)) for n, w in rows])
    t += "### Not in the list?\n\nMost mods are fine. These kinds are likely to clash:\n\n" + bullets(AVOID)
    t += "## Settings\n\nPause menu > Mod Configuration > SkyVATS\n\n" + grid(("Page", "What you can change"), SETTINGS)
    t += "## Known limits\n\n" + bullets(map(md, LIMITS)) + "## Help\n\n" + grid(("Problem", "Try this"), [(n, md(w)) for n, w in HELP]) + f"The log file is `{LOG}`.\n\n"
    t += "## Building it yourself\n\nYou need Visual Studio 2022 with C++ and [xmake](https://xmake.io/).\n\n```\ngit clone https://github.com/alandtse/CommonLibSSE-NG extern/CommonLibSSE-NG\ngit -C extern/CommonLibSSE-NG checkout cb625a9064b9354a417568b11f32667c282ed0bd\ngit -C extern/CommonLibSSE-NG submodule update --init --recursive\nxmake build SkyVATS\npython tools/package.py\n```\n\nThe zips appear in `build/release`. This page and the Nexus page are written by `python tools/make_pages.py`.\n\n"
    t += "## How it was made\n\n" + bullets(f"**{n}:** {md(w)}" for n, w in MADE) + "The full record is in [ORIGIN.md](ORIGIN.md).\n\n"
    t += "## Credits and license\n\n" + bullets(f"[{n}]({u}) for {md(w)}" for n, u, w in CREDITS)
    t += "Copyright (C) 2026 RetchERezzed. SkyVATS is free software under the [GNU General Public License v3.0](LICENSE) with the modding exception in `EXCEPTIONS`. `src/TrueDirectionalMovementAPI.h` and `src/SmoothCamAPI.h` come from the authors of those mods. Notices of the libraries in the plugin are in `THIRD_PARTY.txt`.\n\nSkyVATS is a fan project and is not connected to Bethesda Softworks.\n"
    return t


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    pages = {ROOT / "README.md": readme(), OUT / "NEXUS_DESCRIPTION.bbcode": nexus(),
             ROOT / f"release/SkyVATS_v{VERSION}/NEXUS_DESCRIPTION.bbcode": nexus(),
             OUT / "NEXUS_COMPATIBILITY_TABLE.bbcode": f"[size=5]{c(SILVER, b('COMPATIBILITY'))}[/size]\n[line]\n" + table() + "[size=3]" + legend() + "[/size]\n" + head("WHY OR WHY NOT") + "[size=3]" + technical() + "[/size]"}
    for path, text in pages.items():
        if path.suffix == ".bbcode":  # Nexus makes an empty bullet out of a line break after [list]
            text = re.sub(r"(\[list(?:=1)?\])\n+", r"\1", text)
        assert "\u2014" not in text and "\u2013" not in text, path
        for line in text.splitlines():
            if line.startswith(("[*]", "- ")):
                assert not line.rstrip().endswith((".", ";")) and "; " not in line, line
        for tag in ("b", "size", "color", "list", "url", "font", "center", "code"):
            if path.suffix == ".bbcode":
                assert text.count(f"[{tag}]") + text.count(f"[{tag}=") == text.count(f"[/{tag}]"), (path, tag)
        bare = re.sub(r"\[url=.*?\[/url\]|\[code\].*?\[/code\]|```.*?```|`[^`\n]*`|\[[^\]\n]*\]\([^)\n]*\)", "", text, flags=re.S)
        missed = [m[0] for m in NAMES.finditer(bare)]
        assert not missed, (path.name, missed)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")
        print(path.relative_to(ROOT), len(text), "characters")
