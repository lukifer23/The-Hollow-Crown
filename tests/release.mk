CHECK_SEED ?= 2
# One dependency graph and one set of recordings. Queue long jobs first.
# ARM sound, capacity and gameplay only share immutable inputs. The
# soundtrack must not hold up the first two controller workers or
# cancel their evidence on failure.
# Start building the ARM save matrix before the sanitizers claim the
# remaining slot on a rebuild. Otherwise the last long job may not
# even start until the two replay workers finish.
release_checks := emulate check-pictures check-flashes package check-faces check-package \
                  check-arm-capacity check-battered check-nosy check-arm-audio check-sanitized \
                  check-mash check-lives check-lastfirst check-peace check-fullwidth check-scribe check-core check-geometry check-map check-lens
.PHONY: check-release check-reading check-pictures check-core check-native check-sanitized
# Optional inspection of the other handheld graphics settings. The mandatory
# run below always uses 480, where small things are hardest to see. Since 1.107
# the game starts at 640. check-fullwidth covers what that does differently.
.PHONY: check-presets
check-presets: desktop trace build/bellview
	python3 tests/bellview.py --presets
	python3 tests/graphics.py --presets
# Validate sharing separately on representative routes when it changes.
witness := -Wl,--wrap=main,--wrap=step,--wrap=storage,--wrap=finishSave
build/direct: $(native_game) tests/same.c tests/release.mk
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter %.o %.c,$^) $(SDL_LIBS) -lm $(witness) -o $@
build/observed: $(native_game) tests/same.c tests/jerks.c tests/release.mk
	$(CC) $(OPT) -no-pie $(WARN) $(SDL_CFLAGS) $(filter %.o %.c,$^) $(SDL_LIBS) -lm $(witness) -Wl,--wrap=frame,--wrap=scene,--wrap=drawModel -o $@
.PHONY: check-sharing
# Differential check for changing how the controller driver shares calls.
# Explicit only. The full release should never replay both strategies.
.PHONY: check-branches
build/branch-proof: $(native_test) tests/same.c tests/release.mk tests/journeys.mk
	$(CC) $(OPT) $(WARN) -DPILOT_WITNESS $(filter %.o %.c,$^) -lm $(witness) -o $@
proof_drivers := $(call armobj,tests/pilot.c tests/itinerary.c tests/adventure.c)
# armproof.c includes the drivers' source, so they and all they read count too
build/arm-branch-proof: $(arm_test) tests/armproof.c tests/same.c tests/release.mk tests/journeys.mk build/arm-branch-proof.d
	$(ARM) -MMD -MP -MF $@.d -MT $@ -c tests/armproof.c -o $@.o
	$(ARM) $@.o $(filter-out $(proof_drivers),$(arm_test)) -lm -o $@
build/arm-branch-proof.d: ;
-include build/arm-branch-proof.d
check-branches: build/branch-proof
	python3 tests/branches.py build/branch-proof
check-sharing: build/direct build/observed build/twice build/fullview trace
	python3 tests/same.py
# On a rebuild, trace may finish before the last ARM link. Otherwise
# already runnable short checks fill all four slots and keep the archive
# and the longest replays in the queue. Prelink sights as well. If it
# first builds after packaging, make can skip ahead to long matrix jobs
# while the short camera check sits ready for half an hour.
# GNU make 4.4 understands .WAIT. Older makes see an empty phony target
# and retain opportunistic scheduling. Each check owns its dependencies
# either way, so -k can still report independent failures.
.PHONY: .WAIT
# A queued group with an unlinked regions test can be overtaken even
# when it is first in line. Prelink the four ARM capacity executables
# alongside arm-test. matrix-inputs points back to the same trace.
release_inputs := check-words check-folio check-board trace check-reading check-native tekko build/arm-test build/arm-soundcheck $(arm_capacity_inputs) desktop build/fullview build/jerks build/twice build/sights
# With a warm sanitizer build, finish the damaged-save link here too.
# Otherwise short jobs can repeatedly overtake its prerequisite and leave
# the single save worker running alone at the end. Keep cold compilation
# behind the barrier. The test still depends on both the program and trace.
ifneq ($(wildcard build/san/tests/battered.o),)
release_inputs += build/battered
endif
check-release: $(release_inputs) .WAIT $(release_checks)
# Check print width as soon as the illustrated pages exist. Give camera
# checks their own result so a bad greeting cannot skip the word review.
.PHONY: check-words check-folio check-faces check-board check-geometry check-fullwidth check-scribe check-lens
# Story text needs only source files. Report a bad line before building
# the recordings and leave every independent check runnable under -k.
check-words:
	python3 tests/words.py
