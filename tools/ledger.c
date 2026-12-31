// Development only. Print the compiled identities in the order the game uses.
// Nothing here inspects a player's files or goes into the handheld program.
#include "barrow.h"
#include "conversations.h"
#include "roster.h"
#include "itinerary.h"
#include "room.h"
#include "mixer.h"
#include <assert.h>
#include <stdlib.h>

static const char *label(const char *s) {
    if (!s)
        return "";
    assert(!strpbrk(s, "\t\r\n"));
    return s;
}

// These are paired interactions, not all transitions. A voyage or a fall
// may reach the same place without passing either threshold.
static void doors(void) {
    puts("#doors\tid\tsite\texit\tkind\thost\tagain");
    int n = 0;
    static const int local[] = {DILLY, -1, TOR_SITE, TIBB, MABEL, COBB};
    _Static_assert(COUNT(local) == HOUSEHOLDS, "Check the Brindlewick residents");
    for (int i = 0; i < HOUSEHOLDS; i++) {
        assert(houseOf(sites[HOUSE_OUT + i].area) == i);
        printf("%d\t%d\t%d\tvillage\t%d\t%d\n", n++, HOUSE_DOOR + i, HOUSE_OUT + i, local[i], HOMELY + i);
    }
    for (int i = 0; i < ANY_CALL; i++) {
        int room = callArea(i);
        assert(callOf(room) == i && sites[callDoor(i)].area == callTown(i) && sites[callOut(i)].area == room);
        printf("%d\t%d\t%d\tvisit\t%d\t%d\n", n++, callDoor(i), callOut(i), visitHost(i), callAgain(i));
    }
    static const struct {
        int enter, leave;
        const char *kind;
    } pair[] = {
        {DOOR, RETURN, "inn"}, {PEAR_DOOR, PEAR_OUT, "yard"}, {COTTAGE, LEAVE, "home"},
        {ATTIC_LADDER, ATTIC_DOWN, "home"}, {SUN_DOOR, SUN_OUT, "home"},
        {CELLAR_HATCH, CELLAR_OUT, "home"}, {BIG_DOOR, BIG_OUT, "home"},
        {YARD_DOOR, YARD_OUT, "yard"}, {SNUG_DOOR, SNUG_OUT, "home"},
        {ROOST_DOOR, ROOST_OUT, "home"}, {WEST_DOOR, WEST_OUT, "home"},
        {INN_DOOR, INN_EXIT, "inn"}, {INN_HATCH, CELLAR_STAIRS, "cellar"},
        {WATCH_DOOR, WATCH_EXIT, "training"}, {YARD_GATE, DRILL_OUT, "training"},
        {SHED_DOOR, SHED_OUT, "workshop"}, {OFFICE_DOOR, OFFICE_OUT, "post"},
        {ROAD_DOOR, ROAD_BACK, "post"}, {CHUTE_BACK, LOFT_CHUTE, "chute"},
        {SALT_HATCH, SCALE_OUT, "trade"}, {SEED_DOOR, NURSERY_OUT, "garden"},
        {SHIP_STAIR, GALLEY_STAIR, "galley"}, {DARK_GAP, DARK_OUT, "game"},
        {SCHOOL_DOOR, HALLWAY_OUT, "school"}, {CUPBOARD_DOOR, CUPBOARD_OUT, "game"},
    };
    for (int i = 0; i < COUNT(pair); i++)
        printf("%d\t%d\t%d\t%s\t-1\t-1\n", n++, pair[i].enter, pair[i].leave, pair[i].kind);

    // Structures with shared world coordinates. A second view of the upside-down
    // houses from below still shows the same homes.
    // The upper floors in the March are above the water, not extra rooms.
    puts("#buildings\tid\tarea\trow\tx\tz\thalf_width\thalf_depth\tshape\tuse");
    n = 0;
    for (int i = 0; i < nhouses; i++) {
        House h = houses[i];
        printf("%d\t%d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\tbox\tstreet\n", n++, FIELD, i, h.x, h.z, h.w, h.d);
    }
    for (int i = 0; i < nMarchHouses; i++) {
        House h = marchHouses[i];
        printf("%d\t%d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\tbox\tsubmerged\n", n++, MARCH, i, h.x, h.z, h.w, h.d);
    }
    for (int i = 0; i < LAKE_HOUSES; i++)
        printf("%d\t%d\t%d\t%.3f\t%.3f\t2.900\t2.900\tbox\tlake\n", n++, OSIER_TOWN, i, lakeHouses[i].x, lakeHouses[i].z);
    for (int i = 0; i < nTideHouses; i++) {
        const TideHouse *h = tideHouses + i;
        printf("%d\t%d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\tbox\t%s\n", n++, FIELD, i, h->x, h->z, h->w, h->d,
               saltDoor(h) >= 0 ? "quay" : tideFront(h) > 0 ? "nets" : "fish");
    }
    for (int i = 0; i < deepWallCount; i++) {
        const CryptWall *h = deepWalls + i;
        printf("%d\t%d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\tdome\t%s\n", n++, UNDERDEEP, i, h->x, h->z, h->wide, h->deep,
               nestDoor(h) >= 0 ? "nest" : "bed");
    }
    for (int i = 0; i < TOP_HOUSES; i++) {
        const TopThing *h = topHouses + i;
        printf("%d\t%d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\tround\ttopsy\n", n++, TOPSIDE, i, h->x, h->z, h->r, h->r);
    }
}

