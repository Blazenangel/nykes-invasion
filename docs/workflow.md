# How the design doc, GitHub and the agents work together

## The loop

```
 Friends edit the Google design doc
            |
            v   every 4 hours
 Scheduled Claude task reads the doc
            |   (only if it changed)
            v
 Commit "Design doc sync <date>" pushed straight to main
   - docs/design-doc-snapshot.md   (the doc as text)
   - Content/Nykes/Data/*.csv      (new combos, races, bosses, items...)
   - docs/biomes/*.md              (boss and mob details per biome)
   - CHANGELOG.md                  (what changed and who changed it)
            |
            v
 Builders and agents pick tasks from the Project board,
 work on their own branch, open pull requests  --->  review  --->  main
```

## For friends editing the design doc

- Just write in the doc as usual. You don't need GitHub.
- Put a boss or feature you designed under a heading or bullet with your name, e.g.
  "//Vic's ice siren queen". The sync keeps that credit.
- Changes reach GitHub automatically within about 4 hours.
- Want to see what changed? Read `CHANGELOG.md` or the latest "Design doc sync" commit.

## For Blazenangel (owner)

- Nothing to do for the doc sync: it commits to `main` on its own. Read `CHANGELOG.md` when you want
  to see what it applied or skipped.
- Turn biome briefs into issues on the Project board and assign each to a person or an agent.
- If you protect `main` with a "require a pull request" rule, let the Claude GitHub App bypass it, or
  the doc sync can't push.

## For agents working on a biome

1. Read `CLAUDE.md`, `docs/design-doc-snapshot.md` and your biome's brief in `docs/biomes/`.
2. Take one issue from the Project board and set yourself as owner in the brief.
3. Branch `biome/<slug>` from the latest `main`, work only in your biome's folders, and open a pull
   request that closes the issue.
4. Need a change in shared code or data? Open a separate small pull request labelled `shared` or
   `data` instead of mixing it into biome work.

## Labels to create on GitHub

`doc-sync`, `biome`, `shared`, `data`, `doc-question`, and one per biome
(`hollowmere`, `undercity`, `grassland-valley`, `molten-rise`, `axe-in-the-stone`, `mist-lake`,
`frozen-sea`, `the-moon`, `drowned-city`, `sand-sea`).
