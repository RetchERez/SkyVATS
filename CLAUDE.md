# Skyrim VATS

Read `HANDOFF.md` first: it has the current state, the next steps and the known risks.
The full design is in `docs/DESIGN.md`.

- Keep the GitHub repository private until v1.0 works and the owner says to publish it.
  Check that it is private before every push.
- Never edit or delete the owner's saves, load order or other mods without asking first.
- Explain things in plain language. The owner tests in the game; do not assume they code.
- Only call a feature working after the owner has seen it work in the game.
- `src/Core.h` stays free of Skyrim headers so `tests/` can run without the game.
