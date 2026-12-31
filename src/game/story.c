#include "level.h"
#include "earnings.h"
#include "memories.h"
#include "room.h"
#include "conversations.h"
const Weapon gear[] = {{SWORD, 19, 3, "Sunsteel", 0, 0},
                       {BOW, 14, 16, "Ash bow", .99f, 1.35f},
                       {STAFF, 24, 12, "Spark staff", 1.642f, 1.34f},
                       {MAUL, 28, 3, "Bell maul", 0, 0}};
int weaponCount(const Save *p) {
    return COUNT(gear) - !p->maul;
}
const Weapon *weapon(int id) {
    for (int i = 0; i < COUNT(gear); i++)
        if (gear[i].id == id)
            return &gear[i];
    return NULL;
}
int kitBonus(const Save *p, int id) {
    return weaponBonus(p, id) + troveDamage(p, id) + (p->outfit == STORMWEAVE && id == BOW ? 4 : 0);
}
int armDamage(const Save *p, int id) {
    return weapon(id)->damage + experienceBonus(p) + mastery(p, id) + kitBonus(p, id);
}
int damage(Game *g, int id) {
    return armDamage(&g->p, id);
}
static int groupFocus(const Game *g, int nearest, const int *places, int count) {
    const Save *p = &g->p;
    float focus = .934f;
    for (int j = 0; j < count; ++j) {
        int k = places[j];
        Site s = liveSite(g, k);
        float x = s.x - p->x, z = s.z - p->z, d = dist(x, z);
        if (d >= TALK_RANGE || s.area != p->area)
            continue;
        float dot = x * sinf(p->yaw) + z * cosf(p->yaw);
        if (dot > d * focus && siteStands(g, k) && visibleSite(g, p->x, p->z, k)) {
            focus = dot / d;
            nearest = k;
        }
    }
    return nearest;
}
int nearest(Game *g) {
    const Save *p = &g->p;
    float best = TALK_RANGE;
    int id = -1;
    // A chosen resident can stand closer to an object than the player's
    // shoulder. Give the explicit visit priority until A actually reaches it.
    int visit=visitingSite(g);
    if(visit>=0 && p->area==sites[visit].area) {
        Site s=liveSite(g,visit);
        if(dist(s.x-p->x,s.z-p->z)<best && visibleSite(g,p->x,p->z,visit)) return visit;
    }
    // The same for whoever the arrow's sending you to, if you've come right up
    // and you're looking at them. They might have stopped beside a rabbit. And
    // for a thing, when somebody's standing next to it with something to say.
    int sent = showNeedle(g) ? goal(g)->site : -1;
    if (sent >= 0 && sent < SITES && couldBeIn(sent, p->area) && siteStands(g, sent)) {
        Site s = liveSite(g, sent);
        float x = s.x - p->x, z = s.z - p->z, d = dist(x, z);
        if (s.area == p->area && d < 1.3f && x * sinf(p->yaw) + z * cosf(p->yaw) > .8f * d && visibleSite(g, p->x, p->z, sent))
            return sent;
    }
    int count;
    const uint16_t *ids = nearbySites(p->area, p->x, p->z, &count);
    for (int at = 0; at < count; ++at) {
        int i = ids[at];
        if (!mayReachSite(g, i))
            continue;
        Site s = liveSite(g, i);
        if (s.area != p->area || (g->parade.active && i == HOURGLASS) || (p->riding && i == ROWAN))
            continue;
        // Resolve moving sites first. Only a person or object within
        // reach can need the full story, weather and combat checks.
        // The closet can outrank a nearer pantry, so keep the full radius.
        float d = dist(s.x - p->x, s.z - p->z);
        if (d >= TALK_RANGE || !siteStands(g, i))
            continue;
        // A picks a foe in a fight. The signs in the wood can wait until it's over.
        if (i >= WILD_SIGN && i <= WILD_SIGN_END && foesNear(g, 9))
            continue;
        if (i >= CART_HIGH && i <= CART_LOW && (g->dodge || g->attack || g->y > .18f))
            continue;
        if (i >= GILT_KID && i <= HIGH_CALL && (g->dodge || g->attack || g->y > .18f))
            continue;
        if (i == CLOSET) {
            if (g->dodge || g->attack || g->y > 0)
                continue;
            // The pantry is close to the cupboard. Let a player looking at
            // the mirror select it, even from the near side of the pantry.
            float dot = (s.x - p->x) * sinf(p->yaw) + (s.z - p->z) * cosf(p->yaw);
            if (dot > .94f * d && visibleSite(g, p->x, p->z, i))
                return i;
            if (d > 1.86f)
                continue;
        }
        if (i == STORY_CHAIR && (d > 1.71f || g->dodge || g->attack || g->y > 0))
            continue;
        // At market a moving villager or the press may still be in
        // range but entirely behind the first-person camera. Keep the
        // generous reach up close and the explicit Friends visit above.
        if (g->opt.firstPerson && d > 1.55f && p->area == FIELD &&
            (actorIndex(i) >= 0 || i == PRESS_CASE || i == DUCK_PRESS || i == BUCKET_STALL) &&
            (s.x - p->x) * sinf(p->yaw) + (s.z - p->z) * cosf(p->yaw) < 0)
            continue;
        if (i == BLUE_JUG && d > 1.32f)
            continue;
        if (i == WALK_MATE) // Anything else that you've walked up to comes first
            continue;
        if (d < best && visibleSite(g,p->x, p->z, i)) {
            id = i;
            best = d;
        }
    }
    if (id < 0 && walkingWithYou(p) && g->together.area == p->area && !foesNear(g, 9)) { // Turn round to them, and they'll talk
        float x = g->together.x - p->x, z = g->together.z - p->z, d = dist(x, z);
        if (d < 1.7f && x * sinf(p->yaw) + z * cosf(p->yaw) > .8f * d)
            id = WALK_MATE;
    }
    // A visit selected in Friends has already won above. At a busy
    // supper table you can also just face the person or the place.
    if (p->area == BELLBOUGH && (id == TANSY || id == MENDER_BENCH || id == EVENING_POT))
        return groupFocus(g, id, (int[]){TANSY, MENDER_BENCH, EVENING_POT}, 3);
    if (p->area == FIELD && (id == PIP || id == INNKEEPER || id == ONION_BENCH) &&
        lidStands(p, ONION_BENCH))
        return groupFocus(g, id, (int[]){PIP, INNKEEPER, ONION_BENCH}, 3);
    // At the two striped stalls, let the traveler turn and talk to
    // either seller without first stepping away from the other one.
    if ((id == TRADER || id == BUCKET_STALL) && wheelStands(g, BUCKET_STALL))
        return groupFocus(g, id, (int[]){TRADER, BUCKET_STALL}, 2);
    // At the forge, looking at Pip's duck should not open the address
    // book behind your back. Turning to the other bench works both ways.
    if ((id == DUCK_PRESS || id == PRESS_CASE) && lidStands(p, DUCK_PRESS))
        return groupFocus(g, id, (int[]){DUCK_PRESS, PRESS_CASE}, 2);
    return id;
}
void enter(Game *g, int area, float x, float z) {
    if (!outside(area) || runningCourse(g->p.riding))
        dismount(g);
    g->p.area = area;
    g->arrived = 0;
    g->shade = (Afterlight){0};
    g->magic = (Casts){.cooldown = g->magic.cooldown, .shaftDelay = g->magic.shaftDelay};
    g->vault = (SkyWork){0};
    g->heron = (Sunbird){0};
    settleFair(g);
    if (!guidedTravel(g))
        g->pin = 0;
    g->osier.aboard = false;
    g->fair.game = g->fair.page = g->fair.warm = 0;
    g->osier.thrown = g->osier.listening = g->osier.asked = 0;
    g->fight = (Fight){.focus = -1};
    resetCoach(g);
    if (area == MERIDIAN)
        resetVesper(g);
    g->tile = -1;
    g->notice = g->skillTimer = g->foundTimer = 0;
    g->p.x = x;
    g->p.z = z;
    g->p.yaw = g->face = area ? 0 : PI;
    g->pitch = .20f;
    g->vy = g->y = 0;
    g->gait = (Locomotion){0};
    g->stride = 0;
    g->dodge = g->attack = g->cool = g->shield = 0;
    g->invul = 70;
    placeWildlife(g);
    placeListener(g);
    walkHart(g, true);
    tendFlock(g,true);
    updateNeighbors(g, true);
    // Everything that sways is drawn from this clock. After a night left on,
    // it's too big a number to count in small steps, and it all judders. A
    // doorway is a good moment to start it again. Pets count in tens of seconds.
    if (g->poseTime > POSE_HOUR)
        g->poseTime %= 600;
    g->save = 1;
    g->sound = CHIME;
}
static void award(Game *g, int flag, int coins, int xp) {
    g->p.flags |= flag;
    giveCoins(g, coins);
    gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = BELL;
}
bool needsDawn(const Save *p) {
    if(waitForWax(p))return true;
    if (p->picked != 15 || (p->flags & BEACON))
        return false;
    return (p->flags & FAVOR) ? (p->flags & REED) && p->herbs < 2 : !p->herbs;
}
// Anybody up in the isles, or under them. Some of them have been asked to a party.
static const char *isleVisit(Game *g, int i) {
    const char *yes = skyfulInvite(g, i);
    return yes ? yes : i >= DAY_OUT ? heardVisit(g, i) : i >= DARK_GAP ? skyfulVisit(g, i) : i >= UM_POT ? umVisit(g, i) : i >= TOPSY_POT ? topsyVisit(g, i) : i >= PLAY_POT ? playVisit(g, i) : i >= SEA_POT ? seaVisit(g, i) : teapotVisit(g, i);
}

