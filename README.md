# SkyVATS

Fallout-style limb targeting for Skyrim Anniversary Edition.

**This is a candidate for 1.0, not a release.** Seen working in the game so far: slow time, the targeting
screen, war axe strikes, the strike camera, limb damage from normal hits, and an arm cut off. Not yet seen
working: sword, bow, criticals, the finisher, leg and head cuts, and the twenty-bandit cut test.

## What it does

- Slows time (or stops it) and shows your chance to hit each limb of an enemy
- Queues up to five strikes, on different limbs and enemies, paid for with stamina; a beginner manages two or three
- Works with whatever is in either hand: bows, crossbows, melee weapons, fists, the claws of a werewolf or Vampire Lord, staffs, scrolls and every spell you can aim at an enemy, also from other mods; Q (Y on a gamepad) switches hands, and one queue can mix both
- Spells that do not hurt, such as Calm, Fear, Paralyze and Soul Trap, are aimed at the whole enemy instead of a limb
- Runes, walls, summons, healing and spells on yourself are not aimed at an enemy and are cast as usual, outside VATS
- Magic costs what it always does: magicka, the charge of the staff, or the scroll
- Cripples limbs: a hurt leg slows, a hurt right arm hits weaker, a hurt left arm cannot block
- Cuts off the limb you aimed at when a blade kills, or when a critical lands on a crippled limb
- Finisher moment: when your blade is about to kill the last enemy, time slows and you choose what comes off
- Silver screen by default; Fallout 4 green, amber, ice blue or your own color in the menu or `settings.ini`
- Works on keyboard and gamepad at the same time; everything is in the settings menu

## You need

- Skyrim 1.7.104 on Steam, SKSE64 2.3.1 and Address Library v13
- Dismembering Framework 1.2.3 and its Official Humanoid Asset Pack, for the cutting
- SkyUI and MCM Helper, for the settings menu

## Controls

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Open VATS, weapon drawn | V | Hold D-pad down |
| Choose limb | Move the mouse, or W / S | Left stick |
| Add a strike | Left click or V | Right trigger |
| Undo last strike | Right click | Left trigger |
| Critical, when the meter is full | Space | X |
| Switch enemy | A / D | Right stick |
| Strike | E | A |
| Leave or stop | Tab or Esc | B |
| Cut test (test builds) | F10 | |

A short press on D-pad down still opens Favorites.

## Test it

Make a new save first and do not keep it. The cut test brings in bandits and kills them.

1. **Cut test.** Stand somewhere flat and open and press F10. Twenty bandits appear and lose a limb, one by
   one. The score is shown at the top of the screen and written to the log.
2. **Bow.** Draw a bow, face an enemy, press V, add strikes and press E.
3. **Sword.** The same, close to an enemy.
4. **Finisher.** Kill the last enemy with a normal sword swing.
5. **Gamepad.** Repeat 2 and 3.

The log is `Documents/My Games/Skyrim Special Edition/SKSE/SkyVATS.log`.

## Known limits

- With the shoulder and hip setting on, the whole arm or leg disappears, but the piece that flies off is only
  the forearm or calf, and the wound has no cap of its own.
- Draugr, skeletons and creatures can be targeted but not cut: the asset pack has nothing for them.
- No shout or power to open VATS yet.
- Arms and legs cut off are remembered in the save. The framework itself decides what it remembers.

## License

GPL-3.0 with the modding exception in `EXCEPTIONS`. Uses CommonLibSSE-NG by alandtse and the
Dismembering Framework interface by Seb263.
