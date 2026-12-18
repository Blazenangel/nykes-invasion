# Nykes Invasion

A realistic dark-fantasy roguelite RPG in Unreal Engine 5: build a hero in the hub town of Hollowmere, take guild contracts, roam an open world and face nine mythic bosses while a dark elf turns the world's people into cards.

## Where everything lives

| What | Where | Who edits it |
| --- | --- | --- |
| **Design doc** (the source of truth for what the game is) | [Google Doc: Nykes invasion](https://docs.google.com/document/d/1l31sB82HuqVgQVZFp5af7MvijhhdQXti4mcTEruJ2YI/edit) | The design team |
| Design doc snapshot, readable by agents | [`docs/design-doc-snapshot.md`](docs/design-doc-snapshot.md) | The sync only |
| Unreal build plan (how we build it) | [Claude Doc](https://claude.ai/artifact/4Hf3MkBKaWyRXNFu4Y8XCm) (ask Blazenangel for access) | Blazenangel and Claude |
| Game data (races, classes, weapons, skills, combos, mobs, bosses, cards...) | [`Content/Nykes/Data/*.csv`](Content/Nykes/Data) | Sync and pull requests |
| Game code (Unreal C++) | [`Source/OADboss/Nykes/`](Source/OADboss/Nykes) | Pull requests |
| One brief per biome | [`docs/biomes/`](docs/biomes/README.md) | The biome's owner |
| Tasks | [GitHub Project board](https://github.com/users/Blazenangel/projects/1) | Everyone |
| 2D browser prototype (rules testbed) | [`prototype/index.html`](prototype/index.html) | Anyone |

## How the pieces connect

1. **Friends edit the Google design doc.**
2. Every 4 hours a scheduled Claude task reads the doc. If it changed, it opens a pull request titled **"Design doc sync"** here. The PR updates the snapshot, the CSV data, the biome briefs and [`CHANGELOG.md`](CHANGELOG.md).
3. Blazenangel reviews and merges that pull request.
4. **Builders and agents** pick a task from the Project board, work on their own branch (one biome each) and open a pull request.

The full process, including rules for AI agents, is in [`docs/workflow.md`](docs/workflow.md) and [`CLAUDE.md`](CLAUDE.md).

## The Unreal project

This repository is laid out as the **OADboss** Unreal project (Unreal Engine 5.8, C++ module `OADboss`).

**Project owner, first time only:** the `.uproject`, `Config/` and your existing `Content/` live on your PC and still need to be added. Do it once:

```
cd "E:\Unreal Projects\OADboss"
git init
git lfs install
git remote add origin https://github.com/Blazenangel/nykes-invasion.git
git fetch origin
git checkout -b main --track origin/main   # brings in Source/, Content/Nykes/, docs/ and the .gitignore
git add OADboss.uproject Config Content
git commit -m "Add the OADboss project files"
git push
```

If `git checkout` complains that files would be overwritten, move the Nykes files you copied in yesterday out of the project folder first. The repository's versions are newer.

**Everyone else:** install [Git LFS](https://git-lfs.com/), clone the repo, then double-click `OADboss.uproject`. You need Visual Studio 2022 with "Game development with C++" to build. To play the test level, see [`docs/test-slice.md`](docs/test-slice.md).

## Credits

Bosses designed by friends of the project keep their credit in the data and the docs: the Ice Siren Queen (Vic) and Scorpiox (Justin).
