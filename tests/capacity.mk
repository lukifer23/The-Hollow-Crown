# Zig -O3 defines NDEBUG. Always keep checks in the test translation units.
build/cross/tests/%.o: ARM += -UNDEBUG

# The same boundary and serialization fixtures on host and ARM. Only apply
# the board timing budget in an optimized native build on the build machine.
build/native/tests/reader.o build/san/tests/reader.o build/cross/tests/reader.o: build/width.h
sweep_sources := $(CORE) src/platform/replay.c tests/save_matrix.c tests/reader.c
build/save-matrix: $(call native,$(sweep_sources))
	$(CC) $(OPT) $^ -lm -o $@
build/save-matrix-san: $(call debugobj,$(sweep_sources))
	$(CC) $(SAN) $^ -lm -o $@
build/arm-save-matrix: $(call armobj,$(sweep_sources))
	$(ARM) $^ -lm -o $@
build/arm-pages: $(call armobj,tests/pages.c)
	$(ARM) $^ -lm -o $@
# The headroom test includes spots.c to count route queries on all three builds.
headroom_sources := $(filter-out src/game/spots.c,$(CORE)) tests/headroom.c
build/headroom: $(call native,$(headroom_sources))
	$(CC) $(OPT) $^ -lm -o $@
build/arm-headroom: $(call armobj,$(headroom_sources))
	$(ARM) $^ -lm -o $@
build/headroom-san: $(call debugobj,$(headroom_sources))
	$(CC) $(SAN) $^ -lm -o $@
matrix_traces = build/odyssey.txt build/anotherdawn.txt build/peak.txt build/millrace.txt build/hammer.txt build/thursday.txt build/longtable.txt build/tallrain.txt build/sundrift.txt build/trestle.txt build/farstep.txt build/buttonline.txt build/pearleaf.txt build/warmbrick.txt build/pail.txt build/duckling.txt build/whistle.txt build/hurdle.txt build/scull.txt build/beeline.txt build/hinges.txt build/plimsoll.txt build/cloudcup.txt build/shutters.txt build/gatewatch.txt build/lampglass.txt build/nightride.txt build/dinah.txt build/turnglass.txt build/turnbell.txt build/knocker.txt build/cushion.txt build/innkeys.txt build/wayside.txt build/goodhands.txt build/onelamp.txt build/oldfriend.txt build/thorncourt.txt build/lamp.txt build/smallcircus.txt build/glasscoast.txt build/roost.txt build/yard.txt
# One trace producer, even with test, emulate and both matrix targets
# requested together under parallel make. trace verifies the full receipt.
matrix-inputs: trace
check-capacity: build/regions build/regions-san matrix-inputs build/headroom build/headroom-san build/save-matrix build/save-matrix-san
	build/headroom
	build/regions
	build/regions-san
	build/headroom-san --bounds
	python3 tests/save_matrix.py build/save-matrix $(matrix_traces)
	python3 tests/save_matrix.py build/save-matrix-san $(matrix_traces)
arm_capacity_inputs := build/arm-regions matrix-inputs build/arm-pages build/arm-headroom build/arm-save-matrix
check-arm-capacity: $(arm_capacity_inputs)
	qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-pages
	qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-headroom --bounds
	qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" -E LD_LIBRARY_PATH="$${TEKKO_SDK:-../LumenWild/src/build/sdlarm}" build/arm-regions
	python3 tests/save_matrix.py qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-save-matrix $(matrix_traces)
.PHONY: matrix-inputs check-capacity check-arm-capacity

# Differential audits only. Never repeat the direct pass in qualification.
.PHONY: compare-save-openings compare-arm-save-openings
compare-save-openings: matrix-inputs build/save-matrix
	python3 tests/save_matrix.py --compare build/save-matrix $(matrix_traces)
compare-arm-save-openings: matrix-inputs build/arm-save-matrix
	python3 tests/save_matrix.py --compare qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-save-matrix $(matrix_traces)
# Compile the renderer into the test so it can check every private index,
# including those which never face the camera on a recorded journey.
build/native/tests/regions.o build/san/tests/regions.o build/native/tests/paving.o build/san/tests/paving.o: EXTRA = $(SDL_CFLAGS)
build/regions: $(filter-out build/native/src/platform/main.o build/native/src/render/scenery.o build/native/src/render/roadlife.o,$(native_game)) build/native/tests/regions.o build/native/tests/paving.o
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@

build/regions-san: $(filter-out build/san/src/platform/main.o build/san/src/render/scenery.o build/san/src/render/roadlife.o,$(san_game)) build/san/tests/regions.o build/san/tests/paving.o
	$(CC) $(SAN) $^ $(SDL_LIBS) -lm -o $@

build/arm-regions: $(filter-out build/cross/src/platform/main.o build/cross/src/render/scenery.o build/cross/src/render/roadlife.o,$(cross_game)) build/cross/tests/regions.o build/cross/tests/paving.o build/api.so
	$(ARM) -s -Wl,--gc-sections $^ -lm -o $@

build/segment: $(call native,$(CORE) src/platform/replay.c tests/segment.c)
	$(CC) $(OPT) $^ -lm -o $@

# Exercise the real title screen with banks from a recorded trip. Keep
# the same trace producer when running together with the save matrices.
.PHONY: check-continue
check-core: check-continue
check-continue: build/segment desktop trace
	python3 tests/covertrip.py

.PHONY: clean-segment
clean: clean-segment
clean-segment:
	rm -f build/segment build/regions-san

# Use the archive from this build. Checking it should not rebuild or replace it.
.PHONY: check-package
check-package:
	python3 tests/packaged.py
