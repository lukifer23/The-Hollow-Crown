#include "compass.h"
#include "earnings.h"

static const Chapter watch[] = {
    {CUT_MARK,
     {0, COACH_TARGET, "Land the third sword cut"},
     "Fen learned to fight on this roof. His teacher is an owl made of ticking brass and old "
     "pillows. She insists on being called Captain.",
     "Equip Sunsteel and hold X for three swings within three meters of Captain Clack. Her padded "
     "wings can't hurt you."},
    {GUARD_MARK,
     {0, COACH_TARGET, "Block or dodge a wing"},
     "The Captain swings a padded wing. A line of stitches reads 'Try again' on the inside of her "
     "glove.",
     "Step close. Watch for the gold bar. Hold L1 as it fills or use B to dodge as she "
     "swings."},
    {AIM_MARK,
     {0, COACH_TARGET, "Bow shot from 5 m away"},
     "The children painted a bull's-eye on the Captain. She keeps polishing the brass around it.",
     "Stand outside the wide gold circle. Face the Captain and press R2 to shoot an arrow."},
    {SPARK_MARK,
     {0, COACH_TARGET, "Land a spark spell"},
     "The last test was Pip's idea. The Captain runs on sparks and hasn't had a proper charge for "
     "years.",
     "Point the camera toward the Captain and press R1. The staff needs mana. Wait for the "
     "blue bar to refill."},
    {0,
     {0, HOURGLASS, "Try a timed rematch"},
     "A feather falls from the Captain's cap. It's made of gold foil, with a tiny outline of your "
     "face pressed into it.",
     "Turn the west hourglass. Finish a rematch to learn Sunwheel. Beat the east drum to "
     "challenge three clockwork acts in the Tin Parade."}};
static const Chapter gearFirst = {ARMED,
                                  {0, SMITH, "Ask Talla for equipment"},
                                  "Fen says the best teacher in Brindlewick is an owl. Talla keeps "
                                  "the equipment you'll need to meet her.",
                                  "Ask Talla at the anvil just east of the village bell."};

static const Chapter *exercise(int marks) {
    const Chapter *c = watch;
    while (marks & c->condition)
        ++c;
    return c;
}
const Chapter *watchChapter(const Save *p) {
    return p->weapon ? exercise(p->badges) : &gearFirst;
}
int nextExercise(const Game *g) {
    return exercise(g->bout.running ? g->bout.marks : g->p.badges)->condition;
}
const char *exerciseHint(const Game *g) {
    if (g->bout.remembers)
        return g->bout.rail ? "Stay at the rail. Call with L1, X, R1 and R2, a moment before you'd do it yourself."
                            : "Guard late with L1, or roll. Then use something she isn't watching for. X, R1 and R2 all count.";
    if (!g->bout.running && rivalReady(&g->p) && !stoodUp(&g->p))
        return "It's on the stand by the west rail. She keeps whatever worked last, so never do the same thing twice.";
    if (g->bout.running && nextExercise(g) == GUARD_MARK)
        return "Tap L1 just as the wing reaches you. Press X as soon as you block.";
    return exercise(g->bout.running ? g->bout.marks : g->p.badges)->hint;
}

const Task *watchTask(const Game *g, int quest) {
    static const Task down = {0, WATCH_EXIT, "Take the south stairs"};
    static const Task up = {0, WATCH_DOOR, "Climb to the High Watch"};
    static const Task feathers = {0, COACH_TARGET, "Six feathers off her cap"};
    static const Task calling = {0, COACH_TARGET, "Call Tick's moves"};
    static const Task cap = {0, BEST_CAP, "The Captain's best cap"};
    static const Task counter = {0, COACH_TARGET, "Perfect guard, then X"};
    const Save *p = &g->p;
    if (p->area == TRAINING) {
        if (quest != Q_FEN)
            return &down;
        if (g->bout.remembers)
            return g->bout.rail ? &calling : &feathers;
        if (!g->bout.running && rivalReady(p) && !stoodUp(p))
            return &cap;
        if (g->bout.running) {
            const Chapter *c = exercise(g->bout.marks);
            return c->condition == GUARD_MARK ? &counter : &c->task;
        }
        return &watchChapter(p)->task;
    }
    if (p->area != FIELD)
        return roadTo(p->area, FIELD);
    return p->weapon ? &up : &gearFirst.task;
}

