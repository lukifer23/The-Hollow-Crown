# Compile only the four call sites with probes. No changes to production
# objects. Zig on ARM does not accept GNU ld's --wrap.
probe_sources := platform/main platform/save platform/audio game/loop
probe_platform/main := main=replayMain step finishSave SDL_GL_SwapWindow
probe_platform/save := unlinkat openat close write fsync renameat
probe_platform/audio := mixFrames
probe_game/loop := indexBook safeProfile boardNews writeSave
probe_defs = $(foreach fn,$(probe_$*),-D$(if $(findstring =,$(fn)),$(fn),$(fn)=probe_$(fn)))
probe_objects = $(filter-out $(addprefix build/$(1)/src/,$(addsuffix .o,$(probe_sources))),$(2)) \
                $(addprefix build/$(1)/probe/,$(addsuffix .o,$(probe_sources))) build/$(1)/tests/saveprobe.o
build/native/probe/%.o: src/%.c tests/probe.mk
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(SDL_CFLAGS) $(probe_defs) -MMD -MP -c $< -o $@
build/cross/probe/%.o: src/%.c tests/probe.mk
	@mkdir -p $(@D)
	$(ARM) $(probe_defs) -MMD -MP -c $< -o $@
-include $(wildcard build/*/probe/*/*.d)
build/native/tests/saveprobe.o: EXTRA = $(SDL_CFLAGS)
build/saveprobe: $(call probe_objects,native,$(native_game))
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@
build/arm/saveprobe: $(call probe_objects,cross,$(cross_game)) build/api.so
	@mkdir -p $(@D)
	$(ARM) -s $^ -lm -o $@
