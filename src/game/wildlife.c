#include "roadtime.h"
#include "game.h"
#include "hoofbeat.h"

const AnimalKind kinds[] = {
    [MEADOW_HARE] = {"Meadow hare", "The lane into Brindlewick and the grass by Ivi's pear tree.",
                     "A hare beats the ground with its heels to test the heat. A warm patch means "
                     "a buried lamp. The village grew up over a warren.",
                     FIELD, 1, .21f, 4.6f, 3.7f},
    [FOLD_LAMB] = {"Cloud lamb",
                   "The pasture behind Len, near the south end of Brindlewick bridge.",
                   "A lamb's first fleece is pale as moonlight. The bells are tuned in threes so "
                   "Len can tell which voice is missing.",
                   FIELD, 2, .31f, 2.6f, 1.5f},
    [WIND_FAWN] = {"Reed fawn", "Look along the trail above the mill in Windmere. Approach slowly.",
                   "A young sunhart sheds one fork of its antlers each winter. The hollow tips "
                   "make fine whistles. The post runners wear them for luck.",
                   WINDMERE, 4, .38f, 5.29f, 5.3f},
    [BARLEY_GOOSE] = {"Barley goose", "Look for a family near the barn south of Gannet Farm.",
                      "They put one foot to the ground to feel the coming rain. A pair of barley "
                      "geese can warn a farmer before the sky darkens.",
                      FIELD, 1, .298f, 3.52f, 4.1f},
    [LOCKET_OWL] = {"Locket owl", "Look for a perch with a blue band by the house in Willowwood.",
                    "By day the owl watches from the same rail. At night it hunts by ear, "
                    "following the clicks of beetles in the bark.",
                    FIELD, 2, .229f, 4.83f, 4.2f},
    [FLINT_IBEX] = {"Flint ibex",
                    "Climb to the Meridian or the high door. Check the grass below the stone.",
                    "Those horns are hollow. Wind makes each pair sing in a different key. Listen "
                    "for the high note of a kid behind its mother.",
                    FIELD, 4, .385f, 5.32f, 5.6f},
    [KETTLE_CRAB] = {"Kettle crab",
                     "Look beside the bells on the Stitch, the narrow path across the salt pools. "
                     "Walk softly and listen for a clinking lid.",
                     "They trade pots as they grow. One empty pot can set a whole beach moving. "
                     "Tap the lid twice and one might answer.",
                     FIELD, 8, .42f, 3.53f, 4.03f},
    [SKIMMER] = {"River kite", "The western bank of Bellwater, close to the timber bridge.",
                 "A kite can stop in midair. When the waterwheel turns backwards, so does the "
                 "little fish snatcher. Nobody knows why.",
                 BELLWATER, 8, .24f, 4.64f, 3.9f},
};

static const Chapter guide[] = {
    {1,
     {0, WILD_TARGET, "Sketch a meadow hare"},
     "Ivi's patients miss the sound of the woods. Draw them a book of animals. Face one from a few "
     "steps away. Stand still and hold L1.",
     "Look along the south lane or in the grass north of the bell in Brindlewick. Hold L1 to "
     "make a sketch."},
    {2,
     {0, WILD_TARGET, "Sketch a cloud lamb"},
     "Ivi lent a lock of fleece for the binding. The book needs a picture of its owner.",
     "Look behind Len in Brindlewick, just west of the bridge. Hold L1 while facing a lamb."},
    {4,
     {0, WILD_TARGET, "Sketch a reed fawn"},
     "How can a sunhart walk on dry leaves without making a sound? The children want to see its "
     "feet.",
     "Take the west road to Windmere. Go uphill past the mill and face a fawn from a few steps "
     "away. Stand still and hold L1."},
    {8,
     {0, WILD_TARGET, "Sketch a river kite"},
     "One page left. Ivi has a feather as blue as the river at Bellwater. What could the rest of "
     "the bird look like?",
     "Go east from Brindlewick to Bellwater. Look upstream from the west end of the bridge. Hold "
     "L1 near the blue birds."},
    {16,
     {0, HEALER, "Show the book to Ivi"},
     "Four animals, four pages. Even the tiny river kite stayed still for a moment.",
     "Meet Ivi west of the road in Brindlewick. The healer wears flowers."},
    {0,
     {0, -1, "Quiet step learned"},
     "Ivi pinned the pages above the beds. Now the children take turns telling stories about the "
     "four animals.",
     "Hold L1 before wild enemies spot you. They'll only notice you at close range. Open "
     "Skills and press X to read your book."},
};