static void roadside(void) {
    puts("#waymarks\tid\tkind\tx\tz\tname\treading\tpointer");
    for (int i = 0; i < NMARKS; i++) {
        const Waymark *m = waymarks + i;
        printf("%d\t%d\t%.3f\t%.3f\t%s\t%s\t%s\n", i, m->kind, m->x, m->z,
               label(m->name), label(m->line), label(destinations[i + 1].name));
    }
    puts("#signs\tid\tkey\tname\tx\tz\tarms");
    for (int i = 0; i < nsigns; i++) {
        const Sign *s = signs + i;
        printf("%d\t%d\t%s\t%.3f\t%.3f\t%d\n", i, s->key, label(s->name), s->x, s->z, s->count);
    }
    puts("#fingers\tsign\trow\tmark\tcarving\tclue\tpoints");
    for (int i = 0; i < nsigns; i++) {
        const Sign *s = signs + i;
        for (int k = 0; k < s->count; k++) {
            const Finger *f = s->hands + k;
            assert(f->destination >= SIGN_BELL && f->destination < NMARKS);
            const Destination *v = destinations + 1 + f->destination;
            printf("%d\t%d\t%d\t%s\t%s\t%d\n", i, k, f->destination, label(v->carving), label(v->clue), f->count);
        }
    }
}

// Static foot clearance. Compare like centers, including blocked
// cells. Reachability, variants and moving residents come from the
// independent walking test. Equal masks say nothing about appearance.
static void floors(void) {
    puts("#floors\tid\tarea\tcolumns\trows\tmask");
    int row = 0;
    for (int i = 0; i < AREAS; i++) {
        if (i == KITE_SEA || outside(i) || openAir(i))
            continue;
        int w = (int)(places[i].width * 2), d = (int)(places[i].depth * 2);
        printf("%d\t%d\t%d\t%d\t", row++, i, 2 * w + 1, 2 * d + 1);
        unsigned bits = 0, n = 0;
        for (int z = -d; z <= d; z++)
            for (int x = -w; x <= w; x++) {
                bits = bits * 2 + !solid(i, x * .5f, z * .5f, .32f);
                if (++n == 4) {
                    putchar("0123456789abcdef"[bits]);
                    bits = n = 0;
                }
            }
        if (n)
            putchar("0123456789abcdef"[bits << (4 - n)]);
        putchar('\n');
    }
}

