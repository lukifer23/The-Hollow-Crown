# Open issues

* The first interactive Duo build predates the latest renderer, navigation and
  audio changes. The simulator cannot prove the phone's frame delivery, battery
  cost, speaker output, folds, lock behavior or controller comfort. The Duo
  simulator on this Mac reports 60 Hz. High-refresh timing tests are offscreen.
* The replay audit uses scripted gameplay commands, recognizes known
  controller labels and probes control dispatch. Some original shortcuts
  have touch equivalents or are ignored in a given state. Verify physical
  reach, timing and conditional instructions in activities by playing them.
  The simulator suite covers selected paths.
* Road and field materials look soft at close range in the village. Review
  remaining angular plants, animation cadence and shadow stability in motion.
* The normal app save directory can contain irreplaceable user data. Keep test
  generation in an isolated directory. Do not overwrite a busy slot or uninstall
  a player's app to reset tests.

See [validation](VALIDATION.md) for the exact evidence and [plan](ROADMAP.md)
for priorities.
