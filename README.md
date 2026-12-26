# Skyrim VATS

Fallout-style limb targeting for Skyrim Anniversary Edition. Working title, early test build.

**Build 0.1 is a test, not a playable mod.** It answers two questions: does time slow and stop
safely, and does the limb you choose come off every time?

## You need

- Skyrim 1.7.104 on Steam
- SKSE64 2.3.1
- Address Library v13
- Dismembering Framework 1.2.3 **and its Humanoid Asset Pack**

## Install

1. Open the **Actions** tab, then the newest green run.
2. Download **SkyrimVATS-0.1** under Artifacts.
3. Install the zip with your mod manager and start the game through SKSE.

## Keys

| Key | What it does |
| --- | --- |
| V | Time: normal, slow (10%), stopped, normal |
| B | Choose the next limb |
| K | **Kill the enemy at your crosshair** and cut the chosen limb |

Change them in `SKSE/Plugins/SkyrimVATS.ini`.

## The test

**Make a new save first, and do not save over it afterwards.** K really kills people. It refuses
children, essential characters, followers and anything that is not humanoid.

1. Find a group of bandits. Do not hit them first.
2. Press B until you see the limb you want, then look at a bandit and press K.
3. The corner of the screen shows PASS or FAIL and a running count.
4. Do 20 cuts: four for each limb, some with time normal, some slow and some stopped.
5. Check with your own eyes that the message matches what you see.

Pass mark: 20 out of 20, and time always returns to normal.

Cuts have no sound in this build. That is expected.

Then send back `Documents/My Games/Skyrim Special Edition/SKSE/SkyrimVATS.log`.

## License

GPL-3.0 with the modding exception in `EXCEPTIONS`. Uses CommonLibSSE-NG by alandtse and the
Dismembering Framework interface by Seb263.