# Use the real font and strings. Split the fast check from the scene
# scans so a bad label cannot cancel the rest of check-core.
check-board: build/flicker
	build/flicker --board
check-geometry: build/flicker build/backs
	python3 tests/backfaces.py
	build/flicker --geometry
# Check the dependency graph with the first small tests.
check-folio: build/fieldink.bin build/width.h
	python3 tests/checkplan.py
	python3 tests/stale.py
	python3 tests/folio.py
check-faces: desktop build/sights trace
	python3 tests/faces.py
check-fullwidth: desktop trace
	python3 tests/fullwidth.py
check-scribe: desktop trace build/scribe build/scribe-threads
	python3 tests/scribe.py
# Stand in every place on a seed the table never learned from. Pillars must
# not hide the traveler, and the cure must not be a lens too close to see them.
# And while you're walking about, does it jump? Do people's feet stay put?
check-lens: build/lens build/steady trace
	python3 tools/lens.py build/lens $(CHECK_SEED) 30 --check
	python3 tests/steady.py
check-pictures: desktop build/fullview build/jerks trace
	python3 tests/graphics.py --tekko
check-reading: trace
	python3 tools/readalong.py --check
check-native: private export CROWN_LEDGER := 1
check-native: trace build/ledger
	bash tests/run.sh --recorded build/adventure
check-sanitized: trace build/sanitize
	bash tests/run.sh build/sanitize

ifneq ($(filter check-release,$(MAKECMDGOALS)),)
# A single overlong notice changes the game and its recordings when
# repaired. Get every early result before tying up the long replays.
# .WAIT orders them but -k alone still runs after a failed prerequisite.
release_screen := check-words check-folio check-board check-native check-reading
emulate check-pictures check-flashes check-sanitized check-nosy check-battered check-mash check-lives check-lastfirst check-peace: | $(release_screen)
# Standalone check-package still inspects an existing archive.
check-package: package
# Let make own the pool. Bound the few scripts which have pools of their
# own. QEMU has a long tail of independent jobs, each with its own slot.
check-core check-mash check-battered check-fullwidth check-scribe check-lens: private export JOBS := 1
# Trace has finished. The two multi-worker replays can't start yet.
check-native: private export JOBS := 3
# At most six gameplay workers across four make slots, even on a
# rebuild where two controllers are still busy as sanitizers start.
emulate check-sanitized: private export JOBS := 2
check-nosy: private NOSY_ARGS := 20 1 $(CHECK_SEED)
# Seed 1 still runs eight trials at each save. Share only the clean replay.
check-battered: private BATTERED_SEED := $(CHECK_SEED)
check-battered: private BATTERED_DEFAULT := --with-default
# Capturing each recipe separately keeps failures attributable and leaves
# the normal, uninstrumented shell in charge of all prerequisites.
ifneq ($(CROWN_EVIDENCE),)
timed_checks := $(release_checks) check-native check-reading check-continue check-capacity trace check-words check-folio check-board
$(timed_checks): private SHELL := python3
$(timed_checks): private .SHELLFLAGS = tests/release.py $(CROWN_EVIDENCE) $@ -c
endif
else
check-core: check-reading check-words check-folio check-faces check-board check-geometry check-fullwidth check-scribe check-lens
# Standalone emulate must keep the same coverage.
emulate: check-arm-audio check-arm-capacity
endif
