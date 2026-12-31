.DEFAULT_GOAL := tekko
CORE := $(sort $(wildcard src/game/*.c)) src/platform/save.c src/audio/scene.c
include tests/journeys.mk
ALL := $(sort $(wildcard src/*/*.c))
TYPE := build/width.h build/type.bin build/sky.bin build/cloud.bin
COUNTRY_MAPS := build/windmere.bin build/falls.bin build/winter.bin build/blackroot.bin build/bellbough.bin build/march.bin
ART := $(TYPE) build/fieldink.bin build/cirrus.bin build/gloam.bin build/postcards.bin build/chapters.bin build/portraits.bin build/atelier.bin build/bank.bin build/valley.bin build/fields.bin build/bellcut.bin build/reach.bin build/watch.bin build/grain.bin build/chart.bin $(COUNTRY_MAPS)
native = $(patsubst %.c,build/native/%.o,$(1))
debugobj = $(patsubst %.c,build/san/%.o,$(1))
armobj = $(patsubst %.c,build/cross/%.o,$(1))
MIX := $(CORE) src/audio/mixer.c tests/audio.c
native_game := $(call native,$(ALL)) build/native/art.o
san_game := $(call debugobj,$(ALL)) build/native/art.o
cross_game := $(call armobj,$(ALL)) build/cross/art.o
native_test := $(call native,$(CORE) $(CHECKS))
san_test := $(call debugobj,$(CORE) $(CHECKS))
arm_test := $(call armobj,$(CORE) $(CHECKS))

# Only GPU code consumes generated metrics. Simulation works without SDL and fonts.
build/bank.bin build/bank.h &: tools/instruments.py
	python3 tools/instruments.py
build/score.h: tools/score.py
	python3 tools/score.py
build/native/src/audio/mixer.o build/san/src/audio/mixer.o build/cross/src/audio/mixer.o: build/bank.h build/score.h
build/chapters.bin: tools/chapters.py tools/afterword.py
	@mkdir -p build
	python3 tools/chapters.py
build/postcards.bin: tools/postcards.py
	python3 tools/postcards.py
build/gloam.bin: tools/gloam.py
	python3 tools/gloam.py
build/cirrus.bin: tools/cirrus.py
	python3 tools/cirrus.py
build/atelier.bin: tools/atelier.py
	python3 tools/atelier.py
build/portraits.bin: tools/portraits.py
	python3 tools/portraits.py
$(TYPE) &: tools/art.py tools/icons.py
	@mkdir -p build
	python3 tools/art.py