int unseenKind(const Save *p) {
    for (int i = 0; i < IVI_PAGES; i++)
        if (!(p->sketches & kinds[i].stamp))
            return i;
    return IVI_PAGES;
}
const Chapter *pages(const Save *p) {
    return &guide[unseenKind(p) + p->softStep];
}

static float randomUnit(Animal *a) {
    a->seed = a->seed * 1664525u + 1013904223u;
    return (a->seed >> 8) * (1.f / 16777216);
}
static bool freeOfFlock(const Wildlife *w, Point at, int n, float r) {
    for (int k = 0; k < w->count; k++) {
        if (k == n)
            continue;
        Point near = w->animal[k].at;
        float space = r + kinds[homeOf(w, k)->kind].radius;
        if (homeOf(w, n)->kind == BARLEY_GOOSE && homeOf(w, k)->kind == BARLEY_GOOSE)
            space = 1.16f;
        if (dist(near.x - at.x, near.z - at.z) < space)
            return false;
    }
    return true;
}

static void choose(Game *g, int n, bool flee) {
    const Habitat *h = homeOf(&g->wild, n);
    const AnimalKind *kind = kinds + h->kind;
    Animal *a = g->wild.animal + n;
    float best = -10000;
    a->aim = a->at;
    for (int attempt = 0; attempt < 8; attempt++) {
        float dir = randomUnit(a) * 2 * PI;
        float length = (flee ? 2.55f : .45f) + randomUnit(a) * (flee ? 2.1f : 1.9f);
        Point to = {a->at.x + length * sinf(dir), a->at.z + length * cosf(dir)};
        float origin = dist(to.x - h->den.x, to.z - h->den.z);
        float away = dist(g->p.x - to.x, g->p.z - to.z);
        if (origin > (flee ? 7.1f : 3.3f) || away < 1.3f ||
            solid(h->area, to.x, to.z, kind->radius) ||
            occupied(g, h->area, to.x, to.z, kind->radius) ||
            !clear(h->area, a->at.x, a->at.z, to.x, to.z) ||
            !freeOfFlock(&g->wild, to, n, kind->radius))
            continue;
        float score = (flee ? away : randomUnit(a) * 2) - origin * (flee ? .29f : .43f + 1.2f * g->skies.shake); // A rumble sends them home
        if (!flee && h->kind >= IVI_PAGES) {
            if (g->wild.chorus && g->wild.call == h->kind)
                score -= fabsf(away - 2.88f) * 2.7f;
            else if (h->kind == BARLEY_GOOSE) {
                // The gosling keeps the adult in sight. Before a shower
                // the family files south to the shelter of the barn.
                for (int i = 0; i < g->wild.count; i++) {
                    const Habitat *member = homeOf(&g->wild, i);
                    if (member->kind == h->kind && member->size > h->size) {
                        Point leader = g->wild.animal[i].at;
                        score -= .83f * fabsf(dist(to.x - leader.x, to.z - leader.z) - 1.28f);
                        break;
                    }
                }
                score -= (to.z - h->den.z) * weatherAt(&g->p).cloud;
            } else if (h->kind == KETTLE_CRAB) {
                // The damp rim has food. In rain the animals climb out
                // as the brine washes in. Avoid steep bends at the bank.
                float wet = weatherAt(&g->p).cloud;
                float y = ground(to.x, to.z);
                score -= .81f * fabsf(y - (BRINE_LEVEL + .9f + wet * 1.8f));
            } else if (h->kind == FLINT_IBEX) {
                float rise = ground(to.x, to.z) - ground(a->at.x, a->at.z);
                score += clamp(rise, -.48f, .48f) * (localMinute(&g->p) < 720 ? 1.42f : -.61f);
            }
        }
        if (score > best) {
            a->aim = to;
            best = score;
        }
    }
    a->pause = 0;
    a->rethink = 36;
    a->flee = flee ? 53 : 0;
}

