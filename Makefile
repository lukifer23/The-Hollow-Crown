CFLAGS=-std=c11 -D_DEFAULT_SOURCE -Isrc/game -Isrc/render -Ibuild -Wall -Wextra -Wno-misleading-indentation
CORE=$(wildcard src/game/*.c) src/platform/save.c
ALL=$(wildcard src/*/*.c) src/render/assets.S
HEAD=$(wildcard src/*/*.h)
SDL=$(shell pkg-config --cflags --libs sdl2)
build/width.h: tools/art.py
	python3 $<
desktop: build/crown
build/crown: $(ALL) $(HEAD) build/width.h
	$(CC) $(CFLAGS) -O3 -g $(ALL) $(SDL) -lm -o $@
debug: $(ALL) $(HEAD) build/width.h
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined $(ALL) $(SDL) -lm -o build/debug
tekko: build/arm/crown
build/arm/crown: $(ALL) $(HEAD) build/width.h tools/abi.sh Makefile
	bash tools/abi.sh
	mkdir -p build/arm
	"$(ZIG)" cc $(CFLAGS) -O3 -s -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 -DTEKKO -I"$(SDL_HEADERS)" $(ALL) build/api.so -lm -o $@
