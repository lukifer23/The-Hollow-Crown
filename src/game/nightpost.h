#pragma once

// The destinations in the first six letters are permanent. The little
// circles of light, perches and brass birds belong to just this flight.
enum { MAIL_STOPS = 6, MAIL_SPANS = 5, MAIL_LAMPS = 3 };
enum {
    NIGHT_ASKED = 1,
    MAIL_COUNT = 2,        // Up to six signed-for replies
    MAIL_FLOWN = 16,       // One bit per leg taken in the dark
    MAIL_ESCORT = 1024,    // Which escorts the traveler defended
    MAIL_WROTE = 1 << 16,  // Signed the log at the far end
    MAIL_FOUND = 1 << 17,  // They found us
    MAIL_CLEAR = 1 << 18,  // One unbroken escort
    MAIL_ALL = (1 << MAIL_STOPS) - 1,
    NIGHT_MASK = (MAIL_CLEAR << 1) - 1
};
enum NightStage {
    NIGHT_OFF, NIGHT_PLAN, NIGHT_FLY, NIGHT_RELAY, NIGHT_SIGNAL, NIGHT_PERCH,
    NIGHT_FIGHT, NIGHT_LETTER, NIGHT_LOG, NIGHT_SIGN, NIGHT_MORNING,
    NIGHT_READ, NIGHT_RETRY
};
enum { LOW_SWEEP, LANTERN_DIVE, HOOK_LEFT, HOOK_RIGHT, BRASS_FEINT };
enum { DARK_ARCH, LIGHT_OUT };
enum { DEFLECT_TICKS = 36, DEFLECT_REST = 40, BOLT_TICKS = 38, HAWK_LIFT = 14 };
#define MAIL_TOP 34.f
#define MAIL_BOTTOM 6.f
typedef struct {
    enum NightStage stage;
    int stop, age, span, guard, strike, move, passed, hurt, fire, flame;
    int fault, message, seen, page, hood[MAIL_LAMPS], lamp, chain;
    bool relay, defend, replay, help, hit, braced, found;
} NightRun;

typedef struct {
    int letter, dragon;
    const char *place, *reply, *received, *trace;
    signed char x[MAIL_SPANS], y[MAIL_SPANS];
    int hood[MAIL_LAMPS], link[MAIL_LAMPS];
} MailLeg;
extern const MailLeg mailLegs[MAIL_STOPS];