static void wander(Game *g, int n, bool alarm, float d) {
    const Habitat *h = homeOf(&g->wild, n);
    const AnimalKind *kind = kinds + h->kind;
    Animal *a = g->wild.animal + n;
    bool bird = h->kind == SKIMMER;
    if (a->rethink)
        --a->rethink;
    if (a->flee)
        --a->flee;
    bool answering = g->wild.chorus && h->kind == g->wild.call && d < 14;
    if (answering && !a->rethink && d > 3.48f && !g->attack) {
        choose(g, n, false);
    } else if (!a->rethink && (d < 1.15f || (alarm && !answering && d < kind->shy * (1 - .4f * weatherAt(&g->p).fog) * (fedOn(&g->p, BLUE_TROUT) ? .6f : 1)))) {
        choose(g, n, true);
        if (bird && !g->sound)
            g->sound = BIRD;
    }
    if (h->kind == BARLEY_GOOSE || h->kind == FLINT_IBEX || h->kind == FOLD_LAMB ||
        h->kind == WIND_FAWN) {
        float eat = (!answering && a->pause > 29 && a->pause < 142 && !a->flee) ? 1 : 0;
        a->forage += clamp(eat - a->forage, -.078f, .035f);
    }
    if (h->kind == KETTLE_CRAB) {
        float shy = !answering && (a->flee > 18 || d < 1.46f);
        a->forage += clamp(shy - a->forage, -.049f, .12f);
        if (answering && a->pause > 0) {
            float look = atan2f(g->p.x - a->at.x, g->p.z - a->at.z);
            a->face += clamp(remainderf(look - a->face, 2 * PI), -.14f, .14f);
        }
    }
    if (bird)
        a->lift += clamp((a->flee ? 2.95f : 1.26f) - a->lift, -.038f, .083f);
    a->pace *= .82f;
    if (a->pause) {
        if (!--a->pause)
            choose(g, n, false);
        return;
    }
    float dx = a->aim.x - a->at.x, dz = a->aim.z - a->at.z;
    float length = dist(dx, dz);
    if (length > .07f) {
        float speed = kind->speed * (a->flee ? 1 : bird ? .65f : .276f);
        float fraction = fminf(speed * DT / length, 1);
        bool crab = h->kind == KETTLE_CRAB;
        float side = 1;
        if (crab) {
            float turn = remainderf(atan2f(dx, dz) - PI * .5f - a->face, 2 * PI);
            if (fabsf(turn) > PI * .5f) {
                side = -1;
                turn -= copysignf(PI, turn);
            }
            a->face = remainderf(a->face + clamp(turn, -.159f, .159f), 2 * PI);
            if (fabsf(turn) > .38f)
                return;
        }
        Point next = {a->at.x + dx * fraction, a->at.z + dz * fraction};
        if (!solid(h->area, next.x, next.z, kind->radius) &&
            !occupied(g, h->area, next.x, next.z, kind->radius) &&
            freeOfFlock(&g->wild, next, n, kind->radius)) {
            if (!bird && !crab && g->p.outfit == MOSSCLOAK) {
                // Only the last few real steps. Old holes never follow
                // the player onto another survey when a den is evicted.
                Point q = a->prints[0];
                float walked = (q.x - next.x) * (q.x - next.x) + (q.z - next.z) * (q.z - next.z);
                if (!a->trackCount || walked > .31f) {
                    if (walked > 2.25f)
                        a->trackCount = 0;
                    if (a->trackCount < COUNT(a->prints))
                        ++a->trackCount;
                    for (int k = a->trackCount - 1; k > 0; --k)
                        a->prints[k] = a->prints[k - 1];
                    a->prints[0] = a->at;
                }
            } else if (a->trackCount)
                a->trackCount = 0;
            a->at = next;
            if (crab) {
                a->phase =
                    remainderf(a->phase + side * fraction * length * PI / (.31f * h->size), 2 * PI);
                a->pace += .18f;
                return;
            }

            a->face = remainderf(
                a->face + clamp(remainderf(atan2f(dx, dz) - a->face, 2 * PI), -.19f, .19f), 2 * PI);
            a->pace += .18f * speed / kind->speed;
            if (h->kind == WIND_FAWN || h->kind == FOLD_LAMB || h->kind == FLINT_IBEX) {
                StepKind feet = h->kind == WIND_FAWN   ? HART_STEP
                                : h->kind == FOLD_LAMB ? EWE_STEP
                                                       : IBEX_STEP;
                a->phase = nextStride(a->phase, fraction * length, h->size * legScale(feet),
                                      beastSpeed(h->kind, a->pace, h->size));
            } else if (h->kind == MEADOW_HARE)
                a->phase = nextBound(a->phase, fraction * length, h->size, kind->speed * a->pace);
            else
                a->phase = fmodf(a->phase + fraction * length * 5.38f, 2 * PI);
            return;
        }
    }
    a->pause = bird ? 14 : 69 + (int)(132 * randomUnit(a));
}

