#include "interface.h"
#include "dungeon.h"
#include <stdio.h>
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static void shadeControl(int x,int y,Color tint,const char *hint) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        char move[64];
        int key=touchCue(hint,move,sizeof move);
        if (key) {
            int left=x<0 ? -x-97 : x-4;
            int height=(int)fmax(44,appleDisplay.minTap);
            // The compass ends at 48, the compact utility row starts at 110.
            int top=(int)fmin(54,108-height);
            touchButton(left,top,194,height,move,key);
            dfReserveMessage(left,top,194,height);
            return;
        }
    }
#endif
    label(x,y,0,tint,"%s",hint);
}

static void glyph(int x, int y, int n, Color c) {
    switch (n) {
    case RUNE_MOON:
        icon(x - 12, y - 12, 24, I_MOON, c);
        break;
    case RUNE_STAR:
        icon(x - 12, y - 12, 24, I_SPARK, c);
        break;
    case RUNE_SUN:
        icon(x - 12, y - 12, 24, I_SUN, c);
        break;
    default:
        rect(x - 3, y - 3, 6, 6, c, 233);
        break;
    }
}
static void skyLocks(const Game *g) {
    const Save *p = &g->p;
    if (p->area == HOURWELL) {
        if (g->opt.guide) {
            bool together = p->keeper & HEARD_BOTH;
            int x = 331;
            rect(x, 54, 296, 36, INK, 224);
            for (int j = 0; j < 2; j++) {
                int id = RELIEF_BELL + j;
                bool active = together || atMirror(id, p->x, p->z) ||
                              (g->shade.set && atMirror(id, g->shade.foot.x, g->shade.foot.z));
                icon(x + 8 + 30 * j, 60, 24, I_BELL, active ? TEAL : MUTED);
            }
            const char *answer=p->keeper & COURT_SIGNAL ? "Signal sent"
                  : together               ? "Both voices"
                  : g->heron.listen        ? "Listening"
                  : g->shade.set           ? "Shadow cast"
                                           : "R1   Afterlight";
            shadeControl(-510,60,CREAM,answer);
            if (g->heron.listen && !together)
                rect(406, 83, 208 * g->heron.listen / 35, 4, TEAL, 255);
        }
        return;
    }
    const Enemy *e = g->enemy + VESPER;
    if (!seekingDawn(p)) {
        if (g->opt.guide && unbound(p) < FREE_WINGS) {
            rect(325, 54, 302, 36, INK, 215);
            label(-476, 60, 0, TEAL, "Safe behind the line");
        }
        return;
    }
    bool open = e->state == RECOVER;
    int n = unbound(p);
    const char *sign = e->wave                             ? "Jump!"
                       : e->wind && e->move == TIDE_ATTACK ? "Low wave"
                       : e->wind && e->move == FAN_ATTACK  ? "Three rays"
                       : e->wind                           ? "One ray"
                       : open                              ? "Lock open"
                       : g->heron.loose                    ? "Lock off"
                                                           : "Wings shut";
    Color tone = open ? TEAL : e->wind ? (g->heron.aimed ? 0xff9677 : GOLD) : CREAM;
    rect(199, 12, 428, 41, INK, 231);
    label(208, 16, 0, CREAM, "Vesper");
    for (int j = 0; j < 3; j++)
        glyph(302 + j * 32, 28, j, j < n ? TEAL : j == n ? GOLD : 0x66758f);
    rect(210, 43, 169, 5, 0x44516d, 255);
    rect(210, 43, 169 * e->hp / LOCK_HP, 5, open ? TEAL : GOLD, 255);
    label(-503, 15, 0, tone, "%s", sign);
    if (e->wind)
        rect(398, 43, 216 * (e->windLength - e->wind) / e->windLength, 5, tone, 255);
    else if (open)
        rect(398, 43, (int)fminf(216, e->wait * 2), 5, TEAL, 255);
    if (g->target < 0 && !g->notice && g->opt.guide) {
        int id = MOON_SOCKET + n;
        bool shadow = g->shade.set && atMirror(id, g->shade.foot.x, g->shade.foot.z);
        const char *cue = e->wave || (e->wind && e->move == TIDE_ATTACK)
                              ? "Y   Jump the ring    /    L1   Guard"
                          : e->wind && e->move == FAN_ATTACK ? "L1   Guard the fan"
                          : shadow            ? "Shadow ready    /    Wait for one ray"
                          : vesperCast(p)     ? "R1   Shadow    /    Hold L1 to reflect"
                          : open && p->weapon ? "Strike the open lock!"
                          : n == 0            ? "R1 at the west moon"
                          : n == 1            ? "R1 at the east star"
                                              : "R1 at the north sun";
        rect(69, 426, 502, 38, INK, 232);
        label(-320, 432, 0, tone, "%s", cue);
    }
}

static void fairPanel(const Game *g) {
    unsigned w = g->p.amber;
    int load = g->caravan.carrying;
    if (w & FAIR_SPAN) {
        if ((w & (COAXED | LED_ACROSS)) == COAXED && (g->opt.guide || g->caravan.waiting)) {
            float range = dist(g->caravan.at.x - g->p.x, g->caravan.at.z - g->p.z);
            rect(365, 54, 262, 34, INK, 224);
            label(376, 58, 0, g->caravan.waiting ? GOLD : TEAL, "Penny  %s   %.1f m",
                  g->caravan.waiting ? "waiting" : "nearby", (double)range);
        }
        return;
    }
    if (!g->opt.guide && !load && g->target != SHORT_PAN && g->target != LONG_PAN)
        return;
    for (int k = 0; k < 2; k++) {
        unsigned on = panGoods(w, k);
        int x = 215 + 207 * k;
        rect(x, 54, 205, 34, INK, 222);
        Color c = correctLoad(w, k) ? TEAL : CREAM;
        label(x + 11, 58, 0, c, "%s   %d / %d", k ? "East" : "West", panTotal(on), panNeed(k));
        for (int j = 0; j < panHooks(k); j++) {
            int dot = x + 145 + j * 18;
            rect(dot, 65, 12, 12, c, 255);
            if (j >= __builtin_popcount(on))
                rect(dot + 2, 67, 8, 8, INK, 255);
        }
    }
    if (load) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchStartPrompt(411);
            label(-320,411,0,CREAM,"B   Put back %s",sites[FREIGHT_1+load-1].name);
            return;
        }
#endif
        rect(297, 90, 330, 34, INK, 226);
        label(308, 94, 0, GOLD, "%s", sites[FREIGHT_1 + load - 1].name);
        label(463, 94, 0, CREAM, "B  Put back");
    }
}
void lockPanel(Game *g) {
    const Save *p = &g->p;
    if (p->area == UNDERFAIR) {
        fairPanel(g);
        return;
    }
    if (inMeridian(p->area)) {
        skyLocks(g);
        return;
    }
    if (!g->opt.guide || p->area == VAULT)
        return;
    if (inSkyworks(p->area)) {
        unsigned w = p->skyworks;
        static const int bits[] = {FIRED_GLASS, FIRED_RIVER, FIRED_SMITH, FIRED_LAMP, FIRED_POST};
        static const int marks[] = {I_BEZEL, I_RUSH, I_HAMMER, I_LAMP, I_UPDRAFT};
        rect(199, 54, 428, 38, INK, 221);
        for (int i = 0; i < 5; i++) {
            bool lit = w & bits[i];
            if (lit)
                rect(207 + 33 * i, 59, 29, 28, SELECTED, 255);
            tideGlyph(209 + 33 * i, 60, 26, marks[i], lit ? GOLD : 0x8b9eb8);
        }
        const char *cue = g->vault.coal                                ? "Carry a coal"
                          : g->vault.gust                              ? "Coal went out"
                          : g->vault.touch                             ? "Holding light"
                          : w & FIRED_POST                             ? "Five fires"
                          : p->area == EMBER_RISE && (w & STORED_WIND) ? "No wind"
                          : p->area == POST_LOFT                       ? "Post chute"
                          : p->area == ORRERY                          ? "The Hanging Sky"
                          : g->shade.set                               ? "Shadow cast"
                                                                       : "R1   Afterlight";
        shadeControl(-498,61,g->vault.gust ? RUST : CREAM,cue);
        if (g->vault.touch)
            rect(397, 85, 202 * g->vault.touch / WELL_TICKS, 4, GOLD, 255);
    } else if (inCitadel(p->area)) {
        int held = shadowSeat(g);
        int touch = footSeal(p->area, p->x, p->z);
        const char *help = held ? "Shadow holding" : "R1   Afterlight";
        if (p->area == SCRIPTORIUM && (p->watch & PRESS_OPEN))
            help = "Press open";
        else if (p->area == SHIELD_FORGE && (p->watch & MOULD_FREE))
            help = "Die loose";
        else if (p->area == GREAT_HALL && (p->watch & ORDER_STAYED))
            help = "Order stopped";
        else if (touch && touch != held)
            help = "R1   Leave shadow";
        rect(380, 54, 247, 38, INK, 224);
        icon(393, 60, 25, held ? I_CHECK : I_MOON, held ? TEAL : GOLD);
        shadeControl(427,61,CREAM,help);
    } else if (p->area == LEDGER) {
        rect(322, 54, 305, 38, INK, 228);
        label(340, 61, 0, GOLD, "Iron  %d", weight(p, 0));
        label(445, 61, 0, TEAL, "Glass  %d", weight(p, 1));
        label(548, 61, 0, CREAM, "=  %d", weight(p, 0) + weight(p, 1));
    } else if (p->area == RILL) {
        rect(423, 54, 204, 38, INK, 227);
        for (int k = 0; k < 3; k++) {
            if (p->steps % 3 == k && p->steps < RILL_COUNT)
                rect(429 + k * 39, 58, 34, 30, SELECTED, 255);
            glyph(446 + k * 39, 74, k, k == 2 ? GOLD : CREAM);
        }
        label(559, 62, 0, TEAL, "%d / 9", p->steps);
    } else if (p->area == HUSH) {
        rect(379, 54, 248, 36, INK, 227);
        icon(389, 59, 24, p->seals & RIVER_KEY ? I_CHECK : I_MOON, TEAL);
        label(421, 60, 0, CREAM, "Water");
        icon(515, 59, 24, p->seals & LIGHT_KEY ? I_CHECK : I_SUN, GOLD);
        label(546, 60, 0, CREAM, "Light");
    } else if (p->area == ARCHIVE) {
        rect(413, 54, 214, 36, INK, 227);
        icon(423, 59, 24, I_SUN, GOLD);
        label(459, 60, 0, TEAL, "%s", traceLight(p->mirrors).lit ? "Lens lit" : "Map   Select, A");
    }
}
static float scale = 10.6f;
static int mx(float x) {
    return 193 + (int)roundf(scale * x);
}
static int my(float z) {
    return 232 - (int)roundf(scale * z);
}
static void source(int id, int iconId, Color c) {
    if (inSkyworks(sites[id].area))
        tideGlyph(mx(sites[id].x) - 14, my(sites[id].z) - 14, 28, iconId, c);
    else
        icon(mx(sites[id].x) - 14, my(sites[id].z) - 14, 28, iconId, c);
}
static void lightMap(const Save *p) {
    LightPath b = traceLight(p->mirrors);
    for (int i = 1; i < b.count; i++) {
        int x = mx(b.points[i - 1].x), y = my(b.points[i - 1].z);
        int u = mx(b.points[i].x), v = my(b.points[i].z);
        if (u < x) {
            int k = u;
            u = x;
            x = k;
        }
        if (v < y) {
            int k = v;
            v = y;
            y = k;
        }
        rect(x - 2, y - 2, u - x + 5, v - y + 5, GOLD, 255);
    }
    for (int k = MIRROR_A; k <= MIRROR_E; k++) {
        int x = mx(sites[k].x), y = my(sites[k].z);
        int dy = tilted(p->mirrors, k) ? -1 : 1;
        rect(x - 11, y - 11, 22, 22, INK, 243);
        for (int i = -8; i <= 8; i++)
            rect(x + i - 1, y + dy * i - 1, 4, 4, TEAL, 255);
    }
    source(LENS, I_SUN, b.lit ? GOLD : MUTED);
    source(MEMORY, I_BOOK, CREAM);
}
static void riverMap(const Save *p) {
    rect(mx(-10), my(7.5f), 212, 159, 0x33637b, 255);
    for (int i = 0; i < 15; i++) {
        int x = mx(3 * (i % 3 - 1)), y = my(3 * (i / 3 - 2));
        int index = stoneNumber(i);
        rect(x - 15, y - 15, 30, 30, index >= 0 && index < p->steps ? SELECTED : INK, 255);
        glyph(x, y, index < 0 ? RUNE_FOG : index % 3,
              index < 0          ? MUTED
              : index < p->steps ? TEAL
                                 : GOLD);
    }
    source(VALVE, I_HAMMER, p->steps == RILL_COUNT ? TEAL : CREAM);
    source(TALLY, I_BOOK, CREAM);
}

// A line, landing or stair can be well away from the middle of the
// south wall. Use the very same site for its mark and its instructions.
typedef struct {
    int site;
    const char *where;
} MapExit;

static MapExit mapExit(int area) {
    switch (area) {
    case TOLL_CUT:     return (MapExit){SLATE_EXIT, "South arch"};
    case DROWNED_STAGE: return (MapExit){STAGE_OUT, "South line"};
    case GALLEY:       return (MapExit){GALLEY_STAIR, "West stairs"};
    case TRESTLE:      return (MapExit){PILE_PIER, "South pier"};
    case FARSTEP:      return (MapExit){STEP_LAND, "South landing"};
    case TALLRAIN:     return (MapExit){RAIN_JETTY, "South jetty"};
    case SUNDRIFT:     return (MapExit){SAND_PIER, "South pier"};
    case SHIP_DECK:    return (MapExit){SHIP_STERN, "Stern"};
    case UNDERGLASS:   return (MapExit){WELL_LADDER, "South ladder"};
    case STARLESS:     return (MapExit){ISLE_FLIGHT, "South end"};
    case SORTING_ROOM: return (MapExit){OFFICE_OUT, "South door"};
    case OLD_ROAD:     return (MapExit){ROAD_BACK, "South end"};
    case BIRCH_LOFT:   return (MapExit){WOOD_DOWN, "Northwest stairs"};
    case REED_VAULT:   return (MapExit){REED_UP, "South stairs"};
    case CHOIR_LOFT:   return (MapExit){LOFT_RETURN, "Southwest stairs"};
    case WINTER_COURT: return (MapExit){FLUE_OUT, "Southwest flue"};
    case PLUMB_CELLAR: return (MapExit){BACK_CHAIN, "South chain"};
    case WINTER_TABLE: return (MapExit){RING_DESCENT, "South stairs"};
    default:           return (MapExit){-1, NULL};
    }
}

