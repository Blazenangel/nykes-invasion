# Rules for AI agents and builders working on Nykes Invasion

Read this before changing anything. It lets several agents and people work at the same time without
overwriting each other.

## Source of truth

- **What the game is** comes from the Google design doc. You read it through
  `docs/design-doc-snapshot.md`, which the sync keeps current. **Never edit the snapshot by hand and
  never edit the Google Doc.** If the doc is unclear or contradicts itself, say so in your pull request
  (or open an issue labelled `doc-question`) and make the smallest reasonable choice.
- **How we build it** is the Unreal build plan (linked in `README.md`).
- **Numbers live in data, not code.** Stats, damage, costs, cooldowns, drop rates, item sizes and names
  belong in `Content/Nykes/Data/*.csv`. Code reads them. Adding a column means updating the matching
  struct in `Source/OADboss/Nykes/NykesTypes.h` in the same pull request.

## Who works where

| Area | Paths | Rule |
| --- | --- | --- |
| Your biome | `Content/Nykes/Biomes/<Biome>/`, `Source/OADboss/Nykes/Biomes/<Biome>/`, `docs/biomes/<biome>.md` | Only the biome's owner changes these |
| Shared game code | `Source/OADboss/Nykes/*.h`, `*.cpp` | Small, focused pull requests labelled `shared`; explain why |
| Shared data | `Content/Nykes/Data/*.csv` | Pull requests labelled `data`; the doc sync also writes here, so keep your changes to the rows you need |
| Design doc snapshot, `CHANGELOG.md` sync entries | `docs/design-doc-snapshot.md` | The sync only |
| Project settings | `Config/`, `OADboss.uproject` | Blazenangel only |

Biome folder names: Hollowmere, Undercity, GrasslandValley, MoltenRise, AxeInTheStone, MistLake,
FrozenSea, TheMoon, DrownedCity, SandSea. Briefs are in `docs/biomes/`.

## Branches and pull requests

- Never push to `main` (only the doc sync does). Branch from the latest `main`:
  - `biome/<biome-slug>` for biome work (e.g. `biome/mist-lake`), `feature/<short-name>` for shared
    systems, `fix/<short-name>` for fixes.
- One task per pull request, linked to its issue on the Project board (`Closes #12`).
- Fill in the pull request template: what changed, which doc lines it implements, how you tested it.
- Pull `main` into your branch often; the doc sync merges every few hours.

## Unreal specifics

- Engine: Unreal Engine 5.8. C++ module `OADboss`; export macro `OADBOSS_API`.
- Keep source files ASCII-only (no curly quotes, dashes or emoji); the Windows compiler can reject them.
- `.uasset` and `.umap` files are binary and **cannot be merged**. They are stored with Git LFS.
  - Put assets only in your biome's folder.
  - The open world uses **World Partition with One File Per Actor**, so different people can place
    actors in the same world map without touching the same file. Don't save the main world map's
    `.umap` unless your task is about the map itself; if it is, run `git lfs lock <path>` first and
    `git lfs unlock <path>` when merged.
- Never commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` or `.vs/` (the
  `.gitignore` already excludes them).
- If you can't build or open the project in your environment, say so plainly in the pull request and
  list what you couldn't test. Never claim something works that you didn't run.

## Style of the game

Realistic dark fantasy in the spirit of Elden Ring: photoreal materials, Lumen lighting, muted
colours, heavy atmosphere. Keep every biome consistent with the Hollowmere reference scene once it
exists.

## Credits

Some bosses were designed by friends: the Ice Siren Queen (Vic) and Scorpiox (Justin). Keep those
credits in data and docs. Follow the doc's current boss names (Aero, Nyke, Kenko, ...).