// A locket owl can always be drawn on its perch in daylight. Once
// the woods darken it hunts in a loop and lands on the very same rail.
// A call or a sudden movement can also flush it during the day.
static void hunt(Game *g, const Habitat *h, Animal *a, float d, bool alarm) {
    bool night = roadNight(localMinute(&g->p));
    if (!a->flee) {
        a->forage += clamp((night ? 0.f : 1.f) - a->forage, -.057f, .018f);
        a->face = remainderf(a->face + .017f * sinf(g->tick * .0417f), 2 * PI);
        if (a->pause)
            a->pause--;
        if (a->pause ||
            !(night || (alarm && d < 4.6f) || (g->wild.chorus && g->wild.call == LOCKET_OWL)))
            return;
        a->flee = 270;
    }
    float arc = (271 - a->flee) * 2 * PI / 270;
    float turn = h->key % 2 ? 1 : -1;
    float s = sinf(arc), c = cosf(arc);
    a->at = (Point){h->den.x + turn * 2.01f * (1 - c), h->den.z + 2.1f * s};
    a->face = atan2f(turn * s, c);
    a->phase = arc;
    a->flight = clamp(fminf(271 - a->flee, a->flee) * .063f, 0, 1);
    a->lift = fmaxf(1.58f, ground(h->den.x, h->den.z) + 1.76f + .87f * (1 - c) + .48f * fabsf(s) -
                               ground(a->at.x, a->at.z));
    a->forage = fmaxf(a->forage - .062f, 0);
    if (!--a->flee) {
        a->at = h->den;
        a->flight = 0;
        a->lift = 1.76f;
        a->pause = 197;
    }
}