void underMap(Game *g) {
    const Save *p = &g->p;
    Place area = places[p->area];
    scale = p->area == MERIDIAN ? 8.32f : p->area == UNDERFAIR ? 9.14f : p->area == CHOIR ? 9.1f : p->area == CRYPT ? 7.1f : p->area == BRIAR ? 7.1f : p->area == THORNWILD ? 5.2f : p->area == GULLY ? 5.9f : p->area == OSIER_TOWN ? 5.8f : p->area == SNOW_FAIR || p->area == HOP_HILL ? 6.5f : p->area == SHED_ROOM ? 21 : hollowOf(p->area) >= 0 ? 7.8f : p->area == STARLESS ? 5.7f : p->area == HALFWAY ? 9.4f : p->area == DRIP_END || p->area == DAWDLE ? 9 : p->area == LONG_HALLWAY ? 6.9f : p->area == TOPSY ? 9 : p->area == TOPSIDE ? 7 : p->area == UM ? 9 : p->area == DARK_BIT ? 7 : p->area == BACK_CUPBOARD ? 7 : p->area == HIGH_TIDE ? 6.9f : p->area == TEAPOT_ROOM ? 21 : p->area == THORN_COURT ? 9.1f : p->area == ROADHOUSE ? 11.6f : p->area == EMBERFALL ? 7.7f : p->area == LISTENING_MINE ? 8.8f : p->area == OLD_WORKINGS || p->area == UNLIT_ROOMS ? 7.2f : p->area == UNDERDEEP ? 7.2f : p->area == GLASS_COAST ? 6.6f : p->area == TIDE_CAVES || p->area == OBSERVATORY ? 9.4f : p->area == LOOKING_ROOMS || p->area == ARMORY ? 7.9f : p->area == ROUND_ROOM ? 13.2f : p->area == SUN_STORE ? 11 : p->area == BAD_WINTER ? 7.1f : houseOf(p->area) >= 0 || callOf(p->area) >= 0 ? 21 : p->area == TREASURE_HALL ? 10.6f : p->area == BIG_ROOM ? 17 : p->area == BACK_YARD ? 12.6f : ownRoom(p->area) ? 25 : p->area == KINGS_REST ? 6.6f : p->area == LONG_HALL ? 8.8f : p->area == PILLOW ? 9.4f : 10.6f;
    scale = fminf(scale, fminf(162 / area.width, 166 / area.depth)); // Whoever forgets a line above, it never covers its own name
#if defined(__APPLE__)
    if (TOUCH_UI) dfPanelPaper(640);
    else
#endif
    panel(24, 17, 592, 446);
    label(-320, inSkyworks(p->area) ? 22 : 31, 1, GOLD, "%s", p->area == ROADHOUSE ? innTitle(p) : area.name);
    int w = mx(area.width) - 193, d = 232 - my(area.depth);
    rect(192 - w, 231 - d, 2 * w + 2, 2 * d + 2, 0x738394, 255);
    rect(195 - w, 234 - d, 2 * w - 4, 2 * d - 4, 0x1e3046, 255);
    label(inSkyworks(p->area) || p->area == THORNWILD ? mx(-area.width) + 11 : 46, 79, 0, MUTED, "N");
    static char note[96];
    const char *line = "";
    switch (p->area) {
    case UNDERFAIR:
        rect(mx(-13.66f), my(3.1f), 250, 57, 0x187787, 255);
        rect(mx(-13.8f) - 6, my(-7.25f) - 13, 9, 26, TEAL, 255);
        if (p->amber & FAIR_SPAN)
            rect(mx(-1.91f), my(3.41f), 35, 62, 0xbd7446, 255);
        else
            source(FAIRE_VOICE, I_BELL, GOLD);
        for (int j = 0; j < 6; j++) {
            int x = mx(sites[FREIGHT_1 + j].x), y = my(-11);
            rect(x - 13, y - 12, 26, 24, INK, 255);
            label(-x, y - 13, 0, goodsHere(p->amber, j + 1) ? GOLD : MUTED, "%d", j + 1);
        }
        for (int j = 0; j < 2; j++) {
            int x = mx(sites[SHORT_PAN + j].x);
            label(-x, my(-4.5f) - 11, 0, correctLoad(p->amber, j) ? TEAL : GOLD, "%d", panNeed(j));
        }
        if (!(p->amber & IN_YARD)) {
            Site iris = liveSite(g, IRIS_WAIN);
            icon(mx(iris.x) - 12, my(iris.z) - 12, 24, I_PIN, TEAL);
            icon(mx(g->caravan.at.x) - 12, my(g->caravan.at.z) - 12, 24, I_LAMP, GOLD);
        }
        if (p->amber & READ_RULE)
            source(TOLL_RULE, I_BOOK, CREAM);
        line = p->amber & FAIR_SPAN
                   ? (p->amber & IN_YARD
                          ? "The old market is open again. Look for a brass rule on the north bank."
                          : "Pin for Iris. A lamp for Penny. Walk slowly over the bridge.")
                   : "Six loads in a row. Two go west for seven. Three go east for ten.";
        break;
    case MERIDIAN:
        rect(mx(-15), my(STILL_LINE), mx(15) - mx(-15), 3, CREAM, 255);
        rect(mx(-1.6f), my(2.91f), 27, 27, 0x77474e, 255);
        icon(182, my(1.3f) - 11, 22, I_SHIELD, g->p.keeper & COURT_SIGNAL ? TEAL : GOLD);
        source(WING_TRACT, I_BOOK, CREAM);
        for (int i = 0; i < 3; i++) {
            Site m = sites[MOON_SOCKET + i];
            glyph(mx(m.x), my(m.z), i, i < unbound(p) ? TEAL : i == unbound(p) ? GOLD : MUTED);
        }
        if (unbound(p) == FREE_WINGS)
            rect(179, my(18) - 3, 28, 9, GOLD, 255);
        else
            icon(183, my(17), 20, I_LOCK, MUTED);
        line = unbound(p) == FREE_WINGS
                   ? "North past Vesper to the well. South to the sky wheel."
                   : "Safe below white. R1 on the gold sign. One ray can open a lock.";
        break;
    case NIGHT_ROOM:
        for (int j = 0; j < 8; j++)
            rect(mx(-10), my(4 - j * .5f), 212, 2, 0x654a52, 255);
        source(LOST_PLANS, I_BOOK, p->printer & READ_PLANS ? TEAL : GOLD);
        source(NIGHT_PRESS, I_SPARK, p->printer & SKY_MODEL ? TEAL : GOLD);
        rect(mx(0) - 13, my(12) - 3, 26, 6, 0xa87359, 255);
        line = "Ribbon book by the steps. Night press on the high floor.";
        break;
    case OWLHOLD:
        for (int k = -1; k <= 1; k += 2)
            rect(mx(-10), my(7.6f + .8f * k) - 1, mx(10) - mx(-10), 3, MUTED, 255);
        rect(mx(-1.9f), my(-.35f), mx(1.9f) - mx(-1.9f), my(-2.65f) - my(-.35f), 0xb98b58, 255);
        if (yardOpen(p))
            source(YARD_GATE, I_LAMP, p->trials ? TEAL : GOLD);
        source(HOLD_STOVE, I_TEA, CREAM);
        source(WATCH_LOG, I_BOOK, p->hold & READ_LOG ? TEAL : GOLD);
        source(SOCK_PEGS, I_PEOPLE, p->hold & COUNTED_PEGS ? TEAL : MUTED);
        source(ROAD_TABLE, I_LAMP, p->hold & LONG_LIT ? TEAL : INK);
        source(MARCH_DOOR, I_BELL, p->hold & OWL_BADGE ? GOLD : MUTED);
        source(ROAD_LAMP, I_SUN, p->hold & ROAD_OPEN ? TEAL : GOLD);
        line = "Road table in the middle. Log and great lamp to the north. Soup to the west.";
        break;
    case CRYPT:
        for (int i = 0; i < cryptWallCount; i++) {
            const CryptWall *w = cryptWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x5a6884, 255);
        }
        for (int i = 0; i < cryptPillarCount; i++) {
            int x = mx(cryptPillars[i].x), y = my(cryptPillars[i].z);
            rect(x - 4, y - 4, 9, 9, 0x5a6884, 255);
            rect(x - 2, y - 2, 5, 5, 0xa4b6c8, 255);
        }
        for (int i = 0; i < COUNT(cryptSills); i++)
            rect(mx(cryptSills[i].left), my(CRYPT_LINE) - 1,
                 mx(cryptSills[i].right) - mx(cryptSills[i].left), 3, GOLD, 255);
        if (!(p->crypt & DREW_BOLT))
            rect(mx(BOLT_X) - 2, my(BOLT_Z + 1.25f), 4, my(BOLT_Z - 1.25f) - my(BOLT_Z + 1.25f), RUST, 255);
        else
            rect(mx(BOLT_X), my(BOLT_Z - 1.25f) - 1, 10, 3, TEAL, 255);
        if (p->crypt & BEAT_UNDERTOW)
            source(CLASP_STAND, I_SHIELD, p->crypt & TIDE_CLASP ? TEAL : GOLD);
        source(OSIER_SHELF, I_BOOK, p->crypt & READ_SHELF ? TEAL : GOLD);
        source(TIDE_BOOK, I_BOOK, p->crypt & READ_TIDES ? TEAL : GOLD);
        source(WEST_CHEST, I_PACK, p->crypt & WEST_HOARD ? TEAL : GOLD);
        source(EAST_CHEST, I_PACK, p->crypt & EAST_HOARD ? TEAL : GOLD);
        if ((p->crypt & (BEAT_UNDERTOW | TIDE_CLASP)) == BEAT_UNDERTOW)
            line = "Look under the helmet on the north stand. The other guards still walk their rounds.";
        else if (p->crypt & TIDE_CLASP) {
            snprintf(note, sizeof note, "Tide clasp. Block a light hit for %d stamina. The guards still walk their rounds.",
                     guardCost(p));
            line = note;
        } else if (p->crypt & DREW_BOLT)
            line = "West passage open. Keep south of either gold line to stay safe.";
        else
            line = "South of the gold lines is safe. Go round the shield or wait for a swing.";
        break;
    case BRIAR:
        for (int i = 0; i < briarHedgeCount; i++) {
            const CryptWall *w = briarHedges + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x34604a, 255);
        }
        for (int i = 0; i < briarStoneCount; i++)
            rect(mx(briarStones[i].x) - 5, my(briarStones[i].z) - 5, 11, 11, 0x949eac, 255);
        rect(mx(6.6f), my(-13.8f), mx(16.6f) - mx(6.6f), my(-22.2f) - my(-13.8f), 0x2c6f8a, 255);
        rect(mx(11.4f), my(-16.4f), mx(15) - mx(11.4f), my(-19.6f) - my(-16.4f), 0x46684a, 255);
        rect(mx(-1.8f), my(BRIAR_LINE - .8f) - 1, mx(1.8f) - mx(-1.8f), 3, GOLD, 255);
        source(POST_KETTLE, I_TEA, CREAM);
        source(POST_BOOK, I_BOOK, p->briar & READ_POST_BOOK ? TEAL : GOLD);
        source(ISLET_CHEST, I_PACK, p->frost & ISLET_FIND ? TEAL : GOLD);
        source(HOLLOW_STUMP, I_PACK, p->briar & STUMP_HOARD ? TEAL : GOLD);
        source(LOST_CART, I_PACK, p->briar & CART_HOARD ? TEAL : GOLD);
        line = p->briar & BEAT_OLD_HEDGE
                   ? "Old Hedge has sat down. The others still grumble about at night."
                   : "The lamp and everything south of the gold line is safe. Past it, take care.";
        break;
    case THORNWILD:
        rect(mx(-25.6f), my(8.2f), mx(-9.8f) - mx(-25.6f), my(-6.4f) - my(8.2f), 0x5e4336, 255);
        rect(mx(9.8f), my(12.6f), mx(25.6f) - mx(9.8f), my(-5.8f) - my(12.6f), 0x2b5866, 255);
        rect(mx(-13.8f), my(27.4f), mx(15) - mx(-13.8f), my(13.6f) - my(27.4f), 0x7b6a3e, 255);
        for (int i = 0; i < wildHedgeCount; i++) {
            const CryptWall *w = wildHedges + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x34604a, 255);
        }
        for (int i = 0; i < wildStoneCount; i++)
            rect(mx(wildStones[i].x) - 4, my(wildStones[i].z) - 4, 9, 9, 0x949eac, 255);
        rect(mx(-2.4f), my(WILD_LINE - .9f) - 1, mx(2.4f) - mx(-2.4f), 3, GOLD, 255);
        source(CAMP_KETTLE, I_TEA, CREAM);
        source(THISTLE, I_TEA, GOLD);
        source(OLD_SLED, I_PACK, p->wild & SLED_HOARD ? TEAL : GOLD);
        rect(mx(13.9f), my(-21.9f), mx(16.9f) - mx(13.9f), my(-24.9f) - my(-21.9f), 0x9fd6e0, 255);
        if (threadsOpen(p, DADS_HAT))
            source(DADS_HAT, I_PACK, GOLD);
        for (int i = 0; i < QUARRIES; i++) {
            int read = signsRead(p, i);
            for (int k = 0; k < SIGNS; k++) // One sign at a time, as the trail is found.
                if ((p->wild & READ_HUNTS) && k <= read)
                    source(WILD_SIGN + SIGNS * i + k, I_BOOK, k < read ? TEAL : GOLD);
        }
        if (huntsPaid(p) == QUARRIES)
            source(THORN_DOOR, I_SUN, p->court & SENT_WORD ? TEAL : GOLD);
        line = huntsPaid(p) == QUARRIES ? "All three are settled. There's a door with a crown on it, at the north end."
               : p->wild & READ_HUNTS
                   ? "Rust in the west, water in the east, straw in the north. The camp is safe."
                   : "The camp is safe. The hunt book at Owlhold says what to look for.";
        break;
    case ROADHOUSE:
        for (int i = 0; i < REPAIRS; i++)
            if (repairs[i].site != MEND_GARDEN_SITE)
                source(repairs[i].site, i == MEND_HEARTH ? I_STOVE : i == MEND_KITCHEN ? I_TEA : i == MEND_ROOMS ? I_MOON : I_PAW,
                       mended(p, i) ? TEAL : GOLD);
        rect(mx(5.2f), my(4.5f), mx(9.7f) - mx(5.2f), my(3.7f) - my(4.5f), 0xb98b58, 255);
        if (p->inn & OWN_INN)
            source(INN_DESK, I_BOOK, p->innTill >= DAY_TICKS ? GOLD : CREAM);
        if (mended(p, MEND_HEARTH))
            source(FIG, I_BELL, p->inn & HIRED_FIG ? TEAL : GOLD);
        if (p->inn & OWN_INN)
            source(INN_HATCH, I_SHIELD, p->inn & BEAT_COPPER ? TEAL : RUST);
        line = !(p->inn & OWN_INN)      ? "Have a look round. The price is on the board outside."
               : !(p->inn & INN_OPENED) ? "Mend any three things and the inn opens. The garden is outside."
                                        : "Ledger by the door. The hatch in the north is dangerous, and nobody has to use it.";
        break;
    case EMBERFALL:
        if (schoolSite(p,STEAM_VALVE)) source(STEAM_VALVE, I_MEND, TEAL);
        for (int i = 0; i < emberWallCount; i++) {
            const CryptWall *w = emberWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), i < 3 ? 0xb5573f : 0x8d6a62, 255);
        }
        for (int i = -4; i <= 4; i++) { // A round pool, in nine strips
            float half = SPRING_R * sqrtf(1 - i * i / 20.25f), z = SPRING_Z + SPRING_R * i / 4.5f;
            rect(mx(SPRING_X - half), my(z) - 3, mx(SPRING_X + half) - mx(SPRING_X - half), 7, 0x5fb9c4, 255);
        }
        if (ashOpen(p))
            source(WHITE_ARCH, I_BELL, p->ashbank & FOUND_ASHBANK ? CREAM : GOLD);
        source(ONDRA, I_HAMMER, p->ember & TOLD_ONDRA ? TEAL : GOLD);
        source(NUB, I_LAMP, p->ember & MET_NUB ? TEAL : GOLD);
        source(HOT_SPRING, I_HEART, TEAL);
        source(MINE_LIFT, I_COMPASS, p->ember & LIT_FORGE ? GOLD : MUTED);
        source(WORKINGS_GATE, I_SHIELD, p->ember & BEAT_COLOSSUS ? TEAL : RUST);
        line = p->ember & LIT_FORGE ? "Lift in the northeast. The red sign in the northwest is dangerous, and nobody has to go."
                                    : "The forge is at the north end. The spring is warm, and it's free.";
        break;
    case LISTENING_MINE:
        rect(mx(-13), my(GAP_Z + GAP_HALF), mx(13) - mx(-13), my(GAP_Z - GAP_HALF) - my(GAP_Z + GAP_HALF), INK, 255);
        if (p->ember & SET_CARTS)
            rect(mx(-1.7f), my(GAP_Z + GAP_HALF), mx(1.7f) - mx(-1.7f), my(GAP_Z - GAP_HALF) - my(GAP_Z + GAP_HALF), 0xb98b58, 255);
        for (int i = 0; i < mineWallCount; i++) {
            const CryptWall *w = mineWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x6d5a72, 255);
        }
        rect(mx(-13), my(17.8f), mx(13) - mx(-13), my(15.9f) - my(17.8f), 0xd98f7a, 255);
        source(CART_WEIGHTS, I_HAMMER, p->ember & SET_CARTS ? TEAL : GOLD);
        source(GLASS_SEAM, I_SPARK, p->ember & SEAM_TODAY ? MUTED : GOLD);
        source(SHALE, I_PEOPLE, p->ember & MET_SHALE ? TEAL : GOLD);
        source(LISTEN_WALL, I_TEA, p->ember & HEARD_MOUNTAIN ? TEAL : GOLD);
        source(DRILL_RIG, I_BOOK, p->ember & READ_DRILL ? TEAL : GOLD);
        source(DRILL_TOOTH, I_PIN, p->ember & PULLED_SPLINTER ? TEAL : RUST);
        line = p->ember & PULLED_SPLINTER ? "In, and out. The seam has a new bit of glass every morning."
               : p->ember & SET_CARTS     ? "It's quiet over here. That's Shale, on the left."
                                          : "The carts on the right level the bridge.";
        break;
    case UNDERDEEP:
        if (schoolSite(p,TUCK_GLASS)) source(TUCK_GLASS, I_SUN, GOLD);
        if (schoolSite(p,LAMP_STEPS)) source(LAMP_STEPS, I_BOOK, TEAL);
        for (int i = 0; i < deepWallCount; i++) {
            const CryptWall *w = deepWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), i % 2 ? 0x7d6cae : 0xa56f8c, 255);
        }
        for (int i = -6; i <= 6; i++) { // A round lake, in thirteen strips
            float half = LAKE_R * sqrtf(1 - i * i / 42.25f), z = LAKE_Z + LAKE_R * i / 6.5f;
            rect(mx(-half), my(z) - 4, mx(half) - mx(-half), 9, p->deep & LIT_LAKE ? 0x5fd0e4 : 0x25305c, 255);
        }
        source(NOD, I_PEOPLE, p->deep & TOLD_NOD ? TEAL : GOLD);
        source(TUCK, I_PEOPLE, p->deep & KNOWS_GLOW ? TEAL : GOLD);
        source(PAN_SHELF, I_TEA, p->deep & HUNG_PANS ? TEAL : GOLD);
        source(WARM_BED, I_HEART, TEAL);
        source(LETTER_RACK, I_BOOK, p->deep & READ_LETTERS ? TEAL : GOLD);
        source(PILLOW_DOOR, I_COMPASS, (p->deep & LIT_LAKE) && (p->deep & READ_LETTERS) ? GOLD : MUTED);
        source(UNLIT_GATE, I_SHIELD, p->deep & BEAT_BIG_DIM ? TEAL : RUST);
        line = "The curtain is north, past the lake. The red sign in the northeast is dangerous, and nobody has to go.";
        break;
    case PILLOW:
        for (int i = 0; i < pillowWallCount; i++) {
            const CryptWall *w = pillowWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x8f77b8, 255);
        }
        rect(mx(-13), my(15.6f), mx(13) - mx(-13), my(11.8f) - my(15.6f), 0xcf9cae, 255);
        source(EIDER, I_PEOPLE, p->deep & MET_EIDER ? TEAL : GOLD);
        source(LOW_SEAT, I_BELL, p->deep & SANG_LOW ? TEAL : GOLD);
        if (p->deep & SANG_LOW)
            source(SEA_CRACK, I_COMPASS, p->deep & SAW_SEA ? TEAL : GOLD);
        line = p->deep & SANG_LOW ? "It's facing the other way now. The new gap is on the right." : "Shh. That's not a wall.";
        break;
    case GLASS_COAST: {
        bool out = p->coast & SEA_OUT;
        float edge = out ? CHANNEL_Z : SHORE_Z;
        rect(mx(-22), my(24), mx(22) - mx(-22), my(edge) - my(24), 0x2f7f9a, 255);
        if (out)
            rect(mx(-22), my(CHANNEL_Z), mx(22) - mx(-22), my(SHORE_Z) - my(CHANNEL_Z), 0xb8a886, 255);
        for (int i = -5; i <= 5; i++) {
            float half = ISLE_R * sqrtf(1 - i * i / 30.25f), z = ISLE_Z + ISLE_R * i / 5.5f;
            rect(mx(-half), my(z) - 4, mx(half) - mx(-half), 9, 0xd8c79a, 255);
        }
        for (int i = 0; i < coastWallCount; i++) {
            const CryptWall *w = coastWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), i ? 0x8a8098 : 0xa56f5c, 255);
        }
        source(MARRAM, I_PEOPLE, p->coast & TOLD_MARRAM ? TEAL : GOLD);
        source(BOOM, I_PEOPLE, p->coast & MET_BOOM ? TEAL : GOLD);
        source(BEACH_SHELL, I_BELL, CREAM);
        source(GULL_NEST, I_LEAF, p->coast & PIECE_WING ? TEAL : GOLD);
        source(ROCK_POOL, I_SPARK, p->coast & PIECE_RIVER ? TEAL : out ? GOLD : MUTED);
        source(SAFE_NET, I_SPARK, p->coast & PIECE_HAMMER ? TEAL : out ? MUTED : GOLD);
        source(CAVE_MOUTH, I_COMPASS, out ? GOLD : MUTED);
        source(RAFT_OUT, I_COMPASS, out ? MUTED : GOLD);
        source(ANDARNA, I_SUN, lessonsLearned(p) == ALL_LESSONS ? TEAL : GOLD);
        source(STAR_DOOR, I_CROWN, p->coast & SAW_PICTURE ? TEAL : GOLD);
        line = out ? "The tide is out. You can walk to the caves. The raft is sitting on the sand."
                   : "The tide is in. The raft floats, and the net is wet. Blow the big shell to turn it round.";
        break;
    }
    case TIDE_CAVES:
        for (int i = 0; i < caveWallCount; i++) {
            const CryptWall *w = caveWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x4f7f8a, 255);
        }
        for (int i = 0; i < SPOUTS; i++)
            icon(mx(spouts[i].x) - 8, my(spouts[i].z) - 8, 16, I_SPARK, 0xbfeaf2);
        source(CAVE_LAMP, I_LAMP, p->coast & PIECE_LAMP ? TEAL : GOLD);
        source(LOOK_GATE, I_SHIELD, p->coast & BEAT_LOOKING ? TEAL : RUST);
        line = "The stars are blowholes. Wait for the whoosh, then walk past. The red sign is dangerous, and nobody has to go.";
        break;
    case OBSERVATORY: {
        for (int i = 0; i < starWallCount; i++) {
            const CryptWall *w = starWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x6f6a98, 255);
        }
        Point way[SUN_MIRRORS + 3];
        int n = p->coast & WINDOW_WHOLE && !(p->coast & TURNED_SUN) ? sunPath(g->sunlight.turn, way, COUNT(way)) : 0;
        for (int i = 1; i < n; i++) // The beam, all along or straight up and down or slantwise
            for (int k = 0; k <= 24; k++) {
                float u = k / 24.f;
                rect(mx(way[i - 1].x + (way[i].x - way[i - 1].x) * u) - 1, my(way[i - 1].z + (way[i].z - way[i - 1].z) * u) - 1, 4, 4, GOLD, 255);
            }
        for (int i = 0; i < SUN_MIRRORS; i++)
            source(SUN_STAND + i, I_SPARK, p->coast & TURNED_SUN || g->sunlight.turn[i] == sunNotch(i) ? TEAL : GOLD);
        source(STAR_WINDOW, I_CROWN, p->coast & WINDOW_WHOLE ? TEAL : GOLD);
        source(OLD_PICTURE, I_BOOK, p->coast & SAW_PICTURE ? TEAL : p->coast & TURNED_SUN ? GOLD : MUTED);
        line = p->coast & TURNED_SUN ? "The picture is on the right-hand wall." : "Mirror to mirror to mirror, then the window. The dots show where the sun is going now.";
        break;
    }
    case KINGS_REST:
    case LONG_HALL:
    case ARMORY: {
        bool city = p->area == KINGS_REST, hall = p->area == LONG_HALL;
        const CryptWall *walls = city ? cityWalls : hall ? hallWalls : armoryWalls;
        int count = city ? cityWallCount : hall ? hallWallCount : armoryWallCount;
        if (hall)
            rect(mx(-1.5f), my(14.4f), mx(1.5f) - mx(-1.5f), my(-16.4f) - my(14.4f), 0x7c3350, 255);
        for (int i = 0; i < count; i++) {
            const CryptWall *w = walls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), city && i > 5 ? 0x8f8cb8 : city ? 0x7a6a92 : hall && i < 5 ? 0x7f7ca8 : 0xb98452, 255);
        }
        if (city) {
            rect(mx(-12.1f), my(19), 5, my(-23) - my(19), 0xd9a648, 255);
            if (p->city & LID_OPEN)
                rect(mx(1.4f), my(20), mx(2.8f) - mx(1.4f), my(-23) - my(20), 0xffe9a8, 255);
            source(POSY, I_LAMP, p->city & MET_POSY ? TEAL : GOLD);
            source(WARM_PIPE, I_SPARK, p->city & FELT_PIPE ? TEAL : GOLD);
            source(BETTANY, I_PEOPLE, p->city & MET_BETTANY ? TEAL : GOLD);
            source(CITY_CLOCK, I_BELL, CREAM);
            if (minuteOpen(p))
                source(WEST_DOOR, I_HOME, p->minuteCase ? TEAL : GOLD);
            if (p->minuteCase) {
                source(WEST_CUFF, I_MEND, p->minuteCase & (CASE_NOTE << COAT_SAMPLE) ? TEAL : GOLD);
                source(BALLOON_TAG, I_PIN, p->minuteCase & (CASE_NOTE << BACK_OF_SIGN) ? TEAL : GOLD);
            }
            source(QUAY_CAT, I_PAW, p->city & MET_CAT ? TEAL : GOLD);
            source(PALACE_DOOR, I_CROWN, p->city & TOLD_QUILL ? TEAL : GOLD);
            for (int i = 0; i < FIRES; i++)
                if (tableOpen(p, SQUARE_GUEST + i))
                    source(SQUARE_GUEST + i, I_PEOPLE, GOLD);
            source(ARMORY_GATE, I_SHIELD, p->city & BEAT_ARMOR ? TEAL : RUST);
            line = p->table & DAWN_CAME ? "The sun is on the whole street now. Nobody has to take turns."
                   : p->city & LID_OPEN ? "There's a stripe of sun up the middle of the street. Everybody is taking turns."
                                      : "The palace is at the top. The red sign is dangerous, and nobody has to go.";
        } else if (hall) {
            source(QUILL, I_PEOPLE, p->city & TOLD_QUILL ? TEAL : GOLD);
            if (p->minuteCase) {
                source(MINT_TRAY, I_STOVE, p->minuteCase & (CASE_NOTE << MINT_SLIP) ? TEAL : GOLD);
                source(SHIFT_SLATE, I_BOOK, p->minuteCase & (CASE_NOTE << DUTY_LIST) ? TEAL : GOLD);
            }
            source(LETTER_HOLES, I_BOOK, p->city & READ_HOLES ? TEAL : CREAM);
            source(VOICE_HORN, I_BELL, p->city & SAME_COUGH ? TEAL : GOLD);
            source(LOFT_STAIRS, I_SUN, p->city & LID_OPEN ? TEAL : p->city & SAME_COUGH ? GOLD : MUTED);
            if (p->table & ASKED_CHAIRS) {
                source(ROUND_DOOR, I_HOME, p->table & RANG_HOME ? TEAL : GOLD);
                source(WINTER_DOOR, I_SHIELD, p->table & BEAT_WINTER ? TEAL : RUST);
            }
            source(GOLD_CHAIR, I_CROWN, p->city & SAW_THRONE ? TEAL : p->city & LID_OPEN ? GOLD : MUTED);
            line = p->city & LID_OPEN ? "The sun has come in, right down to the far end." : "Quill's desk is on the left. The curtain is at the far end.";
        } else {
            rect(mx(-14.8f), my(ARMORY_LINE - .9f) - 1, mx(14.8f) - mx(-14.8f), 3, GOLD, 255);
            source(ARMORY_LAMP, I_LAMP, GOLD);
            source(POLISH_CHEST, I_PACK, p->city & POLISH_HOARD ? TEAL : GOLD);
            source(HELMET_CHEST, I_PACK, p->city & HELMET_HOARD ? TEAL : GOLD);
            if (p->city & BEAT_ARMOR)
                source(LAST_ARMOR, I_HEART, p->city & SPARE_STRAP ? TEAL : GOLD);
            line = p->city & BEAT_ARMOR ? "It's at the north end, having a sit down."
                                        : "Everything south of the gold line is safe. The big one does whatever you did last.";
        }
        break;
    }
    case ROUND_ROOM:
        for (int i = 0; i < 40; i++) {
            float a = i * PI / 20;
            rect(mx(tableHeart.x + 2.8f * sinf(a)) - 4, my(tableHeart.z + 2.8f * cosf(a)) - 4, 8, 8, 0xb98452, 255);
        }
        for (int i = 0; i < FIRES; i++)
            source(PLACE_SEAT + i, I_PEOPLE, p->table & TABLE_SET ? TEAL : GOLD);
        source(SIXTH_PLACE, I_HOME, p->table & KING_UP ? TEAL : GOLD);
        source(STORE_STAIRS, I_SUN, p->table & DAWN_CAME ? TEAL : p->table & KING_UP ? GOLD : MUTED);
        source(ROUND_WORDS, I_BOOK, CREAM);
        if (atTable(p)) {
            source(QUILL_STAND, I_PEOPLE, GOLD);
            source(BETTANY_STAND, I_PEOPLE, GOLD);
        }
        line = p->table & DAWN_CAME ? "Everybody has gone home for their tea. The small place is empty, and that's right."
                                    : "River, wing, glass, lamp, hammer. The small place is nearest the door.";
        break;
    case SUN_STORE:
        for (int i = 0; i < FIRES; i++)
            rect(mx(sunTanks[i].x - 1.8f), my(sunTanks[i].z + 1.8f), mx(3.6f) - mx(0), my(0) - my(3.6f), p->table & DAWN_CAME ? 0x8a7a50 : 0xf2c860, 255);
        source(SHARED_WHEEL, I_PEOPLE, p->table & SHARED_DAWN ? TEAL : GOLD);
        source(RETURN_WHEEL, I_SUN, p->table & RETURNED_HOURS ? TEAL : GOLD);
        line = p->table & DAWN_CAME ? "One of the wheels has six handprints on it." : "Bettany's wheel is on the left, and Nod's is on the right. Neither will do anything until you say so twice.";
        break;
    case TREASURE_HALL:
        for (int i = 0; i < trovePillarCount; i++)
            rect(mx(trovePillars[i].x) - 4, my(trovePillars[i].z) - 4, 8, 8, 0xe2b055, 255);
        rect(mx(-1.1f), my(-3.8f), mx(1.1f) - mx(-1.1f), my(-10) - my(-3.8f), 0xb03048, 255);
        rect(mx(-1.9f), my(1.9f), mx(1.9f) - mx(-1.9f), my(-1.9f) - my(1.9f), 0x7fb8d8, 255);
        for (int i = 0; i < ODDITIES; i++) {
            const Site *s = sites + PLINTH + i;
            rect(mx(s->x) - 5, my(s->z) - 5, 10, 10, treasured(p, i) ? 0xf2c050 : 0x7a6a72, 255);
        }
        for (int i = 0; i < ARMS; i++)
            source(ARM_ARCH + i, I_HAMMER, ownsArm(p, i) ? TEAL : MUTED);
        for (int i = 0; i < SETS; i++)
            source(SET_WALL + i, i == LOST_BELLS ? I_CROWN : i == ODD_SOCKS ? I_LEAF : I_SUN, setShown(p, i) ? TEAL : GOLD);
        source(VELVET_MOLE, I_PEOPLE, GOLD);
        line = "The Treasure Cellar. Whatever you find goes on show by itself. Velvet knows where to look for the rest.";
        break;
    case BIG_ROOM:
    case BACK_YARD: {
        const Lump *k = p->area == BIG_ROOM ? bigLumps : yardLumps;
        for (int i = 0; i < (p->area == BIG_ROOM ? bigLumpCount : yardLumpCount); i++, k++) {
            float d = k->d ? k->d : k->w;
            rect(mx(k->x - k->w), my(k->z + d), mx(k->x + k->w) - mx(k->x - k->w), my(k->z - d) - my(k->z + d), k->d ? 0xb98b58 : 0x7fae62, 255);
        }
        if (p->area == BIG_ROOM) {
            source(STELLUM, I_LEAF, petBond(p, STELLUM_PET) == BEST_OF_FRIENDS ? TEAL : GOLD);
            source(CLAUDE, I_HEART, petBond(p, CLAUDE_PET) == BEST_OF_FRIENDS ? TEAL : GOLD);
            source(NUT_JAR, I_LEAF, p->pets & TREATED ? TEAL : CREAM);
            source(CAT_BRUSH, I_PACK, p->pets & TREATED << CLAUDE_PET ? TEAL : CREAM);
            source(FISH_TANK, I_FISH, fishKnown(p) == FISH_KINDS ? TEAL : CREAM);
            source(STIR_POT, I_STOVE, dishesKnown(p) >= DISHES ? TEAL : GOLD);
            for (int i = 0; i < 2; i++)
                source(TRICK_TIN + i, I_PAW, nextTrick(p) >= 0 && nextTrick(p) / TRICKS_EACH == i ? GOLD : CREAM);
            line = "The copper pot's by the west wall, and the fish tank's along the south one. Nuts are by the window.";
        } else {
            source(LANE_GATE, I_FAR, p->made & FEASTED ? TEAL : GOLD);
            source(HILL_STILE, I_FAR, p->hop & STOOD_TALL ? TEAL : GOLD);
            source(SASHA, I_HEART, petBond(p, SASHA_PET) == BEST_OF_FRIENDS ? TEAL : GOLD);
            source(DOG_BOWL, I_LEAF, p->pets & TREATED << SASHA_PET ? TEAL : CREAM);
            source(DOG_BALL, I_SUN, CREAM);
            source(TRICK_TIN + SASHA_PET, I_PAW, nextTrick(p) >= SASHA_PET * TRICKS_EACH ? GOLD : CREAM);
            source(BIG_HOOP, I_PEOPLE, tricksKnown(p) == ALL_TRICKS ? TEAL : CREAM);
            line = "Sasha goes all the way round the fence every evening. Nothing has ever got in. Nothing has ever tried.";
        }
        break;
    }
    case SNUG:
        rect(mx(-1.7f), my(5), mx(1.7f) - mx(-1.7f), my(4.2f) - my(5), 0xb87860, 255);
        for (int k = -1; k <= 1; k += 2)
            rect(mx(2.f * k - .5f), my(2.2f), mx(1) - mx(0), my(1.2f) - my(2.2f), choiceInk(SNUG_CHAIRS, snugColor(p, SNUG_CHAIRS)), 255);
        rect(mx(2.5f), my(-.9f), mx(4.1f) - mx(2.5f), my(-2.5f) - my(-.9f), 0xc48a54, 255);
        source(SNUG_FIRE, I_STOVE, p->snug & FIRE_LIT ? TEAL : GOLD);
        source(SNUG_CHAIR, I_HOME, CREAM);
        source(SNUG_TABLE, I_PEOPLE, picturesHung(p) == JIGSAWS ? TEAL : GOLD);
        source(SNUG_BOOK, I_BOOK, CREAM);
        if (snugCaller(p) >= 0)
            source(SNUG_GUEST, I_PEOPLE, TEAL);
        line = p->snug & FIRE_LIT ? "The fire's in until morning. Somebody's come to sit by it. The table's on the east side." : "The fire's on the north wall. The table's on the east side, and the book of colors is by the west wall.";
        break;
    case COTTAGE_LOFT:
        rect(mx(4.3f), my(2.7f), mx(4.9f) - mx(4.3f), my(-1.9f) - my(2.7f), 0xb98b58, 255);
        rect(mx(-4.2f), my(2.7f), mx(-1.6f) - mx(-4.2f), my(-.7f) - my(2.7f), 0xe0705a, 255);
        source(ATTIC_GLASS, I_COMPASS, GOLD);
        source(ATTIC_SHELF, I_PACK, CREAM);
        source(ATTIC_BED, I_HOME, CREAM);
        source(ATTIC_WEB, I_LEAF, MUTED);
        line = "Your loft. Something from each of the big ones goes on the hooks by itself.";
        break;
    case SUNROOM:
        for (int i = 0; i < POTS; i++)
            source(SUN_POT + i, I_LEAF, p->cottage & (unsigned)TENDED << i ? TEAL : GOLD);
        source(SUN_NOTE, I_BOOK, CREAM);
        line = (p->cottage / TENDED & 15) == 15 ? "All four have had their water. They'd like to be left alone now." : "Four pots. The gold ones still want their water today.";
        break;
    case SWEET_SHOP:
        rect(mx(-3), my(2.3f), mx(3) - mx(-3), my(1.5f) - my(2.3f), 0xd98aa0, 255);
        source(HOMELY + 0, I_PACK, CREAM);
        source(DILLY, I_HEART, GOLD);
        source(TOFFEE_PULL, I_HAMMER, shopShare(p) >= 2 ? TEAL : CREAM);
        line = shopShare(p) ? "Your jar is by the till. It fills up while you're out." : "Ask Dilly what's in the jars. She'll sell you a share in the shop, too.";
        break;
    case TALLA_KITCHEN:
        rect(mx(-3.1f), my(4.7f), mx(3.1f) - mx(-3.1f), my(3.7f) - my(4.7f), 0xb98b58, 255);
        source(HOMELY + 1, I_PACK, CREAM);
        source(PIPS_NOTE, I_BOOK, CREAM);
        for (int i = 0; i < LEVERS; i++)
            source(EGG_LEVER + i, I_HAMMER, p->homes & TOAST_DONE ? TEAL : GOLD);
        line = p->homes & TOAST_DONE ? "Breakfast is ready once a day. Any lever will do." : "Three levers, and a note from Pip that says which comes first.";
        break;
    case TOR_ROOM:
        rect(mx(-.7f), my(4.8f), mx(1.5f) - mx(-.7f), my(1.9f) - my(4.8f), 0x8fb8c8, 255);
        source(HOMELY + 2, I_PACK, CREAM);
        source(TOR_SITE, I_PEOPLE, GOLD);
        source(TOR_WINDOW, I_LEAF, CREAM);
        for (int i = 0; i < SHADES; i++)
            source(PAPER_SHADE + i, I_PAW, p->homes & SHADES_DONE ? TEAL : GOLD);
        line = "Tor is in bed, and very busy. The paper animals are along the east wall.";
        break;
    case CAT_HOTEL:
        source(HOMELY + 3, I_PACK, CREAM);
        source(TIBB, I_PEOPLE, GOLD);
        source(GUEST_BOOK, I_BOOK, CREAM);
        rect(mx(-6.6f), my(3.2f), mx(-5.4f) - mx(-6.6f), my(-2) - my(3.2f), 0xb98b58, 255);
        source(CAT_BASKETS, I_PAW, p->homes & CATS_HOME ? GOLD : MUTED);
        kittenLine(p, note, sizeof note);
        line = note;
        break;
    case LOST_PROPERTY:
        rect(mx(-3.4f), my(.6f), mx(3.4f) - mx(-3.4f), my(-.4f) - my(.6f), 0xb98b58, 255);
        source(HOMELY + 4, I_PACK, CREAM);
        source(MABEL, I_PEOPLE, GOLD);
        source(LOST_SHELF, I_PACK, CREAM);
        rect(mx(-4.95f), my(4.95f), mx(-3.45f) - mx(-4.95f), my(4.2f) - my(4.95f), 0x7f6aa0, 255);
        source(BOTTOM_DRAWER, I_PACK, threadsTied(p) ? TEAL : GOLD);
        for (int i = 0; i < LOST_THINGS; i++)
            if (homesOpen(p, LOST_THING + i))
                source(LOST_THING + i, I_PACK, GOLD);
        line = carrying(p) >= 0                                ? "You have something in your bag that belongs to somebody in the village."
               : (p->homes & ALL_RETURNED) == ALL_RETURNED ? (p->threads ? (threadLine(p, note, sizeof note), note) : "All three have gone home. There's still the bottom drawer.")
                                                              : "Pick something off the table. Who it belongs to is written on it, more or less.";
        break;
    case CLOCK_ROOM:
        source(HOMELY + 5, I_PACK, CREAM);
        source(COBB, I_PEOPLE, GOLD);
        for (int i = 0; i < CLOCKS; i++)
            source(CLOCK_DIAL + i, I_BELL, p->homes & CLOCKS_DONE ? TEAL : GOLD);
        source(SPRING_DRAWERS, I_PACK, CREAM);
        line = p->homes & CLOCKS_DONE ? "It's three o'clock. It's always three o'clock." : "Cobb wants three o'clock on all three. They each have their own idea of an hour.";
        break;
