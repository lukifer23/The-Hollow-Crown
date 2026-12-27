CHECK_SEED ?= 2
# One dependency graph and one set of recordings. Queue long jobs first.
# QEMU gameplay and the ARM capacity matrix only share immutable inputs.
# Nesting the latter under emulate can leave the long gameplay run queued
# behind every other ready test, even after its binaries have been built.
release_checks := emulate check-pictures check-flashes package check-native check-faces check-sanitized check-nosy \
                  check-jerks check-arm-capacity check-core check-geometry check-map \
                  check-mash check-battered check-package
.PHONY: check-release check-pictures check-core check-native check-sanitized
# On a rebuild, trace may finish before the last ARM link. Otherwise
# already runnable short checks fill all four slots and keep the archive
# and the longest replays in the queue. Build just their inputs together.
# GNU make 4.4 understands .WAIT. Older makes see an empty phony target
# and retain opportunistic scheduling. Each check owns its dependencies
# either way, so -k can still report independent failures.
.PHONY: .WAIT
release_inputs := check-words check-folio check-board trace tekko build/arm-test build/arm-soundcheck desktop build/fullview build/jerks build/twice
check-release: $(release_inputs) .WAIT $(release_checks)
# Check print width as soon as the illustrated pages exist. Give camera
# checks their own result so a bad greeting cannot skip the word review.
.PHONY: check-words check-folio check-faces check-board check-geometry
# Story text needs only source files. Report a bad line before building
# the recordings and leave every independent check runnable under -k.
check-words:
	python3 tests/words.py
# Use the real font and strings. Split the fast check from the scene
# scans so a bad label cannot cancel the rest of check-core.
check-board: build/flicker
	build/flicker --board
check-geometry: build/flicker
	build/flicker --geometry
# Check the dependency graph with the first small tests. Give the native
# fixtures the first free slot after the long replays and the package.
check-folio: build/fieldink.bin build/width.h
	python3 tests/checkplan.py
	python3 tests/folio.py
check-faces: desktop build/sights trace
	python3 tests/faces.py
check-pictures: desktop build/fullview build/jerks trace
	python3 tests/graphics.py --presentation --motion
check-native: trace
	bash tests/run.sh build/adventure
check-sanitized: trace build/sanitize
	bash tests/run.sh build/sanitize

ifneq ($(filter check-release,$(MAKECMDGOALS)),)
# Standalone check-package still inspects an existing archive.
check-package: package
# Let make own the pool. Bound the few scripts which have pools of their
# own. QEMU has a long tail of independent jobs, each with its own slot.
check-native check-sanitized check-core check-mash check-battered: private export JOBS := 1
emulate: private export JOBS := 2
check-nosy: private NOSY_ARGS := 20 1 $(CHECK_SEED)
check-battered: private BATTERED_SEED := $(CHECK_SEED)
# Capturing each recipe separately keeps failures attributable and leaves
# the normal, uninstrumented shell in charge of all prerequisites.
ifneq ($(CROWN_EVIDENCE),)
timed_checks := $(release_checks) check-continue check-capacity trace check-words check-folio check-board
$(timed_checks): private SHELL := python3
$(timed_checks): private .SHELLFLAGS = tests/release.py $(CROWN_EVIDENCE) $@ -c
endif
else
check-core: check-words check-folio check-faces check-board check-geometry
# Standalone emulate must keep the same coverage.
emulate: check-arm-capacity
endif
