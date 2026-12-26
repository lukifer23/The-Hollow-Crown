.DEFAULT_GOAL := desktop
WARN := -std=c11 -D_DEFAULT_SOURCE -Isrc/game -Isrc/render -Isrc/platform -Isrc/audio -Ibuild -Wall -Wextra
OPT := -O3 -g
SAN := -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all
CORE := $(sort $(wildcard src/game/*.c)) src/platform/save.c src/audio/scene.c
CHECKS := src/platform/replay.c tests/adventure.c tests/region.c tests/return.c tests/movement.c tests/journal.c tests/continuity.c tests/reach.c tests/signposts.c tests/pilot.c tests/village.c tests/market.c tests/hush.c tests/friends.c tests/hunt.c tests/fencing.c tests/feel.c tests/archery.c tests/recital.c tests/roads.c tests/ride.c tests/wild.c tests/fieldbook.c tests/listener.c tests/river.c tests/snow.c tests/spar.c tests/inscribe.c tests/parade.c tests/foundry.c tests/kite.c tests/trail.c tests/quilt.c tests/weave.c tests/forest.c tests/glide.c tests/kestrel.c tests/longroad.c tests/ridge.c tests/crossing.c tests/livingday.c tests/secondchance.c tests/unmarked.c tests/mill.c tests/school.c tests/postmark.c tests/homestead.c tests/detour.c tests/naturalist.c tests/odyssey.c tests/visitors.c tests/lark.c tests/procession.c tests/pasture.c tests/hedges.c tests/sunmarks.c tests/counting.c tests/bellcut.c tests/social.c tests/line.c tests/saltwake.c tests/flags.c tests/tern.c tests/decorator.c tests/pottery.c tests/watch.c tests/sailback.c tests/refusal.c tests/notices.c tests/forks.c tests/barley.c tests/orbits.c tests/vesper.c tests/nightprint.c tests/knock.c tests/owlhold.c tests/march.c tests/roadside.c tests/choir.c tests/crypt.c tests/briar.c tests/lodge.c tests/ember.c tests/deep.c tests/coast.c tests/city.c tests/table.c tests/again.c tests/discover.c tests/homes.c tests/callers.c tests/visits.c tests/neighbors.c tests/gully.c tests/trove.c tests/skies.c tests/pets.c tests/fireside.c tests/hollow.c tests/threads.c tests/seasons.c tests/band.c tests/parlor.c tests/together.c tests/homecoming.c tests/snowfair.c tests/teapot.c tests/sea.c tests/dawdle.c tests/topsy.c tests/um.c tests/skyful.c tests/heard.c tests/hophill.c tests/postroads.c tests/warmrock.c tests/kinds.c tests/winds.c tests/peak.c tests/crosswinds.c tests/roost.c tests/nightpost.c tests/casebook.c tests/minute.c tests/yard.c tests/pockets.c tests/thirdcup.c tests/curtain.c tests/manners.c tests/money.c tests/cooking.c tests/tackle.c tests/show.c tests/news.c tests/everybody.c tests/bustle.c tests/whatnext.c tests/isles.c tests/hillside.c tests/housemate.c tests/trades.c tests/caravan.c tests/merchant.c tests/jobs.c
ALL := $(sort $(wildcard src/*/*.c))
TYPE := build/width.h build/type.bin build/sky.bin build/cloud.bin
COUNTRY_MAPS := build/windmere.bin build/falls.bin build/winter.bin build/blackroot.bin build/bellbough.bin build/march.bin
ART := $(TYPE) build/fieldink.bin build/cirrus.bin build/gloam.bin build/postcards.bin build/chapters.bin build/portraits.bin build/atelier.bin build/bank.bin build/valley.bin build/fields.bin build/bellcut.bin build/reach.bin build/watch.bin build/grain.bin build/chart.bin $(COUNTRY_MAPS)
SDL_CFLAGS = $(shell pkg-config --cflags sdl2)
SDL_LIBS = $(shell pkg-config --libs sdl2)
ARM = "$(ZIG)" cc -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 $(WARN) -O3 -DTEKKO -I"$(SDL_HEADERS)"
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
build/chapters.bin: tools/chapters.py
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
build/native/src/render/naturalist.o build/san/src/render/naturalist.o build/cross/src/render/naturalist.o build/native/src/render/jobs.o build/san/src/render/jobs.o build/cross/src/render/jobs.o: build/naturalist.h
build/bestiary.h: tools/bestiary.py tools/tern.py tools/sculpt.py tools/guardians.py tools/stag.py tools/flock.py build/backs
	python3 tools/bestiary.py
	@build/backs $@
build/native/src/render/beasts.o build/san/src/render/beasts.o build/san/tests/poses.o build/cross/src/render/beasts.o: build/bestiary.h
build/native/src/render/people.o build/san/src/render/people.o build/cross/src/render/people.o: build/people.h
build/native/src/render/gpu.o build/san/src/render/gpu.o build/cross/src/render/gpu.o: build/width.h
build/native/art.o: src/render/assets.S $(ART)
	@mkdir -p $(@D)
	$(CC) -c $< -o $@
