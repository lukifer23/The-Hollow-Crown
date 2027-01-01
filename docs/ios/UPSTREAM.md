# Upstream record

## Initial baseline — 2026-12-30

* Repository: `https://github.com/lukifer23/The-Hollow-Crown`
* Branch created: `ios/duo` from `origin/main`.
* Source commit: `3e16d37b9076448619cea39233b79e50cd97c53b`
  (`Verify 1.106 on the original and second Tekko and keep both rollback pairs`).
* Game release at baseline: **1.106 — A Life Well Lived**.
* iOS port version at baseline: **0.1.0** foundations (pre-release).
* Remote state observed: `origin/main` at the same commit; in-progress
  `origin/work/1.107` at `ac5e005fc5ae5156585a727c8f8dd2539f107c35`
  (The Engineer's Review work: full-width start, snow/terrain draw changes,
  timing investigation). Not merged into the initial port baseline.

## 2.0 Definitive Edition integration — 2026-12-31

Merged the published `origin/main` release at
`844b890a6d2a22d0048761eef9a14a4ddc697510` into **ios/duo**. This
incorporates 148 commits since the branch point. [Game 2.0](../archive/releases/2.0.md)
contains the same game as 1.125. The iOS app version stays 0.1.0, a
development build. No push to main or console deployment is involved.

The full release keeps references between story flags, characters,
the map, the latest save tags, tests, data generators and rendering
changes together. It also preserves the authorship and order of the
shared changes. Review later work against this release commit.

* The campaign gains [twelve jobs](../archive/releases/1.115.md),
  Longwatch and the Warden's plate, the Captain's bout and Tick,
  additional ending pages, village detail, route guidance and camera
  fixes. The five additional journeys are `wayside`, `goodhands`,
  `captainsround`, `onelamp` and `oldfriend`.
* The iOS interface uses on-screen actions for guidance, jobs, the new
  sword and calls at the rail. Flight uses Hold Home. High remains the
  default. An iOS detail choice of 2 stays High when opened after the
  upgrade. The console's old 480-pixel migration has separate semantics.
* The console GPU entry point matches the upstream file. Metal draws
  through `ios/Rendering/DFRenderer.c`, including the updated shared town
  and static scene data. The palace walls use the corrected full height
  with each glass light registered once. SDL, the console GL passes and
  the console save thread stay outside the Apple target.
* The game keeps save format 29 with a ceiling of 8,192 bytes per bank. The optional
  rival tag stores the Captain's memory. Keep a matched build and bank
  backup before rollback. An older reader can protect a bank containing
  newer fields. See [bank verification](BUILD.md#check-a-local-traveler-backup)
  and [validation](VALIDATION.md#definitive-edition).

## Follow-up at 08e996b9

Two more upstream commits added the project license and notice,
refreshed the guides and recorded the third console verification.
They have no changes to game sources. The Apple resource phase now
includes the repository's LICENSE, NOTICE and THIRD_PARTY.md and
the matching FONT-LICENSE. See [the project notice](../../NOTICE).

## Rules carried into this branch

* Saved site/tune/person/story/quest/equipment identifiers and enum values stay
  append-only; save changes require tag, limit, migration case and failed write.
* Never remove file/directory sync or weaken/delete failing tests.
* Preserve `setAside`/`payInFull` earning rules, replay end states, newest-site
  chain handling, spoken-line limits and content rules.
* Preserve upstream authorship; do not push to `main`, force-push, rewrite
  history or alter upstream Tekko deployment.

## Integration checkpoints

At each checkpoint: inspect upstream changes to saved IDs, save/migration,
simulation, input semantics, generators, renderer and tests; merge deliberately;
rebuild; run canonical journeys, save fixtures and the iOS platform suites; record
the new baseline here. Do not merge actively changing upstream during an
unstable port phase.

## Second Dawn baseline on January 1 UTC

At 01:50 UTC the local and remote iOS revisions both pointed to
`aabd20e0d7a92523f4ed1e1e42c90239fd99f476`. Both the Definitive
Edition and `origin/main` through `08e996b9` were already ancestors.
The live code still uses format 29 and variable records up to 8,192 bytes. The separate
main worktree remains untouched. Preserve the two case-distinct
Bellkeeper pictures in the source history. Their names alias on
case-insensitive volumes, so leave local differences in those files
out of iOS commits.

### Scripted actors on January 1 UTC

The [scripted pose repair](VALIDATION.md#scripted-poses) is confined
to `ios/duo`. It corrects the history lookup in shared drawing source
on this branch and removes three negative slot initializers. The
simulation and storage format are unchanged. The remote main reference
was still `08e996b9` when these routes were tested.
