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

## Observed progression — 2026-12-31

* `origin/main` advanced to `ef0533e972a4eb6eaed1e7475c1cff86b56011ac`
  (**game 1.107 — The Engineer's Review**). `origin/work/1.108` also exists
  (`c4759cab`).
* 1.107 is **not yet integrated** into `ios/duo`; the working port baseline
  remains 1.106 plus the iOS changes. The iOS work keeps the selected baseline.
  Any future integration requires a separate parity review.

The iOS salt gate uses the 1.107 clearance for the decorative rivets
on the strap. The iOS presets retain High as the default and do not
apply the console conversion for a 480-pixel setting. The comparison
from 1.106 to 1.107 found no new gameplay or audio content.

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
