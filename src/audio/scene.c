#include "mixer.h"

static float nearSound(const Save *p, float x, float z, float radius) {
    float t = clamp(1 - dist(p->x - x, p->z - z) / radius, 0, 1);
    return t * t * (3 - 2 * t);
}
// One valley, four tunes by daylight. The village has the one that you know best.
static int valleyTune(const Save *p, const Weather *w) {
    if (w->lying > .3f)
        return M_SNOWDAY;
    if (p->z < SOUTH_EDGE || dist(p->x, p->z) > 92)
        return p->z < SOUTH_EDGE ? M_SALT : M_WILD;
    int s = seasonOf(p); // The trees have changed, so the tune does too
    return s == AUTUMN ? M_FALLING : s == SPRING ? M_BLOSSOM : M_FIELDS;
}
// These encounters have their own music. A hit or a block should not
// cut it short and restart the same tune at the next opening.
static bool fightScore(int tune) {
    return tune == M_HICCUPS || tune == M_COMEIN || tune == M_ONETWOTHREE ||
           tune == M_BUNNYHOP || tune == M_SHHH;
}

#ifdef DF_IOS_AUDIO
// Keep the position with the original gain calculation. Retain the
// nearest active emitter of each kind, even when a room has several.
static float heardAt(DFPositions *positions, int kind, const Save *p, float x, float z, float radius) {
    float weight = nearSound(p, x, z, radius);
    if (positions && weight > positions->at[kind].weight)
        positions->at[kind] = (DFSource){x, z, weight};
    return weight;
}
#define sourceAt(kind, ...) heardAt(positions, kind, __VA_ARGS__)
Soundscape listenTo(const Game *g) {
    return dfListenAt(g, NULL);
}
Soundscape dfListenAt(const Game *g, DFPositions *positions) {
    if (positions)
        *positions = (DFPositions){0};
#else
#define sourceAt(kind, ...) nearSound(__VA_ARGS__)
Soundscape listenTo(const Game *g) {
#endif
    const Save *p = &g->p;
    int a = p->area;
    Soundscape s = {.volume = .1f * g->opt.volume,
                    .music = .1f * g->opt.music,
                    .effects = .1f * g->opt.effects,
                    .room = .11f,
                    .theme = M_TITLE};
    if ((unsigned)a >= AREAS || g->page <= CREATE || onCover(g)) {
        s.wind = .38f;
        return s;
    }
    Weather weather = weatherAt(p);
    bool night = p->area == FIELD ? weather.sun < .18f : p->clock >= 29900 && p->clock < 48800;
    if (a == KITE_SEA) {
        const Flight *f = &g->flight;
        s.theme = M_FLIGHT;
        s.room = .235f;
        float wind = .416f + fabsf(f->speed) * .027f + fabsf(f->climb) * .023f;
        s.wind = g->page == PLAY ? wind : .21f;
        SkyPoint hearth = perches[SKY_HEARTH].sky;
        if (p->firstFire)
            s.fire = .47f * sourceAt(DFHearth, p, hearth.x, hearth.z, 23);
        SkyPoint garden = perches[PEAR_WATCH].sky;
        s.birds = sourceAt(DFTrees, p, garden.x, garden.z, 28);
    } else if (outside(a)) {
        s.theme = night ? M_NIGHT : weather.rain > .35f && a != SPINE ? M_RAIN : a == BELLWATER ? M_FALLS : a == WINDMERE ? M_ORCHARD : a == SPINE ? M_PASS : valleyTune(p, &weather);
        s.wind = a == WINDMERE ? .8f : .53f;
        s.birds = night ? 0 : g->fight.conflict ? .13f : .7f;
        s.owls = night ? .75f : 0;
        if (a == BELLBOUGH) {
            float home = nearSound(p, 0, TREE_COURT_Z, 15), cut = nearSound(p, 0, 46, 24);
            s.theme = M_EXCHANGE;
            s.wind = .29f + .51f * cut - .21f * home;
            s.room = .256f + .237f * home;
            s.water = .62f * cut;
            s.fire = .51f * sourceAt(DFHearth, p, -4, 12, 6);
            s.drips = .58f * sourceAt(DFSpring, p, 24, 60, 13);
            s.birds = night ? 0 : .36f * (1 - home);
            s.owls = night ? .87f : .104f;
            s.pipes = .36f * sourceAt(DFChimes, p, 0, 68, 16) + .31f * sourceAt(DFChimes, p, 32, 25, 11);
            if (p->knock & HEARD_SEDGE)
                s.pipes += .291f * home;
            // Close to the fort the forest gives way to the wardens' tune.
            if (dist(p->x - 48.3f, p->z - 15.5f) < 11)
                s.theme = M_HOLD;
            if (g->page == SWITCHBOARD) {
                s.music *= .31f;
                s.pipes = 0;
            }
        } else if (a == MARCH) {
            float quay = nearSound(p, 25, 56, 30);
            s.theme = M_MARCH;
            s.wind = .31f;
            s.water = .5f + .14f * marchTide(g->tick);
            s.birds = night ? 0 : .27f;
            s.owls = night ? .3f : 0;
            s.fire = .4f * sourceAt(DFHearth, p, -10.6f, 21.6f, 8);
            s.pipes = .22f * quay;
            s.room = .12f + .1f * quay;
            if (g->page == TIDE_ROPES || g->page == BLUE_SIGNAL || g->page == TRACK_BOOK)
                s.music *= .5f;
        } else if (a == BLACKROOT) {
            bool riding = g->page == ROOT_RUN && g->leaf.state != MAP_OF_MARCH;
            s.theme = riding ? M_BRANCHES : M_WICK;
            s.wind = riding && g->leaf.state == CARVING ? .87f + .227f * g->leaf.lift : .26f;
            s.birds = night || riding ? 0 : .31f;
            s.owls = night ? .91f : .22f;
            s.fire = riding ? 0 : .47f * sourceAt(DFHearth, p, -24, 15, 7);
            s.drips = riding ? 0 : .624f * sourceAt(DFSpring, p, 29, 39, 16);
            s.water = .3f * s.drips;
            s.room = .218f;
            if (g->page == ROOT_RUN && g->leaf.state != CARVING)
                s.music *= .58f;
        } else if (a == FIELD) {
            const Waymark *fall = waymarks + FOUNTAIN_HEAD;
            const Waymark *farm = waymarks + GOLDEN_MILL;
            s.water = .7f * clamp((10.5f + greyDepth(p->x, p->z)) / 10, 0, 1);
            s.water += .72f * sourceAt(DFBrook, p, fall->x, fall->z, 41);
            s.mill = .57f * sourceAt(DFMill, p, farm->x, farm->z, 26);
            if (p->works & MILL_FLOW) {
                s.mill += .63f * sourceAt(DFMill, p,146,41,29);
                s.water += .34f * sourceAt(DFBrook, p,146,41,17);
            }
            if (g->page==PLAY && p->z < -48) {
                s.bridle = nearSound(p,g->hart.at.x,g->hart.at.z,26);
                if (p->garland==WAKING_WOOD)
                    s.music *= 1-.43f*nearSound(p,waymarks[LONELY_BEECH].x,
                                                waymarks[LONELY_BEECH].z,22);
            }
            if (p->z < SOUTH_EDGE) {
                // A slow wash below the sealed doors. Use game time so
                // putting the console down cannot advance the tide.
                const Waymark *gate = waymarks + SALT_GATE, *mouth = waymarks + HUSH_CAVE;
                float tide = nearSound(p, gate->x, gate->z, 36);
                s.pipes = sourceAt(DFChimes, p, mouth->x, mouth->z, 42);
                if (g->page == CABLE) {
                    s.pipes = 0;
                    s.music *= .36f;
                    s.room += .32f;
                } else if (g->line.active) {
                    s.music *= .73f;
                    s.wind += clamp(g->y / 55, 0, .62f);
                    s.crossing = g->line.braking || g->page != PLAY ? 0 : .31f;
                    s.birds *= .37f;
                }
                if (p->z < REACH_EDGE) {
                    // The two pans lap against the Stitch. Beyond it a
                    // quiet echo of the Bellcut pipes comes from the loft.
                    tide = fmaxf(nearSound(p, 0, -560, 59), nearSound(p, 1, -614, 66));
                    s.pipes = .62f * sourceAt(DFChimes, p, 43, -605, 32);
                    s.mill += .49f * sourceAt(DFMill, p, 69, -603, 28);
                    s.birds *= .31f;
                    s.drips = .4f * sourceAt(DFSpring, p, -4, -578, 34);
                }
                if (tide > 0) {
                    float wave = .5f + .5f * sinf((p->clock % 480) * (2.f * PI / 480));
                    s.water += tide * (.21f + .68f * wave * wave);
                    s.crossing = tide * (.13f + .4f * wave);
                }
                s.room += .28f * (tide + s.pipes);
                s.music *= 1 - .41f * (tide + s.pipes);
            }
            Courier courier;
            if (courierAt(p, &courier))
                s.mill += .46f * sourceAt(DFMill, p, courier.position.x, courier.position.z, 14);
            s.wind += .32f * clamp(surface(FIELD, p->x, p->z) / 45, 0, 1);
            s.fire = sourceAt(DFHearth, p, 7, 1, 9);
            if (g->cart.active || g->page == CART_BOOK) {
                s.music *= g->cart.songTime ? .21f : .62f;
                if (g->cart.active && g->page == PLAY) {
                    s.crossing = .033f * g->cart.speed;
                    s.wind += .022f * g->cart.speed;
                }
            }
        } else if (a == WINDMERE) {
            s.water = .51f * sourceAt(DFBrook, p, sites[WISH_POOL].x, sites[WISH_POOL].z, 15);
        } else if (a == BELLWATER) {
            s.water = .69f * clamp((18 - fabsf(p->x)) / 12, 0, 1) + .64f * sourceAt(DFBrook, p, 0, 60, 27);
            s.mill = sourceAt(DFMill, p, 9, 24, 22);
            if (g->page == REVEAL) {
                s.water = 1.24f;
                s.mill = g->reveal < 82 ? 1 : 0;
            }
        }
        s.rain = weather.rain;
        s.birds *= 1 - weather.rain * .84f;
        s.wind += weather.wind * .29f;
        s.wind += g->gait.spread * (.31f + .044f * g->gait.speed);
        if (runningCourse(p->riding))
            s.theme = M_POST;
    } else if (a == TRAINING) {
        s.theme = g->bout.running ? M_POST : M_ORCHARD;
        s.wind = .67f;
        s.birds = .44f;
    } else if (a == SCHOOLROOM) {
        s.theme = p->lark & EIGHTH_LIGHT ? M_HEARTH : M_SCHOOL;
        s.birds = .19f * sourceAt(DFTrees, p, 0, 6, 11);
        s.room = .28f;
        if (g->page == ROSE_WINDOW) s.music *= .36f;
    } else if (a == UNDERFAIR) {
        s.theme = M_FAIR;
        s.room = .48f;
        s.drips = .24f;
        s.water = .68f * clamp(1 - fabsf(p->z) / 17, 0, 1);
        s.mill = g->caravan.lowering ? .88f : .21f * sourceAt(DFMill, p, 0, -4, 17);
        if (!(p->amber & IN_YARD))
            s.pipes = sourceAt(DFChimes, p, g->caravan.at.x, g->caravan.at.z, 10) * .38f;
    } else if (a == OWLHOLD) {
        s.theme = M_HOLD;
        s.room = .31f;
        s.fire = .71f * sourceAt(DFHearth, p, -8.4f, -1.5f, 13);
        s.wind = .14f + .2f * nearSound(p, 0, 12, 9);
        s.owls = .24f * sourceAt(DFPerch, p, 0, 12, 12);
        if (g->page == LAMP_TABLE)
            s.music *= .5f;
    } else if (a == CRYPT) {
        // Quiet by the lamp. Past the line even the drips sound further away.
        s.theme = M_CRYPT;
        s.room = .82f;
        s.drips = .63f;
        s.water = .12f;
        s.wind = .16f;
        s.fire = .5f * sourceAt(DFHearth, p, 3.6f, -19.6f, 7);
    } else if (a == BRIAR) {
        // Crickets and a kettle by the lamp. Further in, only leaves.
        s.theme = M_BRIAR;
        s.wind = .24f + .16f * clamp((p->z + 12) / 20, 0, 1);
        s.fire = .5f * sourceAt(DFHearth, p, -9.4f, -17.8f, 8);
        s.owls = .3f * clamp((p->z + 16) / 24, 0, 1);
        s.water = .14f * sourceAt(DFBrook, p, 11.6f, -18, 9);
    } else if (hollowOf(a) >= 0) {
        int k = hollowOf(a);
        bool done = settledIt(p, k);
        s.theme = done ? k == TANGLE_HARP ? M_PILLOW : M_HUSH : k == THE_SPOUT ? M_CAVES : k == TANGLE_HARP ? M_BRIAR : M_TIPTOE;
        s.wind = k == THE_DRAUGHT ? done ? .12f : .5f : .16f;
        s.water = k == THE_SPOUT ? .2f + .3f * sourceAt(DFBrook, p, 11.6f, -2.6f, 8) : 0;
        s.owls = k == TANGLE_HARP ? .2f : 0;
        s.birds = k == OLD_HARROW ? .3f : 0;
    } else if (a == SNOW_FAIR) {
        s.theme = M_SNOWFAIR;
        s.wind = .12f;
        s.birds = 0;
    } else if (g->page == POT_FLIGHT) {
        s.theme = M_TEAPOT;
        s.wind = .3f;
        s.birds = 0;
    } else if (a == HALFWAY) {
        s.theme = M_HALFWAY;
        s.wind = .16f;
        s.water = .2f * sourceAt(DFBrook, p, 8.8f, 7.4f, 6);
    } else if (a == UM) { // One line of it, till the rest comes back
        s.theme = umBack(p) ? M_REMEMBERED : M_FORGOTTEN;
        s.birds = umBack(p);
    } else if (g->page == ROUND_PAGE && g->winds.night.stage) {
        const NightRun *n = &g->winds.night;
        s.theme = n->stage == NIGHT_FIGHT ? M_SNAPLOCK : M_HANDS;
        s.wind = n->stage == NIGHT_FLY ? .12f + .10f*fabsf(nightWind(n)) : .046f;
        s.birds = 0;
    } else if (a == SORTING_ROOM) {
        s.theme = M_FASTONES;
        s.birds = 0;
    } else if (a == OLD_ROAD) {
        s.theme = M_LONGROAD;
        s.wind = .18f;
        s.birds = 0;
    } else if (g->page == WATCH_PAGE || (g->page == TALK && g->dialog >= KIND_SIT && g->dialog < KIND_PICTURE)) {
        s.theme = M_SITSTILL;
    } else if (a == WARM_ROCK) {
        s.theme = g->page == CLASS_PAGE ? M_SMALLCLASS : M_WARMROCK;
        s.water = .22f * sourceAt(DFBrook, p, -11.6f, .4f, 9);
        s.birds = .2f;
    } else if (g->page == COUNT_PAGE || (g->page == ROUND_PAGE && g->winds.peak.here)) {
        s.theme = g->page == COUNT_PAGE || p->peak & BOOM_CALM ? M_ELEPHANTS : M_CROSS;
        s.wind = p->peak & BOOM_CALM ? .12f : .42f + .058f*fabsf(g->winds.drift);
        s.birds = 0;
    } else if (g->page == ROUND_PAGE) {
        s.theme = M_ROUNDWEGO;
        s.wind = .2f + .02f * clamp(g->winds.speed, 0, 22) + .08f * fabsf(g->winds.drift);
        s.birds = 0;
    } else if (inPalace(a)) {
        bool gears = a == LOWER_GEAR || a == UPPER_GEAR;
        int mode = g->page == PALACE_PAGE ? g->palace.mode : -1;
        bool guard = mode == GLOVE_FIGHT || mode == GLOVE_BREAK;
        s.theme = guard ? M_KNUCKLES : gears ? M_LINENPART : M_THROUGHLEAD;
        s.birds = s.water = 0;
        s.wind = a == WINTER_TABLE ? .112f : .028f;
        s.room = .23f;
        s.pipes = guard ? .04f : gears ? .18f : .087f;
        if (mode == CREW_RESULT || (mode >= QUEENS_ACCOUNT && mode <= SIGN_SETTLEMENT)) {
            // Listen for the first wrong beat. Then let the testimony
            // at the table stand in the same quiet as the high walk.
            s.music = s.pipes = 0;
        }
    } else if (inAudience(a)) {
        bool walk = a == HIGH_WALK;
        s.theme = walk ? M_ONEGLOVE : M_WAITABELL;
        s.birds = 0;
        s.wind = walk ? .23f : .03f;
        s.room = walk ? .02f : .27f;
        s.pipes = walk ? .095f : .21f;
        if (walk && g->page == AUDIENCE_PAGE) {
            int mode = g->audience.mode;
            if (mode == VESKA_LIGHTS || mode == VESKA_ASKS || mode == SHOW_PROOF ||
                mode == ANSWER_READ) {
                s.music = 0;
                s.wind = .055f;
                s.pipes = mode == VESKA_LIGHTS ? .42f * clamp(1 - g->audience.age / 32.f, 0, 1) : 0;
            }
        }
    } else if (inFurnace(a)) {
        bool hammer = g->page == FURNACE_PAGE && (g->furnace.mode == RAM_RUN ||
                                                   g->furnace.mode == RAM_PAUSE);
        s.theme = hammer ? M_SECONDARM : chosenRepair(p) ? M_LINETENDER : M_MATCHSTICK;
        s.wind = .035f;
        s.birds = 0;
        s.room = a == FIRST_FURNACE ? .24f : .30f;
        s.pipes = hammer ? .05f : tenderHours(p) ? .21f : .11f;
        s.water = a == SUNK_STORE ? .29f :
                  a == CROCUS_RUN ? .08f + .078f * petalFlow(p->furnace) : 0;
    } else if (inAbbey(a)) {
        bool open = a == KILN_YARD;
        s.theme = open ? p->debt & BILL_STRUCK ? M_READOUT : M_TONGUETIED : M_SUNONLEAD;
        s.wind = open ? .27f : a == CHOIR_LOFT ? .15f : .04f;
        s.birds = 0;
        s.room = open ? .07f : .28f;
        s.pipes = a == CHOIR_LOFT ? .27f : .10f;
        s.water = a == SOUNDING_WELL ? pipeSetting(p->debt, GUTTER_STEP) == 2 ? .52f : .19f :
                  a == GLASS_ABBEY && (p->debt & PANE_CLEAR) ? .22f : 0;
    } else if (greyWalk(a)) {
        bool low = a == GREY_MILE;
        bool chase = g->page == GREY_PAGE && (g->grey.mode == GREY_RUN || g->grey.mode == GREY_PAUSE);
        s.theme = chase ? M_HALFTEETH : low ? M_GREYMILE : M_SILENTREED;
        s.wind = low ? .13f + .22f * clamp(1 - fabsf(frontLine(g) - p->z) / 10, 0, 1) : .028f;
        s.birds = 0;
    } else if (a == ASHBANK || a == CINDER_CUT) {
        bool running = g->page == ASH_PAGE && (g->bake.mode == ASH_RUN || g->bake.mode == ASH_HOLD);
        bool cold = ashDusk(p) && !(p->ashbank & BREAD_RISEN);
        s.theme = running ? M_REDWAX : cold || (a == CINDER_CUT && !(p->ashbank & MAIL_THROUGH))
                                       ? M_INWARD : M_LARKLOAF;
        if (a == ASHBANK && (p->palace & FAMILY_FIRE) &&
            (g->page == PALACE_PAGE || breakfastHour(p)))
            s.theme = M_HOTCUP;
        s.wind = (a == ASHBANK ? .11f : .23f) + ashDraw(p) * .13f;
        s.water = 0;
        s.birds = cold || a == CINDER_CUT ? 0 : .092f;
    } else if (a == PEAR_YARD) {
        s.theme = M_PEARLEAF;
        s.water = .12f;
        s.wind = .07f;
        s.birds = g->page == SUPPER_PAGE ? .04f : .27f;
    } else if (a == FARSTEP) {
        bool fight = g->page == FARSTEP_PAGE &&
                     (g->foot.mode == STEP_BOUT || g->foot.mode == STEP_PAUSE);
        s.theme = fight ? M_TWOKEEPERS :
                  p->farstep & TREE_ACROSS ? M_ONEBEHIND : M_LONGSTRIDE;
        s.wind = fight ? .37f : .14f;
        s.birds = fight ? 0 : p->farstep & TREE_ACROSS ? .41f : .15f;
        s.water = p->z < -20 ? .22f : .036f;
    } else if (a == TRESTLE) {
        s.theme = p->quay & BOAT_NAMED ? M_ALLHANDS : M_TIDEHOUSE;
        s.water = p->quay & FLOOD_UP ? .49f : .24f;
        s.wind = g->page == QUAY_PAGE && g->quay.mode == QUAY_CAST ? .36f : .17f;
    } else if (a == SUNDRIFT) {
        s.theme = M_TWOGLOVES;
        s.wind = .23f;
        s.water = p->z < -26 ? .35f : .035f;
        if (p->sundrift & SUN_GARDEN)
            s.birds = .28f;
    } else if (a == UNDERGLASS) {
        s.theme = M_FREETICK;
        s.water = p->sundrift & LATCH_FOUR ? .38f : .19f;
        s.wind = 0;
    } else if (a == TALLRAIN) {
        s.theme = M_MOTHBEND;
        s.water = .24f + .32f * fmaxf(0,1-fminf(fabsf(p->z+9.5f),fabsf(p->z-12.5f))*.1f);
        s.wind = .07f;
        s.birds = .54f;
    } else if (aboardShip(a)) {
        s.theme = M_OFFING;
        s.birds = 0;
        s.water = a == SHIP_DECK ? .46f : .17f;
        s.wind = a == GALLEY ? .024f : g->page == SHIP_PAGE && g->helm.mode == SEA_RUN ? .42f : .14f;
        if (a == GALLEY)
            s.fire = .29f * sourceAt(DFHearth, p, .12f, 6.65f, 7);
    } else if (a == NURSERY) {
        s.theme = p->school & WILLOW_ROOTS ? M_WILLOWS : M_SEEDGLASS;
        s.birds = 0;
        s.wind = .044f;
        s.water = .17f + .27f * sourceAt(DFBrook, p, 0, 11, 17);
    } else if (a == DROWNED_STAGE) {
        s.theme = (p->curtain & LAMPS_UP) == LAMPS_UP ? M_BACKTOSHOW : M_BELOWGLASS;
        s.water = .21f + .28f * sourceAt(DFBrook, p, 0, 9, 11);
        s.wind = .081f;
        s.birds = 0;
    } else if (a == WEIGH_HOUSE) {
        s.theme = p->thirdCup & MAUD_SAFE ? M_FOURTHSEAT : M_WEIGHER;
        s.water = .42f * sourceAt(DFBrook, p, 0, 7.8f, 11);
        s.wind = .06f;
        s.birds = 0;
    } else if (a == DRILL_YARD) {
        s.theme = M_MOONBOARD;
        s.fire = .37f * sourceAt(DFHearth, p, -7.76f, -.92f, 7);
        s.birds = 0;
    } else if (a == WEST_ROOM) {
        s.theme = M_WESTLIGHT;
        s.fire = .44f * sourceAt(DFHearth, p, 5.53f, -2.75f, 9);
        s.wind = .023f;
        s.birds = 0;
    } else if (a == DRAGON_HOUSE) {
        s.theme = M_OFFDUTY;
        s.fire = .52f * sourceAt(DFHearth, p, 0, 7.82f, 10);
        s.wind = .035f;
        s.birds = 0;
    } else if (a == REED_LOFT) {
        s.theme = p->loft & REEDS_SING ? M_REEDLOFT : M_ROUNDWEGO;
        s.wind = p->loft & REEDS_SING ? .1f : .42f;
        s.birds = 0;
    } else if (a == AIRING) {
        s.theme = M_FOLDED;
        s.water = skyPicked(p) == SKY_RAINY ? .3f : 0;
        s.birds = 0;
    } else if (a == HOP_HILL) {
        s.theme = M_TIPTOP;
        s.wind = hillWindy(g) ? .42f : .1f;
        s.birds = .5f;
    } else if (a == DARK_BIT) {
        s.theme = p->z > DARK_LINE && !shushSettled(p) ? M_SHHH
                  : g->skyful.hiding ? M_HEREICOME : M_HIDEANDSEEK;
        s.birds = 0;
    } else if (a == BACK_CUPBOARD) {
        s.theme = p->z > DUST_LINE && !bunnySettled(p) ? M_BUNNYHOP : M_FORGOTTEN;
        s.birds = 0;
    } else if (a == TOPSY) {
        s.theme = M_BACKWARD;
        s.birds = 0;
    } else if (a == TOPSIDE) {
        s.theme = p->z > DANCE_LINE && !chandelierSettled(p) ? M_ONETWOTHREE : M_LANTERNS;
        s.birds = 0;
    } else if (a == DAWDLE) {
        s.theme = M_PLAYTIME;
        s.birds = .4f;
    } else if (a == LONG_HALLWAY) {
        s.theme = p->z > HALL_LINE && !windSettled(p) ? M_COMEIN : M_INDOORS;
        s.birds = 0;
    } else if (a == DRIP_END) {
        s.theme = M_DRIPS;
        s.water = .3f;
        s.birds = 0;
    } else if (a == HIGH_TIDE) {
        s.theme = p->z > TIDE_LINE && !plugSettled(p) ? M_HICCUPS : M_UPSIDE;
        s.water = .22f;
        s.birds = 0;
    } else if (a == TEAPOT_ROOM) {
        s.theme = M_KETTLE;
        s.room = .2f;
        s.fire = .4f * sourceAt(DFHearth, p, 5, -.6f, 6);
    } else if (a == SHED_ROOM) {
        s.theme = M_SNOWFAIR;
        s.wind = 0;
        s.birds = 0;
    } else if (a == OSIER_TOWN) {
        s.theme = M_OSIER;
        s.water = .34f + .12f * clamp((p->z + 12) / 20, 0, 1);
        s.birds = .4f;
        s.wind = .05f;
    } else if (a == HARES_TURN) {
        s.theme = inDanger(p) ? M_TIPTOE : M_GULLY;
        s.wind = .27f;
        s.birds = .15f;
        if (p->turn & DRY_WALK)
            s.fire = .34f * sourceAt(DFHearth, p, 6, -11.45f, 5);
    } else if (a == TOLL_CUT) {
        s.theme = cartsHome(p->lateCart) == NIGHT_CARTS ? M_GULLY : M_TIPTOE;
        s.wind = .54f;
        s.fire = .38f * sourceAt(DFHearth, p, 4.22f, -17.86f, 5);
    } else if (a == TOOTH_GAP) {
        s.theme = p->drove & (DROVE_PIN | DROVE_SILENT) ? M_GULLY : M_TIPTOE;
        // Wind falls behind the woven leaf. At its far end the split
        // pipe sings. Turning the air through the elbows rings the bell.
        float lee = nearSound(p, -3.04f, -11.76f, 2.6f);
        if ((p->drove & (DROVE_OPEN | DROVE_LOWER)) == DROVE_OPEN)
            lee = 0;
        s.wind = .42f - .29f * lee;
        if (g->page == PLAY && !inDanger(p)) {
            float pipe = nearSound(p, sites[WIND_REED].x, sites[WIND_REED].z, 5);
            if (p->drove & DROVE_PIN)
                s.drips = .66f * pipe;
            else
                s.pipes = .48f * pipe;
        }
        s.fire = .36f * sourceAt(DFHearth, p, 4.28f, -15.1f, 5);
    } else if (a == GULLY) {
        // A tune for tiptoeing to. Once everybody's friends it's only a tune.
        s.theme = gullySettled(p) ? M_GULLY : M_TIPTOE;
        s.wind = .3f + .12f * clamp((p->z + 12) / 24, 0, 1);
        s.fire = .5f * sourceAt(DFHearth, p, -12.4f, 18.4f, 9);
    } else if (a == THORNWILD) {
        s.theme = M_THORNWILD;
        s.wind = .2f + .14f * clamp((p->z + 19) / 30, 0, 1);
        s.fire = .5f * sourceAt(DFHearth, p, sites[CAMP_KETTLE].x - .8f, sites[CAMP_KETTLE].z - .6f, 8);
        s.owls = .3f * clamp((p->z + 22) / 20, 0, 1);
        s.water = .16f * sourceAt(DFBrook, p, 20.4f, 1, 9);
    } else if (a == ROADHOUSE) {
        // Quiet until there's a fire. Fig brings the tune.
        s.theme = p->inn & HIRED_FIG ? M_INN : mended(p, MEND_HEARTH) ? M_HOLD : M_HUSH;
        s.fire = mended(p, MEND_HEARTH) ? .3f + .5f * sourceAt(DFHearth, p, -9.7f, 0, 9) : 0;
        s.room = .22f;
    } else if (a == EMBERFALL) {
        bool lit = p->ember & LIT_FORGE;
        s.theme = M_EMBER;
        s.room = .4f;
        s.fire = lit ? .5f * sourceAt(DFHearth, p, 0, 13, 13) : 0;
        s.water = .24f * sourceAt(DFBrook, p, SPRING_X, SPRING_Z, 9);
        s.pipes = lit ? .2f * sourceAt(DFChimes, p, 12.8f, 15, 9) : 0;
        if (g->page == FORGE_HEAT)
            s.music *= .42f;
    } else if (a == LISTENING_MINE) {
        // The breath is the tune down here. The puzzle keeps the same time.
        float out = g->page == SLOW_PULL ? g->pull.out : .5f - .5f * sinf(g->poseTime * DT * (p->ember & PULLED_SPLINTER ? .9f : 1.5f));
        s.theme = M_HUSH;
        s.room = .62f;
        s.drips = .22f;
        s.wind = .06f + .24f * out * nearSound(p, 0, 17, 30);
        if (g->page == SLOW_PULL || g->page == CART_SCALES)
            s.music *= .42f;
    } else if (a == UNDERDEEP) {
        s.theme = M_DEEP;
        s.room = .54f;
        s.drips = .16f;
        s.water = .18f * sourceAt(DFBrook, p, 0, LAKE_Z, 11);
        s.wind = .1f * (.5f - .5f * sinf(g->poseTime * DT * .8f)) * nearSound(p, 0, 17, 16);
        if (g->page == PAN_STACK || g->page == LAKE_LIGHTS)
            s.music *= .42f;
    } else if (a == PILLOW) {
        // Somebody very big, breathing. The song page keeps the same time.
        float out = g->page == LOW_SONG ? g->song.out : .5f - .5f * sinf(g->poseTime * DT * .8f);
        s.theme = M_PILLOW;
        s.room = .64f;
        s.wind = .05f + .3f * out * nearSound(p, 0, 14, 30);
        if (g->page == LOW_SONG)
            s.music *= .3f;
    } else if (a == UNLIT_ROOMS) {
        s.theme = M_DIM;
        s.room = .6f;
        s.drips = .2f;
        s.wind = .07f;
    } else if (a == GLASS_COAST) {
        // In and out, about as fast as somebody asleep. It isn't a coincidence.
        float swell = .5f - .5f * cosf(g->poseTime * DT * .8f), edge = p->coast & SEA_OUT ? CHANNEL_Z : SHORE_Z;
        s.theme = M_COAST;
        s.wind = .2f;
        s.water = (.14f + .5f * swell) * clamp(1.1f - (edge - p->z) / 26, .25f, 1);
        s.birds = .4f;
        s.fire = .4f * sourceAt(DFHearth, p, -4.6f, -11.4f, 6);
    } else if (a == TIDE_CAVES) {
        s.theme = M_CAVES;
        s.room = .66f;
        s.drips = .5f;
        s.water = .2f;
        s.wind = .1f;
    } else if (a == OBSERVATORY) {
        s.theme = M_STARS;
        s.room = .5f;
        s.water = .12f;
        s.wind = .12f;
    } else if (a == KINGS_REST) {
        s.theme = p->table & DAWN_CAME ? M_DAWN : M_CITY;
        s.wind = .08f;
        s.water = .3f * clamp((-12 - p->z) / 10, 0, 1);
        s.fire = .4f * sourceAt(DFHearth, p, 12, -8, 8);
        s.room = .16f;
    } else if (a == LONG_HALL) {
        s.theme = M_VOICE;
        s.room = .72f;
        s.wind = .06f;
    } else if (a == SUN_LOFT) {
        s.theme = p->city & LID_OPEN ? M_COAST : M_HUSH;
        s.room = .4f;
        s.wind = p->city & LID_OPEN ? .2f : .08f;
    } else if (a == ROUND_ROOM) {
        s.theme = (p->table & (SIXTH_SET | KING_UP)) == SIXTH_SET ? M_KING : p->table & DAWN_CAME ? M_DAWN : M_ROUND;
        s.room = .5f;
    } else if (a == SUN_STORE) {
        s.theme = p->table & DAWN_CAME ? M_DAWN : M_KING;
        s.room = .6f;
        s.fire = .3f;
    } else if (a == STARLESS) {
        s.theme = M_ISLES;
        s.room = .3f;
        s.wind = .1f;
        s.fire = .3f * sourceAt(DFHearth, p, 4.6f, .2f, 6);
    } else if (a == TREASURE_HALL) {
        s.theme = homeTune(p, M_TREASURE);
        s.room = .55f;
        s.water = setShown(p, PAINTED_STONES) ? .5f * sourceAt(DFBrook, p, 0, 0, 11) : 0;
        s.drips = setShown(p, PAINTED_STONES) ? 0 : .16f;
        s.wind = .02f;
    } else if (ownRoom(a)) {
        s.theme = homeTune(p, M_COTTAGE);
        s.room = a == BACK_YARD ? 0 : a == SUNROOM ? .1f : .18f;
        s.wind = a == BACK_YARD ? .08f : a == SUNROOM ? .05f : .03f;
        s.birds = a == BACK_YARD ? .5f : 0;
        s.fire = a == BIG_ROOM ? .5f * sourceAt(DFHearth, p, -7.1f, -1.35f, 7) : a == SNUG && p->snug & FIRE_LIT ? .7f * sourceAt(DFHearth, p, 0, 4.4f, 9) : 0;
    } else if (houseOf(a) >= 0 || callOf(a) >= 0) {
        s.theme = houseOf(a) >= 0 ? M_NEIGHBOR : M_VISITS;
        s.room = .16f;
        s.fire = a == TALLA_KITCHEN ? .4f * sourceAt(DFHearth, p, -5, 3.9f, 7) : 0;
        if (a == DRUM_ROOM) {
            s.water = .28f;
            s.mill = .32f;
        }
    } else if (a == BAD_WINTER) {
        s.theme = p->table & BEAT_WINTER ? M_ROUND : M_WINTER;
        s.room = .5f;
        s.wind = p->table & BEAT_WINTER ? .06f : .5f - .1f * stovesBurning(g);
    } else if (a == ARMORY) {
        s.theme = M_ARMORY;
        s.room = .6f;
    } else if (a == LOOKING_ROOMS) {
        s.theme = M_LOOKING;
        s.room = .7f;
        s.drips = .16f;
    } else if (a == OLD_WORKINGS) {
        s.theme = M_WORKINGS;
        s.room = .56f;
        s.fire = .34f * sourceAt(DFHearth, p, 11.4f, 20, 13) + .34f * sourceAt(DFHearth, p, -11.4f, 20, 13);
        s.pipes = .18f;
    } else if (a == INN_CELLAR) {
        s.theme = M_CRYPT;
        s.room = .5f;
        s.drips = .3f;
    } else if (a == THORN_COURT) {
        s.theme = M_COURT;
        s.room = .58f;
        s.wind = .15f;
        s.drips = .2f;
    } else if (a == CHOIR) {
        // The whole hall breathes. The water keeps the same time as the picture.
        float breath = .5f - .5f * cosf(g->poseTime * DT * 2 * PI / 9);
        s.theme = M_CHOIR;
        s.room = .74f;
        s.drips = .41f;
        s.water = .16f + .3f * breath;
        s.wind = .07f + .13f * breath * nearSound(p, -9.6f, 12.6f, 11);
        s.pipes = .28f * sourceAt(DFChimes, p, 9.6f, 12.6f, 9);
        if (g->page == WATER_DOORS || g->page == WINDOW_ROPES || g->page == WATER_LIGHT || g->page == OAR_BOUT)
            s.music *= .42f;
    } else if (a == NIGHT_ROOM) {
        s.theme = M_SKYWORKS;
        s.room = .26f;
        s.pipes = .43f;
        s.mill = .36f * sourceAt(DFMill, p, 0, 6.5f, 15);
    } else if (inSkyworks(a)) {
        s.theme = seekingDawn(p) ? M_ECLIPSE : M_SKYWORKS;
        s.room = a == POST_LOFT ? .18f : .62f;
        if (a == MERIDIAN) {
            s.wind = .62f;
            s.mill = .6f * sourceAt(DFMill, p, 0, 1.3f, 19);
        } else if (a == HOURWELL) {
            s.drips = .78f;
            s.pipes = .25f + g->heron.listen * .007f;
            s.water = .65f * sourceAt(DFBrook, p, 0, .5f, 16);
        } else if (a == ORRERY) {
            s.mill = .52f * sourceAt(DFMill, p, 0, -.5f, 22);
            s.pipes = .37f * sourceAt(DFChimes, p, 0, 12.6f, 16);
        } else if (a == TIDE_GLASS) {
            s.drips = .62f;
            s.water = .36f + .48f * sourceAt(DFBrook, p, 0, 1, 11);
        } else if (a == EMBER_RISE) {
            if (!(p->skyworks & STORED_WIND)) {
                float gap = fminf(fabsf(p->z + 1), fabsf(p->z - 5.5f));
                s.wind = .34f + .92f * clamp(1 - gap / 4, 0, 1);
            }
            if (p->skyworks & FIRED_SMITH)
                s.fire = sourceAt(DFHearth, p, 6, -7.5f, 13);
            if (p->skyworks & FIRED_LAMP)
                s.fire += sourceAt(DFHearth, p, 6, 11.8f, 12);
        } else {
            s.wind = .51f * nearSound(p, 0, 12, 19);
        }
        if (g->page == CLOCK_FACE)
            s.music *= .45f;
    } else if (inCitadel(a)) {
        s.theme = M_WATCH;
        s.room = .52f;
        s.fire = a == WATCH_MESS ? .52f : a == SHIELD_FORGE ? .82f * sourceAt(DFHearth, p, 0, -4, 12) : 0;
        s.wind = a == GREAT_HALL ? .48f : .12f;
        s.mill = a == GREAT_HALL && !(p->watch & ORDER_STAYED) ? .32f * sourceAt(DFMill, p, 7.8f, 0, 12)
                 : a == SCRIPTORIUM                            ? .16f
                                                               : 0;
    } else if (places[a].underground) {
        s.theme = a == LEDGER ? M_CLOCK : M_HUSH;
        s.room = .47f;
        s.drips = a == LEDGER ? .46f : .86f;
        s.wind = .32f;
        if(inWorks(a)) {
            bool wet=p->works&RAIN_RUNNING;
            s.theme=a==PAPER_LOCK ? M_CLOCK : M_HUSH;
            s.mill=a==PUMP_HALL ? sourceAt(DFMill, p,0,0,17)*(wet?.81f:.24f) : .11f;
            s.water=a==RAIN_STAIR ? (wet?.98f:.31f) : a==PAPER_LOCK?.38f:wet?.45f:.1f;
            if (g->page==LOCK_PILOT) s.music*=.56f;
        }
        if (a == RILL)
            s.water = .54f;
        if (a == HUSH)
            s.water = .37f * sourceAt(DFBrook, p, 0, 0, 13);
        if (g->page == FERRY)
            s.crossing = 1;
    } else {
        s.theme = a == HOME ? homeTune(p, M_HEARTH) : M_HEARTH;
        s.fire = .34f + .66f * sourceAt(DFHearth, p, sites[HEARTH].x, sites[HEARTH].z, 6);
        s.room = .19f;
    }
    if (openAir(a) && a != TRAINING) {
        s.rain = weather.rain;
        s.wind += weather.wind * .4f;
        s.birds *= 1 - .84f * weather.rain;
    }
    if (p->keeper & SOUND_HORN) {
        if (a == FIELD)
            s.horn = sourceAt(DFSignal, p, 408, -34, 83);
        if (a == HOURWELL && g->heron.pulse)
            s.horn = .81f;
    }
    if (g->fight.conflict && a != MERIDIAN && !fightScore(s.theme))
        s.theme = a == VAULT || a == THORN_COURT || (a == INN_CELLAR && p->z > 3) || ((a == OLD_WORKINGS || a == UNLIT_ROOMS || a == LOOKING_ROOMS || a == ARMORY || a == BAD_WINTER) && p->z > 6) || ((a == CRYPT || a == BRIAR) && p->z > 6) || (a == GULLY && p->z > 10) || (hollowOf(a) >= 0 && p->z > HOLLOW_LINE) ? M_BOSS : M_CHASE;
    if (g->page == BRAID_PAGE && g->braid.mode != RACK_PACK)
        s.theme = g->braid.mode >= RACK_RETURN ? M_ONEBOOT : M_PULL;
    if (g->page == YARD_PAGE && g->yard.bout &&
        (g->yard.mode == YARD_FLOOR || g->yard.mode == YARD_PAUSE || g->yard.mode == YARD_RESULT))
        s.theme = M_PADDED;
    if (g->page == THURSDAY && g->midway.mode != TIN_CORD)
        s.theme = M_BUTTONROW;
    if (g->page == RAIN_PAGE && (g->rain.mode == RAIN_MARCH || g->rain.mode == RAIN_STOP))
        s.theme = M_TAMBOUR;
    if (g->page == WORKSHOP && g->bench.fighting)
        s.theme = M_PADDED;
    if (g->page == MILL_PAGE && (g->mill.mode == MILL_DUEL || g->mill.mode == MILL_HOLD))
        s.theme = M_NAUTILUS;
    if (g->page == GREEN_PAGE) {
        int page=g->green.mode;
        if (page==BELOW_WATER || page==DIVER_FOUND || page==SURFACE_LINE) {
            s.theme=M_BELOWGLASS;
            s.birds=s.wind=0;
            s.water=.49f+.106f*greenCurrent(g->green.z,g->green.depth);
        } else if (page==STAGE_FIGHT || page==STAGE_STOP)
            s.theme=M_RATTLEFIN;
        else if (page==STAGE_ENCORE || page==STAGE_RILL)
            s.theme=M_BACKTOSHOW;
    }
    if (g->page == CASE_PAGE) {
        if (g->file.kind == DEBT_FILE)
            s.theme = p->debt & BILL_STRUCK ? M_READOUT : M_TONGUETIED;
        else if (g->file.kind == SLIP_FILE)
            s.theme = p->quay & BOAT_NAMED ? M_ALLHANDS : M_TIDEHOUSE;
        else if (g->file.kind == BEARING_FILE)
            s.theme = p->passage & TRUE_NORTH ? M_OFFING : M_WEIGHER;
        else if (g->file.kind == SALT_FILE)
            s.theme = p->thirdCup & MAUD_SAFE ? M_FOURTHSEAT : M_WEIGHER;
        else if (g->file.kind == PALACE_FILE)
            s.theme = g->file.mode == FILE_ROOM || g->file.mode == FILE_TEA || g->file.mode == FILE_VISIT ||
                      g->file.mode == FILE_START ? M_WESTLIGHT : M_ISEL;
        else
            s.theme = onPlank(g) ? M_CROSSSTEP : M_BARLEYKEY;
        s.music *= onPlank(g) ? .76f : .61f;
        s.birds *= .28f;
    }
    if (g->page == FINALE && !g->endingFrom)
        s.theme = M_DAWN;
    if (g->page == PLAYBILL || g->parade.active)
        s.theme = M_PARADE;
    if (g->page == CARILLON || g->page == PAPER_FLEET)
        s.music = 0;
    if (g->page == TALK || g->page == AIRMAIL || g->page == BOOK || g->page == MOVES ||
        g->page == PAUSE || g->page == TRAVELS || g->page == CONTENTS || g->page == RECAP || g->endingFrom)
        s.music *= .65f;
    if (g->page == SLEEVE_PAGE)
        s.theme = M_TWOENDS;
    if (g->page == BAND_PAGE) // Yours is the one to listen to
        s.music *= .12f;
    if (g->band.concert) { // From wherever you are on the green
        s.theme = M_CONCERT;
        s.birds *= .4f;
        s.wind *= .5f;
    }
    return s;
}
