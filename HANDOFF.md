# Handoff: SkyVATS

Written 26 December 2026, when work moved from a cloud session to the owner's PC.

## The goal

A Skyrim mod that works like VATS in Fallout 4. Press a key, time slows or stops, see a hit chance
on each limb, pick the limb to slice off, and watch it happen. It must work with a dismemberment
mod. No released Skyrim mod that does this was found. `docs/DESIGN.md` has the full 1.0 design.

## What the owner has decided

- Skyrim 1.7.104 on Steam. The repository stays private until v1.0 works and the owner says to publish.
- Slow (10%) is the default. Strikes cost stamina. Sever strikes do not kill bosses.
- Limbs come off at the shoulder and hip, like Fallout: New Vegas.
- Both ways in: the VATS key, and a finisher moment on a killing melee blow. A shout or power comes later.
- Keyboard and gamepad side by side. The name is SkyVATS (owner, 2026-12-26). Everything installed has that name too: SkyVATS.dll, SkyVATS.esp, SkyVATS.log. Only this project folder and the GitHub repo keep the old one.

## Where things stand

Build 0.9 is the whole 1.0 design in one candidate, made on 26 December 2026 because the owner asked to test
it all at once. It compiles and the logic tests pass. **Nothing in it has been seen working in the game.**
The GitHub build has never run.

## Update, 26 December 2026 (owner's PC)

- **PC check done.** Skyrim 1.7.104 on Steam, SKSE 2.3.1, Address Library v13, Mod Organizer 2.5.2: all right.
  Dismembering Framework and its Humanoid Asset Pack were missing, so step 2 (limb names) is still open.
- **Build with the library from source.** `COMMONLIB_PREBUILT=1` fails to link: that library needs a newer
  Microsoft compiler than 14.44. Use `xmake f -y -p windows -a x64 -m releasedbg --vs=2022`, without the variable.
