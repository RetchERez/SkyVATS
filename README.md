![SkyVATS: aim at limbs in slow motion](docs/release/banner.png)

# SkyVATS

**Aim at limbs in slow motion, like V.A.T.S. in Fallout 4.** Version 1.0.0 for Skyrim Special Edition 1.7.104.

> **Status:** candidate for 1.0, not released yet.

Slow time, pick a limb, queue your strikes and watch them play out. SkyVATS brings the targeting of Fallout 4 to Skyrim and is balanced around Skyrim's own stamina, armor and skills.

[Features](#features) · [What to install](#what-to-install) · [Which setup is yours](#which-setup-is-yours) · [Installation](#installation) · [Controls](#controls) · [Compatibility](#compatibility) · [Settings](#settings) · [Known limits](#known-limits) · [Help](#help) · [Building it yourself](#building-it-yourself) · [Credits and license](#credits-and-license)

## Features

- **Aim at limbs:** head, torso, arms and legs, each with its own hit chance, armor and limb health
- **Slow or stopped time:** very slow by default like Fallout 4, or a full stop like Fallout 3
- **Queue up to five strikes:** paid with stamina, on different limbs and different enemies
- **Almost any weapon:** melee weapons, bows, crossbows, staffs, scrolls, fists and beast claws, in either hand
- **Aimable spells:** every spell you can aim at an enemy, also from other mods, paid with magicka as always
- **Cripple limbs:** a bad leg slows, a bad right arm hits weaker, a bad left arm cannot block
- **Cut limbs off:** aim the killing blow at a limb, or land a critical on a crippled one
- **Kill animations:** a killing melee strike can become one of Skyrim's own kill animations
- **Finisher moment:** time slows as your blade is about to kill the last enemy, and you choose what comes off
- **Critical meter:** fills as you hit, criticals never miss
- **Grows with your skill:** a beginner manages two to four strikes, a master fills the queue
- **Damage before you strike:** the light part of a bar is what is left after your chosen strikes, the black part is gone
- **Resistances:** one short line tells you if the enemy is weak to, resists or is immune to your spell
- **Your colors:** silver, Fallout 4 green, amber, ice blue or your own
- **Keyboard and gamepad:** both work at the same time, and every button can be changed

## What to install

### 🟢 Required

SkyVATS does not run without these two.

| Mod | Version used | What it does |
| --- | --- | --- |
| [SKSE64](https://www.nexusmods.com/skyrimspecialedition/mods/30379) | 2.3.1 | Runs the mod, always start the game through it |
| [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444) | 13 | Lets the mod find its way in your game version |

### 🔵 Needed for cutting limbs off

Without them you can still aim at limbs and cripple them.

| Mod | Version used | What it does |
| --- | --- | --- |
| [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) | 1.2.3 | Does the actual cutting |
| [DF - Official Humanoid Asset Pack](https://www.nexusmods.com/skyrimspecialedition/mods/126327) | 1.0.1 | The cut limbs for people |

### 🔵 Needed for the settings menu

Without them SkyVATS uses its default settings.

| Mod | Version used | What it does |
| --- | --- | --- |
| [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604) | newest | Adds the mod settings menu to the pause menu |
| [MCM Helper](https://www.nexusmods.com/skyrimspecialedition/mods/53000) | 1.6.3 | Shows and saves the SkyVATS settings |

### 🟡 Optional, good together

| Mod | Version used | What it does |
| --- | --- | --- |
| [Precision](https://www.nexusmods.com/skyrimspecialedition/mods/72347) | 2.0.6 | More accurate melee hits |
| [Next-Gen Decapitations](https://www.nexusmods.com/skyrimspecialedition/mods/135254) | 1.4.4 | Better looking severed heads |
| [Mysticism](https://www.nexusmods.com/skyrimspecialedition/mods/27839) | 2.5.0 | Magic overhaul, its aimable spells work in VATS |
| [Apocalypse](https://www.nexusmods.com/skyrimspecialedition/mods/1090) | 10.3.0 | New spells, the aimable ones work in VATS |
| [SSE Engine Fixes](https://www.nexusmods.com/skyrimspecialedition/mods/17230) | 7.0.21 | Fewer crashes in general |
| [Crash Logger](https://www.nexusmods.com/skyrimspecialedition/mods/59818) | 1.27.0 | Makes a crash report you can send |

### Not needed

- Nemesis, Pandora or FNIS, SkyVATS adds no animations
- The paid Anniversary Upgrade
- A new game
- A patch for any mod in the table

## Which setup is yours

| You play with | Do this |
| --- | --- |
| **Close to vanilla** | Install the required mods, the cutting mods and the menu mods, and you are done |
| **First person fighter** | The same, plus Precision and Next-Gen Decapitations |
| **Third person with target lock** | The same, plus True Directional Movement and TrueHUD |
| **Perk overhaul** | Pick one, Ordinator or Adamant, not both |
| **Combat overhaul** | Pick one, Wildcat or Blade and Blunt, not both, and lower Stamina Cost in the SkyVATS menu if strikes feel too expensive |
| **Already using limb damage** | Turn off Limb Damage Multipliers and Limb Damage Outside VATS in the SkyVATS menu |

## Installation

Use a mod manager such as Mod Organizer 2 or Vortex, and back up your save first.

1. Make sure Skyrim is version 1.7.104 and starts through SKSE
2. Install Address Library
3. Install Dismembering Framework, then its Official Humanoid Asset Pack
4. Install SkyUI, then MCM Helper
5. Install SkyVATS and turn on SkyVATS.esp
6. Start the game through SKSE, load a save and draw your weapon
7. Look at an enemy and press V, or hold D-pad down

Load order:

```
Dismembering Framework.esm
DF - Official Humanoid Pack.esp
SkyVATS.esp
```

There is no installer with options, because there is only one version. SkyVATS checks which combat mods are running each time the game starts.

## Controls

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Open VATS, weapon drawn | V | Hold D-pad down |
| Choose a limb | Mouse, or W / S | Left stick |
| Switch enemy | A / D | Right stick |
| Add a strike | Left click or V | Right trigger |
| Undo the last strike | Right click | Left trigger |
| Use a critical | Space | X |
| Switch hand | Q | Y |
| Strike | E | A |
| Leave or stop | Tab or Esc | B |

A short press on D-pad down still opens Favorites. Every button can be changed in the menu.

## Compatibility

| Status | Meaning |
| --- | --- |
| 🟢 Tested | Installed during the SkyVATS test runs |
| 🔵 Built in | SkyVATS finds it and adjusts, not yet tried in game |
| ⚪ Should work | Files checked, no clash found, not yet tried in game |
| 🟡 Untested | Could go either way, try it on a spare save |
| 🔴 Not compatible | Do not use it together with SkyVATS |

### Combat

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Precision](https://www.nexusmods.com/skyrimspecialedition/mods/72347) | 2.0.6 | 🟢 Tested | Recommended |
| [True Directional Movement](https://www.nexusmods.com/skyrimspecialedition/mods/51614) | 2.3.1 | 🔵 Built in | Asked to let go while VATS is open |
| [Blade and Blunt](https://www.nexusmods.com/skyrimspecialedition/mods/34549) | 4.0.6 | ⚪ Should work | Strikes may cost extra stamina |
| [Wildcat](https://www.nexusmods.com/skyrimspecialedition/mods/1368) | 7.1.0 | ⚪ Should work | Strikes may cost extra stamina |
| [TK Dodge AE](https://www.nexusmods.com/skyrimspecialedition/mods/15309) | 3.2 | ⚪ Should work | Dodge before or after VATS |
| [Attack - MCO\|DXP](https://www.nexusmods.com/skyrimspecialedition/mods/175044) | 1.6.0.6 | 🟡 Untested | Replaces the attacks VATS uses |
| [Valhalla Combat](https://www.nexusmods.com/skyrimspecialedition/mods/64741) | 1.3.3 | 🔴 Not compatible | Plays its own executions, old file |

### Kill animations

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Next-Gen Decapitations](https://www.nexusmods.com/skyrimspecialedition/mods/135254) | 1.4.4 | 🟢 Tested | Recommended |
| [VioLens](https://www.nexusmods.com/skyrimspecialedition/mods/668) | 2.30 | 🟡 Untested | Changes rules of 27 kill animations |
| [Kaputt](https://www.nexusmods.com/skyrimspecialedition/mods/78063) | 1.3.1 | 🔴 Not compatible | Takes over the killing blow |

### Animation and camera

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Open Animation Replacer](https://www.nexusmods.com/skyrimspecialedition/mods/92109) | 3.2.1 | ⚪ Should work |  |
| [Animation Queue Fix](https://www.nexusmods.com/skyrimspecialedition/mods/82395) | 1.0.2 | ⚪ Should work |  |
| [Paired Animation Improvements](https://www.nexusmods.com/skyrimspecialedition/mods/99621) | 1.0.3 | 🟡 Untested | Touches the same kill animations |
| [Improved Camera SE](https://www.nexusmods.com/skyrimspecialedition/mods/93962) | - | 🟡 Untested | Both use the camera |
| [SmoothCam](https://www.nexusmods.com/skyrimspecialedition/mods/41252) | 1.7 | 🔴 Not compatible | Fights over the strike camera |

### Perks and magic

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Mysticism](https://www.nexusmods.com/skyrimspecialedition/mods/27839) | 2.5.0 | 🟢 Tested |  |
| [Apocalypse](https://www.nexusmods.com/skyrimspecialedition/mods/1090) | 10.3.0 | 🟢 Tested |  |
| [Ordinator](https://www.nexusmods.com/skyrimspecialedition/mods/1137) | 9.35.0 | ⚪ Should work |  |
| [Adamant](https://www.nexusmods.com/skyrimspecialedition/mods/30191) | 6.0.9 | ⚪ Should work |  |

### Screen

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604) | - | 🟢 Tested | Needed for the settings menu |
| [moreHUD SE](https://www.nexusmods.com/skyrimspecialedition/mods/12688) | 5.4.9 | 🟢 Tested |  |
| [QuickLoot IE](https://www.nexusmods.com/skyrimspecialedition/mods/120075) | 4.1.3 | 🟢 Tested |  |
| [TrueHUD](https://www.nexusmods.com/skyrimspecialedition/mods/62775) | 1.1.10 | ⚪ Should work | Its bars may show behind the boxes |

### Limb damage

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) | 1.2.3 | 🟢 Tested | Needed for cutting |
| [Precision Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/111351) | - | 🟡 Untested | Use one limb damage system only |

Mods that only add armor, weapons, followers, quests, textures or weather should be fine.

## Settings

Pause menu > Mod Configuration > SkyVATS

| Page | What you can change |
| --- | --- |
| Fighting | speed, hit chance, stamina cost, damage, limb health, who can be picked |
| Screen | color, text size, camera, expected damage, sound (off by default) |
| Limbs and Kills | cutting, realistic cutting, finisher moment, kill animations and how often they play |
| Controls | every key and gamepad button |

## Known limits

- Only people can lose limbs, creatures can be targeted and crippled but not cut
- With the shoulder and hip setting the whole limb disappears, but the piece that falls is the forearm or calf
- Shouts, runes, summons, healing yourself, power attacks, bashes and horseback are outside VATS
- Bosses take heavy damage from a critical on a crippled limb instead of dying at once
- Skyrim VR is not supported
- Other Skyrim versions than 1.7.104 have not been tested

## Help

| Problem | Try this |
| --- | --- |
| VATS does not open | Draw your weapon first and look at an enemy, and check that you started through SKSE |
| No settings menu | Install SkyUI and MCM Helper, then wait a moment after loading a save |
| Nothing gets cut off | Install Dismembering Framework and its Humanoid Asset Pack, and leave Cut Limbs Off on |
| People who are not enemies | Turn off Enemies Only to pick anyone except followers and children |
| Strikes cost too much stamina | Another combat mod may charge for the same swing, so lower Stamina Cost |
| Something else | Send the log file with your report, it lists the combat mods SkyVATS found |

The log file is `Documents\My Games\Skyrim Special Edition\SKSE\SkyVATS.log`.

## Building it yourself

You need Visual Studio 2022 with C++ and [xmake](https://xmake.io/).

```
git submodule update --init --recursive
xmake build SkyVATS
python tools/package.py
```

The zips appear in `build/release`. This page and the Nexus page are written by `python tools/make_pages.py`.

## Credits and license

- [Seb263](https://www.nexusmods.com/skyrimspecialedition/mods/126203) for Dismembering Framework and its interface
- [alandtse and contributors](https://github.com/alandtse/CommonLibSSE-NG) for CommonLibSSE-NG
- [Ershin](https://www.nexusmods.com/skyrimspecialedition/mods/51614) for True Directional Movement and its interface
- [The SKSE team](https://skse.silverlock.org/) for SKSE64

GPL-3.0 with the modding exception in `EXCEPTIONS`. SkyVATS is a fan project and is not connected to Bethesda Softworks.
