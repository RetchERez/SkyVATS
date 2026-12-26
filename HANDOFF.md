# Handoff: Skyrim VATS

Written 26 December 2026, when work moved from a cloud session to the owner's PC.

## The goal

A Skyrim mod that works like VATS in Fallout 4. Press a key, time slows or stops, see a hit chance
on each limb, pick the limb to slice off, and watch it happen. It must work with a dismemberment
mod. No released Skyrim mod that does this was found. `docs/DESIGN.md` has the full 1.0 design.

## What the owner has decided

- Game: the latest Anniversary Edition. That was 1.7.104 on Steam when this was written. The exact
  version and store have not been checked on the PC.
- The repository stays private until v1.0 works.

These are still assumptions, so ask before building on them: Slow is the default rather than Stop,
strikes cost stamina rather than a separate Action Point bar, sever strikes can kill bosses, and
"Skyrim VATS" is only a working title.

## Where things stand

| Item | State |
| --- | --- |
| Research and 1.0 design | Done |
| Build 0.1 code | Written |
| Logic tests (`tests/core_tests.cpp`) | Pass on Linux |
| Windows compile | **Never done. Expect some compile errors.** |
| In-game test | Never done |
| GitHub build (`.github/workflows/build.yml`) | Never run |

Build 0.1 is a test, not the mod. V cycles time (normal, slow, stopped), B picks a limb, and K kills
the enemy at the crosshair and cuts that limb. It prints PASS or FAIL and writes a log.

## Next steps

1. **Check the PC, changing nothing.** Find the Skyrim folder, the version of `SkyrimSE.exe`, the
   store (Steam or GOG), the mod manager, and the installed versions of SKSE, Address Library,
   Dismembering Framework and its Humanoid Asset Pack. GOG was reportedly on 1.6.1179 and would need
   SKSE's GOG build.
2. **Check the limb names.** Open the asset pack's JSON files and compare their node names with
   `kLimbs` in `src/Core.h`. The names there are standard skeleton bones, but the pack could not be
   opened from the cloud, so which ones it can cut is a guess.
3. **Install the build tools** (ask first, it is several GB):
   - `winget install Git.Git`
   - `winget install Xmake-io.xmake`
   - `winget install Microsoft.VisualStudio.2022.BuildTools --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"`
4. **Compile** from the repository folder:
   - `git submodule update --init --recursive`
   - `xmake f -y -p windows -a x64 -m releasedbg`
   - `xmake build -y SkyrimVATS`

   Setting `COMMONLIB_PREBUILT=1` first should download a ready-made library instead of compiling it.
   If that causes linker errors, unset it, run `xmake f -c` and compile from source.
5. **Install as its own mod** in the mod manager: `SkyrimVATS.dll` and `SkyrimVATS.ini`, both in
   `SKSE/Plugins`.
6. **Back up the saves**, then have the owner run the test in `README.md`.
7. **Read the log:** `Documents/My Games/Skyrim Special Edition/SKSE/SkyrimVATS.log`. Also read
   `skse64.log` and `DismemberingFramework.log` in the same folder if something fails.
8. **Pass mark:** 20 right cuts out of 20, across all limbs and all three time modes, with time always
   returning to normal. Then start 0.2 (bow targeting) from the build order in the design.

## How the code fits together

| File | Job |
| --- | --- |
| `src/Core.h` | Limb list, pass or fail rules, time ownership, settings. No game code |
| `src/TimeControl.cpp` | Applies slow and stop through the game's global time setting |
| `src/DismemberingAPI.*` | Connects to Dismembering Framework's plugin interface |
| `src/CutTest.cpp` | Finds the target, checks it is allowed, kills it, cuts, then checks the result |
| `src/main.cpp` | Loading, keys, and the once-a-frame update |

## Facts that took work to find

- **Forced cuts skip every safety check** in Dismembering Framework, including the one for essential
  characters. `Refusal()` in `src/CutTest.cpp` has to do that job.
- **The framework's C++ call does not kill the target.** Its script version does. We kill first, wait
  two frames, then cut.
- **Passing no parameters** to that call gives no sound and no extra slow motion, so 0.1 is silent.
  Sound needs the parameters struct, which holds a `std::string`, so both plugins must agree on its
  layout.
- **The interface must be version 1.0.2,** and its functions must stay in the same order as the
  framework's `src/API.h`. A mismatch would crash the game.
- **On normal hits, the framework cuts the limb nearest to the recorded hit position** and, by default,
  waits a frame to confirm the death. The plan for 0.2 is to move that position to the chosen limb.
  Our code must run before the framework's hook, which is untested.
- **Skyrim's body part list has no arms or legs,** only torso, head and a few others. That is why limbs
  come from skeleton bones.
- **Speeds below 10% reportedly cause problems, except exactly 0.** This came from a search summary of
  the UESP console page. The page itself was not opened.
- **Killmoves reportedly reset the game speed to normal.** The code notices and lets go.
- **FleshCore, the other gore mod, only runs on 1.6.1170,** so it cannot be used here.

## Not yet known

- Whether the once-a-frame update still runs at 0% speed. If it stops, cuts will finish only when time
  resumes.
- Whether limbs and bodies behave when an enemy is killed while time is stopped.
- Whether the installed asset pack can cut at the upper arm and thigh. The code tries the lower arm,
  hand, calf and foot next.
- Whether V, B or K clash with the owner's other mods.
- Nexus was only seen through search results, and Reddit was not reachable. Search both for "VATS",
  "limb targeting" and "bullet time" before release.

## Useful code to learn from

- [Dismembering Framework](https://github.com/Seb263/SkyrimSE_DismemberingFramework): slicing
- [RealtimeVatsNV](https://github.com/frakkin64/RealtimeVatsNV): limb targeting and hit chances in New Vegas
- [Lethal Slow Motion](https://github.com/HaidarYusuf-001/Lethal-Slow-Motion-SKSE): sharing slow motion with other mods
- [Line-o-Fire](https://github.com/JoshStLee/ArrowTrajectorySKSE): predicting where an arrow goes
- [Precision](https://github.com/ersh1/Precision) and [True Directional Movement](https://github.com/ersh1/TrueDirectionalMovement): interfaces for melee hits and target lock

This project is GPL-3.0, so GPL-3.0 code can be reused with credit.