#if defined(__APPLE__)
void (*crownPicked)(Game *g, int site);
#endif
// Somebody waiting for you to do a thing will say so. Ask again, and they'll
// talk about whatever else there is. After that they may say it again.
static bool saidIt(Game *g, int who, const char *line) {
    if (!line)
        return true;
    unsigned k = 2166136261u ^ (unsigned)who;
    for (const char *c = line; *c; c++)
        k = (k ^ (unsigned char)*c) * 16777619u;
    if (g->told == k) {
        g->told = 0;
        return true;
    }
    g->told = k;
    return false;
}
void interact(Game *g, int i) {
#if defined(__APPLE__)
    if (crownPicked)
        crownPicked(g, i);
#endif
    Save *p = &g->p;
    if (i >= GILT_KID && i <= HIGH_CALL) {
        sailSite(g, i);
        return;
    }
    if (isSalvage(i)) {
        openFind(g, i);
        return;
    }
    const char *line = sites[i].line;
    char echo[120];
    const Gate *gate = gateAt(i);
    if (gate) {
        const Gate *other = gateAt(gate->other);
        Point pt = arrival(other);
        int area = sites[other->site].area;
        int trail = fieldPin(g) >= 0 || wildPin(g) >= 0 || visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
        enter(g, area, pt.x, pt.z);
        g->pin=trail;
        g->face = p->yaw = atan2f(other->dx, other->dz);
        if (area == BELLBOUGH && !(p->knock & ENTERED_BOUGH)) {
            p->knock |= ENTERED_BOUGH;
            leadQuest(g, Q_KNOCK);
            g->save = 1;
        }
        if (area == BLACKROOT && !p->secondFire)
            suggestQuest(g, Q_ROOTS);
        if (area == SPINE && !(p->snow & MET_YARA))
            suggestQuest(g, Q_RIME);
        note(g, area == FIELD ? "Brindlewick" : places[area].name);
        return;
    }
    if (i >= WAYBELL && i <= WAYBELL_LAST) {
        ringWaybell(g, i);
        return;
    }
    if (p->riding)
        dismount(g);
    if (i == BEST_CAP || i == ENSIGN_TICK) {
        rivalVisit(g, i);
        return;
    }
    if (i == EAST_BARRICADE || i == STANDING_BLADE) {
        lampVisit(g, i);
        return;
    }
    if (i >= FIRST_MILE) {
        milestoneVisit(g, i);
        return;
    }
    if (i == POND_LINE) { // The same river, by way of a pipe
        cast(g);
        return;
    }
    g->sound = UI;
    sayHello(g, i);
    g->wild.ivi = IVI_CHAT;
    const char *latest = NULL;
    for (int id = Q_POST; id < QUEST_COUNT && !latest; id++) { // The post first. It's waited three hundred years
        const char *line = laterStory(id)->ask(g, i);
        latest = saidIt(g, i, line) ? NULL : line;
    }
    if (!latest)
        latest = tellLamp(g, i);
    if (!latest)
        latest = tellThread(g, i);
    if (!latest)
        latest = tellYear(g, i);
    if (!latest)
        latest = tellTune(g, i);
    if (!latest)
        latest = tellNews(g, i);
    if (latest) {
        g->page = TALK;
        g->stories.mode = 0;
        g->speaking = 0;
        g->dialog = i;
        snprintf(g->msg, sizeof g->msg, "%s", latest);
        g->notice = 0;
        return;
    }
    if (i == DADS_HAT) // Nobody there to say anything
        return;
    if (i >= NIGHT_SHUTTER && i <= POST_SIGHT) {
        line = printerInteract(g, i);
        if (!line)
            return;
    }
    if (i >= TANSY && i <= RAIN_GAUGE) {
        line = boughVisit(g, i);
        if (!line)
            return;
    }
    if (i >= MARCH_DOOR && i <= RED_STEPS) {
        line = marchVisit(g, i);
        if (!line)
            return;
    }
    if (i >= CRYPT_DOOR && i <= CLASP_STAND) {
        line = cryptVisit(g, i);
        if (!line)
            return;
    }
    if (i >= FROST_TUB && !(line = partyHelp(g, i))) {
        line = i < BRIAR_GATE  ? frostVisit(g, i)
               : i < WILD_GATE ? briarVisit(g, i)
                               : i < THORN_DOOR ? wildVisit(g, i)
                               : i < SALE_BOARD ? courtVisit(g, i)
                               : i < EMBER_GATE ? innVisit(g, i)
                               : i < DEEP_LID ? emberVisit(g, i)
                               : i < COAST_OUT ? deepVisit(g, i)
                               : i < CITY_RAFT ? coastVisit(g, i)
                               : i < ROUND_DOOR ? cityVisit(g, i)
                               : i < DAWN_LIGHT ? tableVisit(g, i)
                               : i < HOUSE_DOOR ? againVisit(g, i)
                               : i < COTTAGE_PLANS ? homesVisit(g, i)
                               : i < JUNIPER ? cottageVisit(g, i)
                               : i < BURDOCK ? companyVisit(g, i)
                               : i < HOMELY ? clubVisit(g, i)
                               : i < CALL_DOOR ? homesVisit(g, i)
                               : i < IVI_FRAMES ? callsVisit(g, i)
                               : i < GULLY_GATE ? framesVisit(g)
                               : i < ODD_PLACE ? gullyVisit(g, i)
                               : i < IZZY_BARR ? troveVisit(g, i)
                               : i < BIG_DOOR  ? skyVisit(g, i)
                               : i < STIR_POT  ? petsVisit(g, i)
                               : i == STIR_POT ? (openPot(g), NULL)
                                               : i >= GOOSE_TABLE ? letterVisit(g, i)
                                               : i >= TURN_WAYSIDE ? turnVisit(g, i)
                                               : i >= KETTLE_LIGHT ? lightVisit(g, i)
                                               : i >= THREE_BOWLS ? slateVisit(g, i)
                                               : i == BUTTON_TUB ? (openButton(g), NULL)
                                               : i >= ORCHARD_CASE && i <= PRESS_CASE ? (openParcel(g, i), NULL)
                                               : i == SOUP_CART ? (openCart(g), NULL)
                                               : i >= DROVE_SIGN ? droveVisit(g, i)
                                               : i >= DUCK_PRESS ? lidVisit(g, i)
                                               : i >= JEMIMA_CART ? wheelVisit(g, i)
                                               : i >= WEST_FLUE ? palaceVisit(g, i)
                                               : i >= RELAY_STEPS ? audienceVisit(g, i)
                                               : i >= IRON_STAIR ? furnaceVisit(g, i)
                                               : i >= KILN_GATE ? abbeyVisit(g, i)
                                               : i >= HIGH_MILE ? greyVisit(g, i)
                                               : i >= WHITE_ARCH ? ashVisit(g, i)
                                               : i >= PEAR_DOOR ? supperVisit(g, i)
                                               : i >= THREAD_TIN ? sleeveVisit(g, i)
                                               : i >= STEP_HORN ? farstepVisit(g, i)
                                               : i >= TOWN_FLAG ? quayVisit(g, i)
                                               : i >= SAND_CHART ? sandVisit(g, i)
                                               : i >= RAIN_PASSAGE ? rainVisit(g, i)
                                               : i >= SALT_TENDER && i <= BUILDERS ? shipVisit(g, i)
                                               : i >= TIN_SALT && i <= TIN_ECHO ? thursdayVisit(g, i)
                                               : i == HAMMER_TREAD ? hammerVisit(g)
                                               : i >= SEED_DOOR ? schoolVisit(g, i)
                                               : i >= DIVER_JETTY ? curtainVisit(g, i)
                                               : i >= COLD_CUP ? thirdVisit(g, i)
                                               : i >= BRAID_RACK ? braidVisit(g, i)
                                               : i >= YARD_GATE ? yardVisit(g, i)
                                               : i >= WEST_DOOR ? minuteVisit(g, i)
                                               : i >= RIVER_CASE ? riverVisit(g, i)
                                               : i >= ROOST_DOOR ? roostVisit(g, i)
                                               : i >= LOFT_OUT ? loftVisit(g, i)
                                               : i == BOOK_STAND_SITE ? (openEverybody(g), NULL) : i >= VISITOR_CHAIR ? chairVisit(g, i) : i >= WIND_BOARD ? windVisit(g, i) : i >= KIND_SIT ? kindVisit(g, i) : i >= WARM_RIDE ? warmVisit(g, i) : i >= OFFICE_DOOR ? postVisit(g, i) : i >= HILL_STILE ? hillVisit(g, i) : i >= TEA_BALL ? isleVisit(g, i) : i >= LANE_GATE ? snowfairVisit(g, i) : i >= OSIER_STEPS ? osierVisit(g, i) : i >= WALK_HATS ? togetherVisit(g, i) : i >= PARLOR_DOOR ? parlorVisit(g, i) : i >= QUAVER ? bandVisit(g, i) : i >= YEAR_WHEEL ? yearVisit(g, i) : i >= BOTTOM_DRAWER ? threadsVisit(g, i) : i >= SECOND_BOOK ? hollowVisit(g, i) : i >= SNUG_DOOR ? snugVisit(g, i) : i >= HOMEWARD_LAMP ? islesVisit(g, i) : i >= SHOW_JUDGE ? showVisit(g, i) : tackleVisit(g, i);
        if (!line)
            return;
    }
    if (i >= CHOIR_STEPS && i <= OAR_RACK) {
        line = choirVisit(g, i);
        if (!line)
            return;
    }
    if (i >= DOTS_LOG && i <= HOLT) {
        line = trackVisit(g, i);
        if (!line)
            return;
    }
    if (i == QUAY_LINE || i == STEP_LINE) {
        if (!trackSiteOpen(p, i)) {
            note(g, i == QUAY_LINE ? "Set the row boats before fishing here."
                                   : "Set the market boats before fishing here.");
            return;
        }
        castAt(g, i == QUAY_LINE ? QUAY_WATER : STEP_WATER);
        return;
    }
    if (i == WARDEN_BOARD) {
        if (!(p->hold & OWL_BADGE)) {
            line = "A cork board with eleven pins and no paper. Someone has written 'Lamps first. "
                   "Then work. - B.' in very tidy chalk.";
        } else {
            openContents(g);
            showLeads(g);
            g->index.work = true;
            return;
        }
    }
    if (i >= HOLD_DOOR && i <= BIG_WOLF) {
        line = i == BIG_WOLF ? patDumpling(g) : holdVisit(g, i);
        if (!line)
            return;
    }
    if (i >= BASS_ROOT && i <= BREAD_ROOT) {
        line = listenRoot(g, i);
        if (!line)
            return;
    }
    if (i >= HOBB && i <= TOLL_RULE) {
        amberAct(g, i);
        return;
    }
    if (i >= CART_HIGH && i <= CART_LOW) {
        cartVisit(g, i);
        return;
    }
    if (i == NOTICEBOARD) {
        openContents(g);
        showLeads(g);
        return;
    }
    if (i >= DIAL_RETURN && i <= COURT_LIFT) {
        line = heronInteract(g, i);
        if (!line)
            return;
    }
    if (i >= SKY_STAIRS && i <= LOFT_CRADLE) {
        line = skyInteract(g, i);
        if (!line)
            return;
    }
    if (i >= HALL_DOOR && i <= TINY_BOOTS) {
        line = watchDoor(g, i);
        if (!line)
            return;
    }
    if (i >= CLASS_EXIT && i <= CLASS_PANTRY) {
        line = classVisit(g,i);
        if (!line) return;
    }
    if (i >= MILL_UP && i <= SPAN_UP) {
        line=worksVisit(g,i);
        if (!line) return;
    }
    if (i >= WICK && i <= FOX_PERCH) {
        line = forestVisit(g, i);
        if (!line)
            return;
    }
    if (i >= YARA && i <= WIND_SHELTER) {
        line = winterVisit(g, i);
        if (!line)
            return;
    }
    if (i >= TIDE_DOOR && i <= DIADEM) {
        line = countHours(g, i);
        if (!line)
            return;
    }
    if (i == ORLA || i == WEST_CISTERN || i == EAST_CISTERN || i == PADDLE_HOUSE ||
        i == FOAM_SHELF) {
        line = workMill(g, i);
        if (!line)
            return;
    }
    if (i >= AMA && i <= APPLE_GREEN) {
        line = orchard(g, i);
        if (!line)
            return;
    }
    if (i >= HUSH_UP && i <= TALLY) {
        line = below(g, i);
        if (!line)
            return;
    }
    const char *thanks = handOver(g, i);
    if (!thanks)
        thanks = askAlong(g, i);
    if (thanks) {
        g->page = TALK;
        g->stories.mode = 0;
        g->speaking = 0;
        g->dialog = i;
        snprintf(g->msg, sizeof g->msg, "%s", thanks);
        g->notice = 0;
        return;
    }
    int parlor = parlorAt(i); // What it says on the door, the first time, and then you go in
    if (parlor >= 0 && parlorOpen(p, parlor)) {
        if (sawParlor(p, parlor) || g->knocked == i) {
            goInside(g, FIRST_PARLOR + parlor);
            return;
        }
        g->knocked = i;
    }
    switch (i) {
    case BESS:
    case KIT:
        line = coastWelcome(g, i);
        break;
    case SALT_ROOST:
    case REED_BEACON:
    case KITE_BEACON:
    case LOFT_BEACON:
        line = raiseLamp(g, i);
        if (!line)
            return;
        break;
    case EDA:
    case JORY:
        line = i == JORY ? bellWord(g, i) : NULL;
        if (!line)
            line = garlandVisit(g, i);
        if (!line)
            line = familyGreeting(g, i);
        break;
    case PARADE_DRUM:
        playbill(g);
        return;
    case WATCH_DOOR:
    case WATCH_EXIT:
    case HOURGLASS:
        visitWatch(g, i);
        return;
    case SAGE:
    case PIP:
    case GUARD:
    case STRANGER:
        line = villageRequest(g, i);
        break;
    case FOLDING_BENCH:
        line = launchVisit(g);
        if (!line) return;
        break;
    case CHIMES:
        if (p->tales & PIPES) {
            startRecital(g);
            return;
        }
        if (p->tales & SCORE)
            line = "Four empty hooks. Pip has the pipes. Take Una's notes to the apprentice "
                   "before you play.";
        else if (p->histories == 3)
            line = "The little marks on the hooks match both records. Show them to Una, the "
                   "scholar by the clocks.";
        break;
    case KEEPER: {
        bool first = !(p->flags & HEARD);
        if (first)
            award(g, HEARD, 0, 5);
        if ((p->flags & PAID) && !(p->flags & DEED))
            line = "I left the key in the door. Look south of Talla's anvil for the blue roof. "
                   "Step inside and that little cottage is yours.";
        else if ((p->flags & PAID) && homeWords(p, i))
            line = homeWords(p, i);
        else if (p->flags & PAID)
            line = (p->flags & COMPANION)
                       ? "That little dragon sings in its sleep. Our bell answers every note."
                       : "Look up! Our little bell dragon keeps watch. No more cold nights.";
        else if ((p->flags & (ARMED | PRINTS | WOOD | HATCH)) == (ARMED | PRINTS | WOOD | HATCH)) {
            // A traveler can visit the tower before ever meeting Orrin.
            // A single conversation should close the whole investigation.
            award(g, PAID, 35, 40);
            line = g->receipt.purseFull
                       ? "So it was Cinder singing through the empty bell! Take what fits. "
                         "The cottage south of the forge is yours. Welcome home."
                       : "I buried the clapper myself. So it was Cinder singing through the empty bell! "
                         "Take 35 coins and the cottage south of the forge. Welcome home.";
        } else if (p->flags & HATCH) {
            if (!(p->flags & ARMED))
                line = "Cinder is awake! Ask Talla for weapons. The road north still needs you.";
            else if (!(p->flags & PRINTS))
                line = "So the little voice was Cinder! One thing puzzles me. What made those "
                       "glass tracks just over the north bridge?";
            else
                line = "I can hear Cinder singing! Help me make the road safe now. The stone "
                       "hound still guards the path to the tower.";
        } else if (!(p->flags & ARMED)) {
            if (p->flags & PRINTS)
                line = "Glass tracks, you say? I buried the clapper myself. What woke the bell? "
                       "Ask Talla for a blade before you head back north.";
        } else if (!(p->flags & PRINTS))
            line = "I buried the clapper. Something else woke our bell. Can you read the marks "
                   "just across the north bridge?";
        else if (!(p->flags & WOOD))
            line = "The stone hound is still on the road above the north bridge. Help me make "
                   "that path safe again.";
        else if (p->flags & BOSS)
            line = "You woke the brass keeper? My grandfather said it guarded a nest. "
                   "Listen for a little voice beyond it.";
        else
            line = "Pip heard a second note under the hill. Try the door at the foot of the watchtower.";
        break;
    }
    case SMITH:
        if (!(p->flags & ARMED)) {
            award(g, ARMED, 0, 5);
            p->weapon = SWORD;
            if (p->flags & PRINTS)
                line = "A sword, a bow and a spark staff. Left and Right change the grip. "
                       "That glass you found came from the watchtower road.";
        } else {
            openShop(g, ANVIL);
            return;
        }
        break;
    case BLUE_JUG:
        pullUpChair(g);
        return;
    case INNKEEPER:
        if (waitForWax(p))
            line = "I know those folds. You want beeswax and sky glass? I can wake you at dawn. The kettle and the bed are free.";
        else if (needsDawn(p))
            line = "The blue flowers open at first light. Come sit by the kettle. I can wake you at dawn. No charge.";
        else if (p->breakfast && homeWords(p, i)) // Bigger news than the ladle
            line = homeWords(p, i);
        else if (rememberLadle(p, i))
            line = rememberLadle(p, i);
        else if (homeWords(p, i))
            line = homeWords(p, i);
        else if (g->folk[INNKEEPER].activity == BRING_ONIONS && !(p->fold & WOOL_GIFT))
            line = "One for the onion soup, one for the gravy, and these three for crying over the price.";
        else if ((p->postscript & SHARED_MORNING) && !betweenBreakfasts(p))
            line = "There were three spoons on my table this morning. I know I set out two. Do you suppose she brings her own?";
        else if ((p->lid & MARN_FED) && supperTime(p))
            line = p->lid & TAP_TWICE ? "Two knocks and the street comes out. There's always room on the end."
                                       : "Pip does the knock now. Only once. It means the next bowl is mine.";
        else if (lidOpen(p) && !(p->lid & PIP_DESIGN))
            line = "I should get back to the stove. Pip asked why my bowl's always cold. Last I saw, there was a duck on the drawing board.";
        else if ((p->postscript & SHARED_MORNING) && (p->inn & INN_OPENED) && (p->sunrises & 1))
            line = "Hettie asked me to check you're sitting down to eat, now you've got the inn. I told her she could come over and ask you herself.";
        else if ((p->inn & INN_OPENED) && (p->sunrises & 1))
            line = "Hettie's place is open again? And it's YOURS? Then listen. Warm the plates. "
                   "Never run out of jam. And sit down now and then. I forgot that one.";
        else if (p->fold & WOOL_GIFT)
            line = "Len put a pink thread in my buttonhole. At seven the ewes go up the hill to "
                   "find some more. Want to see them? I can wake you at six.";
        else if (metBefore(p,i)) {
            int hour = localMinute(p)/60;
            line = hour < 6 || hour >= 19
                       ? "You're back. I left a lamp in the window. Want to stay till morning? "
                         "We can make tea at the fire if you have two starblooms."
                   : p->tales & PIPES
                       ? "Did you hear the bell this morning? One note sounded so familiar I "
                         "nearly called out, 'Soup's on!'"
                       : "Two starblooms for tea. Pour a little into the cup first to warm it. "
                         "I saved your seat by the fire.";
        }
        break;
    case SHEPHERD: {
        const char *wool = pinkWool(g);
        if (wool)
            line = wool;
        else if (p->flags & BEACON)
            line = "The lambs have blue tongues now. But they sleep like stones! "
                   "Hear that hum? Reed's lamp is singing to the bell.";
        else if (p->flags & REED)
            line = p->herbs >= 2
                       ? "Two blooms! Take those to the lantern west of Reed's burrow. "
                         "I'll watch for the light from here."
                       : p->picked == 15
                             ? "No blooms left? Ask Marn to wake you at dawn. You'll need two "
                               "to light the lantern west of Reed's burrow."
                             : "Reed likes to watch the lamps. Take two starblooms to the "
                               "lantern west of her burrow.";
        else if (p->flags & FAVOR)
            line = "The lambs are sleeping. Reed's still out there. Look for a rabbit with "
                   "a brass collar just west of the fishing spot.";
        else if (p->herbs) {
            p->herbs--;
            award(g, FAVOR, 10, 20);
            line = g->receipt.purseFull
                       ? "You can't fit all ten. Thanks for the bloom! Look for Reed, my rabbit, west of the fishing spot."
                       : "Ten coins for that bloom! Look for Reed, my rabbit, west of the fishing spot.";
        }
        break;
    }
    case BURROW:
        if (p->flags & REED)
            line = "Reed always comes back to this bank to listen for the lamps.";
        else if (!(p->flags & FAVOR))
            line = "A rabbit with a tiny brass collar! The tag says 'If lost, ask Len about the "
                   "lamps.'";
        else {
            award(g, REED, 0, 10);
            line = "Reed joins you! A tiny map on her collar shows a lantern farther west on this "
                   "bank. Bring two starblooms.";
        }
        break;
    case LANTERN:
        if (p->flags & BEACON)
            line =
                "Reed's lamp shines again. The bell now restores health to anyone resting nearby.";
        else if (!(p->flags & REED))
            line =
                "A print like a rabbit's paw seals the glass. Find its owner along this riverbank.";
        else if (p->herbs < 2) {
            char pet[7];
            nameText(p->rabbitName, pet);
            const char *need = p->herbs ? "One more starbloom will light it." : "Bring two starblooms to light it.";
            if (following(p, HARE))
                snprintf(echo, sizeof echo, "%s lifts the latch. %s", *pet ? pet : "Reed", need);
            else
                snprintf(echo, sizeof echo, "The latch lifts under your thumb. A paw print in the dust! %s", need);
            line = echo;
        } else {
            p->herbs -= 2;
            award(g, BEACON, 18, 40);
            line = g->receipt.purseFull
                       ? "The bell sings back across the valley. Its light heals you now. You can't fit all of Len's gift in your purse."
                       : "The bell sings back across the valley. Its light heals you now. Len left 18 coins beneath the wick.";
        }
        break;
    case CLOSET:
        openCloset(g);
        return;
    case STORY_CHAIR:
        sitDown(g);
        return;
    case LOOM:
        openLoom(g);
        return;
    case HEALER:
        p->hp = 100;
        if ((p->listener & WINTER_WORD) && !(p->listener & MOSS_GIFT) &&
            (p->tracked == Q_LISTENER || p->softStep || p->sketches != 15))
            line = tellIvi(g);
        else if (p->nightlight && (p->softStep || p->sketches != 15))
            line=lampStory(lampKind(p));
        else if (p->hillside && (p->softStep || p->sketches!=15))
            line="Tor can see one pear tree from his bed. Could we make a lamp from your drawing? Give him a little more of the world.";
        else if (p->tracked == Q_TOR && (p->softStep || p->sketches != 15))
            line = "Tor wants a paper lamp. We need one drawing. Goose, owl, ibex or crab. Shall "
                   "we look at the patterns?";
        else if (p->softStep)
            line = "Your drawings are up by the beds. Little Tor has been teaching his feet to "
                   "walk like a fawn.";
        else if (p->sketches == 15) {
            p->softStep = 1;
            g->wild.ivi = IVI_STEPS;
            gainExperience(p, 35);
            g->save = 1;
            line = "All four! Watch the fawn's feet. That's how you move quietly. Hold L1 to slip "
                   "past wild things before they see you.";
        } else if (p->sketches || p->tracked == Q_WILD)
            line = "The children here can't go out yet. Draw them four animals? Face "
                   "one and hold L1 still for a moment.";
        else if ((p->wheel & GOODS_IN) && g->folk[TRADER].activity == BRING_ONIONS &&
                 !g->folk[TRADER].moving)
            line = "His onions, my honey cordial. Jemima made us a pail with a little lip. See? Even the last drop goes in the bottle.";
        g->sound = CHIME;
        break;
    case TRADER: {
        // Keep the first Toll House pass and its reward ahead of general shop talk.
        bool owed = p->carriage == CART_DELIVERED && (!roadOpen(p) || (p->towpath & ROAD_PASS));
        const char *road = owed ? cartThanks(g) : lostRoadDialogue(g, i);
        if (road)
            line = road;
        else if (g->folk[TRADER].activity == BRING_ONIONS)
            line = (p->wheel & GOODS_IN)
                ? "I bring Ivi onions. She fills Jemima's pail with honey cordial. I asked for a taste. She made me wash my hands twice."
                : "Ivi asked for a string of onions. Pip needs them for a lesson on tears. I hope it's a short one.";
        else if (p->fish && completed(p, Q_ADDRESS) && !(p->parcels & (TRADE_SENT << INN_TRADE)))
            line = "Four coins a trout from me. Hettie will pay seven for the first one. Send it from the press by the forge.";
        else if ((p->parcels & TRADE_SENT) && !p->fish)
            line = p->wheel & VICO_RECEIPT
                 ? "Jemima read the press through your glass from here. How did I ever think the woman needed spectacles?"
                 : "I can read Talla's new press right across the square. She's put my name on a stack of EMPTY boxes.";
        else if (completed(p, Q_ADDRESS) && !p->fish)
            line = "Talla needs sky glass. I sell it for eleven, but it's free if you mine your own on the watchtower road.";
        else if (p->fish)
            line = "Fresh trout! I'll give you four coins for each one. You can also cook them "
                   "with honey inside the inn.";
        break;
    }
    case TRACK: {
        bool first = !(p->flags & PRINTS);
        if (first)
            award(g, PRINTS, 0, 10);
        if (rowansChain(p))
            line = "Two cuts in the brass. Just like the keeper's chain! And the chip in the toe. "
                   "Rowan came this way with one end still round his foot.";
        else if (p->sunhart & FED_ROWAN)
            line = "That bite out of one toe! Rowan came this way, running from his shadow. "
                   "A broken link lies in the glass. Two little cuts in the brass.";
        else if (!first && (p->sunhart & MET_AMA))
            line = "One toe with a chip out of it. Ama's sunhart might let you look at his feet "
                   "if you bring him lunch.";
        else if (!first) {
            if (p->flags & PAID)
                suggestQuest(g, Q_RIDE);
            line = "The prints go over the bridge, through the village and away down the west road. "
                   "Somebody was in a hurry to get home. Walk beside them. They light up.";
        }
        break;
    }
    case TOWER:
        p->flags |= OPEN;
        enter(g, HUSH, 0, -10.75f);
        note(g, "The Hush Below");
        return;
    case EXIT:
        enter(g, FIELD, 8, 62);
        return;
    case DOOR:
        enter(g, INN, -.743f, -1.19f);
        return;
    case RETURN:
        enter(g, FIELD, -12, 0);
        return;
    case LEAVE:
        enter(g, FIELD, 10, -17);
        // An invitation also owns its route through the next save.
        // Restoring just the pin here used to lose the name at the door.
        if (p->tracked == Q_BELL && !(p->mill & COUNTED) && !g->pin && !p->followFriend) {
            trackQuest(g, Q_RIVER);
            note(g, "A letter from Orla at Bellwater mill");
        }
        return;
    case COTTAGE:
        if (!(p->flags & PAID))
            line = (p->flags & HATCH)
                       ? "The door is locked. Ask Orrin by the bell about this cottage."
                       : "A brass keyhole, shaped like the village bell.";
        else {
            p->flags |= DEED;
            enter(g, HOME, 0, -1.19f);
            return;
        }
        break;
    case BED: {
        const int guest = roostGuest(p);
        const bool tuckedIn = (p->roost & ROOST_READ) && !roostTray(p);
        passTime(p, DAY_TICKS - p->clock);
        p->hp = 100;
        p->catchWait = 0;
        if (p->crop)
            p->crop = 3601;
        line = p->crop ? "Fresh light fills the valley. The starblooms have opened."
                       : "Fresh light fills the valley. There's a sparrow in the gutter, having a bath.";
        if (tuckedIn && roostGuest(p) != guest) {
            snprintf(echo, sizeof echo, "%s %s is at the door.", roostGoodMorning(guest), roostName(roostGuest(p)));
            line = echo;
        }
        g->save = 1;
        break;
    }
    case STORE:
        openPantry(g);
        return;
    case HEARTH:
        openShop(g, KITCHEN);
        return;
    case HIVE1:
    case HIVE2:
    case GLASS1:
    case GLASS2:
    case HONEY_ORCHARD:
    case GLASS_BANK:
    case DRY_FORD:
        collect(g, sourceAt(i));
        return;
    case FISH:
    case WISH_POOL:
        cast(g);
        return;
    case CHEST:
        if (p->flags & FOUND) {
            line = "Just the note now. 'May the sun never find us.'";
            break;
        }
        line = packFind(p, 12, SUN_TEA, 2, "Your bag is full. Leave room for two teas.");
        if (line)
            break;
        award(g, FOUND, 0, 10);
        line = "Two teas and twelve coins. A note reads 'May the sun never find us.'";
        break;
    case GARDEN:
        if (!(p->flags & DEED))
            line = "A little plot belongs to the cottage.";
        else if (!p->crop && p->herbs) {
            p->herbs--;
            p->crop = 1;
            g->save = 1;
            line = "Planted! Come back in a minute or sleep until dawn.";
        } else if (p->crop == 3601 && p->herbs <= 96) {
            p->crop = 0;
            p->herbs += 3;
            train(g, CRAFT, 3);
            g->save = 1;
            line = "Three fresh starblooms!";
        } else
            line = p->crop == 3601 ? "All three are ready. Make room for three starblooms in your pack."
                   : p->crop ? "Still growing. Come back in a minute, or sleep in the cottage."
                   : p->storedHerbs ? "Bring one starbloom from your pantry and plant it here."
                                    : "Plant one starbloom here.";
        break;
    case HERB1:
    case HERB2:
    case HERB3:
    case HERB4:
        if (changeStock(p, STARBLOOM, 1)) {
            p->picked |= 1 << (i - HERB1);
            g->sound = CHIME;
            note(g, "Starbloom collected");
            g->save = 1;
        } else
            note(g, "No room for blooms");
        return;
    case SUN:
    case MOON:
    case STAR: {
        int order[] = {MOON, STAR, SUN};
        if (p->puzzle == 3)
            line = "The seal stands open.";
        else if (i == SUN && p->puzzle == 2 && !p->weapon)
            line = "Something heavy turns in the dark. Better bring a blade. Take the south stairs and ask Talla. The two lights will keep.";
        else if (i == order[p->puzzle]) {
            p->puzzle++;
            g->sound = BELL;
            g->save = 1;
            note(g, p->puzzle == 3   ? "The keeper wakes!"
                    : p->puzzle == 1 ? "Moon lit. One last star..."
                                     : "Star lit. What follows night?");
            if (p->puzzle == 3)
                g->notice = 51;
            return;
        } else {
            line = p->puzzle == 2 ? "Two lights. One thing left to do. Wake the morning."
                 : p->puzzle == 1 ? "The moon keeps shining. What tiny light comes just before the sun?"
                                  : "The stones stay dark. The moon comes out first. Then a star. Then the sun.";
        }
        break;
    }
    case NEST:
        if (p->flags & HATCH) {
            char pet[7];
            nameText(p->drakeName, pet);
            const char *words =
                watchesTown(p) ? "An empty shell. Far overhead, the bell answers %s. Brindlewick "
                                 "will be warm tonight."
                : following(p, BELLWING)
                    ? p->melody == VERSES ? "%s sings the whole tune from Pip's chimes. This time "
                                            "you can sing the last three notes together."
                      : p->tales & SCORE ? "%s sings into the shell. Those are the first three "
                                           "notes on Una's page!"
                      : p->histories & 2 ? "%s sings into a blue curl of shell. Three notes. Three "
                                           "marks by the smallest line on the height chart."
                                         : "%s sings into a blue curl of shell. Three notes, each "
                                           "higher than the last. The hollow shell sings back."
                : p->flags & DEED ? "The broken shell is cool. %s is resting at the cottage."
                                  : "The broken shell is cool. %s is resting at the village bell.";
            snprintf(echo, sizeof echo, words, *pet ? pet : "Cinder");
            line = echo;
        } else if (!(p->flags & BOSS))
            line = p->puzzle == 3 ? "The brass keeper holds a chain. Two cuts in each link. Wait for a gap between its blows."
                 : !p->weapon ? "A brass chain runs to a sleeping giant. A red thread catches on its hand. Talla at the forge will know what to do."
                              : "Brass chains bind the shell. Two little cuts in every link. Three stones bear the signs of the sky.";
        else {
            g->page = CHOICE;
            g->dialog = NEST;
            g->hatching = 90;
            g->row = 0;
            return;
        }
        break;
    }
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->dialog = i;
    snprintf(g->msg, sizeof g->msg, "%s", line);
    g->notice = 0;
}
