CFLAGS=-std=c11 -D_DEFAULT_SOURCE -Isrc/game -Isrc/render -Ibuild -Wall -Wextra
CORE=$(wildcard src/game/*.c) src/platform/save.c
ALL=$(wildcard src/*/*.c) src/render/assets.S
HEAD=$(wildcard src/*/*.h)
SDL=$(shell pkg-config --cflags --libs sdl2)
build/width.h: tools/art.py tools/icons.py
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
headless: build/adventure
build/adventure: $(CORE) $(HEAD) tests/adventure.c tests/journal.c
	$(CC) $(CFLAGS) -O2 $(CORE) tests/adventure.c tests/journal.c -lm -o $@
test: trace desktop
	$(CC) $(CFLAGS) -O2 $(CORE) tests/failures.c -lm -Wl,--wrap=write,--wrap=fsync,--wrap=renameat -o build/failures
	python3 -c 'import tempfile, subprocess; d=tempfile.TemporaryDirectory(); subprocess.run(["build/failures", d.name], check=True)'
	$(CC) $(CFLAGS) -Isrc/platform -O2 $(CORE) src/platform/input.c tests/pad.c $(SDL) -lm -o build/pad
	build/pad
	python3 tests/graphics.py
	bash tests/run.sh build/adventure
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all $(CORE) tests/adventure.c tests/journal.c -lm -o build/sanitize
	bash tests/run.sh build/sanitize
emulate: tekko
	"$(ZIG)" cc $(CFLAGS) -O2 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 $(CORE) tests/adventure.c tests/journal.c -lm -o build/arm-test
	bash tests/run.sh qemu-arm-static -L "$${ARM_ROOT:-../LumenWild/src/build/courts/runtime}" build/arm-test
trace: headless
	bash tools/trace.sh
package: tekko trace
	bash tools/package.sh
benchmark: desktop trace
	bash tools/bench.sh
capture: desktop trace
	bash tools/record.sh
clean:
	rm -f build/crown build/adventure build/debug build/width.h build/sky.bin build/type.bin build/arm/crown
.PHONY: desktop headless tekko debug test emulate package benchmark trace clean capture
