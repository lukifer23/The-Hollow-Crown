// Zig's ARM linker has no --wrap. Instrument only the controller driver
// for this optional comparison. Link the ordinary ARM simulation objects.
#define PILOT_WITNESS
#define __real_storage storage
#define __real_finishSave finishSave
#define __real_step step
#define __wrap_main main
#include "same.c"

#define main __real_main
#define storage __wrap_storage
#define finishSave __wrap_finishSave
#define step __wrap_step
#include "pilot.c"
#include "itinerary.c"
#include "adventure.c"
