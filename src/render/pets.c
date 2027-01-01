#include "petlook.h"
#include "dungeon.h"
#include "rig.h"
#include "joinery.h"
#include "friends.h"
#if defined(DF_IOS_PORT)
#include "DFPanels.h"
#include "DFGroom.h"
#include "DFSight.h"
#endif

// Which way you are, from where they're sitting. Nobody looks over their own
// shoulder for you, and nobody stares.
float towards(const Game *g, float x, float z, float face, float far) {
    float dx = g->p.x - x, dz = g->p.z - z;
    if (dx * dx + dz * dz > far * far)
        return NOWHERE;
    float off = remainderf(atan2f(dx, dz) - face, 2 * PI);
    return fabsf(off) > 2.2f || sinf(renderPose(g) * DT * .45f + x) < -.55f ? NOWHERE : off;
}
// SASHA, over the door, in five letters made out of sticks.
void dogName(float x, float y, float z) {
    static const signed char ink[][4] = {{8, 10, 0, 8}, {0, 8, 0, 6}, {0, 6, 8, 4}, {8, 4, 8, 1}, {8, 1, 0, 0},                      // S
                                         {0, 0, 4, 10}, {4, 10, 8, 0}, {2, 4, 6, 4},                                             // A
                                         {0, 0, 0, 10}, {8, 0, 8, 10}, {0, 5, 8, 5}};                                            // H
    static const signed char from[] = {0, 5, 0, 8, 5}, upTo[] = {5, 8, 5, 11, 8};
    for (int i = 0; i < 5; i++)
        for (int k = from[i]; k < upTo[i]; k++) { // Read from the south, so west is on the left
            float left = x - .5f + .21f * i, s = .018f;
            limb((V){left + s * ink[k][0], y - .1f + s * 1.15f * ink[k][1], z}, (V){left + s * ink[k][2], y - .1f + s * 1.15f * ink[k][3], z}, .017f, .017f, 4, 0x7a3a34);
        }
}
void macawPortrait(void) { // Everybody sat very nicely for theirs
    eye = (V){40, 0, 0}; // Painted small, and part of the wall
    macaw(&(Sitter){.at = {-7.8f, 2.36f, 1.9f}, .turn = PI / 2, .t = 1, .size = .95f, .mood = SIT, .who = IN_A_FRAME});
    flatCat(&(Sitter){.at = {-7.72f, 2.42f, 3.9f}, .turn = PI / 2, .t = 2, .size = .95f, .mood = SIT_CAT, .who = IN_A_FRAME});
    bigDog(&(Sitter){.at = {-3.2f, 2.74f, -6.78f}, .t = 1.2f, .size = .62f, .mood = LIE, .who = IN_A_FRAME});
}
// Sitting for the Friends page, on your own hearth rug.
void petSitting(const Game *g, int pet) {
    bool waiting = pet != ANDARNA_PET && !metPet(&g->p, pet);
    float t = renderPose(g) * DT, x = -.46f, z = 0, turn = PI - .37f + .19f * sinf(t * 1.7f);
    bool hello = g->respond;
    int trick = hello ? trickOnPage(g) : -1;
    int act = trick >= 0 ? petTricks[trick].mood : -1;
#if defined(DF_IOS_PORT)
    if (dfFriendPage(g)) {
        if (waiting) pitch+=.078f;
        else turn-=g->spin;
    } else
#endif
    if (waiting)
        pitch += .125f;
    if (pet == STELLUM_PET) {
#if defined(DF_IOS_PORT)
        if (!dfFriendPage(g) || !dfPetStand(pet, x, z, waiting ? 0 : -g->spin))
#endif
        {
            taper(x, 0, z, .3f, .24f, .07f, 9, 0x3a6ea8);
            limb((V){x, .05f, z}, (V){x, .62f, z}, .045f, .04f, 6, 0xb98a60);
            limb((V){x - .36f, .64f, z}, (V){x + .36f, .64f, z}, .042f, .042f, 6, 0xb98a60);
        }
        contact(HOME, x, z, .4f, .4f, 120);
        if (waiting) {
            // Last thing left on the perch. The vane hangs on a bit of gold thread.
            V shaft = {x + .14f, .598f, z - .03f};
            V a = shaft;
            limb((V){x + .14f, .69f, z}, a, .017f, .012f, 5, 0xffd879);
            float sway = .046f * sinf(t * 2.1f);
            for (int k = 0; k < 10; ++k) {
                float u = (k + 1) * .1f;
                V b = {shaft.x - .24f * u * u + sway * u, shaft.y - .53f * u, shaft.z};
                float w = .121f * sinf(PI * u);
                // At the tip both barbs meet. Draw one dark point there.
                for (int side = -1; side <= (k == 9 ? -1 : 1); side += 2) {
                    V tip = {b.x + side * w, b.y + side * w * u, b.z + .01f};
                    limb(a, tip, .042f, .019f, 5, side < 0 ? 0x21438c : 0x2ba0ec);
                }
                V front = {a.x, a.y, a.z - .043f};
                limb(front, (V){b.x, b.y, b.z - .043f}, .009f, .008f, 4, 0xffdfa5);
                a = b;
            }
            return;
        }
        macaw(&(Sitter){.at = {x, .69f, z}, .turn = turn, .t = t, .size = 1.25f, .mood = act >= 0 ? act : hello ? DANCE : fmodf(t, 16) < 9 ? SIT : fmodf(t, 32) < 16 ? PREEN : STRETCH, .who = ON_THE_PAGE});
    } else if (pet == CLAUDE_PET) {
        // On a cushion. He's not an animal
        contact(HOME, x, z + .1f, .55f, .5f, 144);
#if defined(DF_IOS_PORT)
        if (!dfFriendPage(g) || !dfPetStand(pet, x, z + .1f, -.14f))
#endif
        {
            taper(x, .01f, z + .1f, .5f, .56f, .1f, 12, 0xc24f5c);
            taper(x, .11f, z + .1f, .56f, .42f, .07f, 12, 0xe0717a);
        }
        if (waiting) {
            // A brush on the empty cushion, bristles up.
            limb((V){x - .39f, .235f, z - .06f}, (V){x + .18f, .235f, z - .06f},
                 .044f, .059f, 6, 0xffc372);
            box3(x + .14f, .19f, z - .06f, .17f, .081f, .118f, 0x85422f);
            box3(x + .14f, .266f, z - .06f, .177f, .025f, .126f, 0xffac51);
            for (int i = -2; i <= 2; ++i)
                for (int j = -1; j <= 1; ++j)
                    limb((V){x + .14f + i * .063f, .28f, z - .06f + j * .057f},
                         (V){x + .14f + i * .069f, .411f, z - .06f + j * .062f},
                         .022f, .031f, 5, 0xffe199);
            return;
        }
        flatCat(&(Sitter){.at = {x, .17f, z + .1f}, .turn = turn, .t = t, .size = 1.3f, .mood = act >= 0 ? act : hello ? KNEAD : fmodf(t, 24) < 9 ? LOAF : fmodf(t, 24) < 17 ? SIT_CAT : WASH, .who = ON_THE_PAGE});
    } else if (pet == SASHA_PET) {
        contact(HOME, x, z + .35f, .6f, .8f, 144);
        if (waiting) {
            // It's a large ball. Someone must have a large mouth.
            Frame toy = stood((V){x - .19f, .311f, z + .08f}, .28f, 1);
            bead(&toy, (V){0}, (V){.323f, .317f, .323f}, 13, 0xe33632);
            taper(x + .22f, 0, z + .39f, .39f, .31f, .228f, 12, 0x276f8c);
            taper(x + .22f, .228f, z + .39f, .317f, .313f, .036f, 12, 0xffc052);
            taper(x + .22f, .264f, z + .39f, .25f, .26f, .009f, 12, 0x16364c);
            return;
        }
        bigDog(&(Sitter){.at = {x, .02f, z + .35f}, .turn = turn + .5f, .t = t, .size = 1.1f, .mood = act >= 0 ? act : hello || fmodf(t, 22) > 12 ? SIT_DOG : LIE, .who = ON_THE_PAGE, .happy = hello ? 90 : 0});
    } else {
#if defined(DF_IOS_PORT)
        if (!dfFriendPage(g) || !dfPetStand(pet, x, z + .2f, 0))
#endif
        {
            taper(x, 0, z + .2f, .6f, .5f, .42f, 9, 0xc99a6a);
            taper(x, .41f, z + .2f, .49f, .42f, .05f, 9, 0xf4d29a);
        }
        contact(HOME, x, z + .2f, .7f, .7f, 130);
        beardedSage(&(Sitter){.at = {x, .47f, z + .2f}, .turn = turn, .t = t, .size = 2.14f, .who = ON_THE_PAGE, .look = 0, .wave = hello ? g->respond : 0});
    }
    stats.actors++;
}
// Wherever you are, if somebody's come too.
void petsAlong(const Game *g, float face, bool riding) {
    const Save *p = &g->p;
    const PetsNow *n = &g->pets;
    float t = renderPose(g) * DT;
    if (p->pets & ON_SHOULDER && !riding) {
        // On your shoulder, and not just near it, whatever you're up to
        V left = shoulderNow;
#if defined(DF_IOS_PORT)
        DFSight bird=dfFriendBegin();
#endif
        macaw(&(Sitter){.at = left, .turn = face + .25f, .t = t, .size = .72f, .mood = n->bird.mood == STRETCH ? DANCE : n->bird.mood == UPSIDE_DOWN || n->bird.mood == BIRD_NAP ? SIT : n->bird.mood, .who = OUT_WITH_YOU, .look = NOWHERE});
#if defined(DF_IOS_PORT)
        dfHouseholdEnd(bird,g,add(left,(V){0,1,0},.16f),.22f,STELLUM_PET);
#endif
    }
    if (p->pets & WALKIES) {
#if defined(DF_IOS_PORT)
        DFSight dog=dfFriendBegin();
#endif
        bool paddling = p->area == STARLESS && !isleGround(n->dog.x, n->dog.z, .1f); // It works, so nobody has told her
        if (!paddling)
            contact(p->area, n->dog.x, n->dog.z, .56f, .8f, 130);
        bigDog(&(Sitter){.at = {n->dog.x, surface(p->area, n->dog.x, n->dog.z) + (paddling ? .16f + .1f * sinf(t * 2.6f) : 0), n->dog.z}, .turn = n->dog.yaw, .t = t, .size = 1.4f, .mood = n->dog.mood, .who = OUT_WITH_YOU, .look = towards(g, n->dog.x, n->dog.z, n->dog.yaw, 4), .step = n->dog.step + (paddling ? 7 * t : 0), .pace = paddling ? fmaxf(n->dog.pace, .3f) : n->dog.pace, .happy = n->dog.happy});
#if defined(DF_IOS_PORT)
        V center={n->dog.x,surface(p->area,n->dog.x,n->dog.z)+.77f,n->dog.z};
        dfHouseholdEnd(dog,g,center,.77f,SASHA_PET);
#endif
    }
}
void yardDog(const Game *g) {
    const PetsNow *n = &g->pets;
    if (g->p.pets & WALKIES)
        return;
    contact(BACK_YARD, n->dog.x, n->dog.z, .6f, .85f, 135);
    bigDog(&(Sitter){.at = {n->dog.x, 0, n->dog.z}, .turn = n->dog.yaw, .t = renderPose(g) * DT, .size = 1.5f, .mood = n->dog.mood, .look = towards(g, n->dog.x, n->dog.z, n->dog.yaw, 7), .step = n->dog.step, .pace = n->dog.pace, .happy = n->dog.happy, .ball = n->dog.carrying});
}
static void coastPennant(float x, float y, float z, float t) {
    // High enough to see over the traveler. Two tails, like the tips of her beard.
    V staff = {x - .85f, y + 3.18f, z + .55f};
    limb((V){staff.x, y + .2f, staff.z}, staff, .038f, .025f, 5, 0x895735);
    taper(staff.x, staff.y - .03f, staff.z, .082f, .04f, .12f, 5, 0xffce53);
    float wave = sinf(t * 2.4f), curl = sinf(t * 2.4f - 1.6f);
    V a = {staff.x, staff.y - .06f, staff.z}, b = {a.x, a.y - .73f, a.z};
    V c = {a.x + .73f, a.y - .04f + .045f * wave, a.z + .19f + .11f * wave};
    V d = {c.x, c.y - .68f, c.z}, tip = {c.x + .54f, c.y + .09f * curl, c.z + .17f + .19f * curl};
    V cut = {c.x + .16f, c.y - .34f, c.z + .05f + .06f * curl};
    // Sew the stripe into both faces so the wind can't hide it.
    V seam = {a.x + .16f, a.y - .01f, a.z + .04f + .02f * wave};
    V hem = {seam.x, b.y, seam.z};
    quad(a, b, hem, seam, 0xffecae);
    quad(seam, hem, d, c, 0x136be1);
    tri(c, cut, tip, 0x289dff);
    tri(c, d, cut, 0x289dff);
    tri(d, (V){tip.x, tip.y - .68f, tip.z}, cut, 0x289dff);
}
void warmRock(const Game *g) { // The best seat on the Glass Coast
    float t = renderPose(g) * DT, x = sunnyRock.x, z = sunnyRock.z, y = surface(GLASS_COAST, x, z);
    taper(x, y - .2f, z, .92f, .8f, .5f, 9, 0xc99a6a);
    taper(x, y + .3f, z, .8f, .62f, .28f, 9, 0xe2b680);
    taper(x + .1f, y + .58f, z, .6f, .5f, .04f, 9, 0xf4d29a);
    taper(x - .85f, y - .2f, z + .55f, .42f, .26f, .46f, 7, 0xb98a60);
    static const Color shells[] = {0xffb8b0, 0xfff0d8, 0x9bdcf0};
    for (int i = 0; i < 5; i++)
        taper(x + 1.15f * sinf(i * .6f + 2.2f), y, z + 1.15f * cosf(i * .6f + 2.2f), .09f, .02f, .07f, 6, shells[i % 3]);
    // The conversation camera can be on either side of the post.
    if (petTalk(g) != ANDARNA_PET + 1)
        coastPennant(x, y, z, t);
    float dx = g->p.x - x, dz = g->p.z - z, turn = dx * dx + dz * dz < 40 ? atan2f(dx, dz) : 2.6f;
    beardedSage(&(Sitter){.at = {x + .05f, y + .62f, z}, .turn = turn, .t = t, .size = 2, .look = towards(g, x, z, turn, 7), .wave = g->pets.sage.wave, .puff = g->pets.sage.puff});
    glowPool(GLASS_COAST, x, z, 1.5f, 70, 0xffd98a);
}

