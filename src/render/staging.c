#include "render.h"
#include "memories.h"
#include <stdlib.h>

enum { FACES = 320 }; // One for each number that figure() is given

// Keep the width of a face in the clear too. The restored lantern by
// the bell is scenery, so the walkable point test alone cannot see it.
static bool clearPortrait(const Game *g, Site actor, float x, float z) {
    for (int i=0; i<8; ++i) {
        float f=i/8.f, u=x+f*(actor.x-x), v=z+f*(actor.z-z);
        if (actor.area==FIELD && (g->p.flags & BEACON) && dist(u+1.4f,v)<.67f)
            return false;
        if (cameraBlocked(actor.area,u,v,1.52f))
            return false;
    }
    return true;
}

// Place the camera on open ground on the speaker's side of the conversation.
// A short arc of alternate views handles conversations against a wall.
// Some people stand back from where you talk to them, behind a counter or up a step
float behindCounter(int site, float z) {
    switch (site) {
    case HETTIE:
        return 7.8f;
    case BRAM:
        return 5.4f;
    case FIG:
        return 7.7f;
    case MARRAM:
        return -9.6f;
    case BOOM:
        return -5.2f;
    case QUILL:
        return QUILL_DESK_Z;
    case POSY:
        return -12.2f;
    case BETTANY:
        return -5.2f;
    case DILLY:
        return 2.9f;
    case TOR_SITE:
        return 3.9f;
    case TIBB:
    case MABEL:
        return 1.9f;
    case COBB:
        return 1.7f;
    default:
        return z;
    }
}
// Whatever there is to watch in the eight rooms in parlor.h, without your own
// back in the way. The view comes round behind you again as soon as it's your turn.
static bool from(V at, V to) {
    eye = at;
    yaw = atan2f(to.x - at.x, to.z - at.z);
    pitch = atan2f(at.y - to.y, dist(to.x - at.x, to.z - at.z));
    return true;
}
static bool parlorCamera(const Game *g) {
    const Call *c = &g->call;
    if (g->page == PLAY && g->p.area == MILL_ROOM && c->clock)
        return from((V){1.5f, 1.9f, -2.2f}, (V){3.9f, 1.05f, -.7f});
    if (g->page == PLAY && g->p.area == BUCKET_ROOM && (c->stage == SHOWING || c->stage == SWAPPING))
        return from((V){0, 2.7f, -1}, (V){0, 1, 2.4f});
    if (g->page != TALK)
        return false;
    if (g->dialog >= MOONCAKE && g->dialog < MOONCAKE + CAKES) {
        float x = sites[g->dialog].x;
        return from((V){x + .12f, 1.95f, 1.42f}, (V){x, .95f, 2.05f});
    }
    if (g->dialog >= DYE_VAT && g->dialog < DYE_VAT + VATS) // Who got what they asked for, and who is next
        return from((V){2.1f, 1.75f, -.5f}, (V){4.95f, .62f, -.6f});
    if (g->dialog == PARLOR_AGAIN + 5)
        return from((V){.9f, 1.95f, -.95f}, (V){0, .75f, .5f});
    if (g->dialog >= BUCKET && g->dialog < BUCKET + PAILS)
        return from((V){sites[g->dialog].x * .5f, 1.95f, .75f}, (V){sites[g->dialog].x, .55f, 2.4f});
    return false;
}
// Where everybody is, so that you can see whoever's talking, wherever you've
// come up to them from. It's from the last time they were drawn, which is one
// frame ago, and it doesn't matter if they were behind you.
static struct {
    V at;
    int area, tick;
    bool small;
} faces[FACES];
void noteFace(const Game *g, int who, V at, bool small) {
    if ((unsigned)who < FACES)
        faces[who].at = at, faces[who].area = g->p.area + 1, faces[who].tick = g->tick, faces[who].small = small;
}
bool faceToFace(const Game *g) {
    if (g->page != TALK || !hasFolkPage(g->dialog))
        return false;
    const Site s = liveSite(g, g->dialog);
    int who = -1;
    float best = 3.6f; // The other side of a counter
    for (int i = 0; i < FACES; i++)
        if (faces[i].area == s.area + 1 && abs(g->tick - faces[i].tick) < 30 && dist(faces[i].at.x - s.x, faces[i].at.z - s.z) < best)
            who = i, best = dist(faces[i].at.x - s.x, faces[i].at.z - s.z);
    if (who < 0)
        return false;
    const V at = faces[who].at;
    const bool mole = g->dialog == VELVET_MOLE;
    const float to = atan2f(at.x - g->p.x, at.z - g->p.z);
    const float high = mole ? .886f : faces[who].small ? 1.24f : 1.62f;
    static const float turn[] = {.5f, -.5f, .26f, -.26f, .8f, -.8f, 0, 1.2f, -1.2f}, far[] = {2.3f, 1.9f, 1.55f};
    for (int k = 0; k < (int)COUNT(far); k++)
        for (int i = 0; i < (int)COUNT(turn); i++) {
            const float a = to + turn[i], x = at.x - far[k] * sinf(a), z = at.z - far[k] * cosf(a);
            bool clear = true;
            for (int n = 0; n < 7 && clear; n++) // As far as the end of their nose
                clear = !cameraBlocked(s.area, x + n * .1f * (at.x - x), z + n * .1f * (at.z - z), 1.5f);
            if (!clear)
                continue;
            eye = (V){x, at.y + high, z};
            yaw = a;
            pitch = mole ? atanf(.301f / far[k]) + .182f : .2f;
            return true;
        }
    return false;
}
bool portraitCamera(const Game *g) {
    if (g->page == HAUL_PAGE && g->haul.mode == GOOSE_GUESTS)
        return from((V){BREAKFAST_X, 2.14f, BREAKFAST_Z + 4.26f},
                    (V){BREAKFAST_X, .268f, BREAKFAST_Z});
    if (g->page == TALK && g->dialog == OSIER_SHELF)
        return from((V){-8.51f, 1.585f, -5.2f}, (V){-11.15f, .47f, -5.2f});
    if (g->page == TALK && g->dialog == CELLAR_CASK)
        return from((V){4.46f, 2.81f, 9.33f}, (V){7.9f, .78f, 10.2f});
    if (g->page == TALK && g->dialog >= TIDE_LIFT && g->dialog < TIDE_LIFT + LIFTS) {
        // Look at the object where it has come to rest. Go round the
        // traveler's shoulder if the cat has refused to budge.
        if (g->dialog - TIDE_LIFT < drySteps(g))
            return from((V){.67f, 2.26f, -1.63f}, (V){2.6f, 1.10f, -.6f});
        if (g->dialog == TIDE_LIFT + 1)
            return from((V){3.57f, 1.68f, g->p.z < 1.6f ? 2.85f : .35f}, (V){4.6f, .28f, 1.6f});
        return from((V){g->p.x < 0 ? 1.12f : -1.12f, .88f, 2.95f}, (V){0, .22f, 3.75f});
    }
    if (roostCamera(g) || partyCamera(g))
        return true;
    if (g->page == CART_BOOK) {
        cartCamera(g);
        return true;
    }
    if (g->page == CABLE) {
        cableCamera(g);
        return true;
    }
    if (g->page == TALK && g->dialog == SHOW_JUDGE) { // Round the tent pole, and down a bit for the small ones
        const Site *s = sites + SHOW_JUDGE;
        int who = judgeToday(&g->p);
        float low = who == 3 ? .22f : who == 5 ? .42f : 0;
        eye = (V){s->x + .95f, ground(s->x, s->z) + 1.62f - low, s->z - 1.35f};
        yaw = -.613f;
        pitch = .2f;
        return true;
    }
    if (g->page == TALK && (g->dialog == NOUGHT || g->dialog == LAST_STAR || g->dialog == SNEEZY_BUCKET || g->dialog == RUNAWAY + CHASES - 1)) {
        bool keeper = g->dialog == NOUGHT, bucket = g->dialog == SNEEZY_BUCKET;
        Point s = g->dialog == LAST_STAR ? (Point){isleRocks[7].x, isleRocks[7].z} : bucket ? (Point){isleRocks[2].x, isleRocks[2].z} : (Point){sites[g->dialog].x, sites[g->dialog].z};
        float viewing = atan2f(s.x - g->p.x, s.z - g->p.z), r = keeper ? 1.95f : bucket ? 2.2f : 1.75f;
        for (int i = 0; i < 6; i++) { // Over a shoulder, whichever has more room
            float a = viewing + (i % 2 ? -1 : 1) * (.62f + .3f * (i / 2)), x = s.x - r * sinf(a), z = s.z - r * cosf(a);
            if (isleSolid(x, z, .25f, 1.4f) && i < 5)
                continue;
            eye = (V){x, keeper ? 1.5f : bucket ? 1.7f : g->dialog == LAST_STAR ? 1.3f : 1.1f, z};
            yaw = a;
            pitch = keeper ? .33f : .35f;
            return true;
        }
    }
    bool ringing = g->page == PLAY && g->tern.call > 1 && !g->opt.firstPerson;
    if (ringing || (g->page == TALK && g->dialog >= SALT_ROOST && g->dialog <= LOFT_BEACON)) {
        const Site *s = sites + (ringing ? REED_BEACON + g->tern.leg : g->dialog);
        float viewing = atan2f(s->x - g->p.x, s->z - g->p.z);
        for (int i = 0; i < 3; i++) {
            float a = viewing + (i == 2 ? 0.f : i == 0 ? .48f : -.48f);
            float radius = ringing ? 3.08f : 2.14f;
            float x = s->x - radius * sinf(a), z = s->z - radius * cosf(a);
            if (cameraBlocked(FIELD, x, z, 1.85f) || !clearPortrait(g, *s, x, z))
                continue;
            yaw = a;
            eye = (V){x, ground(s->x, s->z) + (ringing ? 2.01f : 2.29f), z};
            pitch = ringing ? .132f : .216f;
            return true;
        }
    }
    if (g->page == TALK && g->stories.mode == SALT_TEA) {
        Point b = g->folk[actorIndex(BESS)].at, k = g->folk[actorIndex(KIT)].at;
        eye = (V){(b.x + k.x) * .5f, (ground(b.x, b.z) + ground(k.x, k.z)) * .5f + 1.604f,
                  b.z + 3.45f};
        yaw = PI;
        pitch = .19f;
        return true;
    }
    if (g->page == TALK && g->stories.mode >= TABLE_INVITE) {
        bool seated = g->stories.mode == AT_TABLE;
        eye = seated ? (V){3.165f, 1.989f, -2.35f} : (V){.125f, 1.88f, -2.53f};
        yaw = seated ? 0 : .963f;
        pitch = seated ? .449f : .324f;
        return true;
    }
    if ((g->page == TALK && g->dialog == RIME) || (g->page == AIRMAIL && g->p.area == SPINE)) {
        rimeView(g);
        return true;
    }
    if (g->page == TALK && g->dialog == WARM_PIPE) { // Along the five marks
        eye = (V){-9.3f, 1.5f, -8};
        yaw = -.85f;
        pitch = .38f;
        return true;
    }
    if (g->page == TALK && g->dialog == CITY_CLOCK) { // Up at the face
        eye = (V){0, 3.2f, -6.9f};
        yaw = 0;
        pitch = .06f;
        return true;
    }
    if (g->page == TALK && g->dialog == QUILL) { // Over the desk
        eye = (V){-6.5f, 1.72f, -5.5f};
        yaw = .45f;
        pitch = .2f;
        return true;
    }
    if (g->page == TALK && g->p.area == ROUND_ROOM && (g->dialog == SIXTH_PLACE || g->dialog == QUILL_STAND || g->dialog == BETTANY_STAND || (g->dialog >= PLACE_SEAT && g->dialog < PLACE_SEAT + FIRES))) {
        if (g->dialog == SIXTH_PLACE && (g->p.table & KING_UP)) {
            // Leave headroom as he rises. On a later visit the chair
            // itself has to fit above the dialogue panel.
            if (g->kingRising) {
                // Follow the step, then wait for his face to dissolve
                // before tilting down to the blue fold on the chair.
                float turn = clamp((g->speaking - 20.f) / 134.f, 0, 1);
                turn *= turn * (3 - 2 * turn);
                eye = (V){0, 2.28f, -.47f};
                yaw = PI - .305f * (1 - turn);
                float coat = clamp((g->speaking - 194.f) / 108.f, 0, 1);
                pitch = .538f - .108f * turn + .37f * coat * coat * (3 - 2 * coat);
            } else {
                eye = (V){-.96f, 1.97f, -1.6f};
                yaw = atan2f(.96f, -.76f);
                pitch = 1.06f;
            }
            return true;
        }
        // Nod points from the right foreground. Keep the clerk in shot
        // across the table, clear of the King and the text panel.
        if (g->dialog == PLACE_SEAT + LAMP_SEAT && g->roomVoice == 1 && !(g->p.table & (ANSWERED << 1))) {
            eye = (V){6.35f, 2.32f, 1.76f};
            yaw = -1.74f;
            pitch = .401f;
            return true;
        }
        // From across the table, at whoever is talking
        const Site *s = sites + g->dialog;
        bool standing = g->dialog == QUILL_STAND || g->dialog == BETTANY_STAND;
        float x = standing ? copysignf(7, s->x) : s->x * .7f, z = standing ? -5 : 1 + (s->z - 1) * .7f;
        eye = standing ? (V){s->x * .74f, 1.75f, -2.9f} : (V){x * .12f, 1.98f, 1 + (z - 1) * .12f};
        yaw = atan2f(x - eye.x, z - eye.z);
        pitch = standing ? .24f : .34f;
        // Let Yara finish, then reveal the other people in her answer.
        if (g->dialog == PLACE_SEAT + WING_SEAT && g->roomVoice > 1) {
            float turn = clamp((g->speaking - YARA_FINISHES) / (float)(NOD_OFFERS - 1 - YARA_FINISHES), 0, 1);
            turn = g->opt.steady ? 1 : turn * turn * (3 - 2 * turn);
            eye.x *= 1 - turn;
            eye.y += 1.82f * turn;
            eye.z += (-6.85f - eye.z) * turn;
            yaw *= 1 - turn;
            pitch += .097f * turn;
        }
        return true;
    }
    if (g->page == TALK && g->dialog == RIME_QUAY) {
        eye = (V){-8.2f, 2.9f, -16.2f};
        yaw = atan2f(-14.4f - eye.x, -18.6f - eye.z);
        pitch = .3f;
        return true;
    }
    if (callOf(g->p.area) >= FIRST_PARLOR && callOf(g->p.area) < FIRST_LAKE && parlorCamera(g))
        return true;
    if (osierCamera(g) || snowfairCamera(g) || teapotCamera(g) || seaCamera(g) || playCamera(g) || topsyCamera(g) || umCamera(g) || skyfulCamera(g) || heardCamera(g) || hillCamera(g) || postCamera(g) || warmCamera(g) || kindCamera(g) || windCamera(g))
        return true;
    if (togetherCamera(g))
        return true;
    if (g->page == TALK && (g->dialog == QUAVER || g->dialog == BANDSTAND)) { // With all those chairs behind
        const Site *s = sites + QUAVER;
        float y = surface(FIELD, s->x, s->z);
        bool all = g->dialog == BANDSTAND;
        eye = all ? (V){STAND_X - .6f, y + 2.3f, STAND_Z - 7.4f} : (V){s->x - .9f, y + 1.45f, s->z - 2.3f};
        yaw = all ? .08f : atan2f(s->x + .3f - eye.x, s->z - eye.z);
        pitch = all ? .16f : .2f;
        return true;
    }
    if (g->page == TALK && g->dialog == IZZY_BARR) { // With the weather going on behind
        const Site *s = sites + IZZY_BARR;
        yaw = PI + .5f;
        pitch = .2f;
        eye = (V){s->x - 2.1f * sinf(yaw), surface(FIELD, s->x, s->z) + 1.6f, s->z - 2.1f * cosf(yaw)};
        return true;
    }
    if (g->page == TALK && g->dialog >= YEAR_WHEEL && g->dialog <= YEAR_LAST) { // Whatever it is, and not the back of your head
        const Site *s = sites + g->dialog;
        // How far back, how high, how far down it looks, and how far off to one side
        static const float shot[][4] = {{4.9f, 2.2f, .16f, 0}, {1.5f, 1.4f, .62f, .6f}, {1.5f, 1.6f, .24f, 0}, {1.7f, 1.8f, .34f, 0}, {1.7f, 1.8f, .34f, 0}, {1.8f, 2.1f, .1f, 0}, {.5f, 1.1f, .68f, 0}, {.8f, 1.8f, .74f, 0},
                                        {1.4f, 1.6f, .3f, 0}, {.5f, 2.3f, .68f, 0}, {2.7f, 2.4f, .42f, 0}, {3.6f, 2, .1f, .6f}, {.9f, 1.5f, .42f, 0}, {1.1f, 2.1f, .78f, 0}, {.5f, 2.3f, .68f, 0}, {3.6f, 1.9f, .06f, 0}};
        int k = g->dialog - YEAR_WHEEL;
        _Static_assert(COUNT(shot) == YEAR_LAST - YEAR_WHEEL + 1, "one each");
        eye = (V){s->x + shot[k][3], surface(s->area, s->x, s->z) + shot[k][1], s->z - shot[k][0]};
        yaw = atan2f(-shot[k][3] * .5f, 1 + shot[k][0]);
        pitch = shot[k][2];
        return true;
    }
    if (g->page == TALK && g->dialog == BOTTOM_DRAWER) { // Over the top of your head, and straight down into it
        eye = (V){-4.2f, 2.25f, 3.05f};
        yaw = 0;
        pitch = 1.27f;
        return true;
    }
    if (g->page == TALK && g->dialog == DADS_HAT) { // The hat, and the pond that's still being good
        eye = (V){11.3f, 1.8f, -21.3f};
        yaw = atan2f(13.6f - eye.x, -23.5f - eye.z);
        pitch = .56f;
        return true;
    }
    if (g->page == TALK && g->dialog == SNUG_GUEST && snugCaller(&g->p) >= 0) {
        const Site *s = sites + SNUG_GUEST;
        float h = callerSite(snugCaller(&g->p)) == PIP ? .81f : .97f;
        return from((V){s->x + 1.32f, 1.43f, s->z + 1.83f}, (V){s->x, h, s->z});
    }
    if (g->page == TALK && g->dialog == SNUG_CHAIR) { // Over the rug, with the fire in it
        eye = (V){-1.5f, 1.55f, .1f};
        yaw = atan2f(1.55f - eye.x, 2.3f - eye.z);
        pitch = .13f;
        return true;
    }
    if (chairSat(g) >= 0) { // In front of whoever's sitting down, and a bit to one side
        Point c = chairPlace(chairSat(g));
        float face = chairFace(chairSat(g));
        // Look into Saltwake's half boat between the gunwales. A
        // diagonal view puts the near rail across the traveler's face.
        float corner = chairSat(g) == 3 ? .09f : .72f;
        for (int k = 0; k < 6; k++) {
            float a = face + (k & 1 ? -1 : 1) * (corner + .25f * (k / 2)), x = c.x + 3.7f * sinf(a), z = c.z + 3.7f * cosf(a);
            // Nobody's back in the way, if that can be helped
            if (cameraBlocked(g->p.area, x, z, 1.5f) || (k < 5 && (occupied(g, g->p.area, x, z, .7f) || occupied(g, g->p.area, (x + c.x) / 2, (z + c.z) / 2, .5f))))
                continue;
            eye = (V){x, surface(g->p.area, c.x, c.z) + 1.7f, z};
            yaw = a + PI;
            pitch = .4f;
            return true;
        }
    }
    if (g->page == TALK && g->dialog == GOLD_CHAIR) { // Past all the gold, at what's on the seat
        eye = (V){1.1f, 2.5f, 12.9f};
        yaw = -.41f;
        pitch = .56f;
        return true;
    }
    if (g->page == TALK && g->dialog == LONG_VIEW) { // Through it, not at it
        eye = (V){10.6f, 3.4f, 37};
        yaw = .362f;
        pitch = .1f;
        return true;
    }
    if (g->page == TALK && g->dialog == THISTLE) { // Over your shoulder, whichever side you came from
        const Site *s = sites + THISTLE;
        float to = atan2f(s->x - g->p.x, s->z - g->p.z);
        for (int k = 1; k >= -1; k -= 2) {
            float a = to + .62f * k, x = s->x - 2.5f * sinf(a), z = s->z - 2.5f * cosf(a);
            if (cameraBlocked(THORNWILD, x, z, 1.6f))
                continue;
            eye = (V){x, 1.62f, z};
            yaw = a;
            pitch = .2f;
            return true;
        }
    }
    if (g->page == TALK && g->dialog >= PAPER_SHADE && g->dialog < PAPER_SHADE + SHADES) {
        eye = (V){-1.1f, 1.9f, -1.7f}; // Everybody looks at the wall
        yaw = -1.31f;
        pitch = .04f;
        return true;
    }
    if (g->page == TALK && ((g->dialog >= JUNIPER && g->dialog <= PERRIN) || g->dialog == BURDOCK || g->dialog == PIN_GOOSE || g->dialog == GARDEN_MATE || g->dialog == WALK_MATE || g->dialog == INDOOR_MATE || g->dialog == HETTIE || g->dialog == BRAM || g->dialog == FIG || g->dialog == ONDRA || g->dialog == SHALE || g->dialog == NUB || g->dialog == NOD || g->dialog == TUCK || g->dialog == EIDER || g->dialog == MARRAM || (g->dialog >= SQUARE_GUEST && g->dialog < SQUARE_GUEST + FIRES) || g->dialog == BOOM || g->dialog == POSY || g->dialog == BETTANY || g->dialog == DACE || g->dialog == DILLY || g->dialog == TOR_SITE || g->dialog == TIBB || g->dialog == MABEL || g->dialog == COBB ||
                            (g->dialog >= FIRST_GUEST && g->dialog < FIRST_GUEST + INN_GUESTS))) {
        const Site live = liveSite(g, g->dialog), *s = &live;
        V at = {s->x, surface(s->area, s->x, s->z), behindCounter(g->dialog, s->z)};
        float to = atan2f(at.x - g->p.x, at.z - g->p.z);
        for (int k = 1; k >= -1; k -= 2) {
            float a = to + .5f * k, x = at.x - 2.3f * sinf(a), z = at.z - 2.3f * cosf(a);
            if (cameraBlocked(s->area, x, z, 1.6f))
                continue;
            eye = (V){x, at.y + (g->dialog == TOR_SITE ? 1.34f : g->dialog == PIN_GOOSE ? 1.2f : 1.62f), z};
            yaw = a;
            pitch = .2f;
            return true;
        }
    }
    // Look at the evidence itself. A player may have approached the
    // broken cart from the back, or stopped on top of a small print.
    if (g->page == TALK && g->dialog == AMBER_WAGON) {
        float x = g->p.amber & IN_YARD ? -10.f : -8.94f;
        eye = (V){x + .61f, ground(x, -20.61f) + 1.5f, -23.13f};
        yaw = -.244f;
        pitch = .421f;
        return true;
    }
    if (g->page == TALK && (g->dialog == HOOF_CHALK || g->dialog == FERRY_BOOTS)) {
        Site s = sites[g->dialog];
        bool print = g->dialog == FERRY_BOOTS;
        float lift = print ? 3.371f : 2.419f;
        eye = (V){s.x, ground(s.x, s.z) + lift, s.z - (print ? 1.16f : .82f)};
        yaw = 0;
        pitch = 1.367f;
        return true;
    }
    if (g->page == TALK && g->dialog == TOLL_RULE) {
        eye = (V){6.8f, 2.748f, 10.928f};
        yaw = 0;
        pitch = .975f;
        return true;
    }
    if (g->page == TALK && g->dialog == FAIRE_VOICE) {
        eye = (V){1.193f, 2.894f, 1.38f};
        pitch = .401f;
        yaw = -.391f;
        return true;
    }
    if (g->page == TALK && g->dialog == PENNY) {
        Site s = liveSite(g, PENNY);
        float a = (g->p.amber & IN_YARD) ? -1.93f : -.46f;
        bool nest = g->p.dispatch & PENNY_REST;
        float distance = nest ? 2.94f : 2.334f;
        for (int j = 0; j < 7; j++) {
            yaw = a + j * .89f;
            float x = s.x - distance * sinf(yaw), z = s.z - distance * cosf(yaw);
            if (cameraBlocked(s.area, x, z, 1.23f) || !clearPortrait(g, s, x, z))
                continue;
            eye = (V){x, surface(s.area, s.x, s.z) + (nest ? 1.72f : 1.077f), z};
            pitch = nest ? .55f : .318f;
            return true;
        }
    }
    if (g->page == TALK && g->dialog == PURL_DEN) {
        eye = (V){7.53f,1.25f,-.79f};
        yaw = -.211f;
        pitch = g->p.works & PURL_FREE ? .53f : .269f;
        return true;
    }
    if (g->page == TALK && g->dialog == HEART_PUMP) {
        eye = (V){-1.16f,2.24f,-10.91f};
        yaw=.127f;
        pitch=-.091f;
        return true;
    }
    if (g->page == TALK && g->dialog == POST_STAMP) {
        eye = (V){5.46f,1.346f,6.58f};
        yaw=-.514f;
        pitch=.25f;
        return true;
    }
    if (g->page == TALK && g->dialog == FOX_PERCH) {
        const Site *s = sites + FOX_PERCH;
        yaw = -.362f;
        pitch = .24f;
        eye = (V){s->x - 2.847f * sinf(yaw), surface(BLACKROOT, s->x, s->z) + 1.79f,
                  s->z - 2.847f * cosf(yaw)};
        return true;
    }
    if (g->page == TALK && g->dialog == WICK) {
        const Site *s = sites + WICK;
        yaw = 1.36f;
        pitch = .28f;
        eye = (V){s->x - 2.84f * sinf(yaw), surface(BLACKROOT, s->x, s->z) + 1.379f,
                  s->z - 2.84f * cosf(yaw)};
        return true;
    }
    if (g->page != TALK || actorIndex(g->dialog) < 0)
        return faceToFace(g);
    Site actor=liveSite(g,g->dialog);
    const Site *b = &actor;
    float scale = actorHeight(g->dialog);
    float start = atan2f(b->x - g->p.x, b->z - g->p.z);
    if (g->dialog == SEDGE) // There's half a boat on the other side
        start = 0;
    static const float turn[] = {-.27f, .27f, 0, -.75f, .75f, -1.24f, 1.24f};
    bool fallback = false;
    for (int i = 0; i < COUNT(turn); i++) {
        float a = start + turn[i];
        float x = b->x - sinf(a) * 2.193f * scale, z = b->z - cosf(a) * 2.193f * scale;
        if (cameraBlocked(b->area, x, z, 1.52f) || !visibleSite(g,x,z,g->dialog))
            continue;
        bool wide = clearPortrait(g, actor, x, z);
        if (!wide && fallback)
            continue;
        yaw = a;
        pitch = .195f;
        eye = (V){x, surface(b->area, b->x, b->z) + 1.61f * scale, z};
        if (wide)
            return true;
        fallback = true;
    }
    return fallback;
}

