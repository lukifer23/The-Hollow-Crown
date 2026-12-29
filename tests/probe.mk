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
build/native/probe/%.o: src/%.c tests/probe.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(SDL_CFLAGS) $(probe_defs) -MMD -MP -c $< -o $@
build/cross/probe/%.o: src/%.c tests/probe.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(ARM) $(probe_defs) -MMD -MP -c $< -o $@
-include $(wildcard build/*/probe/*/*.d)
build/native/tests/saveprobe.o: EXTRA = $(SDL_CFLAGS)
build/saveprobe: $(call probe_objects,native,$(native_game))
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@
build/arm/saveprobe: $(call probe_objects,cross,$(cross_game)) build/api.so
	@mkdir -p $(@D)
	$(ARM) -s $^ -lm -o $@

# Field timing is a diagnostic executable only. Redirect the callers so
# the shipping objects, shader programs and main renderer stay untouched.
field_sources := platform/main render/gpu render/actors
field_platform/main := -Dmain=fieldMain '-Dframe(g)=fieldDraw(g)'
field_render/gpu := -Dscene=fieldScene -DfinishContacts=fieldContacts -DstaticGeometry=fieldFixed \
                    -DdrawCountry=fieldCountry -Dhud=fieldHud
field_render/actors := -Dtraveler=fieldTraveler -DpetsAlong=fieldPets -DsetAlong=fieldOutfit -DpartyMembers=fieldParty \
                       -DshowWildlife=fieldWildlife -DmarchScene=fieldMarch -DroadLife=fieldRoad -DpassingVillager=fieldVillager
field_objects = $(filter-out $(addprefix build/$(1)/src/,$(addsuffix .o,$(field_sources))),$(2)) \
                $(addprefix build/$(1)/field/,$(addsuffix .o,$(field_sources))) build/$(1)/tests/fieldprobe.o
build/native/field/%.o: src/%.c tests/probe.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(SDL_CFLAGS) $(field_$*) -MMD -MP -c $< -o $@
build/cross/field/%.o: src/%.c tests/probe.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(ARM) $(field_$*) -MMD -MP -c $< -o $@
build/native/field/render/gpu.o build/cross/field/render/gpu.o: build/width.h
-include $(wildcard build/*/field/*/*.d)
build/native/tests/fieldprobe.o: EXTRA = $(SDL_CFLAGS)
build/fieldprobe: $(call field_objects,native,$(native_game))
	$(CC) $(OPT) $^ $(SDL_LIBS) -lm -o $@
build/arm/fieldprobe: $(call field_objects,cross,$(cross_game)) build/api.so
	@mkdir -p $(@D)
	$(ARM) -s $^ -lm -o $@

# Query costs on two synthetic travelers. No SDL or real profile path.
roadcost := $(CORE) tests/roadcost.c
build/roadcost: $(call native,$(roadcost))
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $^ -lm -o $@
build/arm/roadcost: $(call armobj,$(roadcost))
	@mkdir -p $(@D)
	$(ARM) $^ -lm -o $@
