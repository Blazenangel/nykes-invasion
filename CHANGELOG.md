# Changelog

Design doc changes picked up by the sync, newest first. Fingerprints identify each version of the doc.

## 2026-12-18 - doc fingerprint c7a133b57fc35d8f

Picked up from the design doc and applied to the data and code:
- 8 playable races with their perks (Human, Demi-human, Elf, Dragonborn, Gnome, Dwarf, Goliath, Centaur); Goblin, Kobal and Orc removed.
- Skill path "Trees/animals" renamed **Nature**.
- All 28 two-path combos designed; combos unlock at level 5. Names the doc did not give are placeholders in `Combos.csv`.
- Second skill path unlocks at level 5 (choose 1 path at the start).
- Boss renames: Aero, the Rat King; Nyke, the Dark Elf; Kenko, the Moon Centaur. Kraken no longer credited.
- Each class needs a special move (`SpecialMove` column added to `Classes.csv`, empty until the doc names them).
- Belt has 9 slots (top row of the backpack).

Recorded but not built yet: Lore section, card binder separate from inventory, character customization, menu tabs, 2-3 combos per weapon, astral skill wheel with 10 upgrades per path.

Open question: the Lore section names "Hadon, the dark elf mage" while the boss list says "Nyke dark elf".

## 2026-12-17 - doc fingerprint ee306c88fd8cb996

First version: the test slice (Rat King fight, inventory, skills) for the OADboss project.