static void geography(void) {
    puts("#areas\tid\tname\tlandscape\tlocal_map\tunderground\topen_air\twidth\tdepth");
    for (int i = 0; i < AREAS; i++) {
        Place p = places[i];
        printf("%d\t%s\t%d\t%d\t%d\t%d\t%.3f\t%.3f\n", i, label(p.name), surveyIndex(i),
               ownMap(i), p.underground, openAir(i) || outside(i), p.width, p.depth);
    }
    puts("#sites\tid\tarea\tx\tz\tname\tactor\tgate_to\tintroduction");
    for (int i = 0; i < SITES; i++) {
        Site s = sites[i];
        const Gate *road = gateAt(i);
        printf("%d\t%d\t%.3f\t%.3f\t%s\t%d\t%d\t%d\n", i, s.area, s.x, s.z,
               label(s.name), actorIndex(i), road ? road->other : -1, !!(s.line && *s.line));
    }
    puts("#bells\tid\tname\tsite\tmap_area\tfrom\tdanger");
    for (int i = 0; i < FAR_STOPS; i++) {
        FarStop f = farStops[i];
        printf("%d\t%s\t%d\t%d\t%d\t%d\n", i, label(bellName(i)), bellSite(i), f.area, f.from,
               f.danger);
    }
    puts("#landmarks\tid\tsite\tname\tflag");
    for (int i = 0; i < nlandmarks; i++)
        printf("%d\t%d\t%s\t%u\n", i, landmarks[i].site, label(landmarks[i].name), landmarks[i].flag);
    puts("#fishing\tid\tsite\tarea\tx\tz");
    for (int i = 0; i < SPOTS; i++) {
        FishingSpot f = fishingSpots[i];
        printf("%d\t%d\t%d\t%.3f\t%.3f\n", i, f.site, f.area, f.x, f.z);
    }
    puts("#forage\tid\tsite\titem\tbit");
    for (int i = 0; i < nforage; i++)
        printf("%d\t%d\t%d\t%d\n", i, forage[i].site, forage[i].item, forage[i].bit);
}

static void daybook(void) {
    // Actor indices describe bodies, not all speakers. Maud has her own
    // instance of Neighbor. Include every timed site, even off the roster.
    puts("#calendar\tid\tday\tminute");
    printf("0\t%d\t%d\n", DAY_TICKS, MINUTE_TICKS);
    puts("#rounds\tid\tsite\tbody\tordinary\tporch\tname");
    int row = 0;
    for (int site = 0; site < SITES; site++) {
        int body = actorIndex(site);
        if (body < 0 && !plans[site].count)
            continue;
        assert(body < 0 || actorSite(body) == site);
        int rain = site < COUNT(porch) ? porch[site].count : 0;
        printf("%d\t%d\t%d\t%d\t%d\t%s\n", row++, site, body, plans[site].count, rain, label(sites[site].name));
    }
    puts("#hours\tid\tsite\tporch\ttick\tuntil\tx\tz\tmoving\thome\tactivity\tcaption");
    row = 0;
    for (int wet = 0; wet < 2; wet++) {
        for (int site = 0; site < (wet ? COUNT(porch) : SITES); site++) {
            Plan plan = wet ? porch[site] : plans[site];
            for (int j = 0; j < plan.count; j++) {
                const Stop *a = &stops[plan.start + j];
                int until = j + 1 < plan.count ? a[1].tick : DAY_TICKS;
                printf("%d\t%d\t%d\t%d\t%d\t%.5f\t%.5f\t%d\t%d\t%u\t%s\n",
                       row++, site, wet, a->tick, until, a->at.x, a->at.z,
                       a->moving, a->home, a->activity, label(a->caption));
            }
        }
    }
    assert(row == COUNT(stops));
}