#define BLOCK(x0, z0, x1, z1, c) rect(mx(x0), my(z1), mx(x1) - mx(x0), my(z0) - my(z1), c, 255)
    case NET_LOFT:
        BLOCK(-2.7f, 2.9f, 2.7f, 3.9f, 0x3f8f8c);
        source(CALL_AGAIN + TANGLE, I_PACK, CREAM);
        if (sleeveOpen(p))
            source(THREAD_TIN, I_MEND, p->sleeve & HOME_SLEEVE ? TEAL : GOLD);
        source(NETTLE, I_PEOPLE, GOLD);
        for (int i = 0; i < NET_ROPES; i++)
            source(NET_ROPE + i, I_HAMMER, p->calls & KNOT_DONE ? TEAL : GOLD);
        line = p->calls & KNOT_DONE ? "Three ropes, three coils, and one crab who's staying." : "Three ropes in one big knot. Pull whichever's on top.";
        break;
    case CHOWDER_HOUSE:
        BLOCK(-2.2f, 1.4f, 2.2f, 2.4f, 0xd07a58);
        source(CALL_AGAIN + SECOND_BOWL, I_HEART, CREAM);
        source(BRIM, I_PEOPLE, GOLD);
        line = tradeShare(p, BOWL_TRADE) ? "Your jar is by the ladle. It fills up while you're out." : "Ask Brim what's in the pot. There's a share for sale, too.";
        break;
    case CRAB_HOMES:
        BLOCK(-2, 1.4f, 2, 2.4f, 0x59b6a6);
        BLOCK(-5.8f, -2.5f, -4.8f, 3.3f, 0xb98b58);
        source(CALL_AGAIN + RIGHT_SHELL, I_BOOK, CREAM);
        source(WINKLE, I_PEOPLE, GOLD);
        for (int i = 0; i < CRABS; i++)
            source(CRAB_HOUSE + i, I_PACK, p->calls & CRABS_DONE ? TEAL : GOLD);
        line = p->calls & CRABS_DONE ? "Every crab has the right house. Gerald's lid is on." : "Three fussy crabs, and three houses. Ask Winkle who wants what.";
        break;
    case TIDE_ROOM:
        BLOCK(1.75f, -1.25f, 3.45f, .05f, 0xb98b58);
        source(CALL_AGAIN + DRY_ROOM, I_BOOK, CREAM);
        source(EBB, I_PEOPLE, GOLD);
        for (int i = 0; i < LIFTS; i++)
            source(TIDE_LIFT + i, i == LIFTS - 1 ? I_PAW : I_PACK, i < drySteps(g) ? TEAL : GOLD);
        line = p->calls & TIDE_DONE ? "The tide came in. The cat's quite dry."
               : drySteps(g) == 2   ? "The chair has its cushion. Ask the cat."
               : drySteps(g) == 1   ? "The chair's up. The cushion is on the raft."
                                     : "Everything goes up on the table before four. The cat goes last.";
        break;
    case TOP_BAKERY:
        BLOCK(-2.4f, 1.4f, 2.4f, 2.4f, 0xb98b58);
        source(CALL_AGAIN + UPSIDE_BAKERY, I_HEART, CREAM);
        source(MADDER, I_PEOPLE, GOLD);
        line = tradeShare(p, BAKERY_TRADE) ? "Your jar is stuck under a shelf. It fills up while you're out." : "Ask Madder for a bun. There's a share for sale, too.";
        break;
    case ECHO_ROOM:
        BLOCK(-1.5f, 1, 1.5f, 1.9f, 0x8468a6);
        source(CALL_AGAIN + ECHO_OFFICE, I_BELL, CREAM);
        source(HARK, I_PEOPLE, GOLD);
        for (int i = 0; i < ECHOES; i++) {
            bool home = p->calls & ECHOES_DONE || (g->p.area == ECHO_ROOM && g->call.filed >> i & 1);
            source(ECHO_JAR + i, I_PACK, home ? TEAL : GOLD);
            source(ECHO_HOLE + i, I_BELL, home ? TEAL : GOLD);
        }
        line = p->calls & ECHOES_DONE ? "All the echoes have gone home. Hark kept one." : "Listen to a jar on the west side, then take it to its hole in the north wall.";
        break;
    case ROPE_ROOM: {
        static const int rope[SMALL_BELLS] = {0xe85a42, 0xffc55e, 0x6fc06a, 0x5f93d8};
        source(CALL_AGAIN + TWILLS_ROPES, I_PACK, CREAM);
        source(TWILL, I_PEOPLE, GOLD);
        for (int i = 0; i < SMALL_BELLS; i++)
            source(SMALL_BELL + i, I_BELL, rope[i]);
        line = p->calls & TUNE_DONE ? "Play what you like. They'll bring their own spoons." : "Red, gold, green, gold, blue. That's the tune for supper.";
        break;
    }
    case TOAST_ROOM:
        BLOCK(-2.2f, 1.4f, 2.2f, 2.4f, 0xb5573f);
        BLOCK(4.1f, -.5f, 5.7f, 1.7f, 0xb8bece);
        source(VISIT_AGAIN, I_HEART, p->visits & TOAST_GOLDEN ? TEAL : GOLD);
        source(POP, I_PEOPLE, GOLD);
        line = p->visits & TOAST_GOLDEN ? "Gold all over! The big toaster's ready whenever you are." : "Pull the lever on the big toaster, and pull it again when the toast's GOLD.";
        break;
    case HAT_ROOM:
        source(VISIT_AGAIN + 1, I_PACK, CREAM);
        source(PURL, I_PEOPLE, GOLD);
        for (int i = 0; i < WOOL_STOPS; i++)
            source(WOOL_STOP + i, I_PACK, p->visits & WOOL_WOUND ? TEAL : GOLD);
        line = p->visits & WOOL_WOUND ? "All wound up. Check your feet, though." : "Follow the pink wool. It starts at the armchair, on the west side.";
        break;
    case BUBBLE_ROOM:
        BLOCK(2.7f, 1.9f, 5.3f, 4.1f, 0xe4fafa);
        source(VISIT_AGAIN + 2, I_HEART, p->visits & BUBBLES_DONE ? TEAL : GOLD);
        source(SUDS, I_PEOPLE, GOLD);
        line = p->visits & BUBBLES_DONE ? "Seven bubbles, one soapy duck. Blow the pipe for more." : "Blow the big pipe by the tub, and walk into all seven bubbles.";
        break;
    case QUIET_ROOM:
        BLOCK(-2.2f, 1.4f, 2.2f, 2.4f, 0x746cac);
        source(VISIT_AGAIN + 3, I_HEART, CREAM);
        source(NIBBLE, I_PEOPLE, GOLD);
        line = tradeShare(p, QUIET_TRADE) ? "Your jar has a sock on. It fills up while you're out." : "Ask Nibble for something quiet. There's a share for sale, too.";
        break;
    case NEWT_ROOM:
        BLOCK(4.3f, -2.6f, 5.9f, .6f, 0x6f8f7a);
        source(VISIT_AGAIN + 4, I_PAW, CREAM);
        source(LULL, I_PEOPLE, GOLD);
        source(BLANKETS, I_PACK, p->visits & NEWTS_TUCKED ? TEAL : GOLD);
        for (int i = 0; i < COTS; i++)
            source(COT + i, I_HEART, p->visits & NEWTS_TUCKED || (g->p.area == NEWT_ROOM && g->call.filed >> i & 1) ? TEAL : GOLD);
        line = p->visits & NEWTS_TUCKED ? "Three newts, fast asleep. Old Moss winked at you." : "One blanket for each cot. Stand still when Old Moss opens his eye.";
        break;
    case BOOK_ROOM:
        BLOCK(-3.4f, 3.5f, 3.4f, 4.6f, 0x5a5ea0);
        source(VISIT_AGAIN + 5, I_BOOK, CREAM);
        source(MUMBLE, I_PEOPLE, GOLD);
        for (int i = 0; i < MOON_BOOKS - 1; i++)
            source(MOON_SWAP + i, I_BOOK, p->visits & BOOKS_SORTED ? TEAL : GOLD);
        line = p->visits & BOOKS_SORTED ? "It's one story now, about a moon who goes for a walk." : "Thin moon on the left, full moon on the right. Swap two at a time.";
        break;
    case PAINT_ROOM:
        source(VISIT_AGAIN + 6, I_BOOK, CREAM);
        source(DAB, I_PEOPLE, GOLD);
        source(PAINT_SPOT, I_HEART, p->visits & PORTRAIT_DONE ? TEAL : GOLD);
        line = p->visits & PORTRAIT_DONE ? "You're on the wall! Stand on the cross for another." : "Stand on the cross and don't move, until Dab's finished.";
        break;
    case TOY_ROOM:
        source(VISIT_AGAIN + 7, I_PACK, CREAM);
        source(RATCHET, I_PEOPLE, GOLD);
        for (int i = 0; i < TOYS; i++)
            source(WIND_UP + i, I_HAMMER, p->visits & TOYS_MET ? TEAL : GOLD);
        line = p->visits & TOYS_MET ? "Snail, duck and mouse, all at the bell. They're still talking." : "All three want to meet at the bell. The snail's the slowest.";
        break;
    case MILL_ROOM:
        BLOCK(2.55f, 2.25f, 4.85f, 4.55f, 0xa9a4ae);
        BLOCK(2.8f, -1.15f, 5, -.25f, 0xe8b04c);
        source(PARLOR_AGAIN, I_HAMMER, CREAM);
        source(BARLEY_KEEPER, I_PEOPLE, GOLD);
        for (int i = 0; i < SACKS; i++)
            source(SACK + i, I_PACK, p->parlors & MOUSE_WOKEN ? TEAL : GOLD);
        line = p->parlors & MOUSE_WOKEN ? "She's awake, and in charge of quality." : "Put two sacks on the scale. The heavy one has a mouse in it.";
        break;
    case DRUM_ROOM:
        BLOCK(-5.2f, 3.85f, 5.2f, 5, 0x5f8c9c);
        source(PARLOR_AGAIN + 1, I_HAMMER, CREAM);
        source(TUMBLE, I_PEOPLE, GOLD);
        for (int i = 0; i < DRUMS; i++)
            source(SOCK_DRUM + i, I_PACK, p->parlors & SOCKS_PAIRED ? TEAL : GOLD);
        line = p->parlors & SOCKS_PAIRED ? "Three pairs! Spin the wheel to muddle them again." : "Look in two drums at a time, and find three pairs.";
        break;
    case CRUMB_ROOM:
        BLOCK(-3.7f, 1.75f, 3.7f, 2.65f, 0xb5573f);
        BLOCK(-5.9f, -.7f, -4.5f, 1.5f, 0xb8604a);
        source(PARLOR_AGAIN + 2, I_HEART, CREAM);
        source(CRUMB_BAKER, I_PEOPLE, GOLD);
        for (int i = 0; i < CAKES; i++)
            source(MOONCAKE + i, I_MOON, p->parlors & BITER_FOUND ? TEAL : GOLD);
        line = p->parlors & BITER_FOUND ? "It was the moth. She gets her own now." : "Five cakes, five bites. One of them isn't Wick's.";
        break;
    case LUTE_ROOM:
        BLOCK(3.9f, 1.3f, 5.3f, 3.9f, 0xc48a54);
        source(PARLOR_AGAIN + 3, I_BELL, CREAM);
        source(FRET, I_PEOPLE, GOLD);
        line = g->call.jar ? "Walk about. The lutes hum higher when you're warmer." : "The big lute will hide the peg again, if you ask.";
        break;
    case COAT_ROOM:
        BLOCK(4.6f, -2.5f, 5.6f, 1.3f, 0xd99cf0);
        source(PARLOR_AGAIN + 4, I_BELL, CREAM);
        source(GALOSH, I_PEOPLE, GOLD);
        source(DYE_VAT, I_HEART, 0xe04a3c);
        source(DYE_VAT + 1, I_HEART, 0xffcf38);
        source(DYE_VAT + 2, I_HEART, 0x5f9ae8);
        line = p->parlors & COATS_DYED ? "Two dips make a color. Make three more, if you like." : "Two dips make a color. Green, then orange, then purple.";
        break;
    case BINDING_ROOM:
        BLOCK(-.8f, .1f, .8f, 1.1f, 0x5f3a34);
        BLOCK(-1.6f, 4.1f, 1.6f, 4.9f, 0x8d5a3c);
        source(PARLOR_AGAIN + 5, I_HAMMER, CREAM);
        source(VELLUM, I_PEOPLE, GOLD);
        for (int i = 0; i < BOOK_PARTS; i++)
            source(STORY_PART + i, I_BOOK, p->parlors & STORY_BOUND ? TEAL : GOLD);
        line = p->parlors & STORY_BOUND ? "Your book's on the press. You can always make another." : "WHO, WHERE and THE END. Then take them to the press.";
        break;
    case BUCKET_ROOM:
        BLOCK(-2.6f, 1.9f, 2.6f, 2.9f, 0xc48a54);
        source(PARLOR_AGAIN + 6, I_BELL, CREAM);
        source(BOSUN_PLUM, I_PEOPLE, GOLD);
        for (int i = 0; i < PAILS; i++)
            source(BUCKET + i, I_PACK, p->parlors & CRAB_FOUND ? TEAL : GOLD);
        line = p->parlors & CRAB_FOUND ? "Nip's ready for another go. Ask Bosun Plum." : "Ask Bosun Plum, and then don't take your eyes off that crab.";
        break;
    case KNOCK_ROOM:
        BLOCK(-.95f, 2.2f, .95f, 2.6f, 0xc4574a);
        source(PARLOR_AGAIN + 7, I_PEOPLE, p->parlors & JOKES_TOLD ? TEAL : GOLD);
        source(TITTER, I_PEOPLE, GOLD);
        source(JOKE_CHAIR, I_HEART, CREAM);
        line = p->parlors & JOKES_TOLD ? "You've heard all eight. The door doesn't mind." : "Knock on the door. Keep knocking. There are eight.";
        break;
    case TIN_ROOM:
        BLOCK(-1.15f, 1.75f, 1.15f, 2.95f, 0xb5764a);
        source(LAKE_AGAIN, I_HAMMER, p->lake & BASKET_MADE ? TEAL : GOLD);
        for (int i = 0; i < RODS; i++)
            source(WILLOW_ROD + i, I_LEAF, CREAM);
        line = "Look at the bands on the hoop. Fetch the willow in that order, from left to right.";
        break;
    case BOAT_ROOM:
        BLOCK(-3, .6f, -1.4f, 4.2f, 0xd9b483);
        source(LAKE_AGAIN + 1, I_HOME, p->lake & MY_BOAT ? TEAL : GOLD);
        source(HULL_PAINTS, I_SUN, CREAM);
        source(NAME_BOARD, I_BOOK, CREAM);
        line = p->lake & MY_BOAT ? "Eight colors, and eight names. You can change your mind as often as you like." : "Something's on the slope. Go and have a look at it.";
        break;
    case GLASS_ROOM:
        BLOCK(-1.8f, 0, 1.8f, 2.4f, 0x3f8296);
        source(LAKE_AGAIN + 2, I_FISH, CREAM);
        source(SEVEN_HOOKS, I_PEOPLE, wishesGranted(p) == WISHES ? TEAL : CREAM);
        source(NELLS_WINDOW, I_HEART, granted(p, JORY_WISH) ? TEAL : GOLD);
        line = granted(p, JORY_WISH) ? "The best seat in Osier, with the whole river in it." : "The window's for the very last wish. Do the other six first.";
        break;
    case COCOA_ROOM:
        BLOCK(-2.2f, 1.4f, 2.2f, 2.4f, 0x8a5444);
        source(VISIT_AGAIN + 8, I_HEART, CREAM);
        source(FUDGE, I_PEOPLE, GOLD);
        line = tradeShare(p, COCOA_TRADE) ? "Your mug's on the counter. It fills up while you're out." : "Ask Fudge for a cup. There's a share for sale, too.";
        break;
