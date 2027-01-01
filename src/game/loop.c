#include "handbook.h"
#include "fieldmagic.h"
#include "memories.h"
#include "warning.h"
#include "room.h"
#include "conversations.h"
#if defined(DF_IOS_PORT)
#include "standing.h"
#endif
int deadPercent(int index) {
    static const int sizes[] = {18, 24, 30, 10, 14};
    return sizes[(unsigned)index < COUNT(sizes) ? index : 0];
}
Point shapeStick(float x, float z, float dead) {
    float r = dist(x, z);
    if (r <= dead)
        return (Point){0};
    float k = clamp((r - dead) / (.94f - dead), 0, 1) / r;
    return (Point){x * k, z * k};
}
int ticks(double *acc, double dt) {
    *acc += dt;
    int n = 0;
    while (*acc >= 1. / 60 && n < 6) {
        n++;
        *acc -= 1. / 60;
    }
    if (*acc >= 1. / 60)
        *acc = fmod(*acc, 1. / 60);
    return n;
}
// It never talks over anybody. If there's a conversation, it waits. See waitItsTurn.
void note(Game *g, const char *s) {
    if (s != g->later)
        snprintf(g->later, sizeof g->later, "%s", s);
    if (g->page == TALK)
        return;
    snprintf(g->msg, sizeof g->msg, "%s", g->later);
    g->notice = 145;
}
void resume(Game *g, Save p) {
    Settings opt = g->opt;
    int slot = g->slot;
    *g = (Game){.page = PLAY,
                .slot = slot,
                .opt = opt,
                .p = p,
                .finishedStories = finishedStories(&p),
                .posted = boardNews(&p),
                .pitch = p.area == MERIDIAN   ? -.058f
                         : p.area == HOURWELL ? .061f
                                              : .22f,
                .face = p.yaw,
                .energy = 100,
                .mana = 100,
                .target = -1,
                .tile = -1,
                .invul = 90,
                .fight.focus = -1};
    if (p.followFlag > 0)
        g->pin = PERSONAL - (p.followFlag - 1);
    else if (p.followPlace > 0)
        g->pin = -p.followPlace;
    else if (p.followWork > 0)
        g->pin = WORK_PIN - (p.followWork - 1);
    else if (p.followArea > 0) {
        int site = p.followRepair && p.followRepair <= REPAIRS ? repairs[p.followRepair - 1].site
                   : p.followFriend ? petSite(p.followFriend - 1)
                                    : noticeSite(&p, (int)p.followNotice - 1, p.followArea - 1);
        g->p.followFriend = 0;
        if (site >= 0) {
            g->pin = SITE_PIN - site;
            g->noticeRoute = p.followNotice;
        } else
            g->pin = AREA_PIN - (p.followArea - 1);
    }
    g->p.followNotice = 0;
    g->p.followRepair = 0;
    g->viaSign = p.viaSign;
    g->p.viaSign = g->p.followPlace = g->p.followFlag = g->p.followWork = g->p.followArea = 0;
    indexBook(g, true);
    // The watch reforms on reload. An autosave made on an empty
    // patch of grass could otherwise put a traveler under its hammer.
    if (p.area == HARES_TURN && inDanger(&p)) {
        g->p.x = 0;
        g->p.z = HARE_HOME;
        g->face = g->p.yaw = 0;
        note(g, "Back behind gold   /   Map kept");
    }
    if (p.area == TOLL_CUT && cartsHome(p.lateCart) < NIGHT_CARTS && inDanger(&p)) {
        g->p.x = 0;
        g->p.z = SLATE_REFUGE;
        g->face = g->p.yaw = 0;
        note(g, "Back behind gold   /   The carts are safe");
    }
    if (p.area == TOOTH_GAP && !(p.drove & (DROVE_SILENT | DROVE_PIN)) && inDanger(&p)) {
        g->p.x = 0;
        g->p.z = DROVE_REFUGE;
        g->face = g->p.yaw = 0;
        note(g, "Back behind gold   /   The watch is ready");
    }
    populate(g);
    if (p.area == KITE_SEA)
        skyResume(g);
    g->fight.hand = (Handling){.id = p.weapon, .length = UNFOLDED};
    resetCoach(g);
    if (p.area == TRAINING && dist(p.x, p.z - encounters[CAPTAIN].z) < 1) {
        g->p.x = 0;
        g->p.z = -5.63f;
    }
    placeWildlife(g);
    placeListener(g);
    walkHart(g, true);
    tendFlock(g,true);
    tendTern(g, true);
    settleFair(g);
    updateNeighbors(g, true);
    g->target = nearest(g);
    follow(g);
    updateCamera(g, true);
}
void init(Game *g) {
    *g = (Game){.opt = {.mode = 1,
                        .guide = 1,
                        .assist = 1,
                        .speed = 4,
                        .volume = 7,
                        .music = 6,
                        .effects = 8,
                        .res = 3}};
#if defined(DF_IOS_PORT)
    g->opt.res = 2; // High. The panel stays at native resolution for every preset.
#endif
    options(&g->opt, false);
    resume(g, (Save){.z = -27, .hp = 100, .tea = 2});
    g->page = TITLE;
    refreshSlots(g);
}
// What goes on the card. From here on it's a copy, and the game can carry on.
Save pageToSave(Game *g) {
    g->save = 0;
    indexBook(g, false);
    return safeProfile(g);
}
void finishSave(Game *g) {
    if (!g->save)
        return;
    int mode = g->save;
    Save snapshot = pageToSave(g);
    saveWritten(g, &snapshot, mode, writeSave(g->slot, &snapshot));
}
void saveWritten(Game *g, const Save *page, int mode, bool ok) {
    if (ok) {
        const Save snapshot = *page;
        g->card = CARD_OK;
        if (g->shelf.fresh)
            g->shelf.fresh = !forgetSlot(g->slot);
        StoryPages done = finishedStories(&snapshot);
        StoryPages earned = withoutPages(done, g->finishedStories);
        g->finishedStories = done;
        BoardNews up = boardNews(&snapshot);
        g->freshNotice |= newsSince(up, g->posted);
        g->posted = up;
        if (anyPages(earned)) {
            g->lastStory =
                hasPage(earned, snapshot.tracked) ? snapshot.tracked : pageAtRow(earned, 0);
            g->storyTimer = 195;
        }
        if (mode == 2) {
            if (g->line.active || g->cart.active) {
                g->cart = (HillCart){0};
                g->line = (Cable){0};
                g->p = snapshot;
                g->gait = (Locomotion){0};
                g->y = 0;
            }
            g->page = TITLE;
            g->row = g->slot;
            g->notice = 0;
            refreshSlots(g);
        } else {
            if (mode == 3)
                g->notice = 0;
            g->saved = mode == 3 ? 145 : 90;
        }
    } else {
        g->saved = 0;
        g->card = lastWriteIssue();
        if (g->card == CARD_OK)
            g->card = CARD_IO;
        snprintf(g->msg, sizeof g->msg, "Save failed! %s", cardReason(g->card));
        g->notice = 145;
        if (g->page == FINALE)
            return; // Let them finish. The last page asks for another go.
        g->page = PAUSE;
        g->row = 3; // On Save now
    }
}
static void hatch(Game *g) {
    g->page = PLAY;
    g->p.flags |= HATCH;
    if (g->row == 0)
        g->p.flags |= COMPANION;
    gainExperience(&g->p, 25);
    note(g, g->row ? "Cinder flies to the village bell" : "Cinder joins you");
    g->save = 1;
    g->sound = CHIME;
}
static void menu(Game *g, Cmd c) {
    int h = c.hit;
    if (g->page == TITLE) {
        shelfInput(g, c);
        return;
    }
    if (g->pen.open) {
        penInput(g, h);
        return;
    }
    if (g->page == TRAVELS) {
        travelsInput(g, h);
        return;
    }
    if (g->page == CREATE && (h & START)) {
        openPen(g);
        g->sound = UI;
        return;
    }
    if (g->page == SWITCHBOARD) {
        switchInput(g, c);
        return;
    }
    if (g->page == LAMP_TABLE) {
        roadInput(g, c);
        return;
    }
    if (g->page == TIDE_ROPES) {
        tideInput(g, c);
        return;
    }
    if (g->page == TRACK_BOOK) {
        trackInput(g, c);
        return;
    }
    if (g->page == WATER_DOORS) {
        choirDoors(g, c);
        return;
    }
    if (g->page == WATER_LIGHT) {
        choirLight(g, c);
        return;
    }
    if (g->page == OAR_BOUT) {
        oarBout(g, c);
        return;
    }
    if (g->page == BELL_CHOICE) {
        bellChoice(g, c);
        return;
    }
    if (g->page == WINDOW_ROPES) {
        choirRopes(g, c);
        return;
    }
    if (g->page == BLUE_SIGNAL) {
        signalInput(g, c);
        return;
    }
    if (g->page == STAR_SCOPE) {
        scopeInput(g, c);
        return;
    }
    if (g->page == WAYBILL) {
        freightInput(g, h);
        return;
    }
    if (g->page == FORGE_HEAT) {
        forgeHeat(g, c);
        return;
    }
    if (g->page == CART_SCALES) {
        cartScales(g, c);
        return;
    }
    if (g->page == SLOW_PULL) {
        slowPull(g, c);
        return;
    }
    if (g->page == PAN_STACK) {
        panShelf(g, c);
        return;
    }
    if (g->page == LAKE_LIGHTS) {
        wakeLake(g, c);
        return;
    }
    if (g->page == LOW_SONG) {
        lowSong(g, c);
        return;
    }
    if (g->page == DAWN_CHOICE) {
        dawnInput(g, h);
        return;
    }
    if (g->page == FINALE) {
        finaleInput(g, h);
        return;
    }
    if (g->page == SHOW_TABLE) {
        showInput(g, h);
        return;
    }
    if (g->page == FAIR_GAME) {
        fairInput(g, c);
        return;
    }
    if (g->page == POT_CHOICE) {
        potChoiceInput(g, c.hit);
        return;
    }
    if (g->page == HAUL_PAGE) {
        haulInput(g, c);
        return;
    }
    if (g->page == PALACE_PAGE) {
        palaceInput(g, c);
        return;
    }
    if (g->page == AUDIENCE_PAGE) {
        audienceInput(g, c);
        return;
    }
    if (g->page == FURNACE_PAGE) {
        furnaceInput(g, c);
        return;
    }
    if (g->page == ABBEY_PAGE) {
        abbeyInput(g, c);
        return;
    }
    if (g->page == GREY_PAGE) {
        greyInput(g, c);
        return;
    }
    if (g->page == ASH_PAGE) {
        ashInput(g, c);
        return;
    }
    if (g->page == SUPPER_PAGE) {
        supperInput(g, c);
        return;
    }
    if (g->page == SLEEVE_PAGE) {
        sleeveInput(g, c);
        return;
    }
    if (sleeveShortcut(g, c.hit))
        return;
    if (g->page == FARSTEP_PAGE) {
        farstepInput(g, c);
        return;
    }
    if (g->page == QUAY_PAGE) {
        quayInput(g, c);
        return;
    }
    if (g->page == SAND_PAGE) {
        sandInput(g, c);
        return;
    }
    if (g->page == RAIN_PAGE) {
        rainInput(g, c);
        return;
    }
    if (g->page == SHIP_PAGE) {
        passageInput(g, c);
        return;
    }
    if (g->page == THURSDAY) {
        midwayInput(g, c);
        return;
    }
    if (g->page == WORKSHOP) {
        workInput(g, c);
        return;
    }
    if (g->page == MILL_PAGE) {
        millInput(g, c);
        return;
    }
    if (g->page == GREEN_PAGE) {
        curtainInput(g, c);
        return;
    }
    if (g->page == BRAID_PAGE) {
        braidInput(g, c);
        return;
    }
    if (g->page == BUTTON_PAGE) {
        buttonInput(g, c);
        return;
    }
    if (g->page == PARCEL_PAGE) {
        parcelInput(g, c);
        return;
    }
    if (g->page == ESCORT_PAGE) {
        escortStep(g, c);
        return;
    }
    if (g->page == YARD_PAGE) {
        yardInput(g, c);
        return;
    }
    if (g->page == CASE_PAGE) {
        fileInput(g, c);
        return;
    }
    if (g->page == ROUND_PAGE) {
        roundInput(g, c);
        return;
    }
    if (g->page == WING_PAGE) {
        wingInput(g, c.hit);
        return;
    }
    if (g->page == COUNT_PAGE) {
        countInput(g, c.hit);
        return;
    }
    if (g->page == LABEL_PAGE) {
        labelInput(g, c.hit);
        return;
    }
    if (g->page == WATCH_PAGE) {
        watchInput(g, c.hit);
        return;
    }
    if (g->page == CLASS_PAGE) {
        classInput(g, c.hit);
        return;
    }
    if (g->page == NEST_PAGE) {
        nestInput(g, c.hit);
        return;
    }
    if (g->page == SORT_PAGE) {
        sortInput(g, c.hit);
        return;
    }
    if (g->page == HILL_GLIDE) {
        hillGlideInput(g, c);
        return;
    }
    if (g->page == HILL_TALL) {
        hillTallInput(g, c.hit);
        return;
    }
    if (g->page == STAR_PAGE) {
        starInput(g, c.hit);
        return;
    }
    if (g->page == POT_FLIGHT) {
        flyPot(g, c);
        return;
    }
    if (g->page == MAKING_PAGE) {
        benchInput(g, h);
        return;
    }
    if (g->page == TRICKS_PAGE) {
        tricksInput(g, h);
        return;
    }
    if (g->page == BAND_PAGE) {
        bandInput(g, h);
        return;
    }
    if (g->page == FISH_BOOK) {
        fishBookInput(g, h);
        return;
    }
    if (g->page == TABLE_GAMES) {
        gamesInput(g, h);
        return;
    }
    if (g->page == SWATCHES) {
        swatchInput(g, h);
        return;
    }
    if (g->page == STEWPOT) {
        stewInput(g, h);
        return;
    }
    if (g->page == MONEY) {
        moneyInput(g, h);
        return;
    }
    if (g->page == SWEET_COUNTER) {
        sweetInput(g, c.hit);
        return;
    }
    if (g->page == MUDDY_KNEES) {
        clubInput(g, c.hit);
        return;
    }
    if (g->page == BIG_QUESTION) {
        questionInput(g, c.hit);
        return;
    }
    if (g->page == COTTAGE_BOOK) {
        cottageInput(g, c.hit);
        return;
    }
    if (g->page == INN_BOOK) {
        innInput(g, h);
        return;
    }
    if (g->page == POTTERY) {
        potInput(g, h);
        return;
    }
    if (g->page == PLAYBILL) {
        chooseAct(g, c);
        return;
    }
    if (g->page == KEEPSAKES) {
        keepsakeInput(g, c);
        return;
    }
    if (g->page == MOVES) {
        moveGuide(g, c);
        return;
    }
    if (g->page == BOOK && (g->bookTab == PACK || g->bookTab == OUTFITS))
        g->spin = remainderf(g->spin + clamp(c.turn, -1, 1) * .046f, 2 * PI);
    if (g->page == CREATE || g->page == DRESSING) {
        float rotation = clamp(c.turn, -1, 1) * .046f;
        rotation += (!!(c.held & R) - !!(c.held & L)) * .035f;
        rotation += (!!(h & R) - !!(h & L)) * .167f;
        if (h & Y)
            rotation += PI;
        if (h & SELECT) {
            g->row = 0;
            g->trims = !g->trims;
            g->spin = 0;
            g->closeUp = false;
            g->sound = UI;
            return;
        }
        if (h & X)
            g->closeUp = !g->closeUp;
        g->spin = remainderf(g->spin + rotation, 2 * PI);
    }
    if (g->page == MAP && g->desk.mode) {
        if (h & ~(UP | DOWN | LEFT | RIGHT) || (h && g->desk.mode != MOVE_CURSOR))
            g->sound = UI;
        journalInput(g, c);
        return;
    }
    if (g->page == ARRANGE && !h)
        cartSong(g);
    if (g->page == CLOCK_FACE) {
        turnSky(g, c);
        return;
    }
    if (g->page == PORTRAIT_PAGE) {
        portraitInput(g, c);
        return;
    }
    if (g->page == PAUSE && h == SPRINT) {
        openPortrait(g);
        return;
    }
    if (g->page == CART_BOOK) {
        cartInput(g, c);
        return;
    }
    if (!h)
        return;
    g->sound = UI;
    if (g->page == SIGNPOST) {
        signInput(g, h);
        return;
    }
    if (g->page == RECAP) {
        turnStory(g, h);
        return;
    }
    if (g->page == PAUSE && (h & R) && !(h & (B | START))) {
        g->oldRow = g->row;
        g->visit.showTime = false;
        g->page = TRAVELS;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (g->page == FAR_MAP) {
        farMapInput(g, h);
        return;
    }
    if (g->page == WHAT_NEXT) {
        nextInput(g, h);
        return;
    }
    if (g->page == MY_GUIDE) {
        chooseDirections(g, h);
        return;
    }
    if (g->page == OPTIONS && !g->shelf.settings && (h & Y) && !(h & (B | START))) {
        chooseDirections(g, h);
        return;
    }
    if (g->page == MY_TRIP || g->page == TRIP_CLUE || g->page == TRIP_STEP) {
        if (h & (B | START))
            g->page = PAUSE;
        else if (h & SHOT)
            chooseDirections(g, h);
        else if (h & Y)
            g->page = g->page == MY_TRIP ? TRIP_CLUE : g->page == TRIP_CLUE ? TRIP_STEP : MY_TRIP;
        else if (h & X)
            openNext(g);
        else if (h & A) {
            if (g->page == TRIP_STEP && guideRequestedStep(g))
                lightTheWay(g);
            g->page = PLAY;
        } else
            return;
        g->sound = RUSTLE;
        return;
    }
    if (g->page == PAUSE && (h & SHOT) && !(h & (B | START | A | X | Y | L | R | WONDER))) {
        g->page = MY_TRIP;
        g->sound = RUSTLE;
        return;
    }
    if (g->page == PAUSE && (h & WONDER) && !(h & (B | START))) {
        openNext(g);
        return;
    }
    if (g->page == PAUSE && (h & L) && !(h & (B | START))) {
        openFarMap(g);
        return;
    }
    if (g->page == PAUSE && (h & Y) && !(h & (B | START))) {
        g->oldRow = g->row;
        g->row = 0;
        g->storyNotes = false;
        g->page = RECAP;
        g->sound = RUSTLE;
        return;
    }
    if (g->page == CONTENTS) {
        browseContents(g, c);
        return;
    }
    if ((h & X) && !(h & B) && (g->page == PAUSE ||
        (g->page == TALK && g->dialog == FOX_PERCH && g->p.skyInk))) {
        openContents(g);
        return;
    }
    if (g->page == TALK &&
        (g->stories.mode == SALT_TEA || ((h & Y) && !(h & B) && canTakeTea(g)))) {
        teaInput(g, h);
        return;
    }
    if (g->page==TALK && g->stories.mode>=TABLE_INVITE) {
        tableInput(g,h);
        return;
    }
    if (g->page==TALK && (g->stories.mode==QUESTIONS || g->stories.mode==ANSWERING)) {
        converse(g,h);
        return;
    }
    if (g->page==TALK && (h & R) && !(h & B) &&
        (!g->stories.mode || g->stories.mode==ASK) && canDiscuss(&g->p,g->dialog)) {
        askAround(g,g->dialog);
        return;
    }
    if (g->page == ALBUM || (g->page == TALK && g->stories.mode)) {
        storyInput(g, h);
        return;
    }
    if (g->page == WAYSIDE && !(h & B) && (h & (X | Y)) &&
        (g->inspected == HALF_HULL || g->inspected == SHELL_KILN)) {
        if (h & Y) {
            inspectPots(g);
        } else if (potKnown(&g->p) && !(g->p.borrowers & HULL_LIT)) {
            trackQuest(g, Q_POTS);
            g->page = PLAY;
            g->save = 1;
            note(g, questTitle(Q_POTS));
        }
        return;
    }
    if (g->page == WAYSIDE && g->inspected == FIRST_HIDE && (h & Y) && !(h & B) &&
        !completed(&g->p, Q_WINGS)) {
        trackQuest(g, Q_WINGS);
        g->page = PLAY;
        g->save = 1;
        note(g, questTitle(Q_WINGS));
        return;
    }
    if (g->page == WAYSIDE && (h & Y) && !(h & B) && lineStation(g->inspected)) {
        openCable(g);
        return;
    }
    if (g->page == WAYSIDE && (h & Y) && !(h & B) && g->inspected == BARGE) {
        rubKeel(g);
        return;
    }
    if (g->page == WAYSIDE && (h & Y) && !(h & B) && g->inspected == LAMP_LOFT) {
        waitForTea(g);
        return;
    }
    if (g->page == WAYSIDE && (h & Y) && !(h & B) && windowSeat(&g->p, g->inspected)) {
        waitOnSteps(g);
        return;
    }
    if (g->page == WAYSIDE && (h & Y) && !(h & B) && millEntrance(&g->p,g->inspected)) {
        downMill(g);
        return;
    }
    if (g->page == WAYSIDE && (h & X) && !(h & B)) {
        wayInput(g);
        return;
    }
    if ((h & Y) && !(h & B) && skyPass(g)) {
        takeStair(g);
        return;
    }
    if (g->page == TALK && (h & Y) && !(h & B) && offerWatch(g)) {
        trackQuest(g, Q_SHADOW);
        g->page = PLAY;
        g->save = 1;
        note(g, questTitle(Q_SHADOW));
        return;
    }
    if (g->page == TALK && (h & Y) && !(h & B) && sharedPlace(g) >= 0) {
        readPlace(g, sharedPlace(g));
        return;
    }
    if (g->page == TALK && (h & Y) && !(h & (A | B | X))) {
        int trade = counterOffer(g);
        if (trade >= 0) {
            openCounter(g, trade);
            return;
        }
    }
    if (g->page == TALK && g->dialog == HEALER && (h & Y) && !(h & B)) {
        bindWindow(g);
        return;
    }
    if (g->page == TALK && g->dialog == TRADER && (h & Y) && !(h & B) &&
        (g->p.towpath & ROAD_PASS)) {
        marketCart(g);
        return;
    }
    if (g->page == TALK && g->dialog == INNKEEPER && (h & Y) && !(h & B)) {
        bool field = !needsDawn(&g->p) && (g->p.fold & WOOL_GIFT);
        bool boats = waitForWax(&g->p);
        passTime(&g->p, DAY_TICKS - g->p.clock);
        updateNeighbors(g, true);
        g->target = nearest(g);
        g->sound = BELL;
        g->save = 1;
        g->page = PLAY;
        note(g, boats ? "Dawn! Fresh comb and sky glass"
                : field ? "Dawn! The sheep leave the barn at seven"
                        : "Dawn! The starblooms have opened");
        updateCamera(g, true);
        return;
    }
    if (g->page == TALK && (h & (A | B)) && (circusOn(g) ? circusNext(g) || g->page == PLAY : homecomingOn(g) ? homecomingNext(g) : potScene(g) ? potNext(g) : feastOn(g) ? feastNext(g) : partyNext(g)))
        return;
    if (g->page == TALK && (h & X) && !(h & B) && askForStory(g, g->dialog))
        return;
    if (g->page == SUNMARKS) {
        browseMarks(g, c);
        return;
    }
    if (g->page == FIELD_GUIDE) {
        guideInput(g, c);
        return;
    }
    if (g->page == PANTRY) {
        pantryInput(g, c);
        return;
    }
    if (g->page == NAMING) {
        handleFriends(g, c);
        return;
    }
    if (g->page == READING) {
        readingInput(g, h);
        return;
    }
    if (g->page == ARRANGE) {
        roomInput(g, h);
        return;
    }
    if (g->page == WEAVING) {
        loomInput(g, c);
        return;
    }
    if (g->page == FINERY_BOX) {
        fineryInput(g, c);
        return;
    }
    if (g->page == SHOP) {
        trading(g, c);
        return;
    }
    if (g->page == SUPPLIES) {
        supplies(g, c);
        return;
    }
    if (g->page == BOOK || g->page == MAP) {
        journalInput(g, c);
        return;
    }
    if (g->page == HELP && !(h & B)) {
        if (g->p.area != KITE_SEA) {
            int leaf = !!(h & (R | RIGHT)) - !!(h & (L | LEFT));
            int n = fieldLeaves(&g->p);
            if (leaf) {
                g->row = (g->row + n + leaf) % n;
                g->sound = RUSTLE;
            }
        }
        return;
    }
    int n = (g->page == CREATE || g->page == DRESSING) ? lookRows(g)
            : g->page == PAUSE                           ? 7
            : g->page == OPTIONS                         ? 15
            : g->page == CHOICE                          ? 2
                                                         : 1;
    int d = !!(h & DOWN) - !!(h & UP), lr = !!(h & RIGHT) - !!(h & LEFT);
    g->row = (g->row + d + n) % n;
    // A repeated stick input can move a menu under a new button press.
    // Keep the movement and require a new confirmation on this row.
    if (n > 1 && (h & (UP | DOWN))) {
        h &= ~A;
        lr = 0;
    }
    if (h & B) {
        if (g->page == DRESSING) {
            dress(g, false);
            return;
        }
        if (g->page == CREATE) {
            g->trims = g->closeUp = false;
            g->page = TITLE;
            g->row = g->slot;
            refreshSlots(g);
            return;
        }
        if (g->page == OPTIONS || g->page == HELP || g->page == PAD_CHECK) {
            if (g->page == OPTIONS && !options(&g->opt, true))
                note(g, "Settings write failed");
            if (g->page == OPTIONS && g->shelf.settings) {
                leaveShelf(g);
                return;
            }
            g->page = PAUSE;
            g->row = g->oldRow;
            return;
        }
        g->page = PLAY;
        return;
    }
    if (g->page == OPTIONS && g->row == 1) { // Off, on, and on with lights
        int now = (g->opt.guide ? 1 + g->opt.trail : 0) + 3 + lr + !!(h & A);
        g->opt.guide = now % 3 > 0;
        g->opt.trail = now % 3 == 2;
        return;
    }
    if (g->page == OPTIONS) {
        int *values[] = {&g->opt.mode,       &g->opt.guide,  &g->opt.assist,   &g->opt.speed,
                         &g->opt.invert,     &g->opt.volume, &g->opt.music,    &g->opt.effects,
                         &g->opt.res,        &g->opt.stats,  &g->opt.deadzone, &g->opt.steady,
                         &g->opt.firstPerson, &g->opt.running, &g->opt.follow};
        int caps[] = {3, 2, 2, 9, 2, 11, 11, 11, 4, 2, 5, 2, 2, 3, 2};
        int *v = values[g->row], cap = caps[g->row];
        *v = (*v + cap + lr + !!(h & A)) % cap;
        updateCamera(g, true);
        return;
    }
    if (g->page == CREATE || g->page == DRESSING) {
        if (g->trims && d) {
            g->spin = lookRow(g, g->row) == CLOAK_SIGN ? PI : 0;
            g->closeUp = lookRow(g, g->row) == STREAK_DYE;
        }
        if (lr)
            tailor(g, lr);
    }
    if (!(h & A)) {
        if ((h & START) && g->page == PAUSE)
            g->page = PLAY;
        return;
    }
    switch (g->page) {
    case CREATE:
        g->p.travels[LEDGER_SINCE] = 1;
        resume(g, g->p);
        g->save = 1;
        // Beginning again is the moment an erased traveler is let go, and
        // only once the new one is safely on the card.
        Save before;
        g->shelf.fresh = lostTraveler(g->slot, &before);
        g->sound = BELL;
        note(g, g->p.again ? "Brindlewick   /   The first sunrise in 300 years, again" : "Brindlewick   /   The first sunrise in 300 years");
        break;
    case PAUSE:
        g->oldRow = g->row;
        switch (g->row) {
        case 0:
            g->page = PLAY;
            break;
        case 1:
            openNext(g);
            return;
        case 2:
            g->page = HELP;
            break;
        case 3:
            g->save = 3;
            break;
        case 4:
            g->page = OPTIONS;
            break;
        case 5:
            g->page = PAD_CHECK;
            break;
        case 6:
            g->save = 2;
            break;
        }
        g->row = 0;
        break;
    case DRESSING:
        dress(g, true);
        break;
    case CHOICE:
        hatch(g);
        break;
    case WAYSIDE:
        g->page = PLAY;
        break;
    case TALK:
        if (g->dialog == WICK && g->p.secondFire) {
            g->leaf = (LeafRun){.state = MAP_OF_MARCH};
            g->page = ROOT_RUN;
            g->sound = MAGIC;
        } else if (g->dialog == TRADER)
            openShop(g, g->p.fish ? SELL : BUY);
        else
            g->page = PLAY;
        break;
    }
}
static void playTick(Game *g, Cmd c) {
    g->poseTime = (g->poseTime + 1) % 5184000;
    g->household.feather -= g->household.feather > 0;
    g->household.settling -= g->household.settling > 0;
    g->sound = 0;
    if (g->page == PLAY && callOf(g->p.area) >= FIRST_VISIT)
        callOf(g->p.area) >= FIRST_LAKE ? (void)0 : callOf(g->p.area) >= FIRST_PARLOR ? parlorTick(g) : visitTick(g);
    if ((g->page == TALK || g->page == PLAY) && g->wake)
        --g->wake;
    if ((g->page == TALK || g->page == AIRMAIL) && g->speaking < 600)
        ++g->speaking;
    if (g->page == TALK && g->dialog == TRIP_HAMMER)
        hammerStroke(g);
    if (g->page == TALK && g->dialog == NEST) {
        int key;
        if (shellSongAge(g, &key) == 0)
            g->sound = TONE_LOW + key;
        else if (watchesTown(&g->p) && g->speaking == 28)
            g->sound = BELL;
    }
    if (g->page == PLAY || g->page == TALK) {
        dumplingTick(g);
        roundTick(g);
    }
    marchTick(g);
    cryptTick(g);
    briarTick(g);
    wildTick(g);
    courtTick(g);
    cellarTick(g);
    workTick(g);
    deepTick(g);
    coastTick(g);
    cityTick(g);
    tableTick(g);
    gullyTick(g);
    hollowTick(g);
    yearTick(g);
    bandTick(g);
    islesTick(g);
    troveTick(g);
    skyTick(g);
    if (g->braid.goal)
        scoutTick(g);
    petsTick(g);
    togetherTick(g);
    osierTick(g);
    snowfairTick(g);
    teapotTick(g);
    seaTick(g);
    dawdleTick(g);
    topsyTick(g);
    umTick(g);
    skyfulTick(g);
    hillTick(g);
    postTick(g);
    warmTick(g);
    kindTick(g);
    windTick(g);
    if (g->saved)
        g->saved--;
    if (g->respond)
        g->respond--;
    if (g->notice)
        g->notice--;
    if (g->palace.emberTicks)
        g->palace.emberTicks--;
    if (g->p.area == BELLWATER && (g->page == PLAY || g->page == REVEAL)) {
        float drive = g->page == REVEAL      ? clamp(1 - g->reveal / 40.f, -1, 1)
                      : g->p.mill & REVERSED ? -1
                                             : 1;
        g->paddle = remainderf(g->paddle + drive * DT * .643f, 2 * PI);
        g->current += drive * DT;
        if (fabsf(g->current) > 7200)
            g->current = 0;
    }
    if (g->page == SKY_LIFT || g->page == WIND_TALE) {
        windInput(g, c);
        return;
    }
    if (g->page == PAPER_FLEET) {
        fleetInput(g,c);
        return;
    }
    if (g->page == ROSE_WINDOW) {
        roseInput(g, c);
        return;
    }
    if (g->page == CABLE) {
        lineInput(g, c);
        return;
    }
    if (g->page == LOCK_PILOT) {
        lockInput(g,c);
        return;
    }
    if (g->page == WATER_CHOICE) {
        channelInput(g,c);
        return;
    }
    if (g->page == SURVEY_GLASS) {
        surveyInput(g, c);
        return;
    }
    if (g->page == FOX_REPLY) {
        writeLetter(g, c);
        return;
    }
    if (g->page == ROOT_RUN) {
        slideLeaf(g, c);
        return;
    }
    if (g->page == AIRMAIL) {
        skyMenu(g, c);
        return;
    }
    if (g->page == SKATING) {
        iceStep(g, c);
        return;
    }
    if (g->page == FERRY) {
        crossingStep(g, c);
        return;
    }
    if (g->page == SLUICE) {
        sluiceInput(g, c);
        return;
    }
    if (g->page == REVEAL) {
        unveiling(g, c);
        return;
    }
    if (g->page == CARILLON) {
        playChimes(g, c);
        return;
    }
    if (g->page == ANGLING) {
        angleLine(g, c);
        return;
    }
    if (g->page == CHOICE && g->hatching) {
        if (c.hit & B) {
            g->hatching = 0;
            g->page = PLAY;
        } else if (c.hit & A)
            g->hatching = 0;
        else if (--g->hatching == 57)
            g->sound = CHIME;
        return;
    }
    if (g->page != PLAY) {
        g->gait.queueDodge = g->gait.queueJump = 0;
        g->fight.action.buffer = g->fight.action.queued = 0;
        menu(g, c);
        return;
    }
    Save *p = &g->p;
    if (g->cart.active && !(c.hit & START)) {
        cartStep(g, c);
        return;
    }
    if (g->line.active && !(c.hit & START)) {
        rideLine(g, c);
        return;
    }
    if (c.hit & (START | SELECT)) {
        lowerBow(g);
        g->page = c.hit & START ? PAUSE : BOOK;
#if defined(__APPLE__)
        if ((c.hit & VIEW_TRIP) && g->welcome.back) {
            g->welcome.menus = true;
            g->welcome.back = g->welcome.offer = g->welcome.lull = 0;
            g->page = MY_TRIP;
            g->sound = RUSTLE;
        }
#endif
        g->bookTab = QUESTS;
        g->spin = 0;
        g->hint = 0;
        g->row = g->page == BOOK ? p->tracked : 0;
        g->notice = 0;
        return;
    }
    if (c.hit & WONDER) {
        lowerBow(g);
        if ((c.held & L) && (p->school & BED_LESSON)) {
            castGrowing(g);
            c.hit = 0;
        } else {
            openNext(g);
            return;
        }
    }
    if (p->school || g->magic.ice)
        tickMagic(g);
    // There is no combat inside the cottage. The free shoulder button
    // opens furniture from the doorway, including after a restart.
    if (p->area == HOME && (p->flags & DEED) && (c.hit & R)) {
        openRoom(g);
        g->sound = UI;
        return;
    }
    if (g->outfitTimer)
        --g->outfitTimer;
    else if (g->skillTimer)
        g->skillTimer--;
    else if (g->storyTimer)
        --g->storyTimer;
    else if (g->foundTimer && !g->skillTimer && !g->outfitTimer)
        g->foundTimer--;
    g->tick = (g->tick + 1) % 5184000;
    passTime(p, 1);
    if (greyWalk(p->area))
        greyStep(g);
    if ((p->area == ASHBANK || p->area == CINDER_CUT) &&
        p->clock == (ASH_BELL - DAWN_STOVE) * MINUTE_TICKS)
        g->sound = BELL;
    if (p->area == UNDERFAIR)
        fairStep(g, &c);
    if (g->tick % 1800 == 0)
        g->save = 1;
    if (!p->area && g->tick % 60 == 0) {
        float bell = dist(p->x + 3, p->z - 1);
        if (p->flags & BEACON && bell < 9 && p->hp < 100)
            p->hp++;
        if (watchesTown(p) && bell < 20) {
            if (p->hp < 100)
                p->hp = (int)fminf(p->hp + 2 + bond(p, BELLWING), 100);
            g->mana = fminf(100, g->mana + 18);
        }
    }
    if (g->invul)
        g->invul--;
    if (g->fight.hitTicks)
        --g->fight.hitTicks;
    if (p->area == KITE_SEA) {
        skyStep(g, c);
        return;
    }
    if (c.hit & UP) {
        const Signal *s = onDisk(p);
        bool aim = s && g->opt.assist && !p->riding && p->weapon &&
                   (p->tracked == Q_SIGNALS || drawing(g) || (c.held & L));
        p->yaw = aim ? atan2f(s->vane.x - p->x, s->vane.z - p->z) : g->face;
        const WindFlower *lily = onLily(p);
        if (lily && g->opt.assist && !g->y) {
            p->yaw = atan2f(lily->petal.x - p->x, lily->petal.z - p->z);
            g->gait.lineUp = 11;
        }
        g->pitch = .22f;
    }
    float s = .016f + .006f * g->opt.speed;
    if (drawing(g))
        s *= .54f;
    p->yaw = remainderf(p->yaw + c.turn * s, 2 * PI);
    g->pitch = clamp(g->pitch + c.tilt * s * (g->opt.invert ? -1 : 1),
                     (inSkyworks(p->area) || p->area == NIGHT_ROOM) ? -.47f : -.25f, .86f);
    if (inCitadel(p->area) || inSkyworks(p->area))
        castShade(g, &c);
    if (!rowing(g))
        rideInput(g, &c);
#if defined(DF_IOS_PORT)
    // A thumb selects one particular opponent, even if their order
    // around the traveler has changed since the last displayed frame.
    unsigned subject = c.hit / DF_FOE_UNIT;
    bool pedal = subject && (c.hit & DF_SITE_TAP);
    int touchedSite = pedal ? HORN_PEDAL+(int)subject-1 : g->target;
    if (subject && !pedal) dfFocusFoe(g,(int)subject-1);
    c.hit %= DF_FOE_UNIT;
#endif
#if defined(__APPLE__)
    // Absolute touch selection runs at the same point as a pad change.
    // A paused page or an activity that took the input already returned.
    if ((c.hit & CHOOSE_WEAPON) && p->weapon) {
        unsigned choice = c.hit & CHOOSE_WEAPON;
        static const unsigned key[] = {CHOOSE_BLADE, CHOOSE_BOW, CHOOSE_STAFF, CHOOSE_MAUL};
        _Static_assert(COUNT(key) == COUNT(gear), "One touch target per weapon");
        for (int i = 0; i < weaponCount(p); ++i)
            if (choice == key[i]) {
                p->weapon = gear[i].id;
                g->sound = UI;
                break;
            }
        c.hit &= ~CHOOSE_WEAPON;
        c.held &= ~CHOOSE_WEAPON;
    } else
#endif
    if ((c.hit & (LEFT | RIGHT)) && p->weapon) {
        int n = weaponCount(p);
        for (int i = 0; i < n; i++)
            if (gear[i].id == p->weapon) {
                int delta = c.hit & RIGHT ? 1 : n - 1;
                p->weapon = gear[(i + delta) % n].id;
                break;
            }
        g->sound = UI;
    }
    if (c.hit & DOWN)
        consume(g, quickItem(p));
    updateNeighbors(g, false);
    askGlow(g, &c); // Before the feet hear about it
    if (!g->fight.ring)
        easyHands(g, &c);
    g->next.lights -= g->next.lights > 0;
    if (rowing(g)) {
        rowStep(g, c);
        c.hit &= A | START | SELECT;
    } else
        travel(g, c);
    serveCustomers(g, g->moving);
    walkHart(g, false);
    tendFlock(g,false);
    tendTern(g, false);
    workStep(g, c);
    if (p->area == FIELD || g->wind.carry)
        windWalk(g, c);
    reachFlag(g);
    if (p->area == FIELD)
        reachPlace(g);
    if (g->pin > 0 && g->pin<=nlandmarks && outside(p->area)) {
        const Site *s=sites+landmarks[g->pin-1].site;
        if (s->area == p->area && dist(s->x - p->x, s->z - p->z) < 2.5f)
            g->pin = 0;
    }
    reachArea(g);
    reachSpot(g);
    if (g->freshNotice && !g->notice && !g->storyTimer && !g->skillTimer && !g->outfitTimer && !g->fight.conflict &&
        g->page == PLAY) {
        g->freshNotice = false;
        note(g, "There's something new on the notice board");
    }
    chart(g);
    liftPetal(g);
    passGate(g);
    if (inCitadel(p->area) || inSkyworks(p->area))
        castShadow(g);
    if (inSkyworks(p->area))
        vaultStep(g);
    if (p->area == RILL)
        walkRill(g);
    if (p->area == HOURWELL && g->page == TALK)
        return;
    if (g->bout.rail)
        c = railCall(g, c);
    if (!combat(g, p->riding || rowing(g) ? (Cmd){0} : c))
        return;
    settleSteps(g);
    bool descending = g->attack && g->fight.action.form == KESTREL &&
                      forms[KESTREL].duration - g->attack < DIVE_RECOVER;
    g->target = g->gait.gliding || g->gait.over || g->y>2.1f || descending ? -1 : nearest(g);
#if defined(DF_IOS_PORT)
    // Never redirect a tap to a newly nearer person, item or exit.
    if (c.hit & DF_SITE_TAP) {
        c.hit &= ~DF_SITE_TAP;
        if (pedal && dfPedalInReach(g,touchedSite))
            g->target=touchedSite;
        else if (pedal || touchedSite < 0 || g->target != touchedSite) {
            c.hit &= ~A;
            c.held &= ~A;
        }
    }
#endif
    if (g->arrived > 0 && g->arrived != g->target + 1)
        g->arrived = 0;
    // A villager can be standing in front of an animal. The explicit
    // L1 + A conversation takes priority over a passive sketch on L1.
    Cmd study = c;
    if ((c.hit & A) && actorIndex(g->target) >= 0)
        study.held &= ~L;
    if (p->area == BLACKROOT)
        listenForStag(g, study);
    if (g->stag.glass)
        study.held &= ~L;
    studyWildlife(g, study);
    if (!studyNeighbors(g, study) && !studyRoad(g, study))
        studyWings(g, study);
    if (!(g->tick & 7) && (p->area == FIELD || p->area == VAULT))
        observePatrol(g);
    int previousArea = p->area;
    bool valve = (c.hit & A) && (c.held & L) && canCool(g) && !p->riding && !g->y &&
                 !g->attack && !g->dodge;
    if (valve) {
        if (g->magic.vent)
            note(g, "Still cool   /   Let go of L1 and reach in with A");
        else if (g->mana < frostCost(p))
            note(g, "Wait for more mana");
        else {
            g->mana -= frostCost(p);
            g->sound = FROST_SOUND;
            fieldMagic(g, ICE_HAND);
        }
    }
    bool cast = valve;
    if (!cast && (c.hit & A) && (c.held & L) && !storyButton(g)) {
        bool close = foesNear(g, 6);
        cast = (close && askLull(g, c)) ||
               ((close || g->target == FROST_TUB || frostOpponent(g, frameOpponent(g))) && askFrost(g, c));
    }
    if (cast)
        g->target = -1;
    else if ((c.hit & A) && g->target >= 0 && !g->wild.progress) {
        lowerBow(g);
        // A visit is still intentional during the greeting. Let leadQuest
        // see it before clearing it, or a first meeting can steal the book.
        int visit = nlandmarks + 1 + g->target;
        int site = g->target;
        g->arrived = 0;
        if (!((c.held | c.hit) & L) || !askForStory(g, site))
            interact(g, site);
        introduce(g,site);
        if (g->pin == visit)
            g->pin = 0;
    } else if ((c.hit & A) && !g->wild.progress && !descending &&
               !(foesNear(g, SIGHT_FOE) && askFrost(g, c)) && !switchFoe(g)) {
        int place=nearbyPlace(g);
        if(place>=0) readPlace(g,place);
        else if (g->y<.3f && !g->gait.gliding && canTradeOutside(&g->p)) {
            lowerBow(g);
            openShop(g,g->p.fish ? SELL : BUY);
            g->sound=CHIME;
        } else if (callRange(g)) {
            lowerBow(g);
            whistleFlock(g);
        } else {
            int sign = nearbySign(g);
            if (sign >= 0) {
                lowerBow(g);
                copySign(g, sign);
                g->page = SIGNPOST;
                g->inspected = sign;
                g->row = 0;
                g->notice = 0;
                g->sound = UI;
            } else
                askFrost(g, c);
        }
    }
    if (p->area != previousArea)
        g->target = nearest(g);
    follow(g);
    updateCamera(g, p->area != previousArea);
}
// Somebody might have started talking just after a notice went up.
static void waitItsTurn(Game *g) {
    if (!*g->later)
        return;
    if (!strcmp(g->msg, g->later) && (g->notice || g->page == TALK)) // It's been seen
        *g->later = 0;
    else if (g->page == PLAY && !g->notice) {
        note(g, g->later);
        *g->later = 0;
    }
}
// These activities have continuous movement or timed guards despite
// owning their own pages. Live pacing and benchmark labels must agree.
bool onActionFloor(const Game *g) {
    return (g->page == BUTTON_PAGE && g->tub.mode == CAST_OFF) ||
           (g->page == HAUL_PAGE && g->haul.mode == HURTLING) ||
           (g->page == PALACE_PAGE && g->palace.mode == GLOVE_FIGHT) ||
           (g->page == FURNACE_PAGE && (g->furnace.mode == RAM_RUN || g->furnace.mode == JIG_HEAT)) ||
           (g->page == GREY_PAGE && g->grey.mode == GREY_RUN) ||
           (g->page == ASH_PAGE && g->bake.mode == ASH_RUN) ||
           (g->page == RAIN_PAGE && g->rain.mode == RAIN_MARCH) ||
           (g->page == SHIP_PAGE && g->helm.mode == SEA_RUN) ||
           (g->page == THURSDAY &&
            (g->midway.mode == TIN_CATCH || g->midway.mode == TIN_MARCH)) ||
           (g->page == GREEN_PAGE &&
            (g->green.mode == STAGE_FIGHT || g->green.mode == BELOW_WATER)) ||
           (g->page == WORKSHOP &&
            (g->bench.mode == FLOOR_FIGHT || g->bench.mode == FLOOR_ROUTE)) ||
           (g->page == MILL_PAGE && g->mill.mode == MILL_DUEL) ||
           (g->page == ESCORT_PAGE && g->escort.mode == CART_WALK) ||
           (g->page == YARD_PAGE && g->yard.mode == YARD_FLOOR);
}

// Enter the ordinary pause for this activity. Do not simulate a command
// on a confirmation screen. An unplug followed by focus loss is common.
void controllerAway(Game *g) {
    if (g->page == PLAY || g->page == ANGLING) {
        lowerBow(g);
        g->page = PAUSE;
        g->row = 0;
    } else if (g->page == ROOT_RUN && g->leaf.state == CARVING) {
        g->leaf.state = FOLDED;
    } else if (onActionFloor(g)) {
        if (g->page == BUTTON_PAGE)
            g->page = PLAY;
        else if (g->page == HAUL_PAGE)
            g->haul.mode = YARD_REST;
        else if (g->page == PALACE_PAGE)
            g->palace.mode = GLOVE_BREAK;
        else if (g->page == FURNACE_PAGE)
            hammerRest(g);
        else if (g->page == GREY_PAGE)
            greyPage(g, GREY_PAUSE);
        else if (g->page == ASH_PAGE)
            ashPage(g, ASH_HOLD);
        else if (g->page == RAIN_PAGE)
            rainPage(g, RAIN_STOP);
        else if (g->page == SHIP_PAGE)
            passageInput(g, (Cmd){.hit = START});
        else if (g->page == THURSDAY)
            midwayInput(g, (Cmd){.hit = START});
        else if (g->page == ESCORT_PAGE)
            g->escort.mode = CART_REST;
        else if (g->page == YARD_PAGE)
            g->yard.mode = YARD_PAUSE;
        else if (g->page == MILL_PAGE)
            millPage(g, MILL_HOLD);
        else if (g->page == GREEN_PAGE && g->green.mode == STAGE_FIGHT)
            theaterPage(g, STAGE_STOP);
        else if (g->page == WORKSHOP) {
            g->bench.draw = 0; // Losing a held trigger isn't a shot.
            treadInput(g, (Cmd){.hit = START});
        }
        // Swimming has no threat or timer. Its B panel is a question
        // about leaving the lake, never open that on a disconnect.
    }
}

void step(Game *g, Cmd c) {
    Moment was = {g->page, g->p.area, g->p.gold, g->p.x, g->p.z};
    int xp = g->p.xp, speaker = g->dialog;
    bool full = g->receipt.purseFull;
    if (full)
        g->receipt.purseFull = false;
    playTick(g, c);
    waitItsTurn(g);
    pealTick(g);
    welcomeTick(g, was.page);
    if (was.page == PLAY && was.area == BELLBOUGH)
        basketBell(g);
    keepLedger(g, &was);
    if (g->p.xp > xp && was.page != TITLE && was.page != CREATE && was.page != TRAVELS)
        growthFromXP(g, xp);
    if (g->page == TALK && (was.page != TALK || speaker != g->dialog ||
                            g->p.xp != xp || g->p.gold != was.gold)) {
        g->receipt.xp = g->p.xp > xp ? g->p.xp - xp : 0;
        g->receipt.coins = g->p.gold > was.gold ? g->p.gold - was.gold : 0;
    } else if (g->page == TALK && full) {
        g->receipt.purseFull = true;
    } else if (g->page != TALK && (was.page == TALK || g->receipt.purseFull)) {
        g->receipt.xp = g->receipt.coins = 0;
        g->receipt.purseFull = false;
    }
}