// Down at their height, and close enough to count whiskers.
bool petCamera(const Game *g) {
    const PetsNow *n = &g->pets;
    int k = petTalk(g) - 1;
    V at;
    float far, high, turn = n->look + .42f;
    bool lesson = g->page == TRICKS_PAGE;
    if (k == STELLUM_PET) {
        const PetSpot *to = stellumPerches + n->bird.perch, *from = stellumPerches + n->bird.was;
        float u = 1 - n->bird.flying / (float)FLIGHT_TICKS;
        u = u * u * (3 - 2 * u);
        if (!n->bird.flying)
            from = to;
        at = (V){from->x + (to->x - from->x) * u, from->y + (to->y - from->y) * u + .34f, from->z + (to->z - from->z) * u};
        far = 1.62f, high = .16f;
        if (lesson) // Room above, for a bow, and below, for hanging about
            far = 1.9f, at.y -= n->bird.mood == UPSIDE_DOWN ? .5f : .08f;
    } else if (k == CLAUDE_PET) {
        at = (V){n->cat.x, n->cat.y + .3f, n->cat.z};
        far = 1.5f, high = .24f;
        if (lesson) // Round the other side of his scratching post
            turn = n->look - .3f, far = 1.75f;
    } else if (k == SASHA_PET) {
        at = (V){n->dog.x, .78f, n->dog.z};
        far = 3, high = .4f;
        if (lesson) // And of the tin
            turn = n->look - .35f;
    } else {
        at = (V){sunnyRock.x, surface(GLASS_COAST, sunnyRock.x, sunnyRock.z) + .85f, sunnyRock.z};
        far = 1.95f, high = .34f;
        turn = atan2f(g->p.x - at.x, g->p.z - at.z) + .4f;
    }
    eye = (V){at.x + far * sinf(turn), at.y + high, at.z + far * cosf(turn)};
    yaw = atan2f(at.x - eye.x, at.z - eye.z) + (lesson ? -.14f : 0); // Clear of the list
    pitch = atan2f(high, far) + .2f;
    return true;
}
