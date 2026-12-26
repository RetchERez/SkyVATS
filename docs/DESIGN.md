# Skyrim VATS: 1.0 master design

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
6. **Return.** Time goes back to normal when the queue ends, you cancel, or you are staggered.

If a target dies early, its remaining strikes are dropped and their stamina is returned.

### Controls

Every control can be changed. These defaults still need checking against the game’s own bindings and your other mods.

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Enter or cancel | V | Hold D-pad down |
| Choose limb | Move mouse | Right stick |
| Switch enemy | A / D | Left stick |
| Queue a strike | Left click | Right trigger |
| Remove last strike | Right click | Left trigger |
| Arm a critical | Space | Y |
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

Limbs you cannot see show 0% and cannot be queued. A crippled limb is marked in red. A limb your next critical would sever gets a blade icon.

### Slow or stop

| Mode | Speed while you choose | Feel |
| --- | --- | --- |
| Slow (default) | 10% | Like Fallout 4: enemies creep forward, so waiting has a cost |
| Stop | 0% | Like Fallout 3 and New Vegas: take as long as you want |

Strikes play back at 25% speed in both modes.

The [UESP console page](https://en.uesp.net/wiki/Skyrim:Console) reportedly warns that speeds below 10% cause problems, except exactly 0, so 10% is the floor for Slow. We only saw that in a search summary, so the first test build must confirm both speeds.

### Hit chance

```latex
\text{Chance} = (\text{Limb base} + 0.4 \times \text{Weapon skill}) \times \text{Range} \times \text{Visibility} \times \text{Movement}
```

The result is kept between 5% and 95%, unless the limb is fully hidden.

| Part of the formula | Value |
| --- | --- |
| Limb base | Torso 70, legs 55, arms 50, head 40 |
| Weapon skill | Archery, One-Handed or Two-Handed, 0 to 100 |
| Range | 1.0 up to 10 m, falling evenly to 0.3 at 60 m; always 1.0 for melee |
| Visibility | Share of the limb not behind cover, 0 to 1 |
| Movement | 0.8 if the enemy is sprinting, otherwise 1.0 |

For the bandit above, range at 30 m is 0.72. The head is (40 + 20) × 0.72 = 43%.

## Stamina and criticals

Stamina replaces Fallout’s Action Points. It does not refill while you are targeting, and the queue holds five strikes at most.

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

You can take a limb in two ways: aim the killing blow at it, or cripple it first and then land a critical on it.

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

A **sever strike** kills an enemy outright, even at high health. It takes setup: a full meter, a crippled limb and a weapon that can cut. If the cut rules fail, the critical just deals its damage.

### Cut rules

All of these must pass:

- The weapon can cut (see Weapons below).
- The enemy is an adult humanoid and is not marked essential by the game.
- The limb is still attached.
- The installed dismemberment pack supports that limb on that race.
- Slicing is on in the settings.

The torso can be hit but never cut.

### Limb damage

Each strike lowers both the enemy’s health and the chosen limb’s health.

| Limb | Limb health (share of enemy’s maximum) | Damage to enemy’s health | When crippled |
| --- | --- | --- | --- |
| Head | 35% | 1.5× | One heavy stagger, then attacks 25% slower |
| Torso | None | 1.0× | Cannot be crippled |
| Right arm | 25% | 0.7× | Weapon damage halved, 30% chance to drop the weapon |
| Left arm | 25% | 0.7× | Cannot block or use an off-hand weapon |
| Leg | 30% | 0.7× | Moves 40% slower and cannot sprint; 60% slower with both crippled |

Example: a bandit has 100 health and your sword deals 20 after armor. Two hits on the right arm cripple it and take 28 health. A critical on that arm then severs it.

Crippling lasts until the enemy is back to full health or has been out of combat for 60 seconds.

## Weapons

Blades and axes cut, blunt weapons cripple faster, and arrows only cut on a critical.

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
| Strikes | Fire arrows, drive melee | The game’s arrow launch function; attack animations for melee |
| Limb health | Damage and crippling | Kept per enemy and stored in the save |
| Slicing | Cut the chosen limb | Dismembering Framework’s plugin interface |
| Screen | Odds, queue, meters | Prisma UI, which draws HTML, so the look can be designed outside the game |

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

Every number in this design is a starting value to tune in play. These are the ones players can change in the menu:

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

## Build order

Each build must pass its test in the real game before the next one starts. The riskiest unknowns come first.

1. **0.1 Time and cut test.** A key slows or stops time, and a second key kills the enemy and cuts a chosen limb. *Pass: 20 cuts out of 20 take the right limb, and time always returns to normal.*
2. **0.2 Bow targeting.** Six limbs with a plain overlay, one shot at a time. *Pass: over 100 shots shown at 50%, between 40 and 60 hit the chosen limb.*
3. **0.3 Queue and screen.** Stamina, five-strike queue, playback and the finished screen. *Pass: the whole loop works on keyboard and gamepad.*
4. **0.4 Limbs.** Limb health, crippling, criticals and sever strikes. *Pass: limb state survives saving and loading.*
5. **0.5 Melee.** Step-in, swings and slicing with blades. *Pass: no getting stuck in walls, and hits count against the chosen limb.*
6. **0.9 Compatibility.** Every mod in the table above, on a real load order. *Pass: a two-hour play session with no crash or stuck slow motion.*
7. **1.0 Release.** Tuned numbers, settings menu and mod page.

Melee is the piece to move to 1.1 if it holds up the release.

## Decisions for you

- [ ] Confirm your game reads 1.7.104: right-click SkyrimSE.exe, then Properties, then Details.
- [ ] Should the default be Slow or Stop? This design assumes Slow.
- [ ] Is stamina the right cost, or do you want a separate Action Point bar? This design assumes stamina.
- [ ] Should a sever strike kill bosses outright? This design says yes, unless they are essential.
- [ ] What is the mod called? “Skyrim VATS” is a working title.

## Prior work

No released Skyrim mod found so far combines slow time, limb choice and hit chances. Nexus could only be checked through search results and Reddit could not be checked at all, so search both by hand before release.

| Project | Game | What it teaches |
| --- | --- | --- |
| [RealtimeVatsNV](https://github.com/frakkin64/RealtimeVatsNV) | New Vegas | Closest design found: limb cycling, live odds, a roll for each shot, 95% cap; GPL-3.0 |
| [Lethal Slow Motion](https://github.com/HaidarYusuf-001/Lethal-Slow-Motion-SKSE) | Skyrim | Sharing slow motion safely; GPL-3.0 |
| [Line-o-Fire](https://github.com/JoshStLee/ArrowTrajectorySKSE) | Skyrim | Predicting where an arrow will go; GPL-3.0 |
| [TurnBasedSkyrim](https://github.com/AspardLight/TurnBasedSkyrim) | Skyrim | An early prototype that freezes enemies one by one; no license stated, so ideas only |
| [VATS Unchained](https://www.nexusmods.com/fallout4/mods/109665) | Fallout 4 | Its page reportedly calls melee limb targeting a work in progress; seen in search results only |