- **How VATS starts is decided:** the mixture in `docs/ENTRY_OPTIONS.md`. Every build gets its settings in the MCM.
- **Settings** moved from `SKSE/Plugins/SkyVATS.ini` to `MCM/Config/SkyVATS/settings.ini` (defaults) and
  `MCM/Settings/SkyVATS.ini` (the player's changes, written by MCM Helper). They are read again when the
  pause menu closes.
- **`dist/SkyVATS.esp`** is made by `tools/make_plugin.py`. It attaches MCM Helper's own `MCM_ConfigBase`
  script straight to the quest, so no Papyrus compiler is needed. If the menu does not appear in the game,
  suspect this first and use a small script that extends `MCM_ConfigBase` instead.
- **Beheading:** the framework has its own settings that refuse beheadings of unique characters or people in
  full helmets. Check them before counting a head cut as a failure.

## Next steps

1. The owner runs the test in `README.md`. Skyrim must be started from Mod Organizer by the owner: started
   from a Claude shell it fails with "Cannot start skse64_loader.exe".
2. Read `Documents/My Games/Skyrim Special Edition/SKSE/SkyVATS.log`, plus `skse64.log` and
   `DismemberingFramework.log`, fix, and repeat until the cut test scores 20 of 20 and every step works.
3. Make our own shoulder and hip limb pieces ("Where the cut goes" in the design).
4. The number is 1.0.0 since the candidate of 26 December 2026; it is a release only when the owner says so.

To build: `xmake f -y -p windows -a x64 -m releasedbg --vs=2022`, then `xmake build -y SkyVATS`.

## How the code fits together

| File | Job |
| --- | --- |
| `src/Core.h` | All rules: odds, queue, damage, crippling, limb choice, settings. No game code, tested alone |
| `src/Session.cpp` | The state machine: choosing, playing back strikes, finisher moment, hits and arrows |
| `src/Input.cpp` | Keyboard, mouse and gamepad; keeps input from the game while VATS is open; presses attack |
| `src/Screen.cpp` | Draws the targeting screen inside the HUD |
| `src/Slicing.cpp` | Cuts through Dismembering Framework and keeps it and killmoves quiet meanwhile |
| `src/LimbStore.cpp` | Limb health, crippling effects and the critical meter, kept in the save |
| `src/Game.cpp` | Questions about the world: weapon, line of sight, screen position, difficulty |
| `src/SelfTest.cpp` | The 20 bandit cut test on F10 |
| `src/TimeControl.cpp` | Game speed, shared politely with other slow motion mods |

## Facts that took work to find

- **Forced cuts skip every safety check** in Dismembering Framework, including the one for essential
  characters. `IsCuttable()` in `src/Game.cpp` has to do that job.
- **The framework's C++ call does not kill the target.** Its script version does. We kill first, wait
  two frames, then cut.
- **Sound needs the parameters struct,** which holds a `std::string`, so both plugins must agree on its
  layout. Ours copies the framework's `DismembermentParams` member for member.
- **The interface must be version 1.0.2,** and its functions must stay in the same order as the
  framework's `src/API.h`. A mismatch would crash the game.
- **On normal hits, the framework cuts the limb nearest to the recorded hit position** and, by default,
  waits a frame to confirm the death. We move that position to the chosen limb and switch
  the framework's own cutting off for a moment. Our hook must run before the framework's, which is untested.
- **Skyrim's body part list has no arms or legs,** only torso, head and a few others. That is why limbs
  come from skeleton bones.
- **Speeds below 10% reportedly cause problems, except exactly 0.** This came from a search summary of
  the UESP console page. The page itself was not opened.
- **Killmoves reportedly reset the game speed to normal.** The code notices and lets go.
- **FleshCore, the other gore mod, only runs on 1.6.1170,** so it cannot be used here.

## Not yet known

- Whether everything in 0.9 works at all. Riskiest: the screen's font, melee step-in, arrows meeting the limb.
- Whether limbs and bodies behave when an enemy is killed while time is stopped.
- How good a shoulder or hip cut looks. The asset pack (checked 2026-12-26) only cuts at the forearm,
  calf and neck, so 0.9 cuts there and then shrinks the upper arm or thigh as well. See "Where the cut goes" in `docs/DESIGN.md`.
- Whether V, F10 or holding D-pad down clash with the owner's other mods.
- Nexus was only seen through search results, and Reddit was not reachable. Search both for "VATS",
  "limb targeting" and "bullet time" before release.

## Useful code to learn from

- [Dismembering Framework](https://github.com/Seb263/SkyrimSE_DismemberingFramework): slicing
- [RealtimeVatsNV](https://github.com/frakkin64/RealtimeVatsNV): limb targeting and hit chances in New Vegas
- [Lethal Slow Motion](https://github.com/HaidarYusuf-001/Lethal-Slow-Motion-SKSE): sharing slow motion with other mods
- [Line-o-Fire](https://github.com/JoshStLee/ArrowTrajectorySKSE): predicting where an arrow goes
- [Precision](https://github.com/ersh1/Precision) and [True Directional Movement](https://github.com/ersh1/TrueDirectionalMovement): interfaces for melee hits and target lock

This project is GPL-3.0, so GPL-3.0 code can be reused with credit.

## First game test, 2026-12-26

- The first 0.9 file did not load (error 45A): a HUD value was made with `new` at start-up, which needs the game's memory. Fixed.
- F10 cut test in game: 20 right out of 20 by the log. The owner has not yet said how the cuts look.
- VATS screen in first person: the view swung about and settled far above the enemy, and the labels overlapped.
  Likely cause: aiming from the player's head bone, which moves with the view. Now it aims from the camera, rests once on
  target, does its work on the main thread, keeps the labels apart and hides the normal HUD. Installed, NOT yet seen in game.
  Check the log line "aim after one second": it should be near 0.50, 0.50.

Second game test (13:11): aim fix confirmed by the log (0.4 degrees off, enemy at 0.50, 0.50) and the owner said "it worked".
One Head strike queued at 46%, rolled a hit, but the player was staggered (or in a kill move) while drawing and the old code
cancelled everything before an arrow left. Now installed, NOT yet seen in game: hits on the player during strikes do not
stagger, a stagger retries the strike, bow draw at half speed, numbered strike list with results, "x of y strikes hit" at
the end, each queued strike logged. 

Polish round the same afternoon (installed, NOT yet seen in game): strikes play in third person and return to first (setting
bOutsideView), own health bar on the VATS screen, numbered list sized to its lines, limb name kept beside CRIPPLED/SEVER,
marker on each limb, "2 of 3" enemy count, last strike stays on screen a little longer, screen cleared when a menu opens,
limb picking uses the labels as shown. Layout checked outside the game by running the real Screen.cpp against a stand-in HUD.

Then, after comparing with Fallout 4: critical can be called during playback, weapon damage to the player x0.10 during VATS (setting fDamageTaken). Installed, not yet seen in game.

Before the owner's sword/axe test: stamina cost by skill, queue of ten, VATS skills, shorter pauses, cinematic camera. NOT yet seen
in game. Log lines to read: "camera check" (must say on), "camera for strike", "queued strike", "strike over".

War axe test, 14:19: three strikes queued and in range, but no swing: the game ignored our pretended button press (it had never
been proven to work). The camera code never ran either. Now installed, NOT yet seen in game: attacks use the game's own action
(ActionRightAttack 13005, release 13454, interrupt 13456) with the animation event as fallback; the camera answers from
ThirdPersonState (rotation and translation) with a cut to a close-up on a hit; every HUD part is hidden, not only the main one;
speeds per person as in Fallout 4 (src/Pace.cpp, table in docs/DESIGN.md). Log lines to read: "attack command", "camera check",
"camera for strike", "in x real seconds you moved".

Same build: limb health 20/25/35%, damage 2.0 head and 1.0 elsewhere, chance gaps between limbs and critical fill (5 + 1.5 per
ten skill) taken from Fallout4.esm; heavy hits get a longer close-up. Still different from Fallout 4: overall hit chance grows
with skill by our own formula (the game's formula is not in its data), the torso cannot be crippled, choosing keeps arrows and
the world at 10% while people move at 4%.

Controls now follow Fallout 4's VATSMenu.swf: left stick limbs, right stick enemies, X critical, W/S limbs, Tab leaves, V adds a
strike once open. Before this the sticks were the wrong way round. NOT yet seen in game, on keyboard or gamepad.

War axe test 14:40 (build of 14:31): THREE SWINGS PLAYED, two hit, cinematic camera ran (angles 3, 0, 1), HUD parts hidden. Two flaws in
the log: the target was not slowed (its animation does not go through UpdateAnimation; now ModifyAnimationUpdateData, vfunc 0x79,
as Precision does) and the camera was 79 units off just after the first cut (now measured 0.3 s after every cut).
New: normal hits outside VATS wear down the limb they land on (setting bNormalHits, `WearLimb`), the owner's request; body damage
is left alone. The limb is the one nearest the hit position, log line "normal hit". NOT yet seen in game.

Owner after the 14:40 test: play strikes slower, at 50% (was Fallout 4's 70%). Swings and bow draw now run at 0.50.
Then: "slow down VATS itself, the time, so it's not fast" and "pick the best settings for me". The player's own extra speed from Fallout 4 is out: you swing at 50% too. Other defaults reviewed and kept. Turn bTestTools off before release.

### Test 2026-12-26 14:51 (build of 14:45), owner: "worked great"
- Three of four strikes hit, last one killed the bandit and cut the left arm; cut check RIGHT.
- Owner wants the WHOLE arm / leg to come off as the flying piece, not only hand + forearm. Cause: the asset
  pack only has cut points and models for forearm, calf and tail ("NPC L UpperArm [LUar]": no cut there).
  Our code already hides the limb from the top. Plan: own models from upper arm / thigh down, own stump caps,
  own Dismembering Framework data file. Not started.
- To check: camera 73-101 units from its planned place 0.3 s after the cut (direction exact); the pace report
  counts everything since the previous strike, not only the swing, so it does not show the swing speeds yet:
  reset it when a strike starts.
- DECIDED by the owner after this test: no whole-limb models. Keep the shoulder / hip setting on as it is; it does not matter that
  the flying piece is only the forearm or shin. Do not bring it up again.
- Still not seen in game: sword, bow, criticals, finisher, F10 cut test (20 of 20), stop-time option. Everything is uncommitted.

### 1.0.0 candidate, 2026-12-26 15:08 (installed, not played yet)
- Owner: "do all your part, but don't release yet until I test", then "don't do a github for this one": NO GitHub, no push.
- Camera: the game leaves its camera 73-112 units off our pose, cause unknown. `Cinema::Settle` now runs after
  PlayerCamera's own update (vfunc 0x02) and moves it onto the pose. Look for "camera check: moved by ..., now 0.0
  units" in the log; "the correction did not run" means the hook is never called.
- Pace report counts from the start of each strike.
- /d1trimfile and /PDBALTPATH keep this PC's folders out of the dll. The .pdb still has them: test zip only.
- `python tools/package.py` checks and makes both zips: `-test` (F10 on, with .pdb) and the release one (F10 off).
- When publishing without GitHub, GPL-3.0 still needs the source offered with the file.
- Melee hit chance +20 points (owner: "whatever is best and balanced for Skyrim"). At skill 20: head 68, arms 83, legs 88, torso 95. Bows unchanged. Perks, creature cuts and sounds stay as they are for 1.0.
- Balance pass for the whole vanilla game (enemy health, stamina and weapons read from Skyrim.esm, fights simulated at levels 1/10/20/30/50): queue 5 instead of 10, head damage 1.5 instead of 2, 2 stored criticals at most instead of 4. A full round finishes an ordinary bandit; a Draugr Deathlord loses about half to three quarters.
- Screen polish (owner: "professional UI polish"): header and footer shaded, labels never under the header, lines stop at label edges, CRIPPLED / SEVER tags, corner brackets, five strike squares, 0.15 s fade in. Checked only in the preview tool, not in game.
- Screen colour is a setting (iColor: 0 silver default, 1 Fallout 4 green, 2 amber, 3 ice blue, 4 own from fColorRed/Green/Blue). Limb symbols (helmet, cuirass, gauntlet, boot) are vector shapes in Screen.cpp.
- The game's own Health, Magica and Stamina clips stay on while VATS is open; everything else in HUDMovieBaseInstance is hidden piece by piece. Not seen in game: check the log's "hiding" lines and that every HUD part comes back afterwards. The game fades its bars out when they are full.
- Enemy armor rating and the share of weapon damage it stops are shown beside the enemy's health bar while targeting. Strikes use the game's totalDamage; whether armor is already taken off it is NOT yet proven. Every landed strike logs an "armor of ..." line (rating, expected %, physical, stopped, total): check it on an armored enemy.
- Creatures have limbs of their own: src/Bodies.h lists the bones by name, taken from the game's skeleton files (tools/check_bodies.py compares them). Four legs, wings or claws take the place of arms. Only humans can be cut. Not seen in game: every creature. The log says "body type N, M limbs" the first time one is looked at (0 person, 1 beast, 2 winged, 3 insect, 4 other).
- Between strikes, once the result has been seen, the recovery runs at normal speed (was 50%). The swing itself is unchanged. Measured before: about 3 s a strike, 9.2 s for three.
- VATS no longer opens while the player is staggered.
- F10 now runs the automatic test (src/AutoTest.cpp): 41 tests, about 10 minutes, only in the test room (main menu, console, `coc qasmoke`). It writes TEST PASS / TEST FAIL / TEST DONE lines to SkyVATS.log and saves screenshots as ScreenShotN.png in the game folder. The old 20 cuts are its last test.
- 2026-12-26 first automatic run: test 1 passed, then the game crashed because the test deleted an enemy the game was still moving (only the test did that). Enemies are now frozen, disabled a second later, never deleted. After a crash, F10 goes on with the next test (SkyVATS-test-at.txt); all results are kept in SkyVATS-tests.txt, both in the SKSE log folder.
- The camera correction (Cinema::Settle) never ran before: PlayerCamera::Update (50784) calls TESCamera::Update directly at +0x1A6, so it is hooked there now, not in the vtable.
- After strikes the player's up/down look is put back (it was left on the floor). Limb symbols follow the side of the screen, not the enemy's own left and right. Hints only show buttons that do something.
- Second automatic run: all 8 weapons and both miss tests passed, camera check 0.0 units off every time. Crash in test 11 was a real bug: CommonLib's Actor::DropObject passes the return slot and the actor in the wrong order (RelocateVirtual with a returned struct). Game::DropWeapon calls it correctly. Never use RelocateVirtual functions that return a struct.
- Opening sound removed and all sounds off by default (owner). AlphaHook keeps the player solid while strikes are filmed. The weapon tests now run last.
- Limb names checked against every creature model (owner: front legs, back legs; a spider has no claws). Spiders and dwarven spiders: front/back legs on each side; chaurus and hunter: front/back leg; horker: flippers; mudcrab keeps its claws; mammoth and skeever bodies are aimed at the middle.
- Third automatic run failures, likely causes, NOT confirmed until the next run: head critical, wolf and skeever missed while the fight had wandered against the wall and forge (every test now returns to the same spot); skeever and sabre cat were cancelled, probably by real key presses (real input is ignored during tests, F10 stops). Finisher moment did not start: cause unknown, the log now says why. Weapon drop: the log now says whether a weapon landed and what the enemy holds after. Each run's log is kept as SkyVATS-run-<time>.log.
- Fourth automatic run (16:10, 42 tests, no crash): 18 passed, twenty cuts 20/20, weapon drop works. 22 of the 24 failures said "the view did not return to first person": Skyrim's idle camera starts after 120 s of game time without a key, and the test blocks keys (log: 119 s at the last good test, 124 s at the first bad one). The test now keeps that timer at zero.
- The test moved from QASmoke to an open daylight field: `coc testcwriverwood`, worldspace CWTestHold (0x1B44A), start at (7450, 4600); flat to the east, hill to the west, walkable up to x = 8192. Terrain read from Skyrim.esm.
- Changed but NOT yet seen in game: melee reach on big enemies counts from the aimed limb (dragon with a sword was "blocked"); camera keeps clear of big bodies; finisher no longer needs the game's melee flag and logs why it is refused; Title Case names (owner).
- Owner idea, not started: now and then let the last killing strike play one of Skyrim's own kill animations.

## After run 5 (2026-12-26, 38 of 42 passed, 20 of 20 cuts, no crash)

Changed since, installed, NOT yet run in the game:
- Big enemies (mammoth, dragon): distance is measured to the limb, the player walks to it, swings when the body blocks the way, and a second swing goes for the nearest part.
- An arrow that should hit and flies past is turned back to the body.
- Armor for each limb (setting bLimbArmor): Core::LimbArmor, Game::ArmorOf. Creatures have one value everywhere.
- Spells: Weapon::kSpell, right hand, fire-and-forget, aimed, missile or beam. Magicka is taken by the game itself. Damage is read from the health lost after TESHitEvent (LandSpell). No cutting with spells: the framework expects a weapon. Not supported: Flames and other streams, cones, runes, staffs, the left hand.
- The QuickLoot window is hidden during VATS and the finisher.
- F10 runs only tests marked `again` in AutoTest.cpp; with none marked it runs all.
Next: the owner's F10 run; then kill animations on some final blows.

## After run 6 (2026-12-26, 6 of 10 passed: mammoth, dragon with a sword, bow, crossbow, Firebolt, Ice Spike)

Fixed since, installed, NOT yet run in the game:
- Limb armor was the same everywhere on people: their base DamageResist already contains worn armor. Every limb box now shows its number.
- The game refuses ActionRightAttack for spells, so all casts came from CastNow (the fallback). Now Input::Attack holds the real attack button. "the hands did not cast" in the log means it still falls back.
- Lightning: led by desiredTarget; if it still does not register, its damage is given by us (logged as a warning).
- A missed spell no longer leaves its burning on the enemy. A blocked shot is fired once more.
- New setting bRealisticCuts (off): no cuts with daggers, arrows and bolts. Blunt weapons and spells never cut.
- No penalty for bows up close: Fallout 4 has none (accuracy rises towards 95% as you get closer); blades already have +20.

## Held spells (2026-12-26, installed, NOT yet run in the game)

Run 7 was stopped after 2 of 5 (a menu was opened). It showed Firebolt cast by the hands and different armor on each limb.
- Flames, Frostbite, Sparks and other held attack spells: one strike is a spray of Core::kSprayTime = 2 s (UpdateSpray), costing the magicka of those seconds. About the damage per magicka of Firebolt; three strikes for a beginner. The health lost over the whole spray counts as one hit on the limb.
- Every spell now has its own reach (SpellReach): Flames and Frostbite 11 m, Sparks 15 m.
- Wall spells are sprays inside the game and are treated so. Out on purpose: summons, runes, Ice Storm, illusion, healing (no limb to aim at).
- F10 = 10 tests.

All 115 learnable spells (game, DLC, installed Creation Club) were checked with tools/list_spells.py: 18 qualify. The rule: aimed, takes health, and flies as a missile, beam or flame. Spells of mods follow the same rule by themselves; everything else is cast normally. Vampire's Bane was missed at first because its effect is not marked hostile. Lightning Storm charges 3 s, so the wait depends on the charge time. F10 = 12 tests.

### Both hands, staffs, scrolls, fists, spells without damage (built 2026-12-26, NOT yet run in the game)

- `Game::InHand(actor, left)` says what a hand can do (`Held`). `leftHand` in Session is the hand choosing or striking; each `Core::Strike` keeps its own `left` and `pool`.
- Rule for magic (`Aimed`): delivery aimed or target actor, and an effect meant for an enemy (hostile, detrimental or Calm) that flies as a missile, beam, cone or flame. This replaces the older "takes health" rule above.
- Spells without damage and cones (Ice Storm) are `whole`: only the body can be chosen. Success is read from the effect being active on the enemy.
- Out on purpose (owner, 2026-12-26: runes are for the floor): runes, summons, the three walls and the Ash Guardian (by form id), healing, self, corpses, light. Banish, Expel and Command Daedra have no projectile and are out too.
- Staffs: short press, then wait for the projectile; paid from the item charge. Scrolls: one per strike, no second shot. Beast form is out.
- Switch hands: Q / Y (iKeyHand, iPadHand). F10 = 22 tests.

### Settled before the first run of the above (2026-12-26)

- IN: claws of a werewolf or Vampire Lord (`Weapon::kClaws`, by race or the game's beast form flag; skill = 30 + level). They cut like an axe. Spells that take hold at once (`Held::instant`: Banish, Expel, Command Daedra and those of mods): the hands cast and pay, and if the crosshair missed we apply it for free; they cannot miss.
- OUT, with reasons: shouts (no stamina or magicka cost, so always the best opener; most of them hit an area), horseback (turning to the enemy turns the horse), power attacks (our criticals are that), bashes (no damage), dual casting (queue both hands instead).
- F10 = 25 tests; the two beast tests come last because they change the player's race with setrace and back.

## After run 8 (2026-12-26, 21 of 25 passed)

- Bow shots did 35 % of their damage in every earlier run: the game does not count the time we hold the string and took each shot for the weakest one. `OnArrow` now sets the arrow's power to 1; `OnHit` raises a shot that is still far too weak. Check the "power" and "damage of" lines in the next log.
- The fallback damage of lightning counted Disintegrate's 200. `SpellDamage` now adds only effects whose conditions hold for this target.
- Staffs are held until charged; after a failed second try the spell is cast directly and the charge is taken by hand.
- The second shot at a limb that had nothing solid goes for the torso and still counts for the limb.
- `bOnlyEnemies` (on): people who are not hostile cannot be picked. Creatures and hunters' prey can, by looking straight at them; farm animals and dogs cannot. Our weapon hits spare a bystander who is not hostile; area spells still hurt them.
- Healing aimed at the undead opens VATS only against the undead, and only while the healing does not simply heal them. Without a mod that makes it harmful it says "No Effect". Spells whose rules spare the enemy are refused with a message.
- `bShowDamage` (on): each label shows the damage of one strike there, the bars mark what the queue would take, and the total stands left of the health bar. Weapon numbers start from the game's own and are corrected after the first real hit; nothing is saved between sessions.
- None of this has been seen in the game yet.
- Seen in the short run at 17:51: the arrow has power 0.35 and its damage is fixed at launch, so the damage is now restored there as well. A test that a menu interrupts is repeated once.
- Light and time of day change nothing on purpose: none of the 50 VATS settings in Fallout4.esm is about light or weather.

## Run 9 (2026-12-26 17:59, 14 of 14 passed) and after

- Bow damage is right now: 18.8 and 31.2, as expected. Enemies Only and hunting passed.
- Two passes proved less than they should: both claws tests ran with plain fists (`setrace` takes no form id; now `SwitchRace`, and the test checks for claws), and Heal Other was never cast ("Could not cast"; now led to its target like Banish Daedra).
- Lightning is drawn but rarely registers as a hit; the fallback gives the damage, now also the magicka or stamina drain.
- New: `fKillMoveChance` (25 %): the last strike of a round plays a kill animation (paired idle, `Game::PlayKill`) when it surely kills a standing person in melee, right hand, and no limb comes off. If the animation does not begin, the normal swing follows. Five tests, never run yet.

## Run 10 (2026-12-26 18:17, stopped by the owner at 5 of 9)

- No kill animation was even tried: the test enemy healed to 6 to 10 health, so the strike was not sure to kill. The animations themselves are still unproven.
- Owner's rule now: any melee strike that will kill may become a kill animation in place of the swing (`fKillMoveChance` 50 %), not only the last one, also with two weapons, and a strike at the head can behead. Every refusal is logged ("no kill animation: ...").
- New settings: `bKillMoves` (on), `fMaxStrikes` (5), `fDamageDone` (1.0, VATS strikes only). The menu now has pages Fighting, Screen, Limbs and Kills, Controls.

## Run 11 (2026-12-26 18:24, 2 of 9)

- Claws are right now: real werewolf and Vampire Lord, 20 and 10 damage.
- Every kill animation was refused with "it is down": people this badly hurt kneel (life state kBleedout). They now get the game's animations for that, and a second one is tried if the first does not begin.
- Greatsword and warhammer swings passed over kneeling enemies and the strike was cancelled. After two such swings from close by the damage is now given directly.
- The tests now cover seven weapons against a standing enemy and four cases against a kneeling one.
- Doubled on the owner's word: 11 weapon cases, each standing and kneeling (22). A test also fails if the enemy was not in the right pose. Beheading with dagger, war axe and battleaxe is not covered.
- Then every weapon (44 tests): beheading with all five blades, head kills with mace, warhammer and fists (the head must stay on; kneeling ones used to get a beheading animation, fixed), and ten ordinary kills that must show no animation (bow, crossbow, spells, staff, scroll, claws).

## All kill animations (2026-12-26, not run yet)

- `src/KillMoves.cpp` holds them all, chosen by weapon, enemy race, and whether it stands, kneels or has its back to the player: 19 kinds of creatures, werewolf, Vampire Lord, shield, behind, sneaking. The tables were made from the masters of the game by script. Bows, crossbows and magic have none in the game.
- Fixed before it was ever seen: VATS stopped itself ("a kill move started") as soon as an animation of ours would have begun.
- Sneak attacks: the forecast counts the game's own bonus for the first strike and the screen says "Sneak Attack: 3x Damage". A shot from hiding that should kill flies slower (0.6 of the arrow speed).
- 86 tests are marked. Claws: only against people, as in the game. Creatures from behind, and war axe or mace from behind, have none and get an ordinary strike.

## Run 13 (2026-12-26 20:15) and the boxes

- The first kill animation seen in the game: sword on a standing bandit (ScreenShot375). The owner closed the game himself after it, no crash.
- Owner: "-30" read as negative armor. Boxes now show a shield with only the number (0 is bare; no word, owner) and no damage number; the dark part of the bars is the damage to come, for the chosen strikes and one more at the limb aimed at. The top says "Your Strikes: N Damage" and "Blocks N%".
- Owner: "make sure info is enough and not too much". The top now has only the name, the health bar and one status line; the damage total, "If All Hit" and "Blocks N%" are gone.

## Run 15 (2026-12-27 morning, 45 of 86) and the fixes after it

- Kill moments: `kMoments` in KillMoves.cpp holds when each animation's blow kills, read from the behaviors in Skyrim - Animations.bsa (2_KillActor). In the game they came about 1.5 times later, because the enemy ran at 0.7 of our speed; since the timing pass (pkg45) both run alike during these (`Moment::kPair`).
- Cut timing: a beheading animation says `Decapitate` when the blade is at the neck (`kNecks`), 0.1 to 0.9 s before it kills. `UpdateNeck` cuts then; the game mostly does it itself. No beheading is faked in other animations any more; if none starts, an ordinary strike takes the head. Every cut logs "came off N seconds after the blow", and the F10 test fails when more than 0.07 s of slowed time (or 0.6 real s) lie between. Run of 2026-12-27 12:09 (pkg45): 17 of 19; the dagger test expected a cut that daggers only make with a critical, and Next-Gen Decapitations needs about 0.12 real s, so since pkg46 the slow motion starts at the neck and holds the blade there. pkg46 was stopped after one fight: the player ran through the enemy. The test enemy is now placed after its body has loaded, at 260, and a strike stops walking while the last swing still ends (it ran on before, a real bug). pkg47 run 2026-12-27 12:22: 6 of 6, every head off within 0.033 s of slowed time, the backup cut was never needed. The player version (rel6, same DLL) is installed; 1.0.0 is ready for the owner to upload.
- 11 animations "ran" but the enemy never joined in: its kill move flag stayed set, so nothing could hurt it. That is how "Right Arm Cut Off" was shown for an arm that was still there. Now: the enemy is freed from its own animation first (Prepare), and when the moment has passed and it still stands, `Finish` clears the flag and kills it. A pass in the test can still be such a forced kill: look for "the blow has fallen" in the log.
- "Cut Off" and "Severed" are only shown once the limb is really gone (`UpdateCutting`).
- Very long ones (dragons, a gargoyle) had been cut short at 14 seconds; they now have their own time and run at normal speed.
- Fists had no animation because of a wrong check of the left hand. A refused beheading animation falls back to an ordinary one, and the head still comes off.
- Kneeling: the game refused all of them. Now asked again as if the enemy stood, for up to 0.8 s, then an ordinary strike. Unproven.
- Melee sneak attacks: walking up ends the sneaking, so the game did not count them; the bonus is now applied by us.
- A bow that would not draw after fists while sneaking is put away and drawn again. Unproven.
- Test faults, not mod faults: "Left hand only" and "An enemy that cannot die" (the flag was set only on the actor). Not run again.
- Owner: does not want long test runs. Only 14 tests are marked now. Bars: light grey for what stays, black for what goes.
- Owner (2026-12-27): the number by the shield is the armor piece's own value (gloves worth 7 show 7), no percent. `Core::ShownArmor` is only for the screen; the damage still uses `Core::LimbArmor`.
- A bare limb shows 0 when the enemy wears anything; an enemy without any armor shows no shield at all.
- Spells: one line beside the health bar when the enemy resists the spell in hand, is weak or immune to it (`Game::ResistanceTo`). The expected damage now also counts weaknesses, and magic resistance on top of fire, frost and shock.
- Four resistance tests (Kind::kResist): weak, resists, immune, and fire plus magic resistance together. Each compares the line on the screen and the expected with the real damage. 18 tests are marked now. Resistances come from the races in Skyrim.esm.

## Other mods and the public pages (2026-12-27)

- `src/Others.cpp`: at start it logs which known combat mods run. True Directional Movement (its API header is `src/TrueDirectionalMovementAPI.h`) is asked to switch off directional movement and target lock while VATS is not idle, and gets both back. A limb damage plugin (`accuracy.dll`, or "locational" in its name) turns off our limb multipliers and our limb damage outside VATS. None of this has run in the game yet.
- Owner: do not force compatibility. Patch only when confident, otherwise list the mod as not compatible. Not compatible: Valhalla Combat 1.3.3, Kaputt 1.3.1, SmoothCam. No FOMOD: one version, detected at run time.
- Not patched on purpose: Wildcat and Blade and Blunt can charge stamina for the same swing.
- `README.md`, `docs/release/NEXUS_DESCRIPTION.bbcode` and `NEXUS_COMPATIBILITY_TABLE.bbcode` are written by `tools/make_pages.py`; change facts there. The Nexus table is fixed-width text with hard spaces. Update the statuses after real tests; a GIF and about 8 screenshots of the final screen are still missing.

### No more "untested" rows (2026-12-27)

- VioLens: when a kill animation carries rules of another mod and refuses, `KillMoves::Play` asks once more without those rules (`Changed`). Not yet run in the game.
- Paired Animation Improvements: its source only repairs the events inside paired animations, no clash found. MCO: sends the same start, hit and stop events our strikes wait for; it needs Animation Motion Revolution, which needs its own 1.7.104 build.
- Improved Camera SE (public source up to 2025-08) refuses anything above 1.6, and Precision Locational Damage's public source is from 2024-05. Both listed as not compatible until a 1.7.104 version turns up; their Nexus files were not looked at.

## Run 17's fixes: kill animations (2026-12-27)

- The run at 10:32 passed 7 of 18; 11 kill animation tests failed. Cause, read from the game's code: during a paired kill the game holds the victim's death back (`MiddleHighProcessData::unk2F8`: 0 no, 1 held, more once a kill was tried). `KillImpl` then only counts up. An animation that broke off left an enemy alive at no health that nothing could kill. `LetDie` in KillMoves.cpp clears it, except when a script set it (`inDeferredKill`); `CanPlay` refuses anyone held before we begin.
- People in combat did not join after `IdleForceDefaultState` in `Prepare`; it is gone (a likely cause, unproven). If the two are not both `bIsSynced` within 0.8 s, the next animation is tried, then an ordinary strike.
- The game refuses all kneeling animations; the exact check was not found. They get an ordinary strike, and those tests only want the enemy dead.
- The dragon was refused as "behind" because it turns its neck; that check is skipped for dragons. Unproven.
- 14 tests are marked, "Standing, sword" and spriggan as controls. Installed as pkg38. None of this has been seen in the game yet.
- `tools/make_pages.py` now has a technical section (TECH, WHY, AVOID) and links every other mod by itself; it stops when a name in LINKS is left without a link.

## Run 18 (2026-12-27 10:51): 13 of 14

- Kill animations run, both fighters join, and the enemy dies: people with sword, fists, greatsword and battleaxe (beheading too), sabre cat, dragon, gargoyle, Vampire Lord, from behind, sneaking. In 9 of these 11 our `Finish` did the killing, when the player's part ended.
- Failed: spriggan, refused at once while it was attacking (it started fine in an earlier run). `UpdateKill` now stops the attack and asks again every 0.1 s for up to 0.7 s before the ordinary strike. Installed as pkg39, not yet seen in the game. Only three spriggan fights are marked.
- 000F4690 (battleaxe beheading) is always refused; the next animation plays and our own cut takes the head.

## Run 19 (2026-12-27 10:59): 0 of 3 spriggans, and the missing animations

- The retry did not help: refused 21 times, also standing still. The spriggan's animations are complete in the game's files, and the screenshots show its spell all the time. `Prepare` now calls `InterruptCast` on every target, and for creatures sends `IdleForceDefaultState` after 0.4 s of refusals. The log now says why ("refused; it casts ..."). A guess until it is seen; if it is still refused, leave the ordinary strike and stop.
- Audit of every paired animation in the five masters against ours (owner asked): 14 were missing and are in now. Twelve for a sword or dagger on people (pa_KillMove, B to D, F to M), draugr 000BDA9F, and 000E519C for the battleaxe beheading, because 000F4690 has an event the player's 1hm_behavior does not know. 145 now. What is left is scenes, vampire feeding, a dragon's own bite and one that belongs to one certain character.
- Conditions of a refused animation are now always left out for the last try, not only those of other mods.
- `KillMoves::Only` forces one animation, for tests. 15 tests marked. Installed as pkg40, not seen in the game yet.

## Run 20 (2026-12-27 11:39): 14 of 15

- All 14 new kill animations ran, both fighters joined and the enemy died, each forced by form ID. The battleaxe beheading starts with its conditions left out.
- Spriggan refused again: it does not cast (0), its attack state stays 1 whatever we send. Decided: no kill animations for spriggans, an ordinary strike at once. The wait after a refusal is 0.4 s now. 141 animations.
- One test is marked, "Ordinary kill, spriggan"; not needed before the owner plays. Installed as pkg41, this last build has not run in the game.
- Next: owner plays normally and judges the look, then page GIF and about 8 screenshots, then offer other mods one at a time.

## Seventeen more downloads checked (2026-12-27), pkg42

- New: `src/SmoothCamAPI.h` (V1 part of the public interface). `Others::TakeCamera` asks SmoothCam for the camera while strikes play with the cinematic camera, and returns it after. SmoothCam 1.8.1 has a 1.7.99+ file.
- Improved Camera hooks ForceThirdPerson and turns it into a fake first person view, no interface to stop it: `Others::KeepOwnView` sets camera to 0 when improvedcamerase.dll is loaded.
- "locational" in a plugin name already switched our limb damage off: covers Precision Locational Damage 3.2.1 and Archery Locational Damage 2.1.7.
- Menus that normally pause now end VATS even when Skyrim Souls keeps the game running (`NormallyPauses` in main.cpp).
- Too old files: POISE 1.0.2 (2022), SCAR 1.06b (2022), Locational Damage 1.0.0 (2021), Scrambled Bugs (2023). Not checked: POISE NG, unofficial SCAR 2.0 patch.
- None of this has run in the game. pkg42 passed core tests and the load test, installed. None of the 17 mods is installed.

## Release 1.0.0 packaged (2026-12-27)

- The owner said "release it". Packaged in `release/SkyVATS_v1.0.0` (not in git): player zip, source zip (GPL), page text, pictures, upload steps. The Nexus upload is the owner's. No GitHub.
- Player zip SHA-256 c173b306. No test tool in its menu or settings; the test zip still has it.
- The player build is installed. Passed core tests and the load test, NOT run in the game: spriggan strike, SmoothCam, Improved Camera and menu changes are new since the last F10 run.

## Pre-release test ready (2026-12-27), pkg43

- 11 tests marked: arm cut, finisher, sword kill, battleaxe beheading, draugr, spriggan, wolf, sabre cat, dragon, and two new menu tests (`Kind::kMenu`: inventory and pause menu open during VATS, VATS must end and work again).
- Test build installed in MO2, its DLL is the same file as in `release/SkyVATS_v1.0.0/SkyVATS-1.0.0.zip` (rebuilt, the older hash c173b306 is replaced). After a pass: install the player zip again.
- Not covered: SmoothCam, Improved Camera, Skyrim Souls and the limb damage mods (not installed), and how it feels.

## Two rule changes after the owner's film test (2026-12-27)

- Owner's decision: a killing blow only takes off an arm or leg that was already hurt (heads always), also in the finisher moment. Menu switch `bKeepUnhurt`, on.
- Owner's decision: maces and warhammers ignore 25% of the armor in VATS (`fBluntPierce`, slider, 0 = off). `BluntCorrection` measures what the game let through, so perks and mods that ignore armor work first and ours only on what is left.
- 11 tests marked for F10 (`Kind::kStays`, `kGoes`, `kPierce`, two with Skyrim's Bone Breaker perks). NOT yet run in game.
- After a pass: new `release/SkyVATS_v1.0.0/SkyVATS-1.0.0.zip` and source zip, update NEXUS_DESCRIPTION.bbcode (cut line, blunt line, settings lines), install the player zip. Then merge main into `showcase`, rebuild, film, cut the ~50 s trailer.
- First run: tests 1 to 5 passed, then the owner stopped. They mistook the forecast (bar empty before the strike) for a crippled limb. Now: red part of a bar = what the chosen strikes would take, black = gone; a crippled limb is a solid red box with "Crippled" in black (owner, replaces the blacked-out box). 12 tests marked, start again from 1. Nexus text needs the bar line too.
- Owner: "he never makes contact and the arm magically flies off". Cause: the game counts no sword hits on an enemy whose mind is off (`EnableAI(false)` in the test), and the fallback gave the damage after two swings that hit nothing. Now `Game::BladeDistance` follows the blade each frame; damage is only given by us while the blade is at the body (18 units from a bone, 30 kneeling, 45 big), otherwise the strike is refunded after three swings. All 12 marked tests use live, fighting enemies and fail when a blow counts with the blade over 45 units away. NOT yet run in game. `SelfTest` (20 cuts) still freezes its enemies.
- Audit of all kept logs (owner asked): "Critical takes an arm" passed twice without contact (13:39 and the first film run). Nine tests failed on 2026-12-27 and were never repeated: kill animations of giant, centurion, ash hopper; Vampire Lord and fists from behind; sneak crossbow kill; sneak greatsword damage; left hand only; an enemy that cannot die. Owner: "Full, add whatever test". Now 49 tests are marked, new rules first, all with live enemies (those from behind or sneaking wake when the strike begins). "Left hand only" expects an ordinary kill (`kDies`); the enemy that cannot die now has the flag on its base too. 1.0.0 must not be uploaded before this run is good.
- Full run 2026-12-27 13:57: 46 of 49. Contact 2 to 25 units on most blows, all but one counted by the game itself; armor numbers exact (mace 9.7 of 9.7, warhammer 18.2, 25% perk 9.4). The nine never-repeated failures passed except the sneak greatsword.
  Failed: kneeling beheading with a battleaxe (stood 160 away, the blade came within 52: now steps up to 95 for anyone kneeling); sneak greatsword (the bandit had noticed the player, 109: test puts it farther away and repeats); mace with the 75% perk (blocked four times: the test cripples its left arm).
  Passed but not good: Vampire Lord claws counted at 58 and 75 units (reach for claws now 0.55 instead of 0.8, and the test takes the worst strike of a round, not the last).
  8 tests are marked for the repeat. NOT yet run.
- Repeat of 8 tests (2026-12-27 14:07): 5 passed (mace with the 75% perk 10.8 of 10.8, fists, all three kneeling ones, blade 1 to 10 from the bone). Sneak greatsword: noticed (109) four times. Claws: counted at 50 to 74 units, mostly blocked with a shield; only one paw was measured.
  Now both paws are measured (claws 30 long), the claw tests cripple the left arm so that nothing is blocked, and the sneak test waits until the bandit no longer notices the player. 3 tests are marked. NOT yet run.

## Installer (2026-12-27)

- Owner: "make the FOMOD the best FOMOD ever for this". `tools/fomod.py` makes it, `tools/package.py` puts it in the release zip (Core, Settings, fomod); pictures in `installer/images`, real screenshots except the two color samples. The test zip has no installer.
- Full (our defaults) or Lite (no extra head damage, armor per limb, blunt rule, limb damage outside VATS, Finisher Moment). Lite is the advice when a known combat overhaul is active; Finisher Moment off when VioLens is. Then time, cutting, color. Two extra pages only show when needed mods are missing.
- Mod managers only see .esp/.esm (MO2: use_any_file is off by default). DLL-only limb damage mods are handled at game start by `Others`.
- 72 complete settings files, because MCM Helper takes its defaults from settings.ini too. `fomod.check` reads the finished installer and tries 360 ways through it; also valid against ModConfig5.0.xsd. NOT yet tried in Mod Organizer or Vortex.
- Still to do in the Nexus text: installation, Lite, the blunt rule, unhurt limbs, red bars.
- Repeat of 3 tests (2026-12-27 14:19), after the installer: greatsword from hiding passed (not noticed, -32; 20 became 40 damage), Vampire Lord claws passed (1 to 3 from the bone, one blow given by us). VATS refused three times first because the test put the bandit 420 away; now 320. Werewolf failed at 50 / 62 / 36, but its picture 0.35 s later shows the paw on the bandit: the game counts that blow before the paw arrives. Now the paw is followed for 0.3 s after the count and measured to the fingertip. The two claw tests are marked. NOT yet run.
- Both claw tests passed (2026-12-27 14:23, build de54380): werewolf at most 17 from the bone, Vampire Lord at most 11. The first werewolf round was repeated because a menu opened. So all 49 tests have passed at least once, spread over four runs; not all 49 on the final build.
- Release files rebuilt from the same DLL that passed, with the installer; Nexus text updated. NOT yet done: the installer in Mod Organizer, the new film and trailer. The owner was told not to upload before that.

## Review of everything a player sees (2026-12-27)

- Installer: Dismemberment comes before Combat Outside VATS, which is hidden in Lite and with Dismemberment off (the Finisher Moment needs it). The requirement pages name exactly what is missing or turned off. Lite no longer claims to change nothing (criticals and the damage taken in VATS stay).
- Game menu, readme, Nexus page and installer use the same names (Dismemberment, Full Stop, Interface Color, Head Damage Bonus). `tools/make_pages.py` writes the readme and both copies of the Nexus page: never edit those by hand.
- Installer pictures are placeholders from the test field. Owner: the new pictures come from the new trailer recording, for the installer and for Nexus.
- 14:27: SkyVATS was removed from Mod Organizer (recycle bin) and not installed again.

## 1.0.0 with the last film (2026-12-27, 16:00)

- F10 film run: 12 of 12 scenes passed, the camera saw every fight all the time, bow and dragon tests passed in the run before (20261227-150853). Limb labels are named by the enemy's own side as in Fallout4.esm; the owner agreed.
- Trailer: 51.3 s, `tools/trailer.py` on `showcase`, from film/20261227-154809.mkv. Arm, Firebolt, sabre cat, green battleaxe, each one take. Left out: dragon (white screen while choosing), sneak attack (too dark), greatsword (grass), bow on a mage (the first arrow was blocked), leg and left arm (much like the first). Older media are in film/older.
- `release/SkyVATS_v1.0.0`: zip rebuilt from main with the arrow fix, normal-speed bow draw, new option names and installer pictures from the film (amber and ice blue are real pictures now); 13 pictures in images-4K. The player version is in Mod Organizer. Uploads are the owner's; no GitHub.

## Nine languages, part of 1.0.0 (2026-12-27, evening)

- Owner: languages belong in the final 1.0.0. Every text goes through `T("English text")` (`src/Words.h`); `lang/<language>.json` holds the translations, `tools/words.py` checks them and writes `Interface/Translations/SkyVATS_<LANGUAGE>.txt` (UTF-16, the usual format, `$SkyVATS_` keys), read by the settings menu and by the DLL (`LoadWords`, `sLanguage:General`). The config.json in dist stays English; package.py puts the keys in.
- A new text needs an entry in all eight files, or package.py stops. Terms were checked against the official Skyrim and Fallout 4 strings in the game archives.
- Key hints follow the player's keyboard layout (`Input::KeyLabel`). Long words get a smaller size (`Fit`).
- NOT seen in game yet: any language, English after the change included. No native speaker has read the translations. The installer stays English.
- Old English-only 1.0.0 files: `release/older-english-only`. Trailer is public work of the owner: https://youtu.be/hW9bc52fRMw (music 20% quieter).
- Installer (owner, 16:31): first page "Required Mods" always shows, locked checkmarks for Dismembering Framework, its Humanoid Asset Pack, SkyUI, MCM Helper; Standard and Realistic dismemberment are locked without the first two. SKSE64 and Address Library cannot be seen by a mod manager. New page not yet seen in Mod Organizer.