void studyWildlife(Game *g, Cmd c) {
    Save *p = &g->p;
    if (!outside(p->area))
        return;
    surveyDens(g);
    Wildlife *w = &g->wild;
    bool drawing = w->progress && (c.held & L) && !g->moving && !g->y;
    int target = -1;
    float near = 1e5f;
    if (w->chorus)
        w->chorus--;
    bool response = w->answer && !--w->answer;
    float heard = 25.f;
    int voice = -1;
    bool loud = !wildFriend(p) &&
                (g->attack || g->dodge ||
                 (g->moving && !(c.held & L) && (p->riding || p->outfit != MOSSCLOAK)));
    for (int i = 0; i < w->count; i++) {
        const Habitat *h = homeOf(w, i);
        Animal *a = g->wild.animal + i;
        float dx = a->at.x - p->x, dz = a->at.z - p->z, d = dist(dx, dz);
        if (d > 38)
            continue;
        if (h->kind >= IVI_PAGES && d < heard &&
            (response ? w->call == h->kind
                      : ((g->tick + 137 * h->key) % 843 == 0 && !w->chorus &&
                         (h->kind != LOCKET_OWL || roadNight(localMinute(p)))))) {
            heard = d;
            voice = h->kind;
        }
        if (fieldPin(g) == h->kind && sketched(p, h->kind) && d < 6 &&
            clear(p->area, p->x, p->z, a->at.x, a->at.z)) {
            g->pin = 0;
            note(g, kinds[h->kind].name);
        }
        if (h->kind == KETTLE_CRAB) {
            float ring = (w->call == KETTLE_CRAB && w->chorus > 136 && w->chorus < 190 && d < 19);
            a->flight += clamp(ring - a->flight, -.09f, .14f);
        }
        if (drawing && w->subject == i) {
            a->forage = fmaxf(a->forage - .055f, 0);
            a->pace *= .78f;
            {
                float angle = atan2f(-dx, -dz) + (h->kind == SKIMMER      ? .69f
                                                  : h->kind == LOCKET_OWL ? .058f
                                                                          : .46f);
                a->face += clamp(remainderf(angle - a->face, 2 * PI), -.115f, .115f);
            }
        } else if (h->kind == LOCKET_OWL)
            hunt(g, h, a, d, loud);
        else
            wander(g, i, loud, d);
        if (d < 11 && d > .7f && (g->tick & 3) == (i & 3) &&
            !(p->observations[h->kind] & ACTION_NOTED) && !g->fight.conflict &&
            dx * sinf(p->yaw) + dz * cosf(p->yaw) > d * .818f)
            sighting(g, i, false);
        if (d > 8.6f || d < .65f || (drawing && w->subject != i) ||
            g->fight.conflict || p->riding || g->attack)
            continue;
        if (sketched(p, h->kind) && !(drawing && w->progress == SKETCH_TIME) && !wantsPortrait(p, h->kind))
            continue;
        float dot = (dx * sinf(p->yaw) + dz * cosf(p->yaw)) / d;
        float score = d * (2 - dot);
        if (fieldPin(g) == h->kind)
            score *= .38f;
        if (score < near && dot > .736f && clear(p->area, p->x, p->z, a->at.x, a->at.z)) {
            near = score;
            target = i;
        }
    }
    if (voice >= 0 && !g->sound && !g->fight.conflict) {
        w->range = heard;
        g->sound = GOOSE_CALL + voice - IVI_PAGES;
        if (response)
            note(g, voice == BARLEY_GOOSE  ? "The family calls back!"
                    : voice == KETTLE_CRAB ? "Two taps among the pots!"
                    : voice == LOCKET_OWL  ? "A voice from the tree!"
                                           : "A whistle from the rocks!");
    } else if (response && voice < 0)
        note(g, "Only the wind answers");
    if (w->subject != target || g->moving || g->y || !(c.held & L))
        w->progress = 0;
    w->subject = target;
    if (target < 0 || g->moving || g->y || !(c.held & L))
        return;
    if (w->progress == SKETCH_TIME)
        return;
    if (!w->progress)
        g->notice = 0;
    if (++w->progress == SKETCH_TIME) {
        int species = homeOf(w, target)->kind;
        // A second drawing belongs to Ivi. Leave the first sketch,
        // its field notes, practice, experience and personal pin alone.
        if (sketched(p, species)) {
            deliverPortrait(g, species);
            return;
        }
        const AnimalKind *k = &kinds[species];
        sighting(g, target, true);
        if (species < IVI_PAGES)
            p->sketches |= k->stamp;
        else
            p->hillside |= k->stamp;
        if (fieldPin(g) == species)
            g->pin = 0;
        if (species == KETTLE_CRAB)
            suggestQuest(g, Q_POTS);

        gainExperience(p, 8);
        train(g, EXPLORING, 6);
        char line[80];
        if (species >= IVI_PAGES && !p->nightlight)
            snprintf(line, sizeof line, "%s drawn!   Y at Ivi's for Tor", k->name);
        else
            snprintf(line, sizeof line, "%s drawn!   Skills / X   Bestiary", k->name);
        note(g, line);
        g->save = 1;
        g->sound = CHIME;
    }
}
