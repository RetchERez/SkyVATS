# SkyVATS: 1.0 master design

Design as of 26 December 2026.

Press a key and the fight slows to a crawl, or stops. You pick an enemy’s limb, see your chance to hit it, queue your strikes and watch them land. If the killing strike was aimed at the arm, the arm is what comes off.

## What 1.0 includes

| In 1.0 | Left for later |
| --- | --- |
| Slow or full-stop targeting | Spells, shouts and staffs |
| Six targets: head, torso, both arms, both legs | Custom limb lists for creatures |
| Bows, crossbows, one-handed and two-handed weapons | Unarmed strikes |
| Hit chances, strike queue, critical meter | New perk tree |
| Limb health and crippling on enemies | Crippling on the player |
| Slicing off the chosen limb on a kill | Enemies that fight on after losing a limb |
| Humanoid enemies | Skyrim VR |
| Finisher moment on a killing melee blow | |
| Shout or power as a second way in | |
| Settings menu (MCM) | |

Three rules settle any argument about a feature:

1. **The limb you pick is the limb that matters.** The mod never swaps in a random one.
2. **The odds are honest.** The percentage on screen is the number the game rolls.
3. **It works alone.** Without a dismemberment mod you lose the slicing and keep everything else.

## How a fight plays

1. **Enter.** Press the targeting key with a weapon drawn. Time slows and the camera turns to the enemy nearest your crosshair.
2. **Pick a limb.** Each limb you could hit shows its percentage.
3. **Queue strikes.** Each click adds one strike and reserves its stamina. Strikes can go to different limbs or enemies.
4. **Arm a critical (optional).** With a full meter, mark one queued strike as a critical.
5. **Execute.** The strikes play in order at quarter speed. You cannot move, but you can still be hit.
6. **Return.** Time goes back to normal when the queue ends, you cancel, or you are staggered while choosing. While the strikes play, blows still hurt but do not stagger you. They are shown in third person, then you get your own view back (can be turned off).

If a target dies early, its remaining strikes are dropped and their stamina is returned.

### Two ways in

Decided by the owner on 26 December 2026. Reasons and risks are in [ENTRY_OPTIONS.md](ENTRY_OPTIONS.md).

- **Full VATS** starts with the targeting key, or later with a shout or power that does the same thing.
- **Finisher moment** starts by itself when the player's melee hit would kill. Time slows, the player picks
  the limb, and it replaces the killmove. It costs no stamina and can be switched off.

### Controls

Every control can be changed. These are the buttons of Fallout 4’s own VATS screen (`VATSMenu.swf`, read 2026-12-26). Opening differs (Q and LB there, both taken in Skyrim), and removing a strike is ours.

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Enter | V | Hold D-pad down |
| Leave or stop | Tab or Esc | B |
| Choose limb | Move mouse, or W / S | Left stick |
| Switch enemy | A / D | Right stick |
| Queue a strike | Left click or V | Right trigger |
| Remove last strike | Right click | Left trigger |
| Arm a critical | Space | X |
| Execute | E | A |

## Targeting screen

The screen shows the enemy’s limbs with live odds, plus your queue, stamina and critical meter. Left and right are the enemy’s own, so their right arm appears on your left when they face you.

![Targeting screen mock-up](targeting-screen.png)

Example: Bandit, 30 m away, bow, Archery 50\
Head · 43%\
Torso · 65%\
Right arm · 50%\
Left arm · 50%\
Right leg · 54%\
Left leg · 54%\
Queue: 2 of 5 · Right arm, right arm\
Stamina: 50 of 100\
Critical: ready

Beside the enemy's health bar a shield shows its armor rating and the share of weapon damage that stops (Skyrim's own rule: 0.12% per point plus 3% per piece, 80% at most). Limbs you cannot see show 0% and cannot be queued. Every limb has its own damage bar; the torso's bar is the enemy's health. A crippled limb says CRIPPLED. The screen is silver by default, with Fallout 4 green, amber, ice blue or the player's own color as a setting, and plain head, torso, arm and leg symbols drawn by us, the same for every enemy. The game's own health, magicka and stamina bars stay on; only the critical meter is ours (owner, 2026-12-26). The sounds are our own (nothing copied from Fallout). A limb your next critical would sever says SEVER.

