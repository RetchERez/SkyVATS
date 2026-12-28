# Translating SkyVATS

SkyVATS brings the VATS of Fallout 4 to Skyrim: time slows, you pick a limb of an enemy, queue strikes, watch them play.
Each `lang/<language>.json` maps every English text to its translation. `lang/_source.json` is the empty list to fill in.
Check with `python tools/words.py GERMAN` (from the project folder); it must say "all right".

Rules
- Use the words of Skyrim's own official translation for game terms: stamina, magicka, the weapon types, killmoves, sneak attack, arrows and bolts, draugr-style names of body parts and so on.
- Use the words of Fallout 4's official translation for VATS terms, where that game exists in the language: VATS itself, critical, crippled, limb. The name SkyVATS stays as it is.
- Natural, short and plain, like text in a commercial game. Address the player as Skyrim does in that language. Titles, buttons and options in the usual capitals of the language, not English Title Case. No em dashes, no emojis. No full stop where the English has none.
- `{}` is filled in by the game and must stay. For another order write `{0}`, `{1}`. `{:.2g}` stays exactly so. `%` stays; "x" for times may follow the language's habit.
- In "{} Crippled", "{} Hit", "{} Severed", "{} Cut Off" the {} is a limb ("Right Arm", "Head", "Left Legs", "Right Wing"), any gender or number. Word it so that the grammar is right for all of them, for example with a noun: "Impact: {}".
- "{} Took Hold": {} is the name of a spell. "Right Hand: {}": {} is the weapon or spell in that hand. "Not enough {}": {} is one of "scrolls", "charge in the staff", "magicka", "stamina" in your translation, so choose forms that fit into both sentences with it.
- "Resists {} {}%", "Immune to {}", "Weak to {} {}%": the first {} is one of Fire, Frost, Shock, Poison, Magic in your translation; the grammar must fit all five.
- "{} ({} of {})" is an enemy's name and "2 of 3". "{} of {} Strikes Hit" is a summary such as "3 of 4 Strikes Hit".
- "Killed", "Miss", "No Effect", "Already Down", "Too Far Away" are short results on screen, of an enemy of any gender.
- "Cut", "Skip", "Leave", "Undo", "Add Strike", "Attack", "Stop", "Limb", "Enemy" stand beside a button, as in "[E] Attack". "Limb" and "Enemy" there mean: choose the limb, choose the enemy.
- "Sever" and "Crippled" stand in a very small box on a limb: one short word. Limb names stand in a small box too, so keep them compact (up to about 19 letters, 9 signs in Chinese and Japanese; common abbreviations are fine for the longest ones such as "Front Right Flipper").
- Key names: LS, RS, LB, RB, LT, RT, A, B, X, Y, Tab, Esc, Ctrl, Alt stay. LMB, RMB, MMB are the left, right and middle mouse button: use the usual short form of the language. "Start", "Back", "Enter", "Shift", "Space" as printed on keyboards and pads there.
- The settings names quoted inside other texts ("Interface Color", "Your Own", "Full Stop", "By Chance", "Dismemberment", "Finisher Moment") must be worded exactly like the setting itself.
- Mod names (Dismembering Framework, Official Humanoid Asset Pack) stay in English.