typedef struct {
    float x, z, w, d;
    int area;
    unsigned char density;
    Color tone;
} Contact;
static Contact pool[72];
static int count;

void contact(int area, float x, float z, float w, float d, int density) {
    if (density > 0 && count < COUNT(pool) && dist(eye.x - x, eye.z - z) < 27)
        pool[count++] = (Contact){x, z, w, d, area, density, 0x15132d};
}
// Lamplight on the ground, feathered like a shadow and drawn in the same pass.
void lampPool(int area, float x, float z, float r, int density) {
    if (count < COUNT(pool) && dist(eye.x - x, eye.z - z) < 40)
        pool[count++] = (Contact){x, z, r, r, area, density, 0xffc766};
}
void glowPool(int area, float x, float z, float r, int density, Color tone) {
    if (density > 0 && count < COUNT(pool) && dist(eye.x - x, eye.z - z) < 40)
        pool[count++] = (Contact){x, z, r, r, area, density, tone};
}
static V point(const Contact *s, float x, float z) {
    float h = renderedFloor(s->area, x, z);
    if (!outside(s->area) && fabsf(x) < 1.7f)
        h += .025f;
    return (V){x, h + .0255f, z}; // Rugs end at .021 and painted lines at .023
}
int finishContacts(void) {
    int opaque = nv;
    for (int i = 0; i < count; i++) {
        Contact s = pool[i];
        V origin = point(&s, s.x, s.z), last = point(&s, s.x, s.z + s.d);
#if defined(__APPLE__)
        if (s.tone != 0x15132d && s.density > 0) {
            float r = clamp(s.w,1.1f,4.6f);
            dfFXLight(origin.x,origin.y+.39f*r,origin.z,r*1.28f,s.tone,.0039f*s.density);
        }
#endif
        for (int j = 1; j <= 10; j++) {
            float a = 2 * PI * j / 10;
            V edge = point(&s, s.x + s.w * sinf(a), s.z + s.d * cosf(a));
            tri(origin, last, edge, s.tone);
            verts[nv - 3].a = s.density;
            verts[nv - 2].a = verts[nv - 1].a = 6;
            last = edge;
        }
    }
    count = 0;
    return opaque;
}