### Slow or stop

| Mode | Speed while you choose | Feel |
| --- | --- | --- |
| Slow (default) | 10% | Like Fallout 4: enemies creep forward, so waiting has a cost |
| Stop | 0% | Like Fallout 3 and New Vegas: take as long as you want |

Playback runs at half speed, slower than Fallout 4 (owner, 2026-12-26); how fast people move next to each other follows Fallout 4's own data file (VATS camera records in Fallout4.esm, read 2026-12-26). Each camera there has a speed for you, your target and the world; we read the first two as multiplied by the third, because the pairs nearly always give about 1.0 for you.

| Moment | You | Your target | Everyone else |
|---|---|---|---|
| Choosing (`fVATSTimeMultTargetSelect` 0.04) | 4% | 4% | 4% |
| Stepping in and swinging (Fallout 4: 98%, 49%, 70%) | 50% | 35% | 50% |
| Drawing and shooting (Fallout 4: 113%, 8%, 75%) | 50% | 5% | 50% |
| Arrow in flight (ours, Fallout 4 uses 10% to 50%) | 25% | 25% | 25% |
| Close-up of a kill, cut, cripple or critical (Fallout 4: 10% to 25%) | 15% | 15% | 15% |

The [UESP console page](https://en.uesp.net/wiki/Skyrim:Console) reportedly warns that speeds below 10% cause problems, except exactly 0, so 10% is the floor for Slow. We only saw that in a search summary, so the first test build must confirm both speeds.

### Hit chance

```latex
\text{Chance} = (\text{Limb base} + \text{Melee bonus} + 0.4 \times \text{Weapon skill}) \times \text{Range} \times \text{Visibility} \times \text{Movement}
```

The result is kept between 5% and 95%, unless the limb is fully hidden.

| Part of the formula | Value |
| --- | --- |
| Limb base | Torso 70, legs 60, arms 55, head 40 |
| Melee bonus | 20 for blades and blunt weapons, 0 for bows and crossbows |
| Weapon skill | Archery, One-Handed or Two-Handed, 0 to 100 |
| Range | 1.0 up to 10 m, falling evenly to 0.3 at 60 m; always 1.0 for melee |
| Visibility | Share of the limb not behind cover, 0 to 1 |
| Movement | 0.8 if the enemy is sprinting, otherwise 1.0 |

For the bandit above, range at 30 m is 0.72. The head is (40 + 20) × 0.72 = 43%.

## Stamina and criticals

Stamina replaces Fallout’s Action Points. It does not refill while you are targeting, and the queue holds five strikes at most (balanced against Skyrim.esm's enemy health, levels 1 to 50, 2026-12-26). Strikes cost 1.4 times the listed stamina at weapon skill 15, falling to 0.8 times at 100, so a new character gets two or three (owner, 2026-12-26).

| Weapon | Stamina per strike |
| --- | --- |
| Dagger | 15 |
| Sword | 20 |
| War axe | 22 |
| Mace | 24 |
| Bow | 25 |
| Crossbow | 30 |
| Greatsword, battleaxe, warhammer | 35 |

With 100 stamina you get four bow shots or two greatsword swings.

**Critical meter.** Each targeted hit fills 15%, so seven hits fill it. One critical can be stored. A critical always hits, deals double damage, and can sever a crippled limb.

## Crippling and slicing

You can take a limb in two ways: aim the killing blow at it once it is hurt, or cripple it first and then land a critical on it.

![Slicing rules](slicing-rules.png)

Strike hits limb\
Does it kill?\
Killing cut if cut rules pass\
Limb comes off\
Critical on a limb already crippled?\
Sever strike if cut rules pass\
Limb damage cripples at zero\
yes\
no\
yes\
no

A **sever strike** kills a normal enemy outright, even at high health. Bosses never die from it: they take 1.5 times the critical’s damage, and the limb only comes off if that kills them. It takes setup: a full meter, a crippled limb and a weapon that can cut. If the cut rules fail, the critical just deals its damage.

### Cut rules

All of these must pass:

- The weapon can cut (see Weapons below).
- The enemy is an adult humanoid and is not marked essential by the game.
- The limb is still attached.
- The installed dismemberment pack supports that limb on that race.
- Slicing is on in the settings.

The torso can be hit but never cut.

### Where the cut goes

Arms come off at the upper arm, just below the shoulder, and legs at the thigh, just below the hip. This
is the owner's choice (2026-12-26) and matches Fallout: New Vegas, whose own body data
(`DefaultBodyPartData` in `FalloutNV.esm`) cuts at `L/R UpperArm`, `L/R Thigh` and `Neck1`.

The Official Humanoid Asset Pack 1.0.1 only has pieces for the forearm, calf and neck, so with it alone
limbs come off at the elbow and knee. We need our own data for `NPC L/R UpperArm` and `NPC L/R Thigh`:

- **Hiding the limb** needs no new code. The framework shrinks whichever bone the data names, and
  everything below it.
- **The severed limb and the stump** are new work: a whole arm, a whole leg and a cap for each stump, for
  male and female. The piece also has to match what the enemy was wearing.
- **First idea to test:** use a copy of the enemy with everything except the limb hidden, so clothes and
  skin match by themselves. If that fails, build fixed pieces per armor type, as the pack does.
- **Fallback:** the elbow or knee cut, whenever there is no upper piece for that enemy.

The pack covers the playable races, their vampires, elders, Dremora and the Afflicted. It has nothing for
draugr or skeletons.

### Limb damage

Each strike lowers both the enemy’s health and the chosen limb’s health. The numbers are those of a human in Fallout 4’s data (`HumanBodyPartData`; torso there: 75%, which we leave out). The critical meter fills by 5% plus 1.5% per ten points of skill, Fallout 4’s settings with skill in place of Luck.

| Limb | Limb health (share of enemy’s maximum) | Damage to enemy’s health | When crippled |
| --- | --- | --- | --- |
| Head | 20% | 1.5× | One heavy stagger, then attacks 25% slower |
| Torso | None | 1.0× | Cannot be crippled |
| Right arm | 25% | 1.0× | Weapon damage halved, 30% chance to drop the weapon |
| Left arm | 25% | 1.0× | Cannot block or use an off-hand weapon |
| Leg | 35% | 1.0× | Moves 40% slower and cannot sprint; 60% slower with both crippled |

Example: a bandit has 100 health and your sword deals 20 after armor. Two hits on the right arm cripple it and take 40 health. A critical on that arm then severs it.

Crippling lasts until the enemy is back to full health or has been out of combat for 60 seconds.

## Weapons

Blades and axes cut, blunt weapons cripple faster and ignore 25% of the armor (perks work on what is left), and arrows only cut on a critical.

| Weapon | Can slice a limb off | Special |
| --- | --- | --- |
| Sword, greatsword | Yes | None |
| War axe, battleaxe | Yes | 25% more limb damage |
| Dagger | Critical only | Cheapest strike |
| Mace, warhammer | No | 50% more limb damage |
| Bow, crossbow | Critical only | Longest reach |

**Ranged strikes.** The odds are rolled first. On a hit, the arrow is fired at the chosen limb, allowing for drop and enemy movement. On a miss, it is aimed to pass visibly wide.

**Melee strikes.** You can queue an enemy up to 2.5 m beyond your weapon’s reach. Your character steps in and swings, and a hit counts against the chosen limb. If something blocks the step, the strike is cancelled and its stamina returned.

Fallout’s own melee VATS [targets the whole enemy](https://fallout.fandom.com/wiki/VATS), so picking a limb with a sword goes further than Fallout 4 does. Melee is the riskiest part of 1.0.

## Enemies

| Enemy | Targets in 1.0 | Slicing |
| --- | --- | --- |
| Humanoids, including draugr | All six | Where the dismemberment pack supports the race |
| Essential characters | All six | Never |
| Children | Cannot be targeted | Never |
| Animals, dragons and other creatures | One body target | No |
| Skeletons and Dwarven machines | One body target | No |

## Technical design

The mod is one SKSE plugin in C++, built on [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG). A [1.7.104 port](https://github.com/KatAfterDark/CommonLibSSE-NG) of that library already exists.

**Target version.** 1.0 is built for Skyrim Anniversary Edition 1.7.104 on Steam, with [SKSE64 2.3.1](https://github.com/ianpatt/skse64/releases) and Address Library v13. Dismembering Framework 1.2.3 and Accurate Projectile Collision 2.0.1 both list support for 1.7.99 and later in their release notes.

| Part | Job | How |
| --- | --- | --- |
| Mode control | Enter, choose, play back, exit | One state machine that every other part listens to |
| Time control | Slow, stop, restore | The game’s own global time setting |
| Limb map | Where each limb is on screen | Skeleton bones, because Skyrim’s body part list has no arms or legs |
| Odds | One number for screen and roll | The hit chance formula, plus line-of-sight checks on each limb |
| Strikes | Fire arrows, drive melee | Presses the game’s own attack control, then steers the real arrow; hits are counted against the chosen limb |
| Limb health | Damage and crippling | Kept per enemy and stored in the save |
| Slicing | Cut the chosen limb | Dismembering Framework’s plugin interface |
| Screen | Odds, queue, meters | Drawn at runtime inside Skyrim’s own HUD, so no extra mod is needed |

### Slicing the right limb

[Dismembering Framework](https://github.com/Seb263/SkyrimSE_DismemberingFramework) normally cuts the limb nearest to where the hit landed, and by default it waits one frame to confirm the death. Our order of work follows from that:

1. Check the cut rules ourselves. A forced cut skips the framework’s own checks, including the one for essential characters.
2. Move the recorded hit position to the chosen limb, so the framework picks that limb by itself.
3. Let the enemy die.
4. Wait two frames and ask the framework whether the limb came off.
5. If it did not, request the cut directly with its sound on and its slow motion off.

Step 2 prevents a second, unwanted limb from coming off. It depends on our code running before the framework’s, which needs an early test.

## Working with other mods

| Mod | What we do |
| --- | --- |
| Dismembering Framework 1.2.3 and a humanoid asset pack | Needed for slicing only; everything else works without them |
| [FleshCore](https://github.com/TacticalCoconut/FleshCore) | Not supported: it only runs on Skyrim 1.6.1170 |
| [Precision](https://github.com/ersh1/Precision) | Optional; its hit reports tell us when a melee swing connects |
| [Accurate Projectile Collision](https://github.com/Seb263/SkyrimSE_AccurateProjectileCollision) | Recommended, so arrows do not pass through limbs |
| [True Directional Movement](https://github.com/ersh1/TrueDirectionalMovement) | Ask it to pause its target lock while we are targeting |
| [Accuracy](https://github.com/Seb263/SkyrimSE_Accuracy) and other locational damage mods | Switch off our damage multipliers so limbs are not counted twice |
| [Slow Time Pitch Fix](https://github.com/quoteproxy/SlowTimePitchFix) | Its page documents a gamepad aiming bug during Slow Time; test whether our mode is affected |
| Killmove mods | No killmoves on the target during playback, because they can take over the camera and game speed |

**Sharing slow motion.** We will not enter targeting while another mod is slowing time. On exit, we restore normal speed only if the current speed is still the one we set. [Lethal Slow Motion](https://github.com/HaidarYusuf-001/Lethal-Slow-Motion-SKSE) uses the same approach.

**License.** Several useful projects are GPL-3.0. Releasing this mod as open source under GPL-3.0 lets us reuse their code.

## Settings

Every number in this design is a starting value to tune in play. These are the ones players can change in the menu (MCM), which uses [MCM Helper](https://github.com/Exit-9B/MCM-Helper). Each build adds the settings for what it contains:

| Setting | Default | Range |
| --- | --- | --- |
| Time mode | Slow | Slow, Stop |
| Slow speed | 10% | 10% to 50% |
| Playback speed | 25% | 10% to 100% |
| Highest hit chance | 95% | 50% to 100% |
| Stamina cost | 1.0× | 0× to 3× |
| Critical fill per hit | 15% | 0% to 100% |
| Limb health | 1.0× | 0.25× to 4× |
| Slicing | On | On, Off |
| Sever strikes | On | On, Off |
| Our damage multipliers | On | On, Off |
| Finisher moment | On | On, Off |
| When finishers happen | Last enemy | Last enemy, Chance, Always |
| Keys | See Controls | Any key |

## Build order

**Changed 2026-12-26:** the owner asked for a complete 1.0 candidate in one go and will test that. The steps
below are now the order to test and fix things in, not separate builds.

Each build must pass its test in the real game before the next one starts. The riskiest unknowns come first.

1. **0.1 Time and cut test.** Includes the first settings menu. A key slows or stops time, and a second key kills the enemy and cuts a chosen limb. *Pass: 20 cuts out of 20 take the right limb, and time always returns to normal.*
2. **0.2 Bow targeting.** Six limbs with a plain overlay, one shot at a time. Also a prototype of the shoulder and hip cut on one unarmored bandit. *Pass: over 100 shots shown at 50%, between 40 and 60 hit the chosen limb.*
3. **0.3 Queue and screen.** Stamina, five-strike queue, playback and the finished screen. Then the shout or power. *Pass: the whole loop works on keyboard and gamepad.*
4. **0.4 Limbs.** Limb health, crippling, criticals, sever strikes, and shoulder and hip cuts for all covered races and armor. *Pass: limb state survives saving and loading, and arms and legs come off at the shoulder and hip.*
5. **0.5 Melee.** Step-in, swings, slicing with blades, and the finisher moment. *Pass: no getting stuck in walls, and hits count against the chosen limb.*
6. **0.9 Compatibility.** Every mod in the table above, on a real load order. *Pass: a two-hour play session with no crash or stuck slow motion.*
7. **1.0 Release.** Tuned numbers, settings menu and mod page.

Melee is the piece to move to 1.1 if it holds up the release.

## Decisions for you

- [x] Game version: 1.7.104 on Steam, checked 2026-12-26.
- [x] Default is Slow (owner, 2026-12-26).
- [x] Strikes cost stamina (owner, 2026-12-26).
- [x] Sever strikes do not kill bosses; they deal heavy damage (owner, 2026-12-26).
- [x] The mod is called SkyVATS (owner, 2026-12-26). Its files have that name too.

## Prior work

No released Skyrim mod found so far combines slow time, limb choice and hit chances. Nexus could only be checked through search results and Reddit could not be checked at all, so search both by hand before release.

| Project | Game | What it teaches |
| --- | --- | --- |
| [RealtimeVatsNV](https://github.com/frakkin64/RealtimeVatsNV) | New Vegas | Closest design found: limb cycling, live odds, a roll for each shot, 95% cap; GPL-3.0 |
| [Lethal Slow Motion](https://github.com/HaidarYusuf-001/Lethal-Slow-Motion-SKSE) | Skyrim | Sharing slow motion safely; GPL-3.0 |
| [Line-o-Fire](https://github.com/JoshStLee/ArrowTrajectorySKSE) | Skyrim | Predicting where an arrow will go; GPL-3.0 |
| [TurnBasedSkyrim](https://github.com/AspardLight/TurnBasedSkyrim) | Skyrim | An early prototype that freezes enemies one by one; no license stated, so ideas only |
| [VATS Unchained](https://www.nexusmods.com/fallout4/mods/109665) | Fallout 4 | Its page reportedly calls melee limb targeting a work in progress; seen in search results only |

## Checked against Fallout 4 (2026-12-26)

Looked up in guides, player posts and mod pages; the main wikis could not be opened, only their search summaries.

- Time is slowed, not stopped, and hit chances follow the moving enemy: same here.
- Criticals are called by a button while the queued shots play, and always hit: added (arming beforehand still works).
- The player takes about 10% damage in VATS (`fVATSPlayerDamageMult` 0.1): added as `fDamageTaken`, weapon blows only.
- Shots left over are dropped when the target dies: same here.
- The queue is limited by action points (one guide says 16 shots); ours by stamina, ten at most.
- Fallout has several VATS cameras. Ours (`src/Cinema.cpp`) has five angles, one of them behind the arrow; with no free angle it falls back to third person.
- Instead of new perks, weapon skill gives: a second stored critical at 50, 5 or 10 points for each further strike at the same limb (40, 80), and a 15/25/35% chance to regain all stamina on a kill (30, 60, 90).
