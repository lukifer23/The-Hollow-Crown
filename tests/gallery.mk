# Same cameras for both renderers. Like saveprobe, keep the alternate
# entry points in separate objects. Zig on ARM does not accept --wrap.
gallery_sources := platform/main render/gpu render/actors render/rig
gallery_platform/main := main
gallery_render/gpu := frame
gallery_render/actors := scene
gallery_render/rig := drawModel
gallery_rename = -D$(gallery_$*)=__real_$(gallery_$*)
gallery_objects = $(filter-out $(addprefix build/$(1)/src/,$(addsuffix .o,$(gallery_sources))),$(2)) \
                  $(addprefix build/$(1)/gallery/,$(addsuffix .o,$(gallery_sources))) \
                  tests/gallery.c tests/sights.c tests/catalogues.h tests/charge.h tests/pilot.h \
                  tests/callview.h tests/longnames.h tests/tells.h src/render/textflow.h
gallery_defs = -D__wrap_main=main -D__wrap_frame=frame -D__wrap_scene=scene -D__wrap_drawModel=drawModel
build/native/gallery/%.o: src/%.c tests/gallery.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(SDL_CFLAGS) $(gallery_rename) -MMD -MP -c $< -o $@
build/cross/gallery/%.o: src/%.c tests/gallery.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(ARM) $(gallery_rename) -MMD -MP -c $< -o $@
build/native/gallery/render/gpu.o build/cross/gallery/render/gpu.o: build/width.h
-include $(wildcard build/*/gallery/*/*.d)
build/gallery: $(call gallery_objects,native,$(native_game))
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(gallery_defs) $(filter-out %.h,$^) $(SDL_LIBS) -lm -o $@
build/arm/gallery: $(call gallery_objects,cross,$(cross_game)) build/api.so
	@mkdir -p $(@D)
	$(ARM) -s -UNDEBUG $(gallery_defs) $(filter-out %.h,$^) -lm -o $@
