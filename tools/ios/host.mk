# Use the same generated headers, game, render code, Metal shaders and mixer
# as the app. Build host targets separately from Xcode's signed products.
include Makefile
IOS_FLAGS := -DDF_REPLAY_AUDIT -DDF_IOS_PORT -DDF_IOS_AUDIO -Iios/App -Iios/Platform -Iios/Rendering -ffp-contract=off -fblocks
IOS_LIBS := -framework Foundation -framework QuartzCore -framework Metal -framework AudioToolbox
# Rebuild each core file with port-specific behavior the same way as
# Xcode, including newly added branches. Shared Game layouts must stay
# identical to the Mac pilot since the other core objects are reused.
IOS_PLATFORM_CORE := $(shell grep -lE 'DF_IOS_(PORT|AUDIO)|DF_REPLAY_AUDIT' $(CORE))
IOS_CORE := $(call native,$(filter-out $(IOS_PLATFORM_CORE),$(CORE))) $(patsubst %.c,build/ios-host/%.o,$(IOS_PLATFORM_CORE))
IOS_RENDER := $(patsubst %.c,build/ios-host/%.o,$(filter-out src/render/gpu.c,$(wildcard src/render/*.c)) ios/Rendering/DFRenderer.c \
    ios/Platform/DFArt.c ios/Platform/DFInput.c ios/Platform/DFTravelCamera.c ios/Platform/DFAudio.c ios/Platform/DFStereo.c ios/App/DFNavigation.c \
    ios/App/DFGameHost.c ios/App/DFControlLayout.c ios/App/DFMotion.c ios/Rendering/DFMeadow.c ios/Rendering/DFTracks.c ios/Rendering/DFPanels.c ios/Rendering/DFHushwater.c ios/Rendering/DFBattleHUD.c ios/Rendering/DFActivities.c ios/Rendering/DFTheatre.c ios/Rendering/DFCasebook.c ios/Rendering/DFInterior.c ios/Rendering/DFCasements.c ios/Rendering/DFOcclusion.c ios/Rendering/DFFlight.c ios/Rendering/DFMapPanels.c ios/Rendering/DFWardrobe.c ios/Rendering/DFBook.c ios/Rendering/DFMarket.c ios/Rendering/DFAccounts.c ios/Rendering/DFConversation.c ios/Rendering/DFWorldMap.c ios/Rendering/DFFigures.c ios/Rendering/DFCloth.c ios/Rendering/DFHands.c ios/Rendering/DFWorldTap.c ios/Rendering/DFClockwork.c ios/Rendering/DFCompanions.c ios/Rendering/DFGroom.c ios/Rendering/DFUndertow.c ios/Rendering/DFPatrol.c ios/Rendering/DFGlasswing.c ios/Rendering/DFUnlit.c ios/Rendering/DFMarch.c ios/Rendering/DFStride.c ios/Rendering/DFWarden.c ios/Rendering/DFWolves.c ios/Rendering/DFPaws.c ios/Rendering/DFHounds.c ios/Rendering/DFShepherd.c ios/Rendering/DFRime.c ios/Rendering/DFKite.c ios/Rendering/DFLandings.c ios/Rendering/DFJoinery.c ios/Rendering/DFOutcrops.c ios/Rendering/DFHollows.c ios/Rendering/DFWayBack.c ios/Rendering/DFFinds.c ios/Rendering/DFHarrow.c ios/Rendering/DFSpout.c ios/Rendering/DFPail.c ios/Rendering/DFKettles.c ios/Rendering/DFYard.c ios/Rendering/DFCoffer.c ios/Rendering/DFRowan.c ios/Rendering/DFSeat.c ios/Rendering/DFHearth.c ios/Rendering/DFSweetShop.c ios/Rendering/DFKitchen.c ios/Rendering/DFKittens.c ios/Rendering/DFSleepyPaw.c ios/Rendering/DFNest.c src/audio/mixer.c) build/ios-host/DFMetalGL.o build/ios-host/DFEffects.o
-include $(wildcard build/ios-host/*.d build/ios-host/*/*/*.d)
# Run before linking the host to a mixture of pilot and iOS objects.
# Do not put either layout probe on the application's link line.
build/ios-host/layout-ref build/ios-host/layout-ios: ios/Tests/SharedLayout.c tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(if $(filter %-ios,$@),$(IOS_FLAGS),$(CFLAGS)) -MMD -MP -MF $@.d -MT $@ "$<" -o "$@"
build/ios-host/layout.ok: build/ios-host/layout-ref build/ios-host/layout-ios
	@set -e; ref=$$(build/ios-host/layout-ref); ios=$$(build/ios-host/layout-ios); \
	    if test "$$ref" != "$$ios"; then echo "Incompatible game layouts" "pilot $$ref" "iOS $$ios" >&2; exit 1; fi; \
	    echo "PASS shared game layout $$ios"; echo "$$ios" >"$@"
$(addprefix build/ios-host/,check audio stereo queue bank-readback traveler journey visit loadout return-shot stride replay replay-poses): | build/ios-host/layout.ok

build/DFHands.inc: tools/ios/hands.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/hands.py
build/ios-host/ios/Rendering/DFHands.o: build/DFHands.inc

build/DFPost.inc: tools/ios/post.py tools/livery.py tools/wardrobe.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/post.py
build/ios-host/src/render/people.o build/ios-host/pose-checks/people.o: build/DFPost.inc

build/DFRibbon.inc: tools/ios/ribbon.py tools/plaits.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/ribbon.py
build/ios-host/src/render/people.o build/ios-host/pose-checks/people.o: build/DFRibbon.inc

build/DFSunhart.inc: tools/ios/sunhart.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/sunhart.py
build/ios-host/ios/Rendering/DFRowan.o build/ios-host/pose-checks/DFRowan.o: build/DFSunhart.inc

build/DFRime.inc: tools/ios/rime.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/rime.py
build/ios-host/ios/Rendering/DFRime.o build/ios-host/pose-checks/DFRime.o: build/DFRime.inc

build/DFShepherd.inc: tools/ios/sailback.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/sailback.py
build/ios-host/ios/Rendering/DFShepherd.o build/ios-host/pose-checks/DFShepherd.o: build/DFShepherd.inc

build/DFKittens.inc: tools/ios/kittens.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/kittens.py
build/ios-host/ios/Rendering/DFKittens.o build/ios-host/pose-checks/DFKittens.o: build/DFKittens.inc
build/DFHounds.inc: tools/ios/hounds.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/hounds.py
build/ios-host/ios/Rendering/DFHounds.o: build/DFHounds.inc

build/DFWolves.inc: tools/ios/wolves.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/wolves.py
build/ios-host/ios/Rendering/DFWolves.o: build/DFWolves.inc

build/DFKettles.inc: tools/ios/kettles.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/kettles.py
build/ios-host/ios/Rendering/DFKettles.o: build/DFKettles.inc

build/DFWarden.inc: tools/ios/warden.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/warden.py
build/ios-host/ios/Rendering/DFWarden.o: build/DFWarden.inc

build/DFUnlit.inc: tools/ios/unlit.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/unlit.py
build/ios-host/ios/Rendering/DFUnlit.o: build/DFUnlit.inc

build/DFGlasswing.inc: tools/ios/glasswing.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/glasswing.py
build/ios-host/ios/Rendering/DFGlasswing.o: build/DFGlasswing.inc

build/DFPatrol.inc: tools/ios/patrol.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/patrol.py
build/ios-host/ios/Rendering/DFPatrol.o: build/DFPatrol.inc

build/DFUndertow.inc: tools/ios/undertow.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/undertow.py
build/ios-host/ios/Rendering/DFUndertow.o: build/DFUndertow.inc
build/DFCompanions.inc: tools/ios/companions.py tools/ios/organic.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/companions.py
build/ios-host/ios/Rendering/DFCompanions.o: build/DFCompanions.inc
build/DFClockwork.inc: tools/ios/clockwork.py tools/sculpt.py
	"$(if $(IOS_PY),$(IOS_PY),python3)" tools/ios/clockwork.py
build/ios-host/ios/Rendering/DFClockwork.o: build/DFClockwork.inc
build/ios-host/%.o: %.c tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(IOS_FLAGS) -MMD -MP -c "$<" -o "$@"
build/ios-host/ios/Tests/TouchChecks.o: ios/Tests/TouchChecks.m tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(IOS_FLAGS) -MMD -MP -c "$<" -o "$@"
build/ios-host/DFEffects.o: ios/Rendering/DFEffects.cpp ios/Rendering/DFLighting.h ios/Rendering/DFEffects.h tools/ios/host.mk
	@mkdir -p $(@D)
	$(CXX) -std=c++17 $(IOS_FLAGS) $(OPT) -MMD -MP -c $< -o $@
build/ios-host/DFMetalGL.o: ios/Rendering/DFMetalGL.mm ios/Rendering/DFLighting.h ios/Rendering/DFMetalGL.h ios/Rendering/DFCharts.h tools/ios/host.mk
	@mkdir -p $(@D)
	$(CXX) -std=c++17 -fno-objc-arc -Isrc/render $(IOS_FLAGS) $(OPT) -MMD -MP -c $< -o $@
build/ios-host/default.metallib: ios/Rendering/Dawnforge.metal ios/Rendering/DFSky.h ios/Rendering/DFLighting.h ios/Rendering/DFInterior.h ios/Rendering/DFMaterials.h ios/Rendering/DFFigureData.h
	@mkdir -p $(@D)
	xcrun --sdk macosx metal -c $< -o build/ios-host/Dawnforge.air
	xcrun --sdk macosx metallib build/ios-host/Dawnforge.air -o $@
build/ios-host/check: $(IOS_CORE) $(IOS_RENDER) build/ios-host/ios/Tests/TouchChecks.o build/ios-host/tests/mesh.o build/ios-host/tools/ios/Capture.o | build/ios-host/default.metallib
	$(CXX) $(OPT) $^ $(IOS_LIBS) -framework CoreGraphics -framework ImageIO -o $@
build/ios-host/audio: $(IOS_CORE) $(addprefix build/ios-host/,src/audio/mixer.o ios/Platform/DFStereo.o ios/Platform/DFArt.o ios/Tests/AudioBank.o tests/audio.o)
	$(CC) $(OPT) $^ -o $@
build/ios-host/stereo: $(IOS_CORE) $(addprefix build/ios-host/,src/audio/mixer.o ios/Platform/DFStereo.o ios/Platform/DFArt.o ios/Tests/AudioBank.o ios/Tests/Stereo.o)
	$(CC) $(OPT) $^ -o $@
build/ios-host/queue: $(IOS_CORE) $(addprefix build/ios-host/,src/audio/mixer.o ios/Platform/DFStereo.o ios/Platform/DFArt.o ios/Tests/AudioBank.o) ios/Tests/Queue.c ios/Platform/DFAudio.c ios/Platform/DFAudio.h
	$(CC) $(WARN) $(OPT) $(IOS_FLAGS) -DDF_MEASURE_JOURNEY=1 $(filter-out %.h,$^) -framework AudioToolbox -o $@
build/ios-host/bank-readback: $(IOS_CORE) build/ios-host/ios/Tests/BankReadback.o
	$(CC) $(OPT) $^ -o $@
# Reuse the pilot's combat and nest helpers without its command-line entry point.
build/ios-host/pilot-adventure.o: tests/adventure.c tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(CFLAGS) -Dmain=dfAdventureMain -MMD -MP -c "$<" -o "$@"
build/ios-host/loadout: build/ios-host/ios/Tests/Loadout.o
build/ios-host/return-shot: build/ios-host/ios/Tests/ReturnShot.o
build/ios-host/stride: build/ios-host/ios/Tests/Stride.o build/ios-host/ios/Platform/DFInput.o build/ios-host/ios/Platform/DFTravelCamera.o
build/ios-host/loadout build/ios-host/return-shot build/ios-host/stride: $(filter-out build/native/tests/adventure.o,$(native_test)) $(call native,tests/observe.c) build/ios-host/pilot-adventure.o
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $^ -lm -o $@
build/ios-host/canvas: $(IOS_CORE) build/ios-host/tools/ios/Canvas.o | build/ios-host/layout.ok
	$(CC) $(OPT) $^ -o $@
build/ios-host/traveler: $(IOS_CORE) build/ios-host/ios/Tests/Traveler.o
	$(CC) $(OPT) $^ -o $@
build/ios-host/journey: $(IOS_CORE) build/native/src/platform/replay.o build/ios-host/ios/Platform/DFInput.o build/ios-host/ios/Platform/DFTravelCamera.o build/ios-host/ios/Tests/Journey.o
	$(CC) $(OPT) $^ -o $@
build/ios-host/visit: $(IOS_CORE) build/native/src/platform/replay.o build/ios-host/ios/Tests/Visit.o
	$(CC) $(OPT) $^ -o $@
.PHONY: ios-host
ios-host: build/ios-host/check build/ios-host/audio build/ios-host/stereo build/ios-host/traveler headless

build/ios-host/replay.o: tools/ios/df_render_host.m tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(IOS_FLAGS) -MMD -MP -c "$<" -o "$@"
# Keep instrumented actor objects outside the normal replay and profiler.
pose_objects := $(addsuffix .o,manners lodge people stance gesture occupation band homecoming jobs)
pose_animals := DFWayBack.o DFHarrow.o DFSpout.o DFPail.o DFPatrol.o DFGlasswing.o DFUnlit.o DFMarch.o DFPaws.o DFWolves.o DFHounds.o DFKittens.o DFSleepyPaw.o DFShepherd.o DFRime.o DFRowan.o DFSeat.o
pose_checks := $(addprefix build/ios-host/pose-checks/,$(pose_objects) $(pose_animals))
pose_normal := $(addprefix build/ios-host/src/render/,$(pose_objects)) $(addprefix build/ios-host/ios/Rendering/,$(pose_animals))
pose_flags := -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
-include $(pose_checks:.o=.d)
build/ios-host/pose-checks/DFGlasswing.o: build/DFGlasswing.inc
build/ios-host/pose-checks/DFUnlit.o: build/DFUnlit.inc
build/ios-host/pose-checks/DFPatrol.o: build/DFPatrol.inc
build/ios-host/pose-checks/DFHounds.o: build/DFHounds.inc
build/ios-host/pose-checks/DFWolves.o: build/DFWolves.inc
build/ios-host/pose-checks/DF%.o: ios/Rendering/DF%.c tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(IOS_FLAGS) $(pose_flags) -MMD -MP -c "$<" -o "$@"
build/ios-host/pose-checks/%.o: src/render/%.c tools/ios/host.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(IOS_FLAGS) $(pose_flags) -MMD -MP -c "$<" -o "$@"
replay_main := $(IOS_CORE) build/native/src/platform/replay.o build/ios-host/replay.o build/ios-host/tools/ios/PilotTouch.o build/ios-host/tools/ios/Capture.o
build/ios-host/replay: $(replay_main) $(IOS_RENDER) | build/ios-host/default.metallib
	$(CXX) $(OPT) $^ $(IOS_LIBS) -framework CoreGraphics -framework ImageIO -o $@
build/ios-host/replay-poses: $(replay_main) $(filter-out $(pose_normal),$(IOS_RENDER)) $(pose_checks) | build/ios-host/default.metallib
	$(CXX) $(OPT) $(pose_flags) $^ $(IOS_LIBS) -framework CoreGraphics -framework ImageIO -o $@
