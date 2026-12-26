# How VATS starts (26 December 2026)

**Status: the owner chose the mixture. Not built yet.**

| Option | Good | Bad |
| --- | --- | --- |
| Shout | Feels like Skyrim; could be learned at a word wall | Takes the shout slot, shares the shout cooldown, needs a plugin file (.esp) |
| Key or power | Always available, no shout slot | Less flavour |
| Only when a killmove would play | Always dramatic, no resource to manage | The game picks the moment; no crippling, no planning, melee mostly |
| Mixture | Planning when you want it, a finisher when you earn it | Two ways in to test |

## Chosen: the mixture

1. **Full VATS** on a key. Optional later: a shout or power that calls the same code.
2. **Finisher moment**, can be switched off. When the player's melee hit would kill, time slows
   briefly and the player picks the limb. No choice in time: the limb nearest the hit is used.
   It costs no stamina, because the enemy is already beaten.

## How the finisher could be caught

Read from the source of [Kaputt](https://github.com/Pentalimbed/kaputt) (MIT), a killmove manager:

- It hooks the game's hit processing and compares the hit's damage, times the difficulty setting,
  with the victim's remaining health. That tells it the blow will kill before the enemy dies.
- It separately hooks the start of an attack, which is where vanilla killmoves are decided.
- It turns vanilla killmoves off through the game's own `Killmove` global. It also ships a plugin
  file, so check whether the global alone is enough on 1.7.104.

The hit hook is the better fit: it covers any killing blow, not only ones with a killmove animation.
It is also the place where 0.2 must move the hit position to the chosen limb, so one hook serves both.
Kaputt's hook addresses are for older versions and must be checked on 1.7.104.

## Risks

- The hit must be held or replayed while the player chooses. Untested.
- Vanilla killmoves reset the game speed, so they must be off for the player while this is on.
- Too many finishers would get tiring: limit to the last enemy, or a chance, or a cooldown.

## Where it fits

Key entry stays in 0.2. The finisher needs limb choice (0.2) and cutting with blades, so build it
with melee in 0.5. The shout is a small addition after 0.3.
