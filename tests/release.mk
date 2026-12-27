CHECK_SEED ?= 2
# One dependency graph and one set of recordings. Queue long jobs first.
# On its own, check-package still inspects an existing archive.
release_checks := check-pictures emulate check-flashes check-sanitized check-jerks \
                  check-nosy check-native check-core check-map check-mash check-battered check-package
.PHONY: check-release check-pictures check-core check-native check-sanitized
check-release: $(release_checks)
check-pictures: desktop build/fullview trace
	python3 tests/graphics.py --presentation
check-native: trace
	bash tests/run.sh build/adventure
check-sanitized: trace build/sanitize
	bash tests/run.sh build/sanitize

ifneq ($(filter check-release,$(MAKECMDGOALS)),)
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
timed_checks := $(release_checks) check-continue check-arm-capacity check-capacity trace package
$(timed_checks): private SHELL := python3
$(timed_checks): private .SHELLFLAGS = tests/release.py $(CROWN_EVIDENCE) $@ -c
endif
endif