void resetCoach(Game *g) {
    g->bout = (Bout){0};
    g->parade = (Parade){0};
    for (int n = BOLT; n <= ROOK; ++n)
        g->enemy[n] = (Enemy){0};
    const Encounter *home = encounters + CAPTAIN;
    g->enemy[CAPTAIN] = (Enemy){.hp = 1, .x = home->x, .z = home->z, .yaw = PI, .wait = 34};
}
void visitWatch(Game *g, int site) {
    Save *p = &g->p;
    if (site == WATCH_DOOR) {
        if (workSlot(g) != HUNT || heldJob(p, HUNT) != ROOK_CALL)
            trackQuest(g, Q_FEN);
        if (!p->weapon) {
            note(g, "Ask Talla for equipment first");
            return;
        }
        enter(g, TRAINING, 0, -5.63f);
        note(g, "Captain Clack   /   Safe to practice");
    } else if (site == WATCH_EXIT) {
        enter(g, FIELD, 17, 11.6f);
        note(g, "Brindlewick");
    } else if (p->badges != GRADUATED) {
        trackQuest(g, Q_FEN);
        note(g, "Earn four feathers to race the clock");
    } else if (g->bout.running) {
        g->bout = (Bout){0};
        note(g, "Rematch ended");
    } else {
        trackQuest(g, Q_FEN);
        resetCoach(g);
        g->fight = (Fight){.focus = CAPTAIN};
        g->mana = g->energy = 100;
        g->attack = g->cool = g->dodge = g->shield = 0;
        g->bout.running = true;
        g->p.yaw = g->face = atan2f(-p->x, g->enemy[CAPTAIN].z - p->z);
        note(g, "Timed rematch   /   Four feathers");
        g->sound = BELL;
    }
}

void onLesson(Game *g, int mark) {
    Save *p = &g->p;
    Bout *b = &g->bout;
    int *marks = b->running ? &b->marks : &p->badges;
    if (!mark || (*marks & mark))
        return;
    *marks |= mark;
    g->sound = CHIME;
    int skill = mark == CUT_MARK     ? BLADES
                : mark == GUARD_MARK ? DEFENSE
                : mark == AIM_MARK   ? ARCHERY
                                     : SORCERY;
    if (!b->running) {
        train(g, skill, 5);
        g->save = 1;
    }
    if (*marks != GRADUATED) {
        note(g, mark == CUT_MARK     ? "Feather earned   /   Sunfall"
                : mark == GUARD_MARK ? "Feather earned   /   Guard"
                : mark == AIM_MARK   ? "Feather earned   /   Archery"
                                     : "Feather earned   /   Magic");
        g->notice = 87;
        return;
    }
    g->sound = BELL;
    if (!b->running) {
        int beforeXP = p->xp, beforeGold = p->gold;
        giveCoins(g, 12);
        gainExperience(p, 30);
        earnedOutfit(g, FEATHER_MAIL);
        earningsNote(g, "Feather Guard!", beforeXP, beforeGold);
        return;
    }
    // The first full four-part rematch teaches the Captain's turning cut.
    if (rank(p, BLADES) < 2)
        train(g, BLADES, nextRank(1) - p->blades);
    int ticks = b->ticks;
    bool best = !p->bestBout || p->bestBout > ticks;
    if (best && ticks > 0) {
        p->bestBout = ticks;
        g->save = 1;
    }
    b->running = false;
    char line[72];
    snprintf(line, sizeof line, "%s   %.2f s", best ? "New record!" : "Rematch complete",
             ticks * DT);
    note(g, line);
}

// The Captain stays on the brass hinge in the center of the gold ring.
// Wind, aim lock, shield timing and the physical reach use the combat rules.
void coaching(Game *g) {
    Enemy *e = &g->enemy[CAPTAIN];
    const Species *s = species + BRASS_OWL;
    if (g->bout.remembers) {
        rivalTick(g);
        return;
    }
    if (g->bout.running && g->bout.ticks < 359999)
        ++g->bout.ticks;
    if (e->flash)
        --e->flash;
    if (e->stun) {
        --e->stun;
        return;
    }
    float x = g->p.x - e->x, z = g->p.z - e->z, d = dist(x, z);
    if (!e->wind) {
        float target = atan2f(x, z);
        e->yaw =
            remainderf(e->yaw + clamp(remainderf(target - e->yaw, 2 * PI), -.106f, .106f), 2 * PI);
        if (e->wait)
            --e->wait;
        if (!e->wait && d < s->reach) {
            g->bout.evaded = false;
            e->wind = s->windup + (g->opt.mode == 0 ? 12 : 0);
            e->aim = e->yaw;
            e->state = WARNING;
            g->sound = RUSTLE;
        }
        return;
    }
    if (e->wind > s->windup - 14)
        e->yaw = e->aim = atan2f(x, z);
    bool hit = d <= s->reach && x * sinf(e->aim) + z * cosf(e->aim) > d * .26f;
    // The natural backstep takes you out of reach. Remember a timely
    // dodge starting in the arc even when the glove no longer touches.
    if (e->wind <= EVADE_TICKS && g->dodge && hit)
        g->bout.evaded = true;
    if (--e->wind)
        return;
    e->state = RECOVER;
    e->wait = s->rest;
    ++e->attacks;
    g->sound = SWEEP;
    if (hit)
        hurt(g, CAPTAIN, false);
    else if (g->bout.evaded && !g->bout.running)
        onLesson(g, GUARD_MARK);
}
