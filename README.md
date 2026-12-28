[![Watch the SkyVATS trailer](docs/release/screenshots/00-title.jpg)](https://youtu.be/hW9bc52fRMw)

# SkyVATS

**Aim at limbs in slow motion, like V.A.T.S. in Fallout 4.** Version 1.1.0 for Skyrim Special Edition 1.7.104.

( LOCALIZED · LOCALISÉ · LOKALISIERT · LOCALIZZATO · LOCALIZADO · ZLOKALIZOWANY · ЛОКАЛИЗОВАНО · ローカライズ済み · 已本地化 )

Slow time, pick a limb, queue your strikes and watch them play out. SkyVATS brings the targeting of Fallout 4 to Skyrim and is balanced around Skyrim's own stamina, armor and skills.

**[Watch the trailer](https://youtu.be/hW9bc52fRMw)** · **[Download the latest version](https://github.com/RetchERez/skyrim-vats/releases/latest)** · **[Changelog](CHANGELOG.md)**

[Screenshots](#screenshots) · [Features](#features) · [What to install](#what-to-install) · [Which setup is yours](#which-setup-is-yours) · [Installation](#installation) · [Controls](#controls) · [Compatibility](#compatibility) · [Technical details](#technical-details) · [Settings](#settings) · [Known limits](#known-limits) · [Help](#help) · [Building it yourself](#building-it-yourself) · [How it was made](#how-it-was-made) · [Credits and license](#credits-and-license)

## Screenshots

| | |
| --- | --- |
| ![Choose a limb](docs/release/screenshots/01-choose-a-limb.jpg)<br>Choose a limb | ![Critical on a crippled arm](docs/release/screenshots/02-critical-on-a-crippled-arm.jpg)<br>Critical on a crippled arm |
| ![Arm severed](docs/release/screenshots/03-arm-severed.jpg)<br>Arm severed | ![Arm crippled](docs/release/screenshots/09-right-arm-crippled.jpg)<br>Arm crippled |
| ![Creatures have their own limbs](docs/release/screenshots/04-sabre-cat-limbs.jpg)<br>Creatures have their own limbs | ![Strike on a sabre cat](docs/release/screenshots/05-sabre-cat-strike.jpg)<br>Strike on a sabre cat |
| ![Bow against a dragon](docs/release/screenshots/07-dragon.jpg)<br>Bow against a dragon | ![Firebolt](docs/release/screenshots/06-firebolt.jpg)<br>Firebolt |
| ![Two shots queued](docs/release/screenshots/08-bow-two-shots.jpg)<br>Two shots queued | ![Kill animation](docs/release/screenshots/11-battleaxe-kill-animation.jpg)<br>Kill animation |
| ![Fallout green](docs/release/screenshots/10-fallout-green.jpg)<br>Fallout green | ![Amber](docs/release/screenshots/12-amber.jpg)<br>Amber |
| ![Ice blue](docs/release/screenshots/13-ice-blue.jpg)<br>Ice blue | ![The installer](docs/release/screenshots/14-installer.png)<br>The installer |

## Features

- **Aim at limbs:** head, torso, arms and legs, each with its own hit chance, armor and limb health
- **Slow or stopped time:** very slow by default like Fallout 4, or a full stop like Fallout 3
- **Queue up to five strikes:** paid with stamina, on different limbs and different enemies
- **Almost any weapon:** melee weapons, bows, crossbows, staffs, scrolls, fists and beast claws, in either hand
- **Aimable spells:** every spell you can aim at an enemy, also from other mods, paid with magicka as always
- **Cripple limbs:** a bad leg slows, a bad right arm hits weaker, a bad left arm cannot block
- **Sever limbs:** kill with a blow to a limb that is already hurt, or land a critical on a crippled one, a head can always come off
- **Armor matters:** each piece protects the limb it covers, and the arm that holds a shield is the best protected one
- **Blunt weapons count:** maces and warhammers ignore 25% of the armor in VATS, and armor perks work on what is left
- **Kill animations:** a killing melee strike can become one of Skyrim's own kill animations
- **Finisher moment:** time slows as your blade is about to kill the last enemy, and you choose what comes off
- **Critical meter:** fills as you hit, criticals never miss
- **Grows with your skill:** a beginner manages two to four strikes, a master fills the queue
- **Damage before you strike:** the red part of a bar is what your chosen strikes should take, the black part is already gone, and a crippled limb gets a red box
- **Resistances:** one short line tells you if the enemy is weak to, resists or is immune to your spell
- **Full or Lite:** the installer looks at your other mods and picks the best options for you
- **Your colors:** silver, Fallout 4 green, amber, ice blue or your own
- **Keyboard and gamepad:** both work at the same time, and every button can be changed
- **In your language:** English, French, German, Italian, Spanish, Polish, Russian, Japanese and Traditional Chinese, picked from the language of your game

## What to install

### 🟢 Required

SkyVATS does not run without these two.

| Mod | Version used | What it does |
| --- | --- | --- |
| [SKSE64](https://www.nexusmods.com/skyrimspecialedition/mods/30379) | 2.3.1 | Runs the mod, always start the game through it |
| [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444) | 13 | Lets the mod find its way in your game version |

### 🔵 Needed for severing limbs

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

- [Nemesis](https://www.nexusmods.com/skyrimspecialedition/mods/60033), [Pandora](https://www.nexusmods.com/skyrimspecialedition/mods/133232) or [FNIS](https://www.nexusmods.com/skyrimspecialedition/mods/3038), SkyVATS adds no animations
- The paid Anniversary Upgrade
- A new game
- A patch for any mod in the table

## Which setup is yours

| You play with | Do this |
| --- | --- |
| **Close to vanilla** | Install the required mods, the cutting mods and the menu mods, and you are done |
| **First person fighter** | The same, plus [Precision](https://www.nexusmods.com/skyrimspecialedition/mods/72347) and [Next-Gen Decapitations](https://www.nexusmods.com/skyrimspecialedition/mods/135254) |
| **Third person with target lock** | The same, plus [True Directional Movement](https://www.nexusmods.com/skyrimspecialedition/mods/51614) and [TrueHUD](https://www.nexusmods.com/skyrimspecialedition/mods/62775) |
| **Perk overhaul** | Pick one, [Ordinator](https://www.nexusmods.com/skyrimspecialedition/mods/1137) or [Adamant](https://www.nexusmods.com/skyrimspecialedition/mods/30191), not both |
| **Combat overhaul** | Pick one, [Wildcat](https://www.nexusmods.com/skyrimspecialedition/mods/1368) or [Blade and Blunt](https://www.nexusmods.com/skyrimspecialedition/mods/34549), not both, let the installer pick Lite, and lower Stamina Cost in the SkyVATS menu if strikes feel too expensive |
| **Already using limb damage** | SkyVATS finds the known limb damage mods and switches off its own, for any other one choose Lite |

## Installation

Use a mod manager such as [Mod Organizer 2](https://www.nexusmods.com/skyrimspecialedition/mods/6194) or [Vortex](https://www.nexusmods.com/site/mods/1), and back up your save first.

1. Make sure Skyrim is version 1.7.104 and starts through [SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/30379)
2. Install [Address Library](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
3. Install [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203), then its [Official Humanoid Asset Pack](https://www.nexusmods.com/skyrimspecialedition/mods/126327)
4. Install [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604), then [MCM Helper](https://www.nexusmods.com/skyrimspecialedition/mods/53000)
5. Install SkyVATS, follow the installer and turn on SkyVATS.esp
6. Start the game through [SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/30379), load a save and draw your weapon
7. Look at an enemy and press V, or hold D-pad down

Load order:

```
Dismembering Framework.esm
DF - Official Humanoid Pack.esp
SkyVATS.esp
```

The installer looks at the mods you have turned on and picks the best options, so you can just press Next. Its first page shows with checkmarks which required mods it found.

| Page | Options |
| --- | --- |
| **Edition** | Full, or Lite when [Wildcat](https://www.nexusmods.com/skyrimspecialedition/mods/1368), Smilodon, [Blade and Blunt](https://www.nexusmods.com/skyrimspecialedition/mods/34549), Vigor, Ultimate Combat, Deadly Combat or Requiem is turned on |
| **Dismemberment** | Standard, Realistic or Disabled, the first two only with [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) and its [Humanoid Asset Pack](https://www.nexusmods.com/skyrimspecialedition/mods/126327) |
| **Combat Outside VATS** | Finisher Moment, or Standard Killmoves when [VioLens](https://www.nexusmods.com/skyrimspecialedition/mods/668) is turned on |
| **Time Control** | Slow Motion or Full Stop |
| **Interface Color** | Silver, Fallout 4 Green, Amber or Ice Blue |

Lite keeps every VATS feature and turns off the extra damage rules, for games where another mod balances combat. Off in Lite:

- The head damage bonus
- Armor for each limb
- Blunt weapons ignoring armor
- Limb damage outside VATS
- The Finisher Moment

An installer can only see mods with an .esp or .esm file. It cannot check [SKSE64](https://www.nexusmods.com/skyrimspecialedition/mods/30379) or [Address Library](https://www.nexusmods.com/skyrimspecialedition/mods/32444), so make sure you have both. Everything can be changed later in the SkyVATS menu, and what you changed there stays when you install again.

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
| 🔴 Not compatible | Do not use it together with SkyVATS |

### Combat

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Precision](https://www.nexusmods.com/skyrimspecialedition/mods/72347) | 2.0.6 | 🟢 Tested | Recommended |
| [True Directional Movement](https://www.nexusmods.com/skyrimspecialedition/mods/51614) | 2.3.1 | 🔵 Built in | Asked to let go while VATS is open |
| [Blade and Blunt](https://www.nexusmods.com/skyrimspecialedition/mods/34549) | 4.0.6 | ⚪ Should work | Strikes may cost extra stamina |
| [Wildcat](https://www.nexusmods.com/skyrimspecialedition/mods/1368) | 7.1.0 | ⚪ Should work | Strikes may cost extra stamina |
| [TK Dodge AE](https://www.nexusmods.com/skyrimspecialedition/mods/15309) | 3.2 | ⚪ Should work | Dodge before or after VATS |
| [Attack - MCO\|DXP](https://www.nexusmods.com/skyrimspecialedition/mods/175044) | 1.6.0.6 | ⚪ Should work | Check that its own mods fit 1.7.104 |
| [Chocolate Poise - Reforged](https://www.nexusmods.com/skyrimspecialedition/mods/181084) | 5.31 | ⚪ Should work | A stagger can break off a strike |
| [POISE](https://www.nexusmods.com/skyrimspecialedition/mods/72653) | 1.0.2 | 🔴 Not compatible | Made for old Skyrim versions |
| [SCAR](https://www.nexusmods.com/skyrimspecialedition/mods/72014) | 1.06b | 🔴 Not compatible | This file is older than Skyrim 1.7 |
| [Valhalla Combat](https://www.nexusmods.com/skyrimspecialedition/mods/64741) | 1.3.3 | 🔴 Not compatible | Plays its own executions, old file |

### Kill animations

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Next-Gen Decapitations](https://www.nexusmods.com/skyrimspecialedition/mods/135254) | 1.4.4 | 🟢 Tested | Recommended |
| [VioLens](https://www.nexusmods.com/skyrimspecialedition/mods/668) | 2.30 | 🔵 Built in | VATS picks its own kill animations |
| [Kaputt](https://www.nexusmods.com/skyrimspecialedition/mods/78063) | 1.3.1 | 🔴 Not compatible | Takes over the killing blow |

### Animation and camera

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Open Animation Replacer](https://www.nexusmods.com/skyrimspecialedition/mods/92109) | 3.2.1 | ⚪ Should work |  |
| [Animation Queue Fix](https://www.nexusmods.com/skyrimspecialedition/mods/82395) | 1.0.2 | ⚪ Should work |  |
| [Paired Animation Improvements](https://www.nexusmods.com/skyrimspecialedition/mods/99621) | 1.0.3 | ⚪ Should work |  |
| [Improved Camera SE](https://www.nexusmods.com/skyrimspecialedition/mods/93962) | 1.1.2 | 🔵 Built in | Needs 1.7.104 update, no strike cam |
| [SmoothCam](https://www.nexusmods.com/skyrimspecialedition/mods/41252) | 1.8.1 | 🔵 Built in | Hands over the camera during strikes |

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
| [Skyrim Souls RE](https://www.nexusmods.com/skyrimspecialedition/mods/27859) | 3.2.0 | 🔵 Built in | Opening a menu ends VATS |
| [TrueHUD](https://www.nexusmods.com/skyrimspecialedition/mods/62775) | 1.1.10 | ⚪ Should work | Its bars may show behind the boxes |

### Limb damage

| Mod | Version checked | Status | Good to know |
| --- | --- | --- | --- |
| [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) | 1.2.3 | 🟢 Tested | Needed for cutting |
| [Precision Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/111351) | 3.2.1 | 🔵 Built in | Our limb damage switches off |
| [Archery Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/63863) | 2.1.7 | 🔵 Built in | Our limb damage switches off |
| [Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/46932) | 1.0.0 | 🔴 Not compatible | Made for old Skyrim versions |

Mods that only add armor, weapons, followers, quests, textures or weather should be fine.

## Technical details

### How SkyVATS works

- **Type:** a native [SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/30379) plugin for Skyrim 1.7.104 that finds its places in the game through [Address Library](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- **Plugin file:** SkyVATS.esp is a light plugin with one quest for the settings menu, it changes none of the game's records, so it cannot conflict in the load order and needs no conflict patch
- **Animations:** none are added or replaced, strikes use whatever attack animations you have installed, kill animations are the game's own
- **Hits:** the game itself makes each hit, SkyVATS takes it at one place in the hit code and adds the limb, limb damage and criticals
- **Kill animations:** SkyVATS knows 141 of the game's paired animations and starts a fitting one when a melee strike will kill
- **Camera:** SkyVATS moves the third person camera only while strikes play, [SmoothCam](https://www.nexusmods.com/skyrimspecialedition/mods/41252) is asked to stand aside, other mods that move the same camera at that moment clash
- **Time:** it sets the game's global speed while VATS is open and gives it back after, if another mod changes the speed meanwhile SkyVATS lets go
- **Buttons:** while VATS is open the buttons go to VATS, so hotkeys of other mods wait until you leave
- **Checks at start:** the log lists the combat mods that were found, and settings that would double up or clash are switched off

### Why these work

| Mod | Reason |
| --- | --- |
| [Precision](https://www.nexusmods.com/skyrimspecialedition/mods/72347) | It finds melee hits with its own collision and passes them to the game's normal hit code, which is where SkyVATS takes over |
| [Next-Gen Decapitations](https://www.nexusmods.com/skyrimspecialedition/mods/135254) | It only changes how a severed head looks, SkyVATS decides when one comes off |
| [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) | SkyVATS calls its public interface to cut, without it cutting is off and everything else works |
| [True Directional Movement](https://www.nexusmods.com/skyrimspecialedition/mods/51614) | SkyVATS uses its public interface to switch off directional movement and target lock while VATS is open, and gives both back when you leave |
| [TrueHUD](https://www.nexusmods.com/skyrimspecialedition/mods/62775) | It draws its own health bars and touches no combat, so the worst case is a bar behind a VATS box |
| [VioLens](https://www.nexusmods.com/skyrimspecialedition/mods/668) | It is a plugin without code that overrides 41 of the 141 kill animations SkyVATS uses and changes the conditions of 39, if one of those refuses to start SkyVATS plays it without the conditions |
| [Wildcat](https://www.nexusmods.com/skyrimspecialedition/mods/1368) | It has no code of its own and changes none of the kill animations SkyVATS uses, but it charges stamina for attacks, and that can come on top of the VATS cost |
| [Blade and Blunt](https://www.nexusmods.com/skyrimspecialedition/mods/34549) | Its code is made for the 1.7 address files, it changes only the general conditions for kill animations, which SkyVATS does not use, and its stamina costs can come on top, it also needs [Actor Value Generator](https://www.nexusmods.com/skyrimspecialedition/mods/84743) |
| [TK Dodge AE](https://www.nexusmods.com/skyrimspecialedition/mods/15309) | Its code is made for the 1.7 address files, and a dodge and a VATS strike never run at the same time |
| [Attack - MCO\|DXP](https://www.nexusmods.com/skyrimspecialedition/mods/175044) | Its attacks send the same start, hit and stop events that SkyVATS waits for, it needs [Nemesis](https://www.nexusmods.com/skyrimspecialedition/mods/60033) and [Animation Motion Revolution](https://www.nexusmods.com/skyrimspecialedition/mods/50258), whose original file is older than 1.7.104, an unofficial 1.7.104 update exists |
| [SmoothCam](https://www.nexusmods.com/skyrimspecialedition/mods/41252) | SkyVATS uses its public interface to borrow the camera while strikes play and gives it back after |
| [Improved Camera SE](https://www.nexusmods.com/skyrimspecialedition/mods/93962) | It turns every switch to third person into its own first person view, so SkyVATS leaves its strike camera off when it finds this mod, use the unofficial 1.7.104 update because the original file is from 2024 |
| [Precision Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/111351) | It multiplies melee damage by body part, so SkyVATS switches off its own limb damage when it finds this mod, its effects follow the place the blade touched and not always the limb you picked |
| [Archery Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/63863) | It does the same for arrows, and SkyVATS switches off its own limb damage here too, for melee as well |
| [Skyrim Souls RE](https://www.nexusmods.com/skyrimspecialedition/mods/27859) | It keeps the game running in menus, VATS cannot open on top of a menu and ends when one opens |
| [Chocolate Poise - Reforged](https://www.nexusmods.com/skyrimspecialedition/mods/181084) | It builds up staggers from hits and leaves the kill animations alone, but being staggered can break off your own strike |
| [Open Animation Replacer](https://www.nexusmods.com/skyrimspecialedition/mods/92109) | It swaps animation files, the events stay the same |
| [Paired Animation Improvements](https://www.nexusmods.com/skyrimspecialedition/mods/99621) | It repairs events inside paired animations and does not start or stop any |
| [Animation Queue Fix](https://www.nexusmods.com/skyrimspecialedition/mods/82395) | It only changes how animation files are loaded |
| [Ordinator](https://www.nexusmods.com/skyrimspecialedition/mods/1137) | It has no code of its own, perks count because the game calculates the damage, and none of the kill animations are touched |
| [Adamant](https://www.nexusmods.com/skyrimspecialedition/mods/30191) | It has no code of its own and only changes perks and skill damage, it needs [powerofthree's Tweaks](https://www.nexusmods.com/skyrimspecialedition/mods/51073), [Spell Perk Item Distributor](https://www.nexusmods.com/skyrimspecialedition/mods/36869) and [Keyword Item Distributor](https://www.nexusmods.com/skyrimspecialedition/mods/55728), which have files for 1.7, and [Scrambled Bugs](https://www.nexusmods.com/skyrimspecialedition/mods/43532), whose checked file is from March 2023 and may not load on 1.7.104 |
| [Mysticism](https://www.nexusmods.com/skyrimspecialedition/mods/27839) and [Apocalypse](https://www.nexusmods.com/skyrimspecialedition/mods/1090) | Spells are recognized by how they are cast and not by name, so every spell that flies or sprays at an enemy works |
| [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604), [moreHUD SE](https://www.nexusmods.com/skyrimspecialedition/mods/12688) and [QuickLoot IE](https://www.nexusmods.com/skyrimspecialedition/mods/120075) | They are screen mods, and VATS draws its own boxes |

### Why these do not work

| Mod | Reason |
| --- | --- |
| [Valhalla Combat](https://www.nexusmods.com/skyrimspecialedition/mods/64741) | The checked file 1.3.3 was built in December 2022, long before Skyrim 1.7, and it starts its own executions and stamina rules on the same hits, unofficial 1.7.104 updates exist but were not tested with SkyVATS |
| [Kaputt](https://www.nexusmods.com/skyrimspecialedition/mods/78063) | The checked file 1.3.1 was built before the 1.7 address files, and it takes over the killing blow and switches off the game's own kill animations, which SkyVATS needs |
| [POISE](https://www.nexusmods.com/skyrimspecialedition/mods/72653) | The checked file 1.0.2 was built in August 2022 and does not carry the version information newer Skyrim versions ask for, its separate NG version was not checked |
| [SCAR](https://www.nexusmods.com/skyrimspecialedition/mods/72014) | The checked file 1.06b was built in October 2022, before the 1.7 address files, newer unofficial builds were not checked |
| [Locational Damage](https://www.nexusmods.com/skyrimspecialedition/mods/46932) | The checked file 1.0.0 was built in March 2021 and does not carry the version information newer Skyrim versions ask for |

### Not in the list?

Most mods are fine. These kinds are likely to clash:

- Another mod that slows time on its own during combat, both would set the same game speed
- Another mod that changes damage by body part, use one or the other
- Another mod that plays its own executions or finishers on the killing blow
- Any other camera mod that takes over the third person camera during attacks

## Settings

Pause menu > Mod Configuration > SkyVATS

| Page | What you can change |
| --- | --- |
| Fighting | time, hit chance, stamina cost, criticals, damage, armor, limb health, who can be picked |
| Screen | color, text size, camera, expected damage, sound (off by default) |
| Limbs and Kills | dismemberment, whether unhurt limbs stay on, finisher moment, kill animations and how often they play |
| Controls | every key and gamepad button |

## Known limits

- The installer is in English, the mod itself speaks every language of the game
- Only people can lose limbs, creatures can be targeted and crippled but not cut
- With the shoulder and hip setting the whole limb disappears, but the piece that falls is the forearm or calf
- Shouts, runes, summons, healing yourself, power attacks, bashes and horseback are outside VATS
- Bosses take heavy damage from a critical on a crippled limb instead of dying at once
- Spriggans and enemies on their knees die from an ordinary strike, the game refuses kill animations on them
- Skyrim VR is not supported
- Other Skyrim versions than 1.7.104 have not been tested

## Help

| Problem | Try this |
| --- | --- |
| VATS does not open | Draw your weapon first and look at an enemy, and check that you started through [SKSE](https://www.nexusmods.com/skyrimspecialedition/mods/30379) |
| No settings menu | Install [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604) and [MCM Helper](https://www.nexusmods.com/skyrimspecialedition/mods/53000), then wait a moment after loading a save |
| No limbs come off | Install [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) and its [Humanoid Asset Pack](https://www.nexusmods.com/skyrimspecialedition/mods/126327), and leave Dismemberment on |
| People who are not enemies | Turn off Enemies Only to pick anyone except followers and children |
| Strikes cost too much stamina | Another combat mod may charge for the same swing, so lower Stamina Cost |
| Too much slow motion | Raise the speeds under Time Control in the menu, or press Tab to stop the strikes |
| Something else | Send the log file with your report, it lists the combat mods SkyVATS found |

The log file is `Documents\My Games\Skyrim Special Edition\SKSE\SkyVATS.log`.

## Building it yourself

You need Visual Studio 2022 with C++ and [xmake](https://xmake.io/).

```
git clone https://github.com/alandtse/CommonLibSSE-NG extern/CommonLibSSE-NG
git -C extern/CommonLibSSE-NG checkout cb625a9064b9354a417568b11f32667c282ed0bd
git -C extern/CommonLibSSE-NG submodule update --init --recursive
xmake build SkyVATS
python tools/package.py
```

The zips appear in `build/release`. This page and the Nexus page are written by `python tools/make_pages.py`.

## How it was made

- **Made from scratch:** the mod was written in two days, 26 and 27 December 2026, by Claude, an AI from Anthropic, directed and tested by RetchERezzed
- **No game code or files:** the mod contains no code, models, animations or sounds from Fallout 4 or Skyrim, the kill animations it plays are the ones already in your game
- **Not a port:** V.A.T.S. in Fallout 4 was the model for the controls and for some balance numbers, the code behind it is new and written for Skyrim
- **December 26:** design, first build, the targeting screen, spells, creature limbs and the first kill animations
- **December 27:** all other kill animations, compatibility with other mods, the installer, nine languages, version 1.0 and the trailer
- **December 28:** version 1.1 with the license files and the public source code
- **In numbers:** about 10,000 lines of C++, more than 80 saved steps in the project history, 141 of the game's kill animations, nine languages
- **Tested in the game:** 49 automatic fights and checks in Skyrim itself, each passed at least once during development, the log and screenshots were read after every run
- **Real footage:** every screenshot and the trailer were recorded in the game with the mod running
- **Built with:** the open source library CommonLibSSE-NG and the public plugin interfaces of [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203), [True Directional Movement](https://www.nexusmods.com/skyrimspecialedition/mods/51614) and [SmoothCam](https://www.nexusmods.com/skyrimspecialedition/mods/41252), see the credits

The full record is in [ORIGIN.md](ORIGIN.md).

## Credits and license

- [Seb263](https://www.nexusmods.com/skyrimspecialedition/mods/126203) for [Dismembering Framework](https://www.nexusmods.com/skyrimspecialedition/mods/126203) and its interface
- [alandtse and contributors](https://github.com/alandtse/CommonLibSSE-NG) for CommonLibSSE-NG
- [Ershin](https://www.nexusmods.com/skyrimspecialedition/mods/51614) for [True Directional Movement](https://www.nexusmods.com/skyrimspecialedition/mods/51614) and its interface
- [mwilsnd](https://www.nexusmods.com/skyrimspecialedition/mods/41252) for [SmoothCam](https://www.nexusmods.com/skyrimspecialedition/mods/41252) and its interface
- [The SKSE team](https://skse.silverlock.org/) for [SKSE64](https://www.nexusmods.com/skyrimspecialedition/mods/30379)

Copyright (C) 2026 RetchERezzed. SkyVATS is free software under the [GNU General Public License v3.0](LICENSE) with the modding exception in `EXCEPTIONS`. `src/TrueDirectionalMovementAPI.h` and `src/SmoothCamAPI.h` come from the authors of those mods. Notices of the libraries in the plugin are in `THIRD_PARTY.txt`.

SkyVATS is a fan project and is not connected to Bethesda Softworks.