static void life(void) {
    puts("#people\tid\tsite\tname\trole\tplace\tjudge\tpet");
    for (int i = 0; i < FOLK_PAGES; i++) {
        FolkPage person = everybody[i];
        Plate p = folio[LEAF_FOLK + i];
        printf("%d\t%d\t%s\t%s\t%s\t%d\t%d\n", i, person.site, label(p.name), label(p.type),
               label(p.home), person.judge, person.pet);
    }
    puts("#pets\tid\tname\tsite\ttricks");
    for (int i = 0; i < ALL_PETS; i++)
        printf("%d\t%s\t%d\t%d\n", i, label(sites[petSite(i)].name), petSite(i),
               i < HOUSE_PETS ? TRICKS_EACH : 0);
    puts("#companions\tid\tname\tsite\tflag");
    _Static_assert(PETS == 2, "Include new companion introductions");
    for (int i = 0; i < PETS; i++)
        printf("%d\t%s\t%d\t%u\n", i, label(folio[KINDS + i].name),
               i == HARE ? BURROW : NEST, i == HARE ? REED : HATCH);
    puts("#flyers\tid\tname\tinvitation\tfast\tturn\tclimb\tkind");
    for (int i = 0; i < WIND_FLYERS; i++) {
        Flyer f = flyers[i];
        printf("%d\t%s\t%s\t%.3f\t%.4f\t%.3f\t%s\n", i, label(f.name), label(f.how),
               f.fast, f.turn, f.climb, i < KIND_COUNT ? label(kindNames[i]) : "");
    }
    puts("#local_lists\tid\tpeople\tguests\tanimals");
    for (int i = 0; i < AREAS; i++) {
        const Roster *local = roster(i);
        printf("%d\t%u\t%u\t%u\n", i, local->neighbors, local->visitors, local->animals);
    }
    puts("#tricks\tid\tname\tpet\tmood");
    for (int i = 0; i < ALL_TRICKS; i++)
        printf("%d\t%s\t%d\t%d\n", i, label(petTricks[i].name), i / TRICKS_EACH, petTricks[i].mood);
    puts("#fieldbook\tid\tdivision\tname\tkind\tplace");
    for (int i = 0; i < PLATE_COUNT; i++) {
        Plate p = folio[i];
        printf("%d\t%d\t%s\t%s\t%s\n", i, p.group,
               label(i < KINDS ? kinds[i].name : p.name), label(p.type), label(p.home));
    }
    puts("#animals\tid\tname\tarea\twhere\tspeed\tshy");
    for (int i = 0; i < KINDS; i++) {
        AnimalKind a = kinds[i];
        printf("%d\t%s\t%d\t%s\t%.2f\t%.2f\n", i, label(a.name), a.area, label(a.habitat),
               a.speed, a.shy);
    }
    puts("#dens\tid\tanimal\tarea\tx\tz\tkey\tdistrict");
    for (int i = 0; i < denCount; i++) {
        Habitat h = habitat[i];
        printf("%d\t%d\t%d\t%.3f\t%.3f\t%d\t%d\n", i, h.kind, h.area, h.den.x, h.den.z, h.key,
               h.district);
    }
    puts("#fish\tid\tname\twater\twhen\tlow\thigh\thint");
    for (int i = 0; i < FISH_KINDS; i++) {
        Fish f = fishes[i];
        printf("%d\t%s\t%d\t%d\t%d\t%d\t%s\n", i, label(f.name), f.water, f.when, f.low, f.high,
               label(f.hint));
    }
    puts("#encounters\tid\tname\tarea\tx\tz\tkind\thp\txp\tcoins\ttraits\twindup\trest\tdamage");
    for (int i = 0; i < ENCOUNTERS; i++) {
        Encounter e = encounters[i];
        assert((unsigned)e.kind < SPECIES);
        Species s = species[e.kind];
        printf("%d\t%s\t%d\t%.3f\t%.3f\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", i, label(e.name),
               e.area, e.x, e.z, e.kind, e.hp, e.xp, e.coins, s.traits, s.windup, s.rest, s.damage);
    }
}

