# How the design doc, GitHub and the agents work together

## The loop

```
 Friends edit the Google design doc
            |
            v   every 4 hours
 Scheduled Claude task reads the doc
            |   (only if it changed)
            v
 Pull request "Design doc sync <date>"
   - docs/design-doc-snapshot.md   (the doc as text)
   - Content/Nykes/Data/*.csv      (new combos, races, bosses, items...)
   - docs/biomes/*.md              (boss and mob details per biome)
   - CHANGELOG.md                  (what changed and who changed it)
            |
            v   Blazenangel reviews and merges
 main branch
            |
            v
 Builders and agents pick tasks from the Project board,
 work on their own branch, open pull requests  --->  review  --->  main
```

## For friends editing the design doc

- Just write in the doc as usual. You don't need GitHub.
- Put a boss or feature you designed under a heading or bullet with your name, e.g.
  "//Vic's ice siren queen". The sync keeps that credit.
- Changes reach GitHub within about 4 hours, as a pull request that Blazenangel merges.
- Want to see what changed? Read `CHANGELOG.md` or the latest "Design doc sync" pull request.

## For Blazenangel (owner)

- Review each "Design doc sync" pull request: it lists every doc change it applied and anything it
  skipped. Merge it, or comment on it with what to change.
- Turn biome briefs into issues on the Project board and assign each to a person or an agent.
- Protect `main` (Settings > Branches > add rule: require a pull request before merging), so nothing
  lands without review.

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