build/fieldink.bin: tools/fieldink.py tools/folio.py content/fieldbook.json content/everybody.txt $(wildcard content/faces/*.png)
	@mkdir -p build
	python3 tools/fieldink.py $@
build/folio.inc: tools/folio.py content/fieldbook.json content/everybody.txt
	@mkdir -p build
	python3 tools/folio.py $@
build/native/src/game/folio.o build/cross/src/game/folio.o build/san/src/game/folio.o: build/folio.inc
build/bedtime.inc: tools/bedtime.py tools/routines.py content/bedtime.json
	@mkdir -p build
	python3 tools/bedtime.py $@
build/native/src/game/bedtime.o build/cross/src/game/bedtime.o build/san/src/game/bedtime.o: build/bedtime.inc
build/conversations.inc: tools/conversations.py tools/routines.py content/conversations.json
	@mkdir -p build
	python3 tools/conversations.py $@
build/native/src/game/conversations.o build/cross/src/game/conversations.o build/san/src/game/conversations.o: build/conversations.inc
build/procession.inc: tools/procession.py tools/routines.py content/procession.json content/hearthvale.json
	@mkdir -p build
	python3 tools/procession.py $@
build/native/src/game/procession.o build/cross/src/game/procession.o build/san/src/game/procession.o: build/procession.inc
build/habitats.inc: tools/habitats.py tools/bellcut.py tools/routines.py content/habitats.json
	@mkdir -p build
	python3 tools/habitats.py $@
build/native/src/game/habitat.o build/cross/src/game/habitat.o build/san/src/game/habitat.o: build/habitats.inc
build/classroll.inc: tools/classroll.py tools/routines.py content/osier-class.json
	@mkdir -p build
	python3 tools/classroll.py $@
build/native/src/game/fleet.o build/cross/src/game/fleet.o build/san/src/game/fleet.o: build/classroll.inc
build/paperlock.inc: tools/paperlock.py content/paper-lock.json
	@mkdir -p build
	python3 tools/paperlock.py $@
build/native/src/game/paperlock.o build/cross/src/game/paperlock.o build/san/src/game/paperlock.o: build/paperlock.inc
build/osier.inc: tools/osier.py tools/routines.py content/osier.json content/hearthvale.json
	@mkdir -p build
	python3 tools/osier.py $@
build/native/src/game/osier.o build/cross/src/game/osier.o build/san/src/game/osier.o: build/osier.inc
build/routines.inc: tools/routines.py tools/bellcut.py content/brindlewick.json
	@mkdir -p build
	python3 tools/routines.py $@
build/native/src/game/routines.o build/cross/src/game/routines.o build/san/src/game/routines.o: build/routines.inc
build/coaster.inc: tools/coaster.py content/hearthvale.json
	@mkdir -p $(@D)
	python3 tools/coaster.py $@
build/native/src/game/coaster.o build/cross/src/game/coaster.o build/san/src/game/coaster.o: build/coaster.inc
build/signs.inc: tools/signs.py tools/region.py tools/bellcut.py content/signs.json content/hearthvale.json
	@mkdir -p build
	python3 tools/signs.py $@
build/geography.inc: tools/region.py tools/bellcut.py content/hearthvale.json
	@mkdir -p build
	python3 tools/region.py $@
build/native/src/game/region.o build/san/src/game/region.o build/cross/src/game/region.o: build/geography.inc build/signs.inc
build/footpaths: $(call native,src/game/region.c src/game/rails.c src/game/world.c src/game/sites.c src/game/westroad.c src/game/layout.c src/game/country.c src/game/cryptplan.c src/game/briarplan.c src/game/cellarplan.c src/game/emberplan.c src/game/deepplan.c src/game/coastplan.c src/game/cityplan.c src/game/tableplan.c src/game/wildplan.c src/game/gullyplan.c src/game/lakeplan.c src/game/fairplan.c src/game/hollowplan.c src/game/isleplan.c src/game/teaplan.c src/game/seaplan.c src/game/dawdleplan.c src/game/topsyplan.c src/game/umplan.c src/game/skyplan.c src/game/hillplan.c src/game/postplan.c src/game/warmplan.c src/game/kindplan.c src/game/windplan.c src/game/roostplan.c src/game/troveplan.c src/game/petsplan.c src/game/roads.c tools/footpaths.c tools/passes.c)
	$(CC) $(OPT) $^ -lm -o $@
# Re-run only when inputs change and leave dependent paint alone if
# the geometry stays the same. Each generator publishes its own receipt.
build/footpaths.inc: build/footpaths tools/survey.sh
	bash tools/survey.sh "$@" "$<"
build/native/src/game/directions.o build/cross/src/game/directions.o build/san/src/game/directions.o: build/footpaths.inc
build/survey: $(call native,src/game/region.c src/game/rails.c src/game/world.c src/game/sites.c src/game/westroad.c src/game/layout.c src/game/country.c src/game/cryptplan.c src/game/briarplan.c src/game/cellarplan.c src/game/emberplan.c src/game/deepplan.c src/game/coastplan.c src/game/cityplan.c src/game/tableplan.c src/game/wildplan.c src/game/gullyplan.c src/game/lakeplan.c src/game/fairplan.c src/game/hollowplan.c src/game/isleplan.c src/game/teaplan.c src/game/seaplan.c src/game/dawdleplan.c src/game/topsyplan.c src/game/umplan.c src/game/skyplan.c src/game/hillplan.c src/game/postplan.c src/game/warmplan.c src/game/kindplan.c src/game/windplan.c src/game/roostplan.c src/game/troveplan.c src/game/petsplan.c src/game/roads.c tools/survey.c)
	$(CC) $(OPT) $^ -lm -o $@
# Changes to a shared header can relink the survey tool without moving
# any terrain. Keep paint and texture timestamps when its output agrees.
build/survey.txt $(patsubst build/%.bin,build/survey-%.txt,$(COUNTRY_MAPS)): build/survey tools/survey.sh
	bash tools/survey.sh "$@" "$<" $(patsubst build/survey-%.txt,%,$(filter build/survey-%.txt,$@))
build/village.png: tools/paint.py tools/lanes.py build/survey.txt
	python3 tools/paint.py
build/chart.bin: tools/atlas.py tools/lanes.py build/survey.txt build/fields.bin build/bellcut.bin build/reach.bin build/watch.bin
	python3 tools/atlas.py
build/valley.bin build/fields.bin build/bellcut.bin build/reach.bin build/watch.bin build/grain.bin &: tools/fields.py tools/mipmaps.py tools/region.py tools/bellcut.py content/hearthvale.json build/village.png
	python3 tools/fields.py
$(COUNTRY_MAPS): build/%.bin: tools/countryside.py tools/mipmaps.py build/survey-%.txt
	python3 tools/countryside.py $* build/survey-$*.txt
build/backs: tools/backs.c
	cc -O3 -Wall -Wextra -Werror $< -o $@ -lm
# A model without its marks would quietly be drawn the slow way
.DELETE_ON_ERROR:
build/people.h: tools/tailor.py tools/storyhands.py tools/livery.py tools/wardrobe.py tools/folk.py tools/plaits.py tools/sculpt.py build/backs
	python3 tools/tailor.py
	@build/backs $@
build/workshop.h: tools/workshop.py tools/sculpt.py build/backs
	python3 tools/workshop.py
	@build/backs $@
build/native/src/render/occupation.o build/san/src/render/occupation.o build/cross/src/render/occupation.o: build/workshop.h
build/tippet.h: tools/tippet.py tools/sculpt.py build/backs
	python3 tools/tippet.py
	@build/backs $@
build/native/src/render/courier.o build/san/src/render/courier.o build/cross/src/render/courier.o: build/tippet.h
build/rook.h: tools/rook.py tools/sculpt.py build/backs
	python3 tools/rook.py
	@build/backs $@
build/native/src/render/rook.o build/san/src/render/rook.o build/cross/src/render/rook.o: build/rook.h
build/captain.h: tools/captain.py tools/sculpt.py build/backs
	python3 tools/captain.py
	@build/backs $@
build/native/src/render/coach.o build/san/src/render/coach.o build/cross/src/render/coach.o: build/captain.h
build/gloves.h: tools/grip.py tools/sculpt.py build/backs
	python3 tools/grip.py
	@build/backs $@
build/native/src/render/visor.o build/san/src/render/visor.o build/cross/src/render/visor.o: build/gloves.h
build/wick.h: tools/wick.py tools/sculpt.py build/backs
	python3 tools/wick.py
	@build/backs $@
build/native/src/render/wick.o build/san/src/render/wick.o build/cross/src/render/wick.o: build/wick.h
build/vane.h: tools/vane.py tools/sculpt.py build/backs
	python3 tools/vane.py
	@build/backs $@
build/native/src/render/signals.o build/san/src/render/signals.o build/cross/src/render/signals.o: build/vane.h
build/arsenal.h: tools/smith.py tools/sculpt.py build/backs
	python3 tools/smith.py
	@build/backs $@
build/native/src/render/weapon.o build/san/src/render/weapon.o build/cross/src/render/weapon.o: build/arsenal.h
build/windwyrm.h: tools/windwyrm.py tools/sculpt.py build/backs
	python3 tools/windwyrm.py
	@build/backs $@
build/native/src/render/rime.o build/san/src/render/rime.o build/cross/src/render/rime.o: build/windwyrm.h
build/naturalist.h: tools/naturalist.py tools/sculpt.py build/backs
	python3 tools/naturalist.py
	@build/backs $@
build/native/src/render/naturalist.o build/san/src/render/naturalist.o build/cross/src/render/naturalist.o: build/naturalist.h
build/bestiary.h: tools/bestiary.py tools/tern.py tools/sculpt.py tools/guardians.py tools/stag.py tools/flock.py build/backs
	python3 tools/bestiary.py
	@build/backs $@
build/native/src/render/beasts.o build/san/src/render/beasts.o build/san/tests/poses.o build/cross/src/render/beasts.o: build/bestiary.h
build/native/src/render/people.o build/san/src/render/people.o build/cross/src/render/people.o: build/people.h
# Whoever includes textflow.h. tests/firstbuild.py checks that nobody's missing.
widths := gpu contents
$(foreach k,native san cross,$(widths:%=build/$k/src/render/%.o)): build/width.h
build/native/tests/seatproof.o build/native/tests/sights.o build/san/tests/sights.o: build/width.h
include tools/compile.mk
-include $(wildcard build/*/src/*/*.d build/*/tests/*.d build/*/tools/*.d)

include tests/probe.mk tests/capacity.mk tests/gallery.mk tests/release.mk

desktop: build/crown
build/crown: $(native_game)
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $^ $(SDL_LIBS) -lm -o $@
# Only the reference and flashing tools may leave unobserved frames
# undrawn. The regular verified presentation (including motion) draws all.
review_game := $(filter-out build/native/src/platform/main.o build/native/src/render/gpu.o,$(native_game)) build/review/main.o build/review/gpu.o
build/review/gpu.o: src/render/gpu.c build/width.h
build/review/main.o: src/platform/main.c
build/review/gpu.o build/review/main.o: $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(CFLAGS) $(SDL_CFLAGS) -DPICTURE_REVIEW -MMD -MP -c "$(filter %.c,$^)" -o "$@"
-include $(wildcard build/review/*.d)
# The reference and camera-shift probes alone can discard unobserved
# dynamic triangles. Keep the production replay and joint watcher separate.
build/native/tests/unseen.o: EXTRA = $(SDL_CFLAGS)
probe_views := -Wl,--wrap=scene,--wrap=stillAgain,--wrap=drawModel
build/fullview: $(review_game) build/native/tests/fullview.o build/native/tests/unseen.o
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -Wl,--wrap=inFrustum $(probe_views) -o $@
build/twice.c: src/render/land.c
	sed 's/^void tri(V a, V b, V c, Color col) {/void noteLeaf(V a, V b, V c, Color col);\n&\n    noteLeaf(a, b, c, col);/' $< > $@
	grep -q noteLeaf $@
build/twice-rig.c: src/render/rig.c
	sed 's/^    nv = to - verts;/    void noteModel(int first, int n);\n    noteModel(nv, to - verts - nv);\n&/' $< > $@
	grep -q noteModel $@
build/twice: $(filter-out build/native/src/render/land.o build/native/src/render/rig.o,$(review_game)) build/native/tests/unseen.o build/twice.c build/twice-rig.c tests/twice.c
	$(CC) -O1 -g -no-pie -fno-omit-frame-pointer $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm $(probe_views) -Wl,--wrap=frame -Wl,--wrap=endLandmark -Wl,--wrap=treerange -Wl,--wrap=stillKeep,--wrap=prepareCountry -o $@
build/sitting-gpu.c: src/render/gpu.c Makefile
	sed -e 's/^bool frame(Game \*g) {/extern bool sitting;\n&/' -e 's/^    drawStills(/    if (!sitting)\n    &/' -e 's/^    if (!fitting \&\& !stage \&\& g->page != KEEPSAKES) {/    if (!sitting \&\& !fitting \&\& !stage \&\& g->page != KEEPSAKES) {/' -e 's/^    if (g->page != THURSDAY)/    if (!sitting \&\& g->page != THURSDAY)/' -e 's/^    ClearColor(.09, .085, .16, 1);/    if (sitting) ClearColor(0, 1, 0, 1); else\n&/' -e 's/^    if (nv > opaque) {/    if (nv > opaque \&\& !sitting) {/' -e 's/^    drawHud(g, player);/    if (!sitting)\n&/' $< > $@
	test `grep -c sitting $@` = 7
build/weapons: $(filter-out build/native/src/render/gpu.o,$(native_game)) build/sitting-gpu.o tests/weapons.c
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=skeleton -o $@
build/sitting-gpu.o: build/sitting-gpu.c build/width.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) -MMD -MP -c $< -o $@
-include build/sitting-gpu.d
build/sitting: $(filter-out build/native/src/render/gpu.o,$(native_game)) build/sitting-gpu.c tests/sitting.c src/render/textflow.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=skeleton -o $@
build/film: $(filter-out build/native/src/render/gpu.o,$(native_game)) build/sitting-gpu.c tests/film.c tests/catalogues.h src/render/textflow.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=skeleton -o $@
build/lens: $(native_game) tests/lens.c tests/everywhere.h tests/catalogues.h tests/dragonroads.h tests/pilot.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame,--wrap=traveler,--wrap=hud -o $@
build/bellview: $(native_game) tests/bellview.c tests/everywhere.h tests/catalogues.h tests/dragonroads.h tests/pilot.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame,--wrap=traveler,--wrap=waybell -o $@
build/sights: $(native_game) tests/sights.c tests/tells.h tests/callview.h src/game/warning.h tests/longnames.h tests/catalogues.h tests/charge.h tests/pilot.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=drawModel -o $@
build/steady: $(native_game) tests/steady.c
	$(CC) $(OPT) -no-pie $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=drawModel -o $@
build/jerks: $(native_game) tests/jerks.c
	$(CC) $(OPT) -no-pie $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=drawModel -o $@
check-mash: build/mash trace
	python3 tests/mash.py
check-nosy: build/nosy trace
	python3 tests/nosy.py $(NOSY_ARGS)
check-lives: build/lives
	python3 tests/lives.py $(CHECK_SEED)
check-lastfirst: build/lastfirst trace
	python3 tests/lastfirst.py
check-peace: build/peace trace
	python3 tests/peace.py
check-battered: build/battered trace
	python3 tests/battered.py 25 $(BATTERED_SEED) $(BATTERED_DEFAULT)
check-jerks: build/jerks trace
	python3 tests/jerks.py
check-flashes: build/twice trace
	python3 tests/flashes.py
check-presentation: desktop build/fullview trace
	bash tests/replays.sh --visibility
# Optional whole-book review. Leave production and release replays unchanged.
menu_calls := label paragraph rect icon atlasWindow fieldPlate drawChapter drawChapterAt logo jigsawSheet cordStrip inkFace
build/native/tests/menureview.o: build/width.h
build/menureview: $(filter-out build/native/src/platform/main.o,$(native_game)) build/native/tests/menureview.o build/native/tests/roadbook.o
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -Wl,--wrap=serveCustomers $(foreach fn,$(menu_calls),-Wl,--wrap=$(fn)) -o $@
.PHONY: check-menus
check-menus: build/menureview trace
	python3 tests/menureview.py
check-visibility: desktop build/fullview trace
	python3 tests/visibility.py
debug: build/debug
build/debug: $(san_game)
	$(CC) $(SAN) $^ $(SDL_LIBS) -lm -o $@
tekko: build/arm/crown
	python3 tools/embedded.py build/arm/crown
build/arm/crown: $(cross_game) build/api.so
	@mkdir -p $(@D)
	$(ARM) -s $^ -lm -o $@
build/api.so: tools/abi.sh $(compile_inputs)
	bash tools/abi.sh
headless: build/adventure
# Host-only census. Use the same linked world as the journey generator.
.PHONY: ledger
ledger: trace build/ledger
	python3 tests/ledgercheck.py
build/native/tools/ledger.o: build/routines.inc
build/ledger: $(call native,$(CORE) tools/ledger.c) | build/score.h
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $^ -lm -o $@
ifeq ($(shell uname -s),Darwin)
ADVENTURE_WRAP :=
else
ADVENTURE_WRAP := -Wl,--wrap=interact,--wrap=askForStory
endif
build/adventure: $(native_test) $(call native,tests/observe.c) tests/journeys.mk
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $(filter %.o,$^) -lm $(ADVENTURE_WRAP) -o $@
build/sanitize: $(san_test) tests/journeys.mk
	$(CC) $(SAN) $(filter %.o,$^) -lm -o $@
build/mash: $(call debugobj,$(CORE) tests/mash.c)
	$(CC) $(SAN) $^ -lm -o $@
build/battered: $(call debugobj,$(CORE) tests/battered.c)
	$(CC) $(SAN) $^ -lm -o $@
build/nosy: $(call native,$(CORE) tests/mash.c)
	$(CC) $(OPT) $^ -lm -o $@
build/lastfirst: $(call native,$(CORE) tests/lastfirst.c)
	$(CC) $(OPT) $^ -lm -o $@
build/peace: $(call native,$(CORE) tests/peace.c)
	$(CC) $(OPT) $^ -lm -o $@
build/lives: $(call native,$(CORE) tests/lives.c)
	$(CC) $(OPT) $^ -lm -o $@
build/native/tests/lives.o: tests/mash.c
build/failures: $(call native,$(CORE) tests/failures.c)
	$(CC) $(OPT) $^ -lm -Wl,--wrap=write,--wrap=fsync,--wrap=renameat,--wrap=fstatvfs -o $@
scribe_wraps := -Wl,--wrap=writeCopy,--wrap=write,--wrap=fsync,--wrap=renameat,--wrap=openat
build/scribe: $(call native,$(CORE) src/platform/scribe.c tests/scribe.c)
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm $(scribe_wraps) -o $@
# Two threads and one folder. Watch every access both of them make.
build/scribe-threads: $(CORE) src/platform/scribe.c tests/scribe.c build/scribe
	$(CC) -O1 -g -fsanitize=thread $(WARN) $(SDL_CFLAGS) $(filter %.c,$^) $(SDL_LIBS) -lm $(scribe_wraps) -o $@
build/shelf: $(call native,$(CORE) tests/shelf.c)
	$(CC) $(OPT) $^ -lm -Wl,--wrap=renameat,--wrap=unlinkat,--wrap=fsync,--wrap=fstatvfs -o $@
build/pages: tests/pages.c src/game/storypages.h
	@mkdir -p build
	$(CC) $(WARN) $(SAN) $< -o $@
build/pad: $(call native,$(CORE) src/platform/input.c tests/pad.c)
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@
build/poses: $(filter-out build/san/src/platform/main.o,$(san_game)) build/san/tests/poses.o build/san/tests/footwork.o build/san/tests/mesh.o
	$(CC) $(SAN) $^ $(SDL_LIBS) -lm -o $@
build/flicker: $(filter-out build/native/src/platform/main.o,$(native_game)) build/native/tests/flicker.o build/native/tests/seatproof.o
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@
build/soundcheck: $(call native,$(MIX)) build/native/art.o
	$(CC) $(OPT) $^ -lm -o $@
build/soundcheck-san: $(call debugobj,$(MIX)) build/native/art.o
	$(CC) $(SAN) $^ -lm -o $@
build/arm-soundcheck: $(call armobj,$(MIX)) build/cross/art.o
	$(ARM) $^ -lm -o $@
music: build/soundcheck
	build/soundcheck build/score.pcm
	ffmpeg -loglevel error -y -f s16le -ar 22050 -ac 1 -i build/score.pcm build/score.wav
check-core: build/bellview build/nosy build/soundcheck build/soundcheck-san trace desktop build/sights build/failures build/shelf build/pad build/pages build/sanitize build/poses build/film build/weapons build/battered build/headroom check-capacity
	python3 tests/bellview.py
	python3 tools/embedded.py build/crown build/soundcheck build/soundcheck-san
	python3 tests/rails.py
	python3 tests/recordings.py
	python3 tests/viewplan.py
	python3 tests/transfers.py
	python3 tests/regenerate.py
	python3 tests/prefixes.py
	python3 tests/survey.py
	python3 tests/routines.py
	python3 tests/conversations.py
	python3 tests/habitats.py
	python3 tests/osier.py
	python3 tests/paperlock.py
	python3 tests/classroll.py
	python3 tests/procession.py
	python3 tests/sculpt.py
	build/poses
	python3 tests/film.py
	build/soundcheck
	build/soundcheck-san
	python3 -c 'import tempfile, subprocess; d=tempfile.TemporaryDirectory(); subprocess.run(["build/failures", d.name], check=True)'
	python3 -c 'import tempfile, subprocess; d=tempfile.TemporaryDirectory(); subprocess.run(["build/shelf", d.name], check=True)'
ifeq ($(filter check-release,$(MAKECMDGOALS)),)
	python3 tests/battered.py
endif
	build/pad
	build/pages
	SDL_VIDEODRIVER=offscreen build/crown --hidden --proof-book

test: private export CROWN_LEDGER := 1
test: check-core build/ledger
	python3 tests/graphics.py
	python3 tests/weight.py
	bash tests/run.sh build/adventure
	bash tests/run.sh build/sanitize
build/arm-test: $(arm_test) tests/journeys.mk
	$(ARM) $(filter %.o,$^) -lm -o $@
.PHONY: check-arm-audio
check-arm-audio: build/arm-soundcheck
	python3 tools/embedded.py build/arm-soundcheck
	qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-soundcheck
emulate: tekko trace build/arm-test
	bash tests/run.sh qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-test
trace: headless
	bash tools/trace.sh
package: tekko trace
	bash tools/package.sh
endurance: desktop headless build/sanitize
	python3 tools/endurance.py
check-map: headless
	python3 -c 'import tempfile, subprocess; d=tempfile.TemporaryDirectory(); subprocess.run(["build/adventure", d.name, "mapsurvey"], check=True)'
check-routes: desktop trace
	bash tests/replays.sh
benchmark: desktop trace
	bash tools/bench.sh
capture: desktop trace
	bash tools/record.sh
tour: desktop trace
	python3 tools/tour.py
clean:
	rm -f build/folio.inc build/bestiary.h build/naturalist.h build/bank.h build/score.h
	rm -rf build/native build/san build/cross
	rm -f build/branch-proof build/arm-branch-proof build/review/main.o build/review/main.d build/review/gpu.o build/review/gpu.d build/direct build/observed build/bellview build/fieldprobe build/arm/fieldprobe build/gallery build/arm/gallery build/regions build/arm-regions build/arm-pages build/arm-headroom build/headroom-san build/save-matrix build/save-matrix-san build/arm-save-matrix build/saveprobe build/arm/saveprobe build/backs build/coaster.inc build/bedtime.inc build/signs.inc build/procession.inc build/habitats.inc build/classroll.inc build/footpaths build/footpaths.inc build/fullview build/mash build/lives build/lastfirst build/battered build/nosy build/film build/weapons build/sitting-gpu.o build/jerks build/twice build/twice.c build/twice-rig.c build/village.png build/routines.inc build/geography.inc build/cirrus.png build/crown build/adventure build/debug build/soundcheck build/soundcheck-san build/arm-soundcheck build/failures build/shelf build/headroom build/pad build/pages build/sanitize build/poses build/people.h build/windwyrm.h build/bestiary.h build/arsenal.h build/vane.h build/wick.h build/gloves.h build/captain.h build/rook.h build/tippet.h build/paperlock.inc build/osier.inc build/workshop.h build/survey build/survey.txt build/survey-*.txt build/valley.png $(ART) build/arm/crown build/arm-test build/api.so
# Everything the Apple targets need from the generators, in one target. The
# resource driver runs this before Xcode compiles or bundles anything.
IOS_GENERATED := build/arsenal.h build/atelier.bin build/bank.bin build/bank.h \
	build/bedtime.inc build/bellbough.bin build/bellcut.bin build/bestiary.h \
	build/blackroot.bin build/captain.h build/chapters.bin build/chart.bin build/cirrus.bin \
	build/classroll.inc build/cloud.bin build/coaster.inc build/conversations.inc \
	build/falls.bin build/fieldink.bin build/fields.bin build/folio.inc build/footpaths.inc \
	build/geography.inc build/gloam.bin build/gloves.h build/grain.bin build/habitats.inc \
	build/march.bin build/naturalist.h build/osier.inc build/paperlock.inc build/people.h \
	build/portraits.bin build/postcards.bin build/procession.inc build/reach.bin build/rook.h \
	build/routines.inc build/score.h build/signs.inc build/sky.bin build/tippet.h build/type.bin \
	build/valley.bin build/vane.h build/watch.bin build/wick.h build/width.h build/windmere.bin \
	build/windwyrm.h build/winter.bin build/workshop.h
.PHONY: ios-generated
ios-generated: $(IOS_GENERATED)

.PHONY: check-lives check-lastfirst check-peace check-presentation check-battered check-jerks check-mash check-nosy check-flashes check-map check-routes check-visibility endurance music desktop headless tekko debug test emulate package benchmark trace clean capture tour
# tests/handover.py needs this from two versions. The ARM one runs on a Tekko, in a folder of its own.
build/handover: $(call native,$(CORE) tests/handover.c)
	$(CC) $(OPT) $^ -lm -o $@
build/native/tests/handover.o build/cross/tests/handover.o: tests/lives.c tests/mash.c
build/arm/handover: $(call armobj,$(CORE) tests/handover.c)
	@mkdir -p $(@D)
	$(ARM) $^ -lm -o $@
