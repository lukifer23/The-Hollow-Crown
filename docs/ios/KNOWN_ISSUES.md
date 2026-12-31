# Open issues

* The macOS headless `snaffles` journey fails at the Briar combat assertion
  in `tests/briar.c`. It reproduces on the previous iOS branch revision.
  Keep the original assertions until the cause is diagnosed.
* The first interactive Duo build predates the latest renderer, navigation and
  audio changes. The simulator cannot prove the phone's frame delivery, battery
  cost, speaker output, folds, lock behavior or controller comfort.
* Several secondary activities share the original prompt text. A representative
  journey passing does not establish complete touch coverage. Audit conditional
  actions and holding, scrolling and cancellation on each activity.
* Typography, prominent triangular grass near the title camera, shadows, lighting
  and animation still need a higher-resolution pass and visual comparisons.
* The normal app save directory can contain irreplaceable user data. Keep test
  generation in an isolated directory. Do not overwrite a busy slot or uninstall
  a player's app to reset tests.

See [validation](VALIDATION.md) for the exact evidence and [plan](ROADMAP.md)
for priorities.
