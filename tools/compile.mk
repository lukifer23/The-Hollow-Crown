# Keep compiler flags, object recipes and assembly inputs together.
# A scheduling or default-target edit must not compile the whole game.
# Changing this file or the local SDK configuration rebuilds all objects.
compile_inputs := tools/compile.mk $(wildcard .env.local)
WARN := -std=c11 -D_DEFAULT_SOURCE -Isrc/game -Isrc/render -Isrc/platform -Isrc/audio -Ibuild -Wall -Wextra
OPT := -O3 -g
SAN := -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all
SDL_CFLAGS = $(shell pkg-config --cflags sdl2)
SDL_LIBS = $(shell pkg-config --libs sdl2)
ARM = "$(ZIG)" cc -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 $(WARN) -O3 -DTEKKO -I"$(SDL_HEADERS)"

build/native/art.o: src/render/assets.S $(ART) $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) -c $< -o $@
# Zig's assembler cache sees assets.S but can miss .incbin file changes.
# Pass a content key to the compiler, then verify the linked bytes too.
build/cross/art.o: src/render/assets.S $(ART) tools/embedded.py $(compile_inputs)
	@mkdir -p $(@D)
	@key=$$(python3 tools/embedded.py --key $(filter %.bin,$(ART))) && \
	  $(ARM) -DDAWNFORGE_ART_ID=art_$$key -c $< -o $@

# Make compiler dependencies private to each target configuration.
$(call native,$(filter-out $(CORE),$(ALL)) tests/pad.c tests/scribe.c tests/fullview.c tests/flicker.c) $(call debugobj,tests/poses.c tests/footwork.c tests/mesh.c) $(call debugobj,$(filter-out $(CORE),$(ALL))): EXTRA = $(SDL_CFLAGS)
build/native/%.o: %.c $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(CFLAGS) $(EXTRA) -MMD -MP -c "$<" -o "$@"
build/san/%.o: %.c $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(SAN) $(EXTRA) -MMD -MP -c "$<" -o "$@"
build/cross/%.o: %.c $(compile_inputs)
	@mkdir -p $(@D)
	$(ARM) -MMD -MP -c "$<" -o "$@"