static void activities(void) {
    puts("#stories\tid\tname\tpass");
    for (int i = 0; i < QUEST_COUNT; i++) {
        // Read the road to the vote and the two Ashen settlements
        // together first. Every story also gets the individual IV.d pass.
        bool crown = i == Q_BELL || i == Q_LAMP || (i >= Q_COAST && i <= Q_MEETING) ||
                     (i >= Q_FURNACE && i <= Q_WINTER);
        printf("%d\t%s\t%s\n", i, label(questTitle(i)), crown ? "III.c" : "IV.d");
    }
    puts("#jobs\tid\tname\tkind\tclient\tpay\titem\tquantity\trequest\tmethod\tfirst_goal\tmark\tneeds_weapon\treply");
    for (int i = 1; i < JOB_END; i++) {
        const Job *j = jobAt(i);
        assert(j);
        static const char *const methods[JOB_SLOTS] = {"gather", "deliver", "lookout", "goose", "den"};
        static const char *const asks[] = {NULL, "sorting", "careful", "mending", "witness", "finding", "rescue"};
        const char *method = jobMethod(i) ? asks[jobMethod(i)] : i == SOFT_PRINTS ? "sketch" : i == TWO_SOUNDS ? "patrol"
                             : i == ROOK_CALL ? "parade" : i == YARD_CALL ? "bridge or bout"
                             : methods[j->kind];
        printf("%d\t%s\t%d\t%s\t%d\t%d\t%d\t%s\t%s\t%s\t%d\t%d\t%s\n", i, label(j->title), j->kind,
               label(j->client), j->pay, j->item, j->count, label(j->ask), method,
               label(j->step[0].goal), jobGoal(i), needsWeapon(i), label(j->thanks));
    }
    puts("#job_stops\tjob\trow\tarea\tx\tz\tdone");
    for (int i = 1; i < JOB_END; i++) {
        const Job *j = jobAt(i);
        if (j->kind != DELIVER && j->kind != LOOKOUT)
            continue;
        assert(j->count > 0 && j->count <= JOB_STOPS);
        for (int k = 0; k < j->count; k++)
            printf("%d\t%d\t%d\t%.3f\t%.3f\t%s\n", i, k, j->where[k], j->stop[k].x,
                   j->stop[k].z, label(j->done[k]));
    }
    puts("#skills\tid\tname\tpractice\teffect\tmark\tuse");
    for (int i = 0; i < SKILL_COUNT; i++)
        printf("%d\t%s\t%s\t%s\t%s\t%s\n", i, label(disciplines[i].name),
               label(disciplines[i].practice), label(disciplines[i].effect),
               label(marks[i].name), label(marks[i].action));
    puts("#inscriptions\tid\tname\tsocket\ttip");
    for (int i = 0; i < SKILL_COUNT; i++) {
        assert(markSkill(marks[i].id) == i);
        printf("%d\t%s\t%d\t%s\n", i, label(marks[i].name), marks[i].id, label(marks[i].tip));
    }
    puts("#hands\tid\tname");
    for (int i = 0; i < HANDS; i++)
        printf("%d\t%s\n", i, label(handName(i)));
    puts("#grips\tid\tname\tbase_ticks\tparry\tunlock_coins");
    for (int i = 0; i < FITTINGS; i++)
        printf("%d\t%s\t%d\t%d\t%d\n", i, label(gripName(i)), yardDelay(i), yardParry(i),
               i == ORIGINAL_GRIP ? 0 : FIT_COST);
    puts("#limbs\tid\tname\tpull_ticks\tbonus\tunlock_coins");
    for (int i = 0; i < LIMBS; i++)
        printf("%d\t%s\t%d\t%d\t%d\n", i, label(limbName(i)), pullTime(i), stringExtra(i),
               i == ASH_BOW ? 0 : LIMB_COST);
    puts("#courses\tid\tname");
    for (int i = 0; i < 3; i++)
        printf("%d\t%s\n", i, label(trialTitle(i == 2, i == 1)));
    puts("#weapons\tid\tname\tdamage\treach\trelease");
    for (int i = 0; i < COUNT(gear); i++)
        printf("%d\t%s\t%d\t%.3f\t%.3f\n", gear[i].id, label(gear[i].name), gear[i].damage,
               gear[i].reach, gear[i].release);
    puts("#techniques\tid\tname\tduration\tcontact\tthrough\tbonus");
    for (int i = 0; i < FORMS; i++) {
        Technique f = forms[i];
        printf("%d\t%s\t%d\t%d\t%d\t%d\n", i, label(f.name), f.duration, f.contact, f.through,
               f.bonus);
    }
    puts("#trails\tid\tname\tuse\tfirst_site\tsecond_site\tlast_site\tstand\tweapon\tbase_change\treach");
    _Static_assert(ARM_STEPS == 3 && ARMS == COUNT(gear), "Revisit the weapon trail columns");
    for (int i = 0; i < ARMS; i++) {
        // A step indexes a hiding place. Its matching site lives in a
        // different table. The compass can also detour to a teacher.
        const ArmTrail *t = armTrails + i;
        int id = gear[i].id;
        assert(armOf(id) == i);
        Save p = {.weapon = id, .flags = ARMED, .maul = 1, .arms = ARM_STEPS << (2 * i)};
        int ordinary = armDamage(&p, id);
        swapArm(&p, id);
        assert(holds(&p, id));
        printf("%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%.3f\n", i, label(t->name), label(t->trick),
               ODD_PLACE + t->steps[0], ODD_PLACE + t->steps[1], ODD_PLACE + t->steps[2],
               ARM_ARCH + i, id, armDamage(&p, id) - ordinary, weaponReach(&p, id));
    }
    puts("#oddities\tid\tname\tclue\tsite\tstand\tfound");
    for (int i = 0; i < ODDITIES; i++)
        printf("%d\t%s\t%s\t%d\t%d\t%s\n", i, label(oddities[i].name), label(oddities[i].closed),
               ODD_PLACE + i, PLINTH + i, label(oddities[i].found));
    puts("#hiding_places\tid\tsite\tarea\tasks\tfirst_stop");
    for (int i = 0; i < PROPS; ++i) {
        const Save untrained = {0};
        printf("%d\t%d\t%d\t%d\t%d\n", i, ODD_PLACE + i, sites[ODD_PLACE + i].area,
               propAsks(i), propSite(&untrained, i));
    }
    puts("#outfits\tid\tcode\tname\tquest\tsource\tbenefit\tcarry");
    for (int i = 0; i < noutfits; ++i) {
        const Outfit *o = outfits + i;
        const Save packed = {.trunk = TRUNK_BITS};
        const char *carry = broughtCoat(&packed, o->id) ? "trunk" : o->quest == BY_HAND ? "made" :
                            o->id == WAYFARER ? "start" : "none";
        printf("%d\t%d\t%s\t%d\t%s\t%s\t%s\n", i, o->id, label(o->name), o->quest,
               label(o->source), label(o->benefit), carry);
    }
    puts("#finery\tid\tname\tplace\tprice\tdescription");
    for (int i = 0; i < FINERY_COUNT; i++) {
        Finery f = finery[i];
        printf("%d\t%s\t%d\t%d\t%s\n", i, label(f.name), f.place, f.price, label(f.words));
    }
}

