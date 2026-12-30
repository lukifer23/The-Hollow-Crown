# Optional native witness. Build with make -f Makefile -f tests/gains.mk build/gains.
# Only the copies here see the redirects. Preserve the normal game, pilot and recordings.
gain_pattern := \b(gainExperience|chart|train)[[:space:]]*\(
gain_calls := $(shell grep -El '$(gain_pattern)' src/game/*.c)
gain_sources := $(filter-out src/game/progress.c,$(gain_calls)) tests/pilot.c
gain_objects := $(patsubst %.c,build/gains-objects/%.o,$(gain_sources))
build/gains-objects/tests/pilot.o: extra_gain := -DGAIN_PILOT
build/gains-objects/%.o: %.c tests/gains.h tests/gains.mk $(compile_inputs)
	@mkdir -p $(@D)
	$(CC) $(WARN) $(OPT) $(CFLAGS) $(extra_gain) -include tests/gains.h -MMD -MP -c $< -o $@
-include $(gain_objects:.o=.d)
build/gains: $(filter-out $(call native,$(gain_sources)),$(native_test)) $(gain_objects) \
             $(call native,tests/observe.c tests/gains.c) tests/journeys.mk
	$(CC) $(OPT) $(CFLAGS) $(LDFLAGS) $(filter %.o,$^) -lm -Wl,--wrap=interact,--wrap=askForStory -o $@