#undef BLOCK
    case STARLESS:
        rect(mx(-ISLE_WIDE), my(ISLE_DEEP), mx(ISLE_WIDE) - mx(-ISLE_WIDE), my(-ISLE_DEEP) - my(ISLE_DEEP), 0x241f45, 255);
        for (int i = 0; i < ISLETS; i++) {
            Point m = {mx(islets[i].x), my(islets[i].z)};
            float r = mx(islets[i].x + islets[i].r) - m.x;
            for (int k = 0; k < 14; k++) {
                float a = k * PI / 7, b = a + PI / 7;
                inkFace(m, (Point){m.x + r * sinf(a), m.z + r * cosf(a)}, (Point){m.x + r * sinf(b), m.z + r * cosf(b)}, 0x5fa9ab, 255);
            }
        }
        source(NOUGHT, I_HOME, GOLD);
        source(ISLE_FLIGHT, I_LAMP, GOLD);
        source(ISLE_KETTLE, I_TEA, GOLD);
        if (siteStands(g, DARK_GAP))
            source(DARK_GAP, I_HOME, p->skyful & HID_WELL ? CREAM : GOLD);
        if (p->skyful & HID_WELL)
            source(p->skyful & COUNTED_TEN ? JOIN_STOOL : COUNT_STOOL, I_SPARK, GOLD);
        line = p->skyful & COUNTED_TEN ? "Everybody's out. The dark bit is behind Nought's house, and the stool's for joining up stars."
               : p->isles & LOOKED_UP ? "Four of them are up. Nought always knows when the others fancy another game."
                                    : "Jump from stone to stone. If you miss, a cloud puts you back.";
        break;
    case CROOKED_FIELD:
    case DRIPPING_POOL:
    case DRAUGHTY_CORRIE:
    case HUMMING_HOLLOW: {
        static const char *const keep[HOLLOWS] = {"Brown rounds are hay. It can't turn, so let it run into one.", "The three gray rounds are drains. Lead it over one.",
                                                  "Three doors. Shut one when the draught is close by.", "Four pegs, in a ring round the harp. Turn the one that shines."};
        int k = hollowOf(p->area);
        for (int s = -1; s <= 1; s += 2)
            rect(s < 0 ? mx(-HOLLOW_WIDE) : mx(4.4f), my(HOLLOW_LINE + .6f), mx(HOLLOW_WIDE) - mx(4.4f), my(HOLLOW_LINE - .6f) - my(HOLLOW_LINE + .6f), 0x5f7d64, 255);
        rect(mx(-4), my(HOLLOW_LINE - .9f) - 1, mx(4) - mx(-4), 3, GOLD, 255);
        for (int i = 0; i < (k == TANGLE_HARP ? (int)PEGS_ROUND : (int)LAIR_PROPS); i++) {
            Point m = k == TANGLE_HARP ? harpPegs[i] : hollowProps[k][i];
            int r = k == TANGLE_HARP ? 4 : 8;
            rect(mx(m.x) - r, my(m.z) - (k == THE_DRAUGHT ? 2 : r), 2 * r, k == THE_DRAUGHT ? 5 : 2 * r, k == OLD_HARROW ? 0xc0913c : k == THE_SPOUT ? 0x8b98a6 : CREAM, 255);
        }
        source(HOLLOW_LAMP + k, I_LAMP, GOLD);
        source(HOLLOW_FIND + k, I_PACK, p->thanks & (unsigned)TUCKED_AWAY << k ? TEAL : GOLD);
        if (settledIt(p, k))
            source(HOLLOW_REST + k, I_HOME, TEAL);
        line = settledIt(p, k) ? "All quiet. Dot will want it for her book, if she hasn't got it already." : keep[k];
        break;
    }
    case SNOW_FAIR: {
        rect(mx(-10.3f), my(7.5f), mx(-8.5f) - mx(-10.3f), my(.5f) - my(7.5f), 0xe8d8c0, 255);
        rect(mx(7.5f), my(-2.2f), mx(12.5f) - mx(7.5f), my(-9) - my(-2.2f), 0x8fb8e0, 255);
        rect(mx(-12.5f), my(-2.2f), mx(-7.5f) - mx(-12.5f), my(-9) - my(-2.2f), 0xe08a84, 255);
        rect(mx(8.6f), my(16.9f), mx(14.4f) - mx(8.6f), my(11.1f) - my(16.9f), 0xc98a6a, 255);
        rect(mx(-1.4f), my(11.8f), mx(1.4f) - mx(-1.4f), my(9) - my(11.8f), 0x5f9a78, 255);
        source(HOOP_STALL, I_SUN, hasLantern(p, STAR_LANTERN) ? TEAL : GOLD);
        source(BELL_POLE, I_SPARK, hasLantern(p, MOON_LANTERN) ? TEAL : GOLD);
        for (int k=MITTEN_TUFT; k<=FOX_DEN; ++k)
            if (braidSite(p,k))
                source(k, I_PAW, GOLD);
        source(SNOW_ALLEY, I_FAR, hasLantern(p, SNOW_LANTERN) ? TEAL : GOLD);
        source(SHED_DOOR, I_HAMMER, madeCount(p) == HAND_MADE && hasLantern(p, FISH_LANTERN) && hasLantern(p, OWL_LANTERN) && hasLantern(p, DRAGON_LANTERN) ? TEAL : GOLD);
        source(GREAT_TREE, I_LAMP, lanternsUp(p) == TREE_LANTERNS ? TEAL : GOLD);
        source(FEAST_TABLE, I_STOVE, dishesOut(p) == FEAST_DISHES ? TEAL : GOLD);
        source(NUTMEG, I_PEOPLE, CREAM);
        source(FAIR_FIRE, I_STOVE, CREAM);
        line = p->made & FEASTED ? "Ring for supper whenever you like. The games are always free."
               : lanternsUp(p) < TREE_LANTERNS ? "Three lanterns to win, at the games. Three to make, in the shed. Hang all six on the great tree."
               : dishesOut(p) < FEAST_DISHES ? "The tree's ready! Now put five things to eat on the long table."
                                             : "Everything's ready. Ring for supper!";
        break;
    }
    case HALFWAY: {
        Point m = {mx(0), my(0)}, f = {mx(0), my(FOLD_Z)};
        float r = mx(HALF_ROUND) - m.x, q = mx(FOLD_ROUND) - m.x;
        for (int k = 0; k < 24; k++) {
            float a = k * PI / 12, b = a + PI / 12;
            inkFace(m, (Point){m.x + r * sinf(a), m.z + r * cosf(a)}, (Point){m.x + r * sinf(b), m.z + r * cosf(b)}, 0x5fa9ab, 255);
        }
        for (int k = 0; k < 20; k++) {
            float a = k * PI / 10, b = a + PI / 10;
            inkFace(f, (Point){f.x + q * sinf(a), f.z + q * cosf(a)}, (Point){f.x + q * sinf(b), f.z + q * cosf(b)}, 0x7cc4b4, 255);
        }
        source(HALF_POT, I_TEA, GOLD);
        source(MIZZLE, I_PEOPLE, CREAM);
        source(RUMBLE, I_PAW, CREAM);
        source(FOLD_GAP, I_HOME, p->teapot & SHEEP_HOME ? TEAL : GOLD);
        source(HALF_SIGN, I_COMPASS, GOLD);
        source(HALF_WELL, I_BLOOM, CREAM);
        line = p->teapot & FOUND_FIFTH  ? "Mizzle's sheep like being chased. Say hello a few times, and somebody'll leave the gap open."
               : p->teapot & SHEEP_HOME ? "Seven in the fold, and there are only six. Go in and count their legs."
                                        : "Walk up behind the cloud sheep. They'll trot off toward the gap in the round fence.";
        break;
    }
    case DRIP_END: {
        Point m = {mx(0), my(0)};
        float r = mx(DRIP_ROUND) - m.x;
        for (int k = 0; k < 24; k++) {
            float a = k * PI / 12, b = a + PI / 12;
            inkFace(m, (Point){m.x + r * sinf(a), m.z + r * cosf(a)}, (Point){m.x + r * sinf(b), m.z + r * cosf(b)}, 0x6fb3c4, 255);
        }
        source(SEA_POT, I_TEA, GOLD);
        source(DABBLE, I_PEOPLE, p->wave & GOT_BROLLY ? CREAM : GOLD);
        source(TIDDLE, I_PEOPLE, p->wave & HEARD_DRIPS ? CREAM : GOLD);
        source(MRS_SPOUT, I_STOVE, CREAM);
        source(BILGE, I_PEOPLE, CREAM);
        for (int i = 0; i < GUTTERS; i++)
            source(GUTTER + i, I_BLOOM, p->wave & RAIN_TUNE ? TEAL : GOLD);
        if (p->wave & RAIN_TUNE)
            source(WATERSPOUT, I_FAR, GOLD);
        line = p->wave & RAIN_TUNE     ? "The waterspout is in the middle of town. It goes up to High Tide, and down again."
               : p->wave & HEARD_DRIPS ? "Turn the three gutters till they play middle, high, low. Tiddle will say how many are right."
                                       : "Dabble has umbrellas, on the west side. Tiddle's by the three barrels, getting wet.";
        break;
    }
    case UM: {
        static const Color back[UM_KINDS] = {0x5f9f6c, 0x4f93b8, 0xc9874a, 0xd982a4};
        Point m = {mx(0), my(0)};
        float r = mx(UM_ROUND) - m.x;
        for (int k = 0; k < 24; k++) { // Each quarter goes in when it's remembered
            float a = k * PI / 12, b = a + PI / 12;
            int kind = k < 6 ? BOAT_PAIR : k < 12 ? TRAIN_PAIR : k < 18 ? CAKE_PAIR : KITE_PAIR;
            inkFace(m, (Point){m.x + r * sinf(a), m.z - r * cosf(a)}, (Point){m.x + r * sinf(b), m.z - r * cosf(b)}, p->um >> (3 + kind) & 1 ? back[kind] : 0x77747c, 255);
        }
        source(UM_POT, I_TEA, GOLD);
        source(WHATSERNAME, I_PEOPLE, p->um & MET_WHATSERNAME ? CREAM : GOLD);
        source(DOOHICKEY, I_PEOPLE, CREAM);
        source(SOANDSO, I_PEOPLE, CREAM);
        for (int i = 0; i < UM_CARDS; i++)
            source(UM_CARD + i, I_BOOK, p->um >> (3 + umCards[i]) & 1 ? TEAL : g->um.seen >> i & 1 ? CREAM : GOLD);
        source(CUPBOARD_DOOR, I_HOME, umBack(p) ? GOLD : MUTED);
        line = umBack(p)                   ? "It's all come back. The cupboard is at the north end, and it's come unstuck."
               : p->um & MET_WHATSERNAME ? "Eight cards, face down. Two the same, and a quarter of the island remembers itself."
                                           : "Somebody gray is standing up the path from the teapot. She's got a list.";
        break;
    }
    case ASHBANK:
        source(ASH_OUT, I_HOME, CREAM);
        source(WINNOW, I_PEOPLE, p->ashbank & MET_WINNOW ? CREAM : GOLD);
        source(LINT, I_PEOPLE, p->ashbank & MET_LINT ? CREAM : GOLD);
        source(BREAD_OVEN, I_TEA, p->ashbank & BREAD_RISEN ? TEAL : GOLD);
        source(COPPER_JIG, I_HAMMER, p->ashbank & BREAD_RISEN ? GOLD : MUTED);
        source(SOOT_PIPE, I_LEAF, p->ashbank & SOOT_RING ? CREAM : GOLD);
        source(TOWER_PLATE, I_SUN, p->ashbank & READ_CROWN ? CREAM : GOLD);
        source(ASH_WATCH, I_BELL, CREAM);
        if (p->palace & FAMILY_FIRE)
            source(BREAD_STOOL, I_TEA, TEAL);
        source(ASH_ROAD, I_BLOOM, GOLD);
        source(KILN_GATE, I_BOOK, debtOpen(p) ? GOLD : MUTED);
        line = debtOpen(p) ? "Cup   Bakery\nBook   Kiln Yard\nFlower   Ridge post" :
                            "Cup   Bakery\nBell   Evening bench\nFlower   Ridge post";
        break;
    case KILN_YARD:
        source(IRON_STAIR,furnaceOpen(p)?I_HAMMER:I_LOCK,CREAM);
        source(WASH_LINE,I_TEA,tenderHours(p)?GOLD:CREAM);
        source(YARD_LANE,I_HOME,CREAM);
        source(SIVREN,I_PEOPLE,GOLD);
        source(MINCE,I_PAW,GOLD);
        source(SEALED_KILN,I_STOVE,p->debt & (CASE_NOTE << SEAL_LEAF) ? TEAL : GOLD);
        source(ACCOUNT_BOOK,I_BOOK,p->debt & (CASE_NOTE << LEVY_LEAF) ? TEAL : GOLD);
        source(DEBT_BENCH,I_PIN,p->debt & BILL_STRUCK ? TEAL : GOLD);
        source(ABBEY_STAIR,I_SUN,CREAM);
        line = "Book   Bill\nPin   Hearing\nSun   Glass Abbey";
        break;
    case WINTER_COURT:
        source(FLUE_OUT,I_HOME,GOLD);
        source(CRADLE_OUT,I_UPDRAFT,GOLD);
        source(GLASS_RING,I_PIN,CREAM);
        for (int i=0; i<3; i++)
            source(LOFT_PIPE+i,I_STOVE,palaceFire(p,i)==2?TEAL:GOLD);
        source(PLUMB_CHAIN,I_MOON,CREAM);
        source(COURT_RISE,(p->palace&FLUE_STATE)==FIRES_EVEN?I_SUN:I_LOCK,GOLD);
        source(PALACE_LIFT,p->palace&SEEN_TABLE?I_CROWN:I_LOCK,CREAM);
        line = "Stove   Flues\nMoon   Vault\nHouse   Works";
        break;
    case PLUMB_CELLAR:
        source(BACK_CHAIN,I_UPDRAFT,GOLD);
        source(HANG_WEIGHT,I_PIN,p->palace&PLUMMET?TEAL:GOLD);
        line = "Pin   Plummet\nLift   Chain";
        break;
    case LOWER_GEAR:
    case UPPER_GEAR: {
        bool high = p->area == UPPER_GEAR;
        int first = high ? UPPER_OUT : LOWER_OUT;
        source(first,I_HOME,CREAM);
        source(first+1,I_PEOPLE,TEAL);
        source(first+2,I_SHIELD,RUST);
        source(first+3,palaceMethod(p->palace,high)?I_SUN:I_LOCK,GOLD);
        line = "People   Crews\nShield   Red rail\nSun   Stair up";
        break;
    }
    case WINTER_TABLE:
        source(RING_DESCENT,I_HOME,CREAM);
        source(SPEAKING_TABLE,I_CROWN,GOLD);
        source(PALACE_DOWN,I_UPDRAFT,TEAL);
        line = "Crown   Table\nLift   Court";
        break;
    case HIGH_WALK:
        source(WALK_RETURN,I_HOME,CREAM);
        source(LOFT_LIGHT,I_STOVE,GOLD);
        source(STEAM_RULE,I_PIN,TEAL);
        if (veskaAnswer(p->audience)!=SEALED_REPLY || (p->audience&OATH_MADE))
            source(VESKA,I_CROWN,GOLD);
        line = "Stove   Rope loft\nPin   Shutoff\nDoor   Relay room";
        break;
    case RELAY_ROOM:
        source(RELAY_BACK,I_HOME,CREAM);
        source(RED_WRIT,I_BOOK,GOLD);
        source(STORED_BRICK,I_STOVE,GOLD);
        source(WATCH_TEST,I_BEZEL,TEAL);
        source(TWO_KEYS,I_PIN,CREAM);
        source(WALK_LIFT,I_CROWN,GOLD);
        if (palaceOpen(p))
            source(BRASS_CRADLE,I_UPDRAFT,TEAL);
        line = "Book   Letter\nStove   Bricks\nCrown   High walk";
        break;
    case FIRST_FURNACE:
        source(WORKS_STAIR,I_HOME,CREAM);
        source(MALKA,I_PEOPLE,GOLD);
        source(THREE_HOUSES,I_STOVE,p->furnace&TWO_WARM?TEAL:GOLD);
        source(LOAD_TABLE,I_BEZEL,TEAL);
        source(HAMMER_RAIL,I_SHIELD,p->furnace&LOAD_CLEAR?TEAL:RUST);
        source(FIRE_JIG,I_HAMMER,p->furnace&TWIN_JAWS?TEAL:GOLD);
        source(STORE_LADDER,I_UPDRAFT,CREAM);
        source(BED_ARCH,I_LEAF,CREAM);
        source(TENDER_WHEEL,I_SUN,GOLD);
        source(SHIFT_ROTA,I_BOOK,CREAM);
        if (audienceOpen(p))
            source(RELAY_STEPS,I_CROWN,GOLD);
        if (palaceOpen(p))
            source(WEST_FLUE,I_UPDRAFT,TEAL);
        line = "Stove   Model\nShield   Triphammer\nSun   East wheel";
        break;
    case SUNK_STORE:
        source(LADDER_TOP,I_HOME,CREAM);
        source(RUSK_PORTER,I_PEOPLE,GOLD);
        source(FLOAT_CRANE,I_HAMMER,driftAt(p->furnace)?GOLD:TEAL);
        source(OLD_RULE,I_BOOK,CREAM);
        line = "Book   Salvage\nHammer   Crane";
        break;
    case CROCUS_RUN:
        source(BED_STAIR,I_HOME,CREAM);
        source(DEEP_SEAM,I_STOVE,GOLD);
        source(WEST_PETAL,I_LEAF,CREAM);
        source(EAST_PETAL,I_LEAF,GOLD);
        source(COOL_ROOT,I_SUN,petalFlow(p->furnace)==3?TEAL:GOLD);
        line = "Stove   Hot seam\nLeaf   Turn a stone\nSun   Cold root";
        break;
    case GLASS_ABBEY:
        source(ABBEY_STREET,I_HOME,CREAM);
        source(FROSTED_MAP,I_PIN,GOLD);
        source(BATH_TAP,I_STOVE,GOLD);
        source(ROSE_LOCK,I_BLOOM,GOLD);
        source(WINDOW_STAIR,I_SUN,CREAM);
        source(ROSE_DOWN,I_BELL,p->debt & ROSE_UNLATCHED ? TEAL : MUTED);
        line = "Stove   Warm bath\nSun   Prism walk\nBell   Short stair";
        break;
    case CHOIR_LOFT:
        source(LOFT_RETURN,I_HOME,CREAM);
        source(LEAD_PRISM,I_SUN,pipeSetting(p->debt,PRISM_STEP)==1 ? TEAL : GOLD);
        source(WET_STAIR,I_BELL,CREAM);
        line = "House   Window\nSun   Prism\nBell   Well";
        break;
    case SOUNDING_WELL:
        source(CISTERN_STAIR,I_HOME,CREAM);
        source(FORK_SLUICE,I_MEND,pipeSetting(p->debt,GUTTER_STEP)==2 ? TEAL : GOLD);
        source(WELL_BEAM,I_LAMP,pipeSetting(p->debt,PRISM_STEP)==1 ? TEAL : GOLD);
        source(WEIGHING_BELL,I_BELL,p->debt & WEIGHED_DROP ? TEAL : GOLD);
        source(ROSE_UP,I_BLOOM,p->debt & ROSE_UNLATCHED ? TEAL : MUTED);
        line = "Mend   Water\nLamp   Glow\nFlower   Short stair";
        break;
    case GREY_MILE:
        source(MILE_OUT, I_HOME, CREAM);
        source(PELLEN, I_PEOPLE, GOLD);
        source(LOW_SCREEN, I_MEND, p->bellows & SOUTH_SCREEN ? TEAL : GOLD);
        source(HIGH_SCREEN, I_MEND, p->bellows & NORTH_SCREEN ? TEAL : GOLD);
        source(BRAZIER, I_STOVE, GOLD);
        source(GHOST_KETTLE, I_TEA, CREAM);
        source(MARTEN_GATE, I_HAMMER, 0xff8169);
        source(MILE_HATCH, I_PIN, p->bellows & PASS_FREE ? GOLD : MUTED);
        line = "Left   Screens and fire\nRight   Gate and kettle\nPin   Under the wood";
        break;
    case BELLOWS_HALL:
        source(WOOD_BACK,I_HOME,CREAM);
        source(NERIS,I_PEOPLE,GOLD);
        source(VALVE_WEST,I_BELL,p->bellows & HEART_DOWN ? TEAL : GOLD);
        source(VALVE_EAST,I_BELL,p->bellows & HEART_UP ? TEAL : GOLD);
        source(WOOD_STAIR,I_PIN,CREAM);
        source(LETTER_LIFT,I_LEAF,p->bellows & SHORT_LIFT ? TEAL : MUTED);
        line = "Bell   Lifts\nPin   Stairs up\nLeaf   Little lift";
        break;
    case BIRCH_LOFT:
        source(WOOD_DOWN,I_HOME,CREAM);
        source(BREATH_GLASS,I_BOOK,GOLD);
        source(MASS_WEST,I_HAMMER,feedHeld(p->bellows,0)?TEAL:GOLD);
        source(MASS_EAST,I_HAMMER,feedHeld(p->bellows,1)?TEAL:GOLD);
        source(HATCH_WEST,I_BELL,p->bellows & HEART_DOWN ? TEAL : GOLD);
        source(HATCH_EAST,I_BELL,p->bellows & HEART_UP ? TEAL : GOLD);
        source(REED_DROP,I_PIN,(p->bellows & BOTH_HEARTS)==BOTH_HEARTS ? GOLD:MUTED);
        line = "Bell   Lifts\nHammer   Weights\nPin   Spiral down";
        break;
    case REED_VAULT:
        source(REED_UP,I_HOME,CREAM);
        source(COUNTER_LETTER,I_BOOK,GOLD);
        source(CHUTE_HOME,I_LEAF,TEAL);
        line = "House   Spiral up\nBook   Record\nLeaf   Little lift";
        break;
    case CINDER_CUT:
        source(HIGH_MILE, I_PIN, greyOpen(p) ? GOLD : MUTED);
        source(CUT_OUT, I_HOME, CREAM);
        source(SENNET, I_PEOPLE, GOLD);
        for (int j = WEST_TAP; j <= STOVE_TAP; j++)
            source(j, I_TEA, p->ashbank & MAIL_THROUGH ? TEAL : GOLD);
        source(DOG_GATE, I_HAMMER, 0xff8169);
        line = "Left   Covered pipes\nRight   Face the hound\nPin   Birch arch";
        break;
    case PEAR_YARD: {
        static const int cook[] = {I_BELL, I_SUN, I_FISH, I_LEAF};
        source(PEAR_OUT, I_HOME, CREAM);
        source(SUPPER_HEAD, I_TEA, p->pearYard & STEW_ASHORE ? TEAL : GOLD);
        for (int i = 0; i < 4; ++i)
            source(SUPPER_PINDA + i, cook[i], p->pearYard & (GUEST_PINDA << i) ? CREAM : GOLD);
        source(LATE_BENCH, I_BLOOM, p->pearYard & STEW_ASHORE ? GOLD : MUTED);
        line = "Tea cup   Pip's boat\nFlower   Last place\nGold   Still to ask";
        break;
    }
    case FARSTEP:
        source(STEP_LAND, I_HOME, CREAM);
        source(HESTER, I_PEOPLE, p->farstep & HESTER_MET ? CREAM : GOLD);
        source(LAST_TREE, I_BLOOM, p->farstep & HEARD_SMALL ? TEAL : GOLD);
        for (int i = 0; i < 3; ++i)
            source(HEEL_ROCK + i, I_BOOK, p->farstep & (HEEL_SKETCH << i) ? TEAL : GOLD);
        source(FOREST_FORK, I_BELL, (p->farstep & FORK_READY) == FORK_READY ? GOLD : MUTED);
        source(MERCY_STONE, I_PIN, p->farstep & TREE_ACROSS ? GOLD : MUTED);
        if (p->farstep & FOUND_NUT)
            source(PINE_CONE, I_BLOOM, TEAL);
        line = p->farstep & TREE_ACROSS ? "The last stone is just south of the forked bough."
                                        : "Take the long way round. Heel, fork and nest.";
        break;
    case TRESTLE:
        source(PILE_PIER, I_HOME, CREAM);
        source(NETTY, I_PEOPLE, CREAM);
        source(VENN, I_MEND, CREAM);
        source(EBB_SLIP, I_HOME, loadedSlip(p)==EBB_SLIP ? GOLD : MUTED);
        source(FLOOD_SLIP, I_HOME, loadedSlip(p)==FLOOD_SLIP ? GOLD : MUTED);
        source(TIDE_BELL, I_BELL, GOLD);
        source(BUNTING, I_MEND, p->quay & RED_THREAD ? MUTED : TEAL);
        source(PAINT_TIN, I_BOOK, TEAL);
        source(SHIP_NAMES, I_PIN, GOLD);
        line = p->quay&FLOOD_UP ? "High water. Fish market on the right. Bell to change." :
                                  "Low water. West steps on the left. Bell to change.";
        break;
    case SUNDRIFT:
        source(SAND_PIER, I_HOME, CREAM);
        source(TAVI, I_PEOPLE, CREAM);
        source(DIAL_FIVE, I_SUN, p->sundrift & WEST_SHADE ? TEAL : GOLD);
        source(DIAL_THREE, I_MOON, p->sundrift & EAST_SHADE ? TEAL : GOLD);
        source(SHADE_WELL, I_FAR, (p->sundrift & TWIN_SHADE) == TWIN_SHADE ? TEAL : MUTED);
        source(MARKET_BED, I_BLOOM, p->sundrift & SUN_GARDEN ? GOLD : MUTED);
        source(AWNING_STAIR, I_RUSH, p->sundrift & LATCH_ONE ? TEAL : MUTED);
        line = "Five to the west. Three to the east. The well to the north.";
        break;
    case UNDERGLASS:
        source(WELL_LADDER, I_HOME, CREAM);
        source(WATER_HANDLES, I_TEA, GOLD);
        source(TOOTH_BENCH, I_MEND, p->sundrift & LATCH_TWO ? TEAL : MUTED);
        source(LAMP_STAIR, I_RUSH, p->sundrift & LATCH_ONE ? TEAL : MUTED);
        source(LONG_MINUTE, I_SUN, p->sundrift & LATCH_FOUR ? GOLD : MUTED);
        source(LAMP_BED, I_BLOOM, p->sundrift & LAMP_GARDEN ? GOLD : MUTED);
        line = "One cup for the stair. Two for the bench. Four for the wheel.";
        break;
    case TALLRAIN:
        source(RAIN_JETTY, I_HOME, CREAM);
        source(PINDA, I_PEOPLE, GOLD);
        source(POD_STALL, I_MEND, CREAM);
        for (int i = 0; i < RAIN_STATIONS; ++i)
            source(TALL_MOTH + i, I_BOOK, p->tallrain & (MOTH_BANK << i) ? TEAL : GOLD);
        source(BELL_GROVE, I_BELL, p->tallrain & NEW_CHANNEL ? TEAL : GOLD);
        source(WATER_STAIR, I_MEND, TEAL);
        source(RESIN_TREE, I_MEND, GOLD);
        source(FERRY_POST, I_COMPASS, CREAM);
        source(RAIN_LEDGE, I_LAMP, TEAL);
        line = "Three dry bridges over each channel. The ship waits at the south end.";
        break;
    case SHIP_DECK:
        source(SHIP_STERN, I_HOME, CREAM);
        source(SHIP_WHEEL, I_COMPASS, GOLD);
        source(BINNACLE, I_COMPASS, TEAL);
        source(SHIP_LOG, I_BOOK, TEAL);
        source(SHIP_PLUM, I_PEOPLE, CREAM);
        source(SHIP_STAIR, I_STOVE, GOLD);
        source(HALYARDS, I_MEND, p->passage & RIGGED ? TEAL : GOLD);
        source(FIRST_NIP, I_PEOPLE, CREAM);
        source(LEADING_LIGHTS, I_LAMP, GOLD);
        if (rainOpen(p))
            source(RAIN_PASSAGE, I_BOOK, GOLD);
        if (sandOpen(p))
            source(SAND_CHART, I_SUN, GOLD);
        if (quayOpen(p))
            source(TOWN_FLAG, I_PIN, TEAL);
        if (farstepOpen(p))
            source(STEP_HORN, I_BELL, GOLD);
        line = farstepOpen(p) ? "Stern left for Trestle. Horn on the right for Farstep."
               : quayOpen(p) ? "Trestle at the stern. Sundrift and Tallrain at the bow."
               : sandOpen(p) ? "Left for Sundrift. Right for Tallrain. Both at the bow."
               : rainOpen(p) ? "Chart to Tallrain on the right at the bow."
                           : "Steer at the stern. Galley stair opposite Plum.";
        break;
    case GALLEY:
        if (sleeveOpen(p))
            source(THREAD_BELL, I_BELL, p->sleeve & SHIP_SLEEVE ? TEAL : GOLD);
        source(GALLEY_STAIR, I_HOME, CREAM);
        source(LIFT_RAIL, I_MEND, GOLD);
        source(GALLEY_BRIM, I_PEOPLE, CREAM);
        source(STUCK_SPOONS, I_TEA, TEAL);
        source(MESS_POT, I_STOVE, GOLD);
        source(BUILDERS, I_BOOK, GOLD);
        line = p->sleeve & TIDE_SLEEVE ? "The bell rope is left of the stove." :
                                        "Stove forward. Dinner lift under the compass.";
        break;
    case NURSERY:
        source(NURSERY_OUT, I_HOME, CREAM);
        source(CRESS, I_PEOPLE, GOLD);
        source(PRACTICE_BED, I_LEAF, p->school & BED_LESSON ? TEAL : GOLD);
        source(BINDING_BENCH, I_MEND, CREAM);
        source(SLUICE_TABLE, I_BOOK, TEAL);
        source(WHORL, I_BELL, RUST);
        source(WILLOW_BANK, I_LEAF, TEAL);
        line = p->school & WATER_RIGHT    ? "Bind a spell or try another lesson."
               : runsOpen(p->school) == 3 ? "New roots on the north bank."
                                          : "Table on the left. Spar on the right.";
        break;
    case DROWNED_STAGE:
        source(STAGE_OUT, I_HOME, CREAM);
        source(HOUSE_SIGN, I_BOOK, p->curtain & SAW_SIGN ? TEAL : GOLD);
        source(TICKET_RAIL, I_BOOK, p->curtain & PROMPT_CARD ? GOLD : CREAM);
        if (houseRound(p->curtain)<HOUSE_CATCHES) {
            source(FOOTLIGHTS, I_BELL, RUST);
            source(PROMPT_BOX, I_MEND, TEAL);
            line = "A fight at the red rail or shutters in the left wing.";
        } else {
            source(FINAL_SEAT,I_PEOPLE, GOLD);
            line = p->curtain & LAST_SEAT ? "The show starts up on the bank." : "One seat faces the way out.";
        }
        break;
    case WEIGH_HOUSE:
        source(SCALE_OUT, I_HOME, CREAM);
        if (!(p->thirdCup & MAUD_SAFE)) {
            source(SCALE_LEFT, I_MEND, p->thirdCup & LEFT_THREAD ? TEAL : GOLD);
            source(SCALE_RIGHT, I_MEND, p->thirdCup & RIGHT_THREAD ? TEAL : GOLD);
            source(SCALE_DRUM, I_BELL, (p->thirdCup & BOTH_THREADS) == BOTH_THREADS ? GOLD : MUTED);
            line = "A rope on each side. The lift is at the far end.";
        } else {
            source(MAUD, I_PEOPLE, GOLD);
            if (thirdSite(p, LONG_DOOR))
                source(LONG_DOOR, I_BOOK, p->thirdCup & DOOR_HUNG ? CREAM : GOLD);
            if (thirdSite(p, BIRTH_TABLE))
                source(BIRTH_TABLE, I_BELL, (p->thirdCup & DAYS_DONE) == DAYS_DONE ? TEAL : GOLD);
            line = p->thirdCup & DOOR_HUNG ? "Birthdays by the door to Saltwake. Look for the cake." :
                   p->thirdCup & TEA_TOGETHER ? "A new frame by the old lift." : "Maud walks between the ropes and the table.";
        }
        break;
    case DRILL_YARD:
        source(DRILL_OUT, I_HOME, CREAM);
        source(YARD_POST, I_PEOPLE, yardRound(p->trials) == YARD_ROUNDS ? TEAL : GOLD);
        source(YARD_BELL, I_BELL, yardRound(p->trials) == YARD_ROUNDS ? GOLD : MUTED);
        source(YARD_FORGE, I_MEND, p->trials & FITTING_PAID ? TEAL : GOLD);
        source(YARD_CARVING, I_BOOK, CREAM);
        if (hammerOpen(p))
            source(HAMMER_TREAD, I_MEND, p->hammer & MEND_HAMMER ? TEAL : GOLD);
        line = "Dot's drills in the middle. Bell to the north. Talla's bench on the left.";
        break;
    case WEST_ROOM:
        source(WEST_OUT, I_HOME, CREAM);
        source(WEST_DESK, I_BOOK, GOLD);
        source(WEST_DIAL, I_LOCK, p->minuteCase & (CASE_NOTE << BRASS_STAR) ? TEAL : GOLD);
        source(WEST_QUILT, I_LAMP, CREAM);
        source(WEST_HEARTH, I_TEA, GOLD);
        source(WEST_SEAT, westGuest(p) == 4 ? I_PAW : I_PEOPLE, TEAL);
        source(WEST_BED, I_MOON, CREAM);
        line = westGuest(p) ? "Tea's ready. There's a place for you at the table." : "Put the kettle on to ask a friend over.";
        break;
    case DRAGON_HOUSE: {
        const Point chair = roostSeat(p);
        rect(mx(chair.x-.86f), my(chair.z+.43f), mx(chair.x+.86f)-mx(chair.x-.86f),
             my(chair.z-.43f)-my(chair.z+.43f), 0xc18a5e, 255);
        for (int i = 0; i < ROOST_GUESTS; i++)
            source(ROOST_BED + i, I_PAW, roostGuest(p) == i ? GOLD :
                   roostStays(p) & (1 << i) ? TEAL : MUTED);
        source(ROOST_OUT, I_HOME, CREAM);
        source(ROOST_BOOK, I_BOOK, GOLD);
        source(ROOST_TABLE, I_SPARK, p->roost & ROOST_FED ? MUTED : CREAM);
        source(ROOST_BASIN, I_SPARK, p->roost & ROOST_WASHED ? MUTED : TEAL);
        source(ROOST_LAUNCH, I_UPDRAFT, TEAL);
        line = "Trays on the left. Brushes on the right. The book is between them.";
        break;
    }
    case REED_LOFT:
        for (int k = -1; k <= 1; k += 2) {
            float x = k * 3.05f;
            rect(mx(x-.55f), my(5.1f), mx(x+.55f)-mx(x-.55f), my(-2.7f)-my(5.1f), 0x529497, 255);
        }
        source(LOFT_OUT, I_HOME, CREAM);
        source(LOFT_SCORE, I_BOOK, GOLD);
        source(LOFT_ECHO, I_SPARK, p->loft & REED_SECRET ? GOLD : MUTED);
        if (p->loft & REEDS_SING)
            source(LOFT_CHUTE, I_UPDRAFT, TEAL);
        if (p->loft & FURL_HOME)
            source(LOFT_FURL, I_PAW, CREAM);
        for (int i = 0; i < 3; i++)
            source(LOFT_WEST+i, I_BELL, p->loft & REEDS_SING ? TEAL : GOLD);
        line = p->loft & REEDS_SING ? "Follow the passage behind the reeds for the chute to Flannel's."
               : p->loft & FURL_HOME ? "The outside handles raise two stops. Try the middle handle last."
                                     : "An empty house. A red kite above the east bank.";
        break;
    case AIRING:
        rect(mx(-4.8f), my(5), mx(4.8f) - mx(-4.8f), my(3.95f) - my(5), 0xd99a5a, 255);
        rect(mx(4.9f), my(1.4f), mx(5.8f) - mx(4.9f), my(-.2f) - my(1.4f), 0xd99a5a, 255);
        if (p->loft & REEDS_SING)
            source(CHUTE_BACK, I_UPDRAFT, TEAL);
        source(AIRING_OUT, I_HOME, CREAM);
        source(FLANNEL, I_PEOPLE, CREAM);
        source(HANKY, I_PEOPLE, CREAM);
        for (int i = 0; i < WIND_LABELS; i++)
            source(AIR_DRAWER + i, I_BOOK, p->winds & (unsigned)LABEL_HUNG << i ? TEAL : GOLD);
        if (p->peak & PEAK_TOLD)
            source(BOOM_BOX, I_BELL, TEAL);
        source(ODDS_DRAWER, I_SPARK, p->winds & WINDS_TOLD ? TEAL : MUTED);
        line = (p->winds & EVERY_HOOK) != EVERY_HOOK ? "Four drawers, and four labels. Listen first, and then hang one up."
               : p->winds & WINDS_TOLD               ? "One drawer a day. It's all back in its place by the morning."
                                                     : "Every label's back on its hook. Flannel would like a word.";
        break;
    case HOP_HILL:
        rect(mx(12.2f), my(7), mx(15.4f) - mx(12.2f), my(3.6f) - my(7), 0x5fb4d8, 255);
        rect(mx(-1.9f), my(19.6f), mx(1.9f) - mx(-1.9f), my(15.8f) - my(19.6f), 0xb98452, 255);
        rect(mx(-8.4f), my(-13), mx(-5.2f) - mx(-8.4f), my(-16.2f) - my(-13), 0x3f9a94, 255);
        source(HILL_OUT, I_HOME, CREAM);
        source(BILLOW, I_PEOPLE, p->hop & MET_BILLOW ? CREAM : GOLD);
        source(TOP_STEP, I_FAR, canGlide(p) ? TEAL : GOLD);
        for (int i = 0; i < HILL_FINDS; i++)
            source(HILL_FIND + i, I_PACK, GOLD);
        for (int i = 0; i < HILL_LAMPS; i++)
            source(HILL_LAMP + i, I_LAMP, p->hop & (unsigned)LAMP_LIT << i ? TEAL : GOLD);
        if (windSiteOpen(p, MUTTER_FOLK))
            source(MUTTER_FOLK, I_BOOK, CREAM);
        if (kindSiteOpen(p, KIND_PICTURE))
            source(KIND_PICTURE, I_BOOK, p->kinds & KINDS_DRAWN ? TEAL : GOLD);
        for (int i = WIND_BOARD; i <= WOBBLE; i++) // And whoever came down again
            if (windSiteOpen(p, i))
                source(i, i == WIND_BOARD ? I_FAR : I_PEOPLE, i == WIND_BOARD ? p->winds & WINDS_TOLD ? TEAL : GOLD : CREAM);
        source(TALL_POST, I_SPARK, p->hop & STOOD_TALL ? TEAL : GOLD);
        source(HILL_BOARD, I_BOOK, CREAM);
        line = !(p->hop & MET_BILLOW) ? "Say hello by the round hut. She's the one with the clipboard."
               : lessonsPassed(p)     ? "All three lessons, passed. The measuring post is by the hut, whenever anybody feels like a change."
                                      : "Up, from the top step. Fetch, all down the east side. Lamps, all down the west.";
        break;
    case SORTING_ROOM:
        rect(mx(-4.2f), my(1.25f), mx(-1) - mx(-4.2f), my(.25f) - my(1.25f), 0xb07a4c, 255);
        rect(mx(1.5f), my(1.35f), mx(3.9f) - mx(1.5f), my(.15f) - my(1.35f), 0xb07a4c, 255);
        source(OFFICE_OUT, I_HOME, CREAM);
        source(EXPRESS, I_PEOPLE, p->post & MET_SORTER ? CREAM : GOLD);
        source(SORT_TABLE, I_PACK, p->post & SORTED_POST ? TEAL : GOLD);
        source(LETTER_WALL, I_BOOK, CREAM);
        source(ROUND_MAP, I_COMPASS, p->post & MAP_JOINED ? TEAL : GOLD);
        source(ROAD_DOOR, I_FAR, p->post & LAMP_ANSWERED ? TEAL : GOLD);
        line = !(p->post & MET_SORTER)    ? "Somebody's on the counter. Look down a bit."
               : !(p->post & SORTED_POST) ? "Six letters to sort. Match the wax and the stamp."
                                          : "The round door goes to the old road. The round table's for keepsakes.";
        break;
    case WARM_ROCK:
        for (int i = 0; i < WARM_POOLS; i++) {
            const WarmSpot *w = warmPools + i;
            rect(mx(w->x - w->r * .8f), my(w->z + w->r * .8f), mx(w->x + w->r * .8f) - mx(w->x - w->r * .8f), my(w->z - w->r * .8f) - my(w->z + w->r * .8f), 0x58bfc4, 255);
            if (!(p->warm & POOLS_RIGHT))
                source(POOL_TAP + i, I_STOVE, GOLD);
        }
        source(WARM_HOME, I_HOME, CREAM);
        source(PARCEL, I_PACK, p->warm & READ_REPLY ? CREAM : GOLD);
        for (int i = KIND_SIT; i < KIND_PICTURE; i++)
            if (sites[i].area == WARM_ROCK && kindSiteOpen(p, i))
                source(i, I_PAW, kindNoted(p, i < KIND_HOME ? i - KIND_SIT : KIND_RUSTY + i - KIND_HOME) == 7 ? TEAL : GOLD);
        if (warmSiteOpen(p, SCORCH))
            source(SCORCH, I_BOOK, warmTaught(p) == WARM_CLASSES ? CREAM : GOLD);
        source(LITTLE_ONES, I_PEOPLE, CREAM);
        source(SOAK_STEP, I_TEA, p->warm & SOAKED ? TEAL : GOLD);
        for (int i = 0; i < WARM_NESTS; i++)
            source(NEST_EGG + i, I_HEART, p->warm & (unsigned)NEST_COZY << i ? TEAL : GOLD);
        source(WARM_EDGE, I_FAR, p->warm & LAMPS_SEEN ? TEAL : GOLD);
        line = !(p->warm & MET_SCORCH)     ? "Nan Scorch is up at the north end, by the flat rock."
               : !(p->warm & POOLS_RIGHT) ? "Three baths down the west side. Five nests down the east."
               : warmNest(p) >= 0         ? "The baths are perfect. There are eggs to listen to, down the east side."
                                          : "It was only meant to be for the evening.";
        break;
    case OLD_ROAD:
        for (int i = 0; i < 60; i++) { // As much of it as there is
            const float z = -33 + i * 1.1f;
            if (z < roadEnd(p))
                rect(mx(roadMiddle(z) - 2.2f), my(z + 1.1f), mx(2.2f) - mx(-2.2f), my(0) - my(1.15f), 0xb9b3c9, 255);
        }
        source(ROAD_BACK, I_HOME, CREAM);
        for (int i = 0; i < POST_LAMPS && i <= postLit(p); i++)
            source(POST_LAMP + i, I_LAMP, i < postLit(p) ? TEAL : GOLD);
        source(ROAD_END, I_FAR, p->post & LAMP_ANSWERED ? TEAL : GOLD);
        line = postLit(p) < POST_LAMPS ? "One lamp at a time. The road comes back as you go." : "The whole road's lit. You can see a long way from the end.";
        break;
    case DARK_BIT:
        for (int i = 0; i < DARK_ROCKS + STAR_STONES; i++) {
            const DarkRock *k = i < DARK_ROCKS ? darkRocks + i : starStones + i - DARK_ROCKS;
            float r = k->r * .85f, x = mx(k->x - r), z = my(k->z + r);
            rect(x, z, mx(k->x + r) - x, my(k->z - r) - z, i < DARK_ROCKS ? 0x7468b4 : 0xa9b6ea, 255);
        }
        source(DARK_OUT, I_HOME, CREAM);
        if (!skyfulNow(g))
            source(READY_STAR, I_SPARK, p->skyful & HID_WELL ? CREAM : GOLD);
        rect(mx(-DARK_WIDE + 1), my(DARK_LINE) - 1, mx(DARK_WIDE - 1) - mx(-DARK_WIDE + 1), 3, GOLD, 255);
        source(HUSH_SIGN, I_BOOK, shushSettled(p) ? CREAM : GOLD);
        source(HUSH_JAR, I_SPARK, p->skyful & JAR_FOUND ? CREAM : GOLD);
        line = skyfulNow(g) ? "Keep a rock between you and the lights. Cross the gold line to stop."
               : !(p->skyful & HID_WELL) ? "Say you're ready, then hide. Keep a rock between you and the lights."
               : shushSettled(p)       ? "It isn't quiet any more. The Shush has got three hundred years to catch up on."
                                       : "They'll play again any time. The gold line is for later. You never have to cross it.";
        break;
    case BACK_CUPBOARD:
        for (int i = LOST_BOXES; i < CUP_THINGS; i++) {
            float r = cupThings[i].r * .8f, x = mx(cupThings[i].x - r), z = my(cupThings[i].z + r);
            rect(x, z, mx(cupThings[i].x + r) - x, my(cupThings[i].z - r) - z, 0xb9794f, 255);
        }
        source(CUPBOARD_OUT, I_HOME, CREAM);
        for (int i = 0; i < LOST_BOXES; i++)
            source(LOST_BOX + i, I_SPARK, g->um.opened >> i & 1 || p->um & FOUND_NINTH ? TEAL : GOLD);
        rect(mx(-CUP_WIDE + 1), my(DUST_LINE) - 1, mx(CUP_WIDE - 1) - mx(-CUP_WIDE + 1), 3, GOLD, 255);
        source(DUST_SIGN, I_BOOK, bunnySettled(p) ? CREAM : GOLD);
        source(BUTTON_TIN, I_SPARK, p->um & BUTTONS_FOUND ? CREAM : GOLD);
        line = !(p->um & FOUND_NINTH) ? "Five boxes. Somebody's giggling in one. COLD is far off, and HOT is very close."
               : bunnySettled(p)      ? "Flops lives past the gold line. So does the button tin."
                                      : "Past the gold line there's a Dust Bunny. Fight it, or find out its name, or let it be.";
        break;
    case TOPSY: {
        Point m = {mx(0), my(0)};
        float r = mx(TOPSY_ROUND) - m.x;
        for (int k = 0; k < 24; k++) {
            float a = k * PI / 12, b = a + PI / 12;
            inkFace(m, (Point){m.x + r * sinf(a), m.z + r * cosf(a)}, (Point){m.x + r * sinf(b), m.z + r * cosf(b)}, 0x6d5f8c, 255);
        }
        source(TOPSY_POT, I_TEA, GOLD);
        source(OVERHEAD, I_PEOPLE, p->topsy & SAID_HELLO ? CREAM : GOLD);
        source(UPSY, I_PEOPLE, CREAM);
        source(COURSE + SAY_HELLO, I_HOME, p->topsy & SAID_HELLO ? TEAL : CREAM);
        source(COURSE + SOUP_POT, I_STOVE, p->topsy & SAID_HELLO ? TEAL : CREAM);
        source(COURSE + PUDDING_TROLLEY, I_BLOOM, p->topsy & SAID_HELLO ? TEAL : CREAM);
        source(COURSE + WASHING_UP, I_FAR, p->topsy & SAID_HELLO ? TEAL : CREAM);
        source(TURN_OVER, I_SPARK, p->topsy & SAID_HELLO ? GOLD : MUTED);
        line = p->topsy & SAID_HELLO      ? "The rope with a knot in it is at the north end. Hold on, and over you go."
               : p->topsy & MET_OVERHEAD ? "HELLO by the front door, SOUP in the west, PUDDING in the north-east, WASHING UP in the north-west. Start at the end."
                                         : "Mrs. Overhead is in the middle, hanging by her knees. She'll say goodbye. It's all right.";
        break;
    }
    case TOPSIDE:
        for (int i = 0; i < TOP_HOUSES; i++) {
            float r = topHouses[i].r * .8f, x = mx(topHouses[i].x - r), z = my(topHouses[i].z + r);
            rect(x, z, mx(topHouses[i].x + r) - x, my(topHouses[i].z - r) - z, 0xb9794f, 255);
        }
        source(TURN_BACK, I_HOME, CREAM);
        source(UNCLE_LOFT, I_PEOPLE, CREAM);
        for (int i = 0; i < TOP_LANTERNS; i++)
            source(TOP_LANTERN + i, I_SPARK, g->topsy.lit >> i & 1 || p->topsy & FOUND_EIGHTH ? TEAL : GOLD);
        rect(mx(-TOPSIDE_WIDE + 1), my(DANCE_LINE) - 1, mx(TOPSIDE_WIDE - 1) - mx(-TOPSIDE_WIDE + 1), 3, GOLD, 255);
        source(DANCE_SIGN, I_BOOK, chandelierSettled(p) ? CREAM : GOLD);
        source(CLOAK_BOX, I_SPARK, p->topsy & CLOAKROOM ? CREAM : GOLD);
        line = !(p->topsy & FOUND_EIGHTH) ? "Seven lanterns, and Upsy only hung six. Have a good look at every one."
               : chandelierSettled(p)     ? "There's dancing tonight, past the gold line. The Chandelier has saved you one."
                                          : "Past the gold line there's a Chandelier in a mood. Fight it, or ask it to dance, or let it be.";
        break;
    case DAWDLE: {
        Point m = {mx(0), my(0)};
        float r = mx(DAWDLE_ROUND) - m.x;
        for (int k = 0; k < 24; k++) {
            float a = k * PI / 12, b = a + PI / 12;
            inkFace(m, (Point){m.x + r * sinf(a), m.z + r * cosf(a)}, (Point){m.x + r * sinf(b), m.z + r * cosf(b)}, 0x7fb07a, 255);
        }
        rect(mx(-5.6f), my(14), mx(5.6f) - mx(-5.6f), my(10.2f) - my(14), 0xd98a6a, 255);
        source(PLAY_POT, I_TEA, GOLD);
        source(THIMBLE, I_PEOPLE, p->playtime & MET_THIMBLE ? CREAM : GOLD);
        source(GRUB, I_STOVE, CREAM);
        source(POCKETS, I_PEOPLE, CREAM);
        source(SEESAW, I_FAR, p->playtime & IN_LINE && !(p->playtime & FOUND_SEVENTH) ? GOLD : CREAM);
        source(BELL_TOWER, I_BELL, p->playtime & FOUND_SEVENTH ? TEAL : GOLD);
        for (int i = 0; i < SMALL_CLOUDS; i++) {
            Point at = smallCloudAt(g, i);
            rect(mx(at.x) - 6, my(at.z) - 4, 12, 8, cloudInLine(g, i) ? TEAL : 0xffffff, 255);
        }
        line = p->playtime & FOUND_SEVENTH ? "The school door is by the front of the line. There's a sign inside, and a lot of shouting."
               : p->playtime & IN_LINE     ? "The seesaw is by the bell tower, in the north-east corner. Steer for the bell while you're up."
               : p->playtime & MET_THIMBLE ? "White dots are clouds at play. The others are in line. Miss Thimble has a clue by the school door."
                                           : "Miss Thimble is by the school, at the north end. She's the one with the cold cup of tea.";
        break;
    }
    case LONG_HALLWAY:
        source(HALLWAY_OUT, I_HOME, CREAM);
        source(COAT_PEGS, I_BOOK, CREAM);
        rect(mx(-HALL_WIDE + 1), my(HALL_LINE) - 1, mx(HALL_WIDE - 1) - mx(-HALL_WIDE + 1), 3, GOLD, 255);
        source(WIND_SIGN, I_BOOK, windSettled(p) ? CREAM : GOLD);
        for (int i = 0; i < HALL_DESKS; i++)
            rect(mx(hallDesks[i].x) - 6, my(hallDesks[i].z) - 4, 12, 8, 0xc48a54, 255);
        source(LOST_CHEST, I_SPARK, p->playtime & BLOWN_BACK ? CREAM : GOLD);
        line = windSettled(p) ? "The Headwind likes a visitor. It'll try to keep its voice down." : "Past the gold line there's a lot of shouting. Fight it, or take it a note, or let it be.";
        break;
    case HIGH_TIDE:
        source(SPOUT_DOWN, I_FAR, CREAM);
        source(HARBOR_LIGHT, I_SPARK, p->wave & FOUND_SIXTH ? CREAM : GOLD);
        for (int i = 0; i < JELLIES; i++)
            rect(mx(jellies[i].x) - 4, my(jellies[i].z) - 4, 8, 8, 0xf3a8dc, 255);
        rect(mx(-REEF_WIDE + 1), my(TIDE_LINE) - 1, mx(REEF_WIDE - 1) - mx(-REEF_WIDE + 1), 3, GOLD, 255);
        source(TIDE_SIGN, I_BOOK, CREAM);
        for (int i = 0; i < KELP_BEDS; i++)
            if (!plugSettled(p))
                rect(mx(kelpBeds[i].x) - 5, my(kelpBeds[i].z) - 5, 10, 10, 0x62b77e, 255);
        source(PLUG_CHEST, I_SPARK, p->wave & PLUG_HOARD ? CREAM : GOLD);
        line = p->wave & FOUND_SIXTH ? plugSettled(p) ? "The Plug likes a visitor. It can't get up. It'll budge over." : "Past the gold line there's a big fish with hiccups. Fight it, or take it soup, or let it be."
                                     : "Bounce on the jellyfish by the tall rock. Keep bouncing, and you'll reach the light.";
        break;
    case TEAPOT_ROOM:
        source(POT_WHEEL, I_COMPASS, GOLD);
        source(STAR_CHART, I_BOOK, CREAM);
        source(POT_STOVE, I_STOVE, CREAM);
        source(POT_HAMMOCK, I_HOME, CREAM);
        line = "The big spoon steers. It goes to Halfway Rock, and there are rings of steam to fly through on the way.";
        break;
    case SHED_ROOM:
        rect(mx(-1.7f), my(2.9f), mx(1.7f) - mx(-1.7f), my(1.5f) - my(2.9f), 0xc48a54, 255);
        source(WORK_BENCH, I_HAMMER, madeCount(p) == HAND_MADE ? TEAL : GOLD);
        if (braidOpen(p))
            source(BRAID_RACK, I_PAW, p->braid & FOX_HOME ? TEAL : GOLD);
        source(SHED_MIRROR, I_PEOPLE, CREAM);
        source(BOBBIN, I_HEART, CREAM);
        line = "Twelve things to make by hand, and three lanterns for the great tree. Any stitch will do.";
        break;
    case OSIER_TOWN: {
        static const char *const what[WISHES] = {"Nell: turn the three tin plates, on the bank.", "Rue: four swan feathers, out on the lake.", "Ollo: throw a stick for the goose.", "Etta: put a roof on the Tin House, and listen.", "Neru: row right over the three old roofs.", "Cal: light the five lamps along the boards.", "Jory: the Glass House, and the big window."};
        static const signed char order[WISHES] = {CAL_WISH, OLLO_WISH, NELL_WISH, ETTA_WISH, RUE_WISH, NERU_WISH, JORY_WISH};
        rect(mx(-24), my(24.5f), mx(24) - mx(-24), my(OSIER_SHORE) - my(24.5f), 0x3d8398, 255);
        rect(mx(-24), my(OSIER_SHORE), mx(24) - mx(-24), my(-25) - my(OSIER_SHORE), 0x5f8f5c, 255);
        for (int i = 0; i < deckCount; i++)
            rect(mx(decks[i].x - decks[i].w), my(decks[i].z + decks[i].d), mx(decks[i].x + decks[i].w) - mx(decks[i].x - decks[i].w), my(decks[i].z - decks[i].d) - my(decks[i].z + decks[i].d), 0xd9a064, 255);
        if (schoolOpen(p)) source(SEED_DOOR, I_LEAF, GOLD);
        source(DIVER_JETTY, I_FISH, p->curtain & GAVE_SHOW ? TEAL : GOLD);
        source(SPOOL_STAND, I_MEND, p->curtain & HAS_SPOOL ? TEAL : CREAM);
        for (int i = 0; i < SUNK_ROOFS; i++) {
            const Site *s = sites + SUNK_ROOF + i;
            rect(mx(s->x) - 8, my(s->z) - 6, 16, 12, 0x2c5f78, 255);
            source(SUNK_ROOF + i, I_FISH, granted(p, NERU_WISH) ? TEAL : p->lake & MY_BOAT ? GOLD : MUTED);
        }
        for (int i = 0; i < LAKE_HOUSES; i++) {
            float x = lakeHouses[i].x, z = lakeHouses[i].z;
            rect(mx(x - 2.9f), my(z + 2.9f), mx(x + 2.9f) - mx(x - 2.9f), my(z - 2.9f) - my(z + 2.9f), raised(p, i) ? 0xf0e4c8 : 0x7a8a8a, 255);
            source((raised(p, i) ? LAKE_DOOR : LAKE_SIGN) + i, I_HOME, raised(p, i) ? TEAL : GOLD);
        }
        source(WISH_BOARD, I_BOOK, GOLD);
        source(ROW_BOAT, I_FAR, p->lake & MY_BOAT ? TEAL : CREAM);
        if (!granted(p, OLLO_WISH))
            source(OSIER_GOOSE, I_PAW, GOLD);
        for (int i = 0; i < SUN_PLATES && !granted(p, NELL_WISH); i++)
            source(SUN_PLATE + i, I_SUN, GOLD);
        for (int i = 0; i < MOTH_LAMPS && !granted(p, CAL_WISH); i++)
            source(MOTH_LAMP + i, I_LAMP, GOLD);
        for (int i = 0; i < SWAN_FEATHERS && p->lake & MY_BOAT && !granted(p, RUE_WISH); i++)
            source(SWAN_FEATHER + i, I_LEAF, CREAM);
        line = p->lake & ALL_HOME ? "Everybody's home. Your boat's at the jetty." : granted(p, JORY_WISH) ? "That's all seven. Go and tell the board in the square!" : "";
        for (int i = 0; i < WISHES && !*line; i++)
            if (!granted(p, order[i]))
                line = what[order[i]];
        break;
    }
    case HARES_TURN: {
        unsigned k = p->turn;
        rect(mx(-TURN_GATE_X), my(TURN_ROAD_Z) - 4, mx(TURN_GATE_X) - mx(-TURN_GATE_X), 9, MUTED, 255);
        for (int side = -1; side <= 1; side += 2)
            icon(mx(side * LANTERN_X) - 10, my(LANTERN_Z) - 10, 20, I_LAMP, GOLD);
        rect(mx(-17), my(HARE_LINE) - 1, mx(17) - mx(-17), 3, GOLD, 255);
        source(TURN_GLASS, k & SET_GLASS ? I_CHECK : I_SPARK, TEAL);
        source(TURN_CHALLENGE, k & STOPPED_HARES ? I_CHECK : I_SHIELD, k & STOPPED_HARES ? TEAL : RUST);
        source(TURN_TABLE, I_BOOK, CREAM);
        if (k & PUBLIC_WAY) {
            source(TURN_BARROW, k & DRY_WALK ? I_HEART : I_SPARK, TEAL);
            source(GOOSE_TABLE, p->postscript & SHARED_MORNING ? I_CHECK : I_PAW, TEAL);
        }
        source(TURN_GOOSE, k & GOOSE_PRINT ? I_CHECK : I_BOOK, GOLD);
        source(TURN_BELL, k & POST_BELL_PRINT ? I_CHECK : I_BOOK, GOLD);
        line = k & MAIL_COACH ? "Both gates open. Coach by day. Glass at the cart." :
               k & DRY_WALK ? "Both gates open. Bring trout to the supper pot." :
               turnSigned(k) ? "Take both prints to the table at the south end." :
               turnSurveyed(k) ? "West to the goose. East to the bell. Press A." :
               k & TURN_WITNESS ? "Mirrors on the left. Optional fight past gold." :
                                  "Ask at the table to the south. Stay this side of gold.";
        break;
    }
    case TOLL_CUT:
        for (int side = -1; side <= 1; side += 2)
            rect(mx(side * SLATE_POST_X) - 7, my(SLATE_POST_Z) - 7, 14, 14, MUTED, 255);
        rect(mx(-16), my(SLATE_LINE) - 1, mx(16) - mx(-16), 3, GOLD, 255);
        source(SLATE_LAMP, I_LAMP, GOLD);
        if (cartsHome(p->lateCart) == NIGHT_CARTS)
            source(SLATE_TIP, I_CHECK, TEAL);
        else
            source(SLATE_TIP, I_SHIELD, RUST);
        source(SLATE_RACK, I_HAMMER, CREAM);
        for (int i = 0; i < 3; ++i)
            source(FIRST_MARKER + i, p->lateCart & (AVIS_STONE << i) ? I_CHECK : I_BOOK, TEAL);
        line = cartsHome(p->lateCart) == NIGHT_CARTS ? "All safe. Look for three bowls on the road home." :
               "Stones on the left. Hammer for shelter. Danger past gold.";
        break;
    case TOOTH_GAP:
        for (int i = -1; i <= 1; i += 2)
            rect(mx(i * DROVE_STONE_X - .8f), my(DROVE_STONE_Z + 1.21f),
                 mx(.8f) - mx(-.8f), my(-1.21f) - my(1.21f), MUTED, 255);
        rect(mx(-14), my(DROVE_LINE) - 1, mx(14) - mx(-14), 3, GOLD, 255);
        source(DROVE_LAMP, I_LAMP, GOLD);
        source(WIND_REED, I_HAMMER, TEAL);
        source(WATCH_MARK, I_BOOK, GOLD);
        source(HERD_GATE, I_FAR, CREAM);
        line = p->drove & DROVE_OPEN ? (p->drove & DROVE_LOWER ? "Down to the spring" : "Up to the ridge") :
               p->drove & (DROVE_PIN | DROVE_SILENT) ? "All quiet. Swing the striped gate." :
               "Safe pipe on the left. Danger past gold.";
        break;
    case GULLY:
        for (int i = 0; i < gullyWallCount; i++) {
            const CryptWall *w = gullyWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide), my(w->z - w->deep) - my(w->z + w->deep), 0x9db8dc, 255);
        }
        for (int i = 0; i < PEGS; i++)
            rect(mx(washLines[i].x - 1.9f), my(washLines[i].z) - 2, mx(washLines[i].x + 1.9f) - mx(washLines[i].x - 1.9f), 4, CREAM, 255);
        rect(mx(-5), my(GULLY_LINE - .9f) - 1, mx(5) - mx(-5), 3, GOLD, 255);
        source(GULLY_LAMP, I_LAMP, GOLD);
        source(POCKET, I_PEOPLE, GOLD);
        source(GULLY_CHEST, I_PACK, p->gully & GULLY_HOARD ? TEAL : GOLD);
        if (gullySettled(p)) {
            source(HEAP, I_PACK, gullyDone(p) ? TEAL : GOLD);
            source(MA_STAND, I_PEOPLE, GOLD);
        }
        line = gullyDone(p)       ? "Snaffle and Children, Washing. The stones in the side yards are still cross."
               : gullySettled(p) ? "They've said sorry. Send everything in the heap back home."
                                 : "Everything south of the gold line is safe. Pocket would like a hot supper.";
        break;
    case BAD_WINTER:
        for (int i = 0; i < winterWallCount; i++) {
            const CryptWall *w = winterWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide), my(w->z - w->deep) - my(w->z + w->deep), 0x9db8dc, 255);
        }
        rect(mx(-14.8f), my(WINTER_LINE - .9f) - 1, mx(14.8f) - mx(-14.8f), 3, GOLD, 255);
        source(WINTER_LAMP, I_LAMP, GOLD);
        source(SLEDGE_CHEST, I_PACK, p->table & SLEDGE_HOARD ? TEAL : GOLD);
        for (int i = 0; i < STOVES; i++)
            source(STOVE + i, I_SPARK, p->table & BEAT_WINTER || g->stovesLit >> i & 1 ? TEAL : GOLD);
        if (p->table & BEAT_WINTER)
            source(SNOWDROP, I_LEAF, p->table & LAST_ICICLE ? TEAL : GOLD);
        line = p->table & BEAT_WINTER ? "It's spring in here. There's a snowdrop at the north end."
                                      : "Everything south of the gold line is safe. There are four stoves, and all of them are out.";
        break;
    case SUN_LOFT: {
        bool open = p->city & LID_OPEN;
        static const Color bronze[] = {0x8a6a5a, 0x6f5a72, 0x54607e};
        for (int k = 0; k < LID_RINGS; k++) {
            float r = 3.9f - 1.2f * k, turn = open ? 0 : lidStep(&g->lid, k) * PI / 4;
            for (int i = 0; i < 40; i++) {
                float a = turn + i * PI / 20;
                bool gap = i < 2 || i > 38;
                rect(mx(r * sinf(a)) - 4, my(r * cosf(a)) - 4, 8, 8, gap ? GOLD : bronze[k], 255);
            }
            source(RING_HANDLE + k, I_SUN, open || !lidStep(&g->lid, k) ? TEAL : GOLD);
        }
        rect(mx(0) - 2, my(5.4f), 5, 10, CREAM, 255);
        source(LOFT_WINDOW, I_COMPASS, p->city & SAW_HOMEWARD ? TEAL : CREAM);
        line = open ? "All three gaps line up. The sun is coming in." : "Bring all three gaps round to the white mark. Big ring first, then middle, then small.";
        break;
    }
    case LOOKING_ROOMS:
        for (int i = 0; i < lookWallCount; i++) {
            const CryptWall *w = lookWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x7f9ab8, 255);
        }
        rect(mx(-14.8f), my(LOOK_LINE - .9f) - 1, mx(14.8f) - mx(-14.8f), 3, GOLD, 255);
        source(LOOK_LAMP, I_LAMP, GOLD);
        source(SHELL_CHEST, I_PACK, p->coast & SHELL_HOARD ? TEAL : GOLD);
        source(FRAME_CHEST, I_PACK, p->coast & FRAME_HOARD ? TEAL : GOLD);
        if (p->coast & BEAT_LOOKING)
            source(LAST_MIRROR, I_HEART, p->coast & HAND_MIRROR ? TEAL : GOLD);
        line = p->coast & BEAT_LOOKING ? "The tall mirror is at the north end, looking its best."
                                       : "Everything south of the gold line is safe. They stop to admire themselves. That's the moment.";
        break;
    case UNLIT_ROOMS:
        for (int i = 0; i < unlitWallCount; i++) {
            const CryptWall *w = unlitWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x5a5080, 255);
        }
        rect(mx(-16.8f), my(UNLIT_LINE - .9f) - 1, mx(16.8f) - mx(-16.8f), 3, GOLD, 255);
        for (int i = 0; i < WAKERS; i++)
            icon(mx(wakers[i].x) - 9, my(wakers[i].z) - 9, 18, I_SPARK, g->waker[i] > 0 ? CREAM : 0x7ff0ea);
        source(UNLIT_LAMP, I_LAMP, GOLD);
        source(UNLIT_WALL, I_BOOK, p->deep & READ_CHALK ? TEAL : CREAM);
        source(LANTERN_CHEST, I_PACK, p->deep & LANTERN_HOARD ? TEAL : GOLD);
        source(BLANKET_CHEST, I_PACK, p->deep & BLANKET_HOARD ? TEAL : GOLD);
        line = p->deep & BEAT_BIG_DIM ? "It's asleep by its lamp, at the north end. The little ones still like to hop about."
                                      : "Everything south of the gold line is safe. The stars are crystals. Stand close to wake one.";
        break;
    case OLD_WORKINGS:
        for (int i = 0; i < workWallCount; i++) {
            const CryptWall *w = workWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x7a5a60, 255);
        }
        rect(mx(-16.8f), my(WORK_LINE - .9f) - 1, mx(16.8f) - mx(-16.8f), 3, GOLD, 255);
        source(WORK_LAMP, I_LAMP, GOLD);
        source(TALLY_BOARD, I_BOOK, p->ember & READ_TALLY ? TEAL : CREAM);
        source(CLINKER_CHEST, I_PACK, p->ember & CLINKER_HOARD ? TEAL : GOLD);
        source(TOOL_CHEST, I_PACK, p->ember & TOOL_HOARD ? TEAL : GOLD);
        source(COLOSSUS_SEAT, I_SHIELD, p->ember & BEAT_COLOSSUS ? TEAL : RUST);
        line = p->ember & BEAT_COLOSSUS ? "It's having a sit down. The stones still like a roll."
                                        : "Everything south of the gold line is safe. Frost cools the hot ones.";
        break;
    case INN_CELLAR:
        for (int i = 0; i < cellarWallCount; i++) {
            const CryptWall *w = cellarWalls + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), 0x7d5238, 255);
        }
        rect(mx(-8.8f), my(CELLAR_LINE - .9f) - 1, mx(8.8f) - mx(-8.8f), 3, GOLD, 255);
        source(CELLAR_CASK, I_PACK, p->inn & CELLAR_HOARD ? TEAL : GOLD);
        line = p->inn & BEAT_COPPER ? "The copper's upstairs making soup. The pots still like a game."
                                    : "Everything south of the gold line is safe. Hit the copper while its lid is away.";
        break;
    case THORN_COURT:
        for (int i = 0; i < courtHedgeCount; i++) {
            const CryptWall *w = courtHedges + i;
            rect(mx(w->x - w->wide), my(w->z + w->deep), mx(w->x + w->wide) - mx(w->x - w->wide),
                 my(w->z - w->deep) - my(w->z + w->deep), i == courtHedgeCount - 1 ? 0x59404e : 0x34604a, 255);
        }
        for (int i = 0; i < courtStoneCount; i++)
            rect(mx(courtStones[i].x) - 7, my(courtStones[i].z) - 7, 15, 15, 0x83768c, 255);
        rect(mx(-3), my(COURT_LINE - .9f) - 1, mx(3) - mx(-3), 3, GOLD, 255);
        for (int i = CORD_FOES; i < COURT_GANG && !(p->court & BEAT_KING); i++)
            rect(mx(encounters[i].x) - 6, my(encounters[i].z) - 6, 13, 13, g->enemy[i].hp > 0 ? 0xd0465a : 0x59404e, 255);
        source(KEEP_ORDER, I_BOOK, p->court & READ_KEEP_ORDER ? TEAL : GOLD);
        source(COURT_LAMP, I_SUN, CREAM);
        line = p->court & SENT_WORD   ? "He's asleep, and the roses are out."
               : p->court & BEAT_KING ? "He's listening. Go and talk to him."
                                      : "Three cords hold him up. The lamp and everything south of the line is safe.";
        break;
    case CHOIR:
        for (int i = 0; i < CHANNELS; i++) {
            rect(mx(-14), my(channels[i] + CHANNEL_HALF), mx(14) - mx(-14),
                 my(channels[i] - CHANNEL_HALF) - my(channels[i] + CHANNEL_HALF), 0x2c8a86, 255);
            if (p->choir & (FIRST_LOCK << i))
                rect(mx(-1.8f), my(channels[i] + CHANNEL_HALF) - 1, mx(1.8f) - mx(-1.8f),
                     my(channels[i] - CHANNEL_HALF) - my(channels[i] + CHANNEL_HALF) + 2, 0xc98d43, 255);
        }
        for (int i = 0; i < CHANNELS; i++)
            source(LOW_LOCK + i, I_COMPASS, p->choir & (FIRST_LOCK << i) ? TEAL : GOLD);
        source(CHANGE_ROPES_SITE, I_BELL, p->choir & RANG_WINDOWS ? TEAL : GOLD);
        source(WATER_WALL, I_LAMP, p->choir & READ_WATERLIGHT ? TEAL : GOLD);
        source(PALACE_PIPE, I_UPDRAFT, p->choir & HEARD_ORDER ? TEAL : CREAM);
        source(BREATH_GRATE, I_PAW, p->choir & HEARD_BREATHER ? TEAL : CREAM);
        source(RIVER_WARDEN, I_TEA, GOLD);
        if (p->choir & MET_WARDEN)
            source(CRYPT_DOOR, I_SHIELD, p->crypt & BEAT_UNDERTOW ? TEAL : RUST);
        line = "Three rafts in a row. Bell ropes to the west, words to the east. Somebody large to "
               "the north.";
        break;
    case HOURWELL:
        tideGlyph(173, 206, 40, I_RUSH, TEAL);
        source(RELIEF_BELL, I_BELL, p->keeper & HEARD_BARLEY ? TEAL : CREAM);
        source(SUMMON_BELL, I_BELL, p->keeper & HEARD_THRONE ? TEAL : CREAM);
        source(WING_SIGNAL, I_UPDRAFT, p->keeper & RAISED_WING ? TEAL : GOLD);
        source(HORN_SIGNAL, I_BELL, p->keeper & SOUND_HORN ? TEAL : GOLD);
        rect(mx(12) - 3, my(-6) - 15, 9, 30, GOLD, 255);
        if (p->keeper & COURT_SIGNAL)
            source(NIGHT_SHUTTER, I_SPARK, GOLD);
        line = (p->keeper & COURT_SIGNAL)
                   ? "West shutter to the night press. East lift to the court."
               : p->keeper & HEARD_BOTH
                   ? "Wing on the left, horn on the right. East lift to the court."
                   : "Try both bells beside the well. East lift to the court.";
        break;
    case ORRERY:
        for (int j = 0; j < 10; j++)
            rect(mx(-3), my(3.5f + j * .8f), 64, 5, 0x66506c, 255);
        icon(162, my(-.5f) - 31, 62, I_SUN, GOLD);
        source(SKY_LOG, I_BOOK, CREAM);
        source(SKY_DIAL, (p->skyworks & SKY_FOUR) == SKY_FOUR ? I_CROWN : I_LOCK, GOLD);
        source(SKY_WEST, I_RUSH, TEAL);
        source(SKY_EAST, I_HAMMER, RUST);
        line =
            "Cistern to the west. Lamp to the east. Climb the north stairs to read the sky wheel.";
        break;
    case TIDE_GLASS:
        for (int i = 0; i <= 5; i++) {
            rect(mx(-6.25f + 2.5f * i), my(7.25f), 2, 134, SELECTED, 255);
            rect(mx(-6.25f), my(-5.25f + 2.5f * i), 134, 2, SELECTED, 255);
        }
        rect(mx(-8.4f), my(starZ(skyWheel(p->skyworks, SKY_ROW))) - 2, 156, 5, TEAL, 255);
        rect(mx(starX(skyWheel(p->skyworks, SKY_COL))) - 2, my(7.25f), 5, 154, GOLD, 255);
        source(TIDE_COLUMN, I_SUN, GOLD);
        source(TIDE_ROW, I_MOON, TEAL);
        source(TIDE_TABLE, I_BOOK, CREAM);
        source(GLASS_STEP, p->skyworks & FIRED_GLASS ? I_CHECK : I_BEZEL, GOLD);
        source(WAVE_STEP, p->skyworks & FIRED_RIVER ? I_CHECK : I_RUSH, TEAL);
        source(TIDE_HATCH, skyBridge(p->skyworks) ? I_UPDRAFT : I_LOCK, TEAL);
        line = "South and west wheels. Two signs on the floor. A way up to the post room in the "
               "north.";
        break;
    case EMBER_RISE:
        if (!(p->skyworks & STORED_WIND)) {
            rect(mx(-2.5f), my(-1) - 5, 169, 10, 0x84b3be, 255);
            rect(mx(-13.4f), my(5.5f) - 5, 169, 10, 0x84b3be, 255);
        }
        source(RISE_ANVIL, I_HAMMER, TEAL);
        source(RISE_SPARK, I_STOVE, GOLD);
        source(RISE_WICK, I_LAMP, GOLD);
        source(RISE_WIND, I_SUN, CREAM);
        source(RISE_HATCH, skyBridge(p->skyworks) ? I_UPDRAFT : I_LOCK, TEAL);
        line = "Bellows and forge below. Windlass and lamp above. Post chute at the top.";
        break;
    case POST_LOFT:
        for (int i = 1; i <= 3; i++)
            rect(mx(i == 1 ? -6.8f : 6.8f) - 40, my(i == 3 ? 7.5f : -.5f) - 12, 80, 24, 0x655068,
                 255);
        source(LOFT_LEFT, I_RUSH, TEAL);
        source(LOFT_RIGHT, I_HAMMER, RUST);
        source(LOFT_CRADLE, I_PACK, GOLD);
        line = "Cistern west and lamp east. A ladder goes up through the north wall to the old "
               "bunk room.";
        break;
    case GREAT_HALL:
        rect(mx(1.6f), my(12.5f), 31, 265, 0x6d5361, 255);
        for (int j = -1; j <= 1; j += 2)
            rect(mx(-2), my(j * 5.88f) - 30, 36, 60, 0x906045, 255);
        source(WEST_MAT, I_PEOPLE, CREAM);
        source(SUN_DAIS, I_SUN, GOLD);
        source(HALL_NORTH, I_BOOK, TEAL);
        line = "Stairs north to the scribes. Guest mat by the west doors. Royal seal on the east "
               "dais.";
        break;
    case SCRIPTORIUM:
        source(INK_EAST, I_SUN, GOLD);
        source(INK_WEST, I_TEA, CREAM);
        source(WAX_PLATE, I_SPARK, TEAL);
        source(PEN_PLATE, I_SPARK, TEAL);
        source(STAMP_BLOCK, I_BOOK, GOLD);
        line = "West to the beds. East to the hall. Two rings unroll the paper under the press.";
        break;
    case SHIELD_FORGE:
        for (int i = STAR_DIE; i <= SUN_DIE; i++) {
            Point at = sealCenter(i);
            glyph(mx(at.x), my(at.z),
                  i == STAR_DIE  ? RUNE_STAR
                  : i == SUN_DIE ? RUNE_SUN
                                 : RUNE_MOON,
                  GOLD);
        }
        source(TRIP_HAMMER, I_HAMMER, CREAM);
        line = "Set a shadow on a die. Pull the handle by the furnace to strike it.";
        break;
    case WATCH_MESS:
        source(MESS_EAST, I_BOOK, TEAL);
        source(TINY_BOOTS, I_HOME, CREAM);
        source(LAST_BOWL, I_TEA, GOLD);
        line = "Six double bunks. One pot of soup. The little door goes east to the Writing House.";
        break;
    case SCHOOLROOM:
        for (int j=0;j<2;j++)
            for(int k=-1;k<=1;k+=2)
                rect(mx(k*2.51f)-15,my(j?.13f:-2.65f)-6,31,12,0x915346,255);
        source(ROSE_GLASS,I_SUN,GOLD);
        source(LARK_SLATE,I_BOOK,TEAL);
        source(CLASS_PANTRY,p->lark&EIGHTH_LIGHT?I_HOME:I_LOCK,GOLD);
        source(CLASS_EXIT,I_RUSH,TEAL);
        line="Blackboard to the west. Window to the north. Cupboard to the east.";
        break;
    case PUMP_HALL:
        rect(mx(-11),my(1),234,22,SELECTED,255);
        rect(mx(-1),my(13),22,276,SELECTED,255);
        source(LOCK_DOOR,I_BOOK,p->works&POST_DELIVERED ? TEAL : GOLD);
        source(STAIR_DOOR,I_RUSH,p->works&RAIN_RUNNING ? TEAL : GOLD);
        source(ROYAL_SEAL,floodUnlocked(p)?I_CHECK:I_LOCK,GOLD);
        icon(174,213,38,I_SUN,RUST);
        line="West to the Paper Lock. East to the Rain Stair. Open both seals to go north.";
        break;
    case RAIN_STAIR:
        rect(mx(-3),my(8),64,170,0x386f98,255);
        source(VEIL_UP,I_COMPASS,TEAL);
        source(DRIFTWOOD,p->works&DRIFT_LIFTED? I_CHECK : I_RUSH,CREAM);
        source(EAST_WHEEL,I_SUN,GOLD);
        line="Cross at either end of the stream. Greywater Veil is at the top. The pump is down the slope.";
        break;
    case PAPER_LOCK:
        for(int i=0;i<POOLS;++i) {
            Point at=basinCenter(i);
            rect(mx(at.x)-20,my(at.z)-20,40,40,i==p->skiff%POOLS ? GOLD : 0x33658a,255);
        }
        source(HELM,I_COMPASS,GOLD);
        source(PURL_DEN,I_PAW,CREAM);
        source(POST_STAMP,I_BOOK,TEAL);
        line="Steer from the south. The little dock at the top right takes letters to the school.";
        break;
    case FLOODGATE:
        source(SCHOOL_ROLL,I_BOOK,CREAM);
        source(CHANNEL_FORK,I_COMPASS,GOLD);
        source(SPAN_UP,I_RUSH,TEAL);
        line="The old desk holds the school register. The door to the east leads up to the bridge.";
        break;
    case LEDGER:
        rect(195 - w, 234 - d, 2 * w - 4, 2 * d - 4, INK, 255);
        rect(173, 232, 40, 156, SELECTED, 255);
        for (int i = 0; i < 4; i++) {
            int x = mx(i == 1 ? -11.25f : i == 2 ? 11.25f : 0), y = my(i == 3 ? 11.25f : 0);
            int r = i == 0 ? 51 : 37;
            for (int z = -r; z <= r; z++) {
                int k = sqrtf(r * r - z * z);
                rect(x - k, y + z, 2 * k + 1, 1, SELECTED, 255);
            }
        }
        for (int i = WEST_DOCK; i <= NORTH_DOCK; i++) {
            Point to = landing(i);
            int x = mx(sites[i].x), y = my(sites[i].z);
            for (int j = 0; j <= 6; j++) {
                rect(x + (mx(to.x) - x) * j / 6 - 2, y + (my(to.z) - y) * j / 6 - 2, 4, 4,
                     i == NORTH_DOCK && !(p->ledger & WEIGHED) ? RUST : TEAL, 255);
            }
        }
        source(NIM, I_PEOPLE, GOLD);
        source(COUNTER, I_SUN, CREAM);
        source(DIADEM, I_CROWN, GOLD);
        icon(57, 213, 23, I_BELL, GOLD);
        icon(306, 213, 23, I_BELL, TEAL);
        label(-69, 238, 0, GOLD, "%d", weight(p, 0));
        label(-317, 238, 0, TEAL, "%d", weight(p, 1));
        line = p->ledger & WEIGHED
                   ? "The north route is open. The ferries return to the central square."
                   : "West is iron. East is glass. Take the blue ferries. Use the middle dial to "
                     "test the weights.";
        break;
    case HUSH:
        rect(183 - w + 14, 222, 2 * w - 8, 20, SELECTED, 255);
        rect(183, 236 - d, 20, 2 * d - 8, SELECTED, 255);
        for (int k = -32; k <= 32; k++) {
            int r = sqrtf(32 * 32 - k * k);
            rect(193 - r, 232 + k, r * 2, 1, INK, 255);
        }
        source(WELL, I_BELL, CREAM);
        source(WATER_WAY, I_MOON, TEAL);
        source(LIGHT_WAY, I_SUN, GOLD);
        source(SEAL, cradleOpen(p) ? I_CHECK : I_CROWN, cradleOpen(p) ? TEAL : GOLD);
        line = "West to Singing Rill. East to the archive. Both locks open the north door.";
        break;
    case ARCHIVE:
        lightMap(p);
        line = "Gold shows the light. Turn a blue mirror with A. Aim for the sun at the top.";
        break;
    case RILL:
        riverMap(p);
        line =
            "Moon, star, sun. Sing it three times. Lit stones stay green. Turn the wheel up north.";
        break;
    default: // The brass vault, and only the brass vault. tests/survey.py makes sure.
        for (int i = 0; i < 3; i++) {
            int k = (int[]){MOON, STAR, SUN}[i];
            glyph(mx(sites[k].x), my(sites[k].z), i, p->puzzle > i ? TEAL : CREAM);
        }
        source(NEST, I_CROWN, GOLD);
        for (int i = -1; i <= 1; i += 2)
            for (int k = -1; k <= 1; k += 2)
                rect(mx(i * 6) - 7, my(k * 5) - 7, 14, 14, MUTED, 255);
        line = "Three stones wind the clock. The nest lies beyond the keeper.";
        break;
    }
    if ((p->printer & BORROWED_GLASS) && p->area >= TIDE_GLASS && p->area <= POST_LOFT) {
        int lens = p->area - TIDE_GLASS;
        source(WATER_SIGHT + lens, hasSlide(p, lens + 1) ? I_CHECK : I_SPARK,
               hasSlide(p, lens + 1) ? TEAL : GOLD);
        if (p->tracked == Q_PRINTER)
            line = hasSlide(p, lens + 1)
                       ? "Picture printed here. Both side rooms have a post chute."
                       : "Look for a spark on this plan. Use the brass tube there.";
    }
    MapExit way = mapExit(p->area);
    if (p->area == HARES_TURN) {
        int gate = postRoadBack(p)->site;
        if ((p->turn & PUBLIC_WAY) && !g->far.look) {
            int next = goal(g)->site;
            if (next == TURN_HOME || next == TURN_FALLS)
                gate = next;
        }
        way = (MapExit){gate, gate == TURN_FALLS ? "East gate" : "West gate"};
        for (int i = TURN_HOME; i <= TURN_FALLS; ++i) {
            bool open = i == way.site || (p->turn & PUBLIC_WAY);
            rect(mx(sites[i].x) - 4, my(TURN_ROAD_Z) - 13, 8, 26, open ? TEAL : RUST, 255);
            if (!open)
                rect(mx(sites[i].x) - 9, my(TURN_ROAD_Z) - 3, 18, 6, CREAM, 255);
        }
    } else if (p->area == TIDE_GLASS || p->area == EMBER_RISE) {
        int d = p->area == TIDE_GLASS ? TIDE_OUT : RISE_OUT;
        rect(mx(sites[d].x) - 5, my(sites[d].z) - 14, 10, 28, TEAL, 255);
    } else if (p->area == BIG_ROOM) { // One each side
        rect(mx(-BIG_WIDE) - 5, my(sites[BIG_OUT].z) - 14, 10, 28, TEAL, 255);
        rect(mx(BIG_WIDE) - 5, my(sites[YARD_DOOR].z) - 14, 10, 28, TEAL, 255);
    } else if (p->area == POST_LOFT)
        rect(179, 227 - d, 28, 10, TEAL, 255);
    else if (p->area == GREAT_HALL)
        rect(189 - w, 218, 10, 28, TEAL, 255);
    else if (p->area == SHIELD_FORGE)
        rect(179, 227 - d, 28, 10, TEAL, 255);
    else if (way.site >= 0) {
        const Site *out = &sites[way.site];
        int below = my(out->z) + 12;
        rect(mx(out->x) - 13, below < 400 ? below : 400, 26, 5, TEAL, 255);
    } else
        rect(179, 227 + d, 28, 10, TEAL, 255);
    if ((inSkyworks(p->area) || inCitadel(p->area)) && g->shade.set) {
        int sx = mx(g->shade.foot.x), sy = my(g->shade.foot.z);
        rect(sx - 8, sy - 8, 16, 16, INK, 255);
        icon(sx - 9, sy - 9, 18, I_MOON, TEAL);
    }
    int spot = mapSpot(g, g->row);
    if (spot < 0 && !g->far.look)
        mapTrail(g,mx,my,false);
    int x = mx(p->x), y = my(p->z);
    for (int i = 0; i < 16 && !g->far.look; i++)
        rect(x - 1 + sinf(p->yaw) * i, y - 1 - cosf(p->yaw) * i, 3, 3, CREAM, 255);
    for (int i = 0; i < LIGHTS; i++)
        if (sites[DAWN_LIGHT + i].area == p->area && againOpen(p, DAWN_LIGHT + i))
            source(DAWN_LIGHT + i, I_SUN, GOLD);
    for (int i = 0; i < CHAIRS; i++)
        if (sites[VISITOR_CHAIR + i].area == p->area && chairOut(p, i))
            source(VISITOR_CHAIR + i, I_HOME, chairTried(p, i) ? TEAL : GOLD);
    for (int i = 0; i <= OUTING; i++) // And Nought, last of all
        if (sites[DAY_OUT + i].area == p->area && siteStands(g, DAY_OUT + i))
            source(DAY_OUT + i, I_PEOPLE, (i < OUTING ? outMet(p, i) : supperHad(p)) ? CREAM : GOLD);
    for (int i = 0; i < KIND_COUNT; i++) // And anybody with wings
        if (p->area != WARM_ROCK && sites[KIND_SIT + i].area == p->area && kindSiteOpen(p, KIND_SIT + i))
            source(KIND_SIT + i, I_PAW, kindNoted(p, i) == 7 ? TEAL : GOLD);
    if (!g->far.look) {
        rect(x - 6, y - 6, 13, 13, INK, 255);
        rect(x - 4, y - 4, 9, 9, 0xffffff, 255);
    }
    int left = p->area == LEDGER || inSkyworks(p->area) ? 369 : 342;
    left = fmaxf(left, mx(area.width) + 12);