static void markets(void) {
    puts("#crops\tid\tname\tnights\tseed\tprice\trank\thint\tpick");
    for (int i = 1; i <= CROPS; i++) {
        Crop c = crops[i];
        printf("%d\t%s\t%d\t%d\t%d\t%d\t%s\t%s\n", i, label(c.name), c.nights, c.seed, c.price,
               c.rank, label(c.hint), label(c.pick));
    }
    puts("#curios\tid\tname\tuse");
    for (int i = 0; i < CURIOS; i++)
        printf("%d\t%s\t%s\n", i, label(curios[i].name), label(curios[i].words));
    puts("#spoor\tid\tname\tgift\tfound\tkind\tprice\trank");
    for (int i = 0; i < SPOORS; i++) {
        Spoor s = spoorBook[i];
        printf("%d\t%s\t%s\t%s\t%d\t%d\t%d\n", i, label(s.name), label(s.gift), label(s.found),
               s.kind, s.price, s.rank);
    }
    puts("#pack\tid\tname\thealth\tenergy\tmana\tdescription");
    for (int i = 0; i < ngoods; i++) {
        Item v = goods[i];
        assert(item(v.id) == goods + i);
        printf("%d\t%s\t%d\t%d\t%d\t%s\n", v.id, label(v.name), v.health, v.energy, v.mana,
               label(v.detail));
    }
    Save market = {.area = FIELD, .x = sites[TRADER].x, .z = sites[TRADER].z};
    Save delivered = market;
    puts("#yard_trade\tid\tsite\titem\tneed\tcount");
    printf("0\t%d\t%d\t%d\t%d\n", HOOP_SIGN, rackTrade.item, rackTrade.needs[0].item,
           rackTrade.needs[0].count);
    delivered.wheel = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS;
    puts("#deals\tstall\trow\tname\tverb\titem\tcoins\timprove\tmake\titem1\tn1\titem2\tn2\tunloaded\tpocket_stove_step");
    for (int i = 0; i < SHOP_COUNT; i++) {
        Stall s = stalls[i];
        int before = stallRows(&market, i), after = stallRows(&delivered, i);
        for (int j = 0; j < s.count; j++) {
            Deal a = s.deals[j];
            int step = i == KITCHEN && j >= BASE_RECIPES ? j - BASE_RECIPES + 1 : 0;
            printf("%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", i, j, label(s.title),
                   label(s.verb), a.item, a.coins, a.improve, a.make, a.needs[0].item,
                   a.needs[0].count, a.needs[1].item, a.needs[1].count, j >= before && j < after, step);
        }
    }
    // Resolve each ingredient by what the actual inventory accepts, not the spelling.
    puts("#larder\tid\tname\tsource\tinput");
    for (int i = 1; i <= LARDER; i++) {
        int found = 0;
        for (int j = 0; j < ngoods + CROPS; j++) {
            Save p = {0};
            int item = j < ngoods ? goods[j].id : CROP_GOODS + j - ngoods + 1;
            assert(giveGoods(&p, item, 1));
            if (!larderHas(&p, i))
                continue;
            bool grown = j >= ngoods;
            printf("%d\t%s\t%s\t%d\n", i, label(larderName(i)), grown ? "crops" : "pack",
                   grown ? item - CROP_GOODS : item);
            found++;
        }
        assert(found == 1);
    }
    puts("#dishes\tid\tname\tfirst\tsecond\tthird\tprice\teffect\thint");
    for (int i = 1; i <= DISHES; i++) {
        Dish q = dishes[i];
        printf("%d\t%s\t%d\t%d\t%d\t%d\t%s\t%s\n", i, label(q.name), q.needs[0], q.needs[1],
               q.needs[2], q.coins, label(q.does), label(q.hint));
    }
    puts("#furniture\tid\tname\tsource\titem1\tn1\titem2\tn2");
    for (int i = 1; i < FURNITURE_IDS; i++) {
        const Furnishing *p = pieceInfo(i);
        assert(p);
        printf("%d\t%s\t%s\t%d\t%d\t%d\t%d\n", i, label(p->name), label(p->source),
               p->material[0].item, p->material[0].count, p->material[1].item, p->material[1].count);
    }
    puts("#businesses\tid\tname\tplace\tsite\tstages\tfirst\tcost\tmore");
    const Save unowned = {0};
    for (int i = 0; i < BUSINESSES; i++) {
        Business b = business(&unowned, i);
        assert(!b.owned && !b.steps);
        printf("%d\t%s\t%s\t%d\t%d\t%s\t%d\t%d\n", i, label(b.name), label(b.place), b.site,
               b.all, label(b.next), b.cost, b.more);
    }
    puts("#club_work\tid\tname\tuse\tsource\tinput1\tn1\tinput2\tn2");
    for (int i = 0; i < MAKES; i++) {
        const ClubPlan *plan = &clubPlans[i];
        printf("%d\t%s\t%s\t%s\t%d\t%d\t%d\t%d\n", i, label(makeName(i)), label(makeWords(i)),
               plan->source == CLUB_CROP ? "crops" : plan->source == CLUB_STOCK ? "pack" : "spoor",
               plan->part[0].id, plan->part[0].count, plan->part[1].id, plan->part[1].count);
    }
    puts("#investments\ttrade\trow\tshop\tkeeper\tname\tprice\trate\tuse");
    for (int i = 0; i < TRADES_OPEN; i++)
        for (int j = 0; j < SHOP_PARTS; j++) {
            const Counter *c = counters + i;
            ShopPart a = c->parts[j];
            printf("%d\t%d\t%s\t%s\t%s\t%d\t%d\t%s\n", i, j, label(c->title), label(c->keeper),
                   label(a.name), a.price, a.rate, label(a.words));
        }
    puts("#specialties\ttrade\trow\tname\tprice\tdescription");
    for (int i = 0; i < TRADES_OPEN; i++)
        for (int j = 0; j < SWEETS; j++) {
            Sweet a = counters[i].goods[j];
            printf("%d\t%d\t%s\t%d\t%s\n", i, j, label(a.name), a.price, label(a.words));
        }
    puts("#repairs\tid\tsite\tname\tcoins\titem\tquantity\tresult");
    for (int i = 0; i < REPAIRS; i++) {
        Repair r = repairs[i];
        printf("%d\t%d\t%s\t%d\t%d\t%d\t%s\n", i, r.site, label(r.name), r.coins, r.goods.item,
               r.goods.count, label(r.after));
    }
    puts("#contracts\tid\tproject\troad\tcost\trate\tdestination\tminutes");
    for (int i = 0; i < RUNS; i++) {
        Contract r = runs[i];
        printf("%d\t%s\t%s\t%d\t%d\t%d\t%d\n", i, label(r.project), label(r.road), r.cost, r.rate,
               r.destination, r.minutes);
    }
}

static void presentation(void) {
    // The names in the field book and the program's own numeric order.
    puts("#themes\tid\tkey\tname");
#define MUSIC_ROW(key, title) printf("%d\tM_" #key "\t%s\n", M_##key, label(tuneNames[M_##key]));
    TUNES(MUSIC_ROW)
#undef MUSIC_ROW
    puts("#format\tid\tpages\teffects\tthemes\tsamples_per_second");
    printf("0\t%d\t%d\t%d\t%d\n", BUTTON_PAGE + 1, BAND_NOTE, THEMES, MIX_HZ);
}

int main(void) {
    world();
    geography();
    roadside();
    doors();
    floors();
    life();
    daybook();
    activities();
    markets();
    presentation();
    return fflush(stdout) || ferror(stdout);
}