# Zig's assembler cache sees assets.S but can miss .incbin file changes.
# Pass a content key to the compiler, then verify the linked bytes too.
build/cross/art.o: src/render/assets.S $(ART) tools/embedded.py Makefile
	@mkdir -p $(@D)
	@key=$$(python3 tools/embedded.py --key $(filter %.bin,$(ART))) && \
	  $(ARM) -DDAWNFORGE_ART_ID=art_$$key -c $< -o $@

# Make compiler dependencies private to each target configuration.
$(call native,$(filter-out $(CORE),$(ALL)) tests/pad.c tests/fullview.c tests/flicker.c) $(call debugobj,tests/poses.c tests/footwork.c tests/mesh.c) $(call debugobj,$(filter-out $(CORE),$(ALL))): EXTRA = $(SDL_CFLAGS)
build/native/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(CFLAGS) $(EXTRA) -MMD -MP -c "$<" -o "$@"
build/san/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(WARN) $(SAN) $(EXTRA) -MMD -MP -c "$<" -o "$@"
build/cross/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(ARM) -MMD -MP -c "$<" -o "$@"
-include $(wildcard build/*/src/*/*.d build/*/tests/*.d build/*/tools/*.d)

include tests/probe.mk tests/capacity.mk tests/gallery.mk

desktop: build/crown
build/crown: $(native_game)
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $^ $(SDL_LIBS) -lm -o $@
build/fullview: $(native_game) build/native/tests/fullview.o
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -Wl,--wrap=inFrustum -o $@
build/twice.c: src/render/land.c
	sed 's/^void tri(V a, V b, V c, Color col) {/void noteLeaf(V a, V b, V c, Color col);\n&\n    noteLeaf(a, b, c, col);/' $< > $@
	grep -q noteLeaf $@
build/twice-rig.c: src/render/rig.c
	sed 's/^    nv = to - verts;/    void noteModel(int first, int n);\n    noteModel(nv, to - verts - nv);\n&/' $< > $@
	grep -q noteModel $@
build/twice: $(filter-out build/native/src/render/land.o build/native/src/render/rig.o,$(native_game)) build/twice.c build/twice-rig.c tests/twice.c
	$(CC) -O1 -g -no-pie -fno-omit-frame-pointer $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=endLandmark -Wl,--wrap=treerange -Wl,--wrap=stillAgain -Wl,--wrap=stillKeep -o $@
build/sitting-gpu.c: src/render/gpu.c
	sed -e 's/^bool frame(Game \*g) {/extern bool sitting;\n&/' -e 's/^    drawStills();/    if (!sitting)\n    &/' -e 's/^    if (!fitting \&\& g->page != MOVES \&\& g->page != KEEPSAKES) {/    if (!sitting \&\& !fitting \&\& g->page != MOVES \&\& g->page != KEEPSAKES) {/' -e 's/^    backdrop(g, a, fitting);/    if (!sitting)\n    &/' -e 's/^    ClearColor(.09, .085, .16, 1);/    if (sitting) ClearColor(0, 1, 0, 1); else\n&/' -e 's/^    if (nv > opaque) {/    if (nv > opaque \&\& !sitting) {/' -e 's/^    hud(g->page == FIELD_GUIDE/    if (!sitting)\n&/' $< > $@
	test `grep -c sitting $@` = 7
build/weapons: $(filter-out build/native/src/render/gpu.o,$(native_game)) build/sitting-gpu.o tests/weapons.c
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=skeleton -o $@
build/sitting-gpu.o: build/sitting-gpu.c
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) -c $< -o $@
build/sitting: $(filter-out build/native/src/render/gpu.o,$(native_game)) build/sitting-gpu.c tests/sitting.c
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=skeleton -o $@
build/film: $(filter-out build/native/src/render/gpu.o,$(native_game)) build/sitting-gpu.c tests/film.c tests/catalogues.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=skeleton -o $@
build/sights: $(native_game) tests/sights.c tests/catalogues.h
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(filter-out %.h,$^) $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=drawModel -o $@
build/jerks: $(native_game) tests/jerks.c
	$(CC) $(OPT) -no-pie $(WARN) $(SDL_CFLAGS) $^ $(SDL_LIBS) -lm -Wl,--wrap=frame -Wl,--wrap=scene -Wl,--wrap=drawModel -o $@
check-mash: build/mash trace
	python3 tests/mash.py
check-nosy: build/nosy trace
	python3 tests/nosy.py
check-battered: build/battered trace
	python3 tests/battered.py 25
check-jerks: build/jerks trace
	python3 tests/jerks.py
check-flashes: build/twice trace
	python3 tests/flashes.py
check-presentation: desktop build/fullview trace
	bash tests/replays.sh --visibility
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
build/api.so: tools/abi.sh Makefile $(wildcard .env.local)
	bash tools/abi.sh
headless: build/adventure
build/adventure: $(native_test)
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $^ -lm -o $@
build/sanitize: $(san_test)
	$(CC) $(SAN) $^ -lm -o $@
build/mash: $(call debugobj,$(CORE) tests/mash.c)
	$(CC) $(SAN) $^ -lm -o $@
build/battered: $(call debugobj,$(CORE) tests/battered.c)
	$(CC) $(SAN) $^ -lm -o $@
build/nosy: $(call native,$(CORE) tests/mash.c)
	$(CC) $(OPT) $^ -lm -o $@
build/failures: $(call native,$(CORE) tests/failures.c)
	$(CC) $(OPT) $^ -lm -Wl,--wrap=write,--wrap=fsync,--wrap=renameat,--wrap=fstatvfs -o $@
build/headroom: $(call native,$(CORE) tests/headroom.c)
	$(CC) $(OPT) $^ -lm -o $@
build/shelf: $(call native,$(CORE) tests/shelf.c)
	$(CC) $(OPT) $^ -lm -Wl,--wrap=renameat,--wrap=unlinkat,--wrap=fsync,--wrap=fstatvfs -o $@
build/pages: tests/pages.c src/game/storypages.h
	@mkdir -p build
	$(CC) $(WARN) $(SAN) $< -o $@
build/pad: $(call native,$(CORE) src/platform/input.c tests/pad.c)
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@
build/poses: $(filter-out build/san/src/platform/main.o,$(san_game)) build/san/tests/poses.o build/san/tests/footwork.o build/san/tests/mesh.o
	$(CC) $(SAN) $^ $(SDL_LIBS) -lm -o $@
build/flicker: $(filter-out build/native/src/platform/main.o,$(native_game)) build/native/tests/flicker.o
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
test: build/nosy build/soundcheck build/soundcheck-san trace desktop build/sights build/failures build/shelf build/pad build/pages build/sanitize build/poses build/flicker build/film build/weapons build/battered build/headroom check-capacity
	python3 tools/embedded.py build/crown build/soundcheck build/soundcheck-san
	python3 tools/readalong.py --check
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
	python3 tests/folio.py
	python3 tests/osier.py
	python3 tests/paperlock.py
	python3 tests/classroll.py
	python3 tests/procession.py
	python3 tests/sculpt.py
	build/poses
	build/flicker
	python3 tests/film.py
	build/soundcheck
	build/soundcheck-san
	python3 -c 'import tempfile, subprocess; d=tempfile.TemporaryDirectory(); subprocess.run(["build/failures", d.name], check=True)'
	python3 -c 'import tempfile, subprocess; d=tempfile.TemporaryDirectory(); subprocess.run(["build/shelf", d.name], check=True)'
	python3 tests/battered.py
	build/pad
	build/pages
	SDL_VIDEODRIVER=offscreen build/crown --hidden --proof-book
	python3 tests/graphics.py
	python3 tests/weight.py
	python3 tests/faces.py
	python3 tests/words.py
	bash tests/run.sh build/adventure
	bash tests/run.sh build/sanitize
build/arm-test: $(arm_test)
	$(ARM) $^ -lm -o $@
emulate: tekko trace build/arm-test build/arm-soundcheck check-arm-capacity
	python3 tools/embedded.py build/arm-soundcheck
	qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-soundcheck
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
	rm -f build/gallery build/arm/gallery build/regions build/arm-regions build/arm-pages build/arm-headroom build/headroom-san build/save-matrix build/save-matrix-san build/arm-save-matrix build/saveprobe build/arm/saveprobe build/backs build/coaster.inc build/bedtime.inc build/signs.inc build/procession.inc build/habitats.inc build/classroll.inc build/footpaths build/footpaths.inc build/fullview build/mash build/battered build/nosy build/film build/weapons build/sitting-gpu.o build/jerks build/twice build/twice.c build/twice-rig.c build/village.png build/routines.inc build/geography.inc build/cirrus.png build/crown build/adventure build/debug build/soundcheck build/soundcheck-san build/arm-soundcheck build/failures build/shelf build/headroom build/pad build/pages build/sanitize build/poses build/people.h build/windwyrm.h build/bestiary.h build/arsenal.h build/vane.h build/wick.h build/gloves.h build/captain.h build/rook.h build/tippet.h build/paperlock.inc build/osier.inc build/workshop.h build/survey build/survey.txt build/survey-*.txt build/valley.png $(ART) build/arm/crown build/arm-test build/api.so
.PHONY: check-presentation check-battered check-jerks check-mash check-nosy check-flashes check-map check-routes check-visibility endurance music desktop headless tekko debug test emulate package benchmark trace clean capture tour