#if defined(__APPLE__)
    if (TOUCH_UI) dfLocalPoints(g,mx,my);
#endif
    if (spot >= 0) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            Site s=liveSite(g,spot);
            spotCard(g,spot,mx(s.x),my(s.z),left,77);
            return;
        }
#endif
        spotCard(g, spot, mx(sites[spot].x), my(sites[spot].z), left, 77);
        return;
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        char hint[512], body[512];
        touchWording(g->far.look ? "Tap a landmark or open Stops." : goal(g)->goal,hint,sizeof hint);
        touchWording(line,body,sizeof body);
        int y=dfPanelWrap(left,77,606-left,3,hint,TEAL)+9;
        dfPanelWrap(left,y,606-left,(283-y)/25,body,CREAM);
        snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s %s",area.name,hint,body);
        appleDisplay.readingFrame=(DFPrompt){left,77,606-left,205};
    } else
#endif
    {
        paragraph(g->far.look ? "Up and Down to look round." : goal(g)->goal, left, 77, 588 - left, TEAL);
        paragraph(line, left, 143, 588 - left, CREAM);
    }
    label(left, 290, 0, MUTED, "%s", g->far.look ? "" : "White   You");
    label(left, 322, 0, TEAL, "%s",
          way.where ? way.where
          : p->area == UNDERFAIR    ? "West to the barge"
          : p->area == POST_LOFT    ? "North ladder"
          : p->area == TIDE_GLASS   ? "East door"
          : p->area == EMBER_RISE   ? "West door"
          : p->area == GREAT_HALL   ? "West door"
          : p->area == SHIELD_FORGE ? "North door"
           : p->area == BIG_ROOM     ? "West door"
                                   : p->area == HALFWAY || p->area == DRIP_END || p->area == HIGH_TIDE || p->area == DAWDLE || p->area == TOPSY || p->area == TOPSIDE || p->area == UM || p->area == BACK_CUPBOARD || p->area == DARK_BIT ? "South end" : "South door");
    label(left, 351, 0, CREAM, "%s",
          way.site >= 0 ? sites[way.site].name
          : p->area == UNDERFAIR                ? "South to the road"
          : p->area == ASHBANK                 ? "To Emberfall"
          : p->area == UPPER_GEAR             ? "To first gear"
          : inPalace(p->area)                 ? "To the court"
          : p->area == HIGH_WALK              ? "To the relay"
          : p->area == RELAY_ROOM             ? "To the works"
          : p->area == FIRST_FURNACE         ? "To Kiln Yard"
          : inFurnace(p->area)                ? "To the works"
          : p->area == KILN_YARD              ? "To Ashbank"
          : p->area == GLASS_ABBEY            ? "To Kiln Yard"
          : p->area == SOUNDING_WELL          ? "To the prism"
          : p->area == GREY_MILE               ? "To Sennet"
          : p->area == BELLOWS_HALL            ? "Out to the road"
          : p->area == CINDER_CUT              ? "Down to the bakery"
          : p->area == PEAR_YARD                ? "To the Copper Kettle"
          : p->area == NIGHT_ROOM               ? "To the well"
          : p->area == OWLHOLD                  ? "To the Common Tree"
          : p->area == CHOIR                    ? "Up to the March"
          : p->area == CRYPT                    ? "Up to the choir"
          : p->area == BRIAR                    ? "Back to Blackroot"
          : p->area == THORNWILD                ? "Back to Briar Edge"
          : p->area == TOOTH_GAP                ? "Out to Brindlewick"
          : p->area == GULLY                    ? "Out to the Spine"
          : p->area == OSIER_TOWN               ? "Back to the landing"
          : p->area == SNOW_FAIR                ? "Down the lane"
          : p->area == HOP_HILL                 ? "Over the stile"
          : p->area == WARM_ROCK                ? "The old post road"
          : p->area == NURSERY                 ? "Back to Osier"
          : p->area == WEIGH_HOUSE              ? "Out to Saltwake"
          : p->area == DRILL_YARD               ? "Out to Owlhold"
          : p->area == WEST_ROOM                ? "Out to the square"
          : p->area == DRAGON_HOUSE             ? "Out to the cottage"
          : p->area == REED_LOFT                ? "Down to Hop Hill"
          : p->area == AIRING                   ? "Down to Hop Hill"
          : p->area == SHED_ROOM                ? "Out to the fair"
          : hollowOf(p->area) >= 0              ? places[nuisances[hollowOf(p->area)].land].name
          : p->area == HALFWAY                  ? "The teapot home"
          : p->area == DRIP_END                 ? "The teapot home"
          : p->area == HIGH_TIDE                ? "Down the waterspout"
          : p->area == DAWDLE                   ? "The teapot home"
          : p->area == LONG_HALLWAY             ? "Out to the playground"
          : p->area == TOPSY                    ? "The teapot home"
          : p->area == TOPSIDE                  ? "Turn back over"
          : p->area == UM                       ? "The teapot home"
          : p->area == BACK_CUPBOARD            ? "Out into the light"
          : p->area == DARK_BIT                 ? "Out to Nought's"
          : p->area == TEAPOT_ROOM              ? "Out to Nought's isle"
          : p->area == THORN_COURT              ? "Back to the wood"
          : p->area == ROADHOUSE                ? "Out to Bellwater"
          : p->area == INN_CELLAR               ? "Up to the inn"
          : p->area == EMBERFALL                ? "Out to the snow"
          : p->area == LISTENING_MINE           ? "Up to Emberfall"
          : p->area == OLD_WORKINGS             ? "Back to Emberfall"
          : p->area == UNDERDEEP                ? "Up to the mine"
          : p->area == PILLOW                   ? "Back to Hushwater"
          : p->area == UNLIT_ROOMS              ? "Back to Hushwater"
          : p->area == GLASS_COAST              ? "Back to the Pillow"
          : p->area == TIDE_CAVES               ? "Out to the flats"
          : p->area == OBSERVATORY              ? "Out to the island"
          : p->area == LOOKING_ROOMS            ? "Back to the caves"
          : p->area == KINGS_REST               ? "The raft home"
          : p->area == LONG_HALL                ? "Out to the square"
          : p->area == SUN_LOFT                 ? "Down to the hall"
          : p->area == ARMORY                   ? "Back to the square"
          : p->area == ROUND_ROOM               ? "Out to the long hall"
          : p->area == SUN_STORE                ? "Up to the round room"
          : p->area == BAD_WINTER               ? "Out to the warm"
          : houseOf(p->area) >= 0               ? "Out to Brindlewick"
          : callOf(p->area) >= 0                ? sites[callOut(callOf(p->area))].name
          : p->area == TREASURE_HALL            ? "Up to the cottage"
          : p->area == BIG_ROOM                 ? "Back to the cottage"
          : p->area == SNUG                     ? "To the big room"
          : p->area == BACK_YARD                ? "Back indoors"
          : p->area == COTTAGE_LOFT             ? "Down the ladder"
          : p->area == SUNROOM                  ? "Out to the garden"
          : p->area == HOURWELL                 ? "To the Noon Cage"
          : p->area == MERIDIAN                 ? "To the sky wheel"
          : p->area == POST_LOFT                ? "To Twelve Beds"
          : p->area == ORRERY                   ? "To the great hall"
          : inSkyworks(p->area)                 ? "To the Hanging Sky"
          : inCitadel(p->area)                  ? "To the court"
          : p->area == SCHOOLROOM               ? "To Willowwood"
          : p->area == PUMP_HALL                ? "To the split wheel"
          : inWorks(p->area)                    ? "To Pump Gallery"
          : p->area == LEDGER                   ? "Back to Bellwater"
          : p->area == VAULT || p->area == HUSH ? "Up to Hearthvale"
          : p->area == RILL || p->area == ARCHIVE ? "Back to the well"
                                                : "Way out");
    if ((inSkyworks(p->area) || inCitadel(p->area)) && g->shade.set) {
        icon(left, 384, 20, I_MOON, TEAL);
        label(left + 28, 381, 0, TEAL, "Your shadow");
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfLocalActions(g,false);
        return;
    }
#endif
    if (g->far.look)
        label(-320, 418, 0, CREAM, "L1 / R1   Places       A   Choose area       B   World");
    else
        label(-320, 418, 0, CREAM, "%s", g->pin
            ? "A  Clear pin    Up / Down  Look    B  Journal    START  World"
            : "A   Play     Up / Down   Look     B   Journal     START   World");
}
